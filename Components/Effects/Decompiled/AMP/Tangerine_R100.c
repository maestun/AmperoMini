/*
 * Decompiled Ampero Mini DSP Effect: Tangerine R100 (internal: TangerineR100)
 * Primary slot: AMP[41] (6072 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: 0x81FC0000 (unused)
 * Entry points: Tangerine_R100_init @ 0x00030285, Tangerine_R100_process @ 0x00030419
 *
 * Architecture:
 *   Orange Rockerverb 100-style British high-gain guitar amplifier (mono input, dual-mono output):
 *     - Input drive scaling: x * 70.0f * s_gain_cur * 0.7f (B25[knob[0]], slewed +-0.0001f/sample)
 *     - Three cascaded fixed pre-clipper voicing biquads (s_pre1, s_pre2, s_pre3)
 *     - 8x polyphase FIR interpolation (numInt18K[8][5], 8.0f gain, 352.8 kHz internal rate)
 *     - Symmetric rational soft-clipper: sgn(u) * (0.9842f * |u|) / (|u| + 0.06552f)
 *     - 40-tap linear-phase symmetric FIR decimation (numDec18K[20])
 *     - 3rd-order interactive Bass/Middle/Treble tone stack (s_tone, sub_00030BD8)
 *       with custom steep log-taper Bass curve (PLUGIN+0x1358), B25 Middle & slewed B25 Treble
 *     - Master volume scaling: y * 2.5f * s_master_cur (B25[knob[1]], slewed +-0.0001f/sample)
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Plugin-Local Lookup Table (PLUGIN+0x1358, 0x00031358, 256 floats)
 * Custom steep log-taper potentiometer curve used for Bass (knob[2]).
 * ============================================================================ */

static const float kTangerineR100BassCurve[256] = {
    0.000000f, 0.000000f, 0.000000f, 0.000319f, 0.000637f, 0.000956f, 0.001275f, 0.001594f,
    0.001912f, 0.002231f, 0.002550f, 0.002869f, 0.003187f, 0.003506f, 0.003825f, 0.004143f,
    0.004462f, 0.004781f, 0.005100f, 0.005418f, 0.005737f, 0.006056f, 0.006375f, 0.006693f,
    0.007012f, 0.007331f, 0.007649f, 0.007968f, 0.008287f, 0.008606f, 0.008925f, 0.009243f,
    0.009562f, 0.009881f, 0.010200f, 0.010519f, 0.010837f, 0.011156f, 0.011475f, 0.011794f,
    0.012113f, 0.012432f, 0.012751f, 0.013071f, 0.013390f, 0.013709f, 0.014029f, 0.014348f,
    0.014668f, 0.014988f, 0.015307f, 0.015627f, 0.015948f, 0.016268f, 0.016589f, 0.016910f,
    0.017231f, 0.017552f, 0.017874f, 0.018196f, 0.018518f, 0.018841f, 0.019165f, 0.019488f,
    0.019813f, 0.020137f, 0.020463f, 0.020789f, 0.021116f, 0.021443f, 0.021772f, 0.022101f,
    0.022431f, 0.022763f, 0.023095f, 0.023429f, 0.023764f, 0.024100f, 0.024438f, 0.024777f,
    0.025118f, 0.025461f, 0.025805f, 0.026152f, 0.026501f, 0.026852f, 0.027205f, 0.027562f,
    0.027920f, 0.028282f, 0.028647f, 0.029015f, 0.029386f, 0.029761f, 0.030140f, 0.030523f,
    0.030911f, 0.031303f, 0.031699f, 0.032101f, 0.032508f, 0.032920f, 0.033338f, 0.033763f,
    0.034194f, 0.034631f, 0.035076f, 0.035529f, 0.035989f, 0.036457f, 0.036934f, 0.037421f,
    0.037916f, 0.038422f, 0.038938f, 0.039464f, 0.040002f, 0.040552f, 0.041115f, 0.041690f,
    0.042279f, 0.042882f, 0.043499f, 0.044132f, 0.044781f, 0.045446f, 0.046129f, 0.046830f,
    0.047550f, 0.048289f, 0.049048f, 0.049829f, 0.050632f, 0.051457f, 0.052307f, 0.053181f,
    0.054080f, 0.055007f, 0.055960f, 0.056943f, 0.057955f, 0.058998f, 0.060073f, 0.061181f,
    0.062323f, 0.063501f, 0.064716f, 0.065969f, 0.067261f, 0.068594f, 0.069970f, 0.071389f,
    0.072853f, 0.074364f, 0.075924f, 0.077533f, 0.079194f, 0.080908f, 0.082678f, 0.084504f,
    0.086389f, 0.088335f, 0.090343f, 0.092416f, 0.094555f, 0.096763f, 0.099042f, 0.101394f,
    0.103821f, 0.106326f, 0.108911f, 0.111578f, 0.114330f, 0.117170f, 0.120099f, 0.123122f,
    0.126239f, 0.129455f, 0.132772f, 0.136193f, 0.139720f, 0.143358f, 0.147109f, 0.150976f,
    0.154963f, 0.159073f, 0.163309f, 0.167675f, 0.172175f, 0.176811f, 0.181588f, 0.186510f,
    0.191581f, 0.196803f, 0.202183f, 0.207723f, 0.213427f, 0.219301f, 0.225349f, 0.231574f,
    0.237983f, 0.244578f, 0.251366f, 0.258351f, 0.265538f, 0.272932f, 0.280538f, 0.288361f,
    0.296408f, 0.304683f, 0.313191f, 0.321940f, 0.330934f, 0.340180f, 0.349683f, 0.359449f,
    0.369486f, 0.379799f, 0.390394f, 0.401279f, 0.412461f, 0.423945f, 0.435740f, 0.447852f,
    0.460288f, 0.473057f, 0.486165f, 0.499620f, 0.513430f, 0.527604f, 0.542148f, 0.557071f,
    0.572383f, 0.588090f, 0.604203f, 0.620729f, 0.637678f, 0.655059f, 0.672881f, 0.691154f,
    0.709888f, 0.729091f, 0.748774f, 0.768948f, 0.789622f, 0.810808f, 0.832514f, 0.854754f,
    0.877537f, 0.900874f, 0.924777f, 0.949258f, 0.974329f, 1.000000f, 1.000000f, 1.000000f
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 416 bytes)
 * ============================================================================ */

static float s_gain_target;      /* AMP_RAM+0x000: target Gain (B25[knob[0]]) */
static float s_gain_cur;         /* AMP_RAM+0x004: per-sample slewed Gain */
static float s_master_target;    /* AMP_RAM+0x008: target Master (B25[knob[1]]) */
static float s_master_cur;       /* AMP_RAM+0x00C: per-sample slewed Master */
static float s_bass_target;      /* AMP_RAM+0x010: target Bass (kTangerineR100BassCurve[knob[2]]) */
static float s_bass_cur;         /* AMP_RAM+0x014: cached Bass (lazy update) */
static float s_mid_target;       /* AMP_RAM+0x018: target Middle (B25[knob[3]]) */
static float s_mid_cur;          /* AMP_RAM+0x01C: cached Middle (lazy update) */
static float s_treble_target;    /* AMP_RAM+0x020: target Treble (B25[knob[4]]) */
static float s_treble_cur;       /* AMP_RAM+0x024: per-sample slewed Treble */

static float s_pre1_a[2];        /* AMP_RAM+0x028..0x02C: pre-EQ biquad 1 a1, a2 */
static float s_pre2_a[2];        /* AMP_RAM+0x030..0x034: pre-EQ biquad 2 a1, a2 */
static float s_pre3_a[2];        /* AMP_RAM+0x038..0x03C: pre-EQ biquad 3 a1, a2 */

static float s_pre1_b[3];        /* AMP_RAM+0x040..0x048: pre-EQ biquad 1 b0..b2 */
static float s_pre1_x[3];        /* AMP_RAM+0x04C..0x054: pre-EQ biquad 1 x[0..2] */
static float s_pre1_y[3];        /* AMP_RAM+0x058..0x060: pre-EQ biquad 1 y[0..2] */

static float s_pre2_b[3];        /* AMP_RAM+0x064..0x06C: pre-EQ biquad 2 b0..b2 */
static float s_pre2_x[3];        /* AMP_RAM+0x070..0x078: pre-EQ biquad 2 x[0..2] */
static float s_pre2_y[3];        /* AMP_RAM+0x07C..0x084: pre-EQ biquad 2 y[0..2] */

static float s_pre3_b[3];        /* AMP_RAM+0x088..0x090: pre-EQ biquad 3 b0..b2 */
static float s_pre3_x[3];        /* AMP_RAM+0x094..0x09C: pre-EQ biquad 3 x[0..2] */
static float s_pre3_y[3];        /* AMP_RAM+0x0A0..0x0A8: pre-EQ biquad 3 y[0..2] */

static float s_tone_b[4];        /* AMP_RAM+0x0AC..0x0B8: 3rd-order Tone Stack b0..b3 */
static float s_tone_a[4];        /* AMP_RAM+0x0BC..0x0C8: 3rd-order Tone Stack a0..a3 */
static float s_tone_x[4];        /* AMP_RAM+0x0CC..0x0D8: 3rd-order Tone Stack x[0..3] */
static float s_tone_y[4];        /* AMP_RAM+0x0DC..0x0E8: 3rd-order Tone Stack y[0..3] */

static float s_int_x[5];         /* AMP_RAM+0x0EC..0x0FC: 8x polyphase interpolation input history */
static float s_dec_y[40];        /* AMP_RAM+0x100..0x19C: 40-tap 8x decimation FIR history */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float tangerine_r100_slew(float cur, float target)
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

static float tangerine_r100_biquad(float x_in,
                                   const float b[3],
                                   const float a[2],
                                   float x[3],
                                   float y[3])
{
    x[0] = x_in;
    y[0] = b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
           - a[0] * y[1] - a[1] * y[2];
    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

static float tangerine_r100_soft_clip(float u)
{
    float abs_u = (u < 0.0f) ? -u : u;
    float sgn   = (u < 0.0f) ? -1.0f : 1.0f;
    return ((0.9842f * abs_u) / (abs_u + 0.06552f)) * sgn;
}

/* sub_00030BD8: 3rd-order Bass/Middle/Treble Tone Stack coefficient update */
static void tangerine_r100_update_tonestack(void)
{
    float b  = s_bass_cur;
    float m  = s_mid_cur;
    float t  = s_treble_cur;
    float bm = b * m;
    float bt = b * t;
    float mt = m * t;
    float m2 = m * m;

    s_tone_b[0] = 0.0009217279f + 0.01843456f * b + 0.04042724f * m + 0.05207505f * t
                  + 0.7942604f * bm + bt - 0.05f * mt - 0.03971302f * m2;
    s_tone_b[1] = -0.0008119881f - 0.01623976f * b - 0.1144228f * m - 0.1520478f * t
                  - 2.276312f * bm - 3.0f * bt + 0.15f * mt + 0.1138156f * m2;
    s_tone_b[2] = -0.0009217279f - 0.01843456f * b + 0.1077779f * m + 0.1479249f * t
                  + 2.169842f * bm + 3.0f * bt - 0.15f * mt - 0.1084921f * m2;
    s_tone_b[3] = 0.0008119881f + 0.01623976f * b - 0.03378234f * m - 0.04795219f * t
                  - 0.6877909f * bm - bt + 0.05f * mt + 0.03438954f * m2;

    s_tone_a[0] = 0.05721406f + 1.099419f * b - 0.013622f * m
                  + 0.7942604f * bm - 0.03971302f * m2;
    s_tone_a[1] = -0.1567388f - 3.097225f * b + 0.03962645f * m
                  - 2.276312f * bm + 0.1138156f * m2;
    s_tone_a[2] = 0.1427903f + 2.900581f * b - 0.03817288f * m
                  + 2.169842f * bm - 0.1084921f * m2;
    s_tone_a[3] = -0.0432568f - 0.9027755f * b + 0.01216842f * m
                  - 0.6877909f * bm + 0.03438954f * m2;
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Tangerine_R100_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_gain_cur   = B25[knob[0]];
    s_master_cur = B25[knob[1]];
    s_bass_cur   = kTangerineR100BassCurve[knob[2]];
    s_mid_cur    = B25[knob[3]];
    s_treble_cur = B25[knob[4]];

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_pre3_x, 0, sizeof(s_pre3_x));
    memset(s_pre3_y, 0, sizeof(s_pre3_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_int_x,  0, sizeof(s_int_x));
    memset(s_dec_y,  0, sizeof(s_dec_y));

    /* Pre-EQ biquad 1 */
    s_pre1_b[0] =  0.3892712f;
    s_pre1_b[1] = -0.7768f;
    s_pre1_b[2] =  0.3875307f;
    s_pre1_a[0] = -1.981899f;
    s_pre1_a[1] =  0.9820444f;

    /* Pre-EQ biquad 2 */
    s_pre2_b[0] =  0.7768f;
    s_pre2_b[1] = -0.5849733f;
    s_pre2_b[2] =  0.0330592f;
    s_pre2_a[0] = -0.4771571f;
    s_pre2_a[1] =  0.0186363f;

    /* Pre-EQ biquad 3 */
    s_pre3_b[0] =  0.7768f;
    s_pre3_b[1] =  0.4037588f;
    s_pre3_b[2] =  0.0276846f;
    s_pre3_a[0] = -0.9290855f;
    s_pre3_a[1] =  0.1270388f;

    tangerine_r100_update_tonestack();
}

void Tangerine_R100_process(float *data,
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

    s_gain_target   = B25[knob[0]];
    s_master_target = B25[knob[1]];
    s_bass_target   = kTangerineR100BassCurve[knob[2]];
    s_mid_target    = B25[knob[3]];
    s_treble_target = B25[knob[4]];

    if ((int)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        /* Per-sample parameter slewing (+-0.0001f) runs even while bypassed */
        s_gain_cur   = tangerine_r100_slew(s_gain_cur, s_gain_target);
        s_master_cur = tangerine_r100_slew(s_master_cur, s_master_target);
        s_treble_cur = tangerine_r100_slew(s_treble_cur, s_treble_target);

        if (*moduleSwitch == 0) {
            continue;
        }

        /* Recompute tone stack when Bass/Mid changed or while Treble is slewing */
        if (s_bass_cur != s_bass_target ||
            s_mid_cur != s_mid_target ||
            s_treble_cur != s_treble_target) {
            s_bass_cur = s_bass_target;
            s_mid_cur  = s_mid_target;
            tangerine_r100_update_tonestack();
        }

        /* Input drive + three cascaded pre-clipper voicing biquads */
        float x = data[i] * 70.0f * s_gain_cur * 0.7f;
        x = tangerine_r100_biquad(x, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
        x = tangerine_r100_biquad(x, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
        x = tangerine_r100_biquad(x, s_pre3_b, s_pre3_a, s_pre3_x, s_pre3_y);

        /* 8x polyphase interpolation (numInt18K[8][5]) + rational soft clipper */
        s_int_x[4] = s_int_x[3];
        s_int_x[3] = s_int_x[2];
        s_int_x[2] = s_int_x[1];
        s_int_x[1] = s_int_x[0];
        s_int_x[0] = x;

        float clipped[8];
        for (int p = 0; p < 8; p++) {
            float interp = (numInt18K[p][0] * s_int_x[0] +
                            numInt18K[p][1] * s_int_x[1] +
                            numInt18K[p][2] * s_int_x[2] +
                            numInt18K[p][3] * s_int_x[3] +
                            numInt18K[p][4] * s_int_x[4]) * 8.0f;
            clipped[p] = tangerine_r100_soft_clip(interp);
        }

        /* Shift 40-tap decimation delay line by 8 samples and insert newest 8 samples */
        memmove(&s_dec_y[8], &s_dec_y[0], 32U * sizeof(float));
        for (int p = 0; p < 8; p++) {
            s_dec_y[7 - p] = clipped[p];
        }

        /* 40-tap linear-phase symmetric FIR decimation (numDec18K[20]) */
        float dec = 0.0f;
        for (int k = 0; k < 20; k++) {
            dec += (s_dec_y[k] + s_dec_y[39 - k]) * numDec18K[k];
        }

        /* 3rd-order interactive Bass/Middle/Treble Tone Stack (Direct Form I) */
        s_tone_x[0] = dec;
        float tone_out = (s_tone_b[0] * s_tone_x[0] +
                          s_tone_b[1] * s_tone_x[1] +
                          s_tone_b[2] * s_tone_x[2] +
                          s_tone_b[3] * s_tone_x[3] -
                          s_tone_a[1] * s_tone_y[1] -
                          s_tone_a[2] * s_tone_y[2] -
                          s_tone_a[3] * s_tone_y[3]) / s_tone_a[0];
        s_tone_y[0] = tone_out;
        s_tone_x[3] = s_tone_x[2];
        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = s_tone_x[0];
        s_tone_y[3] = s_tone_y[2];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = s_tone_y[0];

        /* Output makeup gain (2.5x) & slewed Master volume -> dual-mono */
        float out = tone_out * 2.5f * s_master_cur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
