/*
 * Ampero Mini DSP Effect Plugin — Decompiled C99 Source
 *
 * Effect:       Backmask (internal: Backmask)
 * Category:     DLY
 * Primary Slot: DLY[6]
 * Binary Size:  2240 bytes
 * Entry Points: ITCM base = 0x00045400, init = 0x000455A5, process = 0x00045669
 * Memory Map:   DTCM (DLY_RAM) = 0x20020800, SDRAM (DLY_SDRAM) = 0x80420000
 * Knobs (5):    [0] Mix, [1] Feedback, [2] Time, [3] Sync, [4] Trail
 */

#include "../decompiled_effect_common.h"

/* SDRAM ring buffer: 176401 floats per channel (0x158888 bytes total for stereo) */
#define BACKMASK_BUF_LEN         176401
#define BACKMASK_MIN_DELAY_SMPS  882.0f       /* 20 ms */
#define BACKMASK_MAX_DELAY_SMPS  88200.0f     /* 2000 ms */
#define BACKMASK_DELAY_STEP      0.00022676f  /* ~10 / 44100 (100 ms linear ramp) */
#define BACKMASK_SLEW_STEP       0.0005f      /* 2000-sample (~45.4 ms) linear slew */
#define BACKMASK_FADE_SAMPLES    128.0f       /* ~2.90 ms trapezoidal de-click edge */

/* 1.0f / 255.0f (embedded at PLUGIN+0x824 = 0x00045C24) */
static const float backmask_d255 = 0.003921568859f;

/*
 * DTCM state layout (original hardware base: DLY_RAM = 0x20020800)
 */
typedef struct {
    uint8_t sync_cur;             /* +0x00: active sync flag (knob[3]) */
    uint8_t sync_init;            /* +0x01: initial sync flag */
    uint8_t trail_cur;            /* +0x02: active trail flag (knob[4]) */
    uint8_t trail_init;           /* +0x03: initial trail flag */
    float   target_mix;           /* +0x04: target wet/dry mix (0..1) */
    float   cur_mix;              /* +0x08: slewed mix */
    float   target_feedback;      /* +0x0C: target feedback (0..1) */
    float   cur_feedback;         /* +0x10: slewed feedback */
    float   time_cur;             /* +0x14: knob[2] as float */
    float   time_init;            /* +0x18: initial knob[2] */
    float   target_level;         /* +0x1C: constant 0.5f */
    float   cur_level;            /* +0x20: slewed level (constant 0.5f) */
    float   cur_wet_enable;       /* +0x24: slewed wet enable (0..1) */
    float   cur_in_enable;        /* +0x28: slewed input enable (0..1) */
    float   target_delay_samples; /* +0x2C: target delay in samples */
    float   cur_delay_samples;    /* +0x30: smoothed delay in samples */
    int32_t write_idx[2];         /* +0x34: L/R circular buffer write indices */
    int32_t fwd_read_idx[2];      /* +0x3C: L/R forward-tap read indices */
    float   fwd_out[2];           /* +0x44: L/R forward delay outputs (for feedback) */
    int32_t rev_read_idx[2];      /* +0x4C: L/R reverse playback read indices */
    int32_t rev_counter[2];       /* +0x54: L/R samples played in current reversed chunk */
} backmask_state_t;

static backmask_state_t s_bm;

/*
 * SDRAM stereo delay lines:
 *   Base: DLY_SDRAM = 0x80420000
 *   Total size: 2 * 176401 * 4 = 1,411,208 bytes (0x00158888)
 */
static float s_bm_delay_buf[2][BACKMASK_BUF_LEN];

/* Linear slew-rate limiter (step = 0.0005f per sample) */
static float backmask_slew(float cur, float target)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += BACKMASK_SLEW_STEP;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= BACKMASK_SLEW_STEP;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* sub_00045B0C: Convert Time / Sync / TapTempo to clamped delay length in samples */
static float backmask_calc_delay_samples(int time_val, int sync, uint16_t tap_tempo)
{
    float samples;

    if (sync == 1) {
        float mult;
        switch (time_val) {
        case 0:  mult = 4.0f;         break; /* Whole note */
        case 1:  mult = 2.0f;         break; /* Half note */
        case 2:  mult = 3.0f;         break; /* Dotted half */
        case 3:  mult = 1.33333325f;  break; /* Half triplet (4/3) */
        case 4:  mult = 1.0f;         break; /* Quarter note */
        case 5:  mult = 1.5f;         break; /* Dotted quarter */
        case 6:  mult = 0.66666669f;  break; /* Quarter triplet (2/3) */
        case 7:  mult = 0.5f;         break; /* Eighth note */
        case 8:  mult = 0.75f;        break; /* Dotted eighth */
        case 9:  mult = 0.33333331f;  break; /* Eighth triplet (1/3) */
        case 10: mult = 0.25f;        break; /* Sixteenth note */
        default: mult = 1.0f;         break;
        }
        samples = ((float)tap_tempo * 44.1f) * mult;
    } else {
        samples = (float)time_val * 44.1f;
    }

    if (samples > BACKMASK_MAX_DELAY_SMPS) {
        return BACKMASK_MAX_DELAY_SMPS;
    }
    if (samples < BACKMASK_MIN_DELAY_SMPS) {
        return BACKMASK_MIN_DELAY_SMPS;
    }
    return samples;
}

/*
 * sub_000459AC: Reverse circular delay line with forward feedback tap
 * and 128-sample linear fade-in/fade-out anti-click window.
 */
static float backmask_reverse_delay(int ch, float in, float delay_samples)
{
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;
    int32_t wr = s_bm.write_idx[ch];

    /* 1. Write incoming sample */
    s_bm_delay_buf[ch][wr] = in;

    /* 2. Compute linearly interpolated FORWARD tap for clean feedback */
    int32_t fwd_rd = wr - d_int;
    if (fwd_rd < 0) {
        fwd_rd += BACKMASK_BUF_LEN;
    }
    s_bm.fwd_read_idx[ch] = fwd_rd;
    float f0 = s_bm_delay_buf[ch][fwd_rd];

    fwd_rd--;
    if (fwd_rd < 0) {
        fwd_rd += BACKMASK_BUF_LEN;
    }
    s_bm.fwd_read_idx[ch] = fwd_rd;
    float f1 = s_bm_delay_buf[ch][fwd_rd];

    s_bm.fwd_out[ch] = f1 * frac + f0 * (1.0f - frac);

    /* 3. Reset reverse read head at the end of each delay-length segment */
    if (s_bm.rev_counter[ch] >= d_int) {
        s_bm.rev_read_idx[ch] = wr - 1;
        s_bm.rev_counter[ch] = 0;
    }

    /* 4. Read REVERSE tap (decrementing index) with linear interpolation */
    int32_t rev_rd = s_bm.rev_read_idx[ch];
    if (rev_rd < 0) {
        rev_rd += BACKMASK_BUF_LEN;
        s_bm.rev_read_idx[ch] = rev_rd;
    }

    int32_t rev_rd_prev = rev_rd - 1;
    if (rev_rd_prev < 0) {
        rev_rd_prev += BACKMASK_BUF_LEN;
    }

    float r0 = s_bm_delay_buf[ch][rev_rd];
    float r1 = s_bm_delay_buf[ch][rev_rd_prev];

    int32_t next_rev = rev_rd - 1;
    s_bm.rev_read_idx[ch] = (next_rev < 0) ? (next_rev + BACKMASK_BUF_LEN) : next_rev;

    float out = r1 * frac + r0 * (1.0f - frac);

    /* 5. Apply 128-sample (~2.90 ms) trapezoidal fade-in/fade-out window */
    int32_t cnt = s_bm.rev_counter[ch];
    float cnt_f = (float)cnt;
    if (cnt_f < BACKMASK_FADE_SAMPLES) {
        out *= (cnt_f / BACKMASK_FADE_SAMPLES);
    } else {
        float rem = (float)d_int - cnt_f - 1.0f;
        if (rem < BACKMASK_FADE_SAMPLES) {
            out *= (rem / BACKMASK_FADE_SAMPLES);
        }
    }

    /* 6. Advance write pointer and reverse segment counter */
    wr++;
    s_bm.write_idx[ch] = (wr >= BACKMASK_BUF_LEN) ? 0 : wr;
    s_bm.rev_counter[ch] = cnt + 1;

    return out;
}

/* Backmask_init (0x000455A5) */
void Backmask_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_bm.cur_mix         = (float)knob[0] * backmask_d255;
    s_bm.cur_feedback    = (float)knob[1] * backmask_d255;
    s_bm.time_init       = (float)knob[2];
    s_bm.cur_level       = 0.5f;
    s_bm.sync_init       = (uint8_t)knob[3];
    s_bm.trail_init      = (uint8_t)knob[4];
    s_bm.cur_wet_enable  = 0.0f;
    s_bm.cur_in_enable   = 0.0f;

    s_bm.cur_delay_samples = backmask_calc_delay_samples(
        (int)s_bm.time_init, (int)s_bm.sync_init, *tapTempo);

    for (int ch = 0; ch < 2; ch++) {
        s_bm.write_idx[ch]    = 0;
        s_bm.fwd_read_idx[ch] = 0;
        s_bm.fwd_out[ch]      = 0.0f;
        s_bm.rev_read_idx[ch] = -1;
        s_bm.rev_counter[ch]  = 0;
    }

    memset(s_bm_delay_buf, 0, sizeof(s_bm_delay_buf));
}

/* Backmask_process (0x00045669) */
void Backmask_process(float *data,
                      uint16_t frameSize,
                      uint16_t *knob,
                      uchar *bypassType,
                      uchar *moduleSwitch,
                      uint16_t *tapTempo,
                      uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_bm.target_mix      = (float)knob[0] * backmask_d255;
    s_bm.target_feedback = (float)knob[1] * backmask_d255;
    s_bm.time_cur        = (float)knob[2];
    s_bm.target_level    = 0.5f;
    s_bm.sync_cur        = (uint8_t)knob[3];
    s_bm.trail_cur       = (uint8_t)knob[4];

    uint8_t sw = *moduleSwitch;
    float target_wet_en = ((s_bm.trail_cur | sw) != 0) ? 1.0f : 0.0f;
    float target_in_en  = (float)sw;

    if (target_wet_en == 0.0f) {
        s_bm.target_mix = 0.0f;
    }

    s_bm.target_delay_samples = backmask_calc_delay_samples(
        (int)s_bm.time_cur, (int)s_bm.sync_cur, *tapTempo);

    float delay_step = (s_bm.target_delay_samples - s_bm.cur_delay_samples) * BACKMASK_DELAY_STEP;

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_bm.cur_mix        = backmask_slew(s_bm.cur_mix, s_bm.target_mix);
        s_bm.cur_feedback   = backmask_slew(s_bm.cur_feedback, s_bm.target_feedback);
        s_bm.cur_level      = backmask_slew(s_bm.cur_level, s_bm.target_level);
        s_bm.cur_in_enable  = backmask_slew(s_bm.cur_in_enable, target_in_en);
        s_bm.cur_wet_enable = backmask_slew(s_bm.cur_wet_enable, target_wet_en);

        if (s_bm.sync_cur != 0) {
            s_bm.cur_delay_samples = s_bm.target_delay_samples;
        } else {
            s_bm.cur_delay_samples += delay_step;
        }

        float dry_l = data[i];
        float dry_r = data[i + 1];

        /* Feed gated dry input + gated forward-tap feedback into reverse delay */
        float in_l = dry_l * s_bm.cur_in_enable +
                     (s_bm.fwd_out[0] * s_bm.cur_feedback) * s_bm.cur_wet_enable;
        float in_r = dry_r * s_bm.cur_in_enable +
                     (s_bm.fwd_out[1] * s_bm.cur_feedback) * s_bm.cur_wet_enable;

        float rev_l = backmask_reverse_delay(0, in_l, s_bm.cur_delay_samples);
        float rev_r = backmask_reverse_delay(1, in_r, s_bm.cur_delay_samples);

        /* Quadratic wet/dry crossfade law + seamless bypass dry blend */
        float m = s_bm.cur_mix;
        float dry_en_l = dry_l * s_bm.cur_in_enable;
        float wet_en_l = rev_l * s_bm.cur_wet_enable;
        float mixed_l;
        if (m < 0.5f) {
            mixed_l = dry_en_l + wet_en_l * (4.0f * m * m);
        } else {
            float inv = 1.0f - m;
            mixed_l = wet_en_l + dry_en_l * (4.0f * inv * inv);
        }

        float dry_en_r = dry_r * s_bm.cur_in_enable;
        float wet_en_r = rev_r * s_bm.cur_wet_enable;
        float mixed_r;
        if (m < 0.5f) {
            mixed_r = dry_en_r + wet_en_r * (4.0f * m * m);
        } else {
            float inv = 1.0f - m;
            mixed_r = wet_en_r + dry_en_r * (4.0f * inv * inv);
        }

        float bypass_dry_gain = 1.0f - s_bm.cur_in_enable;
        float wet_out_scale   = 2.0f * s_bm.cur_level; /* = 1.0f */

        data[i]     = mixed_l * wet_out_scale + dry_l * bypass_dry_gain;
        data[i + 1] = mixed_r * wet_out_scale + dry_r * bypass_dry_gain;
    }
}
