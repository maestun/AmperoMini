/*
 * Squeezer (internal: Squeezer)
 * Primary slot: FX1[1]     ITCM: 0x00023800  DTCM: 0x20016C00  SDRAM: 0x80780000 (unused)
 *   Entry points: init=0x000243B9  process=0x00024599  Binary size: 8820 bytes
 * Secondary slot: FX2_DRV[17] ITCM: 0x00029C00  DTCM: 0x20019000  SDRAM: 0x803E0000 (unused)
 *   Entry points: init=0x0002A7B9  process=0x0002A999
 *
 * Knobs (7):
 *   [0] Threshold (0..255 -> 0.0..-50.0 dB linear)
 *   [1] Ratio     (0..255 -> 1.0..20.0:1 linear)
 *   [2] Output    (0..255 -> 0.0..1.0 linear gain, slewed +-0.005/block)
 *   [3] Attack    (0..255 -> pow6[knob[3]] * 0.1 + 0.003 s, i.e., 3..103 ms)
 *   [4] Release   (0..255 -> pow3[knob[4]] + 0.01 s, i.e., 10..1010 ms)
 *   [5] Tone      (0..255 -> 0.0..1.0 tilt/shelving biquad)
 *   [6] Blend     (0..255 -> 0.0..1.0 dry/wet mix, slewed +-0.005/block)
 *
 * Topology: Log-domain feed-forward peak compressor (hard knee, decoupled
 * attack/release 1-pole smoother, fixed 7.0x wet makeup gain) -> parallel
 * dry/wet blend -> output level -> tilt/shelving Direct-Form I biquad.
 * Mono-in (L) -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

#define SQUEEZER_D255 0.00392156886f /* PLUGIN+0x2048: 1.0f / 255.0f */

/* Original DTCM (FX1_RAM = 0x20016C00) state layout */
static float s_attack_time;    /* FX1_RAM+0x00: attack time constant (s) */
static float s_alpha_a;        /* FX1_RAM+0x04: expf(-2.1972f / (attack_time * 44100.0f)) */
static float s_release_time;   /* FX1_RAM+0x08: release time constant (s) */
static float s_alpha_r;        /* FX1_RAM+0x0C: expf(-2.1972f / (release_time * 44100.0f)) */
static float s_yL_prev;        /* FX1_RAM+0x10: smoothed gain reduction (dB, <= 0) */

static float s_threshold_cur;  /* FX1_RAM+0x14 */
static float s_threshold_prev; /* FX1_RAM+0x18 */
static float s_ratio_cur;      /* FX1_RAM+0x1C */
static float s_ratio_prev;     /* FX1_RAM+0x20 */
static float s_output_cur;     /* FX1_RAM+0x24 */
static float s_output_prev;    /* FX1_RAM+0x28 */
static float s_attack_cur;     /* FX1_RAM+0x2C */
static float s_attack_prev;    /* FX1_RAM+0x30 */
static float s_release_cur;    /* FX1_RAM+0x34 */
static float s_release_prev;   /* FX1_RAM+0x38 */
static float s_tone_cur;       /* FX1_RAM+0x3C */
static float s_tone_prev;      /* FX1_RAM+0x40 */
static float s_blend_cur;      /* FX1_RAM+0x44 */
static float s_blend_prev;     /* FX1_RAM+0x48 */

static float s_tone_x[3];      /* FX1_RAM+0x4C..0x57: tone biquad input history */
static float s_tone_y[3];      /* FX1_RAM+0x58..0x63: tone biquad output history */
static float s_tone_b[3];      /* FX1_RAM+0x64..0x6F: tone biquad numerator (b0, b1, b2) */
static float s_tone_a[3];      /* FX1_RAM+0x70..0x7B: tone biquad denominator (a0, a1, a2) */

static void squeezer_update_attack(float atk_norm)
{
    s_attack_time = (float)((double)atk_norm * 0.1 + 0.003);
    s_alpha_a     = expf(-2.1972f / (s_attack_time * FS));
}

static void squeezer_update_release(float rel_norm)
{
    s_release_time = (float)((double)rel_norm + 0.01);
    s_alpha_r      = expf(-2.1972f / (s_release_time * FS));
}

/*
 * Tilt/shelving tone biquad coefficients (flat with phase inversion at t = 0.5).
 * Matches Squeezer_init (0x000244D0..0x0002452C) and inline update in Squeezer_process.
 */
static void squeezer_update_tone(float t)
{
    s_tone_b[0] = t + 1.558255f;
    s_tone_b[1] = t * (-2.072145f) - 2.669473f;
    s_tone_b[2] = t * 1.064001f + 1.132718f;

    s_tone_a[0] = t - 2.558255f;
    s_tone_a[1] = 4.741618f - t * 2.072145f;
    s_tone_a[2] = t * 1.064001f - 2.196719f;
}

static float squeezer_slew(float prev, float target, float step)
{
    if (prev != target) {
        if (target > prev) {
            prev += step;
            if (prev > target) {
                prev = target;
            }
        } else {
            prev -= step;
            if (prev < target) {
                prev = target;
            }
        }
    }
    return prev;
}

void Squeezer_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_threshold_prev = (float)knob[0] * SQUEEZER_D255;
    s_ratio_prev     = (float)knob[1] * SQUEEZER_D255;
    s_output_prev    = (float)knob[2] * SQUEEZER_D255;
    s_attack_prev    = pow6[knob[3]];
    s_release_prev   = pow3[knob[4]];
    s_tone_prev      = (float)knob[5] * SQUEEZER_D255;
    s_blend_prev     = (float)knob[6] * SQUEEZER_D255;

    s_yL_prev = 0.0f;
    s_tone_x[0] = 0.0f;
    s_tone_x[1] = 0.0f;
    s_tone_x[2] = 0.0f;
    s_tone_y[0] = 0.0f;
    s_tone_y[1] = 0.0f;
    s_tone_y[2] = 0.0f;

    squeezer_update_attack(s_attack_prev);
    squeezer_update_release(s_release_prev);
    squeezer_update_tone(s_tone_prev);
}

void Squeezer_process(float *data,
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

    s_threshold_cur  = (float)knob[0] * SQUEEZER_D255;
    s_ratio_cur      = (float)knob[1] * SQUEEZER_D255;
    s_output_cur     = (float)knob[2] * SQUEEZER_D255;
    s_attack_cur     = pow6[knob[3]];
    s_release_cur    = pow3[knob[4]];
    s_tone_cur       = (float)knob[5] * SQUEEZER_D255;
    s_blend_cur      = (float)knob[6] * SQUEEZER_D255;

    s_threshold_prev = s_threshold_cur;
    s_ratio_prev     = s_ratio_cur;
    s_output_prev    = squeezer_slew(s_output_prev, s_output_cur, 0.005f);
    s_blend_prev     = squeezer_slew(s_blend_prev, s_blend_cur, 0.005f);

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        float ratio        = 1.0f + s_ratio_prev * 19.0f;
        float threshold_db = s_threshold_prev * (-50.0f);

        if (*moduleSwitch == 0) {
            continue;
        }

        float x_in = data[i];

        if (s_attack_prev != s_attack_cur) {
            s_attack_prev = s_attack_cur;
            squeezer_update_attack(s_attack_cur);
        }

        if (s_release_prev != s_release_cur) {
            s_release_prev = s_release_cur;
            squeezer_update_release(s_release_cur);
        }

        if (s_tone_prev != s_tone_cur) {
            s_tone_prev = s_tone_cur;
            squeezer_update_tone(s_tone_cur);
        }

        /* Log-domain hard-knee gain computer */
        float x_g = 20.0f * log10f(fabsf(x_in));
        float y_g;
        if (x_g < threshold_db) {
            y_g = x_g;
        } else {
            y_g = threshold_db + (x_g - threshold_db) / ratio;
        }

        /* Smooth branching peak detector (negative dB gain reduction) */
        float x_L = y_g - x_g;
        float y_L = s_yL_prev;
        if (x_L <= s_yL_prev) {
            y_L = s_alpha_a * s_yL_prev + (1.0f - s_alpha_a) * x_L;
        } else if (x_L > s_yL_prev) {
            y_L = s_alpha_r * s_yL_prev + (1.0f - s_alpha_r) * x_L;
        }
        s_yL_prev = y_L;

        float gain = powf(10.0f, y_L / 20.0f);

        /* Wet path has fixed 7.0x (+16.9 dB) makeup gain, blended with dry */
        float wet = x_in * gain * 7.0f;
        float mix = ((1.0f - s_blend_prev) * x_in + s_blend_prev * wet) * s_output_prev;

        /* Unnormalized Direct-Form I tone biquad */
        s_tone_x[0] = mix;
        float y = (s_tone_x[0] * s_tone_b[0] +
                   s_tone_x[1] * s_tone_b[1] +
                   s_tone_x[2] * s_tone_b[2] -
                   s_tone_y[1] * s_tone_a[1] -
                   s_tone_y[2] * s_tone_a[2]) / s_tone_a[0];
        s_tone_y[0] = y;

        s_tone_x[2] = s_tone_x[1];
        s_tone_x[1] = s_tone_x[0];
        s_tone_y[2] = s_tone_y[1];
        s_tone_y[1] = s_tone_y[0];

        data[i]     = y;
        data[i + 1] = y;
    }
}
