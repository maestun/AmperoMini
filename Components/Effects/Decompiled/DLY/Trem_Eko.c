/*
 * Trem Eko (internal: TremEko)
 * Primary slot: DLY[12]  (size: 5000 bytes)
 * ITCM base: 0x00045400  init: 0x000458F9  process: 0x00045ADD
 * DTCM base: 0x20020800  SDRAM base: 0x80420000
 *
 * Stereo digital delay (20-4000 ms, tap-tempo syncable) with a pre-delay
 * opposite-phase stereo sine tremolo modulator (syncable to tap tempo),
 * crossfading wet/dry mix law, and selectable trail bypass.
 */

#include "../decompiled_effect_common.h"

#define TREM_EKO_MAX_DELAY_SAMPLES 176400 /* 4.0 s @ 44.1 kHz (0xAC440 bytes/ch) */
#define TREM_EKO_MIN_DELAY_SAMPLES 882.0f /* 20 ms @ 44.1 kHz */
#define TREM_EKO_PARAM_SMOOTH      0.00022676f /* 1 / 4410 */
#define TREM_EKO_FADE_STEP         0.0005f
#define TREM_EKO_CLIP_LIMIT        1.7f
#define TREM_EKO_TWO_PI            6.2831853f

/* DTCM state (original hardware base: DLY_RAM = 0x20020800) */
static uint8_t s_cleared_flag;          /* DLY_RAM+0x00 */
static float s_target_delay_samples;    /* DLY_RAM+0x04 */
static float s_current_delay_samples;   /* DLY_RAM+0x08 */
static float s_last_sample0;            /* DLY_RAM+0x0C */
static float s_mix;                     /* DLY_RAM+0x10 */
static float s_mix_target;              /* DLY_RAM+0x14 */
static float s_feedback;                /* DLY_RAM+0x18 */
static float s_feedback_target;         /* DLY_RAM+0x1C */
static float s_time_knob;               /* DLY_RAM+0x20 */
static float s_time_knob_target;        /* DLY_RAM+0x24 */
static float s_trem_depth;              /* DLY_RAM+0x28 */
static float s_trem_depth_target;       /* DLY_RAM+0x2C */
static float s_trem_rate_knob;          /* DLY_RAM+0x30 */
static float s_trem_rate_knob_target;   /* DLY_RAM+0x34 */
static float s_trem_sync_knob;          /* DLY_RAM+0x38 */
static float s_trem_sync_knob_target;   /* DLY_RAM+0x3C */
static float s_time_sync_knob;          /* DLY_RAM+0x40 */
static float s_time_sync_knob_target;   /* DLY_RAM+0x44 */
static float s_trail_knob;              /* DLY_RAM+0x48 */
static float s_trail_knob_target;       /* DLY_RAM+0x4C */
static float s_fade_target;             /* DLY_RAM+0x50 */
static float s_fade_gain;               /* DLY_RAM+0x54 */
static float s_lfo_val;                 /* DLY_RAM+0x58 */
static float s_lfo_freq_cur;            /* DLY_RAM+0x5C */
static float s_lfo_freq_prev;           /* DLY_RAM+0x60 */
static float s_lfo_counter;             /* DLY_RAM+0x64 */
static float s_trem_freq_target;        /* DLY_RAM+0x68 */
static float s_trem_freq;               /* DLY_RAM+0x6C */
static int32_t s_read_idx[2];           /* DLY_RAM+0x70 .. 0x74 */
static int32_t s_write_idx[2];          /* DLY_RAM+0x78 .. 0x7C */
static float s_delay_out[2];            /* DLY_RAM+0x80 .. 0x84 */
static float s_last_sample1[2];         /* DLY_RAM+0x88 .. 0x8C */

/* SDRAM delay lines (original hardware base: DLY_SDRAM = 0x80420000, +0xAC440) */
static float s_delay_buf[2][TREM_EKO_MAX_DELAY_SAMPLES];

/* Maps sync subdivision index (0..10) to beat multiplier */
static float trem_eko_sync_mult(int32_t subdiv)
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

/* sub_00046184: Compute delay length in samples, clamped to [882, 176400] */
static float trem_eko_calc_delay_samples(int32_t sync, int32_t time_val, uint16_t tap_tempo_ms)
{
    float samples;
    if (sync == 1) {
        float mult = trem_eko_sync_mult(time_val);
        samples = ((float)tap_tempo_ms * 44.1f) * mult;
    } else {
        samples = (float)time_val * 44.1f;
    }

    if (samples > (float)TREM_EKO_MAX_DELAY_SAMPLES) {
        return (float)TREM_EKO_MAX_DELAY_SAMPLES;
    }
    if (samples < TREM_EKO_MIN_DELAY_SAMPLES) {
        return TREM_EKO_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* Compute tremolo LFO frequency (cycles per sample) */
static float trem_eko_calc_lfo_freq(int32_t sync, int32_t rate_val, uint16_t tap_tempo_ms)
{
    if (sync == 1) {
        float mult = trem_eko_sync_mult(rate_val);
        return 1.0f / (((float)tap_tempo_ms * 44.1f) * mult);
    }
    return 4.0e-05f + pow3[rate_val] * 0.00043f;
}

/* Ramp fade gain toward target by 0.0005 per sample */
static void trem_eko_update_fade(void)
{
    float cur = s_fade_gain;
    float tgt = s_fade_target;
    if (cur == tgt) {
        cur = tgt;
    } else if (tgt > cur) {
        cur += TREM_EKO_FADE_STEP;
        if (cur > tgt) {
            cur = tgt;
        }
    } else {
        cur -= TREM_EKO_FADE_STEP;
        if (cur < tgt) {
            cur = tgt;
        }
    }
    s_fade_gain = cur;
}

/* sub_00046088: Per-channel circular SDRAM delay with hard clip, fade, and linear interpolation */
static float trem_eko_delay_channel(int ch, float in_sample, float delay_samples)
{
    int32_t int_delay = (int32_t)delay_samples;
    float frac = delay_samples - (float)int_delay;

    float x = in_sample;
    if (x > TREM_EKO_CLIP_LIMIT) {
        x = TREM_EKO_CLIP_LIMIT;
    } else if (x < -TREM_EKO_CLIP_LIMIT) {
        x = -TREM_EKO_CLIP_LIMIT;
    }
    x *= s_fade_gain;

    int32_t w = s_write_idx[ch];
    s_delay_buf[ch][w] = x;
    w++;
    if (w > TREM_EKO_MAX_DELAY_SAMPLES - 1) {
        w = 0;
    }
    s_write_idx[ch] = w;

    int32_t r = w - int_delay;
    if (r < 0) {
        r += TREM_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d0 = s_delay_buf[ch][r];
    s_last_sample0 = d0;

    r--;
    if (r < 0) {
        r += TREM_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d1 = s_delay_buf[ch][r];
    s_last_sample1[ch] = d1;
    s_read_idx[ch] = r - 1;

    return d1 * frac + d0 * (1.0f - frac);
}

void Trem_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_feedback = (float)knob[1] * d255;
    s_time_knob = (float)knob[2];
    s_trem_depth = (float)knob[3] * d255;
    s_trem_rate_knob = (float)knob[4];
    s_trem_sync_knob = (float)knob[5];
    s_time_sync_knob = (float)knob[6];
    s_trail_knob = (float)knob[7];

    s_fade_gain = 0.0f;
    s_read_idx[0] = 0;
    s_read_idx[1] = 0;
    s_write_idx[0] = 0;
    s_write_idx[1] = 0;
    s_last_sample0 = 0.0f;
    s_last_sample1[0] = 0.0f;
    s_last_sample1[1] = 0.0f;
    s_mix = 0.0f;
    s_mix_target = 0.0f;

    memset(s_delay_buf[0], 0, sizeof(s_delay_buf[0]));
    memset(s_delay_buf[1], 0, sizeof(s_delay_buf[1]));
    s_cleared_flag = 1;

    s_current_delay_samples = trem_eko_calc_delay_samples(
        (int32_t)s_time_sync_knob, (int32_t)s_time_knob, tapTempo[0]);
    s_trem_freq = trem_eko_calc_lfo_freq(
        (int32_t)s_trem_sync_knob, (int32_t)s_trem_rate_knob, tapTempo[0]);
}

void Trem_Eko_process(float *data,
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
    s_trem_depth_target = (float)knob[3] * d255;
    s_trem_rate_knob_target = (float)knob[4];
    s_trem_sync_knob_target = (float)knob[5];
    s_time_sync_knob_target = (float)knob[6];
    s_trail_knob_target = (float)knob[7];
    s_fade_target = 1.0f;

    s_time_knob = s_time_knob_target;
    s_trem_rate_knob = s_trem_rate_knob_target;
    s_trem_sync_knob = s_trem_sync_knob_target;
    s_time_sync_knob = s_time_sync_knob_target;
    s_trail_knob = s_trail_knob_target;

    s_target_delay_samples = trem_eko_calc_delay_samples(
        (int32_t)s_time_sync_knob, (int32_t)s_time_knob, tapTempo[0]);
    s_trem_freq_target = trem_eko_calc_lfo_freq(
        (int32_t)s_trem_sync_knob, (int32_t)s_trem_rate_knob, tapTempo[0]);

    float mix_delta = (s_mix_target - s_mix) * TREM_EKO_PARAM_SMOOTH;
    float fb_delta = (s_feedback_target - s_feedback) * TREM_EKO_PARAM_SMOOTH;
    float delay_delta = (s_target_delay_samples - s_current_delay_samples) * TREM_EKO_PARAM_SMOOTH;
    float depth_delta = (s_trem_depth_target - s_trem_depth) * TREM_EKO_PARAM_SMOOTH;
    float freq_delta = (s_trem_freq_target - s_trem_freq) * TREM_EKO_PARAM_SMOOTH;

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        float in_l = data[i];
        float in_r = data[i + 1];
        float out_l = in_l;
        float out_r = in_r;

        s_mix += mix_delta;
        s_feedback += fb_delta;
        s_trem_depth += depth_delta;

        if (s_time_sync_knob == 1.0f) {
            s_current_delay_samples = s_target_delay_samples;
        } else {
            s_current_delay_samples += delay_delta;
        }

        if (s_trem_sync_knob == 1.0f) {
            s_trem_freq = s_trem_freq_target;
        } else {
            s_trem_freq += freq_delta;
        }

        if (*moduleSwitch != 0) {
            /* Left channel sine tremolo: gain = 1 + depth * (1 + sin(pi * f * n)) / 2 */
            float freq_l = s_trem_freq;
            s_lfo_freq_cur = freq_l;
            if (s_lfo_freq_prev != freq_l) {
                s_lfo_counter = (s_lfo_freq_prev / freq_l) * s_lfo_counter;
                s_lfo_freq_prev = freq_l;
            }
            float sin_l = sinf(freq_l * TREM_EKO_TWO_PI * 0.5f * s_lfo_counter);
            s_lfo_val = (1.0f + sin_l) * 0.5f;
            s_lfo_counter += 1.0f;
            float trem_l = (1.0f + s_lfo_val * s_trem_depth) * in_l;

            /* Right channel anti-phase sine tremolo: gain = 1 + depth * (1 - sin(pi * f * n)) / 2 */
            float freq_r = s_trem_freq;
            s_lfo_freq_cur = freq_r;
            if (s_lfo_freq_prev != freq_r) {
                s_lfo_counter = (s_lfo_freq_prev / freq_r) * s_lfo_counter;
                s_lfo_freq_prev = freq_r;
            }
            float sin_r = sinf(freq_r * TREM_EKO_TWO_PI * 0.5f * s_lfo_counter);
            s_lfo_val = (1.0f - sin_r) * 0.5f;
            s_lfo_counter += 1.0f;
            float trem_r = (1.0f + s_lfo_val * s_trem_depth) * in_r;

            /* Stereo delay with feedback */
            float dly_in_l = trem_l + s_delay_out[0] * s_feedback;
            float dly_in_r = trem_r + s_delay_out[1] * s_feedback;

            s_delay_out[0] = trem_eko_delay_channel(0, dly_in_l, s_current_delay_samples);
            s_delay_out[1] = trem_eko_delay_channel(1, dly_in_r, s_current_delay_samples);

            trem_eko_update_fade();

            /* Crossfading wet/dry mix law */
            if (s_mix < 0.5f) {
                out_l = in_l + (s_delay_out[0] * s_mix) * 2.0f;
                out_r = in_r + (s_delay_out[1] * s_mix) * 2.0f;
            } else {
                float dry_gain = 1.0f - s_mix;
                out_l = s_delay_out[0] + (dry_gain * in_l) * 2.0f;
                out_r = s_delay_out[1] + (dry_gain * in_r) * 2.0f;
            }
            s_cleared_flag = 0;
        } else if (s_trail_knob == 1.0f) {
            /* Bypassed with trails: feed only delay feedback, preserve unity dry */
            s_delay_out[0] = trem_eko_delay_channel(0, s_delay_out[0] * s_feedback, s_current_delay_samples);
            s_delay_out[1] = trem_eko_delay_channel(1, s_delay_out[1] * s_feedback, s_current_delay_samples);

            trem_eko_update_fade();

            if (s_mix < 0.5f) {
                out_l = in_l + (s_delay_out[0] * s_mix) * 2.0f;
                out_r = in_r + (s_delay_out[1] * s_mix) * 2.0f;
            } else {
                out_l = s_delay_out[0] + in_l;
                out_r = s_delay_out[1] + in_r;
            }
        } else if (s_trail_knob == 0.0f) {
            if (s_cleared_flag == 0) {
                s_read_idx[0] = 0;
                s_read_idx[1] = 0;
                s_write_idx[0] = 0;
                s_write_idx[1] = 0;
                s_last_sample0 = 0.0f;
                s_last_sample1[0] = 0.0f;
                s_last_sample1[1] = 0.0f;
                s_mix = 0.0f;
                s_mix_target = 0.0f;
                memset(s_delay_buf[0], 0, sizeof(s_delay_buf[0]));
                memset(s_delay_buf[1], 0, sizeof(s_delay_buf[1]));
                s_cleared_flag = 1;
                s_fade_gain = 0.0f;
            }
        }

        data[i] = out_l;
        data[i + 1] = out_r;
    }
}
