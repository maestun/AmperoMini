/*
 * Decompiled Ampero Mini DSP Effect: Sweller (internal: Sweller)
 * Primary slot: FX3_MOD[28] (1484 bytes)  |  Also in: FX1[51], FX2_DRV[51]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM base: 0x80800000 (FX3_MOD_SDRAM)
 * Entry points: Sweller_init @ 0x00040601, Sweller_process @ 0x00040679
 *
 * Architecture:
 *   Slow-gear / auto-volume-swell effect with lookahead delay line:
 *     - 3300-sample (~74.8 ms) SDRAM lookahead delay on mono input (data[i])
 *     - 800-sample (~18.1 ms) windowed peak envelope detector on sidechain (fabsf(data[i+1]))
 *     - Transient onset detector comparing relative peak rise (peak_cur - peak_prev) / peak_cur > 0.49f
 *       with an 800-sample retrigger holdoff
 *     - On trigger, slews ramp gain down to 0.0f at 0.0005f/sample during the 3300-sample lookahead mute window,
 *       then linearly ramps from 0.0f to 1.0f over (Attack_ms * 44.1f - 3300.0f) samples
 *     - Curve shaping (0: Linear, 1: Quadratic x^2, 2: Square-root sqrt(x))
 *     - Dual-mono output to data[i] and data[i + 1]
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: FX3_MOD_RAM = 0x2001E000, 80 bytes)
 * ============================================================================ */

static float s_attack_target;    /* FX3_MOD_RAM+0x000: Attack knob value (ms) */
static float s_attack_cur;       /* FX3_MOD_RAM+0x004: Active Attack knob value (ms) */
static float s_curve_target;     /* FX3_MOD_RAM+0x008: Curve selector target (0, 1, 2) */
static float s_curve_cur;        /* FX3_MOD_RAM+0x00C: Active Curve selector (0, 1, 2) */
static float s_env_gain;         /* FX3_MOD_RAM+0x010: Shaped envelope gain */
static float s_unused_14;        /* FX3_MOD_RAM+0x014: Zero-initialized reserved slot */
static float s_peak_cur;         /* FX3_MOD_RAM+0x018: Current 800-sample window peak */
static float s_peak_prev;        /* FX3_MOD_RAM+0x01C: Previous 800-sample window peak */
static float s_abs_in;           /* FX3_MOD_RAM+0x020: Current rectified input |data[i+1]| */
static int32_t s_read_idx;       /* FX3_MOD_RAM+0x024: SDRAM delay read index */
static int32_t s_write_idx;      /* FX3_MOD_RAM+0x028: SDRAM delay write index */
static float s_attack_ratio;     /* FX3_MOD_RAM+0x02C: Relative peak increase ratio */
static float s_ramp_gain;        /* FX3_MOD_RAM+0x030: Linear swell ramp state [0..1] */
static int32_t s_swell_state;    /* FX3_MOD_RAM+0x034: Swell state machine (0 = monitoring, 1 = trigger) */
static int32_t s_window_len;     /* FX3_MOD_RAM+0x038: Peak window length (800 samples) */
static int32_t s_window_cnt;     /* FX3_MOD_RAM+0x03C: Peak window sample counter */
static int32_t s_mute_cnt;       /* FX3_MOD_RAM+0x040: Lookahead mute phase counter (0..3300) */
static int32_t s_buf_len;        /* FX3_MOD_RAM+0x044: SDRAM circular buffer length (4000 floats) */
static int32_t s_hold_cnt;       /* FX3_MOD_RAM+0x048: Retrigger holdoff counter (samples) */
static int32_t s_delay_samples;  /* FX3_MOD_RAM+0x04C: Lookahead delay length (3300 samples) */

/* ============================================================================
 * SDRAM Buffer (Original hardware base: FX3_MOD_SDRAM = 0x80800000, 16000 bytes)
 * ============================================================================ */

static float s_delay_buf[4000];  /* FX3_MOD_SDRAM+0x0000..0x3E7F: Lookahead delay circular buffer */

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Sweller_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_attack_cur = (float)knob[0];
    s_curve_cur = (float)knob[1];

    memset(s_delay_buf, 0, sizeof(s_delay_buf));

    s_env_gain = 0.0f;
    s_unused_14 = 0.0f;
    s_ramp_gain = 0.0f;
    s_swell_state = 0;

    s_peak_cur = 0.0f;
    s_peak_prev = 0.0f;
    s_abs_in = 0.0f;
    s_window_len = 800;
    s_window_cnt = 0;

    s_attack_ratio = 0.0f;
    s_buf_len = 4000;
    s_hold_cnt = 0;

    s_read_idx = 0;
    s_write_idx = 0;
    s_delay_samples = 3300;
    s_mute_cnt = 0;
}

void Sweller_process(float *data,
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

    s_attack_target = (float)knob[0];
    s_curve_target = (float)knob[1];
    s_attack_cur = s_attack_target;
    s_curve_cur = s_curve_target;

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float in_l = data[i];
        float abs_r = fabsf(data[i + 1]);
        s_abs_in = abs_r;

        /* Write input to circular lookahead buffer and compute read pointer */
        int32_t w = s_write_idx;
        int32_t next_w = w + 1;
        s_delay_buf[w] = in_l;

        int32_t r = w - s_delay_samples;
        s_read_idx = r;
        s_write_idx = next_w;

        if (next_w > s_buf_len - 1) {
            s_write_idx = 0;
        }
        if (r < 0) {
            r += s_buf_len;
            s_read_idx = r;
        }
        float delayed = s_delay_buf[r];

        /* 800-sample windowed peak envelope & onset ratio calculation */
        if (s_window_cnt < s_window_len) {
            if (s_peak_cur < abs_r) {
                s_peak_cur = abs_r;
            }
            s_window_cnt++;
        } else {
            s_window_cnt = 0;
            float prev = s_peak_prev;
            float cur = s_peak_cur;
            s_peak_prev = cur;
            s_attack_ratio = (cur - prev) / cur;
            s_peak_cur = 0.0f;
        }

        /* Ramp rate after the 3300-sample lookahead period */
        float ramp_step = 1.0f / (s_attack_cur * 44.1f - (float)s_delay_samples);

        if (s_hold_cnt != 0) {
            s_hold_cnt--;
        }

        /* Transient onset trigger (with 800-sample holdoff) */
        if (s_swell_state == 0) {
            if (s_attack_ratio > 0.49f && s_hold_cnt == 0) {
                s_swell_state = 1;
                s_hold_cnt = s_window_len;
            }
        }
        if (s_swell_state == 1) {
            s_mute_cnt = 0;
            s_swell_state = 0;
        }

        /* During lookahead mute window, slew ramp_gain toward 0.0f */
        if (s_mute_cnt < s_delay_samples) {
            float g = s_ramp_gain;
            if (g != 0.0f) {
                if (g < 0.0f) {
                    g += 0.0005f;
                    if (g > 0.0f) {
                        g = 0.0f;
                    }
                } else {
                    g -= 0.0005f;
                    if (g < 0.0f) {
                        g = 0.0f;
                    }
                }
            }
            s_ramp_gain = g;
            s_mute_cnt++;
        }

        /* After mute window completes, ramp up toward 1.0f */
        float ramp = s_ramp_gain;
        if (ramp < 1.0f && s_mute_cnt >= s_delay_samples) {
            ramp += ramp_step;
            s_ramp_gain = ramp;
        }

        /* Clamp and apply Curve shaping (0: Linear, 1: x^2, 2: sqrt(x)) */
        if (ramp > 1.0f) {
            s_env_gain = 1.0f;
        } else {
            s_env_gain = ramp;
        }

        if (s_curve_cur == 1.0f) {
            s_env_gain = s_env_gain * s_env_gain;
        } else if (s_curve_cur == 2.0f) {
            s_env_gain = sqrtf(s_env_gain);
        }

        float out = delayed * s_env_gain;
        data[i] = out;
        data[i + 1] = out;
    }
}
