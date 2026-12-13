/*
 * Decompiled Ampero Mini DSP Effect: Classic PS (internal: ClassicPS)
 * Primary slot: FX3_MOD[29] (10432 bytes)  |  Also in: FX1[20], FX2_DRV[36]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM base: 0x80800000 (FX3_MOD_SDRAM)
 * Entry points: Classic_PS_init @ 0x000411B1, Classic_PS_process @ 0x000414C5
 *
 * Architecture:
 *   Whammy-style monophonic pitch shifter with time-domain PSOLA / zero-crossing
 *   AMDF pitch tracking and raised-cosine splice crossfading:
 *     - 6 Range presets mapping Position [0..1] across semitone intervals:
 *         0: 0..-24, 1: 0..-12, 2: 0..+12, 3: 0..+24, 4: -12..+12, 5: -24..+24
 *     - Pre-conditioning 20 Hz 2nd-order Butterworth HPF
 *     - Pitch-adaptive 2nd-order Butterworth anti-aliasing LPF:
 *         fc = min(22000, (44100 / 2.001) / ratio)
 *     - 4000-sample SDRAM delay buffer with block shift (256 samples)
 *     - Zero-crossing + AMDF fundamental period estimator (runs every 64 samples)
 *       with 3-point median/stability smoother and octave-jump guard
 *     - Onset/transient envelope follower (100-sample ring buffer, 100 ms holdoff)
 *     - Fractional-delay linear interpolation with raised-cosine splice crossfade
 *     - Quadratic dry/wet Mix + slewed output Level
 *     - Dual-mono output to data[i] and data[i + 1]
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x2680: 1.0f / 255.0f */
static const float kClassicPsInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: FX3_MOD_RAM = 0x2001E000, 964 bytes)
 * ============================================================================ */

static float s_pos_target;       /* FX3_MOD_RAM+0x000: Target Position [0..1] */
static float s_pos_cur;          /* FX3_MOD_RAM+0x004: Slewed Position [0..1] (+-0.01f/sample) */
static float s_semi_min;         /* FX3_MOD_RAM+0x008: Range start semitones */
static float s_semi_max;         /* FX3_MOD_RAM+0x00C: Range end semitones */
static float s_mix_target;       /* FX3_MOD_RAM+0x010: Target Mix [0..1] */
static float s_mix_cur;          /* FX3_MOD_RAM+0x014: Slewed Mix [0..1] (+-0.001f*frameSize) */
static float s_level_target;     /* FX3_MOD_RAM+0x018: Target Level [0..1] */
static float s_level_cur;        /* FX3_MOD_RAM+0x01C: Slewed Level [0..1] (+-0.001f*frameSize) */
static float s_unused_20;        /* FX3_MOD_RAM+0x020: Initialized to 1.0f */
static float s_fs;               /* FX3_MOD_RAM+0x024: Sample rate (44100.0f) */
static float s_ratio_cached;     /* FX3_MOD_RAM+0x028: Cached pitch ratio for LPF update */
static int32_t s_shift_chunk;    /* FX3_MOD_RAM+0x02C: Buffer shift size (256 samples) */
static int32_t s_write_idx;      /* FX3_MOD_RAM+0x030: Delay buffer write cursor */
static float s_read_pos;         /* FX3_MOD_RAM+0x034: Fractional delay read cursor */
static int32_t s_zc_count;       /* FX3_MOD_RAM+0x038: Number of stored zero-crossings */
static float s_est_period;       /* FX3_MOD_RAM+0x03C: Smoothed pitch period (samples) */
static int32_t s_min_period;     /* FX3_MOD_RAM+0x040: Minimum search period (30 samples) */
static int32_t s_max_period;     /* FX3_MOD_RAM+0x044: Maximum lookback window (220 samples) */
static int32_t s_zc_found;       /* FX3_MOD_RAM+0x048: Local extremum armed flag */
static int32_t s_zc_flag1;       /* FX3_MOD_RAM+0x04C: Frame init flag */
static int32_t s_zc_flag2;       /* FX3_MOD_RAM+0x050: Peak-window refresh trigger */
static float s_pos_peak;         /* FX3_MOD_RAM+0x054: Forward window peak amplitude */
static float s_neg_peak;         /* FX3_MOD_RAM+0x058: Backward window peak amplitude */
static float s_xfade_cnt;        /* FX3_MOD_RAM+0x05C: Splice crossfade sample counter */
static int32_t s_xfade_active;   /* FX3_MOD_RAM+0x060: Splice crossfade active flag */
static float s_read_pos2;        /* FX3_MOD_RAM+0x064: Secondary crossfade read cursor */
static float s_xfade_len;        /* FX3_MOD_RAM+0x068: Crossfade full-period parameter (2*fade_len) */
static int32_t s_pitch_timer;    /* FX3_MOD_RAM+0x06C: Sample counter for 64-sample pitch update */
static float s_amdf_period;      /* FX3_MOD_RAM+0x070: Raw AMDF pitch period estimate (samples) */
static int32_t s_onset_flag;     /* FX3_MOD_RAM+0x074: Current onset threshold state */
static int32_t s_onset_trig;     /* FX3_MOD_RAM+0x078: Rising-edge onset trigger */
static int32_t s_onset_prev;     /* FX3_MOD_RAM+0x07C: Previous onset threshold state */
static int32_t s_transient_flag; /* FX3_MOD_RAM+0x080: Current transient threshold state */
static int32_t s_transient_trig; /* FX3_MOD_RAM+0x084: Rising-edge transient trigger */
static int32_t s_transient_prev; /* FX3_MOD_RAM+0x088: Previous transient threshold state */
static int32_t s_holdoff_cnt;    /* FX3_MOD_RAM+0x08C: 100 ms (4410 samples) transient holdoff */
static int32_t s_env_idx;        /* FX3_MOD_RAM+0x090: Envelope ring buffer write index (0..99) */
static int32_t s_last_onset_zc;  /* FX3_MOD_RAM+0x094: Buffer index of most recent onset */
static int32_t s_zc_best_idx;    /* FX3_MOD_RAM+0x098: Index of anchor zero-crossing in s_zc_pos */
static int32_t s_zc_last_idx;    /* FX3_MOD_RAM+0x09C: Index of candidate zero-crossing */

static float s_range_min[6];     /* FX3_MOD_RAM+0x0A0..0x0B4: Semitone start per Range preset */
static float s_range_max[6];     /* FX3_MOD_RAM+0x0B8..0x0CC: Semitone end per Range preset */

/* Dynamic anti-aliasing LPF (normalized biquad coeffs, +0xD0..+0x120) */
static float s_lpf_a[2];         /* FX3_MOD_RAM+0x0D0..0x0D4: LPF a1, a2 */
static float s_lpf_b[3];         /* FX3_MOD_RAM+0x0DC..0x0E4: LPF b0, b1, b2 */
static float s_lpf_x[3];         /* FX3_MOD_RAM+0x0E8..0x0F0: LPF x[0..2] */
static float s_lpf_y[3];         /* FX3_MOD_RAM+0x10C..0x114: LPF y[0..2] */

/* Fixed 20 Hz pre-HPF (normalized biquad coeffs, +0x130..+0x15C) */
static float s_hpf_a[2];         /* FX3_MOD_RAM+0x130..0x134: HPF a1, a2 */
static float s_hpf_b[3];         /* FX3_MOD_RAM+0x13C..0x144: HPF b0, b1, b2 */
static float s_hpf_x[3];         /* FX3_MOD_RAM+0x148..0x150: HPF x[0..2] */
static float s_hpf_y[3];         /* FX3_MOD_RAM+0x154..0x15C: HPF y[0..2] */

static float s_zc_pos[50];       /* FX3_MOD_RAM+0x160..0x227: Zero-crossing positions */
static float s_zc_recent[3];     /* FX3_MOD_RAM+0x228..0x230: Last 3 period estimates for smoothing */
static float s_env_ring[100];    /* FX3_MOD_RAM+0x234..0x3C3: 100-sample envelope history */

/* ============================================================================
 * SDRAM Buffer (Original hardware base: FX3_MOD_SDRAM = 0x80800000, 16000 bytes)
 * ============================================================================ */

static float s_delay_buf[4000];  /* FX3_MOD_SDRAM+0x0000..0x3E7F: Pitch shifter delay line */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float classic_ps_slew(float cur, float target, float step)
{
    if (cur == target) {
        return cur;
    }
    if (cur < target) {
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
    return cur;
}

static void classic_ps_update_lpf(float fc)
{
    float w0 = fc * 2.267574e-05f * 6.283185f;
    float alpha = sinf(w0) / 1.414f;
    float inv_a0 = 1.0f / (alpha + 1.0f);
    float cos_w0 = cosf(w0);

    float b0 = (1.0f - cos_w0) * 0.5f * inv_a0;
    float b1 = (1.0f - cos_w0) * inv_a0;
    float a1 = (cos_w0 * -2.0f) * inv_a0;
    float a2 = (1.0f - alpha) * inv_a0;

    s_lpf_b[0] = b0;
    s_lpf_b[1] = b1;
    s_lpf_b[2] = b0;
    s_lpf_a[0] = a1;
    s_lpf_a[1] = a2;
}

static float classic_ps_biquad_norm(float x,
                                    const float b[3],
                                    const float a[2],
                                    float x_hist[3],
                                    float y_hist[3])
{
    x_hist[0] = x;
    float y = b[0] * x
            + b[1] * x_hist[1]
            + b[2] * x_hist[2]
            - a[0] * y_hist[1]
            - a[1] * y_hist[2];
    y_hist[0] = y;

    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

/* sub_00041E30: Delay buffer write, zero-crossing tracking, and AMDF period estimator */
static float classic_ps_pitch_detect(float x, float ratio)
{
    int32_t w = s_write_idx;
    s_delay_buf[w] = x;

    int32_t max_per = s_max_period;
    int32_t center = w - max_per;
    int32_t last_onset = s_last_onset_zc;

    float s_p2 = s_delay_buf[center + 2];
    float s_p1 = s_delay_buf[center + 1];
    float s_0  = s_delay_buf[center];
    float s_m1 = s_delay_buf[center - 1];
    float s_m2 = s_delay_buf[center - 2];
    float s_m3 = s_delay_buf[center - 3];
    float s_m4 = s_delay_buf[center - 4];

    /* Detect strict 7-point local extremum to arm zero-crossing anchor */
    if (s_zc_found == 0) {
        int is_pos_peak = (s_m1 > s_0 && s_m1 > s_m2 && s_m1 > s_m3 &&
                           s_m1 > s_m4 && s_m1 > s_p1 && s_m1 > s_p2 && s_m1 > 0.0f);
        int is_neg_peak = (s_m1 < s_0 && s_m1 < s_m2 && s_m1 < s_m3 &&
                           s_m1 < s_m4 && s_m1 < s_p1 && s_m1 < s_p2 && s_m1 < 0.0f);

        if (is_pos_peak || is_neg_peak) {
            if (s_zc_flag2 != 0) {
                float fwd_peak = 0.0f;
                int32_t fwd_best = center + 1;
                int32_t fwd_iters = ((w + 1) - (center + 1) + 2) / 3;
                for (int32_t k = 0; k < fwd_iters; k++) {
                    int32_t idx = (center + 1) + k * 3;
                    float a = fabsf(s_delay_buf[idx]);
                    if (a > fwd_peak) {
                        fwd_peak = a;
                        fwd_best = idx;
                    }
                }
                s_pos_peak = fabsf(s_delay_buf[fwd_best]);

                float bwd_peak = 0.0f;
                int32_t bwd_start = w - 2 * max_per + 1;
                int32_t bwd_best = bwd_start;
                int32_t bwd_iters = ((center + 1) - bwd_start + 2) / 3;
                for (int32_t k = 0; k < bwd_iters; k++) {
                    int32_t idx = bwd_start + k * 3;
                    float a = fabsf(s_delay_buf[idx]);
                    if (a > bwd_peak) {
                        bwd_peak = a;
                        bwd_best = idx;
                    }
                }
                s_neg_peak = fabsf(s_delay_buf[bwd_best]);
                s_zc_flag2 = 0;
            }

            float thresh = (last_onset > 0) ? 0.05f : 0.3f;
            float mag = fabsf(s_m1);
            if (mag > thresh * s_neg_peak || mag > thresh * s_pos_peak) {
                s_zc_found = 1;
                if (s_zc_last_idx > 0) {
                    s_zc_best_idx = s_zc_last_idx;
                }
            } else {
                s_zc_found = 0;
            }
            s_zc_last_idx = -1;
        }
    }

    if (s_pitch_timer < 64) {
        s_pitch_timer++;
    }

    /* Record zero-crossing position with fractional linear interpolation */
    if (s_0 * s_m1 < 0.0f) {
        float frac = s_m1 / (s_m1 - s_0);
        float zc_pos = frac + (float)w - (float)max_per - 1.0f;
        int32_t cnt = s_zc_count;
        s_zc_pos[cnt] = zc_pos;
        s_zc_count = cnt + 1;

        if (s_zc_found != 0) {
            s_zc_last_idx = cnt;
            s_zc_found = 0;
        }

        if (s_zc_count >= 50) {
            memmove(&s_zc_pos[0], &s_zc_pos[1], 49 * sizeof(float));
            s_zc_pos[49] = 0.0f;
            s_zc_count--;
            if (s_zc_best_idx > 0) {
                s_zc_best_idx--;
            }
            s_zc_last_idx--;
            if (s_zc_best_idx < 10 && s_zc_count > 10) {
                s_zc_best_idx = s_zc_count - 1;
            }
        }
    }

    /* Every 64 samples, run AMDF pitch period estimation across candidate zero-crossings */
    if (s_pitch_timer >= 64) {
        s_pitch_timer = 0;

        int32_t step = 2;
        int32_t depth = 40;
        if (last_onset > 0 && ratio > 1.0f) {
            step = 4;
            depth = 20;
        }

        int32_t limit = s_zc_count - step - depth;
        int32_t min_j = (limit < 1 ? 0 : limit - 1) - 1;
        int32_t j = s_zc_best_idx - step;

        float min_amdf = 10000.0f;
        float best_period = 0.0f;

        while (j > min_j) {
            float anchor_zc = s_zc_pos[s_zc_best_idx];
            float cand_zc = s_zc_pos[j];
            float cand_period = anchor_zc - cand_zc;

            if (cand_period >= (float)s_min_period && (float)s_max_period <= cand_zc) {
                if ((double)cand_period > (double)s_amdf_period * 4.5 &&
                    s_amdf_period > 30.0f && last_onset <= 0) {
                    break;
                }

                if ((double)cand_period < (double)s_amdf_period / 2.5 &&
                    s_amdf_period > 500.0f && last_onset <= 0) {
                    j -= 2;
                    continue;
                }

                int32_t win = (2 * s_max_period + 3) / 4;
                float amdf = 1.0f;

                if (win > 0) {
                    int32_t idx1 = (int32_t)cand_zc - s_max_period;
                    int32_t idx2 = (int32_t)anchor_zc - s_max_period;
                    for (int32_t k = 0; k < win; k++) {
                        amdf += fabsf(s_delay_buf[idx1 + k * 4] - s_delay_buf[idx2 + k * 4]);
                    }
                }

                if (fabsf(cand_period / s_amdf_period - 1.0f) <= 0.02f) {
                    amdf = (float)((double)amdf * 0.8);
                }

                if (amdf < min_amdf) {
                    min_amdf = amdf;
                    best_period = cand_period;
                }
            }
            j -= 2;
        }

        if (best_period != 0.0f) {
            float r = best_period / s_amdf_period;
            if (s_holdoff_cnt != 0 ||
                (fabsf(r - 2.0f) > 0.03f && fabsf(r - 3.0f) > 0.03f && fabsf(r - 4.0f) > 0.03f)) {
                s_amdf_period = best_period;
            }
        }
    }

    return s_amdf_period;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Classic_PS_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_range_min[0] = 0.0f;
    s_range_min[1] = 0.0f;
    s_range_min[2] = 0.0f;
    s_range_min[3] = 0.0f;
    s_range_min[4] = -12.0f;
    s_range_min[5] = -24.0f;

    s_range_max[0] = -24.0f;
    s_range_max[1] = -12.0f;
    s_range_max[2] = 12.0f;
    s_range_max[3] = 24.0f;
    s_range_max[4] = 12.0f;
    s_range_max[5] = 24.0f;

    s_level_cur = (float)knob[3] * kClassicPsInv255;
    s_level_target = s_level_cur;

    s_pos_cur = (float)knob[1] * kClassicPsInv255;
    s_pos_target = s_pos_cur;

    s_semi_min = s_range_min[knob[0]];
    s_semi_max = s_range_max[knob[0]];

    s_mix_cur = (float)knob[2] * kClassicPsInv255;
    s_mix_target = s_mix_cur;

    s_unused_20 = 1.0f;
    s_fs = 44100.0f;
    s_ratio_cached = 1.0f;

    for (int i = 0; i < 3; i++) {
        s_hpf_x[i] = 0.0f;
        s_hpf_y[i] = 0.0f;
        s_lpf_x[i] = 0.0f;
        s_lpf_y[i] = 0.0f;
        s_zc_recent[i] = 0.0f;
    }

    /* Fixed 20 Hz 2nd-order Butterworth HPF (w0 = 2*pi*20 / 44100 = 0.002849517) */
    const float w0_hpf = 0.002849517f;
    float alpha_hpf = sinf(w0_hpf) / 1.414f;
    float inv_a0_hpf = 1.0f / (alpha_hpf + 1.0f);
    float cos_hpf = cosf(w0_hpf);
    s_hpf_b[0] = (cos_hpf + 1.0f) * 0.5f * inv_a0_hpf;
    s_hpf_b[1] = (-1.0f - cos_hpf) * inv_a0_hpf;
    s_hpf_b[2] = s_hpf_b[0];
    s_hpf_a[0] = (cos_hpf * -2.0f) * inv_a0_hpf;
    s_hpf_a[1] = (1.0f - alpha_hpf) * inv_a0_hpf;

    /* Initial 22 kHz 2nd-order Butterworth LPF (w0 = 3.134469) */
    const float w0_lpf = 3.134469f;
    float alpha_lpf = sinf(w0_lpf) / 1.414f;
    float inv_a0_lpf = 1.0f / (alpha_lpf + 1.0f);
    float cos_lpf = cosf(w0_lpf);
    s_lpf_b[0] = (1.0f - cos_lpf) * 0.5f * inv_a0_lpf;
    s_lpf_b[1] = (1.0f - cos_lpf) * inv_a0_lpf;
    s_lpf_b[2] = s_lpf_b[0];
    s_lpf_a[0] = (cos_lpf * -2.0f) * inv_a0_lpf;
    s_lpf_a[1] = (1.0f - alpha_lpf) * inv_a0_lpf;

    s_shift_chunk = 256;
    s_write_idx = 3744;
    s_max_period = (int32_t)(s_fs * 0.005f);
    s_read_pos = (float)(3744 - s_max_period);

    memset(s_zc_pos, 0, sizeof(s_zc_pos));
    memset(s_delay_buf, 0, sizeof(s_delay_buf));
    memset(s_env_ring, 0, sizeof(s_env_ring));

    s_zc_best_idx = 0;
    s_zc_last_idx = 0;
    s_zc_flag1 = 0;
    s_zc_flag2 = 0;
    s_pos_peak = 0.0f;
    s_neg_peak = 0.0f;
    s_zc_count = 0;
    s_est_period = 0.0f;
    s_zc_found = 0;
    s_min_period = 30;
    s_xfade_cnt = 0.0f;
    s_xfade_active = 0;
    s_read_pos2 = 0.0f;
    s_xfade_len = (float)s_max_period;

    s_pitch_timer = 0;
    s_amdf_period = 100.0f;
    s_onset_flag = 0;
    s_onset_trig = 0;
    s_onset_prev = 0;
    s_transient_flag = 0;
    s_transient_trig = 0;
    s_transient_prev = 0;
    s_holdoff_cnt = 0;
    s_env_idx = 0;
    s_last_onset_zc = 0;
}

void Classic_PS_process(float *data,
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

    s_semi_min = s_range_min[knob[0]];
    s_semi_max = s_range_max[knob[0]];

    float pos_t = (float)knob[1] * kClassicPsInv255;
    float mix_t = (float)knob[2] * kClassicPsInv255;
    float lvl_t = (float)knob[3] * kClassicPsInv255;

    s_pos_target = pos_t;
    s_mix_target = mix_t;
    s_level_target = lvl_t;

    s_zc_flag1 = 1;
    s_zc_flag2 = 1;

    float block_step = (float)frameSize * 0.001f;
    s_level_cur = classic_ps_slew(s_level_cur, lvl_t, block_step);
    s_mix_cur = classic_ps_slew(s_mix_cur, mix_t, block_step);

    float semi = s_semi_min + s_pos_cur * (s_semi_max - s_semi_min);
    float ratio = powf(2.0f, semi / 12.0f);

    if (ratio != s_ratio_cached) {
        float fc = (s_fs / 2.001f) / ratio;
        if (fc > 22000.0f) {
            fc = 22000.0f;
        }
        classic_ps_update_lpf(fc);
        s_ratio_cached = ratio;
    }

    float xfade_scale = ratio * 256.0f;

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        s_pos_cur = classic_ps_slew(s_pos_cur, s_pos_target, 0.01f);

        float in_l = data[i];
        float y_hpf = classic_ps_biquad_norm(in_l, s_hpf_b, s_hpf_a, s_hpf_x, s_hpf_y);
        float y_lpf = classic_ps_biquad_norm(y_hpf, s_lpf_b, s_lpf_a, s_lpf_x, s_lpf_y);

        float period = classic_ps_pitch_detect(y_lpf, ratio);

        /* 3-point stability smoother on pitch period */
        if (period != s_zc_recent[0]) {
            float p1 = s_zc_recent[0];
            float p2 = s_zc_recent[1];
            s_zc_recent[2] = p2;
            s_zc_recent[1] = p1;
            s_zc_recent[0] = period;

            if (fabsf(period - p1) / period <= 0.03f &&
                fabsf(period - p2) / period <= 0.03f) {
                s_est_period = (period + p1 + p2) / 3.0f;
            } else {
                s_est_period = period;
            }
        }

        if (s_holdoff_cnt > 0) {
            s_holdoff_cnt--;
        }

        /* Advance fractional delay read pointer */
        s_read_pos += ratio;
        if (ratio == 1.0f && ((float)s_write_idx - s_read_pos) > 100.0f) {
            s_read_pos += 0.0001f;
        }

        /* Pitch-synchronous splice trigger (up-shift vs down-shift) */
        if (ratio > 1.0f) {
            if ((float)s_write_idx - s_read_pos < (float)s_max_period) {
                float old_read = s_read_pos;
                s_read_pos2 = old_read;
                s_xfade_cnt = 0.0f;

                if (s_est_period != 0.0f) {
                    s_read_pos = old_read - s_est_period;
                } else {
                    s_read_pos = old_read - 100.0f;
                }

                s_xfade_active = 1;
                s_xfade_len = xfade_scale;

                if ((float)s_write_idx - old_read < xfade_scale) {
                    s_xfade_len = (float)s_write_idx - old_read;
                }
                if (old_read - s_read_pos < s_xfade_len) {
                    s_xfade_len = old_read - s_read_pos;
                }
                if (s_read_pos >= (float)s_last_onset_zc) {
                    s_last_onset_zc = -1;
                }
            }
        } else if (s_est_period > 0.0f) {
            float lag = (float)(s_write_idx - (int32_t)s_read_pos);
            if (lag > s_est_period + 20.0f && s_xfade_active == 0) {
                s_read_pos2 = s_read_pos;
                s_xfade_cnt = 0.0f;
                s_xfade_active = 1;
                s_xfade_len = xfade_scale;

                float target_lag = (float)(s_write_idx - (int32_t)s_read_pos);
                if (target_lag > s_est_period + 20.0f) {
                    target_lag = s_est_period + 20.0f;
                }
                while ((float)(s_write_idx - (int32_t)s_read_pos) > target_lag) {
                    s_read_pos += s_est_period;
                }
            }
        }

        /* Linear interpolation + raised-cosine splice crossfade */
        int32_t idx1 = (int32_t)s_read_pos;
        float frac1 = s_read_pos - (float)idx1;
        float ps_out;

        if (s_xfade_active != 0) {
            float phase = (s_xfade_cnt * 6.283185f) / s_xfade_len;
            float w1 = (1.0f - cosf(phase)) * 0.5f;
            float w2 = 1.0f - w1;

            float samp1 = (1.0f - frac1) * s_delay_buf[idx1] + frac1 * s_delay_buf[idx1 + 1];

            float pos2 = s_read_pos2 + s_xfade_cnt;
            int32_t idx2 = (int32_t)pos2;
            float frac2 = pos2 - (float)idx2;
            float samp2 = (1.0f - frac2) * s_delay_buf[idx2] + frac2 * s_delay_buf[idx2 + 1];

            ps_out = samp1 * w1 + samp2 * w2;
            s_xfade_cnt += 1.0f;
            if (s_xfade_cnt >= s_xfade_len * 0.5f) {
                s_xfade_active = 0;
                s_xfade_cnt = 0.0f;
            }
        } else {
            ps_out = (1.0f - frac1) * s_delay_buf[idx1] + frac1 * s_delay_buf[idx1 + 1];
        }

        /* Output envelope follower & onset/transient detector */
        float env = s_env_ring[s_env_idx];
        float abs_ps = fabsf(ps_out);
        if (abs_ps > env) {
            env += (abs_ps - env) * 0.9931418f;
        } else {
            env += (abs_ps - env) * 0.002488077f;
        }

        s_env_idx++;
        if (s_env_idx >= 100) {
            s_env_idx = 0;
        }
        float env_old = s_env_ring[s_env_idx];
        float env_ratio = env / env_old;

        s_onset_flag = (env_ratio >= 3.2f && env > 0.01f) ? 1 : 0;
        if (s_onset_prev == 1) {
            s_onset_trig = 0;
            s_onset_prev = s_onset_flag;
        } else {
            s_onset_prev = s_onset_flag;
            s_onset_trig = s_onset_flag;
            if (s_onset_flag == 1 && s_zc_count > 0) {
                s_last_onset_zc = (int32_t)s_zc_pos[s_zc_count - 1];
            }
        }

        s_transient_flag = (env_ratio >= 1.6f && env >= 0.001f) ? 1 : 0;
        if (s_transient_prev == 1) {
            s_transient_trig = 0;
            s_transient_prev = s_transient_flag;
        } else {
            s_transient_prev = s_transient_flag;
            s_transient_trig = s_transient_flag;
            if (s_transient_flag == 1) {
                s_holdoff_cnt = 4410;
            }
        }
        s_env_ring[s_env_idx] = env;

        /* Advance write cursor and shift SDRAM delay buffer at capacity */
        s_write_idx++;
        if (s_write_idx >= 4000) {
            int32_t shift = s_shift_chunk;
            memmove(&s_delay_buf[0], &s_delay_buf[shift], (4000 - shift) * sizeof(float));
            s_write_idx -= shift;

            int32_t zc_n = s_zc_count;
            for (int32_t k = 0; k < zc_n; k++) {
                s_zc_pos[k] -= (float)shift;
            }
            if (s_last_onset_zc > 0) {
                s_last_onset_zc -= shift;
            }

            int32_t prune = 0;
            while (prune < zc_n && s_zc_pos[prune] < (float)s_max_period) {
                prune++;
            }
            memmove(&s_zc_pos[0], &s_zc_pos[prune], (zc_n - prune) * sizeof(float));
            memset(&s_zc_pos[zc_n - prune], 0, (50 - (zc_n - prune)) * sizeof(float));

            s_zc_count -= prune;
            s_zc_best_idx -= prune;
            s_zc_last_idx -= prune;
            if (s_zc_best_idx < 10 && s_zc_count > 10) {
                s_zc_best_idx = s_zc_count - 1;
            }

            if (s_read_pos >= (float)shift) {
                s_read_pos -= (float)shift;
            }
            if (s_read_pos2 >= (float)shift) {
                s_read_pos2 -= (float)shift;
            }
        }

        /* Quadratic dry/wet crossfade Mix & output Level */
        float m = s_mix_cur;
        float mixed;
        if (m < 0.5f) {
            mixed = in_l + ps_out * (m * m * 4.0f);
        } else {
            float inv = 1.0f - m;
            mixed = ps_out + in_l * (inv * inv * 4.0f);
        }

        float out = mixed * s_level_cur;
        data[i] = out;
        data[i + 1] = out;
    }
}
