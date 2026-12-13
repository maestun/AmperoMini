/*
 * Decompiled Ampero Mini DSP Effect: Voxy 30HW Norm (internal: Voxy30HWNorm)
 * Primary slot: AMP[3] (16016 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: None
 * Entry points: Voxy_30HW_Norm_init @ 0x00031A09, Voxy_30HW_Norm_process @ 0x00031DED
 *
 * Knobs (4):
 *   knob[0] = Volume   (0..255 -> pow2[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Tone Cut (0..255 -> pow3[knob[1]], slewed +-0.0001/sample)
 *   knob[2] = Master   (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *   knob[3] = Bright   (0/1 switch -> 0.0f Off / !=0.0f On, direct)
 *
 * Architecture (Vox AC30 Hand-Wired Normal-channel tube amp model):
 *   Mono-in (L) * 1.1 -> Pre-EQ Biquads 1 & 2
 *   -> Volume / Bright-Switch Filter (1st-order Off / 2nd-order On)
 *   -> * Master -> Tone Cut 2 kHz Shelf Biquad
 *   -> Envelope Follower (|y_tc| -> 2nd-order critically damped LPF)
 *   -> 4x Oversampled Env-Modulated Exponential Tube Waveshaper
 *   + 40-tap 15 kHz AA FIR -> Tone Cut 10 kHz Peaking EQ Biquad
 *   -> Post-EQ Biquads 3, 4, 5 -> * 50.0f -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* Oversampling & parameter state (AMP_RAM+0x00..+0x27) */
static float s_os_x_cur;        /* +0x00 */
static float s_os_x_prev;       /* +0x04 */
static float s_vol_target;      /* +0x08 */
static float s_vol_cur;         /* +0x0C */
static float s_tonecut_target;  /* +0x10 */
static float s_tonecut_cur;     /* +0x14 */
static float s_master_target;   /* +0x18 */
static float s_master_cur;      /* +0x1C */
static float s_bright_target;   /* +0x20 */
static float s_bright_cur;      /* +0x24 */

/* Fixed biquad denominators (AMP_RAM+0x28..+0x34, +0x60..+0x7C) */
static float s_bq1_a[2];        /* +0x28..+0x2C: { -1.426531f, 0.4273275f } */
static float s_bq2_a[2];        /* +0x30..+0x34: { 0.7421281f, 0.0126189f } */

/* Stage 3a: Normal Volume 1st-order HPF (AMP_RAM+0x38..+0x54) */
static float s_vol_f1_b[2];     /* +0x38..+0x3C */
static float s_vol_f1_a[2];     /* +0x40..+0x44: { 1.0f, -0.9995177f } */
static float s_vol_f1_x[2];     /* +0x48..+0x4C */
static float s_vol_f1_y[2];     /* +0x50..+0x54 */

/* Tone Cut shelf & post-EQ denominators (AMP_RAM+0x58..+0x7C) */
static float s_tonecut_a[2];    /* +0x58..+0x5C */
static float s_bq3_a[2];        /* +0x60..+0x64: { -1.996199f, 0.9963131f } */
static float s_bq4_a[2];        /* +0x68..+0x6C: { -0.9334179f, 0.02411f } */
static float s_bq5_a[2];        /* +0x70..+0x74: { 1.244402f, 0.6411806f } */
static float s_env_a[2];        /* +0x78..+0x7C */

/* Stage 1: Fixed Pre-EQ Biquad 1 (AMP_RAM+0x80..+0xA0) */
static float s_bq1_b[3];        /* +0x80..+0x88: { 6.593889f, -9.447031f, 2.856721f } */
static float s_bq1_x[3];        /* +0x8C..+0x94 */
static float s_bq1_y[3];        /* +0x98..+0xA0 */

/* Stage 2: Fixed Pre-EQ Biquad 2 (AMP_RAM+0xA4..+0xC4) */
static float s_bq2_b[3];        /* +0xA4..+0xAC: { 9.447031f, 8.167877f, 0.8710531f } */
static float s_bq2_x[3];        /* +0xB0..+0xB8 */
static float s_bq2_y[3];        /* +0xBC..+0xC4 */

/* Stage 3b: Bright-switch Volume 2nd-order biquad (AMP_RAM+0xC8..+0xF4) */
static float s_vol_bq_b[3];     /* +0xC8..+0xD0 */
static float s_vol_bq_a[3];     /* +0xD4..+0xDC */
static float s_vol_bq_x[3];     /* +0xE0..+0xE8 */
static float s_vol_bq_y[3];     /* +0xEC..+0xF4 */

/* Stage 4: Tone Cut 2 kHz Shelf Biquad (AMP_RAM+0xF8..+0x118) */
static float s_tonecut_b[3];    /* +0xF8..+0x100 */
static float s_tonecut_x[3];    /* +0x104..+0x10C */
static float s_tonecut_y[3];    /* +0x110..+0x118 */

/* Stage 7: Tone Cut 10 kHz Peaking EQ Biquad (AMP_RAM+0x11C..+0x148) */
static float s_peq_b[3];        /* +0x11C..+0x124 */
static float s_peq_a[3];        /* +0x128..+0x130 */
static float s_peq_x[3];        /* +0x134..+0x13C */
static float s_peq_y[3];        /* +0x140..+0x148 */

/* Stages 8-10: Fixed Post-EQ Biquads 3, 4, 5 (AMP_RAM+0x14C..+0x1B4) */
static float s_bq3_b[3];        /* +0x14C..+0x154: { 0.6760959f, -1.347476f, 0.6714524f } */
static float s_bq3_x[3];        /* +0x158..+0x160 */
static float s_bq3_y[3];        /* +0x164..+0x16C */

static float s_bq4_b[3];        /* +0x170..+0x178: { 1.347476f, -1.335348f, 0.0936373f } */
static float s_bq4_x[3];        /* +0x17C..+0x184 */
static float s_bq4_y[3];        /* +0x188..+0x190 */

static float s_bq5_b[3];        /* +0x194..+0x19C: { 1.094736f, 1.347476f, 0.630086f } */
static float s_bq5_x[3];        /* +0x1A0..+0x1A8 */
static float s_bq5_y[3];        /* +0x1AC..+0x1B4 */

/* Stage 5: Envelope follower 2nd-order LPF (AMP_RAM+0x1B8..+0x1D8) */
static float s_env_b[3];        /* +0x1B8..+0x1C0 */
static float s_env_x[3];        /* +0x1C4..+0x1CC */
static float s_env_y[3];        /* +0x1D0..+0x1D8 */

/* Stage 6: 40-tap 15 kHz anti-aliasing FIR delay line (AMP_RAM+0x1DC..+0x27B) */
static float s_aa_buf[40];      /* +0x1DC (160 bytes) */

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

static float iir1_df1_a0(float x0, const float b[2], const float a[2],
                         float x[2], float y[2])
{
    x[0] = x0;
    float y0 = (b[0] * x0 + b[1] * x[1] - a[1] * y[1]) / a[0];
    x[1] = x0;
    y[1] = y0;
    return y0;
}

static void update_volume_filters(float v)
{
    float v2 = v * v;

    /* Bright Off: 1st-order HPF */
    s_vol_f1_b[0] = v * 0.9997588f;
    s_vol_f1_b[1] = v * -0.9997588f;
    s_vol_f1_a[0] = 1.0f;
    s_vol_f1_a[1] = -0.9995177f;

    /* Bright On: 2nd-order bright-cap biquad */
    s_vol_bq_b[0] = v2 - v * 1.022676f;
    s_vol_bq_b[1] = (v2 * -2.0f + v * 2.0f) - 1.094019e-05f;
    s_vol_bq_b[2] = v2 - v * 0.9773243f;

    s_vol_bq_a[0] = (v2 - v * 0.9997588f) - 0.02292244f;
    s_vol_bq_a[1] = v2 * -2.0f + v * 2.0f;
    s_vol_bq_a[2] = (v2 - v * 1.000241f) + 0.0229115f;
}

/* Recompute Tone Cut 2 kHz shelf biquad (matches sub_0003268C) */
static void update_tonecut_shelf(float tc)
{
    float g1 = powf(10.0f, (15.0f - tc * 50.0f) / 20.0f);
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

    s_tonecut_b[0] = (n2p * n1m) / a0;
    s_tonecut_b[1] = (n2p * n1p + n2m * n1m) / a0;
    s_tonecut_b[2] = (n2m * n1p) / a0;
    s_tonecut_a[0] = (d2p * d1m + d2m * d1p) / a0;
    s_tonecut_a[1] = (d2m * d1m) / a0;
}

/* Recompute Tone Cut 10 kHz RBJ peaking EQ (matches sub_000327B0 & inline update) */
static void update_tonecut_peq(float tc)
{
    float A = powf(10.0f, (tc * -13.0f) / 40.0f);
    float w0 = 1.424759f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);

    s_peq_b[0] = 1.0f + alpha * A;
    s_peq_b[1] = cos_w0 * -2.0f;
    s_peq_b[2] = 1.0f - alpha * A;

    s_peq_a[0] = alpha / A + 1.0f;
    s_peq_a[1] = cosf(w0) * -2.0f;
    s_peq_a[2] = 1.0f - alpha / A;
}

static float waveshape_voxy30(float u, float k, float norm)
{
    float w;
    if (u > 0.0f) {
        w = (1.0f - expf(-k * u)) * 0.1f;
    } else {
        w = -(0.1f * (1.0f - expf(u * k)));
    }
    return w * norm;
}

static float oversample_4x_voxy30(float x_cur, float x_prev, float env)
{
    float k = 0.3f + env * 1.5f;
    float norm = 1.0f / (1.0f + k * 3.0f);
    if (norm < 0.17f) {
        norm = 0.17f;
    }

    float dx = (x_cur - x_prev) / 3.0f;
    float u[4] = { x_prev, x_prev + dx, x_prev + dx * 2.0f, x_prev + dx * 3.0f };
    float c[4];

    c[0] = waveshape_voxy30(u[0], k, norm);
    c[1] = waveshape_voxy30(u[1], k, norm);
    c[2] = waveshape_voxy30(u[2], k, norm);
    c[3] = waveshape_voxy30(u[3], k, norm);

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

void Voxy_30HW_Norm_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur     = pow2[knob[0]];
    s_tonecut_cur = pow3[knob[1]];
    s_master_cur  = (float)knob[2] * 0.003921569f;
    s_bright_cur  = (float)knob[3];

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    memset(s_bq1_x, 0, sizeof(s_bq1_x));
    memset(s_bq1_y, 0, sizeof(s_bq1_y));
    memset(s_bq2_x, 0, sizeof(s_bq2_x));
    memset(s_bq2_y, 0, sizeof(s_bq2_y));
    memset(s_vol_f1_x, 0, sizeof(s_vol_f1_x));
    memset(s_vol_f1_y, 0, sizeof(s_vol_f1_y));
    memset(s_vol_bq_x, 0, sizeof(s_vol_bq_x));
    memset(s_vol_bq_y, 0, sizeof(s_vol_bq_y));
    memset(s_tonecut_x, 0, sizeof(s_tonecut_x));
    memset(s_tonecut_y, 0, sizeof(s_tonecut_y));
    memset(s_peq_x, 0, sizeof(s_peq_x));
    memset(s_peq_y, 0, sizeof(s_peq_y));
    memset(s_bq3_x, 0, sizeof(s_bq3_x));
    memset(s_bq3_y, 0, sizeof(s_bq3_y));
    memset(s_bq4_x, 0, sizeof(s_bq4_x));
    memset(s_bq4_y, 0, sizeof(s_bq4_y));
    memset(s_bq5_x, 0, sizeof(s_bq5_x));
    memset(s_bq5_y, 0, sizeof(s_bq5_y));
    memset(s_env_x, 0, sizeof(s_env_x));
    memset(s_env_y, 0, sizeof(s_env_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Stages 1-2: Fixed Pre-EQ Biquads 1 & 2 */
    s_bq1_b[0] =  6.593889f;
    s_bq1_b[1] = -9.447031f;
    s_bq1_b[2] =  2.856721f;
    s_bq1_a[0] = -1.426531f;
    s_bq1_a[1] =  0.4273275f;

    s_bq2_b[0] =  9.447031f;
    s_bq2_b[1] =  8.167877f;
    s_bq2_b[2] =  0.8710531f;
    s_bq2_a[0] =  0.7421281f;
    s_bq2_a[1] =  0.0126189f;

    /* Stage 3: Volume / Bright-switch filters */
    update_volume_filters(s_vol_cur);

    /* Stages 4 & 7: Tone Cut shelf + 10 kHz peaking EQ */
    update_tonecut_shelf(s_tonecut_cur);
    update_tonecut_peq(s_tonecut_cur);

    /* Stages 8-10: Fixed Post-EQ Biquads 3, 4, 5 */
    s_bq3_b[0] =  0.6760959f;
    s_bq3_b[1] = -1.347476f;
    s_bq3_b[2] =  0.6714524f;
    s_bq3_a[0] = -1.996199f;
    s_bq3_a[1] =  0.9963131f;

    s_bq4_b[0] =  1.347476f;
    s_bq4_b[1] = -1.335348f;
    s_bq4_b[2] =  0.0936373f;
    s_bq4_a[0] = -0.9334179f;
    s_bq4_a[1] =  0.02411f;

    s_bq5_b[0] =  1.094736f;
    s_bq5_b[1] =  1.347476f;
    s_bq5_b[2] =  0.630086f;
    s_bq5_a[0] =  1.244402f;
    s_bq5_a[1] =  0.6411806f;

    /* Stage 5: Envelope follower 2nd-order LPF */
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

void Voxy_30HW_Norm_process(float *data,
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

    s_vol_target     = pow2[knob[0]];
    s_tonecut_target = pow3[knob[1]];
    s_master_target  = (float)knob[2] * 0.003921569f;
    s_bright_target  = (float)knob[3];

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float vol_prev = s_vol_cur;
        s_vol_cur      = ramp_param(s_vol_cur, s_vol_target, 0.0001f);
        float tc_prev  = s_tonecut_cur;
        s_tonecut_cur  = ramp_param(s_tonecut_cur, s_tonecut_target, 0.0001f);
        s_master_cur   = ramp_param(s_master_cur, s_master_target, 0.0001f);
        s_bright_cur   = s_bright_target;

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_vol_cur != vol_prev) {
            update_volume_filters(s_vol_cur);
        }

        if (s_tonecut_cur != tc_prev) {
            update_tonecut_shelf(s_tonecut_cur);
            update_tonecut_peq(s_tonecut_cur);
        }

        float x_in = data[i];

        /* Stages 1-2: Fixed Pre-EQ Biquads 1 & 2 */
        float y1 = biquad_df1(x_in * 1.1f, s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);
        float y2 = biquad_df1(y1, s_bq2_b, s_bq2_a, s_bq2_x, s_bq2_y);

        /* Stage 3: Volume / Bright-switch filter */
        float y_vol;
        if (s_bright_cur == 0.0f) {
            y_vol = iir1_df1_a0(y2, s_vol_f1_b, s_vol_f1_a, s_vol_f1_x, s_vol_f1_y);
        } else {
            y_vol = biquad_df1_a0(y2, s_vol_bq_b, s_vol_bq_a, s_vol_bq_x, s_vol_bq_y);
        }

        /* Stage 4: Master level & Tone Cut 2 kHz shelf */
        float y_tc = biquad_df1(y_vol * s_master_cur, s_tonecut_b, s_tonecut_a,
                                s_tonecut_x, s_tonecut_y);

        /* Stage 5: Envelope follower on |y_tc| */
        float env = biquad_df1(fabsf(y_tc), s_env_b, s_env_a, s_env_x, s_env_y);

        /* Stage 6: 4x oversampled env-modulated waveshaper + 40-tap 15 kHz AA FIR */
        s_os_x_cur = y_tc;
        float y_aa = oversample_4x_voxy30(s_os_x_cur, s_os_x_prev, env);
        s_os_x_prev = s_os_x_cur;

        /* Stage 7: Tone Cut 10 kHz RBJ Peaking EQ */
        float y_peq = biquad_df1_a0(y_aa, s_peq_b, s_peq_a, s_peq_x, s_peq_y);

        /* Stages 8-10: Fixed Post-EQ Biquads 3, 4, 5 */
        float y3 = biquad_df1(y_peq, s_bq3_b, s_bq3_a, s_bq3_x, s_bq3_y);
        float y4 = biquad_df1(y3, s_bq4_b, s_bq4_a, s_bq4_x, s_bq4_y);
        float y5 = biquad_df1(y4, s_bq5_b, s_bq5_a, s_bq5_x, s_bq5_y);

        /* Output scaling, dual-mono write */
        float out = y5 * 50.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
