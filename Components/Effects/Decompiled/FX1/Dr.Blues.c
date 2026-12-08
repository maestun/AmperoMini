/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Dr.Blues (internal: DrBlues)
 * Primary slot: FX1[36] (size 5844B)
 *   ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: 0x80780000 (unused)
 *   init: 0x00023A85 | process: 0x00023D5D
 * Alternate slots:
 *   FX2_DRV[15] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x00029E85, proc=0x0002A15D, 5844B)
 */

#include "../decompiled_effect_common.h"

/*
 * DTCM state layout (FX1_RAM base 0x20016C00, 632 bytes / 158 floats):
 *   +0x000 s_os1_x_cur      (1st 4x oversampler current input)
 *   +0x004 s_os1_x_prev     (1st 4x oversampler previous input)
 *   +0x008 s_os2_x_cur      (2nd 4x oversampler current input)
 *   +0x00C s_os2_x_prev     (2nd 4x oversampler previous input)
 *   +0x010 s_gain_target    (A25[knob[0]])
 *   +0x014 s_gain_cur       (active Gain parameter)
 *   +0x018 s_tone_target    (B25[knob[1]])
 *   +0x01C s_tone_cur       (active Tone parameter)
 *   +0x020 s_vol_target     (A25[knob[2]])
 *   +0x024 s_vol_cur        (slewed Volume parameter, ±0.005/block)
 *   +0x028 s_pre1_b[3]      (Gain-dependent Pre-EQ1 biquad feedforward coeffs)
 *   +0x038 s_pre2_b[4]      (fixed 3rd-order Pre-EQ2 feedforward coeffs)
 *   +0x048 s_pre1_a[3]      (Gain-dependent Pre-EQ1 biquad feedback coeffs)
 *   +0x058 s_pre2_a[4]      (fixed 3rd-order Pre-EQ2 feedback coeffs)
 *   +0x068 s_pre1_x[3]      (Pre-EQ1 input history)
 *   +0x078 s_pre2_x[4]      (Pre-EQ2 input history)
 *   +0x088 s_pre1_y[3]      (Pre-EQ1 output history)
 *   +0x098 s_pre2_y[4]      (Pre-EQ2 output history)
 *   +0x0A8 s_post_b[3][3]   (feedforward coeffs for Post-Clip1, Tone, Fixed Post-Tone)
 *   +0x0CC s_post_a[3][3]   (feedback coeffs for Post-Clip1, Tone, Fixed Post-Tone)
 *   +0x0F0 s_post_x[3][3]   (input histories for Post-Clip1, Tone, Fixed Post-Tone)
 *   +0x114 s_post_y[3][3]   (output histories for Post-Clip1, Tone, Fixed Post-Tone)
 *   +0x138 s_aa_buf1[40]    (40-tap 15 kHz AA FIR delay line for 1st oversampler)
 *   +0x1D8 s_aa_buf2[40]    (40-tap 15 kHz AA FIR delay line for 2nd oversampler)
 */
static float s_os1_x_cur;
static float s_os1_x_prev;
static float s_os2_x_cur;
static float s_os2_x_prev;

static float s_gain_target;
static float s_gain_cur;
static float s_tone_target;
static float s_tone_cur;
static float s_vol_target;
static float s_vol_cur;

static float s_pre1_b[3];
static float s_pre1_a[3];
static float s_pre1_x[3];
static float s_pre1_y[3];

static float s_pre2_b[4];
static float s_pre2_a[4];
static float s_pre2_x[4];
static float s_pre2_y[4];

static float s_post_b[3][3];
static float s_post_a[3][3];
static float s_post_x[3][3];
static float s_post_y[3][3];

static float s_aa_buf1[40];
static float s_aa_buf2[40];

/* Linear slew-rate limiter */
static float dr_blues_slew(float current, float target, float step)
{
    if (current == target) {
        return target;
    }
    if (target > current) {
        current += step;
        if (current > target) {
            current = target;
        }
    } else {
        current -= step;
        if (current < target) {
            current = target;
        }
    }
    return current;
}

static void dr_blues_update_gain_filters(float g)
{
    /* Pre-EQ1 Biquad */
    s_pre1_b[0] =  14.52623f + g * 154.1058f;
    s_pre1_b[1] = -0.07497578f + g * (-1.904054f);
    s_pre1_b[2] = -14.26609f + g * (-152.2017f);

    s_pre1_a[0] =  g + 1.052925f;
    s_pre1_a[1] =  s_pre1_b[1];
    s_pre1_a[2] = -0.7927873f + g * 0.9040537f;

    /* Post-Clip1 Biquad */
    s_post_b[0][0] =  7.353357f + g * 52.27153f;
    s_post_b[0][1] = -0.257996f + g * (-1.989746f);
    s_post_b[0][2] = -7.08606f + g * (-50.28179f);

    s_post_a[0][0] =  g + 0.5855147f;
    s_post_a[0][1] =  s_post_b[0][1];
    s_post_a[0][2] = -0.3182178f + g * 0.9897457f;
}

static void dr_blues_update_tone_filter(float t)
{
    s_post_b[1][0] =  0.03199012f + t * 0.5078752f;
    s_post_b[1][1] =  0.01467889f - t * 0.7827083f;
    s_post_b[1][2] = -0.01731123f + t * 0.2748331f;

    s_post_a[1][0] =  1.0f;
    s_post_a[1][1] = -1.397934f;
    s_post_a[1][2] =  0.4566494f;
}

static float dr_blues_biquad_step(float in,
                                  const float b[3],
                                  const float a[3],
                                  float x[3],
                                  float y[3])
{
    x[0] = in;
    float acc = x[0] * b[0]
              + x[1] * b[1]
              + x[2] * b[2]
              - y[1] * a[1]
              - y[2] * a[2];
    y[0] = acc / a[0];

    x[2] = x[1];
    x[1] = in;
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

static float dr_blues_rational_clip(float u)
{
    float ax  = (u < 0.0f) ? -u : u;
    float sgn = (u < 0.0f) ? -1.0f : 1.0f;
    float ax2 = ax * ax;
    float ax3 = ax * ax2;

    float num = 1.493f * ax3 + 38.78f * ax2 + 13.61f * ax;
    float den = ax3 + 36.04f * ax2 + 14.69f * ax + 52.01f;
    return (num * sgn) / den;
}

static float dr_blues_hard_clip4(float u)
{
    if (u > 4.0f) {
        return 4.0f;
    }
    if (u < -4.0f) {
        return -4.0f;
    }
    return u;
}

static float dr_blues_aa_decimate(float *buf, float u0, float u1, float u2, float u3)
{
    memmove(&buf[4], &buf[0], 36 * sizeof(float));
    buf[3] = u0;
    buf[2] = u1;
    buf[1] = u2;
    buf[0] = u3;

    float acc = 0.0f;
    for (int k = 39; k >= 0; k--) {
        acc += coeffAntiAliasing4x15k[k] * buf[k];
    }
    return acc;
}

void Dr_Blues_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = A25[knob[0]];
    s_tone_cur = B25[knob[1]];
    s_vol_cur  = A25[knob[2]];

    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;
    s_os2_x_cur  = 0.0f;
    s_os2_x_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_post_x, 0, sizeof(s_post_x));
    memset(s_post_y, 0, sizeof(s_post_y));
    memset(s_aa_buf1, 0, sizeof(s_aa_buf1));
    memset(s_aa_buf2, 0, sizeof(s_aa_buf2));

    /* Gain-dependent Pre-EQ1 and Post-Clip1 biquads */
    dr_blues_update_gain_filters(s_gain_cur);

    /* Stage 2: Fixed 3rd-order Pre-EQ2 IIR */
    s_pre2_b[0] =  0.160845f;
    s_pre2_b[1] = -0.4424081f;
    s_pre2_b[2] =  0.4033955f;
    s_pre2_b[3] = -0.1218323f;
    s_pre2_a[0] =  1.0f;
    s_pre2_a[1] = -2.732819f;
    s_pre2_a[2] =  2.466916f;
    s_pre2_a[3] = -0.7340967f;

    /* Stage 6: Tone-dependent Post-Clip2 biquad */
    dr_blues_update_tone_filter(s_tone_cur);

    /* Stage 7: Fixed Post-Tone biquad */
    s_post_b[2][0] =  1.002991f;
    s_post_b[2][1] = -1.997573f;
    s_post_b[2][2] =  0.9948746f;
    s_post_a[2][0] =  1.0f;
    s_post_a[2][1] = -1.997573f;
    s_post_a[2][2] =  0.9978653f;
}

void Dr_Blues_process(float *data,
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

    s_gain_target = A25[knob[0]];
    s_tone_target = B25[knob[1]];
    s_vol_target  = A25[knob[2]];

    /* Block-level Volume smoothing (±0.005 / block) */
    s_vol_cur = dr_blues_slew(s_vol_cur, s_vol_target, 0.005f);

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            dr_blues_update_gain_filters(s_gain_cur);
        }

        if (s_tone_cur != s_tone_target) {
            s_tone_cur = s_tone_target;
            dr_blues_update_tone_filter(s_tone_cur);
        }

        /* Stage 1: Input attenuation (*0.7) + Gain-dependent Pre-EQ1 biquad */
        float y1 = dr_blues_biquad_step(x_in * 0.7f,
                                        s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);

        /* Stage 2: Fixed 3rd-order Pre-EQ2 IIR */
        s_pre2_x[0] = y1;
        float y2 = (s_pre2_x[0] * s_pre2_b[0]
                  + s_pre2_x[1] * s_pre2_b[1]
                  + s_pre2_x[2] * s_pre2_b[2]
                  + s_pre2_x[3] * s_pre2_b[3]
                  - s_pre2_y[1] * s_pre2_a[1]
                  - s_pre2_y[2] * s_pre2_a[2]
                  - s_pre2_y[3] * s_pre2_a[3]) / s_pre2_a[0];
        s_pre2_y[0] = y2;
        s_pre2_x[3] = s_pre2_x[2];
        s_pre2_x[2] = s_pre2_x[1];
        s_pre2_x[1] = y1;
        s_pre2_y[3] = s_pre2_y[2];
        s_pre2_y[2] = s_pre2_y[1];
        s_pre2_y[1] = y2;

        /* Stage 3: 1st 4x Oversampled Rational-Polynomial Saturation + 15 kHz AA FIR */
        s_os1_x_cur = y2;
        float dx1 = (y2 - s_os1_x_prev) / 3.0f;
        float c1_0 = dr_blues_rational_clip(s_os1_x_prev);
        float c1_1 = dr_blues_rational_clip(s_os1_x_prev + dx1);
        float c1_2 = dr_blues_rational_clip(s_os1_x_prev + 2.0f * dx1);
        float c1_3 = dr_blues_rational_clip(s_os1_x_prev + 3.0f * dx1);
        float aa1  = dr_blues_aa_decimate(s_aa_buf1, c1_0, c1_1, c1_2, c1_3);
        s_os1_x_prev = y2;

        /* Stage 4: Gain-dependent Post-Clip1 biquad */
        float y3 = dr_blues_biquad_step(aa1,
                                        s_post_b[0], s_post_a[0], s_post_x[0], s_post_y[0]);

        /* Stage 5: 2nd 4x Oversampled Hard Clipper (±4.0) + 15 kHz AA FIR */
        s_os2_x_cur = y3;
        float dx2 = (y3 - s_os2_x_prev) / 3.0f;
        float c2_0 = dr_blues_hard_clip4(s_os2_x_prev);
        float c2_1 = dr_blues_hard_clip4(s_os2_x_prev + dx2);
        float c2_2 = dr_blues_hard_clip4(s_os2_x_prev + 2.0f * dx2);
        float c2_3 = dr_blues_hard_clip4(s_os2_x_prev + 3.0f * dx2);
        float aa2  = dr_blues_aa_decimate(s_aa_buf2, c2_0, c2_1, c2_2, c2_3);
        s_os2_x_prev = y3;

        /* Stage 6: Tone-dependent Post-Clip2 biquad */
        float y4 = dr_blues_biquad_step(aa2,
                                        s_post_b[1], s_post_a[1], s_post_x[1], s_post_y[1]);

        /* Stage 7: Fixed Post-Tone biquad */
        float y5 = dr_blues_biquad_step(y4,
                                        s_post_b[2], s_post_a[2], s_post_x[2], s_post_y[2]);

        /* Stage 8: Output makeup gain (0.6x) & Volume (dual-mono out) */
        float out = y5 * 0.6f * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
