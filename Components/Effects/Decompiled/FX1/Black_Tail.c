/*
 * Decompiled Ampero Mini DSP Effect: Black Tail (internal: BlackTail)
 * Primary slot: FX1[28] (8940 bytes) | Also in: FX2_DRV[7]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Black_Tail_init @ 0x00023A85, Black_Tail_process @ 0x00023C01
 *
 * Knobs (3):
 *   knob[0] = Gain   (0..255 -> kGainTaper[knob[0]], immediate lazy coeff update)
 *   knob[1] = Filter (0..255 -> kLogTaper[knob[1]], immediate lazy coeff update)
 *   knob[2] = Volume (0..255 -> kLogTaper[knob[2]], ramped 0.005/frame)
 *
 * Architecture (ProCo RAT-style LM308 op-amp + diode distortion):
 *   Mono-in (L) -> Fixed 3rd-order input pre-filter IIR
 *   -> 4x oversampled op-amp rail hard clipper (±9.0) + 40-tap AA FIR (4x15k)
 *   -> 4x oversampled LM308 slew-rate limiter (±1.133787/step) + 40-tap AA FIR (4x15k)
 *   -> Gain-dependent 3rd-order op-amp gain/EQ IIR
 *   -> 4x oversampled 3rd-order rational diode clipper + 40-tap AA FIR (4x15k)
 *   -> Fixed 20 Hz 2nd-order HPF (numHpf0 / denHpf0)
 *   -> Filter-dependent 1st-order LPF
 *   -> * 0.8 * Volume -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Embedded Lookup Tables (Original plugin RODATA)
 * ============================================================================ */

/* PLUGIN+0x1678 (0x00024E78): Gain taper LUT */
static const float kGainTaper[256] = {
    0.0f, 0.0f, 0.0f, 0.000875999976f, 0.00175299996f, 0.002629f, 0.00350599992f, 0.00438199984f,
    0.00525900023f, 0.00613499992f, 0.00701199984f, 0.00788800046f, 0.00876499992f, 0.00964100007f, 0.0105180005f, 0.0113939997f,
    0.0122710001f, 0.0131470002f, 0.0140239997f, 0.0148999998f, 0.0157769993f, 0.0166529994f, 0.0175299998f, 0.018406f,
    0.0192830004f, 0.0201590005f, 0.0210360009f, 0.0219119992f, 0.0227889996f, 0.0236649998f, 0.0245420001f, 0.0254190005f,
    0.0262950007f, 0.0271719992f, 0.0280479994f, 0.0289249998f, 0.0298009999f, 0.0306780003f, 0.0315550007f, 0.032430999f,
    0.0333079994f, 0.0341849998f, 0.0350620002f, 0.0359390005f, 0.0368160009f, 0.0376930013f, 0.0385700017f, 0.0394469984f,
    0.0403239988f, 0.0412020013f, 0.0420790017f, 0.0429570004f, 0.0438340008f, 0.0447119996f, 0.0455899984f, 0.0464689992f,
    0.0473470017f, 0.0482259989f, 0.0491049998f, 0.0499840006f, 0.0508639999f, 0.0517439991f, 0.0526239984f, 0.0535049997f,
    0.0543860011f, 0.0552680008f, 0.0561500005f, 0.0570329987f, 0.0579160005f, 0.0588000007f, 0.0596849993f, 0.060571f,
    0.0614570007f, 0.0623439997f, 0.0632319972f, 0.0641210005f, 0.0650120005f, 0.0659030005f, 0.0667959973f, 0.0676890016f,
    0.0685850009f, 0.0694819987f, 0.0703800023f, 0.0712800026f, 0.0721819997f, 0.073086001f, 0.073991999f, 0.0749000013f,
    0.0758109987f, 0.0767240003f, 0.0776389986f, 0.0785579979f, 0.0794790015f, 0.0804030001f, 0.0813309997f, 0.0822620019f,
    0.0831959993f, 0.0841350034f, 0.0850770026f, 0.0860240012f, 0.0869750008f, 0.0879309997f, 0.0888919979f, 0.089858003f,
    0.0908299983f, 0.0918070003f, 0.0927909985f, 0.0937810019f, 0.0947770029f, 0.0957800001f, 0.0967909992f, 0.0978100002f,
    0.0988359973f, 0.0998710021f, 0.100915f, 0.101966999f, 0.103030004f, 0.104102999f, 0.105186f, 0.106279999f,
    0.107385002f, 0.108502001f, 0.109632f, 0.110775001f, 0.111931004f, 0.113101996f, 0.114286996f, 0.115488f,
    0.116704002f, 0.117936999f, 0.119186997f, 0.120454997f, 0.121742003f, 0.123048f, 0.124375001f, 0.125722006f,
    0.127091005f, 0.128482997f, 0.129896998f, 0.131337002f, 0.132800996f, 0.134292006f, 0.135809004f, 0.137355f,
    0.138929993f, 0.140534997f, 0.142170995f, 0.143839002f, 0.145540997f, 0.147277996f, 0.149049997f, 0.150859997f,
    0.152706996f, 0.154595003f, 0.156523004f, 0.158493996f, 0.160508007f, 0.162568003f, 0.164674997f, 0.166829005f,
    0.169034004f, 0.171289995f, 0.173598006f, 0.175962001f, 0.178381994f, 0.180859998f, 0.183399007f, 0.185999006f,
    0.188663006f, 0.191393003f, 0.194190994f, 0.197059005f, 0.199998006f, 0.203012004f, 0.206101999f, 0.20927f,
    0.212520003f, 0.215853006f, 0.219271004f, 0.222778007f, 0.226374999f, 0.230065003f, 0.233851999f, 0.237737f,
    0.241723001f, 0.245813996f, 0.25001201f, 0.254319012f, 0.258740008f, 0.263278008f, 0.267933995f, 0.272713006f,
    0.277617991f, 0.282653004f, 0.287820011f, 0.293123007f, 0.298566014f, 0.304152012f, 0.309886009f, 0.31577f,
    0.321810007f, 0.328007996f, 0.334369004f, 0.340896994f, 0.34759599f, 0.354470998f, 0.361526012f, 0.36876601f,
    0.376194f, 0.383816004f, 0.391636014f, 0.399659991f, 0.407891005f, 0.416336f, 0.424998999f, 0.433885992f,
    0.443001986f, 0.452351004f, 0.461941004f, 0.471776009f, 0.481862009f, 0.492204994f, 0.502811015f, 0.513686001f,
    0.524837017f, 0.536267996f, 0.547987998f, 0.560002029f, 0.572317004f, 0.584939003f, 0.597877026f, 0.611136019f,
    0.624723017f, 0.63864702f, 0.652913988f, 0.667531013f, 0.682506979f, 0.697849989f, 0.713566005f, 0.729664981f,
    0.74615401f, 0.763041019f, 0.780335009f, 0.798045993f, 0.816179991f, 0.83474803f, 0.853757977f, 0.873219013f,
    0.893140972f, 0.913532972f, 0.934405029f, 0.955766976f, 0.977629006f, 1.0f, 1.0f, 1.0f
};

/* PLUGIN+0x1A78 (0x00025278) & PLUGIN+0x1E78 (0x00025678): Filter & Volume log taper LUT */
static const float kLogTaper[256] = {
    0.0f, 0.0f, 0.0f, 0.000598000013f, 0.00119500002f, 0.00179300003f, 0.00239000004f, 0.00298799993f,
    0.00358600006f, 0.00418299995f, 0.00478099985f, 0.00537799997f, 0.00597599987f, 0.00657400023f, 0.00717099989f, 0.00776899979f,
    0.00836700015f, 0.00896400027f, 0.0095619997f, 0.0101589998f, 0.0107570002f, 0.0113549996f, 0.0119519997f, 0.0125500001f,
    0.0131470002f, 0.0137449997f, 0.014343f, 0.0149400001f, 0.0155379996f, 0.0161359999f, 0.0167330001f, 0.0173310004f,
    0.0179290008f, 0.0185260009f, 0.0191239994f, 0.0197219998f, 0.0203189999f, 0.0209170002f, 0.0215150006f, 0.0221129991f,
    0.0227109995f, 0.0233089998f, 0.0239070002f, 0.0245050006f, 0.0251030009f, 0.0257009994f, 0.0262989998f, 0.0268970001f,
    0.0274960008f, 0.0280949995f, 0.0286929999f, 0.0292920005f, 0.0298909992f, 0.0304899998f, 0.0310900006f, 0.0316889994f,
    0.0322889984f, 0.0328890011f, 0.0334899984f, 0.0340900011f, 0.0346909985f, 0.0352930017f, 0.035893999f, 0.0364970006f,
    0.0370990001f, 0.037703f, 0.038307f, 0.0389109999f, 0.0395159982f, 0.0401219986f, 0.0407279991f, 0.041336f,
    0.0419440009f, 0.0425530002f, 0.0431639999f, 0.0437749997f, 0.0443879999f, 0.0450010002f, 0.0456169993f, 0.0462329984f,
    0.0468510017f, 0.0474710017f, 0.0480929986f, 0.0487160012f, 0.049341999f, 0.0499689989f, 0.0505990013f, 0.0512310006f,
    0.0518659987f, 0.0525030009f, 0.0531429984f, 0.0537859984f, 0.0544329993f, 0.0550820008f, 0.0557360016f, 0.0563930012f,
    0.0570540018f, 0.0577189997f, 0.0583879985f, 0.0590620004f, 0.0597410016f, 0.0604260005f, 0.0611150004f, 0.0618110001f,
    0.0625120029f, 0.0632190034f, 0.0639339983f, 0.0646549985f, 0.0653830022f, 0.0661190003f, 0.0668630004f, 0.0676150024f,
    0.0683759972f, 0.0691459998f, 0.0699260011f, 0.0707160011f, 0.0715159997f, 0.0723270029f, 0.0731500015f, 0.0739850029f,
    0.0748319998f, 0.075691998f, 0.0765660033f, 0.0774540007f, 0.0783559978f, 0.0792739987f, 0.0802080035f, 0.0811590031f,
    0.0821269974f, 0.0831129998f, 0.0841180012f, 0.0851420015f, 0.0861869976f, 0.0872529969f, 0.0883409977f, 0.0894510001f,
    0.0905859992f, 0.0917449966f, 0.0929289982f, 0.0941400006f, 0.0953779966f, 0.0966449976f, 0.0979409963f, 0.0992679968f,
    0.100626998f, 0.102017999f, 0.103442997f, 0.104904003f, 0.106400996f, 0.107936002f, 0.109509997f, 0.111124001f,
    0.112779997f, 0.114480004f, 0.116223f, 0.118014f, 0.119851001f, 0.121738002f, 0.123676002f, 0.125667006f,
    0.127710998f, 0.129812002f, 0.131971002f, 0.134188995f, 0.136469007f, 0.138812006f, 0.141221002f, 0.143696994f,
    0.146241993f, 0.148859993f, 0.151550993f, 0.154318005f, 0.157164007f, 0.160090998f, 0.163101003f, 0.166196004f,
    0.169379994f, 0.172654003f, 0.176020995f, 0.179484993f, 0.183047995f, 0.186711997f, 0.190479994f, 0.194356993f,
    0.198342994f, 0.202443004f, 0.206660002f, 0.210997f, 0.215458006f, 0.220044002f, 0.224760994f, 0.229611993f,
    0.234599993f, 0.239728004f, 0.245001003f, 0.250423014f, 0.255997002f, 0.261727005f, 0.267616987f, 0.273672014f,
    0.279895991f, 0.286293f, 0.292867988f, 0.299623996f, 0.306567013f, 0.313701004f, 0.321031988f, 0.328563005f,
    0.336300999f, 0.34424901f, 0.352414012f, 0.360799998f, 0.369412988f, 0.37825799f, 0.387340993f, 0.396667987f,
    0.40624401f, 0.416074991f, 0.426167995f, 0.436527997f, 0.447160989f, 0.458074987f, 0.469276011f, 0.480769008f,
    0.492563009f, 0.504662991f, 0.517076015f, 0.529811025f, 0.542873979f, 0.55627197f, 0.570011973f, 0.584104002f,
    0.598553002f, 0.613368988f, 0.62855798f, 0.644129992f, 0.660093009f, 0.676454008f, 0.693224013f, 0.710409999f,
    0.728021026f, 0.746065974f, 0.764554977f, 0.783496976f, 0.80290103f, 0.822777987f, 0.843136013f, 0.863986015f,
    0.885339022f, 0.907203972f, 0.929591f, 0.95251298f, 0.975978971f, 1.0f, 1.0f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* Slew-rate limiter reference & oversampler histories (FX1_RAM+0x00..+0x18) */
static float s_slew_ref;        /* +0x00: stays 0.0f */
static float s_os1_x_cur;       /* +0x04 */
static float s_os1_x_prev;      /* +0x08 */
static float s_os2_x_cur;       /* +0x0C (Stage 2 decimated output) */
static float s_os2_x_prev;      /* +0x10 (Stage 3 previous input) */
static float s_os3_x_cur;       /* +0x14 */
static float s_os3_x_prev;      /* +0x18 */

/* Parameters (FX1_RAM+0x1C..+0x30) */
static float s_gain_target;     /* +0x1C */
static float s_gain_cur;        /* +0x20 */
static float s_filter_target;   /* +0x24 */
static float s_filter_cur;      /* +0x28 */
static float s_vol_target;      /* +0x2C */
static float s_vol_cur;         /* +0x30 */

/* Stage 7: Filter-dependent 1st-order LPF (FX1_RAM+0x34..+0x50) */
static float s_filter_b[2];     /* +0x34..+0x38: { 0.03435718f, 0.03435718f } */
static float s_filter_a[2];     /* +0x3C..+0x40 */
static float s_filter_x[2];     /* +0x44..+0x48 */
static float s_filter_y[2];     /* +0x4C..+0x50 */

/* Stage 1: Fixed 3rd-order pre-filter IIR (unnormalized) (FX1_RAM+0x54..+0x90) */
static float s_pre_b[4];        /* +0x54..+0x60 */
static float s_pre_a[4];        /* +0x64..+0x70 */
static float s_pre_x[4];        /* +0x74..+0x80 */
static float s_pre_y[4];        /* +0x84..+0x90 */

/* Stage 4: Gain-dependent 3rd-order op-amp IIR (unnormalized) (FX1_RAM+0x94..+0xD0) */
static float s_gain_b[4];       /* +0x94..+0xA0 */
static float s_gain_a[4];       /* +0xA4..+0xB0 */
static float s_gain_x[4];       /* +0xB4..+0xC0 */
static float s_gain_y[4];       /* +0xC4..+0xD0 */

/* Stage 6: Fixed 20 Hz 2nd-order HPF (numHpf0 / denHpf0) (FX1_RAM+0xD4..+0xE8) */
static float s_hpf_x[3];        /* +0xD4..+0xDC */
static float s_hpf_y[3];        /* +0xE0..+0xE8 */

/* 40-tap anti-aliasing FIR delay lines (FX1_RAM+0xEC..+0x2C8) */
static float s_aa3_buf[40];     /* +0x0EC (Stage 5 diode clipper) */
static float s_aa2_buf[40];     /* +0x18C (Stage 3 slew-rate limiter) */
static float s_aa1_buf[40];     /* +0x22C (Stage 2 op-amp rail clipper) */

/* ============================================================================
 * Internal DSP Helpers
 * ============================================================================ */

static float ramp_param(float cur, float target, float step)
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

static void update_gain_iir(float gain_param)
{
    float g_raw = gain_param * 0.9999f;
    float g2    = g_raw * g_raw;
    float g     = (g_raw < 0.01f) ? 0.01f : g_raw;

    s_gain_b[0] = (float)(((double)(g * 35.80437f) + 0.8924363) * (double)g);
    s_gain_b[1] = (1.010285f - g * 30.08755f) * g;
    s_gain_b[2] = (float)(((double)(g * (-35.80437f)) - 0.6567398) * (double)g);
    s_gain_b[3] = (float)(((double)(g * 30.08755f) - 0.774588) * (double)g);

    s_gain_a[0] = g2 + g * 0.04869312f + 0.0005630513f;
    s_gain_a[1] = g2 * (-3.0f) - g * 0.0447584f + 0.0006374035f;
    s_gain_a[2] = g2 * 3.0f - g * 0.04869312f - 0.0004143469f;
    s_gain_a[3] = g * 0.0447584f - g2 - 0.0004886991f;
}

static void update_filter_lpf(float filter)
{
    s_filter_b[0] = 0.03435718f;
    s_filter_b[1] = 0.03435718f;
    s_filter_a[0] = filter + 0.05035718f;
    s_filter_a[1] = 0.01835718f - filter;
}

static float iir3_df1_unnorm(float x,
                             const float b[4],
                             const float a[4],
                             float x_hist[4],
                             float y_hist[4])
{
    x_hist[0] = x;
    float y = (b[0] * x
               + b[1] * x_hist[1]
               + b[2] * x_hist[2]
               + b[3] * x_hist[3]
               - a[1] * y_hist[1]
               - a[2] * y_hist[2]
               - a[3] * y_hist[3]) / a[0];
    y_hist[0] = y;
    x_hist[3] = x_hist[2];
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[3] = y_hist[2];
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float clip_rails(float u)
{
    if (u > 9.0f) {
        return 9.0f;
    }
    if (u < -9.0f) {
        return -9.0f;
    }
    return u;
}

static float slew_limit_step(float prev, float target, float max_step)
{
    float diff = target - prev;
    if (fabsf(diff) > max_step) {
        float sgn = (diff < 0.0f) ? -1.0f : 1.0f;
        return prev + sgn * max_step;
    }
    return target;
}

static float clip_diode_rational(float u)
{
    float a   = (u < 0.0f) ? -u : u;
    float a2  = a * a;
    float a3  = a2 * a;
    float sgn = (u < 0.0f) ? -1.0f : 1.0f;
    float num = (0.9465f * a3 - 0.6001f * a2 + 0.3038f * a) * sgn;
    float den = a3 - 0.1612f * a2 - 0.2258f * a + 0.2663f;
    return num / den;
}

static float aa_decimate_4x(float aa_buf[40],
                            float c0,
                            float c1,
                            float c2,
                            float c3)
{
    memmove(&aa_buf[4], &aa_buf[0], 36 * sizeof(float));
    aa_buf[3] = c0;
    aa_buf[2] = c1;
    aa_buf[1] = c2;
    aa_buf[0] = c3;

    float dec = 0.0f;
    for (int k = 39; k >= 0; k--) {
        dec += coeffAntiAliasing4x15k[k] * aa_buf[k];
    }
    return dec;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Black_Tail_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = kGainTaper[knob[0]];
    s_filter_cur = kLogTaper[knob[1]];
    s_vol_cur    = kLogTaper[knob[2]];

    s_slew_ref   = 0.0f;
    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;
    s_os2_x_cur  = 0.0f;
    s_os2_x_prev = 0.0f;
    s_os3_x_cur  = 0.0f;
    s_os3_x_prev = 0.0f;

    memset(s_filter_x, 0, sizeof(s_filter_x));
    memset(s_filter_y, 0, sizeof(s_filter_y));
    memset(s_pre_x, 0, sizeof(s_pre_x));
    memset(s_pre_y, 0, sizeof(s_pre_y));
    memset(s_gain_x, 0, sizeof(s_gain_x));
    memset(s_gain_y, 0, sizeof(s_gain_y));
    memset(s_hpf_x, 0, sizeof(s_hpf_x));
    memset(s_hpf_y, 0, sizeof(s_hpf_y));

    memset(s_aa3_buf, 0, sizeof(s_aa3_buf));
    memset(s_aa2_buf, 0, sizeof(s_aa2_buf));
    memset(s_aa1_buf, 0, sizeof(s_aa1_buf));

    /* Stage 4: Gain-dependent 3rd-order op-amp IIR */
    update_gain_iir(s_gain_cur);

    /* Stage 1: Fixed 3rd-order input pre-filter */
    s_pre_b[0] =  1.500104f;
    s_pre_b[1] = -1.464187f;
    s_pre_b[2] = -1.497839f;
    s_pre_b[3] =  1.461923f;
    s_pre_a[0] =  2.133787f;
    s_pre_a[1] = -3.69378f;
    s_pre_a[2] =  1.457412f;
    s_pre_a[3] =  0.1064256f;

    /* Stage 7: Filter-dependent 1st-order LPF */
    update_filter_lpf(s_filter_cur);
}

void Black_Tail_process(float *data,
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

    s_gain_target   = kGainTaper[knob[0]];
    s_filter_target = kLogTaper[knob[1]];
    s_vol_target    = kLogTaper[knob[2]];

    /* Volume slews once per frame by 0.005 */
    s_vol_cur = ramp_param(s_vol_cur, s_vol_target, 0.005f);

    for (uint16_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            update_gain_iir(s_gain_cur);
        }
        if (s_filter_cur != s_filter_target) {
            s_filter_cur = s_filter_target;
            update_filter_lpf(s_filter_cur);
        }

        /* Stage 1: Fixed 3rd-order input pre-filter */
        float y1 = iir3_df1_unnorm(x_in, s_pre_b, s_pre_a, s_pre_x, s_pre_y);
        s_os1_x_cur = y1;

        /* Stage 2: 4x oversampled op-amp rail clipper (±9.0) + AA FIR */
        float x0_1 = s_os1_x_prev;
        float dx_1 = (s_os1_x_cur - x0_1) / 3.0f;
        float dec1 = aa_decimate_4x(s_aa1_buf,
                                    clip_rails(x0_1),
                                    clip_rails(x0_1 + dx_1),
                                    clip_rails(x0_1 + dx_1 * 2.0f),
                                    clip_rails(x0_1 + dx_1 * 3.0f));
        s_os1_x_prev = y1;
        s_os2_x_cur  = dec1;

        /* Stage 3: 4x oversampled LM308 slew-rate limiter (±1.133787/step) + AA FIR */
        float x0_2 = s_os2_x_prev;
        float dx_2 = (dec1 - x0_2) / 3.0f;
        float sl0  = slew_limit_step(s_slew_ref, x0_2,              1.133787f);
        float sl1  = slew_limit_step(sl0,        x0_2 + dx_2,       1.133787f);
        float sl2  = slew_limit_step(sl1,        x0_2 + dx_2 * 2.0f, 1.133787f);
        float sl3  = slew_limit_step(sl2,        x0_2 + dx_2 * 3.0f, 1.133787f);
        float dec2 = aa_decimate_4x(s_aa2_buf, sl0, sl1, sl2, sl3);
        s_os2_x_prev = dec1;

        /* Stage 4: Gain-dependent 3rd-order op-amp IIR */
        float y4 = iir3_df1_unnorm(dec2, s_gain_b, s_gain_a, s_gain_x, s_gain_y);
        s_os3_x_cur = y4;

        /* Stage 5: 4x oversampled 3rd-order rational diode clipper + AA FIR */
        float x0_3 = s_os3_x_prev;
        float dx_3 = (y4 - x0_3) / 3.0f;
        float dec3 = aa_decimate_4x(s_aa3_buf,
                                    clip_diode_rational(x0_3),
                                    clip_diode_rational(x0_3 + dx_3),
                                    clip_diode_rational(x0_3 + dx_3 * 2.0f),
                                    clip_diode_rational(x0_3 + dx_3 * 3.0f));
        s_os3_x_prev = y4;

        /* Stage 6: Fixed 20 Hz 2nd-order Butterworth HPF (numHpf0 / denHpf0) */
        s_hpf_x[0] = dec3;
        float y6 = numHpf0[0] * dec3
                   + numHpf0[1] * s_hpf_x[1]
                   + numHpf0[2] * s_hpf_x[2]
                   - denHpf0[0] * s_hpf_y[1]
                   - denHpf0[1] * s_hpf_y[2];
        s_hpf_y[0] = y6;
        s_hpf_x[2] = s_hpf_x[1];
        s_hpf_x[1] = dec3;
        s_hpf_y[2] = s_hpf_y[1];
        s_hpf_y[1] = y6;

        /* Stage 7: Filter-dependent 1st-order LPF */
        s_filter_x[0] = y6;
        float y7 = (s_filter_b[0] * y6
                    + s_filter_b[1] * s_filter_x[1]
                    - s_filter_a[1] * s_filter_y[1]) / s_filter_a[0];
        s_filter_y[0] = y7;
        s_filter_x[1] = y6;
        s_filter_y[1] = y7;

        /* Stage 8: Output Volume (* 0.8) & dual-mono write */
        float out = y7 * s_vol_cur * 0.8f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
