/*
 * Para EQ (internal: ParaEQ)
 * Primary slot: EQ[4]  ITCM base: 0x0003B800  DTCM base: 0x2001D800  SDRAM: None
 * Entry points: init=0x0003C4C1  process=0x0003C65D  Binary size: 7968 bytes
 *
 * Knobs (15):
 *   [0] Band 1 (Hz), [1] Q 1 (10x Q), [2] Gain 1 (0..24 -> -12..+12 dB)
 *   [3] Band 2 (Hz), [4] Q 2 (10x Q), [5] Gain 2 (0..24 -> -12..+12 dB)
 *   [6] Band 3 (Hz), [7] Q 3 (10x Q), [8] Gain 3 (0..24 -> -12..+12 dB)
 *   [9] Band 4 (Hz), [10] Q 4 (10x Q), [11] Gain 4 (0..24 -> -12..+12 dB)
 *   [12] Lo Shelf (0..24 -> -12..+12 dB @ 500 Hz, Q=0.707)
 *   [13] Hi Shelf (0..24 -> -12..+12 dB @ 5000 Hz, Q=0.707)
 *   [14] Volume (0..255 -> 0.0..2.0x linear gain, slewed)
 *
 * Topology: 4 fully parametric RBJ peaking biquads + 2 fixed RBJ shelving
 * biquads (Lo Shelf 500 Hz, Hi Shelf 5 kHz) in series, mono-in (L) ->
 * dual-mono out (L/R) with slewed output volume.
 */

#include "../decompiled_effect_common.h"

#define PARA_EQ_NUM_PEAK   4
#define PARA_EQ_NUM_STAGES 6 /* 4 peaking + Lo Shelf + Hi Shelf */

/* Unnormalized Direct-Form I biquad state (48 bytes = 12 floats in DTCM) */
typedef struct {
    float b[3]; /* +0x00..+0x08: b0, b1, b2 */
    float a[3]; /* +0x0C..+0x14: a0, a1, a2 */
    float x[3]; /* +0x18..+0x20: x[n], x[n-1], x[n-2] */
    float y[3]; /* +0x24..+0x2C: y[n], y[n-1], y[n-2] */
} para_biquad_t;

typedef struct {
    float cur;
    float prev;
} para_param_t;

/* Original DTCM (EQ_RAM = 0x2001D800) state layout */
static para_param_t  s_params[15];                /* EQ_RAM+0x000..0x077 (120 B) */
static para_biquad_t s_stages[PARA_EQ_NUM_STAGES]; /* EQ_RAM+0x078..0x197 (288 B) */

/*
 * RBJ Peaking EQ biquad design (matches sub_0003D138 / D220 / D308 / D3F0
 * and inline coefficient updates in Para_EQ_process).
 */
static void calc_peaking_band(int band_idx)
{
    int base = band_idx * 3;
    if (s_params[base + 1].prev == 0.0f) {
        s_params[base + 1].prev = 1.0f;
    }

    float freq    = s_params[base + 0].prev;
    float q_val   = s_params[base + 1].prev * 0.1f;
    float gain_db = s_params[base + 2].prev - 12.0f;

    float A     = powf(10.0f, gain_db / 40.0f);
    float w0    = (freq / 44100.0f) * 6.28318548f; /* 0x40C90FDB = 2*PI */
    float alpha = sinf(w0) / (2.0f * q_val);
    float cw    = cosf(w0);

    para_biquad_t *st = &s_stages[band_idx];
    st->b[0] =  1.0f + alpha * A;
    st->b[1] = -2.0f * cw;
    st->b[2] =  1.0f - alpha * A;
    st->a[0] =  1.0f + alpha / A;
    st->a[1] = -2.0f * cw;
    st->a[2] =  1.0f - alpha / A;
}

/*
 * RBJ Low Shelf biquad design @ 500 Hz, 2*Q = 1.414 (matches sub_0003CFC0).
 * Stage 4 at EQ_RAM+0x138 (b) / EQ_RAM+0x144 (a).
 */
static void calc_lo_shelf(void)
{
    const float w0    = 0.0712379366f; /* 0x3D91E532 = 2*PI*500/44100 */
    const float two_q = 1.414f;        /* 0x3FB4FDF4 */

    float gain_db = s_params[12].prev - 12.0f;
    float A       = powf(10.0f, gain_db / 40.0f);
    float alpha   = sinf(w0) / two_q;
    float cw      = cosf(w0);
    float sqA     = sqrtf(A);
    float Ap1     = A + 1.0f;
    float Am1     = A - 1.0f;
    float two_sqA_alpha = 2.0f * sqA * alpha;

    para_biquad_t *st = &s_stages[4];
    st->b[0] =  A * ((Ap1 - Am1 * cw) + two_sqA_alpha);
    st->b[1] =  2.0f * A * (Am1 - Ap1 * cw);
    st->b[2] =  A * ((Ap1 - Am1 * cw) - two_sqA_alpha);
    st->a[0] =  (Ap1 + Am1 * cw) + two_sqA_alpha;
    st->a[1] = -2.0f * (Am1 + Ap1 * cw);
    st->a[2] =  (Ap1 + Am1 * cw) - two_sqA_alpha;
}

/*
 * RBJ High Shelf biquad design @ 5000 Hz, 2*Q = 1.414 (matches sub_0003CE48).
 * Stage 5 at EQ_RAM+0x168 (b) / EQ_RAM+0x174 (a).
 */
static void calc_hi_shelf(void)
{
    const float w0    = 0.712379277f; /* 0x3F365E7D = 2*PI*5000/44100 */
    const float two_q = 1.414f;       /* 0x3FB4FDF4 */

    float gain_db = s_params[13].prev - 12.0f;
    float A       = powf(10.0f, gain_db / 40.0f);
    float alpha   = sinf(w0) / two_q;
    float cw      = cosf(w0);
    float sqA     = sqrtf(A);
    float Ap1     = A + 1.0f;
    float Am1     = A - 1.0f;
    float two_sqA_alpha = 2.0f * sqA * alpha;

    para_biquad_t *st = &s_stages[5];
    st->b[0] =  A * ((Ap1 + Am1 * cw) + two_sqA_alpha);
    st->b[1] = -2.0f * A * (Am1 + Ap1 * cw);
    st->b[2] =  A * ((Ap1 + Am1 * cw) - two_sqA_alpha);
    st->a[0] =  (Ap1 - Am1 * cw) + two_sqA_alpha;
    st->a[1] =  2.0f * (Am1 - Ap1 * cw);
    st->a[2] =  (Ap1 - Am1 * cw) - two_sqA_alpha;
}

/* Unnormalized Direct-Form I biquad sample step (divides by a[0] per sample) */
static float biquad_step(para_biquad_t *st, float in)
{
    float x1 = st->x[1];
    float x2 = st->x[2];
    float y1 = st->y[1];
    float y2 = st->y[2];

    st->x[0] = in;
    float acc = in * st->b[0] + x1 * st->b[1] + x2 * st->b[2]
              - y1 * st->a[1] - y2 * st->a[2];
    float out = acc / st->a[0];
    st->y[0] = out;

    st->x[2] = x1;
    st->x[1] = in;
    st->y[2] = y1;
    st->y[1] = out;
    return out;
}

void Para_EQ_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    for (int k = 0; k < 14; k++) {
        s_params[k].prev = (float)knob[k];
    }
    s_params[14].prev = (float)knob[14] * 0.00392156886f; /* PLUGIN+0x1D1C (1/255) */

    for (int s = 0; s < PARA_EQ_NUM_STAGES; s++) {
        s_stages[s].x[0] = 0.0f;
        s_stages[s].x[1] = 0.0f;
        s_stages[s].x[2] = 0.0f;
        s_stages[s].y[0] = 0.0f;
        s_stages[s].y[1] = 0.0f;
        s_stages[s].y[2] = 0.0f;
    }

    for (int b = 0; b < PARA_EQ_NUM_PEAK; b++) {
        calc_peaking_band(b);
    }
    calc_lo_shelf();
    calc_hi_shelf();
}

void Para_EQ_process(float *data,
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

    for (int k = 0; k < 14; k++) {
        s_params[k].cur = (float)knob[k];
    }

    /* Volume slew: +/-0.005 per block toward knob[14]/255 */
    float vol_target = (float)knob[14] * 0.00392156886f;
    s_params[14].cur = vol_target;
    float vol_cur = s_params[14].prev;
    if (vol_cur == vol_target) {
        vol_cur = vol_target;
    } else if (vol_target > vol_cur) {
        vol_cur += 0.005f;
        if (vol_cur > vol_target) {
            vol_cur = vol_target;
        }
    } else {
        vol_cur -= 0.005f;
        if (vol_cur < vol_target) {
            vol_cur = vol_target;
        }
    }
    s_params[14].prev = vol_cur;

    if ((int32_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Lazy coefficient update for the 4 parametric peaking bands */
        for (int b = 0; b < PARA_EQ_NUM_PEAK; b++) {
            int base = b * 3;
            if (s_params[base + 0].prev != s_params[base + 0].cur ||
                s_params[base + 1].prev != s_params[base + 1].cur ||
                s_params[base + 2].prev != s_params[base + 2].cur) {
                s_params[base + 0].prev = s_params[base + 0].cur;
                s_params[base + 1].prev = s_params[base + 1].cur;
                s_params[base + 2].prev = s_params[base + 2].cur;
                calc_peaking_band(b);
            }
        }

        /* Lazy coefficient update for Lo Shelf (500 Hz) and Hi Shelf (5 kHz) */
        if (s_params[12].prev != s_params[12].cur) {
            s_params[12].prev = s_params[12].cur;
            calc_lo_shelf();
        }
        if (s_params[13].prev != s_params[13].cur) {
            s_params[13].prev = s_params[13].cur;
            calc_hi_shelf();
        }

        /* Process mono left input through all 6 cascaded biquad stages */
        float sig = data[i];
        for (int s = 0; s < PARA_EQ_NUM_STAGES; s++) {
            sig = biquad_step(&s_stages[s], sig);
        }

        /* Dual-mono stereo output with 2.0x * vol gain */
        float out = sig * 2.0f * s_params[14].prev;
        data[i]     = out;
        data[i + 1] = out;
    }
}
