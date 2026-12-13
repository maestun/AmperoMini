/*
 * Decompiled Ampero Mini DSP Effect: Messe Bass 400 (internal: MesseBass400)
 * Primary slot: AMP[51] (7216 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Messe_Bass_400_init @ 0x000304D9, Messe_Bass_400_process @ 0x000308C9
 *
 * Knobs (5):
 *   knob[0] = Volume (0..255 -> pow2_5[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Master (0..255 -> knob[1] * d255, slewed +-0.0001/sample)
 *   knob[2] = Bass   (0..255 -> pow2[knob[2]], stepped when active)
 *   knob[3] = Middle (0..255 -> knob[3] * d255, stepped when active)
 *   knob[4] = Treble (0..255 -> knob[4] * d255, slewed +-0.0001/sample)
 *
 * Architecture (Mesa/Boogie Bass 400+ tube bass amplifier model):
 *   Mono-in (L) -> High-gain Pre-Voicing Biquad 1 (~+65.8 dB)
 *   -> Volume-dependent 1st-order IIR coupling/HPF network
 *   -> Pre-Voicing Biquad 2 (low-end warmth shelf, unnormalized a0)
 *   -> * 0.1f -> 4x linear-interpolated oversampler (t = 0, 1/3, 2/3, 1)
 *   -> symmetric exponential soft clipper: sgn(u) * 40 * (1 - exp(-0.25 * |u|))
 *   -> 40-tap coeffAntiAliasing4x15k FIR decimator
 *   -> 3rd-order passive Bass/Middle/Treble tone stack (unnormalized a0)
 *   -> * 0.4f * Master -> 6-stage post-voicing biquad chain -> dual-mono out (L & R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 660 bytes)
 * ============================================================================ */

/* 4x linear oversampler input history (AMP_RAM+0x00..+0x04) */
static float s_ws_x_cur;         /* AMP_RAM+0x00 */
static float s_ws_x_prev;        /* AMP_RAM+0x04 */

/* Parameter target/current pairs (AMP_RAM+0x08..+0x2C) */
static float s_vol_target;       /* AMP_RAM+0x08: pow2_5[knob[0]] */
static float s_vol_cur;          /* AMP_RAM+0x0C: slewed Volume */
static float s_master_target;    /* AMP_RAM+0x10: knob[1] * d255 */
static float s_master_cur;       /* AMP_RAM+0x14: slewed Master */
static float s_bass_target;      /* AMP_RAM+0x18: pow2[knob[2]] */
static float s_bass_cur;         /* AMP_RAM+0x1C: active Bass */
static float s_mid_target;       /* AMP_RAM+0x20: knob[3] * d255 */
static float s_mid_cur;          /* AMP_RAM+0x24: active Middle */
static float s_treble_target;    /* AMP_RAM+0x28: knob[4] * d255 */
static float s_treble_cur;       /* AMP_RAM+0x2C: slewed Treble */

/* Pre-filter 1 normalized feedback coefficients (AMP_RAM+0x30..+0x34) */
static float s_pre1_a[2];        /* AMP_RAM+0x30..+0x34 */

/* Volume-dependent 1st-order IIR filter (AMP_RAM+0x38..+0x54) */
static float s_vol_flt_b[2];     /* AMP_RAM+0x38..+0x3C */
static float s_vol_flt_a[2];     /* AMP_RAM+0x40..+0x44 (unnormalized a0) */
static float s_vol_flt_x[2];     /* AMP_RAM+0x48..+0x4C */
static float s_vol_flt_y[2];     /* AMP_RAM+0x50..+0x54 */

/* Post-voicing biquads 1..6 normalized feedback coefficients (AMP_RAM+0x58..+0x84) */
static float s_post1_a[2];       /* AMP_RAM+0x58..+0x5C */
static float s_post2_a[2];       /* AMP_RAM+0x60..+0x64 */
static float s_post3_a[2];       /* AMP_RAM+0x68..+0x6C */
static float s_post4_a[2];       /* AMP_RAM+0x70..+0x74 */
static float s_post5_a[2];       /* AMP_RAM+0x78..+0x7C */
static float s_post6_a[2];       /* AMP_RAM+0x80..+0x84 */

/* Pre-voicing biquad 1 (AMP_RAM+0x88..+0xA8) */
static float s_pre1_b[3];        /* AMP_RAM+0x88..+0x90 */
static float s_pre1_x[3];        /* AMP_RAM+0x94..+0x9C */
static float s_pre1_y[3];        /* AMP_RAM+0xA0..+0xA8 */

/* Pre-voicing biquad 2 (AMP_RAM+0xAC..+0xD8, unnormalized a0) */
static float s_pre2_b[3];        /* AMP_RAM+0xAC..+0xB4 */
static float s_pre2_a[3];        /* AMP_RAM+0xB8..+0xC0 */
static float s_pre2_x[3];        /* AMP_RAM+0xC4..+0xCC */
static float s_pre2_y[3];        /* AMP_RAM+0xD0..+0xD8 */

/* 3rd-order passive Bass/Middle/Treble tone stack (AMP_RAM+0xDC..+0x118) */
static float s_ts_b[4];          /* AMP_RAM+0xDC..+0xE8 */
static float s_ts_a[4];          /* AMP_RAM+0xEC..+0xF8 (unnormalized a0) */
static float s_ts_x[4];          /* AMP_RAM+0xFC..+0x108 */
static float s_ts_y[4];          /* AMP_RAM+0x10C..+0x118 */

/* 6-stage post-master voicing biquads (AMP_RAM+0x11C..+0x1F0) */
static float s_post1_b[3], s_post1_x[3], s_post1_y[3]; /* AMP_RAM+0x11C..+0x13C */
static float s_post2_b[3], s_post2_x[3], s_post2_y[3]; /* AMP_RAM+0x140..+0x160 */
static float s_post3_b[3], s_post3_x[3], s_post3_y[3]; /* AMP_RAM+0x164..+0x184 */
static float s_post4_b[3], s_post4_x[3], s_post4_y[3]; /* AMP_RAM+0x188..+0x1A8 */
static float s_post5_b[3], s_post5_x[3], s_post5_y[3]; /* AMP_RAM+0x1AC..+0x1CC */
static float s_post6_b[3], s_post6_x[3], s_post6_y[3]; /* AMP_RAM+0x1D0..+0x1F0 */

/* 40-tap 4x anti-aliasing decimation FIR history (AMP_RAM+0x1F4..+0x290) */
static float s_fir_buf[40];      /* AMP_RAM+0x1F4..+0x290 */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float messe_bass_slew(float cur, float target, float step)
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

static void messe_bass_update_vol_filter(float v)
{
    float v2 = v * v;

    s_vol_flt_b[0] = v * -0.47f;
    s_vol_flt_b[1] = v *  0.47f;
    s_vol_flt_a[0] = (v2 - v * 1.000241f) - 1.970475f;
    s_vol_flt_a[1] = (v * 0.9997588f - v2) + 1.969525f;
}

/* sub_000310D8: 3rd-order passive Bass/Middle/Treble tone stack */
static void messe_bass_update_tonestack(void)
{
    float b  = s_bass_cur;
    float m  = s_mid_cur;
    float t  = s_treble_cur;
    float bm = b * m;
    float bt = b * t;

    s_ts_b[0] = b  *  0.001946392f
              + m  *  0.0001831003f
              + t  *  0.001419534f
              + bm *  0.1291185f
              + bt;

    s_ts_b[1] = b  * -0.001739622f
              - m  *  0.0001573252f
              - t  *  0.001417346f
              - bm *  0.3691185f
              - 3.0f * bt;

    s_ts_b[2] = bm *  0.3508815f
              - m  *  0.0001831003f
              - t  *  0.001419534f
              - b  *  0.001946392f
              + 3.0f * bt;

    s_ts_b[3] = b  *  0.001739622f
              + m  *  0.0001573252f
              + t  *  0.001417346f
              - bm *  0.1108815f
              - bt;

    s_ts_a[0] = b  *  1.092649f
              + m  *  0.0001831003f
              + bm *  0.1291185f
              + 0.00154829f;

    s_ts_a[1] = b  * -3.092443f
              - m  *  0.0001573252f
              - bm *  0.3691185f
              - 0.001288391f;

    s_ts_a[2] = b  *  2.907351f
              - m  *  0.0001831003f
              + bm *  0.3508815f
              - 0.001547893f;

    s_ts_a[3] = m  *  0.0001573252f
              - b  *  0.9075574f
              - bm *  0.1108815f
              + 0.001288788f;
}

static float messe_bass_biquad_df1(const float b[3], const float a[2],
                                   float x[3], float y[3], float in)
{
    x[0] = in;
    float out = b[0] * x[0]
              + b[1] * x[1]
              + b[2] * x[2]
              - a[0] * y[1]
              - a[1] * y[2];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;

    return out;
}

static float messe_bass_waveshape(float u)
{
    float mag = (u < 0.0f) ? -u : u;
    float sat = 1.0f - expf(-0.25f * mag);
    return (u > 0.0f) ? (sat * 40.0f) : (sat * -40.0f);
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Messe_Bass_400_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = pow2_5[knob[0]];
    s_master_cur = (float)knob[1] * d255;
    s_bass_cur   = pow2[knob[2]];
    s_mid_cur    = (float)knob[3] * d255;
    s_treble_cur = (float)knob[4] * d255;

    s_ws_x_cur  = 0.0f;
    s_ws_x_prev = 0.0f;

    memset(s_pre1_x,    0, sizeof(s_pre1_x));
    memset(s_pre1_y,    0, sizeof(s_pre1_y));
    memset(s_vol_flt_x, 0, sizeof(s_vol_flt_x));
    memset(s_vol_flt_y, 0, sizeof(s_vol_flt_y));
    memset(s_pre2_x,    0, sizeof(s_pre2_x));
    memset(s_pre2_y,    0, sizeof(s_pre2_y));
    memset(s_ts_x,      0, sizeof(s_ts_x));
    memset(s_ts_y,      0, sizeof(s_ts_y));
    memset(s_post1_x,   0, sizeof(s_post1_x));
    memset(s_post1_y,   0, sizeof(s_post1_y));
    memset(s_post2_x,   0, sizeof(s_post2_x));
    memset(s_post2_y,   0, sizeof(s_post2_y));
    memset(s_post3_x,   0, sizeof(s_post3_x));
    memset(s_post3_y,   0, sizeof(s_post3_y));
    memset(s_post4_x,   0, sizeof(s_post4_x));
    memset(s_post4_y,   0, sizeof(s_post4_y));
    memset(s_post5_x,   0, sizeof(s_post5_x));
    memset(s_post5_y,   0, sizeof(s_post5_y));
    memset(s_post6_x,   0, sizeof(s_post6_x));
    memset(s_post6_y,   0, sizeof(s_post6_y));
    memset(s_fir_buf,   0, sizeof(s_fir_buf));

    /* Pre-voicing biquad 1 (high-gain preamp input stage) */
    s_pre1_b[0] =  1941.625f;
    s_pre1_b[1] = -3880.86f;
    s_pre1_b[2] =  1939.236f;
    s_pre1_a[0] = -1.990117f;
    s_pre1_a[1] =  0.9901446f;

    /* 1st-order Volume coupling/HPF network */
    messe_bass_update_vol_filter(s_vol_cur);

    /* Pre-voicing biquad 2 (unnormalized a0, gentle low-end shelf) */
    s_pre2_b[0] =  1.0063f;
    s_pre2_b[1] = -2.0f;
    s_pre2_b[2] =  0.9937f;
    s_pre2_a[0] =  1.0045f;
    s_pre2_a[1] = -2.0f;
    s_pre2_a[2] =  0.9955f;

    /* 3rd-order Bass/Middle/Treble tone stack */
    messe_bass_update_tonestack();

    /* 6-stage post-master voicing biquad chain */
    s_post1_b[0] =  0.6443336f;
    s_post1_b[1] = -1.285226f;
    s_post1_b[2] =  0.6409417f;
    s_post1_a[0] = -1.997685f;
    s_post1_a[1] =  0.9977683f;

    s_post2_b[0] =  0.7104644f;
    s_post2_b[1] = -1.285226f;
    s_post2_b[2] =  0.5748235f;
    s_post2_a[0] = -1.474851f;
    s_post2_a[1] =  0.4787512f;

    s_post3_b[0] =  0.6568663f;
    s_post3_b[1] = -1.285226f;
    s_post3_b[2] =  0.6289176f;
    s_post3_a[0] = -1.764616f;
    s_post3_a[1] =  0.7647921f;

    s_post4_b[0] =  1.285226f;
    s_post4_b[1] = -0.8134097f;
    s_post4_b[2] =  0.0958368f;
    s_post4_a[0] = -1.003889f;
    s_post4_a[1] =  0.063005f;

    s_post5_b[0] =  0.9784265f;
    s_post5_b[1] = -1.285226f;
    s_post5_b[2] =  0.4932884f;
    s_post5_a[0] = -1.333032f;
    s_post5_a[1] =  0.5722206f;

    s_post6_b[0] =  1.285226f;
    s_post6_b[1] =  0.4723738f;
    s_post6_b[2] =  0.0028462f;
    s_post6_a[0] =  0.0628476f;
    s_post6_a[1] =  4.29e-05f;
}

void Messe_Bass_400_process(float *data,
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

    s_vol_target    = pow2_5[knob[0]];
    s_master_target = (float)knob[1] * d255;
    s_bass_target   = pow2[knob[2]];
    s_mid_target    = (float)knob[3] * d255;
    s_treble_target = (float)knob[4] * d255;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_vol_cur    = messe_bass_slew(s_vol_cur,    s_vol_target,    0.0001f);
        s_master_cur = messe_bass_slew(s_master_cur, s_master_target, 0.0001f);
        s_treble_cur = messe_bass_slew(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_vol_cur != s_vol_target) {
            messe_bass_update_vol_filter(s_vol_cur);
        }

        if ((s_bass_cur != s_bass_target) ||
            (s_mid_cur != s_mid_target) ||
            (s_treble_cur != s_treble_target)) {
            s_bass_cur = s_bass_target;
            s_mid_cur  = s_mid_target;
            messe_bass_update_tonestack();
        }

        /* 1. High-gain pre-voicing biquad 1 */
        float x1 = messe_bass_biquad_df1(s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y, data[i]);

        /* 2. Volume-dependent 1st-order coupling/HPF IIR */
        s_vol_flt_x[0] = x1;
        float x2 = (s_vol_flt_b[0] * s_vol_flt_x[0]
                  + s_vol_flt_b[1] * s_vol_flt_x[1]
                  - s_vol_flt_a[1] * s_vol_flt_y[1]) / s_vol_flt_a[0];
        s_vol_flt_y[0] = x2;
        s_vol_flt_x[1] = s_vol_flt_x[0];
        s_vol_flt_y[1] = x2;

        /* 3. Pre-voicing biquad 2 (unnormalized a0) */
        s_pre2_x[0] = x2;
        float x3 = (s_pre2_b[0] * s_pre2_x[0]
                  + s_pre2_b[1] * s_pre2_x[1]
                  + s_pre2_b[2] * s_pre2_x[2]
                  - s_pre2_a[1] * s_pre2_y[1]
                  - s_pre2_a[2] * s_pre2_y[2]) / s_pre2_a[0];
        s_pre2_y[0] = x3;
        s_pre2_x[2] = s_pre2_x[1];
        s_pre2_x[1] = s_pre2_x[0];
        s_pre2_y[2] = s_pre2_y[1];
        s_pre2_y[1] = x3;

        /* 4. 4x linear-interpolated oversampling + exponential soft clipping */
        s_ws_x_cur = x3 * 0.1f;
        float x_prev = s_ws_x_prev;
        float step   = (s_ws_x_cur - x_prev) / 3.0f;

        float u0 = x_prev;
        float u1 = x_prev + step;
        float u2 = x_prev + step * 2.0f;
        float u3 = x_prev + step * 3.0f;

        float w0 = messe_bass_waveshape(u0);
        float w1 = messe_bass_waveshape(u1);
        float w2 = messe_bass_waveshape(u2);
        float w3 = messe_bass_waveshape(u3);

        /* 5. 40-tap 4x anti-aliasing FIR decimation (15 kHz cutoff) */
        memmove(&s_fir_buf[4], &s_fir_buf[0], 36u * sizeof(float));
        s_fir_buf[3] = w0;
        s_fir_buf[2] = w1;
        s_fir_buf[1] = w2;
        s_fir_buf[0] = w3;

        float y_dec = 0.0f;
        for (int k = 39; k >= 0; k -= 2) {
            y_dec += coeffAntiAliasing4x15k[k]     * s_fir_buf[k];
            y_dec += coeffAntiAliasing4x15k[k - 1] * s_fir_buf[k - 1];
        }
        s_ws_x_prev = s_ws_x_cur;

        /* 6. 3rd-order passive Bass/Middle/Treble tone stack */
        s_ts_x[0] = y_dec;
        float ts_num = s_ts_b[0] * s_ts_x[0]
                     + s_ts_b[1] * s_ts_x[1]
                     + s_ts_b[2] * s_ts_x[2]
                     + s_ts_b[3] * s_ts_x[3];
        float ts_den = s_ts_a[1] * s_ts_y[1]
                     + s_ts_a[2] * s_ts_y[2]
                     + s_ts_a[3] * s_ts_y[3];
        float y_ts = (ts_num - ts_den) / s_ts_a[0];
        s_ts_y[0] = y_ts;

        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = s_ts_x[0];
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y_ts;

        /* 7. Master level scaling + 6-stage post-voicing biquad chain */
        float y = y_ts * 0.4f * s_master_cur;
        y = messe_bass_biquad_df1(s_post1_b, s_post1_a, s_post1_x, s_post1_y, y);
        y = messe_bass_biquad_df1(s_post2_b, s_post2_a, s_post2_x, s_post2_y, y);
        y = messe_bass_biquad_df1(s_post3_b, s_post3_a, s_post3_x, s_post3_y, y);
        y = messe_bass_biquad_df1(s_post4_b, s_post4_a, s_post4_x, s_post4_y, y);
        y = messe_bass_biquad_df1(s_post5_b, s_post5_a, s_post5_x, s_post5_y, y);
        y = messe_bass_biquad_df1(s_post6_b, s_post6_a, s_post6_x, s_post6_y, y);

        /* Dual-mono output */
        data[i]     = y;
        data[i + 1] = y;
    }
}
