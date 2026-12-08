/*
 * Ampero Mini DSP Effect Plugin — Decompiled C99 Source
 *
 * Effect:       Multi Head (internal: MultiEko)
 * Category:     DLY
 * Primary Slot: DLY[8]
 * Binary Size:  7216 bytes
 * Entry Points: ITCM base = 0x00045400, init = 0x00045A75, process = 0x00045B95
 * Memory Map:   DTCM (DLY_RAM) = 0x20020800, SDRAM (DLY_SDRAM) = 0x80420000
 * Knobs (7):    [0] Mix, [1] Feedback, [2] Time, [3] Tone, [4] Mode, [5] Sync, [6] Trail
 */

#include "../decompiled_effect_common.h"

/* SDRAM delay buffer lengths: 176400 floats each (4.0 s @ 44.1 kHz, 0xAC440 bytes) */
#define MULTI_HEAD_BUF_LEN         176400
#define MULTI_HEAD_PRE_BUF_LEN     352         /* 351-sample (~7.96 ms) fixed pre-delay */
#define MULTI_HEAD_MOD_BUF_LEN     133         /* Tape wow/flutter modulated delay line */
#define MULTI_HEAD_MIN_DELAY_SMPS  882.0f      /* 20 ms */
#define MULTI_HEAD_MAX_DELAY_SMPS  176400.0f   /* 4000 ms */
#define MULTI_HEAD_CLIP_LIMIT      1.7f        /* Feedback delay input clip threshold */
#define MULTI_HEAD_PARAM_STEP      0.00022676f /* ~10 / 44100 (100 ms linear ramp) */
#define MULTI_HEAD_FADE_STEP       0.0005f     /* 2000-sample (~45.4 ms) fade ramp */

/* Tone LPF bilinear design constants (sub_00045F4C) */
#define MULTI_HEAD_TONE_F_MIN      1000.0f     /* Tone = 0 -> 1000 Hz */
#define MULTI_HEAD_TONE_F_SPAN     4000.0f     /* Tone = 1 -> 5000 Hz */
#define MULTI_HEAD_TONE_PI_OVER_FS 7.123792602e-5f /* pi / 44100 */
#define MULTI_HEAD_TONE_Q          0.8071067929f   /* 1/sqrt(2) + 0.1 */
#define MULTI_HEAD_TONE_TWO_Q      1.6142135859f   /* 2 * Q */

/* 2.5 Hz tape flutter sine LFO constants (sub_000460F8 @ 0x46760..0x46770) */
#define MULTI_HEAD_LFO_OMEGA       0.00035618962612164767 /* 2*pi*2.5 / 44100 */
#define MULTI_HEAD_LFO_PERIOD_F32  17640.0f               /* 44100 / 2.5 */
#define MULTI_HEAD_LFO_PERIOD_F64  17640.00000112896

/* 1.0f / 255.0f (embedded at PLUGIN+0x1B24 = 0x00046F24) */
static const float multi_head_d255 = 0.003921568859f;

/*
 * DTCM state layout (original hardware base: DLY_RAM = 0x20020800)
 */
typedef struct {
    uint8_t is_cleared;           /* +0x00: 1 when buffers are cleared */
    int32_t fb_rd_idx;            /* +0x08: feedback delay read index */
    int32_t fb_wr_idx;            /* +0x0C: feedback delay write index */
    float   target_delay_samples; /* +0x10: target delay in samples */
    float   cur_delay_samples;    /* +0x14: smoothed delay in samples */
    float   fb_state;             /* +0x18: filtered feedback delay output */
    float   fb_s0_scratch;        /* +0x1C: scratch s0 from feedback delay */
    float   fb_s1_scratch;        /* +0x20: scratch s1 from feedback delay */
    float   head_mix;             /* +0x24: combined multi-head wet output */
    float   fb_out_last;          /* +0x28: shadow copy of fb_state */
    float   lfo_phase;            /* +0x2C: 2.5 Hz sine LFO sample counter (0..17640) */
    int32_t pre_wr_idx;           /* +0x30: fixed 351-smp pre-delay write index */
    int32_t pre_rd_idx;           /* +0x34: fixed 351-smp pre-delay read index */
    int32_t mod_wr_idx;           /* +0x38: modulated flutter delay write index */
    int32_t mod_rd_idx;           /* +0x3C: modulated flutter delay read index */
    float   mod_depth;            /* +0x40: mode-selected modulation depth (0.25/0.5/0.85) */
    float   tone_last;            /* +0x44: cached tone value */
    float   tone_fc;              /* +0x48: tone LPF cutoff Hz (1000..5000) */
    float   tone_a0;              /* +0x4C: bilinear denominator a0 */
    float   tone_K;               /* +0x50: tan(pi * fc / fs) */
    float   tone_Q;               /* +0x54: filter Q (0.8071068) */
    float   tone_K2Q;             /* +0x58: K * K * Q */
    float   tone_inv_a0;          /* +0x5C: 1 / a0 */
    float   target_mix;           /* +0x60: target mix (0..1) */
    float   cur_mix;              /* +0x64: smoothed mix (0..1) */
    float   target_feedback;      /* +0x68: target feedback (0..1) */
    float   cur_feedback;         /* +0x6C: smoothed feedback (0..1) */
    float   time_raw;             /* +0x70: knob[2] shadow */
    float   time_param;           /* +0x74: knob[2] */
    float   tone_raw;             /* +0x78: knob[3] * d255 */
    float   cur_tone;             /* +0x7C: active tone value (triggers coeff recalc) */
    float   mode_raw;             /* +0x80: knob[4] shadow */
    float   mode_param;           /* +0x84: knob[4] (0..11) */
    float   sync_raw;             /* +0x88: knob[5] shadow */
    float   sync_param;           /* +0x8C: knob[5] (0 or 1) */
    float   trail_raw;            /* +0x90: knob[6] shadow */
    float   trail_param;          /* +0x94: knob[6] (0 or 1) */
    float   target_fade;          /* +0x98: input fade target (1.0f) */
    float   cur_fade;             /* +0x9C: input fade ramp (0..1) */
    int32_t head_wr_idx;          /* +0xA0: primary 4-head delay write index */
    float   lpf_a[2];             /* +0xA4: Tone LPF denominator [a1, a2] */
    float   pre_buf[MULTI_HEAD_PRE_BUF_LEN]; /* +0xAC: 352-float pre-delay buffer */
    float   mod_buf[MULTI_HEAD_MOD_BUF_LEN]; /* +0x62C: 133-float flutter delay buffer */
    float   lpf_x[5][3];          /* +0x840: 5x Direct Form I LPF input histories */
    float   lpf_y[5][3];          /* +0x87C: 5x Direct Form I LPF output histories */
    float   lpf_b[3];             /* +0x8B8: Tone LPF numerator [b0, b1, b2] */
    int32_t head_rd_idx[4];       /* +0x8C4: 4 playback head read indices */
    float   head_cur[4];          /* +0x8D4: 4 current raw head samples */
    float   head_prev[4];         /* +0x8E4: 4 previous raw head samples (1-smp lag) */
    float   head_tap[4];          /* +0x8F4: 4 linearly interpolated head taps */
} multi_head_state_t;

static multi_head_state_t s_mh;

/*
 * SDRAM delay lines:
 *   s_mh_fb_buf:    DLY_SDRAM + 0x00000 (0x80420000), 176400 floats (0xAC440 bytes)
 *   s_mh_heads_buf: DLY_SDRAM + 0xAC440 (0x804CC440), 176400 floats (0xAC440 bytes)
 */
static float s_mh_fb_buf[MULTI_HEAD_BUF_LEN];
static float s_mh_heads_buf[MULTI_HEAD_BUF_LEN];

/* sub_0004679C: Convert Sync / Time / TapTempo to clamped delay length in samples */
static float multi_head_calc_delay_samples(int sync, int time_val, uint16_t tap_tempo)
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

    if (samples > MULTI_HEAD_MAX_DELAY_SMPS) {
        return MULTI_HEAD_MAX_DELAY_SMPS;
    }
    if (samples < MULTI_HEAD_MIN_DELAY_SMPS) {
        return MULTI_HEAD_MIN_DELAY_SMPS;
    }
    return samples;
}

/* sub_00045F4C: Recompute 2nd-order bilinear Tone LPF coefficients (1..5 kHz, Q=0.8071) */
static void multi_head_update_tone_lpf(void)
{
    float t = s_mh.cur_tone;
    s_mh.tone_last = t;

    float fc = MULTI_HEAD_TONE_F_MIN + (t * MULTI_HEAD_TONE_F_SPAN) * t;
    s_mh.tone_fc = fc;

    float K = tanf(fc * MULTI_HEAD_TONE_PI_OVER_FS);
    s_mh.tone_K = K;

    float q = MULTI_HEAD_TONE_Q;
    s_mh.tone_Q = q;

    float k2q = (K * K) * q;
    s_mh.tone_K2Q = k2q;

    float a0 = (k2q + K) + q;
    s_mh.tone_a0 = a0;

    float inv_a0 = 1.0f / a0;
    s_mh.tone_inv_a0 = inv_a0;

    float b0 = k2q * inv_a0;
    s_mh.lpf_b[0] = b0;
    s_mh.lpf_b[1] = b0 * 2.0f;
    s_mh.lpf_b[2] = b0;

    s_mh.lpf_a[0] = (MULTI_HEAD_TONE_TWO_Q * (K * K - 1.0f)) * inv_a0;
    s_mh.lpf_a[1] = ((k2q - K) + q) * inv_a0;
}

/* sub_0004600C: Reset pre-delay, flutter delay, head taps, and both SDRAM delay buffers */
static void multi_head_reset_buffers(void)
{
    s_mh.fb_rd_idx     = 0;
    s_mh.fb_wr_idx     = 0;
    s_mh.fb_s0_scratch = 0.0f;
    s_mh.fb_s1_scratch = 0.0f;
    s_mh.pre_wr_idx    = MULTI_HEAD_PRE_BUF_LEN - 1; /* 351 */
    s_mh.pre_rd_idx    = 0;
    s_mh.mod_wr_idx    = 0;
    s_mh.mod_rd_idx    = 0;

    memset(s_mh.pre_buf, 0, sizeof(s_mh.pre_buf));
    memset(s_mh.mod_buf, 0, sizeof(s_mh.mod_buf));
    memset(s_mh_fb_buf, 0, sizeof(s_mh_fb_buf));

    s_mh.is_cleared = 1;
    s_mh.head_wr_idx = 0;

    for (int k = 0; k < 4; k++) {
        s_mh.head_rd_idx[k] = 0;
        s_mh.head_cur[k]    = 0.0f;
        s_mh.head_prev[k]   = 0.0f;
        s_mh.head_tap[k]    = 0.0f;
    }

    memset(s_mh_heads_buf, 0, sizeof(s_mh_heads_buf));
    s_mh.fb_state = 0.0f;
}

/* Linear slew-rate limiter (step = 0.0005f per sample) */
static float multi_head_slew(float cur, float target)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += MULTI_HEAD_FADE_STEP;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= MULTI_HEAD_FADE_STEP;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* Direct Form I Tone LPF step for instance idx (0..3 = heads, 4 = feedback delay) */
static float multi_head_tone_biquad(int idx, float in)
{
    float *x = s_mh.lpf_x[idx];
    float *y = s_mh.lpf_y[idx];
    x[0] = in;
    float out = s_mh.lpf_b[0] * x[0] + s_mh.lpf_b[1] * x[1] + s_mh.lpf_b[2] * x[2]
              - s_mh.lpf_a[0] * y[1] - s_mh.lpf_a[1] * y[2];
    y[0] = out;
    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return out;
}

/*
 * sub_000460F8: Core multi-head tape echo engine
 *   1. Write input to 4-head SDRAM delay line, read 4 taps at 0.25x / 0.50x / 0.75x / 1.00x
 *   2. Filter each head through the 2nd-order Tone LPF
 *   3. Combine heads + select flutter depth via Mode (0..11) -> s_mh.head_mix
 *   4. Pass head_mix through 351-sample fixed pre-delay + 2.5 Hz sine flutter delay
 *   5. Mix with feedback, clip to +/-1.7, delay by 0.5x time in secondary SDRAM buffer,
 *      filter through Tone LPF #4 -> returns fb_filt
 */
static float multi_head_engine_tick(float in, float delay_samples)
{
    int32_t d_full = (int32_t)delay_samples;
    float frac_full = delay_samples - (float)d_full;

    /* 1. Write input (with fade ramp) into primary 4-head delay buffer */
    int32_t hwr = s_mh.head_wr_idx;
    s_mh_heads_buf[hwr] = in * s_mh.cur_fade;
    hwr++;
    if (hwr > (MULTI_HEAD_BUF_LEN - 1)) {
        hwr = 0;
    }
    s_mh.head_wr_idx = hwr;

    /* 2. Read 4 taps at 1/4, 1/2, 3/4, 1x delay_samples with 1-sample-lag interpolation */
    float half_delay = delay_samples * 0.5f;
    int32_t d_taps[4];
    d_taps[0] = (int32_t)(delay_samples * 0.25f);
    d_taps[1] = (int32_t)half_delay;
    d_taps[2] = (int32_t)(delay_samples * 0.75f);
    d_taps[3] = d_full;

    float one_minus_frac = 1.0f - frac_full;
    for (int k = 0; k < 4; k++) {
        int32_t rd = hwr - d_taps[k];
        if (rd < 0) {
            rd += MULTI_HEAD_BUF_LEN;
        }
        s_mh.head_rd_idx[k] = rd;

        float cur = s_mh_heads_buf[rd];
        s_mh.head_cur[k] = cur;
        s_mh.head_tap[k] = cur * one_minus_frac + s_mh.head_prev[k] * frac_full;
        s_mh.head_prev[k] = cur;
    }

    /* 3. Filter each playback head independently through Tone LPF */
    float h1 = multi_head_tone_biquad(0, s_mh.head_tap[0]);
    float h2 = multi_head_tone_biquad(1, s_mh.head_tap[1]);
    float h3 = multi_head_tone_biquad(2, s_mh.head_tap[2]);
    float h4 = multi_head_tone_biquad(3, s_mh.head_tap[3]);

    /* 4. Mode (0..11) selects active head combination and flutter modulation depth */
    float mode = s_mh.mode_param;
    if (mode == 0.0f) {
        s_mh.head_mix  = h2;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 1.0f) {
        s_mh.head_mix  = (h1 + h2) * 0.5f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 2.0f) {
        s_mh.head_mix  = (h2 + h3) * 0.5f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 3.0f) {
        s_mh.head_mix  = (h3 + h4) * 0.5f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 4.0f) {
        s_mh.head_mix  = (h1 + h3) * 0.5f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 5.0f) {
        s_mh.head_mix  = (h2 + h4) * 0.5f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 6.0f) {
        s_mh.head_mix  = (h1 + h4) * 0.5f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 7.0f) {
        s_mh.head_mix  = (h1 + h2 + h3) * 0.33f;
        s_mh.mod_depth = 0.85f;
    } else if (mode == 8.0f) {
        s_mh.head_mix  = (h2 + h3 + h4) * 0.33f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 9.0f) {
        s_mh.head_mix  = (h1 + h2 + h4) * 0.33f;
        s_mh.mod_depth = 0.5f;
    } else if (mode == 10.0f) {
        s_mh.head_mix  = (h1 + h3 + h4) * 0.33f;
        s_mh.mod_depth = 0.25f;
    } else if (mode == 11.0f) {
        s_mh.head_mix  = (h1 + h2 + h3 + h4) * 0.25f;
        s_mh.mod_depth = 0.85f;
    } else {
        s_mh.head_mix  = 0.0f;
    }

    /* 5. Fixed 351-sample (~7.96 ms) pre-delay buffer in DTCM */
    int32_t pwr = s_mh.pre_wr_idx;
    s_mh.pre_buf[pwr] = s_mh.head_mix;
    pwr++;
    if (pwr >= MULTI_HEAD_PRE_BUF_LEN) {
        pwr = 0;
    }
    s_mh.pre_wr_idx = pwr;

    int32_t prd = s_mh.pre_rd_idx;
    float pre_out = s_mh.pre_buf[prd];
    prd++;
    if (prd >= MULTI_HEAD_PRE_BUF_LEN) {
        prd = 0;
    }
    s_mh.pre_rd_idx = prd;

    /* 6. 2.5 Hz sine-modulated tape flutter delay line (10 .. 10 + 113*depth samples) */
    float lfo = sinf((float)((double)s_mh.lfo_phase * MULTI_HEAD_LFO_OMEGA));
    float mod_delay = 10.0f + (s_mh.mod_depth * 113.0f) * ((lfo + 1.0f) * 0.5f);

    s_mh.lfo_phase += 1.0f;
    if (s_mh.lfo_phase > MULTI_HEAD_LFO_PERIOD_F32) {
        s_mh.lfo_phase = (float)((double)s_mh.lfo_phase - MULTI_HEAD_LFO_PERIOD_F64);
    }

    int32_t mod_d_int = (int32_t)mod_delay;
    float mod_frac = mod_delay - (float)mod_d_int;

    int32_t mwr = s_mh.mod_wr_idx;
    s_mh.mod_buf[mwr] = pre_out;
    mwr++;
    if (mwr > (MULTI_HEAD_MOD_BUF_LEN - 1)) {
        mwr = 0;
    }
    s_mh.mod_wr_idx = mwr;

    int32_t mrd = mwr - mod_d_int;
    if (mrd < 0) {
        mrd += MULTI_HEAD_MOD_BUF_LEN;
    }
    s_mh.mod_rd_idx = mrd;
    float ms0 = s_mh.mod_buf[mrd];

    mrd--;
    if (mrd < 0) {
        mrd += MULTI_HEAD_MOD_BUF_LEN;
    }
    s_mh.mod_rd_idx = mrd;
    float ms1 = s_mh.mod_buf[mrd];

    float mod_out = ms1 * mod_frac + ms0 * (1.0f - mod_frac);

    /* 7. Feedback sum, +/-1.7 hard clip, secondary 0.5x SDRAM delay line, and Tone LPF #4 */
    float fb_in = mod_out + s_mh.fb_state * s_mh.cur_feedback;
    if (fb_in < -MULTI_HEAD_CLIP_LIMIT) {
        fb_in = -MULTI_HEAD_CLIP_LIMIT;
    } else if (fb_in > MULTI_HEAD_CLIP_LIMIT) {
        fb_in = MULTI_HEAD_CLIP_LIMIT;
    }

    int32_t fwr = s_mh.fb_wr_idx;
    s_mh_fb_buf[fwr] = fb_in * s_mh.cur_fade;
    fwr++;
    if (fwr > (MULTI_HEAD_BUF_LEN - 1)) {
        fwr = 0;
    }
    s_mh.fb_wr_idx = fwr;

    int32_t d_half = d_taps[1];
    float frac_half = half_delay - (float)d_half;

    int32_t frd = fwr - d_half;
    if (frd < 0) {
        frd += MULTI_HEAD_BUF_LEN;
    }
    s_mh.fb_rd_idx = frd;
    float fs0 = s_mh_fb_buf[frd];
    s_mh.fb_s0_scratch = fs0;

    frd--;
    if (frd < 0) {
        frd += MULTI_HEAD_BUF_LEN;
    }
    s_mh.fb_rd_idx = frd;
    float fs1 = s_mh_fb_buf[frd];
    s_mh.fb_s1_scratch = fs1;
    s_mh.fb_rd_idx = frd - 1;

    float fb_delayed = fs1 * frac_half + fs0 * (1.0f - frac_half);
    float fb_filt = multi_head_tone_biquad(4, fb_delayed);

    s_mh.fb_out_last = fb_filt;
    s_mh.fb_state    = fb_filt;
    return fb_filt;
}

/* Multi_Head_init (0x00045A75) */
void Multi_Head_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mh.cur_mix      = (float)knob[0] * multi_head_d255;
    s_mh.cur_feedback = (float)knob[1] * multi_head_d255;
    s_mh.time_param   = (float)knob[2];
    s_mh.cur_tone     = (float)knob[3] * multi_head_d255;
    s_mh.mode_param   = (float)knob[4];
    s_mh.sync_param   = (float)knob[5];
    s_mh.trail_param  = (float)knob[6];
    s_mh.cur_fade     = 0.0f;
    s_mh.lfo_phase    = 0.0f;

    s_mh.lpf_b[0] = 0.0f;
    s_mh.lpf_b[1] = 0.0f;
    s_mh.lpf_b[2] = 0.0f;
    s_mh.lpf_a[0] = 0.0f;
    s_mh.lpf_a[1] = 0.0f;

    memset(s_mh.lpf_x, 0, sizeof(s_mh.lpf_x));
    memset(s_mh.lpf_y, 0, sizeof(s_mh.lpf_y));

    s_mh.head_mix    = 0.0f;
    s_mh.fb_out_last = 0.0f;

    s_mh.cur_delay_samples = multi_head_calc_delay_samples(
        (int)s_mh.sync_param, (int)s_mh.time_param, *tapTempo);

    multi_head_reset_buffers();
    multi_head_update_tone_lpf();
}

/* Multi_Head_process (0x00045B95) */
void Multi_Head_process(float *data,
                        uint16_t frameSize,
                        uint16_t *knob,
                        uchar *bypassType,
                        uchar *moduleSwitch,
                        uint16_t *tapTempo,
                        uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_mh.target_mix      = (float)knob[0] * multi_head_d255;
    s_mh.target_feedback = (float)knob[1] * multi_head_d255;
    s_mh.time_raw        = (float)knob[2];
    s_mh.tone_raw        = (float)knob[3] * multi_head_d255;
    s_mh.mode_raw        = (float)knob[4];
    s_mh.sync_raw        = (float)knob[5];
    s_mh.trail_raw       = (float)knob[6];
    s_mh.target_fade     = 1.0f;

    s_mh.time_param  = s_mh.time_raw;
    s_mh.mode_param  = s_mh.mode_raw;
    s_mh.sync_param  = s_mh.sync_raw;
    s_mh.trail_param = s_mh.trail_raw;

    if (s_mh.cur_tone != s_mh.tone_raw) {
        s_mh.cur_tone = s_mh.tone_raw;
        multi_head_update_tone_lpf();
    }

    s_mh.target_delay_samples = multi_head_calc_delay_samples(
        (int)s_mh.sync_param, (int)s_mh.time_param, *tapTempo);

    float mix_step   = (s_mh.target_mix - s_mh.cur_mix) * MULTI_HEAD_PARAM_STEP;
    float fb_step    = (s_mh.target_feedback - s_mh.cur_feedback) * MULTI_HEAD_PARAM_STEP;
    float delay_step = (s_mh.target_delay_samples - s_mh.cur_delay_samples) * MULTI_HEAD_PARAM_STEP;

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float dry_l = data[i];
        float dry_r = data[i + 1];
        float out_l = dry_l;
        float out_r = dry_r;

        s_mh.cur_mix      += mix_step;
        s_mh.cur_feedback += fb_step;

        if (s_mh.sync_param == 1.0f) {
            s_mh.cur_delay_samples = s_mh.target_delay_samples;
        } else {
            s_mh.cur_delay_samples += delay_step;
        }

        if (*moduleSwitch != 0) {
            /* Active: mono-L input -> dual-mono output */
            float fb_out = multi_head_engine_tick(dry_l, s_mh.cur_delay_samples);
            s_mh.cur_fade = multi_head_slew(s_mh.cur_fade, s_mh.target_fade);

            float wet = fb_out + s_mh.head_mix;
            float m = s_mh.cur_mix;
            float out;
            if (m < 0.5f) {
                out = dry_l + (wet * m) * 2.0f;
            } else {
                out = wet + ((1.0f - m) * dry_l) * 2.0f;
            }

            s_mh.is_cleared = 0;
            out_l = out;
            out_r = out;
        } else if (s_mh.trail_param == 1.0f) {
            /* Bypassed with Trail ON: zero input, keep dry at unity even when mix >= 0.5 */
            float fb_out = multi_head_engine_tick(0.0f, s_mh.cur_delay_samples);
            s_mh.cur_fade = multi_head_slew(s_mh.cur_fade, s_mh.target_fade);

            float wet = fb_out + s_mh.head_mix;
            float m = s_mh.cur_mix;
            float out;
            if (m < 0.5f) {
                out = dry_l + (wet * m) * 2.0f;
            } else {
                out = wet + dry_l;
            }

            out_l = out;
            out_r = out;
        } else if (s_mh.trail_param == 0.0f) {
            /* Bypassed with Trail OFF: stereo dry pass-through and one-shot clear */
            if (s_mh.is_cleared == 0) {
                multi_head_reset_buffers();
                s_mh.cur_fade = 0.0f;
            }
        }

        data[i]     = out_l;
        data[i + 1] = out_r;
    }
}
