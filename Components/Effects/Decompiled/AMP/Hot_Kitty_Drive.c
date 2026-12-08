/*
 * Decompiled Ampero Mini DSP Effect: Hot Kitty Drive (internal: HotKittyDrive)
 * Primary slot: AMP[20] (10988 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Hot_Kitty_Drive_init @ 0x000305C1, Hot_Kitty_Drive_process @ 0x00030B41
 *
 * Architecture:
 *   Bad Cat Hot Cat / Matchless-style boutique high-gain amp model (mono input, dual-mono output):
 *     - Two input pre-voicing biquads + slewed Gain scaling (pow2[knob[0]])
 *     - 8x polyphase FIR oversampled (numInt15K) symmetric rational waveshaper
 *       y = 53530 * u / (u^2 + 54300 * |u| + 1731) + 8x FIR decimation (numDec15K)
 *     - Gain-independent 3rd-order Edge voicing filter (pow5[knob[4]]) with 0.5x pad
 *     - 3rd-order interactive Bass (pow3[knob[3]]) / Treble (knob[5]/255) Tone Stack
 *     - Three post-tonestack voicing biquads + 30.0x slewed Master Volume (knob[2]/255)
 *     - 1st-order Presence LPF (850..8850 Hz via 1 - pow5[knob[1]])
 *     - Five post-presence cabinet/voicing biquads + 15.0x output makeup gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x290C: 1.0f / 255.0f */
static const float kHotKittyInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 824 bytes)
 * ============================================================================ */

static float s_pres_a1;          /* AMP_RAM+0x000: 1st-order Presence LPF feedback coeff a1 */
static float s_gain_target;      /* AMP_RAM+0x004: target Gain (pow2[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x008: per-sample slewed Gain */
static float s_pres_target;      /* AMP_RAM+0x00C: target Presence (1.0f - pow5[knob[1]]) */
static float s_pres_cur;         /* AMP_RAM+0x010: cached Presence for lazy coeff update */
static float s_master_target;    /* AMP_RAM+0x014: target Master (knob[2] / 255) */
static float s_master_cur;       /* AMP_RAM+0x018: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x01C: target Bass (pow3[knob[3]]) */
static float s_bass_cur;         /* AMP_RAM+0x020: cached Bass for tone-stack update */
static float s_edge_target;      /* AMP_RAM+0x024: target Edge (pow5[knob[4]]) */
static float s_edge_cur;         /* AMP_RAM+0x028: cached Edge for lazy coeff update */
static float s_treble_target;    /* AMP_RAM+0x02C: target Treble (knob[5] / 255) */
static float s_treble_cur;       /* AMP_RAM+0x030: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x034..0x038: pre-EQ biquad 1 a1, a2 */
static float s_pre2_a[2];        /* AMP_RAM+0x03C..0x040: pre-EQ biquad 2 a1, a2 */
static float s_post1_a[2];       /* AMP_RAM+0x044..0x048: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];       /* AMP_RAM+0x04C..0x050: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];       /* AMP_RAM+0x054..0x058: post-EQ biquad 3 a1, a2 */
static float s_pres_b[2];        /* AMP_RAM+0x05C..0x060: Presence 1st-order LPF b0, b1 */
static float s_pres_x[2];        /* AMP_RAM+0x064..0x068: Presence LPF x[0..1] */
static float s_pres_y[2];        /* AMP_RAM+0x06C..0x070: Presence LPF y[0..1] */
static float s_post4_a[2];       /* AMP_RAM+0x074..0x078: post-EQ biquad 4 a1, a2 */
static float s_post5_a[2];       /* AMP_RAM+0x07C..0x080: post-EQ biquad 5 a1, a2 */
static float s_post6_a[2];       /* AMP_RAM+0x084..0x088: post-EQ biquad 6 a1, a2 */
static float s_post7_a[2];       /* AMP_RAM+0x08C..0x090: post-EQ biquad 7 a1, a2 */
static float s_post8_a[2];       /* AMP_RAM+0x094..0x098: post-EQ biquad 8 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x09C..0x0A4: pre-EQ biquad 1 b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x0A8..0x0B0: pre-EQ biquad 1 x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x0B4..0x0BC: pre-EQ biquad 1 y[0..2] */
static float s_pre2_b[3];        /* AMP_RAM+0x0C0..0x0C8: pre-EQ biquad 2 b0..b2 */
static float s_pre2_x[3];        /* AMP_RAM+0x0CC..0x0D4: pre-EQ biquad 2 x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x0D8..0x0E0: pre-EQ biquad 2 y[0..2] */

static float s_edge_b[4];        /* AMP_RAM+0x0E4..0x0F0: 3rd-order Edge IIR b0..b3 */
static float s_edge_a[4];        /* AMP_RAM+0x0F4..0x100: 3rd-order Edge IIR a0..a3 */
static float s_edge_x[4];        /* AMP_RAM+0x104..0x110: Edge IIR x[0..3] */
static float s_edge_y[4];        /* AMP_RAM+0x114..0x120: Edge IIR y[0..3] */

static float s_tone_b[4];        /* AMP_RAM+0x124..0x130: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x134..0x140: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x144..0x150: Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x154..0x160: Tone Stack y[0..3] */

static float s_post1_b[3];       /* AMP_RAM+0x164..0x16C: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];       /* AMP_RAM+0x170..0x178: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];       /* AMP_RAM+0x17C..0x184: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];       /* AMP_RAM+0x188..0x190: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];       /* AMP_RAM+0x194..0x19C: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];       /* AMP_RAM+0x1A0..0x1A8: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];       /* AMP_RAM+0x1AC..0x1B4: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];       /* AMP_RAM+0x1B8..0x1C0: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];       /* AMP_RAM+0x1C4..0x1CC: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];       /* AMP_RAM+0x1D0..0x1D8: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];       /* AMP_RAM+0x1DC..0x1E4: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];       /* AMP_RAM+0x1E8..0x1F0: post-EQ biquad 4 y[0..2] */
static float s_post5_b[3];       /* AMP_RAM+0x1F4..0x1FC: post-EQ biquad 5 b0..b2 */
static float s_post5_x[3];       /* AMP_RAM+0x200..0x208: post-EQ biquad 5 x[0..2] */
static float s_post5_y[3];       /* AMP_RAM+0x20C..0x214: post-EQ biquad 5 y[0..2] */
static float s_post6_b[3];       /* AMP_RAM+0x218..0x220: post-EQ biquad 6 b0..b2 */
static float s_post6_x[3];       /* AMP_RAM+0x224..0x22C: post-EQ biquad 6 x[0..2] */
static float s_post6_y[3];       /* AMP_RAM+0x230..0x238: post-EQ biquad 6 y[0..2] */
static float s_post7_b[3];       /* AMP_RAM+0x23C..0x244: post-EQ biquad 7 b0..b2 */
static float s_post7_x[3];       /* AMP_RAM+0x248..0x250: post-EQ biquad 7 x[0..2] */
static float s_post7_y[3];       /* AMP_RAM+0x254..0x25C: post-EQ biquad 7 y[0..2] */
static float s_post8_b[3];       /* AMP_RAM+0x260..0x268: post-EQ biquad 8 b0..b2 */
static float s_post8_x[3];       /* AMP_RAM+0x26C..0x274: post-EQ biquad 8 x[0..2] */
static float s_post8_y[3];       /* AMP_RAM+0x278..0x280: post-EQ biquad 8 y[0..2] */

static float s_aa_x[5];          /* AMP_RAM+0x284..0x294: 5-sample polyphase interpolation delay */
static float s_aa_y[40];         /* AMP_RAM+0x298..0x334: 40-tap 8x decimation FIR buffer */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float hot_kitty_slew(float cur, float target)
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

static void hot_kitty_update_edge_coeffs(float e)
{
    s_edge_b[0] = 5.943347e-05f + e * 0.05242032f;
    s_edge_b[1] = 5.943347e-05f - e * 0.05242032f;
    s_edge_b[2] = e * (-0.05242032f) - 5.943347e-05f;
    s_edge_b[3] = e * 0.05242032f - 5.943347e-05f;

    s_edge_a[0] = e + 0.00164861f;
    s_edge_a[1] = e * (-2.564223f) - 0.0009312053f;
    s_edge_a[2] = e * 2.129166f - 0.001647793f;
    s_edge_a[3] = 0.0009320221f - e * 0.5649431f;
}

static void hot_kitty_update_presence_coeffs(float inv_p)
{
    float s = sinf((850.0f + inv_p * 8000.0f) * 3.14159265f / FS);
    float d = s + 1.0f;
    float b = s / d;

    s_pres_b[0] = b;
    s_pres_b[1] = b;
    s_pres_a1   = (s - 1.0f) / d;
}

/* sub_00031800: 3rd-order Bass/Treble Tone Stack coefficient matrix */
static void hot_kitty_update_tonestack_coeffs(float b, float t)
{
    float b2 = b * b;
    float t2 = t * t;

    s_tone_b[0] = -0.00011124385f - 0.00084606463f * t
                  - 0.17084679f * b - 1.2272727f * b * t
                  + 0.17089822f * b2 + 1.21998f * b2 * t;
    s_tone_b[1] = 7.3182445e-05f + 0.00084171555f * t
                  + 0.43640361f * b + 3.6835036f * b * t
                  - 0.43643601f * b2 - 3.6599395f * b2 * t;
    s_tone_b[2] = 0.00011124385f + 0.00084606463f * t
                  - 0.36594436f * b - 3.6851795f * b * t
                  + 0.36589296f * b2 + 3.6599395f * b2 * t;
    s_tone_b[3] = -7.3182445e-05f - 0.00084171555f * t
                  + 0.1003876f * b + 1.2289492f * b * t
                  - 0.10035519f * b2 - 1.21998f * b2 * t;

    s_tone_a[0] = -0.0011873466f - 0.0041938908f * t + 0.0034440539f * t2
                  - 1.7378568f * b - 6.1087632f * b * t + 5.0204301f * b * t2
                  + 1.7289615f * b2 + 6.0758181f * b2 * t - 4.9935751f * b2 * t2;
    s_tone_a[1] = 0.00074593382f + 0.002612361f * t - 0.0034279469f * t2
                  + 4.5481424f * b + 16.01018f * b * t - 15.02127f * b * t2
                  - 4.5225756f * b2 - 15.91549f * b2 * t + 14.93415f * b2 * t2;
    s_tone_a[2] = 0.0011853016f + 0.004186586f * t - 0.0034440539f * t2
                  - 3.8921339f * b - 13.71214f * b * t + 14.98122f * b * t2
                  + 3.8684979f * b2 + 13.6246f * b2 * t - 14.88758f * b2 * t2;
    s_tone_a[3] = -0.00074797877f - 0.002619666f * t + 0.0034279469f * t2
                  + 1.0818302f * b + 3.810734f * b * t - 4.9803782f * b * t2
                  - 1.0748623f * b2 - 3.7849269f * b2 * t + 4.9470029f * b2 * t2;
}

static float hot_kitty_biquad(float x_in,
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

static float hot_kitty_iir3(float x_in,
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

static float hot_kitty_waveshaper(float u)
{
    float abs_u = (u < 0.0f) ? -u : u;
    float mag   = (53530.0f * abs_u) / (abs_u * abs_u + 54300.0f * abs_u + 1731.0f);
    return (u < 0.0f) ? -mag : mag;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Hot_Kitty_Drive_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow2[knob[0]];
    s_pres_cur   = 1.0f - pow5[knob[1]];
    s_master_cur = (float)knob[2] * kHotKittyInv255;
    s_bass_cur   = pow3[knob[3]];
    s_edge_cur   = pow5[knob[4]];
    s_treble_cur = (float)knob[5] * kHotKittyInv255;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_edge_x, 0, sizeof(s_edge_x));
    memset(s_edge_y, 0, sizeof(s_edge_y));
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
    memset(s_aa_x, 0, sizeof(s_aa_x));
    memset(s_aa_y, 0, sizeof(s_aa_y));

    /* Pre-voicing biquad 1 & 2 */
    s_pre1_b[0] = 1.221362f;
    s_pre1_b[1] = -2.402855f;
    s_pre1_b[2] = 1.181667f;
    s_pre1_a[0] = -1.663801f;
    s_pre1_a[1] = 0.7239172f;

    s_pre2_b[0] = 2.402855f;
    s_pre2_b[1] = -1.508111f;
    s_pre2_b[2] = 0.75923f;
    s_pre2_a[0] = -1.880879f;
    s_pre2_a[1] = 0.8856982f;

    hot_kitty_update_edge_coeffs(s_edge_cur);
    hot_kitty_update_tonestack_coeffs(s_bass_cur, s_treble_cur);

    /* Post-tonestack biquads 1..3 */
    s_post1_b[0] = 0.9523707f;
    s_post1_b[1] = -1.620109f;
    s_post1_b[2] = 0.6695179f;
    s_post1_a[0] = -0.8802073f;
    s_post1_a[1] = 0.0285823f;

    s_post2_b[0] = 0.545322f;
    s_post2_b[1] = -0.2398533f;
    s_post2_b[2] = 0.1956516f;
    s_post2_a[0] = -0.2353616f;
    s_post2_a[1] = 0.488005f;

    s_post3_b[0] = 1.077116f;
    s_post3_b[1] = -1.620109f;
    s_post3_b[2] = 0.6376054f;
    s_post3_a[0] = -1.830863f;
    s_post3_a[1] = 0.8330223f;

    hot_kitty_update_presence_coeffs(s_pres_cur);

    /* Post-presence biquads 4..8 */
    s_post4_b[0] = 0.6071654f;
    s_post4_b[1] = -1.201525f;
    s_post4_b[2] = 0.5946037f;
    s_post4_a[0] = -1.984982f;
    s_post4_a[1] = 0.9850755f;

    s_post5_b[0] = 0.6932701f;
    s_post5_b[1] = -1.201525f;
    s_post5_b[2] = 0.5095305f;
    s_post5_a[0] = -1.31967f;
    s_post5_a[1] = 0.3330635f;

    s_post6_b[0] = 1.152628f;
    s_post6_b[1] = -1.201525f;
    s_post6_b[2] = 0.806763f;
    s_post6_a[0] = -1.125545f;
    s_post6_a[1] = 0.7789782f;

    s_post7_b[0] = 1.201525f;
    s_post7_b[1] = -0.8220377f;
    s_post7_b[2] = 0.4721733f;
    s_post7_a[0] = -0.8138492f;
    s_post7_a[1] = 0.1190519f;

    s_post8_b[0] = 1.201525f;
    s_post8_b[1] = 0.4530438f;
    s_post8_b[2] = 0.6730594f;
    s_post8_a[0] = 0.4892992f;
    s_post8_a[1] = 0.6478313f;
}

void Hot_Kitty_Drive_process(float *data,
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
    s_pres_target   = 1.0f - pow5[knob[1]];
    s_master_target = (float)knob[2] * kHotKittyInv255;
    s_bass_target   = pow3[knob[3]];
    s_edge_target   = pow5[knob[4]];
    s_treble_target = (float)knob[5] * kHotKittyInv255;

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur   = hot_kitty_slew(s_gain_cur, s_gain_target);
        s_master_cur = hot_kitty_slew(s_master_cur, s_master_target);
        s_treble_cur = hot_kitty_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_edge_cur != s_edge_target) {
            s_edge_cur = s_edge_target;
            hot_kitty_update_edge_coeffs(s_edge_cur);
        }
        if (s_bass_cur != s_bass_target || s_treble_cur != s_treble_target) {
            s_bass_cur = s_bass_target;
            hot_kitty_update_tonestack_coeffs(s_bass_cur, s_treble_cur);
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            hot_kitty_update_presence_coeffs(s_pres_cur);
        }

        /* Pre-voicing biquads + Gain */
        float y = hot_kitty_biquad(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        y = hot_kitty_biquad(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
        float x_drive = y * s_gain_cur;

        /* 8x polyphase interpolation (numInt15K) */
        s_aa_x[4] = s_aa_x[3];
        s_aa_x[3] = s_aa_x[2];
        s_aa_x[2] = s_aa_x[1];
        s_aa_x[1] = s_aa_x[0];
        s_aa_x[0] = x_drive;

        float ynl[8];
        for (int p = 0; p < 8; p++) {
            float x_up = (s_aa_x[0] * numInt15K[p][0]
                          + s_aa_x[1] * numInt15K[p][1]
                          + s_aa_x[2] * numInt15K[p][2]
                          + s_aa_x[3] * numInt15K[p][3]
                          + s_aa_x[4] * numInt15K[p][4]) * 8.0f;
            ynl[p] = hot_kitty_waveshaper(x_up);
        }

        /* 8x symmetric FIR decimation (numDec15K) */
        memmove(&s_aa_y[8], &s_aa_y[0], 32 * sizeof(float));
        for (int p = 0; p < 8; p++) {
            s_aa_y[p] = ynl[7 - p];
        }

        float y_dec = 0.0f;
        for (int k = 0; k < 20; k++) {
            y_dec += (s_aa_y[k] + s_aa_y[39 - k]) * numDec15K[k];
        }

        /* Edge 3rd-order filter (with 0.5x pad) + Bass/Treble Tone Stack */
        y = hot_kitty_iir3(y_dec, s_edge_b, s_edge_a, s_edge_x, s_edge_y) * 0.5f;
        y = hot_kitty_iir3(y, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Post-tonestack voicing biquads 1..3 */
        y = hot_kitty_biquad(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = hot_kitty_biquad(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = hot_kitty_biquad(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);

        /* Master Volume + 1st-order Presence LPF */
        y *= 30.0f * s_master_cur;
        s_pres_x[0] = y;
        s_pres_y[0] = s_pres_b[0] * s_pres_x[0] + s_pres_b[1] * s_pres_x[1]
                      - s_pres_a1 * s_pres_y[1];
        s_pres_x[1] = s_pres_x[0];
        s_pres_y[1] = s_pres_y[0];
        y = s_pres_y[0];

        /* Post-presence voicing biquads 4..8 + 15.0x output gain */
        y = hot_kitty_biquad(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = hot_kitty_biquad(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);
        y = hot_kitty_biquad(y, s_post6_b, s_post6_a, s_post6_x, s_post6_y);
        y = hot_kitty_biquad(y, s_post7_b, s_post7_a, s_post7_x, s_post7_y);
        y = hot_kitty_biquad(y, s_post8_b, s_post8_a, s_post8_x, s_post8_y);

        float out = y * 15.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
