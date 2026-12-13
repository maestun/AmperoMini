/*
 * Decompiled Ampero Mini DSP Effect: Fryman HB+ (internal: FrymanHBPlus)
 * Primary slot: AMP[35] (12908 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Fryman_HB_Plus_init @ 0x00030DB1, Fryman_HB_Plus_process @ 0x000312B1
 *
 * Knobs (6):
 *   knob[0] = Gain     (0..255 -> pow2[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow1_5[knob[1]], stepped on change)
 *   knob[2] = Master   (0..255 -> knob[2] * d255, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow3[knob[3]], slewed +-0.0001/sample)
 *   knob[4] = Middle   (0..255 -> knob[4] * d255, slewed +-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> knob[5] * d255, slewed +-0.0001/sample)
 *
 * Architecture (Friedman BE-100 HBE+ / tighter-voicing high-gain channel model):
 *   Mono-in (L) -> 4 pre-gain voicing biquads (tighter low-cut Pre4 vs Fryman HB)
 *   -> 2.5 kHz 2nd-order Butterworth LPF -> * Gain
 *   -> 4x linear-interpolated oversampler (176.4 kHz)
 *   -> asymmetric exponential soft clipper (+0.8 / -0.8, slopes 3.0 / 2.8)
 *   -> 40-tap coeffAntiAliasing4x15k FIR decimator
 *   -> 3rd-order B/M/T/Master tone stack -> * 5.0
 *   -> variable-fc 2nd-order Presence peaking EQ
 *   -> 6-stage post-presence voicing biquad chain -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* 4x oversampler input history (AMP_RAM+0x00..+0x04) */
static float s_ws_x_cur;        /* +0x00 */
static float s_ws_x_prev;       /* +0x04 */

/* Parameter target/current pairs (AMP_RAM+0x08..+0x34) */
static float s_gain_target;     /* +0x08 */
static float s_gain_cur;        /* +0x0C */
static float s_pres_target;     /* +0x10 */
static float s_pres_cur;        /* +0x14 */
static float s_master_target;   /* +0x18 */
static float s_master_cur;      /* +0x1C */
static float s_bass_target;     /* +0x20 */
static float s_bass_cur;        /* +0x24 */
static float s_mid_target;      /* +0x28 */
static float s_mid_cur;         /* +0x2C */
static float s_treb_target;     /* +0x30 */
static float s_treb_cur;        /* +0x34 */

/* Normalized feedback coefficients for pre1..pre3 & post1..post6 (AMP_RAM+0x38..+0x7C) */
static float s_pre1_a[2];       /* +0x38..+0x3C */
static float s_pre2_a[2];       /* +0x40..+0x44 */
static float s_pre3_a[2];       /* +0x48..+0x4C */
static float s_post1_a[2];      /* +0x50..+0x54 */
static float s_post2_a[2];      /* +0x58..+0x5C */
static float s_post3_a[2];      /* +0x60..+0x64 */
static float s_post4_a[2];      /* +0x68..+0x6C */
static float s_post5_a[2];      /* +0x70..+0x74 */
static float s_post6_a[2];      /* +0x78..+0x7C */

/* Preamp biquads 1..4 + 2.5 kHz LPF (AMP_RAM+0x80..+0x148) */
static float s_pre1_b[3];       /* +0x80..+0x88 */
static float s_pre1_x[3];       /* +0x8C..+0x94 */
static float s_pre1_y[3];       /* +0x98..+0xA0 */

static float s_pre2_b[3];       /* +0xA4..+0xAC */
static float s_pre2_x[3];       /* +0xB0..+0xB8 */
static float s_pre2_y[3];       /* +0xBC..+0xC4 */

static float s_pre3_b[3];       /* +0xC8..+0xD0 */
static float s_pre3_x[3];       /* +0xD4..+0xDC */
static float s_pre3_y[3];       /* +0xE0..+0xE8 */

static float s_pre4_b[3];       /* +0xEC..+0xF4 */
static float s_pre4_a[3];       /* +0xF8..+0x100 (unnormalized) */
static float s_pre4_x[3];       /* +0x104..+0x10C */
static float s_pre4_y[3];       /* +0x110..+0x118 */

static float s_lpf_b[3];        /* +0x11C..+0x124 */
static float s_lpf_a[3];        /* +0x128..+0x130 (unnormalized) */
static float s_lpf_x[3];        /* +0x134..+0x13C */
static float s_lpf_y[3];        /* +0x140..+0x148 */

/* 3rd-order B/M/T/Master tone stack stored in 5-tap slots (AMP_RAM+0x14C..+0x198) */
static float s_tone_b[5];       /* +0x14C..+0x15C (b[4] = 0.0f) */
static float s_tone_a[5];       /* +0x160..+0x170 (a[4] = 0.0f) */
static float s_tone_x[5];       /* +0x174..+0x184 */
static float s_tone_y[5];       /* +0x188..+0x198 */

/* Variable-fc 2nd-order Presence peaking EQ (AMP_RAM+0x19C..+0x1C8) */
static float s_pres_b[3];       /* +0x19C..+0x1A4 */
static float s_pres_a[3];       /* +0x1A8..+0x1B0 (unnormalized) */
static float s_pres_x[3];       /* +0x1B4..+0x1BC */
static float s_pres_y[3];       /* +0x1C0..+0x1C8 */

/* 6-stage post-presence voicing biquads (AMP_RAM+0x1CC..+0x2A0) */
static float s_post1_b[3], s_post1_x[3], s_post1_y[3]; /* +0x1CC..+0x1EC */
static float s_post2_b[3], s_post2_x[3], s_post2_y[3]; /* +0x1F0..+0x210 */
static float s_post3_b[3], s_post3_x[3], s_post3_y[3]; /* +0x214..+0x234 */
static float s_post4_b[3], s_post4_x[3], s_post4_y[3]; /* +0x238..+0x258 */
static float s_post5_b[3], s_post5_x[3], s_post5_y[3]; /* +0x25C..+0x27C */
static float s_post6_b[3], s_post6_x[3], s_post6_y[3]; /* +0x280..+0x2A0 */

/* 40-tap 4x anti-aliasing decimation FIR history (AMP_RAM+0x2A4..+0x340) */
static float s_fir_buf[40];     /* +0x2A4..+0x340 */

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

static float biquad_norm_step(float in,
                              const float b[3],
                              const float a[2],
                              float x[3],
                              float y[3])
{
    float out;

    x[0] = in;
    out  = b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
         - a[0] * y[1] - a[1] * y[2];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float biquad_unnorm_step(float in,
                                const float b[3],
                                const float a[3],
                                float x[3],
                                float y[3])
{
    float out;

    x[0] = in;
    out  = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
          - a[1] * y[1] - a[2] * y[2]) / a[0];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float iir4_unnorm_step(float in,
                              const float b[5],
                              const float a[5],
                              float x[5],
                              float y[5])
{
    float out;

    x[0] = in;
    out  = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2] + b[3] * x[3] + b[4] * x[4]
          - a[1] * y[1] - a[2] * y[2] - a[3] * y[3] - a[4] * y[4]) / a[0];
    y[0] = out;

    x[4] = x[3];
    x[3] = x[2];
    x[2] = x[1];
    x[1] = x[0];
    y[4] = y[3];
    y[3] = y[2];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float pow1024_f(float v)
{
    int k;
    for (k = 0; k < 10; k++) {
        v *= v;
    }
    return v;
}

static float waveshape_4x(float x_cur)
{
    float os_in[4];
    float os_out[4];
    float x_prev = s_ws_x_prev;
    float step = (x_cur - x_prev) / 3.0f;
    float acc = 0.0f;
    int k;

    s_ws_x_cur = x_cur;

    os_in[0] = x_prev;
    os_in[1] = x_prev + step;
    os_in[2] = x_prev + 2.0f * step;
    os_in[3] = x_prev + 3.0f * step;

    for (k = 0; k < 4; k++) {
        float u = os_in[k];
        float abs_u = (0.0f > u) ? -u : u;

        if (u >= 0.8f) {
            os_out[k] = 0.8f;
        } else if (u <= -0.8f) {
            os_out[k] = -0.8f;
        } else if (u > 0.0f) {
            float e = pow1024_f(1.0f + (-3.0f * abs_u) * 0.0009765625f);
            os_out[k] = (1.0f - e) * 0.8f;
        } else {
            float e = pow1024_f(1.0f + (-2.8f * abs_u) * 0.0009765625f);
            os_out[k] = (1.0f - e) * (-0.8f);
        }
    }

    memmove(&s_fir_buf[4], &s_fir_buf[0], 36 * sizeof(float));
    s_fir_buf[3] = os_out[0];
    s_fir_buf[2] = os_out[1];
    s_fir_buf[1] = os_out[2];
    s_fir_buf[0] = os_out[3];

    for (k = 39; k >= 0; k -= 2) {
        acc += coeffAntiAliasing4x15k[k] * s_fir_buf[k];
        acc += coeffAntiAliasing4x15k[k - 1] * s_fir_buf[k - 1];
    }

    s_ws_x_prev = x_cur;
    return acc;
}

/* Reconstructed from sub_00031D58 */
static void update_tone_stack(void)
{
    float B   = s_bass_cur;
    float M   = s_mid_cur;
    float T   = s_treb_cur;
    float Mas = s_master_cur;

    s_tone_b[0] = (0.0005297113f + 0.02603876f * T + 0.02362213f * M + 0.02118845f * B
                 - 0.025f * M * T - 0.0231963f * M * M + 1.0f * B * T + 0.9278518f * B * M) * Mas;
    s_tone_b[1] = (-0.0004572767f - 0.07602267f * T - 0.06643009f * M - 0.01829107f * B
                 + 0.075f * M * T + 0.06607508f * M * M - 3.0f * B * T - 2.643003f * B * M) * Mas;
    s_tone_b[2] = (-0.0005297113f + 0.07396124f * T + 0.06213545f * M - 0.02118845f * B
                 - 0.075f * M * T - 0.06256128f * M * M + 3.0f * B * T + 2.502451f * B * M) * Mas;
    s_tone_b[3] = (0.0004572767f - 0.02397733f * T - 0.01932748f * M + 0.01829107f * B
                 + 0.025f * M * T + 0.01968249f * M * M - 1.0f * B * T - 0.7872997f * B * M) * Mas;

    s_tone_a[0] = 0.04171623f + 0.01436126f * T - 0.003864769f * M + 1.60339f * B
                - 0.01321459f * T * T - 0.004361764f * M * T - 0.03478734f * M * M
                + 0.5517906f * B * T + 1.391493f * B * M + 0.002835092f * M * T * T
                - 0.009059105f * M * M * T - 0.5078084f * B * T * T + 0.3623642f * B * M * T
                + 0.009469697f * M * M * T * T - 0.3787879f * B * M * T * T;
    s_tone_a[1] = -0.113305f - 0.03922365f * T + 0.01172484f * M - 4.478805f * B
                + 0.03820654f * T * T + 0.01295778f * M * T + 0.09902925f * M * M
                - 1.550406f * B * T - 3.96117f * B * M - 0.008895698f * M * T * T
                + 0.0254985f * M * M * T + 1.507808f * B * T * T - 1.01994f * B * M * T
                - 0.02840909f * M * M * T * T + 1.136364f * B * M * T * T;
    s_tone_a[2] = 0.1022881f + 0.0356402f * T - 0.01164432f * M + 4.156616f * B
                - 0.03678541f * T * T - 0.01275945f * M * T - 0.09370357f * M * M
                + 1.448209f * B * T + 3.748143f * B * M + 0.00928612f * M * T * T
                - 0.02381968f * M * M * T - 1.492192f * B * T * T + 0.9527873f * B * M * T
                + 0.02840909f * M * M * T * T - 1.136364f * B * M * T * T;
    s_tone_a[3] = -0.03069065f - 0.01077489f * T + 0.003784248f * M - 1.281189f * B
                + 0.01179346f * T * T + 0.004163429f * M * T + 0.02946166f * M * M
                - 0.4495937f * B * T - 1.178466f * B * M - 0.003225514f * M * T * T
                + 0.007380289f * M * M * T + 0.4921916f * B * T * T - 0.2952115f * B * M * T
                - 0.009469697f * M * M * T * T + 0.3787879f * B * M * T * T;
}

/* Reconstructed from sub_000322A0 (and inlined in Fryman_HB_Plus_process) */
static void update_presence_filter(void)
{
    float p     = s_pres_cur;
    float fc    = 4543.0f - 1300.0f * p;
    float A     = powf(10.0f, (p * 6.25f) / 40.0f);
    float w0    = (fc / 44100.0f) * 6.283185f;
    float alpha = sinf(w0) / 0.728f;

    s_pres_b[0] =  1.0f + alpha * A;
    s_pres_b[1] = -2.0f * cosf(w0);
    s_pres_b[2] =  1.0f - alpha * A;

    s_pres_a[0] =  1.0f + alpha / A;
    s_pres_a[1] = -2.0f * cosf(w0);
    s_pres_a[2] =  1.0f - alpha / A;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Fryman_HB_Plus_init(uint16_t *knob, uint16_t *tapTempo)
{
    float w0 = 0.3561896f; /* 2*pi * 2500 / 44100 */
    float alpha;
    float cos_w0;

    (void)tapTempo;

    s_gain_cur   = pow2[knob[0]];
    s_pres_cur   = pow1_5[knob[1]];
    s_master_cur = (float)knob[2] * d255;
    s_bass_cur   = pow3[knob[3]];
    s_mid_cur    = (float)knob[4] * d255;
    s_treb_cur   = (float)knob[5] * d255;

    s_ws_x_cur  = 0.0f;
    s_ws_x_prev = 0.0f;

    memset(s_pre1_x,  0, sizeof(s_pre1_x));
    memset(s_pre1_y,  0, sizeof(s_pre1_y));
    memset(s_pre2_x,  0, sizeof(s_pre2_x));
    memset(s_pre2_y,  0, sizeof(s_pre2_y));
    memset(s_pre3_x,  0, sizeof(s_pre3_x));
    memset(s_pre3_y,  0, sizeof(s_pre3_y));
    memset(s_pre4_x,  0, sizeof(s_pre4_x));
    memset(s_pre4_y,  0, sizeof(s_pre4_y));
    memset(s_lpf_x,   0, sizeof(s_lpf_x));
    memset(s_lpf_y,   0, sizeof(s_lpf_y));
    memset(s_tone_b,  0, sizeof(s_tone_b));
    memset(s_tone_a,  0, sizeof(s_tone_a));
    memset(s_tone_x,  0, sizeof(s_tone_x));
    memset(s_tone_y,  0, sizeof(s_tone_y));
    memset(s_pres_x,  0, sizeof(s_pres_x));
    memset(s_pres_y,  0, sizeof(s_pres_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_post3_x, 0, sizeof(s_post3_x));
    memset(s_post3_y, 0, sizeof(s_post3_y));
    memset(s_post4_x, 0, sizeof(s_post4_x));
    memset(s_post4_y, 0, sizeof(s_post4_y));
    memset(s_post5_x, 0, sizeof(s_post5_x));
    memset(s_post5_y, 0, sizeof(s_post5_y));
    memset(s_post6_x, 0, sizeof(s_post6_x));
    memset(s_post6_y, 0, sizeof(s_post6_y));
    memset(s_fir_buf, 0, sizeof(s_fir_buf));

    s_pre1_b[0] =   8.151379f;
    s_pre1_b[1] = -16.12848f;
    s_pre1_b[2] =   7.978319f;
    s_pre1_a[0] =  -1.918033f;
    s_pre1_a[1] =   0.9204468f;

    s_pre2_b[0] =  11.98623f;
    s_pre2_b[1] = -16.12848f;
    s_pre2_b[2] =   5.151795f;
    s_pre2_a[0] =  -1.482054f;
    s_pre2_a[1] =   0.5490513f;

    s_pre3_b[0] =  16.12848f;
    s_pre3_b[1] =  14.57254f;
    s_pre3_b[2] =   3.341721f;
    s_pre3_a[0] =   0.6005561f;
    s_pre3_a[1] =   0.0013756f;

    s_pre4_b[0] =  0.4817448f;
    s_pre4_b[1] = -0.9356323f;
    s_pre4_b[2] =  0.4538875f;
    s_pre4_a[0] =  1.0f;
    s_pre4_a[1] = -1.869153f;
    s_pre4_a[2] =  0.8733758f;

    alpha  = sinf(w0) / 1.414f;
    cos_w0 = cosf(w0);

    s_lpf_b[0] = (1.0f - cos_w0) * 0.5f;
    s_lpf_b[1] =  1.0f - cos_w0;
    s_lpf_b[2] = s_lpf_b[0];

    s_lpf_a[0] =  1.0f + alpha;
    s_lpf_a[1] = -2.0f * cos_w0;
    s_lpf_a[2] =  1.0f - alpha;

    update_tone_stack();
    update_presence_filter();

    s_post1_b[0] =  0.5671449f;
    s_post1_b[1] = -1.123374f;
    s_post1_b[2] =  0.5562596f;
    s_post1_a[0] = -1.991365f;
    s_post1_a[1] =  0.9915403f;

    s_post2_b[0] =  0.6695097f;
    s_post2_b[1] = -1.123374f;
    s_post2_b[2] =  0.455772f;
    s_post2_a[0] = -1.738617f;
    s_post2_a[1] =  0.7392944f;

    s_post3_b[0] =  0.6060866f;
    s_post3_b[1] = -1.123374f;
    s_post3_b[2] =  0.5282728f;
    s_post3_a[0] = -1.803136f;
    s_post3_a[1] =  0.8219441f;

    s_post4_b[0] =  1.123374f;
    s_post4_b[1] =  0.0235335f;
    s_post4_b[2] =  0.0006348f;
    s_post4_a[0] = -0.0320851f;
    s_post4_a[1] =  0.000438f;

    s_post5_b[0] =  0.9733759f;
    s_post5_b[1] = -1.123374f;
    s_post5_b[2] =  0.3326114f;
    s_post5_a[0] = -0.9202511f;
    s_post5_a[1] =  0.1103972f;

    s_post6_b[0] =  1.123374f;
    s_post6_b[1] =  0.8293587f;
    s_post6_b[2] =  0.0110316f;
    s_post6_a[0] =  0.7127967f;
    s_post6_a[1] =  0.0214927f;
}

void Fryman_HB_Plus_process(float *data,
                            uint16_t frameSize,
                            uint16_t *knob,
                            uchar *bypassType,
                            uchar *moduleSwitch,
                            uint16_t *tapTempo,
                            uint16_t *extParam)
{
    int16_t n = (int16_t)frameSize;
    int16_t i;

    (void)bypassType;
    (void)tapTempo;
    (void)extParam;

    s_gain_target   = pow2[knob[0]];
    s_pres_target   = pow1_5[knob[1]];
    s_master_target = (float)knob[2] * d255;
    s_bass_target   = pow3[knob[3]];
    s_mid_target    = (float)knob[4] * d255;
    s_treb_target   = (float)knob[5] * d255;

    if (n <= 0) {
        return;
    }

    for (i = 0; i < n; i += 2) {
        s_gain_cur   = ramp_param(s_gain_cur,   s_gain_target,   0.0001f);
        s_master_cur = ramp_param(s_master_cur, s_master_target, 0.0001f);
        s_bass_cur   = ramp_param(s_bass_cur,   s_bass_target,   0.0001f);
        s_mid_cur    = ramp_param(s_mid_cur,    s_mid_target,    0.0001f);
        s_treb_cur   = ramp_param(s_treb_cur,   s_treb_target,   0.0001f);

        if (*moduleSwitch != 0) {
            float y;

            if (s_treb_cur   != s_treb_target ||
                s_bass_cur   != s_bass_target ||
                s_mid_cur    != s_mid_target  ||
                s_master_cur != s_master_target) {
                update_tone_stack();
            }

            if (s_pres_cur != s_pres_target) {
                s_pres_cur = s_pres_target;
                update_presence_filter();
            }

            y = data[i];
            y = biquad_norm_step(y,   s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
            y = biquad_norm_step(y,   s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
            y = biquad_norm_step(y,   s_pre3_b, s_pre3_a, s_pre3_x, s_pre3_y);
            y = biquad_unnorm_step(y, s_pre4_b, s_pre4_a, s_pre4_x, s_pre4_y);
            y = biquad_unnorm_step(y, s_lpf_b,  s_lpf_a,  s_lpf_x,  s_lpf_y);
            y *= s_gain_cur;
            y = waveshape_4x(y);
            y = iir4_unnorm_step(y, s_tone_b, s_tone_a, s_tone_x, s_tone_y);
            y *= 5.0f;
            y = biquad_unnorm_step(y, s_pres_b,  s_pres_a,  s_pres_x,  s_pres_y);
            y = biquad_norm_step(y,   s_post1_b, s_post1_a, s_post1_x, s_post1_y);
            y = biquad_norm_step(y,   s_post2_b, s_post2_a, s_post2_x, s_post2_y);
            y = biquad_norm_step(y,   s_post3_b, s_post3_a, s_post3_x, s_post3_y);
            y = biquad_norm_step(y,   s_post4_b, s_post4_a, s_post4_x, s_post4_y);
            y = biquad_norm_step(y,   s_post5_b, s_post5_a, s_post5_x, s_post5_y);
            y = biquad_norm_step(y,   s_post6_b, s_post6_a, s_post6_x, s_post6_y);

            data[i]     = y;
            data[i + 1] = y;
        }
    }
}
