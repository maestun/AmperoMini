/*
 * Decompiled Ampero Mini DSP Effect: Baseman Bright (internal: BasemanBright)
 * Primary slot: AMP[10] (16612 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Baseman_Bright_init @ 0x00031889, Baseman_Bright_process @ 0x00031BA1
 *
 * Knobs (6):
 *   knob[0] = Volume   (0..255 -> pow2[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow1_5[knob[1]], direct update)
 *   knob[2] = Output   (0..255 -> knob[2] * d255, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> s_pow3_5[knob[3]], direct update)
 *   knob[4] = Middle   (0..255 -> knob[4] * d255, slewed +-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> knob[5] * d255, slewed +-0.0001/sample)
 *
 * Architecture (Fender '59 Bassman Bright Channel model):
 *   Mono-in (L) -> *1.1 -> 2 cascaded fixed preamp biquads (+36.7 dB)
 *   -> Bright-cap Volume biquad (selected via s_bright_switch = 1.0f; Normal
 *      1st-order HPF path retained in binary)
 *   -> 3rd-order Bass/Middle/Treble FMV Tone Stack IIR
 *   -> 2nd-order 10 ms Envelope Follower LPF on |y_tone|
 *   -> 4x linear-interpolated oversampled envelope-modulated exponential diode
 *      soft clipper (+/-0.15 * (1 - exp(-k*|u|)) * comp_gain, k = 1.4 + 2*env,
 *      comp_gain = max(0.1, 1 / (1 + 3*k))) + 40-tap anti-aliasing FIR (4x15k)
 *   -> RBJ Peaking EQ Presence biquad (f0 ~ 18.68 kHz, Q = 0.6, 0..+22.7 dB)
 *   -> *160.0 * Output -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Embedded RODATA Lookup Table (PLUGIN+0x3974 @ 0x00033974)
 * 256-entry x^3.5 taper rounded to 5 decimal places, used for knob[3] (Bass).
 * ============================================================================ */

static const float s_pow3_5[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    9.9999997e-06f, 9.9999997e-06f, 9.9999997e-06f, 1.9999999e-05f, 1.9999999e-05f, 2.9999999e-05f, 3.9999999e-05f, 4.9999999e-05f,
    5.9999998e-05f, 7.9999998e-05f, 9.0000001e-05f, 0.00011f, 0.00014f, 0.00016f, 0.00019000001f, 0.00022f,
    0.00026f, 0.00030000001f, 0.00034f, 0.00039f, 0.00044f, 0.00050000002f, 0.00056000001f, 0.00063000002f,
    0.00069999998f, 0.00078f, 0.00086999999f, 0.00095999998f, 0.00106f, 0.00116f, 0.00128f, 0.0014f,
    0.00153f, 0.00167f, 0.00181f, 0.0019700001f, 0.0021299999f, 0.0023099999f, 0.0024900001f, 0.00269f,
    0.0028899999f, 0.0031099999f, 0.0033400001f, 0.00358f, 0.0038300001f, 0.0040899999f, 0.0043700002f, 0.0046600001f,
    0.00496f, 0.0052800002f, 0.0056099999f, 0.0059600002f, 0.0063200002f, 0.0066999998f, 0.00709f, 0.0074999998f,
    0.0079199998f, 0.0083600003f, 0.0088200001f, 0.0093f, 0.0097899996f, 0.01031f, 0.01084f, 0.01139f,
    0.01196f, 0.01255f, 0.01316f, 0.0138f, 0.01445f, 0.01513f, 0.015830001f, 0.016550001f,
    0.0173f, 0.018060001f, 0.018859999f, 0.01967f, 0.02052f, 0.02138f, 0.02228f, 0.0232f,
    0.02414f, 0.025119999f, 0.02612f, 0.02715f, 0.028209999f, 0.029300001f, 0.030409999f, 0.03156f,
    0.032740001f, 0.033950001f, 0.035190001f, 0.036460001f, 0.037769999f, 0.039110001f, 0.040479999f, 0.04188f,
    0.04332f, 0.044799998f, 0.04631f, 0.04786f, 0.04944f, 0.051059999f, 0.052719999f, 0.054420002f,
    0.056150001f, 0.05793f, 0.059739999f, 0.0616f, 0.063490003f, 0.06543f, 0.06741f, 0.069430001f,
    0.071489997f, 0.073600002f, 0.075750001f, 0.077940002f, 0.080179997f, 0.08247f, 0.084799998f, 0.087180004f,
    0.089610003f, 0.092079997f, 0.094599999f, 0.097180001f, 0.099799998f, 0.10247f, 0.10519f, 0.10796f,
    0.11079f, 0.11367f, 0.1166f, 0.11958f, 0.12262f, 0.12571f, 0.12886f, 0.13206001f,
    0.13533001f, 0.13864f, 0.14202f, 0.14545f, 0.14894f, 0.1525f, 0.15611f, 0.15978f,
    0.16351999f, 0.16731f, 0.17117f, 0.17509f, 0.17907999f, 0.18313f, 0.18724f, 0.19143f,
    0.19566999f, 0.19999f, 0.20437001f, 0.20882f, 0.21334f, 0.21792001f, 0.22258f, 0.22731f,
    0.23210999f, 0.23698001f, 0.24191999f, 0.24694f, 0.25202999f, 0.2572f, 0.26244f, 0.26776001f,
    0.27315f, 0.27862f, 0.28417f, 0.28979999f, 0.29550001f, 0.30129001f, 0.30715999f, 0.31310001f,
    0.31913f, 0.32523999f, 0.33144f, 0.33772001f, 0.34408f, 0.35053f, 0.35705999f, 0.36368999f,
    0.37039f, 0.37718999f, 0.38407001f, 0.39105001f, 0.39811f, 0.40527001f, 0.41251001f, 0.41984999f,
    0.42728001f, 0.43481001f, 0.44242001f, 0.45014f, 0.45795f, 0.46585f, 0.47385001f, 0.48195001f,
    0.49015f, 0.49845001f, 0.50685f, 0.51533997f, 0.52394003f, 0.53264999f, 0.54145002f, 0.55036002f,
    0.55936998f, 0.56848001f, 0.57770997f, 0.58702999f, 0.59647f, 0.60601002f, 0.61567003f, 0.62542999f,
    0.63529998f, 0.64528f, 0.65537f, 0.66557997f, 0.67589998f, 0.68633002f, 0.69687998f, 0.70753998f,
    0.71832001f, 0.72921002f, 0.74023002f, 0.75136f, 0.76261002f, 0.77398002f, 0.78547001f, 0.79707998f,
    0.80881f, 0.82067001f, 0.83265001f, 0.84476f, 0.85698998f, 0.86934f, 0.88182002f, 0.89442998f,
    0.90717f, 0.92004001f, 0.93304002f, 0.94616997f, 0.95942998f, 0.97281998f, 0.98633999f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 544 bytes)
 * ============================================================================ */

/* 4x oversampler input history (AMP_RAM+0x000..+0x004) */
static float s_os_x_cur;          /* +0x000 */
static float s_os_x_prev;         /* +0x004 */

/* Smoothed and target parameters (AMP_RAM+0x008..+0x038) */
static float s_vol_target;        /* +0x008 */
static float s_vol_cur;           /* +0x00C */
static float s_bass_target;       /* +0x010 */
static float s_bass_cur;          /* +0x014 */
static float s_mid_target;        /* +0x018 */
static float s_mid_cur;           /* +0x01C */
static float s_treble_target;     /* +0x020 */
static float s_treble_cur;        /* +0x024 */
static float s_pres_target;       /* +0x028 */
static float s_pres_cur;          /* +0x02C */
static float s_out_target;        /* +0x030 */
static float s_out_cur;           /* +0x034 */
static float s_bright_switch;     /* +0x038 (hardcoded 1.0f in BasemanBright) */

/* Fixed preamp feedback coefficients & Volume/Envelope coefficients (AMP_RAM+0x03C..+0x070) */
static float s_pre1_a[2];         /* +0x03C..+0x040: { -1.304119f, 0.3044809f } */
static float s_pre2_a[2];         /* +0x044..+0x048: {  0.3822168f, 7.03e-05f } */
static float s_norm_vol_b[2];     /* +0x04C..+0x050 (Normal channel 1st-order vol) */
static float s_norm_vol_a[2];     /* +0x054..+0x058: { 1.0f, -0.9988669f } */
static float s_norm_vol_x[2];     /* +0x05C..+0x060 */
static float s_norm_vol_y[2];     /* +0x064..+0x068 */
static float s_env_a[2];          /* +0x06C..+0x070: { -2*p, p*p } */

/* Stage 1: Fixed Preamp Biquad 1 (AMP_RAM+0x074..+0x094) */
static float s_pre1_b[3];         /* +0x074..+0x07C: { 6.685557f, -8.514306f, 1.830792f } */
static float s_pre1_x[3];         /* +0x080..+0x088 */
static float s_pre1_y[3];         /* +0x08C..+0x094 */

/* Stage 2: Fixed Preamp Biquad 2 (AMP_RAM+0x098..+0x0B8) */
static float s_pre2_b[3];         /* +0x098..+0x0A0: { 8.514306f, 3.825159f, 7.94e-05f } */
static float s_pre2_x[3];         /* +0x0A4..+0x0AC */
static float s_pre2_y[3];         /* +0x0B0..+0x0B8 */

/* Stage 3: Bright-Channel Volume Biquad (unnormalized) (AMP_RAM+0x0BC..+0x0E8) */
static float s_bright_vol_b[3];   /* +0x0BC..+0x0C4 */
static float s_bright_vol_a[3];   /* +0x0C8..+0x0D0 */
static float s_bright_vol_x[3];   /* +0x0D4..+0x0DC */
static float s_bright_vol_y[3];   /* +0x0E0..+0x0E8 */

/* Stage 4: 3rd-order FMV Tone Stack IIR (unnormalized) (AMP_RAM+0x0EC..+0x128) */
static float s_tone_b[4];         /* +0x0EC..+0x0F8 */
static float s_tone_a[4];         /* +0x0FC..+0x108 */
static float s_tone_x[4];         /* +0x10C..+0x118 */
static float s_tone_y[4];         /* +0x11C..+0x128 */

/* Stage 7: Presence Peaking EQ Biquad (unnormalized) (AMP_RAM+0x12C..+0x158) */
static float s_pres_b[3];         /* +0x12C..+0x134 */
static float s_pres_a[3];         /* +0x138..+0x140 */
static float s_pres_x[3];         /* +0x144..+0x14C */
static float s_pres_y[3];         /* +0x150..+0x158 */

/* Stage 5: 2nd-order Envelope Follower LPF (AMP_RAM+0x15C..+0x17C) */
static float s_env_b[3];          /* +0x15C..+0x164: { (1-p)^2, 0.0f, 0.0f } */
static float s_env_x[3];          /* +0x168..+0x170 */
static float s_env_y[3];          /* +0x174..+0x17C */

/* Stage 6: 40-tap anti-aliasing FIR delay line (AMP_RAM+0x180..+0x21C) */
static float s_aa_buf[40];        /* +0x180 (160 bytes) */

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

static void update_vol_filters(float vol)
{
    float v2 = vol * vol;

    /* Normal-channel 1st-order volume filter */
    s_norm_vol_b[0] =  0.9994334f * vol;
    s_norm_vol_b[1] = -0.9994334f * vol;
    s_norm_vol_a[0] =  1.0f;
    s_norm_vol_a[1] = -0.9988669f;

    /* Bright-channel 2nd-order bright-cap volume biquad */
    s_bright_vol_b[0] = v2 - 1.113379f * vol;
    s_bright_vol_b[1] = -2.0f * v2 + 2.0f * vol;
    s_bright_vol_b[2] = v2 - 0.8866213f * vol;

    s_bright_vol_a[0] = (v2 - 0.9994331f * vol) - 0.1140099f;
    s_bright_vol_a[1] = (-2.0f * v2 + 2.0f * vol) - 0.0001285473f;
    s_bright_vol_a[2] = (v2 - 1.000567f * vol) + 0.1138813f;
}

/* Recomputes 3rd-order FMV Tone Stack IIR coefficients (sub_000323C4) */
static void update_tone_stack(void)
{
    float b = s_bass_cur;
    float m = s_mid_cur;
    float t = s_treble_cur;
    float m2 = m * m;
    float bm = b * m;
    float mt = m * t;
    float bt = b * t;

    s_tone_b[0] =  0.0004129397f + 0.02613953f * t + 0.01600963f * m - 0.025f * mt
                   - 0.01571064f * m2 + 0.01651759f * b + bt + 0.6284257f * bm;
    s_tone_b[1] = -0.0003199725f - 0.07612805f * t - 0.04323924f * m + 0.075f * mt
                   + 0.04303207f * m2 - 0.0127989f * b - 3.0f * bt - 1.721283f * bm;
    s_tone_b[2] = -0.0004129397f + 0.07386047f * t + 0.03863323f * m - 0.075f * mt
                   - 0.03893222f * m2 - 0.01651759f * b + 3.0f * bt + 1.557289f * bm;
    s_tone_b[3] =  0.0003199725f - 0.02387195f * t - 0.01140362f * m + 0.025f * mt
                   + 0.01161079f * m2 + 0.0127989f * b - bt - 0.4644315f * bm;

    s_tone_a[0] =  0.03129433f - 0.01352552f * m - 0.01571064f * m2
                   + 1.197923f * b + 0.6284257f * bm;
    s_tone_a[1] = -0.08077437f + 0.03629591f * m + 0.04303207f * m2
                   - 3.194205f * b - 1.721283f * bm;
    s_tone_a[2] =  0.06870983f - 0.03183162f * m - 0.03893222f * m2
                   + 2.802077f * b + 1.557289f * bm;
    s_tone_a[3] = -0.01922147f + 0.009061233f * m + 0.01161079f * m2
                   - 0.8057952f * b - 0.4644315f * bm;
}

/* Recomputes RBJ Peaking EQ Presence biquad (sub_00032610) */
static void update_presence_bq(void)
{
    const float w0 = 2.661164f; /* 2 * pi * 18678 Hz / 44100 Hz */
    float amp = powf(10.0f, (s_pres_cur * 22.7f) / 40.0f);
    float alpha = sinf(w0) / 1.2f; /* Q = 0.6 -> 2*Q = 1.2 */
    float b1 = -2.0f * cosf(w0);

    s_pres_b[0] = 1.0f + alpha * amp;
    s_pres_b[1] = b1;
    s_pres_b[2] = 1.0f - alpha * amp;

    s_pres_a[0] = 1.0f + alpha / amp;
    s_pres_a[1] = b1;
    s_pres_a[2] = 1.0f - alpha / amp;
}

static float clip_dynamic_exp(float u, float k, float comp_gain)
{
    float y;
    if (u > 0.0f) {
        y = (1.0f - expf(-k * u)) * 0.15f;
    } else {
        y = (1.0f - expf(k * u)) * (-0.15f);
    }
    return y * comp_gain;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Baseman_Bright_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = pow2[knob[0]];
    s_pres_cur   = pow1_5[knob[1]];
    s_out_cur    = (float)knob[2] * d255;
    s_bass_cur   = s_pow3_5[knob[3]];
    s_mid_cur    = (float)knob[4] * d255;
    s_treble_cur = (float)knob[5] * d255;

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    /* Clear all filter state histories and 40-tap FIR delay line */
    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_norm_vol_x, 0, sizeof(s_norm_vol_x));
    memset(s_norm_vol_y, 0, sizeof(s_norm_vol_y));
    memset(s_bright_vol_x, 0, sizeof(s_bright_vol_x));
    memset(s_bright_vol_y, 0, sizeof(s_bright_vol_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
    memset(s_env_x, 0, sizeof(s_env_x));
    memset(s_env_y, 0, sizeof(s_env_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Stage 1: Fixed Preamp Biquad 1 */
    s_pre1_b[0] =  6.685557f;
    s_pre1_b[1] = -8.514306f;
    s_pre1_b[2] =  1.830792f;
    s_pre1_a[0] = -1.304119f;
    s_pre1_a[1] =  0.3044809f;

    /* Stage 2: Fixed Preamp Biquad 2 */
    s_pre2_b[0] =  8.514306f;
    s_pre2_b[1] =  3.825159f;
    s_pre2_b[2] =  7.94e-05f;
    s_pre2_a[0] =  0.3822168f;
    s_pre2_a[1] =  7.03e-05f;

    /* Stage 3: Normal & Bright-Channel Volume Filters */
    update_vol_filters(s_vol_cur);

    /* Stage 4: 3rd-order FMV Tone Stack */
    update_tone_stack();

    /* Stage 7: Presence Peaking EQ */
    update_presence_bq();

    /* Stage 5: 2nd-order critically damped 10 ms Envelope Follower LPF */
    float p = (float)exp(-log(9.0) / 441.0);
    s_env_b[0] = (1.0f - p) * (1.0f - p);
    s_env_b[1] = 0.0f;
    s_env_b[2] = 0.0f;
    s_env_a[0] = -2.0f * p;
    s_env_a[1] = p * p;
}

void Baseman_Bright_process(float *data,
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
    s_out_target    = (float)knob[2] * d255;
    s_bass_target   = s_pow3_5[knob[3]];
    s_mid_target    = (float)knob[4] * d255;
    s_treble_target = (float)knob[5] * d255;
    s_bright_switch = 1.0f;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Per-sample linear parameter smoothing (0.0001/sample), active even in bypass */
        s_vol_cur    = ramp_param(s_vol_cur,    s_vol_target,    0.0001f);
        s_out_cur    = ramp_param(s_out_cur,    s_out_target,    0.0001f);
        s_mid_cur    = ramp_param(s_mid_cur,    s_mid_target,    0.0001f);
        s_treble_cur = ramp_param(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_vol_cur != s_vol_target) {
            update_vol_filters(s_vol_cur);
        }
        if (s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target ||
            s_treble_cur != s_treble_target) {
            s_bass_cur = s_bass_target;
            update_tone_stack();
        }
        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            update_presence_bq();
        }

        /* Stage 1: Input gain (*1.1) + Fixed Preamp Biquad 1 (a0 = 1) */
        float x0 = x_in * 1.1f;
        s_pre1_x[0] = x0;
        float y_p1 = s_pre1_b[0] * x0
                     + s_pre1_b[1] * s_pre1_x[1]
                     + s_pre1_b[2] * s_pre1_x[2]
                     - s_pre1_a[0] * s_pre1_y[1]
                     - s_pre1_a[1] * s_pre1_y[2];
        s_pre1_y[0] = y_p1;
        s_pre1_x[2] = s_pre1_x[1];
        s_pre1_x[1] = x0;
        s_pre1_y[2] = s_pre1_y[1];
        s_pre1_y[1] = y_p1;

        /* Stage 2: Fixed Preamp Biquad 2 (a0 = 1) */
        s_pre2_x[0] = y_p1;
        float y_p2 = s_pre2_b[0] * y_p1
                     + s_pre2_b[1] * s_pre2_x[1]
                     + s_pre2_b[2] * s_pre2_x[2]
                     - s_pre2_a[0] * s_pre2_y[1]
                     - s_pre2_a[1] * s_pre2_y[2];
        s_pre2_y[0] = y_p2;
        s_pre2_x[2] = s_pre2_x[1];
        s_pre2_x[1] = y_p1;
        s_pre2_y[2] = s_pre2_y[1];
        s_pre2_y[1] = y_p2;

        /* Stage 3: Channel Volume Filter (Bright 2nd-order vs Normal 1st-order) */
        float y_vol;
        if (s_bright_switch < 0.5f) {
            s_norm_vol_x[0] = y_p2;
            y_vol = (s_norm_vol_b[0] * y_p2
                     + s_norm_vol_b[1] * s_norm_vol_x[1]
                     - s_norm_vol_a[1] * s_norm_vol_y[1]) / s_norm_vol_a[0];
            s_norm_vol_y[0] = y_vol;
            s_norm_vol_x[1] = y_p2;
            s_norm_vol_y[1] = y_vol;
        } else {
            s_bright_vol_x[0] = y_p2;
            y_vol = (s_bright_vol_b[0] * y_p2
                     + s_bright_vol_b[1] * s_bright_vol_x[1]
                     + s_bright_vol_b[2] * s_bright_vol_x[2]
                     - s_bright_vol_a[1] * s_bright_vol_y[1]
                     - s_bright_vol_a[2] * s_bright_vol_y[2]) / s_bright_vol_a[0];
            s_bright_vol_y[0] = y_vol;
            s_bright_vol_x[2] = s_bright_vol_x[1];
            s_bright_vol_x[1] = y_p2;
            s_bright_vol_y[2] = s_bright_vol_y[1];
            s_bright_vol_y[1] = y_vol;
        }

        /* Stage 4: 3rd-order FMV Tone Stack IIR (unnormalized) */
        s_tone_x[0] = y_vol;
        float y_tone = (s_tone_b[0] * y_vol
                        + s_tone_b[1] * s_tone_x[1]
                        + s_tone_b[2] * s_tone_x[2]
                        + s_tone_b[3] * s_tone_x[3]
                        - s_tone_a[1] * s_tone_y[1]
                        - s_tone_a[2] * s_tone_y[2]
                        - s_tone_a[3] * s_tone_y[3]) / s_tone_a[0];
        s_tone_y[0] = y_tone;
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = y_vol;
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = y_tone;

        /* Stage 5: 2nd-order Envelope Follower LPF on |y_tone| */
        float env_in = fabsf(y_tone);
        s_env_x[0] = env_in;
        float env = s_env_b[0] * env_in
                    + s_env_b[1] * s_env_x[1]
                    + s_env_b[2] * s_env_x[2]
                    - s_env_a[0] * s_env_y[1]
                    - s_env_a[1] * s_env_y[2];
        s_env_y[0] = env;
        s_env_x[2] = s_env_x[1];
        s_env_x[1] = env_in;
        s_env_y[2] = s_env_y[1];
        s_env_y[1] = env;

        /* Stage 6: 4x linear-interpolated oversampling + envelope-modulated clipper + 40-tap AA FIR */
        s_os_x_cur = y_tone;
        float x_prev = s_os_x_prev;
        float dx = (y_tone - x_prev) / 3.0f;
        float u0 = x_prev;
        float u1 = x_prev + dx;
        float u2 = x_prev + dx * 2.0f;
        float u3 = x_prev + dx * 3.0f;

        float k = 1.4f + env * 2.0f;
        float comp_gain = 1.0f / (1.0f + k * 3.0f);
        if (comp_gain < 0.1f) {
            comp_gain = 0.1f;
        }

        float c0 = clip_dynamic_exp(u0, k, comp_gain);
        float c1 = clip_dynamic_exp(u1, k, comp_gain);
        float c2 = clip_dynamic_exp(u2, k, comp_gain);
        float c3 = clip_dynamic_exp(u3, k, comp_gain);

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float dec = 0.0f;
        for (int n = 39; n >= 0; n--) {
            dec += coeffAntiAliasing4x15k[n] * s_aa_buf[n];
        }
        s_os_x_prev = s_os_x_cur;

        /* Stage 7: Presence Peaking EQ Biquad (unnormalized) */
        s_pres_x[0] = dec;
        float y_pres = (s_pres_b[0] * dec
                        + s_pres_b[1] * s_pres_x[1]
                        + s_pres_b[2] * s_pres_x[2]
                        - s_pres_a[1] * s_pres_y[1]
                        - s_pres_a[2] * s_pres_y[2]) / s_pres_a[0];
        s_pres_y[0] = y_pres;
        s_pres_x[2] = s_pres_x[1];
        s_pres_x[1] = dec;
        s_pres_y[2] = s_pres_y[1];
        s_pres_y[1] = y_pres;

        /* Stage 8: Output makeup gain (*160.0) & Output level, dual-mono write */
        float out = y_pres * 160.0f * s_out_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
