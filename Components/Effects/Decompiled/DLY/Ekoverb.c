/*
 * Decompiled Ampero Mini DSP Effect: Ekoverb (internal: Ekoverb)
 * Primary slot: DLY[15] (11280 bytes)
 * ITCM base: 0x00045400 | DTCM base: 0x20020800 | SDRAM base: 0x80420000
 * Entry points: Ekoverb_init @ 0x00045F51, Ekoverb_process @ 0x000461D1
 *
 * Architecture:
 *   Mono interpolated delay line (up to 4.0 s, 176400 samples @ 44.1 kHz)
 *   feeding into a 4-channel Feedback Delay Network (FDN) stereo reverb
 *   with mutually-prime power-of-prime delay lengths (2048, 2187, 2401, 3125),
 *   orthogonal 4x4 feedback matrix, and per-line 2nd-order Butterworth LPF
 *   (Hi Cut, 500 Hz - 5000 Hz).
 */

#include "../decompiled_effect_common.h"

/* Shared lookup table from MainDSP/Audio/global.c (embedded at 0x00047A38) */
extern const float pow0_5[256];

/* ============================================================================
 * Constants & Buffer Sizes
 * ============================================================================ */

#define EKOVERB_DLY_MAX_SAMPLES 176400  /* 4.0 s @ 44.1 kHz */
#define EKOVERB_DLY_MIN_SAMPLES 882.0f  /* 20 ms @ 44.1 kHz */
#define EKOVERB_RVB_BUF_LEN     3200    /* Per-channel FDN buffer size (4 x 3200 = 51200 B) */

/* ============================================================================
 * SDRAM Buffers (Original hardware base: 0x80420000)
 * ============================================================================ */

/* DLY_SDRAM+0x00000 (0x80420000): Mono delay circular buffer (176400 floats = 0xAC440 B)
 * Note: Original init/clear calls memclr4(0x80420000, 0x00158880), clearing past the
 *       single channel before clearing the FDN buffer separately. */
static float s_dly_buf[EKOVERB_DLY_MAX_SAMPLES];

/* DLY_SDRAM+0xAC440 (0x804CC440): 4-channel FDN reverb delay buffers (4 x 3200 floats = 51200 B) */
static float s_rvb_buf[4][EKOVERB_RVB_BUF_LEN];

/* ============================================================================
 * DTCM State (Original hardware base: DLY_RAM = 0x20020800)
 * ============================================================================ */

/* +0x00..+0x01: One-shot clear flags when hard-bypassed (Trail OFF) */
static uint8_t s_delay_cleared;   /* DLY_RAM+0x00 */
static uint8_t s_reverb_cleared;  /* DLY_RAM+0x01 */

/* +0x04..+0x48: Current & target parameter states */
static float s_dly_mix_cur;       /* DLY_RAM+0x04 */
static float s_dly_mix_target;    /* DLY_RAM+0x08 */
static float s_feedback_cur;      /* DLY_RAM+0x0C */
static float s_feedback_target;   /* DLY_RAM+0x10 */
static float s_time_cur;          /* DLY_RAM+0x14 */
static float s_time_target;       /* DLY_RAM+0x18 */
static float s_rvb_mix_cur;       /* DLY_RAM+0x1C */
static float s_rvb_mix_target;    /* DLY_RAM+0x20 */
static float s_decay_cur;         /* DLY_RAM+0x24 */
static float s_decay_target;      /* DLY_RAM+0x28 */
static float s_hi_cut_cur;        /* DLY_RAM+0x2C (1.0 - knob[4]/255) */
static float s_hi_cut_target;     /* DLY_RAM+0x30 */
static float s_sync_cur;          /* DLY_RAM+0x34 */
static float s_sync_target;       /* DLY_RAM+0x38 */
static float s_trail_cur;         /* DLY_RAM+0x3C */
static float s_trail_target;      /* DLY_RAM+0x40 */
static float s_fade_target;       /* DLY_RAM+0x44 (always 1.0f in process) */
static float s_fade_cur;          /* DLY_RAM+0x48 (anti-click fade-in ramp after init/clear) */

/* +0x4C..+0x64: Main delay line state */
static float   s_delay_samples_target; /* DLY_RAM+0x4C */
static float   s_delay_samples_cur;    /* DLY_RAM+0x50 */
static int32_t s_dly_write_idx;        /* DLY_RAM+0x54 */
static int32_t s_dly_read_idx;         /* DLY_RAM+0x58 */
static float   s_dly_tap0;             /* DLY_RAM+0x5C */
static float   s_dly_tap1;             /* DLY_RAM+0x60 */
static float   s_dly_out;              /* DLY_RAM+0x64 */

/* +0x68..+0x6F: 2nd-order Butterworth LPF feedback coefficients (a1, a2) */
static float s_rvb_lpf_a[2];           /* DLY_RAM+0x68 */

/* +0x70..+0xBF: 4-channel FDN delay line state */
static int32_t s_rvb_write_idx[4];     /* DLY_RAM+0x70 */
static int32_t s_rvb_read_idx[4];      /* DLY_RAM+0x80 */
static float   s_rvb_tap0[4];          /* DLY_RAM+0x90 */
static float   s_rvb_tap1[4];          /* DLY_RAM+0xA0 */
static float   s_rvb_out[4];           /* DLY_RAM+0xB0 */

/* +0xC0..+0xFF: 4x4 orthogonal FDN feedback matrix (scaled by decay * 0.7071f) */
static float s_fdn_mat[4][4];          /* DLY_RAM+0xC0 */

/* +0x100..+0x10F: FDN delay line lengths in samples */
static float s_rvb_delay_len[4];       /* DLY_RAM+0x100 */

/* +0x110..+0x11B: 2nd-order Butterworth LPF feedforward coefficients (b0, b1, b2) */
static float s_rvb_lpf_b[3];           /* DLY_RAM+0x110 */

/* +0x11C..+0x17B: Per-channel biquad delay registers x[0..2] and y[0..2] */
static float s_rvb_lpf_x[4][3];        /* DLY_RAM+0x11C, +0x134, +0x14C, +0x164 */
static float s_rvb_lpf_y[4][3];        /* DLY_RAM+0x128, +0x140, +0x158, +0x170 */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

/* Clamp signal to [-1.7f, +1.7f] before delay-line write */
static inline float ekoverb_clip(float x)
{
    if (x >= 1.7f) {
        return 1.7f;
    }
    if (x < -1.7f) {
        return -1.7f;
    }
    return x;
}

/* Linear ramp helper (step = 0.0005f/sample for s_fade_cur) */
static inline float ekoverb_ramp(float cur, float target, float step)
{
    if (cur != target) {
        if (target > cur) {
            cur += step;
            if (cur > target) {
                cur = target;
            }
        } else {
            cur -= step;
            if (cur < target) {
                cur = target;
            }
        }
    }
    return cur;
}

/*
 * sub_00046D30: Compute 2nd-order Butterworth LPF (Q = 0.707) via bilinear transform.
 * Cutoff frequency: fc = 500 Hz + hi_cut_cur * 4500 Hz (range 500 Hz .. 5000 Hz).
 * Original binary promotes to double for tan() then converts back to float.
 */
static void ekoverb_update_lpf_coeffs(void)
{
    float fc = 500.0f + s_hi_cut_cur * 4500.0f;
    float k = (float)tan((double)(fc * 3.1415927f / 44100.0f));
    float k2 = k * k;
    const float q = 0.707f;
    const float sqrt2 = 1.414f;

    float a0 = q * k2 + k + q;
    float inv_a0 = 1.0f / a0;

    float b0 = (q * k2) * inv_a0;
    s_rvb_lpf_b[0] = b0;
    s_rvb_lpf_b[1] = 2.0f * b0;
    s_rvb_lpf_b[2] = b0;

    s_rvb_lpf_a[0] = (sqrt2 * (k2 - 1.0f)) * inv_a0;
    s_rvb_lpf_a[1] = (q * k2 - k + q) * inv_a0;
}

/* Update the 4x4 orthogonal FDN feedback matrix scaled by s_decay_cur * 0.7071f */
static void ekoverb_update_fdn_matrix(void)
{
    float g = s_decay_cur * 0.7071f;
    float ng = -g;

    s_fdn_mat[0][0] = 0.0f; s_fdn_mat[0][1] = g;    s_fdn_mat[0][2] = g;    s_fdn_mat[0][3] = 0.0f;
    s_fdn_mat[1][0] = ng;   s_fdn_mat[1][1] = 0.0f; s_fdn_mat[1][2] = 0.0f; s_fdn_mat[1][3] = ng;
    s_fdn_mat[2][0] = g;    s_fdn_mat[2][1] = 0.0f; s_fdn_mat[2][2] = 0.0f; s_fdn_mat[2][3] = ng;
    s_fdn_mat[3][0] = 0.0f; s_fdn_mat[3][1] = g;    s_fdn_mat[3][2] = ng;   s_fdn_mat[3][3] = 0.0f;
}

/*
 * sub_00046F1C: Compute delay time in samples from Time knob, Sync switch, and tapTempo (ms).
 * Clamped to [882.0f, 176400.0f] samples (20 ms .. 4000 ms @ 44.1 kHz).
 */
static float ekoverb_calc_delay_samples(int32_t sync, int32_t time_knob, uint16_t tap_tempo)
{
    float samples;

    if (sync == 1) {
        float mult = 1.0f;
        switch (time_knob) {
        case 0:  mult = 4.0f;        break; /* 1/1  */
        case 1:  mult = 2.0f;        break; /* 1/2  */
        case 2:  mult = 3.0f;        break; /* 1/2D */
        case 3:  mult = 1.33333325f; break; /* 1/2T (4/3) */
        case 4:  mult = 1.0f;        break; /* 1/4  */
        case 5:  mult = 1.5f;        break; /* 1/4D */
        case 6:  mult = 0.66666669f; break; /* 1/4T (2/3) */
        case 7:  mult = 0.5f;        break; /* 1/8  */
        case 8:  mult = 0.75f;       break; /* 1/8D */
        case 9:  mult = 0.33333331f; break; /* 1/8T (1/3) */
        case 10: mult = 0.25f;       break; /* 1/16 */
        default: mult = 1.0f;        break;
        }
        samples = ((float)tap_tempo * 44.1f) * mult;
    } else {
        samples = (float)time_knob * 44.1f;
    }

    if (samples > 176400.0f) {
        return 176400.0f;
    }
    if (samples < EKOVERB_DLY_MIN_SAMPLES) {
        return EKOVERB_DLY_MIN_SAMPLES;
    }
    return samples;
}

/*
 * sub_00046E1C: Write/read one FDN reverb delay channel with [-1.7, +1.7] clip,
 * anti-click fade scaling, and linear fractional interpolation.
 */
static float ekoverb_rvb_delay_line(int ch, float in_val, float delay_len)
{
    int32_t d_int = (int32_t)delay_len;
    float frac = delay_len - (float)d_int;

    float clipped = ekoverb_clip(in_val) * s_fade_cur;

    int32_t w = s_rvb_write_idx[ch];
    s_rvb_buf[ch][w] = clipped;
    w++;
    if (w >= EKOVERB_RVB_BUF_LEN) {
        w = 0;
    }
    s_rvb_write_idx[ch] = w;

    int32_t r = w - d_int;
    if (r < 0) {
        r += EKOVERB_RVB_BUF_LEN;
    }
    s_rvb_read_idx[ch] = r;

    float y0 = s_rvb_buf[ch][r];
    s_rvb_tap0[ch] = y0;

    r--;
    if (r < 0) {
        r += EKOVERB_RVB_BUF_LEN;
    }
    s_rvb_read_idx[ch] = r;

    float y1 = s_rvb_buf[ch][r];
    s_rvb_tap1[ch] = y1;

    return y0 * (1.0f - frac) + y1 * frac;
}

/* Process one sample through the 2nd-order Butterworth LPF for FDN channel ch */
static float ekoverb_rvb_biquad(int ch, float x_in)
{
    float *x = s_rvb_lpf_x[ch];
    float *y = s_rvb_lpf_y[ch];

    x[0] = x_in;
    float out = s_rvb_lpf_b[0] * x[0]
              + s_rvb_lpf_b[1] * x[1]
              + s_rvb_lpf_b[2] * x[2]
              - s_rvb_lpf_a[0] * y[1]
              - s_rvb_lpf_a[1] * y[2];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;

    return out;
}

/* Clear main delay line buffer and state */
static void ekoverb_clear_delay(void)
{
    s_dly_write_idx = 0;
    s_dly_read_idx = 0;
    s_dly_tap0 = 0.0f;
    s_dly_tap1 = 0.0f;
    s_dly_out = 0.0f;
    memset(s_dly_buf, 0, sizeof(s_dly_buf));
    s_delay_cleared = 1;
}

/* Clear 4-channel FDN reverb buffers and state */
static void ekoverb_clear_reverb(void)
{
    for (int ch = 0; ch < 4; ch++) {
        s_rvb_write_idx[ch] = 0;
        s_rvb_read_idx[ch] = 0;
        s_rvb_tap0[ch] = 0.0f;
        s_rvb_tap1[ch] = 0.0f;
        s_rvb_out[ch] = 0.0f;
    }
    memset(s_rvb_buf, 0, sizeof(s_rvb_buf));
    s_reverb_cleared = 1;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Ekoverb_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_dly_mix_cur  = (float)knob[0] * d255;
    s_feedback_cur = (float)knob[1] * d255;
    s_time_cur     = (float)knob[2];
    s_rvb_mix_cur  = (float)knob[3] * d255;
    s_hi_cut_cur   = 1.0f - (float)knob[4] * d255;
    s_decay_cur    = 0.5f + pow0_5[knob[5]] * 0.45f;
    s_sync_cur     = (float)knob[6];
    s_trail_cur    = (float)knob[7];
    s_fade_cur     = 0.0f;

    ekoverb_clear_delay();
    ekoverb_update_lpf_coeffs();
    ekoverb_clear_reverb();

    /* Mutually-prime powers of primes: 2^11, 3^7, 7^4, 5^5 */
    s_rvb_delay_len[0] = 2048.0f;
    s_rvb_delay_len[1] = 2187.0f;
    s_rvb_delay_len[2] = 2401.0f;
    s_rvb_delay_len[3] = 3125.0f;

    ekoverb_update_fdn_matrix();

    s_delay_samples_cur = ekoverb_calc_delay_samples((int32_t)s_sync_cur,
                                                     (int32_t)s_time_cur,
                                                     tapTempo[0]);

    memset(s_rvb_lpf_x, 0, sizeof(s_rvb_lpf_x));
    memset(s_rvb_lpf_y, 0, sizeof(s_rvb_lpf_y));
}

void Ekoverb_process(float *data,
                     uint16_t frameSize,
                     uint16_t *knob,
                     uchar *bypassType,
                     uchar *moduleSwitch,
                     uint16_t *tapTempo,
                     uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    /* Read target parameters from knobs */
    s_dly_mix_target  = (float)knob[0] * d255;
    s_feedback_target = (float)knob[1] * d255;
    s_time_target     = (float)knob[2];
    s_rvb_mix_target  = (float)knob[3] * d255;
    s_hi_cut_target   = 1.0f - (float)knob[4] * d255;
    s_decay_target    = 0.5f + pow0_5[knob[5]] * 0.45f;
    s_sync_target     = (float)knob[6];
    s_trail_target    = (float)knob[7];
    s_fade_target     = 1.0f;

    s_time_cur  = s_time_target;
    s_sync_cur  = s_sync_target;
    s_trail_cur = s_trail_target;

    s_delay_samples_target = ekoverb_calc_delay_samples((int32_t)s_sync_cur,
                                                        (int32_t)s_time_cur,
                                                        tapTempo[0]);

    /* Per-sample smoothing increments (~100 ms time constant = 1 / 4410) */
    const float smooth_k = 0.00022676f;
    float step_dly_mix  = (s_dly_mix_target       - s_dly_mix_cur)       * smooth_k;
    float step_feedback = (s_feedback_target      - s_feedback_cur)      * smooth_k;
    float step_delay    = (s_delay_samples_target - s_delay_samples_cur) * smooth_k;
    float step_rvb_mix  = (s_rvb_mix_target       - s_rvb_mix_cur)       * smooth_k;
    float step_hi_cut   = (s_hi_cut_target        - s_hi_cut_cur)        * smooth_k;
    float step_decay    = (s_decay_target         - s_decay_cur)         * smooth_k;

    for (int i = 0; i < (int)frameSize; i += 2) {
        float in_l = data[i];
        float in_r = data[i + 1];

        s_dly_mix_cur  += step_dly_mix;
        s_feedback_cur += step_feedback;
        s_rvb_mix_cur  += step_rvb_mix;

        if (s_sync_cur == 1.0f) {
            s_delay_samples_cur = s_delay_samples_target;
        } else {
            s_delay_samples_cur += step_delay;
        }

        if (s_hi_cut_cur != s_hi_cut_target) {
            s_hi_cut_cur += step_hi_cut;
            ekoverb_update_lpf_coeffs();
        }

        if (s_decay_cur != s_decay_target) {
            s_decay_cur += step_decay;
            ekoverb_update_fdn_matrix();
        }

        if (*moduleSwitch != 0) {
            /* Active processing: delay + FDN reverb */
            float dly_in = in_l + s_dly_out * s_feedback_cur;
            float dly_clipped = ekoverb_clip(dly_in) * s_fade_cur;

            int32_t d_int = (int32_t)s_delay_samples_cur;
            float frac = s_delay_samples_cur - (float)d_int;

            int32_t w = s_dly_write_idx;
            s_dly_buf[w] = dly_clipped;
            w++;
            if (w > (EKOVERB_DLY_MAX_SAMPLES - 1)) {
                w = 0;
            }
            s_dly_write_idx = w;

            int32_t r = w - d_int;
            if (r < 0) {
                r += EKOVERB_DLY_MAX_SAMPLES;
            }
            s_dly_read_idx = r;

            float tap0 = s_dly_buf[r];
            s_dly_tap0 = tap0;

            r--;
            if (r < 0) {
                r += EKOVERB_DLY_MAX_SAMPLES;
            }
            s_dly_read_idx = r;

            float tap1 = s_dly_buf[r];
            s_dly_tap1 = tap1;

            s_dly_out = tap0 * (1.0f - frac) + tap1 * frac;

            s_fade_cur = ekoverb_ramp(s_fade_cur, s_fade_target, 0.0005f);

            /* 4x4 FDN feedback matrix multiply + 0.3 * dly_in injection */
            float fdn_in[4];
            for (int row = 0; row < 4; row++) {
                fdn_in[row] = s_fdn_mat[row][0] * s_rvb_out[0]
                            + s_fdn_mat[row][1] * s_rvb_out[1]
                            + s_fdn_mat[row][2] * s_rvb_out[2]
                            + s_fdn_mat[row][3] * s_rvb_out[3]
                            + dly_in * 0.3f;
            }

            float dly_wet = s_dly_out * s_dly_mix_cur;

            /* 4 FDN delay lines followed by per-line 2nd-order Butterworth LPF */
            float rvb_raw[4];
            for (int ch = 0; ch < 4; ch++) {
                rvb_raw[ch] = ekoverb_rvb_delay_line(ch, fdn_in[ch], s_rvb_delay_len[ch]);
            }
            for (int ch = 0; ch < 4; ch++) {
                s_rvb_out[ch] = ekoverb_rvb_biquad(ch, rvb_raw[ch]);
            }

            float rvb_l = (s_rvb_out[0] + s_rvb_out[2]) * s_rvb_mix_cur;
            float rvb_r = (s_rvb_out[1] + s_rvb_out[3]) * s_rvb_mix_cur;

            s_delay_cleared = 0;
            s_reverb_cleared = 0;

            data[i]     = (in_l + dly_wet) + rvb_l;
            data[i + 1] = (in_r + dly_wet) + rvb_r;
        } else if (s_trail_cur == 1.0f) {
            /* Bypassed with Trail ON: cut dry input to delay/reverb, let tails ring out */
            float dly_fb = s_dly_out * s_feedback_cur;
            float dly_clipped = ekoverb_clip(dly_fb) * s_fade_cur;

            int32_t d_int = (int32_t)s_delay_samples_cur;
            float frac = s_delay_samples_cur - (float)d_int;

            int32_t w = s_dly_write_idx;
            s_dly_buf[w] = dly_clipped;
            w++;
            if (w > (EKOVERB_DLY_MAX_SAMPLES - 1)) {
                w = 0;
            }
            s_dly_write_idx = w;

            int32_t r = w - d_int;
            if (r < 0) {
                r += EKOVERB_DLY_MAX_SAMPLES;
            }
            s_dly_read_idx = r;

            float tap0 = s_dly_buf[r];
            s_dly_tap0 = tap0;

            r--;
            if (r < 0) {
                r += EKOVERB_DLY_MAX_SAMPLES;
            }
            s_dly_read_idx = r;

            float tap1 = s_dly_buf[r];
            s_dly_tap1 = tap1;

            s_dly_out = tap0 * (1.0f - frac) + tap1 * frac;

            s_fade_cur = ekoverb_ramp(s_fade_cur, s_fade_target, 0.0005f);

            float fdn_in[4];
            for (int row = 0; row < 4; row++) {
                fdn_in[row] = s_fdn_mat[row][0] * s_rvb_out[0]
                            + s_fdn_mat[row][1] * s_rvb_out[1]
                            + s_fdn_mat[row][2] * s_rvb_out[2]
                            + s_fdn_mat[row][3] * s_rvb_out[3]
                            + dly_fb * 0.3f;
            }

            float dly_wet = s_dly_out * s_dly_mix_cur;

            float rvb_raw[4];
            for (int ch = 0; ch < 4; ch++) {
                rvb_raw[ch] = ekoverb_rvb_delay_line(ch, fdn_in[ch], s_rvb_delay_len[ch]);
            }
            for (int ch = 0; ch < 4; ch++) {
                s_rvb_out[ch] = ekoverb_rvb_biquad(ch, rvb_raw[ch]);
            }

            float rvb_l = (s_rvb_out[0] + s_rvb_out[2]) * s_rvb_mix_cur;
            float rvb_r = (s_rvb_out[1] + s_rvb_out[3]) * s_rvb_mix_cur;

            data[i]     = (in_l + dly_wet) + rvb_l;
            data[i + 1] = (in_r + dly_wet) + rvb_r;
        } else if (s_trail_cur == 0.0f) {
            /* Bypassed with Trail OFF: pass dry and clear buffers once */
            data[i]     = in_l;
            data[i + 1] = in_r;

            if (!s_delay_cleared) {
                ekoverb_clear_delay();
                s_fade_cur = 0.0f;
            }
            if (!s_reverb_cleared) {
                ekoverb_clear_reverb();
                s_fade_cur = 0.0f;
            }
        }
    }
}
