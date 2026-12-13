/*
 * Decompiled Ampero Mini DSP Effect: Crunchist (internal: Crunchist)
 * Primary slot: FX1[31] (4616 bytes) | Also in: FX2_DRV[10]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Crunchist_init @ 0x00023A85, Crunchist_process @ 0x00023D79
 *
 * Knobs (3):
 *   knob[0] = Gain   (0..255 -> 0..0.8 linear, immediate lazy coeff update)
 *   knob[1] = Tone   (0..255 -> 1.0 - knob[1]*d255, immediate lazy coeff update)
 *   knob[2] = Volume (0..255 -> A25[knob[2]], ramped 0.005/frame)
 *
 * Architecture (British Crunch distortion):
 *   Mono-in (L) -> Gain-dependent pre-emphasis biquad 1
 *   -> Gain-dependent pre-clip HPF/bandpass biquad 2
 *   -> 4x linear-interpolated oversampled rational diode waveshaper
 *      (sgn(x) * (2.084*|x|^3 + 5.705*|x|^2 + 5.959*|x|) / (|x|^3 + 4.923*|x|^2 - 2.031*|x| + 9.76))
 *      + 40-tap anti-aliasing FIR (4x15k)
 *   -> 3 cascaded fixed post-clip voicing biquads
 *   -> Tone-dependent 2nd-order LPF biquad
 *   -> * Volume -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* 4x oversampler input history (FX1_RAM+0x00..+0x04) */
static float s_os_x_cur;        /* +0x00 */
static float s_os_x_prev;       /* +0x04 */

/* Parameters (FX1_RAM+0x08..+0x1C) */
static float s_gain_target;     /* +0x08 */
static float s_gain_cur;        /* +0x0C */
static float s_tone_target;     /* +0x10 */
static float s_tone_cur;        /* +0x14 */
static float s_vol_target;      /* +0x18 */
static float s_vol_cur;         /* +0x1C */

/* Fixed post-clip biquad feedback coefficients (a0 = 1.0) (FX1_RAM+0x20..+0x34) */
static float s_post1_a[2];      /* +0x20..+0x24: { -1.9105f, 0.9136f } */
static float s_post2_a[2];      /* +0x28..+0x2C: { -1.8543f, 0.8664f } */
static float s_post3_a[2];      /* +0x30..+0x34: { -0.999f,  0.3539f } */

/* Stage 1: Gain-dependent pre-emphasis biquad 1 (unnormalized) (FX1_RAM+0x38..+0x64) */
static float s_bq1_b[3];        /* +0x38..+0x40 */
static float s_bq1_a[3];        /* +0x44..+0x4C */
static float s_bq1_x[3];        /* +0x50..+0x58 */
static float s_bq1_y[3];        /* +0x5C..+0x64 */

/* Stage 2: Gain-dependent pre-clip biquad 2 (unnormalized) (FX1_RAM+0x68..+0x94) */
static float s_bq2_b[3];        /* +0x68..+0x70 */
static float s_bq2_a[3];        /* +0x74..+0x7C */
static float s_bq2_x[3];        /* +0x80..+0x88 */
static float s_bq2_y[3];        /* +0x8C..+0x94 */

/* Stage 4: Fixed post-clip biquad 1 (FX1_RAM+0x98..+0xB8) */
static float s_post1_b[3];      /* +0x98..+0xA0: { 0.9841f, -1.9105f, 0.9296f } */
static float s_post1_x[3];      /* +0xA4..+0xAC */
static float s_post1_y[3];      /* +0xB0..+0xB8 */

/* Stage 5: Fixed post-clip biquad 2 (FX1_RAM+0xBC..+0xDC) */
static float s_post2_b[3];      /* +0xBC..+0xC4: { 0.9863f, -1.8543f, 0.8801f } */
static float s_post2_x[3];      /* +0xC8..+0xD0 */
static float s_post2_y[3];      /* +0xD4..+0xDC */

/* Stage 6: Fixed post-clip biquad 3 (FX1_RAM+0xE0..+0x100) */
static float s_post3_b[3];      /* +0xE0..+0xE8: { 1.4277f, -1.6871f, 0.6143f } */
static float s_post3_x[3];      /* +0xEC..+0xF4 */
static float s_post3_y[3];      /* +0xF8..+0x100 */

/* Stage 7: Tone-dependent biquad (unnormalized) (FX1_RAM+0x104..+0x130) */
static float s_tone_b[3];       /* +0x104..+0x10C: { 0.009777979f, 0.00193243f, -0.007845549f } */
static float s_tone_a[3];       /* +0x110..+0x118 */
static float s_tone_x[3];       /* +0x11C..+0x124 */
static float s_tone_y[3];       /* +0x128..+0x130 */

/* Stage 3: 40-tap anti-aliasing FIR delay line (FX1_RAM+0x134..+0x1D0) */
static float s_aa_buf[40];      /* +0x134 (160 bytes) */

/* ============================================================================
 * Internal DSP Helpers
 * ============================================================================ */

static float ramp_param(float cur, float target, float step)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += step;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= step;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

static void update_gain_biquads(float gain)
{
    float b1 = 0.1111338f - gain * 1.90198f;

    s_bq1_b[0] = 1.133787f + gain * 108.822f;
    s_bq1_b[1] = b1;
    s_bq1_b[2] = gain * (-106.92f) - 1.022653f;

    s_bq1_a[0] = gain + 1.133787f;
    s_bq1_a[1] = b1;
    s_bq1_a[2] = gain * 0.90198f - 1.022653f;

    s_bq2_b[0] =  1.01833f;
    s_bq2_b[1] =  0.0f;
    s_bq2_b[2] = -1.01833f;

    s_bq2_a[0] = gain - 1.101134f;
    s_bq2_a[1] = 1.975736f - gain * 1.796334f;
    s_bq2_a[2] = gain * 0.796334f - 0.8750646f;
}

static void update_tone_bq(float tone)
{
    s_tone_b[0] =  0.009777979f;
    s_tone_b[1] =  0.00193243f;
    s_tone_b[2] = -0.007845549f;

    s_tone_a[0] = tone + 0.03852641f;
    s_tone_a[1] = tone * (-1.896031f) - 0.01702788f;
    s_tone_a[2] = tone * 0.8960314f - 0.01763367f;
}

static float biquad_df1_unnorm(float x,
                               const float b[3],
                               const float a[3],
                               float x_hist[3],
                               float y_hist[3])
{
    x_hist[0] = x;
    float y = (b[0] * x
               + b[1] * x_hist[1]
               + b[2] * x_hist[2]
               - a[1] * y_hist[1]
               - a[2] * y_hist[2]) / a[0];
    y_hist[0] = y;
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float biquad_df1_norm(float x,
                             const float b[3],
                             const float a[2],
                             float x_hist[3],
                             float y_hist[3])
{
    x_hist[0] = x;
    float y = b[0] * x
              + b[1] * x_hist[1]
              + b[2] * x_hist[2]
              - a[0] * y_hist[1]
              - a[1] * y_hist[2];
    y_hist[0] = y;
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float clip_rational(float u)
{
    float a   = (u < 0.0f) ? -u : u;
    float a2  = a * a;
    float a3  = a2 * a;
    float sgn = (u < 0.0f) ? -1.0f : 1.0f;
    float num = (2.084f * a3 + 5.705f * a2 + 5.959f * a) * sgn;
    float den = a3 + 4.923f * a2 - 2.031f * a + 9.76f;
    return num / den;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Crunchist_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = (float)knob[0] * d255 * 0.8f;
    s_tone_cur = 1.0f - (float)knob[1] * d255;
    s_vol_cur  = A25[knob[2]];

    memset(s_bq1_x, 0, sizeof(s_bq1_x));
    memset(s_bq1_y, 0, sizeof(s_bq1_y));
    memset(s_bq2_x, 0, sizeof(s_bq2_x));
    memset(s_bq2_y, 0, sizeof(s_bq2_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_post3_x, 0, sizeof(s_post3_x));
    memset(s_post3_y, 0, sizeof(s_post3_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    /* Stage 1 & 2: Gain-dependent pre-clip biquads */
    update_gain_biquads(s_gain_cur);

    /* Stages 4-6: Fixed post-clip voicing biquads (a0 = 1.0) */
    s_post1_b[0] =  0.9841f;
    s_post1_b[1] = -1.9105f;
    s_post1_b[2] =  0.9296f;
    s_post1_a[0] = -1.9105f;
    s_post1_a[1] =  0.9136f;

    s_post2_b[0] =  0.9863f;
    s_post2_b[1] = -1.8543f;
    s_post2_b[2] =  0.8801f;
    s_post2_a[0] = -1.8543f;
    s_post2_a[1] =  0.8664f;

    s_post3_b[0] =  1.4277f;
    s_post3_b[1] = -1.6871f;
    s_post3_b[2] =  0.6143f;
    s_post3_a[0] = -0.999f;
    s_post3_a[1] =  0.3539f;

    /* Stage 7: Tone-dependent biquad */
    update_tone_bq(s_tone_cur);
}

void Crunchist_process(float *data,
                       uint16_t frameSize,
                       uint16_t *knob,
                       uchar *bypassType,
                       uchar *moduleSwitch,
                       uint16_t *tapTempo,
                       uint16_t *extParam)
{
    (void)bypassType;
    (void)tapTempo;
    (void)extParam;

    s_gain_target = (float)knob[0] * d255 * 0.8f;
    s_tone_target = 1.0f - (float)knob[1] * d255;
    s_vol_target  = A25[knob[2]];

    /* Volume slews once per frame by 0.005 */
    s_vol_cur = ramp_param(s_vol_cur, s_vol_target, 0.005f);

    for (uint16_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            update_gain_biquads(s_gain_cur);
        }
        if (s_tone_cur != s_tone_target) {
            s_tone_cur = s_tone_target;
            update_tone_bq(s_tone_cur);
        }

        /* Stage 1 & 2: Gain-dependent pre-clip biquads */
        float y1 = biquad_df1_unnorm(x_in, s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);
        float y2 = biquad_df1_unnorm(y1, s_bq2_b, s_bq2_a, s_bq2_x, s_bq2_y);
        s_os_x_cur = y2;

        /* Stage 3: 4x linear-interpolated oversampling + rational waveshaper + AA FIR */
        float x0 = s_os_x_prev;
        float dx = (s_os_x_cur - x0) / 3.0f;
        float c0 = clip_rational(x0);
        float c1 = clip_rational(x0 + dx);
        float c2 = clip_rational(x0 + dx * 2.0f);
        float c3 = clip_rational(x0 + dx * 3.0f);

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float dec = 0.0f;
        for (int k = 39; k >= 0; k--) {
            dec += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }
        s_os_x_prev = s_os_x_cur;

        /* Stages 4-6: Three fixed post-clip voicing biquads */
        float y_p1 = biquad_df1_norm(dec,  s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        float y_p2 = biquad_df1_norm(y_p1, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        float y_p3 = biquad_df1_norm(y_p2, s_post3_b, s_post3_a, s_post3_x, s_post3_y);

        /* Stage 7: Tone-dependent biquad */
        float y_tone = biquad_df1_unnorm(y_p3, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Stage 8: Output Volume & dual-mono write */
        float out = y_tone * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
