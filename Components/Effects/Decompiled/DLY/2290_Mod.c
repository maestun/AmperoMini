/*
 * Decompiled Ampero Mini DSP Effect: 2290 Mod (internal: 2290Mod)
 * Primary slot: DLY[16] (4552 bytes)
 * ITCM base: 0x00045400 | DTCM base: 0x20020800 | SDRAM base: 0x80460000
 * Entry points: fx_2290_Mod_init @ 0x00045A75, fx_2290_Mod_process @ 0x00045C2D
 *
 * Architecture:
 *   True-stereo TC 2290-style modulated digital delay (up to 4.0 s per channel,
 *   176400 samples @ 44.1 kHz) with unipolar sine LFO delay-time modulation
 *   (0..100 samples), feedback-loop 1st-order Butterworth LPF (High Cut) and
 *   HPF (Low Cut), selectable L/R/Both phase inversion, quadratic wet/dry
 *   crossfade, output level (0..2x), and smooth clickless bypass/trail ramps.
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Constants & Lookup Tables (Original .rodata @ 0x000464AC..0x000464DF)
 * ============================================================================ */

#define DLY2290_MAX_SAMPLES 176400  /* 4.0 s @ 44.1 kHz (indices 0..176399) */
#define DLY2290_BUF_STRIDE  176401  /* Original channel stride: 0x2B111 floats */
#define DLY2290_MIN_SAMPLES 882.0f  /* 20 ms @ 44.1 kHz */

/* 0x000464AC (PLUGIN+0x10AC): LFO phase table (index 0 = 0.0f used in process) */
static const float k_lfo_phase_offset = 0.0f;

/* 0x000464C0 (PLUGIN+0x10C0): Low Cut 1st-order HPF cutoff frequencies (Hz) */
static const float k_low_cut_freq[4] = {
    20.0f, 100.0f, 200.0f, 400.0f
};

/* 0x000464D0 (PLUGIN+0x10D0): High Cut 1st-order LPF cutoff frequencies (Hz) */
static const float k_high_cut_freq[4] = {
    20000.0f, 8000.0f, 4000.0f, 2000.0f
};

/* ============================================================================
 * SDRAM Buffer (Original hardware base: DLY_SDRAM+0x40000 = 0x80460000)
 * ============================================================================ */

/* Stereo delay buffer: 2 x 176401 floats = 0x00158888 (1,411,208) bytes */
static float s_delay_buf[2][DLY2290_BUF_STRIDE];

/* ============================================================================
 * DTCM State (Original hardware base: DLY_RAM = 0x20020800)
 * ============================================================================ */

/* +0x00..+0x03: Sync & Trail switches */
static uint8_t s_sync_target;     /* DLY_RAM+0x00 */
static uint8_t s_sync_init;       /* DLY_RAM+0x01 */
static uint8_t s_trail_target;    /* DLY_RAM+0x02 */
static uint8_t s_trail_init;      /* DLY_RAM+0x03 */

/* +0x04..+0x50: Target and smoothed parameter states */
static float s_time_target;       /* DLY_RAM+0x04 */
static float s_time_init;         /* DLY_RAM+0x08 */
static float s_feedback_target;   /* DLY_RAM+0x0C */
static float s_feedback_cur;      /* DLY_RAM+0x10 */
static float s_mod_rate_target;   /* DLY_RAM+0x14 */
static float s_mod_rate_cur;      /* DLY_RAM+0x18 */
static float s_mod_depth_target;  /* DLY_RAM+0x1C */
static float s_mod_depth_cur;     /* DLY_RAM+0x20 */
static float s_phase_rev_target;  /* DLY_RAM+0x24 */
static float s_phase_rev_init;    /* DLY_RAM+0x28 */
static float s_low_cut_target;    /* DLY_RAM+0x2C */
static float s_low_cut_cur;       /* DLY_RAM+0x30 */
static float s_high_cut_target;   /* DLY_RAM+0x34 */
static float s_high_cut_cur;      /* DLY_RAM+0x38 */
static float s_mix_target;        /* DLY_RAM+0x3C */
static float s_mix_cur;           /* DLY_RAM+0x40 */
static float s_level_target;      /* DLY_RAM+0x44 */
static float s_level_cur;         /* DLY_RAM+0x48 */
static float s_wet_enable_cur;    /* DLY_RAM+0x4C (1.0 if moduleSwitch || trail, else 0.0) */
static float s_in_enable_cur;     /* DLY_RAM+0x50 (1.0 if moduleSwitch, else 0.0) */

/* +0x54..+0x5C: Filter feedback poles & LFO sample counter */
static float s_lpf_a1;            /* DLY_RAM+0x54 */
static float s_hpf_a1;            /* DLY_RAM+0x58 */
static float s_lfo_count;         /* DLY_RAM+0x5C */

/* +0x60..+0x80: Stereo delay indices, feedback outputs, delay length */
static int32_t s_write_idx[2];         /* DLY_RAM+0x60 */
static int32_t s_read_idx[2];          /* DLY_RAM+0x68 */
static float   s_delay_out[2];         /* DLY_RAM+0x70 */
static float   s_delay_samples_target; /* DLY_RAM+0x78 */
static float   s_delay_samples_cur;    /* DLY_RAM+0x80 */

/* +0x88..+0x97: 1st-order LPF and HPF feedforward coefficients */
static float s_lpf_b[2];          /* DLY_RAM+0x88 */
static float s_hpf_b[2];          /* DLY_RAM+0x90 */

/* +0x98..+0xD7: 1st-order LPF and HPF delay states (2 channels x [curr, prev]) */
static float s_lpf_x[2][2];       /* DLY_RAM+0x98 */
static float s_lpf_y[2][2];       /* DLY_RAM+0xA8 */
static float s_hpf_x[2][2];       /* DLY_RAM+0xB8 */
static float s_hpf_y[2][2];       /* DLY_RAM+0xC8 */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

/* Linear ramp helper (step = 0.0005f/sample) */
static inline float dly2290_ramp(float cur, float target, float step)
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

/* Compute 1st-order bilinear HPF coefficients for Low Cut frequency fc (Hz) */
static void dly2290_update_hpf(float fc)
{
    float k = tanf(fc * 3.1415927f / 44100.0f);
    float kp1 = k + 1.0f;
    float b0 = 1.0f / kp1;

    s_hpf_b[0] = b0;
    s_hpf_b[1] = -b0;
    s_hpf_a1   = (k - 1.0f) / kp1;
}

/* Compute 1st-order bilinear LPF coefficients for High Cut frequency fc (Hz) */
static void dly2290_update_lpf(float fc)
{
    float k = tanf(fc * 3.1415927f / 44100.0f);
    float kp1 = k + 1.0f;
    float b0 = k / kp1;

    s_lpf_b[0] = b0;
    s_lpf_b[1] = b0;
    s_lpf_a1   = (k - 1.0f) / kp1;
}

/*
 * sub_00046388: Compute delay time in samples from Time knob, Sync switch, and tapTempo (ms).
 * Clamped to [882.0f, 176400.0f] samples (20 ms .. 4000 ms @ 44.1 kHz).
 */
static float dly2290_calc_delay_samples(int32_t time_knob, int32_t sync, uint16_t tap_tempo)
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
    if (samples < DLY2290_MIN_SAMPLES) {
        return DLY2290_MIN_SAMPLES;
    }
    return samples;
}

/*
 * sub_0004616C: Per-channel delay line, LPF/HPF tone stack, phase inversion,
 * quadratic wet/dry mix, and output level scaling.
 */
static float dly2290_process_channel(int32_t phase_rev,
                                     int ch,
                                     float in_sample,
                                     float mod_delay,
                                     float feedback,
                                     float level)
{
    float dry_gated = in_sample * s_in_enable_cur;
    float fb = s_delay_out[ch] * feedback;
    float write_val = dry_gated + fb * s_wet_enable_cur;

    int32_t w = s_write_idx[ch];
    s_delay_buf[ch][w] = write_val;

    int32_t d_int = (int32_t)mod_delay;
    float frac = mod_delay - (float)d_int;

    int32_t r = w - d_int;
    if (r < 0) {
        r += DLY2290_MAX_SAMPLES;
    }
    s_read_idx[ch] = r;

    w++;
    if (w > (DLY2290_MAX_SAMPLES - 1)) {
        w = 0;
    }
    s_write_idx[ch] = w;

    float y0 = s_delay_buf[ch][r];
    r--;
    if (r < 0) {
        r += DLY2290_MAX_SAMPLES;
    }
    s_read_idx[ch] = r;

    float y1 = s_delay_buf[ch][r];

    /* Linear fractional interpolation */
    float d_out = y1 * frac + y0 * (1.0f - frac);
    s_delay_out[ch] = d_out;

    /* 1st-order LPF (High Cut) */
    s_lpf_x[ch][0] = d_out;
    s_lpf_y[ch][0] = s_lpf_b[0] * s_lpf_x[ch][0]
                   + s_lpf_b[1] * s_lpf_x[ch][1]
                   - s_lpf_a1   * s_lpf_y[ch][1];
    s_lpf_x[ch][1] = s_lpf_x[ch][0];
    s_lpf_y[ch][1] = s_lpf_y[ch][0];

    /* 1st-order HPF (Low Cut) */
    s_hpf_x[ch][0] = s_lpf_y[ch][0];
    s_hpf_y[ch][0] = s_hpf_b[0] * s_hpf_x[ch][0]
                   + s_hpf_b[1] * s_hpf_x[ch][1]
                   - s_hpf_a1   * s_hpf_y[ch][1];
    s_hpf_x[ch][1] = s_hpf_x[ch][0];
    s_hpf_y[ch][1] = s_hpf_y[ch][0];

    s_delay_out[ch] = s_hpf_y[ch][0];

    /* Phase Reverse:
     *   0 = Off
     *   1 = Invert L wet output (negates s_delay_out[0] on both ch=0 and ch=1,
     *       so ch=0 outputs inverted wet and ch=1 flips s_delay_out[0] back for feedback)
     *   2 = Invert R wet output (negates s_delay_out[1] on both ch=0 and ch=1,
     *       so ch=1 outputs inverted wet and next ch=0 flips s_delay_out[1] back for feedback)
     *   3 = Invert both L and R wet outputs and feedback */
    if (phase_rev == 1) {
        s_delay_out[0] = -s_delay_out[0];
    } else if (phase_rev == 2) {
        s_delay_out[1] = -s_delay_out[1];
    } else if (phase_rev == 3) {
        s_delay_out[ch] = -s_delay_out[ch];
    }

    float wet = s_delay_out[ch] * s_wet_enable_cur;
    float mix = s_mix_cur;
    float out;

    /* Quadratic wet/dry crossfade centered at mix = 0.5 */
    if (mix < 0.5f) {
        float wet_gain = 4.0f * mix * mix;
        out = dry_gated + wet * wet_gain;
    } else {
        float t = 1.0f - mix;
        float dry_gain = 4.0f * t * t;
        out = wet + dry_gated * dry_gain;
    }

    return out * 2.0f * level;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void fx_2290_Mod_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mix_cur        = (float)knob[0] * d255;
    s_feedback_cur   = (float)knob[1] * d255;
    s_time_init      = (float)knob[2];
    s_mod_rate_cur   = (float)knob[3] * 0.01f;
    s_mod_depth_cur  = (float)knob[4] * d255;
    s_phase_rev_init = (float)knob[5];
    s_low_cut_cur    = (float)knob[6];
    s_high_cut_cur   = (float)knob[7];
    s_level_cur      = (float)knob[8] * d255;
    s_sync_init      = (uint8_t)knob[9];
    s_trail_init     = (uint8_t)knob[10];

    s_wet_enable_cur = 0.0f;
    s_in_enable_cur  = 0.0f;

    memset(s_delay_buf, 0, sizeof(s_delay_buf));

    s_write_idx[0] = 0;
    s_write_idx[1] = 0;
    s_read_idx[0]  = 0;
    s_read_idx[1]  = 0;
    s_delay_out[0] = 0.0f;
    s_delay_out[1] = 0.0f;

    s_delay_samples_cur = dly2290_calc_delay_samples((int32_t)s_time_init,
                                                     (int32_t)s_sync_init,
                                                     tapTempo[0]);

    memset(s_lpf_x, 0, sizeof(s_lpf_x));
    memset(s_lpf_y, 0, sizeof(s_lpf_y));
    memset(s_hpf_x, 0, sizeof(s_hpf_x));
    memset(s_hpf_y, 0, sizeof(s_hpf_y));

    /* Original init initializes HPF to index 0 (20 Hz) and LPF to index 0 (20000 Hz) */
    dly2290_update_hpf(k_low_cut_freq[0]);
    dly2290_update_lpf(k_high_cut_freq[0]);

    s_lfo_count = 0.0f;
}

void fx_2290_Mod_process(float *data,
                         uint16_t frameSize,
                         uint16_t *knob,
                         uchar *bypassType,
                         uchar *moduleSwitch,
                         uint16_t *tapTempo,
                         uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    /* Read target parameters */
    s_mix_target       = (float)knob[0] * d255;
    s_feedback_target  = (float)knob[1] * d255;
    s_time_target      = (float)knob[2];
    s_mod_rate_target  = (float)knob[3] * 0.01f;
    s_mod_depth_target = (float)knob[4] * d255;
    s_phase_rev_target = (float)knob[5];
    s_low_cut_target   = (float)knob[6];
    s_high_cut_target  = (float)knob[7];
    s_level_target     = (float)knob[8] * d255;
    s_sync_target      = (uint8_t)knob[9];
    s_trail_target     = (uint8_t)knob[10];

    uint8_t sw = *moduleSwitch;
    float wet_enable_target = ((s_trail_target | sw) != 0) ? 1.0f : 0.0f;
    float in_enable_target  = (float)sw;

    if (wet_enable_target == 0.0f) {
        s_level_target = 0.5f;
        s_mix_target   = 0.0f;
    }

    int32_t phase_rev = (int32_t)s_phase_rev_target;

    s_delay_samples_target = dly2290_calc_delay_samples((int32_t)s_time_target,
                                                        (int32_t)s_sync_target,
                                                        tapTempo[0]);

    float delay_step = (s_delay_samples_target - s_delay_samples_cur) * 0.0002267f;

    /* Update Low Cut HPF coefficients if Low Cut setting changed */
    if (s_low_cut_cur != s_low_cut_target) {
        s_low_cut_cur = s_low_cut_target;
        int32_t idx = (int32_t)s_low_cut_target;
        if (idx > 3) {
            idx = 3;
        }
        dly2290_update_hpf(k_low_cut_freq[idx]);
    }

    /* Update High Cut LPF coefficients if High Cut setting changed */
    if (s_high_cut_cur != s_high_cut_target) {
        s_high_cut_cur = s_high_cut_target;
        int32_t idx = (int32_t)s_high_cut_target;
        if (idx > 3) {
            idx = 3;
        }
        dly2290_update_lpf(k_high_cut_freq[idx]);
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Smooth continuous parameters and bypass/trail gates */
        s_feedback_cur   = dly2290_ramp(s_feedback_cur,   s_feedback_target,  0.0005f);
        s_mod_rate_cur   = dly2290_ramp(s_mod_rate_cur,   s_mod_rate_target,  0.0005f);
        s_mod_depth_cur  = dly2290_ramp(s_mod_depth_cur,  s_mod_depth_target, 0.0005f);
        s_mix_cur        = dly2290_ramp(s_mix_cur,        s_mix_target,       0.0005f);
        s_level_cur      = dly2290_ramp(s_level_cur,      s_level_target,     0.0005f);
        s_in_enable_cur  = dly2290_ramp(s_in_enable_cur,  in_enable_target,   0.0005f);
        s_wet_enable_cur = dly2290_ramp(s_wet_enable_cur, wet_enable_target,  0.0005f);

        /* Delay time smoothing (snaps when Sync is active) */
        if (s_sync_target != 0) {
            s_delay_samples_cur = s_delay_samples_target;
        } else {
            s_delay_samples_cur += delay_step;
        }

        /* Unipolar sine LFO modulating delay time by 0..100 samples */
        float lfo_freq_hz = s_mod_rate_cur + 0.1f;
        float f_norm = lfo_freq_hz * 2.26757369e-5f; /* 1 / 44100 */
        float lfo_period = 1.0f / f_norm;
        float phase = (f_norm * 6.28318548f) * s_lfo_count - k_lfo_phase_offset;
        float lfo = sinf(phase);

        s_lfo_count += 1.0f;
        if (s_lfo_count >= lfo_period) {
            s_lfo_count = 0.0f;
        }

        float lfo_unipolar = (lfo + 1.0f) * 0.5f;
        float mod_delay = s_delay_samples_cur + (100.0f * s_mod_depth_cur) * lfo_unipolar;
        if (mod_delay > 176400.0f) {
            mod_delay = 176400.0f;
        }

        /* Process Left and Right channels */
        float in_l = data[i];
        float in_r = data[i + 1];

        float out_l = dly2290_process_channel(phase_rev, 0, in_l, mod_delay, s_feedback_cur, s_level_cur);
        float out_r = dly2290_process_channel(phase_rev, 1, in_r, mod_delay, s_feedback_cur, s_level_cur);

        /* Crossfade clean dry signal during bypass/trail */
        float bypass_dry = 1.0f - s_in_enable_cur;
        data[i]     = out_l + in_l * bypass_dry;
        data[i + 1] = out_r + in_r * bypass_dry;
    }
}
