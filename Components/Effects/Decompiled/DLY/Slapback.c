/*
 * Ampero Mini DSP Effect Plugin — Decompiled C99 Source
 *
 * Effect:       Slapback (internal: Slapback)
 * Category:     DLY
 * Primary Slot: DLY[9]
 * Binary Size:  2380 bytes
 * Entry Points: ITCM base = 0x00045400, init = 0x000455A5, process = 0x00045701
 * Memory Map:   DTCM (DLY_RAM) = 0x20020800, SDRAM (DLY_SDRAM) = 0x80420000
 * Knobs (4):    [0] Mix, [1] Feedback, [2] Time, [3] Trail
 */

#include "../decompiled_effect_common.h"

/* Buffer sizes: 80-smp DTCM pre-delay + 13230-smp (300 ms) SDRAM main delay per ch */
#define SLAPBACK_PRE_BUF_LEN     80
#define SLAPBACK_PRE_OFFSET      30
#define SLAPBACK_MAIN_BUF_LEN    13230       /* 300 ms @ 44.1 kHz (0x19D70 bytes stereo) */
#define SLAPBACK_MIN_DELAY_SMPS  882.0f      /* 20 ms */
#define SLAPBACK_MAX_DELAY_SMPS  13230.0f    /* 300 ms */
#define SLAPBACK_PARAM_STEP      0.00022676f /* ~10 / 44100 (100 ms linear ramp) */
#define SLAPBACK_FADE_STEP       0.0005f     /* 2000-sample (~45.4 ms) fade ramp */
#define SLAPBACK_RIGHT_WET_GAIN  1.3f        /* +2.28 dB makeup gain on 4th-order R wet */

/* 2nd-order Butterworth LPF: fc = 2000 Hz, Q = 0.7070 @ 44.1 kHz (used in both stages) */
#define SLAPBACK_LPF_B0          0.01681873f
#define SLAPBACK_LPF_B1          0.03363746f
#define SLAPBACK_LPF_B2          0.01681873f
#define SLAPBACK_LPF_A1         -1.601052f
#define SLAPBACK_LPF_A2          0.6683272f

/* 1.0f / 255.0f (embedded at PLUGIN+0x8A4 = 0x00045CA4) */
static const float slapback_d255 = 0.003921568859f;

/*
 * DTCM state layout (original hardware base: DLY_RAM = 0x20020800)
 */
typedef struct {
    uint8_t is_cleared;           /* +0x00: 1 when delay buffers are cleared */
    float   target_delay_samples; /* +0x04: target main delay in samples */
    float   cur_delay_samples;    /* +0x08: smoothed main delay in samples */
    float   time_param;           /* +0x0C: knob[2] in ms */
    float   cur_mix;              /* +0x10: smoothed mix (0..1) */
    float   target_mix;           /* +0x14: target mix (0..1) */
    float   cur_feedback;         /* +0x18: smoothed feedback (0..1) */
    float   target_feedback;      /* +0x1C: target feedback (0..1) */
    float   trail_param;          /* +0x20: knob[3] (0 or 1) */
    float   trail_raw;            /* +0x24: knob[3] shadow */
    float   target_fade;          /* +0x28: input fade target (1.0f) */
    float   cur_fade;             /* +0x2C: input fade ramp (0..1) */
    int32_t pre_rd_idx[2];        /* +0x30: L/R pre-delay read indices */
    int32_t pre_wr_idx[2];        /* +0x38: L/R pre-delay write indices */
    int32_t main_rd_idx[2];       /* +0x40: L/R main SDRAM delay read indices */
    int32_t main_wr_idx[2];       /* +0x48: L/R main SDRAM delay write indices */
    float   fb_out[2];            /* +0x50: L/R main delay outputs (feedback taps) */
    float   reserved[4];          /* +0x58: unused template fields (1, -1, 0, 1) */
    float   pre_buf[2][SLAPBACK_PRE_BUF_LEN]; /* +0x68: 2x80 DTCM pre-delay (0x280 B) */
    float   lpf1_x[3];            /* +0x2E8: Stage 1 LPF input history */
    float   lpf1_y[3];            /* +0x2F4: Stage 1 LPF output history (feeds L wet & Stage 2) */
    float   lpf2_x[3];            /* +0x300: Stage 2 LPF input history */
    float   lpf2_y[3];            /* +0x30C: Stage 2 LPF output history (feeds R wet) */
} slapback_state_t;

static slapback_state_t s_sb;

/*
 * SDRAM stereo main delay lines:
 *   Base: DLY_SDRAM = 0x80420000
 *   Total size: 2 * 13230 * 4 = 105,840 bytes (0x00019D70)
 */
static float s_sb_main_buf[2][SLAPBACK_MAIN_BUF_LEN];

/* Clamp ms-based time knob into [882.0f, 13230.0f] samples (20..300 ms) */
static float slapback_calc_delay_samples(float time_ms)
{
    float samples = (float)((int32_t)time_ms) * 44.1f;
    if (samples > SLAPBACK_MAX_DELAY_SMPS) {
        return SLAPBACK_MAX_DELAY_SMPS;
    }
    if (samples < SLAPBACK_MIN_DELAY_SMPS) {
        return SLAPBACK_MIN_DELAY_SMPS;
    }
    return samples;
}

/* Linear slew-rate limiter (step = 0.0005f per sample) */
static float slapback_slew(float cur, float target)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += SLAPBACK_FADE_STEP;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= SLAPBACK_FADE_STEP;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* Direct Form I 2nd-order Butterworth LPF (fc = 2000 Hz, Q = 0.707) */
static float slapback_lpf_step(float in, float x[3], float y[3])
{
    x[0] = in;
    float out = SLAPBACK_LPF_B0 * x[0] + SLAPBACK_LPF_B1 * x[1] + SLAPBACK_LPF_B2 * x[2]
              - SLAPBACK_LPF_A1 * y[1] - SLAPBACK_LPF_A2 * y[2];
    y[0] = out;
    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return out;
}

/*
 * sub_00045B50: Cascaded 29-sample DTCM pre-delay + linearly interpolated SDRAM delay
 */
static float slapback_delay_line(int ch, float in, float delay_samples)
{
    /* 1. Apply input fade ramp and push into 80-sample DTCM pre-delay */
    float scaled = in * s_sb.cur_fade;
    int32_t pwr = s_sb.pre_wr_idx[ch];
    s_sb.pre_buf[ch][pwr] = scaled;
    pwr++;
    if (pwr > (SLAPBACK_PRE_BUF_LEN - 1)) {
        pwr = 0;
    }
    s_sb.pre_wr_idx[ch] = pwr;

    int32_t prd = pwr - SLAPBACK_PRE_OFFSET;
    if (prd < 0) {
        prd += SLAPBACK_PRE_BUF_LEN;
    }
    s_sb.pre_rd_idx[ch] = prd;
    float pre_out = s_sb.pre_buf[ch][prd];

    /* 2. Push pre-delayed sample into 13230-sample SDRAM circular delay line */
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    int32_t mwr = s_sb.main_wr_idx[ch];
    s_sb_main_buf[ch][mwr] = pre_out;
    mwr++;
    if (mwr > (SLAPBACK_MAIN_BUF_LEN - 1)) {
        mwr = 0;
    }
    s_sb.main_wr_idx[ch] = mwr;

    /* 3. Linearly interpolated fractional read */
    int32_t mrd = mwr - d_int;
    if (mrd < 0) {
        mrd += SLAPBACK_MAIN_BUF_LEN;
    }
    s_sb.main_rd_idx[ch] = mrd;
    float s0 = s_sb_main_buf[ch][mrd];

    mrd--;
    if (mrd < 0) {
        mrd += SLAPBACK_MAIN_BUF_LEN;
    }
    s_sb.main_rd_idx[ch] = mrd;
    float s1 = s_sb_main_buf[ch][mrd];

    float out = s1 * frac + s0 * (1.0f - frac);
    s_sb.fb_out[ch] = out;
    return out;
}

/* Reset delay indices, feedback taps, pre-delay buffer, and SDRAM buffer */
static void slapback_clear_delay(void)
{
    for (int ch = 0; ch < 2; ch++) {
        s_sb.pre_rd_idx[ch]  = 0;
        s_sb.pre_wr_idx[ch]  = 0;
        s_sb.main_rd_idx[ch] = 0;
        s_sb.main_wr_idx[ch] = 0;
        s_sb.fb_out[ch]      = 0.0f;
    }
    s_sb.reserved[0] = 1.0f;
    s_sb.reserved[1] = -1.0f;
    s_sb.reserved[2] = 0.0f;
    s_sb.reserved[3] = 1.0f;

    memset(s_sb_main_buf, 0, sizeof(s_sb_main_buf));
    memset(s_sb.pre_buf, 0, sizeof(s_sb.pre_buf));
    s_sb.is_cleared = 1;
}

/* Slapback_init (0x000455A5) */
void Slapback_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_sb.cur_mix      = (float)knob[0] * slapback_d255;
    s_sb.cur_feedback = (float)knob[1] * slapback_d255;
    s_sb.time_param   = (float)knob[2];
    s_sb.trail_param  = (float)knob[3];
    s_sb.cur_fade     = 0.0f;

    memset(s_sb.lpf1_x, 0, sizeof(s_sb.lpf1_x));
    memset(s_sb.lpf1_y, 0, sizeof(s_sb.lpf1_y));
    memset(s_sb.lpf2_x, 0, sizeof(s_sb.lpf2_x));
    memset(s_sb.lpf2_y, 0, sizeof(s_sb.lpf2_y));

    slapback_clear_delay();

    s_sb.cur_delay_samples = slapback_calc_delay_samples(s_sb.time_param);
}

/* Slapback_process (0x00045701) */
void Slapback_process(float *data,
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

    s_sb.target_mix      = (float)knob[0] * slapback_d255;
    s_sb.target_feedback = (float)knob[1] * slapback_d255;
    s_sb.time_param      = (float)knob[2];
    s_sb.trail_raw       = (float)knob[3];
    s_sb.target_fade     = 1.0f;
    s_sb.trail_param     = s_sb.trail_raw;

    s_sb.target_delay_samples = slapback_calc_delay_samples(s_sb.time_param);

    float mix_step   = (s_sb.target_mix - s_sb.cur_mix) * SLAPBACK_PARAM_STEP;
    float fb_step    = (s_sb.target_feedback - s_sb.cur_feedback) * SLAPBACK_PARAM_STEP;
    float delay_step = (s_sb.target_delay_samples - s_sb.cur_delay_samples) * SLAPBACK_PARAM_STEP;

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float dry_l = data[i];
        float dry_r = data[i + 1];
        float out_l = dry_l;
        float out_r = dry_r;

        s_sb.cur_mix           += mix_step;
        s_sb.cur_feedback      += fb_step;
        s_sb.cur_delay_samples += delay_step;

        if (*moduleSwitch != 0) {
            /* Active: run stereo delay lines; shape L tap into pseudo-stereo wet L/R */
            float in_l = dry_l + s_sb.fb_out[0] * s_sb.cur_feedback;
            float in_r = dry_r + s_sb.fb_out[1] * s_sb.cur_feedback;

            float dly_l = slapback_delay_line(0, in_l, s_sb.cur_delay_samples);
            (void)slapback_delay_line(1, in_r, s_sb.cur_delay_samples);

            s_sb.cur_fade = slapback_slew(s_sb.cur_fade, s_sb.target_fade);

            /* Stage 1 (2nd-order 2 kHz LPF) feeds L; Stage 2 (4th-order) * 1.3 feeds R */
            float filt1 = slapback_lpf_step(dly_l, s_sb.lpf1_x, s_sb.lpf1_y);
            float filt2 = slapback_lpf_step(filt1, s_sb.lpf2_x, s_sb.lpf2_y);

            s_sb.is_cleared = 0;

            out_l = dry_l + filt1 * s_sb.cur_mix;
            out_r = dry_r + (filt2 * s_sb.cur_mix) * SLAPBACK_RIGHT_WET_GAIN;
        } else if (s_sb.trail_param == 1.0f) {
            /* Bypassed with Trail ON: recirculate feedback only */
            float in_l = s_sb.fb_out[0] * s_sb.cur_feedback;
            float in_r = s_sb.fb_out[1] * s_sb.cur_feedback;

            float dly_l = slapback_delay_line(0, in_l, s_sb.cur_delay_samples);
            (void)slapback_delay_line(1, in_r, s_sb.cur_delay_samples);

            s_sb.cur_fade = slapback_slew(s_sb.cur_fade, s_sb.target_fade);

            float filt1 = slapback_lpf_step(dly_l, s_sb.lpf1_x, s_sb.lpf1_y);
            float filt2 = slapback_lpf_step(filt1, s_sb.lpf2_x, s_sb.lpf2_y);

            out_l = dry_l + filt1 * s_sb.cur_mix;
            out_r = dry_r + (filt2 * s_sb.cur_mix) * SLAPBACK_RIGHT_WET_GAIN;
        } else if (s_sb.trail_param == 0.0f) {
            /* Bypassed with Trail OFF: dry pass-through and one-shot buffer clear */
            if (s_sb.is_cleared == 0) {
                slapback_clear_delay();
                s_sb.cur_fade = 0.0f;
            }
        }

        data[i]     = out_l;
        data[i + 1] = out_r;
    }
}
