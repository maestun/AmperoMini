/*
 * Decompiled Ampero Mini DSP Effect: Baseman Norm (internal: BasemanNorm)
 * Primary slot: AMP[1] (16620 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: None
 * Entry points: Baseman_Norm_init @ 0x00031889, Baseman_Norm_process @ 0x00031BA1
 *
 * Knobs (6):
 *   knob[0] = Volume   (0..255 -> pow2[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow1_5[knob[1]], direct update)
 *   knob[2] = Output   (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> 256-entry pow3_5 LUT @ PLUGIN+0x397C, direct update)
 *   knob[4] = Middle   (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> linear 0..1, slewed +-0.0001/sample)
 *
 * Architecture (Fender '59 Bassman 5F6-A Normal-channel tube amp model):
 *   Mono-in (L) * 1.1 -> Pre-EQ Biquad 1 -> Pre-EQ Biquad 2
 *   -> 1st-order Volume HPF (Normal channel; Bright 2nd-order path disabled)
 *   -> 3rd-order FMV Tone Stack (Bass/Middle/Treble)
 *   -> Envelope Follower (|y3| -> 2nd-order critically damped LPF Biquad 5)
 *   -> 4x Oversampled Env-Modulated Exponential Tube Waveshaper
 *   + 40-tap 15 kHz AA FIR -> Presence Peaking EQ Biquad
 *   -> * 160.0f * Output -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Plugin-Local RODATA Table (Original address in ITCM @ 0x0003397C)
 * ============================================================================ */

/* PLUGIN+0x397C: 256-entry Bass taper LUT (~(i/255)^3.5) */
static const float s_pow3_5_table[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    9.999999747378752e-06f, 9.999999747378752e-06f, 9.999999747378752e-06f, 1.9999999494757503e-05f, 1.9999999494757503e-05f, 2.9999999242136255e-05f, 3.9999998989515007e-05f, 4.999999873689376e-05f,
    5.999999848427251e-05f, 7.999999797903001e-05f, 9.000000136438757e-05f, 0.00011000000085914508f, 0.00014000000373926014f, 0.00015999999595806003f, 0.0001900000061141327f, 0.00022000000171829015f,
    0.00026000000070780516f, 0.0003000000142492354f, 0.00033999999868683517f, 0.00039000000106170774f, 0.0004400000034365803f, 0.0005000000237487257f, 0.0005600000149570405f, 0.0006300000241026282f,
    0.000699999975040555f, 0.0007800000021234155f, 0.0008699999889358878f, 0.0009599999757483602f, 0.0010600000387057662f, 0.0011599999852478504f, 0.0012799999676644802f, 0.00139999995008111f,
    0.0015300000086426735f, 0.0016700000269338489f, 0.0018100000452250242f, 0.001970000099390745f, 0.0021299999207258224f, 0.002309999894350767f, 0.0024900001008063555f, 0.002689999993890524f,
    0.0028899998869746923f, 0.003109999932348728f, 0.0033400000538676977f, 0.0035800000187009573f, 0.0038300000596791506f, 0.004089999943971634f, 0.004370000213384628f, 0.004660000093281269f,
    0.0049600000493228436f, 0.005280000157654285f, 0.005609999876469374f, 0.005960000213235617f, 0.006320000160485506f, 0.0066999997943639755f, 0.007089999970048666f, 0.007499999832361937f,
    0.00791999977082014f, 0.0083600003272295f, 0.008820000104606152f, 0.00930000003427267f, 0.009789999574422836f, 0.01030999980866909f, 0.01083999965339899f, 0.011389999650418758f,
    0.011959999799728394f, 0.012550000101327896f, 0.013159999623894691f, 0.013799999840557575f, 0.014449999667704105f, 0.015130000188946724f, 0.01583000086247921f, 0.01655000075697899f,
    0.01730000041425228f, 0.018060000613331795f, 0.018859999254345894f, 0.019670000299811363f, 0.020519999787211418f, 0.021379999816417694f, 0.022280000150203705f, 0.02319999970495701f,
    0.024140000343322754f, 0.025119999423623085f, 0.026119999587535858f, 0.027149999514222145f, 0.028209999203681946f, 0.02930000051856041f, 0.030409999191761017f, 0.03156000003218651f,
    0.03274000063538551f, 0.03395000100135803f, 0.035190001130104065f, 0.03646000102162361f, 0.037769999355077744f, 0.03911000117659569f, 0.04047999903559685f, 0.04188000038266182f,
    0.04332000017166138f, 0.04479999840259552f, 0.046310000121593475f, 0.047860000282526016f, 0.04944000020623207f, 0.05105999857187271f, 0.052719999104738235f, 0.054420001804828644f,
    0.05615000054240227f, 0.05793000012636185f, 0.05973999947309494f, 0.06159999966621399f, 0.06349000334739685f, 0.06543000042438507f, 0.06740999966859818f, 0.06943000108003616f,
    0.07148999720811844f, 0.07360000163316727f, 0.07575000077486038f, 0.07794000208377838f, 0.08017999678850174f, 0.08246999979019165f, 0.08479999750852585f, 0.0871800035238266f,
    0.08961000293493271f, 0.0920799970626831f, 0.09459999948740005f, 0.09718000143766403f, 0.0997999981045723f, 0.10247000306844711f, 0.10519000142812729f, 0.10796000063419342f,
    0.11078999936580658f, 0.1136699989438057f, 0.11659999936819077f, 0.11958000063896179f, 0.12262000143527985f, 0.12570999562740326f, 0.1288599967956543f, 0.1320600062608719f,
    0.13533000648021698f, 0.13864000141620636f, 0.14202000200748444f, 0.14544999599456787f, 0.14893999695777893f, 0.1525000035762787f, 0.1561100035905838f, 0.15977999567985535f,
    0.1635199934244156f, 0.16730999946594238f, 0.17116999626159668f, 0.1750900000333786f, 0.17907999455928802f, 0.18312999606132507f, 0.18724000453948975f, 0.191430002450943f,
    0.1956699937582016f, 0.19999000430107117f, 0.20437000691890717f, 0.20882000029087067f, 0.21333999931812286f, 0.21792000532150269f, 0.22258000075817108f, 0.22731000185012817f,
    0.23210999369621277f, 0.23698000609874725f, 0.24191999435424805f, 0.2469400018453598f, 0.25202998518943787f, 0.2572000026702881f, 0.2624399960041046f, 0.2677600085735321f,
    0.2731499969959259f, 0.27862000465393066f, 0.284170001745224f, 0.2897999882698059f, 0.2955000102519989f, 0.30129000544548035f, 0.30715999007225037f, 0.31310001015663147f,
    0.319130003452301f, 0.32523998618125916f, 0.3314400017261505f, 0.33772000670433044f, 0.34408000111579895f, 0.3505299985408783f, 0.3570599853992462f, 0.36368998885154724f,
    0.37038999795913696f, 0.3771899938583374f, 0.3840700089931488f, 0.3910500109195709f, 0.3981100022792816f, 0.4052700102329254f, 0.4125100076198578f, 0.4198499917984009f,
    0.4272800087928772f, 0.43481001257896423f, 0.44242000579833984f, 0.45013999938964844f, 0.45794999599456787f, 0.46584999561309814f, 0.4738500118255615f, 0.4819500148296356f,
    0.49015000462532043f, 0.49845001101493835f, 0.506850004196167f, 0.5153399705886841f, 0.5239400267601013f, 0.5326499938964844f, 0.541450023651123f, 0.5503600239753723f,
    0.5593699812889099f, 0.5684800148010254f, 0.577709972858429f, 0.5870299935340881f, 0.5964699983596802f, 0.6060100197792053f, 0.6156700253486633f, 0.6254299879074097f,
    0.6352999806404114f, 0.6452800035476685f, 0.6553699970245361f, 0.6655799746513367f, 0.6758999824523926f, 0.6863300204277039f, 0.6968799829483032f, 0.707539975643158f,
    0.7183200120925903f, 0.7292100191116333f, 0.7402300238609314f, 0.7513599991798401f, 0.7626100182533264f, 0.7739800214767456f, 0.7854700088500977f, 0.7970799803733826f,
    0.8088099956512451f, 0.8206700086593628f, 0.8326500058174133f, 0.844760000705719f, 0.8569899797439575f, 0.8693400025367737f, 0.881820023059845f, 0.8944299817085266f,
    0.9071699976921082f, 0.9200400114059448f, 0.9330400228500366f, 0.9461699724197388f, 0.9594299793243408f, 0.972819983959198f, 0.9863399863243103f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* Oversampling & parameter state (AMP_RAM+0x00..+0x3B) */
static float s_os_x_cur;        /* +0x00 */
static float s_os_x_prev;       /* +0x04 */
static float s_vol_target;      /* +0x08 */
static float s_vol_cur;         /* +0x0C */
static float s_bass_target;     /* +0x10 */
static float s_bass_cur;        /* +0x14 */
static float s_mid_target;      /* +0x18 */
static float s_mid_cur;         /* +0x1C */
static float s_treble_target;   /* +0x20 */
static float s_treble_cur;      /* +0x24 */
static float s_pres_target;     /* +0x28 */
static float s_pres_cur;        /* +0x2C */
static float s_out_target;      /* +0x30 */
static float s_out_cur;         /* +0x34 */
static float s_bright_flag;     /* +0x38 (0.0f in Norm model) */

/* Fixed biquad denominators (AMP_RAM+0x3C..+0x48, +0x6C..+0x70) */
static float s_bq1_a[2];        /* +0x3C..+0x40: { -1.304119f, 0.3044809f } */
static float s_bq2_a[2];        /* +0x44..+0x48: { 0.3822168f, 7.03e-05f } */

/* Stage 3a: Normal-channel Volume 1st-order HPF (AMP_RAM+0x4C..+0x68) */
static float s_vol_f1_b[2];     /* +0x4C..+0x50 */
static float s_vol_f1_a[2];     /* +0x54..+0x58: { 1.0f, -0.9988669f } */
static float s_vol_f1_x[2];     /* +0x5C..+0x60 */
static float s_vol_f1_y[2];     /* +0x64..+0x68 */

/* Envelope follower LPF denominator (AMP_RAM+0x6C..+0x70) */
static float s_env_a[2];        /* +0x6C..+0x70 */

/* Stage 1: Fixed Pre-EQ biquad 1 (AMP_RAM+0x74..+0x94) */
static float s_bq1_b[3];        /* +0x74..+0x7C: { 6.685557f, -8.514306f, 1.830792f } */
static float s_bq1_x[3];        /* +0x80..+0x88 */
static float s_bq1_y[3];        /* +0x8C..+0x94 */

/* Stage 2: Fixed Pre-EQ biquad 2 (AMP_RAM+0x98..+0xB8) */
static float s_bq2_b[3];        /* +0x98..+0xA0: { 8.514306f, 3.825159f, 7.94e-05f } */
static float s_bq2_x[3];        /* +0xA4..+0xAC */
static float s_bq2_y[3];        /* +0xB0..+0xB8 */

/* Stage 3b: Bright-channel Volume biquad (AMP_RAM+0xBC..+0xE8, unused when s_bright_flag < 0.5f) */
static float s_vol_bq_b[3];     /* +0xBC..+0xC4 */
static float s_vol_bq_a[3];     /* +0xC8..+0xD0 */
static float s_vol_bq_x[3];     /* +0xD4..+0xDC */
static float s_vol_bq_y[3];     /* +0xE0..+0xE8 */

/* Stage 4: 3rd-order FMV Tone Stack (AMP_RAM+0xEC..+0x128) */
static float s_tone_b[4];       /* +0xEC..+0xF8 */
static float s_tone_a[4];       /* +0xFC..+0x108 */
static float s_tone_x[4];       /* +0x10C..+0x118 */
static float s_tone_y[4];       /* +0x11C..+0x128 */

/* Stage 7: Presence Peaking EQ biquad (AMP_RAM+0x12C..+0x158) */
static float s_pres_b[3];       /* +0x12C..+0x134 */
static float s_pres_a[3];       /* +0x138..+0x140 */
static float s_pres_x[3];       /* +0x144..+0x14C */
static float s_pres_y[3];       /* +0x150..+0x158 */

/* Stage 5: Envelope follower 2nd-order LPF (AMP_RAM+0x15C..+0x17C) */
static float s_env_b[3];        /* +0x15C..+0x164 */
static float s_env_x[3];        /* +0x168..+0x170 */
static float s_env_y[3];        /* +0x174..+0x17C */

/* Stage 6: 40-tap 15 kHz anti-aliasing FIR delay line (AMP_RAM+0x180..+0x21F) */
static float s_aa_buf[40];      /* +0x180 (160 bytes) */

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

static float biquad_df1(float x0, const float b[3], const float a[2],
                        float x[3], float y[3])
{
    x[0] = x0;
    float y0 = b[0] * x0 + b[1] * x[1] + b[2] * x[2]
               - a[0] * y[1] - a[1] * y[2];
    y[0] = y0;
    x[2] = x[1];
    x[1] = x0;
    y[2] = y[1];
    y[1] = y0;
    return y0;
}

static float biquad_df1_a0(float x0, const float b[3], const float a[3],
                           float x[3], float y[3])
{
    x[0] = x0;
    float num = b[0] * x0 + b[1] * x[1] + b[2] * x[2]
                - a[1] * y[1] - a[2] * y[2];
    float y0 = num / a[0];
    y[0] = y0;
    x[2] = x[1];
    x[1] = x0;
    y[2] = y[1];
    y[1] = y0;
    return y0;
}

static float iir1_df1_a0(float x0, const float b[2], const float a[2],
                         float x[2], float y[2])
{
    x[0] = x0;
    float y0 = (b[0] * x0 + b[1] * x[1] - a[1] * y[1]) / a[0];
    x[1] = x0;
    y[1] = y0;
    return y0;
}

static float iir3_df1_a0(float x0, const float b[4], const float a[4],
                         float x[4], float y[4])
{
    x[0] = x0;
    float num = b[0] * x0 + b[1] * x[1] + b[2] * x[2] + b[3] * x[3]
                - a[1] * y[1] - a[2] * y[2] - a[3] * y[3];
    float y0 = num / a[0];
    x[3] = x[2];
    x[2] = x[1];
    x[1] = x0;
    y[3] = y[2];
    y[2] = y[1];
    y[1] = y0;
    return y0;
}

static void update_volume_filters(float v)
{
    float v2 = v * v;

    /* Normal-channel 1st-order filter */
    s_vol_f1_b[0] = v * 0.9994334f;
    s_vol_f1_b[1] = v * -0.9994334f;
    s_vol_f1_a[0] = 1.0f;
    s_vol_f1_a[1] = -0.9988669f;

    /* Bright-channel 2nd-order filter */
    s_vol_bq_b[0] = v2 - v * 1.113379f;
    s_vol_bq_b[1] = v2 * -2.0f + v * 2.0f;
    s_vol_bq_b[2] = v2 - v * 0.8866213f;

    s_vol_bq_a[0] = v2 - v * 0.9994331f - 0.1140099f;
    s_vol_bq_a[1] = (v2 * -2.0f + v * 2.0f) - 0.0001285473f;
    s_vol_bq_a[2] = v2 - v * 1.000567f + 0.1138813f;
}

/* Recompute 3rd-order FMV Tone Stack coefficients (matches sub_000323CC) */
static void update_tone_stack(float b, float m, float t)
{
    float m2 = m * m;

    s_tone_b[0] = b * 0.01651759f + m * 0.01600963f + t * 0.02613953f
                  + (b * 0.6284257f) * m + b * t - (m * 0.025f) * t
                  - m2 * 0.01571064f + 0.0004129397f;
    s_tone_b[1] = (m * 0.075f) * t - m * 0.04323924f - t * 0.07612805f
                  - (b * 1.721283f) * m - (b * 3.0f) * t - b * 0.0127989f
                  + m2 * 0.04303207f - 0.0003199725f;
    s_tone_b[2] = m * 0.03863323f - b * 0.01651759f + t * 0.07386047f
                  + (b * 1.557289f) * m + (b * 3.0f) * t - (m * 0.075f) * t
                  - m2 * 0.03893222f - 0.0004129397f;
    s_tone_b[3] = b * 0.0127989f - m * 0.01140362f - t * 0.02387195f
                  - (b * 0.4644315f) * m - b * t + (m * 0.025f) * t
                  + m2 * 0.01161079f + 0.0003199725f;

    s_tone_a[0] = b * 1.197923f - m * 0.01352552f
                  + (b * 0.6284257f) * m - m2 * 0.01571064f + 0.03129433f;
    s_tone_a[1] = m * 0.03629591f - b * 3.194205f
                  - (b * 1.721283f) * m + m2 * 0.04303207f - 0.08077437f;
    s_tone_a[2] = b * 2.802077f - m * 0.03183162f
                  + (b * 1.557289f) * m - m2 * 0.03893222f + 0.06870983f;
    s_tone_a[3] = m * 0.009061233f - b * 0.8057952f
                  - (b * 0.4644315f) * m + m2 * 0.01161079f - 0.01922147f;
}

/* Recompute RBJ Presence peaking EQ coefficients (matches sub_00032618) */
static void update_presence_filter(float p)
{
    float A = powf(10.0f, (p * 22.7f) / 40.0f);
    float w0 = 2.661164f;
    float alpha = sinf(w0) / 1.2f;
    float cos_w0 = cosf(w0);

    s_pres_b[0] = 1.0f + alpha * A;
    s_pres_b[1] = cos_w0 * -2.0f;
    s_pres_b[2] = 1.0f - alpha * A;

    s_pres_a[0] = alpha / A + 1.0f;
    s_pres_a[1] = cosf(w0) * -2.0f;
    s_pres_a[2] = 1.0f - alpha / A;
}

static float waveshape_baseman(float u, float k, float norm)
{
    float w;
    if (u > 0.0f) {
        w = (1.0f - expf(-k * u)) * 0.15f;
    } else {
        w = -(0.15f * (1.0f - expf(u * k)));
    }
    return w * norm;
}

static float oversample_4x_baseman(float x_cur, float x_prev, float env)
{
    float k = 1.4f + env * 2.0f;
    float norm = 1.0f / (1.0f + k * 3.0f);
    if (norm < 0.1f) {
        norm = 0.1f;
    }

    float dx = (x_cur - x_prev) / 3.0f;
    float u[4] = { x_prev, x_prev + dx, x_prev + dx * 2.0f, x_prev + dx * 3.0f };
    float c[4];

    c[0] = waveshape_baseman(u[0], k, norm);
    c[1] = waveshape_baseman(u[1], k, norm);
    c[2] = waveshape_baseman(u[2], k, norm);
    c[3] = waveshape_baseman(u[3], k, norm);

    memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
    s_aa_buf[3] = c[0];
    s_aa_buf[2] = c[1];
    s_aa_buf[1] = c[2];
    s_aa_buf[0] = c[3];

    float acc = 0.0f;
    for (int tap = 39; tap >= 0; tap--) {
        acc += coeffAntiAliasing4x15k[tap] * s_aa_buf[tap];
    }
    return acc;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Baseman_Norm_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = pow2[knob[0]];
    s_pres_cur   = pow1_5[knob[1]];
    s_out_cur    = (float)knob[2] * 0.003921569f;
    s_bass_cur   = s_pow3_5_table[knob[3]];
    s_mid_cur    = (float)knob[4] * 0.003921569f;
    s_treble_cur = (float)knob[5] * 0.003921569f;

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    memset(s_bq1_x, 0, sizeof(s_bq1_x));
    memset(s_bq1_y, 0, sizeof(s_bq1_y));
    memset(s_bq2_x, 0, sizeof(s_bq2_x));
    memset(s_bq2_y, 0, sizeof(s_bq2_y));
    memset(s_vol_f1_x, 0, sizeof(s_vol_f1_x));
    memset(s_vol_f1_y, 0, sizeof(s_vol_f1_y));
    memset(s_vol_bq_x, 0, sizeof(s_vol_bq_x));
    memset(s_vol_bq_y, 0, sizeof(s_vol_bq_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
    memset(s_env_x, 0, sizeof(s_env_x));
    memset(s_env_y, 0, sizeof(s_env_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Stage 1: Fixed Pre-EQ Biquad 1 */
    s_bq1_b[0] =  6.685557f;
    s_bq1_b[1] = -8.514306f;
    s_bq1_b[2] =  1.830792f;
    s_bq1_a[0] = -1.304119f;
    s_bq1_a[1] =  0.3044809f;

    /* Stage 2: Fixed Pre-EQ Biquad 2 */
    s_bq2_b[0] =  8.514306f;
    s_bq2_b[1] =  3.825159f;
    s_bq2_b[2] =  7.94e-05f;
    s_bq2_a[0] =  0.3822168f;
    s_bq2_a[1] =  7.03e-05f;

    /* Stage 3: Volume filters */
    update_volume_filters(s_vol_cur);

    /* Stage 4: 3rd-order FMV Tone Stack */
    update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);

    /* Stage 7: Presence Peaking EQ */
    update_presence_filter(s_pres_cur);

    /* Stage 5: Envelope follower 2nd-order LPF */
    {
        float p = (float)exp(-log(9.0) / 441.0);
        float one_m_p = 1.0f - p;
        s_env_b[0] = one_m_p * one_m_p;
        s_env_b[1] = 0.0f;
        s_env_b[2] = 0.0f;
        s_env_a[0] = p * -2.0f;
        s_env_a[1] = p * p;
    }
}

void Baseman_Norm_process(float *data,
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

    s_vol_target    = pow2[knob[0]];
    s_pres_target   = pow1_5[knob[1]];
    s_out_target    = (float)knob[2] * 0.003921569f;
    s_bass_target   = s_pow3_5_table[knob[3]];
    s_mid_target    = (float)knob[4] * 0.003921569f;
    s_treble_target = (float)knob[5] * 0.003921569f;
    s_bright_flag   = 0.0f;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float vol_prev    = s_vol_cur;
        s_vol_cur         = ramp_param(s_vol_cur, s_vol_target, 0.0001f);
        s_out_cur         = ramp_param(s_out_cur, s_out_target, 0.0001f);
        float mid_prev    = s_mid_cur;
        s_mid_cur         = ramp_param(s_mid_cur, s_mid_target, 0.0001f);
        float treble_prev = s_treble_cur;
        s_treble_cur      = ramp_param(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_vol_cur != vol_prev) {
            update_volume_filters(s_vol_cur);
        }

        if (s_bass_cur != s_bass_target ||
            s_mid_cur != mid_prev ||
            s_treble_cur != treble_prev) {
            s_bass_cur = s_bass_target;
            update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);
        }

        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            update_presence_filter(s_pres_cur);
        }

        float x_in = data[i];

        /* Stages 1-2: Fixed Pre-EQ Biquads 1 & 2 */
        float y1 = biquad_df1(x_in * 1.1f, s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);
        float y2 = biquad_df1(y1, s_bq2_b, s_bq2_a, s_bq2_x, s_bq2_y);

        /* Stage 3: Volume filter (Norm 1st-order vs Bright 2nd-order) */
        float y_vol;
        if (s_bright_flag < 0.5f) {
            y_vol = iir1_df1_a0(y2, s_vol_f1_b, s_vol_f1_a, s_vol_f1_x, s_vol_f1_y);
        } else {
            y_vol = biquad_df1_a0(y2, s_vol_bq_b, s_vol_bq_a, s_vol_bq_x, s_vol_bq_y);
        }

        /* Stage 4: 3rd-order FMV Tone Stack */
        float y3 = iir3_df1_a0(y_vol, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Stage 5: Envelope follower on |y3| */
        float env = biquad_df1(fabsf(y3), s_env_b, s_env_a, s_env_x, s_env_y);

        /* Stage 6: 4x oversampled env-modulated waveshaper + 40-tap 15 kHz AA FIR */
        s_os_x_cur = y3;
        float y_aa = oversample_4x_baseman(s_os_x_cur, s_os_x_prev, env);
        s_os_x_prev = s_os_x_cur;

        /* Stage 7: Presence Peaking EQ */
        float y_pres = biquad_df1_a0(y_aa, s_pres_b, s_pres_a, s_pres_x, s_pres_y);

        /* Stage 8: Output scaling, dual-mono write */
        float out = (y_pres * 160.0f) * s_out_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
