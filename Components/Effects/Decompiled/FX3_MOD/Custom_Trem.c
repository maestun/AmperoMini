/*
 * Custom Trem (internal: CustomTrem)
 * Primary slot: FX3_MOD[16]  (size: 5344 bytes)
 * ITCM base: 0x00040400  init: 0x00040D01  process: 0x00040E75
 * DTCM base: 0x2001E000
 *
 * Multi-waveform mono-to-dual-mono tremolo with Bias symmetry clipping,
 * 50-sample moving-average smoothing on Square/Sawtooth shapes, tap-tempo
 * sync, and a post-tremolo 2nd-order Color tilt filter (plus +6 dB gain).
 */

#include "../decompiled_effect_common.h"

#define CUSTOM_TREM_PARAM_SMOOTH 0.00022676f /* 1 / 4410 */
#define CUSTOM_TREM_MA_LEN       50
#define CUSTOM_TREM_TWO_PI       6.283185f
#define CUSTOM_TREM_PI           3.141593f
#define CUSTOM_TREM_TWO_OVER_PI  0.6366197f

/* DTCM state (original hardware base: FX3_MOD_RAM = 0x2001E000) */
static float s_lfo_counter;                     /* FX3_MOD_RAM+0x00 */
static float s_rate_target;                     /* FX3_MOD_RAM+0x04 */
static float s_rate;                            /* FX3_MOD_RAM+0x08 */
static int32_t s_ma_idx;                        /* FX3_MOD_RAM+0x0C */
static float s_ma_sum;                          /* FX3_MOD_RAM+0x10 */
static float s_depth_target;                    /* FX3_MOD_RAM+0x14 */
static float s_depth;                           /* FX3_MOD_RAM+0x18 */
static float s_rate_knob_target;                /* FX3_MOD_RAM+0x1C */
static float s_rate_knob;                       /* FX3_MOD_RAM+0x20 */
static float s_volume_target;                   /* FX3_MOD_RAM+0x24 */
static float s_volume;                          /* FX3_MOD_RAM+0x28 */
static float s_color_target;                    /* FX3_MOD_RAM+0x2C */
static float s_color;                           /* FX3_MOD_RAM+0x30 */
static float s_shape_target;                    /* FX3_MOD_RAM+0x34 */
static float s_shape;                           /* FX3_MOD_RAM+0x38 */
static float s_bias_target;                     /* FX3_MOD_RAM+0x3C */
static float s_bias;                            /* FX3_MOD_RAM+0x40 */
static float s_sync_knob_target;                /* FX3_MOD_RAM+0x44 */
static float s_sync_knob;                       /* FX3_MOD_RAM+0x48 */
static float s_ma_buf[CUSTOM_TREM_MA_LEN];      /* FX3_MOD_RAM+0x4C .. 0x113 */
static float s_biquad_num[3];                   /* FX3_MOD_RAM+0x114 .. 0x11F */
static float s_biquad_den[3];                   /* FX3_MOD_RAM+0x120 .. 0x12B */
static float s_biquad_l_x[3];                   /* FX3_MOD_RAM+0x12C .. 0x137 */
static float s_biquad_l_y[3];                   /* FX3_MOD_RAM+0x138 .. 0x143 */
static float s_biquad_r_x[3];                   /* FX3_MOD_RAM+0x144 .. 0x14F */
static float s_biquad_r_y[3];                   /* FX3_MOD_RAM+0x150 .. 0x15B */

/* Maps tap-tempo subdivision index (0..10) to beat multiplier */
static float custom_trem_sync_mult(int32_t subdiv)
{
    switch (subdiv) {
    case 0:  return 4.0f;         /* 1/1 */
    case 1:  return 2.0f;         /* 1/2 */
    case 2:  return 3.0f;         /* 1/2D */
    case 3:  return 1.33333325f;  /* 1/2T (4/3) */
    case 4:  return 1.0f;         /* 1/4 */
    case 5:  return 1.5f;         /* 1/4D */
    case 6:  return 0.66666669f;  /* 1/4T (2/3) */
    case 7:  return 0.5f;         /* 1/8 */
    case 8:  return 0.75f;        /* 1/8D */
    case 9:  return 0.33333331f;  /* 1/8T (1/3) */
    case 10: return 0.25f;        /* 1/16 */
    default: return 1.0f;
    }
}

/* Recomputes the 2nd-order Color tilt biquad coefficients from color in [0, 1] */
static void custom_trem_update_color(float color)
{
    s_biquad_num[0] = color + 1.558255f;
    s_biquad_num[1] = color * -2.072145f - 2.669473f;
    s_biquad_num[2] = 1.132718f + color * 1.064001f;

    s_biquad_den[0] = color - 2.558255f;
    s_biquad_den[1] = 4.741618f - color * 2.072145f;
    s_biquad_den[2] = color * 1.064001f - 2.196719f;
}

/* Runs one Direct Form I biquad channel and shifts delay lines */
static float custom_trem_biquad_step(float in_sample, float x[3], float y[3])
{
    x[0] = in_sample;
    float acc = x[0] * s_biquad_num[0]
              + x[1] * s_biquad_num[1]
              + x[2] * s_biquad_num[2]
              - y[1] * s_biquad_den[1]
              - y[2] * s_biquad_den[2];
    float out = acc / s_biquad_den[0];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

/* 50-sample moving average used to de-click Square and Sawtooth LFOs */
static float custom_trem_ma_filter(float sample)
{
    float old = s_ma_buf[s_ma_idx];
    s_ma_buf[s_ma_idx] = sample;
    s_ma_idx++;
    if (s_ma_idx >= CUSTOM_TREM_MA_LEN) {
        s_ma_idx = 0;
    }
    s_ma_sum = (s_ma_sum - old) + sample;
    return s_ma_sum / (float)CUSTOM_TREM_MA_LEN;
}

void Custom_Trem_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_depth = (float)knob[0] * d255;
    s_rate_knob = (float)knob[1];
    s_volume = (float)knob[2] * d255;
    s_color = (float)knob[3] * d255;
    s_shape = (float)knob[4];
    s_bias = 0.25f + (1.0f - (float)knob[5] * d255) * 0.75f;
    s_sync_knob = (float)knob[6];

    s_lfo_counter = 0.0f;
    s_rate = 0.0f;
    s_ma_idx = 0;
    s_ma_sum = 0.0f;

    memset(s_ma_buf, 0, sizeof(s_ma_buf));
    memset(s_biquad_l_x, 0, sizeof(s_biquad_l_x));
    memset(s_biquad_l_y, 0, sizeof(s_biquad_l_y));
    memset(s_biquad_r_x, 0, sizeof(s_biquad_r_x));
    memset(s_biquad_r_y, 0, sizeof(s_biquad_r_y));

    custom_trem_update_color(s_color);
}

void Custom_Trem_process(float *data,
                         uint16_t frameSize,
                         uint16_t *knob,
                         uchar *bypassType,
                         uchar *moduleSwitch,
                         uint16_t *tapTempo,
                         uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    float depth_target = (float)knob[0] * d255;
    s_depth_target = depth_target;

    float rate_knob = (float)knob[1];
    s_rate_knob_target = rate_knob;
    int32_t rate_idx = (int32_t)rate_knob;

    float volume_target = (float)knob[2] * d255;
    s_volume_target = volume_target;

    float color_target = (float)knob[3] * d255;
    s_color_target = color_target;

    float shape_val = (float)knob[4];
    s_shape_target = shape_val;

    float bias_val = 0.25f + (1.0f - (float)knob[5] * d255) * 0.75f;
    s_bias_target = bias_val;

    float sync_knob = (float)knob[6];
    s_sync_knob_target = sync_knob;
    int32_t sync_on = (int32_t)sync_knob;

    uint16_t tap_ms = tapTempo[0];
    float rate_target;
    if (sync_on == 1) {
        float mult = custom_trem_sync_mult(rate_idx);
        float period_samples = (float)tap_ms * 44.1f * mult;
        rate_target = 1.0f / period_samples;
    } else {
        /* 0.1 Hz .. 10.0 Hz normalized to Fs = 44.1 kHz */
        rate_target = 2.2676e-06f + pow1_5[rate_idx] * 0.0002244924f;
    }
    s_rate_target = rate_target;

    s_shape = shape_val;
    s_bias = bias_val;

    float rate_step = (rate_target - s_rate) * CUSTOM_TREM_PARAM_SMOOTH;
    float depth_step = (depth_target - s_depth) * CUSTOM_TREM_PARAM_SMOOTH;
    float volume_step = (volume_target - s_volume) * CUSTOM_TREM_PARAM_SMOOTH;

    if ((int32_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch != 0) {
            if (s_color != s_color_target) {
                s_color = s_color_target;
                custom_trem_update_color(s_color);
            }

            s_depth += depth_step;
            s_rate += rate_step;
            s_volume += volume_step;

            float period = 1.0f / s_rate;
            float in_l = data[i];

            float lfo = 0.0f;
            if (s_shape == 0.0f) {
                /* Sine */
                lfo = sinf(s_rate * CUSTOM_TREM_TWO_PI * s_lfo_counter);
            } else if (s_shape == 1.0f) {
                /* Trapezoidal-clipped triangle */
                float tri = asinf(sinf(s_rate * CUSTOM_TREM_TWO_PI * s_lfo_counter))
                            * CUSTOM_TREM_TWO_OVER_PI;
                if (tri > 0.5f) {
                    tri = 0.5f;
                } else if (tri < -0.5f) {
                    tri = -0.5f;
                }
                lfo = tri * 2.0f;
            } else if (s_shape == 2.0f) {
                /* Square (hard sign of sine, smoothed by 50-sample MA) */
                float s = sinf(s_rate * CUSTOM_TREM_TWO_PI * s_lfo_counter);
                float sq = (s > 0.0f) ? 1.0f : -1.0f;
                lfo = custom_trem_ma_filter(sq);
            } else if (s_shape == 3.0f) {
                /* Unipolar triangle (half-period asin(sin), smoothed by 50-sample MA) */
                float saw = asinf(sinf(s_rate * CUSTOM_TREM_PI * s_lfo_counter))
                            * CUSTOM_TREM_TWO_OVER_PI;
                lfo = custom_trem_ma_filter(saw);
            }

            s_lfo_counter += 1.0f;
            if (s_lfo_counter >= period) {
                s_lfo_counter = 0.0f;
            }

            /* Bias symmetry clipping and normalization to [0, 1] */
            float bias = s_bias;
            if (lfo > bias) {
                lfo = bias;
            } else if (lfo < -bias) {
                lfo = -bias;
            }
            float lfo_norm = (1.0f / bias) * lfo;
            float unipolar = (lfo_norm + 1.0f) * 0.5f;

            float dry_part = (1.0f - s_depth) * in_l;
            float mod_sig = (dry_part + (in_l * unipolar) * s_depth) * s_volume;

            float out_l = custom_trem_biquad_step(mod_sig, s_biquad_l_x, s_biquad_l_y) * 2.0f;
            float out_r = custom_trem_biquad_step(mod_sig, s_biquad_r_x, s_biquad_r_y) * 2.0f;

            data[i]     = out_l;
            data[i + 1] = out_r;
        }
    }
}
