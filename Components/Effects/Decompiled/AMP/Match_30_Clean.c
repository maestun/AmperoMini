/*
 * Decompiled Ampero Mini DSP Effect: Match 30 Clean (internal: Match30Clean)
 * Primary slot: AMP[54] (10292 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Match_30_Clean_init @ 0x000307B9, Match_30_Clean_process @ 0x00031181
 *
 * Knobs (5):
 *   knob[0] = Volume   (0..255 -> (float)knob[0] * d255 * 0.99f, slewed +-0.004/block)
 *   knob[1] = Tone Cut (0..255 -> pow3[knob[1]], slewed +-0.004/block)
 *   knob[2] = Master   (0..255 -> (float)knob[2] * d255, slewed +-0.004/block)
 *   knob[3] = Bass     (0..255 -> pow3[knob[3]] * 0.99f, slewed +-0.0005/sample)
 *   knob[4] = Treble   (0..255 -> (float)knob[4] * d255, slewed +-0.0005/sample)
 *
 * Architecture (Matchless DC-30 Clean channel model):
 *   Mono-in (L) -> *0.03 -> 4 fixed pre-EQ DF-I biquads -> Volume-dependent preamp DF-I biquad
 *   -> 1 fixed inter-stage DF-I biquad -> 3rd-order interactive Bass/Treble tone stack (DF-I)
 *   -> 4x linear-interpolated oversampled symmetric exponential soft clipper (+-(1 - exp(-4*|u|)))
 *      + 40-tap 15 kHz anti-aliasing FIR (coeffAntiAliasing4x15k)
 *   -> 1st-order Tone Cut LPF (fc = 20000 - 18885*tonecut Hz)
 *   -> 17 cascaded fixed post-voicing DF-II biquads -> *10.0 * Master -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 1308 bytes)
 * ============================================================================ */

/* Smoothed / active parameters (AMP_RAM+0x000..+0x024) */
static float s_vol_target;       /* +0x000 */
static float s_vol_cur;          /* +0x004 */
static float s_tonecut_target;   /* +0x008 */
static float s_tonecut_cur;      /* +0x00C */
static float s_bass_target;      /* +0x010 */
static float s_bass_cur;         /* +0x014 */
static float s_treble_target;    /* +0x018 */
static float s_treble_cur;       /* +0x01C */
static float s_master_target;    /* +0x020 */
static float s_master_cur;       /* +0x024 */

/* 1st-order Tone Cut LPF feedback coefficient a1 (AMP_RAM+0x028) */
static float s_tonecut_a1;       /* +0x028 */

/* 4x oversampler input history (AMP_RAM+0x02C..+0x030) */
static float s_os_x_prev;        /* +0x02C */
static float s_os_x_cur;         /* +0x030 */

/* Feedback coefficients a[1..2] (a0 = 1.0) for pre-clip DF-I biquads (AMP_RAM+0x034..+0x063) */
static float s_pre1_a[2];        /* +0x034..+0x038 */
static float s_pre2_a[2];        /* +0x03C..+0x040 */
static float s_pre3_a[2];        /* +0x044..+0x048 */
static float s_pre4_a[2];        /* +0x04C..+0x050 */
static float s_vol_a[2];         /* +0x054..+0x058 */
static float s_pre6_a[2];        /* +0x05C..+0x060 */

/* 1st-order Tone Cut LPF numerator & delay state (AMP_RAM+0x064..+0x07B) */
static float s_tonecut_b[2];     /* +0x064..+0x068 */
static float s_tonecut_x[2];     /* +0x06C..+0x070 */
static float s_tonecut_y[2];     /* +0x074..+0x078 */

/* Feedback coefficients a[1..2] (a0 = 1.0) for 17 post-EQ DF-II biquads (AMP_RAM+0x07C..+0x103) */
static float s_post_a[17][2];    /* +0x07C..+0x100 */

/* Pre-clip DF-I biquads 1..4, Volume, 6 (AMP_RAM+0x104..+0x1DB) */
static float s_pre1_b[3];        /* +0x104..+0x10C */
static float s_pre1_x[3];        /* +0x110..+0x118 */
static float s_pre1_y[3];        /* +0x11C..+0x124 */

static float s_pre2_b[3];        /* +0x128..+0x130 */
static float s_pre2_x[3];        /* +0x134..+0x13C */
static float s_pre2_y[3];        /* +0x140..+0x148 */

static float s_pre3_b[3];        /* +0x14C..+0x154 */
static float s_pre3_x[3];        /* +0x158..+0x160 */
static float s_pre3_y[3];        /* +0x164..+0x16C */

static float s_pre4_b[3];        /* +0x170..+0x178 */
static float s_pre4_x[3];        /* +0x17C..+0x184 */
static float s_pre4_y[3];        /* +0x188..+0x190 */

static float s_vol_b[3];         /* +0x194..+0x19C */
static float s_vol_x[3];         /* +0x1A0..+0x1A8 */
static float s_vol_y[3];         /* +0x1AC..+0x1B4 */

static float s_pre6_b[3];        /* +0x1B8..+0x1C0 */
static float s_pre6_x[3];        /* +0x1C4..+0x1CC */
static float s_pre6_y[3];        /* +0x1D0..+0x1D8 */

/* 3rd-order interactive Bass/Treble tone stack (normalized a0 = 1.0) (AMP_RAM+0x1DC..+0x217) */
static float s_ts_b[4];          /* +0x1DC..+0x1E8 */
static float s_ts_a[3];          /* +0x1EC..+0x1F4 (a1, a2, a3) */
static float s_ts_x[4];          /* +0x1F8..+0x204 */
static float s_ts_y[4];          /* +0x208..+0x214 */

/* 17 cascaded fixed post-voicing DF-II biquads (AMP_RAM+0x218..+0x47B, 36 bytes each) */
static float s_post_b[17][3];    /* +0x218 + k*0x24 */
static float s_post_w[17][3];    /* +0x224 + k*0x24 */

/* 40-tap anti-aliasing FIR delay line (AMP_RAM+0x47C..+0x51B, 160 bytes) */
static float s_aa_buf[40];       /* +0x47C */

/* ============================================================================
 * Fixed Filter Tables
 * ============================================================================ */

static const float k_post_b[17][3] = {
    { 0.62103379f, -1.2406698f,  0.61967248f },
    { 0.2128002f,  -0.42483979f, 0.2120437f  },
    { 0.63988191f, -1.2760018f,  0.63626063f },
    { 0.68828762f, -1.2760018f,  0.58927929f },
    { 0.64666039f, -1.2760018f,  0.62985033f },
    { 0.71294391f, -1.2760018f,  0.56330729f },
    { 0.70348108f, -1.2760018f,  0.58442712f },
    { 0.93963218f, -1.2760018f,  0.35579741f },
    { 1.2760018f,  -0.89371771f, 0.14033429f },
    { 1.0876547f,  -1.2760018f,  0.24765749f },
    { 1.0788803f,  -1.2760018f,  0.2862598f  },
    { 1.2760018f,   0.020524001f, 0.00016549999f },
    { 1.2760018f,  -0.4691402f,  0.1312127f  },
    { 1.2760018f,  -0.1622335f,  0.13270719f },
    { 1.2760018f,   0.2226596f,  0.068903998f },
    { 1.2760018f,   0.20550761f, 0.0222387f  },
    { 1.2760018f,   0.1714863f,  0.022993f   }
};

static const float k_post_a[17][2] = {
    { -1.9822057f,  0.98284638f  },
    { -1.9968797f,  0.99695259f  },
    { -1.9961547f,  0.996342f    },
    { -1.9938407f,  0.99390358f  },
    { -1.7205263f,  0.73622441f  },
    { -1.8833339f,  0.88395017f  },
    { -1.6868262f,  0.687828f    },
    { -1.810483f,   0.81476063f  },
    { -0.74663907f, 0.15047351f  },
    { -1.577154f,   0.60430717f  },
    { -0.6333366f,  0.2150809f   },
    { -0.085445397f, 0.0073489998f },
    { -0.0058706999f, 0.0003292f },
    { -0.0066618002f, 0.00071559998f },
    { -0.0091548003f, 0.00044179999f },
    {  0.1869709f,  0.0171689f   },
    {  0.1806096f,  0.0148845f   }
};

/* ============================================================================
 * Internal DSP Helpers
 * ============================================================================ */

static float ramp_param(float cur, float target, float step)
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

static float biquad_df1_norm(float in,
                             const float b[3],
                             const float a[2],
                             float x[3],
                             float y[3])
{
    x[0] = in;
    float out = b[0] * in + b[1] * x[1] + b[2] * x[2]
                - a[0] * y[1] - a[1] * y[2];
    y[0] = out;
    x[2] = x[1];
    x[1] = in;
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float biquad_df2_norm(float in,
                             const float b[3],
                             const float a[2],
                             float w[3])
{
    float w0 = in - a[1] * w[2] - a[0] * w[1];
    w[0] = w0;
    float out = b[2] * w[2] + b[1] * w[1] + b[0] * w0;
    w[2] = w[1];
    w[1] = w0;
    return out;
}

static float iir3_df1_norm(float in,
                           const float b[4],
                           const float a[3],
                           float x[4],
                           float y[4])
{
    x[0] = in;
    float out = b[0] * in + b[1] * x[1] + b[2] * x[2] + b[3] * x[3]
                - a[0] * y[1] - a[1] * y[2] - a[2] * y[3];
    y[0] = out;
    x[3] = x[2];
    x[2] = x[1];
    x[1] = in;
    y[3] = y[2];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static void update_vol_biquad(float vol)
{
    float v2 = vol * vol;
    float a0 = v2 - 0.9595076f * vol - 0.1715698f;
    float inv_a0 = 1.0f / a0;

    float b0_num = v2 - 1.125976f * vol;
    float b1_num = -2.0f * v2 + 2.0f * vol;
    float b2_num = v2 - 0.8740237f * vol;
    float a1_num = b1_num - 0.01020216f;
    float a2_num = v2 - 1.040492f * vol + 0.1613676f;

    s_vol_b[0] = b0_num * inv_a0;
    s_vol_b[1] = b1_num * inv_a0;
    s_vol_b[2] = b2_num * inv_a0;
    s_vol_a[0] = a1_num * inv_a0;
    s_vol_a[1] = a2_num * inv_a0;
}

static void update_tonecut_lpf(float tonecut)
{
    float fc = 20000.0f - tonecut * 18885.0f;
    float w = sinf(fc * 3.1415927f * 2.2675737e-5f);
    float denom = w + 1.0f;
    float b = w / denom;

    s_tonecut_b[0] = b;
    s_tonecut_b[1] = b;
    s_tonecut_a1   = (w - 1.0f) / denom;
}

/* Reconstructs sub_00031EA4 (0x00031EA4..0x000320F2) */
static void update_tonestack_iir(void)
{
    float B = s_bass_cur;
    float T = s_treble_cur;
    float B2 = B * B;
    float T2 = T * T;
    float BT = B * T;
    float B2T = B2 * T;
    float BT2 = B * T2;
    float B2T2 = B2 * T2;

    float a0 = 7.671082f * B2T2
             - 8.4531231f * B2T
             - 4.1256509f * B2
             - 6.907928f * BT2
             + 7.5354581f * BT
             + 3.8319981f * B
             - 0.77185428f * T2
             + 0.9273327f * T
             + 0.29820701f;

    float inv_a0 = 1.0f / a0;

    float b0_num = -0.99952459f * B2
                 - 0.07671082f * BT
                 + B
                 + 0.076790102f * T
                 + 0.00055464619f;

    float b1_num = 2.6871631f * B2
                 + 0.23013251f * BT
                 - 2.6874781f * B
                 - 0.2302113f * T
                 - 0.00039415809f;

    float b2_num = -2.375752f * B2
                 - 0.23013251f * BT
                 + 2.3752761f * B
                 + 0.2300532f * T
                 - 0.00055464619f;

    float b3_num = 0.68811351f * B2
                 + 0.07671082f * BT
                 - 0.6877982f * B
                 - 0.076631963f * T
                 + 0.00039415809f;

    float a1_num = -23.01325f * B2T2
                 + 22.26107f * B2T
                 + 11.05871f * B2
                 + 20.715879f * BT2
                 - 19.80759f * BT
                 - 10.27359f * B
                 + 2.306067f * T2
                 - 2.4596269f * T
                 - 0.78821248f;

    float a2_num = 23.01325f * B2T2
                 - 19.162769f * B2T
                 - 9.7436657f * B2
                 - 20.70797f * BT2
                 + 17.012011f * BT
                 + 9.0554199f * B
                 - 2.2965789f * T2
                 + 2.1411021f * T
                 + 0.68369371f;

    float a3_num = -7.671082f * B2T2
                 + 5.354825f * B2T
                 + 2.8106079f * B2
                 + 6.9000211f * BT2
                 - 4.7398739f * BT
                 - 2.6138239f * B
                 + 0.76236629f * T2
                 - 0.6088047f * T
                 - 0.1936838f;

    s_ts_b[0] = b0_num * inv_a0;
    s_ts_b[1] = b1_num * inv_a0;
    s_ts_b[2] = b2_num * inv_a0;
    s_ts_b[3] = b3_num * inv_a0;
    s_ts_a[0] = a1_num * inv_a0;
    s_ts_a[1] = a2_num * inv_a0;
    s_ts_a[2] = a3_num * inv_a0;
}

static float exp_soft_clip(float u)
{
    if (u > 0.0f) {
        return 1.0f - expf(-4.0f * u);
    }
    return expf(4.0f * u) - 1.0f;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Match_30_Clean_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    /* Initial knob values */
    s_vol_cur     = (float)knob[0] * d255 * 0.99f;
    s_tonecut_cur = pow3[knob[1]];
    s_master_cur  = (float)knob[2] * d255;
    s_bass_cur    = pow3[knob[3]] * 0.99f;
    s_treble_cur  = (float)knob[4] * d255;

    s_os_x_prev = 0.0f;
    s_os_x_cur  = 0.0f;

    /* Fixed pre-EQ biquads 1..4 */
    s_pre1_b[0] =  3.092129f;   s_pre1_b[1] = -4.425789f;  s_pre1_b[2] = 1.334062f;
    s_pre1_a[0] = -1.446236f;   s_pre1_a[1] =  0.4463755f;

    s_pre2_b[0] =  4.425789f;   s_pre2_b[1] =  0.0973499f; s_pre2_b[2] = 0.0062698f;
    s_pre2_a[0] = -0.2933623f;  s_pre2_a[1] =  0.039037f;

    s_pre3_b[0] =  4.425789f;   s_pre3_b[1] =  2.394738f;  s_pre3_b[2] = 0.1932545f;
    s_pre3_a[0] =  0.4502887f;  s_pre3_a[1] =  0.0381063f;

    s_pre4_b[0] =  4.425789f;   s_pre4_b[1] =  4.268816f;  s_pre4_b[2] = 0.2994261f;
    s_pre4_a[0] =  1.052426f;   s_pre4_a[1] =  0.1500117f;

    /* Tone stack, Volume biquad, fixed inter-stage biquad 6, Tone Cut LPF */
    update_tonestack_iir();
    update_vol_biquad(s_vol_cur);

    s_pre6_b[0] = 10.56898f;    s_pre6_b[1] = -11.35857f;  s_pre6_b[2] = 0.7917173f;
    s_pre6_a[0] = -1.074695f;   s_pre6_a[1] =   0.074936f;

    update_tonecut_lpf(s_tonecut_cur);

    /* 17 cascaded fixed post-voicing DF-II biquads */
    for (int k = 0; k < 17; k++) {
        s_post_b[k][0] = k_post_b[k][0];
        s_post_b[k][1] = k_post_b[k][1];
        s_post_b[k][2] = k_post_b[k][2];
        s_post_a[k][0] = k_post_a[k][0];
        s_post_a[k][1] = k_post_a[k][1];
        s_post_w[k][0] = 0.0f;
        s_post_w[k][1] = 0.0f;
        s_post_w[k][2] = 0.0f;
    }

    /* Clear delay lines */
    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_pre3_x, 0, sizeof(s_pre3_x));
    memset(s_pre3_y, 0, sizeof(s_pre3_y));
    memset(s_pre4_x, 0, sizeof(s_pre4_x));
    memset(s_pre4_y, 0, sizeof(s_pre4_y));
    memset(s_vol_x,  0, sizeof(s_vol_x));
    memset(s_vol_y,  0, sizeof(s_vol_y));
    memset(s_pre6_x, 0, sizeof(s_pre6_x));
    memset(s_pre6_y, 0, sizeof(s_pre6_y));
    memset(s_ts_x,   0, sizeof(s_ts_x));
    memset(s_ts_y,   0, sizeof(s_ts_y));
    memset(s_tonecut_x, 0, sizeof(s_tonecut_x));
    memset(s_tonecut_y, 0, sizeof(s_tonecut_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));
}

void Match_30_Clean_process(float *data,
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

    /* Read target parameters from knobs */
    s_vol_target     = (float)knob[0] * d255 * 0.99f;
    s_tonecut_target = pow3[knob[1]];
    s_master_target  = (float)knob[2] * d255;
    s_bass_target    = pow3[knob[3]] * 0.99f;
    s_treble_target  = (float)knob[4] * d255;

    /* Per-block parameter slewing (+-0.004/block) for Master, Volume, Tone Cut */
    s_master_cur = ramp_param(s_master_cur, s_master_target, 0.004f);

    if (s_vol_cur != s_vol_target) {
        s_vol_cur = ramp_param(s_vol_cur, s_vol_target, 0.004f);
        update_vol_biquad(s_vol_cur);
    }

    if (s_tonecut_cur != s_tonecut_target) {
        s_tonecut_cur = ramp_param(s_tonecut_cur, s_tonecut_target, 0.004f);
        update_tonecut_lpf(s_tonecut_cur);
    }

    /* Per-sample stereo-interleaved frame loop */
    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        /* Per-sample slewing (+-0.0005/sample) for Bass and Treble tone stack */
        if (s_bass_cur != s_bass_target || s_treble_cur != s_treble_target) {
            s_bass_cur   = ramp_param(s_bass_cur,   s_bass_target,   0.0005f);
            s_treble_cur = ramp_param(s_treble_cur, s_treble_target, 0.0005f);
            update_tonestack_iir();
        }

        /* Stage 1..6: Input gain + pre-EQ cascade + Volume biquad + inter-stage biquad */
        float x = data[i] * 0.03f;
        x = biquad_df1_norm(x, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        x = biquad_df1_norm(x, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
        x = biquad_df1_norm(x, s_pre3_b, s_pre3_a, s_pre3_x, s_pre3_y);
        x = biquad_df1_norm(x, s_pre4_b, s_pre4_a, s_pre4_x, s_pre4_y);
        x = biquad_df1_norm(x, s_vol_b,  s_vol_a,  s_vol_x,  s_vol_y);
        x = biquad_df1_norm(x, s_pre6_b, s_pre6_a, s_pre6_x, s_pre6_y);

        /* Stage 7: 3rd-order interactive Bass/Treble tone stack */
        float y_ts = iir3_df1_norm(x, s_ts_b, s_ts_a, s_ts_x, s_ts_y);
        s_os_x_cur = y_ts;

        /* Stage 8: 4x linear-interpolated oversampled exponential soft clipper */
        float x0 = s_os_x_prev;
        float dx = (s_os_x_cur - x0) / 3.0f;
        float u0 = x0;
        float u1 = x0 + dx;
        float u2 = x0 + 2.0f * dx;
        float u3 = x0 + 3.0f * dx;

        float c0 = exp_soft_clip(u0);
        float c1 = exp_soft_clip(u1);
        float c2 = exp_soft_clip(u2);
        float c3 = exp_soft_clip(u3);

        /* 40-tap 15 kHz anti-aliasing FIR decimation (newest sample at index 0) */
        memmove(&s_aa_buf[4], &s_aa_buf[0], 36 * sizeof(float));
        s_aa_buf[3] = c0;
        s_aa_buf[2] = c1;
        s_aa_buf[1] = c2;
        s_aa_buf[0] = c3;

        float y_aa = 0.0f;
        for (int k = 39; k >= 0; k--) {
            y_aa += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }
        s_os_x_prev = s_os_x_cur;

        /* Stage 9: 1st-order Tone Cut LPF */
        s_tonecut_x[0] = y_aa;
        float y_tc = y_aa * s_tonecut_b[0]
                   + s_tonecut_x[1] * s_tonecut_b[1]
                   - s_tonecut_y[1] * s_tonecut_a1;
        s_tonecut_y[0] = y_tc;
        s_tonecut_x[1] = y_aa;
        s_tonecut_y[1] = y_tc;

        /* Stage 10: 17 cascaded fixed post-voicing DF-II biquads */
        float y = y_tc;
        for (int k = 0; k < 17; k++) {
            y = biquad_df2_norm(y, s_post_b[k], s_post_a[k], s_post_w[k]);
        }

        /* Stage 11: Master output gain & dual-mono write */
        float out = s_master_cur * 10.0f * y;
        data[i]     = out;
        data[i + 1] = out;
    }
}
