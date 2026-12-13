/*
 * Decompiled Ampero Mini DSP Effect: Jazz Clean (internal: JazzClean)
 * Primary slot: AMP[4] (7496 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: unused
 * Entry points: Jazz_Clean_init @ 0x00030159, Jazz_Clean_process @ 0x00030251
 *
 * Architecture:
 *   Roland JC-120 Jazz Chorus clean preamp tone-stack model (mono input, dual-mono output):
 *     - Per-sample slewed (0.0001/sample) Volume (A25), Bass (A25), Middle (B25),
 *       and reversed Treble (B25[255 - knob[4]]) controls, plus Bright toggle
 *     - Double-precision (64-bit IEEE-754) 3rd-order IIR passive tone stack
 *       parameterized by Bass, Middle, Treble, and Bass*Middle / Bass*Treble cross terms
 *     - Switchable Bright network:
 *         - Bright OFF: linear Volume scaling (60.0 * s_vol_cur)
 *         - Bright ON: 9.6x pre-gain into a Volume-dependent 1st-order high-shelf
 *           bright filter followed by 10.0x output gain (96.0x flat at Volume = 1.0)
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 200 bytes)
 * ============================================================================ */

static float s_vol_target;       /* AMP_RAM+0x00: target Volume (A25[knob[0]]) */
static float s_vol_cur;          /* AMP_RAM+0x04: per-sample slewed Volume */
static float s_bright_target;    /* AMP_RAM+0x08: target Bright switch ((float)knob[1]) */
static float s_bright_cur;       /* AMP_RAM+0x0C: active Bright switch */
static float s_bass_target;      /* AMP_RAM+0x10: target Bass (A25[knob[2]]) */
static float s_bass_cur;         /* AMP_RAM+0x14: per-sample slewed Bass */
static float s_mid_target;       /* AMP_RAM+0x18: target Middle (B25[knob[3]]) */
static float s_mid_cur;          /* AMP_RAM+0x1C: per-sample slewed Middle */
static float s_treble_target;    /* AMP_RAM+0x20: target Treble (B25[255 - knob[4]]) */
static float s_treble_cur;       /* AMP_RAM+0x24: per-sample slewed Treble */

static float s_bright_b[2];      /* AMP_RAM+0x28..0x2C: Bright 1st-order IIR b0, b1 */
static float s_bright_a[2];      /* AMP_RAM+0x30..0x34: Bright 1st-order IIR a0, a1 */
static float s_bright_x[2];      /* AMP_RAM+0x38..0x3C: Bright 1st-order IIR x[0..1] */
static float s_bright_y[2];      /* AMP_RAM+0x40..0x44: Bright 1st-order IIR y[0..1] */

static double s_ts_b[4];         /* AMP_RAM+0x48..0x67: 3rd-order tone stack b0..b3 */
static double s_ts_a[4];         /* AMP_RAM+0x68..0x87: 3rd-order tone stack a0..a3 */
static double s_ts_x[4];         /* AMP_RAM+0x88..0xA7: 3rd-order tone stack x[0..3] */
static double s_ts_y[4];         /* AMP_RAM+0xA8..0xC7: 3rd-order tone stack y[0..3] */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float jazz_clean_slew(float cur, float target, float step)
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

static void jazz_clean_update_bright_coeffs(float v)
{
    float v2 = v * v;

    s_bright_b[0] = v2 - v * 1.051536f;
    s_bright_b[1] = v * 0.9484642f - v2;
    s_bright_a[0] = (v2 - v) - 0.05153577f;
    s_bright_a[1] = (v - v2) - 0.05153577f;
}

/* sub_00030698: Update double-precision 3rd-order tone stack coefficients */
static void jazz_clean_update_tonestack_coeffs(void)
{
    double b  = (double)s_bass_cur;
    double t  = (double)s_treble_cur;
    double m  = (double)s_mid_cur;
    double bm = b * m;
    double bt = b * t;

    double bt_0995 = bt * 0.9951800236;
    double bm_0176 = bm * 0.1769909775;
    double m_00009 = m  * 0.0009766043096;
    double t_6e22  = t  * 6.323562834e-22;
    double bt_2985 = bt * 2.985540071;
    double bm_0455 = bm * 0.4556413841;
    double m_00019 = m  * 0.00197691415;
    double bm_0380 = bm * 0.3803098358;
    double m_00012 = m  * 0.001252598943;
    double bm_0101 = bm * 0.1016594291;
    double m_00002 = m  * 0.0002522891028;

    s_ts_b[0] = ((m_00009 + b - t * 0.005492722882) + bm_0176) - bt_0995 + 0.005512002787;
    s_ts_b[1] = ((((t * 0.01345150759 - m_00019) - b * 2.988542815) - bm_0455) + bt_2985) - 0.01346351857;
    s_ts_b[2] = ((((b * 2.980720095 + m_00012) - t * 0.0104301575) + bm_0380) - bt_2985) + 0.01041087759;
    s_ts_b[3] = ((((t * 0.002471372786 - m_00002) - b * 0.9921772796) - bm_0101) + bt_0995) - 0.00245936181;

    s_ts_a[0] = ((b * 1.376107341 + m_00009) - t_6e22) + bm_0176 + 0.007587861775;
    s_ts_a[1] = (((t_6e22 - m_00019) - b * 3.364650156) - bm_0455) - 0.01439551472;
    s_ts_a[2] = (((b * 2.604612754 + m_00012) + t_6e22) + bm_0380) + 0.008337025768;
    s_ts_a[3] = (((b * (-0.6160699388) - m_00002) - t_6e22) - bm_0101) - 0.001525358489;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Jazz_Clean_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = A25[knob[0]];
    s_bright_cur = (float)knob[1];
    s_bass_cur   = A25[knob[2]];
    s_mid_cur    = B25[knob[3]];
    s_treble_cur = B25[255u - knob[4]];

    memset(s_ts_x, 0, sizeof(s_ts_x));
    memset(s_ts_y, 0, sizeof(s_ts_y));
    memset(s_bright_x, 0, sizeof(s_bright_x));
    memset(s_bright_y, 0, sizeof(s_bright_y));

    jazz_clean_update_tonestack_coeffs();
    jazz_clean_update_bright_coeffs(s_vol_cur);
}

void Jazz_Clean_process(float *data,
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

    s_vol_target    = A25[knob[0]];
    s_bright_target = (float)knob[1];
    s_bass_target   = A25[knob[2]];
    s_mid_target    = B25[knob[3]];
    s_treble_target = B25[255u - knob[4]];

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_vol_cur    = jazz_clean_slew(s_vol_cur, s_vol_target, 0.0001f);
        s_bright_cur = s_bright_target;
        s_bass_cur   = jazz_clean_slew(s_bass_cur, s_bass_target, 0.0001f);
        s_mid_cur    = jazz_clean_slew(s_mid_cur, s_mid_target, 0.0001f);
        s_treble_cur = jazz_clean_slew(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_vol_cur != s_vol_target) {
            jazz_clean_update_bright_coeffs(s_vol_cur);
        }

        if ((s_bass_cur != s_bass_target) ||
            (s_mid_cur != s_mid_target) ||
            (s_treble_cur != s_treble_target)) {
            jazz_clean_update_tonestack_coeffs();
        }

        /* 1. Double-precision 3rd-order passive tone stack */
        s_ts_x[0] = (double)data[i];

        double num = s_ts_b[0] * s_ts_x[0]
                   + s_ts_b[1] * s_ts_x[1]
                   + s_ts_b[2] * s_ts_x[2]
                   + s_ts_b[3] * s_ts_x[3];
        double den = s_ts_a[1] * s_ts_y[1]
                   + s_ts_a[2] * s_ts_y[2]
                   + s_ts_a[3] * s_ts_y[3];
        double y_ts = (num - den) / s_ts_a[0];

        s_ts_y[0] = y_ts;

        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = s_ts_x[0];
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y_ts;

        /* 2. Bright switch + output gain */
        float y_stage;
        if (s_bright_cur == 0.0f) {
            y_stage = (float)(y_ts * (double)s_vol_cur * 6.0);
        } else {
            float x_br = (float)(y_ts * 9.600000381);
            s_bright_x[0] = x_br;
            y_stage = (s_bright_b[0] * s_bright_x[0]
                     + s_bright_b[1] * s_bright_x[1]
                     - s_bright_a[1] * s_bright_y[1]) / s_bright_a[0];
            s_bright_y[0] = y_stage;
            s_bright_x[1] = s_bright_x[0];
            s_bright_y[1] = y_stage;
        }

        float out = y_stage * 10.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
