/*
 * Decompiled Ampero Mini DSP Effect: Marshell 50 (internal: Marshell50)
 * Primary slot: AMP[17] (11560 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Marshell_50_init @ 0x00030F99, Marshell_50_process @ 0x00031425
 *
 * Knobs (6):
 *   knob[0] = Volume   (0..255 -> pow3[knob[0]], slewed +/-0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow2[knob[1]])
 *   knob[2] = Output   (0..255 -> 0..1 linear, slewed +/-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow2[knob[3]])
 *   knob[4] = Middle   (0..255 -> 0..1 linear, slewed +/-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> 0..1 linear, slewed +/-0.0001/sample)
 *
 * Architecture (Marshall 50W JMP / JCM50-style single-channel amp):
 *   Mono-in (L) -> 2 fixed pre-emphasis biquads (* 0.15)
 *   -> Volume-scaled 1st-order coupling HPF -> Pre-clip unnormalized biquad
 *   -> 4x linear-interpolated OS exponential tube clipper 1 (+50/-50, k=0.3)
 *      + 40-tap 15 kHz AA FIR * 0.02
 *   -> 3rd-order Bass/Middle/Treble Marshall tone stack IIR
 *   -> 4x linear-interpolated OS soft clipper 2 (+2.0/-2.0, 1-(1-25|u|/1024)^1024)
 *      + 40-tap 15 kHz AA FIR
 *   -> Presence peaking EQ biquad -> 6 fixed post-power-amp shaping biquads
 *   -> * 0.8 * Output -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 924 bytes)
 * ============================================================================ */

/* Volume 1st-order filter feedback coefficient (AMP_RAM+0x00) */
static float s_vol_a;            /* +0x00: -0.9989698f */

/* 4x oversampler input histories (AMP_RAM+0x04..+0x10) */
static float s_os1_x_cur;        /* +0x04 */
static float s_os1_x_prev;       /* +0x08 */
static float s_os2_x_cur;        /* +0x0C */
static float s_os2_x_prev;       /* +0x10 */

/* Parameters (AMP_RAM+0x14..+0x40) */
static float s_vol_target;       /* +0x14: pow3[knob[0]] */
static float s_vol_cur;          /* +0x18 (slewed +/-0.0001f/sample) */
static float s_bass_target;      /* +0x1C: pow2[knob[3]] */
static float s_bass_cur;         /* +0x20 */
static float s_mid_target;       /* +0x24: knob[4] * d255 */
static float s_mid_cur;          /* +0x28 (slewed +/-0.0001f/sample) */
static float s_treble_target;    /* +0x2C: knob[5] * d255 */
static float s_treble_cur;       /* +0x30 (slewed +/-0.0001f/sample) */
static float s_pres_target;      /* +0x34: pow2[knob[1]] */
static float s_pres_cur;         /* +0x38 */
static float s_out_target;       /* +0x3C: knob[2] * d255 */
static float s_out_cur;          /* +0x40 (slewed +/-0.0001f/sample) */

/* Normalized biquad denominator coefficients (a1, a2) & Volume 1st-order stage (AMP_RAM+0x44..+0x98) */
static float s_pre_bq1_a[2];     /* +0x44..+0x48 */
static float s_pre_bq2_a[2];     /* +0x4C..+0x50 */
static float s_vol_b[2];         /* +0x54..+0x58 */
static float s_vol_x[2];         /* +0x5C..+0x60 */
static float s_vol_y[2];         /* +0x64..+0x68 */
static float s_post_bq1_a[2];    /* +0x6C..+0x70 */
static float s_post_bq2_a[2];    /* +0x74..+0x78 */
static float s_post_bq3_a[2];    /* +0x7C..+0x80 */
static float s_post_bq4_a[2];    /* +0x84..+0x88 */
static float s_post_bq5_a[2];    /* +0x8C..+0x90 */
static float s_post_bq6_a[2];    /* +0x94..+0x98 */

/* Pre-emphasis biquads (AMP_RAM+0x9C..+0xE0) */
static float s_pre_bq1_b[3];     /* +0x9C..+0xA4 */
static float s_pre_bq1_x[3];     /* +0xA8..+0xB0 */
static float s_pre_bq1_y[3];     /* +0xB4..+0xBC */

static float s_pre_bq2_b[3];     /* +0xC0..+0xC8 */
static float s_pre_bq2_x[3];     /* +0xCC..+0xD4 */
static float s_pre_bq2_y[3];     /* +0xD8..+0xE0 */

/* Pre-clip unnormalized RBJ LPF biquad (AMP_RAM+0xE4..+0x110) */
static float s_pre_lpf_b[3];     /* +0xE4..+0xEC (initialized at 1.5 kHz, unused by process) */
static float s_pre_lpf_a[3];     /* +0xF0..+0xF8 */
static float s_pre_lpf_x[3];     /* +0xFC..+0x104 */
static float s_pre_lpf_y[3];     /* +0x108..+0x110 */

/* 3rd-order Bass/Middle/Treble tone stack IIR (AMP_RAM+0x114..+0x150) */
static float s_tone_b[4];        /* +0x114..+0x120 */
static float s_tone_a[4];        /* +0x124..+0x130 */
static float s_tone_x[4];        /* +0x134..+0x140 */
static float s_tone_y[4];        /* +0x144..+0x150 */

/* Presence peaking EQ biquad (unnormalized) (AMP_RAM+0x154..+0x180) */
static float s_pres_bq_b[3];     /* +0x154..+0x15C */
static float s_pres_bq_a[3];     /* +0x160..+0x168 */
static float s_pres_bq_x[3];     /* +0x16C..+0x174 */
static float s_pres_bq_y[3];     /* +0x178..+0x180 */

/* Post-power-amp fixed shaping biquads (AMP_RAM+0x184..+0x258) */
static float s_post_bq1_b[3];    /* +0x184..+0x18C */
static float s_post_bq1_x[3];    /* +0x190..+0x198 */
static float s_post_bq1_y[3];    /* +0x19C..+0x1A4 */

static float s_post_bq2_b[3];    /* +0x1A8..+0x1B0 */
static float s_post_bq2_x[3];    /* +0x1B4..+0x1BC */
static float s_post_bq2_y[3];    /* +0x1C0..+0x1C8 */

static float s_post_bq3_b[3];    /* +0x1CC..+0x1D4 */
static float s_post_bq3_x[3];    /* +0x1D8..+0x1E0 */
static float s_post_bq3_y[3];    /* +0x1E4..+0x1EC */

static float s_post_bq4_b[3];    /* +0x1F0..+0x1F8 */
static float s_post_bq4_x[3];    /* +0x1FC..+0x204 */
static float s_post_bq4_y[3];    /* +0x208..+0x210 */

static float s_post_bq5_b[3];    /* +0x214..+0x21C */
static float s_post_bq5_x[3];    /* +0x220..+0x228 */
static float s_post_bq5_y[3];    /* +0x22C..+0x234 */

static float s_post_bq6_b[3];    /* +0x238..+0x240 */
static float s_post_bq6_x[3];    /* +0x244..+0x24C */
static float s_post_bq6_y[3];    /* +0x250..+0x258 */

/* 40-tap anti-aliasing FIR delay lines (AMP_RAM+0x25C..+0x39B) */
static float s_aa1_buf[40];      /* +0x25C (160 bytes) */
static float s_aa2_buf[40];      /* +0x2FC (160 bytes) */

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

static float biquad_df1_norm(float x,
                             const float b[3],
                             const float a[2],
                             float x_hist[3],
                             float y_hist[3])
{
    x_hist[0] = x;
    float y = b[0] * x
              + b[1] * x_hist[1]
              + b[2] * x_hist[2]
              - a[0] * y_hist[1]
              - a[1] * y_hist[2];
    y_hist[0] = y;
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float biquad_df1_unnorm(float x,
                                const float b[3],
                                const float a[3],
                                float x_hist[3],
                                float y_hist[3])
{
    x_hist[0] = x;
    float y = (b[0] * x
               + b[1] * x_hist[1]
               + b[2] * x_hist[2]
               - a[1] * y_hist[1]
               - a[2] * y_hist[2]) / a[0];
    y_hist[0] = y;
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static void update_volume_filter(float vol)
{
    s_vol_b[0] =  0.9994849f * vol;
    s_vol_b[1] = -0.9994849f * vol;
    s_vol_a    = -0.9989698f;
}

/* Recomputes 3rd-order Bass/Middle/Treble tone stack IIR (matches sub_00031EE8) */
static void update_tone_stack(float B, float M, float T)
{
    float M2 = M * M;

    s_tone_b[0] = 0.02127887f * B + 0.02373404f * M + 0.02603876f * T
                  + 0.9322378f * B * M + B * T - 0.025f * M * T
                  - 0.02330595f * M2 + 0.0005319717f;

    s_tone_b[1] = 0.075f * M * T - 0.06653748f * M - 0.07602267f * T
                  - 2.647389f * B * M - 3.0f * B * T - 0.01820065f * B
                  + 0.06618473f * M2 - 0.0004550163f;

    s_tone_b[2] = 0.06202353f * M - 0.02127887f * B + 0.07396124f * T
                  + 2.498065f * B * M + 3.0f * B * T - 0.075f * M * T
                  - 0.06245163f * M2 - 0.0005319717f;

    s_tone_b[3] = 0.01820065f * B - 0.01922009f * M - 0.02397733f * T
                  - 0.7829137f * B * M - B * T + 0.025f * M * T
                  + 0.01957284f * M2 + 0.0004550163f;

    s_tone_a[0] =  1.117771f * B - 0.003678272f * M + 0.9322378f * B * M
                  - 0.02330595f * M2 + 0.02908328f;

    s_tone_a[1] =  0.01087483f * M - 3.114693f * B - 2.647389f * B * M
                  + 0.06618473f * M2 - 0.07878821f;

    s_tone_a[2] =  2.882229f * B - 0.01056415f * M + 2.498065f * B * M
                  - 0.06245163f * M2 + 0.07091983f;

    s_tone_a[3] =  0.003367595f * M - 0.8853068f * B - 0.7829137f * B * M
                  + 0.01957284f * M2 - 0.02120868f;
}

/* Recomputes Presence peaking EQ biquad (matches sub_00032134) */
static void update_presence_eq(float pres)
{
    const float w = 1.852186f;
    float A = powf(10.0f, (pres * 6.29f) / 40.0f);
    float sin_w = sinf(w);
    float cos_w = cosf(w);
    float alpha = sin_w / 0.652f;

    s_pres_bq_b[0] =  1.0f + alpha * A;
    s_pres_bq_b[1] = -2.0f * cos_w;
    s_pres_bq_b[2] =  1.0f - alpha * A;

    s_pres_bq_a[0] =  1.0f + alpha / A;
    s_pres_bq_a[1] = -2.0f * cos_w;
    s_pres_bq_a[2] =  1.0f - alpha / A;
}

static float clip_preamp_exp(float u)
{
    if (u >= 50.0f) {
        return 50.0f;
    }
    if (u <= -50.0f) {
        return -50.0f;
    }
    float a = (u < 0.0f) ? -u : u;
    if (u > 0.0f) {
        return (1.0f - expf(-0.3f * a)) * 50.0f;
    }
    return (1.0f - expf(-0.3f * a)) * -50.0f;
}

static float clip_poweramp_soft(float u)
{
    if (u >= 2.0f) {
        return 2.0f;
    }
    if (u <= -2.0f) {
        return -2.0f;
    }
    float a = (u < 0.0f) ? -u : u;
    float t = 1.0f - 25.0f * a * 0.0009765625f;
    for (int k = 0; k < 10; k++) {
        t *= t;
    }
    if (u > 0.0f) {
        return (1.0f - t) * 2.0f;
    }
    return (1.0f - t) * -2.0f;
}

static float decimate_4x_aa15k(float aa_buf[40], const float sub[4])
{
    memmove(&aa_buf[4], &aa_buf[0], 36 * sizeof(float));
    aa_buf[3] = sub[0];
    aa_buf[2] = sub[1];
    aa_buf[1] = sub[2];
    aa_buf[0] = sub[3];

    float acc = 0.0f;
    for (int k = 39; k >= 0; k--) {
        acc += coeffAntiAliasing4x15k[k] * aa_buf[k];
    }
    return acc;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Marshell_50_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    const float d255_val = 0.003921569f; /* PLUGIN+0x2A2C */

    s_vol_cur    = pow3[knob[0]];
    s_pres_cur   = pow2[knob[1]];
    s_out_cur    = (float)knob[2] * d255_val;
    s_bass_cur   = pow2[knob[3]];
    s_mid_cur    = (float)knob[4] * d255_val;
    s_treble_cur = (float)knob[5] * d255_val;

    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;
    s_os2_x_cur  = 0.0f;
    s_os2_x_prev = 0.0f;

    memset(s_pre_bq1_x, 0, sizeof(s_pre_bq1_x));
    memset(s_pre_bq1_y, 0, sizeof(s_pre_bq1_y));
    memset(s_pre_bq2_x, 0, sizeof(s_pre_bq2_x));
    memset(s_pre_bq2_y, 0, sizeof(s_pre_bq2_y));
    memset(s_vol_x, 0, sizeof(s_vol_x));
    memset(s_vol_y, 0, sizeof(s_vol_y));
    memset(s_pre_lpf_x, 0, sizeof(s_pre_lpf_x));
    memset(s_pre_lpf_y, 0, sizeof(s_pre_lpf_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_bq_x, 0, sizeof(s_pres_bq_x));
    memset(s_pres_bq_y, 0, sizeof(s_pres_bq_y));
    memset(s_post_bq1_x, 0, sizeof(s_post_bq1_x));
    memset(s_post_bq1_y, 0, sizeof(s_post_bq1_y));
    memset(s_post_bq2_x, 0, sizeof(s_post_bq2_x));
    memset(s_post_bq2_y, 0, sizeof(s_post_bq2_y));
    memset(s_post_bq3_x, 0, sizeof(s_post_bq3_x));
    memset(s_post_bq3_y, 0, sizeof(s_post_bq3_y));
    memset(s_post_bq4_x, 0, sizeof(s_post_bq4_x));
    memset(s_post_bq4_y, 0, sizeof(s_post_bq4_y));
    memset(s_post_bq5_x, 0, sizeof(s_post_bq5_x));
    memset(s_post_bq5_y, 0, sizeof(s_post_bq5_y));
    memset(s_post_bq6_x, 0, sizeof(s_post_bq6_x));
    memset(s_post_bq6_y, 0, sizeof(s_post_bq6_y));
    memset(s_aa1_buf, 0, sizeof(s_aa1_buf));
    memset(s_aa2_buf, 0, sizeof(s_aa2_buf));

    /* Fixed input pre-emphasis biquads */
    s_pre_bq1_b[0] =  19.1691f;
    s_pre_bq1_b[1] = -35.66908f;
    s_pre_bq1_b[2] =  16.50056f;
    s_pre_bq1_a[0] = -1.866086f;
    s_pre_bq1_a[1] =  0.8661647f;

    s_pre_bq2_b[0] =  35.66908f;
    s_pre_bq2_b[1] =  18.47732f;
    s_pre_bq2_b[2] =  0.0007657f;
    s_pre_bq2_a[0] = -0.0994939f;
    s_pre_bq2_a[1] =  5e-07f;

    update_volume_filter(s_vol_cur);

    /* Fixed pre-clip RBJ 2nd-order LPF (1500 Hz, Q = 1 / 1.414) */
    const float w_lpf = 0.2137138f;
    float alpha_lpf = sinf(w_lpf) / 1.414f;
    s_pre_lpf_b[0] = (1.0f - cosf(w_lpf)) * 0.5f;
    s_pre_lpf_b[1] =  1.0f - cosf(w_lpf);
    s_pre_lpf_b[2] =  s_pre_lpf_b[0];
    s_pre_lpf_a[0] =  1.0f + alpha_lpf;
    s_pre_lpf_a[1] = -2.0f * cosf(w_lpf);
    s_pre_lpf_a[2] =  1.0f - alpha_lpf;

    update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);
    update_presence_eq(s_pres_cur);

    /* Post-power-amp fixed shaping biquads */
    s_post_bq1_b[0] =  0.7842386f;
    s_post_bq1_b[1] = -1.228469f;
    s_post_bq1_b[2] =  0.4442597f;
    s_post_bq1_a[0] = -1.995556f;
    s_post_bq1_a[1] =  0.9958516f;

    s_post_bq2_b[0] =  0.6165967f;
    s_post_bq2_b[1] = -1.228469f;
    s_post_bq2_b[2] =  0.6120484f;
    s_post_bq2_a[0] = -1.443405f;
    s_post_bq2_a[1] =  0.4481079f;

    s_post_bq3_b[0] =  0.9167726f;
    s_post_bq3_b[1] = -1.228469f;
    s_post_bq3_b[2] =  0.3243508f;
    s_post_bq3_a[0] = -1.355995f;
    s_post_bq3_a[1] =  0.3614594f;

    s_post_bq4_b[0] =  1.228469f;
    s_post_bq4_b[1] = -0.1838129f;
    s_post_bq4_b[2] =  1.016758f;
    s_post_bq4_a[0] = -0.127902f;
    s_post_bq4_a[1] =  0.8375524f;

    s_post_bq5_b[0] =  0.8708184f;
    s_post_bq5_b[1] = -1.228469f;
    s_post_bq5_b[2] =  0.4889923f;
    s_post_bq5_a[0] =  1.068089f;
    s_post_bq5_a[1] =  0.4243044f;

    s_post_bq6_b[0] =  1.228469f;
    s_post_bq6_b[1] =  0.9576381f;
    s_post_bq6_b[2] =  0.0671688f;
    s_post_bq6_a[0] = -1.490216f;
    s_post_bq6_a[1] =  0.656683f;
}

void Marshell_50_process(float *data,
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

    const float d255_val = 0.003921569f; /* PLUGIN+0x2A2C */

    s_vol_target    = pow3[knob[0]];
    s_pres_target   = pow2[knob[1]];
    s_out_target    = (float)knob[2] * d255_val;
    s_bass_target   = pow2[knob[3]];
    s_mid_target    = (float)knob[4] * d255_val;
    s_treble_target = (float)knob[5] * d255_val;

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_vol_cur    = ramp_param(s_vol_cur,    s_vol_target,    0.0001f);
        s_out_cur    = ramp_param(s_out_cur,    s_out_target,    0.0001f);
        s_mid_cur    = ramp_param(s_mid_cur,    s_mid_target,    0.0001f);
        s_treble_cur = ramp_param(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_vol_cur != s_vol_target) {
            update_volume_filter(s_vol_cur);
        }
        if (s_treble_cur != s_treble_target ||
            s_bass_cur   != s_bass_target   ||
            s_mid_cur    != s_mid_target) {
            s_bass_cur = s_bass_target;
            update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            update_presence_eq(s_pres_cur);
        }

        /* Preamp input emphasis + 1st-order Volume coupling HPF */
        float y_p1 = biquad_df1_norm(x_in, s_pre_bq1_b, s_pre_bq1_a, s_pre_bq1_x, s_pre_bq1_y);
        float y_p2 = biquad_df1_norm(y_p1, s_pre_bq2_b, s_pre_bq2_a, s_pre_bq2_x, s_pre_bq2_y) * 0.15f;

        s_vol_x[0] = y_p2;
        float y_vol = s_vol_b[0] * y_p2
                      + s_vol_b[1] * s_vol_x[1]
                      - s_vol_a * s_vol_y[1];
        s_vol_y[0] = y_vol;
        s_vol_x[1] = y_p2;
        s_vol_y[1] = y_vol;

        /*
         * Original firmware passes s_pre_lpf_a for both numerator and denominator
         * coefficients (s_pre_lpf_b is initialized in init() but not referenced here).
         */
        float y_lpf = biquad_df1_unnorm(y_vol, s_pre_lpf_a, s_pre_lpf_a, s_pre_lpf_x, s_pre_lpf_y);

        /* 4x oversampled preamp tube clipper 1 */
        s_os1_x_cur = y_lpf;
        float sub1[4];
        float dx1 = (s_os1_x_cur - s_os1_x_prev) / 3.0f;
        for (int k = 0; k < 4; k++) {
            sub1[k] = clip_preamp_exp(s_os1_x_prev + dx1 * (float)k);
        }
        float y_clip1 = decimate_4x_aa15k(s_aa1_buf, sub1) * 0.02f;
        s_os1_x_prev = s_os1_x_cur;

        /* 3rd-order Bass/Middle/Treble tone stack */
        s_tone_x[0] = y_clip1;
        float y_tone = (s_tone_b[0] * y_clip1
                        + s_tone_b[1] * s_tone_x[1]
                        + s_tone_b[2] * s_tone_x[2]
                        + s_tone_b[3] * s_tone_x[3]
                        - s_tone_a[1] * s_tone_y[1]
                        - s_tone_a[2] * s_tone_y[2]
                        - s_tone_a[3] * s_tone_y[3]) / s_tone_a[0];
        s_tone_y[0] = y_tone;
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = y_clip1;
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = y_tone;

        /* 4x oversampled power-amp soft clipper 2 */
        s_os2_x_cur = y_tone;
        float sub2[4];
        float dx2 = (s_os2_x_cur - s_os2_x_prev) / 3.0f;
        for (int k = 0; k < 4; k++) {
            sub2[k] = clip_poweramp_soft(s_os2_x_prev + dx2 * (float)k);
        }
        float y_clip2 = decimate_4x_aa15k(s_aa2_buf, sub2);
        s_os2_x_prev = s_os2_x_cur;

        /* Presence peaking EQ + 6 post-power-amp shaping biquads */
        float y_pres = biquad_df1_unnorm(y_clip2, s_pres_bq_b, s_pres_bq_a, s_pres_bq_x, s_pres_bq_y);
        float y_q1   = biquad_df1_norm(y_pres, s_post_bq1_b, s_post_bq1_a, s_post_bq1_x, s_post_bq1_y);
        float y_q2   = biquad_df1_norm(y_q1,   s_post_bq2_b, s_post_bq2_a, s_post_bq2_x, s_post_bq2_y);
        float y_q3   = biquad_df1_norm(y_q2,   s_post_bq3_b, s_post_bq3_a, s_post_bq3_x, s_post_bq3_y);
        float y_q4   = biquad_df1_norm(y_q3,   s_post_bq4_b, s_post_bq4_a, s_post_bq4_x, s_post_bq4_y);
        float y_q5   = biquad_df1_norm(y_q4,   s_post_bq5_b, s_post_bq5_a, s_post_bq5_x, s_post_bq5_y);
        float y_q6   = biquad_df1_norm(y_q5,   s_post_bq6_b, s_post_bq6_a, s_post_bq6_x, s_post_bq6_y);

        float out = y_q6 * 0.8f * s_out_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
