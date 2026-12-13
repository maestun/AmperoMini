/*
 * Sweep Eko (internal: SweepEko)
 * Primary slot: DLY[11]  (size: 5024 bytes)
 * ITCM base: 0x00045400  init: 0x000458E5  process: 0x00045B01
 * DTCM base: 0x20020800  SDRAM base: 0x80420000
 *
 * Stereo digital delay (20-4000 ms, tap-tempo syncable) with a post-delay
 * triangle-LFO-swept resonant bandpass filter (100-3000 Hz, Q = 5, opposite
 * L/R sweep phases) and selectable trail bypass.
 */

#include "../decompiled_effect_common.h"

#define SWEEP_EKO_MAX_DELAY_SAMPLES 176400 /* 4.0 s @ 44.1 kHz (0xAC440 bytes/ch) */
#define SWEEP_EKO_MIN_DELAY_SAMPLES 882.0f /* 20 ms @ 44.1 kHz */
#define SWEEP_EKO_PARAM_SMOOTH      0.00022676f /* 1 / 4410 */
#define SWEEP_EKO_FADE_STEP         0.0005f
#define SWEEP_EKO_CLIP_LIMIT        1.7f

/* DTCM state (original hardware base: DLY_RAM = 0x20020800) */
static uint8_t s_cleared_flag;          /* DLY_RAM+0x00 */
static float s_target_delay_samples;    /* DLY_RAM+0x04 */
static float s_current_delay_samples;   /* DLY_RAM+0x08 */
static float s_mix;                     /* DLY_RAM+0x0C */
static float s_mix_target;              /* DLY_RAM+0x10 */
static float s_feedback;                /* DLY_RAM+0x14 */
static float s_feedback_target;         /* DLY_RAM+0x18 */
static float s_time_knob;               /* DLY_RAM+0x1C */
static float s_time_knob_target;        /* DLY_RAM+0x20 */
static float s_sweep_depth;             /* DLY_RAM+0x24 */
static float s_sweep_depth_target;      /* DLY_RAM+0x28 */
static float s_sweep_rate_knob;         /* DLY_RAM+0x2C */
static float s_sweep_rate_knob_target;  /* DLY_RAM+0x30 */
static float s_sweep_sync_knob;         /* DLY_RAM+0x34 */
static float s_sweep_sync_knob_target;  /* DLY_RAM+0x38 */
static float s_time_sync_knob;          /* DLY_RAM+0x3C */
static float s_time_sync_knob_target;   /* DLY_RAM+0x40 */
static float s_trail_knob;              /* DLY_RAM+0x44 */
static float s_trail_knob_target;       /* DLY_RAM+0x48 */
static float s_fade_target;             /* DLY_RAM+0x4C */
static float s_fade_gain;               /* DLY_RAM+0x50 */
static float s_lfo_step_target;         /* DLY_RAM+0x54 */
static float s_lfo_step;                /* DLY_RAM+0x58 */
static int32_t s_read_idx[2];           /* DLY_RAM+0x5C .. 0x60 */
static int32_t s_write_idx[2];          /* DLY_RAM+0x64 .. 0x68 */
static float s_delay_out[2];            /* DLY_RAM+0x6C .. 0x70 */
static float s_lfo_dir[2];              /* DLY_RAM+0x74 .. 0x78 */
static float s_lfo_phase[2];            /* DLY_RAM+0x7C .. 0x80 */
static float s_bp_x[2][3];              /* DLY_RAM+0x84 .. 0x98 */
static float s_bp_y[2][3];              /* DLY_RAM+0x9C .. 0xB0 */

/* SDRAM delay lines (original hardware base: DLY_SDRAM = 0x80420000, +0xAC440) */
static float s_delay_buf[2][SWEEP_EKO_MAX_DELAY_SAMPLES];

/* Maps sync subdivision index (0..10) to beat multiplier */
static float sweep_eko_sync_mult(int32_t subdiv)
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

/* sub_000461A4: Compute delay length in samples, clamped to [882, 176400] */
static float sweep_eko_calc_delay_samples(int32_t sync, int32_t time_val, uint16_t tap_tempo_ms)
{
    float samples;
    if (sync == 1) {
        float mult = sweep_eko_sync_mult(time_val);
        samples = ((float)tap_tempo_ms * 44.1f) * mult;
    } else {
        samples = (float)time_val * 44.1f;
    }

    if (samples > (float)SWEEP_EKO_MAX_DELAY_SAMPLES) {
        return (float)SWEEP_EKO_MAX_DELAY_SAMPLES;
    }
    if (samples < SWEEP_EKO_MIN_DELAY_SAMPLES) {
        return SWEEP_EKO_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* Compute triangle LFO step per sample */
static float sweep_eko_calc_lfo_step(int32_t sync, int32_t rate_val, uint16_t tap_tempo_ms)
{
    if (sync == 1) {
        float mult = sweep_eko_sync_mult(rate_val);
        return 1.0f / (((float)tap_tempo_ms * 44.1f) * mult);
    }
    return 2.2676e-06f + pow3[rate_val] * 0.0002244924f;
}

/* Ramp fade gain toward target by 0.0005 per sample */
static void sweep_eko_update_fade(void)
{
    float cur = s_fade_gain;
    float tgt = s_fade_target;
    if (cur == tgt) {
        cur = tgt;
    } else if (tgt > cur) {
        cur += SWEEP_EKO_FADE_STEP;
        if (cur > tgt) {
            cur = tgt;
        }
    } else {
        cur -= SWEEP_EKO_FADE_STEP;
        if (cur < tgt) {
            cur = tgt;
        }
    }
    s_fade_gain = cur;
}

/* sub_00045F58: Per-channel delay line write/read + swept resonant bandpass filter */
static float sweep_eko_process_channel(int ch, float in_sample, float delay_samples, float lfo_inc)
{
    int32_t int_delay = (int32_t)delay_samples;
    float frac = delay_samples - (float)int_delay;
    float fade = s_fade_gain;

    /* Input fade and hard clip to [-1.7, 1.7], followed by second fade multiply */
    float x = in_sample * fade;
    if (x > SWEEP_EKO_CLIP_LIMIT) {
        x = SWEEP_EKO_CLIP_LIMIT;
    } else if (x < -SWEEP_EKO_CLIP_LIMIT) {
        x = -SWEEP_EKO_CLIP_LIMIT;
    }
    x *= fade;

    /* Circular delay write */
    int32_t w = s_write_idx[ch];
    s_delay_buf[ch][w] = x;
    w++;
    if (w > SWEEP_EKO_MAX_DELAY_SAMPLES - 1) {
        w = 0;
    }
    s_write_idx[ch] = w;

    /* Circular delay read with linear interpolation */
    int32_t r = w - int_delay;
    if (r < 0) {
        r += SWEEP_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d0 = s_delay_buf[ch][r];

    r--;
    if (r < 0) {
        r += SWEEP_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d1 = s_delay_buf[ch][r];
    s_read_idx[ch] = r - 1;

    float delayed = d1 * frac + d0 * (1.0f - frac);
    s_delay_out[ch] = delayed;

    /* Triangle LFO state update in [0.0, 1.0] */
    float phase = s_lfo_phase[ch] + s_lfo_dir[ch] * lfo_inc;
    s_lfo_phase[ch] = phase;
    if (phase >= 1.0f) {
        s_lfo_dir[ch] = -1.0f;
        s_lfo_phase[ch] = 1.0f;
    } else if (phase < 0.0f) {
        s_lfo_dir[ch] = 1.0f;
        s_lfo_phase[ch] = 0.0f;
    }

    /* Swept 2nd-order bandpass filter (fc = 100..3000 Hz, Q = 5.0) */
    float fc = 100.0f + (s_lfo_phase[ch] * 2900.0f) * s_sweep_depth;
    float k = sinf((fc * 3.14159265f) / FS);
    float k2 = k * k;
    const float q = 5.0f;

    float a0 = q * k2 + k + q;
    float b0 = k / a0;
    float a1 = (10.0f * (k2 - 1.0f)) / a0;
    float a2 = (q * k2 - k + q) / a0;

    s_bp_x[ch][0] = delayed;
    float y = b0 * s_bp_x[ch][0]
            + 0.0f * s_bp_x[ch][1]
            + (-b0) * s_bp_x[ch][2]
            - a1 * s_bp_y[ch][1]
            - a2 * s_bp_y[ch][2];
    s_bp_y[ch][0] = y;

    s_bp_x[ch][2] = s_bp_x[ch][1];
    s_bp_x[ch][1] = s_bp_x[ch][0];
    s_bp_y[ch][2] = s_bp_y[ch][1];
    s_bp_y[ch][1] = s_bp_y[ch][0];

    return s_bp_y[ch][0] * 4.0f;
}

void Sweep_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mix = (float)knob[0] * d255;
    s_feedback = (float)knob[1] * d255;
    s_time_knob = (float)knob[2];
    s_sweep_depth = (float)knob[3] * d255;
    s_sweep_rate_knob = (float)knob[4];
    s_sweep_sync_knob = (float)knob[5];
    s_time_sync_knob = (float)knob[6];
    s_trail_knob = (float)knob[7];
    s_fade_gain = 0.0f;

    memset(s_bp_x, 0, sizeof(s_bp_x));
    memset(s_bp_y, 0, sizeof(s_bp_y));

    /* Opposite stereo sweep phases: L ramps up from 0, R ramps down from 1 */
    s_lfo_dir[0] = 1.0f;
    s_lfo_dir[1] = -1.0f;
    s_lfo_phase[0] = 0.0f;
    s_lfo_phase[1] = 1.0f;

    s_read_idx[0] = 0;
    s_read_idx[1] = 0;
    s_write_idx[0] = 0;
    s_write_idx[1] = 0;
    s_delay_out[0] = 0.0f;
    s_delay_out[1] = 0.0f;
    s_cleared_flag = 1;

    memset(s_delay_buf[0], 0, sizeof(s_delay_buf[0]));
    memset(s_delay_buf[1], 0, sizeof(s_delay_buf[1]));

    s_current_delay_samples = sweep_eko_calc_delay_samples(
        (int32_t)s_time_sync_knob, (int32_t)s_time_knob, tapTempo[0]);
    s_lfo_step = sweep_eko_calc_lfo_step(
        (int32_t)s_sweep_sync_knob, (int32_t)s_sweep_rate_knob, tapTempo[0]);
}

void Sweep_Eko_process(float *data,
                       uint16_t frameSize,
                       uint16_t *knob,
                       uchar *bypassType,
                       uchar *moduleSwitch,
                       uint16_t *tapTempo,
                       uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_mix_target = (float)knob[0] * d255;
    s_feedback_target = (float)knob[1] * d255;
    s_time_knob_target = (float)knob[2];
    s_sweep_depth_target = (float)knob[3] * d255;
    s_sweep_rate_knob_target = (float)knob[4];
    s_sweep_sync_knob_target = (float)knob[5];
    s_time_sync_knob_target = (float)knob[6];
    s_trail_knob_target = (float)knob[7];
    s_fade_target = 1.0f;

    s_time_knob = s_time_knob_target;
    s_sweep_rate_knob = s_sweep_rate_knob_target;
    s_sweep_sync_knob = s_sweep_sync_knob_target;
    s_time_sync_knob = s_time_sync_knob_target;
    s_trail_knob = s_trail_knob_target;

    s_target_delay_samples = sweep_eko_calc_delay_samples(
        (int32_t)s_time_sync_knob, (int32_t)s_time_knob, tapTempo[0]);
    s_lfo_step_target = sweep_eko_calc_lfo_step(
        (int32_t)s_sweep_sync_knob, (int32_t)s_sweep_rate_knob, tapTempo[0]);

    float mix_delta = (s_mix_target - s_mix) * SWEEP_EKO_PARAM_SMOOTH;
    float fb_delta = (s_feedback_target - s_feedback) * SWEEP_EKO_PARAM_SMOOTH;
    float delay_delta = (s_target_delay_samples - s_current_delay_samples) * SWEEP_EKO_PARAM_SMOOTH;
    float depth_delta = (s_sweep_depth_target - s_sweep_depth) * SWEEP_EKO_PARAM_SMOOTH;
    float lfo_delta = (s_lfo_step_target - s_lfo_step) * SWEEP_EKO_PARAM_SMOOTH;

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        float in_l = data[i];
        float in_r = data[i + 1];
        float out_l = in_l;
        float out_r = in_r;

        s_mix += mix_delta;
        s_feedback += fb_delta;
        s_sweep_depth += depth_delta;

        if (s_time_sync_knob == 1.0f) {
            s_current_delay_samples = s_target_delay_samples;
        } else {
            s_current_delay_samples += delay_delta;
        }

        if (s_sweep_sync_knob == 1.0f) {
            s_lfo_step = s_lfo_step_target;
        } else {
            s_lfo_step += lfo_delta;
        }

        if (*moduleSwitch != 0) {
            float dly_in_l = in_l + s_feedback * s_delay_out[0];
            float dly_in_r = in_r + s_feedback * s_delay_out[1];

            float wet_l = sweep_eko_process_channel(0, dly_in_l, s_current_delay_samples, s_lfo_step);
            float wet_r = sweep_eko_process_channel(1, dly_in_r, s_current_delay_samples, s_lfo_step);

            sweep_eko_update_fade();
            s_cleared_flag = 0;

            out_l = in_l + wet_l * s_mix;
            out_r = in_r + wet_r * s_mix;
        } else if (s_trail_knob == 1.0f) {
            float dly_in_l = s_delay_out[0] * s_feedback;
            float dly_in_r = s_delay_out[1] * s_feedback;

            float wet_l = sweep_eko_process_channel(0, dly_in_l, s_current_delay_samples, s_lfo_step);
            float wet_r = sweep_eko_process_channel(1, dly_in_r, s_current_delay_samples, s_lfo_step);

            sweep_eko_update_fade();

            out_l = in_l + wet_l * s_mix;
            out_r = in_r + wet_r * s_mix;
        } else if (s_trail_knob == 0.0f) {
            if (s_cleared_flag == 0) {
                s_read_idx[0] = 0;
                s_write_idx[0] = 0;
                s_delay_out[0] = 0.0f;
                s_delay_out[1] = 0.0f;
                s_cleared_flag = 1;
                memset(s_delay_buf[0], 0, sizeof(s_delay_buf[0]));
                memset(s_delay_buf[1], 0, sizeof(s_delay_buf[1]));
                s_fade_gain = 0.0f;
            }
        }

        data[i] = out_l;
        data[i + 1] = out_r;
    }
}
