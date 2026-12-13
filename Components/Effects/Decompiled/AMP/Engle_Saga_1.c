/*
 * Decompiled Ampero Mini DSP Effect: Engle Saga 1 (internal: EngleSaga1)
 * Primary slot: AMP[32] (10692 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Engle_Saga_1_init @ 0x00030F2D, Engle_Saga_1_process @ 0x00031295
 *
 * Architecture:
 *   ENGL Savage 120 (Channel 1) high-gain guitar amplifier (mono input, dual-mono output):
 *     - Input pre-voicing biquad (s_pre1)
 *     - Gain-dependent 3rd-order voicing filter (pow2[knob[0]], slewed +-0.0001, clamped >= 0.3)
 *     - 2.5 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.3561896 rad, 2Q = 1.414)
 *     - Pre-clipper drive scaling: 0.5 * Gain
 *     - 4x linearly-interpolated oversampled asymmetric exponential clipper
 *       (+1.0 threshold with knee -3.0, -1.0 threshold with knee -2.8, 10 squarings)
 *       with 40-tap FIR decimation (coeffAntiAliasing4x15k)
 *     - 3rd-order interactive Bass (pow2, lazy) / Middle (knob[4]/255) / Treble (knob[5]/255) Tone Stack
 *     - Post-tonestack Master volume & makeup gain: 4.0 * Master
 *     - 2nd-order bilinear Presence high-shelf network (-6..+6 dB @ 2 kHz, 80 Hz allpass factor)
 *     - Four fixed post-presence voicing biquads (s_post1..s_post4), dual-mono output
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x272C: 1.0f / 255.0f */
static const float kEngleSaga1Inv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 656 bytes)
 * ============================================================================ */

static float s_clip_cur;        /* AMP_RAM+0x000: 4x clipper current input */
static float s_clip_prev;       /* AMP_RAM+0x004: 4x clipper previous input */

static float s_gain_target;     /* AMP_RAM+0x008: target Gain (pow2[knob[0]]) */
static float s_gain_cur;        /* AMP_RAM+0x00C: slewed Gain */
static float s_pres_target;     /* AMP_RAM+0x010: target Presence (knob[1] / 255) */
static float s_pres_cur;        /* AMP_RAM+0x014: cached Presence (lazy update, non-slewed) */
static float s_master_target;   /* AMP_RAM+0x018: target Master (knob[2] / 255) */
static float s_master_cur;      /* AMP_RAM+0x01C: slewed Master */
static float s_bass_target;     /* AMP_RAM+0x020: target Bass (pow2[knob[3]]) */
static float s_bass_cur;        /* AMP_RAM+0x024: cached Bass (lazy update, non-slewed) */
static float s_mid_target;      /* AMP_RAM+0x028: target Middle (knob[4] / 255) */
static float s_mid_cur;         /* AMP_RAM+0x02C: slewed Middle */
static float s_treb_target;     /* AMP_RAM+0x030: target Treble (knob[5] / 255) */
static float s_treb_cur;        /* AMP_RAM+0x034: slewed Treble */

static float s_pre1_a[2];       /* AMP_RAM+0x038..0x03C: input pre-EQ biquad a1, a2 */
static float s_pres_a[2];       /* AMP_RAM+0x040..0x044: Presence biquad a1, a2 */
static float s_post1_a[2];      /* AMP_RAM+0x048..0x04C: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];      /* AMP_RAM+0x050..0x054: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];      /* AMP_RAM+0x058..0x05C: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];      /* AMP_RAM+0x060..0x064: post-EQ biquad 4 a1, a2 */

static float s_pre1_b[3];       /* AMP_RAM+0x068..0x070: input pre-EQ biquad b0..b2 */
static float s_pre1_x[3];       /* AMP_RAM+0x074..0x07C: input pre-EQ x[0..2] */
static float s_pre1_y[3];       /* AMP_RAM+0x080..0x088: input pre-EQ y[0..2] */

static float s_drive_b[4];      /* AMP_RAM+0x08C..0x098: Gain 3rd-order voicing b0..b3 */
static float s_drive_a[4];      /* AMP_RAM+0x09C..0x0A8: Gain 3rd-order voicing a0..a3 */
static float s_drive_x[4];      /* AMP_RAM+0x0AC..0x0B8: Gain 3rd-order x[0..3] */
static float s_drive_y[4];      /* AMP_RAM+0x0BC..0x0C8: Gain 3rd-order y[0..3] */

static float s_pre2_b[3];       /* AMP_RAM+0x0CC..0x0D4: 2.5 kHz Butterworth LPF b0..b2 */
static float s_pre2_a[3];       /* AMP_RAM+0x0D8..0x0E0: 2.5 kHz Butterworth LPF a0..a2 */
static float s_pre2_x[3];       /* AMP_RAM+0x0E4..0x0EC: 2.5 kHz Butterworth LPF x[0..2] */
static float s_pre2_y[3];       /* AMP_RAM+0x0F0..0x0F8: 2.5 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];       /* AMP_RAM+0x0FC..0x108: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];       /* AMP_RAM+0x10C..0x118: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];       /* AMP_RAM+0x11C..0x128: 3rd-order Tone Stack x[0..3] */
static float s_tone_y[4];       /* AMP_RAM+0x12C..0x138: 3rd-order Tone Stack y[0..3] */

static float s_pres_b[3];       /* AMP_RAM+0x13C..0x144: Presence biquad b0..b2 */
static float s_pres_x[3];       /* AMP_RAM+0x148..0x150: Presence biquad x[0..2] */
static float s_pres_y[3];       /* AMP_RAM+0x154..0x15C: Presence biquad y[0..2] */

static float s_post1_b[3];      /* AMP_RAM+0x160..0x168: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];      /* AMP_RAM+0x16C..0x174: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];      /* AMP_RAM+0x178..0x180: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];      /* AMP_RAM+0x184..0x18C: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];      /* AMP_RAM+0x190..0x198: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];      /* AMP_RAM+0x19C..0x1A4: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];      /* AMP_RAM+0x1A8..0x1B0: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];      /* AMP_RAM+0x1B4..0x1BC: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];      /* AMP_RAM+0x1C0..0x1C8: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];      /* AMP_RAM+0x1CC..0x1D4: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];      /* AMP_RAM+0x1D8..0x1E0: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];      /* AMP_RAM+0x1E4..0x1EC: post-EQ biquad 4 y[0..2] */

static float s_aa_y[40];        /* AMP_RAM+0x1F0..0x28C: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float engle_saga1_slew(float cur, float target)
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

static float engle_saga1_biquad_norm(float x,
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

static float engle_saga1_exp_approx(float x)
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

/* Recompute 3rd-order Gain-dependent voicing filter (sub_00032074 / 0x00031484) */
static void engle_saga1_update_drive(float g)
{
    if (g < 0.3f) {
        g = 0.3f;
    }
    float g2 = g * g;

    s_drive_b[0] = g2 * 0.5380433f - g * 0.5441436f;
    s_drive_b[1] = g2 * -0.526879f + g * 0.5206522f;
    s_drive_b[2] = g2 * -0.5380433f + g * 0.5438904f;
    s_drive_b[3] = g2 * 0.526879f - g * 0.5209054f;

    s_drive_a[0] = g2 - g * 0.9947544f - 0.01652161f;
    s_drive_a[1] = g2 * -1.871518f + g * 1.871956f - 0.001895662f;
    s_drive_a[2] = g2 * 0.7658116f - g * 0.7710572f + 0.01613695f;
    s_drive_a[3] = g2 * 0.1057066f - g * 0.1061443f + 0.001511003f;
}

/* Recompute 3rd-order interactive Bass/Middle/Treble Tone Stack (sub_00031B8C) */
static void engle_saga1_update_tonestack(void)
{
    float b = s_bass_cur;
    float m = s_mid_cur;
    float t = s_treb_cur;
    float mm = m * m;
    float tt = t * t;

    s_tone_b[0] = b * 0.01472269f
                + m * 0.01078763f
                + t * 0.02075923f
                + (b * 0.5339114f) * m
                + b * t
                - (m * 0.02f) * t
                - mm * 0.01067823f
                + 0.0002944538f;

    s_tone_b[1] = (m * 0.06f) * t
                - m * 0.03099541f
                - t * 0.06075394f
                - (b * 1.544975f) * m
                - (b * 3.0f) * t
                - b * 0.01326013f
                + mm * 0.0308995f
                - 0.0002652027f;

    s_tone_b[2] = m * 0.02965493f
                - b * 0.01472269f
                + t * 0.05924077f
                + (b * 1.488216f) * m
                + (b * 3.0f) * t
                - (m * 0.06f) * t
                - mm * 0.02976433f
                - 0.0002944538f;

    s_tone_b[3] = b * 0.01326013f
                - m * 0.009447145f
                - t * 0.01924606f
                - (b * 0.4771525f) * m
                - b * t
                + (m * 0.02f) * t
                + mm * 0.009543049f
                + 0.0002652027f;

    s_tone_a[0] = b * 1.088541f
                - m * 0.006242123f
                + t * 0.05574162f
                + (b * 0.7481507f) * m
                + (b * 2.685939f) * t
                - (m * 0.03435833f) * t
                - (b * 2.527413f) * tt
                + (m * 0.02846678f) * tt
                - (mm * 0.01865451f) * t
                - mm * 0.01496301f
                - tt * 0.05244634f
                + (mm * 0.0212766f) * tt
                + ((b * 0.9327254f) * m) * t
                - ((b * 1.06383f) * m) * tt
                + 0.02257995f;

    s_tone_a[1] = m * 0.01803704f
                - b * 3.086024f
                - t * 0.155407f
                - (b * 2.15908f) * m
                - (b * 7.682388f) * t
                + (m * 0.09983888f) * t
                + (b * 7.527413f) * tt
                - (m * 0.08591358f) * tt
                + (mm * 0.0532077f) * t
                + mm * 0.04318159f
                + tt * 0.1524331f
                - (mm * 0.06382979f) * tt
                - ((b * 2.660385f) * m) * t
                + ((b * 3.191489f) * m) * tt
                - 0.06242417f;

    s_tone_a[2] = b * 2.911466f
                - m * 0.01731532f
                + t * 0.1442601f
                + (b * 2.073977f) * m
                + (b * 7.314061f) * t
                - (m * 0.09653528f) * t
                - (b * 7.472587f) * tt
                + (m * 0.08642684f) * tt
                - (mm * 0.05045188f) * t
                - mm * 0.04147954f
                - tt * 0.1475537f
                + (mm * 0.06382979f) * tt
                + ((b * 2.522594f) * m) * t
                - ((b * 3.191489f) * m) * tt
                + 0.05742088f;

    s_tone_a[3] = m * 0.005520408f
                - b * 0.9139692f
                - t * 0.04459126f
                - (b * 0.6630481f) * m
                - (b * 2.317612f) * t
                + (m * 0.03105474f) * t
                + (b * 2.472587f) * tt
                - (m * 0.02898003f) * tt
                + (mm * 0.01589868f) * t
                + mm * 0.01326096f
                + tt * 0.04756689f
                - (mm * 0.0212766f) * tt
                - ((b * 0.7949342f) * m) * t
                + ((b * 1.06383f) * m) * tt
                - 0.01757499f;
}

/* Recompute 2nd-order bilinear Presence shelving network (sub_000321B0) */
static void engle_saga1_update_presence(void)
{
    if (s_pres_cur == 0.0f) {
        s_pres_cur = 0.01f;
    }

    float g_hi = powf(10.0f, (-6.0f + s_pres_cur * 12.0f) / 20.0f);
    float g_lo = powf(10.0f, 0.0f); /* 1.0f */
    float w_hi = sinf(0.1424759f);   /* sin(pi * 2000 / 44100) */
    float w_lo = sinf(0.005699034f); /* sin(pi * 80 / 44100) */

    float k1 = 2.0f / (g_hi + 1.0f);
    float k2 = 2.0f / (g_lo + 1.0f);
    float k3 = 2.0f / (1.0f / g_lo + 1.0f);
    float k4 = 2.0f / (1.0f / g_hi + 1.0f);

    float d1_p = w_hi + k1;
    float d1_m = w_hi - k1;
    float d2_p = 1.0f + w_lo * k2;
    float d2_m = w_lo * k2 - 1.0f;

    float n1_p = w_hi + k4;
    float n1_m = w_hi - k4;
    float n2_p = 1.0f + w_lo * k3;
    float n2_m = w_lo * k3 - 1.0f;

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

void Engle_Saga_1_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = pow2[knob[0]];
    s_pres_cur = (float)knob[1] * kEngleSaga1Inv255;
    s_master_cur = (float)knob[2] * kEngleSaga1Inv255;
    s_bass_cur = pow2[knob[3]];
    s_mid_cur = (float)knob[4] * kEngleSaga1Inv255;
    s_treb_cur = (float)knob[5] * kEngleSaga1Inv255;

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
    memset(s_aa_y, 0, sizeof(s_aa_y));

    /* Fixed Pre-EQ 1 biquad (a0 = 1) */
    s_pre1_b[0] = 3776.153f;
    s_pre1_b[1] = -7508.197f;
    s_pre1_b[2] = 3732.237f;
    s_pre1_a[0] = -1.940287f;
    s_pre1_a[1] = 0.9413199f;

    /* Gain-dependent 3rd-order voicing filter */
    engle_saga1_update_drive(s_gain_cur);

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

    engle_saga1_update_tonestack();
    engle_saga1_update_presence();

    /* Four fixed post-presence voicing biquads (a0 = 1) */
    s_post1_b[0] = 0.5973372f;
    s_post1_b[1] = -1.171324f;
    s_post1_b[2] = 0.5741165f;
    s_post1_a[0] = -1.988715f;
    s_post1_a[1] = 0.9888536f;

    s_post2_b[0] = 0.8234876f;
    s_post2_b[1] = -1.171324f;
    s_post2_b[2] = 0.3624541f;
    s_post2_a[0] = 0.2695947f;
    s_post2_a[1] = 0.1260119f;

    s_post3_b[0] = 1.171324f;
    s_post3_b[1] = -0.1734988f;
    s_post3_b[2] = 0.362718f;
    s_post3_a[0] = 0.4746571f;
    s_post3_a[1] = 0.2942346f;

    s_post4_b[0] = 1.171324f;
    s_post4_b[1] = 1.157503f;
    s_post4_b[2] = 0.2954746f;
    s_post4_a[0] = -1.11433f;
    s_post4_a[1] = 0.1635157f;
}

void Engle_Saga_1_process(float *data,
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
    s_pres_target = (float)knob[1] * kEngleSaga1Inv255;
    s_master_target = (float)knob[2] * kEngleSaga1Inv255;
    s_bass_target = pow2[knob[3]];
    s_mid_target = (float)knob[4] * kEngleSaga1Inv255;
    s_treb_target = (float)knob[5] * kEngleSaga1Inv255;

    if (frameSize == 0) {
        return;
    }

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur = engle_saga1_slew(s_gain_cur, s_gain_target);
        s_master_cur = engle_saga1_slew(s_master_cur, s_master_target);
        s_mid_cur = engle_saga1_slew(s_mid_cur, s_mid_target);
        s_treb_cur = engle_saga1_slew(s_treb_cur, s_treb_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != s_gain_target) {
            engle_saga1_update_drive(s_gain_cur);
        }

        if (s_treb_cur != s_treb_target ||
            s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target) {
            s_bass_cur = s_bass_target;
            engle_saga1_update_tonestack();
        }

        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            engle_saga1_update_presence();
        }

        /* Stage 1: Input pre-voicing biquad */
        float x = engle_saga1_biquad_norm(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);

        /* Stage 2: Gain-dependent 3rd-order voicing filter */
        s_drive_x[0] = x;
        float drive_y = (s_drive_b[0] * x
                       + s_drive_b[1] * s_drive_x[1]
                       + s_drive_b[2] * s_drive_x[2]
                       + s_drive_b[3] * s_drive_x[3]
                       - s_drive_a[1] * s_drive_y[1]
                       - s_drive_a[2] * s_drive_y[2]
                       - s_drive_a[3] * s_drive_y[3]) / s_drive_a[0];
        s_drive_y[0] = drive_y;
        s_drive_x[3] = s_drive_x[2];
        s_drive_x[2] = s_drive_x[1];
        s_drive_x[1] = x;
        s_drive_y[3] = s_drive_y[2];
        s_drive_y[2] = s_drive_y[1];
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

        /* Stage 4: Pre-clipper drive (0.5 * Gain) and 4x oversampled asymmetric clipper */
        float clip_in = pre2_y * 0.5f * s_gain_cur;
        s_clip_cur = clip_in;
        float step = (clip_in - s_clip_prev) / 3.0f;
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
            } else if (u > 0.0f) {
                ws[k] = 1.0f - engle_saga1_exp_approx(au * -3.0f);
            } else {
                ws[k] = engle_saga1_exp_approx(au * -2.8f) - 1.0f;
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
        s_clip_prev = clip_in;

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

        /* Stage 6: Master volume (4.0 * Master), Presence shelf, and 4 post-EQ biquads */
        float y = tone_y * 4.0f * s_master_cur;
        y = engle_saga1_biquad_norm(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
        y = engle_saga1_biquad_norm(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = engle_saga1_biquad_norm(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = engle_saga1_biquad_norm(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = engle_saga1_biquad_norm(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);

        /* Dual-mono output */
        data[i] = y;
        data[i + 1] = y;
    }
}
