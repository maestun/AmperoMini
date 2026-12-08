/*
 * Ampero Mini DSP Effect Plugin — Decompiled C99 Source
 *
 * Effect:       Ping Pong (internal: PingPong)
 * Category:     DLY
 * Primary Slot: DLY[7]
 * Binary Size:  4372 bytes
 * Entry Points: ITCM base = 0x00045400, init = 0x00045A49, process = 0x00045C8D
 * Memory Map:   DTCM (DLY_RAM) = 0x20020800, SDRAM (DLY_SDRAM) = 0x80420000
 * Knobs (5):    [0] Mix, [1] Feedback, [2] Time, [3] Sync, [4] Trail
 */

#include "../decompiled_effect_common.h"

/* Delay buffer length: 4.0 s @ 44.1 kHz = 176400 samples per ch (0x158880 bytes total) */
#define PING_PONG_BUF_LEN         176400
#define PING_PONG_MIN_DELAY_SMPS  882.0f       /* 20 ms */
#define PING_PONG_MAX_DELAY_SMPS  176400.0f    /* 4000 ms */
#define PING_PONG_CLIP_LIMIT      2.0f         /* Delay input hard-clip threshold */
#define PING_PONG_PARAM_STEP      0.00022676f  /* ~10 / 44100 (100 ms linear ramp) */
#define PING_PONG_FADE_STEP       0.0005f      /* 2000-sample (~45.4 ms) fade ramp */

/* Feedback bandpass RBJ biquad design constants (init @ 0x00045B2C) */
#define PING_PONG_LPF_W0          1.253788f    /* 2*pi*8800 / 44100 (fc = 8800 Hz, Q = 1.0) */
#define PING_PONG_HPF_W0          0.05699034f  /* 2*pi*400  / 44100 (fc = 400 Hz, Q = 0.8) */
#define PING_PONG_HPF_TWO_Q       1.6f         /* 2 * Q for HPF */

/* 1.0f / 255.0f (embedded at PLUGIN+0x1050 = 0x00046450) */
static const float ping_pong_d255 = 0.003921568859f;

/* Stereo Direct Form I biquad struct (72 bytes = 0x48, matching DLY_RAM+0x64 / +0xAC) */
typedef struct {
    float b[3];     /* +0x00: b0, b1, b2 (unnormalized RBJ numerator) */
    float a[3];     /* +0x0C: a0, a1, a2 (unnormalized RBJ denominator) */
    float x[2][3];  /* +0x18 / +0x30: ch0 / ch1 input history */
    float y[2][3];  /* +0x24 / +0x3C: ch0 / ch1 output history */
} ping_pong_biquad_t;

/*
 * DTCM state layout (original hardware base: DLY_RAM = 0x20020800)
 */
typedef struct {
    uint8_t is_cleared;           /* +0x00: 1 when SDRAM buffers are cleared */
    float   target_delay_samples; /* +0x04: target delay in samples */
    float   cur_delay_samples;    /* +0x08: smoothed delay in samples */
    float   target_mix;           /* +0x0C: target mix (0..1) */
    float   cur_mix;              /* +0x10: smoothed mix (0..1) */
    float   target_feedback;      /* +0x14: target feedback (0..1) */
    float   cur_feedback;         /* +0x18: smoothed feedback (0..1) */
    float   time_raw;             /* +0x1C: knob[2] shadow copy */
    float   time_param;           /* +0x20: knob[2] as float */
    float   sync_raw;             /* +0x24: knob[3] shadow copy */
    float   sync_param;           /* +0x28: knob[3] as float */
    float   trail_raw;            /* +0x2C: knob[4] shadow copy */
    float   trail_param;          /* +0x30: knob[4] as float */
    float   target_fade;          /* +0x34: input fade target (1.0f) */
    float   cur_fade;             /* +0x38: input fade ramp (0..1) */
    int32_t write_idx[2];         /* +0x3C: ch0/ch1 delay write indices */
    int32_t read_idx[2];          /* +0x44: ch0/ch1 delay read indices */
    float   last_s0[2];           /* +0x4C: ch0/ch1 scratch buf[read_idx] */
    float   last_s1[2];           /* +0x54: ch0/ch1 scratch */
    float   fb_out[2];            /* +0x5C: ch0 (R tap) & ch1 (L tap) filtered outputs */
    ping_pong_biquad_t lpf;       /* +0x64: 8.8 kHz LPF (Q = 1.0) */
    ping_pong_biquad_t hpf;       /* +0xAC: 400 Hz HPF (Q = 0.8) */
} ping_pong_state_t;

static ping_pong_state_t s_pp;

/*
 * SDRAM stereo delay lines:
 *   Base: DLY_SDRAM = 0x80420000
 *   Total size: 2 * 176400 * 4 = 1,411,200 bytes (0x00158880)
 */
static float s_pp_delay_buf[2][PING_PONG_BUF_LEN];

/* sub_00046338: Convert Sync / Time / TapTempo to clamped delay length in samples */
static float ping_pong_calc_delay_samples(int sync, int time_val, uint16_t tap_tempo)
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

    if (samples > PING_PONG_MAX_DELAY_SMPS) {
        return PING_PONG_MAX_DELAY_SMPS;
    }
    if (samples < PING_PONG_MIN_DELAY_SMPS) {
        return PING_PONG_MIN_DELAY_SMPS;
    }
    return samples;
}

/* sub_00046244: Hard-clipped (+/-2.0), linearly interpolated circular delay line */
static float ping_pong_delay_line(int ch, float in, float delay_samples)
{
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    if (in >= PING_PONG_CLIP_LIMIT) {
        in = PING_PONG_CLIP_LIMIT;
    } else if (in < -PING_PONG_CLIP_LIMIT) {
        in = -PING_PONG_CLIP_LIMIT;
    }

    int32_t wr = s_pp.write_idx[ch];
    s_pp_delay_buf[ch][wr] = in * s_pp.cur_fade;
    wr++;
    if (wr > (PING_PONG_BUF_LEN - 1)) {
        wr = 0;
    }
    s_pp.write_idx[ch] = wr;

    int32_t rd = wr - d_int;
    if (rd < 0) {
        rd += PING_PONG_BUF_LEN;
    }
    s_pp.read_idx[ch] = rd;
    float s0 = s_pp_delay_buf[ch][rd];
    s_pp.last_s0[ch] = s0;

    rd--;
    if (rd < 0) {
        rd += PING_PONG_BUF_LEN;
    }
    s_pp.read_idx[ch] = rd;
    float s1 = s_pp_delay_buf[ch][rd];
    s_pp.last_s1[ch] = s0;

    return s0 * (1.0f - frac) + s1 * frac;
}

/* Linear slew-rate limiter (step = 0.0005f per sample) */
static float ping_pong_slew(float cur, float target)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += PING_PONG_FADE_STEP;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= PING_PONG_FADE_STEP;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* Direct Form I RBJ biquad step (divides by a[0]) */
static float ping_pong_biquad_step(ping_pong_biquad_t *f, int ch, float in)
{
    float *x = f->x[ch];
    float *y = f->y[ch];
    x[0] = in;
    float num = f->b[0] * x[0] + f->b[1] * x[1] + f->b[2] * x[2]
              - f->a[1] * y[1] - f->a[2] * y[2];
    float out = num / f->a[0];
    y[0] = out;
    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return out;
}

/* Reset delay state and clear SDRAM buffers */
static void ping_pong_clear_delay(void)
{
    for (int ch = 0; ch < 2; ch++) {
        s_pp.write_idx[ch] = 0;
        s_pp.read_idx[ch]  = 0;
        s_pp.last_s0[ch]   = 0.0f;
        s_pp.last_s1[ch]   = 0.0f;
        s_pp.fb_out[ch]    = 0.0f;
    }
    s_pp.is_cleared = 1;
    memset(s_pp_delay_buf, 0, sizeof(s_pp_delay_buf));
}

/* Ping_Pong_init (0x00045A49) */
void Ping_Pong_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_pp.cur_mix      = (float)knob[0] * ping_pong_d255;
    s_pp.cur_feedback = (float)knob[1] * ping_pong_d255;
    s_pp.time_param   = (float)knob[2];
    s_pp.sync_param   = (float)knob[3];
    s_pp.trail_param  = (float)knob[4];
    s_pp.cur_fade     = 0.0f;

    ping_pong_clear_delay();

    s_pp.cur_delay_samples = ping_pong_calc_delay_samples(
        (int)s_pp.sync_param, (int)s_pp.time_param, *tapTempo);

    /* RBJ 2nd-order LPF: fc = 8800 Hz, Q = 1.0 (alpha = sin(w0) / 2.0) */
    float lpf_alpha = sinf(PING_PONG_LPF_W0) / 2.0f;
    float lpf_cos   = cosf(PING_PONG_LPF_W0);
    s_pp.lpf.b[0]   = (1.0f - lpf_cos) * 0.5f;
    s_pp.lpf.b[1]   = 1.0f - lpf_cos;
    s_pp.lpf.b[2]   = s_pp.lpf.b[0];
    s_pp.lpf.a[0]   = 1.0f + lpf_alpha;
    s_pp.lpf.a[1]   = -2.0f * lpf_cos;
    s_pp.lpf.a[2]   = 1.0f - lpf_alpha;

    /* RBJ 2nd-order HPF: fc = 400 Hz, Q = 0.8 (alpha = sin(w0) / 1.6) */
    float hpf_alpha = sinf(PING_PONG_HPF_W0) / PING_PONG_HPF_TWO_Q;
    float hpf_cos   = cosf(PING_PONG_HPF_W0);
    s_pp.hpf.b[0]   = (1.0f + hpf_cos) * 0.5f;
    s_pp.hpf.b[1]   = -1.0f - hpf_cos;
    s_pp.hpf.b[2]   = s_pp.hpf.b[0];
    s_pp.hpf.a[0]   = 1.0f + hpf_alpha;
    s_pp.hpf.a[1]   = -2.0f * hpf_cos;
    s_pp.hpf.a[2]   = 1.0f - hpf_alpha;

    memset(s_pp.lpf.x, 0, sizeof(s_pp.lpf.x));
    memset(s_pp.lpf.y, 0, sizeof(s_pp.lpf.y));
    memset(s_pp.hpf.x, 0, sizeof(s_pp.hpf.x));
    memset(s_pp.hpf.y, 0, sizeof(s_pp.hpf.y));
}

/* Ping_Pong_process (0x00045C8D) */
void Ping_Pong_process(float *data,
                       uint16_t frameSize,
                       uint16_t *knob,
                       uchar *bypassType,
                       uchar *moduleSwitch,
                       uint16_t *tapTempo,
                       uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_pp.target_mix      = (float)knob[0] * ping_pong_d255;
    s_pp.target_feedback = (float)knob[1] * ping_pong_d255;
    s_pp.time_raw        = (float)knob[2];
    s_pp.sync_raw        = (float)knob[3];
    s_pp.trail_raw       = (float)knob[4];
    s_pp.target_fade     = 1.0f;
    s_pp.time_param      = s_pp.time_raw;
    s_pp.sync_param      = s_pp.sync_raw;
    s_pp.trail_param     = s_pp.trail_raw;

    s_pp.target_delay_samples = ping_pong_calc_delay_samples(
        (int)s_pp.sync_param, (int)s_pp.time_param, *tapTempo);

    float mix_step   = (s_pp.target_mix - s_pp.cur_mix) * PING_PONG_PARAM_STEP;
    float fb_step    = (s_pp.target_feedback - s_pp.cur_feedback) * PING_PONG_PARAM_STEP;
    float delay_step = (s_pp.target_delay_samples - s_pp.cur_delay_samples) * PING_PONG_PARAM_STEP;

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float dry_l = data[i];
        float dry_r = data[i + 1];

        s_pp.cur_mix      += mix_step;
        s_pp.cur_feedback += fb_step;

        if (s_pp.sync_raw == 1.0f) {
            s_pp.cur_delay_samples = s_pp.target_delay_samples;
        } else {
            s_pp.cur_delay_samples += delay_step;
        }

        if (*moduleSwitch != 0) {
            /*
             * Crossed ping-pong topology (mono-L input):
             *   ch1 delay receives dry_L + fb_out[0] * feedback -> first echo on L at T
             *   ch0 delay receives fb_out[1] (unity)            -> bounce on R at 2T
             */
            float in_ch1 = dry_l + s_pp.fb_out[0] * s_pp.cur_feedback;
            float in_ch0 = s_pp.fb_out[1];

            s_pp.fb_out[0] = ping_pong_delay_line(0, in_ch0, s_pp.cur_delay_samples);
            s_pp.fb_out[1] = ping_pong_delay_line(1, in_ch1, s_pp.cur_delay_samples);

            s_pp.cur_fade = ping_pong_slew(s_pp.cur_fade, s_pp.target_fade);

            /* In-loop bandpass shaping: 8.8 kHz LPF -> 400 Hz HPF on both channels */
            float f0 = ping_pong_biquad_step(&s_pp.lpf, 0, s_pp.fb_out[0]);
            f0 = ping_pong_biquad_step(&s_pp.hpf, 0, f0);
            s_pp.fb_out[0] = f0;

            float f1 = ping_pong_biquad_step(&s_pp.lpf, 1, s_pp.fb_out[1]);
            f1 = ping_pong_biquad_step(&s_pp.hpf, 1, f1);
            s_pp.fb_out[1] = f1;

            s_pp.is_cleared = 0;

            data[i]     = dry_l + f1 * s_pp.cur_mix;
            data[i + 1] = dry_r + f0 * s_pp.cur_mix;
        } else if (s_pp.trail_param == 1.0f) {
            /* Bypassed with Trail ON: recirculate ping-pong loop without dry injection */
            float in_ch1 = s_pp.fb_out[0] * s_pp.cur_feedback;
            float in_ch0 = s_pp.fb_out[1];

            s_pp.fb_out[0] = ping_pong_delay_line(0, in_ch0, s_pp.cur_delay_samples);
            s_pp.fb_out[1] = ping_pong_delay_line(1, in_ch1, s_pp.cur_delay_samples);

            s_pp.cur_fade = ping_pong_slew(s_pp.cur_fade, s_pp.target_fade);

            float f0 = ping_pong_biquad_step(&s_pp.lpf, 0, s_pp.fb_out[0]);
            f0 = ping_pong_biquad_step(&s_pp.hpf, 0, f0);
            s_pp.fb_out[0] = f0;

            float f1 = ping_pong_biquad_step(&s_pp.lpf, 1, s_pp.fb_out[1]);
            f1 = ping_pong_biquad_step(&s_pp.hpf, 1, f1);
            s_pp.fb_out[1] = f1;

            data[i]     = dry_l + f1 * s_pp.cur_mix;
            data[i + 1] = dry_r + f0 * s_pp.cur_mix;
        } else if (s_pp.trail_param == 0.0f && s_pp.is_cleared == 0) {
            /* Bypassed with Trail OFF: leave dry untouched in-place and clear buffers */
            ping_pong_clear_delay();
            s_pp.cur_fade = 0.0f;
        }
    }
}
