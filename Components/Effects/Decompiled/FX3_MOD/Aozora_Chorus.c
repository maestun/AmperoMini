/*
 * Decompiled Ampero Mini DSP Effect: Aozora Chorus (internal: AozoraChorus)
 * Primary slot: FX3_MOD[0] (5876 bytes)  |  Also in: FX1[37], FX2_DRV[37]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: unused
 * Entry points: Aozora_Chorus_init @ 0x00040A25, Aozora_Chorus_process @ 0x00040DF5
 *
 * Architecture:
 *   Analog BBD-style stereo chorus (Boss CE-2 / Aozora-inspired) with
 *   tone-controlled pre-emphasis, 4th-order BBD anti-aliasing filter with
 *   0.35x wet feedback, dual-phase triangle LFO modulating L/R 260-sample
 *   interpolated delay lines, and 6th-order (two cascaded 3rd-order IIR)
 *   post-delay BBD reconstruction filters:
 *     - Pre-filters 1..3 (biquads; stage 2 modulated by Tone knob[2])
 *     - Dry path tap after stage 3 -> dry conditioning biquad (stage 5)
 *     - Delay feed = stage3_out + 0.35 * wet_l_prev -> 4th-order IIR (stage 4)
 *     - Triangle LFO (asin(sin(w*n)) * 2/pi): 0.1..10 Hz via pow1_5[Rate] or tap Sync
 *     - Delay L/R: 2.0 + Depth * 255.0 * 0.5 * (1 +/- tri) samples (0.25 <= Depth <= 0.85)
 *     - Post-delay L/R: two cascaded 3rd-order IIR reconstruction filters
 *     - Stereo out: data[i] = wet_l + dry_filtered, data[i+1] = wet_r + dry_filtered
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x163C: 1.0f / 255.0f */
static const float kAozoraInv255 = 0.003921568859368563f;

/* ============================================================================
 * Filter Structures & DTCM State (Original base: FX3_MOD_RAM = 0x2001E000)
 * ============================================================================ */

typedef struct {
    float b[3];
    float x[3];
    float y[3];
} aozora_biquad_state_t;

typedef struct {
    float b[5];
    float a[4]; /* a1..a4 (a0 = 1.0) */
    float x[5];
    float y[5];
} aozora_iir4_state_t;

typedef struct {
    float b[4];
    float a[3]; /* a1..a3 (a0 = 1.0) */
    float x[4];
    float y[4];
} aozora_iir3_state_t;

static int32_t s_lfo_phase;         /* FX3_MOD_RAM+0x000 */
static float   s_lfo_inc_target;    /* FX3_MOD_RAM+0x004 */
static float   s_lfo_inc_cur;       /* FX3_MOD_RAM+0x008 */
static float   s_wet_l;             /* FX3_MOD_RAM+0x00C */
static float   s_wet_r;             /* FX3_MOD_RAM+0x010 */
static float   s_depth_target;      /* FX3_MOD_RAM+0x014 */
static float   s_depth_cur;         /* FX3_MOD_RAM+0x018 */
static float   s_rate_target;       /* FX3_MOD_RAM+0x01C */
static float   s_rate_cur;          /* FX3_MOD_RAM+0x020 */
static float   s_tone_target;       /* FX3_MOD_RAM+0x024 */
static float   s_tone_cur;          /* FX3_MOD_RAM+0x028 */
static float   s_sync_target;       /* FX3_MOD_RAM+0x02C */
static float   s_sync_cur;          /* FX3_MOD_RAM+0x030 */

static int32_t s_delay_w_l;         /* FX3_MOD_RAM+0x034 */
static int32_t s_delay_w_r;         /* FX3_MOD_RAM+0x038 */
static int32_t s_delay_r_l;         /* FX3_MOD_RAM+0x03C */
static int32_t s_delay_r_r;         /* FX3_MOD_RAM+0x040 */

static float s_pre1_a[2];           /* FX3_MOD_RAM+0x044..0x048 */
static float s_tone_a[2];           /* FX3_MOD_RAM+0x04C..0x050 */
static float s_pre3_a[2];           /* FX3_MOD_RAM+0x054..0x058 */
static float s_dry_a[2];            /* FX3_MOD_RAM+0x05C..0x060 */

static float s_delay_buf_l[260];    /* FX3_MOD_RAM+0x064..0x473 */
static float s_delay_buf_r[260];    /* FX3_MOD_RAM+0x474..0x883 */

static aozora_biquad_state_t s_pre1;   /* FX3_MOD_RAM+0x884..0x8A7 */
static aozora_biquad_state_t s_tone;   /* FX3_MOD_RAM+0x8A8..0x8CB */
static aozora_biquad_state_t s_pre3;   /* FX3_MOD_RAM+0x8CC..0x8EF */
static aozora_iir4_state_t   s_bbd_aa; /* FX3_MOD_RAM+0x8F0..0x93B */
static aozora_biquad_state_t s_dry_eq; /* FX3_MOD_RAM+0x93C..0x95F */

/* Post-delay 6th-order reconstruction filter coefficients & states */
static float s_post1_b[4];          /* FX3_MOD_RAM+0x960..0x96F */
static float s_post1_a[3];          /* FX3_MOD_RAM+0x970..0x97B */
static float s_post1_l_x[4];        /* FX3_MOD_RAM+0x97C..0x98B */
static float s_post1_l_y[4];        /* FX3_MOD_RAM+0x98C..0x99B */
static float s_post1_r_x[4];        /* FX3_MOD_RAM+0x99C..0x9AB */
static float s_post1_r_y[4];        /* FX3_MOD_RAM+0x9AC..0x9BB */

static float s_post2_b[4];          /* FX3_MOD_RAM+0x9BC..0x9CB */
static float s_post2_a[3];          /* FX3_MOD_RAM+0x9CC..0x9D7 */
static float s_post2_l_x[4];        /* FX3_MOD_RAM+0x9D8..0x9E7 */
static float s_post2_l_y[4];        /* FX3_MOD_RAM+0x9E8..0x9F7 */
static float s_post2_r_x[4];        /* FX3_MOD_RAM+0x9F8..0xA07 */
static float s_post2_r_y[4];        /* FX3_MOD_RAM+0xA08..0xA17 */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static void aozora_update_tone_coeffs(float tone)
{
    s_tone.b[0] = 0.0281267f + tone * 0.8888539f;
    s_tone.b[1] = 0.002098434f - tone * 1.777708f;
    s_tone.b[2] = tone * 0.8888539f - 0.02602826f;
    s_tone_a[0] = -1.847256f;
    s_tone_a[1] = 0.8514533f;
}

static float aozora_biquad_step(aozora_biquad_state_t *f, const float a[2], float x)
{
    f->x[0] = x;
    float y = f->b[0] * x
            + f->b[1] * f->x[1]
            + f->b[2] * f->x[2]
            - a[0] * f->y[1]
            - a[1] * f->y[2];
    f->y[0] = y;
    f->x[2] = f->x[1];
    f->x[1] = x;
    f->y[2] = f->y[1];
    f->y[1] = y;
    return y;
}

static float aozora_iir4_step(aozora_iir4_state_t *f, float x)
{
    f->x[0] = x;
    float y = f->b[0] * x
            + f->b[1] * f->x[1]
            + f->b[2] * f->x[2]
            + f->b[3] * f->x[3]
            + f->b[4] * f->x[4]
            - f->a[0] * f->y[1]
            - f->a[1] * f->y[2]
            - f->a[2] * f->y[3]
            - f->a[3] * f->y[4];
    f->y[0] = y;
    f->x[4] = f->x[3];
    f->x[3] = f->x[2];
    f->x[2] = f->x[1];
    f->x[1] = x;
    f->y[4] = f->y[3];
    f->y[3] = f->y[2];
    f->y[2] = f->y[1];
    f->y[1] = y;
    return y;
}

static float aozora_iir3_step(const float b[4], const float a[3],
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

static float aozora_delay_rw(float *buf, int32_t *w_idx, int32_t *r_idx,
                             float sample, float delay_samples)
{
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    buf[*w_idx] = sample;
    (*w_idx)++;
    if (*w_idx >= 260) {
        *w_idx = 0;
    }

    int32_t idx = *w_idx - d_int;
    if (idx < 0) {
        idx += 260;
    }
    *r_idx = idx;
    float s_a = buf[idx];

    idx--;
    if (idx < 0) {
        idx += 260;
    }
    *r_idx = idx;
    float s_b = buf[idx];

    return s_b * frac + s_a * (1.0f - frac);
}

static float aozora_sync_subdivision(int32_t rate_idx)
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
    case 9:
    case 10: return 0.33333334f; /* 1.0f / 3.0f */
    case 4:
    default: return 1.0f;
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Aozora_Chorus_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_depth_cur = 0.25f + ((float)knob[0] * kAozoraInv255) * 0.6f;
    s_rate_cur  = (float)knob[1];
    s_tone_cur  = (float)knob[2] * kAozoraInv255;
    s_sync_cur  = (float)knob[3];

    s_lfo_phase   = 0;
    s_lfo_inc_cur = 0.0f;
    s_wet_l       = 0.0f;
    s_wet_r       = 0.0f;

    s_delay_w_l = 0;
    s_delay_w_r = 0;
    s_delay_r_l = 0;
    s_delay_r_r = 0;

    memset(s_delay_buf_l, 0, sizeof(s_delay_buf_l));
    memset(s_delay_buf_r, 0, sizeof(s_delay_buf_r));

    memset(s_pre1.x, 0, sizeof(s_pre1.x));
    memset(s_pre1.y, 0, sizeof(s_pre1.y));
    memset(s_tone.x, 0, sizeof(s_tone.x));
    memset(s_tone.y, 0, sizeof(s_tone.y));
    memset(s_pre3.x, 0, sizeof(s_pre3.x));
    memset(s_pre3.y, 0, sizeof(s_pre3.y));
    memset(s_bbd_aa.x, 0, sizeof(s_bbd_aa.x));
    memset(s_bbd_aa.y, 0, sizeof(s_bbd_aa.y));
    memset(s_dry_eq.x, 0, sizeof(s_dry_eq.x));
    memset(s_dry_eq.y, 0, sizeof(s_dry_eq.y));

    memset(s_post1_l_x, 0, sizeof(s_post1_l_x));
    memset(s_post1_l_y, 0, sizeof(s_post1_l_y));
    memset(s_post1_r_x, 0, sizeof(s_post1_r_x));
    memset(s_post1_r_y, 0, sizeof(s_post1_r_y));
    memset(s_post2_l_x, 0, sizeof(s_post2_l_x));
    memset(s_post2_l_y, 0, sizeof(s_post2_l_y));
    memset(s_post2_r_x, 0, sizeof(s_post2_r_x));
    memset(s_post2_r_y, 0, sizeof(s_post2_r_y));

    /* Pre-filter 1 */
    s_pre1.b[0] = -3.554754f;
    s_pre1.b[1] = -0.2020532f;
    s_pre1.b[2] =  3.3527f;
    s_pre1_a[0] = -0.3003005f;
    s_pre1_a[1] = -0.2955931f;

    /* Tone filter (stage 2) */
    aozora_update_tone_coeffs(s_tone_cur);

    /* Pre-filter 3 */
    s_pre3.b[0] =  2.491296f;
    s_pre3.b[1] = -4.916235f;
    s_pre3.b[2] =  2.424939f;
    s_pre3_a[0] = -1.931303f;
    s_pre3_a[1] =  0.9314535f;

    /* 4th-order BBD anti-aliasing filter (stage 4) */
    s_bbd_aa.b[0] =  0.04354177f;
    s_bbd_aa.b[1] =  0.08708353f;
    s_bbd_aa.b[2] =  0.0f;
    s_bbd_aa.b[3] = -0.08708353f;
    s_bbd_aa.b[4] = -0.04354177f;
    s_bbd_aa.a[0] = -2.182001f;
    s_bbd_aa.a[1] =  1.900185f;
    s_bbd_aa.a[2] = -0.856479f;
    s_bbd_aa.a[3] =  0.1406887f;

    /* Dry path conditioning biquad (stage 5) */
    s_dry_eq.b[0] = -0.1837262f;
    s_dry_eq.b[1] = -0.05251121f;
    s_dry_eq.b[2] =  0.131215f;
    s_dry_a[0]    = -0.07804453f;
    s_dry_a[1]    = -0.816933f;

    /* Post-delay 6th-order reconstruction (two cascaded 3rd-order IIR sections) */
    s_post1_b[0] =  0.03394702f;
    s_post1_b[1] =  0.1018411f;
    s_post1_b[2] =  0.1018411f;
    s_post1_b[3] =  0.03394702f;
    s_post1_a[0] = -1.287718f;
    s_post1_a[1] =  0.8553271f;
    s_post1_a[2] = -0.2322126f;

    s_post2_b[0] = -0.218526f;
    s_post2_b[1] =  0.1560686f;
    s_post2_b[2] =  0.218526f;
    s_post2_b[3] = -0.1560686f;
    s_post2_a[0] = -1.051961f;
    s_post2_a[1] = -0.7409242f;
    s_post2_a[2] =  0.7956243f;
}

void Aozora_Chorus_process(float *data,
                           uint16_t frameSize,
                           uint16_t *knob,
                           uchar *bypassType,
                           uchar *moduleSwitch,
                           uint16_t *tapTempo,
                           uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_depth_target = 0.25f + ((float)knob[0] * kAozoraInv255) * 0.6f;

    s_rate_target = (float)knob[1];
    int32_t rate_idx = (int32_t)s_rate_target;

    s_tone_target = (float)knob[2] * kAozoraInv255;

    s_sync_target = (float)knob[3];
    int32_t sync_mode = (int32_t)s_sync_target;

    uint16_t tap_ms = tapTempo[0];
    if (sync_mode == 1) {
        float subdiv = aozora_sync_subdivision(rate_idx);
        s_lfo_inc_target = 1.0f / ((float)tap_ms * 44.1f * subdiv);
    } else {
        s_lfo_inc_target = 2.2676e-06f + pow1_5[rate_idx] * 0.0002244924f;
    }

    if (frameSize <= 0) {
        return;
    }

    float depth_step   = (s_depth_target - s_depth_cur) * 0.00022676f;
    float lfo_inc_step = (s_lfo_inc_target - s_lfo_inc_cur) * 0.00022676f;

    for (int32_t i = 0; i < frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_tone_cur != s_tone_target) {
            s_tone_cur = s_tone_target;
            aozora_update_tone_coeffs(s_tone_cur);
        }

        s_depth_cur   += depth_step;
        s_lfo_inc_cur += lfo_inc_step;

        float x = data[i];

        /* Pre-emphasis & Tone conditioning cascade */
        float y1 = aozora_biquad_step(&s_pre1, s_pre1_a, x);
        float y2 = aozora_biquad_step(&s_tone, s_tone_a, y1);
        float y3 = aozora_biquad_step(&s_pre3, s_pre3_a, y2);

        /* Delay feed with 0.35x L wet feedback through 4th-order BBD anti-aliasing */
        float aa_in  = y3 + s_wet_l * 0.35f;
        float aa_out = aozora_iir4_step(&s_bbd_aa, aa_in);

        /* Dry path phase/tone conditioning */
        float dry_out = aozora_biquad_step(&s_dry_eq, s_dry_a, y3);

        /* Dual-phase triangle LFO via asin(sin(2*pi*inc*n)) * (2/pi) */
        float period_samples = 1.0f / s_lfo_inc_cur;
        float angle = s_lfo_inc_cur * 6.283185f * (float)s_lfo_phase;
        float tri = asinf(sinf(angle)) * 0.6366197f;

        s_lfo_phase++;
        if ((float)s_lfo_phase >= period_samples) {
            s_lfo_phase = 0;
        }

        float lfo_l = (tri + 1.0f) * 0.5f * 255.0f;
        float lfo_r = (-tri + 1.0f) * 0.5f * 255.0f;

        float delay_l_samples = 2.0f + lfo_l * s_depth_cur;
        float delay_r_samples = 2.0f + lfo_r * s_depth_cur;

        /* Modulated stereo delay lines */
        float del_l = aozora_delay_rw(s_delay_buf_l, &s_delay_w_l, &s_delay_r_l,
                                      aa_out, delay_l_samples);
        float del_r = aozora_delay_rw(s_delay_buf_r, &s_delay_w_r, &s_delay_r_r,
                                      aa_out, delay_r_samples);

        /* Post-delay 6th-order BBD reconstruction filters */
        float p1_l = aozora_iir3_step(s_post1_b, s_post1_a, s_post1_l_x, s_post1_l_y, del_l);
        float wet_l = aozora_iir3_step(s_post2_b, s_post2_a, s_post2_l_x, s_post2_l_y, p1_l);

        float p1_r = aozora_iir3_step(s_post1_b, s_post1_a, s_post1_r_x, s_post1_r_y, del_r);
        float wet_r = aozora_iir3_step(s_post2_b, s_post2_a, s_post2_r_x, s_post2_r_y, p1_r);

        s_wet_l = wet_l;
        s_wet_r = wet_r;

        data[i]     = wet_l + dry_out;
        data[i + 1] = wet_r + dry_out;
    }
}
