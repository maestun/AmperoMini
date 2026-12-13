/*
 * Decompiled Ampero Mini DSP Effect: Dizzle VH+ B (internal: DizzleVHBPlus)
 * Primary slot: AMP[44] (11980 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Dizzle_VH_Plus_B_init @ 0x00030F2D, Dizzle_VH_Plus_B_process @ 0x00031371
 *
 * Architecture:
 *   Diezel VH4 Channel 3/4 ("VH+ B" high-gain Blue+) guitar amplifier
 *   (mono input, dual-mono output):
 *     - Fixed input pre-voicing biquad (s_pre1)
 *     - Gain-dependent 1st-order bright/HPF shelving stage (pow2[knob[0]], lazy update)
 *     - 1.5 kHz RBJ 2nd-order Butterworth LPF (s_pre2, w0 = 0.2137138 rad, 2Q = 1.414)
 *     - Stage 1: 0.6x drive into 4x linearly-interpolated oversampled asymmetric clipper
 *       (+1.0 * (1 - (1 - 6|u|/1024)^1024), -1.0 * (1 - (1 - 7|u|/1024)^1024))
 *       with 40-tap FIR decimation (coeffAntiAliasing4x15k)
 *     - 3rd-order interactive Bass (pow2_5[knob[3]]) / Middle (knob[4]/255) /
 *       Treble (knob[5]/255) Tone Stack (s_tone, sub_00031D9C)
 *     - Stage 2: Slewed Master volume (knob[2]/255) driving a second 4x oversampled
 *       asymmetric power-amp clipper (+0.8 * (1 - (1 - |u|/1024)^1024),
 *       -0.8 * (1 - (1 - 0.8|u|/1024)^1024)) with 40-tap FIR decimation
 *     - 2nd-order bilinear Presence network (s_pres, sub_00032284, pow2[knob[1]],
 *       clamped to 0.01f if zero, sin(0.01424759))
 *     - Six fixed post-presence voicing biquads (s_post1..s_post6) and 15.0x output gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2BF8: 1.0f / 255.0f (0x3B808081) */
static const float kDizzleVhbPlusInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 880 bytes)
 * ============================================================================ */

static float s_clip1_cur;        /* AMP_RAM+0x000: stage 1 clipper current input */
static float s_clip1_prev;       /* AMP_RAM+0x004: stage 1 clipper previous input */
static float s_clip2_cur;        /* AMP_RAM+0x008: stage 2 clipper current input */
static float s_clip2_prev;       /* AMP_RAM+0x00C: stage 2 clipper previous input */

static float s_gain_target;      /* AMP_RAM+0x010: target Gain (pow2[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x014: cached Gain (lazy update, non-slewed) */
static float s_pres_target;      /* AMP_RAM+0x018: target Presence (pow2[knob[1]]) */
static float s_pres_cur;         /* AMP_RAM+0x01C: cached Presence (lazy update, non-slewed) */
static float s_master_target;    /* AMP_RAM+0x020: target Master (knob[2] / 255) */
static float s_master_cur;       /* AMP_RAM+0x024: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x028: target Bass (pow2_5[knob[3]]) */
static float s_bass_cur;         /* AMP_RAM+0x02C: cached Bass (lazy update, non-slewed) */
static float s_mid_target;       /* AMP_RAM+0x030: target Middle (knob[4] / 255) */
static float s_mid_cur;          /* AMP_RAM+0x034: per-sample slewed Middle */
static float s_treble_target;    /* AMP_RAM+0x038: target Treble (knob[5] / 255) */
static float s_treble_cur;       /* AMP_RAM+0x03C: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x040..0x044: input pre-EQ biquad a1, a2 */
static float s_drive_b[2];       /* AMP_RAM+0x048..0x04C: Gain-dependent 1st-order filter b0, b1 */
static float s_drive_a[2];       /* AMP_RAM+0x050..0x054: Gain-dependent 1st-order filter a0, a1 */
static float s_drive_x[2];       /* AMP_RAM+0x058..0x05C: drive filter x[0..1] */
static float s_drive_y[2];       /* AMP_RAM+0x060..0x064: drive filter y[0..1] */
static float s_pres_a[2];        /* AMP_RAM+0x068..0x06C: Presence biquad a1, a2 */
static float s_post1_a[2];       /* AMP_RAM+0x070..0x074: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];       /* AMP_RAM+0x078..0x07C: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];       /* AMP_RAM+0x080..0x084: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];       /* AMP_RAM+0x088..0x08C: post-EQ biquad 4 a1, a2 */
static float s_post5_a[2];       /* AMP_RAM+0x090..0x094: post-EQ biquad 5 a1, a2 */
static float s_post6_a[2];       /* AMP_RAM+0x098..0x09C: post-EQ biquad 6 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x0A0..0x0A8: input pre-EQ biquad b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x0AC..0x0B4: input pre-EQ x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x0B8..0x0C0: input pre-EQ y[0..2] */

static float s_pre2_b[3];        /* AMP_RAM+0x0C4..0x0CC: 1.5 kHz Butterworth LPF b0..b2 */
static float s_pre2_a[3];        /* AMP_RAM+0x0D0..0x0D8: 1.5 kHz Butterworth LPF a0..a2 */
static float s_pre2_x[3];        /* AMP_RAM+0x0DC..0x0E4: 1.5 kHz Butterworth LPF x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x0E8..0x0F0: 1.5 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];        /* AMP_RAM+0x0F4..0x100: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x104..0x110: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x114..0x120: Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x124..0x130: Tone Stack y[0..3] */

static float s_pres_b[3];        /* AMP_RAM+0x134..0x13C: Presence biquad b0..b2 */
static float s_pres_x[3];        /* AMP_RAM+0x140..0x148: Presence biquad x[0..2] */
static float s_pres_y[3];        /* AMP_RAM+0x14C..0x154: Presence biquad y[0..2] */

static float s_post1_b[3];       /* AMP_RAM+0x158..0x160: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];       /* AMP_RAM+0x164..0x16C: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];       /* AMP_RAM+0x170..0x178: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];       /* AMP_RAM+0x17C..0x184: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];       /* AMP_RAM+0x188..0x190: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];       /* AMP_RAM+0x194..0x19C: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];       /* AMP_RAM+0x1A0..0x1A8: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];       /* AMP_RAM+0x1AC..0x1B4: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];       /* AMP_RAM+0x1B8..0x1C0: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];       /* AMP_RAM+0x1C4..0x1CC: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];       /* AMP_RAM+0x1D0..0x1D8: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];       /* AMP_RAM+0x1DC..0x1E4: post-EQ biquad 4 y[0..2] */
static float s_post5_b[3];       /* AMP_RAM+0x1E8..0x1F0: post-EQ biquad 5 b0..b2 */
static float s_post5_x[3];       /* AMP_RAM+0x1F4..0x1FC: post-EQ biquad 5 x[0..2] */
static float s_post5_y[3];       /* AMP_RAM+0x200..0x208: post-EQ biquad 5 y[0..2] */
static float s_post6_b[3];       /* AMP_RAM+0x20C..0x214: post-EQ biquad 6 b0..b2 */
static float s_post6_x[3];       /* AMP_RAM+0x218..0x220: post-EQ biquad 6 x[0..2] */
static float s_post6_y[3];       /* AMP_RAM+0x224..0x22C: post-EQ biquad 6 y[0..2] */

static float s_aa1_y[40];        /* AMP_RAM+0x230..0x2CC: stage 1 40-tap 4x decimation FIR state */
static float s_aa2_y[40];        /* AMP_RAM+0x2D0..0x36C: stage 2 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float dizzle_vhb_plus_slew(float cur, float target)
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

static void dizzle_vhb_plus_update_drive_coeffs(float g)
{
    s_drive_b[0] = g * 0.4874397f;
    s_drive_b[1] = g * -0.4874397f;
    s_drive_a[0] = g + 0.4510531f;
    s_drive_a[1] = g * -0.9497588f - 0.4068408f;
}

/* sub_00031D9C: 3rd-order interactive Bass/Middle/Treble Tone Stack */
static void dizzle_vhb_plus_update_tonestack_coeffs(float b, float m, float t)
{
    float m2 = m * m;
    float t2 = t * t;

    s_tone_b[0] =  0.000421221f + 0.01914641f * b + 0.01609889f * m + 0.02303753f * t
                   + 0.7173373f * b * m + b * t - 0.022f * m * t - 0.01578142f * m2;
    s_tone_b[1] = -0.0003663512f - 0.01665233f * b - 0.04526589f * m - 0.06702391f * t
                   - 2.045542f * b * m - 3.0f * b * t + 0.066f * m * t + 0.04500193f * m2;
    s_tone_b[2] = -0.000421221f - 0.01914641f * b + 0.04234214f * m + 0.06496247f * t
                   + 1.939073f * b * m + 3.0f * b * t - 0.066f * m * t - 0.0426596f * m2;
    s_tone_b[3] =  0.0003663512f + 0.01665233f * b - 0.01317513f * m - 0.02097609f * t
                   - 0.6108678f * b * m - b * t + 0.022f * m * t + 0.01343909f * m2;

    s_tone_a[0] =  0.05121073f + 2.22476f * b - 0.01471204f * m + 0.01187595f * t
                   - 0.03270226f * m2 - 0.0109196f * t2
                   + 1.486466f * b * m + 0.5157093f * b * t - 0.005796706f * m * t
                   - 0.4742705f * b * t2 + 0.004352737f * m * t2
                   - 0.005300258f * m2 * t + 0.005809056f * m2 * t2
                   + 0.2409208f * b * m * t - 0.264048f * b * m * t2;
    s_tone_a[1] = -0.1386797f - 6.219334f * b + 0.04232096f * m - 0.03235093f * t
                   + 0.09320035f * m2 + 0.03150897f * t2
                   - 4.23638f * b * m - 1.45077f * b * t + 0.01685896f * m * t
                   + 1.410441f * b * t2 - 0.01333037f * m * t2
                   + 0.0148588f * m2 * t - 0.01742717f * m2 * t2
                   - 0.6753998f * b * m * t + 0.792144f * b * m * t2;
    s_tone_a[2] =  0.1247944f + 5.775246f * b - 0.04028676f * m + 0.02931672f * t
                   - 0.08829894f * m2 - 0.03027189f * t2
                   + 4.013588f * b * m + 1.356631f * b * t - 0.01627771f * m * t
                   - 1.39807f * b * t2 + 0.01360253f * m * t2
                   - 0.01381682f * m2 * t + 0.01742717f * m2 * t2
                   + 0.6280372f * b * m * t - 0.792144f * b * m * t2;
    s_tone_a[3] = -0.03731519f - 1.780661f * b + 0.01267784f * m - 0.008839382f * t
                   + 0.02780085f * m2 + 0.009682518f * t2
                   - 1.263675f * b * m - 0.4215704f * b * t + 0.005215454f * m * t
                   + 0.4618997f * b * t2 - 0.004624895f * m * t2
                   + 0.00425828f * m2 * t - 0.005809056f * m2 * t2
                   - 0.1935582f * b * m * t + 0.264048f * b * m * t2;
}

/* sub_00032284: 2nd-order bilinear Presence shelving network */
static void dizzle_vhb_plus_update_presence_coeffs(void)
{
    if (s_pres_cur == 0.0f) {
        s_pres_cur = 0.01f;
    }
    float p    = s_pres_cur;
    float a_hi = powf(10.0f, (4.0f * p) / 20.0f);
    float a_lo = powf(10.0f, (-2.0f * p) / 20.0f);
    float sw   = sinf(0.01424759f);

    float k1 = 2.0f / (a_hi + 1.0f);
    float k2 = 2.0f / (1.0f / a_lo + 1.0f);
    float k3 = 2.0f / (a_lo + 1.0f);
    float k4 = 2.0f / (1.0f / a_hi + 1.0f);

    float u0 = sw + k1;
    float u1 = sw - k1;
    float u2 = sw + k4;
    float u3 = sw - k4;

    float v0 = 1.0f + sw * k3;
    float v1 = sw * k3 - 1.0f;
    float v2 = 1.0f + sw * k2;
    float v3 = sw * k2 - 1.0f;

    float denom = u0 * v0;
    s_pres_b[0] = (u2 * v3) / denom;
    s_pres_b[1] = (u2 * v2 + u3 * v3) / denom;
    s_pres_b[2] = (u3 * v2) / denom;
    s_pres_a[0] = (u0 * v1 + u1 * v0) / denom;
    s_pres_a[1] = (u1 * v1) / denom;
}

static float dizzle_vhb_plus_biquad(float x_in,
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

static float dizzle_vhb_plus_biquad_norm(float x_in,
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

static float dizzle_vhb_plus_iir1_norm(float x_in,
                                       const float b[2],
                                       const float a[2],
                                       float x[2],
                                       float y[2])
{
    x[0] = x_in;
    y[0] = (b[0] * x[0] + b[1] * x[1] - a[1] * y[1]) / a[0];
    x[1] = x[0];
    y[1] = y[0];
    return y[0];
}

static float dizzle_vhb_plus_iir3(float x_in,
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

static float dizzle_vhb_plus_waveshaper(float u,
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

static float dizzle_vhb_plus_oversampled_clip(float in_cur,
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
    for (int k = 0; k < 4; k++) {
        sh[k] = dizzle_vhb_plus_waveshaper(prev + step * (float)k,
                                           pos_limit, neg_limit, pos_k, neg_k);
    }
    *in_prev = in_cur;

    memmove(&aa_y[4], &aa_y[0], 36U * sizeof(float));
    aa_y[3] = sh[0];
    aa_y[2] = sh[1];
    aa_y[1] = sh[2];
    aa_y[0] = sh[3];

    float acc = 0.0f;
    for (int k = 39; k >= 0; k--) {
        acc += coeffAntiAliasing4x15k[k] * aa_y[k];
    }
    return acc;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Dizzle_VH_Plus_B_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow2[knob[0]];
    s_pres_cur   = pow2[knob[1]];
    s_master_cur = (float)knob[2] * kDizzleVhbPlusInv255;
    s_bass_cur   = pow2_5[knob[3]];
    s_mid_cur    = (float)knob[4] * kDizzleVhbPlusInv255;
    s_treble_cur = (float)knob[5] * kDizzleVhbPlusInv255;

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
    memset(s_post6_x, 0, sizeof(s_post6_x));
    memset(s_post6_y, 0, sizeof(s_post6_y));
    memset(s_aa1_y,   0, sizeof(s_aa1_y));
    memset(s_aa2_y,   0, sizeof(s_aa2_y));

    /* Input pre-voicing biquad (s_pre1) */
    s_pre1_b[0] =  1574.018f;
    s_pre1_b[1] = -3129.692f;
    s_pre1_b[2] =  1555.675f;
    s_pre1_a[0] = -1.987109f;
    s_pre1_a[1] =  0.9871238f;

    /* Gain-dependent 1st-order bright/HPF shelving filter */
    dizzle_vhb_plus_update_drive_coeffs(s_gain_cur);

    /* 1.5 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.2137138 rad, 2Q = 1.414) */
    float w0    = 0.2137138f;
    float alpha = sinf(w0) / 1.414f;
    float cw    = cosf(w0);
    s_pre2_b[0] = (1.0f - cw) * 0.5f;
    s_pre2_b[1] =  1.0f - cw;
    s_pre2_b[2] = s_pre2_b[0];
    s_pre2_a[0] =  1.0f + alpha;
    s_pre2_a[1] = -2.0f * cw;
    s_pre2_a[2] =  1.0f - alpha;

    /* Tone Stack (sub_00031D9C) & Presence (sub_00032284) */
    dizzle_vhb_plus_update_tonestack_coeffs(s_bass_cur, s_mid_cur, s_treble_cur);
    dizzle_vhb_plus_update_presence_coeffs();

    /* Six fixed post-presence voicing biquads (s_post1..s_post6) */
    s_post1_b[0] =  0.5434084f;
    s_post1_b[1] = -1.080091f;
    s_post1_b[2] =  0.5367302f;
    s_post1_a[0] = -1.993337f;
    s_post1_a[1] =  0.993398f;

    s_post2_b[0] =  0.5927727f;
    s_post2_b[1] = -1.080091f;
    s_post2_b[2] =  0.4903974f;
    s_post2_a[0] = -1.788714f;
    s_post2_a[1] =  0.8018632f;

    s_post3_b[0] =  1.000191f;
    s_post3_b[1] = -1.080091f;
    s_post3_b[2] =  0.1229931f;
    s_post3_a[0] =  0.1433728f;
    s_post3_a[1] =  0.000844f;

    s_post4_b[0] =  1.080091f;
    s_post4_b[1] =  0.2158564f;
    s_post4_b[2] =  0.3190209f;
    s_post4_a[0] =  0.4121033f;
    s_post4_a[1] =  0.4069977f;

    s_post5_b[0] =  1.080091f;
    s_post5_b[1] =  0.6668086f;
    s_post5_b[2] =  0.9086694f;
    s_post5_a[0] =  0.6248704f;
    s_post5_a[1] =  0.8543517f;

    s_post6_b[0] =  1.080091f;
    s_post6_b[1] = -0.4450937f;
    s_post6_b[2] =  0.0076589f;
    s_post6_a[0] = -1.294516f;
    s_post6_a[1] =  0.3046604f;
}

void Dizzle_VH_Plus_B_process(float *data,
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
    s_master_target = (float)knob[2] * kDizzleVhbPlusInv255;
    s_bass_target   = pow2_5[knob[3]];
    s_mid_target    = (float)knob[4] * kDizzleVhbPlusInv255;
    s_treble_target = (float)knob[5] * kDizzleVhbPlusInv255;

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Per-sample slewing (+-0.0001f) for Master, Middle, Treble */
        s_master_cur = dizzle_vhb_plus_slew(s_master_cur, s_master_target);
        s_mid_cur    = dizzle_vhb_plus_slew(s_mid_cur, s_mid_target);
        s_treble_cur = dizzle_vhb_plus_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        /* Lazy update of 1st-order Gain filter when Gain changes */
        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            dizzle_vhb_plus_update_drive_coeffs(s_gain_cur);
        }

        /* Recompute Tone Stack when Bass changed or while Mid/Treble are slewing */
        if (s_treble_cur != s_treble_target ||
            s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target) {
            s_bass_cur = s_bass_target;
            dizzle_vhb_plus_update_tonestack_coeffs(s_bass_cur, s_mid_cur, s_treble_cur);
        }

        /* Lazy update of Presence filter when Presence changes */
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            dizzle_vhb_plus_update_presence_coeffs();
        }

        /* Input pre-voicing biquad -> 1st-order Gain filter -> 1.5 kHz LPF */
        float x = dizzle_vhb_plus_biquad(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        x = dizzle_vhb_plus_iir1_norm(x, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
        x = dizzle_vhb_plus_biquad_norm(x, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);

        /* Stage 1: 0.6x drive -> 4x oversampled asymmetric preamp clipper (+-1.0f, k = -6 / -7) */
        s_clip1_cur = x * 0.6f;
        float y1 = dizzle_vhb_plus_oversampled_clip(s_clip1_cur, &s_clip1_prev, s_aa1_y,
                                                    1.0f, -1.0f, -6.0f, -7.0f);

        /* 3rd-order interactive Bass/Middle/Treble Tone Stack */
        float y_tone = dizzle_vhb_plus_iir3(y1, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Stage 2: Master drive -> 4x oversampled asymmetric power clipper (+-0.8f, k = -1 / -0.8) */
        s_clip2_cur = y_tone * s_master_cur;
        float y2 = dizzle_vhb_plus_oversampled_clip(s_clip2_cur, &s_clip2_prev, s_aa2_y,
                                                    0.8f, -0.8f, -1.0f, -0.8f);

        /* Presence shelving network + six fixed post-EQ voicing biquads */
        float y = dizzle_vhb_plus_biquad(y2, s_pres_b,  s_pres_a,  s_pres_x,  s_pres_y);
        y = dizzle_vhb_plus_biquad(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = dizzle_vhb_plus_biquad(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = dizzle_vhb_plus_biquad(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = dizzle_vhb_plus_biquad(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = dizzle_vhb_plus_biquad(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);
        y = dizzle_vhb_plus_biquad(y, s_post6_b, s_post6_a, s_post6_x, s_post6_y);

        /* Output makeup gain (15.0x) -> dual-mono */
        float out = y * 15.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
