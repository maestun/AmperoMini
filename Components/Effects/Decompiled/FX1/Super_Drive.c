/*
 * Super Drive (internal: SuperDrive)
 * Primary slot: FX1[22]   ITCM: 0x00023800  DTCM: 0x20016C00  SDRAM: 0x80780000 (unused)
 *   Entry points: init=0x00023CD9  process=0x00023F69  Binary size: 6480 bytes
 * Secondary slot: FX2_DRV[1] ITCM: 0x00029C00  DTCM: 0x20019000  SDRAM: 0x803E0000 (unused)
 *   Entry points: init=0x0002A0D9  process=0x0002A369
 *
 * Knobs (3):
 *   [0] Gain   (0..255 -> pow1_5[knob[0]], controls 1st-order pre-clipping shelf & clipper ceilings)
 *   [1] Tone   (0..255 -> pow2[knob[1]], controls 3rd-order active tone IIR filter)
 *   [2] Volume (0..255 -> 0.0..1.0 linear, slewed +-0.005/block, applied as 0.8f * vol)
 *
 * Topology (Boss SD-1 style asymmetric overdrive):
 *   Input HPF biquad -> 1st-order ~721 Hz high-shelf pre-emphasis (x3.0) ->
 *   4x linear oversampling -> asymmetric exponential diode clipper (2-vs-1 diode) ->
 *   40-tap FIR decimation (coeffAntiAliasing4x15k) -> summed with clean post-HPF signal ->
 *   3rd-order Tone IIR -> Volume (0.8 * vol) -> 4 cascaded fixed post-EQ biquads.
 * Mono-in (L) -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

#define SUPER_DRIVE_D255 0.00392156886f /* PLUGIN+0x17EC: 1.0f / 255.0f */

typedef struct {
    float b[3];
    float x[3];
    float y[3];
} sd_biquad_bx_t;

/* Original DTCM (FX1_RAM = 0x20016C00) state layout */
static float s_pre_drv_a1;         /* FX1_RAM+0x00: -0.9023599f */
static float s_os_cur;             /* FX1_RAM+0x04: current sample into 4x oversampler */
static float s_os_prev;            /* FX1_RAM+0x08: previous sample into 4x oversampler */
static float s_gain_cur;           /* FX1_RAM+0x0C */
static float s_gain_prev;          /* FX1_RAM+0x10 */
static float s_tone_cur;           /* FX1_RAM+0x14 */
static float s_tone_prev;          /* FX1_RAM+0x18 */
static float s_vol_cur;            /* FX1_RAM+0x1C */
static float s_vol_prev;           /* FX1_RAM+0x20 */

static float s_pre_hpf_a[2];       /* FX1_RAM+0x24..0x2B: a1, a2 (a0 = 1.0f) */
static float s_pre_drv_b[2];       /* FX1_RAM+0x2C..0x33: b0, b1 */
static float s_pre_drv_x[2];       /* FX1_RAM+0x34..0x3B */
static float s_pre_drv_y[2];       /* FX1_RAM+0x3C..0x43 */
static float s_post_bq_a[4][2];    /* FX1_RAM+0x44..0x63: 4 post-EQ biquad a1, a2 pairs */

static sd_biquad_bx_t s_pre_hpf;   /* FX1_RAM+0x64..0x87: input HPF b[3], x[3], y[3] */

static float s_tone_b[4];          /* FX1_RAM+0x88..0x97: 3rd-order tone numerator */
static float s_tone_a[4];          /* FX1_RAM+0x98..0xA7: 3rd-order tone denominator */
static float s_tone_x[4];          /* FX1_RAM+0xA8..0xB7 */
static float s_tone_y[4];          /* FX1_RAM+0xB8..0xC7 */

static sd_biquad_bx_t s_post_bq[4]; /* FX1_RAM+0xC8..0x157: 4 fixed post-EQ biquads */
static float s_aa_buf[40];         /* FX1_RAM+0x158..0x1F7: 4x anti-aliasing FIR delay line */

static void sd_update_gain(float g)
{
    s_pre_drv_b[0] = 7.678497f + g * 202.3787f;
    s_pre_drv_b[1] = g * (-202.3787f) - 7.580857f;
    s_pre_drv_a1   = -0.9023599f;
}

/*
 * 3rd-order active Tone IIR filter coefficients (matches sub_00024660 and inline
 * update in Super_Drive_process at 0x00024086..0x00024148).
 */
static void sd_update_tone(float t)
{
    float t2 = t * t;

    s_tone_b[0] =  0.05925575f * t2 - 0.06227284f * t - 0.002636647f;
    s_tone_b[1] = -0.04718737f * t2 + 0.04417027f * t - 0.000388622f;
    s_tone_b[2] = -0.05925575f * t2 + 0.06227284f * t + 0.00212987f;
    s_tone_b[3] =  0.04718737f * t2 - 0.04417027f * t - 0.0001181547f;

    s_tone_a[0] =  t2 - 0.9703721f * t - 0.07412393f;
    s_tone_a[1] = -2.677823f * t2 + 2.654229f * t + 0.1007541f;
    s_tone_a[2] =  2.379782f * t2 - 2.40941f  * t - 0.005807722f;
    s_tone_a[3] = -0.7019593f * t2 + 0.725553f * t - 0.02183601f;
}

static float sd_biquad_process(sd_biquad_bx_t *bq, const float a[2], float x)
{
    bq->x[0] = x;
    float y = bq->x[0] * bq->b[0] +
              bq->x[1] * bq->b[1] +
              bq->x[2] * bq->b[2] -
              bq->y[1] * a[0] -
              bq->y[2] * a[1];
    bq->y[0] = y;

    bq->x[2] = bq->x[1];
    bq->x[1] = bq->x[0];
    bq->y[2] = bq->y[1];
    bq->y[1] = bq->y[0];
    return y;
}

static float sd_clip_sample(float x, float v_pos, float v_neg)
{
    float clipped;
    if (x > 0.0f) {
        clipped = (1.0f - expf(-x)) * v_pos;
    } else {
        clipped = -(v_neg * (1.0f - expf(2.0f * x)));
    }
    return x * 0.004999995f + clipped * 0.995f;
}

void Super_Drive_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_prev = pow1_5[knob[0]];
    s_tone_prev = pow2[knob[1]];
    s_vol_prev  = (float)knob[2] * SUPER_DRIVE_D255;

    s_os_cur  = 0.0f;
    s_os_prev = 0.0f;

    memset(s_pre_hpf.x, 0, sizeof(s_pre_hpf.x));
    memset(s_pre_hpf.y, 0, sizeof(s_pre_hpf.y));
    memset(s_pre_drv_x, 0, sizeof(s_pre_drv_x));
    memset(s_pre_drv_y, 0, sizeof(s_pre_drv_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    for (int k = 0; k < 4; ++k) {
        memset(s_post_bq[k].x, 0, sizeof(s_post_bq[k].x));
        memset(s_post_bq[k].y, 0, sizeof(s_post_bq[k].y));
    }
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Input HPF biquad */
    s_pre_hpf.b[0] =  0.9474373f;
    s_pre_hpf.b[1] = -1.653877f;
    s_pre_hpf.b[2] =  0.7064399f;
    s_pre_hpf_a[0] = -1.731344f;
    s_pre_hpf_a[1] =  0.7357801f;

    /* 1st-order pre-clipping drive shelf */
    sd_update_gain(s_gain_prev);

    /* 3rd-order active Tone IIR */
    sd_update_tone(s_tone_prev);

    /* 4 fixed post-EQ voicing biquads */
    s_post_bq[0].b[0] =  0.6423919f;
    s_post_bq[0].b[1] = -1.177958f;
    s_post_bq[0].b[2] =  0.5358011f;
    s_post_bq_a[0][0] = -1.900312f;
    s_post_bq_a[0][1] =  0.9014434f;

    s_post_bq[1].b[0] =  0.7553991f;
    s_post_bq[1].b[1] = -1.478904f;
    s_post_bq[1].b[2] =  0.7241716f;
    s_post_bq_a[1][0] = -1.914366f;
    s_post_bq_a[1][1] =  0.9152732f;

    s_post_bq[2].b[0] =  1.478904f;
    s_post_bq[2].b[1] = -1.36205f;
    s_post_bq[2].b[2] =  0.2232545f;
    s_post_bq_a[2][0] = -0.7326539f;
    s_post_bq_a[2][1] =  0.0624952f;

    s_post_bq[3].b[0] =  1.478904f;
    s_post_bq[3].b[1] = -0.0232218f;
    s_post_bq[3].b[2] =  0.0002093f;
    s_post_bq_a[3][0] = -0.1356064f;
    s_post_bq_a[3][1] =  0.0139669f;
}

void Super_Drive_process(float *data,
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

    s_gain_cur = pow1_5[knob[0]];
    s_tone_cur = pow2[knob[1]];
    s_vol_cur  = (float)knob[2] * SUPER_DRIVE_D255;

    /* Linear volume slew (+-0.005 / block) */
    if (s_vol_prev != s_vol_cur) {
        if (s_vol_cur > s_vol_prev) {
            s_vol_prev += 0.005f;
            if (s_vol_prev > s_vol_cur) {
                s_vol_prev = s_vol_cur;
            }
        } else {
            s_vol_prev -= 0.005f;
            if (s_vol_prev < s_vol_cur) {
                s_vol_prev = s_vol_cur;
            }
        }
    }

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_gain_prev != s_gain_cur) {
            s_gain_prev = s_gain_cur;
            sd_update_gain(s_gain_cur);
        }

        if (s_tone_prev != s_tone_cur) {
            s_tone_prev = s_tone_cur;
            sd_update_tone(s_tone_cur);
        }

        /* Stage 1: Input HPF biquad */
        float hpf_out = sd_biquad_process(&s_pre_hpf, s_pre_hpf_a, x_in);

        /* Stage 2: 1st-order pre-clipping high-shelf (feedback path) + 3x gain */
        s_pre_drv_x[0] = hpf_out;
        float drv_u = s_pre_drv_b[0] * s_pre_drv_x[0] +
                      s_pre_drv_b[1] * s_pre_drv_x[1] -
                      s_pre_drv_a1   * s_pre_drv_y[1];
        s_pre_drv_x[1] = hpf_out;
        s_pre_drv_y[1] = drv_u;
        float drv_out  = drv_u * 3.0f;
        s_pre_drv_y[0] = drv_out;
        s_os_cur       = drv_out;

        /* Stage 3: 4x linear interpolation + asymmetric diode clipper + 40-tap FIR decimation */
        float v_pos = 1.4f  - s_gain_prev * 0.3f;
        float v_neg = 0.65f - s_gain_prev * 0.15f;
        float delta = (s_os_cur - s_os_prev) / 3.0f;

        float x0 = s_os_prev;
        float x1 = s_os_prev + delta;
        float x2 = s_os_prev + 2.0f * delta;
        float x3 = s_os_prev + 3.0f * delta;

        float y0 = sd_clip_sample(x0, v_pos, v_neg);
        float y1 = sd_clip_sample(x1, v_pos, v_neg);
        float y2 = sd_clip_sample(x2, v_pos, v_neg);
        float y3 = sd_clip_sample(x3, v_pos, v_neg);

        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = y0;
        s_aa_buf[2] = y1;
        s_aa_buf[1] = y2;
        s_aa_buf[0] = y3;

        float aa_out = 0.0f;
        for (int k = 39; k >= 0; --k) {
            aa_out += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }
        s_os_prev = s_os_cur;

        /* Stage 4: Non-inverting op-amp clean+clipped sum -> 3rd-order Tone IIR */
        s_tone_x[0] = hpf_out + aa_out;
        float tone_out = (s_tone_x[0] * s_tone_b[0] +
                          s_tone_x[1] * s_tone_b[1] +
                          s_tone_x[2] * s_tone_b[2] +
                          s_tone_x[3] * s_tone_b[3] -
                          s_tone_y[1] * s_tone_a[1] -
                          s_tone_y[2] * s_tone_a[2] -
                          s_tone_y[3] * s_tone_a[3]) / s_tone_a[0];
        s_tone_y[0] = tone_out;

        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = s_tone_x[0];
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = s_tone_y[0];

        /* Stage 5: Output volume (0.8 * vol_prev) + 4 cascaded post-EQ biquads */
        float y = tone_out * 0.8f * s_vol_prev;
        y = sd_biquad_process(&s_post_bq[0], s_post_bq_a[0], y);
        y = sd_biquad_process(&s_post_bq[1], s_post_bq_a[1], y);
        y = sd_biquad_process(&s_post_bq[2], s_post_bq_a[2], y);
        y = sd_biquad_process(&s_post_bq[3], s_post_bq_a[3], y);

        data[i]     = y;
        data[i + 1] = y;
    }
}
