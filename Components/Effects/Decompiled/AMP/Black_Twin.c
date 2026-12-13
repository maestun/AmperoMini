/*
 * Decompiled Ampero Mini DSP Effect: Black Twin (internal: BlackTwin)
 * Primary slot: AMP[2] (12096 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: None
 * Entry points: Black_Twin_init @ 0x00030DC9, Black_Twin_process @ 0x0003112D
 *
 * Knobs (6):
 *   knob[0] = Gain   (0..255 -> pow1_5[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Master (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *   knob[2] = Bass   (0..255 -> pow2[knob[2]], slewed +-0.0001/sample)
 *   knob[3] = Middle (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *   knob[4] = Treble (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *   knob[5] = Bright (0/1 switch -> 0.0f Off / !=0.0f On, direct)
 *
 * Architecture (Fender Blackface Twin Reverb-style tube amp model):
 *   Mono-in (L) * 1.1 -> Pre-EQ Biquads 1, 2, 3
 *   -> 3rd-order Blackface FMV Tone Stack (Bass/Middle/Treble)
 *   -> Gain / Bright-Cap Stage (flat * Gain when Bright=0, 1st-order Bright IIR when Bright!=0)
 *   -> Post-Gain Shaping Biquads 4 & 5
 *   -> Envelope Follower (|y7| -> 2nd-order critically damped LPF)
 *   -> 4x Oversampled Env-Modulated Exponential Tube Waveshaper
 *   + 40-tap 15 kHz AA FIR -> * 110.0f * Master -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* Oversampling & smoothed parameter state (AMP_RAM+0x00..+0x37) */
static float s_os_x_cur;        /* +0x00 */
static float s_os_x_prev;       /* +0x04 */
static float s_gain_target;     /* +0x08 */
static float s_gain_cur;        /* +0x0C */
static float s_bright_target;   /* +0x10 */
static float s_bright_cur;      /* +0x14 */
static float s_master_target;   /* +0x18 */
static float s_master_cur;      /* +0x1C */
static float s_bass_target;     /* +0x20 */
static float s_bass_cur;        /* +0x24 */
static float s_mid_target;      /* +0x28 */
static float s_mid_cur;         /* +0x2C */
static float s_treble_target;   /* +0x30 */
static float s_treble_cur;      /* +0x34 */

/* Fixed biquad denominators (AMP_RAM+0x38..+0x4C, +0x70..+0x84) */
static float s_bq1_a[2];        /* +0x38..+0x3C: { -1.880719f, 0.8809138f } */
static float s_bq2_a[2];        /* +0x40..+0x44: { 0.1058322f, 0.0003515f } */
static float s_bq3_a[2];        /* +0x48..+0x4C: { 0.7919657f, 0.0003815f } */

/* Stage 5: Bright-cap 1st-order IIR filter (AMP_RAM+0x50..+0x6C) */
static float s_bright_b[2];     /* +0x50..+0x54 */
static float s_bright_a[2];     /* +0x58..+0x5C */
static float s_bright_x[2];     /* +0x60..+0x64 */
static float s_bright_y[2];     /* +0x68..+0x6C */

/* Post-gain & envelope LPF denominators (AMP_RAM+0x70..+0x84) */
static float s_bq4_a[2];        /* +0x70..+0x74: { -1.958598f, 0.9602729f } */
static float s_bq5_a[2];        /* +0x78..+0x7C: { -0.9222489f, 0.0898777f } */
static float s_env_a[2];        /* +0x80..+0x84 */

/* Stage 1: Fixed Pre-EQ Biquad 1 (AMP_RAM+0x88..+0xA8) */
static float s_bq1_b[3];        /* +0x88..+0x90: { 2.537265f, -4.772617f, 2.235612f } */
static float s_bq1_x[3];        /* +0x94..+0x9C */
static float s_bq1_y[3];        /* +0xA0..+0xA8 */

/* Stage 2: Fixed Pre-EQ Biquad 2 (AMP_RAM+0xAC..+0xCC) */
static float s_bq2_b[3];        /* +0xAC..+0xB4: { 4.772617f, 0.947001f, 0.0023504f } */
static float s_bq2_x[3];        /* +0xB8..+0xC0 */
static float s_bq2_y[3];        /* +0xC4..+0xCC */

/* Stage 3: Fixed Pre-EQ Biquad 3 (AMP_RAM+0xD0..+0xF0) */
static float s_bq3_b[3];        /* +0xD0..+0xD8: { 4.772617f, 3.816076f, 0.0003141f } */
static float s_bq3_x[3];        /* +0xDC..+0xE4 */
static float s_bq3_y[3];        /* +0xE8..+0xF0 */

/* Stage 4: 3rd-order Blackface FMV Tone Stack (AMP_RAM+0xF4..+0x130) */
static float s_tone_b[4];       /* +0xF4..+0x100 */
static float s_tone_a[4];       /* +0x104..+0x110 */
static float s_tone_x[4];       /* +0x114..+0x120 */
static float s_tone_y[4];       /* +0x124..+0x130 */

/* Stage 6: Fixed Shaping Biquad 4 (AMP_RAM+0x134..+0x154) */
static float s_bq4_b[3];        /* +0x134..+0x13C: { 0.7428471f, -1.37555f, 0.6356393f } */
static float s_bq4_x[3];        /* +0x140..+0x148 */
static float s_bq4_y[3];        /* +0x14C..+0x154 */

/* Stage 7: Fixed Shaping Biquad 5 (AMP_RAM+0x158..+0x178) */
static float s_bq5_b[3];        /* +0x158..+0x160: { 1.37555f, -1.333977f, 0.0530951f } */
static float s_bq5_x[3];        /* +0x164..+0x16C */
static float s_bq5_y[3];        /* +0x170..+0x178 */

/* Stage 8: Envelope follower 2nd-order LPF (AMP_RAM+0x17C..+0x19C) */
static float s_env_b[3];        /* +0x17C..+0x184 */
static float s_env_x[3];        /* +0x188..+0x190 */
static float s_env_y[3];        /* +0x194..+0x19C */

/* Stage 9: 40-tap 15 kHz anti-aliasing FIR delay line (AMP_RAM+0x1A0..+0x23F) */
static float s_aa_buf[40];      /* +0x1A0 (160 bytes) */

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

static float iir1_df1_a0(float x0, const float b[2], const float a[2],
                         float x[2], float y[2])
{
    x[0] = x0;
    float y0 = (b[0] * x0 + b[1] * x[1] - a[1] * y[1]) / a[0];
    x[1] = x0;
    y[1] = y0;
    return y0;
}

static float iir3_df1_a0(float x0, const float b[4], const float a[4],
                         float x[4], float y[4])
{
    x[0] = x0;
    float num = b[0] * x0 + b[1] * x[1] + b[2] * x[2] + b[3] * x[3]
                - a[1] * y[1] - a[2] * y[2] - a[3] * y[3];
    float y0 = num / a[0];
    x[3] = x[2];
    x[2] = x[1];
    x[1] = x0;
    y[3] = y[2];
    y[2] = y[1];
    y[1] = y0;
    return y0;
}

static void update_bright_filter(float g)
{
    float g2 = g * g;
    s_bright_b[0] = g2 - g * 1.094482f;
    s_bright_b[1] = g * 0.9055178f - g2;
    s_bright_a[0] = (g2 - g) - 0.09448224f;
    s_bright_a[1] = (g - g2) - 0.09448224f;
}

/* Recompute 3rd-order Blackface FMV Tone Stack coefficients (matches sub_000318E4) */
static void update_tone_stack(float b, float m, float t)
{
    s_tone_b[0] = b * 0.004269454f + m * 0.0002243567f + t * 0.001419534f
                  + (b * 0.1581859f) * m + b * t;
    s_tone_b[1] = b * (-0.00339205f) - m * 0.0001728065f - t * 0.001417346f
                  - (b * 0.4381859f) * m - (b * 3.0f) * t;
    s_tone_b[2] = (b * 0.4018141f) * m - m * 0.0002243567f - t * 0.001419534f
                  - b * 0.004269454f + (b * 3.0f) * t;
    s_tone_b[3] = b * 0.00339205f + m * 0.0001728065f + t * 0.001417346f
                  - (b * 0.1218141f) * m - b * t;

    s_tone_a[0] = b * 1.185675f + m * 0.0002243567f
                  + (b * 0.1581859f) * m + 0.001677046f;
    s_tone_a[1] = b * (-3.184798f) - m * 0.0001728065f
                  - (b * 0.4381859f) * m - 0.001159437f;
    s_tone_a[2] = b * 2.814325f - m * 0.0002243567f
                  + (b * 0.4018141f) * m - 0.001676252f;
    s_tone_a[3] = m * 0.0001728065f - b * 0.8152021f
                  - (b * 0.1218141f) * m + 0.001160231f;
}

static float waveshape_black_twin(float u, float k, float norm)
{
    float w;
    if (u > 0.0f) {
        w = (1.0f - expf(-k * u)) * 0.15f;
    } else {
        w = -(0.15f * (1.0f - expf(u * k)));
    }
    return w * norm;
}

static float oversample_4x_black_twin(float x_cur, float x_prev, float env)
{
    float k = 0.5f + env * 3.5f;
    float norm = 1.0f / (1.0f + k * 3.0f);
    if (norm <= 0.13f) {
        norm = 0.13f;
    }

    float dx = (x_cur - x_prev) / 3.0f;
    float u[4] = { x_prev, x_prev + dx, x_prev + dx * 2.0f, x_prev + dx * 3.0f };
    float c[4];

    c[0] = waveshape_black_twin(u[0], k, norm);
    c[1] = waveshape_black_twin(u[1], k, norm);
    c[2] = waveshape_black_twin(u[2], k, norm);
    c[3] = waveshape_black_twin(u[3], k, norm);

    memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
    s_aa_buf[3] = c[0];
    s_aa_buf[2] = c[1];
    s_aa_buf[1] = c[2];
    s_aa_buf[0] = c[3];

    float acc = 0.0f;
    for (int tap = 39; tap >= 0; tap--) {
        acc += coeffAntiAliasing4x15k[tap] * s_aa_buf[tap];
    }
    return acc;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Black_Twin_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow1_5[knob[0]];
    s_master_cur = (float)knob[1] * 0.003921569f;
    s_bass_cur   = pow2[knob[2]];
    s_mid_cur    = (float)knob[3] * 0.003921569f;
    s_treble_cur = (float)knob[4] * 0.003921569f;
    s_bright_cur = (float)knob[5];

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    memset(s_bq1_x, 0, sizeof(s_bq1_x));
    memset(s_bq1_y, 0, sizeof(s_bq1_y));
    memset(s_bq2_x, 0, sizeof(s_bq2_x));
    memset(s_bq2_y, 0, sizeof(s_bq2_y));
    memset(s_bq3_x, 0, sizeof(s_bq3_x));
    memset(s_bq3_y, 0, sizeof(s_bq3_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_bright_x, 0, sizeof(s_bright_x));
    memset(s_bright_y, 0, sizeof(s_bright_y));
    memset(s_bq4_x, 0, sizeof(s_bq4_x));
    memset(s_bq4_y, 0, sizeof(s_bq4_y));
    memset(s_bq5_x, 0, sizeof(s_bq5_x));
    memset(s_bq5_y, 0, sizeof(s_bq5_y));
    memset(s_env_x, 0, sizeof(s_env_x));
    memset(s_env_y, 0, sizeof(s_env_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Stages 1-3: Fixed Pre-EQ Biquads 1-3 */
    s_bq1_b[0] =  2.537265f;
    s_bq1_b[1] = -4.772617f;
    s_bq1_b[2] =  2.235612f;
    s_bq1_a[0] = -1.880719f;
    s_bq1_a[1] =  0.8809138f;

    s_bq2_b[0] =  4.772617f;
    s_bq2_b[1] =  0.947001f;
    s_bq2_b[2] =  0.0023504f;
    s_bq2_a[0] =  0.1058322f;
    s_bq2_a[1] =  0.0003515f;

    s_bq3_b[0] =  4.772617f;
    s_bq3_b[1] =  3.816076f;
    s_bq3_b[2] =  0.0003141f;
    s_bq3_a[0] =  0.7919657f;
    s_bq3_a[1] =  0.0003815f;

    /* Stage 4: 3rd-order FMV Tone Stack */
    update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);

    /* Stage 5: Bright-cap 1st-order filter */
    update_bright_filter(s_gain_cur);

    /* Stages 6-7: Fixed Post-Gain Shaping Biquads 4 & 5 */
    s_bq4_b[0] =  0.7428471f;
    s_bq4_b[1] = -1.37555f;
    s_bq4_b[2] =  0.6356393f;
    s_bq4_a[0] = -1.958598f;
    s_bq4_a[1] =  0.9602729f;

    s_bq5_b[0] =  1.37555f;
    s_bq5_b[1] = -1.333977f;
    s_bq5_b[2] =  0.0530951f;
    s_bq5_a[0] = -0.9222489f;
    s_bq5_a[1] =  0.0898777f;

    /* Stage 8: Envelope follower 2nd-order LPF */
    {
        float p = (float)exp(-log(9.0) / 441.0);
        float one_m_p = 1.0f - p;
        s_env_b[0] = one_m_p * one_m_p;
        s_env_b[1] = 0.0f;
        s_env_b[2] = 0.0f;
        s_env_a[0] = p * -2.0f;
        s_env_a[1] = p * p;
    }
}

void Black_Twin_process(float *data,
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

    s_gain_target   = pow1_5[knob[0]];
    s_master_target = (float)knob[1] * 0.003921569f;
    s_bass_target   = pow2[knob[2]];
    s_mid_target    = (float)knob[3] * 0.003921569f;
    s_treble_target = (float)knob[4] * 0.003921569f;
    s_bright_target = (float)knob[5];

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float gain_prev   = s_gain_cur;
        s_gain_cur        = ramp_param(s_gain_cur, s_gain_target, 0.0001f);
        s_bright_cur      = s_bright_target;
        s_master_cur      = ramp_param(s_master_cur, s_master_target, 0.0001f);
        float bass_prev   = s_bass_cur;
        s_bass_cur        = ramp_param(s_bass_cur, s_bass_target, 0.0001f);
        float mid_prev    = s_mid_cur;
        s_mid_cur         = ramp_param(s_mid_cur, s_mid_target, 0.0001f);
        float treble_prev = s_treble_cur;
        s_treble_cur      = ramp_param(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != gain_prev) {
            update_bright_filter(s_gain_cur);
        }

        if (s_bass_cur != bass_prev ||
            s_mid_cur != mid_prev ||
            s_treble_cur != treble_prev) {
            update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);
        }

        float x_in = data[i];

        /* Stages 1-3: Fixed Pre-EQ Biquads 1-3 */
        float y1 = biquad_df1(x_in * 1.1f, s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);
        float y2 = biquad_df1(y1, s_bq2_b, s_bq2_a, s_bq2_x, s_bq2_y);
        float y3 = biquad_df1(y2, s_bq3_b, s_bq3_a, s_bq3_x, s_bq3_y);

        /* Stage 4: 3rd-order Blackface FMV Tone Stack */
        float y4 = iir3_df1_a0(y3, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Stage 5: Gain / Bright-Cap Stage */
        float y5;
        if (s_bright_cur == 0.0f) {
            y5 = y4 * s_gain_cur;
        } else {
            y5 = iir1_df1_a0(y4, s_bright_b, s_bright_a, s_bright_x, s_bright_y);
        }

        /* Stages 6-7: Fixed Post-Gain Shaping Biquads 4 & 5 */
        float y6 = biquad_df1(y5, s_bq4_b, s_bq4_a, s_bq4_x, s_bq4_y);
        float y7 = biquad_df1(y6, s_bq5_b, s_bq5_a, s_bq5_x, s_bq5_y);

        /* Stage 8: Envelope follower on |y7| */
        float env = biquad_df1(fabsf(y7), s_env_b, s_env_a, s_env_x, s_env_y);

        /* Stage 9: 4x oversampled env-modulated waveshaper + 40-tap 15 kHz AA FIR */
        s_os_x_cur = y7;
        float y_aa = oversample_4x_black_twin(s_os_x_cur, s_os_x_prev, env);
        s_os_x_prev = s_os_x_cur;

        /* Stage 10: Output scaling, dual-mono write */
        float out = (y_aa * 110.0f) * s_master_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
