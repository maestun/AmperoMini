/*
 * Decompiled Ampero Mini DSP Effect: Marshell 50+ / Marshell 50
 * (annotated ASM: Marshell 50+, internal: Marshell50Plus; also maps AMP[17] Marshell50)
 * Primary slot: AMP[18] (11776 bytes) | Related slot: AMP[17] (11560 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points (AMP[18]): Marshell_50_Plus_init @ 0x00030F99, Marshell_50_Plus_process @ 0x00031485
 *
 * Knobs (6):
 *   knob[0] = Volume   (0..255 -> pow3[knob[0]], ramped 0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow2[knob[1]])
 *   knob[2] = Output   (0..255 -> 0..1 linear, ramped 0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow2[knob[3]])
 *   knob[4] = Middle   (0..255 -> 0..1 linear, ramped 0.0001/sample)
 *   knob[5] = Treble   (0..255 -> 0..1 linear, ramped 0.0001/sample)
 *
 * Architecture (Marshall JMP 50 / JCM50-style single-channel hot-rodded Plexi):
 *   Mono-in (L) -> 2 fixed pre-emphasis biquads (* 0.15)
 *   -> Volume-scaled gain biquad -> 2 unnormalized pre-clip shaping biquads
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
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* 4x oversampler input histories (AMP_RAM+0x00..+0x0C) */
static float s_os1_x_cur;        /* +0x00 */
static float s_os1_x_prev;       /* +0x04 */
static float s_os2_x_cur;        /* +0x08 */
static float s_os2_x_prev;       /* +0x0C */

/* Parameters (AMP_RAM+0x10..+0x3C) */
static float s_vol_target;       /* +0x10: pow3[knob[0]] */
static float s_vol_cur;          /* +0x14 (slewed +/-0.0001f/sample) */
static float s_bass_target;      /* +0x18: pow2[knob[3]] */
static float s_bass_cur;         /* +0x1C */
static float s_mid_target;       /* +0x20: knob[4] * d255 */
static float s_mid_cur;          /* +0x24 (slewed +/-0.0001f/sample) */
static float s_treble_target;    /* +0x28: knob[5] * d255 */
static float s_treble_cur;       /* +0x2C (slewed +/-0.0001f/sample) */
static float s_pres_target;      /* +0x30: pow2[knob[1]] */
static float s_pres_cur;         /* +0x34 */
static float s_out_target;       /* +0x38: knob[2] * d255 */
static float s_out_cur;          /* +0x3C (slewed +/-0.0001f/sample) */

/* Normalized biquad denominator coefficients (a1, a2) (AMP_RAM+0x40..+0x84) */
static float s_pre_bq1_a[2];     /* +0x40..+0x44 */
static float s_pre_bq2_a[2];     /* +0x48..+0x4C */
static float s_pre_gain_a[2];    /* +0x50..+0x54 */
static float s_post_bq1_a[2];    /* +0x58..+0x5C */
static float s_post_bq2_a[2];    /* +0x60..+0x64 */
static float s_post_bq3_a[2];    /* +0x68..+0x6C */
static float s_post_bq4_a[2];    /* +0x70..+0x74 */
static float s_post_bq5_a[2];    /* +0x78..+0x7C */
static float s_post_bq6_a[2];    /* +0x80..+0x84 */

/* Pre-emphasis & gain-stage biquads (AMP_RAM+0x88..+0xF0) */
static float s_pre_bq1_b[3];     /* +0x88..+0x90 */
static float s_pre_bq1_x[3];     /* +0x94..+0x9C */
static float s_pre_bq1_y[3];     /* +0xA0..+0xA8 */

static float s_pre_bq2_b[3];     /* +0xAC..+0xB4 */
static float s_pre_bq2_x[3];     /* +0xB8..+0xC0 */
static float s_pre_bq2_y[3];     /* +0xC4..+0xCC */

static float s_pre_gain_b[3];    /* +0xD0..+0xD8 */
static float s_pre_gain_x[3];    /* +0xDC..+0xE4 */
static float s_pre_gain_y[3];    /* +0xE8..+0xF0 */

/* Unnormalized pre-clip shaping biquads (AMP_RAM+0xF4..+0x150) */
static float s_pre_bq4_b[3];     /* +0xF4..+0xFC */
static float s_pre_bq4_a[3];     /* +0x100..+0x108 */
static float s_pre_bq4_x[3];     /* +0x10C..+0x114 */
static float s_pre_bq4_y[3];     /* +0x118..+0x120 */

static float s_pre_bq5_b[3];     /* +0x124..+0x12C */
static float s_pre_bq5_a[3];     /* +0x130..+0x138 */
static float s_pre_bq5_x[3];     /* +0x13C..+0x144 */
static float s_pre_bq5_y[3];     /* +0x148..+0x150 */

/* 3rd-order Bass/Middle/Treble tone stack IIR (AMP_RAM+0x154..+0x190) */
static float s_tone_b[4];        /* +0x154..+0x160 */
static float s_tone_a[4];        /* +0x164..+0x170 */
static float s_tone_x[4];        /* +0x174..+0x180 */
static float s_tone_y[4];        /* +0x184..+0x190 */

/* Presence peaking EQ biquad (unnormalized) (AMP_RAM+0x194..+0x1C0) */
static float s_pres_bq_b[3];     /* +0x194..+0x19C */
static float s_pres_bq_a[3];     /* +0x1A0..+0x1A8 */
static float s_pres_bq_x[3];     /* +0x1AC..+0x1B4 */
static float s_pres_bq_y[3];     /* +0x1B8..+0x1C0 */

/* Post-power-amp fixed shaping biquads (AMP_RAM+0x1C4..+0x298) */
static float s_post_bq1_b[3];    /* +0x1C4..+0x1CC */
static float s_post_bq1_x[3];    /* +0x1D0..+0x1D8 */
static float s_post_bq1_y[3];    /* +0x1DC..+0x1E4 */

static float s_post_bq2_b[3];    /* +0x1E8..+0x1F0 */
static float s_post_bq2_x[3];    /* +0x1F4..+0x1FC */
static float s_post_bq2_y[3];    /* +0x200..+0x208 */

static float s_post_bq3_b[3];    /* +0x20C..+0x214 */
static float s_post_bq3_x[3];    /* +0x218..+0x220 */
static float s_post_bq3_y[3];    /* +0x224..+0x22C */

static float s_post_bq4_b[3];    /* +0x230..+0x238 */
static float s_post_bq4_x[3];    /* +0x23C..+0x244 */
static float s_post_bq4_y[3];    /* +0x248..+0x250 */

static float s_post_bq5_b[3];    /* +0x254..+0x25C */
static float s_post_bq5_x[3];    /* +0x260..+0x268 */
static float s_post_bq5_y[3];    /* +0x26C..+0x274 */

static float s_post_bq6_b[3];    /* +0x278..+0x280 */
static float s_post_bq6_x[3];    /* +0x284..+0x28C */
static float s_post_bq6_y[3];    /* +0x290..+0x298 */

/* 40-tap anti-aliasing FIR delay lines (AMP_RAM+0x29C..+0x3DB) */
static float s_aa1_buf[40];      /* +0x29C (160 bytes) */
static float s_aa2_buf[40];      /* +0x33C (160 bytes) */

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

static void update_volume_biquad(float vol)
{
    s_pre_gain_b[0] =  0.9948728f * vol;
    s_pre_gain_b[1] = -1.892606f  * vol;
    s_pre_gain_b[2] =  0.8977333f * vol;
    s_pre_gain_a[0] = -1.892106f;
    s_pre_gain_a[1] =  0.8931068f;
}

/* Recomputes 3rd-order Bass/Middle/Treble tone stack IIR (matches sub_00031FD0) */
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

/* Recomputes Presence peaking EQ biquad (matches sub_0003221C) */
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

void Marshell_50_Plus_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = pow3[knob[0]];
    s_pres_cur   = pow2[knob[1]];
    s_out_cur    = (float)knob[2] * d255;
    s_bass_cur   = pow2[knob[3]];
    s_mid_cur    = (float)knob[4] * d255;
    s_treble_cur = (float)knob[5] * d255;

    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;
    s_os2_x_cur  = 0.0f;
    s_os2_x_prev = 0.0f;

    memset(s_pre_bq1_x, 0, sizeof(s_pre_bq1_x));
    memset(s_pre_bq1_y, 0, sizeof(s_pre_bq1_y));
    memset(s_pre_bq2_x, 0, sizeof(s_pre_bq2_x));
    memset(s_pre_bq2_y, 0, sizeof(s_pre_bq2_y));
    memset(s_pre_gain_x, 0, sizeof(s_pre_gain_x));
    memset(s_pre_gain_y, 0, sizeof(s_pre_gain_y));
    memset(s_pre_bq4_x, 0, sizeof(s_pre_bq4_x));
    memset(s_pre_bq4_y, 0, sizeof(s_pre_bq4_y));
    memset(s_pre_bq5_x, 0, sizeof(s_pre_bq5_x));
    memset(s_pre_bq5_y, 0, sizeof(s_pre_bq5_y));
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
    s_pre_bq1_b[0] =  18.51801f;
    s_pre_bq1_b[1] = -36.77213f;
    s_pre_bq1_b[2] =  18.25506f;
    s_pre_bq1_a[0] = -1.963613f;
    s_pre_bq1_a[1] =  0.9640702f;

    s_pre_bq2_b[0] =  36.77213f;
    s_pre_bq2_b[1] =  19.01352f;
    s_pre_bq2_b[2] =  0.0151183f;
    s_pre_bq2_a[0] = -0.1057833f;
    s_pre_bq2_a[1] =  1.92e-05f;

    update_volume_biquad(s_vol_cur);

    /* Fixed unnormalized pre-clip shaping biquads */
    s_pre_bq4_b[0] =  4.8064f;
    s_pre_bq4_b[1] =  0.5554f;
    s_pre_bq4_b[2] = -2.8064f;
    s_pre_bq4_a[0] =  2.5154f;
    s_pre_bq4_a[1] =  0.5554f;
    s_pre_bq4_a[2] = -0.5154f;

    s_pre_bq5_b[0] =  1.017f;
    s_pre_bq5_b[1] = -1.9992f;
    s_pre_bq5_b[2] =  0.983f;
    s_pre_bq5_a[0] =  1.0239f;
    s_pre_bq5_a[1] = -1.9992f;
    s_pre_bq5_a[2] =  0.9761f;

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

void Marshell_50_Plus_process(float *data,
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

    s_vol_target    = pow3[knob[0]];
    s_pres_target   = pow2[knob[1]];
    s_out_target    = (float)knob[2] * d255;
    s_bass_target   = pow2[knob[3]];
    s_mid_target    = (float)knob[4] * d255;
    s_treble_target = (float)knob[5] * d255;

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
            update_volume_biquad(s_vol_cur);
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

        /* Preamp input emphasis + volume-dependent gain biquad + pre-clip shaping */
        float y_p1 = biquad_df1_norm(x_in, s_pre_bq1_b, s_pre_bq1_a, s_pre_bq1_x, s_pre_bq1_y);
        float y_p2 = biquad_df1_norm(y_p1, s_pre_bq2_b, s_pre_bq2_a, s_pre_bq2_x, s_pre_bq2_y) * 0.15f;
        float y_pg = biquad_df1_norm(y_p2, s_pre_gain_b, s_pre_gain_a, s_pre_gain_x, s_pre_gain_y);
        float y_p4 = biquad_df1_unnorm(y_pg, s_pre_bq4_b, s_pre_bq4_a, s_pre_bq4_x, s_pre_bq4_y);
        float y_p5 = biquad_df1_unnorm(y_p4, s_pre_bq5_b, s_pre_bq5_a, s_pre_bq5_x, s_pre_bq5_y);

        /* 4x oversampled preamp tube clipper 1 */
        s_os1_x_cur = y_p5;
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
