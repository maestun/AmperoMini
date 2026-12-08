/*
 * Ring Eko (internal: RingEko)
 * Primary slot: DLY[14]  (size: 9628 bytes)
 * ITCM base: 0x00045400  init: 0x0004620D  process: 0x00046369
 * DTCM base: 0x20020800  SDRAM base: 0x80420000
 *
 * Stereo digital delay (20-4000 ms, tap-tempo syncable) running in parallel
 * with a cosine ring modulator (100-2100 Hz cubic carrier frequency). The
 * scaled delay wet signal and ring-modulated signal are summed through a
 * shared variable 2nd-order Butterworth tone LPF (500-5000 Hz) and added to
 * the unity dry signal, with selectable trail bypass.
 */

#include "../decompiled_effect_common.h"

#define RING_EKO_MAX_DELAY_SAMPLES 176400 /* 4.0 s @ 44.1 kHz (0xAC440 bytes/ch) */
#define RING_EKO_MIN_DELAY_SAMPLES 882.0f /* 20 ms @ 44.1 kHz */
#define RING_EKO_PARAM_SMOOTH      0.00022676f /* 1 / 4410 */
#define RING_EKO_FADE_STEP         0.0005f
#define RING_EKO_CLIP_LIMIT        1.7f
#define RING_EKO_TWO_PI            6.2831853f

/* DTCM state (original hardware base: DLY_RAM = 0x20020800) */
static uint8_t s_cleared_flag;          /* DLY_RAM+0x00 */
static float s_dly_mix;                 /* DLY_RAM+0x04 */
static float s_dly_mix_target;          /* DLY_RAM+0x08 */
static float s_feedback;                /* DLY_RAM+0x0C */
static float s_feedback_target;         /* DLY_RAM+0x10 */
static float s_time_knob;               /* DLY_RAM+0x14 */
static float s_time_knob_target;        /* DLY_RAM+0x18 */
static float s_ring_mix;                /* DLY_RAM+0x1C */
static float s_ring_mix_target;         /* DLY_RAM+0x20 */
static float s_freq_knob;               /* DLY_RAM+0x24 */
static float s_freq_knob_target;        /* DLY_RAM+0x28 */
static float s_tone;                    /* DLY_RAM+0x2C */
static float s_tone_target;             /* DLY_RAM+0x30 */
static float s_sync_knob;               /* DLY_RAM+0x34 */
static float s_sync_knob_target;        /* DLY_RAM+0x38 */
static float s_trail_knob;              /* DLY_RAM+0x3C */
static float s_trail_knob_target;       /* DLY_RAM+0x40 */
static float s_fade_target;             /* DLY_RAM+0x44 */
static float s_fade_gain;               /* DLY_RAM+0x48 */
static float s_target_delay_samples;    /* DLY_RAM+0x4C */
static float s_current_delay_samples;   /* DLY_RAM+0x50 */
static float s_ring_freq_cur[2];        /* DLY_RAM+0x54 .. 0x58 */
static float s_ring_freq_prev[2];       /* DLY_RAM+0x5C .. 0x60 */
static float s_ring_counter[2];         /* DLY_RAM+0x64 .. 0x68 */
static float s_lpf_a[2];                /* DLY_RAM+0x6C .. 0x70 (a1, a2) */
static int32_t s_write_idx[2];          /* DLY_RAM+0x74 .. 0x78 */
static int32_t s_read_idx[2];           /* DLY_RAM+0x7C .. 0x80 */
static float s_last_sample0[2];         /* DLY_RAM+0x84 .. 0x88 */
static float s_last_sample1[2];         /* DLY_RAM+0x8C .. 0x90 */
static float s_delay_out[2];            /* DLY_RAM+0x94 .. 0x98 */
static float s_lpf_b[3];                /* DLY_RAM+0x9C .. 0xA4 (b0, b1, b2) */
static float s_lpf_x_l[3];              /* DLY_RAM+0xA8 .. 0xB0 */
static float s_lpf_y_l[3];              /* DLY_RAM+0xB4 .. 0xBC */
static float s_lpf_x_r[3];              /* DLY_RAM+0xC0 .. 0xC8 */
static float s_lpf_y_r[3];              /* DLY_RAM+0xCC .. 0xD4 */

/* SDRAM delay lines (original hardware base: DLY_SDRAM = 0x80420000, size 0x158880) */
static float s_delay_buf[2][RING_EKO_MAX_DELAY_SAMPLES];

/* Maps sync subdivision index (0..10) to beat multiplier */
static float ring_eko_sync_mult(int32_t subdiv)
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

/* sub_00046C60: Compute delay length in samples, clamped to [882, 176400] */
static float ring_eko_calc_delay_samples(int32_t sync, int32_t time_val, uint16_t tap_tempo_ms)
{
    float samples;
    if (sync == 1) {
        float mult = ring_eko_sync_mult(time_val);
        samples = ((float)tap_tempo_ms * 44.1f) * mult;
    } else {
        samples = (float)time_val * 44.1f;
    }

    if (samples > (float)RING_EKO_MAX_DELAY_SAMPLES) {
        return (float)RING_EKO_MAX_DELAY_SAMPLES;
    }
    if (samples < RING_EKO_MIN_DELAY_SAMPLES) {
        return RING_EKO_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* sub_00046A70: Compute 2nd-order Butterworth LPF coefficients (fc = 500..5000 Hz, Q = 0.707) */
static void ring_eko_update_tone_lpf(void)
{
    float fc = 500.0f + s_tone * 4500.0f;
    float k = (float)tan((double)((fc * 3.14159265f) / FS));
    float k2 = k * k;
    const float q = 0.707f;

    float a0 = q * k2 + k + q;
    float inv_a0 = 1.0f / a0;

    float b0 = (q * k2) * inv_a0;
    s_lpf_b[0] = b0;
    s_lpf_b[1] = 2.0f * b0;
    s_lpf_b[2] = b0;
    s_lpf_a[0] = (1.414f * (k2 - 1.0f)) * inv_a0;
    s_lpf_a[1] = (q * k2 - k + q) * inv_a0;
}

/* sub_00046B44: Per-channel circular SDRAM delay with +-1.7 clip, fade, and linear interpolation */
static float ring_eko_delay_channel(int ch, float in_sample, float delay_samples)
{
    int32_t int_delay = (int32_t)delay_samples;
    float frac = delay_samples - (float)int_delay;

    float x = in_sample;
    if (x >= RING_EKO_CLIP_LIMIT) {
        x = RING_EKO_CLIP_LIMIT;
    } else if (x < -RING_EKO_CLIP_LIMIT) {
        x = -RING_EKO_CLIP_LIMIT;
    }
    x *= s_fade_gain;

    int32_t w = s_write_idx[ch];
    s_delay_buf[ch][w] = x;
    w++;
    if (w > RING_EKO_MAX_DELAY_SAMPLES - 1) {
        w = 0;
    }
    s_write_idx[ch] = w;

    int32_t r = w - int_delay;
    if (r < 0) {
        r += RING_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d0 = s_delay_buf[ch][r];
    s_last_sample0[ch] = d0;

    r--;
    if (r < 0) {
        r += RING_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d1 = s_delay_buf[ch][r];
    s_last_sample1[ch] = d1;

    return d0 * (1.0f - frac) + d1 * frac;
}

/* Per-channel cosine ring modulator (100..2100 Hz cubic frequency curve) */
static float ring_eko_ringmod_channel(int ch, float in_sample)
{
    float f = s_freq_knob;
    float f_norm = (100.0f + ((f * 2000.0f) * f) * f) / FS;
    s_ring_freq_cur[ch] = f_norm;

    if (s_ring_freq_prev[ch] != f_norm) {
        s_ring_counter[ch] = (s_ring_freq_prev[ch] / f_norm) * s_ring_counter[ch];
        s_ring_freq_prev[ch] = f_norm;
    }

    float phase = (f_norm * RING_EKO_TWO_PI) * s_ring_counter[ch];
    if (phase > RING_EKO_TWO_PI) {
        phase -= RING_EKO_TWO_PI;
    }

    float mod = in_sample * cosf(phase);
    s_ring_counter[ch] += 1.0f;
    return mod * s_fade_gain;
}

/* Direct Form I biquad step using current Tone LPF coefficients */
static float ring_eko_lpf_step(float x, float x_state[3], float y_state[3])
{
    x_state[0] = x;
    float y = s_lpf_b[0] * x_state[0]
            + s_lpf_b[1] * x_state[1]
            + s_lpf_b[2] * x_state[2]
            - s_lpf_a[0] * y_state[1]
            - s_lpf_a[1] * y_state[2];
    y_state[0] = y;

    x_state[2] = x_state[1];
    x_state[1] = x_state[0];
    y_state[2] = y_state[1];
    y_state[1] = y_state[0];
    return y;
}

/* Ramp fade gain toward target by 0.0005 per sample */
static void ring_eko_update_fade(void)
{
    float cur = s_fade_gain;
    float tgt = s_fade_target;
    if (cur == tgt) {
        cur = tgt;
    } else if (tgt > cur) {
        cur += RING_EKO_FADE_STEP;
        if (cur > tgt) {
            cur = tgt;
        }
    } else {
        cur -= RING_EKO_FADE_STEP;
        if (cur < tgt) {
            cur = tgt;
        }
    }
    s_fade_gain = cur;
}

void Ring_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_dly_mix = (float)knob[0] * d255;
    s_feedback = (float)knob[1] * d255;
    s_time_knob = (float)knob[2];
    s_ring_mix = (float)knob[3] * d255;
    s_freq_knob = (float)knob[4] * d255;
    s_tone = (float)knob[5] * d255;
    s_sync_knob = (float)knob[6];
    s_trail_knob = (float)knob[7];
    s_fade_gain = 0.0f;

    for (int ch = 0; ch < 2; ch++) {
        s_ring_freq_cur[ch] = 0.0f;
        s_ring_freq_prev[ch] = 0.0f;
        s_ring_counter[ch] = 0.0f;
        s_write_idx[ch] = 0;
        s_read_idx[ch] = 0;
        s_last_sample0[ch] = 0.0f;
        s_last_sample1[ch] = 0.0f;
        s_delay_out[ch] = 0.0f;
    }

    memset(s_delay_buf, 0, sizeof(s_delay_buf));
    s_cleared_flag = 1;

    ring_eko_update_tone_lpf();

    memset(s_lpf_x_l, 0, sizeof(s_lpf_x_l));
    memset(s_lpf_y_l, 0, sizeof(s_lpf_y_l));
    memset(s_lpf_x_r, 0, sizeof(s_lpf_x_r));
    memset(s_lpf_y_r, 0, sizeof(s_lpf_y_r));

    s_current_delay_samples = ring_eko_calc_delay_samples(
        (int32_t)s_sync_knob, (int32_t)s_time_knob, tapTempo[0]);
}

void Ring_Eko_process(float *data,
                      uint16_t frameSize,
                      uint16_t *knob,
                      uchar *bypassType,
                      uchar *moduleSwitch,
                      uint16_t *tapTempo,
                      uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_dly_mix_target = (float)knob[0] * d255;
    s_feedback_target = (float)knob[1] * d255;
    s_time_knob_target = (float)knob[2];
    s_ring_mix_target = (float)knob[3] * d255;
    s_freq_knob_target = (float)knob[4] * d255;
    s_tone_target = (float)knob[5] * d255;
    s_sync_knob_target = (float)knob[6];
    s_trail_knob_target = (float)knob[7];
    s_fade_target = 1.0f;

    s_time_knob = s_time_knob_target;
    s_sync_knob = s_sync_knob_target;
    s_trail_knob = s_trail_knob_target;

    s_target_delay_samples = ring_eko_calc_delay_samples(
        (int32_t)s_sync_knob, (int32_t)s_time_knob, tapTempo[0]);

    float dly_mix_delta = (s_dly_mix_target - s_dly_mix) * RING_EKO_PARAM_SMOOTH;
    float fb_delta = (s_feedback_target - s_feedback) * RING_EKO_PARAM_SMOOTH;
    float delay_delta = (s_target_delay_samples - s_current_delay_samples) * RING_EKO_PARAM_SMOOTH;
    float ring_mix_delta = (s_ring_mix_target - s_ring_mix) * RING_EKO_PARAM_SMOOTH;
    float freq_delta = (s_freq_knob_target - s_freq_knob) * RING_EKO_PARAM_SMOOTH;
    float tone_delta = (s_tone_target - s_tone) * RING_EKO_PARAM_SMOOTH;

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        float in_l = data[i];
        float in_r = data[i + 1];

        if (s_tone != s_tone_target) {
            s_tone += tone_delta;
            ring_eko_update_tone_lpf();
        }

        s_dly_mix += dly_mix_delta;
        s_feedback += fb_delta;
        s_ring_mix += ring_mix_delta;
        s_freq_knob += freq_delta;

        if (s_sync_knob == 1.0f) {
            s_current_delay_samples = s_target_delay_samples;
        } else {
            s_current_delay_samples += delay_delta;
        }

        if (*moduleSwitch != 0) {
            /* Parallel cosine ring modulator */
            float ring_l = ring_eko_ringmod_channel(0, in_l);
            float ring_r = ring_eko_ringmod_channel(1, in_r);

            /* Parallel stereo delay line with feedback */
            float dly_in_l = in_l + s_delay_out[0] * s_feedback;
            float dly_in_r = in_r + s_delay_out[1] * s_feedback;

            s_delay_out[0] = ring_eko_delay_channel(0, dly_in_l, s_current_delay_samples);
            s_delay_out[1] = ring_eko_delay_channel(1, dly_in_r, s_current_delay_samples);

            ring_eko_update_fade();

            /* Sum delay wet + ring mod wet -> shared Tone LPF -> add dry */
            float wet_pre_l = s_delay_out[0] * s_dly_mix + ring_l * s_ring_mix;
            float wet_pre_r = s_delay_out[1] * s_dly_mix + ring_r * s_ring_mix;

            float wet_l = ring_eko_lpf_step(wet_pre_l, s_lpf_x_l, s_lpf_y_l);
            float wet_r = ring_eko_lpf_step(wet_pre_r, s_lpf_x_r, s_lpf_y_r);

            s_cleared_flag = 0;
            data[i] = wet_l + in_l;
            data[i + 1] = wet_r + in_r;
        } else if (s_trail_knob == 1.0f) {
            /* Bypassed with trails: mute ring mod, feed only delay feedback -> Tone LPF + dry */
            s_delay_out[0] = ring_eko_delay_channel(0, s_delay_out[0] * s_feedback, s_current_delay_samples);
            s_delay_out[1] = ring_eko_delay_channel(1, s_delay_out[1] * s_feedback, s_current_delay_samples);

            ring_eko_update_fade();

            float wet_l = ring_eko_lpf_step(s_delay_out[0] * s_dly_mix, s_lpf_x_l, s_lpf_y_l);
            float wet_r = ring_eko_lpf_step(s_delay_out[1] * s_dly_mix, s_lpf_x_r, s_lpf_y_r);

            data[i] = wet_l + in_l;
            data[i + 1] = wet_r + in_r;
        } else if (s_trail_knob == 0.0f) {
            data[i] = in_l;
            data[i + 1] = in_r;
            if (s_cleared_flag == 0) {
                for (int ch = 0; ch < 2; ch++) {
                    s_write_idx[ch] = 0;
                    s_read_idx[ch] = 0;
                    s_last_sample0[ch] = 0.0f;
                    s_last_sample1[ch] = 0.0f;
                    s_delay_out[ch] = 0.0f;
                }
                memset(s_delay_buf, 0, sizeof(s_delay_buf));
                s_cleared_flag = 1;
                s_fade_gain = 0.0f;
            }
        }
    }
}
