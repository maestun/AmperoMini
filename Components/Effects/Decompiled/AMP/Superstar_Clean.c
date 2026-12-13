/*
 * Decompiled Ampero Mini DSP Effect: Superstar Clean (internal: SuperStarClean)
 * Primary slot: AMP[6] (13504 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: unused
 * Entry points: Superstar_Clean_init @ 0x00030DC9, Superstar_Clean_process @ 0x000310FD
 *
 * Architecture:
 *   Fender Twin/Superstar-style tube clean preamp + power-amp sag model (mono input, dual-mono output):
 *     - Per-sample slewed (0.0001/sample) Gain (pow3), Middle (linear), Treble (pow3),
 *       Presence (pow3), and Master (pow2_5), plus Bass (kSuperstarBassTable)
 *     - Fixed 2nd-order input pre-emphasis biquad (~32x DC / ~61x Nyquist boost)
 *     - 3rd-order Bass/Middle/Treble passive tone stack IIR
 *     - Gain-dependent 1st-order high-shelf/bright drive stage (15.0x gain)
 *     - Master & Presence coupled 2nd-order negative-feedback presence/master network
 *     - Critically-damped 2nd-order envelope detector (tau ~ 50 ms) driving dynamic
 *       power-tube sag (hardness & ceiling compression) into a 4x linearly-interpolated
 *       oversampled symmetric exponential soft-clipper with 40-tap FIR decimation (coeffAntiAliasing4x15k)
 *     - Three post-clipping cabinet/voicing biquads + 13.0x output gain
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x32A0: 1.0f / 255.0f */
static const float kSuperstarInv255 = 0.003921568859368563f;

/* PLUGIN+0x2EA0: Bass taper lookup table (0.0 .. 1.0) */
static const float kSuperstarBassTable[256] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 9.99999975e-06f, 9.99999975e-06f, 9.99999975e-06f, 9.99999975e-06f, 9.99999975e-06f, 1.99999995e-05f, 1.99999995e-05f,
    1.99999995e-05f, 2.99999992e-05f, 2.99999992e-05f, 3.9999999e-05f, 4.99999987e-05f, 5.99999985e-05f, 7.00000019e-05f, 7.9999998e-05f,
    9.00000014e-05f, 9.99999975e-05f, 0.000119999997f, 0.00013f, 0.000150000007f, 0.000169999999f, 0.000190000006f, 0.000209999998f,
    0.000239999994f, 0.00026999999f, 0.000300000014f, 0.00033000001f, 0.000369999994f, 0.000410000008f, 0.000449999992f, 0.000500000024f,
    0.000539999979f, 0.000600000028f, 0.000650000002f, 0.000720000011f, 0.000780000002f, 0.000850000011f, 0.00092999998f, 0.00101000001f,
    0.00109000003f, 0.00118000002f, 0.00127999997f, 0.00138000003f, 0.00149000005f, 0.00159999996f, 0.00171999994f, 0.00185f,
    0.00199000002f, 0.00212999992f, 0.0022799999f, 0.00243999995f, 0.00261000008f, 0.00279000006f, 0.00298000011f, 0.00316999992f,
    0.00337999989f, 0.00359000009f, 0.00381999998f, 0.00406000018f, 0.00431000022f, 0.00456999987f, 0.00484000007f, 0.00512999995f,
    0.0054299999f, 0.00573999994f, 0.00606000004f, 0.00639999984f, 0.00675999979f, 0.00712999981f, 0.00750999991f, 0.00791000016f,
    0.00832999963f, 0.00877000019f, 0.00922000036f, 0.00968999974f, 0.0101800002f, 0.0106800003f, 0.0112100001f, 0.0117600001f,
    0.0123300003f, 0.01291f, 0.0135199996f, 0.0141599998f, 0.0148099996f, 0.0154900001f, 0.0161899999f, 0.0169200003f,
    0.01767f, 0.0184499994f, 0.0192499999f, 0.0200800002f, 0.0209400002f, 0.02183f, 0.0227400009f, 0.0236900002f,
    0.0246600006f, 0.0256699994f, 0.0267099999f, 0.0277800001f, 0.0288800001f, 0.0300200004f, 0.0311900005f, 0.0324000008f,
    0.033640001f, 0.0349199995f, 0.0362400003f, 0.0375999995f, 0.0389899984f, 0.0404299982f, 0.0419000015f, 0.0434199981f,
    0.0449800007f, 0.0465800017f, 0.0482299998f, 0.0499200001f, 0.0516600013f, 0.0534400009f, 0.05528f, 0.0571600012f,
    0.0590899996f, 0.0610699989f, 0.0631000027f, 0.0651800036f, 0.0673199967f, 0.069509998f, 0.0717599988f, 0.0740600005f,
    0.0764200017f, 0.0788400024f, 0.0813099965f, 0.0838499963f, 0.0864500031f, 0.0891100019f, 0.0918300003f, 0.0946199968f,
    0.0974700004f, 0.100390002f, 0.103370003f, 0.106430002f, 0.109549999f, 0.112750001f, 0.116020001f, 0.11936f,
    0.122769997f, 0.126269996f, 0.129830003f, 0.133479998f, 0.137199998f, 0.141010001f, 0.144899994f, 0.148870006f,
    0.152919993f, 0.157059997f, 0.161280006f, 0.165600002f, 0.170000002f, 0.174490005f, 0.179079995f, 0.183760002f,
    0.188529998f, 0.193399996f, 0.198359996f, 0.203429997f, 0.208590001f, 0.213860005f, 0.219229996f, 0.224700004f,
    0.230279997f, 0.235960007f, 0.241760001f, 0.247659996f, 0.253679991f, 0.259799987f, 0.266050011f, 0.272410005f,
    0.27888f, 0.285479993f, 0.292199999f, 0.29903999f, 0.305999994f, 0.313089997f, 0.320300013f, 0.327650011f,
    0.335119992f, 0.342729986f, 0.350470006f, 0.358350009f, 0.366360009f, 0.37450999f, 0.382800013f, 0.391229987f,
    0.399809986f, 0.408529997f, 0.417400002f, 0.426420003f, 0.435589999f, 0.444920003f, 0.454389989f, 0.464029998f,
    0.473820001f, 0.483770013f, 0.493880004f, 0.504159987f, 0.514599979f, 0.525210023f, 0.53599f, 0.546940029f,
    0.558070004f, 0.569360018f, 0.580839992f, 0.592499971f, 0.604330003f, 0.616349995f, 0.628560007f, 0.640950024f,
    0.653530002f, 0.666299999f, 0.679270029f, 0.692430019f, 0.705789983f, 0.719340026f, 0.733099997f, 0.747070014f,
    0.761240005f, 0.77561003f, 0.790199995f, 0.805000007f, 0.82002002f, 0.83525002f, 0.850700021f, 0.866370022f,
    0.882269979f, 0.898389995f, 0.914740026f, 0.931320012f, 0.948140025f, 0.965189993f, 0.982469976f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 580 bytes)
 * ============================================================================ */

static float s_clip_in_cur;       /* AMP_RAM+0x000: current clipper input sample */
static float s_clip_in_prev;      /* AMP_RAM+0x004: previous clipper input sample */
static float s_gain_target;       /* AMP_RAM+0x008: target Gain (pow3[knob[0]]) */
static float s_gain_cur;          /* AMP_RAM+0x00C: per-sample slewed Gain */
static float s_bass_target;       /* AMP_RAM+0x010: target Bass (kSuperstarBassTable[knob[3]]) */
static float s_bass_cur;          /* AMP_RAM+0x014: active Bass */
static float s_mid_target;        /* AMP_RAM+0x018: target Middle (knob[4] / 255) */
static float s_mid_cur;           /* AMP_RAM+0x01C: per-sample slewed Middle */
static float s_treble_target;     /* AMP_RAM+0x020: target Treble (pow3[knob[5]]) */
static float s_treble_cur;        /* AMP_RAM+0x024: per-sample slewed Treble */
static float s_pres_target;       /* AMP_RAM+0x028: target Presence (pow3[knob[1]]) */
static float s_pres_cur;          /* AMP_RAM+0x02C: per-sample slewed Presence */
static float s_master_target;     /* AMP_RAM+0x030: target Master (pow2_5[knob[2]]) */
static float s_master_cur;        /* AMP_RAM+0x034: per-sample slewed Master */

static float s_pre_biquad_a[2];   /* AMP_RAM+0x038..0x03C: input biquad a1, a2 */
static float s_drive_hpf_b[2];    /* AMP_RAM+0x040..0x044: Gain 1st-order IIR b0, b1 */
static float s_drive_hpf_a[2];    /* AMP_RAM+0x048..0x04C: Gain 1st-order IIR a0, a1 */
static float s_drive_hpf_x[2];    /* AMP_RAM+0x050..0x054: Gain 1st-order IIR x[0..1] */
static float s_drive_hpf_y[2];    /* AMP_RAM+0x058..0x05C: Gain 1st-order IIR y[0..1] */

static float s_post1_a[2];        /* AMP_RAM+0x060..0x064: post-EQ1 a1, a2 */
static float s_post2_a[2];        /* AMP_RAM+0x068..0x06C: post-EQ2 a1, a2 */
static float s_post3_a[2];        /* AMP_RAM+0x070..0x074: post-EQ3 a1, a2 */
static float s_env_a[2];          /* AMP_RAM+0x078..0x07C: envelope detector a1, a2 */

static float s_pre_biquad_b[3];   /* AMP_RAM+0x080..0x088: input biquad b0..b2 */
static float s_pre_biquad_x[3];   /* AMP_RAM+0x08C..0x094: input biquad x[0..2] */
static float s_pre_biquad_y[3];   /* AMP_RAM+0x098..0x0A0: input biquad y[0..2] */

static float s_ts_b[4];           /* AMP_RAM+0x0A4..0x0B0: 3rd-order tone stack b0..b3 */
static float s_ts_a[4];           /* AMP_RAM+0x0B4..0x0C0: 3rd-order tone stack a0..a3 */
static float s_ts_x[4];           /* AMP_RAM+0x0C4..0x0D0: 3rd-order tone stack x[0..3] */
static float s_ts_y[4];           /* AMP_RAM+0x0D4..0x0E0: 3rd-order tone stack y[0..3] */

static float s_pres_b[3];         /* AMP_RAM+0x0E4..0x0EC: Presence+Master biquad b0..b2 */
static float s_pres_a[3];         /* AMP_RAM+0x0F0..0x0F8: Presence+Master biquad a0..a2 */
static float s_pres_x[3];         /* AMP_RAM+0x0FC..0x104: Presence+Master biquad x[0..2] */
static float s_pres_y[3];         /* AMP_RAM+0x108..0x110: Presence+Master biquad y[0..2] */

static float s_post1_b[3];        /* AMP_RAM+0x114..0x11C: post-EQ1 b0..b2 */
static float s_post1_x[3];        /* AMP_RAM+0x120..0x128: post-EQ1 x[0..2] */
static float s_post1_y[3];        /* AMP_RAM+0x12C..0x134: post-EQ1 y[0..2] */

static float s_post2_b[3];        /* AMP_RAM+0x138..0x140: post-EQ2 b0..b2 */
static float s_post2_x[3];        /* AMP_RAM+0x144..0x14C: post-EQ2 x[0..2] */
static float s_post2_y[3];        /* AMP_RAM+0x150..0x158: post-EQ2 y[0..2] */

static float s_post3_b[3];        /* AMP_RAM+0x15C..0x164: post-EQ3 b0..b2 */
static float s_post3_x[3];        /* AMP_RAM+0x168..0x170: post-EQ3 x[0..2] */
static float s_post3_y[3];        /* AMP_RAM+0x174..0x17C: post-EQ3 y[0..2] */

static float s_env_b[3];          /* AMP_RAM+0x180..0x188: envelope detector b0..b2 */
static float s_env_x[3];          /* AMP_RAM+0x18C..0x194: envelope detector x[0..2] */
static float s_env_y[3];          /* AMP_RAM+0x198..0x1A0: envelope detector y[0..2] */

static float s_aa_buf[40];        /* AMP_RAM+0x1A4..0x240: 40-tap 4x decimation FIR state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float superstar_clean_slew(float cur, float target, float step)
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

static void superstar_clean_update_drive_coeffs(float g)
{
    float g2 = g * g;

    s_drive_hpf_b[0] = g2 - g * 1.176482f;
    s_drive_hpf_b[1] = g * 0.9875178f - g2;
    s_drive_hpf_a[0] = (g2 - g) - 0.1764822f;
    s_drive_hpf_a[1] = (g - g2) - 0.01248224f;
}

/* sub_00031990: Update 3rd-order Bass/Middle/Treble passive tone stack */
static void superstar_clean_update_tonestack_coeffs(void)
{
    float b  = s_bass_cur;
    float m  = s_mid_cur;
    float t  = s_treble_cur;
    float bm = b * m;
    float bt = b * t;

    s_ts_b[0] = b * 0.004269454f + m * 0.0002243567f + t * 0.001419534f + bm * 0.1581859f + bt;
    s_ts_b[1] = b * (-0.00339205f) - m * 0.0001728065f - t * 0.001417346f - bm * 0.4381859f - 3.0f * bt;
    s_ts_b[2] = bm * 0.4018141f - m * 0.0002243567f - t * 0.001419534f - b * 0.004269454f + 3.0f * bt;
    s_ts_b[3] = b * 0.00339205f + m * 0.0001728065f + t * 0.001417346f - bm * 0.1218141f - bt;

    s_ts_a[0] = b * 1.185675f + m * 0.0002243567f + bm * 0.1581859f + 0.001677046f;
    s_ts_a[1] = b * (-3.184798f) - m * 0.0001728065f - bm * 0.4381859f - 0.001159437f;
    s_ts_a[2] = b * 2.814325f - m * 0.0002243567f + bm * 0.4018141f - 0.001676252f;
    s_ts_a[3] = m * 0.0001728065f - b * 0.8152021f - bm * 0.1218141f + 0.001160231f;
}

/* sub_00031B18: Update 2nd-order Presence + Master network */
static void superstar_clean_update_pres_coeffs(void)
{
    float p  = s_pres_cur;
    float m  = s_master_cur;
    float m2 = m * m;

    s_pres_b[0] = -m * p - m * 0.0101231f;
    s_pres_b[1] = m * (-0.02024619f);
    s_pres_b[2] = m * p - m * 0.0101231f;

    s_pres_a[0] = (9.45f * p * m2 - 9.45f * p * m - p - m * 0.8928571f + m2 * 0.8928571f) - 0.0101231f;
    s_pres_a[1] = (18.9f * p * m - 18.9f * p * m2) - 0.02024619f;
    s_pres_a[2] = (9.45f * p * m2 - 9.45f * p * m + p + m * 0.8928571f - m2 * 0.8928571f) - 0.0101231f;
}

static float superstar_clean_biquad_norm(float x,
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

static float superstar_clean_clip(float u, float drive, float ceiling)
{
    if (u > 0.0f) {
        return (1.0f - expf(-drive * u)) * ceiling;
    }
    return -ceiling * (1.0f - expf(drive * u));
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Superstar_Clean_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = pow3[knob[0]];
    s_pres_cur   = pow3[knob[1]];
    s_master_cur = pow2_5[knob[2]];
    s_bass_cur   = kSuperstarBassTable[knob[3]];
    s_mid_cur    = (float)knob[4] * kSuperstarInv255;
    s_treble_cur = pow3[knob[5]];

    s_clip_in_cur  = 0.0f;
    s_clip_in_prev = 0.0f;

    memset(s_drive_hpf_x,  0, sizeof(s_drive_hpf_x));
    memset(s_drive_hpf_y,  0, sizeof(s_drive_hpf_y));
    memset(s_pre_biquad_x, 0, sizeof(s_pre_biquad_x));
    memset(s_pre_biquad_y, 0, sizeof(s_pre_biquad_y));
    memset(s_ts_x,         0, sizeof(s_ts_x));
    memset(s_ts_y,         0, sizeof(s_ts_y));
    memset(s_pres_x,       0, sizeof(s_pres_x));
    memset(s_pres_y,       0, sizeof(s_pres_y));
    memset(s_post1_x,      0, sizeof(s_post1_x));
    memset(s_post1_y,      0, sizeof(s_post1_y));
    memset(s_post2_x,      0, sizeof(s_post2_x));
    memset(s_post2_y,      0, sizeof(s_post2_y));
    memset(s_post3_x,      0, sizeof(s_post3_x));
    memset(s_post3_y,      0, sizeof(s_post3_y));
    memset(s_env_x,        0, sizeof(s_env_x));
    memset(s_env_y,        0, sizeof(s_env_y));
    memset(s_aa_buf,       0, sizeof(s_aa_buf));

    /* Fixed input pre-emphasis biquad */
    s_pre_biquad_b[0] =  61.19267f;
    s_pre_biquad_b[1] = -114.8034f;
    s_pre_biquad_b[2] =  53.62115f;
    s_pre_biquad_a[0] = -1.874851f;
    s_pre_biquad_a[1] =  0.8751769f;

    superstar_clean_update_tonestack_coeffs();
    superstar_clean_update_drive_coeffs(s_gain_cur);
    superstar_clean_update_pres_coeffs();

    /* Three fixed post-clipping cabinet/voicing biquads */
    s_post1_b[0] =  0.6973141f;
    s_post1_b[1] = -1.389952f;
    s_post1_b[2] =  0.6928052f;
    s_post1_a[0] = -1.994509f;
    s_post1_a[1] =  0.9945965f;

    s_post2_b[0] =  0.8216399f;
    s_post2_b[1] = -1.636804f;
    s_post2_b[2] =  0.8152152f;
    s_post2_a[0] = -1.994326f;
    s_post2_a[1] =  0.9945417f;

    s_post3_b[0] =  1.636804f;
    s_post3_b[1] = -0.1474959f;
    s_post3_b[2] =  0.0138115f;
    s_post3_a[0] = -0.0820748f;
    s_post3_a[1] =  0.0063461f;

    /* Critically-damped 2nd-order envelope follower (~50 ms at 44.1 kHz) */
    float pole = (float)exp(-log(9.0) / 2205.0);
    float one_minus_p = 1.0f - pole;
    s_env_b[0] = one_minus_p * one_minus_p;
    s_env_b[1] = 0.0f;
    s_env_b[2] = 0.0f;
    s_env_a[0] = -2.0f * pole;
    s_env_a[1] = pole * pole;
}

void Superstar_Clean_process(float *data,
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

    s_gain_target   = pow3[knob[0]];
    s_pres_target   = pow3[knob[1]];
    s_master_target = pow2_5[knob[2]];
    s_bass_target   = kSuperstarBassTable[knob[3]];
    s_mid_target    = (float)knob[4] * kSuperstarInv255;
    s_treble_target = pow3[knob[5]];

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_gain_cur   = superstar_clean_slew(s_gain_cur, s_gain_target, 0.0001f);
        s_pres_cur   = superstar_clean_slew(s_pres_cur, s_pres_target, 0.0001f);
        s_master_cur = superstar_clean_slew(s_master_cur, s_master_target, 0.0001f);
        s_mid_cur    = superstar_clean_slew(s_mid_cur, s_mid_target, 0.0001f);
        s_treble_cur = superstar_clean_slew(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if ((s_treble_cur != s_treble_target) ||
            (s_bass_cur   != s_bass_target)   ||
            (s_mid_cur    != s_mid_target)) {
            s_bass_cur = s_bass_target;
            superstar_clean_update_tonestack_coeffs();
        }

        if (s_gain_cur != s_gain_target) {
            superstar_clean_update_drive_coeffs(s_gain_cur);
        }

        if ((s_master_cur != s_master_target) || (s_pres_cur != s_pres_target)) {
            superstar_clean_update_pres_coeffs();
        }

        /* 1. Input pre-emphasis biquad */
        float y_pre = superstar_clean_biquad_norm(data[i],
                                                  s_pre_biquad_b,
                                                  s_pre_biquad_a,
                                                  s_pre_biquad_x,
                                                  s_pre_biquad_y);

        /* 2. 3rd-order Bass/Middle/Treble tone stack */
        s_ts_x[0] = y_pre;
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

        /* 3. Gain-dependent 1st-order high-shelf/bright filter (15.0x gain) */
        s_drive_hpf_x[0] = y_ts;
        float y_drv_raw = (s_drive_hpf_b[0] * s_drive_hpf_x[0]
                         + s_drive_hpf_b[1] * s_drive_hpf_x[1]
                         - s_drive_hpf_a[1] * s_drive_hpf_y[1]) / s_drive_hpf_a[0];
        s_drive_hpf_y[0] = y_drv_raw;
        s_drive_hpf_x[1] = s_drive_hpf_x[0];
        s_drive_hpf_y[1] = y_drv_raw;
        float y_drv = y_drv_raw * 15.0f;

        /* 4. Presence & Master 2nd-order network */
        s_pres_x[0] = y_drv;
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

        /* 5. Envelope detector for dynamic power-amp sag */
        float y_env = superstar_clean_biquad_norm(fabsf(y_pres),
                                                  s_env_b,
                                                  s_env_a,
                                                  s_env_x,
                                                  s_env_y);

        /* 6. 4x oversampled exponential soft-clipper with dynamic sag */
        s_clip_in_cur = y_pres;
        float u0 = s_clip_in_prev;
        float dx = (s_clip_in_cur - s_clip_in_prev) / 3.0f;
        float u1 = u0 + dx;
        float u2 = u0 + dx * 2.0f;
        float u3 = u0 + dx * 3.0f;

        float clip_ceiling = 0.2f - s_gain_cur * 0.1f;
        float clip_drive   = 5.0f + s_gain_cur * 5.0f + y_env * 15.0f;
        float sag_gain     = 1.0f / (1.0f + clip_drive * 3.0f);
        if (sag_gain < 0.4f) {
            sag_gain = 0.4f;
        }

        float c0 = superstar_clean_clip(u0, clip_drive, clip_ceiling) * sag_gain;
        float c1 = superstar_clean_clip(u1, clip_drive, clip_ceiling) * sag_gain;
        float c2 = superstar_clean_clip(u2, clip_drive, clip_ceiling) * sag_gain;
        float c3 = superstar_clean_clip(u3, clip_drive, clip_ceiling) * sag_gain;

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

        /* 7. Post-clipping cabinet/voicing biquads + 13.0x output gain */
        float y_p1 = superstar_clean_biquad_norm(y_clip, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
        float y_p2 = superstar_clean_biquad_norm(y_p1,   s_post2_b, s_post2_a, s_post2_x, s_post2_y);
        float y_p3 = superstar_clean_biquad_norm(y_p2,   s_post3_b, s_post3_a, s_post3_x, s_post3_y);

        float out = y_p3 * 13.0f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
