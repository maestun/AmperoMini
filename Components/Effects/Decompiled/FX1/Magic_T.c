/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Magic T (internal: MagicT)
 * Primary slot: FX1[34] (size 7756B)
 *   ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: 0x80780000 (unused)
 *   init: 0x00023CD9 | process: 0x00023F41
 * Alternate slots:
 *   FX2_DRV[13] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A0D9, proc=0x0002A341, 7756B)
 */

#include "../decompiled_effect_common.h"

/* Declared in MainDSP/Audio/global.c (not listed in decompiled_effect_common.h) */
extern const float pow0_3[256];
extern const float pow0_5[256];

/* Plugin-local constant (PLUGIN+0x1CB8 = 0x3B808081 = 1.0f / 255.0f) */
static const float kInv255 = 1.0f / 255.0f;

/*
 * DTCM state layout (FX1_RAM base 0x20016C00, 480 bytes / 120 floats):
 *   +0x000 s_gain_target    (pow2_5[knob[0]] * 0.95f)
 *   +0x004 s_gain_cur       (active Gain parameter)
 *   +0x008 s_vol_target     (knob[1] * kInv255)
 *   +0x00C s_vol_cur        (slewed Volume parameter, ±0.0005/sample)
 *   +0x010 s_bass_target    (pow0_3[knob[2]] * 0.98f)
 *   +0x014 s_bass_cur       (active Bass parameter)
 *   +0x018 s_treble_target  (pow0_5[knob[3]])
 *   +0x01C s_treble_cur     (active Treble parameter)
 *   +0x020 s_mode           ((float)knob[4]: 0, 1, or 2)
 *   +0x024 s_os_x_prev      (4x oversampler previous sample)
 *   +0x028 s_os_x_cur       (4x oversampler current sample)
 *   +0x02C s_hpf_a1         (-0.9990544f, 1st-order ~6.6 Hz DC-blocking HPF)
 *   +0x030 s_treble_a1      (1st-order Treble LPF feedback coeff)
 *   +0x034 s_vol_a1         (-0.997735f, 1st-order ~15.9 Hz output HPF)
 *   +0x038 s_hpf_b[2]       (input HPF feedforward coeffs)
 *   +0x040 s_hpf_x[2]       (input HPF x history)
 *   +0x048 s_hpf_y[2]       (input HPF y history)
 *   +0x050 s_treble_b[2]    (Treble LPF feedforward coeffs)
 *   +0x058 s_treble_x[2]    (Treble LPF x history)
 *   +0x060 s_treble_y[2]    (Treble LPF y history)
 *   +0x068 s_vol_b[2]       (Volume/HPF feedforward coeffs: ±1.997735f * vol)
 *   +0x070 s_vol_x[2]       (Volume/HPF x history)
 *   +0x078 s_vol_y[2]       (Volume/HPF y history)
 *   +0x080 s_post1_a[2]     (Post-EQ Biquad 1 a1..a2, a0=1.0)
 *   +0x088 s_post2_a[2]     (Post-EQ Biquad 2 a1..a2, a0=1.0)
 *   +0x090 s_post3_a[2]     (Post-EQ Biquad 3 a1..a2, a0=1.0)
 *   +0x098 s_pre_b[4]       (3rd-order Gain/Bass pre-EQ feedforward coeffs)
 *   +0x0A8 s_pre_a[3]       (3rd-order Gain/Bass pre-EQ feedback coeffs a1..a3, a0=1.0)
 *   +0x0B4 s_pre_x[4]       (3rd-order pre-EQ x history)
 *   +0x0C4 s_pre_y[4]       (3rd-order pre-EQ y history)
 *   +0x0D4 s_post1_b[3]     (Post-EQ Biquad 1 b0..b2)
 *   +0x0E0 s_post1_x[3]     (Post-EQ Biquad 1 x history)
 *   +0x0EC s_post1_y[3]     (Post-EQ Biquad 1 y history)
 *   +0x0F8 s_post2_b[3]     (Post-EQ Biquad 2 b0..b2)
 *   +0x104 s_post2_x[3]     (Post-EQ Biquad 2 x history)
 *   +0x110 s_post2_y[3]     (Post-EQ Biquad 2 y history)
 *   +0x11C s_post3_b[3]     (Post-EQ Biquad 3 b0..b2)
 *   +0x128 s_post3_x[3]     (Post-EQ Biquad 3 x history)
 *   +0x134 s_post3_y[3]     (Post-EQ Biquad 3 y history)
 *   +0x140 s_aa_buf[40]     (40-tap 15 kHz anti-aliasing FIR delay line)
 */
static float s_gain_target;
static float s_gain_cur;
static float s_vol_target;
static float s_vol_cur;
static float s_bass_target;
static float s_bass_cur;
static float s_treble_target;
static float s_treble_cur;
static float s_mode;
static float s_os_x_prev;
static float s_os_x_cur;

static float s_hpf_a1;
static float s_treble_a1;
static float s_vol_a1;

static float s_hpf_b[2];
static float s_hpf_x[2];
static float s_hpf_y[2];

static float s_treble_b[2];
static float s_treble_x[2];
static float s_treble_y[2];

static float s_vol_b[2];
static float s_vol_x[2];
static float s_vol_y[2];

static float s_post1_a[2];
static float s_post2_a[2];
static float s_post3_a[2];

static float s_pre_b[4];
static float s_pre_a[3];
static float s_pre_x[4];
static float s_pre_y[4];

static float s_post1_b[3];
static float s_post1_x[3];
static float s_post1_y[3];

static float s_post2_b[3];
static float s_post2_x[3];
static float s_post2_y[3];

static float s_post3_b[3];
static float s_post3_x[3];
static float s_post3_y[3];

static float s_aa_buf[40];

/* Linear slew-rate limiter */
static float magic_t_slew(float current, float target, float step)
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

/* Update 3rd-order Gain/Bass pre-EQ IIR coefficients (sub_00024564) */
static void magic_t_update_pre_iir(void)
{
    float g = s_gain_cur;
    float b = s_bass_cur;

    float den = (g * 0.02720507f - b * 0.00357175f - (b * 0.02705436f) * g
                 + (b * 0.030514f) * g * g - (g * 0.03068397f) * g) + 0.003591646f;

    float b0 = (g * 0.9965211f - b * 0.006751286f - (b * 0.9905499f) * g
                + (b * 0.9940095f) * g * g - g * g) + 0.006790389f;

    float b1 = (b * 0.00637432f - g * 1.041565f + (b * 1.047197f) * g
                - (b * 1.050097f) * g * g + (g * 1.044445f) * g) - 0.006336207f;

    float b2 = (b * 0.006381111f - g * 0.8843473f + (b * 0.8783759f) * g
                - (b * 0.8818355f) * g * g + (g * 0.887826f) * g) - 0.00641996f;

    float b3 = (g * 0.9293905f - b * 0.006004145f - (b * 0.9350231f) * g
                + (b * 0.9379225f) * g * g - (g * 0.9322708f) * g) + 0.005966287f;

    float a1 = (b * 0.003194784f - g * 0.08388982f + (b * 0.08370157f) * g
                - (b * 0.086601f) * g * g + (g * 0.08676985f) * g) - 0.003175879f;

    float a2 = (b * 0.003201576f + g * 0.08496868f - (b * 0.08511964f) * g
                + (b * 0.08166f) * g * g - (g * 0.08149003f) * g) - 0.003221217f;

    float a3 = ((b * 0.02847243f) * g - g * 0.02828444f - b * 0.00282461f
                - (b * 0.025573f) * g * g + (g * 0.02540415f) * g) + 0.00280596f;

    s_pre_b[0] = b0 / den;
    s_pre_b[1] = b1 / den;
    s_pre_b[2] = b2 / den;
    s_pre_b[3] = b3 / den;
    s_pre_a[0] = a1 / den;
    s_pre_a[1] = a2 / den;
    s_pre_a[2] = a3 / den;
}

static void magic_t_update_treble(float t)
{
    float den = t - 1.052676f;
    float b0  = -0.02267574f / den;
    s_treble_b[0] = b0;
    s_treble_b[1] = b0;
    s_treble_a1   = (1.007324f - t) / den;
}

static void magic_t_update_vol(float vol)
{
    s_vol_b[0] =  1.997735f * vol;
    s_vol_b[1] = -1.997735f * vol;
    s_vol_a1   = -0.997735f;
}

static float magic_t_first_order_step(float in,
                                      const float b[2],
                                      float a1,
                                      float x[2],
                                      float y[2])
{
    x[0] = in;
    float out = in * b[0] + x[1] * b[1] - y[1] * a1;
    y[0] = out;
    x[1] = in;
    y[1] = out;
    return out;
}

static float magic_t_biquad_step(float in,
                                 const float b[3],
                                 const float a12[2],
                                 float x[3],
                                 float y[3])
{
    x[0] = in;
    float out = in * b[0]
              + x[1] * b[1]
              + x[2] * b[2]
              - y[1] * a12[0]
              - y[2] * a12[1];
    y[0] = out;
    x[2] = x[1];
    x[1] = in;
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float magic_t_clip_sample(float u,
                                 float pos_sat,
                                 float pos_rate,
                                 float neg_sat,
                                 float neg_rate,
                                 float scale)
{
    float y;
    if (u > 0.0f) {
        y = pos_sat * (1.0f - expf(-pos_rate * u));
    } else {
        y = -neg_sat * (1.0f - expf(neg_rate * u));
    }
    return y * scale;
}

void Magic_T_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow2_5[knob[0]] * 0.95f;
    s_vol_cur    = (float)knob[1] * kInv255;
    s_bass_cur   = pow0_3[knob[2]] * 0.98f;
    s_treble_cur = pow0_5[knob[3]];
    s_mode       = (float)knob[4];

    s_os_x_prev = 0.0f;
    s_os_x_cur  = 0.0f;

    memset(s_hpf_x, 0, sizeof(s_hpf_x));
    memset(s_hpf_y, 0, sizeof(s_hpf_y));
    memset(s_treble_x, 0, sizeof(s_treble_x));
    memset(s_treble_y, 0, sizeof(s_treble_y));
    memset(s_vol_x, 0, sizeof(s_vol_x));
    memset(s_vol_y, 0, sizeof(s_vol_y));
    memset(s_pre_x, 0, sizeof(s_pre_x));
    memset(s_pre_y, 0, sizeof(s_pre_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_post3_x, 0, sizeof(s_post3_x));
    memset(s_post3_y, 0, sizeof(s_post3_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Stage 1: 1st-order DC-blocking HPF (~6.6 Hz) */
    s_hpf_b[0] =  0.9995272f;
    s_hpf_b[1] = -0.9995272f;
    s_hpf_a1   = -0.9990544f;

    /* Stage 2: 3rd-order Gain/Bass pre-EQ IIR */
    magic_t_update_pre_iir();

    /* Stage 4: 1st-order Treble LPF */
    magic_t_update_treble(s_treble_cur);

    /* Stage 5: 1st-order Volume / ~15.9 Hz output HPF */
    magic_t_update_vol(s_vol_cur);

    /* Stage 6..8: Fixed post-EQ biquads (a0 = 1.0 implicit) */
    s_post1_b[0] =  0.6436691f;
    s_post1_b[1] = -1.23933f;
    s_post1_b[2] =  0.5992312f;
    s_post1_a[0] = -1.934525f;
    s_post1_a[1] =  0.9390834f;

    s_post2_b[0] =  1.23933f;
    s_post2_b[1] = -0.8204747f;
    s_post2_b[2] =  0.1884849f;
    s_post2_a[0] = -0.4857058f;
    s_post2_a[1] =  0.0838441f;

    s_post3_b[0] =  1.23933f;
    s_post3_b[1] =  0.9662429f;
    s_post3_b[2] =  0.6943763f;
    s_post3_a[0] =  0.8884889f;
    s_post3_a[1] =  0.5887839f;
}

void Magic_T_process(float *data,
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

    s_gain_target   = pow2_5[knob[0]] * 0.95f;
    s_vol_target    = (float)knob[1] * kInv255;
    s_bass_target   = pow0_3[knob[2]] * 0.98f;
    s_treble_target = pow0_5[knob[3]];
    s_mode          = (float)knob[4];

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_bass_cur != s_bass_target || s_gain_cur != s_gain_target) {
            s_bass_cur = s_bass_target;
            s_gain_cur = s_gain_target;
            magic_t_update_pre_iir();
        }

        if (s_treble_cur != s_treble_target) {
            s_treble_cur = s_treble_target;
            magic_t_update_treble(s_treble_cur);
        }

        if (s_vol_cur != s_vol_target) {
            s_vol_cur = magic_t_slew(s_vol_cur, s_vol_target, 0.0005f);
            magic_t_update_vol(s_vol_cur);
        }

        /* Stage 1: Input attenuation (*0.7) + 1st-order ~6.6 Hz HPF */
        float y_hpf = magic_t_first_order_step(x_in * 0.7f, s_hpf_b, s_hpf_a1, s_hpf_x, s_hpf_y);

        /* Stage 2: 3rd-order Gain/Bass pre-EQ IIR (a0 = 1.0) */
        s_pre_x[0] = y_hpf;
        float y_pre = s_pre_x[0] * s_pre_b[0]
                    + s_pre_x[1] * s_pre_b[1]
                    + s_pre_x[2] * s_pre_b[2]
                    + s_pre_x[3] * s_pre_b[3]
                    - s_pre_y[1] * s_pre_a[0]
                    - s_pre_y[2] * s_pre_a[1]
                    - s_pre_y[3] * s_pre_a[2];
        s_pre_y[0] = y_pre;
        s_pre_x[3] = s_pre_x[2];
        s_pre_x[2] = s_pre_x[1];
        s_pre_x[1] = y_hpf;
        s_pre_y[3] = s_pre_y[2];
        s_pre_y[2] = s_pre_y[1];
        s_pre_y[1] = y_pre;

        /* Stage 3: 4x oversampled Mode-selectable exponential diode clipper */
        s_os_x_cur = y_pre;

        float pos_sat, pos_rate, neg_sat, neg_rate, clip_scale;
        if (s_mode == 0.0f) {
            pos_sat = 0.4f; pos_rate = 4.0f;
            neg_sat = 0.4f; neg_rate = 4.0f;
            clip_scale = 1.0f;
        } else if (s_mode == 1.0f) {
            pos_sat = 0.3f; pos_rate = 2.0f;
            neg_sat = 0.3f; neg_rate = 2.0f;
            clip_scale = 1.2f;
        } else {
            pos_sat = 0.4f; pos_rate = 2.0f;
            neg_sat = 0.2f; neg_rate = 4.0f;
            clip_scale = 1.2f;
        }

        float x_prev = s_os_x_prev;
        float dx = (y_pre - x_prev) / 3.0f;
        float c0 = magic_t_clip_sample(x_prev,            pos_sat, pos_rate, neg_sat, neg_rate, clip_scale);
        float c1 = magic_t_clip_sample(x_prev + dx,       pos_sat, pos_rate, neg_sat, neg_rate, clip_scale);
        float c2 = magic_t_clip_sample(x_prev + 2.0f * dx, pos_sat, pos_rate, neg_sat, neg_rate, clip_scale);
        float c3 = magic_t_clip_sample(x_prev + 3.0f * dx, pos_sat, pos_rate, neg_sat, neg_rate, clip_scale);

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float aa_out = 0.0f;
        for (int k = 39; k >= 0; k--) {
            aa_out += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }

        s_os_x_prev = s_os_x_cur;

        /* Stage 4: 1st-order Treble LPF */
        float y_treb = magic_t_first_order_step(aa_out, s_treble_b, s_treble_a1, s_treble_x, s_treble_y);

        /* Stage 5: 1st-order Volume / ~15.9 Hz output HPF */
        float y_vol = magic_t_first_order_step(y_treb, s_vol_b, s_vol_a1, s_vol_x, s_vol_y);

        /* Stage 6..8: Three cascaded fixed post-EQ biquads */
        float y_p1 = magic_t_biquad_step(y_vol, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        float y_p2 = magic_t_biquad_step(y_p1,  s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        float out  = magic_t_biquad_step(y_p2,  s_post3_b, s_post3_a, s_post3_x, s_post3_y);

        data[i]     = out;
        data[i + 1] = out;
    }
}
