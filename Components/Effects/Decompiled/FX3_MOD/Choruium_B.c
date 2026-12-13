/*
 * Decompiled Ampero Mini DSP Effect: Choruium B (internal: ChoruiumB)
 * Primary slot: FX3_MOD[3] (4596 bytes)  |  Also in: FX1[40], FX2_DRV[40]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: unused
 * Entry points: Choruium_B_init @ 0x00040A25, Choruium_B_process @ 0x00040BBD
 *
 * Architecture:
 *   Bass stereo chorus (Boss CEB-3 Bass Chorus inspired) featuring a 1st-order
 *   high-pass filter on the wet feed, 3rd-order BBD anti-aliasing and post-delay
 *   reconstruction filters, dual-phase triangle LFO with tap-tempo Sync,
 *   300-sample stereo interpolated delay lines, and dry + E.Level * wet mix:
 *     - Wet feed: data[i] -> 1st-order HPF (~20 Hz) -> 3rd-order AA IIR
 *     - Triangle LFO (asin(sin(w*n)) * 2/pi): 0.1..10 Hz via pow1_5[Rate] or tap Sync
 *     - Delay L/R: 154.0 + 91.0 * 0.5 * (1 +/- tri) * Depth samples (0.0 <= Depth <= 0.7)
 *     - Post-delay L/R: 3rd-order reconstruction IIR
 *     - Stereo out: data[i] = x_in + wet_l * E.Level, data[i+1] = x_in + wet_r * E.Level
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x114C: 1.0f / 255.0f */
static const float kChoruiumBInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original base: FX3_MOD_RAM = 0x2001E000)
 * ============================================================================ */

static int32_t s_lfo_phase;         /* FX3_MOD_RAM+0x000 */
static float   s_lfo_inc_target;    /* FX3_MOD_RAM+0x004 */
static float   s_lfo_inc_cur;       /* FX3_MOD_RAM+0x008 */
static float   s_hpf_a1;            /* FX3_MOD_RAM+0x00C */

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

static float   s_hpf_b[2];          /* FX3_MOD_RAM+0x040..0x044 */
static float   s_hpf_x[2];          /* FX3_MOD_RAM+0x048..0x04C */
static float   s_hpf_y[2];          /* FX3_MOD_RAM+0x050..0x054 */

static float   s_delay_buf_l[300];  /* FX3_MOD_RAM+0x058..0x507 */
static float   s_delay_buf_r[300];  /* FX3_MOD_RAM+0x508..0x9B7 */

static float   s_aa_b[4];           /* FX3_MOD_RAM+0x9B8..0x9C7 */
static float   s_aa_a[3];           /* FX3_MOD_RAM+0x9C8..0x9D3 */
static float   s_aa_x[4];           /* FX3_MOD_RAM+0x9D4..0x9E3 */
static float   s_aa_y[4];           /* FX3_MOD_RAM+0x9E4..0x9F3 */

static float   s_post_b[4];         /* FX3_MOD_RAM+0x9F4..0xA03 */
static float   s_post_a[3];         /* FX3_MOD_RAM+0xA04..0xA0F */
static float   s_post_l_x[4];       /* FX3_MOD_RAM+0xA10..0xA1F */
static float   s_post_l_y[4];       /* FX3_MOD_RAM+0xA20..0xA2F */
static float   s_post_r_x[4];       /* FX3_MOD_RAM+0xA30..0xA3F */
static float   s_post_r_y[4];       /* FX3_MOD_RAM+0xA40..0xA4F */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float choruium_b_iir3_step(const float b[4], const float a[3],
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

static float choruium_b_delay_rw(float *buf, int32_t *w_idx, int32_t *r_idx,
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

static float choruium_b_sync_subdivision(int32_t rate_idx)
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

void Choruium_B_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_depth_cur  = ((float)knob[0] * kChoruiumBInv255) * 0.7f;
    s_rate_cur   = (float)knob[1];
    s_elevel_cur = (float)knob[2] * kChoruiumBInv255;
    s_sync_cur   = (float)knob[3];

    s_lfo_phase   = 0;
    s_lfo_inc_cur = 0.0f;

    s_delay_w_l = 0;
    s_delay_w_r = 0;
    s_delay_r_l = 0;
    s_delay_r_r = 0;

    memset(s_delay_buf_l, 0, sizeof(s_delay_buf_l));
    memset(s_delay_buf_r, 0, sizeof(s_delay_buf_r));

    s_hpf_x[0] = 0.0f;
    s_hpf_x[1] = 0.0f;
    s_hpf_y[0] = 0.0f;
    s_hpf_y[1] = 0.0f;

    memset(s_aa_x, 0, sizeof(s_aa_x));
    memset(s_aa_y, 0, sizeof(s_aa_y));
    memset(s_post_l_x, 0, sizeof(s_post_l_x));
    memset(s_post_l_y, 0, sizeof(s_post_l_y));
    memset(s_post_r_x, 0, sizeof(s_post_r_x));
    memset(s_post_r_y, 0, sizeof(s_post_r_y));

    /* 1st-order wet high-pass filter (~20 Hz) */
    s_hpf_b[0] =  0.9985773f;
    s_hpf_b[1] = -0.9985773f;
    s_hpf_a1   = -0.9971545f;

    /* 3rd-order BBD anti-aliasing & reconstruction filters */
    s_aa_b[0] = 0.04490419f;
    s_aa_b[1] = 0.1347126f;
    s_aa_b[2] = 0.1347126f;
    s_aa_b[3] = 0.04490419f;
    s_aa_a[0] = -1.229875f;
    s_aa_a[1] =  0.7447681f;
    s_aa_a[2] = -0.1556594f;

    s_post_b[0] = 0.04490419f;
    s_post_b[1] = 0.1347126f;
    s_post_b[2] = 0.1347126f;
    s_post_b[3] = 0.04490419f;
    s_post_a[0] = -1.229875f;
    s_post_a[1] =  0.7447681f;
    s_post_a[2] = -0.1556594f;
}

void Choruium_B_process(float *data,
                        uint16_t frameSize,
                        uint16_t *knob,
                        uchar *bypassType,
                        uchar *moduleSwitch,
                        uint16_t *tapTempo,
                        uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_depth_target = ((float)knob[0] * kChoruiumBInv255) * 0.7f;

    s_rate_target = (float)knob[1];
    int32_t rate_idx = (int32_t)s_rate_target;

    s_elevel_target = (float)knob[2] * kChoruiumBInv255;

    s_sync_target = (float)knob[3];
    int32_t sync_mode = (int32_t)s_sync_target;

    uint16_t tap_ms = tapTempo[0];
    if (sync_mode == 1) {
        float subdiv = choruium_b_sync_subdivision(rate_idx);
        s_lfo_inc_target = 1.0f / ((float)tap_ms * 44.1f * subdiv);
    } else {
        s_lfo_inc_target = 2.2676e-06f + pow1_5[rate_idx] * 0.0002244924f;
    }

    if (frameSize <= 0) {
        return;
    }

    float depth_step   = (s_depth_target - s_depth_cur) * 0.00022676f;
    float lfo_inc_step = (s_lfo_inc_target - s_lfo_inc_cur) * 0.00022676f;
    float elevel_step  = (s_elevel_target - s_elevel_cur) * 0.00022676f;

    for (int32_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        s_depth_cur   += depth_step;
        s_lfo_inc_cur += lfo_inc_step;
        s_elevel_cur  += elevel_step;

        float x_in = data[i];

        /* 1st-order wet HPF (~20 Hz) */
        s_hpf_x[0] = x_in;
        float y_hpf = s_hpf_b[0] * x_in + s_hpf_b[1] * s_hpf_x[1] - s_hpf_a1 * s_hpf_y[1];
        s_hpf_y[0] = y_hpf;
        s_hpf_x[1] = x_in;
        s_hpf_y[1] = y_hpf;

        /* 3rd-order BBD anti-aliasing filter */
        float y_aa = choruium_b_iir3_step(s_aa_b, s_aa_a, s_aa_x, s_aa_y, y_hpf);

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

        float delay_l_samples = 144.0f + (10.0f + (91.0f * lfo_l) * s_depth_cur);
        float delay_r_samples = 144.0f + (10.0f + (91.0f * lfo_r) * s_depth_cur);

        /* Modulated stereo delay lines */
        float del_l = choruium_b_delay_rw(s_delay_buf_l, &s_delay_w_l, &s_delay_r_l,
                                          y_aa, delay_l_samples);
        float del_r = choruium_b_delay_rw(s_delay_buf_r, &s_delay_w_r, &s_delay_r_r,
                                          y_aa, delay_r_samples);

        /* Post-delay 3rd-order BBD reconstruction filters */
        float wet_l = choruium_b_iir3_step(s_post_b, s_post_a, s_post_l_x, s_post_l_y, del_l);
        float wet_r = choruium_b_iir3_step(s_post_b, s_post_a, s_post_r_x, s_post_r_y, del_r);

        data[i]     = x_in + wet_l * s_elevel_cur;
        data[i + 1] = x_in + wet_r * s_elevel_cur;
    }
}
