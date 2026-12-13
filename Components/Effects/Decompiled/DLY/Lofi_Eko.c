/*
 * Lofi Eko (internal: LofiEko)
 * Primary slot: DLY[13]  (size: 7400 bytes)
 * ITCM base: 0x00045400  init: 0x00045C9D  process: 0x00045DED
 * DTCM base: 0x20020800  SDRAM base: 0x80420000
 *
 * Stereo digital delay (20-4000 ms, tap-tempo syncable) whose delayed wet
 * signal passes through a sample-rate reducer ("Krush", 2..64x decimation),
 * a bit-depth quantizer ("Bit", 16..8 bits), and a fixed 2 kHz 2nd-order
 * Butterworth low-pass anti-imaging filter.
 */

#include "../decompiled_effect_common.h"

#define LOFI_EKO_MAX_DELAY_SAMPLES 176400 /* 4.0 s @ 44.1 kHz (0xAC440 bytes/ch) */
#define LOFI_EKO_MIN_DELAY_SAMPLES 882.0f /* 20 ms @ 44.1 kHz */
#define LOFI_EKO_PARAM_SMOOTH      0.00022676f /* 1 / 4410 */
#define LOFI_EKO_FADE_STEP         0.0005f

/* Fixed 2nd-order Butterworth LPF at ~2.0 kHz (Fs = 44.1 kHz) */
#define LOFI_EKO_LPF_B0  0.01681873f  /* 0x3C89C76E */
#define LOFI_EKO_LPF_B1  0.03363746f  /* 0x3D09C76E */
#define LOFI_EKO_LPF_B2  0.01681873f  /* 0x3C89C76E */
#define LOFI_EKO_LPF_A1 -1.601052f    /* 0xBFCCEF48 */
#define LOFI_EKO_LPF_A2  0.6683272f   /* 0x3F2B177E */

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
static float s_bit_param;               /* DLY_RAM+0x28 */
static float s_bit_param_target;        /* DLY_RAM+0x2C */
static float s_krush;                   /* DLY_RAM+0x30 */
static float s_krush_target;            /* DLY_RAM+0x34 */
static float s_sync_knob;               /* DLY_RAM+0x38 */
static float s_sync_knob_target;        /* DLY_RAM+0x3C */
static float s_trail_knob;              /* DLY_RAM+0x40 */
static float s_trail_knob_target;       /* DLY_RAM+0x44 */
static float s_fade_target;             /* DLY_RAM+0x48 */
static float s_fade_gain;               /* DLY_RAM+0x4C */
static int32_t s_read_idx[2];           /* DLY_RAM+0x50 .. 0x54 */
static int32_t s_write_idx[2];          /* DLY_RAM+0x58 .. 0x5C */
static float s_delay_out[2];            /* DLY_RAM+0x60 .. 0x64 */
static float s_last_sample1[2];         /* DLY_RAM+0x68 .. 0x6C */
static float s_sr_counter[2];           /* DLY_RAM+0x70 .. 0x74 */
static float s_sr_hold[2];              /* DLY_RAM+0x78 .. 0x7C */
static float s_lpf_x_l[3];              /* DLY_RAM+0x80 .. 0x88 */
static float s_lpf_y_l[3];              /* DLY_RAM+0x8C .. 0x94 */
static float s_lpf_x_r[3];              /* DLY_RAM+0x98 .. 0xA0 */
static float s_lpf_y_r[3];              /* DLY_RAM+0xA4 .. 0xAC */

/* SDRAM delay lines (original hardware base: DLY_SDRAM = 0x80420000, size 0x158880) */
static float s_delay_buf[2][LOFI_EKO_MAX_DELAY_SAMPLES];

/* Maps sync subdivision index (0..10) to beat multiplier */
static float lofi_eko_sync_mult(int32_t subdiv)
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

/* sub_000464C8: Compute delay length in samples, clamped to [882, 176400] */
static float lofi_eko_calc_delay_samples(int32_t sync, int32_t time_val, uint16_t tap_tempo_ms)
{
    float samples;
    if (sync == 1) {
        float mult = lofi_eko_sync_mult(time_val);
        samples = ((float)tap_tempo_ms * 44.1f) * mult;
    } else {
        samples = (float)time_val * 44.1f;
    }

    if (samples > (float)LOFI_EKO_MAX_DELAY_SAMPLES) {
        return (float)LOFI_EKO_MAX_DELAY_SAMPLES;
    }
    if (samples < LOFI_EKO_MIN_DELAY_SAMPLES) {
        return LOFI_EKO_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* sub_000462F0: Bit-depth reducer (bit_param in [0, 1] -> 8..16 bits) */
static float lofi_eko_bitcrush(float x, float bit_param)
{
    int32_t bits = (int32_t)((double)(8.0f + bit_param * 8.0f) + 0.5);
    int32_t levels = (int32_t)(powf(2.0f, (float)bits) - 1.0f);
    uint32_t q = (uint32_t)(int32_t)((double)(fabsf(x) * (float)levels) + 0.5);
    int32_t sign = (x >= 0.0f) ? 1 : -1;
    return ((float)q / (float)levels) * (float)sign;
}

/* sub_0004645C: Sample-rate reducer (krush in [0, 1] -> decimation factor 2..64) */
static float lofi_eko_sample_reduce(int ch, float x, float krush)
{
    float period = (float)(int32_t)(2.0f + krush * 62.0f);
    float diff = s_sr_counter[ch] - period;
    float out;

    if (diff < 0.0f) {
        out = s_sr_hold[ch];
    } else {
        out = (1.0f - diff) * x + s_sr_hold[ch] * diff;
        s_sr_hold[ch] = out;
        s_sr_counter[ch] = diff;
    }
    s_sr_counter[ch] += 1.0f;
    return out;
}

/* sub_00046398: Per-channel circular SDRAM delay with fade and linear interpolation */
static float lofi_eko_delay_channel(int ch, float in_sample, float delay_samples)
{
    int32_t int_delay = (int32_t)delay_samples;
    float frac = delay_samples - (float)int_delay;
    float x = in_sample * s_fade_gain;

    int32_t w = s_write_idx[ch];
    s_delay_buf[ch][w] = x;
    w++;
    if (w > LOFI_EKO_MAX_DELAY_SAMPLES - 1) {
        w = 0;
    }
    s_write_idx[ch] = w;

    int32_t r = w - int_delay;
    if (r < 0) {
        r += LOFI_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d0 = s_delay_buf[ch][r];
    s_last_sample0 = d0;

    r--;
    if (r < 0) {
        r += LOFI_EKO_MAX_DELAY_SAMPLES;
    }
    s_read_idx[ch] = r;
    float d1 = s_delay_buf[ch][r];
    s_last_sample1[ch] = d1;

    return d1 * frac + d0 * (1.0f - frac);
}

/* Fixed 2 kHz 2nd-order Butterworth LPF (Direct Form I) */
static float lofi_eko_lpf_step(float x, float x_state[3], float y_state[3])
{
    x_state[0] = x;
    float y = LOFI_EKO_LPF_B0 * x_state[0]
            + LOFI_EKO_LPF_B1 * x_state[1]
            + LOFI_EKO_LPF_B2 * x_state[2]
            - LOFI_EKO_LPF_A1 * y_state[1]
            - LOFI_EKO_LPF_A2 * y_state[2];
    y_state[0] = y;

    x_state[2] = x_state[1];
    x_state[1] = x_state[0];
    y_state[2] = y_state[1];
    y_state[1] = y_state[0];
    return y;
}

/* Ramp fade gain toward target by 0.0005 per sample */
static void lofi_eko_update_fade(void)
{
    float cur = s_fade_gain;
    float tgt = s_fade_target;
    if (cur == tgt) {
        cur = tgt;
    } else if (tgt > cur) {
        cur += LOFI_EKO_FADE_STEP;
        if (cur > tgt) {
            cur = tgt;
        }
    } else {
        cur -= LOFI_EKO_FADE_STEP;
        if (cur < tgt) {
            cur = tgt;
        }
    }
    s_fade_gain = cur;
}

void Lofi_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mix = (float)knob[0] * d255;
    s_feedback = (float)knob[1] * d255;
    s_time_knob = (float)knob[2];
    s_bit_param = 1.0f - (float)knob[3] * d255;
    s_krush = pow3[knob[4]];
    s_sync_knob = (float)knob[5];
    s_trail_knob = (float)knob[6];
    s_fade_gain = 0.0f;

    memset(s_lpf_x_l, 0, sizeof(s_lpf_x_l));
    memset(s_lpf_y_l, 0, sizeof(s_lpf_y_l));
    memset(s_lpf_x_r, 0, sizeof(s_lpf_x_r));
    memset(s_lpf_y_r, 0, sizeof(s_lpf_y_r));

    s_current_delay_samples = lofi_eko_calc_delay_samples(
        (int32_t)s_sync_knob, (int32_t)s_time_knob, tapTempo[0]);

    s_read_idx[0] = 0;
    s_read_idx[1] = 0;
    s_write_idx[0] = 0;
    s_write_idx[1] = 0;
    s_delay_out[0] = 0.0f;
    s_delay_out[1] = 0.0f;
    s_cleared_flag = 1;

    memset(s_delay_buf, 0, sizeof(s_delay_buf));

    s_sr_counter[0] = 0.0f;
    s_sr_counter[1] = 0.0f;
    s_sr_hold[0] = 0.0f;
    s_sr_hold[1] = 0.0f;
}

void Lofi_Eko_process(float *data,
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
    s_bit_param_target = 1.0f - (float)knob[3] * d255;
    s_krush_target = pow3[knob[4]];
    s_sync_knob_target = (float)knob[5];
    s_trail_knob_target = (float)knob[6];
    s_fade_target = 1.0f;

    s_time_knob = s_time_knob_target;
    s_sync_knob = s_sync_knob_target;
    s_trail_knob = s_trail_knob_target;

    s_target_delay_samples = lofi_eko_calc_delay_samples(
        (int32_t)s_sync_knob, (int32_t)s_time_knob, tapTempo[0]);

    float mix_delta = (s_mix_target - s_mix) * LOFI_EKO_PARAM_SMOOTH;
    float fb_delta = (s_feedback_target - s_feedback) * LOFI_EKO_PARAM_SMOOTH;
    float delay_delta = (s_target_delay_samples - s_current_delay_samples) * LOFI_EKO_PARAM_SMOOTH;
    float bit_delta = (s_bit_param_target - s_bit_param) * LOFI_EKO_PARAM_SMOOTH;
    float krush_delta = (s_krush_target - s_krush) * LOFI_EKO_PARAM_SMOOTH;

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        float in_l = data[i];
        float in_r = data[i + 1];
        float out_l = in_l;
        float out_r = in_r;

        s_mix += mix_delta;
        s_feedback += fb_delta;
        s_bit_param += bit_delta;
        s_krush += krush_delta;

        if (s_sync_knob == 1.0f) {
            s_current_delay_samples = s_target_delay_samples;
        } else {
            s_current_delay_samples += delay_delta;
        }

        if (*moduleSwitch != 0) {
            float dly_in_l = in_l + s_delay_out[0] * s_feedback;
            float dly_in_r = in_r + s_delay_out[1] * s_feedback;

            s_delay_out[0] = lofi_eko_delay_channel(0, dly_in_l, s_current_delay_samples);
            s_delay_out[1] = lofi_eko_delay_channel(1, dly_in_r, s_current_delay_samples);

            lofi_eko_update_fade();

            float sr_l = lofi_eko_sample_reduce(0, s_delay_out[0], s_krush);
            float sr_r = lofi_eko_sample_reduce(1, s_delay_out[1], s_krush);

            float bc_l = lofi_eko_bitcrush(sr_l, s_bit_param);
            float bc_r = lofi_eko_bitcrush(sr_r, s_bit_param);

            float wet_l = lofi_eko_lpf_step(bc_l, s_lpf_x_l, s_lpf_y_l);
            float wet_r = lofi_eko_lpf_step(bc_r, s_lpf_x_r, s_lpf_y_r);

            s_cleared_flag = 0;
            out_l = in_l + wet_l * s_mix;
            out_r = in_r + wet_r * s_mix;
        } else if (moduleSwitch == NULL && s_trail_knob == 1.0f) {
            /*
             * Original firmware quirk (0x000460E6: cmp.w r9, #0): tests the
             * moduleSwitch pointer itself instead of *moduleSwitch, making the
             * trail DSP path unreachable for non-NULL pointers.
             */
            s_delay_out[0] = lofi_eko_delay_channel(0, s_delay_out[0] * s_feedback, s_current_delay_samples);
            s_delay_out[1] = lofi_eko_delay_channel(1, s_delay_out[1] * s_feedback, s_current_delay_samples);

            lofi_eko_update_fade();

            float sr_l = lofi_eko_sample_reduce(0, s_delay_out[0], s_krush);
            float sr_r = lofi_eko_sample_reduce(1, s_delay_out[1], s_krush);

            float bc_l = lofi_eko_bitcrush(sr_l, s_bit_param);
            float bc_r = lofi_eko_bitcrush(sr_r, s_bit_param);

            float wet_l = lofi_eko_lpf_step(bc_l, s_lpf_x_l, s_lpf_y_l);
            float wet_r = lofi_eko_lpf_step(bc_r, s_lpf_x_r, s_lpf_y_r);

            out_l = in_l + wet_l * s_mix;
            out_r = in_r + wet_r * s_mix;
        } else if (s_trail_knob == 0.0f) {
            if (s_cleared_flag == 0) {
                s_read_idx[0] = 0;
                s_write_idx[0] = 0;
                s_delay_out[0] = 0.0f;
                s_delay_out[1] = 0.0f;
                s_cleared_flag = 1;
                memset(s_delay_buf, 0, sizeof(s_delay_buf));
                s_fade_gain = 0.0f;
            }
        }

        data[i] = out_l;
        data[i + 1] = out_r;
    }
}
