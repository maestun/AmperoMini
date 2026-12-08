/*
 * Helicopter (internal: Helicopter)
 * Primary slot: FX3_MOD[15]  (size: 3472 bytes)
 * ITCM base: 0x00040400  init: 0x000409D5  process: 0x00040A25
 * DTCM base: 0x2001E000
 *
 * Mono-to-stereo trapezoidal autopanner / helicopter rotor tremolo.
 * Generates an arcsin(sin(...)) triangle wave clipped to [-0.5, +0.5] and
 * doubled to [-1.0, +1.0] (symmetric trapezoidal LFO), then pans the left
 * input channel in anti-phase across L/R with smoothed Depth and Rate
 * (free-running 0.1-10 Hz via pow1_5[256] or tap-tempo synced).
 */

#include "../decompiled_effect_common.h"

#define HELICOPTER_PARAM_SMOOTH 0.00022676f /* 1 / 4410 */
#define HELICOPTER_TWO_PI       6.283185f
#define HELICOPTER_TWO_OVER_PI  0.6366197f

/* DTCM state (original hardware base: FX3_MOD_RAM = 0x2001E000) */
static int32_t s_lfo_counter;     /* FX3_MOD_RAM+0x00 */
static float s_rate_target;       /* FX3_MOD_RAM+0x04 */
static float s_rate;              /* FX3_MOD_RAM+0x08 */
static float s_depth_target;      /* FX3_MOD_RAM+0x0C */
static float s_depth;             /* FX3_MOD_RAM+0x10 */
static float s_rate_knob_target;  /* FX3_MOD_RAM+0x14 */
static float s_rate_knob;         /* FX3_MOD_RAM+0x18 */
static float s_sync_knob_target;  /* FX3_MOD_RAM+0x1C */
static float s_sync_knob;         /* FX3_MOD_RAM+0x20 */

/* Maps tap-tempo subdivision index (0..10) to beat multiplier */
static float helicopter_sync_mult(int32_t subdiv)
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

void Helicopter_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_depth = (float)knob[0] * d255;
    s_rate_knob = (float)knob[1];
    s_sync_knob = (float)knob[2];
    s_lfo_counter = 0;
    s_rate = 0.0f;
}

void Helicopter_process(float *data,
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

    float sync_knob = (float)knob[2];
    s_sync_knob_target = sync_knob;
    int32_t sync_on = (int32_t)sync_knob;

    uint16_t tap_ms = tapTempo[0];
    float rate_target;
    if (sync_on == 1) {
        float mult = helicopter_sync_mult(rate_idx);
        float period_samples = (float)tap_ms * 44.1f * mult;
        rate_target = 1.0f / period_samples;
    } else {
        /* 0.1 Hz .. 10.0 Hz normalized to Fs = 44.1 kHz */
        rate_target = 2.2676e-06f + pow1_5[rate_idx] * 0.0002244924f;
    }
    s_rate_target = rate_target;

    int32_t stereo_frames = ((int32_t)frameSize + 1) >> 1;
    float depth_step = (depth_target - s_depth) * HELICOPTER_PARAM_SMOOTH;
    float rate_step = (rate_target - s_rate) * HELICOPTER_PARAM_SMOOTH;
    if (stereo_frames <= 0) {
        return;
    }

    for (int32_t i = 0; i < stereo_frames; i++) {
        if (*moduleSwitch != 0) {
            float in_l = data[2 * i];

            s_depth += depth_step;
            s_rate += rate_step;

            float period = 1.0f / s_rate;
            float tri = asinf(sinf(s_rate * HELICOPTER_TWO_PI * (float)s_lfo_counter))
                        * HELICOPTER_TWO_OVER_PI;
            if (tri > 0.5f) {
                tri = 0.5f;
            } else if (tri < -0.5f) {
                tri = -0.5f;
            }
            float trap = tri * 2.0f;

            s_lfo_counter++;
            if ((float)s_lfo_counter >= period) {
                s_lfo_counter = 0;
            }

            float pan_l = (trap + 1.0f) * 0.5f;
            float pan_r = (1.0f - trap) * 0.5f;
            float dry_base = (1.0f - s_depth) * in_l;

            data[2 * i]     = dry_base + (pan_l * in_l) * s_depth;
            data[2 * i + 1] = dry_base + (pan_r * in_l) * s_depth;
        }
    }
}
