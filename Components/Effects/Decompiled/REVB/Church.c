/*
 * Decompiled Ampero Mini DSP Effect: Church (internal: Church)
 * Primary slot: REVB[2] (14144 bytes)
 * ITCM base: 0x00049000 | DTCM base: 0x20021800 | SDRAM base: 0x80720000
 * Entry points: Church_init @ 0x0004A775, Church_process @ 0x0004A965
 *
 * Architecture:
 *   Stereo-to-mono input sum -> 1.0 Hz LFO-modulated pre-delay line (50..150 ms,
 *   blended 50/50 with dry mono input) -> 4-channel Feedback Delay Network (FDN)
 *   with mutually-coprime delay lengths (2187, 2401, 3125, 4096 samples),
 *   4x4 orthogonal feedback matrix scaled by decay*0.7071, per-channel 2-band
 *   shelving damping biquad (+0.1 dB @ 630 Hz / -0.5 dB @ 2300 Hz), stereo tap
 *   summing (L = (y0 + y2) * 0.9, R = y1 + y3), and stereo 2nd-order Butterworth
 *   output LPF (2000 Hz, Q = 0.707).
 */

#include "../decompiled_effect_common.h"

/* Shared lookup table from MainDSP/Audio/global.c (embedded at 0x0004C044) */
extern const float pow0_5[256];

/* ============================================================================
 * Constants & Buffer Sizes
 * ============================================================================ */

#define CHURCH_SINE_TABLE_LEN   2048
#define CHURCH_PREDELAY_BUF_LEN 9000  /* 204.08 ms @ 44.1 kHz (36000 B) */
#define CHURCH_FDN_BUF_LEN      4100  /* Per-channel FDN buffer (4 x 4100 = 65600 B) */

/* ============================================================================
 * SDRAM Buffers (Original hardware base: REVB_SDRAM = 0x80720000)
 * ============================================================================ */

/* REVB_SDRAM+0x0000 (0x80720000): 2048-point sine LFO wavetable
 * Note: Original reset loop writes indices 0..2048 (2049 floats), overlapping
 *       the first float of s_predelay_buf before memclr4 zeroes s_predelay_buf.
 *       Readback wraps modulo 2048 via & 2047. */
static float s_sine_table[CHURCH_SINE_TABLE_LEN + 1];

/* REVB_SDRAM+0x2000 (0x80722000): Modulated pre-delay circular buffer (9000 floats = 36000 B) */
static float s_predelay_buf[CHURCH_PREDELAY_BUF_LEN];

/* REVB_SDRAM+0xACA0 (0x8072ACA0): 4-channel FDN delay buffers (4 x 4100 floats = 65600 B) */
static float s_fdn_buf[4][CHURCH_FDN_BUF_LEN];

/* ============================================================================
 * DTCM State (Original hardware base: REVB_RAM = 0x20021800)
 * ============================================================================ */

/* +0x00: One-shot buffer-clear guard flag when hard-bypassed (Trail OFF) */
static uint8_t s_cleared;          /* REVB_RAM+0x00 */

/* +0x04..+0x2B: Parameter targets, smoothed current values, and modulation params */
static float s_predelay_target;    /* REVB_RAM+0x04 */
static float s_predelay_cur;       /* REVB_RAM+0x08 */
static float s_decay_target;       /* REVB_RAM+0x0C */
static float s_decay_cur;          /* REVB_RAM+0x10 */
static float s_mix_target;         /* REVB_RAM+0x14 */
static float s_mix_cur;            /* REVB_RAM+0x18 */
static float s_mod_rate;           /* REVB_RAM+0x1C (fixed 1.0f Hz in process) */
static float s_mod_depth;          /* REVB_RAM+0x20 (fixed 0.15f in process) */
static float s_trail_target;       /* REVB_RAM+0x24 */
static float s_trail_cur;          /* REVB_RAM+0x28 */

/* +0x2C..+0x37: Pre-delay LFO phase & circular buffer indices */
static float   s_lfo_phase;        /* REVB_RAM+0x2C (0.0f .. 2048.0f) */
static int32_t s_predelay_wr;      /* REVB_RAM+0x30 (0 .. 8999) */
static int32_t s_predelay_rd;      /* REVB_RAM+0x34 */

/* +0x38..+0x3F: FDN 2-band shelving damping biquad denominator (a1, a2) */
static float s_damp_a[2];          /* REVB_RAM+0x38 */

/* +0x40..+0x8F: 4-channel FDN delay line state */
static int32_t s_fdn_wr[4];        /* REVB_RAM+0x40 */
static int32_t s_fdn_rd[4];        /* REVB_RAM+0x50 */
static float   s_fdn_tap0[4];      /* REVB_RAM+0x60 */
static float   s_fdn_tap1[4];      /* REVB_RAM+0x70 */
static float   s_fdn_out[4];       /* REVB_RAM+0x80 */

/* +0x90..+0xCF: 4x4 orthogonal FDN feedback matrix (scaled by decay * 0.7071f) */
static float s_fdn_mat[4][4];      /* REVB_RAM+0x90 */

/* +0xD0..+0xDF: FDN delay line lengths in samples */
static float s_fdn_delay_len[4];   /* REVB_RAM+0xD0 */

/* +0xE0..+0xEB: FDN 2-band shelving damping biquad numerator (b0, b1, b2) */
static float s_damp_b[3];          /* REVB_RAM+0xE0 */

/* +0xEC..+0x14B: Per-channel damping biquad delay registers x[0..2], y[0..2] */
static float s_damp_x[4][3];       /* REVB_RAM+0xEC, +0x104, +0x11C, +0x134 */
static float s_damp_y[4][3];       /* REVB_RAM+0xF8, +0x110, +0x128, +0x140 */

/* +0x14C..+0x163: Post-FDN 2nd-order Butterworth output LPF coefficients */
static float s_out_lpf_b[3];       /* REVB_RAM+0x14C (b0, b1, b2) */
static float s_out_lpf_a[3];       /* REVB_RAM+0x158 (a0, a1, a2 - unnormalized) */

/* +0x164..+0x193: Stereo output LPF delay registers x[0..2], y[0..2] */
static float s_out_lpf_x[2][3];    /* REVB_RAM+0x164 (L), +0x17C (R) */
static float s_out_lpf_y[2][3];    /* REVB_RAM+0x170 (L), +0x188 (R) */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static void church_update_fdn_matrix(float decay)
{
    float g = decay * 0.7071f;
    float ng = -g;

    s_fdn_mat[0][0] = 0.0f; s_fdn_mat[0][1] = g;    s_fdn_mat[0][2] = g;    s_fdn_mat[0][3] = 0.0f;
    s_fdn_mat[1][0] = ng;   s_fdn_mat[1][1] = 0.0f; s_fdn_mat[1][2] = 0.0f; s_fdn_mat[1][3] = ng;
    s_fdn_mat[2][0] = g;    s_fdn_mat[2][1] = 0.0f; s_fdn_mat[2][2] = 0.0f; s_fdn_mat[2][3] = ng;
    s_fdn_mat[3][0] = 0.0f; s_fdn_mat[3][1] = g;    s_fdn_mat[3][2] = ng;   s_fdn_mat[3][3] = 0.0f;
}

/* sub_0004B310: FDN channel delay line with +/-1.7f hard clip and linear interp */
static float church_fdn_delay_line(int ch, float in, float delay_len)
{
    int32_t d_int = (int32_t)delay_len;
    float d_frac = delay_len - (float)d_int;

    if (in >= 1.7f) {
        in = 1.7f;
    } else if (in < -1.7f) {
        in = -1.7f;
    }

    int32_t wr = s_fdn_wr[ch];
    s_fdn_buf[ch][wr] = in;
    wr++;
    s_fdn_wr[ch] = wr;

    int32_t rd = wr - d_int;
    if (rd < 0) {
        rd += CHURCH_FDN_BUF_LEN;
    }
    s_fdn_rd[ch] = rd;

    float tap0 = s_fdn_buf[ch][rd];
    s_fdn_tap0[ch] = tap0;

    if (wr > 4099) {
        s_fdn_wr[ch] = 0;
    }

    float tap1 = s_fdn_tap1[ch];
    s_fdn_tap1[ch] = tap0;

    return tap0 * (1.0f - d_frac) + tap1 * d_frac;
}

/* Direct Form I damping biquad (normalized a0 = 1) */
static inline float church_damp_biquad(int ch, float x)
{
    s_damp_x[ch][0] = x;
    float y = s_damp_b[0] * s_damp_x[ch][0]
            + s_damp_b[1] * s_damp_x[ch][1]
            + s_damp_b[2] * s_damp_x[ch][2]
            - s_damp_a[0] * s_damp_y[ch][1]
            - s_damp_a[1] * s_damp_y[ch][2];
    s_damp_y[ch][0] = y;
    s_damp_x[ch][2] = s_damp_x[ch][1];
    s_damp_x[ch][1] = s_damp_x[ch][0];
    s_damp_y[ch][2] = s_damp_y[ch][1];
    s_damp_y[ch][1] = s_damp_y[ch][0];
    return y;
}

/* Direct Form I output Butterworth LPF (unnormalized a0 = s_out_lpf_a[0]) */
static inline float church_out_lpf(int ch, float x)
{
    s_out_lpf_x[ch][0] = x;
    float y = (s_out_lpf_b[0] * s_out_lpf_x[ch][0]
             + s_out_lpf_b[1] * s_out_lpf_x[ch][1]
             + s_out_lpf_b[2] * s_out_lpf_x[ch][2]
             - s_out_lpf_a[1] * s_out_lpf_y[ch][1]
             - s_out_lpf_a[2] * s_out_lpf_y[ch][2]) / s_out_lpf_a[0];
    s_out_lpf_y[ch][0] = y;
    s_out_lpf_x[ch][2] = s_out_lpf_x[ch][1];
    s_out_lpf_x[ch][1] = s_out_lpf_x[ch][0];
    s_out_lpf_y[ch][2] = s_out_lpf_y[ch][1];
    s_out_lpf_y[ch][1] = s_out_lpf_y[ch][0];
    return y;
}

/* sub_0004B418: Initialize sine table, clear SDRAM/DTCM buffers and filter states */
static void church_reset_state(void)
{
    s_lfo_phase = 0.0f;
    for (int i = 0; i <= CHURCH_SINE_TABLE_LEN; i++) {
        float arg = (float)i * 6.2831853f * 0.00048828125f; /* 2*PI / 2048 */
        s_sine_table[i] = (float)sin((double)arg);
    }

    s_predelay_wr = 0;
    s_predelay_rd = 0;
    memset(s_predelay_buf, 0, sizeof(s_predelay_buf));

    for (int ch = 0; ch < 4; ch++) {
        s_fdn_wr[ch]   = 0;
        s_fdn_rd[ch]   = 0;
        s_fdn_tap0[ch] = 0.0f;
        s_fdn_tap1[ch] = 0.0f;
        s_fdn_out[ch]  = 0.0f;
    }

    s_cleared = 1;
    memset(s_fdn_buf, 0, sizeof(s_fdn_buf));

    /* Mutually coprime power-of-prime FDN delay lengths (3^7, 7^4, 5^5, 2^12) */
    s_fdn_delay_len[0] = 2187.0f;
    s_fdn_delay_len[1] = 2401.0f;
    s_fdn_delay_len[2] = 3125.0f;
    s_fdn_delay_len[3] = 4096.0f;

    church_update_fdn_matrix(s_decay_cur);

    memset(s_damp_x, 0, sizeof(s_damp_x));
    memset(s_damp_y, 0, sizeof(s_damp_y));
    memset(s_out_lpf_x, 0, sizeof(s_out_lpf_x));
    memset(s_out_lpf_y, 0, sizeof(s_out_lpf_y));
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

/* Church_init @ 0x0004A775 */
void Church_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mix_cur      = (float)knob[0] * d255;
    s_predelay_cur = (float)knob[1] * d255;
    s_decay_cur    = 0.4f + pow0_5[knob[2]] * 0.55f;
    s_trail_cur    = (float)knob[3];

    church_reset_state();

    /* FDN loop 2-band shelving damping biquad:
     * High shelf: -0.5 dB (10^-0.025) @ 2300 Hz (PI * 2300 / 44100 = 0.1638472 rad)
     * Low shelf:  +0.1 dB (10^+0.005) @  630 Hz (PI *  630 / 44100 = 0.04487989 rad) */
    float g_hi = powf(10.0f, -0.025f);
    float g_lo = powf(10.0f, 0.005f);
    float k_hi = tanf(0.1638472f);
    float k_lo = tanf(0.04487989f);

    float p_hi = 2.0f / (g_hi + 1.0f);
    float z_hi = 2.0f / (1.0f / g_hi + 1.0f);
    float p_lo = 2.0f / (g_lo + 1.0f);
    float z_lo = 2.0f / (1.0f / g_lo + 1.0f);

    float a_hi0 = k_hi + p_hi;
    float a_hi1 = k_hi - p_hi;
    float b_hi0 = k_hi + z_hi;
    float b_hi1 = k_hi - z_hi;

    float a_lo0 = 1.0f + k_lo * p_lo;
    float a_lo1 = k_lo * p_lo - 1.0f;
    float b_lo0 = k_lo * z_lo - 1.0f;
    float b_lo1 = 1.0f + k_lo * z_lo;

    float a0 = a_hi0 * a_lo0;
    s_damp_b[0] = (b_hi0 * b_lo0) / a0;
    s_damp_b[1] = (b_hi0 * b_lo1 + b_hi1 * b_lo0) / a0;
    s_damp_b[2] = (b_hi1 * b_lo1) / a0;
    s_damp_a[0] = (a_hi0 * a_lo1 + a_hi1 * a_lo0) / a0;
    s_damp_a[1] = (a_hi1 * a_lo1) / a0;

    /* Post-FDN 2nd-order Butterworth output LPF:
     * fc = 2000 Hz (w0 = 2*PI*2000/44100 = 0.2849517 rad), Q = 0.707 (2*Q = 1.414f) */
    const float w0 = 0.2849517f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);

    s_out_lpf_b[0] = (1.0f - cos_w0) * 0.5f;
    s_out_lpf_b[1] = 1.0f - cos_w0;
    s_out_lpf_b[2] = s_out_lpf_b[0];
    s_out_lpf_a[0] = 1.0f + alpha;
    s_out_lpf_a[1] = -2.0f * cos_w0;
    s_out_lpf_a[2] = 1.0f - alpha;
}

/* Church_process @ 0x0004A965 */
void Church_process(float *data,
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

    s_mix_target      = (float)knob[0] * d255;
    s_predelay_target = (float)knob[1] * d255;
    s_decay_target    = 0.4f + pow0_5[knob[2]] * 0.55f;
    s_trail_target    = (float)knob[3];

    s_mod_rate  = 1.0f;
    s_mod_depth = 0.15f;
    s_trail_cur = s_trail_target;

    float delta_predelay = (s_predelay_target - s_predelay_cur) * 0.00022676f;
    float delta_mix      = (s_mix_target - s_mix_cur) * 0.00022676f;

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (s_decay_cur != s_decay_target) {
            s_decay_cur = s_decay_target;
            church_update_fdn_matrix(s_decay_cur);
        }

        s_predelay_cur += delta_predelay;
        s_mix_cur      += delta_mix;

        /* Advance 1.0 Hz sine LFO */
        float mod_amp = s_mod_depth * 0.1f;
        s_lfo_phase += (s_mod_rate * 2048.0f) / 44100.0f;
        if (s_lfo_phase >= 2048.0f) {
            s_lfo_phase -= 2048.0f;
        }

        uint32_t idx0 = (uint32_t)s_lfo_phase;
        float frac = s_lfo_phase - (float)idx0;
        uint32_t idx1 = (idx0 + 1U) & 2047U;
        float lfo = s_sine_table[idx0] + frac * (s_sine_table[idx1] - s_sine_table[idx0]);

        float in_L = data[i];
        float in_R = data[i + 1];

        float base_delay = s_predelay_cur * 4410.0f;
        float mod_delay  = (1.0f - mod_amp * lfo) * 2205.0f;

        if (*moduleSwitch != 0) {
            /* Active processing */
            float mono_in = (in_L + in_R) * 0.5f;
            float delay_samples = base_delay + mod_delay;

            /* Write mono input to pre-delay circular buffer */
            int32_t d_int = (int32_t)delay_samples;
            float d_frac = delay_samples - (float)d_int;

            int32_t wr = s_predelay_wr;
            s_predelay_buf[wr] = mono_in;
            wr++;
            if (wr > 8999) {
                wr = 0;
            }
            s_predelay_wr = wr;

            int32_t rd = wr - d_int;
            if (rd < 0) {
                rd += CHURCH_PREDELAY_BUF_LEN;
            }
            float tap0 = s_predelay_buf[rd];

            rd--;
            if (rd < 0) {
                rd += CHURCH_PREDELAY_BUF_LEN;
            }
            s_predelay_rd = rd;
            float tap1 = s_predelay_buf[rd];

            float predelay_out = tap1 * d_frac + tap0 * (1.0f - d_frac);
            float tank_in = (mono_in + predelay_out) * 0.5f;

            /* 4x4 orthogonal FDN matrix + input injection */
            float fdn_in[4];
            for (int r = 0; r < 4; r++) {
                fdn_in[r] = s_fdn_mat[r][0] * s_fdn_out[0]
                          + s_fdn_mat[r][1] * s_fdn_out[1]
                          + s_fdn_mat[r][2] * s_fdn_out[2]
                          + s_fdn_mat[r][3] * s_fdn_out[3]
                          + tank_in * 0.3f;
            }

            /* 4x delay lines + per-channel 2-band shelving damping */
            float d0 = church_fdn_delay_line(0, fdn_in[0], s_fdn_delay_len[0]);
            float d1 = church_fdn_delay_line(1, fdn_in[1], s_fdn_delay_len[1]);
            float d2 = church_fdn_delay_line(2, fdn_in[2], s_fdn_delay_len[2]);
            float d3 = church_fdn_delay_line(3, fdn_in[3], s_fdn_delay_len[3]);

            s_fdn_out[0] = church_damp_biquad(0, d0);
            s_fdn_out[1] = church_damp_biquad(1, d1);
            s_fdn_out[2] = church_damp_biquad(2, d2);
            s_fdn_out[3] = church_damp_biquad(3, d3);

            /* Stereo tap sum (with 0.9f balance trim on L) + 2000 Hz Butterworth output LPF */
            float wet_L = church_out_lpf(0, (s_fdn_out[0] + s_fdn_out[2]) * 0.9f);
            float wet_R = church_out_lpf(1, s_fdn_out[1] + s_fdn_out[3]);

            /* Linear-knee 50/50 dry/wet mix */
            float mix = s_mix_cur;
            float out_L, out_R;
            if (mix < 0.5f) {
                out_L = in_L + (wet_L * mix) * 2.0f;
                out_R = in_R + (wet_R * mix) * 2.0f;
            } else {
                float dry_g = 1.0f - mix;
                out_L = wet_L + (dry_g * in_L) * 2.0f;
                out_R = wet_R + (dry_g * in_R) * 2.0f;
            }

            s_cleared = 0;
            data[i]     = out_L;
            data[i + 1] = out_R;
        } else {
            /* Bypassed */
            if (s_trail_cur == 1.0f) {
                /* Trails ON: run FDN tank with 0.0f input injection */
                float fdn_in[4];
                for (int r = 0; r < 4; r++) {
                    fdn_in[r] = s_fdn_mat[r][0] * s_fdn_out[0]
                              + s_fdn_mat[r][1] * s_fdn_out[1]
                              + s_fdn_mat[r][2] * s_fdn_out[2]
                              + s_fdn_mat[r][3] * s_fdn_out[3];
                }

                float d0 = church_fdn_delay_line(0, fdn_in[0], s_fdn_delay_len[0]);
                float d1 = church_fdn_delay_line(1, fdn_in[1], s_fdn_delay_len[1]);
                float d2 = church_fdn_delay_line(2, fdn_in[2], s_fdn_delay_len[2]);
                float d3 = church_fdn_delay_line(3, fdn_in[3], s_fdn_delay_len[3]);

                s_fdn_out[0] = church_damp_biquad(0, d0);
                s_fdn_out[1] = church_damp_biquad(1, d1);
                s_fdn_out[2] = church_damp_biquad(2, d2);
                s_fdn_out[3] = church_damp_biquad(3, d3);

                float wet_L = church_out_lpf(0, (s_fdn_out[0] + s_fdn_out[2]) * 0.9f);
                float wet_R = church_out_lpf(1, s_fdn_out[1] + s_fdn_out[3]);

                float mix = s_mix_cur;
                if (mix >= 0.5f) {
                    data[i]     = in_L + wet_L;
                    data[i + 1] = in_R + wet_R;
                } else {
                    data[i]     = in_L + (wet_L * mix) * 2.0f;
                    data[i + 1] = in_R + (wet_R * mix) * 2.0f;
                }
            } else if (s_trail_cur == 0.0f) {
                /* Trails OFF: hard bypass, clear buffers once */
                if (s_cleared == 0) {
                    church_reset_state();
                }
            }
        }
    }
}
