/*
 * Decompiled Ampero Mini DSP Effect: Smooth Dist (internal: SmoothDist)
 * Primary slot: FX1[29] (4052 bytes) | Also in: FX2_DRV[8]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Smooth_Dist_init @ 0x00023A85, Smooth_Dist_process @ 0x00023D35
 *
 * Knobs (3):
 *   knob[0] = Gain   (0..255 -> 0..1 linear, immediate lazy coeff update)
 *   knob[1] = Tone   (0..255 -> 0..0.75 linear, immediate lazy coeff update)
 *   knob[2] = Volume (0..255 -> 0..1 linear, ramped 0.005/frame)
 *
 * Architecture (Three-stage 4x oversampled distortion):
 *   Mono-in (L) -> 1st-order inverting differentiator/HPF
 *   -> 4x linear-interpolated oversampled hard clipper (±4.25) + 40-tap AA FIR (4x15k)
 *   -> 1st-order DC-blocking HPF (~24 Hz)
 *   -> Gain-dependent 2nd-order pre-emphasis IIR (quadratic coeffs, *1.5)
 *   -> 4x linear-interpolated oversampled hard clipper (±2.5) + 40-tap AA FIR (4x15k)
 *   -> Fixed mid-shaping biquad
 *   -> 4x linear-interpolated oversampled piecewise-cubic soft clipper + 40-tap AA FIR (4x15k)
 *   -> Tone-dependent 2nd-order LPF biquad
 *   -> * 1.5 * Volume -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* 1st-order filter feedback coefficients (FX1_RAM+0x00..+0x04) */
static float s_f1_a1;           /* +0x00: -0.906f */
static float s_f2_a1;           /* +0x04: -0.9967f */

/* 4x oversampler histories (FX1_RAM+0x08..+0x1C) */
static float s_os3_x_cur;       /* +0x08 */
static float s_os3_x_prev;      /* +0x0C */
static float s_os1_x_cur;       /* +0x10 */
static float s_os1_x_prev;      /* +0x14 */
static float s_os2_x_cur;       /* +0x18 */
static float s_os2_x_prev;      /* +0x1C */

/* Parameters (FX1_RAM+0x20..+0x34) */
static float s_gain_target;     /* +0x20 */
static float s_gain_cur;        /* +0x24 */
static float s_tone_target;     /* +0x28 */
static float s_tone_cur;        /* +0x2C */
static float s_vol_target;      /* +0x30 */
static float s_vol_cur;         /* +0x34 */

/* Stage 1: 1st-order inverting pre-filter (FX1_RAM+0x38..+0x4C) */
static float s_f1_b[2];         /* +0x38..+0x3C: { -58.4243f, 58.4243f } */
static float s_f1_x[2];         /* +0x40..+0x44 */
static float s_f1_y[2];         /* +0x48..+0x4C */

/* Stage 3: 1st-order DC-blocking HPF (FX1_RAM+0x50..+0x64) */
static float s_f2_b[2];         /* +0x50..+0x54: { 0.9983f, -0.9983f } */
static float s_f2_x[2];         /* +0x58..+0x5C */
static float s_f2_y[2];         /* +0x60..+0x64 */

/* Biquad feedback coefficients (a0 = 1.0) (FX1_RAM+0x68..+0x74) */
static float s_mid_a[2];        /* +0x68..+0x6C: { -0.973f, 0.0718f } */
static float s_tone_a[2];       /* +0x70..+0x74: { -1.82506f, 0.8304738f } */

/* Stage 4: Gain-dependent 2nd-order IIR (unnormalized) (FX1_RAM+0x78..+0xA4) */
static float s_gain_b[3];       /* +0x78..+0x80 */
static float s_gain_a[3];       /* +0x84..+0x8C */
static float s_gain_x[3];       /* +0x90..+0x98 */
static float s_gain_y[3];       /* +0x9C..+0xA4 */

/* Stage 6: Fixed mid-shaping biquad (FX1_RAM+0xA8..+0xC8) */
static float s_mid_b[3];        /* +0xA8..+0xB0: { 0.2822f, 0.0374f, -0.2449f } */
static float s_mid_x[3];        /* +0xB4..+0xBC */
static float s_mid_y[3];        /* +0xC0..+0xC8 */

/* Stage 8: Tone-dependent biquad (normalized a0 = 1.0) (FX1_RAM+0xCC..+0xEC) */
static float s_tone_b[3];       /* +0xCC..+0xD4 */
static float s_tone_x[3];       /* +0xD8..+0xE0 */
static float s_tone_y[3];       /* +0xE4..+0xEC */

/* 40-tap anti-aliasing FIR delay lines (FX1_RAM+0xF0..+0x2CC) */
static float s_aa3_buf[40];     /* +0x0F0 (Stage 7) */
static float s_aa1_buf[40];     /* +0x190 (Stage 2) */
static float s_aa2_buf[40];     /* +0x230 (Stage 5) */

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

static void update_gain_bq(float gain)
{
    float g2  = gain * gain;
    float mid = (-2.0f) * g2 + gain * 2.094f - 0.0005470096f;

    s_gain_b[0] = (g2 - gain * 1.047241f - 1.187348f) * 1.5f;
    s_gain_b[1] = mid * 1.5f;
    s_gain_b[2] = (g2 - gain * 1.046759f + 1.186801f) * 1.5f;

    s_gain_a[0] = g2 + gain * 0.08654562f - 1.187348f;
    s_gain_a[1] = mid;
    s_gain_a[2] = g2 - gain * 2.180546f + 1.186801f;
}

static void update_tone_bq(float tone)
{
    s_tone_b[0] = 0.01993094f + tone * 0.6332614f;
    s_tone_b[1] = 0.002158944f - tone * 1.276623f;
    s_tone_b[2] = tone * 0.6401393f - 0.01777199f;

    s_tone_a[0] = -1.82506f;
    s_tone_a[1] =  0.8304738f;
}

static float first_order_df1(float x,
                             const float b[2],
                             float a1,
                             float x_hist[2],
                             float y_hist[2])
{
    x_hist[0] = x;
    float y = b[0] * x + b[1] * x_hist[1] - a1 * y_hist[1];
    y_hist[0] = y;
    x_hist[1] = x;
    y_hist[1] = y;
    return y;
}

static float clip_hard(float u, float limit)
{
    if (u > limit) {
        return limit;
    }
    if (u < -limit) {
        return -limit;
    }
    return u;
}

static float clip_piecewise_cubic(float u)
{
    float a   = (u < 0.0f) ? -u : u;
    float sgn = (u < 0.0f) ? -1.0f : 1.0f;

    if (a <= 0.5753f) {
        return 0.987f * u;
    }
    if (a <= 1.5385f) {
        float y = 0.4062f * a * a * a - 1.5287f * a * a + 1.9707f * a - 0.1377f;
        return y * sgn;
    }
    return (0.7051f + 0.0323f * a) * sgn;
}

static float aa_decimate_4x(float aa_buf[40],
                            float c0,
                            float c1,
                            float c2,
                            float c3)
{
    memmove(&aa_buf[4], &aa_buf[0], 36 * sizeof(float));
    aa_buf[3] = c0;
    aa_buf[2] = c1;
    aa_buf[1] = c2;
    aa_buf[0] = c3;

    float dec = 0.0f;
    for (int k = 39; k >= 0; k--) {
        dec += coeffAntiAliasing4x15k[k] * aa_buf[k];
    }
    return dec;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Smooth_Dist_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = (float)knob[0] * d255;
    s_tone_cur = (float)knob[1] * d255 * 0.75f;
    s_vol_cur  = (float)knob[2] * d255;

    s_os3_x_cur  = 0.0f;
    s_os3_x_prev = 0.0f;
    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;
    s_os2_x_cur  = 0.0f;
    s_os2_x_prev = 0.0f;

    memset(s_f1_x, 0, sizeof(s_f1_x));
    memset(s_f1_y, 0, sizeof(s_f1_y));
    memset(s_f2_x, 0, sizeof(s_f2_x));
    memset(s_f2_y, 0, sizeof(s_f2_y));
    memset(s_gain_x, 0, sizeof(s_gain_x));
    memset(s_gain_y, 0, sizeof(s_gain_y));
    memset(s_mid_x, 0, sizeof(s_mid_x));
    memset(s_mid_y, 0, sizeof(s_mid_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));

    memset(s_aa3_buf, 0, sizeof(s_aa3_buf));
    memset(s_aa1_buf, 0, sizeof(s_aa1_buf));
    memset(s_aa2_buf, 0, sizeof(s_aa2_buf));

    /* Stage 1: 1st-order inverting differentiator/HPF */
    s_f1_b[0] = -58.4243f;
    s_f1_b[1] =  58.4243f;
    s_f1_a1   =  -0.906f;

    /* Stage 4: Gain-dependent 2nd-order IIR */
    update_gain_bq(s_gain_cur);

    /* Stage 3: 1st-order DC-blocking HPF */
    s_f2_b[0] =  0.9983f;
    s_f2_b[1] = -0.9983f;
    s_f2_a1   = -0.9967f;

    /* Stage 6: Fixed mid-shaping biquad */
    s_mid_b[0] =  0.2822f;
    s_mid_b[1] =  0.0374f;
    s_mid_b[2] = -0.2449f;
    s_mid_a[0] = -0.973f;
    s_mid_a[1] =  0.0718f;

    /* Stage 8: Tone-dependent biquad */
    update_tone_bq(s_tone_cur);
}

void Smooth_Dist_process(float *data,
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

    s_gain_target = (float)knob[0] * d255;
    s_tone_target = (float)knob[1] * d255 * 0.75f;
    s_vol_target  = (float)knob[2] * d255;

    /* Volume slews once per frame by 0.005 */
    s_vol_cur = ramp_param(s_vol_cur, s_vol_target, 0.005f);

    for (uint16_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            update_gain_bq(s_gain_cur);
        }
        if (s_tone_cur != s_tone_target) {
            s_tone_cur = s_tone_target;
            update_tone_bq(s_tone_cur);
        }

        /* Stage 1: 1st-order inverting pre-filter */
        float y1 = first_order_df1(x_in, s_f1_b, s_f1_a1, s_f1_x, s_f1_y);
        s_os1_x_cur = y1;

        /* Stage 2: 4x oversampled hard clipper (±4.25) + AA FIR */
        float x0_1 = s_os1_x_prev;
        float dx_1 = (s_os1_x_cur - x0_1) / 3.0f;
        float dec1 = aa_decimate_4x(s_aa1_buf,
                                    clip_hard(x0_1, 4.25f),
                                    clip_hard(x0_1 + dx_1, 4.25f),
                                    clip_hard(x0_1 + dx_1 * 2.0f, 4.25f),
                                    clip_hard(x0_1 + dx_1 * 3.0f, 4.25f));
        s_os1_x_prev = y1;

        /* Stage 3: 1st-order DC-blocking HPF */
        float y2 = first_order_df1(dec1, s_f2_b, s_f2_a1, s_f2_x, s_f2_y);

        /* Stage 4: Gain-dependent 2nd-order IIR (unnormalized) */
        s_gain_x[0] = y2;
        float y3 = (s_gain_b[0] * y2
                    + s_gain_b[1] * s_gain_x[1]
                    + s_gain_b[2] * s_gain_x[2]
                    - s_gain_a[1] * s_gain_y[1]
                    - s_gain_a[2] * s_gain_y[2]) / s_gain_a[0];
        s_gain_y[0] = y3;
        s_gain_x[2] = s_gain_x[1];
        s_gain_x[1] = y2;
        s_gain_y[2] = s_gain_y[1];
        s_gain_y[1] = y3;
        s_os2_x_cur = y3;

        /* Stage 5: 4x oversampled hard clipper (±2.5) + AA FIR */
        float x0_2 = s_os2_x_prev;
        float dx_2 = (s_os2_x_cur - x0_2) / 3.0f;
        float dec2 = aa_decimate_4x(s_aa2_buf,
                                    clip_hard(x0_2, 2.5f),
                                    clip_hard(x0_2 + dx_2, 2.5f),
                                    clip_hard(x0_2 + dx_2 * 2.0f, 2.5f),
                                    clip_hard(x0_2 + dx_2 * 3.0f, 2.5f));
        s_os2_x_prev = y3;

        /* Stage 6: Fixed mid-shaping biquad (normalized a0 = 1) */
        s_mid_x[0] = dec2;
        float y4 = s_mid_b[0] * dec2
                   + s_mid_b[1] * s_mid_x[1]
                   + s_mid_b[2] * s_mid_x[2]
                   - s_mid_a[0] * s_mid_y[1]
                   - s_mid_a[1] * s_mid_y[2];
        s_mid_y[0] = y4;
        s_mid_x[2] = s_mid_x[1];
        s_mid_x[1] = dec2;
        s_mid_y[2] = s_mid_y[1];
        s_mid_y[1] = y4;
        s_os3_x_cur = y4;

        /* Stage 7: 4x oversampled piecewise-cubic soft clipper + AA FIR */
        float x0_3 = s_os3_x_prev;
        float dx_3 = (s_os3_x_cur - x0_3) / 3.0f;
        float dec3 = aa_decimate_4x(s_aa3_buf,
                                    clip_piecewise_cubic(x0_3),
                                    clip_piecewise_cubic(x0_3 + dx_3),
                                    clip_piecewise_cubic(x0_3 + dx_3 * 2.0f),
                                    clip_piecewise_cubic(x0_3 + dx_3 * 3.0f));
        s_os3_x_prev = y4;

        /* Stage 8: Tone-dependent biquad (normalized a0 = 1) */
        s_tone_x[0] = dec3;
        float y_tone = s_tone_b[0] * dec3
                       + s_tone_b[1] * s_tone_x[1]
                       + s_tone_b[2] * s_tone_x[2]
                       - s_tone_a[0] * s_tone_y[1]
                       - s_tone_a[1] * s_tone_y[2];
        s_tone_y[0] = y_tone;
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = dec3;
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = y_tone;

        /* Stage 9: Output makeup gain (*1.5) & Volume, dual-mono write */
        float out = y_tone * 1.5f * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
