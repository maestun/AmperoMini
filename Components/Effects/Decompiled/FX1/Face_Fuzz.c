/*
 * Decompiled Ampero Mini DSP Effect: Face Fuzz (internal: FaceFuzz)
 * Primary slot: FX1[26] (2760 bytes) | Also in: FX2_DRV[5]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Face_Fuzz_init @ 0x00023959, Face_Fuzz_process @ 0x00023A8D
 *
 * Knobs (2):
 *   knob[0] = Fuzz   (0..255 -> B25[knob[0]], ramped +-0.005/frame)
 *   knob[1] = Volume (0..255 -> B25[knob[1]], ramped +-0.005/frame)
 *
 * Architecture (Dallas Arbiter Fuzz Face-style germanium fuzz):
 *   Mono-in (L) -> * 400.0 -> 1st-order LPF (~480 Hz) -> * Fuzz
 *   -> 2nd-order pre-clip smoothing biquad
 *   -> 2x linear-interpolated oversampled symmetric hard clipper [-1.0, +1.0]
 *   + cascaded 2-stage 4-tap boxcar decimation filter ((1+z^-1+z^-2+z^-3)/4)^2
 *   -> 1st-order post-clip DC-blocking / attenuation HPF (~19 Hz, *0.0764)
 *   -> * 4.0 * Volume -> dual-mono out (L/R).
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

/* 1st-order IIR feedback coefficients (FX1_RAM+0x2C..+0x30) */
static float s_lpf1_a1;         /* +0x2C: -0.9335938f */
static float s_hpf_a1;          /* +0x30: -0.9973145f */

/* Smoothed parameters (FX1_RAM+0x34..+0x40) */
static float s_fuzz_target;     /* +0x34 */
static float s_fuzz_cur;        /* +0x38 */
static float s_vol_target;      /* +0x3C */
static float s_vol_cur;         /* +0x40 */

/* Oversampler scratch & decimated output pair (FX1_RAM+0x44..+0x50) */
static float s_os_x_cur_dup;    /* +0x44 */
static float s_os_u1_dup;       /* +0x48 */
static float s_dec_out[2];      /* +0x4C..+0x50: { b0, b1 } */

/* Stage 1: 1st-order input LPF (FX1_RAM+0x54..+0x68) */
static float s_lpf1_b[2];       /* +0x54..+0x58: { 0.03320312f, 0.03320312f } */
static float s_lpf1_x[2];       /* +0x5C..+0x60 */
static float s_lpf1_y[2];       /* +0x64..+0x68 */

/* Stage 2 denominator & Stage 4 HPF (FX1_RAM+0x6C..+0x88) */
static float s_bq_a[2];         /* +0x6C..+0x70: { 0.5683594f, 0.2294922f } */
static float s_hpf_b[2];        /* +0x74..+0x78: { 0.07641602f, -0.07641602f } */
static float s_hpf_x[2];        /* +0x7C..+0x80 */
static float s_hpf_y[2];        /* +0x84..+0x88 */

/* Stage 2: 2nd-order pre-clip biquad (FX1_RAM+0x8C..+0xAC) */
static float s_bq_b[3];         /* +0x8C..+0x94: { 0.4492188f, 0.8994141f, 0.4492188f } */
static float s_bq_x[3];         /* +0x98..+0xA0 */
static float s_bq_y[3];         /* +0xA4..+0xAC */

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

void Face_Fuzz_init(uint16_t *knob, uint16_t *tapTempo)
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

    memset(s_lpf1_x, 0, sizeof(s_lpf1_x));
    memset(s_lpf1_y, 0, sizeof(s_lpf1_y));
    memset(s_hpf_x,  0, sizeof(s_hpf_x));
    memset(s_hpf_y,  0, sizeof(s_hpf_y));
    memset(s_bq_x,   0, sizeof(s_bq_x));
    memset(s_bq_y,   0, sizeof(s_bq_y));

    s_lpf1_b[0] =  0.03320312f;
    s_lpf1_b[1] =  0.03320312f;
    s_lpf1_a1   = -0.9335938f;

    s_bq_b[0] = 0.4492188f;
    s_bq_b[1] = 0.8994141f;
    s_bq_b[2] = 0.4492188f;
    s_bq_a[0] = 0.5683594f;
    s_bq_a[1] = 0.2294922f;

    s_hpf_b[0] =  0.07641602f;
    s_hpf_b[1] = -0.07641602f;
    s_hpf_a1   = -0.9973145f;
}

void Face_Fuzz_process(float *data,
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

        /* Stage 1: Input gain (*400.0) & 1st-order LPF */
        float x_in = data[i] * 400.0f;
        s_lpf1_x[0] = x_in;
        float y1 = s_lpf1_b[0] * x_in + s_lpf1_b[1] * s_lpf1_x[1]
                   - s_lpf1_a1 * s_lpf1_y[1];
        s_lpf1_y[0] = y1;
        s_lpf1_x[1] = x_in;
        s_lpf1_y[1] = y1;

        /* Stage 2: Fuzz gain & 2nd-order pre-clip biquad */
        float x_bq = y1 * s_fuzz_cur;
        s_bq_x[0] = x_bq;
        float y2 = s_bq_b[0] * x_bq + s_bq_b[1] * s_bq_x[1] + s_bq_b[2] * s_bq_x[2]
                   - s_bq_a[0] * s_bq_y[1] - s_bq_a[1] * s_bq_y[2];
        s_bq_y[0] = y2;
        s_bq_x[2] = s_bq_x[1];
        s_bq_x[1] = x_bq;
        s_bq_y[2] = s_bq_y[1];
        s_bq_y[1] = y2;

        /* Stage 3: 2x linear-interpolated oversampling + [-1, +1] clipper + 2-stage 4-tap boxcar */
        float u0_raw = s_os_x_prev;
        float u1_raw = u0_raw + 0.5f * (y2 - u0_raw);
        s_os_x_cur_dup = u0_raw;
        s_os_u1_dup    = u1_raw;
        s_os_x_prev    = y2;

        float u0 = clamp_f(u0_raw, -1.0f, 1.0f);
        float u1 = clamp_f(u1_raw, -1.0f, 1.0f);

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

        /* Stage 4: Post-clip 1st-order HPF */
        s_hpf_x[0] = b0;
        float y4 = s_hpf_b[0] * b0 + s_hpf_b[1] * s_hpf_x[1]
                   - s_hpf_a1 * s_hpf_y[1];
        s_hpf_y[0] = y4;
        s_hpf_x[1] = b0;
        s_hpf_y[1] = y4;

        /* Stage 5: Output gain (*4.0) & Volume, dual-mono write */
        float out = y4 * 4.0f * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
