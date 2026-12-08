/*
 * Decompiled Ampero Mini DSP Effect: Bend Fuzz (internal: BendFuzz)
 * Primary slot: FX1[27] (2640 bytes) | Also in: FX2_DRV[6]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Bend_Fuzz_init @ 0x00023959, Bend_Fuzz_process @ 0x00023A71
 *
 * Knobs (2):
 *   knob[0] = Fuzz   (0..255 -> B25[knob[0]], ramped +-0.005/frame)
 *   knob[1] = Volume (0..255 -> B25[knob[1]], ramped +-0.005/frame)
 *
 * Architecture (Sola Sound Tone Bender-style fuzz):
 *   Mono-in (L) -> * 50.0 -> 1st-order treble-emphasis HPF (+9.5 dB shelf)
 *   -> * Fuzz -> 2x linear-interpolated oversampled hard clipper [-0.6, +0.6]
 *   + cascaded 2-stage 4-tap boxcar decimation filter ((1+z^-1+z^-2+z^-3)/4)^2
 *   -> 2nd-order post-clip voicing biquad
 *   -> * 3.0 * Volume -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* 2x oversampler & cascaded 4-tap boxcar decimation state (FX1_RAM+0x00..+0x28) */
static float s_boxcar_pad0;     /* +0x00 (unused zero slot) */
static float s_os_x_prev;       /* +0x04 */
static float s_clip_hist[4];    /* +0x08..+0x14: { u[n-2], u[n-1], u0, u1 } */
static float s_box1_hist[4];    /* +0x18..+0x24: { a[n-2], a[n-1], a0, a1 } */
static float s_box2_last;       /* +0x28: decimated odd sample b1 */

/* 1st-order HPF feedback coefficient (FX1_RAM+0x2C) */
static float s_hpf1_a1;         /* +0x2C: -0.9995117f */

/* Smoothed parameters (FX1_RAM+0x30..+0x3C) */
static float s_fuzz_target;     /* +0x30 */
static float s_fuzz_cur;        /* +0x34 */
static float s_vol_target;      /* +0x38 */
static float s_vol_cur;         /* +0x3C */

/* Oversampler scratch & decimated output pair (FX1_RAM+0x40..+0x4C) */
static float s_os_x_cur_dup;    /* +0x40 */
static float s_os_u1_dup;       /* +0x44 */
static float s_dec_out[2];      /* +0x48..+0x4C: { b0, b1 } */

/* Stage 1: 1st-order pre-emphasis HPF (FX1_RAM+0x50..+0x64) */
static float s_hpf1_b[2];       /* +0x50..+0x54: { 2.980957f, -2.980469f } */
static float s_hpf1_x[2];       /* +0x58..+0x5C */
static float s_hpf1_y[2];       /* +0x60..+0x64 */

/* Stage 4: 2nd-order post-clip biquad (FX1_RAM+0x68..+0x90) */
static float s_bq_a[2];         /* +0x68..+0x6C: { -1.736328f, 0.7509766f } */
static float s_bq_b[3];         /* +0x70..+0x78: { 0.4335938f, -0.7802734f, 0.3544922f } */
static float s_bq_x[3];         /* +0x7C..+0x84 */
static float s_bq_y[3];         /* +0x88..+0x90 */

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

static float clamp_f(float x, float lo, float hi)
{
    if (x > hi) {
        return hi;
    }
    if (x < lo) {
        return lo;
    }
    return x;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Bend_Fuzz_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_fuzz_cur = B25[knob[0]];
    s_vol_cur  = B25[knob[1]];

    s_boxcar_pad0  = 0.0f;
    s_os_x_prev    = 0.0f;
    memset(s_clip_hist, 0, sizeof(s_clip_hist));
    memset(s_box1_hist, 0, sizeof(s_box1_hist));
    s_box2_last    = 0.0f;

    s_fuzz_target  = 0.0f;
    s_vol_target   = 0.0f;
    s_os_x_cur_dup = 0.0f;
    s_os_u1_dup    = 0.0f;
    s_dec_out[0]   = 0.0f;
    s_dec_out[1]   = 0.0f;

    memset(s_hpf1_x, 0, sizeof(s_hpf1_x));
    memset(s_hpf1_y, 0, sizeof(s_hpf1_y));
    memset(s_bq_x,   0, sizeof(s_bq_x));
    memset(s_bq_y,   0, sizeof(s_bq_y));

    s_hpf1_b[0] =  2.980957f;
    s_hpf1_b[1] = -2.980469f;
    s_hpf1_a1   = -0.9995117f;

    s_bq_b[0] =  0.4335938f;
    s_bq_b[1] = -0.7802734f;
    s_bq_b[2] =  0.3544922f;
    s_bq_a[0] = -1.736328f;
    s_bq_a[1] =  0.7509766f;
}

void Bend_Fuzz_process(float *data,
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

    s_fuzz_target = B25[knob[0]];
    s_vol_target  = B25[knob[1]];

    s_fuzz_cur = ramp_param(s_fuzz_cur, s_fuzz_target, 0.005f);
    s_vol_cur  = ramp_param(s_vol_cur,  s_vol_target,  0.005f);

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Stage 1: Input gain (*50.0) & 1st-order treble-emphasis HPF */
        float x_in = data[i] * 50.0f;
        s_hpf1_x[0] = x_in;
        float y1 = s_hpf1_b[0] * x_in + s_hpf1_b[1] * s_hpf1_x[1]
                   - s_hpf1_a1 * s_hpf1_y[1];
        s_hpf1_y[0] = y1;
        s_hpf1_x[1] = x_in;
        s_hpf1_y[1] = y1;

        /* Stage 2: Fuzz gain */
        float x_clip = y1 * s_fuzz_cur;

        /* Stage 3: 2x linear-interpolated oversampling + [-0.6, +0.6] clipper + 2-stage 4-tap boxcar */
        float u0_raw = s_os_x_prev;
        float u1_raw = u0_raw + 0.5f * (x_clip - u0_raw);
        s_os_x_cur_dup = u0_raw;
        s_os_u1_dup    = u1_raw;
        s_os_x_prev    = x_clip;

        float u0 = clamp_f(u0_raw, -0.6f, 0.6f);
        float u1 = clamp_f(u1_raw, -0.6f, 0.6f);

        float a0 = 0.25f * (s_clip_hist[1] + s_clip_hist[2] + s_clip_hist[3] + u0);
        float a1 = 0.25f * (s_clip_hist[2] + s_clip_hist[3] + u0 + u1);

        float b0 = 0.25f * (s_box1_hist[1] + s_box1_hist[2] + s_box1_hist[3] + a0);
        float b1 = 0.25f * (s_box1_hist[2] + s_box1_hist[3] + a0 + a1);

        s_clip_hist[0] = s_clip_hist[2];
        s_clip_hist[1] = s_clip_hist[3];
        s_clip_hist[2] = u0;
        s_clip_hist[3] = u1;

        s_box1_hist[0] = s_box1_hist[2];
        s_box1_hist[1] = s_box1_hist[3];
        s_box1_hist[2] = a0;
        s_box1_hist[3] = a1;
        s_box2_last    = b1;

        s_dec_out[0] = b0;
        s_dec_out[1] = b1;

        /* Stage 4: Post-clip 2nd-order voicing biquad */
        s_bq_x[0] = b0;
        float y4 = s_bq_b[0] * b0 + s_bq_b[1] * s_bq_x[1] + s_bq_b[2] * s_bq_x[2]
                   - s_bq_a[0] * s_bq_y[1] - s_bq_a[1] * s_bq_y[2];
        s_bq_y[0] = y4;
        s_bq_x[2] = s_bq_x[1];
        s_bq_x[1] = b0;
        s_bq_y[2] = s_bq_y[1];
        s_bq_y[1] = y4;

        /* Stage 5: Output gain (*3.0) & Volume, dual-mono write */
        float out = y4 * 3.0f * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
