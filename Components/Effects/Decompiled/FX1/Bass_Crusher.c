/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Bass Crusher (internal: BassCrusher)
 * Primary slot: FX1[32] (size 7016B)
 *   ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: 0x80780000 (unused)
 *   init: 0x00023A85 | process: 0x00023D6D
 * Alternate slots:
 *   FX2_DRV[11] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x00029E85, proc=0x0002A16D, 7016B)
 */

#include "../decompiled_effect_common.h"

/*
 * DTCM state layout (FX1_RAM base 0x20016C00, 664 bytes / 166 floats):
 *   +0x000 s_os2_x_cur      (2nd 4x oversampler current input)
 *   +0x004 s_os2_x_prev     (2nd 4x oversampler previous input)
 *   +0x008 s_os1_x_cur      (1st 4x oversampler current input)
 *   +0x00C s_os1_x_prev     (1st 4x oversampler previous input)
 *   +0x010 s_gain_target    (A25[knob[0]])
 *   +0x014 s_gain_cur       (active Gain parameter)
 *   +0x018 s_blend_target   (B25[knob[1]])
 *   +0x01C s_blend_cur      (slewed Blend parameter, ±0.005/block)
 *   +0x020 s_vol_target     (A25[knob[2]])
 *   +0x024 s_vol_cur        (slewed Volume parameter, ±0.005/block)
 *   +0x028 s_bass_target    (B25[knob[3]])
 *   +0x02C s_bass_cur       (active Bass parameter)
 *   +0x030 s_treble_target  (B25[knob[4]])
 *   +0x034 s_treble_cur     (slewed Treble parameter, ±0.0005/sample)
 *   +0x038 s_bq_b[3][3]     (feedforward coeffs for Pre-EQ1, Pre-EQ2, Post-Clip1)
 *   +0x05C s_bq_a[3][3]     (feedback coeffs for Pre-EQ1, Pre-EQ2, Post-Clip1; [2][2] unused)
 *   +0x080 s_bq_x[3][3]     (input delay lines for Pre-EQ1, Pre-EQ2, Post-Clip1)
 *   +0x0A4 s_bq_y[3][3]     (output delay lines for Pre-EQ1, Pre-EQ2, Post-Clip1)
 *   +0x0C8 s_post_iir_b[4]  (fixed 3rd-order post-AA2 IIR feedforward coeffs)
 *   +0x0D8 s_post_iir_a[3]  (fixed 3rd-order post-AA2 IIR feedback coeffs a1..a3, a0=1.0)
 *   +0x0E8 s_post_iir_x[4]  (3rd-order IIR input delay line)
 *   +0x0F8 s_post_iir_y[4]  (3rd-order IIR output delay line)
 *   +0x108 s_tone_b[5]      (4th-order Bass/Treble tone stack feedforward coeffs)
 *   +0x11C s_tone_a[5]      (4th-order Bass/Treble tone stack feedback coeffs)
 *   +0x130 s_tone_x[5]      (tone stack input delay line)
 *   +0x144 s_tone_y[5]      (tone stack output delay line)
 *   +0x158 s_aa_buf1[40]    (40-tap 15 kHz AA FIR delay line for 2nd oversampler)
 *   +0x1F8 s_aa_buf2[40]    (40-tap 15 kHz AA FIR delay line for 1st oversampler)
 */
static float s_os2_x_cur;
static float s_os2_x_prev;
static float s_os1_x_cur;
static float s_os1_x_prev;

static float s_gain_target;
static float s_gain_cur;
static float s_blend_target;
static float s_blend_cur;
static float s_vol_target;
static float s_vol_cur;
static float s_bass_target;
static float s_bass_cur;
static float s_treble_target;
static float s_treble_cur;

static float s_bq_b[3][3];
static float s_bq_a[3][3];
static float s_bq_x[3][3];
static float s_bq_y[3][3];

static float s_post_iir_b[4];
static float s_post_iir_a[3];
static float s_post_iir_x[4];
static float s_post_iir_y[4];

static float s_tone_b[5];
static float s_tone_a[5];
static float s_tone_x[5];
static float s_tone_y[5];

static float s_aa_buf1[40];
static float s_aa_buf2[40];

/* Linear slew-rate limiter */
static float bass_crusher_slew(float current, float target, float step)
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

/* Update the two Gain-dependent pre-EQ biquads (s_bq_b[0..1], s_bq_a[0..1]) */
static void bass_crusher_update_gain_pre_eq(float g)
{
    float g2 = g * g;

    /* Pre-EQ Biquad 1 */
    s_bq_b[0][0] = g2 * 17.67056f - g * 13.13541f - 8.70982f;
    s_bq_b[0][1] = g2 * (-1.999667f) + g * 2.001179f + 0.374141f;
    s_bq_b[0][2] = g2 * (-15.67089f) + g * 11.13725f + 8.332086f;

    s_bq_a[0][0] = g2 + g * 3.535147f - 5.575755f;
    s_bq_a[0][1] = s_bq_b[0][1];
    s_bq_a[0][2] = g2 * 0.9996666f - g * 5.533302f + 5.198021f;

    /* Pre-EQ Biquad 2 */
    s_bq_b[1][0] = 0.3476386f + g * 23.88749f;
    s_bq_b[1][1] = -0.01737911f + g * (-1.998489f);
    s_bq_b[1][2] = -0.3298443f + g * (-21.889f);

    s_bq_a[1][0] = g + 0.1462287f;
    s_bq_a[1][1] = s_bq_b[1][1];
    s_bq_a[1][2] = -0.1284344f + g * 0.9984894f;
}

/* Update the 4th-order Bass/Treble tone stack (sub_000245DC) */
static void bass_crusher_update_tone_stack(void)
{
    float t  = s_treble_cur;
    float b  = s_bass_cur;
    float t2 = t * t;
    float b2 = b * b;

    float t2b2 = t2 * b2;
    float t2b  = t2 * b;
    float tb2  = t * b2;
    float tb   = t * b;

    s_tone_b[0] = t2b2 * 0.38114041f - t2b * 0.53482622f - t2 * 0.7126435f
                - tb2 * 0.53482622f + tb * 0.68851203f + t
                - b2 * 0.02253194f + b * 0.03161741f + 0.042129461f;

    s_tone_b[1] = t2b2 * (-0.77406257f) + t2b * 1.060496f + t2 * 1.53975f
                + tb2 * 1.060496f - tb * 1.346929f - t * 2.1125841f
                + b2 * 0.03423686f - b * 0.0465234f - 0.069479339f;

    s_tone_b[2] = t2b2 * 0.13051981f - t2b * 0.1095815f - t2 * 0.3520827f
                - tb2 * 0.1095815f + tb * 0.088643081f + t * 0.3502678f
                + b2 * 0.0041637719f - b * 0.0094151171f - 0.0041928622f;

    s_tone_b[3] = t2b2 * 0.53658652f - t2b * 0.8230198f - t2 * 1.064797f
                - tb2 * 0.8230198f + tb * 1.109453f + t * 1.637632f
                - b2 * 0.02378791f + b * 0.036074448f + 0.048585791f;

    s_tone_b[4] = t2b2 * (-0.2741842f) + t2b * 0.40693161f + t2 * 0.58977401f
                + tb2 * 0.40693161f - tb * 0.53967899f - t * 0.87531561f
                + b2 * 0.0079192184f - b * 0.01175334f - 0.01703435f;

    s_tone_a[0] = t2b2 * 0.38114041f - t2b * 0.3049123f - t2 * 0.78887153f
                - tb2 * 0.3049123f + tb * 0.2286842f + t * 0.64634281f
                - b2 * 0.098760024f + b * 0.094253629f + 0.1891645f;

    s_tone_a[1] = t2b2 * (-0.77406257f) + t2b * 0.61925012f + t2 * 1.694562f
                + tb2 * 0.61925012f - tb * 0.4644376f - t * 1.3866121f
                + b2 * 0.18904939f - b * 0.182202f - 0.3842766f;

    s_tone_a[2] = t2b2 * 0.13051981f - t2b * 0.1044159f - t2 * 0.3781867f
                - tb2 * 0.1044159f + tb * 0.078311898f + t * 0.3077701f
                - b2 * 0.0219402f + b * 0.022772949f + 0.065390922f;

    s_tone_a[3] = t2b2 * 0.53658652f - t2b * 0.42926919f - t2 * 1.172115f
                - tb2 * 0.42926919f + tb * 0.3219519f + t * 0.95915532f
                - b2 * 0.1311052f + b * 0.1263476f + 0.26630291f;

    s_tone_a[4] = t2b2 * (-0.2741842f) + t2b * 0.2193473f + t2 * 0.64461082f
                + tb2 * 0.2193473f - tb * 0.1645105f - t * 0.52665597f
                + b2 * 0.062756047f - b * 0.06117221f - 0.136573f;
}

static float bass_crusher_hard_clip4(float u)
{
    if (u > 4.0f) {
        return 4.0f;
    }
    if (u < -4.0f) {
        return -4.0f;
    }
    return u;
}

static float bass_crusher_rational_clip(float u)
{
    float ax  = (u < 0.0f) ? -u : u;
    float sgn = (u < 0.0f) ? -1.0f : 1.0f;
    float ax2 = ax * ax;
    float ax3 = ax * ax2;

    float num = 2.314f * ax3 - 3.254f * ax2 + 4.637f * ax;
    float den = ax3 - 0.2719f * ax2 - 1.218f * ax + 4.167f;
    return (num * sgn) / den;
}

static float bass_crusher_aa_decimate(float *buf, float u0, float u1, float u2, float u3)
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

void Bass_Crusher_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = A25[knob[0]];
    s_blend_cur  = B25[knob[1]];
    s_vol_cur    = A25[knob[2]];
    s_bass_cur   = B25[knob[3]];
    s_treble_cur = B25[knob[4]];

    s_os2_x_cur  = 0.0f;
    s_os2_x_prev = 0.0f;
    s_os1_x_cur  = 0.0f;
    s_os1_x_prev = 0.0f;

    memset(s_bq_x, 0, sizeof(s_bq_x));
    memset(s_bq_y, 0, sizeof(s_bq_y));
    memset(s_post_iir_x, 0, sizeof(s_post_iir_x));
    memset(s_post_iir_y, 0, sizeof(s_post_iir_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_aa_buf1, 0, sizeof(s_aa_buf1));
    memset(s_aa_buf2, 0, sizeof(s_aa_buf2));

    bass_crusher_update_gain_pre_eq(s_gain_cur);

    /* Post-Clip1 fixed biquad (a0 = 1.0f implicit) */
    s_bq_b[2][0] =  14.36459f;
    s_bq_b[2][1] =  -1.370058f;
    s_bq_b[2][2] = -12.93392f;
    s_bq_a[2][0] =  -1.370058f; /* a1 */
    s_bq_a[2][1] =   0.4306684f; /* a2 */

    /* Post-AA2 fixed 3rd-order IIR (a0 = 1.0f implicit) */
    s_post_iir_b[0] =  0.1293731f;
    s_post_iir_b[1] = -0.1234092f;
    s_post_iir_b[2] = -0.1289666f;
    s_post_iir_b[3] =  0.1238157f;
    s_post_iir_a[0] = -0.8859221f; /* a1 */
    s_post_iir_a[1] = -0.9987336f; /* a2 */
    s_post_iir_a[2] =  0.8871885f; /* a3 */

    bass_crusher_update_tone_stack();
}

void Bass_Crusher_process(float *data,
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
    s_blend_target  = B25[knob[1]];
    s_vol_target    = A25[knob[2]];
    s_bass_target   = B25[knob[3]];
    s_treble_target = B25[knob[4]];

    /* Block-level smoothing for Volume and Blend (±0.005 / block) */
    s_vol_cur   = bass_crusher_slew(s_vol_cur,   s_vol_target,   0.005f);
    s_blend_cur = bass_crusher_slew(s_blend_cur, s_blend_target, 0.005f);

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        /* Per-sample smoothing for Treble (±0.0005 / sample) */
        s_treble_cur = bass_crusher_slew(s_treble_cur, s_treble_target, 0.0005f);

        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            bass_crusher_update_gain_pre_eq(s_gain_cur);
        }

        if (s_bass_cur != s_bass_target || s_treble_cur != s_treble_target) {
            s_bass_cur = s_bass_target;
            bass_crusher_update_tone_stack();
        }

        /* Stage 1: Gain-dependent Pre-EQ Biquad 1 */
        s_bq_x[0][0] = x_in;
        float y1 = (s_bq_x[0][0] * s_bq_b[0][0]
                  + s_bq_x[0][1] * s_bq_b[0][1]
                  + s_bq_x[0][2] * s_bq_b[0][2]
                  - s_bq_y[0][1] * s_bq_a[0][1]
                  - s_bq_y[0][2] * s_bq_a[0][2]) / s_bq_a[0][0];
        s_bq_y[0][0] = y1;
        s_bq_x[0][2] = s_bq_x[0][1];
        s_bq_x[0][1] = s_bq_x[0][0];
        s_bq_y[0][2] = s_bq_y[0][1];
        s_bq_y[0][1] = y1;

        /* Stage 2: Gain-dependent Pre-EQ Biquad 2 */
        s_bq_x[1][0] = x_in;
        float y2 = (s_bq_x[1][0] * s_bq_b[1][0]
                  + s_bq_x[1][1] * s_bq_b[1][1]
                  + s_bq_x[1][2] * s_bq_b[1][2]
                  - s_bq_y[1][1] * s_bq_a[1][1]
                  - s_bq_y[1][2] * s_bq_a[1][2]) / s_bq_a[1][0];
        s_bq_y[1][0] = y2;
        s_bq_x[1][2] = s_bq_x[1][1];
        s_bq_x[1][1] = s_bq_x[1][0];
        s_bq_y[1][2] = s_bq_y[1][1];
        s_bq_y[1][1] = y2;

        /* Stage 3: 1st 4x Oversampled Hard Clipper (±4.0) + 15 kHz AA FIR */
        s_os1_x_cur = y2;
        float dx1 = (y2 - s_os1_x_prev) / 3.0f;
        float c1_0 = bass_crusher_hard_clip4(s_os1_x_prev);
        float c1_1 = bass_crusher_hard_clip4(s_os1_x_prev + dx1);
        float c1_2 = bass_crusher_hard_clip4(s_os1_x_prev + 2.0f * dx1);
        float c1_3 = bass_crusher_hard_clip4(s_os1_x_prev + 3.0f * dx1);
        float aa1  = bass_crusher_aa_decimate(s_aa_buf2, c1_0, c1_1, c1_2, c1_3);
        s_os1_x_prev = y2;

        /* Stage 4: Fixed Post-Clip1 Biquad 3 (a0 = 1.0) */
        s_bq_x[2][0] = aa1;
        float y3 = s_bq_x[2][0] * s_bq_b[2][0]
                 + s_bq_x[2][1] * s_bq_b[2][1]
                 + s_bq_x[2][2] * s_bq_b[2][2]
                 - s_bq_y[2][1] * s_bq_a[2][0]
                 - s_bq_y[2][2] * s_bq_a[2][1];
        s_bq_y[2][0] = y3;
        s_bq_x[2][2] = s_bq_x[2][1];
        s_bq_x[2][1] = aa1;
        s_bq_y[2][2] = s_bq_y[2][1];
        s_bq_y[2][1] = y3;

        /* Stage 5: 2nd 4x Oversampled Rational-Polynomial Saturation + 15 kHz AA FIR */
        s_os2_x_cur = y3;
        float dx2 = (y3 - s_os2_x_prev) / 3.0f;
        float c2_0 = bass_crusher_rational_clip(s_os2_x_prev);
        float c2_1 = bass_crusher_rational_clip(s_os2_x_prev + dx2);
        float c2_2 = bass_crusher_rational_clip(s_os2_x_prev + 2.0f * dx2);
        float c2_3 = bass_crusher_rational_clip(s_os2_x_prev + 3.0f * dx2);
        float aa2  = bass_crusher_aa_decimate(s_aa_buf1, c2_0, c2_1, c2_2, c2_3);
        s_os2_x_prev = y3;

        /* Stage 6: Fixed 3rd-order Post-AA2 IIR (a0 = 1.0) */
        s_post_iir_x[0] = aa2;
        float y_wet = s_post_iir_x[0] * s_post_iir_b[0]
                    + s_post_iir_x[1] * s_post_iir_b[1]
                    + s_post_iir_x[2] * s_post_iir_b[2]
                    + s_post_iir_x[3] * s_post_iir_b[3]
                    - s_post_iir_y[1] * s_post_iir_a[0]
                    - s_post_iir_y[2] * s_post_iir_a[1]
                    - s_post_iir_y[3] * s_post_iir_a[2];
        s_post_iir_y[0] = y_wet;
        s_post_iir_x[3] = s_post_iir_x[2];
        s_post_iir_x[2] = s_post_iir_x[1];
        s_post_iir_x[1] = aa2;
        s_post_iir_y[3] = s_post_iir_y[2];
        s_post_iir_y[2] = s_post_iir_y[1];
        s_post_iir_y[1] = y_wet;

        /* Stage 7: Parallel Clean/Drive Blend (y1 is clean pre-EQ1 branch) */
        float mixed = y1 * (1.0f - s_blend_cur) + y_wet * s_blend_cur;

        /* Stage 8: 4th-order Bass/Treble Tone Stack IIR */
        s_tone_x[0] = mixed;
        float y_tone = (s_tone_x[0] * s_tone_b[0]
                      + s_tone_x[1] * s_tone_b[1]
                      + s_tone_x[2] * s_tone_b[2]
                      + s_tone_x[3] * s_tone_b[3]
                      + s_tone_x[4] * s_tone_b[4]
                      - s_tone_y[1] * s_tone_a[1]
                      - s_tone_y[2] * s_tone_a[2]
                      - s_tone_y[3] * s_tone_a[3]
                      - s_tone_y[4] * s_tone_a[4]) / s_tone_a[0];
        s_tone_y[0] = y_tone;
        s_tone_x[4] = s_tone_x[3];
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = mixed;
        s_tone_y[4] = s_tone_y[3];
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = y_tone;

        /* Stage 9: Output makeup gain (1.5x) & Volume (dual-mono out) */
        float out = y_tone * 1.5f * s_vol_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
