/*
 * Decompiled Ampero Mini DSP Effect: Rector Dual V (internal: RectorDualV)
 * Primary slot: AMP[42] (11708 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Rector_Dual_V_init @ 0x00030F2D, Rector_Dual_V_process @ 0x000312F9
 *
 * Architecture:
 *   Mesa/Boogie Dual Rectifier (Vintage channel)-style high-gain guitar amplifier
 *   (mono input, dual-mono output):
 *     - Fixed input pre-voicing biquad (s_pre1)
 *     - Slewed Gain (pow2_5[knob[0]]) scaling + 3rd-order Gain-dependent drive filter
 *       (s_drive, sub_0003207C, polynomial input clamped >= 0.3f)
 *     - 2.5 kHz RBJ 2nd-order Butterworth LPF (s_pre2, w0 = 0.3561896 rad, 2Q = 1.414)
 *     - Stage 1: 4x linearly-interpolated oversampled symmetric clipper
 *       (+-25.0 * (1 - (1 - |u|/1024)^1024)), 40-tap FIR decimation
 *       (coeffAntiAliasing4x15k), and 0.1x post-clipper attenuation
 *     - 3rd-order interactive Bass (pow3[knob[3]]) / Middle (knob[4]/255) /
 *       Treble (knob[5]/255) Tone Stack (s_tone, sub_00031E30)
 *     - Stage 2: 0.8x * slewed Master (knob[2]/255) driving a second 4x oversampled
 *       asymmetric power-amp clipper (+3.0 * (1 - (1 - |u|/1024)^1024),
 *       -3.0 * (1 - (1 - 2|u|/1024)^1024)) with 40-tap FIR decimation
 *     - 2nd-order dual-frequency bilinear Presence network (s_pres, sub_000321B8,
 *       knob[1]/255, sin(0.07123793) & sin(0.007123793))
 *     - Five fixed post-presence voicing biquads (s_post1..s_post5) and 0.35x output scale
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2B14: 1.0f / 255.0f (0x3B808081) */
static const float kRectorDualVInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 868 bytes)
 * ============================================================================ */

static float s_clip1_cur;        /* AMP_RAM+0x000: stage 1 clipper current input */
static float s_clip1_prev;       /* AMP_RAM+0x004: stage 1 clipper previous input */
static float s_clip2_cur;        /* AMP_RAM+0x008: stage 2 clipper current input */
static float s_clip2_prev;       /* AMP_RAM+0x00C: stage 2 clipper previous input */

static float s_gain_target;      /* AMP_RAM+0x010: target Gain (pow2_5[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x014: per-sample slewed Gain */
static float s_pres_target;      /* AMP_RAM+0x018: target Presence (knob[1] / 255) */
static float s_pres_cur;         /* AMP_RAM+0x01C: cached Presence (lazy update) */
static float s_master_target;    /* AMP_RAM+0x020: target Master (knob[2] / 255) */
static float s_master_cur;       /* AMP_RAM+0x024: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x028: target Bass (pow3[knob[3]]) */
static float s_bass_cur;         /* AMP_RAM+0x02C: cached Bass (lazy update) */
static float s_mid_target;       /* AMP_RAM+0x030: target Middle (knob[4] / 255) */
static float s_mid_cur;          /* AMP_RAM+0x034: per-sample slewed Middle */
static float s_treble_target;    /* AMP_RAM+0x038: target Treble (knob[5] / 255) */
static float s_treble_cur;       /* AMP_RAM+0x03C: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x040..0x044: input pre-EQ biquad a1, a2 */
static float s_pres_a[2];        /* AMP_RAM+0x048..0x04C: Presence biquad a1, a2 */
static float s_post1_a[2];       /* AMP_RAM+0x050..0x054: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];       /* AMP_RAM+0x058..0x05C: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];       /* AMP_RAM+0x060..0x064: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];       /* AMP_RAM+0x068..0x06C: post-EQ biquad 4 a1, a2 */
static float s_post5_a[2];       /* AMP_RAM+0x070..0x074: post-EQ biquad 5 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x078..0x080: input pre-EQ biquad b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x084..0x08C: input pre-EQ x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x090..0x098: input pre-EQ y[0..2] */

static float s_drive_b[4];       /* AMP_RAM+0x09C..0x0A8: 3rd-order Gain filter b0..b3 */
static float s_drive_a[4];       /* AMP_RAM+0x0AC..0x0B8: 3rd-order Gain filter a0..a3 */
static float s_drive_x[4];       /* AMP_RAM+0x0BC..0x0C8: 3rd-order Gain filter x[0..3] */
static float s_drive_y[4];       /* AMP_RAM+0x0CC..0x0D8: 3rd-order Gain filter y[0..3] */

static float s_pre2_b[3];        /* AMP_RAM+0x0DC..0x0E4: 2.5 kHz Butterworth LPF b0..b2 */
static float s_pre2_a[3];        /* AMP_RAM+0x0E8..0x0F0: 2.5 kHz Butterworth LPF a0..a2 */
static float s_pre2_x[3];        /* AMP_RAM+0x0F4..0x0FC: 2.5 kHz Butterworth LPF x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x100..0x108: 2.5 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];        /* AMP_RAM+0x10C..0x118: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x11C..0x128: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x12C..0x138: 3rd-order Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x13C..0x148: 3rd-order Tone Stack y[0..3] */

static float s_pres_b[3];        /* AMP_RAM+0x14C..0x154: Presence biquad b0..b2 */
static float s_pres_x[3];        /* AMP_RAM+0x158..0x160: Presence biquad x[0..2] */
static float s_pres_y[3];        /* AMP_RAM+0x164..0x16C: Presence biquad y[0..2] */

static float s_post1_b[3];       /* AMP_RAM+0x170..0x178: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];       /* AMP_RAM+0x17C..0x184: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];       /* AMP_RAM+0x188..0x190: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];       /* AMP_RAM+0x194..0x19C: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];       /* AMP_RAM+0x1A0..0x1A8: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];       /* AMP_RAM+0x1AC..0x1B4: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];       /* AMP_RAM+0x1B8..0x1C0: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];       /* AMP_RAM+0x1C4..0x1CC: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];       /* AMP_RAM+0x1D0..0x1D8: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];       /* AMP_RAM+0x1DC..0x1E4: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];       /* AMP_RAM+0x1E8..0x1F0: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];       /* AMP_RAM+0x1F4..0x1FC: post-EQ biquad 4 y[0..2] */
static float s_post5_b[3];       /* AMP_RAM+0x200..0x208: post-EQ biquad 5 b0..b2 */
static float s_post5_x[3];       /* AMP_RAM+0x20C..0x214: post-EQ biquad 5 x[0..2] */
static float s_post5_y[3];       /* AMP_RAM+0x218..0x220: post-EQ biquad 5 y[0..2] */

static float s_aa1_y[40];        /* AMP_RAM+0x224..0x2C0: stage 1 40-tap 4x decimation FIR state */
static float s_aa2_y[40];        /* AMP_RAM+0x2C4..0x360: stage 2 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float rector_dual_v_slew(float cur, float target)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += 0.0001f;
        if (cur <= target) {
            return cur;
        }
    } else {
        cur -= 0.0001f;
        if (cur >= target) {
            return cur;
        }
    }
    return target;
}

/* sub_0003207C (also inlined in process): 3rd-order Gain-dependent drive filter */
static void rector_dual_v_update_drive(float g)
{
    if (g < 0.3f) {
        g = 0.3f;
    }
    float g2 = g * g;

    s_drive_b[0] =  0.5380433f * g2 - 0.5441436f * g;
    s_drive_b[1] = -0.526879f  * g2 + 0.5206522f * g;
    s_drive_b[2] = -0.5380433f * g2 + 0.5438904f * g;
    s_drive_b[3] =  0.526879f  * g2 - 0.5209054f * g;

    s_drive_a[0] =  1.0f       * g2 - 0.9947544f * g - 0.01652161f;
    s_drive_a[1] = -1.871518f  * g2 + 1.871956f  * g - 0.001895662f;
    s_drive_a[2] =  0.7658116f * g2 - 0.7710572f * g + 0.01613695f;
    s_drive_a[3] =  0.1057066f * g2 - 0.1061443f * g + 0.001511003f;
}

/* sub_00031E30: 3rd-order interactive Bass/Middle/Treble Tone Stack */
static void rector_dual_v_update_tonestack(void)
{
    float b  = s_bass_cur;
    float m  = s_mid_cur;
    float t  = s_treble_cur;
    float bm = b * m;
    float bt = b * t;
    float mt = m * t;
    float m2 = m * m;

    s_tone_b[0] = 0.000442952f + 0.01771808f * b + 0.01736307f * m + 0.02614062f * t
                  + 0.6813673f * bm + bt - 0.025f * mt - 0.01703418f * m2;
    s_tone_b[1] = -0.0003868835f - 0.01547534f * b - 0.04890412f * m - 0.07612695f * t
                  - 1.945197f * bm - 3.0f * bt + 0.075f * mt + 0.04862993f * m2;
    s_tone_b[2] = -0.000442952f - 0.01771808f * b + 0.04582842f * m + 0.07385938f * t
                  + 1.846292f * bm + 3.0f * bt - 0.075f * mt - 0.04615731f * m2;
    s_tone_b[3] = 0.0003868835f + 0.01547534f * b - 0.01428737f * m - 0.02387305f * t
                  - 0.5824625f * bm - bt + 0.025f * mt + 0.01456156f * m2;

    s_tone_a[0] = 0.02895461f + 1.108421f * b - 0.009904502f * m
                  + 0.6813673f * bm - 0.01703418f * m2;
    s_tone_a[1] = -0.07867671f - 3.106178f * b + 0.02836346f * m
                  - 1.945197f * bm + 0.04862993f * m2;
    s_tone_a[2] = 0.07104787f + 2.891579f * b - 0.02690401f * m
                  + 1.846292f * bm - 0.04615731f * m2;
    s_tone_a[3] = -0.02132081f - 0.8938217f * b + 0.008445053f * m
                  - 0.5824625f * bm + 0.01456156f * m2;
}

/* sub_000321B8: 2nd-order dual-frequency bilinear Presence shelving network */
static void rector_dual_v_update_presence(void)
{
    float p    = s_pres_cur;
    float a_hi = powf(10.0f, (8.0f * p) / 20.0f);
    float a_lo = powf(10.0f, (-p) / 20.0f);
    float sw1  = sinf(0.07123793f);
    float sw2  = sinf(0.007123793f);

    float k1 = 2.0f / (a_hi + 1.0f);
    float k2 = 2.0f / (1.0f / a_lo + 1.0f);
    float k3 = 2.0f / (a_lo + 1.0f);
    float k4 = 2.0f / (1.0f / a_hi + 1.0f);

    float u0 = sw1 + k1;
    float u1 = sw1 - k1;
    float u2 = sw1 + k4;
    float u3 = sw1 - k4;

    float v0 = 1.0f + sw2 * k3;
    float v1 = sw2 * k3 - 1.0f;
    float v2 = 1.0f + sw2 * k2;
    float v3 = sw2 * k2 - 1.0f;

    float denom = u0 * v0;
    s_pres_b[0] = (u2 * v3) / denom;
    s_pres_b[1] = (u2 * v2 + u3 * v3) / denom;
    s_pres_b[2] = (u3 * v2) / denom;
    s_pres_a[0] = (u0 * v1 + u1 * v0) / denom;
    s_pres_a[1] = (u1 * v1) / denom;
}

static float rector_dual_v_biquad(float x_in,
                                  const float b[3],
                                  const float a[2],
                                  float x[3],
                                  float y[3])
{
    x[0] = x_in;
    y[0] = b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
           - a[0] * y[1] - a[1] * y[2];
    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

static float rector_dual_v_biquad_norm(float x_in,
                                       const float b[3],
                                       const float a[3],
                                       float x[3],
                                       float y[3])
{
    x[0] = x_in;
    y[0] = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
            - a[1] * y[1] - a[2] * y[2]) / a[0];
    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

static float rector_dual_v_iir3(float x_in,
                                const float b[4],
                                const float a[4],
                                float x[4],
                                float y[4])
{
    x[0] = x_in;
    y[0] = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2] + b[3] * x[3]
            - a[1] * y[1] - a[2] * y[2] - a[3] * y[3]) / a[0];
    x[3] = x[2];
    x[2] = x[1];
    x[1] = x[0];
    y[3] = y[2];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

static float rector_dual_v_waveshaper(float u,
                                      float pos_limit,
                                      float neg_limit,
                                      float pos_k,
                                      float neg_k)
{
    if (u >= pos_limit) {
        return pos_limit;
    }
    if (u <= neg_limit) {
        return neg_limit;
    }

    float abs_u = (u < 0.0f) ? -u : u;
    float k     = (u > 0.0f) ? pos_k : neg_k;
    float e     = 1.0f + k * abs_u * 0.0009765625f;
    for (int s = 0; s < 10; s++) {
        e *= e;
    }
    float out = 1.0f - e;
    return (u > 0.0f) ? (out * pos_limit) : (out * neg_limit);
}

static float rector_dual_v_oversampled_clip(float in_cur,
                                            float *in_prev,
                                            float aa_y[40],
                                            float pos_limit,
                                            float neg_limit,
                                            float pos_k,
                                            float neg_k)
{
    float prev = *in_prev;
    float step = (in_cur - prev) / 3.0f;
    float up[4];
    up[0] = prev;
    up[1] = prev + step;
    up[2] = prev + step * 2.0f;
    up[3] = prev + step * 3.0f;

    float sh[4];
    for (int k = 0; k < 4; k++) {
        sh[k] = rector_dual_v_waveshaper(up[k], pos_limit, neg_limit, pos_k, neg_k);
    }

    memmove(&aa_y[4], &aa_y[0], 36U * sizeof(float));
    aa_y[3] = sh[0];
    aa_y[2] = sh[1];
    aa_y[1] = sh[2];
    aa_y[0] = sh[3];

    float acc = 0.0f;
    for (int k = 39; k >= 0; k--) {
        acc += coeffAntiAliasing4x15k[k] * aa_y[k];
    }

    *in_prev = in_cur;
    return acc;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Rector_Dual_V_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow2_5[knob[0]];
    s_pres_cur   = (float)knob[1] * kRectorDualVInv255;
    s_master_cur = (float)knob[2] * kRectorDualVInv255;
    s_bass_cur   = pow3[knob[3]];
    s_mid_cur    = (float)knob[4] * kRectorDualVInv255;
    s_treble_cur = (float)knob[5] * kRectorDualVInv255;

    s_clip1_cur  = 0.0f;
    s_clip1_prev = 0.0f;
    s_clip2_cur  = 0.0f;
    s_clip2_prev = 0.0f;

    memset(s_pre1_x,  0, sizeof(s_pre1_x));
    memset(s_pre1_y,  0, sizeof(s_pre1_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_pre2_x,  0, sizeof(s_pre2_x));
    memset(s_pre2_y,  0, sizeof(s_pre2_y));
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
    memset(s_post5_x, 0, sizeof(s_post5_x));
    memset(s_post5_y, 0, sizeof(s_post5_y));
    memset(s_aa1_y,   0, sizeof(s_aa1_y));
    memset(s_aa2_y,   0, sizeof(s_aa2_y));

    /* Input pre-voicing biquad (s_pre1) */
    s_pre1_b[0] =  3776.153f;
    s_pre1_b[1] = -7508.197f;
    s_pre1_b[2] =  3732.237f;
    s_pre1_a[0] = -1.940287f;
    s_pre1_a[1] =  0.9413199f;

    /* Gain-dependent 3rd-order drive filter (sub_0003207C) */
    rector_dual_v_update_drive(s_gain_cur);

    /* 2.5 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.3561896 rad, 2Q = 1.414) */
    float w0    = 0.3561896f;
    float alpha = sinf(w0) / 1.414f;
    float cw    = cosf(w0);
    s_pre2_b[0] = (1.0f - cw) * 0.5f;
    s_pre2_b[1] =  1.0f - cw;
    s_pre2_b[2] = s_pre2_b[0];
    s_pre2_a[0] =  1.0f + alpha;
    s_pre2_a[1] = -2.0f * cw;
    s_pre2_a[2] =  1.0f - alpha;

    /* Tone Stack (sub_00031E30) & Presence (sub_000321B8) */
    rector_dual_v_update_tonestack();
    rector_dual_v_update_presence();

    /* Five fixed post-presence voicing biquads (s_post1..s_post5) */
    s_post1_b[0] =  0.0110298f;
    s_post1_b[1] = -0.0208578f;
    s_post1_b[2] =  0.0098499f;
    s_post1_a[0] = -1.983048f;
    s_post1_a[1] =  0.9832869f;

    s_post2_b[0] =  1.765998f;
    s_post2_b[1] = -3.504793f;
    s_post2_b[2] =  1.738884f;
    s_post2_a[0] = -1.996056f;
    s_post2_a[1] =  0.996068f;

    s_post3_b[0] =  2.026467f;
    s_post3_b[1] = -3.504793f;
    s_post3_b[2] =  1.480794f;
    s_post3_a[0] = -1.481333f;
    s_post3_a[1] =  0.5033294f;

    s_post4_b[0] =  3.504793f;
    s_post4_b[1] = -0.3522748f;
    s_post4_b[2] =  0.7531878f;
    s_post4_a[0] =  0.7461886f;
    s_post4_a[1] =  0.5952405f;

    s_post5_b[0] =  3.504793f;
    s_post5_b[1] =  3.191799f;
    s_post5_b[2] =  0.3306191f;
    s_post5_a[0] = -0.3662435f;
    s_post5_a[1] =  0.0108067f;
}

void Rector_Dual_V_process(float *data,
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

    s_gain_target   = pow2_5[knob[0]];
    s_pres_target   = (float)knob[1] * kRectorDualVInv255;
    s_master_target = (float)knob[2] * kRectorDualVInv255;
    s_bass_target   = pow3[knob[3]];
    s_mid_target    = (float)knob[4] * kRectorDualVInv255;
    s_treble_target = (float)knob[5] * kRectorDualVInv255;

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Per-sample slewing (+-0.0001f) for Gain, Master, Middle, Treble */
        s_gain_cur   = rector_dual_v_slew(s_gain_cur, s_gain_target);
        s_master_cur = rector_dual_v_slew(s_master_cur, s_master_target);
        s_mid_cur    = rector_dual_v_slew(s_mid_cur, s_mid_target);
        s_treble_cur = rector_dual_v_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        /* Recompute 3rd-order drive filter while Gain is slewing */
        if (s_gain_cur != s_gain_target) {
            rector_dual_v_update_drive(s_gain_cur);
        }

        /* Recompute Tone Stack when Bass changed or while Mid/Treble are slewing */
        if (s_treble_cur != s_treble_target ||
            s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target) {
            s_bass_cur = s_bass_target;
            rector_dual_v_update_tonestack();
        }

        /* Recompute Presence filter when Presence knob changes */
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            rector_dual_v_update_presence();
        }

        /* Input pre-voicing biquad -> Gain scale -> 3rd-order drive filter -> 2.5 kHz LPF */
        float x = rector_dual_v_biquad(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        x = rector_dual_v_iir3(x * s_gain_cur, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
        x = rector_dual_v_biquad_norm(x, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);

        /* Stage 1: 4x oversampled symmetric preamp clipper (+-25.0f, k = -1.0f) + 0.1x scale */
        s_clip1_cur = x;
        float y1 = rector_dual_v_oversampled_clip(s_clip1_cur, &s_clip1_prev, s_aa1_y,
                                                  25.0f, -25.0f, -1.0f, -1.0f);
        y1 *= 0.1f;

        /* 3rd-order interactive Bass/Middle/Treble Tone Stack */
        float y_tone = rector_dual_v_iir3(y1, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Stage 2: Master drive (0.8x * Master) -> 4x oversampled asymmetric power clipper */
        s_clip2_cur = y_tone * 0.8f * s_master_cur;
        float y2 = rector_dual_v_oversampled_clip(s_clip2_cur, &s_clip2_prev, s_aa2_y,
                                                  3.0f, -3.0f, -1.0f, -2.0f);

        /* Presence shelving network + five fixed post-EQ voicing biquads */
        float y = rector_dual_v_biquad(y2, s_pres_b,  s_pres_a,  s_pres_x,  s_pres_y);
        y = rector_dual_v_biquad(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = rector_dual_v_biquad(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = rector_dual_v_biquad(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = rector_dual_v_biquad(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = rector_dual_v_biquad(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);

        /* Output scaling (0.35x) -> dual-mono */
        float out = y * 0.35f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
