/*
 * Decompiled Ampero Mini DSP Effect: Comprosso (internal: Comprosso)
 * Primary slot: FX1[0] (5632 bytes)  |  Also in: FX2_DRV[16]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: unused
 * Entry points: Comprosso_init @ 0x000243B9, Comprosso_process @ 0x000244FD
 *
 * Architecture:
 *   Ross-style mono optical/OTA pedal compressor (dual-mono output):
 *     - Per-sample linear parameter slewing (0.0001 / sample) for Sustain & Output
 *     - Feedforward peak detector with Sustain pre-gain (3.0x .. 100.0x)
 *     - Hard-knee 100:1 limiter curve above -10 dBFS
 *     - dB-domain 1-pole attack (3 ms) / release (240 ms) gain-reduction smoother
 *     - Two cascaded fixed voicing biquads (subtle low-end HPF + warm top-end roll-off)
 *     - Coupled Sustain + Output makeup gain stage: 5 * Output * (1 + 10 * Sustain)
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Embedded RODATA Lookup Table (PLUGIN+0xFEC, 256 floats)
 * 4th-power taper curve: approx. (i / 255)^4 truncated to 5 decimal places
 * ============================================================================ */

static const float kComprossoSustainTable[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 9.9999997e-06f,
    9.9999997e-06f, 9.9999997e-06f, 1.9999999e-05f, 2.9999999e-05f, 2.9999999e-05f, 3.9999999e-05f, 4.9999999e-05f, 5.9999998e-05f,
    7.0000002e-05f, 9.0000001e-05f, 9.9999997e-05f, 0.00012f, 0.00014f, 0.00016f, 0.00019000001f, 0.00021f,
    0.00023999999f, 0.00028000001f, 0.00031f, 0.00034999999f, 0.00039f, 0.00044f, 0.00049000001f, 0.00053999998f,
    0.00060000003f, 0.00066000002f, 0.00073000003f, 0.00079999998f, 0.00088000001f, 0.00095999998f, 0.00105f, 0.00115f,
    0.00125f, 0.00136f, 0.00147f, 0.0016f, 0.0017199999f, 0.00186f, 0.0020099999f, 0.0021599999f,
    0.00232f, 0.0024900001f, 0.0026700001f, 0.0028599999f, 0.00306f, 0.00327f, 0.00349f, 0.0037199999f,
    0.0039599999f, 0.00422f, 0.0044800001f, 0.0047599999f, 0.0050499998f, 0.0053599998f, 0.0056699999f, 0.0060000001f,
    0.0063499999f, 0.0067099999f, 0.00709f, 0.0074800001f, 0.00789f, 0.0083100004f, 0.00875f, 0.0092099998f,
    0.0096800001f, 0.01018f, 0.01069f, 0.01122f, 0.01177f, 0.01234f, 0.01293f, 0.01354f,
    0.01418f, 0.01483f, 0.01551f, 0.016209999f, 0.01694f, 0.017689999f, 0.01846f, 0.01926f,
    0.02008f, 0.02093f, 0.021810001f, 0.022709999f, 0.02365f, 0.02461f, 0.025599999f, 0.02661f,
    0.027659999f, 0.02874f, 0.029850001f, 0.030999999f, 0.032170001f, 0.033380002f, 0.034619998f, 0.0359f,
    0.037209999f, 0.038559999f, 0.03994f, 0.041359998f, 0.042819999f, 0.04431f, 0.045850001f, 0.047419999f,
    0.049040001f, 0.050689999f, 0.052390002f, 0.054129999f, 0.055909999f, 0.057739999f, 0.059610002f, 0.061519999f,
    0.063479997f, 0.06549f, 0.067539997f, 0.069650002f, 0.071800001f, 0.074000001f, 0.076250002f, 0.078550003f,
    0.080899999f, 0.083310001f, 0.085770003f, 0.08828f, 0.090850003f, 0.09347f, 0.096150003f, 0.098889999f,
    0.10169f, 0.10454f, 0.10746f, 0.11043f, 0.11347f, 0.11656f, 0.11973f, 0.12295f,
    0.12624f, 0.1296f, 0.13302f, 0.13651f, 0.14005999f, 0.14369f, 0.14737999f, 0.15115f,
    0.15499f, 0.15889999f, 0.16289f, 0.16695f, 0.17107999f, 0.17529f, 0.17958f, 0.18395001f,
    0.18839f, 0.19292f, 0.19753f, 0.20220999f, 0.20699f, 0.21184f, 0.21678001f, 0.22181f,
    0.22691999f, 0.23213001f, 0.23741999f, 0.2428f, 0.24827f, 0.25382999f, 0.25949001f, 0.26524001f,
    0.27107999f, 0.27702001f, 0.28306001f, 0.28920001f, 0.29543999f, 0.30177f, 0.30820999f, 0.31474999f,
    0.32139f, 0.32813999f, 0.33500001f, 0.34196001f, 0.34902999f, 0.35620001f, 0.36348999f, 0.37088999f,
    0.3784f, 0.38602999f, 0.39377001f, 0.40162f, 0.40959999f, 0.41769001f, 0.42590001f, 0.43423f,
    0.44268f, 0.45124999f, 0.45995f, 0.46878001f, 0.47773001f, 0.48679999f, 0.49601001f, 0.50534999f,
    0.51481003f, 0.52441001f, 0.53415f, 0.54402f, 0.55401999f, 0.56415999f, 0.57444f, 0.58486003f,
    0.59543002f, 0.60613f, 0.61698002f, 0.62796998f, 0.63911003f, 0.65039998f, 0.66183001f, 0.67342001f,
    0.68515003f, 0.69704002f, 0.70908999f, 0.72128999f, 0.73364002f, 0.74615997f, 0.75883001f, 0.77165997f,
    0.78465998f, 0.79781997f, 0.81114f, 0.82463002f, 0.83828998f, 0.85211998f, 0.86611998f, 0.88028997f,
    0.89463001f, 0.90915f, 0.92383999f, 0.93870997f, 0.95376003f, 0.96899003f, 0.98439997f, 1.0f
};

/* PLUGIN+0x13EC: 1.0f / 255.0f */
static const float kComprossoInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00, 124 bytes)
 * ============================================================================ */

static float s_attack_time;     /* FX1_RAM+0x00: 0.003f s */
static float s_attack_coeff;    /* FX1_RAM+0x04: expf(-2.1972f / (0.003f * 44100.0f)) */
static float s_release_time;    /* FX1_RAM+0x08: 0.24f s */
static float s_release_coeff;   /* FX1_RAM+0x0C: expf(-2.1972f / (0.24f * 44100.0f)) */
static float s_env_db;          /* FX1_RAM+0x10: smoothed gain reduction (dB, <= 0) */
static float s_sustain_target;  /* FX1_RAM+0x14: target Sustain (0..1) */
static float s_sustain_cur;     /* FX1_RAM+0x18: slewed Sustain (0..1) */
static float s_output_target;   /* FX1_RAM+0x1C: target Output (0..1) */
static float s_output_cur;      /* FX1_RAM+0x20: slewed Output (0..1) */

static float s_flt1_a[2];       /* FX1_RAM+0x24..0x28: Biquad 1 feedback coeffs (a1, a2) */
static float s_flt2_a[2];       /* FX1_RAM+0x2C..0x30: Biquad 2 feedback coeffs (a1, a2) */

static float s_flt1_b[3];       /* FX1_RAM+0x34..0x3C: Biquad 1 feedforward coeffs (b0..b2) */
static float s_flt1_x[3];       /* FX1_RAM+0x40..0x48: Biquad 1 input history */
static float s_flt1_y[3];       /* FX1_RAM+0x4C..0x54: Biquad 1 output history */

static float s_flt2_b[3];       /* FX1_RAM+0x58..0x60: Biquad 2 feedforward coeffs (b0..b2) */
static float s_flt2_x[3];       /* FX1_RAM+0x64..0x6C: Biquad 2 input history */
static float s_flt2_y[3];       /* FX1_RAM+0x70..0x78: Biquad 2 output history */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float comprosso_slew(float cur, float target, float step)
{
    if (cur == target) {
        return target;
    }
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
    return cur;
}

static float comprosso_biquad_df1(float x,
                                  const float b[3],
                                  const float a[2],
                                  float x_hist[3],
                                  float y_hist[3])
{
    x_hist[0] = x;
    float y = b[0] * x_hist[0]
            + b[1] * x_hist[1]
            + b[2] * x_hist[2]
            - a[0] * y_hist[1]
            - a[1] * y_hist[2];
    y_hist[0] = y;

    x_hist[2] = x_hist[1];
    x_hist[1] = x_hist[0];
    y_hist[2] = y_hist[1];
    y_hist[1] = y_hist[0];
    return y;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Comprosso_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_sustain_cur = kComprossoSustainTable[knob[0]];
    s_output_cur  = (float)knob[1] * kComprossoInv255;
    s_env_db      = 0.0f;

    s_flt1_x[0] = 0.0f; s_flt1_x[1] = 0.0f; s_flt1_x[2] = 0.0f;
    s_flt1_y[0] = 0.0f; s_flt1_y[1] = 0.0f; s_flt1_y[2] = 0.0f;
    s_flt2_x[0] = 0.0f; s_flt2_x[1] = 0.0f; s_flt2_x[2] = 0.0f;
    s_flt2_y[0] = 0.0f; s_flt2_y[1] = 0.0f; s_flt2_y[2] = 0.0f;

    /* Attack = 3 ms, Release = 240 ms (10%..90% time constant ln(9) ~= 2.1972) */
    s_attack_time   = 0.003f;
    s_release_time  = 0.24f;
    s_attack_coeff  = expf(-0.01660771f); /* -2.1972f / (0.003f * 44100.0f) */
    s_release_coeff = expf(-2.1972f / (s_release_time * FS));

    /* Post-compressor voicing filter 1 (subtle low-end roll-off) */
    s_flt1_b[0] =  0.6179965f;
    s_flt1_b[1] = -1.143829f;
    s_flt1_b[2] =  0.52585f;
    s_flt1_a[0] = -1.844324f;
    s_flt1_a[1] =  0.8446215f;

    /* Post-compressor voicing filter 2 (warm top-end roll-off) */
    s_flt2_b[0] =  1.143829f;
    s_flt2_b[1] =  0.3692979f;
    s_flt2_b[2] =  0.0087792f;
    s_flt2_a[0] =  0.0083182f;
    s_flt2_a[1] =  9.8e-06f;
}

void Comprosso_process(float *data,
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

    s_sustain_target = kComprossoSustainTable[knob[0]];
    s_output_target  = (float)knob[1] * kComprossoInv255;

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Parameter slewing runs regardless of bypass state */
        s_sustain_cur = comprosso_slew(s_sustain_cur, s_sustain_target, 0.0001f);
        s_output_cur  = comprosso_slew(s_output_cur,  s_output_target,  0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float in_l = data[i];

        /* Sidechain level detector with Sustain pre-gain (3.0 .. 100.0) */
        float sidechain_gain = 3.0f + s_sustain_cur * 97.0f;
        float level_db = 20.0f * log10f(fabsf(sidechain_gain * in_l));

        /* Hard-knee 100:1 limiter transfer curve at threshold = -10.0 dBFS */
        float out_db;
        if (level_db < -10.0f) {
            out_db = level_db;
        } else {
            out_db = -10.0f + (level_db - (-10.0f)) / 100.0f;
        }
        float gr_db = out_db - level_db; /* <= 0 dB */

        /* Attack / release 1-pole envelope smoother in dB domain.
         * Note: if in_l == 0, level_db is -inf and gr_db is NaN; neither branch
         * triggers and s_env_db retains its previous value (matches assembly). */
        float env_db = s_env_db;
        if (gr_db <= env_db) {
            env_db = s_attack_coeff * env_db + (1.0f - s_attack_coeff) * gr_db;
        } else if (gr_db > env_db) {
            env_db = s_release_coeff * env_db + (1.0f - s_release_coeff) * gr_db;
        }
        s_env_db = env_db;

        /* Apply gain reduction */
        float gain_lin = powf(10.0f, s_env_db / 20.0f);
        float y = in_l * gain_lin;

        /* Two cascaded fixed analog-voicing biquads */
        y = comprosso_biquad_df1(y, s_flt1_b, s_flt1_a, s_flt1_x, s_flt1_y);
        y = comprosso_biquad_df1(y, s_flt2_b, s_flt2_a, s_flt2_x, s_flt2_y);

        /* Output level and Sustain-coupled makeup gain, written dual-mono */
        float out = (1.0f + s_sustain_cur * 10.0f) * (y * 5.0f * s_output_cur);
        data[i]     = out;
        data[i + 1] = out;
    }
}
