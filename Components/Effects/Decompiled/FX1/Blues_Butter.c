/*
 * Decompiled Ampero Mini DSP Effect: Blues Butter (internal: BluesButter)
 * Primary slot: FX1[35] (5216 bytes) | Also in: FX2_DRV[14]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Blues_Butter_init @ 0x00023CD9, Blues_Butter_process @ 0x00023FED
 *
 * Knobs (3):
 *   knob[0] = Gain   (0..255 -> 0..1 linear, ramped 0.0005/sample)
 *   knob[1] = Tone   (0..255 -> pow1_5[knob[1]], ramped 0.0005/sample)
 *   knob[2] = Volume (0..255 -> 0..1 linear, ramped 0.0005/sample)
 *
 * Architecture (Marshall Bluesbreaker-style overdrive):
 *   Mono-in (L) -> *0.5 -> 1st-order DC/sub-bass HPF (~16 Hz)
 *   -> 3rd-order gain-dependent pre-EQ IIR
 *   -> 1st-order phase-inverting HPF (~159 Hz) -> *6.0
 *   -> 4x linear-interpolated oversampled exponential diode soft clipper
 *      (±0.08 * (1 - exp(-8*|x|))) + 40-tap anti-aliasing FIR (4x15k)
 *   -> 2nd-order quadratic-coeff Tone biquad
 *   -> 2 cascaded fixed post-tone shaping biquads
 *   -> *50.0 * Volume -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* Smoothed parameters (FX1_RAM+0x00..+0x14) */
static float s_tone_target;     /* +0x00 */
static float s_tone_cur;        /* +0x04 */
static float s_gain_target;     /* +0x08 */
static float s_gain_cur;        /* +0x0C */
static float s_vol_target;      /* +0x10 */
static float s_vol_cur;         /* +0x14 */

/* 1st-order HPF feedback coefficients (FX1_RAM+0x18..+0x1C) */
static float s_hpf1_a1;         /* +0x18: -0.997735f */
static float s_hpf2_a1;         /* +0x1C: -0.9775785f */

/* 4x oversampler input history (FX1_RAM+0x20..+0x24) */
static float s_os_x_prev;       /* +0x20 */
static float s_os_x_cur;        /* +0x24 */

/* Stage 1: 1st-order input HPF (FX1_RAM+0x28..+0x3C) */
static float s_hpf1_b[2];       /* +0x28..+0x2C: { 0.9988675f, -0.9988675f } */
static float s_hpf1_x[2];       /* +0x30..+0x34 */
static float s_hpf1_y[2];       /* +0x38..+0x3C */

/* Stage 3: 1st-order pre-clip HPF (FX1_RAM+0x40..+0x54) */
static float s_hpf2_b[2];       /* +0x40..+0x44: { -0.6522172f, 0.6522172f } */
static float s_hpf2_x[2];       /* +0x48..+0x4C */
static float s_hpf2_y[2];       /* +0x50..+0x54 */

/* Post-tone biquad feedback coefficients (a0 = 1.0) (FX1_RAM+0x58..+0x64) */
static float s_post1_a[2];      /* +0x58..+0x5C: { -1.483156f, 0.5697117f } */
static float s_post2_a[2];      /* +0x60..+0x64: {  0.6276672f, 0.1787059f } */

/* Stage 2: 3rd-order gain-dependent IIR (FX1_RAM+0x68..+0xA4) */
static float s_gain_b[4];       /* +0x68..+0x74 */
static float s_gain_a[4];       /* +0x78..+0x84 */
static float s_gain_x[4];       /* +0x88..+0x94 */
static float s_gain_y[4];       /* +0x98..+0xA4 */

/* Stage 5: 2nd-order Tone biquad (unnormalized) (FX1_RAM+0xA8..+0xD4) */
static float s_tone_b[3];       /* +0xA8..+0xB0 */
static float s_tone_a[3];       /* +0xB4..+0xBC */
static float s_tone_x[3];       /* +0xC0..+0xC8 */
static float s_tone_y[3];       /* +0xCC..+0xD4 */

/* Stage 6: Fixed post-tone biquad 1 (FX1_RAM+0xD8..+0xF8) */
static float s_post1_b[3];      /* +0xD8..+0xE0: { 0.5993964f, -0.9820907f, 0.4022256f } */
static float s_post1_x[3];      /* +0xE4..+0xEC */
static float s_post1_y[3];      /* +0xF0..+0xF8 */

/* Stage 7: Fixed post-tone biquad 2 (FX1_RAM+0xFC..+0x11C) */
static float s_post2_b[3];      /* +0xFC..+0x104: { 0.9820907f, 0.165545f, 0.0007267f } */
static float s_post2_x[3];      /* +0x108..+0x110 */
static float s_post2_y[3];      /* +0x114..+0x11C */

/* Stage 4: 40-tap anti-aliasing FIR delay line (FX1_RAM+0x120..+0x1BC) */
static float s_aa_buf[40];      /* +0x120 (160 bytes) */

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

static void update_gain_iir(float gain)
{
    s_gain_b[0] = 2.412312f + gain * 71.63265f;
    s_gain_b[1] = 0.2123136f - gain * 55.00922f;
    s_gain_b[2] = gain * (-69.64384f) - 2.014684f;
    s_gain_b[3] = 0.1853149f + gain * 53.02041f;

    s_gain_a[0] = gain + 2.412312f;
    s_gain_a[1] = 0.2123136f - gain * 1.911988f;
    s_gain_a[2] = gain * 0.9888079f - 2.014684f;
    s_gain_a[3] = 0.1853149f - gain * 0.07682042f;
}

static void update_tone_bq(float tone)
{
    float t2 = tone * tone;

    s_tone_b[0] = tone * (-0.04484305f) - 0.002033698f;
    s_tone_b[1] = -0.004067397f;
    s_tone_b[2] = tone * 0.04484305f - 0.002033698f;

    s_tone_a[0] = t2 - tone * 0.9946485f - 0.3910516f;
    s_tone_a[1] = (-1.977578f) * t2 + tone * 2.057698f + 0.5540159f;
    s_tone_a[2] = 0.9775785f * t2 - tone * 1.061016f - 0.1737673f;
}

static float clip_diode_exp(float x)
{
    if (x > 0.0f) {
        return (1.0f - expf(-8.0f * x)) * 0.08f;
    } else {
        return (1.0f - expf(8.0f * x)) * (-0.08f);
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Blues_Butter_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = (float)knob[0] * d255;
    s_tone_cur = pow1_5[knob[1]];
    s_vol_cur  = (float)knob[2] * d255;

    s_os_x_prev = 0.0f;
    s_os_x_cur  = 0.0f;

    /* Stage 1: 1st-order input HPF (~16 Hz) */
    s_hpf1_b[0] =  0.9988675f;
    s_hpf1_b[1] = -0.9988675f;
    s_hpf1_a1   = -0.997735f;

    /* Stage 2: 3rd-order Gain-dependent IIR */
    update_gain_iir(s_gain_cur);

    /* Stage 3: 1st-order pre-clip HPF (~159 Hz, inverting) */
    s_hpf2_b[0] = -0.6522172f;
    s_hpf2_b[1] =  0.6522172f;
    s_hpf2_a1   = -0.9775785f;

    /* Stage 5: 2nd-order Tone biquad */
    update_tone_bq(s_tone_cur);

    /* Stage 6: Fixed post-tone biquad 1 */
    s_post1_b[0] =  0.5993964f;
    s_post1_b[1] = -0.9820907f;
    s_post1_b[2] =  0.4022256f;
    s_post1_a[0] = -1.483156f;
    s_post1_a[1] =  0.5697117f;

    /* Stage 7: Fixed post-tone biquad 2 */
    s_post2_b[0] =  0.9820907f;
    s_post2_b[1] =  0.165545f;
    s_post2_b[2] =  0.0007267f;
    s_post2_a[0] =  0.6276672f;
    s_post2_a[1] =  0.1787059f;

    /* Clear all filter state histories and 40-tap FIR delay line */
    memset(s_hpf1_x, 0, sizeof(s_hpf1_x));
    memset(s_hpf1_y, 0, sizeof(s_hpf1_y));
    memset(s_gain_x, 0, sizeof(s_gain_x));
    memset(s_gain_y, 0, sizeof(s_gain_y));
    memset(s_hpf2_x, 0, sizeof(s_hpf2_x));
    memset(s_hpf2_y, 0, sizeof(s_hpf2_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));
}

void Blues_Butter_process(float *data,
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
    s_tone_target = pow1_5[knob[1]];
    s_vol_target  = (float)knob[2] * d255;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Per-sample linear parameter smoothing (0.0005/sample) */
        s_gain_cur = ramp_param(s_gain_cur, s_gain_target, 0.0005f);
        s_tone_cur = ramp_param(s_tone_cur, s_tone_target, 0.0005f);
        s_vol_cur  = ramp_param(s_vol_cur,  s_vol_target,  0.0005f);

        float x_in = data[i];

        if (s_gain_cur != s_gain_target) {
            update_gain_iir(s_gain_cur);
        }
        if (s_tone_cur != s_tone_target) {
            update_tone_bq(s_tone_cur);
        }

        /* Stage 1: Input attenuation (*0.5) + 1st-order HPF */
        float x1 = x_in * 0.5f;
        s_hpf1_x[0] = x1;
        float y1 = s_hpf1_b[0] * x1 + s_hpf1_b[1] * s_hpf1_x[1]
                   - s_hpf1_a1 * s_hpf1_y[1];
        s_hpf1_y[0] = y1;
        s_hpf1_x[1] = x1;
        s_hpf1_y[1] = y1;

        /* Stage 2: 3rd-order Gain-dependent IIR (unnormalized) */
        s_gain_x[0] = y1;
        float y2 = (s_gain_b[0] * y1
                    + s_gain_b[1] * s_gain_x[1]
                    + s_gain_b[2] * s_gain_x[2]
                    + s_gain_b[3] * s_gain_x[3]
                    - s_gain_a[1] * s_gain_y[1]
                    - s_gain_a[2] * s_gain_y[2]
                    - s_gain_a[3] * s_gain_y[3]) / s_gain_a[0];
        s_gain_y[0] = y2;
        s_gain_x[3] = s_gain_x[2];
        s_gain_x[2] = s_gain_x[1];
        s_gain_x[1] = y1;
        s_gain_y[3] = s_gain_y[2];
        s_gain_y[2] = s_gain_y[1];
        s_gain_y[1] = y2;

        /* Stage 3: 1st-order pre-clip HPF + *6.0 drive gain */
        s_hpf2_x[0] = y2;
        float y3 = s_hpf2_b[0] * y2 + s_hpf2_b[1] * s_hpf2_x[1]
                   - s_hpf2_a1 * s_hpf2_y[1];
        s_hpf2_y[0] = y3;
        s_hpf2_x[1] = y2;
        s_hpf2_y[1] = y3;

        s_os_x_cur = y3 * 6.0f;

        /* Stage 4: 4x linear-interpolated oversampling + diode clipper + 40-tap FIR */
        float x0 = s_os_x_prev;
        float dx = (s_os_x_cur - x0) / 3.0f;
        float u0 = x0;
        float u1 = x0 + dx;
        float u2 = x0 + dx * 2.0f;
        float u3 = x0 + dx * 3.0f;

        float c0 = clip_diode_exp(u0);
        float c1 = clip_diode_exp(u1);
        float c2 = clip_diode_exp(u2);
        float c3 = clip_diode_exp(u3);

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

        /* Stage 5: 2nd-order Tone biquad (unnormalized) */
        s_tone_x[0] = dec;
        float y_tone = (s_tone_b[0] * dec
                        + s_tone_b[1] * s_tone_x[1]
                        + s_tone_b[2] * s_tone_x[2]
                        - s_tone_a[1] * s_tone_y[1]
                        - s_tone_a[2] * s_tone_y[2]) / s_tone_a[0];
        s_tone_y[0] = y_tone;
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = dec;
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = y_tone;

        /* Stage 6: Fixed post-tone biquad 1 (normalized a0 = 1) */
        s_post1_x[0] = y_tone;
        float y_p1 = s_post1_b[0] * y_tone
                     + s_post1_b[1] * s_post1_x[1]
                     + s_post1_b[2] * s_post1_x[2]
                     - s_post1_a[0] * s_post1_y[1]
                     - s_post1_a[1] * s_post1_y[2];
        s_post1_y[0] = y_p1;
        s_post1_x[2] = s_post1_x[1];
        s_post1_x[1] = y_tone;
        s_post1_y[2] = s_post1_y[1];
        s_post1_y[1] = y_p1;

        /* Stage 7: Fixed post-tone biquad 2 (normalized a0 = 1) */
        s_post2_x[0] = y_p1;
        float y_p2 = s_post2_b[0] * y_p1
                     + s_post2_b[1] * s_post2_x[1]
                     + s_post2_b[2] * s_post2_x[2]
                     - s_post2_a[0] * s_post2_y[1]
                     - s_post2_a[1] * s_post2_y[2];
        s_post2_y[0] = y_p2;
        s_post2_x[2] = s_post2_x[1];
        s_post2_x[1] = y_p1;
        s_post2_y[2] = s_post2_y[1];
        s_post2_y[1] = y_p2;

        /* Stage 8: Output makeup gain (*50.0) & Volume, dual-mono write */
        float out = y_p2 * 50.0f * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
