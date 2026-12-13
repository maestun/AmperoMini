/*
 * Decompiled Ampero Mini DSP Effect: Messe IV Lead 3 (internal: MesseIVLead3)
 * Primary slot: AMP[40] (11632 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Messe_IV_Lead_3_init @ 0x00030F2D, Messe_IV_Lead_3_process @ 0x00031455
 *
 * Architecture:
 *   Mesa/Boogie Mark IV Lead Channel Voicing 3 (mono input, dual-mono output):
 *     - Input pre-voicing biquad (s_pre1) + 2.0 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.2849517 rad)
 *     - Pre-clipper 3rd-order interactive Bass (0.9*pow3[knob[3]]) / Middle (0.1 + 0.9*pow3[knob[4]]) /
 *       Treble (0.05 + 0.95*pow3[knob[5]]) Tone Stack (s_tone); Treble slewed, Bass/Mid snapped on change
 *     - Scalar slewed Gain drive (pow2[knob[0]]) into 4x linearly-interpolated (176.4 kHz)
 *       asymmetric tube clipper (+1.5*(1 - (1 - 8|u|/1024)^1024), -1.5*(1 - (1 - 7|u|/1024)^1024),
 *       hard-clamped at ±1.5) with 40-tap 4x FIR decimation (coeffAntiAliasing4x15k)
 *     - 5.0x makeup gain and slewed linear Master volume (knob[2]/255)
 *     - 2nd-order bilinear 8 kHz Presence high-shelf network (knob[1]/255)
 *     - Nine fixed Lead-3 post-presence voicing biquads (s_post1..s_post9) and 1.5x output gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2AAC: 1.0f / 255.0f */
static const float kMesseIv3Inv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 812 bytes)
 * ============================================================================ */

static float s_clip_in_cur;      /* AMP_RAM+0x000: current clipper input sample */
static float s_clip_in_prev;     /* AMP_RAM+0x004: previous clipper input sample */
static float s_gain_target;      /* AMP_RAM+0x008: target Gain (pow2[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x00C: per-sample slewed Gain */
static float s_pres_target;      /* AMP_RAM+0x010: target Presence (knob[1] / 255) */
static float s_pres_cur;         /* AMP_RAM+0x014: cached Presence for lazy coeff update */
static float s_master_target;    /* AMP_RAM+0x018: target Master (knob[2] / 255) */
static float s_master_cur;       /* AMP_RAM+0x01C: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x020: target Bass (0.9f * pow3[knob[3]]) */
static float s_bass_cur;         /* AMP_RAM+0x024: cached Bass for lazy tone-stack update */
static float s_mid_target;       /* AMP_RAM+0x028: target Middle (0.1f + 0.9f * pow3[knob[4]]) */
static float s_mid_cur;          /* AMP_RAM+0x02C: cached Middle for lazy tone-stack update */
static float s_treble_target;    /* AMP_RAM+0x030: target Treble (0.05f + 0.95f * pow3[knob[5]]) */
static float s_treble_cur;       /* AMP_RAM+0x034: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x038..0x03C: input pre-EQ biquad a1, a2 */
static float s_pres_a[2];        /* AMP_RAM+0x040..0x044: Presence biquad a1, a2 */
static float s_post1_a[2];       /* AMP_RAM+0x048..0x04C: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];       /* AMP_RAM+0x050..0x054: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];       /* AMP_RAM+0x058..0x05C: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];       /* AMP_RAM+0x060..0x064: post-EQ biquad 4 a1, a2 */
static float s_post5_a[2];       /* AMP_RAM+0x068..0x06C: post-EQ biquad 5 a1, a2 */
static float s_post6_a[2];       /* AMP_RAM+0x070..0x074: post-EQ biquad 6 a1, a2 */
static float s_post7_a[2];       /* AMP_RAM+0x078..0x07C: post-EQ biquad 7 a1, a2 */
static float s_post8_a[2];       /* AMP_RAM+0x080..0x084: post-EQ biquad 8 a1, a2 */
static float s_post9_a[2];       /* AMP_RAM+0x088..0x08C: post-EQ biquad 9 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x090..0x098: input pre-EQ biquad b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x09C..0x0A4: input pre-EQ biquad x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x0A8..0x0B0: input pre-EQ biquad y[0..2] */

static float s_pre2_b[3];        /* AMP_RAM+0x0B4..0x0BC: 2.0 kHz Butterworth LPF b0..b2 */
static float s_pre2_a[3];        /* AMP_RAM+0x0C0..0x0C8: 2.0 kHz Butterworth LPF a0..a2 */
static float s_pre2_x[3];        /* AMP_RAM+0x0CC..0x0D4: 2.0 kHz Butterworth LPF x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x0D8..0x0E0: 2.0 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];        /* AMP_RAM+0x0E4..0x0F0: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x0F4..0x100: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x104..0x110: Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x114..0x120: Tone Stack y[0..3] */

static float s_pres_b[3];        /* AMP_RAM+0x124..0x12C: Presence biquad b0..b2 */
static float s_pres_x[3];        /* AMP_RAM+0x130..0x138: Presence biquad x[0..2] */
static float s_pres_y[3];        /* AMP_RAM+0x13C..0x144: Presence biquad y[0..2] */

static float s_post1_b[3];       /* AMP_RAM+0x148..0x150: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];       /* AMP_RAM+0x154..0x15C: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];       /* AMP_RAM+0x160..0x168: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];       /* AMP_RAM+0x16C..0x174: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];       /* AMP_RAM+0x178..0x180: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];       /* AMP_RAM+0x184..0x18C: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];       /* AMP_RAM+0x190..0x198: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];       /* AMP_RAM+0x19C..0x1A4: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];       /* AMP_RAM+0x1A8..0x1B0: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];       /* AMP_RAM+0x1B4..0x1BC: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];       /* AMP_RAM+0x1C0..0x1C8: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];       /* AMP_RAM+0x1CC..0x1D4: post-EQ biquad 4 y[0..2] */
static float s_post5_b[3];       /* AMP_RAM+0x1D8..0x1E0: post-EQ biquad 5 b0..b2 */
static float s_post5_x[3];       /* AMP_RAM+0x1E4..0x1EC: post-EQ biquad 5 x[0..2] */
static float s_post5_y[3];       /* AMP_RAM+0x1F0..0x1F8: post-EQ biquad 5 y[0..2] */
static float s_post6_b[3];       /* AMP_RAM+0x1FC..0x204: post-EQ biquad 6 b0..b2 */
static float s_post6_x[3];       /* AMP_RAM+0x208..0x210: post-EQ biquad 6 x[0..2] */
static float s_post6_y[3];       /* AMP_RAM+0x214..0x21C: post-EQ biquad 6 y[0..2] */
static float s_post7_b[3];       /* AMP_RAM+0x220..0x228: post-EQ biquad 7 b0..b2 */
static float s_post7_x[3];       /* AMP_RAM+0x22C..0x234: post-EQ biquad 7 x[0..2] */
static float s_post7_y[3];       /* AMP_RAM+0x238..0x240: post-EQ biquad 7 y[0..2] */
static float s_post8_b[3];       /* AMP_RAM+0x244..0x24C: post-EQ biquad 8 b0..b2 */
static float s_post8_x[3];       /* AMP_RAM+0x250..0x258: post-EQ biquad 8 x[0..2] */
static float s_post8_y[3];       /* AMP_RAM+0x25C..0x264: post-EQ biquad 8 y[0..2] */
static float s_post9_b[3];       /* AMP_RAM+0x268..0x270: post-EQ biquad 9 b0..b2 */
static float s_post9_x[3];       /* AMP_RAM+0x274..0x27C: post-EQ biquad 9 x[0..2] */
static float s_post9_y[3];       /* AMP_RAM+0x280..0x288: post-EQ biquad 9 y[0..2] */

static float s_aa_y[40];         /* AMP_RAM+0x28C..0x328: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float messe_iv_3_slew(float cur, float target)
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

/* sub_00031DBC: 3rd-order Bass/Middle/Treble Tone Stack (Lead 2/3 voicing) */
static void messe_iv_3_update_tonestack_coeffs(void)
{
    float b  = s_bass_cur;
    float m  = s_mid_cur;
    float t  = s_treble_cur;
    float t2 = t * t;

    s_tone_b[0] = 0.001419534f * t + 0.0002050582f * m + 0.0039412482f * b
                  + b * t + 0.1445805f * b * m;
    s_tone_b[1] = -0.0014173459f * t - 0.000192105f * m - 0.003720256f * b
                  - 3.0f * b * t - 0.42458051f * b * m;
    s_tone_b[2] = -0.001419534f * t - 0.0002050582f * m - 0.0039412482f * b
                  + 3.0f * b * t + 0.41541949f * b * m;
    s_tone_b[3] = 0.0014173459f * t + 0.000192105f * m + 0.003720256f * b
                  - b * t - 0.1354195f * b * m;

    s_tone_a[0] = 0.001483912f + 0.00037097791f * t - 0.00035488341f * t2
                  + 0.00021989729f * m + 2.2873861e-05f * m * t - 3.5460991e-05f * m * t2
                  + 1.049664f * b + 0.2616134f * b * t - 0.25060311f * b * t2
                  + 0.1550459f * b * m + 0.016122449f * b * m * t - 0.025f * b * m * t2;
    s_tone_a[1] = -0.001352869f - 0.0003382171f * t + 0.0003543364f * t2
                  - 0.0002056337f * m - 1.967933e-05f * m * t + 3.5460991e-05f * m * t2
                  - 3.0494101f * b - 0.76155931f * b * t + 0.75060308f * b * t2
                  - 0.45504481f * b * m - 0.04612245f * b * m * t + 0.075f * b * m * t2;
    s_tone_a[2] = -0.001483713f - 0.00037092829f * t + 0.00035488341f * t2
                  - 0.0002198953f * m - 2.2873861e-05f * m * t + 3.5460991e-05f * m * t2
                  + 2.950336f * b + 0.73838657f * b * t - 0.74939692f * b * t2
                  + 0.4449541f * b * m + 0.043877549f * b * m * t - 0.075f * b * m * t2;
    s_tone_a[3] = 0.001353067f + 0.00033826669f * t - 0.0003543364f * t2
                  + 0.0002056356f * m + 1.967933e-05f * m * t - 3.5460991e-05f * m * t2
                  - 0.95059001f * b - 0.23844071f * b * t + 0.24939691f * b * t2
                  - 0.1449552f * b * m - 0.01387755f * b * m * t + 0.025f * b * m * t2;
}

/* sub_0003214C: 2nd-order bilinear 8 kHz Presence high-shelf network */
static void messe_iv_3_update_presence_coeffs(void)
{
    float p    = s_pres_cur;
    float a_hi = powf(10.0f, (p * 10.0f) / 20.0f);
    float a_lo = powf(10.0f, 0.0f); /* 1.0f */
    float t    = tanf(0.5699034f);  /* pi * 8000 / 44100 */

    float k1 = 2.0f / (a_hi + 1.0f);
    float k2 = 2.0f / (1.0f / a_lo + 1.0f);
    float k3 = 2.0f / (a_lo + 1.0f);
    float k4 = 2.0f / (1.0f / a_hi + 1.0f);

    float u0 = t + k1;
    float u1 = t - k1;
    float u2 = t + k4;
    float u3 = t - k4;

    float v0 = 1.0f + t * k3;
    float v1 = t * k3 - 1.0f;
    float v2 = 1.0f + t * k2;
    float v3 = t * k2 - 1.0f;

    float denom = u0 * v0;
    s_pres_b[0] = (u2 * v3) / denom;
    s_pres_b[1] = (u2 * v2 + u3 * v3) / denom;
    s_pres_b[2] = (u3 * v2) / denom;
    s_pres_a[0] = (u0 * v1 + u1 * v0) / denom;
    s_pres_a[1] = (u1 * v1) / denom;
}

static float messe_iv_3_biquad(float x_in,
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

static float messe_iv_3_waveshaper(float u)
{
    if (u >= 1.5f) {
        return 1.5f;
    }
    if (u <= -1.5f) {
        return -1.5f;
    }

    float abs_u = (u < 0.0f) ? -u : u;
    float k     = (u > 0.0f) ? -8.0f : -7.0f;
    float e     = 1.0f + k * abs_u * 0.0009765625f;
    for (int s = 0; s < 10; s++) {
        e *= e;
    }
    float out = (1.0f - e) * 1.5f;
    return (u > 0.0f) ? out : -out;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Messe_IV_Lead_3_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur     = pow2[knob[0]];
    s_pres_cur     = (float)knob[1] * kMesseIv3Inv255;
    s_master_cur   = (float)knob[2] * kMesseIv3Inv255;
    s_bass_cur     = pow3[knob[3]] * 0.9f;
    s_mid_cur      = 0.1f + pow3[knob[4]] * 0.9f;
    s_treble_cur   = 0.05f + pow3[knob[5]] * 0.95f;
    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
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
    memset(s_post7_x, 0, sizeof(s_post7_x));
    memset(s_post7_y, 0, sizeof(s_post7_y));
    memset(s_post8_x, 0, sizeof(s_post8_x));
    memset(s_post8_y, 0, sizeof(s_post8_y));
    memset(s_post9_x, 0, sizeof(s_post9_x));
    memset(s_post9_y, 0, sizeof(s_post9_y));
    memset(s_aa_y, 0, sizeof(s_aa_y));

    /* Input pre-voicing biquad 1 */
    s_pre1_b[0] = 2465.7332f;
    s_pre1_b[1] = -4912.2251f;
    s_pre1_b[2] = 2446.5518f;
    s_pre1_a[0] = -1.9563688f;
    s_pre1_a[1] = 0.95691371f;

    /* 2.0 kHz RBJ Butterworth LPF (w0 = 0.2849517 rad, 2Q = 1.414) */
    float w0    = 0.28495175f;
    float alpha = sinf(w0) / 1.414f;
    float cs    = cosf(w0);
    s_pre2_b[0] = (1.0f - cs) * 0.5f;
    s_pre2_b[1] = 1.0f - cs;
    s_pre2_b[2] = s_pre2_b[0];
    s_pre2_a[0] = 1.0f + alpha;
    s_pre2_a[1] = -2.0f * cs;
    s_pre2_a[2] = 1.0f - alpha;

    messe_iv_3_update_tonestack_coeffs();
    messe_iv_3_update_presence_coeffs();

    /* Post-presence voicing biquads 1..9 (Lead 3 voicing) */
    s_post1_b[0] = 0.43566951f;
    s_post1_b[1] = -0.8701157f;
    s_post1_b[2] = 0.4344711f;
    s_post1_a[0] = -1.9957572f;
    s_post1_a[1] = 0.99602801f;

    s_post2_b[0] = 0.45120239f;
    s_post2_b[1] = -0.89670283f;
    s_post2_b[2] = 0.44562551f;
    s_post2_a[0] = -1.9963202f;
    s_post2_a[1] = 0.99638683f;

    s_post3_b[0] = 0.45810011f;
    s_post3_b[1] = -0.89670283f;
    s_post3_b[2] = 0.44169471f;
    s_post3_a[0] = -1.9469621f;
    s_post3_a[1] = 0.9543165f;

    s_post4_b[0] = 0.6356653f;
    s_post4_b[1] = -0.89670283f;
    s_post4_b[2] = 0.29129031f;
    s_post4_a[0] = -1.5268342f;
    s_post4_a[1] = 0.58355087f;

    s_post5_b[0] = 0.73461479f;
    s_post5_b[1] = -0.89670283f;
    s_post5_b[2] = 0.32681501f;
    s_post5_a[0] = -0.75058973f;
    s_post5_a[1] = 0.21165469f;

    s_post6_b[0] = 0.89670283f;
    s_post6_b[1] = -0.1286785f;
    s_post6_b[2] = 0.048648801f;
    s_post6_a[0] = -0.1821481f;
    s_post6_a[1] = 0.092487499f;

    s_post7_b[0] = 0.89670283f;
    s_post7_b[1] = -0.2833702f;
    s_post7_b[2] = 0.39563501f;
    s_post7_a[0] = -0.0018881001f;
    s_post7_a[1] = 0.0295751f;

    s_post8_b[0] = 0.89670283f;
    s_post8_b[1] = 0.7399345f;
    s_post8_b[2] = 0.2983802f;
    s_post8_a[0] = 0.048365101f;
    s_post8_a[1] = 0.067122102f;

    s_post9_b[0] = 0.89670283f;
    s_post9_b[1] = 0.78709769f;
    s_post9_b[2] = 0.1310537f;
    s_post9_a[0] = 0.60184979f;
    s_post9_a[1] = 0.1096834f;
}

void Messe_IV_Lead_3_process(float *data,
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
    s_pres_target   = (float)knob[1] * kMesseIv3Inv255;
    s_master_target = (float)knob[2] * kMesseIv3Inv255;
    s_bass_target   = pow3[knob[3]] * 0.9f;
    s_mid_target    = 0.1f + pow3[knob[4]] * 0.9f;
    s_treble_target = 0.05f + pow3[knob[5]] * 0.95f;

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur   = messe_iv_3_slew(s_gain_cur, s_gain_target);
        s_master_cur = messe_iv_3_slew(s_master_cur, s_master_target);
        s_treble_cur = messe_iv_3_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_treble_cur != s_treble_target
            || s_bass_cur != s_bass_target
            || s_mid_cur != s_mid_target) {
            s_bass_cur = s_bass_target;
            s_mid_cur  = s_mid_target;
            messe_iv_3_update_tonestack_coeffs();
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            messe_iv_3_update_presence_coeffs();
        }

        /* Input pre-EQ biquad + 2.0 kHz Butterworth LPF */
        float y = messe_iv_3_biquad(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);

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

        /* Pre-clipper 3rd-order Bass/Middle/Treble Tone Stack */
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

        /* Gain drive + 4x linear interpolation into asymmetric tube clipper */
        float drive   = s_tone_y[0] * s_gain_cur;
        s_clip_in_cur = drive;
        float prev    = s_clip_in_prev;
        float step    = (drive - prev) / 3.0f;
        float up[4];
        float clipped[4];
        up[0] = prev;
        up[1] = prev + step;
        up[2] = prev + 2.0f * step;
        up[3] = prev + 3.0f * step;

        for (int k = 0; k < 4; k++) {
            clipped[k] = messe_iv_3_waveshaper(up[k]);
        }

        /* 40-tap 4x FIR anti-aliasing decimation */
        memmove(&s_aa_y[4], &s_aa_y[0], 36 * sizeof(float));
        s_aa_y[3] = clipped[0];
        s_aa_y[2] = clipped[1];
        s_aa_y[1] = clipped[2];
        s_aa_y[0] = clipped[3];

        float dec = 0.0f;
        for (int k = 39; k >= 0; k--) {
            dec += coeffAntiAliasing4x15k[k] * s_aa_y[k];
        }
        s_clip_in_prev = s_clip_in_cur;

        /* 5.0x makeup gain, Master volume, Presence shelf, 9 post-EQ biquads, 1.5x output gain */
        y = dec * 5.0f * s_master_cur;
        y = messe_iv_3_biquad(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
        y = messe_iv_3_biquad(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = messe_iv_3_biquad(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = messe_iv_3_biquad(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = messe_iv_3_biquad(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = messe_iv_3_biquad(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);
        y = messe_iv_3_biquad(y, s_post6_b, s_post6_a, s_post6_x, s_post6_y);
        y = messe_iv_3_biquad(y, s_post7_b, s_post7_a, s_post7_x, s_post7_y);
        y = messe_iv_3_biquad(y, s_post8_b, s_post8_a, s_post8_x, s_post8_y);
        y = messe_iv_3_biquad(y, s_post9_b, s_post9_a, s_post9_x, s_post9_y);

        float out   = y * 1.5f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
