/*
 * Decompiled Ampero Mini DSP Effect: Screamood (internal: Screamood)
 * Primary slot: FX1[23] (6696 bytes)  |  Also in: FX2_DRV[2]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: unused
 * Entry points: Screamood_init @ 0x0002411D, Screamood_process @ 0x00024441
 *
 * Architecture:
 *   Modified Tube Screamer overdrive with switchable Fat and Air modes (mono input,
 *   dual-mono output):
 *     - Gain & Fat-dependent 2nd-order pre-clipping mid-hump biquad (unity DC gain;
 *       Fat=0 matches TS-9 ~720 Hz hump, Fat!=0 lowers/widens the hump)
 *     - 4x linearly-interpolated oversampled symmetric exponential diode clipper
 *       with gain-dependent ceiling/hardness and 2.0% linear parallel blend
 *     - 40-tap FIR 4x anti-aliasing decimation filter (coeffAntiAliasing4x15k)
 *     - Non-inverting op-amp clean blend (+0.5x dry input)
 *     - Tone-dependent quadratic-parameterized 2nd-order active tone filter
 *     - Switchable Air presence/treble biquad (knob[4] != 0)
 *     - Output volume scaling (1.65x * Volume)
 *     - Two post-EQ voicing biquads + 13 kHz 2nd-order Butterworth output LPF
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x18C0: 1.0f / 255.0f */
static const float kScreamoodInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00, 484 bytes)
 * ============================================================================ */

static float s_clip_in_cur;      /* FX1_RAM+0x000: current clipper input sample */
static float s_clip_in_prev;     /* FX1_RAM+0x004: previous clipper input sample */
static float s_gain_target;      /* FX1_RAM+0x008: target Gain (pow2_5[knob[0]]) */
static float s_gain_cur;         /* FX1_RAM+0x00C: active Gain (cached for lazy update) */
static float s_tone_target;      /* FX1_RAM+0x010: target Tone (knob[1] / 255) */
static float s_tone_cur;         /* FX1_RAM+0x014: active Tone (cached for lazy update) */
static float s_vol_target;       /* FX1_RAM+0x018: target Volume (knob[2] / 255) */
static float s_vol_cur;          /* FX1_RAM+0x01C: per-block slewed Volume */
static float s_fat_target;       /* FX1_RAM+0x020: target Fat switch ((float)knob[3]) */
static float s_fat_cur;          /* FX1_RAM+0x024: active Fat switch (cached for lazy update) */
static float s_air_target;       /* FX1_RAM+0x028: active Air switch ((float)knob[4]) */
static float s_air_init;         /* FX1_RAM+0x02C: init Air switch value */

static float s_air_a[2];         /* FX1_RAM+0x030..0x034: Air biquad a1, a2 */
static float s_post_eq1_a[2];    /* FX1_RAM+0x038..0x03C: post-EQ biquad 1 a1, a2 */
static float s_post_eq2_a[2];    /* FX1_RAM+0x040..0x044: post-EQ biquad 2 a1, a2 */

static float s_drive_b[3];       /* FX1_RAM+0x048..0x050: drive stage b0..b2 */
static float s_drive_a[3];       /* FX1_RAM+0x054..0x05C: drive stage a0..a2 (unnormalized) */
static float s_drive_x[3];       /* FX1_RAM+0x060..0x068: drive stage x[0..2] */
static float s_drive_y[3];       /* FX1_RAM+0x06C..0x074: drive stage y[0..2] */

static float s_tone_b[3];        /* FX1_RAM+0x078..0x080: tone stage b0..b2 */
static float s_tone_a[3];        /* FX1_RAM+0x084..0x08C: tone stage a0..a2 (unnormalized) */
static float s_tone_x[3];        /* FX1_RAM+0x090..0x098: tone stage x[0..2] */
static float s_tone_y[3];        /* FX1_RAM+0x09C..0x0A4: tone stage y[0..2] */

static float s_air_b[3];         /* FX1_RAM+0x0A8..0x0B0: Air biquad b0..b2 */
static float s_air_x[3];         /* FX1_RAM+0x0B4..0x0BC: Air biquad x[0..2] */
static float s_air_y[3];         /* FX1_RAM+0x0C0..0x0C8: Air biquad y[0..2] */

static float s_post_eq1_b[3];    /* FX1_RAM+0x0CC..0x0D4: post-EQ biquad 1 b0..b2 */
static float s_post_eq1_x[3];    /* FX1_RAM+0x0D8..0x0E0: post-EQ biquad 1 x[0..2] */
static float s_post_eq1_y[3];    /* FX1_RAM+0x0E4..0x0EC: post-EQ biquad 1 y[0..2] */

static float s_post_eq2_b[3];    /* FX1_RAM+0x0F0..0x0F8: post-EQ biquad 2 b0..b2 */
static float s_post_eq2_x[3];    /* FX1_RAM+0x0FC..0x104: post-EQ biquad 2 x[0..2] */
static float s_post_eq2_y[3];    /* FX1_RAM+0x108..0x110: post-EQ biquad 2 y[0..2] */

static float s_out_lpf_b[3];     /* FX1_RAM+0x114..0x11C: 13 kHz Butterworth LPF b0..b2 */
static float s_out_lpf_a[3];     /* FX1_RAM+0x120..0x128: 13 kHz Butterworth LPF a0..a2 */
static float s_out_lpf_x[3];     /* FX1_RAM+0x12C..0x134: output LPF x[0..2] */
static float s_out_lpf_y[3];     /* FX1_RAM+0x138..0x140: output LPF y[0..2] */

static float s_aa_buf[40];       /* FX1_RAM+0x144..0x1E3: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

/* sub_00024B74: Update pre-clipping mid-hump drive biquad for Gain and Fat */
static void screamood_update_drive_coeffs(float g, float fat)
{
    s_drive_a[0] = g + 0.5466223f;

    if (fat == 0.0f) {
        float b1 = 0.1506277f - g * 1.90236f;
        s_drive_b[0] = 5.135709f + g * 45.99104f;
        s_drive_b[1] = b1;
        s_drive_b[2] = -4.898255f - g * 44.08868f;
        s_drive_a[1] = b1;
        s_drive_a[2] = g * 0.9023599f - 0.3091686f;
    } else {
        float b1 = 0.1782487f - g * 1.95289f;
        s_drive_b[0] = 5.257604f + g * 47.18609f;
        s_drive_b[1] = b1;
        s_drive_b[2] = -5.037463f - g * 45.2332f;
        s_drive_a[1] = b1;
        s_drive_a[2] = g * 0.9528902f - 0.3264814f;
    }
}

static void screamood_update_tone_coeffs(float t)
{
    float t2 = t * t;

    s_tone_b[0] = t2 * 0.04877097f  - t * 0.05120952f - 0.0006621532f;
    s_tone_b[1] = -0.0002513449f;
    s_tone_b[2] = t2 * (-0.04877097f) + t * 0.05120952f + 0.0004108082f;

    s_tone_a[0] = t2 - t * 0.9975615f - 0.01601534f;
    s_tone_a[1] = t2 * (-1.892704f)  + t * 1.892704f  + 0.02054326f;
    s_tone_a[2] = t2 * 0.8927039f    - t * 0.8951424f - 0.005080885f;
}

static float screamood_biquad_norm(float x,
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

static float screamood_biquad_unnorm(float x,
                                     const float b[3],
                                     const float a[3],
                                     float x_hist[3],
                                     float y_hist[3])
{
    x_hist[0] = x;
    float num = b[0] * x
              + b[1] * x_hist[1]
              + b[2] * x_hist[2]
              - a[1] * y_hist[1]
              - a[2] * y_hist[2];
    float y = num / a[0];
    y_hist[0] = y;

    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float screamood_clip(float u, float ceiling, float hardness)
{
    float sat;
    if (u > 0.0f) {
        sat = ceiling * (1.0f - expf(-u * hardness));
    } else {
        sat = -ceiling * (1.0f - expf(u * hardness));
    }
    return 0.01200002f * u + 0.988f * sat;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Screamood_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = pow2_5[knob[0]];
    s_tone_cur = (float)knob[1] * kScreamoodInv255;
    s_vol_cur  = (float)knob[2] * kScreamoodInv255;
    s_fat_cur  = (float)knob[3];
    s_air_init = (float)knob[4];

    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_air_x, 0, sizeof(s_air_x));
    memset(s_air_y, 0, sizeof(s_air_y));
    memset(s_post_eq1_x, 0, sizeof(s_post_eq1_x));
    memset(s_post_eq1_y, 0, sizeof(s_post_eq1_y));
    memset(s_post_eq2_x, 0, sizeof(s_post_eq2_x));
    memset(s_post_eq2_y, 0, sizeof(s_post_eq2_y));
    memset(s_out_lpf_x, 0, sizeof(s_out_lpf_x));
    memset(s_out_lpf_y, 0, sizeof(s_out_lpf_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    screamood_update_drive_coeffs(s_gain_cur, s_fat_cur);
    screamood_update_tone_coeffs(s_tone_cur);

    /* Air presence/treble biquad */
    s_air_b[0] = 1.1197f;
    s_air_b[1] = -1.0746f;
    s_air_b[2] = 0.3003f;
    s_air_a[0] = -1.0746f;
    s_air_a[1] = 0.4199f;

    /* Post-EQ biquad 1 */
    s_post_eq1_b[0] = 0.5413983f;
    s_post_eq1_b[1] = 0.2268203f;
    s_post_eq1_b[2] = 0.0463385f;
    s_post_eq1_a[0] = 0.8085755f;
    s_post_eq1_a[1] = 0.3888423f;

    /* Post-EQ biquad 2 */
    s_post_eq2_b[0] = 3.634734f;
    s_post_eq2_b[1] = 1.874981f;
    s_post_eq2_b[2] = 0.2124392f;
    s_post_eq2_a[0] = 0.9645239f;
    s_post_eq2_a[1] = 0.1237716f;

    /* 13 kHz 2nd-order Butterworth output LPF (w0 = 1.852186 rad/sample) */
    const float w0 = 1.852186f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);

    s_out_lpf_b[0] = (1.0f - cos_w0) * 0.5f;
    s_out_lpf_b[1] = 1.0f - cos_w0;
    s_out_lpf_b[2] = s_out_lpf_b[0];
    s_out_lpf_a[0] = 1.0f + alpha;
    s_out_lpf_a[1] = -2.0f * cos_w0;
    s_out_lpf_a[2] = 1.0f - alpha;
}

void Screamood_process(float *data,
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

    s_gain_target = pow2_5[knob[0]];
    s_tone_target = (float)knob[1] * kScreamoodInv255;
    s_vol_target  = (float)knob[2] * kScreamoodInv255;
    s_fat_target  = (float)knob[3];
    s_air_target  = (float)knob[4];

    /* Per-block Volume slew (+-0.005f) */
    if (s_vol_cur != s_vol_target) {
        if (s_vol_target > s_vol_cur) {
            s_vol_cur += 0.005f;
            if (s_vol_cur > s_vol_target) {
                s_vol_cur = s_vol_target;
            }
        } else {
            s_vol_cur -= 0.005f;
            if (s_vol_cur < s_vol_target) {
                s_vol_cur = s_vol_target;
            }
        }
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float in_sample = data[i];

        if (s_gain_cur != s_gain_target || s_fat_cur != s_fat_target) {
            s_gain_cur = s_gain_target;
            s_fat_cur = s_fat_target;
            screamood_update_drive_coeffs(s_gain_cur, s_fat_cur);
        }

        if (s_tone_cur != s_tone_target) {
            s_tone_cur = s_tone_target;
            screamood_update_tone_coeffs(s_tone_cur);
        }

        /* Pre-clipping drive mid-hump filter */
        float y_drive = screamood_biquad_unnorm(in_sample, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
        s_clip_in_cur = y_drive;

        /* 4x linear upsampling + symmetric exponential diode clipper */
        float x0 = s_clip_in_prev;
        float step = (y_drive - x0) / 3.0f;
        float ceiling = 0.42f - s_gain_cur * 0.13f;
        float hardness = 2.5f + s_gain_cur * 0.5f;

        float c0 = screamood_clip(x0, ceiling, hardness);
        float c1 = screamood_clip(x0 + step, ceiling, hardness);
        float c2 = screamood_clip(x0 + step * 2.0f, ceiling, hardness);
        float c3 = screamood_clip(x0 + step * 3.0f, ceiling, hardness);

        /* 40-tap 4x FIR decimation */
        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float y_clip = 0.0f;
        for (int k = 39; k >= 0; k--) {
            y_clip += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }

        /* Clean op-amp blend (+0.5x dry input) */
        float y_blend = y_clip + in_sample * 0.5f;
        s_clip_in_prev = s_clip_in_cur;

        /* Active Tone biquad */
        float y_tone = screamood_biquad_unnorm(y_blend, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Switchable Air presence biquad */
        float y_air = y_tone;
        if (s_air_target != 0.0f) {
            y_air = screamood_biquad_norm(y_tone, s_air_b, s_air_a, s_air_x, s_air_y);
        }

        /* Volume scaling + post-EQ voicing + 13 kHz output LPF */
        float y_vol = y_air * 1.65f * s_vol_cur;
        float y_eq1 = screamood_biquad_norm(y_vol, s_post_eq1_b, s_post_eq1_a, s_post_eq1_x, s_post_eq1_y);
        float y_eq2 = screamood_biquad_norm(y_eq1, s_post_eq2_b, s_post_eq2_a, s_post_eq2_x, s_post_eq2_y);
        float out   = screamood_biquad_unnorm(y_eq2, s_out_lpf_b, s_out_lpf_a, s_out_lpf_x, s_out_lpf_y);

        data[i] = out;
        data[i + 1] = out;
    }
}
