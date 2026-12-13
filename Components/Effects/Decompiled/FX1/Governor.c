/*
 * Decompiled Ampero Mini DSP Effect: Governor (internal: Governor)
 * Primary slot: FX1[30] (6796 bytes) | Also in: FX2_DRV[9]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 | SDRAM: None
 * Entry points: Governor_init @ 0x00023A85, Governor_process @ 0x00023CB1
 *
 * Knobs (5):
 *   knob[0] = Gain   (0..255 -> A25[knob[0]], ramped 0.0001/sample)
 *   knob[1] = Volume (0..255 -> A25[knob[1]], ramped 0.0001/sample)
 *   knob[2] = Bass   (0..255 -> pow2[knob[2]], ramped 0.0001/sample)
 *   knob[3] = Middle (0..255 -> 0..1 linear, ramped 0.0001/sample)
 *   knob[4] = Treble (0..255 -> 0..1 linear, ramped 0.0001/sample)
 *
 * Architecture (Marshall Guv'nor-style distortion with 3-band tone stack):
 *   Mono-in (L) -> Gain-dependent pre-emphasis biquad 1
 *   -> Gain-dependent pre-clip HPF/bandpass biquad 2
 *   -> 4x linear-interpolated oversampled 3-band odd-symmetric piecewise waveshaper
 *      + 40-tap anti-aliasing FIR (4x15k)
 *   -> 3rd-order Bass/Middle/Treble Marshall tone stack IIR
 *   -> 1st-order post-EQ LPF (b=[0, 0.8894], a=[1, -0.1106])
 *   -> * Volume -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00)
 * ============================================================================ */

/* Stage 5: 1st-order LPF feedback coefficient (FX1_RAM+0x00) */
static float s_post_a1;         /* +0x00: -0.1106f */

/* 4x oversampler history (FX1_RAM+0x04..+0x08) */
static float s_os_x_cur;        /* +0x04 */
static float s_os_x_prev;       /* +0x08 */

/* Smoothed parameters (FX1_RAM+0x0C..+0x30) */
static float s_gain_target;     /* +0x0C */
static float s_gain_cur;        /* +0x10 */
static float s_vol_target;      /* +0x14 */
static float s_vol_cur;         /* +0x18 */
static float s_bass_target;     /* +0x1C */
static float s_bass_cur;        /* +0x20 */
static float s_mid_target;      /* +0x24 */
static float s_mid_cur;         /* +0x28 */
static float s_treble_target;   /* +0x2C */
static float s_treble_cur;      /* +0x30 */

/* Stage 5: 1st-order post-tonestack LPF (FX1_RAM+0x34..+0x48) */
static float s_post_b[2];       /* +0x34..+0x38: { 0.0f, 0.8894f } */
static float s_post_x[2];       /* +0x3C..+0x40 */
static float s_post_y[2];       /* +0x44..+0x48 */

/* Stage 1: Gain-dependent pre-emphasis biquad 1 (unnormalized) (FX1_RAM+0x4C..+0x78) */
static float s_bq1_b[3];        /* +0x4C..+0x54 */
static float s_bq1_a[3];        /* +0x58..+0x60 */
static float s_bq1_x[3];        /* +0x64..+0x6C */
static float s_bq1_y[3];        /* +0x70..+0x78 */

/* Stage 2: Gain-dependent pre-clip biquad 2 (unnormalized) (FX1_RAM+0x7C..+0xA8) */
static float s_bq2_b[3];        /* +0x7C..+0x84 */
static float s_bq2_a[3];        /* +0x88..+0x90 */
static float s_bq2_x[3];        /* +0x94..+0x9C */
static float s_bq2_y[3];        /* +0xA0..+0xA8 */

/* Stage 4: 3rd-order Bass/Middle/Treble tone stack IIR (unnormalized) (FX1_RAM+0x10C..+0x148) */
static float s_tone_b[4];       /* +0x10C..+0x118 */
static float s_tone_a[4];       /* +0x11C..+0x128 */
static float s_tone_x[4];       /* +0x12C..+0x138 */
static float s_tone_y[4];       /* +0x13C..+0x148 */

/* Stage 3: 40-tap anti-aliasing FIR delay line (FX1_RAM+0x14C..+0x1E8) */
static float s_aa_buf[40];      /* +0x14C (160 bytes) */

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

static void update_gain_biquads(float gain)
{
    float b1 = 0.09261148f - gain * 1.90198f;

    s_bq1_b[0] = 0.9448224f + gain * 41.84166f;
    s_bq1_b[1] = b1;
    s_bq1_b[2] = gain * (-39.93969f) - 0.8522109f;

    s_bq1_a[0] = gain + 0.9448224f;
    s_bq1_a[1] = b1;
    s_bq1_a[2] = gain * 0.90198f - 0.8522109f;

    s_bq2_b[0] =  0.4790514f;
    s_bq2_b[1] =  0.0f;
    s_bq2_b[2] = -0.4790514f;

    s_bq2_a[0] = gain - 1.101649f;
    s_bq2_a[1] = 2.04478f - gain * 1.859102f;
    s_bq2_a[2] = gain * 0.8591025f - 0.943596f;
}

/* Recomputes 3rd-order tone-stack IIR coefficients (matches sub_00024444) */
static void update_tone_stack(float bass, float mid, float treble)
{
    float B  = bass;
    float M  = mid;
    float T  = treble;
    float M2 = M * M;
    float T2 = T * T;
    float BM = B * M;
    float BT = B * T;
    float MT = M * T;
    float BT2 = B * T2;
    float MT2 = M * T2;
    float M2T = M2 * T;
    float M2T2 = M2 * T2;
    float BMT = BM * T;
    float BMT2 = BM * T2;

    float a0 = 0.02607546f
             + 1.132854f   * B   - 0.004976377f * M   + 0.005685316f * T
             + 0.8661223f  * BM  + 0.2468968f   * BT  - 0.002197921f * MT
             - 0.2234357f  * BT2 + 0.001537748f * MT2 - 0.003088914f * M2T
             - 0.01905469f * M2  - 0.005144114f * T2  + 0.003226667f * M2T2
             + 0.1404052f  * BMT - 0.1466667f   * BMT2;

    float a1 = -0.06974743f
             - 3.129111f   * B   + 0.01435205f  * M   - 0.01529505f  * T
             - 2.44338f    * BM  - 0.6861594f   * BT  + 0.006409164f * MT
             + 0.6634357f  * BT2 - 0.004764414f * MT2 + 0.008574247f * M2T
             + 0.05375437f * M2  + 0.01482057f  * T2  - 0.00968f     * M2T2
             - 0.3897385f  * BMT + 0.44f        * BMT2;

    float a2 = 0.06192815f
             + 2.867149f   * B   - 0.01362096f  * M   + 0.01367546f  * T
             + 2.288544f   * BM  + 0.6331032f   * BT  - 0.006191412f * MT
             - 0.6565643f  * BT2 + 0.004915586f * MT2 - 0.007881753f * M2T
             - 0.05034798f * M2  - 0.01421589f  * T2  + 0.00968f     * M2T2
             + 0.3582615f  * BMT - 0.44f        * BMT2;

    float a3 = -0.01824896f
             - 0.8708859f  * B   + 0.004245286f * M   - 0.004064175f * T
             - 0.7112864f  * BM  - 0.1938406f   * BT  + 0.00198017f  * MT
             + 0.2165643f  * BT2 - 0.001688919f * MT2 + 0.002396419f * M2T
             + 0.0156483f  * M2  + 0.004539427f * T2  - 0.003226667f * M2T2
             - 0.1089282f  * BMT + 0.1466667f   * BMT2;

    float b0 = 0.000485121f
             + 0.02205095f * B   + 0.01889048f  * M   + 0.02303876f  * T
             + 0.8413287f  * BM  + 1.0f         * BT  - 0.022f       * MT
             - 0.01850923f * M2;

    float b1 = -0.0004081656f
             - 0.01855298f * B   - 0.05254846f  * M   - 0.06702267f  * T
             - 2.374662f   * BM  - 0.02097733f  * BT  + 0.066f       * MT
             + 0.05224257f * M2;

    float b2 = -0.000485121f
             - 0.02205095f * B   + 0.04857619f  * M   + 0.06496124f  * T
             + 2.225338f   * BM  + 0.02097733f  * BT  - 0.066f       * MT
             - 0.04895743f * M2;

    float b3 = 0.0004081656f
             + 0.01855298f * B   - 0.0149182f   * M   - 0.02097733f  * T
             - 0.6920046f  * BM  - 1.0f         * BT  + 0.022f       * MT
             + 0.0152241f  * M2;

    s_tone_b[0] = b0;
    s_tone_b[1] = b1;
    s_tone_b[2] = b2;
    s_tone_b[3] = b3;

    s_tone_a[0] = a0;
    s_tone_a[1] = a1;
    s_tone_a[2] = a2;
    s_tone_a[3] = a3;
}

static float biquad_df1_unnorm(float x,
                               const float b[3],
                               const float a[3],
                               float x_hist[3],
                               float y_hist[3])
{
    x_hist[0] = x;
    float y = (b[0] * x
               + b[1] * x_hist[1]
               + b[2] * x_hist[2]
               - a[1] * y_hist[1]
               - a[2] * y_hist[2]) / a[0];
    y_hist[0] = y;
    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float clip_governor(float u)
{
    float a = (u < 0.0f) ? -u : u;
    float mag;

    if (a < 0.5f) {
        float t = a / (1.0f + 2.0f * a);
        mag = 2.184f * a - 0.75263f * a * a - 1.2455f * t - 2.301f * t * t;
    } else if (a < 6.0f) {
        float x1 = 0.0625f * a;
        float x2 = (1.0f + a) / (10.0f * a);
        mag = 0.60633f + 0.37569f * x1 - 0.3562f * x1 * x1
              + 0.91023f * x2 - 4.9234f * x2 * x2;
    } else {
        float x1 = a / 100.0f;
        float x2 = a / (a + 20.0f);
        mag = 0.68293f + 0.051805f * x1 - 0.0034161f * x1 * x1
              + 0.23037f * x2 - 0.054325f * x2 * x2;
    }

    return (u < 0.0f) ? -mag : mag;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Governor_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = A25[knob[0]];
    s_vol_cur    = A25[knob[1]];
    s_bass_cur   = pow2[knob[2]];
    s_mid_cur    = (float)knob[3] * d255;
    s_treble_cur = (float)knob[4] * d255;

    s_os_x_cur  = 0.0f;
    s_os_x_prev = 0.0f;

    memset(s_post_x, 0, sizeof(s_post_x));
    memset(s_post_y, 0, sizeof(s_post_y));
    memset(s_bq1_x, 0, sizeof(s_bq1_x));
    memset(s_bq1_y, 0, sizeof(s_bq1_y));
    memset(s_bq2_x, 0, sizeof(s_bq2_x));
    memset(s_bq2_y, 0, sizeof(s_bq2_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    update_gain_biquads(s_gain_cur);
    update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);

    /* Stage 5: 1st-order post-tonestack LPF */
    s_post_b[0] =  0.0f;
    s_post_b[1] =  0.8894f;
    s_post_a1   = -0.1106f;
}

void Governor_process(float *data,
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

    s_gain_target   = A25[knob[0]];
    s_vol_target    = A25[knob[1]];
    s_bass_target   = pow2[knob[2]];
    s_mid_target    = (float)knob[3] * d255;
    s_treble_target = (float)knob[4] * d255;

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur   = ramp_param(s_gain_cur,   s_gain_target,   0.0001f);
        s_vol_cur    = ramp_param(s_vol_cur,    s_vol_target,    0.0001f);
        s_bass_cur   = ramp_param(s_bass_cur,   s_bass_target,   0.0001f);
        s_mid_cur    = ramp_param(s_mid_cur,    s_mid_target,    0.0001f);
        s_treble_cur = ramp_param(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_gain_cur != s_gain_target) {
            update_gain_biquads(s_gain_cur);
        }
        if (s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target ||
            s_treble_cur != s_treble_target) {
            update_tone_stack(s_bass_cur, s_mid_cur, s_treble_cur);
        }

        /* Stage 1 & 2: Gain-dependent pre-clip biquads */
        float y1 = biquad_df1_unnorm(x_in, s_bq1_b, s_bq1_a, s_bq1_x, s_bq1_y);
        float y2 = biquad_df1_unnorm(y1,   s_bq2_b, s_bq2_a, s_bq2_x, s_bq2_y);
        s_os_x_cur = y2;

        /* Stage 3: 4x linear-interpolated oversampling + piecewise waveshaper + AA FIR */
        float x0 = s_os_x_prev;
        float dx = (s_os_x_cur - x0) / 3.0f;
        float sub[4];
        for (int k = 0; k < 4; k++) {
            sub[k] = clip_governor(x0 + dx * (float)k);
        }

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = sub[0];
        s_aa_buf[2] = sub[1];
        s_aa_buf[1] = sub[2];
        s_aa_buf[0] = sub[3];

        float dec = 0.0f;
        for (int k = 39; k >= 0; k--) {
            dec += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }
        s_os_x_prev = y2;

        /* Stage 4: 3rd-order Bass/Middle/Treble tone stack IIR */
        s_tone_x[0] = dec;
        float y_tone = (s_tone_b[0] * dec
                        + s_tone_b[1] * s_tone_x[1]
                        + s_tone_b[2] * s_tone_x[2]
                        + s_tone_b[3] * s_tone_x[3]
                        - s_tone_a[1] * s_tone_y[1]
                        - s_tone_a[2] * s_tone_y[2]
                        - s_tone_a[3] * s_tone_y[3]) / s_tone_a[0];
        s_tone_y[0] = y_tone;
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = dec;
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = y_tone;

        /* Stage 5: 1st-order post-tonestack LPF */
        s_post_x[0] = y_tone;
        float y_post = s_post_b[0] * y_tone
                       + s_post_b[1] * s_post_x[1]
                       - s_post_a1   * s_post_y[1];
        s_post_y[0] = y_post;
        s_post_x[1] = y_tone;
        s_post_y[1] = y_post;

        /* Stage 6: Output Volume & dual-mono write */
        float out = y_post * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
