/*
 * Decompiled Ampero Mini DSP Effect: Messe IIC+ 1 (internal: MesseIICPlus1)
 * Primary slot: AMP[21] (12436 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Messe_IIC_Plus_1_init @ 0x00030F2D, Messe_IIC_Plus_1_process @ 0x00031385
 *
 * Architecture:
 *   Mesa/Boogie Mark IIC+ Channel 1 (Clean / Crunch voicing, mono input, dual-mono output):
 *     - Input pre-voicing biquad + 2 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.2849517 rad)
 *     - 3rd-order interactive Bass (pow4[knob[3]]) / Middle (knob[4]/255) / Treble (0.01 + 0.99*pow3[knob[5]]) Tone Stack
 *     - Gain-dependent 1st-order bright/volume shelving filter (pow2[knob[0]])
 *     - 4x linearly-interpolated oversampled asymmetric tube clipper
 *       (+1.3 * (1 - (1 - 5|u|/1024)^1024), -1.3 * (1 - (1 - 4|u|/1024)^1024), hard-clamped at ±1.3)
 *       with 40-tap 4x FIR anti-aliasing decimation (coeffAntiAliasing4x15k)
 *     - Slewed linear Master volume (knob[2]/255)
 *     - 2nd-order bilinear 1.5 kHz Presence shelving network (knob[1]/255)
 *     - Six post-presence voicing biquads (s_post1..s_post6)
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2DC8: 1.0f / 255.0f */
static const float kMesseIic1Inv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 712 bytes)
 * ============================================================================ */

static float s_clip_in_cur;      /* AMP_RAM+0x000: current clipper input sample */
static float s_clip_in_prev;     /* AMP_RAM+0x004: previous clipper input sample */
static float s_gain_target;      /* AMP_RAM+0x008: target Gain (pow2[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x00C: per-sample slewed Gain */
static float s_pres_target;      /* AMP_RAM+0x010: target Presence (knob[1] / 255) */
static float s_pres_cur;         /* AMP_RAM+0x014: cached Presence for lazy coeff update */
static float s_master_target;    /* AMP_RAM+0x018: target Master (knob[2] / 255) */
static float s_master_cur;       /* AMP_RAM+0x01C: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x020: target Bass (pow4[knob[3]]) */
static float s_bass_cur;         /* AMP_RAM+0x024: per-sample slewed Bass */
static float s_mid_target;       /* AMP_RAM+0x028: target Middle (knob[4] / 255) */
static float s_mid_cur;          /* AMP_RAM+0x02C: per-sample slewed Middle */
static float s_treble_target;    /* AMP_RAM+0x030: target Treble (0.01f + 0.99f * pow3[knob[5]]) */
static float s_treble_cur;       /* AMP_RAM+0x034: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x038..0x03C: input pre-EQ biquad a1, a2 */
static float s_drive_b[2];       /* AMP_RAM+0x040..0x044: Gain-dependent 1st-order bright/vol b0, b1 */
static float s_drive_a[2];       /* AMP_RAM+0x048..0x04C: Gain-dependent 1st-order bright/vol a0, a1 */
static float s_drive_x[2];       /* AMP_RAM+0x050..0x054: drive filter x[0..1] */
static float s_drive_y[2];       /* AMP_RAM+0x058..0x05C: drive filter y[0..1] */
static float s_pres_a[2];        /* AMP_RAM+0x060..0x064: Presence biquad a1, a2 */
static float s_post1_a[2];       /* AMP_RAM+0x068..0x06C: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];       /* AMP_RAM+0x070..0x074: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];       /* AMP_RAM+0x078..0x07C: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];       /* AMP_RAM+0x080..0x084: post-EQ biquad 4 a1, a2 */
static float s_post5_a[2];       /* AMP_RAM+0x088..0x08C: post-EQ biquad 5 a1, a2 */
static float s_post6_a[2];       /* AMP_RAM+0x090..0x094: post-EQ biquad 6 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x098..0x0A0: input pre-EQ biquad b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x0A4..0x0AC: input pre-EQ x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x0B0..0x0B8: input pre-EQ y[0..2] */

static float s_pre2_b[3];        /* AMP_RAM+0x0BC..0x0C4: 2 kHz Butterworth LPF b0..b2 */
static float s_pre2_a[3];        /* AMP_RAM+0x0C8..0x0D0: 2 kHz Butterworth LPF a0..a2 */
static float s_pre2_x[3];        /* AMP_RAM+0x0D4..0x0DC: 2 kHz Butterworth LPF x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x0E0..0x0E8: 2 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];        /* AMP_RAM+0x0EC..0x0F8: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x0FC..0x108: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x10C..0x118: Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x11C..0x128: Tone Stack y[0..3] */

static float s_pres_b[3];        /* AMP_RAM+0x12C..0x134: Presence biquad b0..b2 */
static float s_pres_x[3];        /* AMP_RAM+0x138..0x140: Presence biquad x[0..2] */
static float s_pres_y[3];        /* AMP_RAM+0x144..0x14C: Presence biquad y[0..2] */

static float s_post1_b[3];       /* AMP_RAM+0x150..0x158: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];       /* AMP_RAM+0x15C..0x164: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];       /* AMP_RAM+0x168..0x170: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];       /* AMP_RAM+0x174..0x17C: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];       /* AMP_RAM+0x180..0x188: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];       /* AMP_RAM+0x18C..0x194: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];       /* AMP_RAM+0x198..0x1A0: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];       /* AMP_RAM+0x1A4..0x1AC: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];       /* AMP_RAM+0x1B0..0x1B8: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];       /* AMP_RAM+0x1BC..0x1C4: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];       /* AMP_RAM+0x1C8..0x1D0: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];       /* AMP_RAM+0x1D4..0x1DC: post-EQ biquad 4 y[0..2] */
static float s_post5_b[3];       /* AMP_RAM+0x1E0..0x1E8: post-EQ biquad 5 b0..b2 */
static float s_post5_x[3];       /* AMP_RAM+0x1EC..0x1F4: post-EQ biquad 5 x[0..2] */
static float s_post5_y[3];       /* AMP_RAM+0x1F8..0x200: post-EQ biquad 5 y[0..2] */
static float s_post6_b[3];       /* AMP_RAM+0x204..0x20C: post-EQ biquad 6 b0..b2 */
static float s_post6_x[3];       /* AMP_RAM+0x210..0x218: post-EQ biquad 6 x[0..2] */
static float s_post6_y[3];       /* AMP_RAM+0x21C..0x224: post-EQ biquad 6 y[0..2] */

static float s_aa_y[40];         /* AMP_RAM+0x228..0x2C4: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float messe_iic_1_slew(float cur, float target)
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

static void messe_iic_1_update_drive_coeffs(float g)
{
    float g2 = g * g;
    s_drive_b[0] = g2 - g * 1.094482f;
    s_drive_b[1] = g * 0.9055178f - g2;
    s_drive_a[0] = (g2 - g) - 0.09448224f;
    s_drive_a[1] = (g - g2) - 0.09448224f;
}

/* sub_00031CC8: 3rd-order Bass/Middle/Treble Tone Stack */
static void messe_iic_1_update_tonestack_coeffs(float b, float m, float t)
{
    float t2 = t * t;

    s_tone_b[0] = 0.001419534f * t + 0.0002243567f * m + 0.0042694542f * b
                  + b * t + 0.1581859f * b * m;
    s_tone_b[1] = -0.0014173459f * t - 0.0001728065f * m - 0.00339205f * b
                  - 3.0f * b * t - 0.4381859f * b * m;
    s_tone_b[2] = -0.001419534f * t - 0.0002243567f * m - 0.0042694542f * b
                  + 3.0f * b * t + 0.4018141f * b * m;
    s_tone_b[3] = 0.0014173459f * t + 0.0001728065f * m + 0.00339205f * b
                  - b * t - 0.1218141f * b * m;

    s_tone_a[0] = 0.0016770459f + 0.0004192614f * t - 0.00035488341f * t2
                  + 0.0002411271f * m + 2.769849e-05f * m * t - 3.5460991e-05f * m * t2
                  + 1.186095f * b + 0.2957091f * b * t - 0.25060311f * b * t2
                  + 0.1700134f * b * m + 0.019523811f * b * m * t - 0.025f * b * m * t2;
    s_tone_a[1] = -0.001159437f - 0.00028985919f * t + 0.0003543364f * t2
                  - 0.00018440079f * m - 1.48547e-05f * m * t + 3.5460991e-05f * m * t2
                  - 3.1850879f * b - 0.7954908f * b * t + 0.75060308f * b * t2
                  - 0.4700093f * b * m - 0.049523812f * b * m * t + 0.075f * b * m * t2;
    s_tone_a[2] = -0.001676252f - 0.00041906291f * t + 0.00035488341f * t2
                  - 0.0002411192f * m - 2.769849e-05f * m * t + 3.5460991e-05f * m * t2
                  + 2.813906f * b + 0.70429093f * b * t - 0.74939692f * b * t2
                  + 0.4299866f * b * m + 0.040476192f * b * m * t - 0.075f * b * m * t2;
    s_tone_a[3] = 0.001160231f + 0.00029005771f * t - 0.0003543364f * t2
                  + 0.0001844088f * m + 1.48547e-05f * m * t - 3.5460991e-05f * m * t2
                  - 0.81491202f * b - 0.2045092f * b * t + 0.24939691f * b * t2
                  - 0.1299907f * b * m - 0.01047619f * b * m * t + 0.025f * b * m * t2;
}

/* sub_00032058: 2nd-order bilinear Presence shelving network */
static void messe_iic_1_update_presence_coeffs(void)
{
    if (s_pres_cur == 0.0f) {
        s_pres_cur = 0.01f;
    }
    float p    = s_pres_cur;
    float a_hi = powf(10.0f, (p * 10.0f) / 20.0f);
    float a_lo = powf(10.0f, p / 20.0f);
    float t    = tanf(0.1068569f);

    float k1 = 2.0f / (a_hi + 1.0f);
    float k2 = 2.0f / (1.0f / a_lo + 1.0f);
    float k3 = 2.0f / (a_lo + 1.0f);
    float k4 = 2.0f / (1.0f / a_hi + 1.0f);

    float u0 = t + k1;
    float u1 = t - k1;
    float u2 = t + k4;
    float u3 = t - k4;

    float v0 = 1.0f + t * k3;
    float v1 = 1.0f - t * k3;
    float v2 = 1.0f + t * k2;
    float v3 = 1.0f - t * k2;

    float denom = u0 * v0;
    s_pres_b[0] = (u2 * v3) / denom;
    s_pres_b[1] = (u2 * v2 + u3 * v3) / denom;
    s_pres_b[2] = (u3 * v2) / denom;
    s_pres_a[0] = (u0 * v1 + u1 * v0) / denom;
    s_pres_a[1] = (u1 * v1) / denom;
}

static float messe_iic_1_biquad(float x_in,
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

static float messe_iic_1_waveshaper(float u)
{
    if (u >= 1.3f) {
        return 1.3f;
    }
    if (u <= -1.3f) {
        return -1.3f;
    }

    float abs_u = (u < 0.0f) ? -u : u;
    float k     = (u > 0.0f) ? -5.0f : -4.0f;
    float e     = 1.0f + k * abs_u * 0.0009765625f;
    for (int s = 0; s < 10; s++) {
        e *= e;
    }
    float out = (1.0f - e) * 1.3f;
    return (u > 0.0f) ? out : -out;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Messe_IIC_Plus_1_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur     = pow2[knob[0]];
    s_pres_cur     = (float)knob[1] * kMesseIic1Inv255;
    s_master_cur   = (float)knob[2] * kMesseIic1Inv255;
    s_bass_cur     = pow4[knob[3]];
    s_mid_cur      = (float)knob[4] * kMesseIic1Inv255;
    s_treble_cur   = 0.01f + pow3[knob[5]] * 0.99f;
    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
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
    memset(s_aa_y, 0, sizeof(s_aa_y));

    /* Input pre-voicing biquad 1 */
    s_pre1_b[0] = 2465.733f;
    s_pre1_b[1] = -4912.225f;
    s_pre1_b[2] = 2446.552f;
    s_pre1_a[0] = -1.956369f;
    s_pre1_a[1] = 0.9569137f;

    /* 2 kHz RBJ Butterworth LPF (w0 = 0.2849517 rad, 2Q = 1.414) */
    float w0    = 0.2849517f;
    float alpha = sinf(w0) / 1.414f;
    float cs    = cosf(w0);
    s_pre2_b[0] = (1.0f - cs) * 0.5f;
    s_pre2_b[1] = 1.0f - cs;
    s_pre2_b[2] = s_pre2_b[0];
    s_pre2_a[0] = 1.0f + alpha;
    s_pre2_a[1] = -2.0f * cs;
    s_pre2_a[2] = 1.0f - alpha;

    messe_iic_1_update_tonestack_coeffs(s_bass_cur, s_mid_cur, s_treble_cur);
    messe_iic_1_update_drive_coeffs(s_gain_cur);
    messe_iic_1_update_presence_coeffs();

    /* Post-presence voicing biquads 1..6 */
    s_post1_b[0] = 0.3634097f;
    s_post1_b[1] = -0.7215851f;
    s_post1_b[2] = 0.358267f;
    s_post1_a[0] = -1.996672f;
    s_post1_a[1] = 0.9967653f;

    s_post2_b[0] = 0.6223038f;
    s_post2_b[1] = -1.241684f;
    s_post2_b[2] = 0.6194318f;
    s_post2_a[0] = -1.993516f;
    s_post2_a[1] = 0.9937149f;

    s_post3_b[0] = 1.241684f;
    s_post3_b[1] = -1.229086f;
    s_post3_b[2] = 0.9009717f;
    s_post3_a[0] = -0.9058071f;
    s_post3_a[1] = 0.6242073f;

    s_post4_b[0] = 1.141295f;
    s_post4_b[1] = -1.241684f;
    s_post4_b[2] = 0.6344272f;
    s_post4_a[0] = -1.040511f;
    s_post4_a[1] = 0.6289817f;

    s_post5_b[0] = 1.241684f;
    s_post5_b[1] = 0.6024673f;
    s_post5_b[2] = 0.873567f;
    s_post5_a[0] = 0.5226998f;
    s_post5_a[1] = 0.6838359f;

    s_post6_b[0] = 1.200351f;
    s_post6_b[1] = 1.241684f;
    s_post6_b[2] = 0.350321f;
    s_post6_a[0] = 1.123518f;
    s_post6_a[1] = 0.479752f;
}

void Messe_IIC_Plus_1_process(float *data,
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
    s_pres_target   = (float)knob[1] * kMesseIic1Inv255;
    s_master_target = (float)knob[2] * kMesseIic1Inv255;
    s_bass_target   = pow4[knob[3]];
    s_mid_target    = (float)knob[4] * kMesseIic1Inv255;
    s_treble_target = 0.01f + pow3[knob[5]] * 0.99f;

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur   = messe_iic_1_slew(s_gain_cur, s_gain_target);
        s_master_cur = messe_iic_1_slew(s_master_cur, s_master_target);
        s_bass_cur   = messe_iic_1_slew(s_bass_cur, s_bass_target);
        s_mid_cur    = messe_iic_1_slew(s_mid_cur, s_mid_target);
        s_treble_cur = messe_iic_1_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_bass_cur != s_bass_target
            || s_mid_cur != s_mid_target
            || s_treble_cur != s_treble_target) {
            messe_iic_1_update_tonestack_coeffs(s_bass_cur, s_mid_cur, s_treble_cur);
        }
        if (s_gain_cur != s_gain_target) {
            messe_iic_1_update_drive_coeffs(s_gain_cur);
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            messe_iic_1_update_presence_coeffs();
        }

        /* Input pre-EQ biquad + 2 kHz Butterworth LPF */
        float y = messe_iic_1_biquad(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);

        s_pre2_x[0] = y;
        s_pre2_y[0] = (s_pre2_b[0] * s_pre2_x[0]
                       + s_pre2_b[1] * s_pre2_x[1]
                       + s_pre2_b[2] * s_pre2_x[2]
                       - s_pre2_a[1] * s_pre2_y[1]
                       - s_pre2_a[2] * s_pre2_y[2]) / s_pre2_a[0];
        s_pre2_x[2] = s_pre2_x[1];
        s_pre2_x[1] = s_pre2_x[0];
        s_pre2_y[2] = s_pre2_y[1];
        s_pre2_y[1] = s_pre2_y[0];
        y = s_pre2_y[0];

        /* 3rd-order Bass/Middle/Treble Tone Stack */
        s_tone_x[0] = y;
        s_tone_y[0] = (s_tone_b[0] * s_tone_x[0]
                       + s_tone_b[1] * s_tone_x[1]
                       + s_tone_b[2] * s_tone_x[2]
                       + s_tone_b[3] * s_tone_x[3]
                       - s_tone_a[1] * s_tone_y[1]
                       - s_tone_a[2] * s_tone_y[2]
                       - s_tone_a[3] * s_tone_y[3]) / s_tone_a[0];
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = s_tone_x[0];
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = s_tone_y[0];
        y = s_tone_y[0];

        /* Gain-dependent 1st-order bright/volume shelving filter */
        s_drive_x[0] = y;
        s_drive_y[0] = (s_drive_b[0] * s_drive_x[0]
                        + s_drive_b[1] * s_drive_x[1]
                        - s_drive_a[1] * s_drive_y[1]) / s_drive_a[0];
        s_drive_x[1] = s_drive_x[0];
        s_drive_y[1] = s_drive_y[0];
        s_clip_in_cur = s_drive_y[0];

        /* 4x linear upsampling + asymmetric exponential clipper */
        float diff = (s_clip_in_cur - s_clip_in_prev) / 3.0f;
        float c[4];
        for (int k = 0; k < 4; k++) {
            c[k] = messe_iic_1_waveshaper(s_clip_in_prev + diff * (float)k);
        }
        s_clip_in_prev = s_clip_in_cur;

        /* 40-tap 4x FIR decimation (coeffAntiAliasing4x15k) */
        memmove(&s_aa_y[4], &s_aa_y[0], 36 * sizeof(float));
        s_aa_y[3] = c[0];
        s_aa_y[2] = c[1];
        s_aa_y[1] = c[2];
        s_aa_y[0] = c[3];

        float y_dec = 0.0f;
        for (int k = 0; k < 40; k++) {
            y_dec += s_aa_y[k] * coeffAntiAliasing4x15k[k];
        }

        /* Master Volume + 2nd-order Presence + Post-EQ biquads 1..6 */
        y = y_dec * s_master_cur;
        y = messe_iic_1_biquad(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
        y = messe_iic_1_biquad(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = messe_iic_1_biquad(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = messe_iic_1_biquad(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = messe_iic_1_biquad(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = messe_iic_1_biquad(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);
        y = messe_iic_1_biquad(y, s_post6_b, s_post6_a, s_post6_x, s_post6_y);

        data[i]     = y;
        data[i + 1] = y;
    }
}
