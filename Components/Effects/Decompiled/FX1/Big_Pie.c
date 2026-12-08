/*
 * Decompiled Ampero Mini DSP Effect: Big Pie (internal: BigPie)
 * Primary slot: FX1[25] (5204 bytes) | Also in: FX2_DRV[4]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Big_Pie_init @ 0x00023A85, Big_Pie_process @ 0x00023BA5
 *
 * Knobs (3):
 *   knob[0] = Sustain (0..255 -> 64-entry pre-gain LUT + Sustain-morph waveshaper blend)
 *   knob[1] = Tone    (0..255 -> 64-entry 2nd-order Tone biquad numerator LUT)
 *   knob[2] = Volume  (0..255 -> 0..1 linear, ramped +-0.005/frame)
 *
 * Architecture (Electro-Harmonix Big Muff Pi-style dual-stage fuzz/distortion):
 *   Mono-in (L) -> Fixed Pre-EQ Biquad 1 (bandpass/HP emphasis)
 *   -> Sustain-scaled 1st-order DC/sub-bass HPF (a1 = -0.9997773f)
 *   -> Fixed Pre-EQ Biquad 2 -> 4x Oversampled Dual-Curve Transistor Clipper 1
 *   + 40-tap 15 kHz AA FIR -> Fixed Inter-Stage Biquad 3
 *   -> 4x Oversampled Dual-Curve Transistor Clipper 2 + 40-tap 15 kHz AA FIR
 *   -> Tone Biquad 4 (64-step LUT numerator, fixed denominator)
 *   -> * Volume -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Plugin-Local RODATA Tables (Original addresses in ITCM @ 0x00023800)
 * ============================================================================ */

/* PLUGIN+0xFE8: 1st-order HPF feedback coefficient */
static const float s_hpf_a1 = -0.99977726f;

/* PLUGIN+0xFEC..0xFF0: Tone biquad (Stage 7) denominator coefficients (a0 = 1) */
static const float s_bq4_a[2] = { -1.6049891f, 0.63677901f };

/* PLUGIN+0xFF4: 64-step Sustain gain LUT indexed by (knob[0] >> 2) */
static const float s_sustain_table[64] = {
    0.017680001f, 0.017805001f, 0.018191f,    0.018849f,
    0.019793f,    0.021038f,    0.022599f,    0.024491001f,
    0.026732f,    0.029339001f, 0.032329001f, 0.035721999f,
    0.039538f,    0.043795999f, 0.048519f,    0.053727001f,
    0.059443999f, 0.065692f,    0.072497003f, 0.079882003f,
    0.087874003f, 0.096499003f, 0.105784f,    0.115756f,
    0.12644599f,  0.13788f,     0.15009101f,  0.163109f,
    0.176965f,    0.19169199f,  0.207323f,    0.223891f,
    0.241432f,    0.25998101f,  0.27957401f,  0.30024701f,
    0.32203799f,  0.34498599f,  0.36912999f,  0.39450899f,
    0.42116401f,  0.449137f,    0.47847f,     0.50920397f,
    0.54138499f,  0.57505602f,  0.61026299f,  0.64705098f,
    0.68546599f,  0.72555703f,  0.76736999f,  0.810956f,
    0.85636401f,  0.90364301f,  0.95284498f,  1.004022f,
    1.057227f,    1.112512f,    1.1699311f,   1.22954f,
    1.2913949f,   1.3555501f,   1.4220639f,   1.490995f
};

/* PLUGIN+0x10F4: 64-step Tone biquad numerator LUT { b0, b1, b2 } indexed by (knob[1] >> 2) */
static const float s_tone_bq_table[64][3] = {
    { 0.065738f,   -0.0028520001f, -0.036173001f },
    { 0.078387f,   -0.028496999f,  -0.023523999f },
    { 0.091035999f,-0.054141f,     -0.010875f },
    { 0.103684f,   -0.079786003f,   0.001774f },
    { 0.116333f,   -0.10543f,       0.014422f },
    { 0.12898199f, -0.13107499f,    0.027070999f },
    { 0.14163101f, -0.156719f,      0.039719999f },
    { 0.15428001f, -0.182364f,      0.052368999f },
    { 0.16692799f, -0.20800801f,    0.065017f },
    { 0.17957699f, -0.23365299f,    0.077666f },
    { 0.19222599f, -0.25929701f,    0.090314999f },
    { 0.20487501f, -0.284942f,      0.102964f },
    { 0.21752401f, -0.31058601f,    0.115613f },
    { 0.23017199f, -0.33623099f,    0.128261f },
    { 0.24282099f, -0.361875f,      0.14091f },
    { 0.25547001f, -0.38751999f,    0.153559f },
    { 0.26811901f, -0.41316399f,    0.166208f },
    { 0.28076699f, -0.43880901f,    0.178857f },
    { 0.29341599f, -0.46445301f,    0.191505f },
    { 0.30606499f, -0.490098f,      0.204154f },
    { 0.31871399f, -0.515742f,      0.216803f },
    { 0.33136299f, -0.54138702f,    0.229452f },
    { 0.34401101f, -0.56703103f,    0.242101f },
    { 0.35666001f, -0.59267598f,    0.254749f },
    { 0.36930901f, -0.61831999f,    0.267398f },
    { 0.38195801f, -0.64396501f,    0.280047f },
    { 0.39460701f, -0.66960901f,    0.292696f },
    { 0.40725499f, -0.69525403f,    0.30534399f },
    { 0.41990399f, -0.72089797f,    0.31799299f },
    { 0.43255299f, -0.74654299f,    0.33064201f },
    { 0.44520199f, -0.77218699f,    0.34329101f },
    { 0.45785001f, -0.79783201f,    0.35594001f },
    { 0.47049901f, -0.82347602f,    0.368588f },
    { 0.48314801f, -0.84912097f,    0.381237f },
    { 0.49579701f, -0.87476498f,    0.393886f },
    { 0.50844598f, -0.90041f,       0.406535f },
    { 0.52109402f, -0.926054f,      0.419184f },
    { 0.53374302f, -0.95169902f,    0.43183199f },
    { 0.54639202f, -0.97734302f,    0.44448099f },
    { 0.55904102f, -1.002988f,      0.45713001f },
    { 0.57169002f, -1.028632f,      0.46977901f },
    { 0.58433801f, -1.0542769f,     0.482427f },
    { 0.59698701f, -1.079921f,      0.495076f },
    { 0.60963601f, -1.105566f,      0.507725f },
    { 0.62228501f, -1.13121f,       0.520374f },
    { 0.63493299f, -1.156855f,      0.533023f },
    { 0.64758199f, -1.1824991f,     0.54567099f },
    { 0.66023099f, -1.2081439f,     0.55831999f },
    { 0.67287999f, -1.233788f,      0.57096899f },
    { 0.68552899f, -1.259433f,      0.58361799f },
    { 0.69817698f, -1.285077f,      0.59626698f },
    { 0.71082598f, -1.310722f,      0.60891497f },
    { 0.72347498f, -1.3363661f,     0.62156397f },
    { 0.73612398f, -1.362011f,      0.63421297f },
    { 0.74877298f, -1.387655f,      0.64686197f },
    { 0.76142102f, -1.4133f,        0.65951002f },
    { 0.77407002f, -1.438944f,      0.67215902f },
    { 0.78671902f, -1.464589f,      0.68480802f },
    { 0.79936802f, -1.4902329f,     0.69745702f },
    { 0.81201601f, -1.515878f,      0.71010602f },
    { 0.82466501f, -1.541522f,      0.722754f },
    { 0.83731401f, -1.567167f,      0.735403f },
    { 0.84996301f, -1.592811f,      0.748052f },
    { 0.86261201f, -1.618456f,      0.760701f }
};

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* Oversampling & volume state (FX1_RAM+0x00..+0x24) */
static float s_os1_x_cur;       /* +0x00 */
static float s_os1_x_prev;      /* +0x04 */
static float s_bq3_y_last;      /* +0x08 */
static float s_os2_x_prev;      /* +0x0C */
static float s_vol_cur;         /* +0x24 */

/* Filter coefficients (FX1_RAM+0x28..+0x3C) */
static float s_bq1_a[2];        /* +0x28..+0x2C: { -1.8669f, 0.8672f } */
static float s_hpf_b[2];        /* +0x30..+0x34: { sustain_gain, -sustain_gain } */
static float s_bq2_a[2];        /* +0x38..+0x3C: { -1.7147f, 0.7149f } */

/* Stage 1: Fixed input biquad 1 (FX1_RAM+0x40..+0x60) */
static float s_bq1_b[3];        /* +0x40..+0x48: { -0.5437f, 0.0f, 0.5437f } */
static float s_bq1_y[3];        /* +0x4C..+0x54 */
static float s_bq1_x[3];        /* +0x58..+0x60 */

/* Stage 2: Sustain-scaled 1st-order HPF (FX1_RAM+0x64..+0x74) */
static float s_hpf_y[2];        /* +0x64..+0x68 */
static float s_hpf_x[2];        /* +0x70..+0x74 */

/* Stage 3: Fixed pre-clip biquad 2 (FX1_RAM+0x7C..+0x9C) */
static float s_bq2_b[3];        /* +0x7C..+0x84: { -1.8678f, 0.0f, 1.8678f } */
static float s_bq2_x[3];        /* +0x88..+0x90 */
static float s_bq2_y[3];        /* +0x94..+0x9C */

/* Stage 5: Fixed inter-stage biquad 3 (shares s_bq2_b / s_bq2_a, FX1_RAM+0xA0..+0xB4) */
static float s_bq3_x[3];        /* +0xA0..+0xA8 */
static float s_bq3_y[3];        /* +0xAC..+0xB4 */

/* Stage 7: Tone biquad 4 (FX1_RAM+0xB8..+0xCC) */
static float s_bq4_y[3];        /* +0xB8..+0xC0 */
static float s_bq4_x[3];        /* +0xC4..+0xCC */

/* Stages 4 & 6: 40-tap anti-aliasing FIR delay lines (FX1_RAM+0xD0..+0x20F) */
static float s_aa1_buf[40];     /* +0xD0 (160 bytes) */
static float s_aa2_buf[40];     /* +0x170 (160 bytes) */

/* ============================================================================
 * Internal DSP Helpers
 * ============================================================================ */

static float ramp_param(float cur, float target, float step)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += step;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= step;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

static float biquad_df1(float x0, const float b[3], const float a[2],
                        float x[3], float y[3])
{
    x[0] = x0;
    float y0 = b[0] * x0 + b[1] * x[1] + b[2] * x[2]
               - a[0] * y[1] - a[1] * y[2];
    y[0] = y0;
    x[2] = x[1];
    x[1] = x0;
    y[2] = y[1];
    y[1] = y0;
    return y0;
}

/* 6-segment piecewise rational waveshaper morphing between curves c0 and c1 */
static float waveshape_bigpie(float u, float blend)
{
    float c0, c1;

    if (u < -4.0f) {
        float a = -u;
        float t1 = a * 0.01f;
        float t2 = a / (a + 20.0f);
        c1 = -(0.92866f + 0.24912f * t1 - 0.066952f * t1 * t1
               + 0.5088f * t2) + 0.35034f * t2 * t2;
        c0 = -(0.6172f + 0.19427f * t1 - 0.062215f * t1 * t1
               + 0.4787f * t2) + 0.31759f * t2 * t2;
    } else if (u < -0.6f) {
        float a = -u;
        float t1 = a * 0.0625f;
        float t2 = (a + 1.0f) / (a * 10.0f);
        c1 = -(0.72877f + 0.84431f * t1 - 1.0797f * t1 * t1
               + 2.5778f * t2) + 12.0137f * t2 * t2;
        c0 = -(0.46524f + 0.7399f * t1 - 0.50744f * t1 * t1
               - 1.0627f * t2) + 0.07924f * t2 * t2;
    } else if (u < 0.0f) {
        float a = -u;
        float t2 = a / (1.0f + 2.0f * a);
        c1 = -(1.7583f * a - 0.42555f * a * a - 0.73212f * t2)
             + 1.481f * t2 * t2;
        c0 = -(2.5806f * a - 1.5563f * a * a - 1.6452f * t2)
             + 0.96583f * t2 * t2;
    } else if (u <= 0.45f) {
        float t2 = u / (1.0f + 2.0f * u);
        c1 = 1.9724f * u - 0.59242f * u * u - 0.95371f * t2 - 1.6991f * t2 * t2;
        c0 = 7.2213f * u - 4.4974f * u * u - 6.196f * t2 - 8.8326f * t2 * t2;
    } else if (u < 5.0f) {
        float t1 = u * 0.0625f;
        float t2 = (u + 1.0f) / (u * 10.0f);
        c1 = 0.56178f + 0.57267f * t1 - 0.69257f * t1 * t1
             + 1.3763f * t2 - 5.5328f * t2 * t2;
        c0 = 0.56035f + 0.28434f * t1 - 0.27776f * t1 * t1
             - 0.52409f * t2 - 0.22476f * t2 * t2;
    } else {
        float t1 = u * 0.01f;
        float t2 = u / (u + 20.0f);
        c1 = 0.70332f + 0.14893f * t1 - 0.032962f * t1 * t1
             + 0.28615f * t2 - 0.17428f * t2 * t2;
        c0 = 0.50426f + 0.10363f * t1 - 0.031526f * t1 * t1
             + 0.2763f * t2 - 0.16398f * t2 * t2;
    }

    return (1.0f - blend) * c0 + blend * c1;
}

static float oversample_4x_bigpie(float x_cur, float *x_prev, float blend,
                                  float aa_buf[40])
{
    float x0 = *x_prev;
    float dx = (x_cur - x0) / 3.0f;
    float u[4] = { x0, x0 + dx, x0 + dx * 2.0f, x0 + dx * 3.0f };
    float c[4];

    for (int j = 0; j < 4; j++) {
        c[j] = waveshape_bigpie(u[j], blend);
    }

    memmove(&aa_buf[4], &aa_buf[0], 36 * sizeof(float));
    aa_buf[3] = c[0];
    aa_buf[2] = c[1];
    aa_buf[1] = c[2];
    aa_buf[0] = c[3];

    float acc = 0.0f;
    for (int k = 39; k >= 0; k--) {
        acc += coeffAntiAliasing4x15k[k] * aa_buf[k];
    }

    *x_prev = x_cur;
    return acc;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Big_Pie_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)knob;
    (void)tapTempo;

    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;
    s_bq3_y_last = 0.0f;
    s_os2_x_prev = 0.0f;
    s_vol_cur    = 0.0f;

    memset(s_bq1_y, 0, sizeof(s_bq1_y));
    memset(s_bq1_x, 0, sizeof(s_bq1_x));
    memset(s_hpf_y, 0, sizeof(s_hpf_y));
    memset(s_hpf_x, 0, sizeof(s_hpf_x));
    memset(s_bq2_x, 0, sizeof(s_bq2_x));
    memset(s_bq2_y, 0, sizeof(s_bq2_y));
    memset(s_bq3_x, 0, sizeof(s_bq3_x));
    memset(s_bq3_y, 0, sizeof(s_bq3_y));
    memset(s_bq4_y, 0, sizeof(s_bq4_y));
    memset(s_bq4_x, 0, sizeof(s_bq4_x));
    memset(s_aa1_buf, 0, sizeof(s_aa1_buf));
    memset(s_aa2_buf, 0, sizeof(s_aa2_buf));

    s_bq1_b[0] = -0.5437f;
    s_bq1_b[1] =  0.0f;
    s_bq1_b[2] =  0.5437f;
    s_bq1_a[0] = -1.8669f;
    s_bq1_a[1] =  0.8672f;

    s_bq2_b[0] = -1.8678f;
    s_bq2_b[1] =  0.0f;
    s_bq2_b[2] =  1.8678f;
    s_bq2_a[0] = -1.7147f;
    s_bq2_a[1] =  0.7149f;
}

void Big_Pie_process(float *data,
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

    /* Scale knobs once per frame */
    float sustain    = (float)(int32_t)knob[0] * 0.003921569f;
    float vol_target = (float)knob[2] * 0.003921569f;

    uint32_t sus_idx  = (knob[0] >> 2) & 63u;
    uint32_t tone_idx = (knob[1] >> 2) & 63u;

    s_hpf_b[0] =  s_sustain_table[sus_idx];
    s_hpf_b[1] = -s_hpf_b[0];

    float inv   = 1.0f / (1.0f + 10.0f * sustain);
    float blend = 0.34377f
                  - 0.54302f  * sustain
                  + 0.186192f * sustain * sustain
                  + 0.092401f * inv
                  + 0.56383f  * inv * inv;

    s_vol_cur = ramp_param(s_vol_cur, vol_target, 0.005f);

    if ((int16_t)frameSize <= 0) {
        return;
    }

    const float *tone_b = s_tone_bq_table[tone_idx];

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        /* Stage 1: Fixed pre-EQ biquad 1 */
        float y1 = biquad_df1(x_in, s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);

        /* Stage 2: Sustain-scaled 1st-order HPF */
        s_hpf_x[0] = y1;
        float y2 = s_hpf_b[0] * y1 + s_hpf_b[1] * s_hpf_x[1]
                   - s_hpf_a1 * s_hpf_y[1];
        s_hpf_y[0] = y2;
        s_hpf_x[1] = y1;
        s_hpf_y[1] = y2;

        /* Stage 3: Fixed pre-clip biquad 2 */
        float y3 = biquad_df1(y2, s_bq2_b, s_bq2_a, s_bq2_x, s_bq2_y);
        s_os1_x_cur = y3;

        /* Stage 4: 4x oversampled waveshaper 1 + 40-tap AA FIR */
        float y4 = oversample_4x_bigpie(y3, &s_os1_x_prev, blend, s_aa1_buf);

        /* Stage 5: Fixed inter-stage biquad 3 (same coefficients as bq2) */
        float y5 = biquad_df1(y4, s_bq2_b, s_bq2_a, s_bq3_x, s_bq3_y);
        s_bq3_y_last = y5;

        /* Stage 6: 4x oversampled waveshaper 2 + 40-tap AA FIR */
        float y6 = oversample_4x_bigpie(y5, &s_os2_x_prev, blend, s_aa2_buf);

        /* Stage 7: Tone biquad 4 */
        float y7 = biquad_df1(y6, tone_b, s_bq4_a, s_bq4_x, s_bq4_y);

        /* Stage 8: Output Volume, dual-mono write */
        float out = y7 * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
