/*
 * Decompiled Ampero Mini DSP Effect: Tweed Prince (internal: TweedPrince)
 * Primary slot: AMP[8] (4688 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: None
 * Entry points: Tweed_Prince_init @ 0x000304D9, Tweed_Prince_process @ 0x00030835
 *
 * Knobs (3):
 *   knob[0] = Volume (0..255 -> 0..1 linear, ramped 0.0005/sample)
 *   knob[1] = Tone   (0..255 -> 0..1 linear, ramped 0.0005/sample)
 *   knob[2] = Output (0..255 -> 0..1 linear, ramped 0.0005/sample)
 *
 * Architecture (Fender Tweed Princeton-style single-channel combo amp):
 *   Mono-in (L) -> *0.25 -> 2 fixed pre-EQ biquads (BQ0, BQ1)
 *   -> coupled Volume+Tone 2nd-order pre-clipping IIR (BQ2)
 *   -> fixed pre-clipping biquad (BQ3)
 *   -> *5.0 * Volume * Volume * 0.6 (= 3.0 * Volume^2)
 *   -> 4x linear-interpolated oversampled symmetric exponential clipper
 *      (±0.05 * (1 - exp(-50*|x|))) + 40-tap anti-aliasing FIR (4x15k)
 *   -> 5 cascaded fixed post-clipping tone-stack/power-amp voicing biquads (BQ4..BQ8)
 *   -> *448.0 * 0.88 * 0.8 * Output -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* Smoothed parameters & oversampler state (AMP_RAM+0x00..+0x20) */
static float s_vol_target;      /* +0x00 */
static float s_vol_cur;         /* +0x04 */
static float s_tone_target;     /* +0x08 */
static float s_tone_cur;        /* +0x0C */
static float s_out_target;      /* +0x10 */
static float s_out_cur;         /* +0x14 */
static float s_unused_one;      /* +0x18: initialized to 1.0f */
static float s_os_x_prev;       /* +0x1C */
static float s_os_x_cur;        /* +0x20 */

/* Normalized biquad feedback coefficients (a0 = 1.0) (AMP_RAM+0x24..+0x60) */
static float s_bq0_a[2];        /* +0x24..+0x28: { -1.829371f, 0.8293945f } */
static float s_bq1_a[2];        /* +0x2C..+0x30: {  0.6648962f, 0.0033078f } */
static float s_bq3_a[2];        /* +0x34..+0x38: { -1.818082f, 0.8191247f } */
static float s_bq4_a[2];        /* +0x3C..+0x40: { -1.995813f, 0.9960305f } */
static float s_bq5_a[2];        /* +0x44..+0x48: { -1.741111f, 0.7482538f } */
static float s_bq6_a[2];        /* +0x4C..+0x50: { -1.89332f,  0.8968846f } */
static float s_bq7_a[2];        /* +0x54..+0x58: {  0.6752984f, 0.0551797f } */
static float s_bq8_a[2];        /* +0x5C..+0x60: {  1.266886f, 0.5781204f } */

/* Stage 1: Fixed pre-EQ biquad 0 (AMP_RAM+0x64..+0x84) */
static float s_bq0_b[3];        /* +0x64..+0x6C */
static float s_bq0_x[3];        /* +0x70..+0x78 */
static float s_bq0_y[3];        /* +0x7C..+0x84 */

/* Stage 2: Fixed pre-EQ biquad 1 (AMP_RAM+0x88..+0xA8) */
static float s_bq1_b[3];        /* +0x88..+0x90 */
static float s_bq1_x[3];        /* +0x94..+0x9C */
static float s_bq1_y[3];        /* +0xA0..+0xA8 */

/* Stage 3: Coupled Volume/Tone 2nd-order IIR (unnormalized) (AMP_RAM+0xAC..+0xD8) */
static float s_bq2_b[3];        /* +0xAC..+0xB4 */
static float s_bq2_a[3];        /* +0xB8..+0xC0 */
static float s_bq2_x[3];        /* +0xC4..+0xCC */
static float s_bq2_y[3];        /* +0xD0..+0xD8 */

/* Stage 4: Fixed pre-clipping biquad 3 (AMP_RAM+0xDC..+0xFC) */
static float s_bq3_b[3];        /* +0xDC..+0xE4 */
static float s_bq3_x[3];        /* +0xE8..+0xF0 */
static float s_bq3_y[3];        /* +0xF4..+0xFC */

/* Stage 6: Fixed post-clip biquad 4 (AMP_RAM+0x100..+0x120) */
static float s_bq4_b[3];        /* +0x100..+0x108 */
static float s_bq4_x[3];        /* +0x10C..+0x114 */
static float s_bq4_y[3];        /* +0x118..+0x120 */

/* Stage 7: Fixed post-clip biquad 5 (AMP_RAM+0x124..+0x144) */
static float s_bq5_b[3];        /* +0x124..+0x12C */
static float s_bq5_x[3];        /* +0x130..+0x138 */
static float s_bq5_y[3];        /* +0x13C..+0x144 */

/* Stage 8: Fixed post-clip biquad 6 (AMP_RAM+0x148..+0x168) */
static float s_bq6_b[3];        /* +0x148..+0x150 */
static float s_bq6_x[3];        /* +0x154..+0x15C */
static float s_bq6_y[3];        /* +0x160..+0x168 */

/* Stage 9: Fixed post-clip biquad 7 (AMP_RAM+0x16C..+0x18C) */
static float s_bq7_b[3];        /* +0x16C..+0x174 */
static float s_bq7_x[3];        /* +0x178..+0x180 */
static float s_bq7_y[3];        /* +0x184..+0x18C */

/* Stage 10: Fixed post-clip biquad 8 (AMP_RAM+0x190..+0x1B0) */
static float s_bq8_b[3];        /* +0x190..+0x198 */
static float s_bq8_x[3];        /* +0x19C..+0x1A4 */
static float s_bq8_y[3];        /* +0x1A8..+0x1B0 */

/* Stage 5: 40-tap anti-aliasing FIR delay line (AMP_RAM+0x1B4..+0x250) */
static float s_aa_buf[40];      /* +0x1B4 (160 bytes) */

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

/* sub_00030FE0: coupled Volume + Tone 2nd-order filter coefficients */
static void update_vol_tone_bq(float vol, float tone)
{
    float vt = tone * vol;
    float t2 = tone * tone;

    s_bq2_b[0] = vol * 0.002267574f + vt;
    s_bq2_b[1] = -2.0f * tone * vol;
    s_bq2_b[2] = vt - vol * 0.002267574f;

    s_bq2_a[0] = (tone * 1.020408f + vol * 0.002834467f + vt - t2) + 0.002900026f;
    s_bq2_a[1] = (2.0f * t2 - 2.0f * vt - 2.0f * tone) + 0.0001311182f;
    s_bq2_a[2] = (tone * 0.9795918f - vol * 0.002834467f + vt - t2) - 0.002768908f;
}

static float biquad_norm_step(float in, const float b[3], const float a[2], float x[3], float y[3])
{
    x[0] = in;
    float out = b[0] * in + b[1] * x[1] + b[2] * x[2]
                - a[0] * y[1] - a[1] * y[2];
    y[0] = out;
    x[2] = x[1];
    x[1] = in;
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float clip_tube_exp(float x)
{
    if (x > 0.0f) {
        return (1.0f - expf(-50.0f * x)) * 0.05f;
    } else {
        return (1.0f - expf(50.0f * x)) * (-0.05f);
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Tweed_Prince_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur  = (float)knob[0] * d255;
    s_tone_cur = (float)knob[1] * d255;
    s_out_cur  = (float)knob[2] * d255;

    s_unused_one = 1.0f;
    s_os_x_prev  = 0.0f;
    s_os_x_cur   = 0.0f;

    /* Fixed pre-EQ biquad 0 */
    s_bq0_b[0] =  0.756456f;
    s_bq0_b[1] = -1.384684f;
    s_bq0_b[2] =  0.6282426f;
    s_bq0_a[0] = -1.829371f;
    s_bq0_a[1] =  0.8293945f;

    /* Fixed pre-EQ biquad 1 */
    s_bq1_b[0] =  1.384684f;
    s_bq1_b[1] =  1.039844f;
    s_bq1_b[2] =  0.068553f;
    s_bq1_a[0] =  0.6648962f;
    s_bq1_a[1] =  0.0033078f;

    /* Coupled Volume + Tone biquad 2 */
    update_vol_tone_bq(s_vol_cur, s_tone_cur);

    /* Fixed pre-clipping biquad 3 */
    s_bq3_b[0] =  2.276608f;
    s_bq3_b[1] = -4.152267f;
    s_bq3_b[2] =  1.875738f;
    s_bq3_a[0] = -1.818082f;
    s_bq3_a[1] =  0.8191247f;

    /* Fixed post-clipping biquads 4..8 */
    s_bq4_b[0] =  0.5913554f;
    s_bq4_b[1] = -1.176791f;
    s_bq4_b[2] =  0.5855628f;
    s_bq4_a[0] = -1.995813f;
    s_bq4_a[1] =  0.9960305f;

    s_bq5_b[0] =  0.605462f;
    s_bq5_b[1] = -1.176791f;
    s_bq5_b[2] =  0.5733056f;
    s_bq5_a[0] = -1.741111f;
    s_bq5_a[1] =  0.7482538f;

    s_bq6_b[0] =  0.6943142f;
    s_bq6_b[1] = -1.176791f;
    s_bq6_b[2] =  0.4837825f;
    s_bq6_a[0] = -1.89332f;
    s_bq6_a[1] =  0.8968846f;

    s_bq7_b[0] =  1.176791f;
    s_bq7_b[1] =  0.7960842f;
    s_bq7_b[2] =  0.0410053f;
    s_bq7_a[0] =  0.6752984f;
    s_bq7_a[1] =  0.0551797f;

    s_bq8_b[0] =  1.176791f;
    s_bq8_b[1] =  0.8878797f;
    s_bq8_b[2] =  0.233522f;
    s_bq8_a[0] =  1.266886f;
    s_bq8_a[1] =  0.5781204f;

    /* Clear all filter state histories and 40-tap FIR delay line */
    memset(s_bq0_x, 0, sizeof(s_bq0_x));
    memset(s_bq0_y, 0, sizeof(s_bq0_y));
    memset(s_bq1_x, 0, sizeof(s_bq1_x));
    memset(s_bq1_y, 0, sizeof(s_bq1_y));
    memset(s_bq2_x, 0, sizeof(s_bq2_x));
    memset(s_bq2_y, 0, sizeof(s_bq2_y));
    memset(s_bq3_x, 0, sizeof(s_bq3_x));
    memset(s_bq3_y, 0, sizeof(s_bq3_y));
    memset(s_bq4_x, 0, sizeof(s_bq4_x));
    memset(s_bq4_y, 0, sizeof(s_bq4_y));
    memset(s_bq5_x, 0, sizeof(s_bq5_x));
    memset(s_bq5_y, 0, sizeof(s_bq5_y));
    memset(s_bq6_x, 0, sizeof(s_bq6_x));
    memset(s_bq6_y, 0, sizeof(s_bq6_y));
    memset(s_bq7_x, 0, sizeof(s_bq7_x));
    memset(s_bq7_y, 0, sizeof(s_bq7_y));
    memset(s_bq8_x, 0, sizeof(s_bq8_x));
    memset(s_bq8_y, 0, sizeof(s_bq8_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));
}

void Tweed_Prince_process(float *data,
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

    s_vol_target  = (float)knob[0] * d255;
    s_tone_target = (float)knob[1] * d255;
    s_out_target  = (float)knob[2] * d255;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Per-sample linear parameter smoothing (0.0005/sample) */
        s_tone_cur = ramp_param(s_tone_cur, s_tone_target, 0.0005f);
        s_out_cur  = ramp_param(s_out_cur,  s_out_target,  0.0005f);

        if (s_vol_cur != s_vol_target || s_tone_cur != s_tone_target) {
            s_vol_cur = ramp_param(s_vol_cur, s_vol_target, 0.0005f);
            update_vol_tone_bq(s_vol_cur, s_tone_cur);
        }

        /* Stage 1-2: Input attenuation (*0.25) and fixed pre-EQ biquads 0 & 1 */
        float x_in = data[i] * 0.25f;
        float y0 = biquad_norm_step(x_in, s_bq0_b, s_bq0_a, s_bq0_x, s_bq0_y);
        float y1 = biquad_norm_step(y0,   s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);

        /* Stage 3: Coupled Volume/Tone 2nd-order IIR (unnormalized) */
        s_bq2_x[0] = y1;
        float y2 = (s_bq2_b[0] * y1
                    + s_bq2_b[1] * s_bq2_x[1]
                    + s_bq2_b[2] * s_bq2_x[2]
                    - s_bq2_a[1] * s_bq2_y[1]
                    - s_bq2_a[2] * s_bq2_y[2]) / s_bq2_a[0];
        s_bq2_y[0] = y2;
        s_bq2_x[2] = s_bq2_x[1];
        s_bq2_x[1] = y1;
        s_bq2_y[2] = s_bq2_y[1];
        s_bq2_y[1] = y2;

        /* Stage 4: Fixed pre-clipping biquad 3 + nonlinear drive scaling */
        float y3 = biquad_norm_step(y2, s_bq3_b, s_bq3_a, s_bq3_x, s_bq3_y);
        s_os_x_cur = y3 * 5.0f * s_vol_cur * s_vol_cur * 0.6f;

        /* Stage 5: 4x linear-interpolated oversampling + clipper + 40-tap AA FIR */
        float x0 = s_os_x_prev;
        float dx = (s_os_x_cur - x0) / 3.0f;
        float u0 = x0;
        float u1 = x0 + dx;
        float u2 = x0 + dx * 2.0f;
        float u3 = x0 + dx * 3.0f;

        float c0 = clip_tube_exp(u0);
        float c1 = clip_tube_exp(u1);
        float c2 = clip_tube_exp(u2);
        float c3 = clip_tube_exp(u3);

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

        /* Stages 6-10: Fixed post-clipping voicing biquads 4..8 */
        float y4 = biquad_norm_step(dec, s_bq4_b, s_bq4_a, s_bq4_x, s_bq4_y);
        float y5 = biquad_norm_step(y4,  s_bq5_b, s_bq5_a, s_bq5_x, s_bq5_y);
        float y6 = biquad_norm_step(y5,  s_bq6_b, s_bq6_a, s_bq6_x, s_bq6_y);
        float y7 = biquad_norm_step(y6,  s_bq7_b, s_bq7_a, s_bq7_x, s_bq7_y);
        float y8 = biquad_norm_step(y7,  s_bq8_b, s_bq8_a, s_bq8_x, s_bq8_y);

        /* Output makeup gain & level, dual-mono write */
        float out = y8 * s_out_cur * 448.0f * 0.88f * 0.8f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
