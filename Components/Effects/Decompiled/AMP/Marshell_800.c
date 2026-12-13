/*
 * Decompiled Ampero Mini DSP Effect: Marshell 800 (internal: Marshell800)
 * Primary slot: AMP[25] (9584 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Marshell_800_init @ 0x00030DB1, Marshell_800_process @ 0x00030FBD
 *
 * Knobs (6):
 *   knob[0] = Gain     (0..255 -> pow2[knob[0]] * 0.99, slewed +-0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow2[knob[1]], stepped)
 *   knob[2] = Master   (0..255 -> knob[2] * d255, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow2[knob[3]], stepped)
 *   knob[4] = Middle   (0..255 -> knob[4] * d255, slewed +-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> knob[5] * d255, slewed +-0.0001/sample)
 *
 * Architecture (Marshall JCM800 2203-style amplifier model):
 *   Mono-in (L) -> 2 fixed pre-filters -> Gain-dependent 3rd-order voicing filter
 *   -> 1 fixed pre-clip biquad -> 4x linear-interpolated oversampler
 *   -> asymmetric exponential soft clipper (+2.5 / -3.0, factor 15.0)
 *   -> 40-tap coeffAntiAliasing4x15k FIR decimator -> * 0.65
 *   -> 3rd-order B/M/T tone stack -> * Master -> 2nd-order Presence peaking EQ
 *   -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* 4x oversampler input history (AMP_RAM+0x00..+0x04) */
static float s_ws_x_cur;        /* +0x00 */
static float s_ws_x_prev;       /* +0x04 */

/* Parameter target/current pairs (AMP_RAM+0x08..+0x34) */
static float s_gain_target;     /* +0x08 */
static float s_gain_cur;        /* +0x0C */
static float s_pres_target;     /* +0x10 */
static float s_pres_cur;        /* +0x14 */
static float s_master_target;   /* +0x18 */
static float s_master_cur;      /* +0x1C */
static float s_bass_target;     /* +0x20 */
static float s_bass_cur;        /* +0x24 */
static float s_mid_target;      /* +0x28 */
static float s_mid_cur;         /* +0x2C */
static float s_treb_target;     /* +0x30 */
static float s_treb_cur;        /* +0x34 */

/* Normalized feedback coefficients for pre1 & pre2 (AMP_RAM+0x38..+0x44) */
static float s_pre1_a[2];       /* +0x38..+0x3C */
static float s_pre2_a[2];       /* +0x40..+0x44 */

/* Stage 1: fixed pre-filter 1 (AMP_RAM+0x48..+0x68) */
static float s_pre1_b[3];       /* +0x48..+0x50 */
static float s_pre1_x[3];       /* +0x54..+0x5C */
static float s_pre1_y[3];       /* +0x60..+0x68 */

/* Stage 2: fixed pre-filter 2 (AMP_RAM+0x6C..+0x8C) */
static float s_pre2_b[3];       /* +0x6C..+0x74 */
static float s_pre2_x[3];       /* +0x78..+0x80 */
static float s_pre2_y[3];       /* +0x84..+0x8C */

/* Stage 3: Gain-dependent 3rd-order voicing filter (AMP_RAM+0x90..+0xCC) */
static float s_gain_b[4];       /* +0x90..+0x9C */
static float s_gain_a[4];       /* +0xA0..+0xAC */
static float s_gain_x[4];       /* +0xB0..+0xBC */
static float s_gain_y[4];       /* +0xC0..+0xCC */

/* Stage 4: pre-clip biquad 4, unnormalized (AMP_RAM+0xD0..+0xFC) */
static float s_pre4_b[3];       /* +0xD0..+0xD8 */
static float s_pre4_a[3];       /* +0xDC..+0xE4 */
static float s_pre4_x[3];       /* +0xE8..+0xF0 */
static float s_pre4_y[3];       /* +0xF4..+0xFC */

/* Stage 6: 3rd-order B/M/T tone stack, unnormalized (AMP_RAM+0x100..+0x13C) */
static float s_tone_b[4];       /* +0x100..+0x10C */
static float s_tone_a[4];       /* +0x110..+0x11C */
static float s_tone_x[4];       /* +0x120..+0x12C */
static float s_tone_y[4];       /* +0x130..+0x13C */

/* Stage 8: 2nd-order Presence peaking EQ, unnormalized (AMP_RAM+0x140..+0x16C) */
static float s_pres_b[3];       /* +0x140..+0x148 */
static float s_pres_a[3];       /* +0x14C..+0x154 */
static float s_pres_x[3];       /* +0x158..+0x160 */
static float s_pres_y[3];       /* +0x164..+0x16C */

/* Stage 5: 40-tap 4x anti-aliasing decimation FIR history (AMP_RAM+0x170..+0x20C) */
static float s_fir_buf[40];     /* +0x170..+0x20C */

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

static float biquad_norm_step(float in,
                              const float b[3],
                              const float a[2],
                              float x[3],
                              float y[3])
{
    float out;

    x[0] = in;
    out  = b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
         - a[0] * y[1] - a[1] * y[2];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float biquad_unnorm_step(float in,
                                const float b[3],
                                const float a[3],
                                float x[3],
                                float y[3])
{
    float out;

    x[0] = in;
    out  = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
          - a[1] * y[1] - a[2] * y[2]) / a[0];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float iir3_unnorm_step(float in,
                              const float b[4],
                              const float a[4],
                              float x[4],
                              float y[4])
{
    float out;

    x[0] = in;
    out  = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2] + b[3] * x[3]
          - a[1] * y[1] - a[2] * y[2] - a[3] * y[3]) / a[0];
    y[0] = out;

    x[3] = x[2];
    x[2] = x[1];
    x[1] = x[0];
    y[3] = y[2];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float pow1024_f(float v)
{
    int k;
    for (k = 0; k < 10; k++) {
        v *= v;
    }
    return v;
}

static float waveshape_4x(float x_cur)
{
    float os_in[4];
    float os_out[4];
    float x_prev = s_ws_x_prev;
    float step = (x_cur - x_prev) / 3.0f;
    float acc = 0.0f;
    int k;

    s_ws_x_cur = x_cur;

    os_in[0] = x_prev;
    os_in[1] = x_prev + step;
    os_in[2] = x_prev + 2.0f * step;
    os_in[3] = x_prev + 3.0f * step;

    for (k = 0; k < 4; k++) {
        float u = os_in[k];
        float abs_u = (0.0f > u) ? -u : u;

        if (u >= 2.5f) {
            os_out[k] = 2.5f;
        } else if (u <= -3.0f) {
            os_out[k] = -3.0f;
        } else {
            float e = pow1024_f(1.0f + (-15.0f * abs_u) * 0.0009765625f);
            if (u > 0.0f) {
                os_out[k] = (1.0f - e) * 2.5f;
            } else {
                os_out[k] = (1.0f - e) * (-3.0f);
            }
        }
    }

    memmove(&s_fir_buf[4], &s_fir_buf[0], 36 * sizeof(float));
    s_fir_buf[3] = os_out[0];
    s_fir_buf[2] = os_out[1];
    s_fir_buf[1] = os_out[2];
    s_fir_buf[0] = os_out[3];

    for (k = 39; k >= 0; k -= 2) {
        acc += coeffAntiAliasing4x15k[k] * s_fir_buf[k];
        acc += coeffAntiAliasing4x15k[k - 1] * s_fir_buf[k - 1];
    }

    s_ws_x_prev = x_cur;
    return acc;
}

static void update_gain_filter(void)
{
    float G  = s_gain_cur;
    float G2 = G * G;

    s_gain_b[0] = -1.011338f * G + 1.0f * G2;
    s_gain_b[1] =  2.912591f * G - 2.90236f * G2;
    s_gain_b[2] = -2.793382f * G + 2.80472f * G2;
    s_gain_b[3] =  0.892129f * G - 0.9023599f * G2;

    s_gain_a[0] = -0.03506465f - 0.9765392f * G + 1.0f * G2;
    s_gain_a[1] =  0.03337474f + 2.878949f * G  - 2.90236f * G2;
    s_gain_a[2] =  0.03506351f - 2.828181f * G  + 2.80472f * G2;
    s_gain_a[3] = -0.03337588f + 0.9257703f * G - 0.9023599f * G2;
}

static void update_tone_stack(void)
{
    float B = s_bass_cur;
    float M = s_mid_cur;
    float T = s_treb_cur;

    s_tone_b[0] = 0.000485121f + 0.02303876f * T + 0.01889048f * M + 0.02205095f * B
                - 0.022f * M * T - 0.01850923f * M * M + 1.0f * B * T + 0.8413287f * B * M;
    s_tone_b[1] = -0.0004081656f - 0.06702267f * T - 0.05254846f * M - 0.01855298f * B
                + 0.066f * M * T + 0.05224257f * M * M - 3.0f * B * T - 2.374662f * B * M;
    s_tone_b[2] = -0.000485121f + 0.06496124f * T + 0.04857619f * M - 0.02205095f * B
                - 0.066f * M * T - 0.04895743f * M * M + 3.0f * B * T + 2.225338f * B * M;
    s_tone_b[3] = 0.0004081656f - 0.02097733f * T - 0.0149182f * M + 0.01855298f * B
                + 0.022f * M * T + 0.0152241f * M * M - 1.0f * B * T - 0.6920046f * B * M;

    s_tone_a[0] = 0.02607546f + 0.005685316f * T - 0.004976377f * M + 1.132854f * B
                - 0.005144114f * T * T - 0.002197921f * M * T - 0.01905469f * M * M
                + 0.2468968f * B * T + 0.8661223f * B * M + 0.001537748f * M * T * T
                - 0.003088914f * M * M * T - 0.2234357f * B * T * T + 0.1404052f * B * M * T
                + 0.003226667f * M * M * T * T - 0.1466667f * B * M * T * T;
    s_tone_a[1] = -0.06974743f - 0.01529505f * T + 0.01435205f * M - 3.129111f * B
                + 0.01482057f * T * T + 0.006409164f * M * T + 0.05375437f * M * M
                - 0.6861594f * B * T - 2.44338f * B * M - 0.004764414f * M * T * T
                + 0.008574247f * M * M * T + 0.6634357f * B * T * T - 0.3897385f * B * M * T
                - 0.00968f * M * M * T * T + 0.44f * B * M * T * T;
    s_tone_a[2] = 0.06192815f + 0.01367546f * T - 0.01362096f * M + 2.867149f * B
                - 0.01421589f * T * T - 0.006191412f * M * T - 0.05034798f * M * M
                + 0.6331032f * B * T + 2.288544f * B * M + 0.004915586f * M * T * T
                - 0.007881753f * M * M * T - 0.6565643f * B * T * T + 0.3582615f * B * M * T
                + 0.00968f * M * M * T * T - 0.44f * B * M * T * T;
    s_tone_a[3] = -0.01824896f - 0.004064175f * T + 0.004245286f * M - 0.8708859f * B
                + 0.004539427f * T * T + 0.00198017f * M * T + 0.0156483f * M * M
                - 0.1938406f * B * T - 0.7112864f * B * M - 0.001688919f * M * T * T
                + 0.002396419f * M * M * T + 0.2165643f * B * T * T - 0.1089282f * B * M * T
                - 0.003226667f * M * M * T * T + 0.1466667f * B * M * T * T;
}

static void update_presence_filter(void)
{
    float A     = powf(10.0f, (s_pres_cur * 3.0f) / 40.0f);
    float w0    = 1.424759f;
    float alpha = sinf(w0) / 0.6f;

    s_pres_b[0] =  1.0f + alpha * A;
    s_pres_b[1] = -2.0f * cosf(w0);
    s_pres_b[2] =  1.0f - alpha * A;

    s_pres_a[0] =  1.0f + alpha / A;
    s_pres_a[1] = -2.0f * cosf(w0);
    s_pres_a[2] =  1.0f - alpha / A;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Marshell_800_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow2[knob[0]] * 0.99f;
    s_pres_cur   = pow2[knob[1]];
    s_master_cur = (float)knob[2] * d255;
    s_bass_cur   = pow2[knob[3]];
    s_mid_cur    = (float)knob[4] * d255;
    s_treb_cur   = (float)knob[5] * d255;

    s_ws_x_cur  = 0.0f;
    s_ws_x_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_gain_x, 0, sizeof(s_gain_x));
    memset(s_gain_y, 0, sizeof(s_gain_y));
    memset(s_pre4_x, 0, sizeof(s_pre4_x));
    memset(s_pre4_y, 0, sizeof(s_pre4_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
    memset(s_fir_buf, 0, sizeof(s_fir_buf));

    s_pre1_b[0] =  4.277059f;
    s_pre1_b[1] = -8.406497f;
    s_pre1_b[2] =  4.130721f;
    s_pre1_a[0] = -1.920043f;
    s_pre1_a[1] =  0.9216857f;

    s_pre2_b[0] =  8.406497f;
    s_pre2_b[1] =  8.386827f;
    s_pre2_b[2] =  1.360231f;
    s_pre2_a[0] =  0.9281393f;
    s_pre2_a[1] =  0.1109842f;

    s_pre4_b[0] =  1.009f;
    s_pre4_b[1] = -1.9998f;
    s_pre4_b[2] =  0.991f;
    s_pre4_a[0] =  1.0051f;
    s_pre4_a[1] = -1.9998f;
    s_pre4_a[2] =  0.9949f;

    update_gain_filter();
    update_tone_stack();
    update_presence_filter();
}

void Marshell_800_process(float *data,
                          uint16_t frameSize,
                          uint16_t *knob,
                          uchar *bypassType,
                          uchar *moduleSwitch,
                          uint16_t *tapTempo,
                          uint16_t *extParam)
{
    int16_t n = (int16_t)frameSize;
    int16_t i;

    (void)bypassType;
    (void)tapTempo;
    (void)extParam;

    s_gain_target   = pow2[knob[0]] * 0.99f;
    s_pres_target   = pow2[knob[1]];
    s_master_target = (float)knob[2] * d255;
    s_bass_target   = pow2[knob[3]];
    s_mid_target    = (float)knob[4] * d255;
    s_treb_target   = (float)knob[5] * d255;

    if (n <= 0) {
        return;
    }

    for (i = 0; i < n; i += 2) {
        s_gain_cur   = ramp_param(s_gain_cur,   s_gain_target,   0.0001f);
        s_master_cur = ramp_param(s_master_cur, s_master_target, 0.0001f);
        s_mid_cur    = ramp_param(s_mid_cur,    s_mid_target,    0.0001f);
        s_treb_cur   = ramp_param(s_treb_cur,   s_treb_target,   0.0001f);

        if (*moduleSwitch != 0) {
            float y;

            if (s_gain_cur != s_gain_target) {
                update_gain_filter();
            }

            if (s_bass_cur != s_bass_target ||
                s_mid_cur  != s_mid_target  ||
                s_treb_cur != s_treb_target) {
                s_bass_cur = s_bass_target;
                update_tone_stack();
            }

            if (s_pres_cur != s_pres_target) {
                s_pres_cur = s_pres_target;
                update_presence_filter();
            }

            y = data[i];
            y = biquad_norm_step(y, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
            y = biquad_norm_step(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
            y = iir3_unnorm_step(y, s_gain_b, s_gain_a, s_gain_x, s_gain_y);
            y = biquad_unnorm_step(y, s_pre4_b, s_pre4_a, s_pre4_x, s_pre4_y);
            y = waveshape_4x(y) * 0.65f;
            y = iir3_unnorm_step(y, s_tone_b, s_tone_a, s_tone_x, s_tone_y);
            y *= s_master_cur;
            y = biquad_unnorm_step(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);

            data[i]     = y;
            data[i + 1] = y;
        }
    }
}
