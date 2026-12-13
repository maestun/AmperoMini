/*
 * Decompiled Ampero Mini DSP Effect: Eddie 51 (internal: Eddie51)
 * Primary slot: AMP[36] (12056 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Eddie_51_init @ 0x00030F2D, Eddie_51_process @ 0x000313A5
 *
 * Architecture:
 *   Peavey 5150 / EVH 5150 high-gain guitar amplifier model (mono input, dual-mono output):
 *     - Two cascaded input pre-voicing biquads (s_pre1, s_pre2)
 *     - Gain-dependent 2nd-order bright/drive shelving filter (s_drive, pow2_5[knob[0]])
 *     - 1.3 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.1852186 rad, 2Q = 1.414)
 *     - 4x linearly-interpolated (176.4 kHz) asymmetric soft-clipping tube waveshaper
 *       (+0.5 * (1 - (1 - 7|u|/1024)^1024), -0.5 * (1 - (1 - 5|u|/1024)^1024), hard-clamped at ±0.5)
 *       with 40-tap 4x FIR anti-aliasing decimation (coeffAntiAliasing4x15k)
 *     - Post-clipper 3rd-order interactive Bass (pow2_5[knob[3]]) / Middle (pow2_5[knob[4]]) /
 *       Treble (knob[5]/255) Tone Stack (s_tone)
 *     - 3.0x makeup gain and slewed linear Master volume (knob[2]/255)
 *     - 2nd-order bilinear 500 Hz Presence shelving network (s_pres, pow4[knob[1]])
 *     - Four post-presence voicing biquads (s_post1..s_post4) and 0.8x output trim
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2C7C: 1.0f / 255.0f */
static const float kEddie51Inv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 684 bytes)
 * ============================================================================ */

static float s_clip_in_cur;      /* AMP_RAM+0x000: current clipper input sample */
static float s_clip_in_prev;     /* AMP_RAM+0x004: previous clipper input sample */
static float s_gain_target;      /* AMP_RAM+0x008: target Gain (pow2_5[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x00C: per-sample slewed Gain */
static float s_pres_target;      /* AMP_RAM+0x010: target Presence (pow4[knob[1]]) */
static float s_pres_cur;         /* AMP_RAM+0x014: cached Presence for lazy coeff update */
static float s_master_target;    /* AMP_RAM+0x018: target Master (knob[2] / 255) */
static float s_master_cur;       /* AMP_RAM+0x01C: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x020: target Bass (pow2_5[knob[3]]) */
static float s_bass_cur;         /* AMP_RAM+0x024: cached Bass for lazy tone-stack update */
static float s_mid_target;       /* AMP_RAM+0x028: target Middle (pow2_5[knob[4]]) */
static float s_mid_cur;          /* AMP_RAM+0x02C: per-sample slewed Middle */
static float s_treble_target;    /* AMP_RAM+0x030: target Treble (knob[5] / 255) */
static float s_treble_cur;       /* AMP_RAM+0x034: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x038..0x03C: input pre-EQ biquad 1 a1, a2 */
static float s_pre2_a[2];        /* AMP_RAM+0x040..0x044: input pre-EQ biquad 2 a1, a2 */
static float s_pres_a[2];        /* AMP_RAM+0x048..0x04C: Presence biquad a1, a2 */
static float s_post1_a[2];       /* AMP_RAM+0x050..0x054: post-EQ biquad 1 a1, a2 */
static float s_post2_a[2];       /* AMP_RAM+0x058..0x05C: post-EQ biquad 2 a1, a2 */
static float s_post3_a[2];       /* AMP_RAM+0x060..0x064: post-EQ biquad 3 a1, a2 */
static float s_post4_a[2];       /* AMP_RAM+0x068..0x06C: post-EQ biquad 4 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x070..0x078: input pre-EQ biquad 1 b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x07C..0x084: input pre-EQ biquad 1 x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x088..0x090: input pre-EQ biquad 1 y[0..2] */

static float s_pre2_b[3];        /* AMP_RAM+0x094..0x09C: input pre-EQ biquad 2 b0..b2 */
static float s_pre2_x[3];        /* AMP_RAM+0x0A0..0x0A8: input pre-EQ biquad 2 x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x0AC..0x0B4: input pre-EQ biquad 2 y[0..2] */

static float s_drive_b[3];       /* AMP_RAM+0x0B8..0x0C0: Gain-dependent 2nd-order filter b0..b2 */
static float s_drive_a[3];       /* AMP_RAM+0x0C4..0x0CC: Gain-dependent 2nd-order filter a0..a2 */
static float s_drive_x[3];       /* AMP_RAM+0x0D0..0x0D8: drive filter x[0..2] */
static float s_drive_y[3];       /* AMP_RAM+0x0DC..0x0E4: drive filter y[0..2] */

static float s_lpf_b[3];         /* AMP_RAM+0x0E8..0x0F0: 1.3 kHz Butterworth LPF b0..b2 */
static float s_lpf_a[3];         /* AMP_RAM+0x0F4..0x0FC: 1.3 kHz Butterworth LPF a0..a2 */
static float s_lpf_x[3];         /* AMP_RAM+0x100..0x108: 1.3 kHz Butterworth LPF x[0..2] */
static float s_lpf_y[3];         /* AMP_RAM+0x10C..0x114: 1.3 kHz Butterworth LPF y[0..2] */

static float s_tone_b[4];        /* AMP_RAM+0x118..0x124: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x128..0x134: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x138..0x144: Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x148..0x154: Tone Stack y[0..3] */

static float s_pres_b[3];        /* AMP_RAM+0x158..0x160: Presence biquad b0..b2 */
static float s_pres_x[3];        /* AMP_RAM+0x164..0x16C: Presence biquad x[0..2] */
static float s_pres_y[3];        /* AMP_RAM+0x170..0x178: Presence biquad y[0..2] */

static float s_post1_b[3];       /* AMP_RAM+0x17C..0x184: post-EQ biquad 1 b0..b2 */
static float s_post1_x[3];       /* AMP_RAM+0x188..0x190: post-EQ biquad 1 x[0..2] */
static float s_post1_y[3];       /* AMP_RAM+0x194..0x19C: post-EQ biquad 1 y[0..2] */
static float s_post2_b[3];       /* AMP_RAM+0x1A0..0x1A8: post-EQ biquad 2 b0..b2 */
static float s_post2_x[3];       /* AMP_RAM+0x1AC..0x1B4: post-EQ biquad 2 x[0..2] */
static float s_post2_y[3];       /* AMP_RAM+0x1B8..0x1C0: post-EQ biquad 2 y[0..2] */
static float s_post3_b[3];       /* AMP_RAM+0x1C4..0x1CC: post-EQ biquad 3 b0..b2 */
static float s_post3_x[3];       /* AMP_RAM+0x1D0..0x1D8: post-EQ biquad 3 x[0..2] */
static float s_post3_y[3];       /* AMP_RAM+0x1DC..0x1E4: post-EQ biquad 3 y[0..2] */
static float s_post4_b[3];       /* AMP_RAM+0x1E8..0x1F0: post-EQ biquad 4 b0..b2 */
static float s_post4_x[3];       /* AMP_RAM+0x1F4..0x1FC: post-EQ biquad 4 x[0..2] */
static float s_post4_y[3];       /* AMP_RAM+0x200..0x208: post-EQ biquad 4 y[0..2] */

static float s_aa_y[40];         /* AMP_RAM+0x20C..0x2A8: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float eddie_51_slew(float cur, float target)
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

static void eddie_51_update_drive_coeffs(float g)
{
    float g2 = g * g;
    s_drive_b[0] = g2 * 0.976197779f - g * 0.983493805f;
    s_drive_b[1] = g2 * -1.93050802f + g * 1.93050802f;
    s_drive_b[2] = g2 * 0.95431f - g * 0.947014093f;
    s_drive_a[0] = (g2 - g * 0.984131873f) - 0.0234605409f;
    s_drive_a[1] = (g2 * -1.92997396f + g * 1.93033004f) - 0.000948765606f;
    s_drive_a[2] = (g2 * 0.931041479f - g * 0.946553826f) + 0.0225117803f;
}

/* sub_00031CAC: 3rd-order Bass/Middle/Treble Tone Stack */
static void eddie_51_update_tonestack_coeffs(void)
{
    float b  = s_bass_cur;
    float m  = s_mid_cur;
    float t  = s_treble_cur;
    float m2 = m * m;
    float t2 = t * t;

    s_tone_b[0] = 0.0001911234f
                  + 0.01183339f * b + 0.016292751f * m + 0.01246949f * t
                  + b * m + 0.74037588f * b * t - 0.016151199f * m2 + 0.0009027631f * m * t
                  - 0.51546389f * b * m2 - 0.01286072f * m2 * t;
    s_tone_b[1] = -0.000169718f
                  - 0.01050807f * b - 0.046497539f * m - 0.03637984f * t
                  - 2.871418f * b * m - 2.221128f * b * t + 0.046376862f * m2 - 0.0024293109f * m * t
                  + 1.480112f * b * m2 + 0.038303189f * m2 * t;
    s_tone_b[2] = -0.0001911234f
                  - 0.01183339f * b + 0.044158552f * m + 0.035362352f * t
                  + 2.742836f * b * m + 2.221128f * b * t - 0.044300102f * m2 + 0.002150333f * m * t
                  - 1.413833f * b * m2 - 0.038024209f * m2 * t;
    s_tone_b[3] = 0.000169718f
                  + 0.01050807f * b - 0.01395376f * m - 0.01145201f * t
                  - 0.87141812f * b * m - 0.74037588f * b * t + 0.01407445f * m2 - 0.00062378502f * m * t
                  + 0.4491846f * b * m2 + 0.01258175f * m2 * t;

    s_tone_a[0] = 0.01366612f
                  + 0.81194478f * b + 0.017919891f * m + 0.003388399f * t
                  + 1.0404021f * b * m + 0.2012445f * b * t - 0.03068772f * m2
                  + 0.003107928f * m * t - 0.003150153f * t2
                  - 0.53628987f * b * m2 + 0.1751506f * b * m * t - 0.18712351f * b * t2
                  - 0.0062998859f * m2 * t - 0.0034387789f * m * t2
                  - 0.090283811f * b * m2 * t - 0.1969085f * b * m * t2
                  + 0.0063954899f * m2 * t2 + 0.1014992f * b * m2 * t2;
    s_tone_a[1] = -0.037471101f
                  - 2.29124f * b - 0.050823789f * m - 0.0093404427f * t
                  - 2.9857931f * b * m - 0.57111788f * b * t + 0.0875284f * m2
                  - 0.0086436206f * m * t + 0.0091277389f * t2
                  + 1.5390691f * b * m2 - 0.49492991f * b * m * t + 0.55731148f * b * t2
                  + 0.017819781f * m2 * t + 0.01018103f * m * t2
                  + 0.25511849f * b * m2 * t + 0.59072542f * b * m * t2
                  - 0.01911672f * m2 * t2 - 0.3044976f * b * m2 * t2;
    s_tone_a[2] = 0.03416663f
                  + 2.14956f * b + 0.047976099f * m + 0.0085697826f * t
                  + 2.8505089f * b * m + 0.53913128f * b * t - 0.083040111f * m2
                  + 0.0079849884f * m * t - 0.0088078072f * t2
                  - 1.469335f * b * m2 + 0.4644081f * b * m * t - 0.55325228f * b * t2
                  - 0.016750989f * m2 * t - 0.01004573f * m * t2
                  - 0.2393856f * b * m2 * t - 0.59072542f * b * m * t2
                  + 0.019046981f * m2 * t2 + 0.3044976f * b * m2 * t2;
    s_tone_a[3] = -0.01035984f
                  - 0.67026198f * b - 0.01507221f * m - 0.0026172949f * t
                  - 0.90511793f * b * m - 0.169258f * b * t + 0.02619943f * m2
                  - 0.002449295f * m * t + 0.0028302211f * t2
                  + 0.4665556f * b * m2 - 0.14462879f * b * m * t + 0.1830644f * b * t2
                  + 0.0052311011f * m2 * t + 0.003303475f * m * t2
                  + 0.074550912f * b * m2 * t + 0.1969085f * b * m * t2
                  - 0.006325745f * m2 * t2 - 0.1014992f * b * m2 * t2;
}

/* sub_00032308: 2nd-order bilinear 500 Hz Presence shelving network */
static void eddie_51_update_presence_coeffs(void)
{
    if (s_pres_cur == 0.0f) {
        s_pres_cur = 0.01f;
    }
    float p    = s_pres_cur;
    float a_hi = powf(10.0f, (p * 5.0f) / 20.0f);
    float a_lo = powf(10.0f, -p / 20.0f);
    float t    = tanf(0.03561896f); /* pi * 500 / 44100 */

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

static float eddie_51_biquad(float x_in,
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

static float eddie_51_biquad_norm(float x_in,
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

static float eddie_51_waveshaper(float u)
{
    if (u >= 0.5f) {
        return 0.5f;
    }
    if (u <= -0.5f) {
        return -0.5f;
    }

    float abs_u = (u < 0.0f) ? -u : u;
    float k     = (u > 0.0f) ? -7.0f : -5.0f;
    float e     = 1.0f + k * abs_u * 0.0009765625f;
    for (int s = 0; s < 10; s++) {
        e *= e;
    }
    float out = (1.0f - e) * 0.5f;
    return (u > 0.0f) ? out : -out;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Eddie_51_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur     = pow2_5[knob[0]];
    s_pres_cur     = pow4[knob[1]];
    s_master_cur   = (float)knob[2] * kEddie51Inv255;
    s_bass_cur     = pow2_5[knob[3]];
    s_mid_cur      = pow2_5[knob[4]];
    s_treble_cur   = (float)knob[5] * kEddie51Inv255;
    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_lpf_x, 0, sizeof(s_lpf_x));
    memset(s_lpf_y, 0, sizeof(s_lpf_y));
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

    /* Input pre-voicing biquad 1 */
    s_pre1_b[0] = 13.271703f;
    s_pre1_b[1] = -25.718733f;
    s_pre1_b[2] = 12.448835f;
    s_pre1_a[0] = -1.9052027f;
    s_pre1_a[1] = 0.90868437f;

    /* Input pre-voicing biquad 2 */
    s_pre2_b[0] = 25.718733f;
    s_pre2_b[1] = 17.032679f;
    s_pre2_b[2] = 4.2849555f;
    s_pre2_a[0] = -0.69835621f;
    s_pre2_a[1] = 0.046728998f;

    /* Gain-dependent 2nd-order drive/bright shelving filter */
    eddie_51_update_drive_coeffs(s_gain_cur);

    /* 1.3 kHz RBJ Butterworth LPF (w0 = 0.1852186 rad, 2Q = 1.414) */
    float w0    = 0.18521862f;
    float alpha = sinf(w0) / 1.414f;
    float cs    = cosf(w0);
    s_lpf_b[0]  = (1.0f - cs) * 0.5f;
    s_lpf_b[1]  = 1.0f - cs;
    s_lpf_b[2]  = s_lpf_b[0];
    s_lpf_a[0]  = 1.0f + alpha;
    s_lpf_a[1]  = -2.0f * cs;
    s_lpf_a[2]  = 1.0f - alpha;

    eddie_51_update_tonestack_coeffs();
    eddie_51_update_presence_coeffs();

    /* Post-presence voicing biquads 1..4 */
    s_post1_b[0] = 0.68759298f;
    s_post1_b[1] = -1.3138064f;
    s_post1_b[2] = 0.62800831f;
    s_post1_a[0] = -1.9427403f;
    s_post1_a[1] = 0.94429332f;

    s_post2_b[0] = 1.3138064f;
    s_post2_b[1] = 0.1884072f;
    s_post2_b[2] = 0.39763579f;
    s_post2_a[0] = 0.44458479f;
    s_post2_a[1] = 0.47705621f;

    s_post3_b[0] = 1.3138064f;
    s_post3_b[1] = -0.071028203f;
    s_post3_b[2] = 1.0338364f;
    s_post3_a[0] = -0.086926997f;
    s_post3_a[1] = 0.80834353f;

    s_post4_b[0] = 0.90072721f;
    s_post4_b[1] = 1.3138064f;
    s_post4_b[2] = 0.63693613f;
    s_post4_a[0] = 1.4017421f;
    s_post4_a[1] = 0.70027989f;
}

void Eddie_51_process(float *data,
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
    s_pres_target   = pow4[knob[1]];
    s_master_target = (float)knob[2] * kEddie51Inv255;
    s_bass_target   = pow2_5[knob[3]];
    s_mid_target    = pow2_5[knob[4]];
    s_treble_target = (float)knob[5] * kEddie51Inv255;

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur   = eddie_51_slew(s_gain_cur, s_gain_target);
        s_master_cur = eddie_51_slew(s_master_cur, s_master_target);
        s_mid_cur    = eddie_51_slew(s_mid_cur, s_mid_target);
        s_treble_cur = eddie_51_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != s_gain_target) {
            eddie_51_update_drive_coeffs(s_gain_cur);
        }
        if (s_bass_cur != s_bass_target
            || s_mid_cur != s_mid_target
            || s_treble_cur != s_treble_target) {
            s_bass_cur = s_bass_target;
            eddie_51_update_tonestack_coeffs();
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            eddie_51_update_presence_coeffs();
        }

        /* Pre-EQ 1 & 2, Gain-dependent 2nd-order drive filter, 1.3 kHz Butterworth LPF */
        float y = eddie_51_biquad(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        y       = eddie_51_biquad(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
        y       = eddie_51_biquad_norm(y, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
        y       = eddie_51_biquad_norm(y, s_lpf_b, s_lpf_a, s_lpf_x, s_lpf_y);

        /* 4x linear interpolation into asymmetric soft-clipping waveshaper */
        s_clip_in_cur = y;
        float prev    = s_clip_in_prev;
        float step    = (y - prev) / 3.0f;
        float up[4];
        float clipped[4];
        up[0] = prev;
        up[1] = prev + step;
        up[2] = prev + 2.0f * step;
        up[3] = prev + 3.0f * step;

        for (int k = 0; k < 4; k++) {
            clipped[k] = eddie_51_waveshaper(up[k]);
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

        /* Post-clipper 3rd-order Bass/Middle/Treble Tone Stack */
        s_tone_x[0] = dec;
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

        /* 3.0x makeup gain, Master volume, Presence shelf, 4 post-EQ biquads, 0.8x trim */
        y = s_tone_y[0] * 3.0f * s_master_cur;
        y = eddie_51_biquad(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
        y = eddie_51_biquad(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        y = eddie_51_biquad(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = eddie_51_biquad(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = eddie_51_biquad(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);

        float out  = y * 0.8f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
