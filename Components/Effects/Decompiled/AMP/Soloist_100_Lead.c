/*
 * Decompiled Ampero Mini DSP Effect: Soloist 100 Lead (internal: Soloist100Lead)
 * Primary slot: AMP[37] (12388 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM: 0x81FC0000 (unused)
 * Entry points: Soloist_100_Lead_init @ 0x00030F2D, Soloist_100_Lead_process @ 0x00031335
 *
 * Knobs (6):
 *   knob[0] = Gain     (0..255 -> pow2_5[knob[0]], slewed +-0.0001/sample)
 *   knob[1] = Presence (0..255 -> pow2[knob[1]], stepped, clamped >= 0.01 when 0)
 *   knob[2] = Master   (0..255 -> knob[2] * d255, slewed +-0.0001/sample)
 *   knob[3] = Bass     (0..255 -> pow3[knob[3]], stepped)
 *   knob[4] = Middle   (0..255 -> knob[4] * d255, slewed +-0.0001/sample)
 *   knob[5] = Treble   (0..255 -> knob[5] * d255, slewed +-0.0001/sample)
 *
 * Architecture (Soldano SLO-100 Lead channel model):
 *   Mono-in (L) -> 2 fixed pre-gain biquads -> 3rd-order Gain-dependent drive filter
 *   -> 1.5 kHz 2nd-order Butterworth LPF -> 4x linear-interpolated oversampler (176.4 kHz)
 *   -> symmetric exponential soft clipper (+-1.5 * (1 - (1 - 2.5*|u|/1024)^1024), clamped +-1.5)
 *   -> 40-tap coeffAntiAliasing4x15k FIR decimator -> 3rd-order B/M/T tone stack
 *   -> * Master -> 2nd-order Presence filter -> 5 fixed post-EQ biquads -> * 1.5 -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400)
 * ============================================================================ */

/* 4x oversampler input history (AMP_RAM+0x00..+0x04) */
static float s_ws_x_cur;        /* +0x00 */
static float s_ws_x_prev;       /* +0x04 */

/* Parameter target/current pairs (AMP_RAM+0x08..+0x34) */
static float s_gain_target;     /* +0x08 */
static float s_gain_cur;        /* +0x0C */
static float s_pres_target;     /* +0x10 */
static float s_pres_cur;        /* +0x14 */
static float s_master_target;   /* +0x18 */
static float s_master_cur;      /* +0x1C */
static float s_bass_target;     /* +0x20 */
static float s_bass_cur;        /* +0x24 */
static float s_mid_target;      /* +0x28 */
static float s_mid_cur;         /* +0x2C */
static float s_treb_target;     /* +0x30 */
static float s_treb_cur;        /* +0x34 */

/* Normalized feedback coefficients for pre1, pre2, presence, post1..post5 (AMP_RAM+0x38..+0x74) */
static float s_pre1_a[2];       /* +0x38..+0x3C */
static float s_pre2_a[2];       /* +0x40..+0x44 */
static float s_pres_a[2];       /* +0x48..+0x4C */
static float s_post1_a[2];      /* +0x50..+0x54 */
static float s_post2_a[2];      /* +0x58..+0x5C */
static float s_post3_a[2];      /* +0x60..+0x64 */
static float s_post4_a[2];      /* +0x68..+0x6C */
static float s_post5_a[2];      /* +0x70..+0x74 */

/* Stage 1: pre-gain biquad 1 (AMP_RAM+0x78..+0x98) */
static float s_pre1_b[3];       /* +0x78..+0x80 */
static float s_pre1_x[3];       /* +0x84..+0x8C */
static float s_pre1_y[3];       /* +0x90..+0x98 */

/* Stage 2: pre-gain biquad 2 (AMP_RAM+0x9C..+0xBC) */
static float s_pre2_b[3];       /* +0x9C..+0xA4 */
static float s_pre2_x[3];       /* +0xA8..+0xB0 */
static float s_pre2_y[3];       /* +0xB4..+0xBC */

/* Stage 3: 3rd-order Gain-dependent drive filter, unnormalized (AMP_RAM+0xC0..+0xFC) */
static float s_drive_b[4];      /* +0xC0..+0xCC */
static float s_drive_a[4];      /* +0xD0..+0xDC */
static float s_drive_x[4];      /* +0xE0..+0xEC */
static float s_drive_y[4];      /* +0xF0..+0xFC */

/* Stage 4: 1.5 kHz Butterworth LPF, unnormalized (AMP_RAM+0x100..+0x12C) */
static float s_lpf_b[3];        /* +0x100..+0x108 */
static float s_lpf_a[3];        /* +0x10C..+0x114 */
static float s_lpf_x[3];        /* +0x118..+0x120 */
static float s_lpf_y[3];        /* +0x124..+0x12C */

/* Stage 6: 3rd-order B/M/T tone stack, unnormalized (AMP_RAM+0x130..+0x16C) */
static float s_tone_b[4];       /* +0x130..+0x13C */
static float s_tone_a[4];       /* +0x140..+0x14C */
static float s_tone_x[4];       /* +0x150..+0x15C */
static float s_tone_y[4];       /* +0x160..+0x16C */

/* Stage 8: 2nd-order Presence filter (AMP_RAM+0x170..+0x190) */
static float s_pres_b[3];       /* +0x170..+0x178 */
static float s_pres_x[3];       /* +0x17C..+0x184 */
static float s_pres_y[3];       /* +0x188..+0x190 */

/* Stages 9..13: five fixed post-presence voicing biquads (AMP_RAM+0x194..+0x244) */
static float s_post1_b[3];      /* +0x194..+0x19C */
static float s_post1_x[3];      /* +0x1A0..+0x1A8 */
static float s_post1_y[3];      /* +0x1AC..+0x1B4 */

static float s_post2_b[3];      /* +0x1B8..+0x1C0 */
static float s_post2_x[3];      /* +0x1C4..+0x1CC */
static float s_post2_y[3];      /* +0x1D0..+0x1D8 */

static float s_post3_b[3];      /* +0x1DC..+0x1E4 */
static float s_post3_x[3];      /* +0x1E8..+0x1F0 */
static float s_post3_y[3];      /* +0x1F4..+0x1FC */

static float s_post4_b[3];      /* +0x200..+0x208 */
static float s_post4_x[3];      /* +0x20C..+0x214 */
static float s_post4_y[3];      /* +0x218..+0x220 */

static float s_post5_b[3];      /* +0x224..+0x22C */
static float s_post5_x[3];      /* +0x230..+0x238 */
static float s_post5_y[3];      /* +0x23C..+0x244 */

/* Stage 5: 40-tap 4x anti-aliasing decimation FIR history (AMP_RAM+0x248..+0x2E4) */
static float s_fir_buf[40];     /* +0x248..+0x2E4 */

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

static float biquad_norm_step(float in,
                              const float b[3],
                              const float a[2],
                              float x[3],
                              float y[3])
{
    float out;

    x[0] = in;
    out  = b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
         - a[0] * y[1] - a[1] * y[2];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float biquad_unnorm_step(float in,
                                const float b[3],
                                const float a[3],
                                float x[3],
                                float y[3])
{
    float out;

    x[0] = in;
    out  = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
          - a[1] * y[1] - a[2] * y[2]) / a[0];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float iir3_unnorm_step(float in,
                              const float b[4],
                              const float a[4],
                              float x[4],
                              float y[4])
{
    float out;

    x[0] = in;
    out  = (b[0] * x[0] + b[1] * x[1] + b[2] * x[2] + b[3] * x[3]
          - a[1] * y[1] - a[2] * y[2] - a[3] * y[3]) / a[0];
    y[0] = out;

    x[3] = x[2];
    x[2] = x[1];
    x[1] = x[0];
    y[3] = y[2];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float pow1024_f(float v)
{
    int k;
    for (k = 0; k < 10; k++) {
        v *= v;
    }
    return v;
}

static float waveshape_4x(float x_cur)
{
    float os_in[4];
    float os_out[4];
    float x_prev = s_ws_x_prev;
    float step = (x_cur - x_prev) / 3.0f;
    float acc = 0.0f;
    int k;

    s_ws_x_cur = x_cur;

    os_in[0] = x_prev;
    os_in[1] = x_prev + step;
    os_in[2] = x_prev + 2.0f * step;
    os_in[3] = x_prev + 3.0f * step;

    for (k = 0; k < 4; k++) {
        float u = os_in[k];
        float abs_u = (0.0f > u) ? -u : u;

        if (u >= 1.5f) {
            os_out[k] = 1.5f;
        } else if (u <= -1.5f) {
            os_out[k] = -1.5f;
        } else if (u > 0.0f) {
            float e = pow1024_f(1.0f + (-2.5f * abs_u) * 0.0009765625f);
            os_out[k] = (1.0f - e) * 1.5f;
        } else {
            float e = pow1024_f(1.0f + (-2.5f * abs_u) * 0.0009765625f);
            os_out[k] = (1.0f - e) * (-1.5f);
        }
    }

    memmove(&s_fir_buf[4], &s_fir_buf[0], 36 * sizeof(float));
    s_fir_buf[3] = os_out[0];
    s_fir_buf[2] = os_out[1];
    s_fir_buf[1] = os_out[2];
    s_fir_buf[0] = os_out[3];

    for (k = 39; k >= 0; k -= 2) {
        acc += coeffAntiAliasing4x15k[k] * s_fir_buf[k];
        acc += coeffAntiAliasing4x15k[k - 1] * s_fir_buf[k - 1];
    }

    s_ws_x_prev = x_cur;
    return acc;
}

/* sub_00031F34: 3rd-order Gain-dependent drive filter coefficients */
static void update_drive_filter(void)
{
    float g = s_gain_cur;
    float g2 = g * g;

    s_drive_b[0] = g2 - 1.022676f * g;
    s_drive_b[1] = -2.976164f * g2 + 2.9983f * g;
    s_drive_b[2] = 2.952329f * g2 - 2.929653f * g;
    s_drive_b[3] = -0.9761644f * g2 + 0.9540291f * g;

    s_drive_a[0] = g2 - 0.9876635f * g - 0.03529201f;
    s_drive_a[1] = -2.976164f * g2 + 2.963855f * g + 0.0341644f;
    s_drive_a[2] = 2.952329f * g2 - 2.964665f * g + 0.03529078f;
    s_drive_a[3] = -0.9761644f * g2 + 0.9884739f * g - 0.03416563f;
}

/* sub_00031CE8: 3rd-order B/M/T tone stack coefficients */
static void update_tone_stack(void)
{
    float B = s_bass_cur;
    float M = s_mid_cur;
    float T = s_treb_cur;
    float M2 = M * M;

    s_tone_b[0] = 0.0004446978f + 0.02614062f * T + 0.01744181f * M + 0.01778791f * B
                - 0.025f * M * T - 0.01711117f * M2 + 1.0f * B * T + 0.6844468f * B * M;
    s_tone_b[1] = -0.0003851377f - 0.07612695f * T - 0.04897936f * M - 0.01540551f * B
                + 0.075f * M * T + 0.04870692f * M2 - 3.0f * B * T - 1.948277f * B * M;
    s_tone_b[2] = -0.0004446978f + 0.07385938f * T + 0.04574968f * M - 0.01778791f * B
                - 0.075f * M * T - 0.04608032f * M2 + 3.0f * B * T + 1.843213f * B * M;
    s_tone_b[3] = 0.0003851377f - 0.02387305f * T - 0.01421213f * M + 0.01540551f * B
                + 0.025f * M * T + 0.01448457f * M2 - 1.0f * B * T - 0.5793829f * B * M;

    s_tone_a[0] = 0.0291077f - 0.009970506f * M + 1.11428f * B
                - 0.01711117f * M2 + 0.6844468f * B * M;
    s_tone_a[1] = -0.07881302f + 0.02843295f * M - 3.111898f * B
                + 0.04870692f * M2 - 1.948277f * B * M;
    s_tone_a[2] = 0.07089494f - 0.026838f * M + 2.88572f * B
                - 0.04608032f * M2 + 1.843213f * B * M;
    s_tone_a[3] = -0.02118434f + 0.008375557f * M - 0.888102f * B
                + 0.01448457f * M2 - 0.5793829f * B * M;
}

/* sub_0003203C: 2nd-order bilinear Presence filter */
static void update_presence_filter(void)
{
    float p = s_pres_cur;
    float a1_gain, a2_gain, k;
    float c1, c2, d1, d2;
    float p0, p1, q0, q1, r0, r1, u0, u1;
    float a0, a1, a2, b0, b1, b2;

    if (p == 0.0f) {
        p = 0.01f;
        s_pres_cur = p;
    }

    a1_gain = powf(10.0f, (p * 3.2f) / 20.0f);
    a2_gain = powf(10.0f, (p * -2.2f) / 20.0f);
    k = tanf(0.02365099f);

    d2 = 2.0f / (a2_gain + 1.0f);
    c2 = 2.0f / (1.0f / a2_gain + 1.0f);
    d1 = 2.0f / (a1_gain + 1.0f);
    c1 = 2.0f / (1.0f / a1_gain + 1.0f);

    p0 = k + d1;
    p1 = k - d1;
    q0 = 1.0f + k * d2;
    q1 = k * d2 - 1.0f;

    r0 = k + c1;
    r1 = k - c1;
    u0 = 1.0f + k * c2;
    u1 = k * c2 - 1.0f;

    a0 = p0 * q0;
    a1 = p0 * q1 + p1 * q0;
    a2 = p1 * q1;

    b0 = r0 * u1;
    b1 = r0 * u0 + r1 * u1;
    b2 = r1 * u0;

    s_pres_b[0] = b0 / a0;
    s_pres_b[1] = b1 / a0;
    s_pres_b[2] = b2 / a0;
    s_pres_a[0] = a1 / a0;
    s_pres_a[1] = a2 / a0;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Soloist_100_Lead_init(uint16_t *knob, uint16_t *tapTempo)
{
    float w0 = 0.2137138f;
    float alpha = sinf(w0) / 1.414f;
    float c = cosf(w0);
    (void)tapTempo;

    s_gain_cur   = pow2_5[knob[0]];
    s_pres_cur   = pow2[knob[1]];
    s_master_cur = (float)knob[2] * d255;
    s_bass_cur   = pow3[knob[3]];
    s_mid_cur    = (float)knob[4] * d255;
    s_treb_cur   = (float)knob[5] * d255;

    s_ws_x_cur  = 0.0f;
    s_ws_x_prev = 0.0f;

    memset(s_pre1_x, 0, sizeof(s_pre1_x));
    memset(s_pre1_y, 0, sizeof(s_pre1_y));
    memset(s_pre2_x, 0, sizeof(s_pre2_x));
    memset(s_pre2_y, 0, sizeof(s_pre2_y));
    memset(s_drive_x, 0, sizeof(s_drive_x));
    memset(s_drive_y, 0, sizeof(s_drive_y));
    memset(s_lpf_x, 0, sizeof(s_lpf_x));
    memset(s_lpf_y, 0, sizeof(s_lpf_y));
    memset(s_tone_x, 0, sizeof(s_tone_x));
    memset(s_tone_y, 0, sizeof(s_tone_y));
    memset(s_pres_x, 0, sizeof(s_pres_x));
    memset(s_pres_y, 0, sizeof(s_pres_y));
    memset(s_post1_x, 0, sizeof(s_post1_x));
    memset(s_post1_y, 0, sizeof(s_post1_y));
    memset(s_post2_x, 0, sizeof(s_post2_x));
    memset(s_post2_y, 0, sizeof(s_post2_y));
    memset(s_post3_x, 0, sizeof(s_post3_x));
    memset(s_post3_y, 0, sizeof(s_post3_y));
    memset(s_post4_x, 0, sizeof(s_post4_x));
    memset(s_post4_y, 0, sizeof(s_post4_y));
    memset(s_post5_x, 0, sizeof(s_post5_x));
    memset(s_post5_y, 0, sizeof(s_post5_y));
    memset(s_fir_buf, 0, sizeof(s_fir_buf));

    /* Stage 1: pre-gain voicing biquad 1 */
    s_pre1_b[0] = 23.5281f;
    s_pre1_b[1] = -46.66475f;
    s_pre1_b[2] = 23.1382f;
    s_pre1_a[0] = -1.931029f;
    s_pre1_a[1] = 0.9325397f;

    /* Stage 2: pre-gain voicing biquad 2 */
    s_pre2_b[0] = 46.66475f;
    s_pre2_b[1] = 27.02453f;
    s_pre2_b[2] = 0.961492f;
    s_pre2_a[0] = -0.667513f;
    s_pre2_a[1] = 0.1544478f;

    /* Stage 3: 3rd-order Gain-dependent drive filter */
    update_drive_filter();

    /* Stage 4: 1.5 kHz 2nd-order Butterworth LPF */
    s_lpf_b[0] = (1.0f - c) * 0.5f;
    s_lpf_b[1] = 1.0f - c;
    s_lpf_b[2] = s_lpf_b[0];
    s_lpf_a[0] = 1.0f + alpha;
    s_lpf_a[1] = -2.0f * c;
    s_lpf_a[2] = 1.0f - alpha;

    /* Stages 6 & 8: tone stack and presence filter */
    update_tone_stack();
    update_presence_filter();

    /* Stages 9..13: five fixed post-presence voicing biquads */
    s_post1_b[0] = 0.6460756f;
    s_post1_b[1] = -1.287817f;
    s_post1_b[2] = 0.6417852f;
    s_post1_a[0] = -1.99217f;
    s_post1_a[1] = 0.9922721f;

    s_post2_b[0] = 0.6479961f;
    s_post2_b[1] = -1.287817f;
    s_post2_b[2] = 0.6403282f;
    s_post2_a[0] = -1.768524f;
    s_post2_a[1] = 0.7845985f;

    s_post3_b[0] = 0.6863203f;
    s_post3_b[1] = -1.287817f;
    s_post3_b[2] = 0.6101462f;
    s_post3_a[0] = -1.986056f;
    s_post3_a[1] = 0.9867311f;

    s_post4_b[0] = 1.287817f;
    s_post4_b[1] = -0.1411856f;
    s_post4_b[2] = 0.0006817f;
    s_post4_a[0] = -0.9463592f;
    s_post4_a[1] = 0.1109068f;

    s_post5_b[0] = 1.287817f;
    s_post5_b[1] = -1.017019f;
    s_post5_b[2] = 0.1160416f;
    s_post5_a[0] = -0.0577353f;
    s_post5_a[1] = 0.031059f;
}

void Soloist_100_Lead_process(float *data,
                              uint16_t frameSize,
                              uint16_t *knob,
                              uchar *bypassType,
                              uchar *moduleSwitch,
                              uint16_t *tapTempo,
                              uint16_t *extParam)
{
    int i;
    (void)bypassType;
    (void)tapTempo;
    (void)extParam;

    s_gain_target   = pow2_5[knob[0]];
    s_pres_target   = pow2[knob[1]];
    s_master_target = (float)knob[2] * d255;
    s_bass_target   = pow3[knob[3]];
    s_mid_target    = (float)knob[4] * d255;
    s_treb_target   = (float)knob[5] * d255;

    for (i = 0; i < (int)frameSize; i += 2) {
        s_gain_cur   = ramp_param(s_gain_cur, s_gain_target, 0.0001f);
        s_master_cur = ramp_param(s_master_cur, s_master_target, 0.0001f);
        s_mid_cur    = ramp_param(s_mid_cur, s_mid_target, 0.0001f);
        s_treb_cur   = ramp_param(s_treb_cur, s_treb_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_gain_cur != s_gain_target) {
            update_drive_filter();
        }

        if (s_bass_cur != s_bass_target ||
            s_mid_cur  != s_mid_target  ||
            s_treb_cur != s_treb_target) {
            s_bass_cur = s_bass_target;
            update_tone_stack();
        }

        if (s_pres_cur != s_pres_target) {
            s_pres_cur = s_pres_target;
            update_presence_filter();
        }

        {
            float y = data[i];
            y = biquad_norm_step(y, s_pre1_b, s_pre1_a, s_pre1_x, s_pre1_y);
            y = biquad_norm_step(y, s_pre2_b, s_pre2_a, s_pre2_x, s_pre2_y);
            y = iir3_unnorm_step(y, s_drive_b, s_drive_a, s_drive_x, s_drive_y);
            y = biquad_unnorm_step(y, s_lpf_b, s_lpf_a, s_lpf_x, s_lpf_y);
            y = waveshape_4x(y);
            y = iir3_unnorm_step(y, s_tone_b, s_tone_a, s_tone_x, s_tone_y);
            y *= s_master_cur;
            y = biquad_norm_step(y, s_pres_b, s_pres_a, s_pres_x, s_pres_y);
            y = biquad_norm_step(y, s_post1_b, s_post1_a, s_post1_x, s_post1_y);
            y = biquad_norm_step(y, s_post2_b, s_post2_a, s_post2_x, s_post2_y);
            y = biquad_norm_step(y, s_post3_b, s_post3_a, s_post3_x, s_post3_y);
            y = biquad_norm_step(y, s_post4_b, s_post4_a, s_post4_x, s_post4_y);
            y = biquad_norm_step(y, s_post5_b, s_post5_a, s_post5_x, s_post5_y);
            y *= 1.5f;

            data[i]     = y;
            data[i + 1] = y;
        }
    }
}
