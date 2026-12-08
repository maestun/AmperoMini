/*
 * Decompiled Ampero Mini DSP Effect: Oceandeep (internal: Oceandeep)
 * Primary slot: REVB[7] (14076 bytes)
 * ITCM base: 0x00049000 | DTCM base: 0x20021800 | SDRAM base: 0x80720000
 * Entry points: Oceandeep_init @ 0x0004A775, Oceandeep_process @ 0x0004A951
 *
 * Architecture:
 *   Stereo-to-mono sum -> 1.0 Hz LFO-modulated pre-delay feedforward chorus
 *   (125.0 ms +/- 5.0 ms, blended 50/50 with direct mono input) -> 4-channel
 *   orthogonal Feedback Delay Network (FDN) reverb (delay lengths 2048, 2187,
 *   2401, 3125 samples) with per-channel 2-band shelving filter inside the
 *   feedback loop (-3.0 dB high-shelf cut above 682.5 Hz, +0.5 dB low-shelf
 *   boost below 400.0 Hz) -> stereo tap summing (L = (f0 + f2) * 0.75,
 *   R = f1 + f3) -> stereo 2nd-order 5 kHz RBJ low-pass output filter.
 */

#include "../decompiled_effect_common.h"

/* Shared lookup table from MainDSP/Audio/global.c (embedded at 0x0004C000) */
extern const float pow0_5[256];

/* ============================================================================
 * Constants & Buffer Sizes
 * ============================================================================ */

#define OCEANDEEP_LFO_TABLE_LEN   2048
#define OCEANDEEP_PRE_BUF_LEN     9000        /* 204.08 ms @ 44.1 kHz */
#define OCEANDEEP_FDN_BUF_LEN     3200        /* Per-channel FDN buffer (4 x 3200 = 51200 B) */
#define OCEANDEEP_SMOOTH_COEFF    0.00022676f /* ~1 / 4410 (100 ms ramp @ 44.1 kHz) */

/* ============================================================================
 * SDRAM Buffers (Original hardware base: REVB_SDRAM = 0x80720000)
 * ============================================================================ */

/* REVB_SDRAM+0x0000 (0x80720000): 2048-point sine LUT (reset writes 2049 entries;
 * index 2048 overlaps +0x2000 before memclr4 zeroes s_pre_delay_buf; runtime wraps & 2047) */
static float s_sine_table[OCEANDEEP_LFO_TABLE_LEN + 1];

/* REVB_SDRAM+0x2000 (0x80722000): Modulated pre-delay circular buffer (9000 floats = 36000 B) */
static float s_pre_delay_buf[OCEANDEEP_PRE_BUF_LEN];

/* REVB_SDRAM+0xACA0 (0x8072ACA0): 4-channel FDN delay buffers (4 x 3200 floats = 51200 B) */
static float s_fdn_buf[4][OCEANDEEP_FDN_BUF_LEN];

/* ============================================================================
 * DTCM State (Original hardware base: REVB_RAM = 0x20021800)
 * ============================================================================ */

/* +0x00: One-shot buffer-clear flag when hard-bypassed (Trail OFF) */
static uint8_t s_cleared;                /* REVB_RAM+0x00 */

/* +0x04..+0x27: Parameters (current & target) */
static float   s_pre_delay;              /* REVB_RAM+0x04 (fixed 0.75f in process) */
static float   s_decay_target;           /* REVB_RAM+0x08 */
static float   s_decay_cur;              /* REVB_RAM+0x0C */
static float   s_mix_target;             /* REVB_RAM+0x10 */
static float   s_mix_cur;                /* REVB_RAM+0x14 */
static float   s_mod_rate;               /* REVB_RAM+0x18 (fixed 1.0f Hz in process) */
static float   s_mod_depth;              /* REVB_RAM+0x1C (fixed 1.0f in process) */
static float   s_trail_target;           /* REVB_RAM+0x20 */
static float   s_trail_cur;              /* REVB_RAM+0x24 */

/* +0x28..+0x33: LFO phase & pre-delay indices */
static float   s_lfo_phase;              /* REVB_RAM+0x28 (0.0f .. 2048.0f) */
static int32_t s_pre_write_idx;          /* REVB_RAM+0x2C */
static int32_t s_pre_read_idx;           /* REVB_RAM+0x30 */

/* +0x34..+0x3B: 2-band shelving filter denominator coefficients (a1, a2) */
static float   s_shelf_a[2];             /* REVB_RAM+0x34 */

/* +0x3C..+0x8B: 4-channel FDN delay line state */
static int32_t s_fdn_write_idx[4];       /* REVB_RAM+0x3C */
static int32_t s_fdn_read_idx[4];        /* REVB_RAM+0x4C */
static float   s_fdn_tap0[4];            /* REVB_RAM+0x5C */
static float   s_fdn_tap1[4];            /* REVB_RAM+0x6C */
static float   s_fdn_out[4];             /* REVB_RAM+0x7C */

/* +0x8C..+0xCB: 4x4 orthogonal FDN feedback matrix (scaled by decay * 0.7071f) */
static float   s_fdn_mat[4][4];          /* REVB_RAM+0x8C */

/* +0xCC..+0xDB: FDN delay line lengths in samples */
static float   s_fdn_delay_len[4];       /* REVB_RAM+0xCC */

/* +0xDC..+0xE7: 2-band shelving filter numerator coefficients (b0, b1, b2) */
static float   s_shelf_b[3];             /* REVB_RAM+0xDC */

/* +0xE8..+0x147: Per-channel FDN shelving biquad state x[0..2], y[0..2] */
static float   s_shelf_x[4][3];          /* REVB_RAM+0xE8, +0x100, +0x118, +0x130 */
static float   s_shelf_y[4][3];          /* REVB_RAM+0xF4, +0x10C, +0x124, +0x13C */

/* +0x148..+0x15F: Stereo output 2nd-order RBJ LPF coefficients (5000 Hz, Q=0.707) */
static float   s_out_lpf_b[3];           /* REVB_RAM+0x148 (b0, b1, b2) */
static float   s_out_lpf_a[3];           /* REVB_RAM+0x154 (a0, a1, a2) */

/* +0x160..+0x18F: Stereo output LPF state x[0..2], y[0..2] for L and R */
static float   s_out_lpf_x[2][3];        /* REVB_RAM+0x160 (L), +0x178 (R) */
static float   s_out_lpf_y[2][3];        /* REVB_RAM+0x16C (L), +0x184 (R) */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

/* Rebuild 4x4 orthogonal FDN matrix scaled by decay * 0.7071f */
static void oceandeep_update_matrix(float decay)
{
    float g = decay * 0.7071f;

    s_fdn_mat[0][0] =  0.0f;  s_fdn_mat[0][1] =  g;     s_fdn_mat[0][2] =  g;     s_fdn_mat[0][3] =  0.0f;
    s_fdn_mat[1][0] = -g;     s_fdn_mat[1][1] =  0.0f;  s_fdn_mat[1][2] =  0.0f;  s_fdn_mat[1][3] = -g;
    s_fdn_mat[2][0] =  g;     s_fdn_mat[2][1] =  0.0f;  s_fdn_mat[2][2] =  0.0f;  s_fdn_mat[2][3] = -g;
    s_fdn_mat[3][0] =  0.0f;  s_fdn_mat[3][1] =  g;     s_fdn_mat[3][2] = -g;     s_fdn_mat[3][3] =  0.0f;
}

/* sub_0004B2D0: Single FDN delay line with [-1.7f, +1.7f] input clamp & linear frac interp */
static float oceandeep_fdn_delay_line(int ch, float x, float delay_len)
{
    int32_t d_int  = (int32_t)delay_len;
    float   d_frac = delay_len - (float)d_int;

    if (x >= 1.7f) {
        x = 1.7f;
    } else if (x < -1.7f) {
        x = -1.7f;
    }

    int32_t w = s_fdn_write_idx[ch];
    s_fdn_buf[ch][w] = x;
    w += 1;
    s_fdn_write_idx[ch] = w;

    int32_t r = w - d_int;
    if (r < 0) {
        r += OCEANDEEP_FDN_BUF_LEN;
    }
    s_fdn_read_idx[ch] = r;

    float cur_tap = s_fdn_buf[ch][r];
    s_fdn_tap0[ch] = cur_tap;

    if (w >= OCEANDEEP_FDN_BUF_LEN) {
        s_fdn_write_idx[ch] = 0;
    }

    float prev_tap = s_fdn_tap1[ch];
    s_fdn_tap1[ch] = cur_tap;

    return cur_tap * (1.0f - d_frac) + prev_tap * d_frac;
}

/* sub_0004B3D8: Populate sine LUT, zero all delay buffers and filter states, init FDN lengths & matrix */
static void oceandeep_reset_buffers(void)
{
    s_lfo_phase = 0.0f;
    for (int i = 0; i < OCEANDEEP_LFO_TABLE_LEN + 1; i++) {
        s_sine_table[i] = (float)sin((double)((float)i * 6.283185f * 0.0004882812f));
    }

    s_pre_write_idx = 0;
    s_pre_read_idx  = 0;
    memset(s_pre_delay_buf, 0, sizeof(s_pre_delay_buf));

    for (int ch = 0; ch < 4; ch++) {
        s_fdn_write_idx[ch] = 0;
        s_fdn_read_idx[ch]  = 0;
        s_fdn_tap0[ch]      = 0.0f;
        s_fdn_tap1[ch]      = 0.0f;
        s_fdn_out[ch]       = 0.0f;
    }

    s_cleared = 1;
    memset(s_fdn_buf, 0, sizeof(s_fdn_buf));

    /* Mutually prime power-of-prime delay lengths: 2^11, 3^7, 7^4, 5^5 */
    s_fdn_delay_len[0] = 2048.0f;
    s_fdn_delay_len[1] = 2187.0f;
    s_fdn_delay_len[2] = 2401.0f;
    s_fdn_delay_len[3] = 3125.0f;

    oceandeep_update_matrix(s_decay_cur);

    memset(s_shelf_x, 0, sizeof(s_shelf_x));
    memset(s_shelf_y, 0, sizeof(s_shelf_y));
    memset(s_out_lpf_x, 0, sizeof(s_out_lpf_x));
    memset(s_out_lpf_y, 0, sizeof(s_out_lpf_y));
}

/* Direct-Form I biquad for FDN per-channel 2-band shelf (normalized a0 = 1) */
static inline float oceandeep_shelf_biquad(int ch, float in)
{
    float *x = s_shelf_x[ch];
    float *y = s_shelf_y[ch];

    x[0] = in;
    y[0] = s_shelf_b[0] * x[0] + s_shelf_b[1] * x[1] + s_shelf_b[2] * x[2]
         - s_shelf_a[0] * y[1] - s_shelf_a[1] * y[2];

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

/* Direct-Form I biquad for stereo output 5 kHz RBJ LPF (divides by a0) */
static inline float oceandeep_out_lpf(int ch, float in)
{
    float *x = s_out_lpf_x[ch];
    float *y = s_out_lpf_y[ch];

    x[0] = in;
    y[0] = (s_out_lpf_b[0] * x[0] + s_out_lpf_b[1] * x[1] + s_out_lpf_b[2] * x[2]
          - s_out_lpf_a[1] * y[1] - s_out_lpf_a[2] * y[2]) / s_out_lpf_a[0];

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

/* Oceandeep_init @ 0x0004A775 */
void Oceandeep_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mix_cur   = (float)knob[0] * d255;
    s_decay_cur = 0.5f + pow0_5[knob[1]] * 0.4f;
    s_trail_cur = (float)knob[2];

    oceandeep_reset_buffers();

    /* Design fixed 2-band shelving biquad for FDN loop:
     *   High shelf: -3.0 dB (10^(-0.15)) at fH = 682.5 Hz (wH = 2*pi*682.5/44100 = 0.09723977)
     *   Low shelf:  +0.5 dB (10^(+0.025)) at fL = 400.0 Hz (wL = 2*pi*400.0/44100 = 0.05699034)
     */
    float gH = powf(10.0f, -0.15f);
    float gL = powf(10.0f, 0.025f);
    float wH = sinf(0.09723977f);
    float wL = sinf(0.05699034f);

    float A_H = 2.0f / (gH + 1.0f);
    float B_H = 2.0f / (1.0f / gH + 1.0f);
    float A_L = 2.0f / (gL + 1.0f);
    float B_L = 2.0f / (1.0f / gL + 1.0f);

    float dH0 = wH + A_H;
    float dH1 = wH - A_H;
    float nH0 = wH + B_H;
    float nH1 = wH - B_H;

    float dL0 = 1.0f + wL * A_L;
    float dL1 = wL * A_L - 1.0f;
    float nL0 = 1.0f + wL * B_L;
    float nL1 = wL * B_L - 1.0f;

    float a0 = dH0 * dL0;
    s_shelf_b[0] = (nH0 * nL1) / a0;
    s_shelf_b[1] = (nH0 * nL0 + nH1 * nL1) / a0;
    s_shelf_b[2] = (nH1 * nL0) / a0;
    s_shelf_a[0] = (dH0 * dL1 + dH1 * dL0) / a0;
    s_shelf_a[1] = (dH1 * dL1) / a0;

    /* Design fixed 2nd-order RBJ LPF for stereo output:
     *   fc = 5000 Hz (w0 = 2*pi*5000/44100 = 0.7123793), Q = 0.707 (2*Q = 1.414)
     */
    float w0    = 0.7123793f;
    float alpha = sinf(w0) / 1.414f;
    float c0    = cosf(w0);

    s_out_lpf_b[0] = (1.0f - c0) * 0.5f;
    s_out_lpf_b[1] =  1.0f - c0;
    s_out_lpf_b[2] = s_out_lpf_b[0];
    s_out_lpf_a[0] =  1.0f + alpha;
    s_out_lpf_a[1] = -2.0f * c0;
    s_out_lpf_a[2] =  1.0f - alpha;
}

/* Oceandeep_process @ 0x0004A951 */
void Oceandeep_process(float *data,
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

    s_mix_target   = (float)knob[0] * d255;
    s_decay_target = 0.5f + pow0_5[knob[1]] * 0.4f;
    s_trail_target = (float)knob[2];

    /* Fixed voicing constants for Oceandeep */
    s_pre_delay = 0.750f;
    s_mod_rate  = 1.0f;
    s_mod_depth = 1.0f;
    s_trail_cur = s_trail_target;

    float mix_step = (s_mix_target - s_mix_cur) * OCEANDEEP_SMOOTH_COEFF;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (s_decay_cur != s_decay_target) {
            s_decay_cur = s_decay_target;
            oceandeep_update_matrix(s_decay_cur);
        }

        s_mix_cur += mix_step;

        /* Advance 1.0 Hz sine LFO over 2048-entry table */
        float mod_amp = s_mod_depth * 0.1f;
        float phase   = s_lfo_phase + (s_mod_rate * (float)OCEANDEEP_LFO_TABLE_LEN) / FS;
        s_lfo_phase   = phase;
        if (phase >= (float)OCEANDEEP_LFO_TABLE_LEN) {
            phase -= (float)OCEANDEEP_LFO_TABLE_LEN;
            s_lfo_phase = phase;
        }

        uint32_t idx0 = (uint32_t)phase;
        uint32_t idx1 = (idx0 + 1U) & 2047U;
        float lfo_frac = phase - (float)idx0;
        float lfo_val  = s_sine_table[idx0] + lfo_frac * (s_sine_table[idx1] - s_sine_table[idx0]);

        float base_pre  = s_pre_delay * 4410.0f;
        float mod_delay = (1.0f - mod_amp * lfo_val) * 2205.0f;

        float in_L = data[i];
        float in_R = data[i + 1];

        if (*moduleSwitch != 0) {
            /* Active processing */
            float mono_in = (in_L + in_R) * 0.5f;

            /* Modulated pre-delay line (9000-sample circular buffer, linear interp) */
            float pre_samples = base_pre + mod_delay;
            int32_t d_int     = (int32_t)pre_samples;
            float d_frac      = pre_samples - (float)d_int;

            int32_t pw = s_pre_write_idx;
            s_pre_delay_buf[pw] = mono_in;
            pw += 1;
            s_pre_write_idx = pw;
            if (pw > OCEANDEEP_PRE_BUF_LEN - 1) {
                pw = 0;
                s_pre_write_idx = 0;
            }

            int32_t pr = pw - d_int;
            if (pr < 0) {
                pr += OCEANDEEP_PRE_BUF_LEN;
            }
            float y0 = s_pre_delay_buf[pr];

            pr -= 1;
            if (pr < 0) {
                pr += OCEANDEEP_PRE_BUF_LEN;
            }
            s_pre_read_idx = pr;
            float y1 = s_pre_delay_buf[pr];

            float pre_out = y1 * d_frac + y0 * (1.0f - d_frac);

            /* 50/50 chorus-like mix of direct mono input and modulated pre-delay */
            float fdn_in = (mono_in + pre_out) * 0.5f;

            /* 4x4 orthogonal FDN feedback matrix + 0.3x input injection */
            float prev0 = s_fdn_out[0];
            float prev1 = s_fdn_out[1];
            float prev2 = s_fdn_out[2];
            float prev3 = s_fdn_out[3];

            float x0 = s_fdn_mat[0][0] * prev0 + s_fdn_mat[0][1] * prev1
                     + s_fdn_mat[0][2] * prev2 + s_fdn_mat[0][3] * prev3 + fdn_in * 0.3f;
            float x1 = s_fdn_mat[1][0] * prev0 + s_fdn_mat[1][1] * prev1
                     + s_fdn_mat[1][2] * prev2 + s_fdn_mat[1][3] * prev3 + fdn_in * 0.3f;
            float x2 = s_fdn_mat[2][0] * prev0 + s_fdn_mat[2][1] * prev1
                     + s_fdn_mat[2][2] * prev2 + s_fdn_mat[2][3] * prev3 + fdn_in * 0.3f;
            float x3 = s_fdn_mat[3][0] * prev0 + s_fdn_mat[3][1] * prev1
                     + s_fdn_mat[3][2] * prev2 + s_fdn_mat[3][3] * prev3 + fdn_in * 0.3f;

            /* 4 FDN delay lines */
            float d0 = oceandeep_fdn_delay_line(0, x0, s_fdn_delay_len[0]);
            float d1 = oceandeep_fdn_delay_line(1, x1, s_fdn_delay_len[1]);
            float d2 = oceandeep_fdn_delay_line(2, x2, s_fdn_delay_len[2]);
            float d3 = oceandeep_fdn_delay_line(3, x3, s_fdn_delay_len[3]);

            /* Per-channel 2-band shelving filter inside FDN loop */
            float f0 = oceandeep_shelf_biquad(0, d0);
            float f1 = oceandeep_shelf_biquad(1, d1);
            float f2 = oceandeep_shelf_biquad(2, d2);
            float f3 = oceandeep_shelf_biquad(3, d3);

            s_fdn_out[0] = f0;
            s_fdn_out[1] = f1;
            s_fdn_out[2] = f2;
            s_fdn_out[3] = f3;

            /* Stereo tap summing (L scaled by 0.75f) -> 5 kHz RBJ output LPF */
            float wet_L = oceandeep_out_lpf(0, (f0 + f2) * 0.750f);
            float wet_R = oceandeep_out_lpf(1, f1 + f3);

            /* 50/50 constant-boost wet/dry crossfade */
            float mix = s_mix_cur;
            float out_L, out_R;
            if (mix < 0.5f) {
                out_L = in_L + (wet_L * mix) * 2.0f;
                out_R = in_R + (wet_R * mix) * 2.0f;
            } else {
                float dry_scale = 1.0f - mix;
                out_L = wet_L + (dry_scale * in_L) * 2.0f;
                out_R = wet_R + (dry_scale * in_R) * 2.0f;
            }

            s_cleared   = 0;
            data[i]     = out_L;
            data[i + 1] = out_R;
        } else {
            /* Bypassed */
            if (s_trail_cur == 1.0f) {
                /* Trail ON: feed zero into FDN so existing reverb tail decays naturally */
                float prev0 = s_fdn_out[0];
                float prev1 = s_fdn_out[1];
                float prev2 = s_fdn_out[2];
                float prev3 = s_fdn_out[3];

                float x0 = s_fdn_mat[0][0] * prev0 + s_fdn_mat[0][1] * prev1
                         + s_fdn_mat[0][2] * prev2 + s_fdn_mat[0][3] * prev3;
                float x1 = s_fdn_mat[1][0] * prev0 + s_fdn_mat[1][1] * prev1
                         + s_fdn_mat[1][2] * prev2 + s_fdn_mat[1][3] * prev3;
                float x2 = s_fdn_mat[2][0] * prev0 + s_fdn_mat[2][1] * prev1
                         + s_fdn_mat[2][2] * prev2 + s_fdn_mat[2][3] * prev3;
                float x3 = s_fdn_mat[3][0] * prev0 + s_fdn_mat[3][1] * prev1
                         + s_fdn_mat[3][2] * prev2 + s_fdn_mat[3][3] * prev3;

                float d0 = oceandeep_fdn_delay_line(0, x0, s_fdn_delay_len[0]);
                float d1 = oceandeep_fdn_delay_line(1, x1, s_fdn_delay_len[1]);
                float d2 = oceandeep_fdn_delay_line(2, x2, s_fdn_delay_len[2]);
                float d3 = oceandeep_fdn_delay_line(3, x3, s_fdn_delay_len[3]);

                float f0 = oceandeep_shelf_biquad(0, d0);
                float f1 = oceandeep_shelf_biquad(1, d1);
                float f2 = oceandeep_shelf_biquad(2, d2);
                float f3 = oceandeep_shelf_biquad(3, d3);

                s_fdn_out[0] = f0;
                s_fdn_out[1] = f1;
                s_fdn_out[2] = f2;
                s_fdn_out[3] = f3;

                float wet_L = oceandeep_out_lpf(0, (f0 + f2) * 0.750f);
                float wet_R = oceandeep_out_lpf(1, f1 + f3);

                /* Trail mix always preserves unity dry signal */
                float mix = s_mix_cur;
                if (mix >= 0.5f) {
                    data[i]     = in_L + wet_L;
                    data[i + 1] = in_R + wet_R;
                } else {
                    data[i]     = in_L + (wet_L * mix) * 2.0f;
                    data[i + 1] = in_R + (wet_R * mix) * 2.0f;
                }
            } else if (s_trail_cur == 0.0f) {
                /* Trail OFF: hard bypass, clear reverb state once */
                if (s_cleared == 0) {
                    oceandeep_reset_buffers();
                }
            }
        }
    }
}
