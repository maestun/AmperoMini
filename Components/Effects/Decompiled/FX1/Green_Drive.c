/*
 * Decompiled Ampero Mini DSP Effect: Green Drive (internal: GreenDrive)
 * Primary slot: FX1[21] (6472 bytes)  |  Also in: FX2_DRV[0]
 * ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: unused
 * Entry points: Green_Drive_init @ 0x0002411D, Green_Drive_process @ 0x000244DD
 *
 * Architecture:
 *   Ibanez TS-9 Tube Screamer circuit model (mono input, dual-mono output):
 *     - Input buffer biquad + 1st-order ~16 Hz DC-blocking HPF
 *     - Gain-dependent 2nd-order pre-clipping mid-hump filter (~720 Hz HP shelf,
 *       unity DC gain, up to +39.5 dB midrange boost)
 *     - 4x linearly-interpolated oversampled symmetric exponential diode clipper
 *       with gain-dependent ceiling/hardness and 1.2% linear parallel blend
 *     - 40-tap FIR 4x anti-aliasing decimation filter (coeffAntiAliasing4x15k)
 *     - Non-inverting TS-9 clean blend (+0.5x pre-drive HPF signal)
 *     - Tone-dependent quadratic-parameterized 2nd-order active tone filter
 *     - Output volume scaling (1.65x * Volume)
 *     - Two post-EQ voicing biquads + 13 kHz 2nd-order Butterworth output LPF
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x17D4: 1.0f / 255.0f */
static const float kGreenDriveInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: FX1_RAM = 0x20016C00, 496 bytes)
 * ============================================================================ */

static float s_hpf1_a;           /* FX1_RAM+0x000: -0.997735f (1st-order HPF a1) */
static float s_clip_in_cur;      /* FX1_RAM+0x004: current clipper input sample */
static float s_clip_in_prev;     /* FX1_RAM+0x008: previous clipper input sample */
static float s_gain_target;      /* FX1_RAM+0x00C: target Gain (pow2_5[knob[0]]) */
static float s_gain_cur;         /* FX1_RAM+0x010: active Gain (cached for lazy coeff update) */
static float s_tone_target;      /* FX1_RAM+0x014: target Tone (knob[1] / 255) */
static float s_tone_cur;         /* FX1_RAM+0x018: active Tone (cached for lazy coeff update) */
static float s_vol_target;       /* FX1_RAM+0x01C: target Volume (knob[2] / 255) */
static float s_vol_cur;          /* FX1_RAM+0x020: per-block slewed Volume */

static float s_pre_biquad_a[2];  /* FX1_RAM+0x024..0x028: input buffer biquad a1, a2 */
static float s_hpf1_b[2];        /* FX1_RAM+0x02C..0x030: 1st-order HPF b0, b1 */
static float s_hpf1_x[2];        /* FX1_RAM+0x034..0x038: 1st-order HPF x[0..1] */
static float s_hpf1_y[2];        /* FX1_RAM+0x03C..0x040: 1st-order HPF y[0..1] */
static float s_post_eq1_a[2];    /* FX1_RAM+0x044..0x048: post-EQ biquad 1 a1, a2 */
static float s_post_eq2_a[2];    /* FX1_RAM+0x04C..0x050: post-EQ biquad 2 a1, a2 */

static float s_pre_biquad_b[3];  /* FX1_RAM+0x054..0x05C: input buffer biquad b0..b2 */
static float s_pre_biquad_x[3];  /* FX1_RAM+0x060..0x068: input buffer x[0..2] */
static float s_pre_biquad_y[3];  /* FX1_RAM+0x06C..0x074: input buffer y[0..2] */

static float s_drive_flt_b[3];   /* FX1_RAM+0x078..0x080: drive stage b0..b2 */
static float s_drive_flt_a[3];   /* FX1_RAM+0x084..0x08C: drive stage a0..a2 (unnormalized) */
static float s_drive_flt_x[3];   /* FX1_RAM+0x090..0x098: drive stage x[0..2] */
static float s_drive_flt_y[3];   /* FX1_RAM+0x09C..0x0A4: drive stage y[0..2] */

static float s_tone_flt_b[3];    /* FX1_RAM+0x0A8..0x0B0: tone stage b0..b2 */
static float s_tone_flt_a[3];    /* FX1_RAM+0x0B4..0x0BC: tone stage a0..a2 (unnormalized) */
static float s_tone_flt_x[3];    /* FX1_RAM+0x0C0..0x0C8: tone stage x[0..2] */
static float s_tone_flt_y[3];    /* FX1_RAM+0x0CC..0x0D4: tone stage y[0..2] */

static float s_post_eq1_b[3];    /* FX1_RAM+0x0D8..0x0E0: post-EQ biquad 1 b0..b2 */
static float s_post_eq1_x[3];    /* FX1_RAM+0x0E4..0x0EC: post-EQ biquad 1 x[0..2] */
static float s_post_eq1_y[3];    /* FX1_RAM+0x0F0..0x0F8: post-EQ biquad 1 y[0..2] */

static float s_post_eq2_b[3];    /* FX1_RAM+0x0FC..0x104: post-EQ biquad 2 b0..b2 */
static float s_post_eq2_x[3];    /* FX1_RAM+0x108..0x110: post-EQ biquad 2 x[0..2] */
static float s_post_eq2_y[3];    /* FX1_RAM+0x114..0x11C: post-EQ biquad 2 y[0..2] */

static float s_out_lpf_b[3];     /* FX1_RAM+0x120..0x128: 13 kHz Butterworth LPF b0..b2 */
static float s_out_lpf_a[3];     /* FX1_RAM+0x12C..0x134: 13 kHz Butterworth LPF a0..a2 */
static float s_out_lpf_x[3];     /* FX1_RAM+0x138..0x140: output LPF x[0..2] */
static float s_out_lpf_y[3];     /* FX1_RAM+0x144..0x14C: output LPF y[0..2] */

static float s_aa_buf[40];       /* FX1_RAM+0x150..0x1EF: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static void green_drive_update_drive_coeffs(float g)
{
    float b1 = g * (-1.90236f) - 0.1506277f;

    s_drive_flt_b[0] = 5.135709f + g * 45.99104f;
    s_drive_flt_b[1] = b1;
    s_drive_flt_b[2] = g * (-44.08868f) - 4.898255f;

    s_drive_flt_a[0] = g + 0.5466223f;
    s_drive_flt_a[1] = b1;
    s_drive_flt_a[2] = g * 0.9023599f - 0.3091686f;
}

static void green_drive_update_tone_coeffs(float t)
{
    float t2 = t * t;

    s_tone_flt_b[0] = t2 * 0.04877097f  - t * 0.05120952f - 0.0006621532f;
    s_tone_flt_b[1] = -0.0002513449f;
    s_tone_flt_b[2] = t2 * (-0.04877097f) + t * 0.05120952f + 0.0004108082f;

    s_tone_flt_a[0] = t2 - t * 0.9975615f - 0.01601534f;
    s_tone_flt_a[1] = t2 * (-1.892704f)  + t * 1.892704f  + 0.02054326f;
    s_tone_flt_a[2] = t2 * 0.8927039f    - t * 0.8951424f - 0.005080885f;
}

static float green_drive_biquad_norm(float x,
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
    y_hist[1] = y_hist[0];
    return y;
}

static float green_drive_biquad_unnorm(float x,
                                       const float b[3],
                                       const float a[3],
                                       float x_hist[3],
                                       float y_hist[3])
{
    x_hist[0] = x;
    float num = b[0] * x_hist[0]
              + b[1] * x_hist[1]
              + b[2] * x_hist[2]
              - a[1] * y_hist[1]
              - a[2] * y_hist[2];
    float y = num / a[0];
    y_hist[0] = y;

    x_hist[2] = x_hist[1];
    x_hist[1] = x_hist[0];
    y_hist[2] = y_hist[1];
    y_hist[1] = y_hist[0];
    return y;
}

static float green_drive_clip_sample(float u, float clip_drive, float clip_ceiling)
{
    float shaped;
    if (u > 0.0f) {
        shaped = (1.0f - expf(-clip_drive * u)) * clip_ceiling;
    } else {
        shaped = -clip_ceiling * (1.0f - expf(clip_drive * u));
    }
    return u * 0.01200002f + shaped * 0.988f;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Green_Drive_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = pow2_5[knob[0]];
    s_tone_cur = (float)knob[1] * kGreenDriveInv255;
    s_vol_cur  = (float)knob[2] * kGreenDriveInv255;

    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_hpf1_x,       0, sizeof(s_hpf1_x));
    memset(s_hpf1_y,       0, sizeof(s_hpf1_y));
    memset(s_pre_biquad_x, 0, sizeof(s_pre_biquad_x));
    memset(s_pre_biquad_y, 0, sizeof(s_pre_biquad_y));
    memset(s_drive_flt_x,  0, sizeof(s_drive_flt_x));
    memset(s_drive_flt_y,  0, sizeof(s_drive_flt_y));
    memset(s_tone_flt_x,   0, sizeof(s_tone_flt_x));
    memset(s_tone_flt_y,   0, sizeof(s_tone_flt_y));
    memset(s_post_eq1_x,   0, sizeof(s_post_eq1_x));
    memset(s_post_eq1_y,   0, sizeof(s_post_eq1_y));
    memset(s_post_eq2_x,   0, sizeof(s_post_eq2_x));
    memset(s_post_eq2_y,   0, sizeof(s_post_eq2_y));
    memset(s_out_lpf_x,    0, sizeof(s_out_lpf_x));
    memset(s_out_lpf_y,    0, sizeof(s_out_lpf_y));
    memset(s_aa_buf,       0, sizeof(s_aa_buf));

    /* Fixed input buffer biquad + 1st-order DC/sub-bass HPF (~16 Hz) */
    s_pre_biquad_b[0] =  0.9845619f;
    s_pre_biquad_b[1] = -1.755202f;
    s_pre_biquad_b[2] =  0.7709872f;
    s_pre_biquad_a[0] = -1.780913f;
    s_pre_biquad_a[1] =  0.7818087f;

    s_hpf1_b[0] =  0.9988675f;
    s_hpf1_b[1] = -0.9988675f;
    s_hpf1_a    = -0.997735f;

    /* Parametric drive & tone filters */
    green_drive_update_drive_coeffs(s_gain_cur);
    green_drive_update_tone_coeffs(s_tone_cur);

    /* Fixed post-tone voicing biquads */
    s_post_eq1_b[0] = 0.5413983f;
    s_post_eq1_b[1] = 0.2268203f;
    s_post_eq1_b[2] = 0.0463385f;
    s_post_eq1_a[0] = 0.8085755f;
    s_post_eq1_a[1] = 0.3888423f;

    s_post_eq2_b[0] = 3.634734f;
    s_post_eq2_b[1] = 1.874981f;
    s_post_eq2_b[2] = 0.2124392f;
    s_post_eq2_a[0] = 0.9645239f;
    s_post_eq2_a[1] = 0.1237716f;

    /* Fixed 2nd-order Butterworth output LPF (w0 = 1.852186 rad/smp ~= 13.0 kHz) */
    const float w0    = 1.852186f;
    const float alpha = sinf(w0) / 1.414f;
    const float cos_w = cosf(w0);

    s_out_lpf_b[0] = (1.0f - cos_w) * 0.5f;
    s_out_lpf_b[1] =  1.0f - cos_w;
    s_out_lpf_b[2] = s_out_lpf_b[0];
    s_out_lpf_a[0] = 1.0f + alpha;
    s_out_lpf_a[1] = -2.0f * cos_w;
    s_out_lpf_a[2] = 1.0f - alpha;
}

void Green_Drive_process(float *data,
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

    s_gain_target = pow2_5[knob[0]];
    s_tone_target = (float)knob[1] * kGreenDriveInv255;
    s_vol_target  = (float)knob[2] * kGreenDriveInv255;

    /* Per-block linear slewing on Volume (step = 0.005f) */
    if (s_vol_cur != s_vol_target) {
        if (s_vol_target > s_vol_cur) {
            s_vol_cur += 0.005f;
            if (s_vol_cur > s_vol_target) {
                s_vol_cur = s_vol_target;
            }
        } else {
            s_vol_cur -= 0.005f;
            if (s_vol_cur < s_vol_target) {
                s_vol_cur = s_vol_target;
            }
        }
    }

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x = data[i];

        /* Lazy update of Gain and Tone filter coefficients */
        if (s_gain_cur != s_gain_target) {
            s_gain_cur = s_gain_target;
            green_drive_update_drive_coeffs(s_gain_cur);
        }
        if (s_tone_cur != s_tone_target) {
            s_tone_cur = s_tone_target;
            green_drive_update_tone_coeffs(s_tone_cur);
        }

        /* 1. Input buffer biquad */
        float y_pre = green_drive_biquad_norm(x,
                                              s_pre_biquad_b,
                                              s_pre_biquad_a,
                                              s_pre_biquad_x,
                                              s_pre_biquad_y);

        /* 2. 1st-order ~16 Hz DC-blocking HPF (output kept for clean blend) */
        s_hpf1_x[0] = y_pre;
        float y_hpf = s_hpf1_b[0] * s_hpf1_x[0]
                    + s_hpf1_b[1] * s_hpf1_x[1]
                    - s_hpf1_a    * s_hpf1_y[1];
        s_hpf1_y[0] = y_hpf;
        s_hpf1_x[1] = s_hpf1_x[0];
        s_hpf1_y[1] = s_hpf1_y[0];

        /* 3. Gain-dependent TS-9 pre-clipping mid-boost biquad */
        float y_drv = green_drive_biquad_unnorm(y_hpf,
                                                s_drive_flt_b,
                                                s_drive_flt_a,
                                                s_drive_flt_x,
                                                s_drive_flt_y);

        /* 4. 4x oversampled diode soft-clipper with linear upsampling */
        s_clip_in_cur = y_drv;
        float u0 = s_clip_in_prev;
        float dx = (s_clip_in_cur - s_clip_in_prev) / 3.0f;
        float u1 = u0 + dx;
        float u2 = u0 + dx * 2.0f;
        float u3 = u0 + dx * 3.0f;

        float clip_ceiling = 0.42f - s_gain_cur * 0.13f;
        float clip_drive   = 2.5f  + s_gain_cur * 0.5f;

        float c0 = green_drive_clip_sample(u0, clip_drive, clip_ceiling);
        float c1 = green_drive_clip_sample(u1, clip_drive, clip_ceiling);
        float c2 = green_drive_clip_sample(u2, clip_drive, clip_ceiling);
        float c3 = green_drive_clip_sample(u3, clip_drive, clip_ceiling);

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

        /* 5. Non-inverting TS-9 clean blend (+0.5 * pre-drive HPF signal) */
        float y_blend = y_clip + s_hpf1_y[0] * 0.5f;

        /* 6. Active Tone biquad */
        float y_tone = green_drive_biquad_unnorm(y_blend,
                                                 s_tone_flt_b,
                                                 s_tone_flt_a,
                                                 s_tone_flt_x,
                                                 s_tone_flt_y);

        /* 7. Volume stage + two post-voicing biquads + 13 kHz output LPF */
        float y_vol = y_tone * 1.65f * s_vol_cur;
        float y_eq1 = green_drive_biquad_norm(y_vol,
                                              s_post_eq1_b,
                                              s_post_eq1_a,
                                              s_post_eq1_x,
                                              s_post_eq1_y);
        float y_eq2 = green_drive_biquad_norm(y_eq1,
                                              s_post_eq2_b,
                                              s_post_eq2_a,
                                              s_post_eq2_x,
                                              s_post_eq2_y);
        float out = green_drive_biquad_unnorm(y_eq2,
                                              s_out_lpf_b,
                                              s_out_lpf_a,
                                              s_out_lpf_x,
                                              s_out_lpf_y);

        data[i]     = out;
        data[i + 1] = out;
    }
}
