/*
 * Decompiled Ampero Mini DSP Effect: Superstar Drive (internal: SuperStarDrive)
 * Primary slot: AMP[13] (15264 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: None
 * Entry points: Superstar_Drive_init @ 0x00030D81, Superstar_Drive_process @ 0x00030FFD
 *
 * Knobs (6):
 *   knob[0] = Gain   (0..255 -> pow1_5[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Drive  (0..255 -> s_drive_table[knob[1]], slewed +-0.0001/sample)
 *   knob[2] = Master (0..255 -> pow2_5[knob[2]], slewed +-0.0001/sample)
 *   knob[3] = Bass   (0..255 -> s_bass_table[knob[3]])
 *   knob[4] = Middle (0..255 -> knob[4] * 0.003921569f, slewed +-0.0001/sample)
 *   knob[5] = Treble (0..255 -> pow3[knob[5]], slewed +-0.0001/sample)
 *
 * Architecture:
 *   Mono-in (L) -> Fixed Pre-EQ Biquad -> Drive 1st-order IIR (* 30.0)
 *   -> 3rd-order Tone Stack IIR (Bass/Middle/Treble) -> Gain 1st-order IIR (* 25.0)
 *   -> Master/Sag Post-EQ Biquad -> 2nd-order Critically-Damped Envelope Follower (50 ms)
 *   -> 4x Linear Oversampled Dynamic-Sag Asymmetric Exponential Clipper
 *   -> 40-tap 15 kHz AA Decimation FIR (coeffAntiAliasing4x15k) -> * 130.0 -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Plugin-Local RODATA Tables (Original addresses in ITCM @ 0x00030000)
 * ============================================================================ */

/* PLUGIN+0x3174: 256-entry Drive taper LUT (0.0 .. 1.0) */
static const float s_drive_table[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    9.99999975e-06f, 9.99999975e-06f, 9.99999975e-06f, 1.99999995e-05f, 1.99999995e-05f, 2.99999992e-05f, 3.9999999e-05f, 4.99999987e-05f,
    5.99999985e-05f, 7.9999998e-05f, 9.00000014e-05f, 0.000110000001f, 0.000140000004f, 0.000159999996f, 0.000190000006f, 0.000220000002f,
    0.000260000001f, 0.000300000014f, 0.000339999999f, 0.000390000001f, 0.000440000003f, 0.000500000024f, 0.000560000015f, 0.000630000024f,
    0.000699999975f, 0.000780000002f, 0.000869999989f, 0.000959999976f, 0.00106000004f, 0.00115999999f, 0.00127999997f, 0.00139999995f,
    0.00153000001f, 0.00167000003f, 0.00181000005f, 0.0019700001f, 0.00212999992f, 0.00230999989f, 0.0024900001f, 0.00268999999f,
    0.00288999989f, 0.00310999993f, 0.00334000005f, 0.00358000002f, 0.00383000006f, 0.00408999994f, 0.00437000021f, 0.00466000009f,
    0.00496000005f, 0.00528000016f, 0.00560999988f, 0.00596000021f, 0.00632000016f, 0.00669999979f, 0.00708999997f, 0.00749999983f,
    0.00791999977f, 0.00836000033f, 0.0088200001f, 0.00930000003f, 0.00978999957f, 0.0103099998f, 0.0108399997f, 0.0113899997f,
    0.0119599998f, 0.0125500001f, 0.0131599996f, 0.0137999998f, 0.0144499997f, 0.0151300002f, 0.0158300009f, 0.0165500008f,
    0.0173000004f, 0.0180600006f, 0.0188599993f, 0.0196700003f, 0.0205199998f, 0.0213799998f, 0.0222800002f, 0.0231999997f,
    0.0241400003f, 0.0251199994f, 0.0261199996f, 0.0271499995f, 0.0282099992f, 0.0293000005f, 0.0304099992f, 0.03156f,
    0.0327400006f, 0.033950001f, 0.0351900011f, 0.036460001f, 0.0377699994f, 0.0391100012f, 0.040479999f, 0.0418800004f,
    0.0433200002f, 0.0447999984f, 0.0463100001f, 0.0478600003f, 0.0494400002f, 0.0510599986f, 0.0527199991f, 0.0544200018f,
    0.0561500005f, 0.0579300001f, 0.0597399995f, 0.0615999997f, 0.0634900033f, 0.0654300004f, 0.0674099997f, 0.0694300011f,
    0.0714899972f, 0.0736000016f, 0.0757500008f, 0.0779400021f, 0.0801799968f, 0.0824699998f, 0.0847999975f, 0.0871800035f,
    0.0896100029f, 0.0920799971f, 0.0945999995f, 0.0971800014f, 0.0997999981f, 0.102470003f, 0.105190001f, 0.107960001f,
    0.110789999f, 0.113669999f, 0.116599999f, 0.119580001f, 0.122620001f, 0.125709996f, 0.128859997f, 0.132060006f,
    0.135330006f, 0.138640001f, 0.142020002f, 0.145449996f, 0.148939997f, 0.152500004f, 0.156110004f, 0.159779996f,
    0.163519993f, 0.167309999f, 0.171169996f, 0.17509f, 0.179079995f, 0.183129996f, 0.187240005f, 0.191430002f,
    0.195669994f, 0.199990004f, 0.204370007f, 0.20882f, 0.213339999f, 0.217920005f, 0.222580001f, 0.227310002f,
    0.232109994f, 0.236980006f, 0.241919994f, 0.246940002f, 0.252029985f, 0.257200003f, 0.262439996f, 0.267760009f,
    0.273149997f, 0.278620005f, 0.284170002f, 0.289799988f, 0.29550001f, 0.301290005f, 0.30715999f, 0.31310001f,
    0.319130003f, 0.325239986f, 0.331440002f, 0.337720007f, 0.344080001f, 0.350529999f, 0.357059985f, 0.363689989f,
    0.370389998f, 0.377189994f, 0.384070009f, 0.391050011f, 0.398110002f, 0.40527001f, 0.412510008f, 0.419849992f,
    0.427280009f, 0.434810013f, 0.442420006f, 0.450139999f, 0.457949996f, 0.465849996f, 0.473850012f, 0.481950015f,
    0.490150005f, 0.498450011f, 0.506850004f, 0.515339971f, 0.523940027f, 0.532649994f, 0.541450024f, 0.550360024f,
    0.559369981f, 0.568480015f, 0.577709973f, 0.587029994f, 0.596469998f, 0.60601002f, 0.615670025f, 0.625429988f,
    0.635299981f, 0.645280004f, 0.655369997f, 0.665579975f, 0.675899982f, 0.68633002f, 0.696879983f, 0.707539976f,
    0.718320012f, 0.729210019f, 0.740230024f, 0.751359999f, 0.762610018f, 0.773980021f, 0.785470009f, 0.79707998f,
    0.808809996f, 0.820670009f, 0.832650006f, 0.844760001f, 0.85698998f, 0.869340003f, 0.881820023f, 0.894429982f,
    0.907169998f, 0.920040011f, 0.933040023f, 0.946169972f, 0.959429979f, 0.972819984f, 0.986339986f, 1.0f
};

/* PLUGIN+0x3574: 256-entry Bass taper LUT (0.0 .. 1.0) */
static const float s_bass_table[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 9.99999975e-06f, 9.99999975e-06f, 9.99999975e-06f, 9.99999975e-06f, 9.99999975e-06f, 1.99999995e-05f, 1.99999995e-05f,
    1.99999995e-05f, 2.99999992e-05f, 2.99999992e-05f, 3.9999999e-05f, 4.99999987e-05f, 5.99999985e-05f, 7.00000019e-05f, 7.9999998e-05f,
    9.00000014e-05f, 9.99999975e-05f, 0.000119999997f, 0.00013f, 0.000150000007f, 0.000169999999f, 0.000190000006f, 0.000209999998f,
    0.000239999994f, 0.00026999999f, 0.000300000014f, 0.00033000001f, 0.000369999994f, 0.000410000008f, 0.000449999992f, 0.000500000024f,
    0.000539999979f, 0.000600000028f, 0.000650000002f, 0.000720000011f, 0.000780000002f, 0.000850000011f, 0.00092999998f, 0.00101000001f,
    0.00109000003f, 0.00118000002f, 0.00127999997f, 0.00138000003f, 0.00149000005f, 0.00159999996f, 0.00171999994f, 0.00185f,
    0.00199000002f, 0.00212999992f, 0.0022799999f, 0.00243999995f, 0.00261000008f, 0.00279000006f, 0.00298000011f, 0.00316999992f,
    0.00337999989f, 0.00359000009f, 0.00381999998f, 0.00406000018f, 0.00431000022f, 0.00456999987f, 0.00484000007f, 0.00512999995f,
    0.0054299999f, 0.00573999994f, 0.00606000004f, 0.00639999984f, 0.00675999979f, 0.00712999981f, 0.00750999991f, 0.00791000016f,
    0.00832999963f, 0.00877000019f, 0.00922000036f, 0.00968999974f, 0.0101800002f, 0.0106800003f, 0.0112100001f, 0.0117600001f,
    0.0123300003f, 0.01291f, 0.0135199996f, 0.0141599998f, 0.0148099996f, 0.0154900001f, 0.0161899999f, 0.0169200003f,
    0.01767f, 0.0184499994f, 0.0192499999f, 0.0200800002f, 0.0209400002f, 0.02183f, 0.0227400009f, 0.0236900002f,
    0.0246600006f, 0.0256699994f, 0.0267099999f, 0.0277800001f, 0.0288800001f, 0.0300200004f, 0.0311900005f, 0.0324000008f,
    0.033640001f, 0.0349199995f, 0.0362400003f, 0.0375999995f, 0.0389899984f, 0.0404299982f, 0.0419000015f, 0.0434199981f,
    0.0449800007f, 0.0465800017f, 0.0482299998f, 0.0499200001f, 0.0516600013f, 0.0534400009f, 0.05528f, 0.0571600012f,
    0.0590899996f, 0.0610699989f, 0.0631000027f, 0.0651800036f, 0.0673199967f, 0.069509998f, 0.0717599988f, 0.0740600005f,
    0.0764200017f, 0.0788400024f, 0.0813099965f, 0.0838499963f, 0.0864500031f, 0.0891100019f, 0.0918300003f, 0.0946199968f,
    0.0974700004f, 0.100390002f, 0.103370003f, 0.106430002f, 0.109549999f, 0.112750001f, 0.116020001f, 0.11936f,
    0.122769997f, 0.126269996f, 0.129830003f, 0.133479998f, 0.137199998f, 0.141010001f, 0.144899994f, 0.148870006f,
    0.152919993f, 0.157059997f, 0.161280006f, 0.165600002f, 0.170000002f, 0.174490005f, 0.179079995f, 0.183760002f,
    0.188529998f, 0.193399996f, 0.198359996f, 0.203429997f, 0.208590001f, 0.213860005f, 0.219229996f, 0.224700004f,
    0.230279997f, 0.235960007f, 0.241760001f, 0.247659996f, 0.253679991f, 0.259799987f, 0.266050011f, 0.272410005f,
    0.27888f, 0.285479993f, 0.292199999f, 0.29903999f, 0.305999994f, 0.313089997f, 0.320300013f, 0.327650011f,
    0.335119992f, 0.342729986f, 0.350470006f, 0.358350009f, 0.366360009f, 0.37450999f, 0.382800013f, 0.391229987f,
    0.399809986f, 0.408529997f, 0.417400002f, 0.426420003f, 0.435589999f, 0.444920003f, 0.454389989f, 0.464029998f,
    0.473820001f, 0.483770013f, 0.493880004f, 0.504159987f, 0.514599979f, 0.525210023f, 0.53599f, 0.546940029f,
    0.558070004f, 0.569360018f, 0.580839992f, 0.592499971f, 0.604330003f, 0.616349995f, 0.628560007f, 0.640950024f,
    0.653530002f, 0.666299999f, 0.679270029f, 0.692430019f, 0.705789983f, 0.719340026f, 0.733099997f, 0.747070014f,
    0.761240005f, 0.77561003f, 0.790199995f, 0.805000007f, 0.82002002f, 0.83525002f, 0.850700021f, 0.866370022f,
    0.882269979f, 0.898389995f, 0.914740026f, 0.931320012f, 0.948140025f, 0.965189993f, 0.982469976f, 1.0f
};

/* ============================================================================
 * DTCM State Layout (Original base: AMP_RAM @ 0x2001B400, 488 bytes)
 * ============================================================================ */

/* Oversampling & parameter state (AMP_RAM+0x000..+0x03C) */
static float s_os_x_cur;        /* +0x00 */
static float s_os_x_prev;       /* +0x04 */
static float s_gain_target;     /* +0x08 */
static float s_gain_cur;        /* +0x0C */
static float s_post_k_target;   /* +0x10 (fixed 0.125f in process) */
static float s_post_k_cur;      /* +0x14 (fixed 0.125f in process) */
static float s_drive_target;    /* +0x18 */
static float s_drive_cur;       /* +0x1C */
static float s_master_target;   /* +0x20 */
static float s_master_cur;      /* +0x24 */
static float s_bass_target;     /* +0x28 */
static float s_bass_prev;       /* +0x2C */
static float s_mid_target;      /* +0x30 */
static float s_mid_cur;         /* +0x34 */
static float s_treb_target;     /* +0x38 */
static float s_treb_cur;        /* +0x3C */

/* Stage 1: Fixed Pre-EQ Biquad (AMP_RAM+0x040..+0x044, +0x090..+0x0B0) */
static float s_pre1_a[2];       /* +0x40..+0x44 (a0 = 1.0 implicit) */
static float s_pre1_b[3];       /* +0x90..+0x98 */
static float s_pre1_x[3];       /* +0x9C..+0xA4 */
static float s_pre1_y[3];       /* +0xA8..+0xB0 */

/* Stage 2: Drive 1st-order IIR (AMP_RAM+0x048..+0x064) */
static float s_drive_b[2];      /* +0x48..+0x4C */
static float s_drive_a[2];      /* +0x50..+0x54 */
static float s_drive_x[2];      /* +0x58..+0x5C */
static float s_drive_y[2];      /* +0x60..+0x64 (y[0] holds y*30, y[1] holds unscaled y) */

/* Stage 4: Gain 1st-order IIR (AMP_RAM+0x068..+0x084) */
static float s_gain_b[2];       /* +0x68..+0x6C */
static float s_gain_a[2];       /* +0x70..+0x74 */
static float s_gain_x[2];       /* +0x78..+0x7C */
static float s_gain_y[2];       /* +0x80..+0x84 (y[1] holds unscaled y) */

/* Stage 5b: Envelope follower denominator (AMP_RAM+0x088..+0x08C) */
static float s_env_a[2];        /* +0x88..+0x8C (a0 = 1.0 implicit) */

/* Stage 3: 3rd-order Bass/Middle/Treble Tone Stack IIR (AMP_RAM+0x0B4..+0x0F0) */
static float s_tone_b[4];       /* +0xB4..+0xC0 */
static float s_tone_a[4];       /* +0xC4..+0xD0 */
static float s_tone_x[4];       /* +0xD4..+0xE0 */
static float s_tone_y[4];       /* +0xE4..+0xF0 */

/* Stage 5a: Post-EQ Biquad (Master + fixed 0.125) (AMP_RAM+0x0F4..+0x120) */
static float s_post_b[3];       /* +0xF4..+0xFC */
static float s_post_a[3];       /* +0x100..+0x108 */
static float s_post_x[3];       /* +0x10C..+0x114 */
static float s_post_y[3];       /* +0x118..+0x120 */

/* Stage 5b: Envelope follower numerator & state (AMP_RAM+0x124..+0x144) */
static float s_env_b[3];        /* +0x124..+0x12C */
static float s_env_x[3];        /* +0x130..+0x138 */
static float s_env_y[3];        /* +0x13C..+0x144 */

/* Stage 6: 40-tap 15 kHz AA Decimation FIR buffer (AMP_RAM+0x148..+0x1E4) */
static float s_aa_buf[40];      /* +0x148..+0x1E4 */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static void update_drive_coeffs(float d)
{
    s_drive_b[0] = d * 0.1795869f;
    s_drive_b[1] = d * (-0.1795869f);
    s_drive_a[0] = d + 0.1818451f;
    s_drive_a[1] = d * (-0.9917814f) - 0.1773286f;
}

static void update_gain_coeffs(float g)
{
    float g2 = g * g;
    s_gain_b[0] = g2 - g * 1.176482f;
    s_gain_b[1] = g * 0.9875178f - g2;
    s_gain_a[0] = (g2 - g) - 0.1764822f;
    s_gain_a[1] = (g - g2) - 0.01248224f;
}

/* sub_00031864: 3rd-order Bass/Middle/Treble tone-stack IIR coefficients */
static void update_tone_coeffs(void)
{
    float b = s_bass_prev;
    float m = s_mid_cur;
    float t = s_treb_cur;
    float bm = b * m;
    float bt = b * t;

    float b0 = b * 0.004269454f + m * 0.0002243567f + t * 0.001419534f + bm * 0.1581859f + bt;
    float b1 = b * (-0.00339205f) - m * 0.0001728065f - t * 0.001417346f - bm * 0.4381859f - 3.0f * bt;
    float b2 = bm * 0.4018141f - m * 0.0002243567f - t * 0.001419534f - b * 0.004269454f + 3.0f * bt;
    float b3 = b * 0.00339205f + m * 0.0001728065f + t * 0.001417346f - bm * 0.1218141f - bt;

    float a0 = b * 1.185675f + m * 0.0002243567f + bm * 0.1581859f + 0.001677046f;
    float a1 = b * (-3.184798f) - m * 0.0001728065f - bm * 0.4381859f - 0.001159437f;
    float a2 = b * 2.814325f - m * 0.0002243567f + bm * 0.4018141f - 0.001676252f;
    float a3 = m * 0.0001728065f - b * 0.8152021f - bm * 0.1218141f + 0.001160231f;

    s_tone_b[0] = b0;
    s_tone_b[1] = b1;
    s_tone_b[2] = b2;
    s_tone_b[3] = b3;
    s_tone_a[0] = a0;
    s_tone_a[1] = a1;
    s_tone_a[2] = a2;
    s_tone_a[3] = a3;
}

/* sub_000319EC: Master + sag-bias Post-EQ biquad coefficients */
static void update_post_coeffs(void)
{
    float m = s_master_cur;
    float k = s_post_k_cur;
    float m2 = m * m;

    s_post_b[0] = m * (-0.0101231f) - m * k;
    s_post_b[1] = m * (-0.02024619f);
    s_post_b[2] = m * k - m * 0.0101231f;

    s_post_a[0] = m2 * 9.45f * k - k - m * 9.45f * k - m * 0.8928571f + m2 * 0.8928571f - 0.0101231f;
    s_post_a[1] = (-18.9f * k) * m2 + (18.9f * k) * m - 0.02024619f;
    s_post_a[2] = k + m * 0.8928571f - m * 9.45f * k + m2 * 9.45f * k - m2 * 0.8928571f - 0.0101231f;
}

static float slew_towards(float cur, float target, float step)
{
    if (cur == target) {
        return cur;
    }
    if (target > cur) {
        cur += step;
        return (cur <= target) ? cur : target;
    }
    cur -= step;
    return (cur >= target) ? cur : target;
}

static float waveshape_superstar(float u, float k_drive, float sag_scale)
{
    float y;
    if (u > 0.0f) {
        y = 0.1f * (1.0f - expf(-k_drive * u));
    } else {
        y = -0.1f * (1.0f - expf(u * k_drive));
    }
    return y * sag_scale;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Superstar_Drive_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = pow1_5[knob[0]];
    s_drive_cur = s_drive_table[knob[1]];
    s_master_cur = pow2_5[knob[2]];
    s_bass_prev = s_bass_table[knob[3]];
    s_mid_cur = (float)knob[4] * 0.003921569f;
    s_treb_cur = pow3[knob[5]];

    s_os_x_cur = 0.0f;
    s_os_x_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_gain_x, 0, sizeof(s_gain_x));
    memset(s_gain_y, 0, sizeof(s_gain_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_post_x, 0, sizeof(s_post_x));
    memset(s_post_y, 0, sizeof(s_post_y));
    memset(s_env_x, 0, sizeof(s_env_x));
    memset(s_env_y, 0, sizeof(s_env_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    s_pre1_b[0] = 61.19267f;
    s_pre1_b[1] = -114.8034f;
    s_pre1_b[2] = 53.62115f;
    s_pre1_a[0] = -1.874851f;
    s_pre1_a[1] = 0.8751769f;

    update_drive_coeffs(s_drive_cur);
    update_tone_coeffs();
    update_gain_coeffs(s_gain_cur);
    update_post_coeffs();

    /* 2nd-order critically-damped 50 ms envelope follower (2205 samples @ 44.1 kHz) */
    float alpha = (float)exp(-log(9.0) / 2205.0);
    float one_minus = 1.0f - alpha;
    s_env_b[0] = one_minus * one_minus;
    s_env_b[1] = 0.0f;
    s_env_b[2] = 0.0f;
    s_env_a[0] = -2.0f * alpha;
    s_env_a[1] = alpha * alpha;
}

void Superstar_Drive_process(float *data,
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

    s_gain_target = pow1_5[knob[0]];
    s_drive_target = s_drive_table[knob[1]];
    s_master_target = pow2_5[knob[2]];
    s_bass_target = s_bass_table[knob[3]];
    s_mid_target = (float)knob[4] * 0.003921569f;
    s_treb_target = pow3[knob[5]];
    s_post_k_target = 0.125f;
    s_post_k_cur = 0.125f;

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_gain_cur = slew_towards(s_gain_cur, s_gain_target, 0.0001f);
        s_post_k_cur = slew_towards(s_post_k_cur, s_post_k_target, 0.0001f);
        s_drive_cur = slew_towards(s_drive_cur, s_drive_target, 0.0001f);
        s_master_cur = slew_towards(s_master_cur, s_master_target, 0.0001f);
        s_mid_cur = slew_towards(s_mid_cur, s_mid_target, 0.0001f);
        s_treb_cur = slew_towards(s_treb_cur, s_treb_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_drive_cur != s_drive_target) {
            update_drive_coeffs(s_drive_cur);
        }
        if (s_treb_cur != s_treb_target || s_bass_prev != s_bass_target || s_mid_cur != s_mid_target) {
            s_bass_prev = s_bass_target;
            update_tone_coeffs();
        }
        if (s_gain_cur != s_gain_target) {
            update_gain_coeffs(s_gain_cur);
        }
        if (s_master_cur != s_master_target || s_post_k_cur != s_post_k_target) {
            update_post_coeffs();
        }

        /* Stage 1: Fixed Pre-EQ Biquad (a0 = 1.0) */
        s_pre1_x[0] = x_in;
        float pre1_y = s_pre1_b[0] * s_pre1_x[0] + s_pre1_b[1] * s_pre1_x[1] + s_pre1_b[2] * s_pre1_x[2]
                     - s_pre1_a[0] * s_pre1_y[1] - s_pre1_a[1] * s_pre1_y[2];
        s_pre1_x[2] = s_pre1_x[1];
        s_pre1_x[1] = x_in;
        s_pre1_y[2] = s_pre1_y[1];
        s_pre1_y[1] = pre1_y;
        s_pre1_y[0] = pre1_y;

        /* Stage 2: Drive 1st-order IIR (* 30.0) */
        s_drive_x[0] = pre1_y;
        float drive_raw = (s_drive_b[0] * s_drive_x[0] + s_drive_b[1] * s_drive_x[1] - s_drive_a[1] * s_drive_y[1]) / s_drive_a[0];
        s_drive_x[1] = pre1_y;
        s_drive_y[1] = drive_raw;
        float drive_y = drive_raw * 30.0f;
        s_drive_y[0] = drive_y;

        /* Stage 3: 3rd-order Bass/Middle/Treble Tone Stack */
        s_tone_x[0] = drive_y;
        float tone_acc = s_tone_b[0] * s_tone_x[0] + s_tone_b[1] * s_tone_x[1]
                       + s_tone_b[2] * s_tone_x[2] + s_tone_b[3] * s_tone_x[3]
                       - s_tone_a[1] * s_tone_y[1] - s_tone_a[2] * s_tone_y[2]
                       - s_tone_a[3] * s_tone_y[3];
        float tone_y = tone_acc / s_tone_a[0];
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = s_tone_x[0];
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = tone_y;
        s_tone_y[0] = tone_y;

        /* Stage 4: Gain 1st-order IIR (* 25.0) */
        s_gain_x[0] = tone_y;
        float gain_raw = (s_gain_b[0] * s_gain_x[0] + s_gain_b[1] * s_gain_x[1] - s_gain_a[1] * s_gain_y[1]) / s_gain_a[0];
        s_gain_x[1] = tone_y;
        s_gain_y[1] = gain_raw;
        float gain_y = gain_raw * 25.0f;
        s_gain_y[0] = gain_y;

        /* Stage 5a: Post-EQ Biquad (Master) */
        s_post_x[0] = gain_y;
        float post_acc = s_post_b[0] * s_post_x[0] + s_post_b[1] * s_post_x[1] + s_post_b[2] * s_post_x[2]
                       - s_post_a[1] * s_post_y[1] - s_post_a[2] * s_post_y[2];
        float post_y = post_acc / s_post_a[0];
        s_post_x[2] = s_post_x[1];
        s_post_x[1] = s_post_x[0];
        s_post_y[2] = s_post_y[1];
        s_post_y[1] = post_y;
        s_post_y[0] = post_y;

        /* Stage 5b: 2nd-order Envelope Follower on |post_y| */
        float abs_post = fabsf(post_y);
        s_env_x[0] = abs_post;
        float env_y = s_env_b[0] * s_env_x[0] + s_env_b[1] * s_env_x[1] + s_env_b[2] * s_env_x[2]
                    - s_env_a[0] * s_env_y[1] - s_env_a[1] * s_env_y[2];
        s_env_x[2] = s_env_x[1];
        s_env_x[1] = abs_post;
        s_env_y[2] = s_env_y[1];
        s_env_y[1] = env_y;
        s_env_y[0] = env_y;

        /* Stage 6: 4x Oversampled Dynamic-Sag Exponential Clipper + 40-tap 15 kHz AA FIR */
        s_os_x_cur = post_y;
        float x0 = s_os_x_prev;
        float dx = (post_y - x0) / 3.0f;

        float k_drive = 5.0f + env_y * 17.0f;
        float sag_scale = 1.0f / (1.0f + k_drive * 3.0f);
        if (sag_scale <= 0.04f) {
            sag_scale = 0.04f;
        }

        float ws0 = waveshape_superstar(x0, k_drive, sag_scale);
        float ws1 = waveshape_superstar(x0 + dx, k_drive, sag_scale);
        float ws2 = waveshape_superstar(x0 + 2.0f * dx, k_drive, sag_scale);
        float ws3 = waveshape_superstar(x0 + 3.0f * dx, k_drive, sag_scale);

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = ws0;
        s_aa_buf[2] = ws1;
        s_aa_buf[1] = ws2;
        s_aa_buf[0] = ws3;

        float aa_out = 0.0f;
        for (int k = 39; k >= 0; k--) {
            aa_out += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }

        s_os_x_prev = s_os_x_cur;

        float out = aa_out * 130.0f;
        data[i] = out;
        data[i + 1] = out;
    }
}
