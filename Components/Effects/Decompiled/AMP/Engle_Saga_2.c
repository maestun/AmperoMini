/*
 * Decompiled Ampero Mini DSP Effect: Engle Saga 2 (internal: EngleSaga2)
 * Primary slot: AMP[33] (10724 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Engle_Saga_2_init @ 0x00030F2D, Engle_Saga_2_process @ 0x00031295
 *
 * Knobs (6):
 *   knob[0] = Gain     (0..255 -> pow2[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Presence (0..255 -> knob[1] * d255, stepped on change; 0.0 clamped to 0.01)
 *   knob[2] = Master   (0..255 -> knob[2] * d255, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow2[knob[3]], stepped on change)
 *   knob[4] = Middle   (0..255 -> knob[4] * d255, slewed +-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> knob[5] * d255, slewed +-0.0001/sample)
 *
 * Architecture (ENGL Savage 120 Lead/Ch2 high-gain amplifier model):
 *   Mono-in (L) -> fixed high-gain input voicing biquad (Pre1)
 *   -> gain-dependent 3rd-order bright-cap/pot IIR network (Pre2, clamped g >= 0.3)
 *   -> 2.5 kHz 2nd-order Butterworth LPF -> * (0.5 * Gain)
 *   -> 4x linear-interpolated oversampler (176.4 kHz)
 *   -> asymmetric exponential soft clipper (+1.0 / -1.0, slopes 3.0 / 2.8)
 *   -> 40-tap coeffAntiAliasing4x15k FIR decimator
 *   -> 3rd-order B/M/T tone stack -> * (4.0 * Master)
 *   -> 2-band Regalia-Mitra / Baxandall Presence shelf (80 Hz fixed / 2 kHz -6..+6 dB)
 *   -> 4-stage post-presence voicing biquad chain -> * 0.65 -> dual-mono out (L/R).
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

/* Normalized feedback coefficients for Pre1, Presence & Post1..Post4 (AMP_RAM+0x38..+0x64) */
static float s_pre1_a[2];       /* +0x38..+0x3C */
static float s_pres_a[2];       /* +0x40..+0x44 */
static float s_post1_a[2];      /* +0x48..+0x4C */
static float s_post2_a[2];      /* +0x50..+0x54 */
static float s_post3_a[2];      /* +0x58..+0x5C */
static float s_post4_a[2];      /* +0x60..+0x64 */

/* Pre1 fixed input biquad (AMP_RAM+0x68..+0x88) */
static float s_pre1_b[3];       /* +0x68..+0x70 */
static float s_pre1_x[3];       /* +0x74..+0x7C */
static float s_pre1_y[3];       /* +0x80..+0x88 */

/* Pre2 gain-dependent 3rd-order IIR (AMP_RAM+0x8C..+0xC8) */
static float s_pre2_b[4];       /* +0x8C..+0x98 */
static float s_pre2_a[4];       /* +0x9C..+0xA8 (unnormalized) */
static float s_pre2_x[4];       /* +0xAC..+0xB8 */
static float s_pre2_y[4];       /* +0xBC..+0xC8 */

/* Pre3 2.5 kHz 2nd-order Butterworth LPF (AMP_RAM+0xCC..+0xF8) */
static float s_lpf_b[3];        /* +0xCC..+0xD4 */
static float s_lpf_a[3];        /* +0xD8..+0xE0 (unnormalized) */
static float s_lpf_x[3];        /* +0xE4..+0xEC */
static float s_lpf_y[3];        /* +0xF0..+0xF8 */

/* 3rd-order B/M/T tone stack (AMP_RAM+0xFC..+0x138) */
static float s_tone_b[4];       /* +0xFC..+0x108 */
static float s_tone_a[4];       /* +0x10C..+0x118 (unnormalized) */
static float s_tone_x[4];       /* +0x11C..+0x128 */
static float s_tone_y[4];       /* +0x12C..+0x138 */

/* Presence 2-band shelving filter (AMP_RAM+0x13C..+0x15C) */
static float s_pres_b[3];       /* +0x13C..+0x144 */
static float s_pres_x[3];       /* +0x148..+0x150 */
static float s_pres_y[3];       /* +0x154..+0x15C */

/* 4-stage post-presence voicing biquads (AMP_RAM+0x160..+0x1EC) */
static float s_post1_b[3], s_post1_x[3], s_post1_y[3]; /* +0x160..+0x180 */
static float s_post2_b[3], s_post2_x[3], s_post2_y[3]; /* +0x184..+0x1A4 */
static float s_post3_b[3], s_post3_x[3], s_post3_y[3]; /* +0x1A8..+0x1C8 */
static float s_post4_b[3], s_post4_x[3], s_post4_y[3]; /* +0x1CC..+0x1EC */

/* 40-tap 4x anti-aliasing decimation FIR history (AMP_RAM+0x1F0..+0x28C) */
static float s_fir_buf[40];     /* +0x1F0..+0x28C */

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

        if (u >= 1.0f) {
            os_out[k] = 1.0f;
        } else if (u <= -1.0f) {
            os_out[k] = -1.0f;
        } else if (u > 0.0f) {
            float e = pow1024_f(1.0f + (-3.0f * abs_u) * 0.0009765625f);
            os_out[k] = 1.0f - e;
        } else {
            float e = pow1024_f(1.0f + (-2.8f * abs_u) * 0.0009765625f);
            os_out[k] = e - 1.0f;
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

/* Reconstructed from sub_00032094 (and inlined in Engle_Saga_2_process) */
static void update_pre_gain_filter(float g)
{
    float g2;

    if (g < 0.3f) {
        g = 0.3f;
    }
    g2 = g * g;

    s_pre2_b[0] =  0.5380433f * g2 - 0.5441436f * g;
    s_pre2_b[1] = -0.526879f  * g2 + 0.5206522f * g;
    s_pre2_b[2] = -0.5380433f * g2 + 0.5438904f * g;
    s_pre2_b[3] =  0.526879f  * g2 - 0.5209054f * g;

    s_pre2_a[0] =  1.0f       * g2 - 0.9947544f * g - 0.01652161f;
    s_pre2_a[1] = -1.871518f  * g2 + 1.871956f  * g - 0.001895662f;
    s_pre2_a[2] =  0.7658116f * g2 - 0.7710572f * g + 0.01613695f;
    s_pre2_a[3] =  0.1057066f * g2 - 0.1061443f * g + 0.001511003f;
}

/* Reconstructed from sub_00031BAC */
static void update_tone_stack(void)
{
    float B = s_bass_cur;
    float M = s_mid_cur;
    float T = s_treb_cur;

    s_tone_b[0] =  0.0003012008f + 0.01506004f * B + 0.01105262f * M + 0.02075923f * T
                 + 0.5470032f * B * M + 1.0f * B * T - 0.01094006f * M * M - 0.02f * M * T;
    s_tone_b[1] = -0.0002584557f - 0.01292279f * B - 0.03125409f * M - 0.06075394f * T
                 - 1.558067f  * B * M - 3.0f * B * T + 0.03116134f * M * M + 0.06f * M * T;
    s_tone_b[2] = -0.0003012008f - 0.01506004f * B + 0.02938993f * M + 0.05924077f * T
                 + 1.475125f  * B * M + 3.0f * B * T - 0.02950249f * M * M - 0.06f * M * T;
    s_tone_b[3] =  0.0002584557f + 0.01292279f * B - 0.009188467f * M - 0.01924606f * T
                 - 0.4640607f * B * M - 1.0f * B * T + 0.009281213f * M * M + 0.02f * M * T;

    s_tone_a[0] =  0.02323004f + 1.119877f * B - 0.006468749f * M + 0.05735517f * T
                 + 0.7674272f * B * M + 2.763697f * B * T - 0.01534854f * M * M
                 - 0.03523414f * M * T - 0.05244634f * T * T + 0.9654549f * B * M * T
                 - 2.527413f * B * T * T - 0.0193091f * M * M * T + 0.02846678f * M * T * T
                 - 1.06383f * B * M * T * T + 0.0212766f * M * M * T * T;
    s_tone_a[1] = -0.06300451f - 3.116217f * B + 0.01827124f * M - 0.1568696f * T
                 - 2.178293f * B * M - 7.758459f * B * T + 0.04356586f * M * M
                 + 0.1007305f * M * T + 0.1524331f * T * T - 2.693114f * B * M * T
                 + 7.527413f * B * T * T + 0.05386229f * M * M * T - 0.08591358f * M * T * T
                 + 3.191489f * B * M * T * T - 0.06382979f * M * M * T * T;
    s_tone_a[2] =  0.05677118f + 2.880133f * B - 0.0170887f * M + 0.1426474f * T
                 + 2.0547f * B * M + 7.236303f * B * T - 0.04109401f * M * M
                 - 0.09565948f * M * T - 0.1475537f * T * T + 2.489864f * B * M * T
                 - 7.472587f * B * T * T - 0.04979729f * M * M * T + 0.08642684f * M * T * T
                 - 3.191489f * B * M * T * T + 0.06382979f * M * M * T * T;
    s_tone_a[3] = -0.01699426f - 0.8837728f * B + 0.005286202f * M - 0.04312783f * T
                 - 0.6438347f * B * M - 2.241541f * B * T + 0.01287669f * M * M
                 + 0.03016315f * M * T + 0.04756689f * T * T - 0.7622047f * B * M * T
                 + 2.472587f * B * T * T + 0.01524409f * M * M * T - 0.02898003f * M * T * T
                 + 1.06383f * B * M * T * T - 0.0212766f * M * M * T * T;
}

/* Reconstructed from sub_000321D0: 2-band shelving EQ (fL=80 Hz @ 0 dB, fH=2000 Hz @ -6..+6 dB) */
static void update_presence_filter(void)
{
    float p = s_pres_cur;
    float g_h, g_l;
    float wh, wl;
    float k_ha, k_hb, k_la, k_lb;
    float al0, al1, ah0, ah1;
    float bl0, bl1, bh0, bh1;
    float a0, a1, a2;
    float b0, b1, b2;

    if (p == 0.0f) {
        p = 0.01f;
        s_pres_cur = p;
    }

    g_h = powf(10.0f, (p * 12.0f - 6.0f) / 20.0f);
    g_l = powf(10.0f, 0.0f);

    wh = tanf(0.1424759f);   /* tan(pi * 2000 / 44100) */
    wl = tanf(0.005699034f); /* tan(pi * 80 / 44100) */

    k_ha = 2.0f / (g_h + 1.0f);
    k_hb = 2.0f / ((1.0f / g_h) + 1.0f);
    k_la = 2.0f / (g_l + 1.0f);
    k_lb = 2.0f / ((1.0f / g_l) + 1.0f);

    al0 = 1.0f + wl * k_la;
    al1 = wl * k_la - 1.0f;
    ah0 = wh + k_ha;
    ah1 = wh - k_ha;

    bl0 = 1.0f + wl * k_lb;
    bl1 = wl * k_lb - 1.0f;
    bh0 = wh + k_hb;
    bh1 = wh - k_hb;

    a0 = ah0 * al0;
    a1 = ah0 * al1 + ah1 * al0;
    a2 = ah1 * al1;

    b0 = bh0 * bl1;
    b1 = bh0 * bl0 + bh1 * bl1;
    b2 = bh1 * bl0;

    s_pres_b[0] = b0 / a0;
    s_pres_b[1] = b1 / a0;
    s_pres_b[2] = b2 / a0;

    s_pres_a[0] = a1 / a0;
    s_pres_a[1] = a2 / a0;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Engle_Saga_2_init(uint16_t *knob, uint16_t *tapTempo)
{
    float w0 = 0.3561896f; /* 2*pi * 2500 / 44100 */
    float alpha;
    float cos_w0;

    (void)tapTempo;

    s_gain_cur   = pow2[knob[0]];
    s_pres_cur   = (float)knob[1] * d255;
    s_master_cur = (float)knob[2] * d255;
    s_bass_cur   = pow2[knob[3]];
    s_mid_cur    = (float)knob[4] * d255;
    s_treb_cur   = (float)knob[5] * d255;

    s_ws_x_cur  = 0.0f;
    s_ws_x_prev = 0.0f;

    memset(s_pre1_x,  0, sizeof(s_pre1_x));
    memset(s_pre1_y,  0, sizeof(s_pre1_y));
    memset(s_pre2_x,  0, sizeof(s_pre2_x));
    memset(s_pre2_y,  0, sizeof(s_pre2_y));
    memset(s_lpf_x,   0, sizeof(s_lpf_x));
    memset(s_lpf_y,   0, sizeof(s_lpf_y));
    memset(s_tone_x,  0, sizeof(s_tone_x));
    memset(s_tone_y,  0, sizeof(s_tone_y));
    memset(s_pres_x,  0, sizeof(s_pres_x));
    memset(s_pres_y,  0, sizeof(s_pres_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_post3_x, 0, sizeof(s_post3_x));
    memset(s_post3_y, 0, sizeof(s_post3_y));
    memset(s_post4_x, 0, sizeof(s_post4_x));
    memset(s_post4_y, 0, sizeof(s_post4_y));
    memset(s_fir_buf, 0, sizeof(s_fir_buf));

    s_pre1_b[0] =  3776.153f;
    s_pre1_b[1] = -7508.197f;
    s_pre1_b[2] =  3732.237f;
    s_pre1_a[0] = -1.940287f;
    s_pre1_a[1] =  0.9413199f;

    update_pre_gain_filter(s_gain_cur);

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

    s_post1_b[0] =  0.741546f;
    s_post1_b[1] = -1.459206f;
    s_post1_b[2] =  0.7183042f;
    s_post1_a[0] = -1.985231f;
    s_post1_a[1] =  0.9854355f;

    s_post2_b[0] =  0.933745f;
    s_post2_b[1] = -1.459206f;
    s_post2_b[2] =  0.5279854f;
    s_post2_a[0] =  0.0592442f;
    s_post2_a[1] =  0.1982725f;

    s_post3_b[0] =  1.459206f;
    s_post3_b[1] = -0.0183626f;
    s_post3_b[2] =  0.0001162f;
    s_post3_a[0] = -1.426184f;
    s_post3_a[1] =  0.4441453f;

    s_post4_b[0] =  1.370594f;
    s_post4_b[1] =  1.459206f;
    s_post4_b[2] =  0.3519017f;
    s_post4_a[0] =  1.187089f;
    s_post4_a[1] =  0.4799929f;
}

void Engle_Saga_2_process(float *data,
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

    s_gain_target   = pow2[knob[0]];
    s_pres_target   = (float)knob[1] * d255;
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
                update_pre_gain_filter(s_gain_cur);
            }

            if (s_treb_cur != s_treb_target ||
                s_bass_cur != s_bass_target ||
                s_mid_cur  != s_mid_target) {
                s_bass_cur = s_bass_target;
                update_tone_stack();
            }

            if (s_pres_cur != s_pres_target) {
                s_pres_cur = s_pres_target;
                update_presence_filter();
            }

            y = data[i];
            y = biquad_norm_step(y,   s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
            y = iir3_unnorm_step(y,   s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
            y = biquad_unnorm_step(y, s_lpf_b,  s_lpf_a,  s_lpf_x,  s_lpf_y);
            y = y * 0.5f * s_gain_cur;
            y = waveshape_4x(y);
            y = iir3_unnorm_step(y,   s_tone_b, s_tone_a, s_tone_x, s_tone_y);
            y = y * 4.0f * s_master_cur;
            y = biquad_norm_step(y,   s_pres_b,  s_pres_a,  s_pres_x,  s_pres_y);
            y = biquad_norm_step(y,   s_post1_b, s_post1_a, s_post1_x, s_post1_y);
            y = biquad_norm_step(y,   s_post2_b, s_post2_a, s_post2_x, s_post2_y);
            y = biquad_norm_step(y,   s_post3_b, s_post3_a, s_post3_x, s_post3_y);
            y = biquad_norm_step(y,   s_post4_b, s_post4_a, s_post4_x, s_post4_y);
            y *= 0.65f;

            data[i]     = y;
            data[i + 1] = y;
        }
    }
}
