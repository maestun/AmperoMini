/*
 * Decompiled Ampero Mini DSP Effect: Path Filter (internal: PathFilter)
 * Primary slot: FX3_MOD[25] (4056 bytes)  |  Also in: FX1[17], FX2_DRV[33]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: unused
 * Entry points: Path_Filter_init @ 0x000409F9, Path_Filter_process @ 0x00040B41
 *
 * Architecture:
 *   4-step sequenced resonant bandpass filter with 100 Hz input high-pass:
 *     - Fixed 2nd-order Butterworth 100 Hz HPF (Q = 0.707) on mono input (data[i])
 *     - Rate generator supporting free-running (0.1..10.0 Hz via pow3[Rate]) or
 *       Tap Tempo Sync (11 beat subdivisions from 0.25x to 4x) with linear rate smoothing
 *     - 4-step pattern sequencer cycling through Step 1..4 [0..1]
 *     - Dynamic 2nd-order resonant BPF:
 *         fc = 420 + 1680 * step_val (420..2100 Hz),
 *         Q  = 2 + 4 * (1 - step_val) (6.0..2.0),
 *         passband gain = 7.0795x (+17.0 dB)
 *     - Dual-mono output to data[i] and data[i + 1]
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0xF5C: 1.0f / 255.0f */
static const float kPathFilterInv255 = 0.003921568859368563f;

/* ============================================================================
 * DTCM State (Original hardware base: FX3_MOD_RAM = 0x2001E000, 144 bytes)
 * ============================================================================ */

static float s_step_phase;       /* FX3_MOD_RAM+0x000: Sequencer sample counter */
static float s_rate_target;      /* FX3_MOD_RAM+0x004: Target step cycle frequency (cycles/sample) */
static float s_rate_cur;         /* FX3_MOD_RAM+0x008: Smoothed step cycle frequency (cycles/sample) */
static float s_step[4];          /* FX3_MOD_RAM+0x00C..0x018: Step 1..4 normalized levels [0..1] */
static float s_rate_knob;        /* FX3_MOD_RAM+0x01C: Active Rate knob raw value */
static float s_rate_init;        /* FX3_MOD_RAM+0x020: Initial Rate knob raw value */
static float s_sync_knob;        /* FX3_MOD_RAM+0x024: Active Sync knob raw value */
static float s_sync_init;        /* FX3_MOD_RAM+0x028: Initial Sync knob raw value */

static float s_hpf_b[3];         /* FX3_MOD_RAM+0x02C..0x034: 100 Hz HPF b0..b2 */
static float s_hpf_a[3];         /* FX3_MOD_RAM+0x038..0x040: 100 Hz HPF a0..a2 */
static float s_hpf_x[3];         /* FX3_MOD_RAM+0x044..0x04C: 100 Hz HPF x[0..2] */
static float s_hpf_y[3];         /* FX3_MOD_RAM+0x050..0x058: 100 Hz HPF y[0..2] */

static float s_bpf_b[3];         /* FX3_MOD_RAM+0x05C..0x064: Dynamic BPF b0..b2 */
static float s_bpf_a[3];         /* FX3_MOD_RAM+0x068..0x070: Dynamic BPF a0..a2 */
static float s_bpf_x[3];         /* FX3_MOD_RAM+0x074..0x07C: Dynamic BPF x[0..2] */
static float s_bpf_y[3];         /* FX3_MOD_RAM+0x080..0x088: Dynamic BPF y[0..2] */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float path_filter_biquad(float x,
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

static float path_filter_sync_mult(int32_t idx)
{
    switch (idx) {
    case 0:  return 4.0f;
    case 1:  return 2.0f;
    case 2:  return 3.0f;
    case 3:  return 1.33333325f;
    case 4:  return 1.0f;
    case 5:  return 1.5f;
    case 6:  return 0.66666669f;
    case 7:  return 0.5f;
    case 8:  return 0.75f;
    case 9:  return 0.33333331f;
    case 10: return 0.25f;
    default: return 1.0f;
    }
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Path_Filter_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_step[0] = (float)knob[0] * kPathFilterInv255;
    s_step[1] = (float)knob[1] * kPathFilterInv255;
    s_step[2] = (float)knob[2] * kPathFilterInv255;
    s_step[3] = (float)knob[3] * kPathFilterInv255;
    s_rate_init = (float)knob[4];
    s_sync_init = (float)knob[5];

    s_step_phase = 0.0f;
    s_rate_cur = 0.0f;

    for (int i = 0; i < 3; i++) {
        s_hpf_x[i] = 0.0f;
        s_hpf_y[i] = 0.0f;
        s_bpf_x[i] = 0.0f;
        s_bpf_y[i] = 0.0f;
    }

    /* Fixed 100 Hz 2nd-order Butterworth HPF (w0 = 2*pi*100 / 44100 = 0.01424759) */
    const float w0 = 0.01424759f;
    float alpha = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);

    s_hpf_b[0] = (cos_w0 + 1.0f) * 0.5f;
    s_hpf_b[1] = -1.0f - cos_w0;
    s_hpf_b[2] = s_hpf_b[0];
    s_hpf_a[0] = 1.0f + alpha;
    s_hpf_a[1] = -2.0f * cos_w0;
    s_hpf_a[2] = 1.0f - alpha;
}

void Path_Filter_process(float *data,
                         uint16_t frameSize,
                         uint16_t *knob,
                         uchar *bypassType,
                         uchar *moduleSwitch,
                         uint16_t *tapTempo,
                         uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_step[0] = (float)knob[0] * kPathFilterInv255;
    s_step[1] = (float)knob[1] * kPathFilterInv255;
    s_step[2] = (float)knob[2] * kPathFilterInv255;
    s_step[3] = (float)knob[3] * kPathFilterInv255;
    s_rate_knob = (float)knob[4];
    s_sync_knob = (float)knob[5];

    int32_t rate_idx = (int32_t)s_rate_knob;
    int32_t sync_on = (int32_t)s_sync_knob;
    uint16_t tap_ms = tapTempo[0];

    float target_rate;
    if (sync_on == 1) {
        float mult = path_filter_sync_mult(rate_idx);
        target_rate = 1.0f / ((float)tap_ms * 44.1f * mult);
    } else {
        target_rate = 2.2676e-06f + pow3[rate_idx] * 0.0002244924f;
    }

    s_rate_target = target_rate;
    float rate_step = (target_rate - s_rate_cur) * 0.00022676f;

    float step_val = 0.0f;

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float in_l = data[i];

        s_rate_cur += rate_step;

        /* 100 Hz input HPF */
        float y_hpf = path_filter_biquad(in_l, s_hpf_b, s_hpf_a, s_hpf_x, s_hpf_y);

        /* 4-step pattern sequencer */
        float step_len = (1.0f / s_rate_cur) * 0.25f;
        float ph = s_step_phase;

        if (ph >= 0.0f && ph <= step_len) {
            step_val = s_step[0];
        } else if (ph > step_len && ph <= step_len * 2.0f) {
            step_val = s_step[1];
        } else if (ph > step_len * 2.0f && ph <= step_len * 3.0f) {
            step_val = s_step[2];
        } else if (ph > step_len * 3.0f && ph <= step_len * 4.0f) {
            step_val = s_step[3];
        }

        float period_len = step_len * 4.0f;
        ph += 1.0f;
        s_step_phase = ph;
        if (ph >= period_len) {
            s_step_phase = 0.0f;
        }

        /* Resonant BPF (fc = 420..2100 Hz, Q = 6..2, +17 dB passband gain) */
        float fc = 420.0f + 1680.0f * step_val;
        float w0 = (fc / 44100.0f) * 6.283185f;
        float q = 2.0f + 4.0f * (1.0f - step_val);
        float alpha = sinf(w0) / (q * 2.0f);

        s_bpf_b[0] = alpha * 7.0795f;
        s_bpf_b[1] = 0.0f;
        s_bpf_b[2] = -alpha * 7.0795f;
        s_bpf_a[0] = alpha + 1.0f;
        s_bpf_a[1] = cosf(w0) * -2.0f;
        s_bpf_a[2] = 1.0f - alpha;

        float out = path_filter_biquad(y_hpf, s_bpf_b, s_bpf_a, s_bpf_x, s_bpf_y);
        data[i] = out;
        data[i + 1] = out;
    }
}
