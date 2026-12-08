/*
 * Decompiled Ampero Mini DSP Effect: Glacian Clean (internal: GlacianClean)
 * Primary slot: AMP[7] (16344 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: unused
 * Entry points: Glacian_Clean_init @ 0x00031889, Glacian_Clean_process @ 0x00031D15
 *
 * Architecture:
 *   Boutique/Fender-inspired clean amplifier with Bright switch and sagging soft-clipper
 *   (mono input, dual-mono output):
 *     - Per-sample slewed (0.0001/sample) Gain (pow2), Master (linear), Bass (pow3),
 *       Treble (pow3), plus Presence (pow3) and Bright switch
 *     - 1.1x input gain into two fixed pre-tone-stack voicing biquads
 *     - 3rd-order Bass/Treble passive tone stack IIR
 *     - Switchable Bright network:
 *         - Bright OFF: linear Gain scaling (y_ts * s_gain_cur)
 *         - Bright ON: Gain-dependent 1st-order bright-cap shelf IIR
 *     - 5.0x gain into three fixed mid-voicing biquads, scaled by Master
 *     - Critically-damped 2nd-order envelope detector (tau ~ 50 ms) driving dynamic
 *       sag attenuation and drive hardness into a 4x linearly-interpolated oversampled
 *       symmetric exponential soft-clipper with 40-tap FIR decimation (coeffAntiAliasing4x15k)
 *     - RBJ 10 kHz Peaking Presence EQ (0 .. +13 dB, Q = 0.23) + three fixed
 *       post-clipping cabinet/voicing biquads + 200.0x output gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x3C3C: 1.0f / 255.0f */
static const float kGlacianInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 756 bytes)
 * ============================================================================ */

static float s_clip_in_cur;       /* AMP_RAM+0x000: current clipper input sample */
static float s_clip_in_prev;      /* AMP_RAM+0x004: previous clipper input sample */
static float s_gain_target;       /* AMP_RAM+0x008: target Gain (pow2[knob[0]]) */
static float s_gain_cur;          /* AMP_RAM+0x00C: per-sample slewed Gain */
static float s_pres_target;       /* AMP_RAM+0x010: target Presence (pow3[knob[1]]) */
static float s_pres_cur;          /* AMP_RAM+0x014: active Presence */
static float s_master_target;     /* AMP_RAM+0x018: target Master (knob[2] / 255) */
static float s_master_cur;        /* AMP_RAM+0x01C: per-sample slewed Master */
static float s_bass_target;       /* AMP_RAM+0x020: target Bass (pow3[knob[3]]) */
static float s_bass_cur;          /* AMP_RAM+0x024: per-sample slewed Bass */
static float s_treble_target;     /* AMP_RAM+0x028: target Treble (pow3[knob[4]]) */
static float s_treble_cur;        /* AMP_RAM+0x02C: per-sample slewed Treble */
static float s_bright_target;     /* AMP_RAM+0x030: target Bright switch ((float)knob[5]) */
static float s_bright_cur;        /* AMP_RAM+0x034: active Bright switch */

static float s_pre1_a[2];         /* AMP_RAM+0x038..0x03C: pre-EQ1 a1, a2 */
static float s_pre2_a[2];         /* AMP_RAM+0x040..0x044: pre-EQ2 a1, a2 */

static float s_bright_b[2];       /* AMP_RAM+0x048..0x04C: Bright 1st-order IIR b0, b1 */
static float s_bright_a[2];       /* AMP_RAM+0x050..0x054: Bright 1st-order IIR a0, a1 */
static float s_bright_x[2];       /* AMP_RAM+0x058..0x05C: Bright 1st-order IIR x[0..1] */
static float s_bright_y[2];       /* AMP_RAM+0x060..0x064: Bright 1st-order IIR y[0..1] */

static float s_mid1_a[2];         /* AMP_RAM+0x068..0x06C: pre-clip mid-EQ1 a1, a2 */
static float s_mid2_a[2];         /* AMP_RAM+0x070..0x074: pre-clip mid-EQ2 a1, a2 */
static float s_mid3_a[2];         /* AMP_RAM+0x078..0x07C: pre-clip mid-EQ3 a1, a2 */
static float s_post1_a[2];        /* AMP_RAM+0x080..0x084: post-clip EQ1 a1, a2 */
static float s_post2_a[2];        /* AMP_RAM+0x088..0x08C: post-clip EQ2 a1, a2 */
static float s_post3_a[2];        /* AMP_RAM+0x090..0x094: post-clip EQ3 a1, a2 */
static float s_env_a[2];          /* AMP_RAM+0x098..0x09C: envelope detector a1, a2 */

static float s_pre1_b[3];         /* AMP_RAM+0x0A0..0x0A8: pre-EQ1 b0..b2 */
static float s_pre1_x[3];         /* AMP_RAM+0x0AC..0x0B4: pre-EQ1 x[0..2] */
static float s_pre1_y[3];         /* AMP_RAM+0x0B8..0x0C0: pre-EQ1 y[0..2] */

static float s_pre2_b[3];         /* AMP_RAM+0x0C4..0x0CC: pre-EQ2 b0..b2 */
static float s_pre2_x[3];         /* AMP_RAM+0x0D0..0x0D8: pre-EQ2 x[0..2] */
static float s_pre2_y[3];         /* AMP_RAM+0x0DC..0x0E4: pre-EQ2 y[0..2] */

static float s_ts_b[4];           /* AMP_RAM+0x0E8..0x0F4: 3rd-order tone stack b0..b3 */
static float s_ts_a[4];           /* AMP_RAM+0x0F8..0x104: 3rd-order tone stack a0..a3 */
static float s_ts_x[4];           /* AMP_RAM+0x108..0x114: 3rd-order tone stack x[0..3] */
static float s_ts_y[4];           /* AMP_RAM+0x118..0x124: 3rd-order tone stack y[0..3] */

static float s_mid1_b[3];         /* AMP_RAM+0x128..0x130: pre-clip mid-EQ1 b0..b2 */
static float s_mid1_x[3];         /* AMP_RAM+0x134..0x13C: pre-clip mid-EQ1 x[0..2] */
static float s_mid1_y[3];         /* AMP_RAM+0x140..0x148: pre-clip mid-EQ1 y[0..2] */

static float s_mid2_b[3];         /* AMP_RAM+0x14C..0x154: pre-clip mid-EQ2 b0..b2 */
static float s_mid2_x[3];         /* AMP_RAM+0x158..0x160: pre-clip mid-EQ2 x[0..2] */
static float s_mid2_y[3];         /* AMP_RAM+0x164..0x16C: pre-clip mid-EQ2 y[0..2] */

static float s_mid3_b[3];         /* AMP_RAM+0x170..0x178: pre-clip mid-EQ3 b0..b2 */
static float s_mid3_x[3];         /* AMP_RAM+0x17C..0x184: pre-clip mid-EQ3 x[0..2] */
static float s_mid3_y[3];         /* AMP_RAM+0x188..0x190: pre-clip mid-EQ3 y[0..2] */

static float s_pres_b[3];         /* AMP_RAM+0x194..0x19C: Presence peaking biquad b0..b2 */
static float s_pres_a[3];         /* AMP_RAM+0x1A0..0x1A8: Presence peaking biquad a0..a2 */
static float s_pres_x[3];         /* AMP_RAM+0x1AC..0x1B4: Presence peaking biquad x[0..2] */
static float s_pres_y[3];         /* AMP_RAM+0x1B8..0x1C0: Presence peaking biquad y[0..2] */

static float s_post1_b[3];        /* AMP_RAM+0x1C4..0x1CC: post-clip EQ1 b0..b2 */
static float s_post1_x[3];        /* AMP_RAM+0x1D0..0x1D8: post-clip EQ1 x[0..2] */
static float s_post1_y[3];        /* AMP_RAM+0x1DC..0x1E4: post-clip EQ1 y[0..2] */

static float s_post2_b[3];        /* AMP_RAM+0x1E8..0x1F0: post-clip EQ2 b0..b2 */
static float s_post2_x[3];        /* AMP_RAM+0x1F4..0x1FC: post-clip EQ2 x[0..2] */
static float s_post2_y[3];        /* AMP_RAM+0x200..0x208: post-clip EQ2 y[0..2] */

static float s_post3_b[3];        /* AMP_RAM+0x20C..0x214: post-clip EQ3 b0..b2 */
static float s_post3_x[3];        /* AMP_RAM+0x218..0x220: post-clip EQ3 x[0..2] */
static float s_post3_y[3];        /* AMP_RAM+0x224..0x22C: post-clip EQ3 y[0..2] */

static float s_env_b[3];          /* AMP_RAM+0x230..0x238: envelope detector b0..b2 */
static float s_env_x[3];          /* AMP_RAM+0x23C..0x244: envelope detector x[0..2] */
static float s_env_y[3];          /* AMP_RAM+0x248..0x250: envelope detector y[0..2] */

static float s_aa_buf[40];        /* AMP_RAM+0x254..0x2F0: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float glacian_clean_slew(float cur, float target, float step)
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

static void glacian_clean_update_bright_coeffs(float g)
{
    float g2 = g * g;

    s_bright_b[0] = g2 - g * 1.113379f;
    s_bright_b[1] = g * 0.8866213f - g2;
    s_bright_a[0] = (g2 - g) - 0.1133787f;
    s_bright_a[1] = (g - g2) - 0.1133787f;
}

/* sub_000327C0: Update 3rd-order Bass & Treble passive tone stack */
static void glacian_clean_update_tonestack_coeffs(void)
{
    float b  = s_bass_cur;
    float t  = s_treble_cur;
    float bt = b * t;

    s_ts_b[0] = b * 0.1194639f + t * 0.001613107f + bt + 0.0001851421f;
    s_ts_b[1] = (b * (-0.3161494f) - t * 0.00161062f - 3.0f * bt) - 0.0001337138f;
    s_ts_b[2] = (b * 0.2761725f - t * 0.001613107f + 3.0f * bt) - 0.0001851421f;
    s_ts_b[3] = (t * 0.00161062f - b * 0.07948697f - bt) + 0.0001337138f;

    s_ts_a[0] = b * 1.353717f + 0.002176124f;
    s_ts_a[1] = b * (-3.550403f) - 0.00136704f;
    s_ts_a[2] = b * 3.041919f - 0.00217496f;
    s_ts_a[3] = 0.001365876f - b * 0.8452335f;
}

/* sub_000328DC: Update RBJ 10 kHz peaking Presence EQ (0 .. +13 dB, Q = 0.23) */
static void glacian_clean_update_pres_coeffs(float p)
{
    float A     = powf(10.0f, (p * 13.0f) / 40.0f);
    float w0    = 1.424759f;
    float alpha = sinf(w0) / 0.46f;
    float cos_w = cosf(w0);

    s_pres_b[0] = 1.0f + alpha * A;
    s_pres_b[1] = -2.0f * cos_w;
    s_pres_b[2] = 1.0f - alpha * A;

    s_pres_a[0] = 1.0f + alpha / A;
    s_pres_a[1] = -2.0f * cos_w;
    s_pres_a[2] = 1.0f - alpha / A;
}

static float glacian_clean_biquad_norm(float x,
                                       const float b[3],
                                       const float a[2],
                                       float x_hist[3],
                                       float y_hist[3])
{
    x_hist[0] = x;
    float y = b[0] * x_hist[0]
            + b[1] * x_hist[1]
            + b[2] * x_hist[2]
            - a[0] * y_hist[1]
            - a[1] * y_hist[2];
    y_hist[0] = y;

    x_hist[2] = x_hist[1];
    x_hist[1] = x_hist[0];
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

static float glacian_clean_clip(float u, float drive)
{
    if (u > 0.0f) {
        return (1.0f - expf(-drive * u)) * 0.05f;
    }
    return -0.05f * (1.0f - expf(drive * u));
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Glacian_Clean_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow2[knob[0]];
    s_pres_cur   = pow3[knob[1]];
    s_master_cur = (float)knob[2] * kGlacianInv255;
    s_bass_cur   = pow3[knob[3]];
    s_treble_cur = pow3[knob[4]];
    s_bright_cur = (float)knob[5];

    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_bright_x, 0, sizeof(s_bright_x));
    memset(s_bright_y, 0, sizeof(s_bright_y));
    memset(s_pre1_x,   0, sizeof(s_pre1_x));
    memset(s_pre1_y,   0, sizeof(s_pre1_y));
    memset(s_pre2_x,   0, sizeof(s_pre2_x));
    memset(s_pre2_y,   0, sizeof(s_pre2_y));
    memset(s_ts_x,     0, sizeof(s_ts_x));
    memset(s_ts_y,     0, sizeof(s_ts_y));
    memset(s_mid1_x,   0, sizeof(s_mid1_x));
    memset(s_mid1_y,   0, sizeof(s_mid1_y));
    memset(s_mid2_x,   0, sizeof(s_mid2_x));
    memset(s_mid2_y,   0, sizeof(s_mid2_y));
    memset(s_mid3_x,   0, sizeof(s_mid3_x));
    memset(s_mid3_y,   0, sizeof(s_mid3_y));
    memset(s_pres_x,   0, sizeof(s_pres_x));
    memset(s_pres_y,   0, sizeof(s_pres_y));
    memset(s_post1_x,  0, sizeof(s_post1_x));
    memset(s_post1_y,  0, sizeof(s_post1_y));
    memset(s_post2_x,  0, sizeof(s_post2_x));
    memset(s_post2_y,  0, sizeof(s_post2_y));
    memset(s_post3_x,  0, sizeof(s_post3_x));
    memset(s_post3_y,  0, sizeof(s_post3_y));
    memset(s_env_x,    0, sizeof(s_env_x));
    memset(s_env_y,    0, sizeof(s_env_y));
    memset(s_aa_buf,   0, sizeof(s_aa_buf));

    /* Two fixed pre-tone-stack voicing biquads */
    s_pre1_b[0] =  7.673871f;
    s_pre1_b[1] = -8.255765f;
    s_pre1_b[2] =  0.7065004f;
    s_pre1_a[0] = -1.130622f;
    s_pre1_a[1] =  0.1543916f;

    s_pre2_b[0] = 8.255765f;
    s_pre2_b[1] = 4.35471f;
    s_pre2_b[2] = 9.8e-06f;
    s_pre2_a[0] = 0.4710495f;
    s_pre2_a[1] = 1.3e-05f;

    glacian_clean_update_tonestack_coeffs();
    glacian_clean_update_bright_coeffs(s_gain_cur);

    /* Three fixed pre-clipping mid-voicing biquads */
    s_mid1_b[0] =  0.8493913f;
    s_mid1_b[1] = -1.155281f;
    s_mid1_b[2] =  0.3059996f;
    s_mid1_a[0] = -1.280616f;
    s_mid1_a[1] =  0.286148f;

    s_mid2_b[0] =  1.155281f;
    s_mid2_b[1] = -0.4746669f;
    s_mid2_b[2] =  0.0725289f;
    s_mid2_a[0] = -0.6718739f;
    s_mid2_a[1] =  0.2912361f;

    s_mid3_b[0] = 1.155281f;
    s_mid3_b[1] = 0.9361198f;
    s_mid3_b[2] = 0.02026f;
    s_mid3_a[0] = 0.9394591f;
    s_mid3_a[1] = 0.1411719f;

    glacian_clean_update_pres_coeffs(s_pres_cur);

    /* Three fixed post-clipping cabinet/voicing biquads */
    s_post1_b[0] =  0.7666955f;
    s_post1_b[1] = -1.516537f;
    s_post1_b[2] =  0.7501087f;
    s_post1_a[0] = -1.986356f;
    s_post1_a[1] =  0.9866509f;

    s_post2_b[0] =  1.516537f;
    s_post2_b[1] = -1.467329f;
    s_post2_b[2] =  0.1325701f;
    s_post2_a[0] = -1.068171f;
    s_post2_a[1] =  0.2330472f;

    s_post3_b[0] =  1.516537f;
    s_post3_b[1] = -0.7325054f;
    s_post3_b[2] =  0.3397843f;
    s_post3_a[0] =  0.0339523f;
    s_post3_a[1] =  0.2648924f;

    /* Critically-damped 2nd-order envelope follower (~50 ms at 44.1 kHz) */
    float pole = (float)exp(-log(9.0) / 2205.0);
    float one_minus_p = 1.0f - pole;
    s_env_b[0] = one_minus_p * one_minus_p;
    s_env_b[1] = 0.0f;
    s_env_b[2] = 0.0f;
    s_env_a[0] = -2.0f * pole;
    s_env_a[1] = pole * pole;
}

void Glacian_Clean_process(float *data,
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

    s_gain_target   = pow2[knob[0]];
    s_pres_target   = pow3[knob[1]];
    s_master_target = (float)knob[2] * kGlacianInv255;
    s_bass_target   = pow3[knob[3]];
    s_treble_target = pow3[knob[4]];
    s_bright_target = (float)knob[5];

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_gain_cur   = glacian_clean_slew(s_gain_cur, s_gain_target, 0.0001f);
        s_master_cur = glacian_clean_slew(s_master_cur, s_master_target, 0.0001f);
        s_bass_cur   = glacian_clean_slew(s_bass_cur, s_bass_target, 0.0001f);
        s_treble_cur = glacian_clean_slew(s_treble_cur, s_treble_target, 0.0001f);
        s_bright_cur = s_bright_target;

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != s_gain_target) {
            glacian_clean_update_bright_coeffs(s_gain_cur);
        }

        if ((s_treble_cur != s_treble_target) || (s_bass_cur != s_bass_target)) {
            glacian_clean_update_tonestack_coeffs();
        }

        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            glacian_clean_update_pres_coeffs(s_pres_cur);
        }

        /* 1. Input gain (1.1x) + two fixed pre-tone-stack biquads */
        float y_pre1 = glacian_clean_biquad_norm(data[i] * 1.1f, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        float y_pre2 = glacian_clean_biquad_norm(y_pre1,         s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);

        /* 2. 3rd-order Bass & Treble passive tone stack */
        s_ts_x[0] = y_pre2;
        float y_ts = (s_ts_b[0] * s_ts_x[0]
                    + s_ts_b[1] * s_ts_x[1]
                    + s_ts_b[2] * s_ts_x[2]
                    + s_ts_b[3] * s_ts_x[3]
                    - s_ts_a[1] * s_ts_y[1]
                    - s_ts_a[2] * s_ts_y[2]
                    - s_ts_a[3] * s_ts_y[3]) / s_ts_a[0];
        s_ts_y[0] = y_ts;

        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = s_ts_x[0];
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y_ts;

        /* 3. Switchable Bright stage (or linear Gain) + 5.0x gain */
        float y_bright;
        if (s_bright_cur == 0.0f) {
            y_bright = y_ts * s_gain_cur;
        } else {
            s_bright_x[0] = y_ts;
            y_bright = (s_bright_b[0] * s_bright_x[0]
                      + s_bright_b[1] * s_bright_x[1]
                      - s_bright_a[1] * s_bright_y[1]) / s_bright_a[0];
            s_bright_y[0] = y_bright;
            s_bright_x[1] = s_bright_x[0];
            s_bright_y[1] = y_bright;
        }

        float y_drv = y_bright * 5.0f;

        /* 4. Three fixed pre-clipping mid-voicing biquads + Master volume */
        float y_m1 = glacian_clean_biquad_norm(y_drv, s_mid1_b, s_mid1_a, s_mid1_x, s_mid1_y);
        float y_m2 = glacian_clean_biquad_norm(y_m1,  s_mid2_b, s_mid2_a, s_mid2_x, s_mid2_y);
        float y_m3 = glacian_clean_biquad_norm(y_m2,  s_mid3_b, s_mid3_a, s_mid3_x, s_mid3_y);

        float y_master = y_m3 * s_master_cur;

        /* 5. Envelope detector for dynamic power-amp sag */
        float y_env = glacian_clean_biquad_norm(fabsf(y_master), s_env_b, s_env_a, s_env_x, s_env_y);

        /* 6. 4x oversampled sagging exponential soft-clipper */
        s_clip_in_cur = y_master;
        float u0 = s_clip_in_prev;
        float dx = (s_clip_in_cur - s_clip_in_prev) / 3.0f;
        float u1 = u0 + dx;
        float u2 = u0 + dx * 2.0f;
        float u3 = u0 + dx * 3.0f;

        float clip_drive = 1.0f + y_env;
        float sag_gain   = 1.0f / (1.0f + clip_drive * 3.0f);
        if (sag_gain < 0.1f) {
            sag_gain = 0.1f;
        }

        float c0 = glacian_clean_clip(u0, clip_drive) * sag_gain;
        float c1 = glacian_clean_clip(u1, clip_drive) * sag_gain;
        float c2 = glacian_clean_clip(u2, clip_drive) * sag_gain;
        float c3 = glacian_clean_clip(u3, clip_drive) * sag_gain;

        /* 40-tap anti-aliasing decimation FIR (4x -> 1x) */
        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float y_clip = 0.0f;
        for (int k = 39; k >= 0; k--) {
            y_clip += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }

        s_clip_in_prev = s_clip_in_cur;

        /* 7. Presence 10 kHz RBJ peaking EQ */
        s_pres_x[0] = y_clip;
        float y_pres = (s_pres_b[0] * s_pres_x[0]
                      + s_pres_b[1] * s_pres_x[1]
                      + s_pres_b[2] * s_pres_x[2]
                      - s_pres_a[1] * s_pres_y[1]
                      - s_pres_a[2] * s_pres_y[2]) / s_pres_a[0];
        s_pres_y[0] = y_pres;
        s_pres_x[2] = s_pres_x[1];
        s_pres_x[1] = s_pres_x[0];
        s_pres_y[2] = s_pres_y[1];
        s_pres_y[1] = y_pres;

        /* 8. Three post-clipping cabinet/voicing biquads + 200.0x output gain */
        float y_p1 = glacian_clean_biquad_norm(y_pres, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        float y_p2 = glacian_clean_biquad_norm(y_p1,   s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        float y_p3 = glacian_clean_biquad_norm(y_p2,   s_post3_b, s_post3_a, s_post3_x, s_post3_y);

        float out = y_p3 * 200.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
