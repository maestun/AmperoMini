/*
 * Decompiled Ampero Mini DSP Effect: Soloist 100 Crunch (internal: Soloist100Crunch)
 * Primary slot: AMP[24] (11580 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Soloist_100_Crunch_init @ 0x00030F2D, Soloist_100_Crunch_process @ 0x000311B1
 *
 * Knobs (6):
 *   knob[0] = Gain     (0..255 -> pow2_5[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow2[knob[1]], stepped, clamped >= 0.01 when 0)
 *   knob[2] = Master   (0..255 -> knob[2] * d255, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow3[knob[3]], stepped)
 *   knob[4] = Middle   (0..255 -> knob[4] * d255, slewed +-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> knob[5] * d255, slewed +-0.0001/sample)
 *
 * Architecture (Soldano SLO-100 Crunch channel model):
 *   Mono-in (L) -> 2 fixed pre-gain biquads -> * Gain -> 1 fixed pre-clip biquad
 *   -> 4 kHz 2nd-order Butterworth LPF -> 4x linear-interpolated oversampler
 *   -> symmetric exponential soft clipper (+-10.0 * (1 - (1 - 3*|u|/1024)^1024), clamped +-10.0)
 *   -> 40-tap coeffAntiAliasing4x15k FIR decimator -> 3rd-order B/M/T tone stack
 *   -> * 0.1 * Master -> 2nd-order Presence filter -> dual-mono out (L/R).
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

/* Normalized feedback coefficients for pre1, pre2, presence (AMP_RAM+0x38..+0x4C) */
static float s_pre1_a[2];       /* +0x38..+0x3C */
static float s_pre2_a[2];       /* +0x40..+0x44 */
static float s_pres_a[2];       /* +0x48..+0x4C */

/* Stage 1: pre-gain biquad 1 (AMP_RAM+0x50..+0x70) */
static float s_pre1_b[3];       /* +0x50..+0x58 */
static float s_pre1_x[3];       /* +0x5C..+0x64 */
static float s_pre1_y[3];       /* +0x68..+0x70 */

/* Stage 2: pre-gain biquad 2 (AMP_RAM+0x74..+0x94) */
static float s_pre2_b[3];       /* +0x74..+0x7C */
static float s_pre2_x[3];       /* +0x80..+0x88 */
static float s_pre2_y[3];       /* +0x8C..+0x94 */

/* Stage 3: post-gain / pre-clip biquad 3, unnormalized (AMP_RAM+0x98..+0xC4) */
static float s_pre3_b[3];       /* +0x98..+0xA0 */
static float s_pre3_a[3];       /* +0xA4..+0xAC */
static float s_pre3_x[3];       /* +0xB0..+0xB8 */
static float s_pre3_y[3];       /* +0xBC..+0xC4 */

/* Stage 4: 4 kHz Butterworth LPF, unnormalized (AMP_RAM+0xC8..+0xF4) */
static float s_lpf_b[3];        /* +0xC8..+0xD0 */
static float s_lpf_a[3];        /* +0xD4..+0xDC */
static float s_lpf_x[3];        /* +0xE0..+0xE8 */
static float s_lpf_y[3];        /* +0xEC..+0xF4 */

/* Stage 6: 3rd-order B/M/T tone stack, unnormalized (AMP_RAM+0xF8..+0x134) */
static float s_tone_b[4];       /* +0xF8..+0x104 */
static float s_tone_a[4];       /* +0x108..+0x114 */
static float s_tone_x[4];       /* +0x118..+0x124 */
static float s_tone_y[4];       /* +0x128..+0x134 */

/* Stage 8: 2nd-order Presence filter (AMP_RAM+0x138..+0x158) */
static float s_pres_b[3];       /* +0x138..+0x140 */
static float s_pres_x[3];       /* +0x144..+0x14C */
static float s_pres_y[3];       /* +0x150..+0x158 */

/* Stage 5: 40-tap 4x anti-aliasing decimation FIR history (AMP_RAM+0x15C..+0x1F8) */
static float s_fir_buf[40];     /* +0x15C..+0x1F8 */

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

        if (u >= 10.0f) {
            os_out[k] = 10.0f;
        } else if (u <= -10.0f) {
            os_out[k] = -10.0f;
        } else if (u > 0.0f) {
            float e = pow1024_f(1.0f + (-3.0f * abs_u) * 0.0009765625f);
            os_out[k] = (1.0f - e) * 10.0f;
        } else {
            float e = pow1024_f(1.0f + (-3.0f * abs_u) * 0.0009765625f);
            os_out[k] = (1.0f - e) * (-10.0f);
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

static void update_tone_stack(void)
{
    float B = s_bass_cur;
    float M = s_mid_cur;
    float T = s_treb_cur;

    s_tone_b[0] = 0.0004446978f + 0.02614062f * T + 0.01744181f * M + 0.01778791f * B
                - 0.025f * M * T - 0.01711117f * M * M + 1.0f * B * T + 0.6844468f * B * M;
    s_tone_b[1] = -0.0003851377f - 0.07612695f * T - 0.04897936f * M - 0.01540551f * B
                + 0.075f * M * T + 0.04870692f * M * M - 3.0f * B * T - 1.948277f * B * M;
    s_tone_b[2] = -0.0004446978f + 0.07385938f * T + 0.04574968f * M - 0.01778791f * B
                - 0.075f * M * T - 0.04608032f * M * M + 3.0f * B * T + 1.843213f * B * M;
    s_tone_b[3] = 0.0003851377f - 0.02387305f * T - 0.01421213f * M + 0.01540551f * B
                + 0.025f * M * T + 0.01448457f * M * M - 1.0f * B * T - 0.5793829f * B * M;

    s_tone_a[0] = 0.02913896f + 0.007219893f * T - 0.009276932f * M + 1.115531f * B
                - 0.006610541f * T * T - 0.003757703f * M * T - 0.01780474f * M * M
                + 0.2762889f * B * T + 0.7121898f * B * M + 0.002850147f * M * T * T
                - 0.003012716f * M * M * T - 0.2530154f * B * T * T + 0.1205086f * B * M * T
                + 0.003324468f * M * M * T * T - 0.1329787f * B * M * T * T;
    s_tone_a[1] = -0.07883841f - 0.01964691f * T + 0.02649083f * M - 3.112914f * B
                + 0.01910712f * T * T + 0.01087332f * M * T + 0.05064903f * M * M
                - 0.7757206f * B * T - 2.025961f * B * M - 0.008701211f * M * T * T
                + 0.008411652f * M * M * T + 0.7530154f * B * T * T - 0.3364661f * B * M * T
                - 0.009973404f * M * M * T * T + 0.3989362f * B * M * T * T;
    s_tone_a[2] = 0.07086374f + 0.01778077f * T - 0.02503158f * M + 2.884472f * B
                - 0.01838946f * T * T - 0.01044442f * M * T - 0.04788674f * M * M
                + 0.7237111f * B * T + 1.91547f * B * M + 0.008851981f * M * T * T
                - 0.007785157f * M * M * T - 0.7469846f * B * T * T + 0.3114063f * B * M * T
                + 0.009973404f * M * M * T * T - 0.3989362f * B * M * T * T;
    s_tone_a[3] = -0.02115889f - 0.005352433f * T + 0.007817676f * M - 0.8870838f * B
                + 0.005892878f * T * T + 0.003328812f * M * T + 0.01504245f * M * M
                - 0.2242794f * B * T - 0.6016982f * B * M - 0.003000917f * M * T * T
                + 0.00238622f * M * M * T + 0.2469846f * B * T * T - 0.09544881f * B * M * T
                - 0.003324468f * M * M * T * T + 0.1329787f * B * M * T * T;
}

static void update_presence_filter(void)
{
    float p = s_pres_cur;
    float a1_gain, a2_gain, k;
    float c1, c2, d1, d2;
    float p0, p1, q0, q1, r0, r1, u0, u1;
    float a0, a1, a2, b0, b1, b2;

    if (p == 0.0f) {
        p = 0.01f;
        s_pres_cur = p;
    }

    a1_gain = powf(10.0f, (p * 3.2f) / 20.0f);
    a2_gain = powf(10.0f, (p * -2.2f) / 20.0f);
    k = tanf(0.023650993f);

    d2 = 2.0f / (a2_gain + 1.0f);
    c2 = 2.0f / (1.0f / a2_gain + 1.0f);
    d1 = 2.0f / (a1_gain + 1.0f);
    c1 = 2.0f / (1.0f / a1_gain + 1.0f);

    p0 = k + d1;
    p1 = k - d1;
    q0 = 1.0f + k * d2;
    q1 = k * d2 - 1.0f;

    r0 = k + c1;
    r1 = k - c1;
    u0 = 1.0f + k * c2;
    u1 = k * c2 - 1.0f;

    a0 = p0 * q0;
    a1 = p0 * q1 + p1 * q0;
    a2 = p1 * q1;

    b0 = r0 * u1;
    b1 = r0 * u0 + r1 * u1;
    b2 = r1 * u0;

    s_pres_b[0] = b0 / a0;
    s_pres_b[1] = b1 / a0;
    s_pres_b[2] = b2 / a0;
    s_pres_a[0] = a1 / a0;
    s_pres_a[1] = a2 / a0;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Soloist_100_Crunch_init(uint16_t *knob, uint16_t *tapTempo)
{
    float w0 = 0.5699035f;
    float alpha;
    float cos_w0;

    (void)tapTempo;

    s_gain_cur   = pow2_5[knob[0]];
    s_pres_cur   = pow2[knob[1]];
    s_master_cur = (float)knob[2] * d255;
    s_bass_cur   = pow3[knob[3]];
    s_mid_cur    = (float)knob[4] * d255;
    s_treb_cur   = (float)knob[5] * d255;

    s_ws_x_cur  = 0.0f;
    s_ws_x_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_pre3_x, 0, sizeof(s_pre3_x));
    memset(s_pre3_y, 0, sizeof(s_pre3_y));
    memset(s_lpf_x,  0, sizeof(s_lpf_x));
    memset(s_lpf_y,  0, sizeof(s_lpf_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
    memset(s_fir_buf, 0, sizeof(s_fir_buf));

    s_pre1_b[0] =  11.72553f;
    s_pre1_b[1] = -23.04709f;
    s_pre1_b[2] =  11.32164f;
    s_pre1_a[0] =  -1.8984f;
    s_pre1_a[1] =   0.9020029f;

    s_pre2_b[0] =  23.04709f;
    s_pre2_b[1] =  12.09514f;
    s_pre2_b[2] =   0.0080842f;
    s_pre2_a[0] =  -0.1452924f;
    s_pre2_a[1] =   1.47e-05f;

    s_pre3_b[0] =  1.0381f;
    s_pre3_b[1] = -1.9927f;
    s_pre3_b[2] =  0.9619f;
    s_pre3_a[0] =  1.0957f;
    s_pre3_a[1] = -1.9927f;
    s_pre3_a[2] =  0.9043f;

    alpha  = sinf(w0) / 1.414f;
    cos_w0 = cosf(w0);

    s_lpf_b[0] = (1.0f - cos_w0) * 0.5f;
    s_lpf_b[1] =  1.0f - cos_w0;
    s_lpf_b[2] = s_lpf_b[0];

    s_lpf_a[0] =  1.0f + alpha;
    s_lpf_a[1] = -2.0f * cos_w0;
    s_lpf_a[2] =  1.0f - alpha;

    update_tone_stack();
    update_presence_filter();
}

void Soloist_100_Crunch_process(float *data,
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

    s_gain_target   = pow2_5[knob[0]];
    s_pres_target   = pow2[knob[1]];
    s_master_target = (float)knob[2] * d255;
    s_bass_target   = pow3[knob[3]];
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
            y *= s_gain_cur;
            y = biquad_unnorm_step(y, s_pre3_b, s_pre3_a, s_pre3_x, s_pre3_y);
            y = biquad_unnorm_step(y, s_lpf_b,  s_lpf_a,  s_lpf_x,  s_lpf_y);
            y = waveshape_4x(y);
            y = iir3_unnorm_step(y, s_tone_b, s_tone_a, s_tone_x, s_tone_y);
            y *= 0.1f * s_master_cur;
            y = biquad_norm_step(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);

            data[i]     = y;
            data[i + 1] = y;
        }
    }
}
