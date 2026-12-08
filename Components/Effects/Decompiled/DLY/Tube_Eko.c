/*
 * Ampero Mini DSP Effect Plugin — Decompiled C99 Source
 *
 * Effect:       Tube Eko (internal: TubeEko)
 * Category:     DLY
 * Primary Slot: DLY[5]
 * Binary Size:  2816 bytes
 * Entry Points: ITCM base = 0x00045400, init = 0x000455A5, process = 0x000456BD
 * Memory Map:   DTCM (DLY_RAM) = 0x20020800, SDRAM (DLY_SDRAM) = 0x80420000
 * Knobs (5):    [0] Mix, [1] Feedback, [2] Time, [3] Sync, [4] Trail
 */

#include "../decompiled_effect_common.h"

/* Delay buffer length: 4.0 s @ 44.1 kHz = 176400 samples (0xAC440 bytes per ch) */
#define TUBE_EKO_BUF_LEN         176400
#define TUBE_EKO_MIN_DELAY_SMPS  882.0f     /* 20 ms */
#define TUBE_EKO_MAX_DELAY_SMPS  176400.0f  /* 4000 ms */
#define TUBE_EKO_CLIP_LIMIT      1.7f       /* Delay input hard-clip threshold */
#define TUBE_EKO_PARAM_STEP      0.00022676f /* ~10 / 44100 (100 ms linear ramp) */
#define TUBE_EKO_FADE_STEP       0.0005f     /* 2000-sample (~45.4 ms) fade ramp */

/* Fixed wet-path cascaded 2nd-order LPF coefficients (Direct Form I) */
/* Stage 1: fc = 2000 Hz, Q = 1.08 @ 44.1 kHz */
#define TUBE_EKO_LPF1_B0         0.01784055f
#define TUBE_EKO_LPF1_B1         0.03568109f
#define TUBE_EKO_LPF1_B2         0.01784055f
#define TUBE_EKO_LPF1_A1        -1.698324f
#define TUBE_EKO_LPF1_A2         0.7696859f

/* Stage 2: fc = 3000 Hz, Q = 1.40 @ 44.1 kHz */
#define TUBE_EKO_LPF2_B0         0.03918172f
#define TUBE_EKO_LPF2_B1         0.07836343f
#define TUBE_EKO_LPF2_B2         0.03918172f
#define TUBE_EKO_LPF2_A1        -1.585362f
#define TUBE_EKO_LPF2_A2         0.7420892f

/* 1.0f / 255.0f (embedded at PLUGIN+0xA6C = 0x00045E6C) */
static const float tube_eko_d255 = 0.003921568859f;

/*
 * DTCM state layout (original hardware base: DLY_RAM = 0x20020800)
 */
typedef struct {
    uint8_t is_cleared;           /* +0x00: 1 when SDRAM buffers are cleared */
    float   target_delay_samples; /* +0x04: target delay in samples */
    float   cur_delay_samples;    /* +0x08: smoothed delay in samples */
    float   time_param;           /* +0x0C: knob[2] as float */
    float   sync_param;           /* +0x10: knob[3] as float (0.0 or 1.0) */
    float   cur_mix;              /* +0x14: smoothed mix (0..1) */
    float   target_mix;           /* +0x18: target mix (0..1) */
    float   trail_param;          /* +0x1C: knob[4] as float (0.0 or 1.0) */
    float   trail_param_raw;      /* +0x20: knob[4] shadow copy */
    float   cur_feedback;         /* +0x24: smoothed feedback (0..1) */
    float   target_feedback;      /* +0x28: target feedback (0..1) */
    float   target_fade;          /* +0x2C: input fade target (1.0f) */
    float   cur_fade;             /* +0x30: input fade ramp (0..1) */
    float   last_read_s0;         /* +0x34: scratch buf[read_idx] */
    int32_t read_idx[2];          /* +0x38: L/R delay read indices */
    int32_t write_idx[2];         /* +0x40: L/R delay write indices */
    float   fb_out[2];            /* +0x48: L/R delay line outputs (feedback) */
    float   last_read_s1[2];      /* +0x50: L/R scratch buf[read_idx - 1] */

    /* Direct Form I biquad history (24 floats = 96 bytes, +0x58 .. +0xB4) */
    float   lpf1_x_l[3];          /* +0x58 */
    float   lpf1_y_l[3];          /* +0x64 */
    float   lpf2_x_l[3];          /* +0x70 */
    float   lpf2_y_l[3];          /* +0x7C */
    float   lpf1_x_r[3];          /* +0x88 */
    float   lpf1_y_r[3];          /* +0x94 */
    float   lpf2_x_r[3];          /* +0xA0 */
    float   lpf2_y_r[3];          /* +0xAC */
} tube_eko_state_t;

static tube_eko_state_t s_te;

/*
 * SDRAM stereo delay lines:
 *   ch 0 (L): DLY_SDRAM + 0x00000 (0x80420000), 176400 floats (0xAC440 bytes)
 *   ch 1 (R): DLY_SDRAM + 0xAC440 (0x804CC440), 176400 floats (0xAC440 bytes)
 */
static float s_te_delay_buf[2][TUBE_EKO_BUF_LEN];

/* sub_00045D54: Convert Time / Sync / TapTempo to clamped delay length in samples */
static float tube_eko_calc_delay_samples(int sync, int time_val, uint16_t tap_tempo)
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

    if (samples > TUBE_EKO_MAX_DELAY_SMPS) {
        return TUBE_EKO_MAX_DELAY_SMPS;
    }
    if (samples < TUBE_EKO_MIN_DELAY_SMPS) {
        return TUBE_EKO_MIN_DELAY_SMPS;
    }
    return samples;
}

/* sub_00045C60: Hard-clipped, linearly interpolated fractional circular delay line */
static float tube_eko_delay_line(int ch, float in, float delay_samples)
{
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    /* Symmetric hard clip at +/-1.7 before writing to delay memory */
    if (in > TUBE_EKO_CLIP_LIMIT) {
        in = TUBE_EKO_CLIP_LIMIT;
    } else if (in < -TUBE_EKO_CLIP_LIMIT) {
        in = -TUBE_EKO_CLIP_LIMIT;
    }

    /* Apply input fade ramp and write to circular buffer */
    int32_t wr = s_te.write_idx[ch];
    s_te_delay_buf[ch][wr] = in * s_te.cur_fade;
    wr++;
    if (wr > (TUBE_EKO_BUF_LEN - 1)) {
        wr = 0;
    }
    s_te.write_idx[ch] = wr;

    /* Read two adjacent samples for linear fractional interpolation */
    int32_t rd = wr - d_int;
    if (rd < 0) {
        rd += TUBE_EKO_BUF_LEN;
    }
    s_te.read_idx[ch] = rd;
    float s0 = s_te_delay_buf[ch][rd];
    s_te.last_read_s0 = s0;

    rd--;
    if (rd < 0) {
        rd += TUBE_EKO_BUF_LEN;
    }
    s_te.read_idx[ch] = rd;
    float s1 = s_te_delay_buf[ch][rd];
    s_te.last_read_s1[ch] = s1;

    return s1 * frac + s0 * (1.0f - frac);
}

/* Linear slew-rate limiter (step = 0.0005f per sample) */
static float tube_eko_slew(float cur, float target)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += TUBE_EKO_FADE_STEP;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= TUBE_EKO_FADE_STEP;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* Direct Form I biquad step matching disassembly shift order */
static float tube_eko_biquad(float in,
                             float x[3],
                             float y[3],
                             float b0,
                             float b1,
                             float b2,
                             float a1,
                             float a2)
{
    x[0] = in;
    float out = b0 * x[0] + b1 * x[1] + b2 * x[2] - a1 * y[1] - a2 * y[2];
    y[0] = out;
    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return out;
}

/* Reset delay pointers, feedback taps, and SDRAM buffers */
static void tube_eko_clear_delay(void)
{
    s_te.read_idx[0] = 0;
    s_te.read_idx[1] = 0;
    s_te.write_idx[0] = 0;
    s_te.write_idx[1] = 0;
    s_te.fb_out[0] = 0.0f;
    s_te.fb_out[1] = 0.0f;
    s_te.last_read_s1[0] = 0.0f;
    s_te.last_read_s1[1] = 0.0f;
    s_te.last_read_s0 = 0.0f;
    memset(s_te_delay_buf[0], 0, sizeof(s_te_delay_buf[0]));
    memset(s_te_delay_buf[1], 0, sizeof(s_te_delay_buf[1]));
    s_te.is_cleared = 1;
}

/* Tube_Eko_init (0x000455A5) */
void Tube_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_te.cur_mix      = (float)knob[0] * tube_eko_d255;
    s_te.cur_feedback = (float)knob[1] * tube_eko_d255;
    s_te.time_param   = (float)knob[2];
    s_te.sync_param   = (float)knob[3];
    s_te.trail_param  = (float)knob[4];
    s_te.cur_fade     = 0.0f;

    memset(s_te.lpf1_x_l, 0, sizeof(s_te.lpf1_x_l));
    memset(s_te.lpf1_y_l, 0, sizeof(s_te.lpf1_y_l));
    memset(s_te.lpf2_x_l, 0, sizeof(s_te.lpf2_x_l));
    memset(s_te.lpf2_y_l, 0, sizeof(s_te.lpf2_y_l));
    memset(s_te.lpf1_x_r, 0, sizeof(s_te.lpf1_x_r));
    memset(s_te.lpf1_y_r, 0, sizeof(s_te.lpf1_y_r));
    memset(s_te.lpf2_x_r, 0, sizeof(s_te.lpf2_x_r));
    memset(s_te.lpf2_y_r, 0, sizeof(s_te.lpf2_y_r));

    s_te.cur_delay_samples = tube_eko_calc_delay_samples(
        (int)s_te.sync_param, (int)s_te.time_param, *tapTempo);

    tube_eko_clear_delay();
}

/* Tube_Eko_process (0x000456BD) */
void Tube_Eko_process(float *data,
                      uint16_t frameSize,
                      uint16_t *knob,
                      uchar *bypassType,
                      uchar *moduleSwitch,
                      uint16_t *tapTempo,
                      uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_te.target_mix      = (float)knob[0] * tube_eko_d255;
    s_te.target_feedback = (float)knob[1] * tube_eko_d255;
    s_te.time_param      = (float)knob[2];
    s_te.sync_param      = (float)knob[3];
    s_te.trail_param_raw = (float)knob[4];
    s_te.target_fade     = 1.0f;
    s_te.trail_param     = s_te.trail_param_raw;

    s_te.target_delay_samples = tube_eko_calc_delay_samples(
        (int)s_te.sync_param, (int)s_te.time_param, *tapTempo);

    float mix_step   = (s_te.target_mix - s_te.cur_mix) * TUBE_EKO_PARAM_STEP;
    float fb_step    = (s_te.target_feedback - s_te.cur_feedback) * TUBE_EKO_PARAM_STEP;
    float delay_step = (s_te.target_delay_samples - s_te.cur_delay_samples) * TUBE_EKO_PARAM_STEP;

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float dry_l = data[i];
        float dry_r = data[i + 1];
        float out_l = dry_l;
        float out_r = dry_r;

        s_te.cur_mix      += mix_step;
        s_te.cur_feedback += fb_step;

        if (s_te.sync_param == 1.0f) {
            s_te.cur_delay_samples = s_te.target_delay_samples;
        } else {
            s_te.cur_delay_samples += delay_step;
        }

        if (*moduleSwitch != 0) {
            /* Active processing: feed dry + feedback into stereo delay lines */
            float in_l = dry_l + s_te.fb_out[0] * s_te.cur_feedback;
            float in_r = dry_r + s_te.fb_out[1] * s_te.cur_feedback;

            s_te.fb_out[0] = tube_eko_delay_line(0, in_l, s_te.cur_delay_samples);
            s_te.fb_out[1] = tube_eko_delay_line(1, in_r, s_te.cur_delay_samples);

            s_te.cur_fade = tube_eko_slew(s_te.cur_fade, s_te.target_fade);

            /* 4th-order cascaded LPF (2 kHz Q=1.08 -> 3 kHz Q=1.40) on wet outputs */
            float w_l = tube_eko_biquad(s_te.fb_out[0], s_te.lpf1_x_l, s_te.lpf1_y_l,
                                        TUBE_EKO_LPF1_B0, TUBE_EKO_LPF1_B1, TUBE_EKO_LPF1_B2,
                                        TUBE_EKO_LPF1_A1, TUBE_EKO_LPF1_A2);
            w_l = tube_eko_biquad(w_l, s_te.lpf2_x_l, s_te.lpf2_y_l,
                                  TUBE_EKO_LPF2_B0, TUBE_EKO_LPF2_B1, TUBE_EKO_LPF2_B2,
                                  TUBE_EKO_LPF2_A1, TUBE_EKO_LPF2_A2);

            float w_r = tube_eko_biquad(s_te.fb_out[1], s_te.lpf1_x_r, s_te.lpf1_y_r,
                                        TUBE_EKO_LPF1_B0, TUBE_EKO_LPF1_B1, TUBE_EKO_LPF1_B2,
                                        TUBE_EKO_LPF1_A1, TUBE_EKO_LPF1_A2);
            w_r = tube_eko_biquad(w_r, s_te.lpf2_x_r, s_te.lpf2_y_r,
                                  TUBE_EKO_LPF2_B0, TUBE_EKO_LPF2_B1, TUBE_EKO_LPF2_B2,
                                  TUBE_EKO_LPF2_A1, TUBE_EKO_LPF2_A2);

            s_te.is_cleared = 0;

            /* Note: active branch uses target_mix (+0x18), matching disassembly at 0x459AC */
            out_l = dry_l + w_l * s_te.target_mix;
            out_r = dry_r + w_r * s_te.target_mix;
        } else if (s_te.trail_param == 1.0f) {
            /* Bypassed with Trail ON: recirculate feedback only (no new dry input) */
            float in_l = s_te.fb_out[0] * s_te.cur_feedback;
            float in_r = s_te.fb_out[1] * s_te.cur_feedback;

            s_te.fb_out[0] = tube_eko_delay_line(0, in_l, s_te.cur_delay_samples);
            s_te.fb_out[1] = tube_eko_delay_line(1, in_r, s_te.cur_delay_samples);

            s_te.cur_fade = tube_eko_slew(s_te.cur_fade, s_te.target_fade);

            float w_l = tube_eko_biquad(s_te.fb_out[0], s_te.lpf1_x_l, s_te.lpf1_y_l,
                                        TUBE_EKO_LPF1_B0, TUBE_EKO_LPF1_B1, TUBE_EKO_LPF1_B2,
                                        TUBE_EKO_LPF1_A1, TUBE_EKO_LPF1_A2);
            w_l = tube_eko_biquad(w_l, s_te.lpf2_x_l, s_te.lpf2_y_l,
                                  TUBE_EKO_LPF2_B0, TUBE_EKO_LPF2_B1, TUBE_EKO_LPF2_B2,
                                  TUBE_EKO_LPF2_A1, TUBE_EKO_LPF2_A2);

            float w_r = tube_eko_biquad(s_te.fb_out[1], s_te.lpf1_x_r, s_te.lpf1_y_r,
                                        TUBE_EKO_LPF1_B0, TUBE_EKO_LPF1_B1, TUBE_EKO_LPF1_B2,
                                        TUBE_EKO_LPF1_A1, TUBE_EKO_LPF1_A2);
            w_r = tube_eko_biquad(w_r, s_te.lpf2_x_r, s_te.lpf2_y_r,
                                  TUBE_EKO_LPF2_B0, TUBE_EKO_LPF2_B1, TUBE_EKO_LPF2_B2,
                                  TUBE_EKO_LPF2_A1, TUBE_EKO_LPF2_A2);

            /* Trail branch uses smoothed cur_mix (+0x14), matching disassembly at 0x45BCC */
            out_l = dry_l + w_l * s_te.cur_mix;
            out_r = dry_r + w_r * s_te.cur_mix;
        } else if (s_te.trail_param == 0.0f) {
            /* Bypassed with Trail OFF: dry pass-through and one-shot buffer clear */
            if (s_te.is_cleared == 0) {
                tube_eko_clear_delay();
                s_te.cur_fade = 0.0f;
            }
        }

        data[i]     = out_l;
        data[i + 1] = out_r;
    }
}
