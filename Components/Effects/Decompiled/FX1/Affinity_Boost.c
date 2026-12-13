/*
 * Decompiled Ampero Mini DSP Effect: Affinity Boost (internal: AffinityBoost)
 * Primary slot: FX1[2] (7068 bytes)  |  Also in: FX2_DRV[18]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: unused
 * Entry points: Affinity_Boost_init @ 0x00023CD9, Affinity_Boost_process @ 0x00024055
 *
 * Architecture:
 *   Xotic AC/RC-style clean/overdrive booster with active 5th-order Bass/Treble
 *   tone stack (mono input, dual-mono output):
 *     - Input gain (1.1x) + input conditioning biquad
 *     - Gain-dependent 2nd-order pre-clipping bandpass drive filter (zero at DC & Nyquist)
 *     - 4x linearly-interpolated oversampled asymmetric exponential clipper
 *       (+ceiling 1.35 - 0.22g, -ceiling 0.65 - 0.1g, hardness 1.4, 2% dry blend)
 *     - 40-tap FIR 4x anti-aliasing decimation filter (coeffAntiAliasing4x15k)
 *     - Non-inverting clean blend (+0.5x post-input-biquad signal)
 *     - 5th-order bivariate-quadratic Bass/Treble tone stack IIR (Bass & Treble in 0.2..0.8)
 *     - Volume scaling (0.5x * Volume, sample-slewed by +-0.0001f)
 *     - 5 cascaded post-EQ voicing biquads
 */

#include "../decompiled_effect_common.h"

/* Shared lookup table from MainDSP/Audio/global.c (embedded at 0x00024E40) */
extern const float pow0_5[256];

/* PLUGIN+0x1A40: 1.0f / 255.0f */
static const float kAffinityInv255 = 0.003921568859368563f;

/* Basis order for 5th-order tone stack polynomials:
 * [0]=1, [1]=T, [2]=T^2, [3]=B, [4]=B*T, [5]=B*T^2, [6]=B^2, [7]=B^2*T, [8]=B^2*T^2 */
static const float kAffinityToneB[6][9] = {
    { -0.0009072784f, -0.006573567f,  0.00266272f,   -0.1398195f,  -1.0f,         0.4131879f,  0.1397673f,  0.9998067f, -0.4129945f },
    {  0.0001190611f,  0.00619431f,  -0.002626376f,   0.2836465f,   2.857336f,  -1.182523f,  -0.2837266f, -2.857529f,   1.182717f  },
    {  0.001751428f,   0.01314713f,  -0.005325439f,  -0.02860672f, -1.716218f,   0.7130685f,  0.02865343f, 1.716605f,  -0.7134551f },
    { -0.0003015891f, -0.01238862f,   0.005252752f,  -0.2597646f,  -1.998453f,   0.8256024f,  0.2598635f,  1.99884f,   -0.8259891f },
    { -0.0008448266f, -0.006573567f,  0.00266272f,    0.168419f,    2.716218f,  -1.126256f,  -0.1684208f, -2.716412f,   1.12645f   },
    {  0.0001818513f,  0.00619431f,  -0.002626376f,  -0.02388909f, -0.8588824f,  0.3569209f,  0.02386303f, 0.8586891f, -0.3567276f }
};

static const float kAffinityToneA[6][9] = {
    {  0.04854807f, -0.00978783f, -0.02861282f,   7.239957f,  -1.62691f,  -4.135593f,  -7.240465f,  1.625004f,  4.137492f },
    { -0.1218715f,   0.02919639f,  0.07483193f, -32.3387f,     7.654372f, 19.14365f,   32.33884f,  -7.652868f,-19.14516f  },
    {  0.05363588f, -0.01905039f, -0.03607401f,  57.65616f,  -14.42393f, -35.32204f,  -57.65522f,  14.42775f,  35.31825f  },
    {  0.09330771f, -0.01976672f, -0.05636422f, -51.28768f,   13.61151f,  32.46173f,   51.28733f, -13.61452f, -32.45871f  },
    { -0.1021759f,   0.02883822f,  0.06468683f,  22.76279f,   -6.434156f,-14.85396f,  -22.76323f,   6.43225f,  14.85585f  },
    {  0.02857178f, -0.009429666f,-0.01846771f,  -4.032535f,   1.219119f,  2.706212f,   4.032743f, -1.217615f, -2.707724f }
};

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00, 608 bytes)
 * ============================================================================ */

static float s_clip_in_cur;      /* FX1_RAM+0x000: current clipper input sample */
static float s_clip_in_prev;     /* FX1_RAM+0x004: previous clipper input sample */
static float s_gain_target;      /* FX1_RAM+0x008: target Gain (pow0_5[knob[0]]) */
static float s_gain_cur;         /* FX1_RAM+0x00C: active Gain (cached for lazy update) */
static float s_treble_target;    /* FX1_RAM+0x010: target Treble (0.2 + 0.6 * knob[3]/255) */
static float s_treble_cur;       /* FX1_RAM+0x014: active Treble (cached for lazy update) */
static float s_bass_target;      /* FX1_RAM+0x018: target Bass (0.2 + 0.6 * knob[2]/255) */
static float s_bass_cur;         /* FX1_RAM+0x01C: active Bass (cached for lazy update) */
static float s_vol_target;       /* FX1_RAM+0x020: target Volume (knob[1] / 255) */
static float s_vol_cur;          /* FX1_RAM+0x024: sample-slewed Volume */

static float s_in_eq_a[2];       /* FX1_RAM+0x028..0x02C: input EQ biquad a1, a2 */
static float s_post_a[5][2];     /* FX1_RAM+0x030..0x054: post-EQ biquads 1..5 a1, a2 */

static float s_in_eq_b[3];       /* FX1_RAM+0x058..0x060: input EQ biquad b0..b2 */
static float s_in_eq_x[3];       /* FX1_RAM+0x064..0x06C: input EQ biquad x[0..2] */
static float s_in_eq_y[3];       /* FX1_RAM+0x070..0x078: input EQ biquad y[0..2] */

static float s_drive_b[3];       /* FX1_RAM+0x07C..0x084: drive stage b0..b2 */
static float s_drive_a[3];       /* FX1_RAM+0x088..0x090: drive stage a0..a2 (unnormalized) */
static float s_drive_x[3];       /* FX1_RAM+0x094..0x09C: drive stage x[0..2] */
static float s_drive_y[3];       /* FX1_RAM+0x0A0..0x0A8: drive stage y[0..2] */

static float s_tone_b[6];        /* FX1_RAM+0x0AC..0x0C0: 5th-order tone b0..b5 */
static float s_tone_a[6];        /* FX1_RAM+0x0C4..0x0D8: 5th-order tone a0..a5 */
static float s_tone_x[6];        /* FX1_RAM+0x0DC..0x0F0: 5th-order tone x[0..5] */
static float s_tone_y[6];        /* FX1_RAM+0x0F4..0x108: 5th-order tone y[0..5] */

static float s_post_b[5][3];     /* FX1_RAM+0x10C..0x1A4 (strided 0x24): post-EQ b0..b2 */
static float s_post_x[5][3];     /* FX1_RAM+0x118..0x1B0 (strided 0x24): post-EQ x[0..2] */
static float s_post_y[5][3];     /* FX1_RAM+0x124..0x1BC (strided 0x24): post-EQ y[0..2] */

static float s_aa_buf[40];       /* FX1_RAM+0x1C0..0x25F: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static void affinity_update_drive_coeffs(float g)
{
    s_drive_b[0] = -2.242152f - g * 23.85269f;
    s_drive_b[1] = 0.0f;
    s_drive_b[2] = 2.242152f + g * 23.85269f;

    s_drive_a[0] = g + 0.5764625f;
    s_drive_a[1] = -0.1750748f - g * 1.977578f;
    s_drive_a[2] = g * 0.9775785f - 0.3797526f;
}

/* sub_0002479C: Update 5th-order Bass/Treble tone stack IIR coefficients */
static void affinity_update_tone_coeffs(float b_val, float t_val)
{
    float b2 = b_val * b_val;
    float t2 = t_val * t_val;
    float basis[9] = {
        1.0f, t_val, t2,
        b_val, b_val * t_val, b_val * t2,
        b2, b2 * t_val, b2 * t2
    };

    for (int i = 0; i < 6; i++) {
        float acc_b = 0.0f;
        float acc_a = 0.0f;
        for (int k = 0; k < 9; k++) {
            acc_b += kAffinityToneB[i][k] * basis[k];
            acc_a += kAffinityToneA[i][k] * basis[k];
        }
        s_tone_b[i] = acc_b;
        s_tone_a[i] = acc_a;
    }
}

static float affinity_biquad_norm(float x,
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

static float affinity_biquad_unnorm(float x,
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

static float affinity_clip(float u, float ceil_pos, float ceil_neg)
{
    float sat;
    if (u > 0.0f) {
        sat = ceil_pos * (1.0f - expf(u * -1.4f));
    } else {
        sat = -ceil_neg * (1.0f - expf(u * 1.4f));
    }
    return 0.01999998f * u + 0.98f * sat;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Affinity_Boost_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow0_5[knob[0]];
    s_vol_cur    = (float)knob[1] * kAffinityInv255;
    s_bass_cur   = 0.2f + ((float)knob[2] * kAffinityInv255) * 0.6f;
    s_treble_cur = 0.2f + ((float)knob[3] * kAffinityInv255) * 0.6f;

    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_in_eq_x, 0, sizeof(s_in_eq_x));
    memset(s_in_eq_y, 0, sizeof(s_in_eq_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_post_x, 0, sizeof(s_post_x));
    memset(s_post_y, 0, sizeof(s_post_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Input conditioning biquad */
    s_in_eq_b[0] = 0.9592764f;
    s_in_eq_b[1] = -1.786057f;
    s_in_eq_b[2] = 0.826807f;
    s_in_eq_a[0] = -1.859295f;
    s_in_eq_a[1] = 0.8596843f;

    affinity_update_drive_coeffs(s_gain_cur);
    affinity_update_tone_coeffs(s_bass_cur, s_treble_cur);

    /* 5 cascaded post-EQ voicing biquads */
    s_post_b[0][0] = 0.664709f;   s_post_b[0][1] = -1.313374f;  s_post_b[0][2] = 0.6487541f;
    s_post_a[0][0] = -1.989312f;  s_post_a[0][1] = 0.9893636f;

    s_post_b[1][0] = 1.122463f;   s_post_b[1][1] = -1.313374f;  s_post_b[1][2] = 0.2227637f;
    s_post_a[1][0] = -1.575085f;  s_post_a[1][1] = 0.6041212f;

    s_post_b[2][0] = 1.313374f;   s_post_b[2][1] = -0.4222478f; s_post_b[2][2] = 0.0052877f;
    s_post_a[2][0] = -0.5213684f; s_post_a[2][1] = 0.193786f;

    s_post_b[3][0] = 1.313374f;   s_post_b[3][1] = 0.24f;       s_post_b[3][2] = 0.02209f;
    s_post_a[3][0] = 1.400675f;   s_post_a[3][1] = 0.5891483f;

    s_post_b[4][0] = 0.8562611f;  s_post_b[4][1] = 1.313374f;   s_post_b[4][2] = 0.5853505f;
    s_post_a[4][0] = 1.353833f;   s_post_a[4][1] = 0.5493119f;
}

void Affinity_Boost_process(float *data,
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

    s_gain_target   = pow0_5[knob[0]];
    s_vol_target    = (float)knob[1] * kAffinityInv255;
    s_bass_target   = 0.2f + ((float)knob[2] * kAffinityInv255) * 0.6f;
    s_treble_target = 0.2f + ((float)knob[3] * kAffinityInv255) * 0.6f;

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Per-sample Volume slew (+-0.0001f) */
        if (s_vol_cur != s_vol_target) {
            if (s_vol_target > s_vol_cur) {
                s_vol_cur += 0.0001f;
                if (s_vol_cur > s_vol_target) {
                    s_vol_cur = s_vol_target;
                }
            } else {
                s_vol_cur -= 0.0001f;
                if (s_vol_cur < s_vol_target) {
                    s_vol_cur = s_vol_target;
                }
            }
        }

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            affinity_update_drive_coeffs(s_gain_cur);
        }

        if (s_bass_cur != s_bass_target || s_treble_cur != s_treble_target) {
            s_bass_cur = s_bass_target;
            s_treble_cur = s_treble_target;
            affinity_update_tone_coeffs(s_bass_cur, s_treble_cur);
        }

        /* Input gain (1.1x) + input conditioning biquad */
        float y_in = affinity_biquad_norm(data[i] * 1.1f, s_in_eq_b, s_in_eq_a, s_in_eq_x, s_in_eq_y);

        /* Pre-clipping bandpass drive filter */
        float y_drive = affinity_biquad_unnorm(y_in, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
        s_clip_in_cur = y_drive;

        /* 4x linear upsampling + asymmetric exponential clipper */
        float x0 = s_clip_in_prev;
        float step = (y_drive - x0) / 3.0f;
        float ceil_pos = 1.35f - s_gain_cur * 0.22f;
        float ceil_neg = 0.65f - s_gain_cur * 0.1f;

        float c0 = affinity_clip(x0, ceil_pos, ceil_neg);
        float c1 = affinity_clip(x0 + step, ceil_pos, ceil_neg);
        float c2 = affinity_clip(x0 + step * 2.0f, ceil_pos, ceil_neg);
        float c3 = affinity_clip(x0 + step * 3.0f, ceil_pos, ceil_neg);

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

        /* Clean blend (+0.5x post-input-EQ signal) */
        float y_blend = y_clip + y_in * 0.5f;
        s_clip_in_prev = s_clip_in_cur;

        /* 5th-order Bass/Treble tone stack IIR */
        s_tone_x[0] = y_blend;
        float tone_num = s_tone_b[0] * y_blend
                       + s_tone_b[1] * s_tone_x[1]
                       + s_tone_b[2] * s_tone_x[2]
                       + s_tone_b[3] * s_tone_x[3]
                       + s_tone_b[4] * s_tone_x[4]
                       + s_tone_b[5] * s_tone_x[5]
                       - s_tone_a[1] * s_tone_y[1]
                       - s_tone_a[2] * s_tone_y[2]
                       - s_tone_a[3] * s_tone_y[3]
                       - s_tone_a[4] * s_tone_y[4]
                       - s_tone_a[5] * s_tone_y[5];
        float y_tone = tone_num / s_tone_a[0];
        s_tone_y[0] = y_tone;

        for (int k = 5; k >= 1; k--) {
            s_tone_x[k] = s_tone_x[k - 1];
            s_tone_y[k] = s_tone_y[k - 1];
        }

        /* Output level (0.5x * Volume) + 5 cascaded post-EQ biquads */
        float y = y_tone * 0.5f * s_vol_cur;
        for (int stage = 0; stage < 5; stage++) {
            y = affinity_biquad_norm(y, s_post_b[stage], s_post_a[stage], s_post_x[stage], s_post_y[stage]);
        }

        data[i] = y;
        data[i + 1] = y;
    }
}
