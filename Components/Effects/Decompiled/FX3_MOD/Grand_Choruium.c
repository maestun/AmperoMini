/*
 * Decompiled Ampero Mini DSP Effect: Grand Choruium (internal: GrandChoruium)
 * Primary slot: FX3_MOD[1] (7272 bytes)  |  Also in: FX1[38], FX2_DRV[38]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: unused
 * Entry points: Grand_Choruium_init @ 0x00040A25, Grand_Choruium_process @ 0x00040CA1
 *
 * Architecture:
 *   Analog BBD-style stereo chorus (Boss CE-1 / JC-120 Chorus Ensemble inspired)
 *   featuring pre-emphasis, dual 3rd-order BBD anti-aliasing filters with 0.9x
 *   per-channel wet feedback, dual-phase triangle LFO with tap-tempo Sync,
 *   300-sample stereo interpolated delay lines, depth-coupled 1st-order LPF,
 *   4th-order post-delay reconstruction filters, and LFO-coupled stereo AM shimmer:
 *     - Input 0.25x scaling + 1st-order pre-emphasis filter (DC gain 1.0, HF +33.6 dB)
 *     - L/R 3rd-order BBD anti-aliasing IIR fed by y_pre1 + 0.9 * wet_prev[ch]
 *     - Triangle LFO (asin(sin(w*n)) * 2/pi): 0.1..10 Hz via pow1_5[Rate] or tap Sync
 *     - Delay L/R: 82.0 + 174.0 * 0.5 * (1 +/- tri) * Depth samples (0.1 <= Depth <= 0.7)
 *     - Depth-dependent 1st-order LPF + 4th-order BBD reconstruction IIR
 *     - Output mix: y_pre1 * 0.066666f + wet[ch] * (0.85 + 0.15 * lfo[ch]) * 0.68 * E.Level
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x1B8C: 1.0f / 255.0f */
static const float kGrandChoruiumInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original base: FX3_MOD_RAM = 0x2001E000)
 * ============================================================================ */

static int32_t s_lfo_phase;         /* FX3_MOD_RAM+0x000 */
static float   s_lfo_inc_target;    /* FX3_MOD_RAM+0x004 */
static float   s_lfo_inc_cur;       /* FX3_MOD_RAM+0x008 */
static float   s_pre1_a1;           /* FX3_MOD_RAM+0x00C */

static float   s_depth_target;      /* FX3_MOD_RAM+0x010 */
static float   s_depth_cur;         /* FX3_MOD_RAM+0x014 */
static float   s_rate_target;       /* FX3_MOD_RAM+0x018 */
static float   s_rate_cur;          /* FX3_MOD_RAM+0x01C */
static float   s_elevel_target;     /* FX3_MOD_RAM+0x020 */
static float   s_elevel_cur;        /* FX3_MOD_RAM+0x024 */
static float   s_sync_target;       /* FX3_MOD_RAM+0x028 */
static float   s_sync_cur;          /* FX3_MOD_RAM+0x02C */

static int32_t s_delay_w_l;         /* FX3_MOD_RAM+0x030 */
static int32_t s_delay_w_r;         /* FX3_MOD_RAM+0x034 */
static int32_t s_delay_r_l;         /* FX3_MOD_RAM+0x038 */
static int32_t s_delay_r_r;         /* FX3_MOD_RAM+0x03C */

static float   s_pre1_b[2];         /* FX3_MOD_RAM+0x040..0x044 */
static float   s_pre1_x[2];         /* FX3_MOD_RAM+0x048..0x04C */
static float   s_pre1_y[2];         /* FX3_MOD_RAM+0x050..0x054 */

static float   s_depth_lpf_b[2];    /* FX3_MOD_RAM+0x058..0x05C */
static float   s_depth_lpf_a[2];    /* FX3_MOD_RAM+0x060..0x064 (a0, a1 unnormalized) */
static float   s_depth_lpf_l_x[2];  /* FX3_MOD_RAM+0x068..0x06C */
static float   s_depth_lpf_l_y[2];  /* FX3_MOD_RAM+0x070..0x074 */
static float   s_depth_lpf_r_x[2];  /* FX3_MOD_RAM+0x078..0x07C */
static float   s_depth_lpf_r_y[2];  /* FX3_MOD_RAM+0x080..0x084 */

static float   s_delay_buf_l[300];  /* FX3_MOD_RAM+0x088..0x537 */
static float   s_delay_buf_r[300];  /* FX3_MOD_RAM+0x538..0x9E7 */

static float   s_aa_b[4];           /* FX3_MOD_RAM+0x9E8..0x9F7 */
static float   s_aa_a[3];           /* FX3_MOD_RAM+0x9F8..0xA03 */
static float   s_aa_l_x[4];         /* FX3_MOD_RAM+0xA04..0xA13 */
static float   s_aa_l_y[4];         /* FX3_MOD_RAM+0xA14..0xA23 */
static float   s_aa_r_x[4];         /* FX3_MOD_RAM+0xA24..0xA33 */
static float   s_aa_r_y[4];         /* FX3_MOD_RAM+0xA34..0xA43 */

static float   s_post_b[5];         /* FX3_MOD_RAM+0xA44..0xA57 */
static float   s_post_a[4];         /* FX3_MOD_RAM+0xA58..0xA67 */
static float   s_post_l_x[5];       /* FX3_MOD_RAM+0xA68..0xA7B */
static float   s_post_l_y[5];       /* FX3_MOD_RAM+0xA7C..0xA8F */
static float   s_post_r_x[5];       /* FX3_MOD_RAM+0xA90..0xAA3 */
static float   s_post_r_y[5];       /* FX3_MOD_RAM+0xAA4..0xAB7 */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static void grand_choruium_update_depth_lpf(float depth)
{
    s_depth_lpf_b[0] =  0.605526f;
    s_depth_lpf_b[1] =  0.605526f;
    s_depth_lpf_a[0] =  depth + 2.605526f;
    s_depth_lpf_a[1] = -depth - 1.394474f;
}

static float grand_choruium_iir3_step(const float b[4], const float a[3],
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

static float grand_choruium_iir4_step(const float b[5], const float a[4],
                                      float x_buf[5], float y_buf[5], float x)
{
    x_buf[0] = x;
    float y = b[0] * x
            + b[1] * x_buf[1]
            + b[2] * x_buf[2]
            + b[3] * x_buf[3]
            + b[4] * x_buf[4]
            - a[0] * y_buf[1]
            - a[1] * y_buf[2]
            - a[2] * y_buf[3]
            - a[3] * y_buf[4];
    y_buf[0] = y;
    x_buf[4] = x_buf[3];
    x_buf[3] = x_buf[2];
    x_buf[2] = x_buf[1];
    x_buf[1] = x;
    y_buf[4] = y_buf[3];
    y_buf[3] = y_buf[2];
    y_buf[2] = y_buf[1];
    y_buf[1] = y;
    return y;
}

static float grand_choruium_depth_lpf_step(float x_buf[2], float y_buf[2], float x)
{
    x_buf[0] = x;
    float y = (s_depth_lpf_b[0] * x + s_depth_lpf_b[1] * x_buf[1] - s_depth_lpf_a[1] * y_buf[1])
            / s_depth_lpf_a[0];
    y_buf[0] = y;
    x_buf[1] = x;
    y_buf[1] = y;
    return y;
}

static float grand_choruium_delay_rw(float *buf, int32_t *w_idx, int32_t *r_idx,
                                     float sample, float delay_samples)
{
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    buf[*w_idx] = sample;
    (*w_idx)++;
    if (*w_idx >= 300) {
        *w_idx = 0;
    }

    int32_t idx = *w_idx - d_int;
    if (idx < 0) {
        idx += 300;
    }
    *r_idx = idx;
    float s_a = buf[idx];

    idx--;
    if (idx < 0) {
        idx += 300;
    }
    *r_idx = idx;
    float s_b = buf[idx];

    return s_b * frac + s_a * (1.0f - frac);
}

static float grand_choruium_sync_subdivision(int32_t rate_idx)
{
    switch (rate_idx) {
    case 0:  return 4.0f;
    case 1:  return 2.0f;
    case 2:  return 3.0f;
    case 3:  return 1.3333334f; /* 4.0f / 3.0f */
    case 5:  return 1.5f;
    case 6:  return 0.6666667f; /* 2.0f / 3.0f */
    case 7:  return 0.5f;
    case 8:  return 0.75f;
    case 9:  return 0.33333334f; /* 1.0f / 3.0f */
    case 10: return 0.25f;
    case 4:
    default: return 1.0f;
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Grand_Choruium_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_depth_cur  = 0.1f + ((float)knob[0] * kGrandChoruiumInv255) * 0.6f;
    s_rate_cur   = (float)knob[1];
    s_elevel_cur = (float)knob[2] * kGrandChoruiumInv255;
    s_sync_cur   = (float)knob[3];

    s_lfo_phase   = 0;
    s_lfo_inc_cur = 0.0f;

    s_delay_w_l = 0;
    s_delay_w_r = 0;
    s_delay_r_l = 0;
    s_delay_r_r = 0;

    memset(s_delay_buf_l, 0, sizeof(s_delay_buf_l));
    memset(s_delay_buf_r, 0, sizeof(s_delay_buf_r));

    s_pre1_x[0] = 0.0f;
    s_pre1_x[1] = 0.0f;
    s_pre1_y[0] = 0.0f;
    s_pre1_y[1] = 0.0f;

    s_depth_lpf_l_x[0] = 0.0f;
    s_depth_lpf_l_x[1] = 0.0f;
    s_depth_lpf_l_y[0] = 0.0f;
    s_depth_lpf_l_y[1] = 0.0f;
    s_depth_lpf_r_x[0] = 0.0f;
    s_depth_lpf_r_x[1] = 0.0f;
    s_depth_lpf_r_y[0] = 0.0f;
    s_depth_lpf_r_y[1] = 0.0f;

    memset(s_aa_l_x, 0, sizeof(s_aa_l_x));
    memset(s_aa_l_y, 0, sizeof(s_aa_l_y));
    memset(s_aa_r_x, 0, sizeof(s_aa_r_x));
    memset(s_aa_r_y, 0, sizeof(s_aa_r_y));

    memset(s_post_l_x, 0, sizeof(s_post_l_x));
    memset(s_post_l_y, 0, sizeof(s_post_l_y));
    memset(s_post_r_x, 0, sizeof(s_post_r_x));
    memset(s_post_r_y, 0, sizeof(s_post_r_y));

    /* 1st-order input pre-emphasis filter */
    s_pre1_b[0] =  47.88689f;
    s_pre1_b[1] = -47.88208f;
    s_pre1_a1   = -0.995187f;

    /* 3rd-order BBD anti-aliasing filter */
    s_aa_b[0] =  0.1231729f;
    s_aa_b[1] =  0.1405277f;
    s_aa_b[2] = -0.08846341f;
    s_aa_b[3] = -0.1058182f;
    s_aa_a[0] = -1.365546f;
    s_aa_a[1] =  0.7855644f;
    s_aa_a[2] = -0.1978773f;

    /* Depth-dependent 1st-order LPF */
    grand_choruium_update_depth_lpf(s_depth_cur);

    /* 4th-order BBD reconstruction filter */
    s_post_b[0] = 0.0257303f;
    s_post_b[1] = 0.1029212f;
    s_post_b[2] = 0.1543818f;
    s_post_b[3] = 0.1029212f;
    s_post_b[4] = 0.0257303f;
    s_post_a[0] = -0.09892656f;
    s_post_a[1] = -0.2396467f;
    s_post_a[2] = -0.106889f;
    s_post_a[3] = -0.1428529f;
}

void Grand_Choruium_process(float *data,
                            uint16_t frameSize,
                            uint16_t *knob,
                            uchar *bypassType,
                            uchar *moduleSwitch,
                            uint16_t *tapTempo,
                            uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    float depth_target = 0.1f + ((float)knob[0] * kGrandChoruiumInv255) * 0.6f;
    s_depth_target = depth_target;

    s_rate_target = (float)knob[1];
    int32_t rate_idx = (int32_t)s_rate_target;

    s_elevel_target = (float)knob[2] * kGrandChoruiumInv255;

    s_sync_target = (float)knob[3];
    int32_t sync_mode = (int32_t)s_sync_target;

    uint16_t tap_ms = tapTempo[0];
    if (sync_mode == 1) {
        float subdiv = grand_choruium_sync_subdivision(rate_idx);
        s_lfo_inc_target = 1.0f / ((float)tap_ms * 44.1f * subdiv);
    } else {
        s_lfo_inc_target = 2.2676e-06f + pow1_5[rate_idx] * 0.0002244924f;
    }

    /* Frame-rate slew on Depth (+-0.001f per frame) */
    float depth_cur = s_depth_cur;
    if (depth_cur != depth_target) {
        if (depth_target > depth_cur) {
            depth_cur += 0.001f;
            if (depth_cur > depth_target) {
                depth_cur = depth_target;
            }
        } else {
            depth_cur -= 0.001f;
            if (depth_cur < depth_target) {
                depth_cur = depth_target;
            }
        }
    }
    s_depth_cur = depth_cur;

    if (frameSize <= 0) {
        return;
    }

    float lfo_inc_step = (s_lfo_inc_target - s_lfo_inc_cur) * 0.00022676f;
    float elevel_step  = (s_elevel_target - s_elevel_cur) * 0.00022676f;

    for (int32_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_depth_cur != s_depth_target) {
            grand_choruium_update_depth_lpf(s_depth_cur);
        }

        s_lfo_inc_cur += lfo_inc_step;
        s_elevel_cur  += elevel_step;

        /* Input scaling & 1st-order pre-emphasis filter */
        float x_in = data[i] * 0.25f;
        s_pre1_x[0] = x_in;
        float y_pre1 = s_pre1_b[0] * x_in
                     + s_pre1_b[1] * s_pre1_x[1]
                     - s_pre1_a1 * s_pre1_y[1];
        s_pre1_y[0] = y_pre1;
        s_pre1_x[1] = x_in;
        s_pre1_y[1] = y_pre1;

        /* Dual-channel 3rd-order BBD anti-aliasing with 0.9x wet feedback */
        float aa_l = grand_choruium_iir3_step(s_aa_b, s_aa_a, s_aa_l_x, s_aa_l_y,
                                              y_pre1 + s_post_l_y[0] * 0.9f);
        float aa_r = grand_choruium_iir3_step(s_aa_b, s_aa_a, s_aa_r_x, s_aa_r_y,
                                              y_pre1 + s_post_r_y[0] * 0.9f);

        /* Dual-phase triangle LFO via asin(sin(2*pi*inc*n)) * (2/pi) */
        float period_samples = 1.0f / s_lfo_inc_cur;
        float angle = s_lfo_inc_cur * 6.283185f * (float)s_lfo_phase;
        float tri = asinf(sinf(angle)) * 0.6366197f;

        s_lfo_phase++;
        if ((float)s_lfo_phase >= period_samples) {
            s_lfo_phase = 0;
        }

        float lfo_l = (tri + 1.0f) * 0.5f;
        float lfo_r = (-tri + 1.0f) * 0.5f;

        float delay_l_samples = 82.0f + (174.0f * lfo_l) * s_depth_cur;
        float delay_r_samples = 82.0f + (174.0f * lfo_r) * s_depth_cur;

        /* Modulated stereo delay lines */
        float del_l = grand_choruium_delay_rw(s_delay_buf_l, &s_delay_w_l, &s_delay_r_l,
                                              aa_l, delay_l_samples);
        float del_r = grand_choruium_delay_rw(s_delay_buf_r, &s_delay_w_r, &s_delay_r_r,
                                              aa_r, delay_r_samples);

        /* Depth-coupled 1st-order LPF */
        float lpf_l = grand_choruium_depth_lpf_step(s_depth_lpf_l_x, s_depth_lpf_l_y, del_l);
        float lpf_r = grand_choruium_depth_lpf_step(s_depth_lpf_r_x, s_depth_lpf_r_y, del_r);

        /* 4th-order BBD reconstruction filter */
        float wet_l = grand_choruium_iir4_step(s_post_b, s_post_a, s_post_l_x, s_post_l_y, lpf_l);
        float wet_r = grand_choruium_iir4_step(s_post_b, s_post_a, s_post_r_x, s_post_r_y, lpf_r);

        /* Output mix with LFO-coupled stereo AM shimmer and 0.68 * E.Level */
        double dry_term = (double)(s_pre1_y[0] * 0.066666f);
        double mix_l = dry_term + (double)wet_l * (0.15 * (double)lfo_l + (double)0.85f)
                                * (double)0.68f * (double)s_elevel_cur;
        double mix_r = dry_term + (double)wet_r * (0.15 * (double)lfo_r + (double)0.85f)
                                * (double)0.68f * (double)s_elevel_cur;

        data[i]     = (float)mix_l;
        data[i + 1] = (float)mix_r;
    }
}
