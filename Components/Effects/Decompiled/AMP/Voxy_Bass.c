/*
 * Decompiled Ampero Mini DSP Effect: Voxy Bass (internal: VoxyBass)
 * Primary slot: AMP[50] (4512 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Voxy_Bass_init @ 0x00030159, Voxy_Bass_process @ 0x0003026D
 *
 * Knobs (3):
 *   knob[0] = Volume (0..255 -> B25[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Bass   (0..255 -> s_bass_taper[knob[1]] * 0.9f, slewed +-0.0001/sample)
 *   knob[2] = Treble (0..255 -> B25[knob[2]], slewed +-0.0001/sample)
 *
 * Architecture:
 *   Clean Vox AC100 / vintage Vox bass preamp & passive tone stack model:
 *     - Mono input (L) -> 2 cascaded fixed pre-voicing biquads (Direct Form I, a0 = 1)
 *     - 3rd-order passive Bass/Treble tone stack (single-precision Direct Form I IIR
 *       with unnormalized a0 and Bass^2 / Bass*Treble / Bass^2*Treble cross terms)
 *     - Linear output scaling: y * s_vol_cur * 50.0f -> dual-mono output (L & R)
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Embedded Plugin Lookup Table (RODATA @ PLUGIN+0x0D58 = 0x00030D58)
 * ============================================================================ */

/* Custom 256-entry logarithmic Bass pot taper (0.01 at [0..1], 0.001..0.723504 at [2..253], 0.95 at [254..255]) */
static const float s_bass_taper[256] = {
    0.00999999978f, 0.00999999978f, 0.00100000005f, 0.00137499999f, 0.00174900005f, 0.00212400011f, 0.00249799993f, 0.00287299999f,
    0.00324700004f, 0.00362200011f, 0.00399600016f, 0.00437099999f, 0.00474500004f, 0.00511999987f, 0.00549399992f, 0.00586900022f,
    0.00624299981f, 0.0066180001f, 0.00699200016f, 0.00736699998f, 0.00774100004f, 0.00811600033f, 0.00848999992f, 0.00886499975f,
    0.00923900027f, 0.0096140001f, 0.00998799969f, 0.0103630004f, 0.010737f, 0.0111119999f, 0.0114860004f, 0.0118610002f,
    0.0122349998f, 0.0126099996f, 0.0129850004f, 0.013359f, 0.0137339998f, 0.0141089996f, 0.0144830002f, 0.014858f,
    0.0152329998f, 0.0156079996f, 0.0159820002f, 0.0163570009f, 0.0167319998f, 0.0171070006f, 0.0174829997f, 0.0178580005f,
    0.0182329994f, 0.0186090004f, 0.0189839993f, 0.0193600003f, 0.0197359994f, 0.0201120004f, 0.0204879995f, 0.0208640005f,
    0.0212409999f, 0.0216170009f, 0.0219940003f, 0.0223719999f, 0.0227489993f, 0.0231270008f, 0.0235050004f, 0.0238840003f,
    0.0242630001f, 0.0246430002f, 0.0250230003f, 0.0254030004f, 0.0257840008f, 0.0261659995f, 0.0265480001f, 0.0269310009f,
    0.0273150001f, 0.0276989993f, 0.0280840006f, 0.0284710005f, 0.0288580004f, 0.0292460006f, 0.0296359994f, 0.030026f,
    0.0304179993f, 0.0308110006f, 0.0312060006f, 0.031601999f, 0.0319989994f, 0.0323989987f, 0.0328000002f, 0.0332029983f,
    0.0336080007f, 0.0340149999f, 0.0344250016f, 0.0348370001f, 0.035250999f, 0.0356680006f, 0.036088001f, 0.0365110002f,
    0.0369369984f, 0.0373659991f, 0.0377990007f, 0.0382350013f, 0.0386760011f, 0.0391199999f, 0.0395679995f, 0.0400209986f,
    0.0404790007f, 0.0409419984f, 0.0414090008f, 0.0418829992f, 0.0423609987f, 0.0428460017f, 0.0433369987f, 0.0438340008f,
    0.0443390012f, 0.0448499992f, 0.0453680009f, 0.0458949991f, 0.0464290008f, 0.0469719991f, 0.0475240014f, 0.0480850004f,
    0.0486560017f, 0.0492359996f, 0.0498269983f, 0.0504290015f, 0.0510420017f, 0.0516670011f, 0.0523039997f, 0.0529539995f,
    0.0536170006f, 0.0542940013f, 0.0549850017f, 0.0556910001f, 0.0564120002f, 0.0571499988f, 0.0579040013f, 0.0586760007f,
    0.0594649985f, 0.0602729991f, 0.0611010008f, 0.0619480014f, 0.0628169999f, 0.0637060031f, 0.0646179989f, 0.0655530021f,
    0.0665120035f, 0.0674960017f, 0.0685060024f, 0.0695419982f, 0.0706050023f, 0.0716969967f, 0.0728180036f, 0.0739689991f,
    0.0751520023f, 0.0763669983f, 0.0776150003f, 0.0788979977f, 0.0802169964f, 0.081573002f, 0.0829669982f, 0.0843999982f,
    0.0858730003f, 0.0873889998f, 0.0889469981f, 0.090549998f, 0.0921989977f, 0.0938960016f, 0.0956400037f, 0.0974360034f,
    0.0992830023f, 0.101182997f, 0.103138f, 0.105149999f, 0.107220002f, 0.109350003f, 0.111541003f, 0.113796003f,
    0.116117001f, 0.118504003f, 0.120961003f, 0.123489f, 0.126090005f, 0.128766f, 0.131520003f, 0.134352997f,
    0.137268007f, 0.140266001f, 0.143351004f, 0.146523997f, 0.149788007f, 0.153145999f, 0.156599f, 0.160151005f,
    0.163802996f, 0.167559996f, 0.171423003f, 0.175394997f, 0.179479003f, 0.183678001f, 0.187995002f, 0.192433f,
    0.196995005f, 0.201683998f, 0.206503004f, 0.211455002f, 0.216545001f, 0.221774995f, 0.227147996f, 0.232668996f,
    0.238341004f, 0.244167f, 0.250151008f, 0.256298006f, 0.262609988f, 0.269093007f, 0.275748998f, 0.282584012f,
    0.289600015f, 0.296802998f, 0.304197013f, 0.311785996f, 0.319575012f, 0.327569008f, 0.335770994f, 0.344186991f,
    0.352822006f, 0.361681014f, 0.370768011f, 0.380088001f, 0.38964799f, 0.399452001f, 0.40950501f, 0.419813991f,
    0.430382997f, 0.441217989f, 0.452324986f, 0.463710994f, 0.475380003f, 0.487340003f, 0.499594986f, 0.512153029f,
    0.525020003f, 0.538201988f, 0.551706016f, 0.565539002f, 0.579707026f, 0.594218016f, 0.60907799f, 0.624294996f,
    0.639876008f, 0.655827999f, 0.672160029f, 0.688876987f, 0.705989003f, 0.723504007f, 0.949999988f, 0.949999988f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 176 bytes)
 * ============================================================================ */

static float s_vol_target;       /* AMP_RAM+0x00: target Volume (B25[knob[0]]) */
static float s_vol_cur;          /* AMP_RAM+0x04: slewed Volume */
static float s_bass_target;      /* AMP_RAM+0x08: target Bass (s_bass_taper[knob[1]] * 0.9f) */
static float s_bass_cur;         /* AMP_RAM+0x0C: slewed Bass */
static float s_treble_target;    /* AMP_RAM+0x10: target Treble (B25[knob[2]]) */
static float s_treble_cur;       /* AMP_RAM+0x14: slewed Treble */

/* Normalized feedback coefficients (a1, a2) for fixed pre-voicing biquads */
static float s_pre1_a[2];        /* AMP_RAM+0x18..+0x1C */
static float s_pre2_a[2];        /* AMP_RAM+0x20..+0x24 */

/* Pre-voicing biquad 1 (AMP_RAM+0x28..+0x48) */
static float s_pre1_b[3];        /* AMP_RAM+0x28..+0x30 */
static float s_pre1_x[3];        /* AMP_RAM+0x34..+0x3C */
static float s_pre1_y[3];        /* AMP_RAM+0x40..+0x48 */

/* Pre-voicing biquad 2 (AMP_RAM+0x4C..+0x6C) */
static float s_pre2_b[3];        /* AMP_RAM+0x4C..+0x54 */
static float s_pre2_x[3];        /* AMP_RAM+0x58..+0x60 */
static float s_pre2_y[3];        /* AMP_RAM+0x64..+0x6C */

/* 3rd-order passive Bass/Treble tone stack (AMP_RAM+0x70..+0xAC) */
static float s_ts_b[4];          /* AMP_RAM+0x70..+0x7C */
static float s_ts_a[4];          /* AMP_RAM+0x80..+0x8C (unnormalized a0) */
static float s_ts_x[4];          /* AMP_RAM+0x90..+0x9C */
static float s_ts_y[4];          /* AMP_RAM+0xA0..+0xAC */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float voxy_bass_slew(float cur, float target, float step)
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

/* sub_00030740 (and inline update in Voxy_Bass_process): 3rd-order Bass/Treble tone stack */
static void voxy_bass_update_tonestack(float b, float t)
{
    float b2  = b * b;
    float bt  = b * t;
    float b2t = b2 * t;

    s_ts_b[0] = b2t * 0.9911131f
              - t   * 0.00103443f
              - bt
              - b   * 0.1387753f
              + b2  * 0.1388379f
              - 0.0001355619f;

    s_ts_b[1] = b   * 0.3545216f
              + t   * 0.001029112f
              + bt  * 3.002054f
              - b2t * 2.973339f
              - b2  * 0.3545611f
              + 8.918025e-05f;

    s_ts_b[2] = t   * 0.00103443f
              - b   * 0.2973145f
              - bt  * 3.004097f
              + b2t * 2.973339f
              + b2  * 0.2972518f
              + 0.0001355619f;

    s_ts_b[3] = b   * 0.08156816f
              - t   * 0.001029112f
              + bt  * 1.002043f
              - b2t * 0.9911131f
              - b2  * 0.08152867f
              - 8.918025e-05f;

    s_ts_a[0] = b2 *  1.354693f - b * 1.365533f - 0.001404556f;
    s_ts_a[1] = b2 * -3.552642f + b * 3.583798f + 0.0008825223f;
    s_ts_a[2] = b2 *  3.045849f - b * 3.074651f + 0.001402145f;
    s_ts_a[3] = b2 * -0.8478995f + b * 0.8563906f - 0.0008849338f;
}

static float voxy_bass_biquad_df1(const float b[3], const float a[2],
                                  float x[3], float y[3], float in)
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

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Voxy_Bass_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = B25[knob[0]];
    s_bass_cur   = s_bass_taper[knob[1]] * 0.9f;
    s_treble_cur = B25[knob[2]];

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_ts_x, 0, sizeof(s_ts_x));
    memset(s_ts_y, 0, sizeof(s_ts_y));

    /* Pre-voicing biquad 1 */
    s_pre1_b[0] =  0.7310825f;
    s_pre1_b[1] = -1.334223f;
    s_pre1_b[2] =  0.6036582f;
    s_pre1_a[0] = -1.830879f;
    s_pre1_a[1] =  0.8317154f;

    /* Pre-voicing biquad 2 */
    s_pre2_b[0] =  1.334223f;
    s_pre2_b[1] =  0.282383f;
    s_pre2_b[2] =  0.032157f;
    s_pre2_a[0] =  0.2000547f;
    s_pre2_a[1] =  0.0309731f;

    voxy_bass_update_tonestack(s_bass_cur, s_treble_cur);
}

void Voxy_Bass_process(float *data,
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
    s_bass_target   = s_bass_taper[knob[1]] * 0.9f;
    s_treble_target = B25[knob[2]];

    if ((int16_t)frameSize <= 0) {
        return;
    }

    float vol_cur    = s_vol_cur;
    float bass_cur   = s_bass_cur;
    float treble_cur = s_treble_cur;

    for (int i = 0; i < (int)frameSize; i += 2) {
        vol_cur    = voxy_bass_slew(vol_cur,    s_vol_target,    0.0001f);
        bass_cur   = voxy_bass_slew(bass_cur,   s_bass_target,   0.0001f);
        treble_cur = voxy_bass_slew(treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if ((treble_cur != s_treble_target) || (bass_cur != s_bass_target)) {
            voxy_bass_update_tonestack(bass_cur, treble_cur);
        }

        /* 1. Cascaded fixed pre-voicing biquads */
        float x = voxy_bass_biquad_df1(s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y, data[i]);
        x       = voxy_bass_biquad_df1(s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y, x);

        /* 2. 3rd-order passive Bass/Treble tone stack */
        s_ts_x[0] = x;
        float num = s_ts_b[0] * s_ts_x[0]
                  + s_ts_b[1] * s_ts_x[1]
                  + s_ts_b[2] * s_ts_x[2]
                  + s_ts_b[3] * s_ts_x[3];
        float den = s_ts_a[1] * s_ts_y[1]
                  + s_ts_a[2] * s_ts_y[2]
                  + s_ts_a[3] * s_ts_y[3];
        float y_ts = (num - den) / s_ts_a[0];
        s_ts_y[0] = y_ts;

        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = s_ts_x[0];
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y_ts;

        /* 3. Output Volume scaling & dual-mono output */
        float out = (y_ts * vol_cur) * 50.0f;
        data[i]     = out;
        data[i + 1] = out;
    }

    s_vol_cur    = vol_cur;
    s_bass_cur   = bass_cur;
    s_treble_cur = treble_cur;
}
