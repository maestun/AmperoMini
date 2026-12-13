/*
 * Decompiled Ampero Mini DSP Effect: Liquid C (internal: LiquidC)
 * Primary slot: FX3_MOD[2] (3300 bytes)  |  Also in: FX1[39], FX2_DRV[39]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: unused
 * Entry points: Liquid_C_init @ 0x000405A5, Liquid_C_process @ 0x000408CD
 *
 * Architecture:
 *   Roland Dimension C / Boss DC-2 style 4-mode spatial stereo chorus with
 *   3rd-order input conditioning, 1st-order dry LPF blend, 3rd-order BBD
 *   anti-aliasing & reconstruction filters, dual complementary triangle LFOs
 *   modulating two 430-sample delay lines, asymmetric L/R HPF wet mixing,
 *   and a cross-coupled stereo spatial feedback matrix:
 *     - Mode knob[0] (0..3) selects LFO rate (1.794e-5 or 2.372e-5) & depth (0.5, 0.733, 0.9, 1.0)
 *     - Pre-filter 1 (3rd-order IIR) -> dry path (1.42x) + Pre-filter 2 (1st-order LPF, +0.214x dry)
 *     - 3rd-order AA IIR -> two 430-sample delay lines (165 + 263 * lfo[1,2] * depth)
 *     - 3rd-order post-delay reconstruction IIRs -> 3 1st-order HPFs
 *     - L sum = dry + 1.23 * (hp1(wet1) + 1.2 * hp3(wet2))
 *     - R sum = dry + 1.23 * hp2(wet2)
 *     - Cross-coupled stereo output matrix: L/R output biquads with cross-channel HPF feedback
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original base: FX3_MOD_RAM = 0x2001E000)
 * ============================================================================ */

static float   s_lfo_depth;         /* FX3_MOD_RAM+0x000 */
static float   s_lfo_inc;           /* FX3_MOD_RAM+0x004 */
static float   s_lfo1_dir;          /* FX3_MOD_RAM+0x008 (+1.0 / -1.0) */
static float   s_lfo2_dir;          /* FX3_MOD_RAM+0x00C (-1.0 / +1.0) */
static float   s_lfo1_val;          /* FX3_MOD_RAM+0x010 (0.0 .. 1.0) */
static float   s_lfo2_val;          /* FX3_MOD_RAM+0x014 (0.0 .. 1.0) */
static float   s_init_one_a;        /* FX3_MOD_RAM+0x018 */
static float   s_init_one_b;        /* FX3_MOD_RAM+0x01C */
static float   s_pre2_a1;           /* FX3_MOD_RAM+0x020 */
static float   s_hp1_a1;            /* FX3_MOD_RAM+0x024 */
static float   s_hp3_a1;            /* FX3_MOD_RAM+0x028 */
static float   s_mode_target;       /* FX3_MOD_RAM+0x02C */
static float   s_mode_cur;          /* FX3_MOD_RAM+0x030 */

static int32_t s_delay_w_1;         /* FX3_MOD_RAM+0x034 */
static int32_t s_delay_w_2;         /* FX3_MOD_RAM+0x038 */
static int32_t s_delay_r_1;         /* FX3_MOD_RAM+0x03C */
static int32_t s_delay_r_2;         /* FX3_MOD_RAM+0x040 */

static float   s_pre2_b[2];         /* FX3_MOD_RAM+0x044..0x048 */
static float   s_pre2_x[2];         /* FX3_MOD_RAM+0x04C..0x050 */
static float   s_pre2_y[2];         /* FX3_MOD_RAM+0x054..0x058 */

static float   s_hp1_b[2];          /* FX3_MOD_RAM+0x05C..0x060 */
static float   s_hp1_x[2];          /* FX3_MOD_RAM+0x064..0x068 */
static float   s_hp1_y[2];          /* FX3_MOD_RAM+0x06C..0x070 */
static float   s_hp2_x[2];          /* FX3_MOD_RAM+0x074..0x078 */
static float   s_hp2_y[2];          /* FX3_MOD_RAM+0x07C..0x080 */
static float   s_hp3_b[2];          /* FX3_MOD_RAM+0x084..0x088 */
static float   s_hp3_x[2];          /* FX3_MOD_RAM+0x08C..0x090 */
static float   s_hp3_y[2];          /* FX3_MOD_RAM+0x094..0x098 */

static float   s_out1_a[2];         /* FX3_MOD_RAM+0x09C..0x0A0 */
static float   s_out2_a[2];         /* FX3_MOD_RAM+0x0A4..0x0A8 */

static float   s_delay_buf_1[430];  /* FX3_MOD_RAM+0x0AC..0x763 */
static float   s_delay_buf_2[430];  /* FX3_MOD_RAM+0x764..0xE1B */

static float   s_pre1_b[4];         /* FX3_MOD_RAM+0xE1C..0xE2B */
static float   s_pre1_a[3];         /* FX3_MOD_RAM+0xE2C..0xE37 */
static float   s_pre1_x[4];         /* FX3_MOD_RAM+0xE38..0xE47 */
static float   s_pre1_y[4];         /* FX3_MOD_RAM+0xE48..0xE57 */

static float   s_aa_b[4];           /* FX3_MOD_RAM+0xE58..0xE67 */
static float   s_aa_a[3];           /* FX3_MOD_RAM+0xE68..0xE73 */
static float   s_aa_x[4];           /* FX3_MOD_RAM+0xE74..0xE83 */
static float   s_aa_y[4];           /* FX3_MOD_RAM+0xE84..0xE93 */

static float   s_post1_x[4];        /* FX3_MOD_RAM+0xE94..0xEA3 */
static float   s_post1_y[4];        /* FX3_MOD_RAM+0xEA4..0xEB3 */
static float   s_post2_x[4];        /* FX3_MOD_RAM+0xEB4..0xEC3 */
static float   s_post2_y[4];        /* FX3_MOD_RAM+0xEC4..0xED3 */

static float   s_out1_b[3];         /* FX3_MOD_RAM+0xED4..0xEDF */
static float   s_out1_l_x[3];       /* FX3_MOD_RAM+0xEE0..0xEEB */
static float   s_out1_l_y[3];       /* FX3_MOD_RAM+0xEEC..0xEF7 */
static float   s_out1_r_x[3];       /* FX3_MOD_RAM+0xEF8..0xF03 */
static float   s_out1_r_y[3];       /* FX3_MOD_RAM+0xF04..0xF0F */

static float   s_out2_b[3];         /* FX3_MOD_RAM+0xF10..0xF1B */
static float   s_out2_l_x[3];       /* FX3_MOD_RAM+0xF1C..0xF27 */
static float   s_out2_l_y[3];       /* FX3_MOD_RAM+0xF28..0xF33 */
static float   s_out2_r_x[3];       /* FX3_MOD_RAM+0xF34..0xF3F */
static float   s_out2_r_y[3];       /* FX3_MOD_RAM+0xF40..0xF4B */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float liquid_c_iir1_step(const float b[2], float a1,
                                float x_buf[2], float y_buf[2], float x)
{
    x_buf[0] = x;
    float y = b[0] * x + b[1] * x_buf[1] - a1 * y_buf[1];
    y_buf[0] = y;
    x_buf[1] = x;
    y_buf[1] = y;
    return y;
}

static float liquid_c_biquad_step(const float b[3], const float a[2],
                                  float x_buf[3], float y_buf[3], float x)
{
    x_buf[0] = x;
    float y = b[0] * x
            + b[1] * x_buf[1]
            + b[2] * x_buf[2]
            - a[0] * y_buf[1]
            - a[1] * y_buf[2];
    y_buf[0] = y;
    x_buf[2] = x_buf[1];
    x_buf[1] = x;
    y_buf[2] = y_buf[1];
    y_buf[1] = y;
    return y;
}

static float liquid_c_iir3_step(const float b[4], const float a[3],
                                float x_buf[4], float y_buf[4], float x)
{
    x_buf[0] = x;
    float y = b[0] * x
            + b[1] * x_buf[1]
            + b[2] * x_buf[2]
            + b[3] * x_buf[3]
            - a[0] * y_buf[1]
            - a[1] * y_buf[2]
            - a[2] * y_buf[3];
    y_buf[0] = y;
    x_buf[3] = x_buf[2];
    x_buf[2] = x_buf[1];
    x_buf[1] = x;
    y_buf[3] = y_buf[2];
    y_buf[2] = y_buf[1];
    y_buf[1] = y;
    return y;
}

static float liquid_c_delay_rw(float *buf, int32_t *w_idx, int32_t *r_idx,
                               float sample, float delay_samples)
{
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    buf[*w_idx] = sample;
    (*w_idx)++;
    if (*w_idx >= 430) {
        *w_idx = 0;
    }

    int32_t idx = *w_idx - d_int;
    if (idx < 0) {
        idx += 430;
    }
    *r_idx = idx;
    float s_a = buf[idx];

    idx--;
    if (idx < 0) {
        idx += 430;
    }
    *r_idx = idx;
    float s_b = buf[idx];

    return s_b * frac + s_a * (1.0f - frac);
}

static void liquid_c_step_tri_lfo(float *val, float *dir, float inc)
{
    *val += (*dir) * inc;
    if (*val >= 1.0f) {
        *dir = -1.0f;
        *val = 1.0f;
    } else if (*val < 0.0f) {
        *dir = 1.0f;
        *val = 0.0f;
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Liquid_C_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mode_cur = (float)knob[0];

    s_lfo1_dir   =  1.0f;
    s_lfo2_dir   = -1.0f;
    s_lfo1_val   =  0.0f;
    s_lfo2_val   =  1.0f;
    s_init_one_a =  1.0f;
    s_init_one_b =  1.0f;

    s_delay_w_1 = 0;
    s_delay_w_2 = 0;
    s_delay_r_1 = 0;
    s_delay_r_2 = 0;

    memset(s_delay_buf_1, 0, sizeof(s_delay_buf_1));
    memset(s_delay_buf_2, 0, sizeof(s_delay_buf_2));

    s_pre2_x[0] = 0.0f;
    s_pre2_x[1] = 0.0f;
    s_pre2_y[0] = 0.0f;
    s_pre2_y[1] = 0.0f;

    s_hp1_x[0] = 0.0f; s_hp1_x[1] = 0.0f;
    s_hp1_y[0] = 0.0f; s_hp1_y[1] = 0.0f;
    s_hp2_x[0] = 0.0f; s_hp2_x[1] = 0.0f;
    s_hp2_y[0] = 0.0f; s_hp2_y[1] = 0.0f;
    s_hp3_x[0] = 0.0f; s_hp3_x[1] = 0.0f;
    s_hp3_y[0] = 0.0f; s_hp3_y[1] = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_aa_x, 0, sizeof(s_aa_x));
    memset(s_aa_y, 0, sizeof(s_aa_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));

    memset(s_out1_l_x, 0, sizeof(s_out1_l_x));
    memset(s_out1_l_y, 0, sizeof(s_out1_l_y));
    memset(s_out1_r_x, 0, sizeof(s_out1_r_x));
    memset(s_out1_r_y, 0, sizeof(s_out1_r_y));
    memset(s_out2_l_x, 0, sizeof(s_out2_l_x));
    memset(s_out2_l_y, 0, sizeof(s_out2_l_y));
    memset(s_out2_r_x, 0, sizeof(s_out2_r_x));
    memset(s_out2_r_y, 0, sizeof(s_out2_r_y));

    /* 3rd-order input conditioning filter */
    s_pre1_b[0] = -2.073246f;
    s_pre1_b[1] =  1.904416f;
    s_pre1_b[2] =  2.073208f;
    s_pre1_b[3] = -1.904454f;
    s_pre1_a[0] = -0.9702294f;
    s_pre1_a[1] = -0.4213815f;
    s_pre1_a[2] =  0.3917196f;

    /* 1st-order lowpass pre-filter (also tapped for dry blend) */
    s_pre2_b[0] =  0.007521783f;
    s_pre2_b[1] =  0.007521783f;
    s_pre2_a1   = -0.9849564f;

    /* 3rd-order BBD anti-aliasing / reconstruction filter (shared coefficients) */
    s_aa_b[0] = 0.3446668f;
    s_aa_b[1] = 1.034f;
    s_aa_b[2] = 1.034f;
    s_aa_b[3] = 0.3446668f;
    s_aa_a[0] = 0.9776689f;
    s_aa_a[1] = 0.5547262f;
    s_aa_a[2] = 0.2249393f;

    /* Wet high-pass filters */
    s_hp1_b[0] =  0.9867755f;
    s_hp1_b[1] = -0.9867755f;
    s_hp1_a1   = -0.973551f;

    s_hp3_b[0] =  0.9841059f;
    s_hp3_b[1] = -0.9841059f;
    s_hp3_a1   = -0.9682118f;

    /* Stereo cross-coupled output biquads */
    s_out1_b[0] = -0.2007469f;
    s_out1_b[1] = -0.07802966f;
    s_out1_b[2] =  0.1227173f;
    s_out1_a[0] =  0.01500791f;
    s_out1_a[1] = -0.8589486f;

    s_out2_b[0] = -1.243918f;
    s_out2_b[1] =  2.382168f;
    s_out2_b[2] = -1.13825f;
    s_out2_a[0] = -1.405728f;
    s_out2_a[1] =  0.4211772f;
}

void Liquid_C_process(float *data,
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

    float mode_f = (float)knob[0];
    s_mode_target = mode_f;
    s_mode_cur    = mode_f;

    if (frameSize <= 0) {
        return;
    }

    float lfo_depth = s_lfo_depth;
    float lfo_inc   = s_lfo_inc;
    float lfo1_val  = s_lfo1_val;
    float lfo2_val  = s_lfo2_val;
    float lfo1_dir  = s_lfo1_dir;
    float lfo2_dir  = s_lfo2_dir;

    for (int32_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        /* Pre-filter 1 (3rd-order) & Pre-filter 2 (1st-order LPF) */
        float y_pre1 = liquid_c_iir3_step(s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y, x_in);
        float y_pre2 = liquid_c_iir1_step(s_pre2_b, s_pre2_a1, s_pre2_x, s_pre2_y, y_pre1);

        float dry_main = y_pre1 * 1.42f;
        float dry_low  = y_pre2 * 0.214f;

        /* 3rd-order BBD anti-aliasing filter */
        float aa_out = liquid_c_iir3_step(s_aa_b, s_aa_a, s_aa_x, s_aa_y, y_pre2);

        /* Mode selection (0..3) */
        if (mode_f == 0.0f) {
            lfo_inc   = 1.7939175e-05f;
            lfo_depth = 0.5f;
        } else if (mode_f == 1.0f) {
            lfo_inc   = 1.7939175e-05f;
            lfo_depth = 0.7333333f;
        } else if (mode_f == 2.0f) {
            lfo_inc   = 2.37232e-05f;
            lfo_depth = 0.9f;
        } else if (mode_f == 3.0f) {
            lfo_inc   = 2.37232e-05f;
            lfo_depth = 1.0f;
        }

        /* Complementary triangle LFOs (0.0 .. 1.0) */
        liquid_c_step_tri_lfo(&lfo1_val, &lfo1_dir, lfo_inc);
        liquid_c_step_tri_lfo(&lfo2_val, &lfo2_dir, lfo_inc);

        float delay1_samples = 150.0f + (15.0f + (263.0f * lfo1_val) * lfo_depth);
        float delay2_samples = 150.0f + (15.0f + (263.0f * lfo2_val) * lfo_depth);

        /* Modulated 430-sample delay lines */
        float del1 = liquid_c_delay_rw(s_delay_buf_1, &s_delay_w_1, &s_delay_r_1,
                                       aa_out, delay1_samples);
        float del2 = liquid_c_delay_rw(s_delay_buf_2, &s_delay_w_2, &s_delay_r_2,
                                       aa_out, delay2_samples);

        /* Post-delay 3rd-order reconstruction filters */
        float post1 = liquid_c_iir3_step(s_aa_b, s_aa_a, s_post1_x, s_post1_y, del1);
        float post2 = liquid_c_iir3_step(s_aa_b, s_aa_a, s_post2_x, s_post2_y, del2);

        /* Wet high-pass filters */
        float hp1_out = liquid_c_iir1_step(s_hp1_b, s_hp1_a1, s_hp1_x, s_hp1_y, post1);
        float hp2_out = liquid_c_iir1_step(s_hp1_b, s_hp1_a1, s_hp2_x, s_hp2_y, post2);
        float hp3_out = liquid_c_iir1_step(s_hp3_b, s_hp3_a1, s_hp3_x, s_hp3_y, post2);

        /* Asymmetric Dimension-C wet/dry mix */
        float dry_sum = dry_main + dry_low;
        float wet_l   = hp1_out + hp3_out * 1.2f;
        float mix_l   = dry_sum + wet_l * 1.23f;
        float mix_r   = dry_sum + hp2_out * 1.23f;

        /* Cross-coupled stereo spatial matrix */
        float out1_l = liquid_c_biquad_step(s_out1_b, s_out1_a, s_out1_l_x, s_out1_l_y,
                                            mix_l - s_out2_r_y[0]);
        float out2_l = liquid_c_biquad_step(s_out2_b, s_out2_a, s_out2_l_x, s_out2_l_y,
                                            out1_l);

        float out1_r = liquid_c_biquad_step(s_out1_b, s_out1_a, s_out1_r_x, s_out1_r_y,
                                            mix_r - out2_l);
        (void)liquid_c_biquad_step(s_out2_b, s_out2_a, s_out2_r_x, s_out2_r_y,
                                   out1_r);

        data[i]     = out1_l;
        data[i + 1] = out1_r * 1.3f;
    }

    s_lfo2_dir  = lfo2_dir;
    s_lfo2_val  = lfo2_val;
    s_lfo1_dir  = lfo1_dir;
    s_lfo1_val  = lfo1_val;
    s_lfo_inc   = lfo_inc;
    s_lfo_depth = lfo_depth;
}
