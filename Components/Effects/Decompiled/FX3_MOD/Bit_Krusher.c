/*
 * Decompiled Ampero Mini DSP Effect: Bit Krusher (internal: BitKrusher)
 * Primary slot: FX3_MOD[26] (7740 bytes)  |  Also in: FX1[18], FX2_DRV[34]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: unused
 * Entry points: Bit_Krusher_init @ 0x00041085, Bit_Krusher_process @ 0x000412B1
 *
 * Architecture:
 *   Lo-fi sample-rate reducer + bit-depth quantizer + post-EQ + quadratic Mix:
 *     - Sample-rate reducer (Krush): integer period 2..230 samples via pow3[Krush]*0.9,
 *       slewed by +-1 sample/tick with fractional-boundary linear interpolation
 *     - Bit-depth quantizer (Bit): 16 down to 4 bits (rounded integer bit depth,
 *       symmetric magnitude quantization over (2^bits - 1) steps)
 *     - Post-quantization 2nd-order Butterworth Hi-Cut LPF (500..5000 Hz)
 *     - Post-quantization 2nd-order Butterworth Lo-Cut HPF (200..500 Hz)
 *     - Quadratic dry/wet crossfade Mix (0..0.5: 100% dry + (2*mix)^2 wet;
 *       0.5..1.0: 100% wet + (2*(1-mix))^2 dry)
 *     - Dual-mono output to data[i] and data[i + 1]
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0x1C78: 1.0f / 255.0f */
static const float kBitKrusherInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: FX3_MOD_RAM = 0x2001E000, 148 bytes)
 * ============================================================================ */

static float s_hold_cnt;         /* FX3_MOD_RAM+0x000: Sample-and-hold fractional counter */
static float s_held_sample;      /* FX3_MOD_RAM+0x004: Sample-and-hold held value */
static float s_krush_cur;        /* FX3_MOD_RAM+0x008: Slewed downsample period (2..230) */
static float s_mix_knob;         /* FX3_MOD_RAM+0x00C: Active Mix knob [0..1] */
static float s_mix_cur;          /* FX3_MOD_RAM+0x010: Active Mix level [0..1] */
static float s_krush_pow;        /* FX3_MOD_RAM+0x014: pow3[Krush] * 0.9f */
static float s_krush_pow_init;   /* FX3_MOD_RAM+0x018: Initial pow3[Krush] * 0.9f */
static float s_bit_knob;         /* FX3_MOD_RAM+0x01C: Active Bit knob (1.0 - 0.8 * knob[2]/255) */
static float s_bit_cur;          /* FX3_MOD_RAM+0x020: Bit depth control [0.2..1.0] */
static float s_hicut_target;     /* FX3_MOD_RAM+0x024: Target Hi-Cut norm (1.0 - knob[3]/255) */
static float s_hicut_cur;        /* FX3_MOD_RAM+0x028: Cached Hi-Cut norm for lazy biquad update */
static float s_locut_target;     /* FX3_MOD_RAM+0x02C: Target Lo-Cut norm (knob[4]/255) */
static float s_locut_cur;        /* FX3_MOD_RAM+0x030: Cached Lo-Cut norm for lazy biquad update */

static float s_lpf_b[3];         /* FX3_MOD_RAM+0x034..0x03C: Hi-Cut LPF b0..b2 */
static float s_lpf_a[3];         /* FX3_MOD_RAM+0x040..0x048: Hi-Cut LPF a0..a2 */
static float s_lpf_x[3];         /* FX3_MOD_RAM+0x04C..0x054: Hi-Cut LPF x[0..2] */
static float s_lpf_y[3];         /* FX3_MOD_RAM+0x058..0x060: Hi-Cut LPF y[0..2] */

static float s_hpf_b[3];         /* FX3_MOD_RAM+0x064..0x06C: Lo-Cut HPF b0..b2 */
static float s_hpf_a[3];         /* FX3_MOD_RAM+0x070..0x078: Lo-Cut HPF a0..a2 */
static float s_hpf_x[3];         /* FX3_MOD_RAM+0x07C..0x084: Lo-Cut HPF x[0..2] */
static float s_hpf_y[3];         /* FX3_MOD_RAM+0x088..0x090: Lo-Cut HPF y[0..2] */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static void bit_krusher_update_lpf(float hicut_norm)
{
    float fc = 500.0f + hicut_norm * 4500.0f;
    float w0 = (fc / 44100.0f) * 6.283185f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);

    s_lpf_b[0] = (1.0f - cos_w0) * 0.5f;
    s_lpf_b[1] = 1.0f - cos_w0;
    s_lpf_b[2] = s_lpf_b[0];
    s_lpf_a[0] = alpha + 1.0f;
    s_lpf_a[1] = cos_w0 * -2.0f;
    s_lpf_a[2] = 1.0f - alpha;
}

static void bit_krusher_update_hpf(float locut_norm)
{
    float fc = 200.0f + locut_norm * 300.0f;
    float w0 = (fc / 44100.0f) * 6.283185f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);

    s_hpf_b[0] = (cos_w0 + 1.0f) * 0.5f;
    s_hpf_b[1] = -1.0f - cos_w0;
    s_hpf_b[2] = s_hpf_b[0];
    s_hpf_a[0] = alpha + 1.0f;
    s_hpf_a[1] = cos_w0 * -2.0f;
    s_hpf_a[2] = 1.0f - alpha;
}

static float bit_krusher_biquad(float x,
                                const float b[3],
                                const float a[3],
                                float x_hist[3],
                                float y_hist[3])
{
    x_hist[0] = x;
    float num = b[0] * x
              + b[1] * x_hist[1]
              + b[2] * x_hist[2]
              - a[1] * y_hist[1]
              - a[2] * y_hist[2];
    float y = num / a[0];
    y_hist[0] = y;

    x_hist[2] = x_hist[1];
    x_hist[1] = x;
    y_hist[2] = y_hist[1];
    y_hist[1] = y;
    return y;
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Bit_Krusher_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mix_cur = (float)knob[0] * kBitKrusherInv255;

    float krush = pow3[knob[1]] * 0.9f;
    s_krush_pow_init = krush;
    int32_t krush_int = (int32_t)(2.0f + krush * 254.0f);
    s_krush_cur = (float)krush_int;

    s_bit_cur = 1.0f - ((float)knob[2] * kBitKrusherInv255) * 0.8f;
    float hicut = 1.0f - (float)knob[3] * kBitKrusherInv255;
    s_hicut_cur = hicut;
    float locut = (float)knob[4] * kBitKrusherInv255;
    s_locut_cur = locut;

    s_hold_cnt = 0.0f;
    s_held_sample = 0.0f;

    for (int i = 0; i < 3; i++) {
        s_lpf_x[i] = 0.0f;
        s_lpf_y[i] = 0.0f;
        s_hpf_x[i] = 0.0f;
        s_hpf_y[i] = 0.0f;
    }

    bit_krusher_update_lpf(hicut);
    bit_krusher_update_hpf(locut);
}

void Bit_Krusher_process(float *data,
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

    float mix = (float)knob[0] * kBitKrusherInv255;
    s_mix_knob = mix;
    s_mix_cur = mix;

    float krush = pow3[knob[1]] * 0.9f;
    s_krush_pow = krush;
    s_krush_pow_init = krush;
    float krush_target = (float)(int32_t)(2.0f + krush * 254.0f);

    float bit_val = 1.0f - ((float)knob[2] * kBitKrusherInv255) * 0.8f;
    s_bit_knob = bit_val;
    s_bit_cur = bit_val;

    s_hicut_target = 1.0f - (float)knob[3] * kBitKrusherInv255;
    s_locut_target = (float)knob[4] * kBitKrusherInv255;

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float in_l = data[i];

        /* Lazy Hi-Cut LPF & Lo-Cut HPF coefficient updates */
        if (s_hicut_cur != s_hicut_target) {
            s_hicut_cur = s_hicut_target;
            bit_krusher_update_lpf(s_hicut_target);
        }
        if (s_locut_cur != s_locut_target) {
            s_locut_cur = s_locut_target;
            bit_krusher_update_hpf(s_locut_target);
        }

        /* Slew sample-rate hold period by +-1.0f per sample */
        float kc = s_krush_cur;
        if (kc != krush_target) {
            if (kc < krush_target) {
                kc += 1.0f;
                if (kc > krush_target) {
                    kc = krush_target;
                }
            } else {
                kc -= 1.0f;
                if (kc < krush_target) {
                    kc = krush_target;
                }
            }
        }
        s_krush_cur = kc;

        /* Fractional-boundary sample-and-hold */
        float cnt = s_hold_cnt;
        float diff = cnt - kc;
        float held;
        if (diff < 0.0f) {
            held = s_held_sample;
        } else {
            held = (1.0f - diff) * in_l + s_held_sample * diff;
            s_held_sample = held;
            cnt = diff;
        }
        s_hold_cnt = cnt + 1.0f;

        /* Bit-depth quantization (4..16 bits) */
        int32_t bits = (int32_t)((double)(1.0f + s_bit_cur * 15.0f) + 0.5);
        int32_t levels = (int32_t)(powf(2.0f, (float)bits) - 1.0f);
        uint32_t q_step = (uint32_t)(int32_t)((double)(fabsf(held) * (float)levels) + 0.5);
        float quant = ((float)q_step / (float)levels) * (held >= 0.0f ? 1.0f : -1.0f);

        /* Post-quantization Hi-Cut LPF & Lo-Cut HPF */
        float y_lpf = bit_krusher_biquad(quant, s_lpf_b, s_lpf_a, s_lpf_x, s_lpf_y);
        float y_hpf = bit_krusher_biquad(y_lpf, s_hpf_b, s_hpf_a, s_hpf_x, s_hpf_y);

        /* Quadratic dry/wet crossfade Mix */
        float m = s_mix_cur;
        float out;
        if (m < 0.5f) {
            out = in_l + y_hpf * (m * m * 4.0f);
        } else {
            float inv = 1.0f - m;
            out = y_hpf + in_l * (inv * inv * 4.0f);
        }

        data[i] = out;
        data[i + 1] = out;
    }
}
