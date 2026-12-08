/*
 * Telephone Line (internal: TeleLine)
 * Primary slot: FX3_MOD[23]  (size: 4852 bytes)
 * ITCM base: 0x00040400  init: 0x000408F9  process: 0x000409C1
 * DTCM base: 0x2001E000
 *
 * Lo-fi telephone handset simulator: mixes sparse Park-Miller LCG crackle
 * impulses into the mono input, shapes the bandwidth through a 7-stage
 * cascaded biquad bandpass/comb-like filter, delays through a fixed
 * 351-sample buffer, and applies a sine-modulated short delay ("Shake")
 * with +23.5 dB (15x) makeup gain to dual-mono stereo output.
 */

#include "../decompiled_effect_common.h"

#define TELELINE_FIXED_BUF_LEN 352
#define TELELINE_MOD_BUF_LEN   150
#define TELELINE_NUM_BIQUADS   7
#define TELELINE_TWO_PI        6.283185f
#define TELELINE_CRACKLE_THRESH 0.995f
#define TELELINE_CRACKLE_GAIN   0.1f
#define TELELINE_MAKEUP_GAIN    15.0f

/* 7-stage cascaded biquad numerator coefficients (PLUGIN+0x11CC) */
static const float s_tele_biquad_num[TELELINE_NUM_BIQUADS][3] = {
    { 0.412461787f, -0.823457479f, 0.411146402f },
    { 0.434599489f, -0.823457479f, 0.397247493f },
    { 0.476812214f, -0.823457479f, 0.346889704f },
    { 0.479930192f, -0.823457479f, 0.404947191f },
    { 0.510344803f, -0.823457479f, 0.347048908f },
    { 0.0928725004f, 0.321541399f, 0.731106877f },
    { 0.228471994f,  0.177096799f, 0.0148259997f },
};

/* 7-stage cascaded biquad denominator coefficients (PLUGIN+0x1220) */
static const float s_tele_biquad_den[TELELINE_NUM_BIQUADS][3] = {
    { 1.0f, -1.93337548f, 0.938831687f },
    { 1.0f, -1.93850863f, 0.956363022f },
    { 1.0f, -1.86069775f, 0.910979629f },
    { 1.0f, -1.79081702f, 0.926652372f },
    { 1.0f, -0.990075111f, 0.0502550006f },
    { 1.0f, -1.40905035f, 0.536762416f },
    { 1.0f, -1.37343693f, 0.623513818f },
};

/* DTCM state (original hardware base: FX3_MOD_RAM = 0x2001E000) */
static uint8_t s_lfo_freq_changed;                           /* FX3_MOD_RAM+0x00 */
static float s_lfo_counter;                                  /* FX3_MOD_RAM+0x04 */
static int32_t s_rng_state;                                  /* FX3_MOD_RAM+0x0C */
static int32_t s_fixed_write_idx;                            /* FX3_MOD_RAM+0x10 */
static int32_t s_fixed_read_idx;                             /* FX3_MOD_RAM+0x14 */
static int32_t s_mod_write_idx;                              /* FX3_MOD_RAM+0x18 */
static int32_t s_mod_read_idx;                               /* FX3_MOD_RAM+0x1C */
static int32_t s_mod_base_delay;                             /* FX3_MOD_RAM+0x20 */
static float s_shake_rate_norm;                              /* FX3_MOD_RAM+0x24 */
static float s_lfo_freq_prev;                                /* FX3_MOD_RAM+0x28 */
static float s_lfo_freq_cur;                                 /* FX3_MOD_RAM+0x2C */
static float s_noise_gain_disp;                              /* FX3_MOD_RAM+0x30 */
static float s_noise_gain;                                   /* FX3_MOD_RAM+0x34 */
static float s_shake_depth_target;                           /* FX3_MOD_RAM+0x38 */
static float s_shake_depth;                                  /* FX3_MOD_RAM+0x3C */
static float s_fixed_delay[TELELINE_FIXED_BUF_LEN];          /* FX3_MOD_RAM+0x40 .. 0x5BF */
static float s_mod_delay[TELELINE_MOD_BUF_LEN];              /* FX3_MOD_RAM+0x5C0 .. 0x817 */
static float s_biquad_x[TELELINE_NUM_BIQUADS][3];            /* FX3_MOD_RAM+0x818 .. 0x86B */
static float s_biquad_y[TELELINE_NUM_BIQUADS][3];            /* FX3_MOD_RAM+0x86C .. 0x8BF */

void Telephone_Line_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_noise_gain = A25[knob[0]];
    s_shake_rate_norm = 0.3f;
    s_shake_depth = B25[knob[1]] * 0.8f;

    s_fixed_write_idx = 351;
    s_fixed_read_idx = 0;
    s_mod_write_idx = 0;
    s_mod_read_idx = 0;
    s_lfo_freq_prev = 0.0f;
    s_lfo_counter = 0.0f;
    s_lfo_freq_changed = 0;
    s_mod_base_delay = 149;

    memset(s_fixed_delay, 0, sizeof(s_fixed_delay));
    memset(s_mod_delay, 0, sizeof(s_mod_delay));
    memset(s_biquad_x, 0, sizeof(s_biquad_x));
    memset(s_biquad_y, 0, sizeof(s_biquad_y));

    s_rng_state = 1;
}

void Telephone_Line_process(float *data,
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

    float noise_gain = A25[knob[0]];
    s_noise_gain_disp = noise_gain;
    s_shake_rate_norm = 0.3f;

    float shake_target = B25[knob[1]] * 0.8f;
    s_shake_depth_target = shake_target;
    s_noise_gain = noise_gain;

    /* Per-block linear slew on shake depth (step 0.001) */
    float shake = s_shake_depth;
    if (shake != shake_target) {
        if (shake_target > shake) {
            shake += 0.001f;
            if (shake > shake_target) {
                shake = shake_target;
            }
        } else {
            shake -= 0.001f;
            if (shake < shake_target) {
                shake = shake_target;
            }
        }
    }
    s_shake_depth = shake;

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch != 0) {
            float lfo_freq = 5.102041e-06f + s_shake_rate_norm * 0.0001082766f;
            s_lfo_freq_cur = lfo_freq;

            float x = data[i];

            /* Park-Miller LCG (a = 16807, m = 2^31 - 1, q = 127773, r = 2836) */
            int32_t seed = s_rng_state;
            int32_t q_div = (int32_t)((uint32_t)seed / 127773u);
            int32_t r_mod = seed - 127773 * q_div;
            int32_t next_seed = r_mod * 16807 - q_div * 2836;
            if (next_seed <= 0) {
                next_seed += 0x7FFFFFFF;
            }
            s_rng_state = next_seed;

            /* Uniform in (-1.0, +1.0); gate to sparse positive crackles >= 0.995 */
            float rand_f = ((float)(next_seed & 0x7FFFFFFF) * 2.0f) * (1.0f / 2147483648.0f) - 1.0f;
            if (rand_f < TELELINE_CRACKLE_THRESH) {
                rand_f = 0.0f;
            }
            float crackle = rand_f * TELELINE_CRACKLE_GAIN;
            s_biquad_x[0][0] = x + crackle * s_noise_gain;

            /* 7-stage cascaded Direct Form I biquad filter */
            for (int32_t k = 0; k < TELELINE_NUM_BIQUADS; k++) {
                float acc = s_biquad_x[k][0] * s_tele_biquad_num[k][0]
                          + s_biquad_x[k][1] * s_tele_biquad_num[k][1]
                          + s_biquad_x[k][2] * s_tele_biquad_num[k][2]
                          - s_biquad_y[k][1] * s_tele_biquad_den[k][1]
                          - s_biquad_y[k][2] * s_tele_biquad_den[k][2];
                float y = acc / s_tele_biquad_den[k][0];
                s_biquad_y[k][0] = y;

                s_biquad_x[k][2] = s_biquad_x[k][1];
                s_biquad_x[k][1] = s_biquad_x[k][0];
                s_biquad_y[k][2] = s_biquad_y[k][1];
                s_biquad_y[k][1] = y;

                int32_t next_k = (k + 1 == TELELINE_NUM_BIQUADS) ? 0 : (k + 1);
                s_biquad_x[next_k][0] = y;
            }
            float filtered = s_biquad_y[6][0];

            /* Fixed 351-sample pre-delay */
            s_fixed_delay[s_fixed_write_idx] = filtered;
            s_fixed_write_idx++;
            if (s_fixed_write_idx >= TELELINE_FIXED_BUF_LEN) {
                s_fixed_write_idx = 0;
            }
            float fixed_out = s_fixed_delay[s_fixed_read_idx];
            s_fixed_read_idx++;
            if (s_fixed_read_idx >= TELELINE_FIXED_BUF_LEN) {
                s_fixed_read_idx = 0;
            }

            /* Phase continuity compensation for modulated delay LFO */
            if (s_lfo_freq_prev != lfo_freq) {
                s_lfo_freq_changed = 1;
            }
            if (s_lfo_freq_changed == 1) {
                s_lfo_counter *= (s_lfo_freq_prev / lfo_freq);
                s_lfo_freq_prev = lfo_freq;
                s_lfo_freq_changed = 0;
            }

            float lfo = sinf(lfo_freq * TELELINE_TWO_PI * s_lfo_counter);
            float unipolar = (lfo + 1.0f) * 0.5f;
            float delay_samples = 10.0f + s_shake_depth * (float)(s_mod_base_delay - 20) * unipolar;

            s_lfo_counter += 1.0f;
            float period = 1.0f / s_lfo_freq_cur;
            if (s_lfo_counter > period) {
                s_lfo_counter -= period;
            }

            int32_t delay_int = (int32_t)delay_samples;
            float delay_frac = delay_samples - (float)delay_int;

            /* Modulated delay line ("Shake") with 2-point linear interpolation */
            s_mod_delay[s_mod_write_idx] = fixed_out;
            s_mod_write_idx++;
            if (s_mod_write_idx > (TELELINE_MOD_BUF_LEN - 1)) {
                s_mod_write_idx = 0;
            }

            int32_t r_idx0 = s_mod_write_idx - delay_int;
            if (r_idx0 < 0) {
                r_idx0 += TELELINE_MOD_BUF_LEN;
            }
            float tap0 = s_mod_delay[r_idx0];

            int32_t r_idx1 = r_idx0 - 1;
            if (r_idx1 < 0) {
                r_idx1 += TELELINE_MOD_BUF_LEN;
            }
            s_mod_read_idx = r_idx1;
            float tap1 = s_mod_delay[r_idx1];

            float out = (tap1 * delay_frac + tap0 * (1.0f - delay_frac)) * TELELINE_MAKEUP_GAIN;
            data[i]     = out;
            data[i + 1] = out;
        }
    }
}
