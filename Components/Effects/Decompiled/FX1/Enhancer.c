/*
 * Decompiled Ampero Mini DSP Effect: Enhancer (internal: Enhancer)
 * Primary slot: FX1[4] (5024 bytes) | Also in: FX2_DRV[20]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Enhancer_init @ 0x00023A89, Enhancer_process @ 0x00023C71
 *
 * Knobs (3):
 *   knob[0] = +3dB   (0 / 1 switch -> post-clip HPF/gain stage: -2.8 dB vs 0 dB)
 *   knob[1] = Bright (0 / 1 switch -> post-clip 1st-order LPF: ~2.6 kHz vs ~16.5 kHz)
 *   knob[2] = Volume (0..255 -> 0.115 + 0.885 * C25[knob[2]], shapes pre-clip 1st-order EQ/drive)
 *
 * Architecture (Clean/Harmonic Enhancer & Exciter):
 *   Mono-in (L) -> Volume-controlled 1st-order pre-EQ / gain IIR
 *   -> 4x linear-interpolated oversampled asymmetric cubic rational waveshaper
 *   + 40-tap 15 kHz anti-aliasing FIR (coeffAntiAliasing4x15k) + polarity inversion
 *   -> Bright-switched 1st-order LPF
 *   -> +3dB-switched 1st-order DC-blocking HPF / level switch
 *   -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* Oversampler & cached parameter state (FX1_RAM+0x00..+0x1C) */
static float s_os_x_cur;        /* +0x00 */
static float s_os_x_prev;       /* +0x04 */
static float s_vol_cur;         /* +0x08 */
static float s_vol_prev;        /* +0x0C */
static float s_plus3db_cur;     /* +0x10 */
static float s_plus3db_prev;    /* +0x14 */
static float s_bright_cur;      /* +0x18 */
static float s_bright_prev;     /* +0x1C */

/* Stage 1: Volume-controlled 1st-order pre-EQ IIR (FX1_RAM+0x20..+0x3C) */
static float s_eq1_b[2];        /* +0x20..+0x24 */
static float s_eq1_a[2];        /* +0x28..+0x2C */
static float s_eq1_x[2];        /* +0x30..+0x34 */
static float s_eq1_y[2];        /* +0x38..+0x3C */

/* Stage 4: +3dB-switched 1st-order HPF / output level (FX1_RAM+0x40..+0x5C) */
static float s_plus3db_b[2];    /* +0x40..+0x44 */
static float s_plus3db_a1;      /* +0x48 */
static float s_plus3db_x[2];    /* +0x50..+0x54 */
static float s_plus3db_y[2];    /* +0x58..+0x5C */

/* Stage 3: Bright-switched 1st-order LPF (FX1_RAM+0x60..+0x7C) */
static float s_bright_b[2];     /* +0x60..+0x64 */
static float s_bright_a1;       /* +0x68 */
static float s_bright_x[2];     /* +0x70..+0x74 */
static float s_bright_y[2];     /* +0x78..+0x7C */

/* Stage 2: 40-tap anti-aliasing FIR delay line (FX1_RAM+0x80..+0x11F) */
static float s_aa_buf[40];      /* +0x80 (160 bytes) */

/* ============================================================================
 * Internal DSP Helpers
 * ============================================================================ */

static void update_eq1_coeffs(float vol)
{
    s_eq1_b[0] = (float)((double)(vol * 0.7421875f) + 0.7423378);
    s_eq1_b[1] = -(0.7420372f + vol * 0.7421875f);
    s_eq1_a[0] = (float)((double)vol + 0.0002024619);
    s_eq1_a[1] = 0.0002024619f - vol;
}

static void update_bright_coeffs(float bright)
{
    if (bright == 0.0f) {
        s_bright_b[0] =  0.1767734f;
        s_bright_b[1] =  0.1767734f;
        s_bright_a1   = -0.6464532f;
    } else if (bright == 1.0f) {
        s_bright_b[0] =  0.7745573f;
        s_bright_b[1] =  0.7745573f;
        s_bright_a1   =  0.5491147f;
    }
}

static void update_plus3db_coeffs(float plus3db)
{
    if (plus3db == 0.0f) {
        s_plus3db_b[0] =  0.7241784f;
        s_plus3db_b[1] = -0.7241784f;
        s_plus3db_a1   = -0.9999651f;
    } else if (plus3db == 1.0f) {
        s_plus3db_b[0] =  0.9978528f;
        s_plus3db_b[1] = -0.9978528f;
        s_plus3db_a1   = -0.9999519f;
    }
}

static float iir1_df1(float x0, const float b[2], float a1,
                      float x[2], float y[2])
{
    x[0] = x0;
    float y0 = b[0] * x0 + b[1] * x[1] - a1 * y[1];
    y[0] = y0;
    x[1] = x0;
    y[1] = y0;
    return y0;
}

/* Asymmetric cubic rational waveshaper */
static float waveshape_enhancer(float u)
{
    float a  = (u < 0.0f) ? -u : u;
    float a2 = a * a;
    float a3 = a * a2;

    if (u >= 0.0f) {
        float num = 5.321f * a3 - 17.02f * a2 + 55.15f * a;
        float den = a3 + 0.2738f * a2 - 9.044f * a + 51.41f;
        return num / den;
    } else {
        float num = 4.373f * a3 - 10.7f * a2 + 28.9f * a;
        float den = a3 + 0.09519f * a2 - 4.979f * a + 26.63f;
        return -num / den;
    }
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Enhancer_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    float plus3db = (float)knob[0];
    float bright  = (float)knob[1];
    float vol     = 0.115f + 0.885f * C25[knob[2]];

    s_plus3db_prev = plus3db;
    s_bright_prev  = bright;
    s_vol_prev     = vol;

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    memset(s_eq1_x,     0, sizeof(s_eq1_x));
    memset(s_eq1_y,     0, sizeof(s_eq1_y));
    memset(s_plus3db_x, 0, sizeof(s_plus3db_x));
    memset(s_plus3db_y, 0, sizeof(s_plus3db_y));
    memset(s_bright_x,  0, sizeof(s_bright_x));
    memset(s_bright_y,  0, sizeof(s_bright_y));
    memset(s_aa_buf,    0, sizeof(s_aa_buf));

    update_eq1_coeffs(vol);
    update_bright_coeffs(bright);
    update_plus3db_coeffs(plus3db);
}

void Enhancer_process(float *data,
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

    float plus3db = (float)knob[0];
    float bright  = (float)knob[1];
    float vol     = 0.115f + 0.885f * C25[knob[2]];

    s_plus3db_cur = plus3db;
    s_bright_cur  = bright;
    s_vol_cur     = vol;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        if (vol != s_vol_prev) {
            s_vol_prev = vol;
            update_eq1_coeffs(vol);
        }
        if (plus3db != s_plus3db_prev) {
            s_plus3db_prev = plus3db;
            update_plus3db_coeffs(plus3db);
        }
        if (bright != s_bright_prev) {
            s_bright_prev = bright;
            update_bright_coeffs(bright);
        }

        float x_in = data[i];

        /* Stage 1: Volume-controlled 1st-order pre-EQ IIR */
        s_eq1_x[0] = x_in;
        float y1 = (s_eq1_b[0] * x_in + s_eq1_b[1] * s_eq1_x[1]
                    - s_eq1_a[1] * s_eq1_y[1]) / s_eq1_a[0];
        s_eq1_y[0] = y1;
        s_eq1_x[1] = x_in;
        s_eq1_y[1] = y1;

        s_os_x_cur = y1;

        /* Stage 2: 4x linear-interpolated oversampling + waveshaper + 40-tap AA FIR */
        float x0 = s_os_x_prev;
        float dx = (y1 - x0) / 3.0f;
        float u[4] = { x0, x0 + dx, x0 + dx * 2.0f, x0 + dx * 3.0f };
        float c[4];

        for (int j = 0; j < 4; j++) {
            c[j] = waveshape_enhancer(u[j]);
        }

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c[0];
        s_aa_buf[2] = c[1];
        s_aa_buf[1] = c[2];
        s_aa_buf[0] = c[3];

        float acc = 0.0f;
        for (int k = 39; k >= 0; k--) {
            acc += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }
        s_os_x_prev = y1;

        float y_aa = -acc;

        /* Stage 3: Bright-switched 1st-order LPF */
        float y_bright = iir1_df1(y_aa, s_bright_b, s_bright_a1,
                                  s_bright_x, s_bright_y);

        /* Stage 4: +3dB-switched 1st-order HPF / output level */
        float y_out = iir1_df1(y_bright, s_plus3db_b, s_plus3db_a1,
                               s_plus3db_x, s_plus3db_y);

        data[i]     = y_out;
        data[i + 1] = y_out;
    }
}
