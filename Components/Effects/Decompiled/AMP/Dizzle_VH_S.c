/*
 * Decompiled Ampero Mini DSP Effect: Dizzle VH S (internal: DizzleVHS)
 * Primary slot: AMP[31] (11760 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Dizzle_VH_S_init @ 0x00030F2D, Dizzle_VH_S_process @ 0x000313B9
 *
 * Architecture:
 *   Diezel VH4 (Silver-panel) high-gain guitar amplifier (mono input, dual-mono output):
 *     - Input pre-voicing biquad (s_pre1)
 *     - Gain-dependent 1st-order bright/HPF shelving stage (pow2[knob[0]], slewed +-0.0001)
 *     - 2.5 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.3561896 rad, 2Q = 1.414)
 *     - Single-stage 4x linearly-interpolated oversampled symmetric exponential clipper
 *       (thresholds +1.0 / -1.0, knee factor -4.0, (1 - 4|u|/1024)^1024 via 10 squarings)
 *       with 40-tap FIR decimation (coeffAntiAliasing4x15k)
 *     - 3rd-order interactive Bass (pow2_5) / Middle (knob[4]/255) / Treble (knob[5]/255) Tone Stack
 *     - Slewed Master volume (knob[2]/255) before Presence
 *     - 2nd-order bilinear Presence tilt/shelving network (pow2[knob[1]], sin(0.01424759))
 *     - Seven fixed post-presence voicing biquads (s_post1..s_post7) and 7.0x output makeup gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2B20: 1.0f / 255.0f */
static const float kDizzleVhsInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 756 bytes)
 * ============================================================================ */

static float s_clip_cur;        /* AMP_RAM+0x000: 4x clipper current input */
static float s_clip_prev;       /* AMP_RAM+0x004: 4x clipper previous input */

static float s_gain_target;     /* AMP_RAM+0x008: target Gain (pow2[knob[0]]) */
static float s_gain_cur;        /* AMP_RAM+0x00C: slewed Gain */
static float s_pres_target;     /* AMP_RAM+0x010: target Presence (pow2[knob[1]]) */
static float s_pres_cur;        /* AMP_RAM+0x014: cached Presence (lazy update, non-slewed) */
static float s_master_target;   /* AMP_RAM+0x018: target Master (knob[2] / 255) */
static float s_master_cur;      /* AMP_RAM+0x01C: slewed Master */
static float s_bass_target;     /* AMP_RAM+0x020: target Bass (pow2_5[knob[3]]) */
static float s_bass_cur;        /* AMP_RAM+0x024: slewed Bass */
static float s_mid_target;      /* AMP_RAM+0x028: target Middle (knob[4] / 255) */
static float s_mid_cur;         /* AMP_RAM+0x02C: slewed Middle */
static float s_treb_target;     /* AMP_RAM+0x030: target Treble (knob[5] / 255) */
static float s_treb_cur;        /* AMP_RAM+0x034: slewed Treble */

static float s_pre1_a[2];       /* AMP_RAM+0x038..0x03C: input pre-EQ biquad a1, a2 */
static float s_drive_b[2];      /* AMP_RAM+0x040..0x044: Gain 1st-order filter b0, b1 */
static float s_drive_a[2];      /* AMP_RAM+0x048..0x04C: Gain 1st-order filter a0, a1 */
static float s_drive_x[2];      /* AMP_RAM+0x050..0x054: drive filter x[0..1] */
static float s_drive_y[2];      /* AMP_RAM+0x058..0x05C: drive filter y[0..1] */

static float s_pres_a[2];       /* AMP_RAM+0x060..0x064: Presence biquad a1, a2 */
static float s_post1_a[2];      /* AMP_RAM+0x068..0x06C: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];      /* AMP_RAM+0x070..0x074: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];      /* AMP_RAM+0x078..0x07C: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];      /* AMP_RAM+0x080..0x084: post-EQ biquad 4 a1, a2 */
static float s_post5_a[2];      /* AMP_RAM+0x088..0x08C: post-EQ biquad 5 a1, a2 */
static float s_post6_a[2];      /* AMP_RAM+0x090..0x094: post-EQ biquad 6 a1, a2 */
static float s_post7_a[2];      /* AMP_RAM+0x098..0x09C: post-EQ biquad 7 a1, a2 */

static float s_pre1_b[3];       /* AMP_RAM+0x0A0..0x0A8: input pre-EQ biquad b0..b2 */
static float s_pre1_x[3];       /* AMP_RAM+0x0AC..0x0B4: input pre-EQ x[0..2] */
static float s_pre1_y[3];       /* AMP_RAM+0x0B8..0x0C0: input pre-EQ y[0..2] */

static float s_pre2_b[3];       /* AMP_RAM+0x0C4..0x0CC: 2.5 kHz Butterworth LPF b0..b2 */
static float s_pre2_a[3];       /* AMP_RAM+0x0D0..0x0D8: 2.5 kHz Butterworth LPF a0..a2 */
static float s_pre2_x[3];       /* AMP_RAM+0x0DC..0x0E4: 2.5 kHz Butterworth LPF x[0..2] */
static float s_pre2_y[3];       /* AMP_RAM+0x0E8..0x0F0: 2.5 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];       /* AMP_RAM+0x0F4..0x100: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];       /* AMP_RAM+0x104..0x110: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];       /* AMP_RAM+0x114..0x120: 3rd-order Tone Stack x[0..3] */
static float s_tone_y[4];       /* AMP_RAM+0x124..0x130: 3rd-order Tone Stack y[0..3] */

static float s_pres_b[3];       /* AMP_RAM+0x134..0x13C: Presence biquad b0..b2 */
static float s_pres_x[3];       /* AMP_RAM+0x140..0x148: Presence biquad x[0..2] */
static float s_pres_y[3];       /* AMP_RAM+0x14C..0x154: Presence biquad y[0..2] */

static float s_post1_b[3];      /* AMP_RAM+0x158..0x160: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];      /* AMP_RAM+0x164..0x16C: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];      /* AMP_RAM+0x170..0x178: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];      /* AMP_RAM+0x17C..0x184: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];      /* AMP_RAM+0x188..0x190: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];      /* AMP_RAM+0x194..0x19C: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];      /* AMP_RAM+0x1A0..0x1A8: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];      /* AMP_RAM+0x1AC..0x1B4: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];      /* AMP_RAM+0x1B8..0x1C0: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];      /* AMP_RAM+0x1C4..0x1CC: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];      /* AMP_RAM+0x1D0..0x1D8: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];      /* AMP_RAM+0x1DC..0x1E4: post-EQ biquad 4 y[0..2] */
static float s_post5_b[3];      /* AMP_RAM+0x1E8..0x1F0: post-EQ biquad 5 b0..b2 */
static float s_post5_x[3];      /* AMP_RAM+0x1F4..0x1FC: post-EQ biquad 5 x[0..2] */
static float s_post5_y[3];      /* AMP_RAM+0x200..0x208: post-EQ biquad 5 y[0..2] */
static float s_post6_b[3];      /* AMP_RAM+0x20C..0x214: post-EQ biquad 6 b0..b2 */
static float s_post6_x[3];      /* AMP_RAM+0x218..0x220: post-EQ biquad 6 x[0..2] */
static float s_post6_y[3];      /* AMP_RAM+0x224..0x22C: post-EQ biquad 6 y[0..2] */
static float s_post7_b[3];      /* AMP_RAM+0x230..0x238: post-EQ biquad 7 b0..b2 */
static float s_post7_x[3];      /* AMP_RAM+0x23C..0x244: post-EQ biquad 7 x[0..2] */
static float s_post7_y[3];      /* AMP_RAM+0x248..0x250: post-EQ biquad 7 y[0..2] */

static float s_aa_y[40];        /* AMP_RAM+0x254..0x2F0: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float dizzle_vhs_slew(float cur, float target)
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

static float dizzle_vhs_biquad_norm(float x,
                                    const float b[3],
                                    const float a[2],
                                    float xd[3],
                                    float yd[3])
{
    xd[0] = x;
    float y = b[0] * x
            + b[1] * xd[1]
            + b[2] * xd[2]
            - a[0] * yd[1]
            - a[1] * yd[2];
    yd[0] = y;
    xd[2] = xd[1];
    xd[1] = x;
    yd[2] = yd[1];
    yd[1] = y;
    return y;
}

static float dizzle_vhs_exp_approx(float x)
{
    float e = 1.0f + x * 0.0009765625f; /* 1 + x / 1024 */
    e *= e; /* ^2 */
    e *= e; /* ^4 */
    e *= e; /* ^8 */
    e *= e; /* ^16 */
    e *= e; /* ^32 */
    e *= e; /* ^64 */
    e *= e; /* ^128 */
    e *= e; /* ^256 */
    e *= e; /* ^512 */
    e *= e; /* ^1024 */
    return e;
}

static void dizzle_vhs_update_drive(float g)
{
    s_drive_b[0] = g * 0.9222159f;
    s_drive_b[1] = g * -0.9222159f;
    s_drive_a[0] = g + 0.8655279f;
    s_drive_a[1] = g * -0.9936631f - 0.7806889f;
}

/* Recompute 3rd-order interactive Bass/Middle/Treble Tone Stack (sub_00031CC4) */
static void dizzle_vhs_update_tonestack(void)
{
    float b = s_bass_cur;
    float m = s_mid_cur;
    float t = s_treb_cur;
    float mm = m * m;
    float tt = t * t;

    s_tone_b[0] = b * 0.01914641f
                + m * 0.01609889f
                + t * 0.02303753f
                + (b * 0.7173373f) * m
                + b * t
                - (m * 0.022f) * t
                - mm * 0.01578142f
                + 0.000421221f;

    s_tone_b[1] = (m * 0.066f) * t
                - m * 0.04526589f
                - t * 0.06702391f
                - (b * 2.045542f) * m
                - (b * 3.0f) * t
                - b * 0.01665233f
                + mm * 0.04500193f
                - 0.0003663512f;

    s_tone_b[2] = m * 0.04234214f
                - b * 0.01914641f
                + t * 0.06496247f
                + (b * 1.939073f) * m
                + (b * 3.0f) * t
                - (m * 0.066f) * t
                - mm * 0.0426596f
                - 0.000421221f;

    s_tone_b[3] = b * 0.01665233f
                - m * 0.01317513f
                - t * 0.02097609f
                - (b * 0.6108678f) * m
                - b * t
                + (m * 0.022f) * t
                + mm * 0.01343909f
                + 0.0003663512f;

    s_tone_a[0] = b * 2.22476f
                - m * 0.01471204f
                + t * 0.01187595f
                + (b * 1.486466f) * m
                + (b * 0.5157093f) * t
                - (m * 0.005796706f) * t
                - (b * 0.4742705f) * tt
                + (m * 0.004352737f) * tt
                - (mm * 0.005300258f) * t
                - mm * 0.03270226f
                - tt * 0.0109196f
                + (mm * 0.005809056f) * tt
                + ((b * 0.2409208f) * m) * t
                - ((b * 0.264048f) * m) * tt
                + 0.05121073f;

    s_tone_a[1] = m * 0.04232096f
                - b * 6.219334f
                - t * 0.03235093f
                - (b * 4.23638f) * m
                - (b * 1.45077f) * t
                + (m * 0.01685896f) * t
                + (b * 1.410441f) * tt
                - (m * 0.01333037f) * tt
                + (mm * 0.0148588f) * t
                + mm * 0.09320035f
                + tt * 0.03150897f
                - (mm * 0.01742717f) * tt
                - ((b * 0.6753998f) * m) * t
                + ((b * 0.792144f) * m) * tt
                - 0.1386797f;

    s_tone_a[2] = b * 5.775246f
                - m * 0.04028676f
                + t * 0.02931672f
                + (b * 4.013588f) * m
                + (b * 1.356631f) * t
                - (m * 0.01627771f) * t
                - (b * 1.39807f) * tt
                + (m * 0.01360253f) * tt
                - (mm * 0.01381682f) * t
                - mm * 0.08829894f
                - tt * 0.03027189f
                + (mm * 0.01742717f) * tt
                + ((b * 0.6280372f) * m) * t
                - ((b * 0.792144f) * m) * tt
                + 0.1247944f;

    s_tone_a[3] = m * 0.01267784f
                - b * 1.780661f
                - t * 0.008839382f
                - (b * 1.263675f) * m
                - (b * 0.4215704f) * t
                + (m * 0.005215454f) * t
                + (b * 0.4618997f) * tt
                - (m * 0.004624895f) * tt
                + (mm * 0.00425828f) * t
                + mm * 0.02780085f
                + tt * 0.009682518f
                - (mm * 0.005809056f) * tt
                - ((b * 0.1935582f) * m) * t
                + ((b * 0.264048f) * m) * tt
                - 0.03731519f;
}

/* Recompute 2nd-order bilinear Presence tilt/shelving network (sub_000321AC) */
static void dizzle_vhs_update_presence(void)
{
    if (s_pres_cur == 0.0f) {
        s_pres_cur = 0.01f;
    }

    float g_hi = powf(10.0f, (4.0f * s_pres_cur) / 20.0f);
    float g_lo = powf(10.0f, (-2.0f * s_pres_cur) / 20.0f);
    float w = sinf(0.01424759f); /* sin(pi * 200 / 44100) */

    float k1 = 2.0f / (g_hi + 1.0f);
    float k2 = 2.0f / (g_lo + 1.0f);
    float k3 = 2.0f / (1.0f / g_lo + 1.0f);
    float k4 = 2.0f / (1.0f / g_hi + 1.0f);

    float d1_p = w + k1;
    float d1_m = w - k1;
    float d2_p = 1.0f + w * k2;
    float d2_m = w * k2 - 1.0f;

    float n1_p = w + k4;
    float n1_m = w - k4;
    float n2_p = 1.0f + w * k3;
    float n2_m = w * k3 - 1.0f;

    float a0 = d1_p * d2_p;
    s_pres_b[0] = (n1_p * n2_m) / a0;
    s_pres_b[1] = (n1_p * n2_p + n1_m * n2_m) / a0;
    s_pres_b[2] = (n1_m * n2_p) / a0;
    s_pres_a[0] = (d1_p * d2_m + d1_m * d2_p) / a0;
    s_pres_a[1] = (d1_m * d2_m) / a0;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Dizzle_VH_S_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = pow2[knob[0]];
    s_pres_cur = pow2[knob[1]];
    s_master_cur = (float)knob[2] * kDizzleVhsInv255;
    s_bass_cur = pow2_5[knob[3]];
    s_mid_cur = (float)knob[4] * kDizzleVhsInv255;
    s_treb_cur = (float)knob[5] * kDizzleVhsInv255;

    s_clip_cur = 0.0f;
    s_clip_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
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
    memset(s_aa_y, 0, sizeof(s_aa_y));

    /* Fixed Pre-EQ 1 biquad (a0 = 1) */
    s_pre1_b[0] = 1574.018f;
    s_pre1_b[1] = -3129.692f;
    s_pre1_b[2] = 1555.675f;
    s_pre1_a[0] = -1.987109f;
    s_pre1_a[1] = 0.9871238f;

    /* Gain-dependent 1st-order bright/HPF stage */
    dizzle_vhs_update_drive(s_gain_cur);

    /* Fixed 2.5 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.3561896 rad, 2Q = 1.414) */
    const float w0 = 0.3561896f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);
    s_pre2_b[0] = (1.0f - cos_w0) * 0.5f;
    s_pre2_b[1] = 1.0f - cos_w0;
    s_pre2_b[2] = s_pre2_b[0];
    s_pre2_a[0] = 1.0f + alpha;
    s_pre2_a[1] = -2.0f * cos_w0;
    s_pre2_a[2] = 1.0f - alpha;

    dizzle_vhs_update_tonestack();
    dizzle_vhs_update_presence();

    /* Seven fixed post-presence voicing biquads (a0 = 1) */
    s_post1_b[0] = 0.8565026f;
    s_post1_b[1] = -1.709994f;
    s_post1_b[2] = 0.8534992f;
    s_post1_a[0] = -1.988392f;
    s_post1_a[1] = 0.9892203f;

    s_post2_b[0] = 0.1020367f;
    s_post2_b[1] = -0.2032059f;
    s_post2_b[2] = 0.1012533f;
    s_post2_a[0] = -1.997166f;
    s_post2_a[1] = 0.9971851f;

    s_post3_b[0] = 0.8768634f;
    s_post3_b[1] = -1.739881f;
    s_post3_b[2] = 0.8631563f;
    s_post3_a[0] = -1.994372f;
    s_post3_a[1] = 0.9944459f;

    s_post4_b[0] = 0.8885963f;
    s_post4_b[1] = -1.739881f;
    s_post4_b[2] = 0.8514568f;
    s_post4_a[0] = -1.969736f;
    s_post4_a[1] = 0.9698161f;

    s_post5_b[0] = 1.418684f;
    s_post5_b[1] = -1.739881f;
    s_post5_b[2] = 0.3310546f;
    s_post5_a[0] = 0.0891363f;
    s_post5_a[1] = 0.0006888f;

    s_post6_b[0] = 1.739881f;
    s_post6_b[1] = 0.0364477f;
    s_post6_b[2] = 0.0027757f;
    s_post6_a[0] = 0.1442673f;
    s_post6_a[1] = 0.0172454f;

    s_post7_b[0] = 1.739881f;
    s_post7_b[1] = 0.3280707f;
    s_post7_b[2] = 0.025568f;
    s_post7_a[0] = -1.224967f;
    s_post7_a[1] = 0.2421326f;
}

void Dizzle_VH_S_process(float *data,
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

    s_gain_target = pow2[knob[0]];
    s_pres_target = pow2[knob[1]];
    s_master_target = (float)knob[2] * kDizzleVhsInv255;
    s_bass_target = pow2_5[knob[3]];
    s_mid_target = (float)knob[4] * kDizzleVhsInv255;
    s_treb_target = (float)knob[5] * kDizzleVhsInv255;

    if (frameSize == 0) {
        return;
    }

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur = dizzle_vhs_slew(s_gain_cur, s_gain_target);
        s_master_cur = dizzle_vhs_slew(s_master_cur, s_master_target);
        s_bass_cur = dizzle_vhs_slew(s_bass_cur, s_bass_target);
        s_mid_cur = dizzle_vhs_slew(s_mid_cur, s_mid_target);
        s_treb_cur = dizzle_vhs_slew(s_treb_cur, s_treb_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != s_gain_target) {
            dizzle_vhs_update_drive(s_gain_cur);
        }

        if (s_treb_cur != s_treb_target ||
            s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target) {
            dizzle_vhs_update_tonestack();
        }

        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            dizzle_vhs_update_presence();
        }

        /* Stage 1: Input pre-voicing biquad */
        float x = dizzle_vhs_biquad_norm(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);

        /* Stage 2: Gain-dependent 1st-order bright/HPF shelving filter */
        s_drive_x[0] = x;
        float drive_y = (s_drive_b[0] * x
                       + s_drive_b[1] * s_drive_x[1]
                       - s_drive_a[1] * s_drive_y[1]) / s_drive_a[0];
        s_drive_y[0] = drive_y;
        s_drive_x[1] = x;
        s_drive_y[1] = drive_y;

        /* Stage 3: 2.5 kHz RBJ Butterworth LPF */
        s_pre2_x[0] = drive_y;
        float pre2_y = (s_pre2_b[0] * drive_y
                      + s_pre2_b[1] * s_pre2_x[1]
                      + s_pre2_b[2] * s_pre2_x[2]
                      - s_pre2_a[1] * s_pre2_y[1]
                      - s_pre2_a[2] * s_pre2_y[2]) / s_pre2_a[0];
        s_pre2_y[0] = pre2_y;
        s_pre2_x[2] = s_pre2_x[1];
        s_pre2_x[1] = drive_y;
        s_pre2_y[2] = s_pre2_y[1];
        s_pre2_y[1] = pre2_y;

        /* Stage 4: 4x linearly-interpolated oversampled symmetric exponential clipper */
        s_clip_cur = pre2_y;
        float step = (pre2_y - s_clip_prev) / 3.0f;
        float up[4];
        up[0] = s_clip_prev;
        up[1] = s_clip_prev + step;
        up[2] = s_clip_prev + step * 2.0f;
        up[3] = s_clip_prev + step * 3.0f;

        float ws[4];
        for (int k = 0; k < 4; k++) {
            float u = up[k];
            float au = (0.0f > u) ? -u : u;
            if (u >= 1.0f) {
                ws[k] = 1.0f;
            } else if (u <= -1.0f) {
                ws[k] = -1.0f;
            } else {
                float e = dizzle_vhs_exp_approx(au * -4.0f);
                ws[k] = (u > 0.0f) ? (1.0f - e) : (e - 1.0f);
            }
        }

        /* 40-tap FIR decimation (coeffAntiAliasing4x15k) */
        memmove(&s_aa_y[4], &s_aa_y[0], 36 * sizeof(float));
        s_aa_y[3] = ws[0];
        s_aa_y[2] = ws[1];
        s_aa_y[1] = ws[2];
        s_aa_y[0] = ws[3];

        float dec = 0.0f;
        for (int k = 39; k >= 0; k--) {
            dec += coeffAntiAliasing4x15k[k] * s_aa_y[k];
        }
        s_clip_prev = pre2_y;

        /* Stage 5: 3rd-order interactive Tone Stack */
        s_tone_x[0] = dec;
        float tone_y = (s_tone_b[0] * dec
                      + s_tone_b[1] * s_tone_x[1]
                      + s_tone_b[2] * s_tone_x[2]
                      + s_tone_b[3] * s_tone_x[3]
                      - s_tone_a[1] * s_tone_y[1]
                      - s_tone_a[2] * s_tone_y[2]
                      - s_tone_a[3] * s_tone_y[3]) / s_tone_a[0];
        s_tone_y[0] = tone_y;
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = dec;
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = tone_y;

        /* Stage 6: Master volume, Presence tilt shelf, and 7 post-voicing biquads */
        float y = tone_y * s_master_cur;
        y = dizzle_vhs_biquad_norm(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
        y = dizzle_vhs_biquad_norm(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = dizzle_vhs_biquad_norm(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = dizzle_vhs_biquad_norm(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = dizzle_vhs_biquad_norm(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = dizzle_vhs_biquad_norm(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);
        y = dizzle_vhs_biquad_norm(y, s_post6_b, s_post6_a, s_post6_x, s_post6_y);
        y = dizzle_vhs_biquad_norm(y, s_post7_b, s_post7_a, s_post7_x, s_post7_y);

        /* Stage 7: Output makeup gain (7.0x, dual-mono) */
        float out = y * 7.0f;
        data[i] = out;
        data[i + 1] = out;
    }
}
