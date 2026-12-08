/*
 * Decompiled Ampero Mini DSP Effect: Voxy 30HW TB (internal: Voxy30HWTB)
 * Primary slot: AMP[11] (17520 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Voxy_30HW_TB_init @ 0x00031A09, Voxy_30HW_TB_process @ 0x00031EA5
 *
 * Knobs (6):
 *   knob[0] = Volume   (0..255 -> pow2[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Tone Cut (0..255 -> pow3[knob[1]], slewed +-0.0001/sample)
 *   knob[2] = Master   (0..255 -> (float)knob[2] * d255, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow3[knob[3]] * 0.9f, slewed +-0.0001/sample)
 *   knob[4] = Treble   (0..255 -> pow3[knob[4]], slewed +-0.0001/sample)
 *   knob[5] = Char     (0..255 -> (float)knob[5], unsmoothed: 0=Top Boost tonestack ON, !=0=tonestack bypassed)
 *
 * Architecture (Vox AC30HW Top Boost model):
 *   Mono-in (L) -> *1.1 -> 2 fixed pre-EQ biquads -> Volume-dependent preamp biquad
 *   -> [Char == 0: 3rd-order Bass/Treble Top Boost tonestack IIR]
 *   -> *6.0 * Master -> Tone Cut 2 kHz bilinear shelf biquad
 *   -> Rectified 2nd-order envelope follower (tau ~ 10 ms) modulating clipper hardness k = 6.0 + 5.0*env
 *   -> 4x linear-interpolated oversampled exponential soft clipper (+-0.1*(1 - exp(-k*|u|)) * post_scale)
 *      + 40-tap 15 kHz anti-aliasing FIR (coeffAntiAliasing4x15k)
 *   -> Tone Cut 10 kHz peaking EQ biquad -> 5 cascaded fixed post-voicing biquads
 *   -> *70.0 -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 772 bytes)
 * ============================================================================ */

/* 4x oversampler input history (AMP_RAM+0x000..+0x004) */
static float s_os_x_cur;         /* +0x000 */
static float s_os_x_prev;        /* +0x004 */

/* Smoothed / active parameters (AMP_RAM+0x008..+0x034) */
static float s_vol_target;       /* +0x008 */
static float s_vol_cur;          /* +0x00C */
static float s_bass_target;      /* +0x010 */
static float s_bass_cur;         /* +0x014 */
static float s_treble_target;    /* +0x018 */
static float s_treble_cur;       /* +0x01C */
static float s_tonecut_target;   /* +0x020 */
static float s_tonecut_cur;      /* +0x024 */
static float s_master_target;    /* +0x028 */
static float s_master_cur;       /* +0x02C */
static float s_char_target;      /* +0x030 */
static float s_char_cur;         /* +0x034 */

/* Feedback coefficients a[1..2] (a0 = 1.0) for normalized biquads (AMP_RAM+0x038..+0x07C) */
static float s_pre1_a[2];        /* +0x038..+0x03C: { -1.426531f,  0.4273275f } */
static float s_pre2_a[2];        /* +0x040..+0x044: {  0.7421281f, 0.0126189f } */
static float s_tonecut1_a[2];    /* +0x048..+0x04C: updated by Tone Cut shelf */
static float s_post1_a[2];       /* +0x050..+0x054: { -1.995416f,  0.9955151f } */
static float s_post2_a[2];       /* +0x058..+0x05C: { -1.598948f,  0.9117234f } */
static float s_post3_a[2];       /* +0x060..+0x064: { -0.4935801f, 0.232331f  } */
static float s_post4_a[2];       /* +0x068..+0x06C: {  0.8192653f, 0.2567372f } */
static float s_post5_a[2];       /* +0x070..+0x074: {  1.340788f,  0.5161586f } */
static float s_env_lpf_a[2];     /* +0x078..+0x07C: { -2*c, c^2 } */

/* Stage 1: Fixed Pre-EQ biquad 1 (AMP_RAM+0x080..+0x0A0) */
static float s_pre1_b[3];        /* +0x080..+0x088: { 6.593889f, -9.447031f, 2.856721f } */
static float s_pre1_x[3];        /* +0x08C..+0x094 */
static float s_pre1_y[3];        /* +0x098..+0x0A0 */

/* Stage 2: Fixed Pre-EQ biquad 2 (AMP_RAM+0x0A4..+0x0C4) */
static float s_pre2_b[3];        /* +0x0A4..+0x0AC: { 9.447031f, 8.167877f, 0.8710531f } */
static float s_pre2_x[3];        /* +0x0B0..+0x0B8 */
static float s_pre2_y[3];        /* +0x0BC..+0x0C4 */

/* Stage 3: Volume-dependent preamp biquad (unnormalized) (AMP_RAM+0x0C8..+0x0F4) */
static float s_vol_b[3];         /* +0x0C8..+0x0D0 */
static float s_vol_a[3];         /* +0x0D4..+0x0DC */
static float s_vol_x[3];         /* +0x0E0..+0x0E8 */
static float s_vol_y[3];         /* +0x0EC..+0x0F4 */

/* Stage 4: 3rd-order Bass/Treble Top Boost tonestack (unnormalized) (AMP_RAM+0x0F8..+0x134) */
static float s_ts_b[4];          /* +0x0F8..+0x104 */
static float s_ts_a[4];          /* +0x108..+0x114 */
static float s_ts_x[4];          /* +0x118..+0x124 */
static float s_ts_y[4];          /* +0x128..+0x134 */

/* Stage 5: Tone Cut 2 kHz bilinear shelf biquad (AMP_RAM+0x138..+0x158) */
static float s_tonecut1_b[3];    /* +0x138..+0x140 */
static float s_tonecut1_x[3];    /* +0x144..+0x14C */
static float s_tonecut1_y[3];    /* +0x150..+0x158 */

/* Stage 7: Tone Cut 10 kHz peaking EQ biquad (unnormalized) (AMP_RAM+0x15C..+0x188) */
static float s_tonecut2_b[3];    /* +0x15C..+0x164 */
static float s_tonecut2_a[3];    /* +0x168..+0x170 */
static float s_tonecut2_x[3];    /* +0x174..+0x17C */
static float s_tonecut2_y[3];    /* +0x180..+0x188 */

/* Stage 8a..8e: 5 cascaded fixed post-voicing biquads (AMP_RAM+0x18C..+0x23C) */
static float s_post1_b[3];       /* +0x18C..+0x194: { 0.7166045f, -1.427479f, 0.7109452f } */
static float s_post1_x[3];       /* +0x198..+0x1A0 */
static float s_post1_y[3];       /* +0x1A4..+0x1AC */

static float s_post2_b[3];       /* +0x1B0..+0x1B8: { 0.8948262f, -1.427479f, 0.8120898f } */
static float s_post2_x[3];       /* +0x1BC..+0x1C4 */
static float s_post2_y[3];       /* +0x1C8..+0x1D0 */

static float s_post3_b[3];       /* +0x1D4..+0x1DC: { 1.427479f, -0.1420228f, 0.0195656f } */
static float s_post3_x[3];       /* +0x1E0..+0x1E8 */
static float s_post3_y[3];       /* +0x1EC..+0x1F4 */

static float s_post4_b[3];       /* +0x1F8..+0x200: { 1.427479f, 0.1004903f, 0.0046343f } */
static float s_post4_x[3];       /* +0x204..+0x20C */
static float s_post4_y[3];       /* +0x210..+0x218 */

static float s_post5_b[3];       /* +0x21C..+0x224: { 0.890276f, 1.427479f, 0.6107417f } */
static float s_post5_x[3];       /* +0x228..+0x230 */
static float s_post5_y[3];       /* +0x234..+0x23C */

/* Stage 6 envelope follower: 2nd-order critically damped LPF (AMP_RAM+0x240..+0x260) */
static float s_env_lpf_b[3];     /* +0x240..+0x248: { (1-c)^2, 0.0f, 0.0f } */
static float s_env_lpf_x[3];     /* +0x24C..+0x254 */
static float s_env_lpf_y[3];     /* +0x258..+0x260 */

/* Stage 6: 40-tap anti-aliasing FIR delay line (AMP_RAM+0x264..+0x303) */
static float s_aa_buf[40];       /* +0x264 (160 bytes) */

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

static float biquad_df1_norm(float in,
                             const float b[3],
                             const float a12[2],
                             float x[3],
                             float y[3])
{
    x[0] = in;
    float out = b[0] * in + b[1] * x[1] + b[2] * x[2]
                - a12[0] * y[1] - a12[1] * y[2];
    y[0] = out;
    x[2] = x[1];
    x[1] = in;
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float biquad_df1_unnorm(float in,
                               const float b[3],
                               const float a[3],
                               float x[3],
                               float y[3])
{
    x[0] = in;
    float out = (b[0] * in + b[1] * x[1] + b[2] * x[2]
                 - a[1] * y[1] - a[2] * y[2]) / a[0];
    y[0] = out;
    x[2] = x[1];
    x[1] = in;
    y[2] = y[1];
    y[1] = out;
    return out;
}

static void update_vol_biquad(float vol)
{
    float v2 = vol * vol;

    s_vol_b[0] = v2 - vol * 1.377929f;
    s_vol_b[1] = -2.0f * v2 + vol * 2.0f;
    s_vol_b[2] = v2 - vol * 0.6220711f;

    s_vol_a[0] = v2 - vol * 0.9517538f - 0.4444089f;
    s_vol_a[1] = -2.0f * v2 + vol * 2.0f - 0.03646731f;
    s_vol_a[2] = v2 - vol * 1.048246f + 0.4079415f;
}

/* Reconstructs sub_00032BC0 */
static void update_tonestack_iir(float bass, float treble)
{
    float b2 = bass * bass;
    float b2_c = 0.9911131f * b2;
    float b2_3c = 2.973339f * b2;

    s_ts_b[0] = b2_c * treble - treble * 0.00103443f - bass * treble
                - bass * 0.140283f + b2 * 0.1403464f - 0.0001370405f;
    s_ts_b[1] = bass * 0.3558829f + treble * 0.001029112f
                + (bass * 3.002054f) * treble - b2_3c * treble
                - b2 * 0.3559217f + 8.770166e-05f;
    s_ts_b[2] = treble * 0.00103443f - bass * 0.2958068f
                - (bass * 3.004097f) * treble + b2_3c * treble
                + b2 * 0.2957434f + 0.0001370405f;
    s_ts_b[3] = bass * 0.08020683f - treble * 0.001029112f
                + (bass * 1.002043f) * treble - b2_c * treble
                - b2 * 0.08016807f - 8.770166e-05f;

    s_ts_a[0] = 1.370547f * b2 - 1.381514f * bass - 0.001421007f;
    s_ts_a[1] = -3.568348f * b2 + 3.599663f * bass + 0.0008659945f;
    s_ts_a[2] = 3.029995f * b2 - 3.05867f * bass + 0.001418441f;
    s_ts_a[3] = -0.8321937f * b2 + 0.8405258f * bass - 0.0008685599f;
}

/* Reconstructs sub_00032A9C: 2 kHz bilinear high-shelf / tilt filter */
static void update_tonecut_shelf(float tonecut)
{
    float g2 = powf(10.0f, (10.0f - 40.0f * tonecut) / 20.0f);
    float g1 = powf(10.0f, 0.0f);
    float sn = sinf(0.2849517f);

    float k2_num = 2.0f / (g2 + 1.0f);
    float k2_den = 2.0f / (1.0f / g2 + 1.0f);
    float k1_num = 2.0f / (g1 + 1.0f);
    float k1_den = 2.0f / (1.0f / g1 + 1.0f);

    float p_num = sn + k2_num;
    float p_den = sn - k2_num;
    float q_num = 1.0f + sn * k1_num;
    float q_den = sn * k1_num - 1.0f;

    float r_num = sn + k2_den;
    float r_den = sn - k2_den;
    float s_num = 1.0f + sn * k1_den;
    float s_den = sn * k1_den - 1.0f;

    float a0 = p_num * q_num;

    s_tonecut1_b[0] = (r_num * s_den) / a0;
    s_tonecut1_b[1] = (r_num * s_num + r_den * s_den) / a0;
    s_tonecut1_b[2] = (r_den * s_num) / a0;

    s_tonecut1_a[0] = (p_num * q_den + p_den * q_num) / a0;
    s_tonecut1_a[1] = (p_den * q_den) / a0;
}

/* Reconstructs sub_00032D94: 10 kHz peaking cut EQ */
static void update_tonecut_peak(float tonecut)
{
    float a_amp = powf(10.0f, (-12.0f * tonecut) / 40.0f);
    float w0 = 1.424759f;
    float alpha = sinf(w0) / 1.414f;
    float neg_two_cos = cosf(w0) * (-2.0f);
    float alpha_div_a = alpha / a_amp;

    s_tonecut2_b[0] = 1.0f + alpha * a_amp;
    s_tonecut2_b[1] = neg_two_cos;
    s_tonecut2_b[2] = 1.0f - alpha * a_amp;

    s_tonecut2_a[0] = 1.0f + alpha_div_a;
    s_tonecut2_a[1] = neg_two_cos;
    s_tonecut2_a[2] = 1.0f - alpha_div_a;
}

static float clip_sag_exp(float u, float k)
{
    if (u > 0.0f) {
        return (1.0f - expf(-k * u)) * 0.1f;
    } else {
        return (1.0f - expf(k * u)) * (-0.1f);
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Voxy_30HW_TB_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur     = pow2[knob[0]];
    s_tonecut_cur = pow3[knob[1]];
    s_master_cur  = (float)knob[2] * d255;
    s_bass_cur    = pow3[knob[3]] * 0.9f;
    s_treble_cur  = pow3[knob[4]];
    s_char_cur    = (float)knob[5];

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    /* Clear all filter delay lines and 40-tap FIR buffer */
    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_vol_x, 0, sizeof(s_vol_x));
    memset(s_vol_y, 0, sizeof(s_vol_y));
    memset(s_ts_x, 0, sizeof(s_ts_x));
    memset(s_ts_y, 0, sizeof(s_ts_y));
    memset(s_tonecut1_x, 0, sizeof(s_tonecut1_x));
    memset(s_tonecut1_y, 0, sizeof(s_tonecut1_y));
    memset(s_tonecut2_x, 0, sizeof(s_tonecut2_x));
    memset(s_tonecut2_y, 0, sizeof(s_tonecut2_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_post3_x, 0, sizeof(s_post3_x));
    memset(s_post3_y, 0, sizeof(s_post3_y));
    memset(s_post4_x, 0, sizeof(s_post4_x));
    memset(s_post4_y, 0, sizeof(s_post4_y));
    memset(s_post5_x, 0, sizeof(s_post5_x));
    memset(s_post5_y, 0, sizeof(s_post5_y));
    memset(s_env_lpf_x, 0, sizeof(s_env_lpf_x));
    memset(s_env_lpf_y, 0, sizeof(s_env_lpf_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Stage 1: Fixed Pre-EQ biquad 1 */
    s_pre1_b[0] =  6.593889f;
    s_pre1_b[1] = -9.447031f;
    s_pre1_b[2] =  2.856721f;
    s_pre1_a[0] = -1.426531f;
    s_pre1_a[1] =  0.4273275f;

    /* Stage 2: Fixed Pre-EQ biquad 2 */
    s_pre2_b[0] = 9.447031f;
    s_pre2_b[1] = 8.167877f;
    s_pre2_b[2] = 0.8710531f;
    s_pre2_a[0] = 0.7421281f;
    s_pre2_a[1] = 0.0126189f;

    /* Stage 3: Volume-dependent preamp biquad */
    update_vol_biquad(s_vol_cur);

    /* Stage 4: 3rd-order Bass/Treble Top Boost tonestack */
    update_tonestack_iir(s_bass_cur, s_treble_cur);

    /* Stages 5 & 7: Tone Cut shelf + 10 kHz peaking filters */
    update_tonecut_shelf(s_tonecut_cur);
    update_tonecut_peak(s_tonecut_cur);

    /* Stage 8: 5 cascaded fixed post-voicing biquads */
    s_post1_b[0] =  0.7166045f;
    s_post1_b[1] = -1.427479f;
    s_post1_b[2] =  0.7109452f;
    s_post1_a[0] = -1.995416f;
    s_post1_a[1] =  0.9955151f;

    s_post2_b[0] =  0.8948262f;
    s_post2_b[1] = -1.427479f;
    s_post2_b[2] =  0.8120898f;
    s_post2_a[0] = -1.598948f;
    s_post2_a[1] =  0.9117234f;

    s_post3_b[0] =  1.427479f;
    s_post3_b[1] = -0.1420228f;
    s_post3_b[2] =  0.0195656f;
    s_post3_a[0] = -0.4935801f;
    s_post3_a[1] =  0.232331f;

    s_post4_b[0] = 1.427479f;
    s_post4_b[1] = 0.1004903f;
    s_post4_b[2] = 0.0046343f;
    s_post4_a[0] = 0.8192653f;
    s_post4_a[1] = 0.2567372f;

    s_post5_b[0] = 0.890276f;
    s_post5_b[1] = 1.427479f;
    s_post5_b[2] = 0.6107417f;
    s_post5_a[0] = 1.340788f;
    s_post5_a[1] = 0.5161586f;

    /* Stage 6 envelope follower: 2nd-order critically damped LPF (tau ~ 10 ms) */
    float c = (float)exp(-log(9.0) / 441.0);
    float one_minus_c = 1.0f - c;
    s_env_lpf_b[0] = one_minus_c * one_minus_c;
    s_env_lpf_b[1] = 0.0f;
    s_env_lpf_b[2] = 0.0f;
    s_env_lpf_a[0] = -2.0f * c;
    s_env_lpf_a[1] = c * c;
}

void Voxy_30HW_TB_process(float *data,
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
    s_master_target  = (float)knob[2] * d255;
    s_bass_target    = pow3[knob[3]] * 0.9f;
    s_treble_target  = pow3[knob[4]];
    s_char_target    = (float)knob[5];

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Per-sample parameter smoothing (runs even when bypassed) */
        s_vol_cur     = ramp_param(s_vol_cur,     s_vol_target,     0.0001f);
        s_tonecut_cur = ramp_param(s_tonecut_cur, s_tonecut_target, 0.0001f);
        s_master_cur  = ramp_param(s_master_cur,  s_master_target,  0.0001f);
        s_bass_cur    = ramp_param(s_bass_cur,    s_bass_target,    0.0001f);
        s_treble_cur  = ramp_param(s_treble_cur,  s_treble_target,  0.0001f);
        s_char_cur    = s_char_target;

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_vol_cur != s_vol_target) {
            update_vol_biquad(s_vol_cur);
        }
        if (s_bass_cur != s_bass_target || s_treble_cur != s_treble_target) {
            update_tonestack_iir(s_bass_cur, s_treble_cur);
        }
        if (s_tonecut_cur != s_tonecut_target) {
            update_tonecut_shelf(s_tonecut_cur);
            update_tonecut_peak(s_tonecut_cur);
        }

        /* Stage 1: Input gain (*1.1) + Fixed Pre-EQ biquad 1 */
        float y1 = biquad_df1_norm(x_in * 1.1f, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);

        /* Stage 2: Fixed Pre-EQ biquad 2 */
        float y2 = biquad_df1_norm(y1, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);

        /* Stage 3: Volume-dependent preamp biquad */
        float y3 = biquad_df1_unnorm(y2, s_vol_b, s_vol_a, s_vol_x, s_vol_y);

        /* Stage 4: Char-gated 3rd-order Bass/Treble Top Boost tonestack */
        float y4 = y3;
        if (s_char_cur == 0.0f) {
            s_ts_x[0] = y3;
            y4 = (s_ts_b[0] * y3
                  + s_ts_b[1] * s_ts_x[1]
                  + s_ts_b[2] * s_ts_x[2]
                  + s_ts_b[3] * s_ts_x[3]
                  - s_ts_a[1] * s_ts_y[1]
                  - s_ts_a[2] * s_ts_y[2]
                  - s_ts_a[3] * s_ts_y[3]) / s_ts_a[0];
            s_ts_y[0] = y4;
            s_ts_x[3] = s_ts_x[2];
            s_ts_x[2] = s_ts_x[1];
            s_ts_x[1] = y3;
            s_ts_y[3] = s_ts_y[2];
            s_ts_y[2] = s_ts_y[1];
            s_ts_y[1] = y4;
        }

        /* Stage 5: Master drive (*6.0 * Master) + Tone Cut 2 kHz bilinear shelf */
        float y_tc1 = biquad_df1_norm(y4 * 6.0f * s_master_cur,
                                      s_tonecut1_b, s_tonecut1_a, s_tonecut1_x, s_tonecut1_y);

        /* Stage 6: Envelope-modulated 4x oversampled exponential clipper + 40-tap FIR */
        float y_env = biquad_df1_norm(fabsf(y_tc1),
                                      s_env_lpf_b, s_env_lpf_a, s_env_lpf_x, s_env_lpf_y);
        s_os_x_cur = y_tc1;

        float k = 6.0f + y_env * 5.0f;
        float post_scale = 1.0f / (1.0f + k * 3.0f);
        if (post_scale < 0.1f) {
            post_scale = 0.1f;
        }

        float x0 = s_os_x_prev;
        float dx = (s_os_x_cur - x0) / 3.0f;
        float c0 = clip_sag_exp(x0, k) * post_scale;
        float c1 = clip_sag_exp(x0 + dx, k) * post_scale;
        float c2 = clip_sag_exp(x0 + dx * 2.0f, k) * post_scale;
        float c3 = clip_sag_exp(x0 + dx * 3.0f, k) * post_scale;

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float dec = 0.0f;
        for (int j = 39; j >= 0; j--) {
            dec += coeffAntiAliasing4x15k[j] * s_aa_buf[j];
        }
        s_os_x_prev = s_os_x_cur;

        /* Stage 7: Tone Cut 10 kHz peaking cut EQ */
        float y_tc2 = biquad_df1_unnorm(dec, s_tonecut2_b, s_tonecut2_a, s_tonecut2_x, s_tonecut2_y);

        /* Stage 8: 5 cascaded fixed post-voicing biquads */
        float y_p1 = biquad_df1_norm(y_tc2, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        float y_p2 = biquad_df1_norm(y_p1,  s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        float y_p3 = biquad_df1_norm(y_p2,  s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        float y_p4 = biquad_df1_norm(y_p3,  s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        float y_p5 = biquad_df1_norm(y_p4,  s_post5_b, s_post5_a, s_post5_x, s_post5_y);

        /* Stage 9: Output makeup gain (*70.0) & dual-mono write */
        float out = y_p5 * 70.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
