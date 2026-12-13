/*
 * Decompiled Ampero Mini DSP Effect: Tweed Lux (internal: TweedLux)
 * Primary slot: AMP[0] (13408 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: None
 * Entry points: Tweed_Lux_init @ 0x00031729, Tweed_Lux_process @ 0x00031A91
 *
 * Knobs (3):
 *   knob[0] = Volume (0..255 -> pow2_5[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Tone   (0..255 -> pow2_5[knob[1]], slewed +-0.0001/sample)
 *   knob[2] = Output (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *
 * Architecture (Fender Tweed Deluxe 5E3-style tube amp model):
 *   Mono-in (L) * 1.1 -> Pre-EQ Biquad 1 -> Pre-EQ Biquad 2
 *   -> Parametric Tone Biquad 3 -> * Volume -> Shaping Biquad 4
 *   -> * 0.5 -> Fixed High-Shelf Biquad 5
 *   -> Envelope Follower (|y5| -> 2nd-order critically damped LPF Biquad 6)
 *   -> 4x Oversampled Env-Modulated Exponential Tube Waveshaper
 *   + 40-tap 15 kHz AA FIR -> * 220.0f * Output -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* Oversampling & smoothed parameter state (AMP_RAM+0x00..+0x1F) */
static float s_os_x_cur;        /* +0x00 */
static float s_os_x_prev;       /* +0x04 */
static float s_vol_target;      /* +0x08 */
static float s_vol_cur;         /* +0x0C */
static float s_tone_target;     /* +0x10 */
static float s_tone_cur;        /* +0x14 */
static float s_out_target;      /* +0x18 */
static float s_out_cur;         /* +0x1C */

/* Fixed biquad denominator coefficients (a0 = 1.0f, AMP_RAM+0x20..+0x44) */
static float s_bq1_a[2];        /* +0x20..+0x24: { -1.079929f, 0.0821246f } */
static float s_bq2_a[2];        /* +0x28..+0x2C: { 0.5455667f, 0.0002494f } */
static float s_bq4_a[2];        /* +0x30..+0x34: { -1.820797f, 0.8228177f } */
static float s_bq5_a[2];        /* +0x38..+0x3C */
static float s_bq6_a[2];        /* +0x40..+0x44 */

/* Stage 1: Fixed input biquad 1 (AMP_RAM+0x48..+0x68) */
static float s_bq1_b[3];        /* +0x48..+0x50: { 7.446925f, -7.592361f, 0.1570642f } */
static float s_bq1_x[3];        /* +0x54..+0x5C */
static float s_bq1_y[3];        /* +0x60..+0x68 */

/* Stage 2: Fixed pre-tone biquad 2 (AMP_RAM+0x6C..+0x8C) */
static float s_bq2_b[3];        /* +0x6C..+0x74: { 7.592361f, 4.413637f, 0.0030392f } */
static float s_bq2_x[3];        /* +0x78..+0x80 */
static float s_bq2_y[3];        /* +0x84..+0x8C */

/* Stage 3: Tone biquad 3, unnormalized a0 (AMP_RAM+0x90..+0xBC) */
static float s_bq3_b[3];        /* +0x90..+0x98 */
static float s_bq3_a[3];        /* +0x9C..+0xA4 */
static float s_bq3_x[3];        /* +0xA8..+0xB0 */
static float s_bq3_y[3];        /* +0xB4..+0xBC */

/* Stage 4: Fixed post-volume biquad 4 (AMP_RAM+0xC0..+0xE0) */
static float s_bq4_b[3];        /* +0xC0..+0xC8: { 0.9334035f, -1.702086f, 0.7691049f } */
static float s_bq4_x[3];        /* +0xCC..+0xD4 */
static float s_bq4_y[3];        /* +0xD8..+0xE0 */

/* Stage 5: Fixed 2 kHz shelf biquad 5 (AMP_RAM+0xE4..+0x104) */
static float s_bq5_b[3];        /* +0xE4..+0xEC */
static float s_bq5_x[3];        /* +0xF0..+0xF8 */
static float s_bq5_y[3];        /* +0xFC..+0x104 */

/* Stage 6: Envelope follower 2nd-order LPF biquad 6 (AMP_RAM+0x108..+0x128) */
static float s_bq6_b[3];        /* +0x108..+0x110 */
static float s_bq6_x[3];        /* +0x114..+0x11C */
static float s_bq6_y[3];        /* +0x120..+0x128 */

/* Stage 7: 40-tap 15 kHz anti-aliasing FIR delay line (AMP_RAM+0x12C..+0x1CB) */
static float s_aa_buf[40];      /* +0x12C (160 bytes) */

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

static float biquad_df1(float x0, const float b[3], const float a[2],
                        float x[3], float y[3])
{
    x[0] = x0;
    float y0 = b[0] * x0 + b[1] * x[1] + b[2] * x[2]
               - a[0] * y[1] - a[1] * y[2];
    y[0] = y0;
    x[2] = x[1];
    x[1] = x0;
    y[2] = y[1];
    y[1] = y0;
    return y0;
}

static float biquad_df1_a0(float x0, const float b[3], const float a[3],
                           float x[3], float y[3])
{
    x[0] = x0;
    float num = b[0] * x0 + b[1] * x[1] + b[2] * x[2]
                - a[1] * y[1] - a[2] * y[2];
    float y0 = num / a[0];
    y[0] = y0;
    x[2] = x[1];
    x[1] = x0;
    y[2] = y[1];
    y[1] = y0;
    return y0;
}

/* Recompute Tone biquad 3 coefficients (matches sub_0003213C & inline update) */
static void update_tone_filter(float t)
{
    const float p = 0.0f;
    float t2 = t * t;

    s_bq3_b[0] = t - p * 0.001194058f - (t * 0.494985f) * p
                 - t2 * 0.494985f + 0.002415193f;
    s_bq3_b[1] = (t * 0.9899699f) * p - t * 1.97994f
                 + t2 * 0.9899699f + 5.415231e-05f;
    s_bq3_b[2] = t * 0.9799398f + p * 0.001194058f - (t * 0.494985f) * p
                 - t2 * 0.494985f - 0.002361041f;

    s_bq3_a[0] = t2 * (-0.494985f) + t * 0.505015f
                 - p * 0.5074032f + 0.5086243f;
    s_bq3_a[1] = t2 * 0.9899699f - t * 0.9899699f
                 + p * 0.9899699f - 0.9899158f;
    s_bq3_a[2] = t2 * (-0.494985f) + t * 0.4849549f
                 - p * 0.4825667f + 0.4813998f;
}

static float waveshape_tweed_lux(float u, float k, float gain, float norm)
{
    float w;
    if (u > 0.0f) {
        w = (1.0f - expf(-k * u)) * gain;
    } else {
        w = -(gain * (1.0f - expf(u * k)));
    }
    return w * norm;
}

static float oversample_4x_tweed_lux(float x_cur, float x_prev, float vol, float env)
{
    float gain = 0.25f - 0.1f * vol;
    float k = 5.0f + 6.0f * env;
    float norm = 1.0f / (1.0f + k * 3.0f);
    if (norm <= 0.04f) {
        norm = 0.04f;
    }

    float dx = (x_cur - x_prev) / 3.0f;
    float u[4] = { x_prev, x_prev + dx, x_prev + dx * 2.0f, x_prev + dx * 3.0f };
    float c[4];

    c[0] = waveshape_tweed_lux(u[0], k, gain, norm);
    c[1] = waveshape_tweed_lux(u[1], k, gain, norm);
    c[2] = waveshape_tweed_lux(u[2], k, gain, norm);
    c[3] = waveshape_tweed_lux(u[3], k, gain, norm);

    memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
    s_aa_buf[3] = c[0];
    s_aa_buf[2] = c[1];
    s_aa_buf[1] = c[2];
    s_aa_buf[0] = c[3];

    float acc = 0.0f;
    for (int k_tap = 39; k_tap >= 0; k_tap--) {
        acc += coeffAntiAliasing4x15k[k_tap] * s_aa_buf[k_tap];
    }
    return acc;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Tweed_Lux_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur  = pow2_5[knob[0]];
    s_tone_cur = pow2_5[knob[1]];
    s_out_cur  = (float)knob[2] * 0.003921569f;

    s_os_x_prev = 0.0f;
    s_os_x_cur  = 0.0f;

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
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Stage 1: Fixed Pre-EQ Biquad 1 */
    s_bq1_b[0] =  7.446925f;
    s_bq1_b[1] = -7.592361f;
    s_bq1_b[2] =  0.1570642f;
    s_bq1_a[0] = -1.079929f;
    s_bq1_a[1] =  0.0821246f;

    /* Stage 2: Fixed Pre-Tone Biquad 2 */
    s_bq2_b[0] =  7.592361f;
    s_bq2_b[1] =  4.413637f;
    s_bq2_b[2] =  0.0030392f;
    s_bq2_a[0] =  0.5455667f;
    s_bq2_a[1] =  0.0002494f;

    /* Stage 3: Tone Biquad 3 */
    update_tone_filter(s_tone_cur);

    /* Stage 4: Fixed Shaping Biquad 4 */
    s_bq4_b[0] =  0.9334035f;
    s_bq4_b[1] = -1.702086f;
    s_bq4_b[2] =  0.7691049f;
    s_bq4_a[0] = -1.820797f;
    s_bq4_a[1] =  0.8228177f;

    /* Stage 5: Fixed 2 kHz Shelf Biquad 5 */
    {
        float g1 = powf(10.0f, 0.65f);
        float g2 = powf(10.0f, 0.0f);
        float w  = 0.2849517f;
        float s_w1 = sinf(w);
        float s_w2 = sinf(w);

        float k1 = 2.0f / (g2 + 1.0f);
        float k2 = 2.0f / (g1 + 1.0f);
        float k3 = 2.0f / (1.0f / g2 + 1.0f);
        float k4 = 2.0f / (1.0f / g1 + 1.0f);

        float d1p = 1.0f + s_w2 * k1;
        float d1m = s_w2 * k1 - 1.0f;
        float n1p = 1.0f + s_w2 * k3;
        float n1m = s_w2 * k3 - 1.0f;

        float d2p = s_w1 + k2;
        float d2m = s_w1 - k2;
        float n2p = s_w1 + k4;
        float n2m = s_w1 - k4;

        float a0 = d2p * d1p;
        float g_out = powf(10.0f, 0.0f);

        s_bq5_b[0] = (n2p * n1m / a0) * g_out;
        s_bq5_b[1] = ((n2p * n1p + n2m * n1m) / a0) * g_out;
        s_bq5_b[2] = (n2m * n1p / a0) * g_out;
        s_bq5_a[0] = (d2p * d1m + d2m * d1p) / a0;
        s_bq5_a[1] = (d2m * d1m) / a0;
    }

    /* Stage 6: 2nd-order critically damped envelope detector LPF */
    {
        float p = (float)exp(-log(9.0) / 2205.0);
        float one_m_p = 1.0f - p;
        s_bq6_b[0] = one_m_p * one_m_p;
        s_bq6_b[1] = 0.0f;
        s_bq6_b[2] = 0.0f;
        s_bq6_a[0] = p * -2.0f;
        s_bq6_a[1] = p * p;
    }
}

void Tweed_Lux_process(float *data,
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

    s_vol_target  = pow2_5[knob[0]];
    s_tone_target = pow2_5[knob[1]];
    s_out_target  = (float)knob[2] * 0.003921569f;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_vol_cur = ramp_param(s_vol_cur, s_vol_target, 0.0001f);
        float tone_prev = s_tone_cur;
        s_tone_cur = ramp_param(s_tone_cur, s_tone_target, 0.0001f);
        s_out_cur  = ramp_param(s_out_cur, s_out_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_tone_cur != tone_prev) {
            update_tone_filter(s_tone_cur);
        }

        float x_in = data[i];

        /* Stage 1: Fixed input biquad 1 */
        float y1 = biquad_df1(x_in * 1.1f, s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);

        /* Stage 2: Fixed pre-tone biquad 2 */
        float y2 = biquad_df1(y1, s_bq2_b, s_bq2_a, s_bq2_x, s_bq2_y);

        /* Stage 3: Tone biquad 3 */
        float y3 = biquad_df1_a0(y2, s_bq3_b, s_bq3_a, s_bq3_x, s_bq3_y);

        /* Stage 4: Preamp Volume gain & fixed shaping biquad 4 */
        float y4 = biquad_df1(y3 * s_vol_cur, s_bq4_b, s_bq4_a, s_bq4_x, s_bq4_y);

        /* Stage 5: Fixed 2 kHz shelf biquad 5 */
        float y5 = biquad_df1(y4 * 0.5f, s_bq5_b, s_bq5_a, s_bq5_x, s_bq5_y);

        /* Stage 6: Envelope follower on |y5| */
        float env = biquad_df1(fabsf(y5), s_bq6_b, s_bq6_a, s_bq6_x, s_bq6_y);

        /* Stage 7: 4x oversampled env-modulated waveshaper + 40-tap 15 kHz AA FIR */
        s_os_x_cur = y5;
        float y_aa = oversample_4x_tweed_lux(s_os_x_cur, s_os_x_prev, s_vol_cur, env);
        s_os_x_prev = s_os_x_cur;

        /* Stage 8: Output scaling, dual-mono write */
        float out = (y_aa * 220.0f) * s_out_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
