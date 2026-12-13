/*
 * Graphic EQ (internal: GraphicEQ)
 * Primary slot: EQ[5]  ITCM base: 0x0003B800  DTCM base: 0x2001D800  SDRAM: None
 * Entry points: init=0x0003C485  process=0x0003C651  Binary size: 8936 bytes
 *
 * Knobs (11):
 *   [0] 31Hz, [1] 63Hz, [2] 125Hz, [3] 250Hz, [4] 500Hz,
 *   [5] 1kHz, [6] 2kHz, [7] 4kHz,  [8] 8kHz,  [9] 16kHz  (0..24 -> -12..+12 dB)
 *   [10] Volume (0..255 -> 0.0..2.0x linear gain, slewed)
 *
 * Topology: 10-band octave graphic EQ implemented as 10 cascaded unnormalized
 * RBJ peaking biquads with fixed precomputed angular frequencies (w0) and
 * band-specific Q factors (modeled after a classic 10-band analog graphic EQ),
 * mono-in (L) -> dual-mono out (L/R) with slewed output volume.
 */

#include "../decompiled_effect_common.h"

#define GRAPHIC_EQ_NUM_BANDS 10

/* Unnormalized Direct-Form I biquad state (48 bytes = 12 floats in DTCM) */
typedef struct {
    float b[3]; /* +0x00..+0x08: b0, b1, b2 */
    float a[3]; /* +0x0C..+0x14: a0, a1, a2 */
    float x[3]; /* +0x18..+0x20: x[n], x[n-1], x[n-2] */
    float y[3]; /* +0x24..+0x2C: y[n], y[n-1], y[n-2] */
} graphic_biquad_t;

typedef struct {
    float cur;
    float prev;
} graphic_param_t;

typedef struct {
    float w0;    /* Precomputed 2*PI*fc/44100 (rad/sample) */
    float two_q; /* Precomputed 2*Q divisor for alpha = sin(w0) / two_q */
} graphic_band_spec_t;

/*
 * Exact per-band angular frequencies and 2*Q divisors from literal pools:
 *   Band 0 (31Hz):   fc=31 Hz,    Q=4.3 (2Q=8.6)
 *   Band 1 (63Hz):   fc=68 Hz,    Q=2.9 (2Q=5.8)
 *   Band 2 (125Hz):  fc=119 Hz,   Q=2.4 (2Q=4.8)
 *   Band 3 (250Hz):  fc=251 Hz,   Q=1.6 (2Q=3.2)
 *   Band 4 (500Hz):  fc=557 Hz,   Q=2.4 (2Q=4.8)
 *   Band 5 (1kHz):   fc=970 Hz,   Q=1.4 (2Q=2.8)
 *   Band 6 (2kHz):   fc=1947 Hz,  Q=0.8 (2Q=1.6)
 *   Band 7 (4kHz):   fc=4100 Hz,  Q=0.6 (2Q=1.2)
 *   Band 8 (8kHz):   fc=8013 Hz,  Q=0.7 (2Q=1.4)
 *   Band 9 (16kHz):  fc=15894 Hz, Q=1.0 (2Q=2.0)
 */
static const graphic_band_spec_t s_band_specs[GRAPHIC_EQ_NUM_BANDS] = {
    { 0.004416752f,  8.6f }, /* 0x3B90BA66, 0x4109999A */
    { 0.009688359f,  5.8f }, /* 0x3C1EBBEC, 0x40B9999A */
    { 0.01695463f,   4.8f }, /* 0x3C8AE46E, 0x4099999A */
    { 0.03576144f,   3.2f }, /* 0x3D127A96, 0x404CCCCD */
    { 0.07935905f,   4.8f }, /* 0x3DA28700, 0x4099999A */
    { 0.1382016f,    2.8f }, /* 0x3E0D84B7, 0x40333333 */
    { 0.2774005f,    1.6f }, /* 0x3E8E0770, 0x3FCCCCCD */
    { 0.584151f,     1.2f }, /* 0x3F158AEC, 0x3F99999A */
    { 1.141659f,     1.4f }, /* 0x3F9221E2, 0x3FB33333 */
    { 2.26451135f,   2.0f }, /* 0x4010EDC1, 0x40000000 */
};

/* Original DTCM (EQ_RAM = 0x2001D800) state layout */
static graphic_param_t  s_band_gain[GRAPHIC_EQ_NUM_BANDS]; /* EQ_RAM+0x000..0x04F (80 B) */
static graphic_param_t  s_vol;                             /* EQ_RAM+0x050..0x057 (8 B) */
static graphic_biquad_t s_stages[GRAPHIC_EQ_NUM_BANDS];    /* EQ_RAM+0x058..0x237 (480 B) */

/*
 * RBJ Peaking EQ biquad coefficient calculation for band b
 * (matches sub_0003D28C..sub_0003D80C, sub_0003D1E0, and inline updates in process).
 */
static void calc_band_coeffs(int b)
{
    float gain_db = s_band_gain[b].prev - 12.0f;
    float A       = powf(10.0f, gain_db / 40.0f);
    float w0      = s_band_specs[b].w0;
    float alpha   = sinf(w0) / s_band_specs[b].two_q;
    float cw      = cosf(w0);

    graphic_biquad_t *st = &s_stages[b];
    st->b[0] =  1.0f + alpha * A;
    st->b[1] = -2.0f * cw;
    st->b[2] =  1.0f - alpha * A;
    st->a[0] =  1.0f + alpha / A;
    st->a[1] = -2.0f * cw;
    st->a[2] =  1.0f - alpha / A;
}

/* Unnormalized Direct-Form I biquad sample step (divides by a[0] per sample) */
static float biquad_step(graphic_biquad_t *st, float in)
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

void Graphic_EQ_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    for (int b = 0; b < GRAPHIC_EQ_NUM_BANDS; b++) {
        s_band_gain[b].prev = (float)knob[b];
    }
    s_vol.prev = (float)knob[10] * 0.00392156886f; /* PLUGIN+0x2100 (1/255) */

    for (int b = 0; b < GRAPHIC_EQ_NUM_BANDS; b++) {
        s_stages[b].x[0] = 0.0f;
        s_stages[b].x[1] = 0.0f;
        s_stages[b].x[2] = 0.0f;
        s_stages[b].y[0] = 0.0f;
        s_stages[b].y[1] = 0.0f;
        s_stages[b].y[2] = 0.0f;
    }

    for (int b = 0; b < GRAPHIC_EQ_NUM_BANDS; b++) {
        calc_band_coeffs(b);
    }
}

void Graphic_EQ_process(float *data,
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

    for (int b = 0; b < GRAPHIC_EQ_NUM_BANDS; b++) {
        s_band_gain[b].cur = (float)knob[b];
    }

    /* Linear per-block volume slew (+/-0.005 toward knob[10]/255) */
    float vol_target = (float)knob[10] * 0.00392156886f;
    s_vol.cur = vol_target;
    float vol_cur = s_vol.prev;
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
    s_vol.prev = vol_cur;

    if ((int32_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Lazy RBJ peaking coefficient update for any modified band */
        for (int b = 0; b < GRAPHIC_EQ_NUM_BANDS; b++) {
            if (s_band_gain[b].prev != s_band_gain[b].cur) {
                s_band_gain[b].prev = s_band_gain[b].cur;
                calc_band_coeffs(b);
            }
        }

        /* Process mono left channel through all 10 cascaded peaking biquads */
        float sig = data[i];
        for (int b = 0; b < GRAPHIC_EQ_NUM_BANDS; b++) {
            sig = biquad_step(&s_stages[b], sig);
        }

        /* Dual-mono stereo output with 2.0x * vol gain */
        float out = sig * 2.0f * s_vol.prev;
        data[i]     = out;
        data[i + 1] = out;
    }
}
