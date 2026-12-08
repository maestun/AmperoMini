/*
 * Decompiled Ampero Mini DSP Effect: Marshell 45 Jump (internal: Marshell45Jump)
 * Primary slot: AMP[16] (12396 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Marshell_45_Jump_init @ 0x00030F99, Marshell_45_Jump_process @ 0x000314A9
 *
 * Knobs (6):
 *   knob[0] = Gain     (0..255 -> pow3[knob[0]], 0.5*pow3 for Normal channel)
 *   knob[1] = Presence (0..255 -> pow2[knob[1]])
 *   knob[2] = Output   (0..255 -> 0..1 linear, ramped 0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow3[knob[3]])
 *   knob[4] = Middle   (0..255 -> 0..1 linear)
 *   knob[5] = Treble   (0..255 -> 0..1 linear, ramped 0.0001/sample)
 *
 * Architecture (Marshall JTM45 Jumpered-Channel amp model):
 *   Mono-in (L) -> 3 fixed input pre-emphasis biquads (bq1 -> bq2 -> bq3)
 *   -> Parallel jumpered split:
 *        Bright ch: Gain-dependent 3rd-order IIR -> fixed biquad 4 -> fixed biquad 5
 *        Normal ch: (0.5*Gain) 1st-order HPF -> fixed 1500 Hz LPF biquad
 *   -> Sum * 0.13 -> 4x linear-interpolated OS exponential tube clipper 1 (+40/-40)
 *      + 40-tap 15 kHz AA FIR * 0.1
 *   -> 3rd-order Bass/Middle/Treble Marshall tone stack IIR
 *   -> 4x linear-interpolated OS soft clipper 2 (+1.5/-1.5, 1-(1-7|u|/1024)^1024)
 *      + 40-tap 15 kHz AA FIR
 *   -> Presence peaking EQ biquad -> 4 fixed post-EQ / cab-voice biquads
 *   -> * 0.5 * Output -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* Normal-channel 1st-order HPF feedback coeff (AMP_RAM+0x00) */
static float s_norm_a1;          /* +0x00: -0.9988669f */

/* 4x oversampler input histories (AMP_RAM+0x04..+0x10) */
static float s_os1_x_cur;        /* +0x04 */
static float s_os1_x_prev;       /* +0x08 */
static float s_os2_x_cur;        /* +0x0C */
static float s_os2_x_prev;       /* +0x10 */

/* Parameters (AMP_RAM+0x14..+0x48) */
static float s_gain_half_target; /* +0x14: 0.5f * pow3[knob[0]] */
static float s_gain_half_cur;    /* +0x18 */
static float s_gain_target;      /* +0x1C: pow3[knob[0]] */
static float s_gain_cur;         /* +0x20 */
static float s_bass_target;      /* +0x24: pow3[knob[3]] */
static float s_bass_cur;         /* +0x28 */
static float s_mid_target;       /* +0x2C: knob[4] * d255 */
static float s_mid_cur;          /* +0x30 */
static float s_treble_target;    /* +0x34: knob[5] * d255 */
static float s_treble_cur;       /* +0x38 (slewed +/-0.0001f/sample) */
static float s_pres_target;      /* +0x3C: pow2[knob[1]] */
static float s_pres_cur;         /* +0x40 */
static float s_out_target;       /* +0x44: knob[2] * d255 */
static float s_out_cur;          /* +0x48 (slewed +/-0.0001f/sample) */

/* Fixed & gain-dependent denominator coefficients (a1, a2) (AMP_RAM+0x4C..+0xA8) */
static float s_pre_bq1_a[2];     /* +0x4C..+0x50 */
static float s_pre_bq2_a[2];     /* +0x54..+0x58 */
static float s_pre_bq3_a[2];     /* +0x5C..+0x60 */

/* Normal-channel 1st-order HPF (AMP_RAM+0x64..+0x78) */
static float s_norm_1st_b[2];    /* +0x64..+0x68 */
static float s_norm_1st_x[2];    /* +0x6C..+0x70 */
static float s_norm_1st_y[2];    /* +0x74..+0x78 */

static float s_bright_bq1_a[2];  /* +0x7C..+0x80 */
static float s_bright_bq2_a[2];  /* +0x84..+0x88 */
static float s_post_bq1_a[2];    /* +0x8C..+0x90 */
static float s_post_bq2_a[2];    /* +0x94..+0x98 */
static float s_post_bq3_a[2];    /* +0x9C..+0xA0 */
static float s_post_bq4_a[2];    /* +0xA4..+0xA8 */

/* Input pre-emphasis biquads (AMP_RAM+0xAC..+0x114) */
static float s_pre_bq1_b[3];     /* +0xAC..+0xB4 */
static float s_pre_bq1_x[3];     /* +0xB8..+0xC0 */
static float s_pre_bq1_y[3];     /* +0xC4..+0xCC */

static float s_pre_bq2_b[3];     /* +0xD0..+0xD8 */
static float s_pre_bq2_x[3];     /* +0xDC..+0xE4 */
static float s_pre_bq2_y[3];     /* +0xE8..+0xF0 */

static float s_pre_bq3_b[3];     /* +0xF4..+0xFC */
static float s_pre_bq3_x[3];     /* +0x100..+0x108 */
static float s_pre_bq3_y[3];     /* +0x10C..+0x114 */

/* Normal-channel 1500 Hz LPF biquad (unnormalized) (AMP_RAM+0x118..+0x144) */
static float s_norm_lpf_b[3];    /* +0x118..+0x120 */
static float s_norm_lpf_a[3];    /* +0x124..+0x12C */
static float s_norm_lpf_x[3];    /* +0x130..+0x138 */
static float s_norm_lpf_y[3];    /* +0x13C..+0x144 */

/* Bright-channel 3rd-order Gain filter (AMP_RAM+0x148..+0x184) */
static float s_bright_3rd_b[4];  /* +0x148..+0x154 */
static float s_bright_3rd_a[4];  /* +0x158..+0x164 */
static float s_bright_3rd_x[4];  /* +0x168..+0x174 */
static float s_bright_3rd_y[4];  /* +0x178..+0x184 */

/* Bright-channel fixed post-gain biquads (AMP_RAM+0x188..+0x1CC) */
static float s_bright_bq1_b[3];  /* +0x188..+0x190 */
static float s_bright_bq1_x[3];  /* +0x194..+0x19C */
static float s_bright_bq1_y[3];  /* +0x1A0..+0x1A8 */

static float s_bright_bq2_b[3];  /* +0x1AC..+0x1B4 */
static float s_bright_bq2_x[3];  /* +0x1B8..+0x1C0 */
static float s_bright_bq2_y[3];  /* +0x1C4..+0x1CC */

/* 3rd-order Bass/Middle/Treble tone stack IIR (AMP_RAM+0x1D0..+0x20C) */
static float s_tone_b[4];        /* +0x1D0..+0x1DC */
static float s_tone_a[4];        /* +0x1E0..+0x1EC */
static float s_tone_x[4];        /* +0x1F0..+0x1FC */
static float s_tone_y[4];        /* +0x200..+0x20C */

/* Presence peaking EQ biquad (unnormalized) (AMP_RAM+0x210..+0x23C) */
static float s_pres_bq_b[3];     /* +0x210..+0x218 */
static float s_pres_bq_a[3];     /* +0x21C..+0x224 */
static float s_pres_bq_x[3];     /* +0x228..+0x230 */
static float s_pres_bq_y[3];     /* +0x234..+0x23C */

/* Post-power-amp fixed shaping biquads (AMP_RAM+0x240..+0x2CC) */
static float s_post_bq1_b[3];    /* +0x240..+0x248 */
static float s_post_bq1_x[3];    /* +0x24C..+0x254 */
static float s_post_bq1_y[3];    /* +0x258..+0x260 */

static float s_post_bq2_b[3];    /* +0x264..+0x26C */
static float s_post_bq2_x[3];    /* +0x270..+0x278 */
static float s_post_bq2_y[3];    /* +0x27C..+0x284 */

static float s_post_bq3_b[3];    /* +0x288..+0x290 */
static float s_post_bq3_x[3];    /* +0x294..+0x29C */
static float s_post_bq3_y[3];    /* +0x2A0..+0x2A8 */

static float s_post_bq4_b[3];    /* +0x2AC..+0x2B4 */
static float s_post_bq4_x[3];    /* +0x2B8..+0x2C0 */
static float s_post_bq4_y[3];    /* +0x2C4..+0x2CC */

/* 40-tap anti-aliasing FIR delay lines (AMP_RAM+0x2D0..+0x40C) */
static float s_aa1_buf[40];      /* +0x2D0 (160 bytes) */
static float s_aa2_buf[40];      /* +0x370 (160 bytes) */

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

static float biquad_df1_norm(float x,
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

static float biquad_df1_unnorm(float x,
                               const float b[3],
                               const float a[3],
                               float x_hist[3],
                               float y_hist[3])
{
    x_hist[0] = x;
    float y = (b[0] * x
               + b[1] * x_hist[1]
               + b[2] * x_hist[2]
               - a[1] * y_hist[1]
               - a[2] * y_hist[2]) / a[0];
    y_hist[0] = y;
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float iir3_df1_unnorm(float x,
                             const float b[4],
                             const float a[4],
                             float x_hist[4],
                             float y_hist[4])
{
    x_hist[0] = x;
    float y = (b[0] * x
               + b[1] * x_hist[1]
               + b[2] * x_hist[2]
               + b[3] * x_hist[3]
               - a[1] * y_hist[1]
               - a[2] * y_hist[2]
               - a[3] * y_hist[3]) / a[0];
    y_hist[0] = y;
    x_hist[3] = x_hist[2];
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[3] = y_hist[2];
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static void update_norm_gain_filter(float gain_half)
{
    s_norm_1st_b[0] =  0.9994334f * gain_half;
    s_norm_1st_b[1] = -0.9994334f * gain_half;
    s_norm_a1       = -0.9988669f;
}

/* Recomputes Bright-channel 3rd-order Gain IIR (matches sub_00032110) */
static void update_bright_gain_filter(float g)
{
    float g2 = g * g;

    s_bright_3rd_b[0] = g2 - 1.113379f * g;
    s_bright_3rd_b[1] = -2.845045f * g2 + 2.940855f * g;
    s_bright_3rd_b[2] =  2.690091f * g2 - 2.576712f * g;
    s_bright_3rd_b[3] = -0.8450453f * g2 + 0.7492352f * g;

    s_bright_3rd_a[0] = g2 - 0.9994331f * g - 0.1140099f;
    s_bright_3rd_a[1] = -2.845045f * g2 + 2.844566f * g + 0.09621494f;
    s_bright_3rd_a[2] =  2.690091f * g2 - 2.690658f * g + 0.1139899f;
    s_bright_3rd_a[3] = -0.8450453f * g2 + 0.8455244f * g - 0.09623486f;
}

/* Recomputes 3rd-order Bass/Middle/Treble tone stack IIR (matches sub_00032218) */
static void update_tone_stack(float B, float M, float T)
{
    float M2 = M * M;

    s_tone_b[0] = 0.01638156f * B + 0.01585626f * M + 0.02613953f * T
                  + 0.6224268f * B * M + B * T - 0.025f * M * T
                  - 0.01556067f * M2 + 0.000409539f;

    s_tone_b[1] = 0.075f * M * T - 0.04309267f * M - 0.07612805f * T
                  - 1.715284f * B * M - 3.0f * B * T - 0.01293493f * B
                  + 0.0428821f * M2 - 0.0003233732f;

    s_tone_b[2] = 0.0387866f * M - 0.01638156f * B + 0.07386047f * T
                  + 1.563288f * B * M + 3.0f * B * T - 0.075f * M * T
                  - 0.03908219f * M2 - 0.000409539f;

    s_tone_b[3] = 0.01293493f * B - 0.01155019f * M - 0.02387195f * T
                  - 0.4704304f * B * M - B * T + 0.025f * M * T
                  + 0.01176076f * M2 + 0.0003233732f;

    s_tone_a[0] =  1.18435f * B - 0.01334295f * M + 0.6224268f * B * M
                  - 0.01556067f * M2 + 0.03093968f;

    s_tone_a[1] =  0.03610654f * M - 3.180903f * B - 1.715284f * B * M
                  + 0.0428821f * M2 - 0.0804573f;

    s_tone_a[2] =  2.81565f * B - 0.03201419f * M + 1.563288f * B * M
                  - 0.03908219f * M2 + 0.06906418f;

    s_tone_a[3] =  0.009250599f * M - 0.8190966f * B - 0.4704304f * B * M
                  + 0.01176076f * M2 - 0.01953884f;
}

/* Recomputes Presence peaking EQ biquad (matches sub_00032464) */
static void update_presence_eq(float pres)
{
    const float w = 2.661164f;
    float A = powf(10.0f, (pres * 22.7f) / 40.0f);
    float sin_w = sinf(w);
    float cos_w = cosf(w);
    float alpha = sin_w / 0.3f;

    s_pres_bq_b[0] =  1.0f + alpha * A;
    s_pres_bq_b[1] = -2.0f * cos_w;
    s_pres_bq_b[2] =  1.0f - alpha * A;

    s_pres_bq_a[0] =  1.0f + alpha / A;
    s_pres_bq_a[1] = -2.0f * cos_w;
    s_pres_bq_a[2] =  1.0f - alpha / A;
}

static float clip_preamp_exp(float u)
{
    if (u >= 40.0f) {
        return 40.0f;
    }
    if (u <= -40.0f) {
        return -40.0f;
    }
    float a = (u < 0.0f) ? -u : u;
    if (u > 0.0f) {
        return (1.0f - expf(-0.2f * a)) * 40.0f;
    }
    return (1.0f - expf(-0.2f * a)) * -40.0f;
}

static float clip_poweramp_soft(float u)
{
    if (u >= 1.5f) {
        return 1.5f;
    }
    if (u <= -1.5f) {
        return -1.5f;
    }
    float a = (u < 0.0f) ? -u : u;
    float t = 1.0f - 7.0f * a * 0.0009765625f;
    for (int k = 0; k < 10; k++) {
        t *= t;
    }
    if (u > 0.0f) {
        return (1.0f - t) * 1.5f;
    }
    return (1.0f - t) * -1.5f;
}

static float decimate_4x_aa15k(float aa_buf[40], const float sub[4])
{
    memmove(&aa_buf[4], &aa_buf[0], 36 * sizeof(float));
    aa_buf[3] = sub[0];
    aa_buf[2] = sub[1];
    aa_buf[1] = sub[2];
    aa_buf[0] = sub[3];

    float acc = 0.0f;
    for (int k = 39; k >= 0; k--) {
        acc += coeffAntiAliasing4x15k[k] * aa_buf[k];
    }
    return acc;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Marshell_45_Jump_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    float g = pow3[knob[0]];
    s_gain_half_target = 0.5f * g;
    s_gain_half_cur    = s_gain_half_target;
    s_gain_target      = g;
    s_gain_cur         = g;
    s_pres_cur         = pow2[knob[1]];
    s_out_cur          = (float)knob[2] * d255;
    s_bass_cur         = pow3[knob[3]];
    s_mid_cur          = (float)knob[4] * d255;
    s_treble_cur       = (float)knob[5] * d255;

    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;
    s_os2_x_cur  = 0.0f;
    s_os2_x_prev = 0.0f;

    memset(s_pre_bq1_x, 0, sizeof(s_pre_bq1_x));
    memset(s_pre_bq1_y, 0, sizeof(s_pre_bq1_y));
    memset(s_pre_bq2_x, 0, sizeof(s_pre_bq2_x));
    memset(s_pre_bq2_y, 0, sizeof(s_pre_bq2_y));
    memset(s_pre_bq3_x, 0, sizeof(s_pre_bq3_x));
    memset(s_pre_bq3_y, 0, sizeof(s_pre_bq3_y));
    memset(s_norm_1st_x, 0, sizeof(s_norm_1st_x));
    memset(s_norm_1st_y, 0, sizeof(s_norm_1st_y));
    memset(s_norm_lpf_x, 0, sizeof(s_norm_lpf_x));
    memset(s_norm_lpf_y, 0, sizeof(s_norm_lpf_y));
    memset(s_bright_3rd_x, 0, sizeof(s_bright_3rd_x));
    memset(s_bright_3rd_y, 0, sizeof(s_bright_3rd_y));
    memset(s_bright_bq1_x, 0, sizeof(s_bright_bq1_x));
    memset(s_bright_bq1_y, 0, sizeof(s_bright_bq1_y));
    memset(s_bright_bq2_x, 0, sizeof(s_bright_bq2_x));
    memset(s_bright_bq2_y, 0, sizeof(s_bright_bq2_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_bq_x, 0, sizeof(s_pres_bq_x));
    memset(s_pres_bq_y, 0, sizeof(s_pres_bq_y));
    memset(s_post_bq1_x, 0, sizeof(s_post_bq1_x));
    memset(s_post_bq1_y, 0, sizeof(s_post_bq1_y));
    memset(s_post_bq2_x, 0, sizeof(s_post_bq2_x));
    memset(s_post_bq2_y, 0, sizeof(s_post_bq2_y));
    memset(s_post_bq3_x, 0, sizeof(s_post_bq3_x));
    memset(s_post_bq3_y, 0, sizeof(s_post_bq3_y));
    memset(s_post_bq4_x, 0, sizeof(s_post_bq4_x));
    memset(s_post_bq4_y, 0, sizeof(s_post_bq4_y));
    memset(s_aa1_buf, 0, sizeof(s_aa1_buf));
    memset(s_aa2_buf, 0, sizeof(s_aa2_buf));

    /* Fixed input pre-emphasis biquads */
    s_pre_bq1_b[0] =  8.77729f;
    s_pre_bq1_b[1] = -12.00028f;
    s_pre_bq1_b[2] =  4.11549f;
    s_pre_bq1_a[0] = -1.672773f;
    s_pre_bq1_a[1] =  0.6729386f;

    s_pre_bq2_b[0] =  6.998212f;
    s_pre_bq2_b[1] =  9.254746f;
    s_pre_bq2_b[2] =  2.73506f;
    s_pre_bq2_a[0] = -0.9045531f;
    s_pre_bq2_a[1] =  0.1522906f;

    s_pre_bq3_b[0] =  11.6897f;
    s_pre_bq3_b[1] = -12.00028f;
    s_pre_bq3_b[2] =  0.3121885f;
    s_pre_bq3_a[0] =  0.878456f;
    s_pre_bq3_a[1] =  0.0216278f;

    update_norm_gain_filter(s_gain_half_cur);

    /* Normal-channel fixed 1500 Hz 2nd-order LPF (w = 0.2137138 rad, Q = 1.414/2) */
    {
        const float w_lpf = 0.2137138f;
        float alpha_lpf = sinf(w_lpf) / 1.414f;
        float cos_lpf   = cosf(w_lpf);
        s_norm_lpf_b[0] = (1.0f - cos_lpf) * 0.5f;
        s_norm_lpf_b[1] =  1.0f - cos_lpf;
        s_norm_lpf_b[2] = s_norm_lpf_b[0];
        s_norm_lpf_a[0] =  1.0f + alpha_lpf;
        s_norm_lpf_a[1] = -2.0f * cos_lpf;
        s_norm_lpf_a[2] =  1.0f - alpha_lpf;
    }

    update_bright_gain_filter(s_gain_cur);

    /* Bright-channel fixed post-gain biquads */
    s_bright_bq1_b[0] =  1.42867f;
    s_bright_bq1_b[1] = -1.277978f;
    s_bright_bq1_b[2] =  0.0114836f;
    s_bright_bq1_a[0] = -0.8097989f;
    s_bright_bq1_a[1] =  0.0099058f;

    s_bright_bq2_b[0] =  1.42867f;
    s_bright_bq2_b[1] =  0.11004f;
    s_bright_bq2_b[2] =  0.0001405f;
    s_bright_bq2_a[0] =  0.3479484f;
    s_bright_bq2_a[1] =  0.3916395f;

    update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);
    update_presence_eq(s_pres_cur);

    /* Post-power-amp fixed shaping biquads */
    s_post_bq1_b[0] =  0.7043406f;
    s_post_bq1_b[1] = -1.177582f;
    s_post_bq1_b[2] =  0.4734121f;
    s_post_bq1_a[0] = -1.33811f;
    s_post_bq1_a[1] =  0.3537903f;

    s_post_bq2_b[0] =  1.136553f;
    s_post_bq2_b[1] = -1.177582f;
    s_post_bq2_b[2] =  0.0781216f;
    s_post_bq2_a[0] = -1.038368f;
    s_post_bq2_a[1] =  0.0397717f;

    s_post_bq3_b[0] =  1.177582f;
    s_post_bq3_b[1] =  0.0307937f;
    s_post_bq3_b[2] =  0.3011942f;
    s_post_bq3_a[0] =  0.7462798f;
    s_post_bq3_a[1] =  0.4583994f;

    s_post_bq4_b[0] =  1.177582f;
    s_post_bq4_b[1] =  0.6003372f;
    s_post_bq4_b[2] =  0.0830306f;
    s_post_bq4_a[0] = -0.2796038f;
    s_post_bq4_a[1] =  0.0102194f;
}

void Marshell_45_Jump_process(float *data,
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

    float g = pow3[knob[0]];
    s_gain_half_target = 0.5f * g;
    s_gain_target      = g;
    s_pres_target      = pow2[knob[1]];
    s_out_target       = (float)knob[2] * d255;
    s_bass_target      = pow3[knob[3]];
    s_mid_target       = (float)knob[4] * d255;
    s_treble_target    = (float)knob[5] * d255;

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_out_cur    = ramp_param(s_out_cur,    s_out_target,    0.0001f);
        s_treble_cur = ramp_param(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_gain_half_cur != s_gain_half_target) {
            s_gain_half_cur = s_gain_half_target;
            update_norm_gain_filter(s_gain_half_cur);
        }
        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            update_bright_gain_filter(s_gain_cur);
        }
        if (s_treble_cur != s_treble_target ||
            s_bass_cur   != s_bass_target   ||
            s_mid_cur    != s_mid_target) {
            s_bass_cur = s_bass_target;
            s_mid_cur  = s_mid_target;
            update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            update_presence_eq(s_pres_cur);
        }

        /* Input pre-emphasis biquad cascade */
        float y_p1 = biquad_df1_norm(x_in, s_pre_bq1_b, s_pre_bq1_a, s_pre_bq1_x, s_pre_bq1_y);
        float y_p2 = biquad_df1_norm(y_p1, s_pre_bq2_b, s_pre_bq2_a, s_pre_bq2_x, s_pre_bq2_y);
        float y_p3 = biquad_df1_norm(y_p2, s_pre_bq3_b, s_pre_bq3_a, s_pre_bq3_x, s_pre_bq3_y);

        /* Bright channel */
        float y_b3 = iir3_df1_unnorm(y_p3, s_bright_3rd_b, s_bright_3rd_a, s_bright_3rd_x, s_bright_3rd_y);
        float y_b4 = biquad_df1_norm(y_b3, s_bright_bq1_b, s_bright_bq1_a, s_bright_bq1_x, s_bright_bq1_y);
        float y_bright = biquad_df1_norm(y_b4, s_bright_bq2_b, s_bright_bq2_a, s_bright_bq2_x, s_bright_bq2_y);

        /* Normal channel */
        s_norm_1st_x[0] = y_p3;
        float y_n1 = s_norm_1st_b[0] * y_p3
                     + s_norm_1st_b[1] * s_norm_1st_x[1]
                     - s_norm_a1 * s_norm_1st_y[1];
        s_norm_1st_y[0] = y_n1;
        s_norm_1st_x[1] = y_p3;
        s_norm_1st_y[1] = y_n1;
        float y_norm = biquad_df1_unnorm(y_n1, s_norm_lpf_b, s_norm_lpf_a, s_norm_lpf_x, s_norm_lpf_y);

        /* Jumpered channel sum */
        s_os1_x_cur = (y_bright + y_norm) * 0.13f;

        /* 4x oversampled preamp tube clipper 1 */
        float sub1[4];
        float dx1 = (s_os1_x_cur - s_os1_x_prev) / 3.0f;
        for (int k = 0; k < 4; k++) {
            sub1[k] = clip_preamp_exp(s_os1_x_prev + dx1 * (float)k);
        }
        float y_clip1 = decimate_4x_aa15k(s_aa1_buf, sub1) * 0.1f;
        s_os1_x_prev = s_os1_x_cur;

        /* 3rd-order Bass/Middle/Treble tone stack */
        float y_tone = iir3_df1_unnorm(y_clip1, s_tone_b, s_tone_a, s_tone_x, s_tone_y);
        s_os2_x_cur = y_tone;

        /* 4x oversampled power-amp soft clipper 2 */
        float sub2[4];
        float dx2 = (s_os2_x_cur - s_os2_x_prev) / 3.0f;
        for (int k = 0; k < 4; k++) {
            sub2[k] = clip_poweramp_soft(s_os2_x_prev + dx2 * (float)k);
        }
        float y_clip2 = decimate_4x_aa15k(s_aa2_buf, sub2);
        s_os2_x_prev = s_os2_x_cur;

        /* Presence peaking EQ + post-power-amp shaping biquads */
        float y_pres = biquad_df1_unnorm(y_clip2, s_pres_bq_b, s_pres_bq_a, s_pres_bq_x, s_pres_bq_y);
        float y_q1   = biquad_df1_norm(y_pres, s_post_bq1_b, s_post_bq1_a, s_post_bq1_x, s_post_bq1_y);
        float y_q2   = biquad_df1_norm(y_q1,   s_post_bq2_b, s_post_bq2_a, s_post_bq2_x, s_post_bq2_y);
        float y_q3   = biquad_df1_norm(y_q2,   s_post_bq3_b, s_post_bq3_a, s_post_bq3_x, s_post_bq3_y);
        float y_q4   = biquad_df1_norm(y_q3,   s_post_bq4_b, s_post_bq4_a, s_post_bq4_x, s_post_bq4_y);

        float out = y_q4 * 0.5f * s_out_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
