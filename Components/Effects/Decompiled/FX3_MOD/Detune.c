/*
 * Decompiled Ampero Mini DSP Effect: Detune (internal: Detune)
 * Primary slot: FX3_MOD[4] (10016 bytes)  |  Also in: FX1[41], FX2_DRV[41]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM base: 0x80800000 (FX3_MOD_SDRAM)
 * Entry points: Detune_init @ 0x000416A5, Detune_process @ 0x00041781
 *
 * Architecture:
 *   Time-domain dual-tap OLA micro-pitch-shifter / detuner (+/-50 cents):
 *     - Range knob[0] maps 0..255 -> -0.5..+0.5 semitones, pitch ratio = 2^(semi/12)
 *     - Two 4096-sample SDRAM circular delay buffers (active window 4072 samples,
 *       guard band 12 samples at each end) with 180-degree offset fractional taps
 *     - Cosine crossfade window: w = |cos(pi * (tap0 - 12) / 4072)|,
 *       xfade = (1 - w) * grain0 + w * grain1
 *     - 1st-order smoothing LPF (~10 kHz, b=[0.5347844, 0.5347844], a1=0.06956889)
 *     - Dual-mono output: out = y_lpf * Wet * 0.7f + x_in * Dry
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x25F0: 1.0f / 255.0f */
static const float kDetuneInv255 = 0.003921568859368563f;

#define DETUNE_BUF_SIZE 4096
#define DETUNE_GUARD    12

/* ============================================================================
 * DTCM & SDRAM State
 *   DTCM original base:  FX3_MOD_RAM   = 0x2001E000
 *   SDRAM original base: FX3_MOD_SDRAM = 0x80800000
 * ============================================================================ */

static int32_t s_buf_size;          /* FX3_MOD_RAM+0x000 (4096) */
static float   s_lpf_a1;            /* FX3_MOD_RAM+0x004 (0.06956889f) */
static float   s_range_target;      /* FX3_MOD_RAM+0x008 */
static float   s_range_cur;         /* FX3_MOD_RAM+0x00C */
static float   s_wet_target;        /* FX3_MOD_RAM+0x010 */
static float   s_wet_cur;           /* FX3_MOD_RAM+0x014 */
static float   s_dry_target;        /* FX3_MOD_RAM+0x018 */
static float   s_dry_cur;           /* FX3_MOD_RAM+0x01C */
static float   s_lpf_b[2];          /* FX3_MOD_RAM+0x020..0x024 (0.5347844f, 0.5347844f) */
static float   s_delay_tap[2];      /* FX3_MOD_RAM+0x028..0x02C */
static int32_t s_w_idx[2];          /* FX3_MOD_RAM+0x030..0x034 */
static int32_t s_r_idx[2];          /* FX3_MOD_RAM+0x038..0x03C */
static float   s_lpf_x[2][2];       /* FX3_MOD_RAM+0x040..0x04F */
static float   s_lpf_y[2][2];       /* FX3_MOD_RAM+0x050..0x05F */

static float   s_sdram_buf_0[DETUNE_BUF_SIZE]; /* FX3_MOD_SDRAM+0x0000..0x3FFF */
static float   s_sdram_buf_1[DETUNE_BUF_SIZE]; /* FX3_MOD_SDRAM+0x4000..0x7FFF */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float detune_slew_frame(float cur, float target)
{
    if (cur == target) {
        return cur;
    }
    if (target > cur) {
        cur += 0.001f;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= 0.001f;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

static float detune_wrap_tap(float tap, float span, float max_tap)
{
    while (tap > max_tap) {
        tap -= span;
    }
    while (tap < (float)DETUNE_GUARD) {
        tap += span;
    }
    return tap;
}

static float detune_delay_rw(float *buf, int32_t *w_idx, int32_t *r_idx,
                             float sample, float delay_samples, int32_t buf_size)
{
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    buf[*w_idx] = sample;
    (*w_idx)++;
    int32_t w_cur = *w_idx;
    int32_t rd = w_cur - d_int;
    *r_idx = rd;

    if (rd < 0) {
        rd += buf_size;
        *r_idx = rd;
    }
    if (w_cur > buf_size - 1) {
        *w_idx = 0;
    }

    int32_t idx_a = *r_idx;
    float s_a = buf[idx_a];
    int32_t idx_b = idx_a - 1;
    *r_idx = idx_b;
    if (idx_b < 0) {
        idx_b += buf_size;
        *r_idx = idx_b;
    }
    float s_b = buf[idx_b];

    return s_a * (1.0f - frac) + s_b * frac;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Detune_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_range_cur = (float)knob[0] * kDetuneInv255;
    s_wet_cur   = (float)knob[1] * kDetuneInv255;
    s_dry_cur   = (float)knob[2] * kDetuneInv255;

    s_lpf_b[0] = 0.5347844f;
    s_lpf_b[1] = 0.5347844f;
    s_lpf_a1   = 0.06956889f;

    memset(s_lpf_x, 0, sizeof(s_lpf_x));
    memset(s_lpf_y, 0, sizeof(s_lpf_y));

    s_buf_size     = DETUNE_BUF_SIZE;
    s_w_idx[0]     = 0;
    s_w_idx[1]     = 0;
    s_r_idx[0]     = 0;
    s_r_idx[1]     = 0;
    s_delay_tap[0] = 0.0f;
    s_delay_tap[1] = 0.0f;

    memset(s_sdram_buf_0, 0, sizeof(s_sdram_buf_0));
    memset(s_sdram_buf_1, 0, sizeof(s_sdram_buf_1));
}

void Detune_process(float *data,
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

    float range_target = (float)knob[0] * kDetuneInv255;
    float wet_target   = (float)knob[1] * kDetuneInv255;
    float dry_target   = (float)knob[2] * kDetuneInv255;

    s_range_target = range_target;
    s_wet_target   = wet_target;
    s_dry_target   = dry_target;

    s_range_cur = detune_slew_frame(s_range_cur, range_target);
    s_wet_cur   = detune_slew_frame(s_wet_cur, wet_target);
    s_dry_cur   = detune_slew_frame(s_dry_cur, dry_target);

    if (frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        int32_t buf_size = s_buf_size;
        float span = (float)(buf_size - 24); /* 4072.0f */
        float half_span = span * 0.5f;       /* 2036.0f */
        float x_in = data[i];

        float semitones = s_range_cur - 0.5f;
        float ratio = (float)pow(2.0, (double)(semitones / 12.0f));

        float tap_inc = 0.0f;
        if (ratio != 1.0f) {
            tap_inc = 1.0f - ratio;
        } else {
            s_delay_tap[0] = half_span + 12.0f;
        }

        float max_tap = (float)(buf_size - 12); /* 4084.0f */
        float tap0 = detune_wrap_tap(s_delay_tap[0] + tap_inc, span, max_tap);
        s_delay_tap[0] = tap0;

        float tap1 = detune_wrap_tap(tap0 + half_span, span, max_tap);
        s_delay_tap[1] = tap1;

        /* Dual-grain fractional delay read/write in SDRAM buffers */
        float grain0 = detune_delay_rw(s_sdram_buf_0, &s_w_idx[0], &s_r_idx[0],
                                       x_in, tap0, buf_size);
        float grain1 = detune_delay_rw(s_sdram_buf_1, &s_w_idx[1], &s_r_idx[1],
                                       x_in, tap1, buf_size);

        /* Cosine crossfade window: |cos(pi * (tap0 - 12) / span)| */
        float angle = ((tap0 - 12.0f) * 6.283185f) / (span * 2.0f);
        float w = fabsf(cosf(angle));
        float xfade = (1.0f - w) * grain0 + w * grain1;

        /* 1st-order smoothing LPF (~10 kHz) */
        s_lpf_x[0][0] = xfade;
        float y_lpf = s_lpf_b[0] * xfade
                    + s_lpf_b[1] * s_lpf_x[0][1]
                    - s_lpf_a1 * s_lpf_y[0][1];
        s_lpf_y[0][0] = y_lpf;
        s_lpf_x[0][1] = xfade;
        s_lpf_y[0][1] = y_lpf;

        float out = y_lpf * s_wet_cur * 0.7f + x_in * s_dry_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
