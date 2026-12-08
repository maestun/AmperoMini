/*
 * Vintage Rack (internal: VintageRack)
 * Primary slot: DLY[10]  (size: 9404 bytes)
 * ITCM base: 0x00045400  init: 0x00045F51  process: 0x000460C9
 * DTCM base: 0x20020800  SDRAM base: 0x80420000
 *
 * Early-digital vintage rack stereo delay (20-4000 ms, tap-tempo syncable)
 * featuring a pre-delay anti-phase stereo triangle pitch modulator, post-delay
 * variable 2nd-order Butterworth tone LPF (1-5 kHz), fixed 2x (22.05 kHz)
 * sample-and-hold decimation, 12-bit (4095-level) quantization, and
 * crossfading wet/dry mix with selectable trails.
 */

#include "../decompiled_effect_common.h"

#define VINTAGE_RACK_MAX_DELAY_SAMPLES 176400 /* 4.0 s @ 44.1 kHz (0xAC440 bytes/ch) */
#define VINTAGE_RACK_MIN_DELAY_SAMPLES 882.0f /* 20 ms @ 44.1 kHz */
#define VINTAGE_RACK_MOD_BUF_LEN       257
#define VINTAGE_RACK_PARAM_SMOOTH      0.00022676f /* 1 / 4410 */
#define VINTAGE_RACK_FADE_STEP         0.0005f
#define VINTAGE_RACK_MOD_LFO_STEP      9.070295e-05f /* 4.0 / 44100 (2 Hz triangle) */
#define VINTAGE_RACK_CLIP_LIMIT        2.0f
#define VINTAGE_RACK_QUANT_LEVELS      4095.0f /* 12-bit (2^12 - 1) */
#define VINTAGE_RACK_WET_TRIM          0.8f

/* DTCM state (original hardware base: DLY_RAM = 0x20020800) */
static uint8_t s_cleared_flag;          /* DLY_RAM+0x00 */
static float s_target_delay_samples;    /* DLY_RAM+0x04 */
static float s_current_delay_samples;   /* DLY_RAM+0x08 */
static int32_t s_mod_read_idx;          /* DLY_RAM+0x0C */
static float s_mix_target;              /* DLY_RAM+0x10 */
static float s_mix;                     /* DLY_RAM+0x14 */
static float s_feedback_target;         /* DLY_RAM+0x18 */
static float s_feedback;                /* DLY_RAM+0x1C */
static float s_time_knob_target;        /* DLY_RAM+0x20 */
static float s_time_knob;               /* DLY_RAM+0x24 */
static float s_mod_target;              /* DLY_RAM+0x28 */
static float s_mod;                     /* DLY_RAM+0x2C */
static float s_tone_target;             /* DLY_RAM+0x30 */
static float s_tone;                    /* DLY_RAM+0x34 */
static float s_sync_knob_target;        /* DLY_RAM+0x38 */
static float s_sync_knob;               /* DLY_RAM+0x3C */
static float s_trail_knob_target;       /* DLY_RAM+0x40 */
static float s_trail_knob;              /* DLY_RAM+0x44 */
static float s_fade_target;             /* DLY_RAM+0x48 */
static float s_fade_gain;               /* DLY_RAM+0x4C */
static float s_decim_counter;           /* DLY_RAM+0x50 */
static float s_hold_l;                  /* DLY_RAM+0x54 */
static float s_hold_r;                  /* DLY_RAM+0x58 */
static int32_t s_write_idx[2];          /* DLY_RAM+0x5C .. 0x60 */
static int32_t s_read_idx[2];           /* DLY_RAM+0x64 .. 0x68 */
static float s_last_sample0[2];         /* DLY_RAM+0x6C .. 0x70 */
static float s_last_sample1[2];         /* DLY_RAM+0x74 .. 0x78 */
static float s_delay_out[2];            /* DLY_RAM+0x7C .. 0x80 */
static float s_mod_lfo_dir[2];          /* DLY_RAM+0x84 .. 0x88 */
static float s_mod_lfo_phase[2];        /* DLY_RAM+0x8C .. 0x90 */
static int32_t s_mod_write_idx[2];      /* DLY_RAM+0x94 .. 0x98 */
static float s_lpf_a[2];                /* DLY_RAM+0x9C .. 0xA0 (a1, a2) */
static float s_mod_buf[2][VINTAGE_RACK_MOD_BUF_LEN]; /* DLY_RAM+0xA4 .. 0x8A8 */
static float s_lpf_b[3];                /* DLY_RAM+0x8AC .. 0x8B4 (b0, b1, b2) */
static float s_lpf_x_l[3];              /* DLY_RAM+0x8B8 .. 0x8C0 */
static float s_lpf_y_l[3];              /* DLY_RAM+0x8C4 .. 0x8CC */
static float s_lpf_x_r[3];              /* DLY_RAM+0x8D0 .. 0x8D8 */
static float s_lpf_y_r[3];              /* DLY_RAM+0x8DC .. 0x8E4 */

/* SDRAM delay lines (original hardware base: DLY_SDRAM = 0x80420000, size 0x158880) */
static float s_delay_buf[2][VINTAGE_RACK_MAX_DELAY_SAMPLES];

/* Maps sync subdivision index (0..10) to beat multiplier */
static float vintage_rack_sync_mult(int32_t subdiv)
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

/* sub_00046B94: Compute delay length in samples, clamped to [882, 176400] */
static float vintage_rack_calc_delay_samples(int32_t sync, int32_t time_val, uint16_t tap_tempo_ms)
{
    float samples;
    if (sync == 1) {
        float mult = vintage_rack_sync_mult(time_val);
        samples = ((float)tap_tempo_ms * 44.1f) * mult;
    } else {
        samples = (float)time_val * 44.1f;
    }

    if (samples > (float)VINTAGE_RACK_MAX_DELAY_SAMPLES) {
        return (float)VINTAGE_RACK_MAX_DELAY_SAMPLES;
    }
    if (samples < VINTAGE_RACK_MIN_DELAY_SAMPLES) {
        return VINTAGE_RACK_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* sub_000468A4: Compute 2nd-order Butterworth LPF coefficients (fc = 1000..5000 Hz, Q = 0.707) */
static void vintage_rack_update_tone_lpf(void)
{
    float fc = 1000.0f + s_tone * 4000.0f;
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

/* sub_00046978: Per-channel pre-delay modulated vibrato/chorus buffer (257 samples in DTCM) */
static float vintage_rack_mod_channel(int ch, float in_sample, float mod_depth)
{
    /* Triangle LFO at 2.0 Hz full cycle (step = 4 / 44100), L/R 180 degrees out of phase */
    float phase = s_mod_lfo_phase[ch] + s_mod_lfo_dir[ch] * VINTAGE_RACK_MOD_LFO_STEP;
    s_mod_lfo_phase[ch] = phase;
    if (phase >= 1.0f) {
        s_mod_lfo_dir[ch] = -1.0f;
        s_mod_lfo_phase[ch] = 1.0f;
    } else if (phase <= 0.0f) {
        s_mod_lfo_dir[ch] = 1.0f;
        s_mod_lfo_phase[ch] = 0.0f;
    }

    float mod_delay = 10.0f + (s_mod_lfo_phase[ch] * 91.0f) * mod_depth;
    int32_t int_mod = (int32_t)mod_delay;
    float frac = mod_delay - (float)int_mod;

    int32_t w = s_mod_write_idx[ch];
    s_mod_buf[ch][w] = in_sample;

    int32_t r = (int32_t)((float)(w - 144) - (float)int_mod);
    s_mod_read_idx = r;
    if (r < 0) {
        r += VINTAGE_RACK_MOD_BUF_LEN;
        s_mod_read_idx = r;
    }
    float d0 = s_mod_buf[ch][r];

    r--;
    s_mod_read_idx = r;
    if (r < 0) {
        r += VINTAGE_RACK_MOD_BUF_LEN;
        s_mod_read_idx = r;
    }
    float d1 = s_mod_buf[ch][r];

    w++;
    if (w > VINTAGE_RACK_MOD_BUF_LEN - 1) {
        w = 0;
    }
    s_mod_write_idx[ch] = w;

    return d1 * frac + d0 * (1.0f - frac);
}

/* sub_00046A88: Per-channel circular SDRAM delay with +-2.0 clip, fade, and linear interpolation */
static float vintage_rack_delay_channel(int ch, float in_sample, float delay_samples)
{
    int32_t int_delay = (int32_t)delay_samples;
    float frac = delay_samples - (float)int_delay;

    float x = in_sample;
    if (x >= VINTAGE_RACK_CLIP_LIMIT) {
        x = VINTAGE_RACK_CLIP_LIMIT;
    } else if (x < -VINTAGE_RACK_CLIP_LIMIT) {
        x = -VINTAGE_RACK_CLIP_LIMIT;
    }
    x *= s_fade_gain;

    int32_t w = s_write_idx[ch];
    s_delay_buf[ch][w] = x;
    w++;
    if (w > VINTAGE_RACK_MAX_DELAY_SAMPLES - 1) {
        w = 0;
    }
    s_write_idx[ch] = w;

    int32_t r = w - int_delay;
    if (r < 0) {
        r += VINTAGE_RACK_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d0 = s_delay_buf[ch][r];
    s_last_sample0[ch] = d0;

    r--;
    if (r < 0) {
        r += VINTAGE_RACK_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d1 = s_delay_buf[ch][r];
    s_last_sample1[ch] = d1;

    return d0 * (1.0f - frac) + d1 * frac;
}

/* Direct Form I biquad step using current Tone LPF coefficients */
static float vintage_rack_lpf_step(float x, float x_state[3], float y_state[3])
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

/* Fixed 12-bit mid-tread quantization (4095 steps) */
static float vintage_rack_quantize_12bit(float x)
{
    uint32_t q = (uint32_t)(int32_t)((double)(fabsf(x) * VINTAGE_RACK_QUANT_LEVELS) + 0.5);
    int32_t sign = (x >= 0.0f) ? 1 : -1;
    return ((float)q / VINTAGE_RACK_QUANT_LEVELS) * (float)sign;
}

/* Ramp fade gain toward target by 0.0005 per sample */
static void vintage_rack_update_fade(void)
{
    float cur = s_fade_gain;
    float tgt = s_fade_target;
    if (cur == tgt) {
        cur = tgt;
    } else if (tgt > cur) {
        cur += VINTAGE_RACK_FADE_STEP;
        if (cur > tgt) {
            cur = tgt;
        }
    } else {
        cur -= VINTAGE_RACK_FADE_STEP;
        if (cur < tgt) {
            cur = tgt;
        }
    }
    s_fade_gain = cur;
}

void Vintage_Rack_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mix = (float)knob[0] * d255;
    s_feedback = (float)knob[1] * d255;
    s_time_knob = (float)knob[2];
    s_mod = (float)knob[3] * d255;
    s_tone = (float)knob[4] * d255;
    s_sync_knob = (float)knob[5];
    s_trail_knob = (float)knob[6];
    s_fade_gain = 0.0f;

    for (int ch = 0; ch < 2; ch++) {
        s_write_idx[ch] = 0;
        s_read_idx[ch] = 0;
        s_last_sample0[ch] = 0.0f;
        s_last_sample1[ch] = 0.0f;
        s_delay_out[ch] = 0.0f;
        s_mod_write_idx[ch] = 0;
    }
    s_mod_read_idx = 0;

    /* Opposite stereo modulation phases */
    s_mod_lfo_dir[0] = 1.0f;
    s_mod_lfo_dir[1] = -1.0f;
    s_mod_lfo_phase[0] = 0.0f;
    s_mod_lfo_phase[1] = 1.0f;

    memset(s_mod_buf, 0, sizeof(s_mod_buf));
    s_cleared_flag = 1;
    memset(s_delay_buf, 0, sizeof(s_delay_buf));

    vintage_rack_update_tone_lpf();

    memset(s_lpf_x_l, 0, sizeof(s_lpf_x_l));
    memset(s_lpf_y_l, 0, sizeof(s_lpf_y_l));
    memset(s_lpf_x_r, 0, sizeof(s_lpf_x_r));
    memset(s_lpf_y_r, 0, sizeof(s_lpf_y_r));

    s_current_delay_samples = vintage_rack_calc_delay_samples(
        (int32_t)s_sync_knob, (int32_t)s_time_knob, tapTempo[0]);

    s_decim_counter = 0.0f;
    s_hold_l = 0.0f;
    s_hold_r = 0.0f;
}

void Vintage_Rack_process(float *data,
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
    s_mod_target = (float)knob[3] * d255;
    s_tone_target = (float)knob[4] * d255;
    s_sync_knob_target = (float)knob[5];
    s_trail_knob_target = (float)knob[6];
    s_fade_target = 1.0f;

    s_time_knob = s_time_knob_target;
    s_mod = s_mod_target;
    s_sync_knob = s_sync_knob_target;
    s_trail_knob = s_trail_knob_target;

    s_target_delay_samples = vintage_rack_calc_delay_samples(
        (int32_t)s_sync_knob, (int32_t)s_time_knob, tapTempo[0]);

    float delay_delta = (s_target_delay_samples - s_current_delay_samples) * VINTAGE_RACK_PARAM_SMOOTH;
    float mix_delta = (s_mix_target - s_mix) * VINTAGE_RACK_PARAM_SMOOTH;
    float fb_delta = (s_feedback_target - s_feedback) * VINTAGE_RACK_PARAM_SMOOTH;
    float tone_delta = (s_tone_target - s_tone) * VINTAGE_RACK_PARAM_SMOOTH;

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        float in_l = data[i];
        float in_r = data[i + 1];

        s_mix += mix_delta;
        s_feedback += fb_delta;

        if (s_sync_knob == 1.0f) {
            s_current_delay_samples = s_target_delay_samples;
        } else {
            s_current_delay_samples += delay_delta;
        }

        if (s_tone != s_tone_target) {
            s_tone += tone_delta;
            vintage_rack_update_tone_lpf();
        }

        if (*moduleSwitch != 0) {
            /* Pre-delay stereo triangle-modulated vibrato */
            float mod_l = vintage_rack_mod_channel(0, in_l, s_mod);
            float mod_r = vintage_rack_mod_channel(1, in_r, s_mod);

            /* Main stereo SDRAM delay line with feedback */
            float dly_in_l = mod_l + s_delay_out[0] * s_feedback;
            float dly_in_r = mod_r + s_delay_out[1] * s_feedback;

            s_delay_out[0] = vintage_rack_delay_channel(0, dly_in_l, s_current_delay_samples);
            s_delay_out[1] = vintage_rack_delay_channel(1, dly_in_r, s_current_delay_samples);

            vintage_rack_update_fade();

            /* Tone LPF -> 22.05 kHz S/H -> 12-bit quantizer -> 0.8x wet trim */
            float lpf_l = vintage_rack_lpf_step(s_delay_out[0], s_lpf_x_l, s_lpf_y_l);
            float lpf_r = vintage_rack_lpf_step(s_delay_out[1], s_lpf_x_r, s_lpf_y_r);

            if (s_decim_counter >= 2.0f) {
                s_hold_l = lpf_l;
                s_hold_r = lpf_r;
                s_decim_counter = 0.0f;
            }
            s_decim_counter += 1.0f;

            float wet_l = vintage_rack_quantize_12bit(s_hold_l) * VINTAGE_RACK_WET_TRIM;
            float wet_r = vintage_rack_quantize_12bit(s_hold_r) * VINTAGE_RACK_WET_TRIM;

            float out_l, out_r;
            if (s_mix < 0.5f) {
                out_l = in_l + (wet_l * s_mix) * 2.0f;
                out_r = in_r + (wet_r * s_mix) * 2.0f;
            } else {
                float dry_gain = 1.0f - s_mix;
                out_l = wet_l + (dry_gain * in_l) * 2.0f;
                out_r = wet_r + (dry_gain * in_r) * 2.0f;
            }

            s_cleared_flag = 0;
            data[i] = out_l;
            data[i + 1] = out_r;
        } else if (s_trail_knob == 1.0f) {
            /* Bypassed with trails: feed only delay feedback, keep unity dry */
            s_delay_out[0] = vintage_rack_delay_channel(0, s_delay_out[0] * s_feedback, s_current_delay_samples);
            s_delay_out[1] = vintage_rack_delay_channel(1, s_delay_out[1] * s_feedback, s_current_delay_samples);

            vintage_rack_update_fade();

            float lpf_l = vintage_rack_lpf_step(s_delay_out[0], s_lpf_x_l, s_lpf_y_l);
            float lpf_r = vintage_rack_lpf_step(s_delay_out[1], s_lpf_x_r, s_lpf_y_r);

            if (s_decim_counter >= 2.0f) {
                s_hold_l = lpf_l;
                s_hold_r = lpf_r;
                s_decim_counter = 0.0f;
            }
            s_decim_counter += 1.0f;

            float wet_l = vintage_rack_quantize_12bit(s_hold_l) * VINTAGE_RACK_WET_TRIM;
            float wet_r = vintage_rack_quantize_12bit(s_hold_r) * VINTAGE_RACK_WET_TRIM;

            float out_l, out_r;
            if (s_mix < 0.5f) {
                out_l = in_l + (wet_l * s_mix) * 2.0f;
                out_r = in_r + (wet_r * s_mix) * 2.0f;
            } else {
                out_l = wet_l + in_l;
                out_r = wet_r + in_r;
            }

            data[i] = out_l;
            data[i + 1] = out_r;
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
                    s_mod_write_idx[ch] = 0;
                }
                s_mod_read_idx = 0;
                s_mod_lfo_dir[0] = 1.0f;
                s_mod_lfo_dir[1] = -1.0f;
                s_mod_lfo_phase[0] = 0.0f;
                s_mod_lfo_phase[1] = 1.0f;
                memset(s_mod_buf, 0, sizeof(s_mod_buf));
                s_cleared_flag = 1;
                memset(s_delay_buf, 0, sizeof(s_delay_buf));
                s_fade_gain = 0.0f;
            }
        }
    }
}
