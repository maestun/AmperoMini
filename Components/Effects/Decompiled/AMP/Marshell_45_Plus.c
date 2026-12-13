/*
 * Decompiled Ampero Mini DSP Effect: Marshell 45 / Marshell 45+ (internal: Marshell45Plus)
 * Primary slot: AMP[15] (11856 bytes) | Also in: AMP[14] (Marshell45, 11300 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: None
 * Entry points: Marshell_45_Plus_init @ 0x00030F99, Marshell_45_Plus_process @ 0x000313D5
 *
 * Knobs (6):
 *   knob[0] = Volume   (0..255 -> pow3[knob[0]])
 *   knob[1] = Presence (0..255 -> pow2[knob[1]])
 *   knob[2] = Output   (0..255 -> knob[2] * 0.003921569f, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow3[knob[3]])
 *   knob[4] = Middle   (0..255 -> knob[4] * 0.003921569f)
 *   knob[5] = Treble   (0..255 -> knob[5] * 0.003921569f, slewed +-0.0001/sample)
 *
 * Architecture:
 *   Mono-in (L) -> 3x Fixed Pre-EQ Biquads -> Volume 3rd-order IIR -> 2x Fixed Pre-EQ Biquads
 *   -> (* 0.13) -> 4x Linear Oversampled Exp Clipper (+-40.0 clamp) + 40-tap 15 kHz AA FIR
 *   -> (* 0.1) -> 3rd-order Bass/Middle/Treble Tone Stack IIR
 *   -> 4x Linear Oversampled Fast-Exp Clipper (1.5 * (1 - (1 - 7|u|/1024)^1024)) + 40-tap 15 kHz AA FIR
 *   -> Presence Peaking EQ Biquad -> 4x Fixed Post-EQ Biquads -> * 0.5 * Output -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State Layout (Original base: AMP_RAM @ 0x2001B400, 956 bytes)
 * ============================================================================ */

/* Oversampling & parameter state (AMP_RAM+0x000..+0x03C) */
static float s_os1_x_cur;   /* +0x00 */
static float s_os1_x_prev;  /* +0x04 */
static float s_os2_x_cur;   /* +0x08 */
static float s_os2_x_prev;  /* +0x0C */
static float s_vol_target;  /* +0x10 */
static float s_vol_prev;    /* +0x14 */
static float s_bass_target; /* +0x18 */
static float s_bass_prev;   /* +0x1C */
static float s_mid_target;  /* +0x20 */
static float s_mid_prev;    /* +0x24 */
static float s_treb_target; /* +0x28 */
static float s_treb_cur;    /* +0x2C */
static float s_pres_target; /* +0x30 */
static float s_pres_prev;   /* +0x34 */
static float s_out_target;  /* +0x38 */
static float s_out_cur;     /* +0x3C */

/* Fixed Biquad Denominator Pairs (a0 = 1.0 implicit, AMP_RAM+0x040..+0x084) */
static float s_pre1_a[2];   /* +0x40..+0x44 */
static float s_pre2_a[2];   /* +0x48..+0x4C */
static float s_pre3_a[2];   /* +0x50..+0x54 */
static float s_pre4_a[2];   /* +0x58..+0x5C */
static float s_pre5_a[2];   /* +0x60..+0x64 */
static float s_post2_a[2];  /* +0x68..+0x6C */
static float s_post3_a[2];  /* +0x70..+0x74 */
static float s_post4_a[2];  /* +0x78..+0x7C */
static float s_post5_a[2];  /* +0x80..+0x84 */

/* Stages 1-3: Fixed Pre-EQ Biquads 1..3 (AMP_RAM+0x088..+0x0F0) */
static float s_pre1_b[3];   /* +0x88..+0x90 */
static float s_pre1_x[3];   /* +0x94..+0x9C */
static float s_pre1_y[3];   /* +0xA0..+0xA8 */
static float s_pre2_b[3];   /* +0xAC..+0xB4 */
static float s_pre2_x[3];   /* +0xB8..+0xC0 */
static float s_pre2_y[3];   /* +0xC4..+0xCC */
static float s_pre3_b[3];   /* +0xD0..+0xD8 */
static float s_pre3_x[3];   /* +0xDC..+0xE4 */
static float s_pre3_y[3];   /* +0xE8..+0xF0 */

/* Stage 4: Volume 3rd-order IIR (AMP_RAM+0x0F4..+0x130) */
static float s_vol_b[4];    /* +0xF4..+0x100 */
static float s_vol_a[4];    /* +0x104..+0x110 */
static float s_vol_x[4];    /* +0x114..+0x120 */
static float s_vol_y[4];    /* +0x124..+0x130 */

/* Stages 5-6: Fixed Pre-EQ Biquads 4..5 (AMP_RAM+0x134..+0x178) */
static float s_pre4_b[3];   /* +0x134..+0x13C */
static float s_pre4_x[3];   /* +0x140..+0x148 */
static float s_pre4_y[3];   /* +0x14C..+0x154 */
static float s_pre5_b[3];   /* +0x158..+0x160 */
static float s_pre5_x[3];   /* +0x164..+0x16C */
static float s_pre5_y[3];   /* +0x170..+0x178 */

/* Stage 8: 3rd-order Tone Stack IIR (AMP_RAM+0x17C..+0x1B8) */
static float s_tone_b[4];   /* +0x17C..+0x188 */
static float s_tone_a[4];   /* +0x18C..+0x198 */
static float s_tone_x[4];   /* +0x19C..+0x1A8 */
static float s_tone_y[4];   /* +0x1AC..+0x1B8 */

/* Stage 10a: Presence Peaking EQ Biquad (AMP_RAM+0x1BC..+0x1E8) */
static float s_pres_b[3];   /* +0x1BC..+0x1C4 */
static float s_pres_a[3];   /* +0x1C8..+0x1D0 */
static float s_pres_x[3];   /* +0x1D4..+0x1DC */
static float s_pres_y[3];   /* +0x1E0..+0x1E8 */

/* Stages 10b-10e: Fixed Post-EQ Biquads 2..5 (AMP_RAM+0x1EC..+0x278) */
static float s_post2_b[3];  /* +0x1EC..+0x1F4 */
static float s_post2_x[3];  /* +0x1F8..+0x200 */
static float s_post2_y[3];  /* +0x204..+0x20C */
static float s_post3_b[3];  /* +0x210..+0x218 */
static float s_post3_x[3];  /* +0x21C..+0x224 */
static float s_post3_y[3];  /* +0x228..+0x230 */
static float s_post4_b[3];  /* +0x234..+0x23C */
static float s_post4_x[3];  /* +0x240..+0x248 */
static float s_post4_y[3];  /* +0x24C..+0x254 */
static float s_post5_b[3];  /* +0x258..+0x260 */
static float s_post5_x[3];  /* +0x264..+0x26C */
static float s_post5_y[3];  /* +0x270..+0x278 */

/* Stages 7 & 9: 40-tap 15 kHz AA Decimation FIR Buffers (AMP_RAM+0x27C..+0x3B8) */
static float s_aa1_buf[40]; /* +0x27C..+0x318 */
static float s_aa2_buf[40]; /* +0x31C..+0x3B8 */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

/* sub_00031F18: Volume 3rd-order IIR coefficients */
static void update_vol_coeffs(float v)
{
    float v2 = v * v;

    s_vol_b[0] = v2 - v * 1.113379f;
    s_vol_b[1] = v2 * (-2.845045f) + v * 2.940855f;
    s_vol_b[2] = v2 * 2.690091f - v * 2.576712f;
    s_vol_b[3] = v2 * (-0.8450453f) + v * 0.7492352f;

    s_vol_a[0] = v2 - v * 0.9994331f - 0.1140099f;
    s_vol_a[1] = v2 * (-2.845045f) + v * 2.844566f + 0.09621494f;
    s_vol_a[2] = v2 * 2.690091f - v * 2.690658f + 0.1139899f;
    s_vol_a[3] = v2 * (-0.8450453f) + v * 0.8455244f - 0.09623486f;
}

/* sub_00032020: 3rd-order Bass/Middle/Treble Tone Stack IIR coefficients */
static void update_tone_coeffs(void)
{
    float b = s_bass_prev;
    float m = s_mid_prev;
    float t = s_treb_cur;
    float bm = b * m;
    float bt = b * t;
    float mt = m * t;
    float m2 = m * m;

    s_tone_b[0] = b * 0.01293493f + m * 0.01585626f + t * 0.02613953f
                + bm * 0.6224268f + bt - mt * 0.025f - m2 * 0.01556067f + 0.000409539f;
    s_tone_b[1] = mt * 0.075f - m * 0.04309267f - t * 0.07612805f - bm * 1.715284f
                - bt * 0.4704304f - b * 0.01293493f + m2 * 0.0428821f - 0.0003233732f;
    s_tone_b[2] = m * 0.0387866f - b * 0.01293493f + t * 0.07386047f + bm * 1.563288f
                + bt * 0.4704304f - mt * 0.075f - m2 * 0.03908219f - 0.000409539f;
    s_tone_b[3] = b * 0.01293493f - m * 0.01155019f - t * 0.02387195f - bm * 0.4704304f
                - bt + mt * 0.025f + m2 * 0.01176076f + 0.0003233732f;

    s_tone_a[0] = b * 1.18435f - m * 0.01334295f + bm * 0.6224268f - m2 * 0.01556067f + 0.03093968f;
    s_tone_a[1] = m * 0.03610654f - b * 3.180903f - bm * 1.715284f + m2 * 0.0428821f - 0.0804573f;
    s_tone_a[2] = b * 2.81565f - m * 0.03201419f + bm * 1.563288f - m2 * 0.03908219f + 0.06906418f;
    s_tone_a[3] = m * 0.009250599f - b * 0.8190966f - bm * 0.4704304f + m2 * 0.01176076f - 0.01953884f;
}

/* sub_0003226C: Presence Peaking EQ Biquad (w0 = 2.661164 rad, Q = 0.15, gain = 0..22.7 dB) */
static void update_pres_coeffs(float pres)
{
    float A = powf(10.0f, (pres * 22.7f) / 40.0f);
    float w0 = 2.661164f;
    float alpha = sinf(w0) / 0.3f;
    float neg2cos = -2.0f * cosf(w0);

    s_pres_b[0] = 1.0f + alpha * A;
    s_pres_b[1] = neg2cos;
    s_pres_b[2] = 1.0f - alpha * A;

    float alpha_div_A = alpha / A;
    s_pres_a[0] = 1.0f + alpha_div_A;
    s_pres_a[1] = neg2cos;
    s_pres_a[2] = 1.0f - alpha_div_A;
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

static float process_biquad_a0_1(float x0, const float b[3], const float a[2], float x[3], float y[3])
{
    x[0] = x0;
    float y0 = b[0] * x[0] + b[1] * x[1] + b[2] * x[2] - a[0] * y[1] - a[1] * y[2];
    x[2] = x[1];
    x[1] = x0;
    y[2] = y[1];
    y[1] = y0;
    y[0] = y0;
    return y0;
}

static float process_iir3(float x0, const float b[4], const float a[4], float x[4], float y[4])
{
    x[0] = x0;
    float acc = b[0] * x[0] + b[1] * x[1] + b[2] * x[2] + b[3] * x[3]
              - a[1] * y[1] - a[2] * y[2] - a[3] * y[3];
    float y0 = acc / a[0];
    x[3] = x[2];
    x[2] = x[1];
    x[1] = x[0];
    y[3] = y[2];
    y[2] = y[1];
    y[1] = y0;
    y[0] = y0;
    return y0;
}

static float waveshape_stage1(float u)
{
    float abs_u = (u < 0.0f) ? -u : u;
    if (u >= 40.0f) {
        return 40.0f;
    }
    if (u <= -40.0f) {
        return -40.0f;
    }
    float sat = 1.0f - expf(-0.2f * abs_u);
    return (u > 0.0f) ? (sat * 40.0f) : (sat * -40.0f);
}

static float waveshape_stage2(float u)
{
    float abs_u = (u < 0.0f) ? -u : u;
    if (u >= 1.5f) {
        return 1.5f;
    }
    if (u <= -1.5f) {
        return -1.5f;
    }
    /* Fast exp(-7 * |u|) via (1 - 7 * |u| / 1024)^1024 */
    float t = 1.0f + (-7.0f * abs_u) * 0.0009765625f;
    for (int p = 0; p < 10; p++) {
        t *= t;
    }
    float sat = 1.0f - t;
    return (u > 0.0f) ? (sat * 1.5f) : (sat * -1.5f);
}

static float decimate_aa4x15k(const float ws[4], float buf[40])
{
    memmove(&buf[4], &buf[0], 36 * sizeof(float));
    buf[3] = ws[0];
    buf[2] = ws[1];
    buf[1] = ws[2];
    buf[0] = ws[3];

    float acc = 0.0f;
    for (int k = 39; k >= 0; k--) {
        acc += coeffAntiAliasing4x15k[k] * buf[k];
    }
    return acc;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Marshell_45_Plus_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_prev = pow3[knob[0]];
    s_pres_prev = pow2[knob[1]];
    s_out_cur = (float)knob[2] * 0.003921569f;
    s_bass_prev = pow3[knob[3]];
    s_mid_prev = (float)knob[4] * 0.003921569f;
    s_treb_cur = (float)knob[5] * 0.003921569f;

    s_os1_x_cur = 0.0f;
    s_os1_x_prev = 0.0f;
    s_os2_x_cur = 0.0f;
    s_os2_x_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_pre3_x, 0, sizeof(s_pre3_x));
    memset(s_pre3_y, 0, sizeof(s_pre3_y));
    memset(s_vol_x, 0, sizeof(s_vol_x));
    memset(s_vol_y, 0, sizeof(s_vol_y));
    memset(s_pre4_x, 0, sizeof(s_pre4_x));
    memset(s_pre4_y, 0, sizeof(s_pre4_y));
    memset(s_pre5_x, 0, sizeof(s_pre5_x));
    memset(s_pre5_y, 0, sizeof(s_pre5_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_post3_x, 0, sizeof(s_post3_x));
    memset(s_post3_y, 0, sizeof(s_post3_y));
    memset(s_post4_x, 0, sizeof(s_post4_x));
    memset(s_post4_y, 0, sizeof(s_post4_y));
    memset(s_post5_x, 0, sizeof(s_post5_x));
    memset(s_post5_y, 0, sizeof(s_post5_y));
    memset(s_aa1_buf, 0, sizeof(s_aa1_buf));
    memset(s_aa2_buf, 0, sizeof(s_aa2_buf));

    /* Pre-EQ Biquads 1..3 */
    s_pre1_b[0] = 8.77729f;
    s_pre1_b[1] = -12.00028f;
    s_pre1_b[2] = 4.11549f;
    s_pre1_a[0] = -1.672773f;
    s_pre1_a[1] = 0.6729386f;

    s_pre2_b[0] = 6.998212f;
    s_pre2_b[1] = 9.254746f;
    s_pre2_b[2] = 2.73506f;
    s_pre2_a[0] = -0.9045531f;
    s_pre2_a[1] = 0.1522906f;

    s_pre3_b[0] = 11.6897f;
    s_pre3_b[1] = -12.00028f;
    s_pre3_b[2] = 0.3121885f;
    s_pre3_a[0] = 0.878456f;
    s_pre3_a[1] = 0.0216278f;

    update_vol_coeffs(s_vol_prev);

    /* Pre-EQ Biquads 4..5 */
    s_pre4_b[0] = 1.42867f;
    s_pre4_b[1] = -1.277978f;
    s_pre4_b[2] = 0.0114836f;
    s_pre4_a[0] = -0.8097989f;
    s_pre4_a[1] = 0.0099058f;

    s_pre5_b[0] = 1.42867f;
    s_pre5_b[1] = 0.11004f;
    s_pre5_b[2] = 0.0001405f;
    s_pre5_a[0] = 0.3479484f;
    s_pre5_a[1] = 0.3916395f;

    update_tone_coeffs();
    update_pres_coeffs(s_pres_prev);

    /* Post-EQ Biquads 2..5 */
    s_post2_b[0] = 0.7043406f;
    s_post2_b[1] = -1.177582f;
    s_post2_b[2] = 0.4734121f;
    s_post2_a[0] = -1.33811f;
    s_post2_a[1] = 0.3537903f;

    s_post3_b[0] = 1.136553f;
    s_post3_b[1] = -1.177582f;
    s_post3_b[2] = 0.0781216f;
    s_post3_a[0] = -1.038368f;
    s_post3_a[1] = 0.0397717f;

    s_post4_b[0] = 1.177582f;
    s_post4_b[1] = 0.0307937f;
    s_post4_b[2] = 0.3011942f;
    s_post4_a[0] = 0.7462798f;
    s_post4_a[1] = 0.4583994f;

    s_post5_b[0] = 1.177582f;
    s_post5_b[1] = 0.6003372f;
    s_post5_b[2] = 0.0830306f;
    s_post5_a[0] = -0.2796038f;
    s_post5_a[1] = 0.0102194f;
}

void Marshell_45_Plus_process(float *data,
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

    s_vol_target = pow3[knob[0]];
    s_pres_target = pow2[knob[1]];
    s_out_target = (float)knob[2] * 0.003921569f;
    s_bass_target = pow3[knob[3]];
    s_mid_target = (float)knob[4] * 0.003921569f;
    s_treb_target = (float)knob[5] * 0.003921569f;

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_out_cur = slew_towards(s_out_cur, s_out_target, 0.0001f);
        s_treb_cur = slew_towards(s_treb_cur, s_treb_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_vol_prev != s_vol_target) {
            s_vol_prev = s_vol_target;
            update_vol_coeffs(s_vol_target);
        }
        if (s_treb_cur != s_treb_target || s_bass_prev != s_bass_target || s_mid_prev != s_mid_target) {
            s_bass_prev = s_bass_target;
            s_mid_prev = s_mid_target;
            update_tone_coeffs();
        }
        if (s_pres_prev != s_pres_target) {
            s_pres_prev = s_pres_target;
            update_pres_coeffs(s_pres_target);
        }

        /* Stages 1-3: Fixed Pre-EQ Biquads 1..3 */
        float y = process_biquad_a0_1(x_in, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        y = process_biquad_a0_1(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
        y = process_biquad_a0_1(y, s_pre3_b, s_pre3_a, s_pre3_x, s_pre3_y);

        /* Stage 4: Volume 3rd-order IIR */
        y = process_iir3(y, s_vol_b, s_vol_a, s_vol_x, s_vol_y);

        /* Stages 5-6: Fixed Pre-EQ Biquads 4..5 */
        y = process_biquad_a0_1(y, s_pre4_b, s_pre4_a, s_pre4_x, s_pre4_y);
        y = process_biquad_a0_1(y, s_pre5_b, s_pre5_a, s_pre5_x, s_pre5_y);

        /* Stage 7: (* 0.13) -> 4x Oversampled Exponential Clipper 1 (+-40 clamp) + AA FIR 1 */
        float os1_cur = y * 0.13f;
        s_os1_x_cur = os1_cur;
        float os1_prev = s_os1_x_prev;
        float dx1 = (os1_cur - os1_prev) / 3.0f;
        float ws1[4];
        ws1[0] = waveshape_stage1(os1_prev);
        ws1[1] = waveshape_stage1(os1_prev + dx1);
        ws1[2] = waveshape_stage1(os1_prev + 2.0f * dx1);
        ws1[3] = waveshape_stage1(os1_prev + 3.0f * dx1);
        float aa1_y = decimate_aa4x15k(ws1, s_aa1_buf);
        s_os1_x_prev = s_os1_x_cur;

        /* Stage 8: (* 0.1) -> 3rd-order Bass/Middle/Treble Tone Stack */
        float tone_y = process_iir3(aa1_y * 0.1f, s_tone_b, s_tone_a, s_tone_x, s_tone_y);

        /* Stage 9: 4x Oversampled Fast-Exp Clipper 2 (+-1.5 clamp) + AA FIR 2 */
        s_os2_x_cur = tone_y;
        float os2_prev = s_os2_x_prev;
        float dx2 = (tone_y - os2_prev) / 3.0f;
        float ws2[4];
        ws2[0] = waveshape_stage2(os2_prev);
        ws2[1] = waveshape_stage2(os2_prev + dx2);
        ws2[2] = waveshape_stage2(os2_prev + 2.0f * dx2);
        ws2[3] = waveshape_stage2(os2_prev + 3.0f * dx2);
        float aa2_y = decimate_aa4x15k(ws2, s_aa2_buf);
        s_os2_x_prev = s_os2_x_cur;

        /* Stage 10a: Presence Peaking EQ Biquad */
        s_pres_x[0] = aa2_y;
        float pres_acc = s_pres_b[0] * s_pres_x[0] + s_pres_b[1] * s_pres_x[1] + s_pres_b[2] * s_pres_x[2]
                       - s_pres_a[1] * s_pres_y[1] - s_pres_a[2] * s_pres_y[2];
        float pres_y = pres_acc / s_pres_a[0];
        s_pres_x[2] = s_pres_x[1];
        s_pres_x[1] = aa2_y;
        s_pres_y[2] = s_pres_y[1];
        s_pres_y[1] = pres_y;
        s_pres_y[0] = pres_y;

        /* Stages 10b-10e: Fixed Post-EQ Biquads 2..5 */
        y = process_biquad_a0_1(pres_y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        y = process_biquad_a0_1(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
        y = process_biquad_a0_1(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
        y = process_biquad_a0_1(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);

        /* Stage 11: Output scaling (dual-mono) */
        float out = y * 0.5f * s_out_cur;
        data[i] = out;
        data[i + 1] = out;
    }
}
