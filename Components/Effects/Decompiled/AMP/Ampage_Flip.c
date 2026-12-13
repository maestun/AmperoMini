/*
 * Decompiled Ampero Mini DSP Effect: Ampage Flip (internal: AmpageFilp)
 * Primary slot: AMP[49] (4652 bytes)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 (AMP_RAM) | SDRAM: unused
 * Entry points: Ampage_Flip_init @ 0x000304D9, Ampage_Flip_process @ 0x00030669
 *
 * Architecture:
 *   Ampeg B-15N Portaflex ("Flip Top") bass amplifier model (mono input, dual-mono output):
 *     - Linear 0..1 normalized Volume, Bass, and Treble knobs (knob[k] * d255),
 *       each slewed per sample by ±0.0001f
 *     - Fixed 2nd-order pre-voicing IIR filter (b1[0..2], a1[0..2])
 *     - 4th-order Baxandall Bass/Treble tone stack (single-precision biquadratic
 *       polynomials in Bass and Treble)
 *     - 2nd-order Volume-dependent coupling/level filter (quadratic in Volume)
 *     - 4x linearly interpolated oversampling (3-step interpolation between prev and
 *       0.5f * y3) into a symmetric exponential soft clipper:
 *           y = sgn(x) * 40.0f * (1.0f - expf(-0.2f * |x|)), clamped to ±40.0f
 *     - 40-tap anti-aliasing decimation FIR (coeffAntiAliasing4x15k[40]) scaled by 0.2f
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 368 bytes)
 * ============================================================================ */

static float s_os_cur_in;        /* AMP_RAM+0x00: current pre-shaper sample (0.5f * y3) */
static float s_os_prev_in;       /* AMP_RAM+0x04: previous pre-shaper sample for 4x interp */
static float s_vol_target;       /* AMP_RAM+0x08: knob[0] * d255 */
static float s_vol_cur;          /* AMP_RAM+0x0C: per-sample slewed Volume */
static float s_bass_target;      /* AMP_RAM+0x10: knob[1] * d255 */
static float s_bass_cur;         /* AMP_RAM+0x14: per-sample slewed Bass */
static float s_treble_target;    /* AMP_RAM+0x18: knob[2] * d255 */
static float s_treble_cur;       /* AMP_RAM+0x1C: per-sample slewed Treble */

/* Fixed 2nd-order pre-voicing IIR filter */
static float s_pre_b[3];         /* AMP_RAM+0x20..0x28 */
static float s_pre_a[3];         /* AMP_RAM+0x2C..0x34 */
static float s_pre_x[3];         /* AMP_RAM+0x38..0x40 */
static float s_pre_y[3];         /* AMP_RAM+0x44..0x4C */

/* 4th-order Bass/Treble tone stack */
static float s_ts_b[5];          /* AMP_RAM+0x50..0x60 */
static float s_ts_a[5];          /* AMP_RAM+0x64..0x74 */
static float s_ts_x[5];          /* AMP_RAM+0x78..0x88 */
static float s_ts_y[5];          /* AMP_RAM+0x8C..0x9C */

/* 2nd-order Volume-dependent filter */
static float s_vol_b[3];         /* AMP_RAM+0xA0..0xA8 */
static float s_vol_a[3];         /* AMP_RAM+0xAC..0xB4 */
static float s_vol_x[3];         /* AMP_RAM+0xB8..0xC0 */
static float s_vol_y[3];         /* AMP_RAM+0xC4..0xCC */

/* 40-tap anti-aliasing decimation FIR delay line (4x oversampled domain) */
static float s_aa_buf[40];       /* AMP_RAM+0xD0..0x16F */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float ampage_flip_slew(float cur, float target, float step)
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

static void ampage_flip_update_vol_coeffs(float v)
{
    float v2  = v * v;
    float mid = -2.0f * v2 + 2.0f * v;

    s_vol_b[0] = v2 - v * 1.002268f;
    s_vol_b[1] = mid;
    s_vol_b[2] = v2 - v * 0.9977324f;

    s_vol_a[0] = (v2 - v * 0.9994331f) - 0.002835753f;
    s_vol_a[1] = mid - 2.570945e-06f;
    s_vol_a[2] = (v2 - v * 1.000567f) + 0.002833182f;
}

/* sub_00030B68: Update 4th-order Bass/Treble tone stack coefficients */
static void ampage_flip_update_tonestack_coeffs(void)
{
    float b  = s_bass_cur;
    float t  = s_treble_cur;
    float b2 = b * b;
    float t2 = t * t;

    s_ts_b[0] = ((((b2 * 0.67447019f) * t2)
                - ((b2 * 0.98999798f) * t)
                - (b2 * 0.0059949919f)
                - ((b * 0.68138999f) * t2)
                + (b * t)
                + (b * 0.0060555632f)
                - (t2 * 0.00073547242f)
                + (t * 0.001090748f))
                + 6.6048101e-06f);

    s_ts_b[1] = ((((b2 * -2.6317689f) * t2)
                + ((b2 * 3.7842131f) * t)
                + (b2 * 0.01087843f)
                + ((b * 2.6448591f) * t2)
                - ((b * 3.8026221f) * t)
                - (b * 0.01086828f)
                + (t2 * 0.001454454f)
                - (t * 0.002049078f))
                + 8.5268061e-07f);

    s_ts_b[2] = ((((b2 * 3.8484869f) * t2)
                - ((b2 * 5.4203691f) * t)
                + (b2 * 0.001060195f)
                - ((b * 3.8477371f) * t2)
                + ((b * 5.4188552f) * t)
                - (b * 0.001170644f)
                + (t2 * 1.649041e-05f)
                - (t * 0.0001306276f))
                - 1.234494e-05f);

    s_ts_b[3] = ((((b2 * -2.4995461f) * t2)
                + ((b2 * 3.448091f) * t)
                - (b2 * 0.01087843f)
                + ((b * 2.4864559f) * t2)
                - ((b * 3.429682f) * t)
                + (b * 0.01086937f)
                - (t2 * 0.001454454f)
                + (t * 0.002049078f))
                - 8.2869008e-07f);

    s_ts_b[4] = ((((b2 * 0.60835862f) * t2)
                - ((b2 * 0.82193702f) * t)
                + (b2 * 0.0049347961f)
                - ((b * 0.60218841f) * t2)
                + ((b * 0.81344861f) * t)
                - (b * 0.004883829f)
                + (t2 * 0.00071898202f)
                - (t * 0.00096012012f))
                + 5.764125e-06f);

    s_ts_a[0] = ((((b2 * 7.9970632f) * t2)
                - ((b2 * 8.4311199f) * t)
                - (b2 * 0.34855971f)
                - ((b * 8.074666f) * t2)
                + ((b * 8.5129347f) * t)
                + (b * 0.35194221f)
                - (t2 * 0.0090947906f)
                + (t * 0.0095884288f))
                + 0.00039443281f);

    s_ts_a[1] = ((((b2 * -31.14773f) * t2)
                + ((b2 * 31.97023f) * t)
                + (b2 * 1.208724f)
                + ((b * 31.302389f) * t2)
                - ((b * 32.124851f) * t)
                - (b * 1.21402f)
                + (t2 * 0.01718411f)
                - (t * 0.01712954f))
                - 0.00058013853f);

    s_ts_a[2] = ((((b2 * 45.466381f) * t2)
                - ((b2 * 45.421059f) * t)
                - (b2 * 1.562782f)
                - ((b * 45.465832f) * t2)
                + ((b * 45.412121f) * t)
                + (b * 1.56144f)
                + (t2 * 0.001005471f)
                - (t * 0.001938173f))
                - 0.0001772361f);

    s_ts_a[3] = ((((b2 * -29.47781f) * t2)
                + ((b2 * 28.65531f) * t)
                + (b2 * 0.89226037f)
                + ((b * 29.323151f) * t2)
                - ((b * 28.50069f) * t)
                - (b * 0.88696349f)
                - (t2 * 0.01718411f)
                + (t * 0.01712954f))
                + 0.00058160129f);

    s_ts_a[4] = ((((b2 * 7.1620979f) * t2)
                - ((b2 * 6.7733612f) * t)
                - (b2 * 0.1896511f)
                - ((b * 7.0850449f) * t2)
                + ((b * 6.70049f) * t)
                + (b * 0.18761081f)
                + (t2 * 0.0080893198f)
                - (t * 0.0076502552f))
                - 0.0002157339f);
}

static float ampage_flip_iir2(float in,
                              const float b[3],
                              const float a[3],
                              float x[3],
                              float y[3])
{
    x[0] = in;
    float num = b[0] * x[0]
              + b[1] * x[1]
              + b[2] * x[2]
              - a[1] * y[1]
              - a[2] * y[2];
    float out = num / a[0];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = out;
    return out;
}

static float ampage_flip_waveshape(float x)
{
    float ax = (x < 0.0f) ? -x : x;
    if (x >= 40.0f) {
        return 40.0f;
    }
    if (x <= -40.0f) {
        return -40.0f;
    }
    if (x > 0.0f) {
        return (1.0f - expf(-0.2f * ax)) * 40.0f;
    }
    return (1.0f - expf(-0.2f * ax)) * (-40.0f);
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void Ampage_Flip_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_vol_cur    = (float)knob[0] * d255;
    s_bass_cur   = (float)knob[1] * d255;
    s_treble_cur = (float)knob[2] * d255;

    s_os_cur_in  = 0.0f;
    s_os_prev_in = 0.0f;

    memset(s_pre_x, 0, sizeof(s_pre_x));
    memset(s_pre_y, 0, sizeof(s_pre_y));
    memset(s_ts_x, 0, sizeof(s_ts_x));
    memset(s_ts_y, 0, sizeof(s_ts_y));
    memset(s_vol_x, 0, sizeof(s_vol_x));
    memset(s_vol_y, 0, sizeof(s_vol_y));
    memset(s_aa_buf, 0, sizeof(s_aa_buf));

    /* Fixed pre-voicing 2nd-order filter */
    s_pre_b[0] = 15.34285f;
    s_pre_b[1] = 14.39491f;
    s_pre_b[2] = 1.956452f;
    s_pre_a[0] = 1.0f;
    s_pre_a[1] = 0.7974165f;
    s_pre_a[2] = 0.0285244f;

    ampage_flip_update_tonestack_coeffs();
    ampage_flip_update_vol_coeffs(s_vol_cur);
}

void Ampage_Flip_process(float *data,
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

    s_vol_target    = (float)knob[0] * d255;
    s_bass_target   = (float)knob[1] * d255;
    s_treble_target = (float)knob[2] * d255;

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_vol_cur    = ampage_flip_slew(s_vol_cur, s_vol_target, 0.0001f);
        s_bass_cur   = ampage_flip_slew(s_bass_cur, s_bass_target, 0.0001f);
        s_treble_cur = ampage_flip_slew(s_treble_cur, s_treble_target, 0.0001f);

        if (*moduleSwitch == 0) {
            continue;
        }

        if ((s_treble_cur != s_treble_target) || (s_bass_cur != s_bass_target)) {
            ampage_flip_update_tonestack_coeffs();
        }

        if (s_vol_cur != s_vol_target) {
            ampage_flip_update_vol_coeffs(s_vol_cur);
        }

        /* 1. Fixed 2nd-order pre-voicing IIR filter */
        float y1 = ampage_flip_iir2(data[i], s_pre_b, s_pre_a, s_pre_x, s_pre_y);

        /* 2. 4th-order Bass/Treble tone stack */
        s_ts_x[0] = y1;
        float num = s_ts_b[0] * s_ts_x[0]
                  + s_ts_b[1] * s_ts_x[1]
                  + s_ts_b[2] * s_ts_x[2]
                  + s_ts_b[3] * s_ts_x[3]
                  + s_ts_b[4] * s_ts_x[4]
                  - s_ts_a[1] * s_ts_y[1]
                  - s_ts_a[2] * s_ts_y[2]
                  - s_ts_a[3] * s_ts_y[3]
                  - s_ts_a[4] * s_ts_y[4];
        float y2 = num / s_ts_a[0];
        s_ts_y[0] = y2;

        s_ts_x[4] = s_ts_x[3];
        s_ts_x[3] = s_ts_x[2];
        s_ts_x[2] = s_ts_x[1];
        s_ts_x[1] = s_ts_x[0];
        s_ts_y[4] = s_ts_y[3];
        s_ts_y[3] = s_ts_y[2];
        s_ts_y[2] = s_ts_y[1];
        s_ts_y[1] = y2;

        /* 3. 2nd-order Volume-dependent filter */
        float y3 = ampage_flip_iir2(y2, s_vol_b, s_vol_a, s_vol_x, s_vol_y);

        /* 4. 4x linear interpolation (3-step ramp from prev to 0.5f * y3) */
        float cur = y3 * 0.5f;
        s_os_cur_in = cur;
        float prev = s_os_prev_in;
        float step = (cur - prev) / 3.0f;

        float os_in[4];
        os_in[0] = prev;
        os_in[1] = prev + step;
        os_in[2] = prev + step * 2.0f;
        os_in[3] = prev + step * 3.0f;

        /* 5. Symmetric exponential soft clipping at 4x sample rate (176.4 kHz) */
        float os_out[4];
        for (int k = 0; k < 4; k++) {
            os_out[k] = ampage_flip_waveshape(os_in[k]);
        }

        /* 6. 40-tap anti-aliasing decimation FIR (coeffAntiAliasing4x15k) */
        memmove(&s_aa_buf[4], &s_aa_buf[0], 36u * sizeof(float));
        s_aa_buf[3] = os_out[0];
        s_aa_buf[2] = os_out[1];
        s_aa_buf[1] = os_out[2];
        s_aa_buf[0] = os_out[3];

        float acc = 0.0f;
        for (int k = 39; k >= 0; k--) {
            acc += coeffAntiAliasing4x15k[k] * s_aa_buf[k];
        }

        s_os_prev_in = s_os_cur_in;

        /* 7. Output scaling (dual-mono) */
        float out = acc * 0.2f;
        data[i]     = out;
        data[i + 1] = out;
    }
}
