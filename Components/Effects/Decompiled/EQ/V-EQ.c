/*
 * V-EQ (internal: VEQ)
 * Primary slot: EQ[6]  ITCM base: 0x0003B800  DTCM base: 0x2001D800  SDRAM: None
 * Entry points: init=0x0003C485  process=0x0003C571  Binary size: 8496 bytes
 *
 * Knobs (5):
 *   [0] 80Hz   (0..255 -> 0..1 -> -15..+15 dB @ 31 Hz, Q=0.216)
 *   [1] 240Hz  (0..255 -> 0..1 ->  -8..+10 dB @ 370 Hz, Q=0.712)
 *   [2] 750Hz  (0..255 -> 0..1 -> -10..+10 dB @ 664..713 Hz, Q=0.727..0.482)
 *   [3] 2.2kHz (0..255 -> 0..1 ->  -8..+8  dB @ 1446..1764 Hz, Q=0.442)
 *   [4] 6.6kHz (0..255 -> 0..1 -> -10..+10 dB @ 5849..6201 Hz, Q=0.923..0.682)
 *
 * Topology: 5-band Mesa/Boogie Mark-series-inspired graphic EQ modeled as
 * 5 cascaded unnormalized RBJ peaking biquads with asymmetric dB ranges and
 * slider-dependent center-frequency and Q drift on the upper 3 bands.
 * Mono-in (L) -> dual-mono out (L/R), unity output gain (no Volume knob).
 *
 * Note: C entry points are named V_EQ_init / V_EQ_process (hyphen replaced
 * with underscore for valid C99 identifiers).
 */

#include "../decompiled_effect_common.h"

#define VEQ_NUM_BANDS 5

/* Unnormalized Direct-Form I biquad state (48 bytes = 12 floats in DTCM) */
typedef struct {
    float b[3]; /* +0x00..+0x08: b0, b1, b2 */
    float a[3]; /* +0x0C..+0x14: a0, a1, a2 */
    float x[3]; /* +0x18..+0x20: x[n], x[n-1], x[n-2] */
    float y[3]; /* +0x24..+0x2C: y[n], y[n-1], y[n-2] */
} veq_biquad_t;

typedef struct {
    float cur;
    float prev;
} veq_param_t;

/* Original DTCM (EQ_RAM = 0x2001D800) state layout */
static veq_param_t  s_band[VEQ_NUM_BANDS];   /* EQ_RAM+0x000..0x027 (40 B) */
static veq_biquad_t s_stages[VEQ_NUM_BANDS]; /* EQ_RAM+0x028..0x117 (240 B) */

static void set_peaking_coeffs(veq_biquad_t *st, float w0, float A, float alpha)
{
    float cw = cosf(w0);
    st->b[0] =  1.0f + alpha * A;
    st->b[1] = -2.0f * cw;
    st->b[2] =  1.0f - alpha * A;
    st->a[0] =  1.0f + alpha / A;
    st->a[1] = -2.0f * cw;
    st->a[2] =  1.0f - alpha / A;
}

/* Band 0 (UI: 80Hz) -> 31 Hz, 2*Q = 0.432, gain = -15 + 30*k (matches sub_0003D000) */
static void calc_band0(void)
{
    const float w0    = 0.004416752f; /* 0x3B90BA66 = 2*PI*31/44100 */
    const float two_q = 0.432f;       /* 0x3EDD2F1B */

    float k       = s_band[0].prev;
    float gain_db = -15.0f + 30.0f * k;
    float A       = powf(10.0f, gain_db / 40.0f);
    float alpha   = sinf(w0) / two_q;
    set_peaking_coeffs(&s_stages[0], w0, A, alpha);
}

/* Band 1 (UI: 240Hz) -> 370 Hz, 2*Q = 1.424, gain = -8 + 18*k (matches sub_0003CD1C) */
static void calc_band1(void)
{
    const float w0    = 0.05271607f; /* 0x3D57ECCE = 2*PI*370/44100 */
    const float two_q = 1.424f;      /* 0x3FB645A2 */

    float k       = s_band[1].prev;
    float gain_db = -8.0f + 18.0f * k;
    float A       = powf(10.0f, gain_db / 40.0f);
    float alpha   = sinf(w0) / two_q;
    set_peaking_coeffs(&s_stages[1], w0, A, alpha);
}

/*
 * Band 2 (UI: 750Hz) -> fc = 664 + 49*k Hz, Q = 0.727 - 0.245*k,
 * gain = -10 + 20*k (matches sub_0003CEE8).
 */
static void calc_band2(void)
{
    float k       = s_band[2].prev;
    float fc      = 664.0f + 49.0f * k;
    float q_val   = (float)(0.72699999809265137 - (double)k * 0.24499999809265137);
    float gain_db = -10.0f + 20.0f * k;
    float A       = powf(10.0f, gain_db / 40.0f);
    float w0      = (fc / 44100.0f) * 6.28318548f; /* 0x40C90FDB */
    float alpha   = sinf(w0) / (2.0f * q_val);
    set_peaking_coeffs(&s_stages[2], w0, A, alpha);
}

/*
 * Band 3 (UI: 2.2kHz) -> fc = 1446 + 318*k Hz, 2*Q = 0.884,
 * gain = -8 + 16*k (matches sub_0003CC44).
 */
static void calc_band3(void)
{
    const float two_q = 0.884f; /* 0x3F624DD3 */

    float k       = s_band[3].prev;
    float fc      = 1446.0f + 318.0f * k;
    float gain_db = -8.0f + 16.0f * k;
    float A       = powf(10.0f, gain_db / 40.0f);
    float w0      = (fc / 44100.0f) * 6.28318548f; /* 0x40C90FDB */
    float alpha   = sinf(w0) / two_q;
    set_peaking_coeffs(&s_stages[3], w0, A, alpha);
}

/*
 * Band 4 (UI: 6.6kHz) -> fc = 5849 + 352*k Hz, Q = 0.923 - 0.241*k,
 * gain = -10 + 20*k (matches sub_0003CDD0).
 */
static void calc_band4(void)
{
    float k       = s_band[4].prev;
    float fc      = 5849.0f + 352.0f * k;
    float q_val   = (float)(0.92299997806549072 - (double)k * 0.24099997806549072);
    float gain_db = -10.0f + 20.0f * k;
    float A       = powf(10.0f, gain_db / 40.0f);
    float w0      = (fc / 44100.0f) * 6.28318548f; /* 0x40C90FDB */
    float alpha   = sinf(w0) / (2.0f * q_val);
    set_peaking_coeffs(&s_stages[4], w0, A, alpha);
}

/* Unnormalized Direct-Form I biquad sample step (divides by a[0] per sample) */
static float biquad_step(veq_biquad_t *st, float in)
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

void V_EQ_init(uint16_t *knob, uint16_t *tapTempo)
{
    const float k_inv255 = 0.00392156886f; /* PLUGIN+0x1F80 (1/255) */
    (void)tapTempo;

    for (int b = 0; b < VEQ_NUM_BANDS; b++) {
        s_band[b].prev = (float)knob[b] * k_inv255;
    }

    for (int b = 0; b < VEQ_NUM_BANDS; b++) {
        s_stages[b].x[0] = 0.0f;
        s_stages[b].x[1] = 0.0f;
        s_stages[b].x[2] = 0.0f;
        s_stages[b].y[0] = 0.0f;
        s_stages[b].y[1] = 0.0f;
        s_stages[b].y[2] = 0.0f;
    }

    calc_band0();
    calc_band1();
    calc_band2();
    calc_band3();
    calc_band4();
}

void V_EQ_process(float *data,
                  uint16_t frameSize,
                  uint16_t *knob,
                  uchar *bypassType,
                  uchar *moduleSwitch,
                  uint16_t *tapTempo,
                  uint16_t *extParam)
{
    const float k_inv255 = 0.00392156886f; /* PLUGIN+0x1F80 (1/255) */
    (void)bypassType;
    (void)tapTempo;
    (void)extParam;

    for (int b = 0; b < VEQ_NUM_BANDS; b++) {
        s_band[b].cur = (float)knob[b] * k_inv255;
    }

    if ((int32_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Lazy per-band coefficient recomputation on parameter change */
        if (s_band[0].prev != s_band[0].cur) {
            s_band[0].prev = s_band[0].cur;
            calc_band0();
        }
        if (s_band[1].prev != s_band[1].cur) {
            s_band[1].prev = s_band[1].cur;
            calc_band1();
        }
        if (s_band[2].prev != s_band[2].cur) {
            s_band[2].prev = s_band[2].cur;
            calc_band2();
        }
        if (s_band[3].prev != s_band[3].cur) {
            s_band[3].prev = s_band[3].cur;
            calc_band3();
        }
        if (s_band[4].prev != s_band[4].cur) {
            s_band[4].prev = s_band[4].cur;
            calc_band4();
        }

        /* Process mono left input through all 5 cascaded peaking biquads */
        float sig = data[i];
        for (int b = 0; b < VEQ_NUM_BANDS; b++) {
            sig = biquad_step(&s_stages[b], sig);
        }

        /* Dual-mono stereo output at unity gain (no volume control) */
        data[i]     = sig;
        data[i + 1] = sig;
    }
}
