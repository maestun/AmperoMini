/*
 * Decompiled Ampero Mini DSP Effect: Ampage Classic (internal: AmpageClassic)
 * Primary slot: AMP[48] (14084 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: unused
 * Entry points: Ampage_Classic_init @ 0x00030159, Ampage_Classic_process @ 0x000302E9
 *
 * Architecture:
 *   Ampeg SVT Classic bass amplifier preamp/tone-stack model (mono input, dual-mono output):
 *     - Input gain stage: 70.0f * s_gain_cur (Gain via B25, slewed ±0.0001/sample)
 *     - Two fixed 2nd-order pre-voicing biquads (normalized a0 = 1)
 *     - 4th-order Baxandall-style Bass/Treble tone stack (coefficients computed in
 *       double precision from Bass (B25) and Treble (B25), executed in float32)
 *     - 3rd-order Treble voicing filter (coefficients computed in double precision
 *       from Treble mapped linearly to 0.6..1.0)
 *     - 3rd-order 5-position Ultra-Midrange filter (coefficients computed in double
 *       precision from Middle mapped linearly to 0.2..0.9 and Midrange selector 0..4:
 *       ~220 Hz / ~450 Hz / ~800 Hz / ~1.6 kHz / ~3.0 kHz)
 *     - Output master volume stage: 2.0f * s_master_cur (Master via B25, slewed ±0.0001/sample)
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Plugin-Embedded Lookup Tables
 * ============================================================================ */

/* PLUGIN+0x2E9C = 0x00032E9C: Linear Treble voicing taper (0.6f .. 1.0f, 256 entries) */
static const float kAmpageTrebleTable[256] = {
    0.60000002f, 0.601569f, 0.60313702f, 0.60470599f, 0.60627502f, 0.60784298f, 0.60941201f, 0.61097997f,
    0.61254901f, 0.61411798f, 0.615686f, 0.61725497f, 0.61882401f, 0.62039202f, 0.621961f, 0.62352902f,
    0.62509799f, 0.62666702f, 0.62823498f, 0.62980402f, 0.63137299f, 0.63294101f, 0.63450998f, 0.636078f,
    0.63764697f, 0.63921601f, 0.64078403f, 0.642353f, 0.64392197f, 0.64548999f, 0.64705902f, 0.64862698f,
    0.65019602f, 0.65176499f, 0.65333301f, 0.65490198f, 0.65647101f, 0.65803897f, 0.65960801f, 0.66117603f,
    0.662745f, 0.66431397f, 0.66588199f, 0.66745102f, 0.66902f, 0.67058802f, 0.67215699f, 0.67372501f,
    0.67529398f, 0.67686301f, 0.67843097f, 0.68000001f, 0.68156898f, 0.683137f, 0.68470597f, 0.68627501f,
    0.68784302f, 0.689412f, 0.69098002f, 0.69254899f, 0.69411802f, 0.69568598f, 0.69725502f, 0.69882399f,
    0.70039201f, 0.70196098f, 0.703529f, 0.70509797f, 0.70666701f, 0.70823503f, 0.709804f, 0.71137297f,
    0.71294099f, 0.71451002f, 0.71607798f, 0.71764702f, 0.71921599f, 0.72078401f, 0.72235298f, 0.72392201f,
    0.72548997f, 0.72705901f, 0.72862703f, 0.730196f, 0.73176497f, 0.73333299f, 0.73490202f, 0.736471f,
    0.73803902f, 0.73960799f, 0.74117601f, 0.74274498f, 0.74431401f, 0.74588197f, 0.74745101f, 0.74901998f,
    0.750588f, 0.75215697f, 0.75372499f, 0.75529402f, 0.756863f, 0.75843102f, 0.75999999f, 0.76156902f,
    0.76313698f, 0.76470602f, 0.76627499f, 0.76784301f, 0.76941198f, 0.77098f, 0.77254897f, 0.77411801f,
    0.77568603f, 0.777255f, 0.77882397f, 0.78039199f, 0.78196102f, 0.78352898f, 0.78509802f, 0.78666699f,
    0.78823501f, 0.78980398f, 0.79137301f, 0.79294097f, 0.79451001f, 0.79607803f, 0.797647f, 0.79921597f,
    0.80078399f, 0.80235302f, 0.803922f, 0.80549002f, 0.80705899f, 0.80862701f, 0.81019598f, 0.81176502f,
    0.81333297f, 0.81490201f, 0.81647098f, 0.818039f, 0.81960797f, 0.82117599f, 0.82274503f, 0.824314f,
    0.82588202f, 0.82745099f, 0.82902002f, 0.83058798f, 0.83215702f, 0.83372498f, 0.83529401f, 0.83686298f,
    0.838431f, 0.83999997f, 0.84156901f, 0.84313703f, 0.844706f, 0.84627497f, 0.84784299f, 0.84941202f,
    0.85097998f, 0.85254902f, 0.85411799f, 0.85568601f, 0.85725498f, 0.85882401f, 0.86039197f, 0.86196101f,
    0.86352903f, 0.865098f, 0.86666697f, 0.86823499f, 0.86980402f, 0.871373f, 0.87294102f, 0.87450999f,
    0.87607801f, 0.87764698f, 0.87921602f, 0.88078398f, 0.88235301f, 0.88392198f, 0.88549f, 0.88705897f,
    0.88862699f, 0.89019603f, 0.891765f, 0.89333302f, 0.89490199f, 0.89647102f, 0.89803898f, 0.89960802f,
    0.90117598f, 0.90274501f, 0.90431398f, 0.905882f, 0.90745097f, 0.90902001f, 0.91058803f, 0.912157f,
    0.91372502f, 0.91529399f, 0.91686302f, 0.91843098f, 0.92000002f, 0.92156899f, 0.92313701f, 0.92470598f,
    0.92627501f, 0.92784297f, 0.92941201f, 0.93098003f, 0.932549f, 0.93411797f, 0.93568599f, 0.93725502f,
    0.938824f, 0.94039202f, 0.94196099f, 0.94352901f, 0.94509798f, 0.94666702f, 0.94823498f, 0.94980401f,
    0.95137298f, 0.952941f, 0.95450997f, 0.95607799f, 0.95764703f, 0.959216f, 0.96078402f, 0.96235299f,
    0.96392202f, 0.96548998f, 0.96705902f, 0.96862698f, 0.97019601f, 0.97176498f, 0.973333f, 0.97490197f,
    0.97647101f, 0.97803903f, 0.979608f, 0.98117602f, 0.98274499f, 0.98431402f, 0.98588198f, 0.98745102f,
    0.98901999f, 0.99058801f, 0.99215698f, 0.993725f, 0.99529397f, 0.99686301f, 0.99843103f, 1.0f
};

/* PLUGIN+0x329C = 0x0003329C: Linear Middle taper (0.2f .. 0.9f, 256 entries) */
static const float kAmpageMidTable[256] = {
    0.2f, 0.20274501f, 0.20548999f, 0.208235f, 0.21098f, 0.213725f, 0.216471f, 0.219216f,
    0.22196101f, 0.22470599f, 0.227451f, 0.230196f, 0.232941f, 0.235686f, 0.23843101f, 0.24117599f,
    0.243922f, 0.246667f, 0.249412f, 0.252157f, 0.25490201f, 0.25764701f, 0.26039201f, 0.26313701f,
    0.26588199f, 0.26862699f, 0.271373f, 0.27411801f, 0.27686301f, 0.27960801f, 0.28235301f, 0.28509799f,
    0.28784299f, 0.29058799f, 0.29333299f, 0.296078f, 0.29882401f, 0.30156901f, 0.30431399f, 0.30705899f,
    0.30980399f, 0.312549f, 0.315294f, 0.318039f, 0.320784f, 0.32352901f, 0.32627499f, 0.32901999f,
    0.331765f, 0.33451f, 0.337255f, 0.34f, 0.34274501f, 0.34549001f, 0.34823501f, 0.35098001f,
    0.35372499f, 0.356471f, 0.359216f, 0.36196101f, 0.36470601f, 0.36745101f, 0.37019601f, 0.37294099f,
    0.37568599f, 0.37843099f, 0.38117599f, 0.38392201f, 0.38666701f, 0.38941199f, 0.39215699f, 0.39490199f,
    0.39764699f, 0.400392f, 0.403137f, 0.405882f, 0.408627f, 0.41137299f, 0.41411799f, 0.41686299f,
    0.419608f, 0.422353f, 0.425098f, 0.427843f, 0.43058801f, 0.43333301f, 0.43607801f, 0.438824f,
    0.441569f, 0.444314f, 0.44705901f, 0.44980401f, 0.45254901f, 0.45529401f, 0.45803899f, 0.46078399f,
    0.46352899f, 0.46627501f, 0.46902001f, 0.47176501f, 0.47451001f, 0.47725499f, 0.47999999f, 0.48274499f,
    0.48548999f, 0.488235f, 0.49098f, 0.493725f, 0.49647099f, 0.49921599f, 0.50196099f, 0.50470603f,
    0.507451f, 0.51019597f, 0.512941f, 0.51568598f, 0.51843101f, 0.52117598f, 0.52392203f, 0.526667f,
    0.52941197f, 0.532157f, 0.53490198f, 0.53764701f, 0.54039198f, 0.54313701f, 0.54588199f, 0.54862702f,
    0.551373f, 0.55411798f, 0.55686301f, 0.55960798f, 0.56235301f, 0.56509799f, 0.56784302f, 0.57058799f,
    0.57333302f, 0.576078f, 0.57882398f, 0.58156902f, 0.58431399f, 0.58705902f, 0.58980399f, 0.59254903f,
    0.595294f, 0.59803897f, 0.600784f, 0.60352898f, 0.60627502f, 0.60901999f, 0.61176503f, 0.61451f,
    0.61725497f, 0.62f, 0.62274498f, 0.62549001f, 0.62823498f, 0.63098001f, 0.63372499f, 0.63647097f,
    0.63921601f, 0.64196098f, 0.64470601f, 0.64745098f, 0.65019602f, 0.65294099f, 0.65568602f, 0.65843099f,
    0.66117603f, 0.66392201f, 0.66666698f, 0.66941202f, 0.67215699f, 0.67490202f, 0.67764699f, 0.68039203f,
    0.683137f, 0.68588197f, 0.688627f, 0.69137299f, 0.69411802f, 0.696863f, 0.69960803f, 0.702353f,
    0.70509797f, 0.70784301f, 0.71058798f, 0.71333301f, 0.71607798f, 0.71882403f, 0.721569f, 0.72431397f,
    0.72705901f, 0.72980398f, 0.73254901f, 0.73529398f, 0.73803902f, 0.74078399f, 0.74352902f, 0.74627501f,
    0.74901998f, 0.75176501f, 0.75450999f, 0.75725502f, 0.75999999f, 0.76274502f, 0.76549f, 0.76823503f,
    0.77098f, 0.77372497f, 0.77647102f, 0.77921599f, 0.78196102f, 0.784706f, 0.78745103f, 0.790196f,
    0.79294097f, 0.79568601f, 0.79843098f, 0.80117601f, 0.803922f, 0.80666697f, 0.809412f, 0.81215698f,
    0.81490201f, 0.81764698f, 0.82039201f, 0.82313699f, 0.82588202f, 0.82862699f, 0.83137298f, 0.83411801f,
    0.83686298f, 0.83960801f, 0.84235299f, 0.84509802f, 0.84784299f, 0.85058802f, 0.853333f, 0.85607803f,
    0.85882401f, 0.86156899f, 0.86431402f, 0.86705899f, 0.86980402f, 0.872549f, 0.87529403f, 0.878039f,
    0.88078398f, 0.88352901f, 0.88627499f, 0.88902003f, 0.891765f, 0.89450997f, 0.897255f, 0.89999998f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 352 bytes)
 * ============================================================================ */

static float s_gain_target;          /* AMP_RAM+0x00: B25[knob[0]] */
static float s_gain_cur;             /* AMP_RAM+0x04: per-sample slewed Gain */
static float s_bass_target;          /* AMP_RAM+0x08: B25[knob[1]] */
static float s_bass_cur;             /* AMP_RAM+0x0C: active Bass */
static float s_mid_target;           /* AMP_RAM+0x10: kAmpageMidTable[knob[2]] */
static float s_mid_cur;              /* AMP_RAM+0x14: active Middle */
static float s_midrange_target;      /* AMP_RAM+0x18: (float)knob[3] (0..4) */
static float s_midrange_cur;         /* AMP_RAM+0x1C: active Midrange selector */
static float s_treble_b25_target;    /* AMP_RAM+0x20: B25[knob[4]] */
static float s_treble_b25_cur;       /* AMP_RAM+0x24: active Treble (B25) for Bass/Treble stage */
static float s_treble_lin_target;    /* AMP_RAM+0x28: kAmpageTrebleTable[knob[4]] */
static float s_treble_lin_cur;       /* AMP_RAM+0x2C: active Treble (0.6..1.0) for Treble voicing */
static float s_master_target;        /* AMP_RAM+0x30: B25[knob[5]] */
static float s_master_cur;           /* AMP_RAM+0x34: per-sample slewed Master */

/* Fixed pre-voicing biquad denominators (a1, a2; implicit a0 = 1.0f) */
static float s_pre1_a[2];            /* AMP_RAM+0x38..0x3C */
static float s_pre2_a[2];            /* AMP_RAM+0x40..0x44 */

/* Fixed pre-voicing biquad 1 */
static float s_pre1_b[3];            /* AMP_RAM+0x48..0x50 */
static float s_pre1_x[3];            /* AMP_RAM+0x54..0x5C */
static float s_pre1_y[3];            /* AMP_RAM+0x60..0x68 */

/* Fixed pre-voicing biquad 2 */
static float s_pre2_b[3];            /* AMP_RAM+0x6C..0x74 */
static float s_pre2_x[3];            /* AMP_RAM+0x78..0x80 */
static float s_pre2_y[3];            /* AMP_RAM+0x84..0x8C */

/* 4th-order Bass/Treble tone stack */
static float s_bt_b[5];              /* AMP_RAM+0x90..0xA0 */
static float s_bt_a[5];              /* AMP_RAM+0xA4..0xB4 */
static float s_bt_x[5];              /* AMP_RAM+0xB8..0xC8 */
static float s_bt_y[5];              /* AMP_RAM+0xCC..0xDC */

/* 3rd-order Treble voicing filter */
static float s_treb_b[4];            /* AMP_RAM+0xE0..0xEC */
static float s_treb_a[4];            /* AMP_RAM+0xF0..0xFC */
static float s_treb_x[4];            /* AMP_RAM+0x100..0x10C */
static float s_treb_y[4];            /* AMP_RAM+0x110..0x11C */

/* 3rd-order 5-position Midrange filter */
static float s_mid_b[4];             /* AMP_RAM+0x120..0x12C */
static float s_mid_a[4];             /* AMP_RAM+0x130..0x13C */
static float s_mid_x[4];             /* AMP_RAM+0x140..0x14C */
static float s_mid_y[4];             /* AMP_RAM+0x150..0x15C */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float ampage_classic_slew(float cur, float target, float step)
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

static float ampage_classic_biquad(float in,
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

static float ampage_classic_iir3(float in,
                                 const float b[4],
                                 const float a[4],
                                 float x[4],
                                 float y[4])
{
    x[0] = in;
    float num = b[0] * x[0]
              + b[1] * x[1]
              + b[2] * x[2]
              + b[3] * x[3]
              - a[1] * y[1]
              - a[2] * y[2]
              - a[3] * y[3];
    float out = num / a[0];
    y[0] = out;

    x[3] = x[2];
    x[2] = x[1];
    x[1] = x[0];
    y[3] = y[2];
    y[2] = y[1];
    y[1] = out;
    return out;
}

/* sub_000307E8: Update 4th-order Bass/Treble tone stack (double-precision polynomial) */
static void ampage_classic_update_bt_coeffs(void)
{
    float bf    = s_bass_cur;
    float tf    = s_treble_b25_cur;
    float b2f   = bf * bf;
    float t2f   = tf * tf;
    float btf   = bf * tf;
    float b2tf  = b2f * tf;
    float b2t2f = b2f * t2f;
    float bt2f  = bf * t2f;

    double b    = (double)bf;
    double t    = (double)tf;
    double b2   = (double)b2f;
    double t2   = (double)t2f;
    double bt   = (double)btf;
    double b2t  = (double)b2tf;
    double b2t2 = (double)b2t2f;
    double bt2  = (double)bt2f;

    s_bt_b[0] = (float)(b2t2 * 0.35765540000000001
                      - b2t  * 0.99014970000000002
                      - b2   * 0.024093630000000001
                      - bt2  * 0.3613248
                      + bt
                      + b    * 0.02433339
                      - t2   * 0.00039000349999999999
                      + t    * 0.0011035019999999999
                      + 2.6846880000000001e-05);

    s_bt_b[1] = (float)(b2t2 * -1.395564
                      + b2t  * 3.700135
                      + b2   * 0.04146739
                      + bt2  * 1.402506
                      - bt   * 3.717679
                      - b    * 0.041410889999999999
                      + t2   * 0.00077126240000000002
                      - t    * 0.0019571079999999999
                      + 6.4872880000000002e-06);

    s_bt_b[2] = (float)(b2t2 * 2.0407600000000001
                      - b2t  * 5.1755230000000001
                      + b2   * 0.0062926800000000001
                      - bt2  * 2.0403630000000001
                      + bt   * 5.1735389999999999
                      - b    * 0.0067110570000000003
                      + t2   * 8.7444720000000008e-06
                      - t    * 0.00024609989999999998
                      - 4.7104700000000003e-05);

    s_bt_b[3] = (float)(b2t2 * -1.32545
                      + b2t  * 3.2112409999999998
                      - b2   * 0.04146739
                      + bt2  * 1.318508
                      - bt   * 3.1936960000000001
                      + b    * 0.041420140000000001
                      - t2   * 0.00077126240000000002
                      + t    * 0.0019571079999999999
                      - 6.2837429999999998e-06);

    s_bt_b[4] = (float)(b2t2 * 0.322598
                      - b2t  * 0.7457028
                      + b2   * 0.017800949999999999
                      - bt2  * 0.3193261
                      + bt   * 0.73783569999999998
                      - b    * 0.01761308
                      + t2   * 0.000381259
                      - t    * 0.00085740260000000004
                      + 2.0461370000000002e-05);

    s_bt_a[0] = (float)(b2t2 * 3.9342100000000002
                      - b2t  * 4.7883589999999998
                      - b2   * 0.8198744
                      - bt2  * 3.9723869999999999
                      + bt   * 4.8348250000000004
                      + b    * 0.82783039999999997
                      - t2   * 0.0044887759999999999
                      + t    * 0.0054633260000000001
                      + 0.00093009250000000005);

    s_bt_a[1] = (float)(b2t2 * -15.35121
                      + b2t  * 16.97578
                      + b2   * 2.6130230000000001
                      + bt2  * 15.42756
                      - bt   * 17.052140000000001
                      - b    * 2.6232470000000001
                      + t2   * 0.0084838870000000007
                      - t    * 0.0083767080000000001
                      - 0.00110217);

    s_bt_a[2] = (float)(b2t2 * 22.448360000000001
                      - b2t  * 22.364640000000001
                      - b2   * 3.0731540000000002
                      - bt2  * 22.448360000000001
                      + bt   * 22.34806
                      + b    * 3.068397
                      + t2   * 0.00049366519999999997
                      - t    * 0.0023355860000000002
                      - 0.00058112069999999999);

    s_bt_a[3] = (float)(b2t2 * -14.579940000000001
                      + b2t  * 12.95537
                      + b2   * 1.5773379999999999
                      + bt2  * 14.503590000000001
                      - bt   * 12.879020000000001
                      - b    * 1.5671139999999999
                      - t2   * 0.0084838870000000007
                      + t    * 0.0083767080000000001
                      + 0.0011136609999999999);

    s_bt_a[4] = (float)(b2t2 * 3.548578
                      - b2t  * 2.7781530000000001
                      - b2   * 0.29733290000000001
                      - bt2  * 3.5104009999999999
                      + bt   * 2.7482639999999998
                      + b    * 0.29413410000000001
                      + t2   * 0.003995111
                      - t    * 0.0031277399999999999
                      - 0.0003374807);
}

/* sub_00032128: Update 3rd-order Treble voicing filter (double-precision polynomial) */
static void ampage_classic_update_treble_coeffs(void)
{
    float tlf  = s_treble_lin_cur;
    float tl2f = tlf * tlf;
    double tl  = (double)tlf;
    double tl2 = (double)tl2f;

    s_treb_b[0] = (float)((tl2 * 0.99866790000000005  - tl * 1.7976019999999999) - 2.0779860000000001);
    s_treb_b[1] = (float)((tl2 * -0.99866790000000005 + tl * 1.7976019999999999) + 5.1483749999999997);
    s_treb_b[2] = (float)((tl2 * -0.99866790000000005 + tl * 1.7976019999999999) - 4.9686149999999998);
    s_treb_b[3] = (float)((tl2 * 0.99866790000000005  - tl * 1.7976019999999999) + 1.8982250000000001);

    s_treb_a[0] = (float)((tl2 + tl) - 4.0807570000000002);
    s_treb_a[1] = (float)((tl2 * -0.99733579999999999 - tl * 0.99733579999999999) + 7.1443709999999996);
    s_treb_a[2] = (float)((-tl2 - tl) - 2.9670519999999998);
    s_treb_a[3] = (float)((tl2 * 0.99733579999999999  + tl * 0.99733579999999999) - 0.09897823);
}

/* sub_000315D8: Update 3rd-order 5-position Midrange filter (double-precision) */
static void ampage_classic_update_midrange_coeffs(void)
{
    float mf  = s_mid_cur;
    float m2f = mf * mf;
    double m  = (double)mf;
    double m2 = (double)m2f;
    float sel = s_midrange_cur;

    if (sel == 0.0f) {
        /* Position 0 (~220 Hz) */
        s_mid_b[0] = (float)((m2 * 0.99866790000000005  - m * 1.567909) - 7.5355230000000004);
        s_mid_b[1] = (float)((m2 * -0.99866790000000005 + m * 1.567909) + 22.506399999999999);
        s_mid_b[2] = (float)((m2 * -0.99866790000000005 + m * 1.567909) - 22.41253);
        s_mid_b[3] = (float)((m2 * 0.99866790000000005  - m * 1.567909) + 7.441649);

        s_mid_a[0] = (float)((m2 - m * 0.53000000000000003) - 8.0155750000000001);
        s_mid_a[1] = (float)((m2 * -0.99733579999999999 + m * 0.52858799999999995) + 22.98507);
        s_mid_a[2] = (float)((m * 0.53000000000000003 - m2) - 21.932490000000001);
        s_mid_a[3] = (float)((m2 * 0.99733579999999999 - m * 0.52858799999999995) + 6.9629750000000001);
    } else if (sel == 1.0f) {
        /* Position 1 (~450 Hz) */
        s_mid_b[0] = (float)((m2 * 0.99866790000000005  - m * 1.587882) - 7.5499140000000002);
        s_mid_b[1] = (float)((m2 * -0.99866790000000005 + m * 1.587882) + 22.507989999999999);
        s_mid_b[2] = (float)((m2 * -0.99866790000000005 + m * 1.587882) - 22.398140000000001);
        s_mid_b[3] = (float)((m2 * 0.99866790000000005  - m * 1.587882) + 7.4400599999999999);

        s_mid_a[0] = (float)((m2 - m * 0.48999999999999999) - 8.0699839999999998);
        s_mid_a[1] = (float)((m2 * -0.99733579999999999 + m * 0.48869459999999998) + 23.026520000000001);
        s_mid_a[2] = (float)((m * 0.48999999999999999 - m2) - 21.87811);
        s_mid_a[3] = (float)((m2 * 0.99733579999999999 - m * 0.48869459999999998) + 6.9214950000000002);
    } else if (sel == 2.0f) {
        /* Position 2 (~800 Hz) */
        s_mid_b[0] = (float)((m2 * 0.99866790000000005  - m * 1.587882) - 7.5682720000000003);
        s_mid_b[1] = (float)((m2 * -0.99866790000000005 + m * 1.587882) + 22.489629999999998);
        s_mid_b[2] = (float)((m2 * -0.99866790000000005 + m * 1.587882) - 22.37978);
        s_mid_b[3] = (float)((m2 * 0.99866790000000005  - m * 1.587882) + 7.4584190000000001);

        s_mid_a[0] = (float)((m2 - m * 0.48999999999999999) - 8.0883669999999999);
        s_mid_a[1] = (float)((m2 * -0.99733579999999999 + m * 0.48869459999999998) + 23.00808);
        s_mid_a[2] = (float)((m * 0.48999999999999999 - m2) - 21.859829999999999);
        s_mid_a[3] = (float)((m2 * 0.99733579999999999 - m * 0.48869459999999998) + 6.9398289999999996);
    } else if (sel == 3.0f) {
        /* Position 3 (~1.6 kHz) */
        s_mid_b[0] = (float)((m2 * 0.99866790000000005  - m * 1.7976019999999999) - 5.4455980000000004);
        s_mid_b[1] = (float)((m2 * -0.99866790000000005 + m * 1.7976019999999999) + 15.87396);
        s_mid_b[2] = (float)((m2 * -0.99866790000000005 + m * 1.7976019999999999) - 15.6942);
        s_mid_b[3] = (float)((m2 * 0.99866790000000005  - m * 1.7976019999999999) + 5.2658379999999996);

        s_mid_a[0] = (float)(m2 - 6.4528619999999997);
        s_mid_a[1] = (float)(16.877949999999998 - m2 * 0.99733579999999999);
        s_mid_a[2] = (float)(-m2 - 14.68732);
        s_mid_a[3] = (float)(m2 * 0.99733579999999999 + 4.2614780000000003);
    } else if (sel == 4.0f) {
        /* Position 4 (~3.0 kHz) */
        s_mid_b[0] = (float)((m2 * 0.99866790000000005  - m * 1.7976019999999999) - 1.9270149999999999);
        s_mid_b[1] = (float)((m2 * -0.99866790000000005 + m * 1.7976019999999999) + 5.2993459999999999);
        s_mid_b[2] = (float)((m2 * -0.99866790000000005 + m * 1.7976019999999999) - 5.1195849999999998);
        s_mid_b[3] = (float)((m2 * 0.99866790000000005  - m * 1.7976019999999999) + 1.747255);

        s_mid_a[0] = (float)((m2 + m) - 3.929586);
        s_mid_a[1] = (float)((m2 * -0.99733579999999999 - m * 0.99733579999999999) + 7.2959449999999997);
        s_mid_a[2] = (float)((-m2 - m) - 3.1174179999999998);
        s_mid_a[3] = (float)((m2 * 0.99733579999999999  + m * 0.99733579999999999) - 0.2497471);
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Ampage_Classic_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur       = B25[knob[0]];
    s_bass_cur       = B25[knob[1]];
    s_mid_cur        = kAmpageMidTable[knob[2]];
    s_midrange_cur   = (float)knob[3];
    s_treble_b25_cur = B25[knob[4]];
    s_treble_lin_cur = kAmpageTrebleTable[knob[4]];
    s_master_cur     = B25[knob[5]];

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_bt_x, 0, sizeof(s_bt_x));
    memset(s_bt_y, 0, sizeof(s_bt_y));
    memset(s_treb_x, 0, sizeof(s_treb_x));
    memset(s_treb_y, 0, sizeof(s_treb_y));
    memset(s_mid_x, 0, sizeof(s_mid_x));
    memset(s_mid_y, 0, sizeof(s_mid_y));

    /* Fixed pre-voicing biquad 1 */
    s_pre1_b[0] = 0.7322989f;
    s_pre1_b[1] = -1.171834f;
    s_pre1_b[2] = 0.4405594f;
    s_pre1_a[0] = -1.814524f;
    s_pre1_a[1] = 0.8153989f;

    /* Fixed pre-voicing biquad 2 */
    s_pre2_b[0] = 1.132599f;
    s_pre2_b[1] = -1.171834f;
    s_pre2_b[2] = 0.227122f;
    s_pre2_a[0] = -0.8842405f;
    s_pre2_a[1] = 0.1811192f;

    ampage_classic_update_bt_coeffs();
    ampage_classic_update_treble_coeffs();
    ampage_classic_update_midrange_coeffs();
}

void Ampage_Classic_process(float *data,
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

    s_gain_target       = B25[knob[0]];
    s_bass_target       = B25[knob[1]];
    s_mid_target        = kAmpageMidTable[knob[2]];
    s_midrange_target   = (float)knob[3];
    s_treble_b25_target = B25[knob[4]];
    s_treble_lin_target = kAmpageTrebleTable[knob[4]];
    s_master_target     = B25[knob[5]];

    /* Block-rate tone-stack coefficient updates */
    if ((s_bass_cur != s_bass_target) || (s_treble_b25_cur != s_treble_b25_target)) {
        s_bass_cur       = s_bass_target;
        s_treble_b25_cur = s_treble_b25_target;
        ampage_classic_update_bt_coeffs();
    }

    if (s_treble_lin_cur != s_treble_lin_target) {
        s_treble_lin_cur = s_treble_lin_target;
        ampage_classic_update_treble_coeffs();
    }

    if ((s_mid_cur != s_mid_target) || (s_midrange_cur != s_midrange_target)) {
        s_mid_cur      = s_mid_target;
        s_midrange_cur = s_midrange_target;
        ampage_classic_update_midrange_coeffs();
    }

    if (frameSize == 0) {
        return;
    }

    float gain_cur   = s_gain_cur;
    float master_cur = s_master_cur;

    for (int i = 0; i < (int)frameSize; i += 2) {
        gain_cur   = ampage_classic_slew(gain_cur, s_gain_target, 0.0001f);
        master_cur = ampage_classic_slew(master_cur, s_master_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        /* 1. Input gain stage */
        float x = data[i] * 70.0f * gain_cur;

        /* 2. Fixed pre-voicing biquads 1 & 2 */
        float y = ampage_classic_biquad(x, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        y = ampage_classic_biquad(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);

        /* 3. 4th-order Bass/Treble tone stack */
        s_bt_x[0] = y;
        float num = s_bt_b[0] * s_bt_x[0]
                  + s_bt_b[1] * s_bt_x[1]
                  + s_bt_b[2] * s_bt_x[2]
                  + s_bt_b[3] * s_bt_x[3]
                  + s_bt_b[4] * s_bt_x[4]
                  - s_bt_a[1] * s_bt_y[1]
                  - s_bt_a[2] * s_bt_y[2]
                  - s_bt_a[3] * s_bt_y[3]
                  - s_bt_a[4] * s_bt_y[4];
        float y_bt = num / s_bt_a[0];
        s_bt_y[0] = y_bt;

        s_bt_x[4] = s_bt_x[3];
        s_bt_x[3] = s_bt_x[2];
        s_bt_x[2] = s_bt_x[1];
        s_bt_x[1] = s_bt_x[0];
        s_bt_y[4] = s_bt_y[3];
        s_bt_y[3] = s_bt_y[2];
        s_bt_y[2] = s_bt_y[1];
        s_bt_y[1] = y_bt;

        /* 4. 3rd-order Treble voicing filter */
        float y_treb = ampage_classic_iir3(y_bt, s_treb_b, s_treb_a, s_treb_x, s_treb_y);

        /* 5. 3rd-order 5-position Midrange filter */
        float y_mid = ampage_classic_iir3(y_treb, s_mid_b, s_mid_a, s_mid_x, s_mid_y);

        /* 6. Output master volume stage (dual-mono) */
        float out = (y_mid * 2.0f) * master_cur;
        data[i]     = out;
        data[i + 1] = out;
    }

    s_gain_cur   = gain_cur;
    s_master_cur = master_cur;
}
