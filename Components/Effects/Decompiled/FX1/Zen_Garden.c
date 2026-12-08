/*
 * Decompiled Ampero Mini DSP Effect: Zen Garden (internal: ZenGarden)
 * Primary slot: FX1[24] (4488 bytes)  |  Also in: FX2_DRV[3]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: unused
 * Entry points: Zen_Garden_init @ 0x00023CD9, Zen_Garden_process @ 0x00023DB1
 *
 * Architecture:
 *   Hermida Zendrive overdrive model (mono input, dual-mono output):
 *     - Gain/Voice-dependent 2nd-order pre-clipping drive biquad (unity DC gain)
 *     - 4x linearly-interpolated oversampled asymmetric exponential clipper
 *       (+1.0 ceiling / 1.0 hardness positive, -1.6 ceiling / 0.8 hardness negative)
 *     - 40-tap FIR 4x anti-aliasing decimation filter (coeffAntiAliasing4x15k)
 *     - Parallel clean blend (+1.5x dry input)
 *     - 1st-order Tone low-pass filter (~800 Hz .. 5027 Hz)
 *     - Output volume scaling (0.75x * Volume, block-slewed by +-0.005f)
 */

#include "../decompiled_effect_common.h"

/* Shared lookup table from MainDSP/Audio/global.c (embedded at 0x00024440) */
extern const float pow0_5[256];

/* PLUGIN+0x1040: 1.0f / 255.0f */
static const float kZenGardenInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00, 280 bytes)
 * ============================================================================ */

static float s_clip_in_cur;      /* FX1_RAM+0x000: current drive biquad output */
static float s_clip_in_prev;     /* FX1_RAM+0x004: previous drive biquad output */
static float s_gain_target;      /* FX1_RAM+0x008: target Gain (knob[0] / 255) */
static float s_gain_cur;         /* FX1_RAM+0x00C: active Gain (cached for lazy update) */
static float s_voice_target;     /* FX1_RAM+0x010: target Voice (pow0_5[knob[3]]) */
static float s_voice_cur;        /* FX1_RAM+0x014: active Voice (cached for lazy update) */
static float s_tone_target;      /* FX1_RAM+0x018: target Tone (knob[1] / 255) */
static float s_tone_cur;         /* FX1_RAM+0x01C: active Tone (cached for lazy update) */
static float s_vol_target;       /* FX1_RAM+0x020: target Volume (knob[2] / 255) */
static float s_vol_cur;          /* FX1_RAM+0x024: per-block slewed Volume */

static float s_tone_b[2];        /* FX1_RAM+0x028..0x02C: 1st-order Tone b0, b1 */
static float s_tone_a[2];        /* FX1_RAM+0x030..0x034: 1st-order Tone a0, a1 (unnormalized) */
static float s_tone_x[2];        /* FX1_RAM+0x038..0x03C: 1st-order Tone x[0..1] */
static float s_tone_y[2];        /* FX1_RAM+0x040..0x044: 1st-order Tone y[0..1] */

static float s_drive_b[3];       /* FX1_RAM+0x048..0x050: drive biquad b0..b2 */
static float s_drive_a[3];       /* FX1_RAM+0x054..0x05C: drive biquad a0..a2 (unnormalized) */
static float s_drive_x[3];       /* FX1_RAM+0x060..0x068: drive biquad x[0..2] */
static float s_drive_y[3];       /* FX1_RAM+0x06C..0x074: drive biquad y[0..2] */

static float s_aa_buf[40];       /* FX1_RAM+0x078..0x117: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

/* sub_00024288: Update Gain & Voice drive biquad coefficients */
static void zen_garden_update_drive_coeffs(float g, float v)
{
    float g2 = g * g;
    float gv = g * v;
    float g2v = g2 * v;

    s_drive_b[0] = g2 - 0.9797574f * g + 0.01841169f * v + 0.0621118f * gv
                 - 0.08032641f * g2v - 0.02228306f;

    float b1_a1 = -0.1767181f * g2 + 0.1771311f * g - 0.0003213056f * v
                - 0.1606528f * gv + 0.1606528f * g2v - 6.041945e-05f;
    s_drive_b[1] = b1_a1;

    s_drive_b[2] = -0.8232819f * g2 + 0.8034524f * g - 0.01809038f * v
                 + 0.09854101f * gv - 0.08032641f * g2v + 0.02151577f;

    s_drive_a[0] = 0.08926978f * g2 - 0.0690272f * g + 0.01841169f * v
                 + 0.0621118f * gv - 0.08032641f * g2v - 0.0204616f;

    s_drive_a[1] = b1_a1;

    s_drive_a[2] = 0.08744832f * g2 - 0.1072779f * g - 0.01809038f * v
                 + 0.09854101f * gv - 0.08032641f * g2v + 0.01969431f;
}

static void zen_garden_update_tone_coeffs(float t)
{
    s_tone_b[0] = -0.06871435f;
    s_tone_b[1] = -0.06871435f;
    s_tone_a[0] = t - 1.268714f;
    s_tone_a[1] = 1.131286f - t;
}

static float zen_garden_clip(float u)
{
    if (u > 0.0f) {
        return 1.0f - expf(-u);
    }
    return -1.6f * (1.0f - expf(0.8f * u));
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Zen_Garden_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = (float)knob[0] * kZenGardenInv255;
    s_tone_cur = (float)knob[1] * kZenGardenInv255;
    s_vol_cur = (float)knob[2] * kZenGardenInv255;
    s_voice_cur = pow0_5[knob[3]];

    s_clip_in_cur = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    zen_garden_update_drive_coeffs(s_gain_cur, s_voice_cur);
    zen_garden_update_tone_coeffs(s_tone_cur);
}

void Zen_Garden_process(float *data,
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

    s_gain_target = (float)knob[0] * kZenGardenInv255;
    s_tone_target = (float)knob[1] * kZenGardenInv255;
    s_vol_target = (float)knob[2] * kZenGardenInv255;
    s_voice_target = pow0_5[knob[3]];

    /* Per-block Volume slew (+-0.005f) */
    if (s_vol_cur != s_vol_target) {
        if (s_vol_target > s_vol_cur) {
            s_vol_cur += 0.005f;
            if (s_vol_cur > s_vol_target) {
                s_vol_cur = s_vol_target;
            }
        } else {
            s_vol_cur -= 0.005f;
            if (s_vol_cur < s_vol_target) {
                s_vol_cur = s_vol_target;
            }
        }
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float in_sample = data[i];

        if (s_gain_cur != s_gain_target || s_voice_cur != s_voice_target) {
            s_gain_cur = s_gain_target;
            s_voice_cur = s_voice_target;
            zen_garden_update_drive_coeffs(s_gain_cur, s_voice_cur);
        }

        if (s_tone_cur != s_tone_target) {
            s_tone_cur = s_tone_target;
            zen_garden_update_tone_coeffs(s_tone_cur);
        }

        /* Drive biquad (Direct Form I with explicit a0 division) */
        s_drive_x[0] = in_sample;
        float num = s_drive_b[0] * in_sample
                  + s_drive_b[1] * s_drive_x[1]
                  + s_drive_b[2] * s_drive_x[2]
                  - s_drive_a[1] * s_drive_y[1]
                  - s_drive_a[2] * s_drive_y[2];
        float y_drive = num / s_drive_a[0];
        s_drive_y[0] = y_drive;
        s_drive_x[2] = s_drive_x[1];
        s_drive_x[1] = in_sample;
        s_drive_y[2] = s_drive_y[1];
        s_drive_y[1] = y_drive;
        s_clip_in_cur = y_drive;

        /* 4x linear upsampling + asymmetric exponential clipper */
        float x0 = s_clip_in_prev;
        float step = (y_drive - x0) / 3.0f;
        float c0 = zen_garden_clip(x0);
        float c1 = zen_garden_clip(x0 + step);
        float c2 = zen_garden_clip(x0 + step * 2.0f);
        float c3 = zen_garden_clip(x0 + step * 3.0f);

        /* 40-tap 4x FIR decimation */
        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float y_clip = 0.0f;
        for (int k = 39; k >= 0; k--) {
            y_clip += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }

        /* Clean op-amp blend (+1.5x dry input) */
        float y_blend = y_clip + in_sample * 1.5f;
        s_clip_in_prev = s_clip_in_cur;

        /* 1st-order Tone LPF */
        s_tone_x[0] = y_blend;
        float tone_num = y_blend * s_tone_b[0]
                       + s_tone_x[1] * s_tone_b[1]
                       - s_tone_a[1] * s_tone_y[1];
        float y_tone = tone_num / s_tone_a[0];
        s_tone_y[0] = y_tone;
        s_tone_x[1] = y_blend;
        s_tone_y[1] = y_tone;

        float out = y_tone * 0.75f * s_vol_cur;
        data[i] = out;
        data[i + 1] = out;
    }
}
