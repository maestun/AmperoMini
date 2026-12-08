/*
 * Satisfaction (internal: Satisfaction)
 * Primary slot: FX3_MOD[24]  (size: 5744 bytes)
 * ITCM base: 0x00040400  init: 0x000409C1  process: 0x00040B19
 * DTCM base: 0x2001E000
 *
 * Mono-to-dual-mono tape/analog saturation overdrive:
 *   Input shaping biquad -> 4x linear upsampling ->
 *   symmetric exponential soft-clipper sgn(x)*(1 - (1 - drive*|x|/1024)^1024) ->
 *   40-tap 4x anti-aliasing FIR decimation (coeffAntiAliasing4x15k) ->
 *   post-emphasis biquad -> variable 2-10 kHz 2nd-order Butterworth High Cut ->
 *   wet/dry Mix and Output level (+6 dB).
 */

#include "../decompiled_effect_common.h"

#define SATISFACTION_PARAM_SMOOTH 0.0001f
#define SATISFACTION_AA_TAPS      40
#define SATISFACTION_EXP_INV_N    0.0009765625f /* 1 / 1024 */

/* Custom High-Cut mapping table (PLUGIN+0x1208, 256 entries) */
static const float s_high_cut_table[256] = {
    0.0f, 0.0f, 0.0f, 0.190589994f, 0.234640002f, 0.264990002f, 0.288879991f, 0.308880001f,
    0.326240003f, 0.341690004f, 0.355650008f, 0.368440002f, 0.380279988f, 0.391310006f, 0.401650012f, 0.411419988f,
    0.420659989f, 0.429459989f, 0.437860012f, 0.445890009f, 0.453610003f, 0.461019993f, 0.468169987f, 0.475080013f,
    0.481750011f, 0.488220006f, 0.494489998f, 0.500590026f, 0.506510019f, 0.512279987f, 0.51789999f, 0.523379982f,
    0.528729975f, 0.533959985f, 0.53907001f, 0.544070005f, 0.54895997f, 0.553759992f, 0.558459997f, 0.563059986f,
    0.567589998f, 0.572030008f, 0.576390028f, 0.580669999f, 0.584890008f, 0.589030027f, 0.593110025f, 0.597119987f,
    0.601069987f, 0.604960024f, 0.60878998f, 0.612569988f, 0.616299987f, 0.619970024f, 0.623589993f, 0.627160013f,
    0.630689979f, 0.634169996f, 0.637610018f, 0.640999973f, 0.644360006f, 0.647669971f, 0.650940001f, 0.65417999f,
    0.657379985f, 0.660539985f, 0.663670003f, 0.666760027f, 0.669820011f, 0.672850013f, 0.675849974f, 0.678820014f,
    0.68175f, 0.684660017f, 0.687539995f, 0.690389991f, 0.693210006f, 0.696009994f, 0.69878f, 0.70152998f,
    0.704249978f, 0.706950009f, 0.709619999f, 0.712270021f, 0.714890003f, 0.717499971f, 0.720080018f, 0.722639978f,
    0.72517997f, 0.727699995f, 0.730199993f, 0.732680023f, 0.735140026f, 0.737580001f, 0.74000001f, 0.742410004f,
    0.744790018f, 0.747160017f, 0.74950999f, 0.751850009f, 0.754159987f, 0.756460011f, 0.758750021f, 0.761020005f,
    0.76327002f, 0.765510023f, 0.767729998f, 0.769940019f, 0.772130013f, 0.774309993f, 0.776470006f, 0.778620005f,
    0.78075999f, 0.782880008f, 0.784990013f, 0.78707999f, 0.789170027f, 0.791239977f, 0.793299973f, 0.795340002f,
    0.797370017f, 0.799399972f, 0.801410019f, 0.80339998f, 0.80539f, 0.807359993f, 0.809329987f, 0.811280012f,
    0.813220024f, 0.815150023f, 0.817070007f, 0.818979979f, 0.820879996f, 0.82277f, 0.82464999f, 0.826520026f,
    0.828379989f, 0.830229998f, 0.832069993f, 0.833899975f, 0.835720003f, 0.837530017f, 0.839339972f, 0.841130018f,
    0.842920005f, 0.844690025f, 0.846459985f, 0.848219991f, 0.849969983f, 0.851710021f, 0.85345f, 0.855170012f,
    0.856890023f, 0.85860002f, 0.860300004f, 0.861999989f, 0.863680005f, 0.865360022f, 0.867030025f, 0.868700027f,
    0.870350003f, 0.871999979f, 0.873640001f, 0.875280023f, 0.876900017f, 0.878530025f, 0.880140007f, 0.881749988f,
    0.883340001f, 0.884940028f, 0.886520028f, 0.888100028f, 0.889680028f, 0.891240001f, 0.892799973f, 0.894360006f,
    0.895910025f, 0.89744997f, 0.898980021f, 0.900510013f, 0.902040005f, 0.903550029f, 0.905059993f, 0.906570017f,
    0.908070028f, 0.909560025f, 0.911050022f, 0.912530005f, 0.914009988f, 0.915480018f, 0.916949987f, 0.918410003f,
    0.919860005f, 0.921310008f, 0.92276001f, 0.924199998f, 0.925629973f, 0.927060008f, 0.928480029f, 0.929899991f,
    0.931320012f, 0.932730019f, 0.934130013f, 0.935530007f, 0.936919987f, 0.938310027f, 0.939700007f, 0.94107002f,
    0.942449987f, 0.94382f, 0.945190012f, 0.946550012f, 0.947899997f, 0.949249983f, 0.950600028f, 0.95194f,
    0.953279972f, 0.954620004f, 0.955950022f, 0.957270026f, 0.958589971f, 0.959909976f, 0.961220026f, 0.962530017f,
    0.963840008f, 0.965139985f, 0.966430008f, 0.967729986f, 0.969009995f, 0.970300019f, 0.971580029f, 0.972859979f,
    0.974129975f, 0.975399971f, 0.976660013f, 0.977919996f, 0.979179978f, 0.980430007f, 0.981679976f, 0.982930005f,
    0.98417002f, 0.985409975f, 0.98664999f, 0.987879992f, 0.989109993f, 0.990329981f, 0.991550028f, 0.992770016f,
    0.99397999f, 0.995190024f, 0.996399999f, 0.997600019f, 0.99879998f, 1.0f, 1.0f, 1.0f,
};

typedef struct {
    float num[3];
    float den[3];
    float x[3];
    float y[3];
} satisfaction_biquad_t;

/* DTCM state (original hardware base: FX3_MOD_RAM = 0x2001E000) */
static float s_sat_in_cur;                         /* FX3_MOD_RAM+0x00 */
static float s_interp_prev;                        /* FX3_MOD_RAM+0x04 */
static float s_output_target;                      /* FX3_MOD_RAM+0x08 */
static float s_output;                             /* FX3_MOD_RAM+0x0C */
static float s_sat_target;                         /* FX3_MOD_RAM+0x10 */
static float s_sat;                                /* FX3_MOD_RAM+0x14 */
static float s_mix_target;                         /* FX3_MOD_RAM+0x18 */
static float s_mix;                                /* FX3_MOD_RAM+0x1C */
static float s_hicut_target;                       /* FX3_MOD_RAM+0x20 */
static float s_hicut;                              /* FX3_MOD_RAM+0x24 */
static satisfaction_biquad_t s_pre_biquad;         /* FX3_MOD_RAM+0x28 .. 0x57 */
static satisfaction_biquad_t s_post_biquad;        /* FX3_MOD_RAM+0x58 .. 0x87 */
static satisfaction_biquad_t s_hicut_biquad;       /* FX3_MOD_RAM+0x88 .. 0xB7 */
static float s_aa_fir_buf[SATISFACTION_AA_TAPS];   /* FX3_MOD_RAM+0xB8 .. 0x157 */

/* Linearly slews current toward target by step per call */
static float satisfaction_slew(float current, float target, float step)
{
    if (current == target) {
        return target;
    }
    if (target > current) {
        current += step;
        return (current > target) ? target : current;
    }
    current -= step;
    return (current < target) ? target : current;
}

/* sub_00041040: Updates 2nd-order High-Cut low-pass biquad (2..10 kHz) */
static void satisfaction_update_hicut(float hicut_norm)
{
    float fc = 2000.0f + hicut_norm * 8000.0f;
    float s = sinf(fc * 3.141593f / 44100.0f);
    float s2 = s * s;
    float s2_c = s2 * 0.707f;
    float s2_m1 = s2 - 1.0f;
    float denom = s + s2_c + 0.707f;
    float inv_denom = 1.0f / denom;

    float b0 = s2_c * inv_denom;
    float b1 = (2.0f * s2) * 0.707f * inv_denom;

    s_hicut_biquad.num[0] = b0;
    s_hicut_biquad.num[1] = b1;
    s_hicut_biquad.num[2] = b0;
    s_hicut_biquad.den[0] = 1.0f;
    s_hicut_biquad.den[1] = (1.414f * s2_m1) * inv_denom;
    s_hicut_biquad.den[2] = (s2_c - s + 0.707f) * inv_denom;
}

/* Direct Form I biquad step */
static float satisfaction_biquad_step(satisfaction_biquad_t *bq, float in_sample)
{
    bq->x[0] = in_sample;
    float acc = bq->x[0] * bq->num[0]
              + bq->x[1] * bq->num[1]
              + bq->x[2] * bq->num[2]
              - bq->y[1] * bq->den[1]
              - bq->y[2] * bq->den[2];
    float out = acc / bq->den[0];
    bq->y[0] = out;

    bq->x[2] = bq->x[1];
    bq->x[1] = bq->x[0];
    bq->y[2] = bq->y[1];
    bq->y[1] = out;
    return out;
}

/* Exponential soft-clipper: sgn(x) * (1 - (1 - drive * |x| / 1024)^1024) */
static float satisfaction_saturate(float x, float drive)
{
    float abs_x = (x < 0.0f) ? -x : x;
    float base = 1.0f - (drive * abs_x) * SATISFACTION_EXP_INV_N;
    float p = base;
    for (int32_t k = 0; k < 10; k++) {
        p *= p;
    }
    if (x > 0.0f) {
        return 1.0f - p;
    }
    return p - 1.0f;
}

void Satisfaction_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_sat = pow3[knob[0]];
    s_mix = pow3[knob[1]];
    s_output = (float)knob[2] * d255;
    s_hicut = 1.0f - s_high_cut_table[knob[3]];

    s_sat_in_cur = 0.0f;
    s_interp_prev = 0.0f;

    memset(&s_pre_biquad, 0, sizeof(s_pre_biquad));
    memset(&s_post_biquad, 0, sizeof(s_post_biquad));
    memset(&s_hicut_biquad, 0, sizeof(s_hicut_biquad));
    memset(s_aa_fir_buf, 0, sizeof(s_aa_fir_buf));

    s_pre_biquad.num[0] = -1.8996f;
    s_pre_biquad.num[1] = 2.9419f;
    s_pre_biquad.num[2] = -1.0316f;
    s_pre_biquad.den[0] = 1.0f;
    s_pre_biquad.den[1] = -1.0989f;
    s_pre_biquad.den[2] = 0.1084f;

    s_post_biquad.num[0] = -0.5146f;
    s_post_biquad.num[1] = 0.5765f;
    s_post_biquad.num[2] = -0.057f;
    s_post_biquad.den[0] = 1.0f;
    s_post_biquad.den[1] = -1.5246f;
    s_post_biquad.den[2] = 0.5301f;

    satisfaction_update_hicut(s_hicut);
}

void Satisfaction_process(float *data,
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

    s_sat_target = pow3[knob[0]];
    s_mix_target = pow3[knob[1]];
    s_output_target = (float)knob[2] * d255;
    s_hicut_target = 1.0f - s_high_cut_table[knob[3]];

    if ((int32_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        s_sat = satisfaction_slew(s_sat, s_sat_target, SATISFACTION_PARAM_SMOOTH);
        s_mix = satisfaction_slew(s_mix, s_mix_target, SATISFACTION_PARAM_SMOOTH);
        s_output = satisfaction_slew(s_output, s_output_target, SATISFACTION_PARAM_SMOOTH);

        if (*moduleSwitch != 0) {
            float in_l = data[i];

            if (s_hicut != s_hicut_target) {
                s_hicut = s_hicut_target;
                satisfaction_update_hicut(s_hicut);
            }

            /* Pre-shaping biquad */
            float pre_out = satisfaction_biquad_step(&s_pre_biquad, in_l);
            s_sat_in_cur = pre_out;

            /* 4x linear upsampling across [s_interp_prev .. pre_out] */
            float prev = s_interp_prev;
            float delta = (pre_out - prev) / 3.0f;
            float up[4];
            up[0] = prev;
            up[1] = prev + delta;
            up[2] = prev + delta * 2.0f;
            up[3] = prev + delta * 3.0f;

            float drive = 1.0f + s_sat * 20.0f;
            float up_sat[4];
            for (int32_t j = 0; j < 4; j++) {
                up_sat[j] = satisfaction_saturate(up[j], drive);
            }

            /* 4x anti-aliasing 40-tap FIR decimation */
            memmove(&s_aa_fir_buf[4], &s_aa_fir_buf[0], 36 * sizeof(float));
            s_aa_fir_buf[3] = up_sat[0];
            s_aa_fir_buf[2] = up_sat[1];
            s_aa_fir_buf[1] = up_sat[2];
            s_aa_fir_buf[0] = up_sat[3];

            float decimated = 0.0f;
            for (int32_t k = 0; k < SATISFACTION_AA_TAPS; k++) {
                decimated += coeffAntiAliasing4x15k[k] * s_aa_fir_buf[k];
            }
            s_interp_prev = pre_out;

            /* Post-shaping biquad & variable High Cut biquad */
            float post_out = satisfaction_biquad_step(&s_post_biquad, decimated);
            float hicut_out = satisfaction_biquad_step(&s_hicut_biquad, post_out);

            /* Wet/dry mix and output level (+6 dB) */
            float mixed = (1.0f - s_mix) * in_l + s_mix * hicut_out;
            float out = mixed * s_output * 2.0f;

            data[i]     = out;
            data[i + 1] = out;
        }
    }
}
