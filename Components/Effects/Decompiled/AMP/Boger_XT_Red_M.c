/*
 * Decompiled Ampero Mini DSP Effect: Boger XT Red M (internal: BogerXTRedM)
 * Primary slot: AMP[46] (12272 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Boger_XT_Red_M_init @ 0x00030F2D, Boger_XT_Red_M_process @ 0x00031519
 *
 * Architecture:
 *   Bogner Ecstasy 101B (Red Channel, Modern mode)-style high-gain guitar amplifier
 *   (mono input, dual-mono output, single-clipper topology):
 *     - Two fixed input pre-voicing biquads (s_pre1, s_pre2)
 *     - Slewed Gain (pow2[knob[0]]) 2nd-order quadratic-in-g drive biquad (s_drive)
 *     - Fixed 1st-order pre-filter (s_pre4), fixed 2nd-order peaking/voicing biquad
 *       (s_pre5), and 1.2 kHz RBJ 2nd-order Butterworth LPF (s_pre6, w0 = 0.170971 rad)
 *     - Single 4x linearly-interpolated oversampled asymmetric clipper
 *       (+0.6 * (1 - (1 - 20|u|/1024)^1024), -0.6 * (1 - (1 - 24|u|/1024)^1024))
 *       with 40-tap FIR decimation (coeffAntiAliasing4x15k)
 *     - 3rd-order interactive slewed Bass (pow3[knob[3]]) / Middle (knob[4]/255) /
 *       Treble (pow3[knob[5]]) Tone Stack (s_tone, sub_00032034)
 *     - Linear slewed Master volume (knob[2]/255)
 *     - 2nd-order dual-frequency bilinear Presence network (s_pres, sub_000323A8,
 *       pow2[knob[1]] floored to 0.01f if zero, sin(0.06411414) & sin(0.009260931))
 *     - Seven fixed post-presence voicing biquads (s_post1..s_post7) and 3.0x output gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2D1C: 1.0f / 255.0f (0x3B808081) */
static const float kBogerXtRedMInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 892 bytes)
 * ============================================================================ */

static float s_pre4_a1;          /* AMP_RAM+0x000: fixed 1st-order pre-filter a1 */
static float s_clip_cur;         /* AMP_RAM+0x004: clipper current input */
static float s_clip_prev;        /* AMP_RAM+0x008: clipper previous input */

static float s_gain_target;      /* AMP_RAM+0x00C: target Gain (pow2[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x010: per-sample slewed Gain */
static float s_pres_target;      /* AMP_RAM+0x014: target Presence (pow2[knob[1]]) */
static float s_pres_cur;         /* AMP_RAM+0x018: cached Presence (lazy update, non-slewed) */
static float s_master_target;    /* AMP_RAM+0x01C: target Master (knob[2] / 255) */
static float s_master_cur;       /* AMP_RAM+0x020: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x024: target Bass (pow3[knob[3]]) */
static float s_bass_cur;         /* AMP_RAM+0x028: per-sample slewed Bass */
static float s_mid_target;       /* AMP_RAM+0x02C: target Middle (knob[4] / 255) */
static float s_mid_cur;          /* AMP_RAM+0x030: per-sample slewed Middle */
static float s_treble_target;    /* AMP_RAM+0x034: target Treble (pow3[knob[5]]) */
static float s_treble_cur;       /* AMP_RAM+0x038: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x03C..0x040: input pre-EQ 1 a1, a2 */
static float s_pre2_a[2];        /* AMP_RAM+0x044..0x048: input pre-EQ 2 a1, a2 */
static float s_pre4_b[2];        /* AMP_RAM+0x04C..0x050: fixed 1st-order pre-filter b0, b1 */
static float s_pre4_x[2];        /* AMP_RAM+0x054..0x058: pre-filter 4 x[0..1] */
static float s_pre4_y[2];        /* AMP_RAM+0x05C..0x060: pre-filter 4 y[0..1] */
static float s_pres_a[2];        /* AMP_RAM+0x064..0x068: Presence biquad a1, a2 */
static float s_post1_a[2];       /* AMP_RAM+0x06C..0x070: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];       /* AMP_RAM+0x074..0x078: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];       /* AMP_RAM+0x07C..0x080: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];       /* AMP_RAM+0x084..0x088: post-EQ biquad 4 a1, a2 */
static float s_post5_a[2];       /* AMP_RAM+0x08C..0x090: post-EQ biquad 5 a1, a2 */
static float s_post6_a[2];       /* AMP_RAM+0x094..0x098: post-EQ biquad 6 a1, a2 */
static float s_post7_a[2];       /* AMP_RAM+0x09C..0x0A0: post-EQ biquad 7 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x0A4..0x0AC: input pre-EQ 1 b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x0B0..0x0B8: input pre-EQ 1 x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x0BC..0x0C4: input pre-EQ 1 y[0..2] */

static float s_pre2_b[3];        /* AMP_RAM+0x0C8..0x0D0: input pre-EQ 2 b0..b2 */
static float s_pre2_x[3];        /* AMP_RAM+0x0D4..0x0DC: input pre-EQ 2 x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x0E0..0x0E8: input pre-EQ 2 y[0..2] */

static float s_drive_b[3];       /* AMP_RAM+0x0EC..0x0F4: 2nd-order Gain drive filter b0..b2 */
static float s_drive_a[3];       /* AMP_RAM+0x0F8..0x100: 2nd-order Gain drive filter a0..a2 */
static float s_drive_x[3];       /* AMP_RAM+0x104..0x10C: 2nd-order Gain drive filter x[0..2] */
static float s_drive_y[3];       /* AMP_RAM+0x110..0x118: 2nd-order Gain drive filter y[0..2] */

static float s_pre5_b[3];        /* AMP_RAM+0x11C..0x124: fixed pre-EQ 5 b0..b2 */
static float s_pre5_a[3];        /* AMP_RAM+0x128..0x130: fixed pre-EQ 5 a0..a2 */
static float s_pre5_x[3];        /* AMP_RAM+0x134..0x13C: fixed pre-EQ 5 x[0..2] */
static float s_pre5_y[3];        /* AMP_RAM+0x140..0x148: fixed pre-EQ 5 y[0..2] */

static float s_pre6_b[3];        /* AMP_RAM+0x14C..0x154: 1.2 kHz Butterworth LPF b0..b2 */
static float s_pre6_a[3];        /* AMP_RAM+0x158..0x160: 1.2 kHz Butterworth LPF a0..a2 */
static float s_pre6_x[3];        /* AMP_RAM+0x164..0x16C: 1.2 kHz Butterworth LPF x[0..2] */
static float s_pre6_y[3];        /* AMP_RAM+0x170..0x178: 1.2 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];        /* AMP_RAM+0x17C..0x188: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x18C..0x198: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x19C..0x1A8: 3rd-order Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x1AC..0x1B8: 3rd-order Tone Stack y[0..3] */

static float s_pres_b[3];        /* AMP_RAM+0x1BC..0x1C4: Presence biquad b0..b2 */
static float s_pres_x[3];        /* AMP_RAM+0x1C8..0x1D0: Presence biquad x[0..2] */
static float s_pres_y[3];        /* AMP_RAM+0x1D4..0x1DC: Presence biquad y[0..2] */

static float s_post1_b[3];       /* AMP_RAM+0x1E0..0x1E8: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];       /* AMP_RAM+0x1EC..0x1F4: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];       /* AMP_RAM+0x1F8..0x200: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];       /* AMP_RAM+0x204..0x20C: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];       /* AMP_RAM+0x210..0x218: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];       /* AMP_RAM+0x21C..0x224: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];       /* AMP_RAM+0x228..0x230: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];       /* AMP_RAM+0x234..0x23C: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];       /* AMP_RAM+0x240..0x248: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];       /* AMP_RAM+0x24C..0x254: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];       /* AMP_RAM+0x258..0x260: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];       /* AMP_RAM+0x264..0x26C: post-EQ biquad 4 y[0..2] */
static float s_post5_b[3];       /* AMP_RAM+0x270..0x278: post-EQ biquad 5 b0..b2 */
static float s_post5_x[3];       /* AMP_RAM+0x27C..0x284: post-EQ biquad 5 x[0..2] */
static float s_post5_y[3];       /* AMP_RAM+0x288..0x290: post-EQ biquad 5 y[0..2] */
static float s_post6_b[3];       /* AMP_RAM+0x294..0x29C: post-EQ biquad 6 b0..b2 */
static float s_post6_x[3];       /* AMP_RAM+0x2A0..0x2A8: post-EQ biquad 6 x[0..2] */
static float s_post6_y[3];       /* AMP_RAM+0x2AC..0x2B4: post-EQ biquad 6 y[0..2] */
static float s_post7_b[3];       /* AMP_RAM+0x2B8..0x2C0: post-EQ biquad 7 b0..b2 */
static float s_post7_x[3];       /* AMP_RAM+0x2C4..0x2CC: post-EQ biquad 7 x[0..2] */
static float s_post7_y[3];       /* AMP_RAM+0x2D0..0x2D8: post-EQ biquad 7 y[0..2] */

static float s_aa_y[40];         /* AMP_RAM+0x2DC..0x378: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float boger_xt_red_m_slew(float cur, float target)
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

static void boger_xt_red_m_update_drive(float g)
{
    float g2   = g * g;
    float mid  = -2.0f * g2 + 2.0f * g;

    s_drive_b[0] = g2 - 1.151172f * g;
    s_drive_b[1] = mid;
    s_drive_b[2] = g2 - 0.8488284f * g;

    s_drive_a[0] = g2 - 0.9951754f * g - 0.1567256f;
    s_drive_a[1] = mid - 0.001458692f;
    s_drive_a[2] = g2 - 1.004825f * g + 0.1552669f;
}

/* sub_00032034: 3rd-order interactive Bass/Middle/Treble Tone Stack */
static void boger_xt_red_m_update_tonestack(void)
{
    float b    = s_bass_cur;
    float m    = s_mid_cur;
    float t    = s_treble_cur;
    float t2   = t * t;
    float bm   = b * m;
    float bt   = b * t;
    float mt   = m * t;
    float bt2  = b * t2;
    float mt2  = m * t2;
    float bmt  = bm * t;
    float bmt2 = bm * t2;

    s_tone_b[0] =  0.02127887f * b + 0.000960067f * m + 0.001038764f * t
                   + 0.9322378f * bm + bt;
    s_tone_b[1] = -0.01820065f * b - 0.000807766f * m - 0.001022667f * t
                   - 2.647389f * bm - 3.0f * bt;
    s_tone_b[2] = -0.02127887f * b - 0.000960067f * m - 0.001038764f * t
                   + 2.498065f * bm + 3.0f * bt;
    s_tone_b[3] =  0.01820065f * b + 0.000807766f * m + 0.001022667f * t
                   - 0.7829137f * bm - bt;

    s_tone_a[0] =  0.001138996f + 1.120049f * b + 0.001017017f * m + 0.0005694982f * t
                   - 0.0005193818f * t2
                   + 0.9879186f * bm + 0.5547306f * bt + 0.0003761571f * mt
                   - 0.5078084f * bt2 - 0.0003904225f * mt2
                   + 0.3645572f * bmt - 0.3787879f * bmt2;
    s_tone_a[1] = -0.0009208809f - 3.116535f * b - 0.00085381f * m - 0.0004604405f * t
                   + 0.0005113335f * t2
                   - 2.802919f * bm - 1.553256f * bt - 0.0003016163f * mt
                   + 1.507808f * bt2 + 0.0003904225f * mt2
                   - 1.022133f * bmt + 1.136364f * bmt2;
    s_tone_a[2] = -0.00113589f + 2.879957f * b - 0.001016861f * m - 0.0005679451f * t
                   + 0.0005193818f * t2
                   + 2.642384f * bm + 1.445269f * bt - 0.0003761571f * mt
                   - 1.492192f * bt2 + 0.0003904225f * mt2
                   + 0.9505943f * bmt - 1.136364f * bmt2;
    s_tone_a[3] =  0.0009239873f - 0.8834589f * b + 0.0008539653f * m + 0.0004619937f * t
                   - 0.0005113335f * t2
                   - 0.8273836f * bm - 0.4467441f * bt + 0.0003016163f * mt
                   + 0.4921916f * bt2 - 0.0003904225f * mt2
                   - 0.2930185f * bmt + 0.3787879f * bmt2;
}

/* sub_000323A8: 2nd-order dual-frequency bilinear Presence shelving network */
static void boger_xt_red_m_update_presence(void)
{
    if (s_pres_cur == 0.0f) {
        s_pres_cur = 0.01f;
    }
    float p    = s_pres_cur;
    float a_hi = powf(10.0f, (5.0f * p) / 20.0f);
    float a_lo = powf(10.0f, (-3.0f * p) / 20.0f);
    float sw1  = sinf(0.06411414f);
    float sw2  = sinf(0.009260931f);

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

static float boger_xt_red_m_biquad(float x_in,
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

static float boger_xt_red_m_biquad_norm(float x_in,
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

static float boger_xt_red_m_iir1(float x_in,
                                 const float b[2],
                                 float a1,
                                 float x[2],
                                 float y[2])
{
    x[0] = x_in;
    y[0] = b[0] * x[0] + b[1] * x[1] - a1 * y[1];
    x[1] = x[0];
    y[1] = y[0];
    return y[0];
}

static float boger_xt_red_m_iir3(float x_in,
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

static float boger_xt_red_m_waveshaper(float u,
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

static float boger_xt_red_m_oversampled_clip(float in_cur,
                                             float *in_prev,
                                             float aa_y[40],
                                             float pos_limit,
                                             float neg_limit,
                                             float pos_k,
                                             float neg_k)
{
    float prev = *in_prev;
    float step = (in_cur - prev) / 3.0f;
    float sh[4];
    for (int j = 0; j < 4; j++) {
        sh[j] = boger_xt_red_m_waveshaper(prev + step * (float)j,
                                          pos_limit, neg_limit, pos_k, neg_k);
    }
    *in_prev = in_cur;

    memmove(&aa_y[4], &aa_y[0], 36U * sizeof(float));
    aa_y[3] = sh[0];
    aa_y[2] = sh[1];
    aa_y[1] = sh[2];
    aa_y[0] = sh[3];

    float acc = 0.0f;
    for (int j = 39; j >= 0; j--) {
        acc += coeffAntiAliasing4x15k[j] * aa_y[j];
    }
    return acc;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Boger_XT_Red_M_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow2[knob[0]];
    s_pres_cur   = pow2[knob[1]];
    s_master_cur = (float)knob[2] * kBogerXtRedMInv255;
    s_bass_cur   = pow3[knob[3]];
    s_mid_cur    = (float)knob[4] * kBogerXtRedMInv255;
    s_treble_cur = pow3[knob[5]];

    s_clip_cur   = 0.0f;
    s_clip_prev  = 0.0f;

    memset(s_pre1_x,  0, sizeof(s_pre1_x));
    memset(s_pre1_y,  0, sizeof(s_pre1_y));
    memset(s_pre2_x,  0, sizeof(s_pre2_x));
    memset(s_pre2_y,  0, sizeof(s_pre2_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_pre4_x,  0, sizeof(s_pre4_x));
    memset(s_pre4_y,  0, sizeof(s_pre4_y));
    memset(s_pre5_x,  0, sizeof(s_pre5_x));
    memset(s_pre5_y,  0, sizeof(s_pre5_y));
    memset(s_pre6_x,  0, sizeof(s_pre6_x));
    memset(s_pre6_y,  0, sizeof(s_pre6_y));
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
    memset(s_post6_x, 0, sizeof(s_post6_x));
    memset(s_post6_y, 0, sizeof(s_post6_y));
    memset(s_post7_x, 0, sizeof(s_post7_x));
    memset(s_post7_y, 0, sizeof(s_post7_y));
    memset(s_aa_y,    0, sizeof(s_aa_y));

    /* Input pre-voicing biquads 1 & 2 (s_pre1, s_pre2) */
    s_pre1_b[0] =  18.12819f;
    s_pre1_b[1] = -35.05553f;
    s_pre1_b[2] =  16.94723f;
    s_pre1_a[0] = -1.766971f;
    s_pre1_a[1] =  0.7805444f;

    s_pre2_b[0] =  35.05553f;
    s_pre2_b[1] =  18.16395f;
    s_pre2_b[2] =  0.0063918f;
    s_pre2_a[0] = -0.1057839f;
    s_pre2_a[1] =  0.0000083f;

    /* Gain-dependent 2nd-order drive filter (s_drive) */
    boger_xt_red_m_update_drive(s_gain_cur);

    /* Fixed 1st-order pre-filter (s_pre4) and 2nd-order peaking pre-EQ (s_pre5) */
    s_pre4_b[0] =  0.9559995f;
    s_pre4_b[1] = -0.8679984f;
    s_pre4_a1   = -0.8239979f;

    s_pre5_b[0] =  1.0426f;
    s_pre5_b[1] = -1.987f;
    s_pre5_b[2] =  0.9574f;
    s_pre5_a[0] =  1.0758f;
    s_pre5_a[1] = -1.987f;
    s_pre5_a[2] =  0.9242f;

    /* 1.2 kHz RBJ 2nd-order Butterworth LPF (s_pre6, w0 = 0.170971 rad, 2Q = 1.414) */
    float w0    = 0.170971f;
    float alpha = sinf(w0) / 1.414f;
    float cw    = cosf(w0);
    s_pre6_b[0] = (1.0f - cw) * 0.5f;
    s_pre6_b[1] =  1.0f - cw;
    s_pre6_b[2] = s_pre6_b[0];
    s_pre6_a[0] =  1.0f + alpha;
    s_pre6_a[1] = -2.0f * cw;
    s_pre6_a[2] =  1.0f - alpha;

    /* Tone Stack (sub_00032034) & Presence (sub_000323A8) */
    boger_xt_red_m_update_tonestack();
    boger_xt_red_m_update_presence();

    /* Seven fixed post-presence voicing biquads (s_post1..s_post7) */
    s_post1_b[0] =  0.6293501f;
    s_post1_b[1] = -1.255205f;
    s_post1_b[2] =  0.6259818f;
    s_post1_a[0] = -1.996595f;
    s_post1_a[1] =  0.99681f;

    s_post2_b[0] =  0.6919012f;
    s_post2_b[1] = -1.255205f;
    s_post2_b[2] =  0.5639319f;
    s_post2_a[0] = -1.989875f;
    s_post2_a[1] =  0.9899314f;

    s_post3_b[0] =  0.6600173f;
    s_post3_b[1] = -1.255205f;
    s_post3_b[2] =  0.5954958f;
    s_post3_a[0] = -1.379001f;
    s_post3_a[1] =  0.412788f;

    s_post4_b[0] =  1.255205f;
    s_post4_b[1] =  0.065196f;
    s_post4_b[2] =  0.0471186f;
    s_post4_a[0] = -0.7625532f;
    s_post4_a[1] =  0.5484f;

    s_post5_b[0] =  1.255205f;
    s_post5_b[1] = -1.19412f;
    s_post5_b[2] =  0.744276f;
    s_post5_a[0] = -0.6311332f;
    s_post5_a[1] =  0.0303643f;

    s_post6_b[0] =  1.255205f;
    s_post6_b[1] =  0.2829882f;
    s_post6_b[2] =  0.3226424f;
    s_post6_a[0] =  1.139531f;
    s_post6_a[1] =  0.4719349f;

    s_post7_b[0] =  1.146035f;
    s_post7_b[1] =  1.255205f;
    s_post7_b[2] =  0.3708645f;
    s_post7_a[0] =  0.5674557f;
    s_post7_a[1] =  0.3112521f;
}

void Boger_XT_Red_M_process(float *data,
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

    s_gain_target   = pow2[knob[0]];
    s_pres_target   = pow2[knob[1]];
    s_master_target = (float)knob[2] * kBogerXtRedMInv255;
    s_bass_target   = pow3[knob[3]];
    s_mid_target    = (float)knob[4] * kBogerXtRedMInv255;
    s_treble_target = pow3[knob[5]];

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Per-sample slewing (+-0.0001f) for Gain, Master, Bass, Middle, Treble */
        s_gain_cur   = boger_xt_red_m_slew(s_gain_cur, s_gain_target);
        s_master_cur = boger_xt_red_m_slew(s_master_cur, s_master_target);
        s_bass_cur   = boger_xt_red_m_slew(s_bass_cur, s_bass_target);
        s_mid_cur    = boger_xt_red_m_slew(s_mid_cur, s_mid_target);
        s_treble_cur = boger_xt_red_m_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        /* Recompute 2nd-order drive filter while Gain is slewing */
        if (s_gain_cur != s_gain_target) {
            boger_xt_red_m_update_drive(s_gain_cur);
        }

        /* Recompute Tone Stack while Bass, Mid, or Treble are slewing */
        if (s_treble_cur != s_treble_target ||
            s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target) {
            boger_xt_red_m_update_tonestack();
        }

        /* Lazy update of Presence filter when Presence changes */
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            boger_xt_red_m_update_presence();
        }

        /* Six-stage pre-clipper filter chain: pre1 -> pre2 -> drive -> pre4 -> pre5 -> 1.2 kHz LPF */
        float x = boger_xt_red_m_biquad(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        x = boger_xt_red_m_biquad(x, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
        x = boger_xt_red_m_biquad_norm(x, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
        x = boger_xt_red_m_iir1(x, s_pre4_b, s_pre4_a1, s_pre4_x, s_pre4_y);
        x = boger_xt_red_m_biquad_norm(x, s_pre5_b, s_pre5_a, s_pre5_x, s_pre5_y);
        x = boger_xt_red_m_biquad_norm(x, s_pre6_b, s_pre6_a, s_pre6_x, s_pre6_y);

        /* Single 4x oversampled asymmetric clipper (+-0.6f, k = -20 / -24) */
        s_clip_cur = x;
        float y1 = boger_xt_red_m_oversampled_clip(s_clip_cur, &s_clip_prev, s_aa_y,
                                                   0.6f, -0.6f, -20.0f, -24.0f);

        /* 3rd-order interactive Bass/Middle/Treble Tone Stack -> linear Master volume */
        float y_tone = boger_xt_red_m_iir3(y1, s_tone_b, s_tone_a, s_tone_x, s_tone_y);
        float y = y_tone * s_master_cur;

        /* Presence shelving network + seven fixed post-EQ voicing biquads */
        y = boger_xt_red_m_biquad(y, s_pres_b,  s_pres_a,  s_pres_x,  s_pres_y);
        y = boger_xt_red_m_biquad(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = boger_xt_red_m_biquad(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = boger_xt_red_m_biquad(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = boger_xt_red_m_biquad(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = boger_xt_red_m_biquad(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);
        y = boger_xt_red_m_biquad(y, s_post6_b, s_post6_a, s_post6_x, s_post6_y);
        y = boger_xt_red_m_biquad(y, s_post7_b, s_post7_a, s_post7_x, s_post7_y);

        /* Output makeup gain (3.0x) -> dual-mono */
        float out = y * 3.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
