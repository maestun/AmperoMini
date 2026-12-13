/*
 * Decompiled Ampero Mini DSP Effect: Marshell 900 (internal: Marshell900)
 * Primary slot: AMP[29] (7808 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Marshell_900_init @ 0x00030285, Marshell_900_process @ 0x000304A5
 *
 * Architecture:
 *   Marshall JCM900-style high-gain guitar amplifier (mono input, dual-mono output):
 *     - Input drive scaling: 26.0 * Gain^2 (Gain = A25[knob[0]], slewed +-0.0001/sample)
 *     - Fixed 2nd-order pre-clip voicing biquad (s_pre)
 *     - 8x polyphase FIR interpolation (numInt18K[8][5], x8 gain -> 352.8 kHz)
 *     - Symmetric algebraic soft clipper: f(u) = 0.9403 * u / (|u| + 0.1677)
 *     - 40-tap linear-phase symmetric FIR decimation (numDec18K[20])
 *     - Fixed 3rd-order post-clip voicing filter (s_post)
 *     - 3rd-order interactive Bass (A25) / Middle (1 - B25) / Treble (1 - B25) Tone Stack
 *     - 2nd-order Presence network driven by custom 256-entry reverse-log taper LUT
 *     - Output makeup gain (10.0x) and slewed Master volume (A25[knob[2]])
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Plugin-Specific Constant Tables (RODATA @ 0x00031A28, PLUGIN+0x1A28)
 * ============================================================================ */

/* Custom 256-entry reverse-log taper LUT used for Presence (1.0f - lut[knob[1]]) */
static const float kMarshell900PresLut[256] = {
    1.0f, 1.0f, 1.0f, 0.97479999f, 0.95018798f, 0.926153f, 0.90268201f, 0.87976599f,
    0.85739201f, 0.835549f, 0.814228f, 0.79341602f, 0.77310503f, 0.75328302f, 0.73394102f, 0.71506798f,
    0.69665599f, 0.678693f, 0.66117197f, 0.64408201f, 0.627415f, 0.61116099f, 0.59531301f, 0.57985997f,
    0.56479502f, 0.55010903f, 0.53579402f, 0.52184302f, 0.508246f, 0.49499699f, 0.48208699f, 0.46950999f,
    0.457257f, 0.44532201f, 0.43369699f, 0.42237499f, 0.41135001f, 0.40061501f, 0.390163f, 0.37998801f,
    0.370083f, 0.36044201f, 0.35105899f, 0.34192801f, 0.33304301f, 0.32439801f, 0.31598699f, 0.30780599f,
    0.29984799f, 0.29210699f, 0.28457999f, 0.27726001f, 0.270143f, 0.26322401f, 0.256497f, 0.24995799f,
    0.24360199f, 0.237426f, 0.23142301f, 0.22559001f, 0.219923f, 0.214417f, 0.209068f, 0.203872f,
    0.198825f, 0.19392399f, 0.189164f, 0.184541f, 0.180053f, 0.175695f, 0.17146499f, 0.167358f,
    0.163371f, 0.159501f, 0.155745f, 0.1521f, 0.148562f, 0.145129f, 0.14179701f, 0.138565f,
    0.13542899f, 0.132385f, 0.12943301f, 0.126569f, 0.12379f, 0.121094f, 0.118479f, 0.115942f,
    0.113481f, 0.111093f, 0.108777f, 0.10653f, 0.104351f, 0.102237f, 0.100185f, 0.098196f,
    0.096265003f, 0.094392002f, 0.092574f, 0.090810001f, 0.089098997f, 0.087438002f, 0.085826002f, 0.084261f,
    0.082741998f, 0.081266999f, 0.079834998f, 0.078443997f, 0.077092998f, 0.075781003f, 0.074506f, 0.073266998f,
    0.072062999f, 0.070891999f, 0.069753997f, 0.068646997f, 0.067570999f, 0.066523001f, 0.065503001f, 0.064510003f,
    0.063543998f, 0.062601998f, 0.061685f, 0.060789999f, 0.059919f, 0.059068002f, 0.058239002f, 0.057429001f,
    0.056637999f, 0.055865999f, 0.055110998f, 0.054373998f, 0.053652f, 0.052947f, 0.052255999f, 0.051580001f,
    0.050917f, 0.050268002f, 0.049631f, 0.049006f, 0.048393f, 0.047791f, 0.047200002f, 0.046619002f,
    0.046048f, 0.045485001f, 0.044932f, 0.044387002f, 0.043850001f, 0.043320999f, 0.042799f, 0.042284999f,
    0.041776001f, 0.041274998f, 0.040778998f, 0.040289f, 0.039804f, 0.039324999f, 0.038849998f, 0.038380001f,
    0.037914999f, 0.037453f, 0.036996f, 0.036541998f, 0.036091998f, 0.035645999f, 0.035202f, 0.034761999f,
    0.034324002f, 0.033888999f, 0.033457f, 0.033027001f, 0.032598998f, 0.032173f, 0.031748999f, 0.031328f,
    0.030906999f, 0.030489f, 0.030072f, 0.029656f, 0.029242f, 0.028829001f, 0.028417001f, 0.028007001f,
    0.027597001f, 0.027187999f, 0.02678f, 0.026373001f, 0.025967f, 0.025560999f, 0.025156001f, 0.024752f,
    0.024348f, 0.023945f, 0.023542f, 0.023139f, 0.022737f, 0.022336001f, 0.021934001f, 0.021532999f,
    0.021132f, 0.020732f, 0.020331999f, 0.019932f, 0.019532001f, 0.019131999f, 0.018732f, 0.018332999f,
    0.017934f, 0.017534001f, 0.017135f, 0.016736001f, 0.016337f, 0.015938999f, 0.01554f, 0.015141f,
    0.014742f, 0.014344f, 0.013945f, 0.013547f, 0.013148f, 0.012749f, 0.012351f, 0.011953f,
    0.011554f, 0.011156f, 0.010757f, 0.010359f, 0.0099600004f, 0.0095619997f, 0.0091629997f, 0.0087649999f,
    0.0083670001f, 0.0079680001f, 0.0075699999f, 0.0071709999f, 0.0067730001f, 0.0063749999f, 0.0059759999f, 0.0055780001f,
    0.0051790001f, 0.0047809999f, 0.0043819998f, 0.0039840001f, 0.0035860001f, 0.0031870001f, 0.002789f, 0.00239f,
    0.001992f, 0.001594f, 0.001195f, 0.00079700002f, 0.000398f, 0.0f, 0.0f, 0.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 444 bytes)
 * ============================================================================ */

static float s_gain_target;     /* AMP_RAM+0x000: target Gain (A25[knob[0]]) */
static float s_gain_cur;        /* AMP_RAM+0x004: slewed Gain */
static float s_pres_target;     /* AMP_RAM+0x008: target Presence (1 - kMarshell900PresLut[knob[1]]) */
static float s_pres_cur;        /* AMP_RAM+0x00C: cached Presence (lazy update, non-slewed) */
static float s_master_target;   /* AMP_RAM+0x010: target Master (A25[knob[2]]) */
static float s_master_cur;      /* AMP_RAM+0x014: slewed Master */
static float s_bass_target;     /* AMP_RAM+0x018: target Bass (A25[knob[3]]) */
static float s_bass_cur;        /* AMP_RAM+0x01C: slewed Bass */
static float s_mid_target;      /* AMP_RAM+0x020: target Middle (1 - B25[knob[4]]) */
static float s_mid_cur;         /* AMP_RAM+0x024: slewed Middle */
static float s_treb_target;     /* AMP_RAM+0x028: target Treble (1 - B25[knob[5]]) */
static float s_treb_cur;        /* AMP_RAM+0x02C: slewed Treble */

static float s_pre_a[2];        /* AMP_RAM+0x030..0x034: pre-clip biquad a1, a2 */
static float s_pre_b[3];        /* AMP_RAM+0x038..0x040: pre-clip biquad b0..b2 */
static float s_pre_x[3];        /* AMP_RAM+0x044..0x04C: pre-clip biquad x[0..2] */
static float s_pre_y[3];        /* AMP_RAM+0x050..0x058: pre-clip biquad y[0..2] */

static float s_post_b[4];       /* AMP_RAM+0x05C..0x068: post-clip 3rd-order b0..b3 */
static float s_post_a[3];       /* AMP_RAM+0x06C..0x074: post-clip 3rd-order a1..a3 */
static float s_post_x[4];       /* AMP_RAM+0x078..0x084: post-clip 3rd-order x[0..3] */
static float s_post_y[4];       /* AMP_RAM+0x088..0x094: post-clip 3rd-order y[0..3] */

static float s_tone_b[4];       /* AMP_RAM+0x098..0x0A4: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];       /* AMP_RAM+0x0A8..0x0B4: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];       /* AMP_RAM+0x0B8..0x0C4: 3rd-order Tone Stack x[0..3] */
static float s_tone_y[4];       /* AMP_RAM+0x0C8..0x0D4: 3rd-order Tone Stack y[0..3] */

static float s_pres_b[3];       /* AMP_RAM+0x0D8..0x0E0: 2nd-order Presence b0..b2 */
static float s_pres_a[3];       /* AMP_RAM+0x0E4..0x0EC: 2nd-order Presence a0..a2 */
static float s_pres_x[3];       /* AMP_RAM+0x0F0..0x0F8: 2nd-order Presence x[0..2] */
static float s_pres_y[3];       /* AMP_RAM+0x0FC..0x104: 2nd-order Presence y[0..2] */

static float s_int_buf[5];      /* AMP_RAM+0x108..0x118: 8x polyphase interpolator history */
static float s_dec_buf[40];     /* AMP_RAM+0x11C..0x1B8: 40-tap 8x decimator FIR history */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float marshell900_slew(float cur, float target)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += 0.0001f;
        if (cur <= target) {
            return cur;
        }
    } else {
        cur -= 0.0001f;
        if (cur >= target) {
            return cur;
        }
    }
    return target;
}

/* Update 2nd-order Presence filter coefficients (0x000303D6 / 0x00030718) */
static void marshell900_update_presence(float p)
{
    s_pres_b[0] = 1.035669f - p * 0.9993705f;
    s_pres_b[1] = p * 1.998741f - 2.063216f;
    s_pres_b[2] = 1.027547f - p * 0.9993705f;

    s_pres_a[0] = p - 1.01483f;
    s_pres_a[1] = 2.020228f - p * 1.998741f;
    s_pres_a[2] = p * 0.998741f - 1.005408f;
}

/* Recompute 3rd-order interactive Bass/Middle/Treble Tone Stack (sub_00030C9C) */
static void marshell900_update_tonestack(void)
{
    float b = s_bass_cur;
    float m = s_mid_cur;
    float t = s_treb_cur;

    float bm = b * m;
    float bt = b * t;
    float mt = m * t;
    float btt = bt * t;
    float mtt = mt * t;
    float mm = m * m;
    float mmt = mm * t;
    float tt = t * t;
    float mmtt = mmt * t;
    float bmt = bm * t;
    float bmtt = bmt * t;

    s_tone_b[0] = t * 0.0005574621f
                - m * 0.02153506f
                - b
                + bm * 0.4515069f
                + bt * 0.5366593f
                + mt * 0.0118065f
                + mm * 0.009933151f
                - 0.001022405f;

    s_tone_b[1] = b * 2.894319f
                + m * 0.0632918f
                - t * 0.0005488237f
                - bm * 1.274384f
                - bt * 1.609978f
                - mt * 0.03541951f
                - mm * 0.02803646f
                + 0.0009320331f;

    s_tone_b[2] = bm * 1.194248f
                - m * 0.06189757f
                - t * 0.0005574621f
                - b * 2.792392f
                + bt * 1.609978f
                + mt * 0.03541951f
                + mm * 0.02627346f
                + 0.001022405f;

    s_tone_b[3] = b * 0.8980733f
                + m * 0.02014082f
                + t * 0.0005488237f
                - bm * 0.3713707f
                - bt * 0.5366593f
                - mt * 0.0118065f
                - mm * 0.008170155f
                - 0.0009320331f;

    s_tone_a[0] = bm * 0.9241742f
                - m * 0.04672134f
                - t * 0.0004121065f
                - b * 2.166955f
                - bt * 0.4029544f
                - mt * 0.008685217f
                + btt * 0.4225934f
                + mtt * 0.009124442f
                + mmt * 0.003841589f
                + mm * 0.02033183f
                + tt * 0.0004335517f
                - mmtt * 0.003684299f
                + bmt * 0.1746177f
                - bmtt * 0.1674681f
                - 0.002217463f;

    s_tone_a[1] = b * 5.954384f
                + m * 0.1302519f
                + t * 0.0005031804f
                - bm * 2.569843f
                + bt * 1.291377f
                + mt * 0.02819308f
                - btt * 1.259934f
                - mtt * 0.02754594f
                - mmt * 0.01231548f
                - mm * 0.05653655f
                - tt * 0.0004295082f
                + mmtt * 0.0110529f
                - bmt * 0.5597944f
                + bmtt * 0.5024045f
                + 0.001689032f;

    s_tone_a[2] = t * 0.0004129932f
                - m * 0.1201439f
                - b * 5.417833f
                + bm * 2.367336f
                - bt * 1.372208f
                - mt * 0.03036835f
                + btt * 1.252088f
                + mtt * 0.02771855f
                + mmt * 0.01310619f
                + mm * 0.05208139f
                - tt * 0.0004335517f
                - mmtt * 0.0110529f
                + bmt * 0.5957358f
                - bmtt * 0.5024045f
                + 0.002212699f;

    s_tone_a[3] = b * 1.630396f
                + m * 0.03661339f
                - t * 0.0005022936f
                - bm * 0.721667f
                + bt * 0.4837849f
                + mt * 0.0108605f
                - btt * 0.4147474f
                - mtt * 0.009297054f
                - mmt * 0.004632299f
                - mm * 0.01587667f
                + tt * 0.0004295082f
                + mmtt * 0.003684299f
                - bmt * 0.210559f
                + bmtt * 0.1674681f
                - 0.001693796f;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Marshell_900_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur = A25[knob[0]];
    s_pres_cur = 1.0f - kMarshell900PresLut[knob[1]];
    s_master_cur = A25[knob[2]];
    s_bass_cur = A25[knob[3]];
    s_mid_cur = 1.0f - B25[knob[4]];
    s_treb_cur = 1.0f - B25[knob[5]];

    memset(s_pre_x, 0, sizeof(s_pre_x));
    memset(s_pre_y, 0, sizeof(s_pre_y));
    memset(s_post_x, 0, sizeof(s_post_x));
    memset(s_post_y, 0, sizeof(s_post_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
    memset(s_int_buf, 0, sizeof(s_int_buf));
    memset(s_dec_buf, 0, sizeof(s_dec_buf));

    /* Fixed 2nd-order pre-clip voicing filter (a0 = 1) */
    s_pre_b[0] = 4.933197f;
    s_pre_b[1] = -1.513663f;
    s_pre_b[2] = -3.381581f;
    s_pre_a[0] = -1.513663f;
    s_pre_a[1] = 0.5516155f;

    /* Fixed 3rd-order post-clip voicing filter (a0 = 1) */
    s_post_b[0] = 0.7074707f;
    s_post_b[1] = -2.01385f;
    s_post_b[2] = 1.907518f;
    s_post_b[3] = -0.6011383f;
    s_post_a[0] = -2.775885f;
    s_post_a[1] = 2.554729f;
    s_post_a[2] = -0.7788395f;

    marshell900_update_tonestack();
    marshell900_update_presence(s_pres_cur);
}

void Marshell_900_process(float *data,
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

    s_gain_target = A25[knob[0]];
    s_pres_target = 1.0f - kMarshell900PresLut[knob[1]];
    s_master_target = A25[knob[2]];
    s_bass_target = A25[knob[3]];
    s_mid_target = 1.0f - B25[knob[4]];
    s_treb_target = 1.0f - B25[knob[5]];

    if (frameSize == 0) {
        return;
    }

    for (uint16_t i = 0; i < frameSize; i += 2) {
        s_gain_cur = marshell900_slew(s_gain_cur, s_gain_target);
        s_master_cur = marshell900_slew(s_master_cur, s_master_target);
        s_bass_cur = marshell900_slew(s_bass_cur, s_bass_target);
        s_mid_cur = marshell900_slew(s_mid_cur, s_mid_target);
        s_treb_cur = marshell900_slew(s_treb_cur, s_treb_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target ||
            s_treb_cur != s_treb_target) {
            marshell900_update_tonestack();
        }

        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            marshell900_update_presence(s_pres_cur);
        }

        /* Stage 1: Input drive (26.0 * Gain^2) and fixed pre-clip biquad */
        float x = data[i] * 26.0f * s_gain_cur * s_gain_cur;
        s_pre_x[0] = x;
        float pre_y = s_pre_b[0] * x
                    + s_pre_b[1] * s_pre_x[1]
                    + s_pre_b[2] * s_pre_x[2]
                    - s_pre_a[0] * s_pre_y[1]
                    - s_pre_a[1] * s_pre_y[2];
        s_pre_y[0] = pre_y;
        s_pre_x[2] = s_pre_x[1];
        s_pre_x[1] = x;
        s_pre_y[2] = s_pre_y[1];
        s_pre_y[1] = pre_y;

        /* Stage 2: 8x polyphase FIR interpolation (numInt18K[8][5], 352.8 kHz) */
        s_int_buf[4] = s_int_buf[3];
        s_int_buf[3] = s_int_buf[2];
        s_int_buf[2] = s_int_buf[1];
        s_int_buf[1] = s_int_buf[0];
        s_int_buf[0] = pre_y;

        float ws[8];
        for (int phase = 0; phase < 8; phase++) {
            float up = 8.0f * (numInt18K[phase][0] * s_int_buf[0]
                             + numInt18K[phase][1] * s_int_buf[1]
                             + numInt18K[phase][2] * s_int_buf[2]
                             + numInt18K[phase][3] * s_int_buf[3]
                             + numInt18K[phase][4] * s_int_buf[4]);
            /* Symmetric rational soft clipper */
            ws[phase] = (up * 0.9403f) / (fabsf(up) + 0.1677f);
        }

        /* Stage 3: 40-tap linear-phase symmetric FIR decimation (numDec18K[20]) */
        memmove(&s_dec_buf[8], &s_dec_buf[0], 32 * sizeof(float));
        s_dec_buf[7] = ws[0];
        s_dec_buf[6] = ws[1];
        s_dec_buf[5] = ws[2];
        s_dec_buf[4] = ws[3];
        s_dec_buf[3] = ws[4];
        s_dec_buf[2] = ws[5];
        s_dec_buf[1] = ws[6];
        s_dec_buf[0] = ws[7];

        float dec = 0.0f;
        for (int k = 0; k < 20; k++) {
            dec += (s_dec_buf[k] + s_dec_buf[39 - k]) * numDec18K[k];
        }

        /* Stage 4: Fixed 3rd-order post-clip filter (a0 = 1) */
        s_post_x[0] = dec;
        float post_y = s_post_b[0] * dec
                     + s_post_b[1] * s_post_x[1]
                     + s_post_b[2] * s_post_x[2]
                     + s_post_b[3] * s_post_x[3]
                     - s_post_a[0] * s_post_y[1]
                     - s_post_a[1] * s_post_y[2]
                     - s_post_a[2] * s_post_y[3];
        s_post_y[0] = post_y;
        s_post_x[3] = s_post_x[2];
        s_post_x[2] = s_post_x[1];
        s_post_x[1] = dec;
        s_post_y[3] = s_post_y[2];
        s_post_y[2] = s_post_y[1];
        s_post_y[1] = post_y;

        /* Stage 5: 3rd-order interactive Bass/Middle/Treble Tone Stack */
        s_tone_x[0] = post_y;
        float tone_y = (s_tone_b[0] * post_y
                      + s_tone_b[1] * s_tone_x[1]
                      + s_tone_b[2] * s_tone_x[2]
                      + s_tone_b[3] * s_tone_x[3]
                      - s_tone_a[1] * s_tone_y[1]
                      - s_tone_a[2] * s_tone_y[2]
                      - s_tone_a[3] * s_tone_y[3]) / s_tone_a[0];
        s_tone_y[0] = tone_y;
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = post_y;
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = tone_y;

        /* Stage 6: 2nd-order Presence filter */
        s_pres_x[0] = tone_y;
        float pres_y = (s_pres_b[0] * tone_y
                      + s_pres_b[1] * s_pres_x[1]
                      + s_pres_b[2] * s_pres_x[2]
                      - s_pres_a[1] * s_pres_y[1]
                      - s_pres_a[2] * s_pres_y[2]) / s_pres_a[0];
        s_pres_y[0] = pres_y;
        s_pres_x[2] = s_pres_x[1];
        s_pres_x[1] = tone_y;
        s_pres_y[2] = s_pres_y[1];
        s_pres_y[1] = pres_y;

        /* Stage 7: Output makeup gain (10.0x) and Master volume (dual-mono) */
        float out = pres_y * 10.0f * s_master_cur;
        data[i] = out;
        data[i + 1] = out;
    }
}
