/*
 * Decompiled Ampero Mini DSP Effect: Glacian Drive (internal: GlacianDrive)
 * Primary slot: AMP[28] (18060 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Glacian_Drive_init @ 0x00031889, Glacian_Drive_process @ 0x00031CD1
 *
 * Architecture:
 *   Boutique American drive amplifier (mono input, dual-mono output):
 *     - Input scaling (1.1x) -> two fixed pre-voicing biquads (s_pre1, s_pre2)
 *     - Gain-dependent 2nd-order voicing filter (s_drive, pow3_5 LUT, slewed +-0.0001)
 *     - 3 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.4274276 rad, 2Q = 1.414)
 *     - Fixed pre-clipper voicing biquad (s_pre4) and 0.25x clipper input scaling
 *     - 50 ms critically-damped 2nd-order envelope detector (a = exp(-log(9)/2205))
 *     - 4x linearly-interpolated dynamic sagging expf clipper:
 *       k = 1.5 + 1.7 * env, g_comp = max(1 / (1 + 3*k), 0.15),
 *       f(u) = +-0.15 * (1 - expf(-k * |u|)) * g_comp
 *       with 40-tap FIR decimation (coeffAntiAliasing4x15k)
 *     - 3rd-order interactive Bass (pow3) / Middle (knob[4]/255) / Treble (pow3) Tone Stack
 *     - Post-tonestack makeup gain & Master volume (45.0 * Master)
 *     - 9 kHz RBJ peaking Presence EQ (pow2[knob[1]], 0..+8 dB, 2Q = 0.46)
 *     - Three fixed post-EQ voicing biquads (s_post1..s_post3) and 2.0x output gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x431C: 1.0f / 255.0f */
static const float kGlacianDriveInv255 = 0.003921568859368563f;

/* ============================================================================
 * Plugin-Specific Constant Tables (RODATA @ 0x00033F1C, PLUGIN+0x3F1C)
 * ============================================================================ */

/* Custom 256-entry power-3.5 taper LUT ((i / 255)^3.5) used for Gain */
static const float kGlacianDrivePow3_5[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    9.9999997e-06f, 9.9999997e-06f, 9.9999997e-06f, 1.9999999e-05f, 1.9999999e-05f, 2.9999999e-05f, 3.9999999e-05f, 4.9999999e-05f,
    5.9999998e-05f, 7.9999998e-05f, 9.0000001e-05f, 0.00011f, 0.00014f, 0.00016f, 0.00019000001f, 0.00022f,
    0.00026f, 0.00030000001f, 0.00034f, 0.00039f, 0.00044f, 0.00050000002f, 0.00056000001f, 0.00063000002f,
    0.00069999998f, 0.00078f, 0.00086999999f, 0.00095999998f, 0.00106f, 0.00116f, 0.00128f, 0.0014f,
    0.00153f, 0.00167f, 0.00181f, 0.0019700001f, 0.0021299999f, 0.0023099999f, 0.0024900001f, 0.00269f,
    0.0028899999f, 0.0031099999f, 0.0033400001f, 0.00358f, 0.0038300001f, 0.0040899999f, 0.0043700002f, 0.0046600001f,
    0.00496f, 0.0052800002f, 0.0056099999f, 0.0059600002f, 0.0063200002f, 0.0066999998f, 0.00709f, 0.0074999998f,
    0.0079199998f, 0.0083600003f, 0.0088200001f, 0.0093f, 0.0097899996f, 0.01031f, 0.01084f, 0.01139f,
    0.01196f, 0.01255f, 0.01316f, 0.0138f, 0.01445f, 0.01513f, 0.015830001f, 0.016550001f,
    0.0173f, 0.018060001f, 0.018859999f, 0.01967f, 0.02052f, 0.02138f, 0.02228f, 0.0232f,
    0.02414f, 0.025119999f, 0.02612f, 0.02715f, 0.028209999f, 0.029300001f, 0.030409999f, 0.03156f,
    0.032740001f, 0.033950001f, 0.035190001f, 0.036460001f, 0.037769999f, 0.039110001f, 0.040479999f, 0.04188f,
    0.04332f, 0.044799998f, 0.04631f, 0.04786f, 0.04944f, 0.051059999f, 0.052719999f, 0.054420002f,
    0.056150001f, 0.05793f, 0.059739999f, 0.0616f, 0.063490003f, 0.06543f, 0.06741f, 0.069430001f,
    0.071489997f, 0.073600002f, 0.075750001f, 0.077940002f, 0.080179997f, 0.08247f, 0.084799998f, 0.087180004f,
    0.089610003f, 0.092079997f, 0.094599999f, 0.097180001f, 0.099799998f, 0.10247f, 0.10519f, 0.10796f,
    0.11079f, 0.11367f, 0.1166f, 0.11958f, 0.12262f, 0.12571f, 0.12886f, 0.13206001f,
    0.13533001f, 0.13864f, 0.14202f, 0.14545f, 0.14894f, 0.1525f, 0.15611f, 0.15978f,
    0.16351999f, 0.16731f, 0.17117f, 0.17509f, 0.17907999f, 0.18313f, 0.18724f, 0.19143f,
    0.19566999f, 0.19999f, 0.20437001f, 0.20882f, 0.21334f, 0.21792001f, 0.22258f, 0.22731f,
    0.23210999f, 0.23698001f, 0.24191999f, 0.24694f, 0.25202999f, 0.2572f, 0.26244f, 0.26776001f,
    0.27315f, 0.27862f, 0.28417f, 0.28979999f, 0.29550001f, 0.30129001f, 0.30715999f, 0.31310001f,
    0.31913f, 0.32523999f, 0.33144f, 0.33772001f, 0.34408f, 0.35053f, 0.35705999f, 0.36368999f,
    0.37039f, 0.37718999f, 0.38407001f, 0.39105001f, 0.39811f, 0.40527001f, 0.41251001f, 0.41984999f,
    0.42728001f, 0.43481001f, 0.44242001f, 0.45014f, 0.45795f, 0.46585f, 0.47385001f, 0.48195001f,
    0.49015f, 0.49845001f, 0.50685f, 0.51533997f, 0.52394003f, 0.53264999f, 0.54145002f, 0.55036002f,
    0.55936998f, 0.56848001f, 0.57770997f, 0.58702999f, 0.59647f, 0.60601002f, 0.61567003f, 0.62542999f,
    0.63529998f, 0.64528f, 0.65537f, 0.66557997f, 0.67589998f, 0.68633002f, 0.69687998f, 0.70753998f,
    0.71832001f, 0.72921002f, 0.74023002f, 0.75136f, 0.76261002f, 0.77398002f, 0.78547001f, 0.79707998f,
    0.80881f, 0.82067001f, 0.83265001f, 0.84476f, 0.85698998f, 0.86934f, 0.88182002f, 0.89442998f,
    0.90717f, 0.92004001f, 0.93304002f, 0.94616997f, 0.95942998f, 0.97281998f, 0.98633999f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 736 bytes)
 * ============================================================================ */

static float s_clip_cur;        /* AMP_RAM+0x000: 4x clipper current input */
static float s_clip_prev;       /* AMP_RAM+0x004: 4x clipper previous input */

static float s_gain_target;     /* AMP_RAM+0x008: target Gain (kGlacianDrivePow3_5[knob[0]]) */
static float s_gain_cur;        /* AMP_RAM+0x00C: slewed Gain */
static float s_pres_target;     /* AMP_RAM+0x010: target Presence (pow2[knob[1]]) */
static float s_pres_cur;        /* AMP_RAM+0x014: cached Presence (lazy update, non-slewed) */
static float s_master_target;   /* AMP_RAM+0x018: target Master (knob[2] / 255) */
static float s_master_cur;      /* AMP_RAM+0x01C: slewed Master */
static float s_bass_target;     /* AMP_RAM+0x020: target Bass (pow3[knob[3]]) */
static float s_bass_cur;        /* AMP_RAM+0x024: slewed Bass */
static float s_mid_target;      /* AMP_RAM+0x028: target Middle (knob[4] / 255) */
static float s_mid_cur;         /* AMP_RAM+0x02C: slewed Middle */
static float s_treb_target;     /* AMP_RAM+0x030: target Treble (pow3[knob[5]]) */
static float s_treb_cur;        /* AMP_RAM+0x034: slewed Treble */
static float s_bright_switch;   /* AMP_RAM+0x038: fixed 0.0f (legacy Bright mode flag) */

static float s_pre1_a[2];       /* AMP_RAM+0x03C..0x040: Pre-EQ 1 biquad a1, a2 */
static float s_pre2_a[2];       /* AMP_RAM+0x044..0x048: Pre-EQ 2 biquad a1, a2 */
static float s_pre4_a[2];       /* AMP_RAM+0x04C..0x050: Pre-EQ 4 biquad a1, a2 */
static float s_post1_a[2];      /* AMP_RAM+0x054..0x058: Post-EQ 1 biquad a1, a2 */
static float s_post2_a[2];      /* AMP_RAM+0x05C..0x060: Post-EQ 2 biquad a1, a2 */
static float s_post3_a[2];      /* AMP_RAM+0x064..0x068: Post-EQ 3 biquad a1, a2 */
static float s_env_a[2];        /* AMP_RAM+0x06C..0x070: 50 ms envelope LPF a1, a2 */

static float s_pre1_b[3];       /* AMP_RAM+0x074..0x07C: Pre-EQ 1 b0..b2 */
static float s_pre1_x[3];       /* AMP_RAM+0x080..0x088: Pre-EQ 1 x[0..2] */
static float s_pre1_y[3];       /* AMP_RAM+0x08C..0x094: Pre-EQ 1 y[0..2] */

static float s_pre2_b[3];       /* AMP_RAM+0x098..0x0A0: Pre-EQ 2 b0..b2 */
static float s_pre2_x[3];       /* AMP_RAM+0x0A4..0x0AC: Pre-EQ 2 x[0..2] */
static float s_pre2_y[3];       /* AMP_RAM+0x0B0..0x0B8: Pre-EQ 2 y[0..2] */

static float s_drive_b[3];      /* AMP_RAM+0x0BC..0x0C4: Gain 2nd-order filter b0..b2 */
static float s_drive_a[3];      /* AMP_RAM+0x0C8..0x0D0: Gain 2nd-order filter a0..a2 */
static float s_drive_x[3];      /* AMP_RAM+0x0D4..0x0DC: Gain 2nd-order filter x[0..2] */
static float s_drive_y[3];      /* AMP_RAM+0x0E0..0x0E8: Gain 2nd-order filter y[0..2] */

static float s_pre3_b[3];       /* AMP_RAM+0x0EC..0x0F4: 3 kHz Butterworth LPF b0..b2 */
static float s_pre3_a[3];       /* AMP_RAM+0x0F8..0x100: 3 kHz Butterworth LPF a0..a2 */
static float s_pre3_x[3];       /* AMP_RAM+0x104..0x10C: 3 kHz Butterworth LPF x[0..2] */
static float s_pre3_y[3];       /* AMP_RAM+0x110..0x118: 3 kHz Butterworth LPF y[0..2] */

static float s_pre4_b[3];       /* AMP_RAM+0x11C..0x124: Pre-EQ 4 b0..b2 */
static float s_pre4_x[3];       /* AMP_RAM+0x128..0x130: Pre-EQ 4 x[0..2] */
static float s_pre4_y[3];       /* AMP_RAM+0x134..0x13C: Pre-EQ 4 y[0..2] */

static float s_tone_b[4];       /* AMP_RAM+0x140..0x14C: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];       /* AMP_RAM+0x150..0x15C: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];       /* AMP_RAM+0x160..0x16C: 3rd-order Tone Stack x[0..3] */
static float s_tone_y[4];       /* AMP_RAM+0x170..0x17C: 3rd-order Tone Stack y[0..3] */

static float s_pres_b[3];       /* AMP_RAM+0x180..0x188: 9 kHz RBJ Presence EQ b0..b2 */
static float s_pres_a[3];       /* AMP_RAM+0x18C..0x194: 9 kHz RBJ Presence EQ a0..a2 */
static float s_pres_x[3];       /* AMP_RAM+0x198..0x1A0: 9 kHz RBJ Presence EQ x[0..2] */
static float s_pres_y[3];       /* AMP_RAM+0x1A4..0x1AC: 9 kHz RBJ Presence EQ y[0..2] */

static float s_post1_b[3];      /* AMP_RAM+0x1B0..0x1B8: Post-EQ 1 b0..b2 */
static float s_post1_x[3];      /* AMP_RAM+0x1BC..0x1C4: Post-EQ 1 x[0..2] */
static float s_post1_y[3];      /* AMP_RAM+0x1C8..0x1D0: Post-EQ 1 y[0..2] */

static float s_post2_b[3];      /* AMP_RAM+0x1D4..0x1DC: Post-EQ 2 b0..b2 */
static float s_post2_x[3];      /* AMP_RAM+0x1E0..0x1E8: Post-EQ 2 x[0..2] */
static float s_post2_y[3];      /* AMP_RAM+0x1EC..0x1F4: Post-EQ 2 y[0..2] */

static float s_post3_b[3];      /* AMP_RAM+0x1F8..0x200: Post-EQ 3 b0..b2 */
static float s_post3_x[3];      /* AMP_RAM+0x204..0x20C: Post-EQ 3 x[0..2] */
static float s_post3_y[3];      /* AMP_RAM+0x210..0x218: Post-EQ 3 y[0..2] */

static float s_env_b[3];        /* AMP_RAM+0x21C..0x224: 50 ms envelope LPF b0..b2 */
static float s_env_x[3];        /* AMP_RAM+0x228..0x230: 50 ms envelope LPF x[0..2] */
static float s_env_y[3];        /* AMP_RAM+0x234..0x23C: 50 ms envelope LPF y[0..2] */

static float s_aa_y[40];        /* AMP_RAM+0x240..0x2DC: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float glacian_drive_slew(float cur, float target)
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

static float glacian_drive_biquad_norm(float x,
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

static float glacian_drive_biquad_unnorm(float x,
                                         const float b[3],
                                         const float a[3],
                                         float xd[3],
                                         float yd[3])
{
    xd[0] = x;
    float y = (b[0] * x
             + b[1] * xd[1]
             + b[2] * xd[2]
             - a[1] * yd[1]
             - a[2] * yd[2]) / a[0];
    yd[0] = y;
    xd[2] = xd[1];
    xd[1] = x;
    yd[2] = yd[1];
    yd[1] = y;
    return y;
}

/* Recompute Gain-dependent 2nd-order voicing filter (sub_00032AAC / 0x00031EFE) */
static void glacian_drive_update_drive(float g)
{
    float g2 = g * g;
    if (s_bright_switch < 0.5f) {
        s_drive_b[0] = g * -0.1f;
        s_drive_b[1] = g * 0.190236f;
        s_drive_b[2] = g * -0.09023599f;
        s_drive_a[0] = g2 - g * 1.028099f - 0.1028099f;
        s_drive_a[1] = g2 * -1.90236f + g * 1.901857f + 0.1901857f;
        s_drive_a[2] = g2 * 0.9023599f - g * 0.8747641f - 0.08747641f;
    } else {
        s_drive_b[0] = g * 0.972669f;
        s_drive_b[1] = g * -1.850366f;
        s_drive_b[2] = g * 0.8776974f;
        s_drive_a[0] = 1.0f;
        s_drive_a[1] = -1.849877f;
        s_drive_a[2] = 0.8508558f;
    }
}

/* Recompute 3rd-order interactive Bass/Middle/Treble Tone Stack (sub_0003273C) */
static void glacian_drive_update_tonestack(void)
{
    float b = s_bass_cur;
    float m = s_mid_cur;
    float t = s_treb_cur;
    float tt = t * t;

    s_tone_b[0] = b * 0.02194821f
                + m * 0.0009793692f
                + t * 0.001038764f
                + (b * 0.9510713f) * m
                + b * t;

    s_tone_b[1] = b * -0.01865573f
                - m * 0.0008165742f
                - t * 0.001022667f
                - (b * 2.693496f) * m
                - (b * 3.0f) * t;

    s_tone_b[2] = (b * 2.533777f) * m
                - m * 0.0009793692f
                - t * 0.001038764f
                - b * 0.02194821f
                + (b * 3.0f) * t;

    s_tone_b[3] = b * 0.01865573f
                + m * 0.0008165742f
                + t * 0.001022667f
                - (b * 0.791353f) * m
                - b * t;

    s_tone_a[0] = b * 1.126166f
                + m * 0.001008015f
                + t * 0.0002520827f
                + (b * 0.9790787f) * m
                + (b * 0.2454268f) * t
                + (m * 0.000163523f) * t
                - (b * 0.2234357f) * tt
                - (m * 0.0001717859f) * tt
                - tt * 0.000228528f
                + ((b * 0.1584548f) * m) * t
                - ((b * 0.1666667f) * m) * tt
                + 0.001145831f;

    s_tone_a[1] = (b * 0.6634357f) * tt
                - m * 0.0008394227f
                - t * 0.000201067f
                - (b * 2.771422f) * m
                - (b * 0.6847347f) * t
                - (m * 0.000128513f) * t
                - b * 3.122641f
                + (m * 0.0001717859f) * tt
                + tt * 0.0002249867f
                - ((b * 0.4417882f) * m) * t
                + ((b * 0.5f) * m) * tt
                - 0.000913941f;

    s_tone_a[2] = b * 2.873838f
                - m * 0.001007932f
                - t * 0.0002513527f
                + (b * 2.60577f) * m
                + (b * 0.6345732f) * t
                - (m * 0.000163523f) * t
                - (b * 0.6565643f) * tt
                + (m * 0.0001717859f) * tt
                + tt * 0.000228528f
                + ((b * 0.4082118f) * m) * t
                - ((b * 0.5f) * m) * tt
                - 0.001142512f;

    s_tone_a[3] = m * 0.0008395057f
                - b * 0.8773555f
                + t * 0.000201797f
                - (b * 0.813426f) * m
                - (b * 0.1952653f) * t
                + (m * 0.000128513f) * t
                + (b * 0.2165643f) * tt
                - (m * 0.0001717859f) * tt
                - tt * 0.0002249867f
                - ((b * 0.1248785f) * m) * t
                + ((b * 0.1666667f) * m) * tt
                + 0.0009172592f;
}

/* Recompute 9 kHz RBJ peaking Presence EQ (sub_00032BBC / 0x00031FDA) */
static void glacian_drive_update_presence(float p)
{
    const float w0 = 1.282283f; /* 2 * pi * 9000 / 44100 */
    float A = powf(10.0f, (p * 8.0f) / 40.0f);
    float alpha = sinf(w0) / 0.46f;
    float cos_w0 = cosf(w0);

    s_pres_b[0] = 1.0f + alpha * A;
    s_pres_b[1] = -2.0f * cos_w0;
    s_pres_b[2] = 1.0f - alpha * A;

    s_pres_a[0] = 1.0f + alpha / A;
    s_pres_a[1] = -2.0f * cos_w0;
    s_pres_a[2] = 1.0f - alpha / A;
}

static float glacian_drive_clip_sample(float u, float k, float g_comp)
{
    float y;
    if (u > 0.0f) {
        y = (1.0f - expf(-k * u)) * 0.15f;
    } else {
        y = -(1.0f - expf(k * u)) * 0.15f;
    }
    return y * g_comp;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Glacian_Drive_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = kGlacianDrivePow3_5[knob[0]];
    s_pres_cur = pow2[knob[1]];
    s_master_cur = (float)knob[2] * kGlacianDriveInv255;
    s_bass_cur = pow3[knob[3]];
    s_mid_cur = (float)knob[4] * kGlacianDriveInv255;
    s_treb_cur = pow3[knob[5]];
    s_bright_switch = 0.0f;

    s_clip_cur = 0.0f;
    s_clip_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_pre3_x, 0, sizeof(s_pre3_x));
    memset(s_pre3_y, 0, sizeof(s_pre3_y));
    memset(s_pre4_x, 0, sizeof(s_pre4_x));
    memset(s_pre4_y, 0, sizeof(s_pre4_y));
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
    memset(s_env_x, 0, sizeof(s_env_x));
    memset(s_env_y, 0, sizeof(s_env_y));
    memset(s_aa_y, 0, sizeof(s_aa_y));

    /* Fixed Pre-EQ 1 & Pre-EQ 2 biquads (a0 = 1) */
    s_pre1_b[0] = 7.673871f;
    s_pre1_b[1] = -8.255765f;
    s_pre1_b[2] = 0.7065004f;
    s_pre1_a[0] = -1.130622f;
    s_pre1_a[1] = 0.1543916f;

    s_pre2_b[0] = 8.255765f;
    s_pre2_b[1] = 4.35471f;
    s_pre2_b[2] = 9.8e-06f;
    s_pre2_a[0] = 0.4710495f;
    s_pre2_a[1] = 1.3e-05f;

    /* Gain-dependent 2nd-order voicing filter */
    glacian_drive_update_drive(s_gain_cur);

    /* Fixed 3 kHz RBJ 2nd-order Butterworth LPF (w0 = 0.4274276 rad, 2Q = 1.414) */
    const float w0 = 0.4274276f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);
    s_pre3_b[0] = (1.0f - cos_w0) * 0.5f;
    s_pre3_b[1] = 1.0f - cos_w0;
    s_pre3_b[2] = s_pre3_b[0];
    s_pre3_a[0] = 1.0f + alpha;
    s_pre3_a[1] = -2.0f * cos_w0;
    s_pre3_a[2] = 1.0f - alpha;

    /* Fixed Pre-EQ 4 biquad before clipper (a0 = 1) */
    s_pre4_b[0] = 28.66038f;
    s_pre4_b[1] = -50.77085f;
    s_pre4_b[2] = 22.1123f;
    s_pre4_a[0] = -1.736691f;
    s_pre4_a[1] = 0.7443767f;

    glacian_drive_update_tonestack();
    glacian_drive_update_presence(s_pres_cur);

    /* Three fixed post-EQ voicing biquads (a0 = 1) */
    s_post1_b[0] = 0.6662471f;
    s_post1_b[1] = -1.29433f;
    s_post1_b[2] = 0.6283482f;
    s_post1_a[0] = -1.986311f;
    s_post1_a[1] = 0.9865563f;

    s_post2_b[0] = 1.29433f;
    s_post2_b[1] = -0.0134542f;
    s_post2_b[2] = 3.88e-05f;
    s_post2_a[0] = -1.197112f;
    s_post2_a[1] = 0.2672422f;

    s_post3_b[0] = 1.174185f;
    s_post3_b[1] = -1.29433f;
    s_post3_b[2] = 0.144709f;
    s_post3_a[0] = -0.028996f;
    s_post3_a[1] = 0.0007891f;

    /* Critically-damped 2nd-order 50 ms envelope LPF (a = exp(-log(9) / 2205)) */
    float env_p = (float)exp(-log(9.0) / 2205.0);
    float env_g = 1.0f - env_p;
    s_env_b[0] = env_g * env_g;
    s_env_b[1] = 0.0f;
    s_env_b[2] = 0.0f;
    s_env_a[0] = -2.0f * env_p;
    s_env_a[1] = env_p * env_p;
}

void Glacian_Drive_process(float *data,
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

    s_gain_target = kGlacianDrivePow3_5[knob[0]];
    s_pres_target = pow2[knob[1]];
    s_master_target = (float)knob[2] * kGlacianDriveInv255;
    s_bass_target = pow3[knob[3]];
    s_mid_target = (float)knob[4] * kGlacianDriveInv255;
    s_treb_target = pow3[knob[5]];
    s_bright_switch = 0.0f;

    if (frameSize == 0) {
        return;
    }

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur = glacian_drive_slew(s_gain_cur, s_gain_target);
        s_master_cur = glacian_drive_slew(s_master_cur, s_master_target);
        s_bass_cur = glacian_drive_slew(s_bass_cur, s_bass_target);
        s_mid_cur = glacian_drive_slew(s_mid_cur, s_mid_target);
        s_treb_cur = glacian_drive_slew(s_treb_cur, s_treb_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != s_gain_target) {
            glacian_drive_update_drive(s_gain_cur);
        }

        if (s_treb_cur != s_treb_target ||
            s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target) {
            glacian_drive_update_tonestack();
        }

        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            glacian_drive_update_presence(s_pres_cur);
        }

        /* Stage 1: Input scaling (1.1x) and pre-clipping EQ / Gain voicing chain */
        float y = data[i] * 1.1f;
        y = glacian_drive_biquad_norm(y, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        y = glacian_drive_biquad_norm(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
        y = glacian_drive_biquad_unnorm(y, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
        y = glacian_drive_biquad_unnorm(y, s_pre3_b, s_pre3_a, s_pre3_x, s_pre3_y);
        y = glacian_drive_biquad_norm(y, s_pre4_b, s_pre4_a, s_pre4_x, s_pre4_y);

        /* Stage 2: 50 ms envelope follower driving dynamic sag & 4x oversampled expf clipper */
        float clip_in = y * 0.25f;
        float env = glacian_drive_biquad_norm(fabsf(clip_in), s_env_b, s_env_a, s_env_x, s_env_y);

        s_clip_cur = clip_in;
        float k = 1.5f + env * 1.7f;
        float g_comp = 1.0f / (1.0f + k * 3.0f);
        if (g_comp < 0.15f) {
            g_comp = 0.15f;
        }

        float step = (clip_in - s_clip_prev) / 3.0f;
        float ws0 = glacian_drive_clip_sample(s_clip_prev, k, g_comp);
        float ws1 = glacian_drive_clip_sample(s_clip_prev + step, k, g_comp);
        float ws2 = glacian_drive_clip_sample(s_clip_prev + step * 2.0f, k, g_comp);
        float ws3 = glacian_drive_clip_sample(s_clip_prev + step * 3.0f, k, g_comp);

        /* 40-tap FIR decimation (coeffAntiAliasing4x15k) */
        memmove(&s_aa_y[4], &s_aa_y[0], 36 * sizeof(float));
        s_aa_y[3] = ws0;
        s_aa_y[2] = ws1;
        s_aa_y[1] = ws2;
        s_aa_y[0] = ws3;

        float dec = 0.0f;
        for (int n = 39; n >= 0; n--) {
            dec += coeffAntiAliasing4x15k[n] * s_aa_y[n];
        }
        s_clip_prev = s_clip_cur;

        /* Stage 3: 3rd-order interactive Bass/Middle/Treble Tone Stack */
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

        /* Stage 4: Master volume (45.0 * Master), 9 kHz Presence EQ, 3 post-EQ biquads, 2.0x gain */
        float out = tone_y * 45.0f * s_master_cur;
        out = glacian_drive_biquad_unnorm(out, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
        out = glacian_drive_biquad_norm(out, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        out = glacian_drive_biquad_norm(out, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        out = glacian_drive_biquad_norm(out, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        out *= 2.0f;

        data[i] = out;
        data[i + 1] = out;
    }
}
