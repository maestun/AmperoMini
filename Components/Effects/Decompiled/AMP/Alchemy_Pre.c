/*
 * Decompiled Ampero Mini DSP Effect: Alchemy Pre (internal: AlchemyPre)
 * Primary slot: AMP[47] (4848 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: unused
 * Entry points: Alchemy_Pre_init @ 0x00030159, Alchemy_Pre_process @ 0x000303F9
 *
 * Architecture:
 *   Clean bass preamp model (Alembic F-2B style; mono input, dual-mono output):
 *     - Per-sample slewed (0.0001/sample) Volume (B25), Middle (B25), and Treble (B25),
 *       plus direct Bass (custom 256-entry taper LUT) and Bright toggle switch
 *     - Two fixed 2nd-order pre-voicing biquads (normalized a0 = 1)
 *     - 3rd-order passive tone stack (single-precision IIR) parameterized by Bass,
 *       Middle, Treble, and Bass*Middle / Bass*Treble interaction terms
 *     - Switchable dual-biquad Bright voicing network (separate 2-biquad cascades
 *       for Bright OFF vs. Bright ON)
 *     - Linear Volume output stage: y * s_vol_cur * 0.025f
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Plugin-Embedded Lookup Table (PLUGIN+0x0E78 = 0x00030E78, 256 floats)
 * Custom Bass taper curve: 0.00996f (indices 0..7) -> 1.0f (indices 253..255)
 * ============================================================================ */

static const float kAlchemyBassTable[256] = {
    0.0099600004f, 0.0099600004f, 0.0099600004f, 0.0099600004f, 0.0099600004f, 0.0099600004f, 0.0099600004f, 0.0099600004f,
    0.011952f, 0.013944f, 0.015936f, 0.017928001f, 0.019920001f, 0.021911999f, 0.023903999f, 0.025896f,
    0.027888f, 0.02988f, 0.031872999f, 0.033865001f, 0.035856999f, 0.037849002f, 0.039841f, 0.041832998f,
    0.043825001f, 0.045816999f, 0.047809001f, 0.049800999f, 0.051793002f, 0.053785f, 0.055776998f, 0.057769001f,
    0.059760999f, 0.061753001f, 0.063744999f, 0.065737002f, 0.067730002f, 0.069721997f, 0.071713999f, 0.073706001f,
    0.075698003f, 0.077689998f, 0.079682998f, 0.081675f, 0.083667003f, 0.085660003f, 0.087651998f, 0.089644f,
    0.091637f, 0.093630001f, 0.095622003f, 0.097615004f, 0.099607997f, 0.101601f, 0.103594f, 0.105587f,
    0.10758f, 0.109574f, 0.111568f, 0.113561f, 0.115555f, 0.11755f, 0.119544f, 0.121539f,
    0.123534f, 0.12552901f, 0.127525f, 0.129521f, 0.13151801f, 0.133514f, 0.13551199f, 0.13751f,
    0.13950799f, 0.141507f, 0.14350601f, 0.14550599f, 0.147507f, 0.149509f, 0.151511f, 0.153514f,
    0.155518f, 0.157524f, 0.15953f, 0.16153701f, 0.163545f, 0.165555f, 0.167566f, 0.169578f,
    0.171592f, 0.17360701f, 0.175624f, 0.177643f, 0.179664f, 0.181687f, 0.18371101f, 0.185738f,
    0.187768f, 0.189799f, 0.191834f, 0.19387101f, 0.19591101f, 0.197954f, 0.2f, 0.202049f,
    0.20410199f, 0.206159f, 0.20822001f, 0.21028399f, 0.21235301f, 0.21442699f, 0.21650501f, 0.21858799f,
    0.220676f, 0.22276901f, 0.224869f, 0.226974f, 0.229085f, 0.231203f, 0.233327f, 0.235459f,
    0.237597f, 0.23974399f, 0.241898f, 0.24406099f, 0.246232f, 0.248413f, 0.25060299f, 0.252803f,
    0.25501299f, 0.25723299f, 0.25946501f, 0.26170799f, 0.26396301f, 0.26622999f, 0.268511f, 0.270805f,
    0.273112f, 0.27543399f, 0.27777201f, 0.28012401f, 0.282493f, 0.284879f, 0.28728199f, 0.28970301f,
    0.29214299f, 0.29460201f, 0.29708099f, 0.29958001f, 0.30210099f, 0.304645f, 0.30721101f, 0.30980101f,
    0.31241599f, 0.315056f, 0.31772199f, 0.320416f, 0.32313699f, 0.32588801f, 0.328668f, 0.33148f,
    0.33432299f, 0.337199f, 0.34010899f, 0.34305501f, 0.34603599f, 0.34905499f, 0.352112f, 0.35520899f,
    0.358347f, 0.36152801f, 0.36475101f, 0.36802f, 0.37133399f, 0.37469599f, 0.37810701f, 0.38156801f,
    0.38508099f, 0.388648f, 0.39226899f, 0.39594701f, 0.399683f, 0.40347901f, 0.40733701f, 0.411257f,
    0.415243f, 0.41929501f, 0.42341599f, 0.42760801f, 0.43187201f, 0.43621099f, 0.440626f, 0.44512001f,
    0.44969401f, 0.45435101f, 0.45909399f, 0.46392301f, 0.46884301f, 0.47385401f, 0.47895899f, 0.484162f,
    0.489463f, 0.494867f, 0.50037402f, 0.50598902f, 0.51171398f, 0.517551f, 0.52350402f, 0.52957398f,
    0.53576601f, 0.54208201f, 0.54852599f, 0.55509901f, 0.56180602f, 0.56864899f, 0.57563299f, 0.58275998f,
    0.59003299f, 0.59745699f, 0.60503399f, 0.61276901f, 0.620664f, 0.62872499f, 0.63695401f, 0.64535499f,
    0.65393299f, 0.662691f, 0.67163402f, 0.68076497f, 0.69009f, 0.69961101f, 0.70933503f, 0.71926397f,
    0.72940397f, 0.73975998f, 0.75033498f, 0.761136f, 0.77216601f, 0.78343099f, 0.794936f, 0.80668598f,
    0.81868601f, 0.83094102f, 0.84345698f, 0.85623997f, 0.869295f, 0.88262802f, 0.89624399f, 0.91014898f,
    0.92435002f, 0.93885201f, 0.95366198f, 0.96878499f, 0.98422903f, 1.0f, 1.0f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 368 bytes)
 * ============================================================================ */

static float s_vol_target;       /* AMP_RAM+0x00: target Volume (B25[knob[0]]) */
static float s_vol_cur;          /* AMP_RAM+0x04: per-sample slewed Volume */
static float s_bright_target;    /* AMP_RAM+0x08: Bright switch ((float)knob[1]) */
static float s_bright_cur;       /* AMP_RAM+0x0C: Bright switch initialized in init */
static float s_bass_target;      /* AMP_RAM+0x10: target Bass (kAlchemyBassTable[knob[2]]) */
static float s_bass_cur;         /* AMP_RAM+0x14: active Bass (updated directly on change) */
static float s_mid_target;       /* AMP_RAM+0x18: target Middle (B25[knob[3]]) */
static float s_mid_cur;          /* AMP_RAM+0x1C: per-sample slewed Middle */
static float s_treble_target;    /* AMP_RAM+0x20: target Treble (B25[knob[4]]) */
static float s_treble_cur;       /* AMP_RAM+0x24: per-sample slewed Treble */

/* Normalized biquad denominator coefficients (a1, a2; implicit a0 = 1.0f) */
static float s_pre1_a[2];        /* AMP_RAM+0x28..0x2C */
static float s_pre2_a[2];        /* AMP_RAM+0x30..0x34 */
static float s_off1_a[2];        /* AMP_RAM+0x38..0x3C */
static float s_off2_a[2];        /* AMP_RAM+0x40..0x44 */
static float s_on1_a[2];         /* AMP_RAM+0x48..0x4C */
static float s_on2_a[2];         /* AMP_RAM+0x50..0x54 */

/* Pre-filter biquad 1 */
static float s_pre1_b[3];        /* AMP_RAM+0x58..0x60 */
static float s_pre1_x[3];        /* AMP_RAM+0x64..0x6C */
static float s_pre1_y[3];        /* AMP_RAM+0x70..0x78 */

/* Pre-filter biquad 2 */
static float s_pre2_b[3];        /* AMP_RAM+0x7C..0x84 */
static float s_pre2_x[3];        /* AMP_RAM+0x88..0x90 */
static float s_pre2_y[3];        /* AMP_RAM+0x94..0x9C */

/* 3rd-order passive tone stack */
static float s_ts_b[4];          /* AMP_RAM+0xA0..0xAC */
static float s_ts_a[4];          /* AMP_RAM+0xB0..0xBC */
static float s_ts_x[4];          /* AMP_RAM+0xC0..0xCC */
static float s_ts_y[4];          /* AMP_RAM+0xD0..0xDC */

/* Bright OFF voicing biquads 1 & 2 */
static float s_off1_b[3];        /* AMP_RAM+0xE0..0xE8 */
static float s_off1_x[3];        /* AMP_RAM+0xEC..0xF4 */
static float s_off1_y[3];        /* AMP_RAM+0xF8..0x100 */

static float s_off2_b[3];        /* AMP_RAM+0x104..0x10C */
static float s_off2_x[3];        /* AMP_RAM+0x110..0x118 */
static float s_off2_y[3];        /* AMP_RAM+0x11C..0x124 */

/* Bright ON voicing biquads 1 & 2 */
static float s_on1_b[3];         /* AMP_RAM+0x128..0x130 */
static float s_on1_x[3];         /* AMP_RAM+0x134..0x13C */
static float s_on1_y[3];         /* AMP_RAM+0x140..0x148 */

static float s_on2_b[3];         /* AMP_RAM+0x14C..0x154 */
static float s_on2_x[3];         /* AMP_RAM+0x158..0x160 */
static float s_on2_y[3];         /* AMP_RAM+0x164..0x16C */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float alchemy_slew(float cur, float target, float step)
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

static float alchemy_biquad_step(float in,
                                 const float b[3],
                                 const float a[2],
                                 float x[3],
                                 float y[3])
{
    x[0] = in;
    float out = b[0] * x[0]
              + b[1] * x[1]
              + b[2] * x[2]
              - a[0] * y[1]
              - a[1] * y[2];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

/* sub_000308A0: Recompute 3rd-order passive tone stack coefficients */
static void alchemy_update_tonestack_coeffs(void)
{
    float b = s_bass_cur;
    float m = s_mid_cur;
    float t = s_treble_cur;

    float b_3 = b * 3.0f;

    s_ts_b[0] = ((((b * 0.004269454f) + (m * 0.0002243567f))
                 + (t * 0.001419534f))
                 + (b * 0.1581859f) * m)
                 + b * t;

    s_ts_b[1] = ((((b * (-0.00339205f)) - (m * 0.0001728065f))
                 - (t * 0.001417346f))
                 - (b * 0.4381859f) * m)
                 - b_3 * t;

    s_ts_b[2] = (((((b * 0.4018141f) * m) - (m * 0.0002243567f))
                 - (t * 0.001419534f))
                 - (b * 0.004269454f))
                 + b_3 * t;

    s_ts_b[3] = ((((b * 0.00339205f) + (m * 0.0001728065f))
                 + (t * 0.001417346f))
                 - (b * 0.1218141f) * m)
                 - b * t;

    s_ts_a[0] = (((b * 1.185675f) + (m * 0.0002243567f))
                 + (b * 0.1581859f) * m)
                 + 0.001677046f;

    s_ts_a[1] = (((b * (-3.184798f)) - (m * 0.0001728065f))
                 - (b * 0.4381859f) * m)
                 - 0.001159437f;

    s_ts_a[2] = (((b * 2.814325f) - (m * 0.0002243567f))
                 + (b * 0.4018141f) * m)
                 - 0.001676252f;

    s_ts_a[3] = (((m * 0.0001728065f) - (b * 0.8152021f))
                 - (b * 0.1218141f) * m)
                 + 0.001160231f;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Alchemy_Pre_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = B25[knob[0]];
    s_bright_cur = (float)knob[1];
    s_bass_cur   = kAlchemyBassTable[knob[2]];
    s_mid_cur    = B25[knob[3]];
    s_treble_cur = B25[knob[4]];

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_ts_x, 0, sizeof(s_ts_x));
    memset(s_ts_y, 0, sizeof(s_ts_y));
    memset(s_off1_x, 0, sizeof(s_off1_x));
    memset(s_off1_y, 0, sizeof(s_off1_y));
    memset(s_off2_x, 0, sizeof(s_off2_x));
    memset(s_off2_y, 0, sizeof(s_off2_y));
    memset(s_on1_x, 0, sizeof(s_on1_x));
    memset(s_on1_y, 0, sizeof(s_on1_y));
    memset(s_on2_x, 0, sizeof(s_on2_x));
    memset(s_on2_y, 0, sizeof(s_on2_y));

    /* Pre-filter biquad 1 */
    s_pre1_b[0] = 5.588956f;
    s_pre1_b[1] = -9.256f;
    s_pre1_b[2] = 3.667084f;
    s_pre1_a[0] = -1.656742f;
    s_pre1_a[1] = 0.6567492f;

    /* Pre-filter biquad 2 */
    s_pre2_b[0] = 9.256f;
    s_pre2_b[1] = 2.803437f;
    s_pre2_b[2] = 0.0850923f;
    s_pre2_a[0] = 0.163252f;
    s_pre2_a[1] = 0.000938f;

    /* 3rd-order tone stack */
    alchemy_update_tonestack_coeffs();

    /* Bright OFF biquad 1 */
    s_off1_b[0] = 3.022165f;
    s_off1_b[1] = -0.0148473f;
    s_off1_b[2] = 2.7e-06f;
    s_off1_a[0] = -0.4131615f;
    s_off1_a[1] = 1.1e-06f;

    /* Bright OFF biquad 2 */
    s_off2_b[0] = 5.0386f;
    s_off2_b[1] = 1.947125f;
    s_off2_b[2] = 0.050814f;
    s_off2_a[0] = 0.193712f;
    s_off2_a[1] = 5.0e-07f;

    /* Bright ON biquad 1 */
    s_on1_b[0] = 4.36549f;
    s_on1_b[1] = -7.312f;
    s_on1_b[2] = 2.951438f;
    s_on1_a[0] = -1.660223f;
    s_on1_a[1] = 0.6614283f;

    /* Bright ON biquad 2 */
    s_on2_b[0] = 7.312f;
    s_on2_b[1] = 0.0004087f;
    s_on2_b[2] = 0.0069188f;
    s_on2_a[0] = -5.73e-05f;
    s_on2_a[1] = 0.0010827f;
}

void Alchemy_Pre_process(float *data,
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

    s_vol_target    = B25[knob[0]];
    s_bright_target = (float)knob[1];
    s_bass_target   = kAlchemyBassTable[knob[2]];
    s_mid_target    = B25[knob[3]];
    s_treble_target = B25[knob[4]];

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_vol_cur    = alchemy_slew(s_vol_cur, s_vol_target, 0.0001f);
        s_mid_cur    = alchemy_slew(s_mid_cur, s_mid_target, 0.0001f);
        s_treble_cur = alchemy_slew(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if ((s_treble_cur != s_treble_target) ||
            (s_mid_cur != s_mid_target) ||
            (s_bass_cur != s_bass_target)) {
            s_bass_cur = s_bass_target;
            alchemy_update_tonestack_coeffs();
        }

        /* 1. Pre-filter cascade (2 fixed biquads) */
        float y = alchemy_biquad_step(data[i], s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        y = alchemy_biquad_step(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);

        /* 2. 3rd-order passive tone stack */
        s_ts_x[0] = y;
        float num = s_ts_b[0] * s_ts_x[0]
                  + s_ts_b[1] * s_ts_x[1]
                  + s_ts_b[2] * s_ts_x[2]
                  + s_ts_b[3] * s_ts_x[3]
                  - s_ts_a[1] * s_ts_y[1]
                  - s_ts_a[2] * s_ts_y[2]
                  - s_ts_a[3] * s_ts_y[3];
        float y_ts = num / s_ts_a[0];
        s_ts_y[0] = y_ts;

        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = s_ts_x[0];
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y_ts;

        /* 3. Switchable Bright dual-biquad voicing stage */
        if (s_bright_target == 0.0f) {
            y = alchemy_biquad_step(y_ts, s_off1_b, s_off1_a, s_off1_x, s_off1_y);
            y = alchemy_biquad_step(y, s_off2_b, s_off2_a, s_off2_x, s_off2_y);
        } else {
            y = alchemy_biquad_step(y_ts, s_on1_b, s_on1_a, s_on1_x, s_on1_y);
            y = alchemy_biquad_step(y, s_on2_b, s_on2_a, s_on2_x, s_on2_y);
        }

        /* 4. Output volume scaling (dual-mono) */
        float out = y * s_vol_cur * 0.025f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
