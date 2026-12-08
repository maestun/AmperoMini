/*
 * Decompiled Ampero Mini DSP Effect: Ring Mod (internal: RingMod)
 * Primary slot: FX3_MOD[27] (4084 bytes)  |  Also in: FX1[19], FX2_DRV[35]
 * ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: unused
 * Entry points: Ring_Mod_init @ 0x00040831, Ring_Mod_process @ 0x000408C9
 *
 * Architecture:
 *   Sine-carrier ring modulator with phase-continuous frequency sweeping,
 *   1-pole Tone low-pass filter, and slewed wet/dry Mix:
 *     - Carrier frequency: fc = 100 + 2000 * B25[Freq]^3 + (B25[Fine] - 0.5) * 50 Hz
 *     - Phase-continuous cosine oscillator: cosf(2 * pi * fc_norm * phase)
 *     - Amplitude modulation: mod = data[i] * carrier
 *     - 1st-order IIR Tone LPF: y[n] = tone * mod + (1 - tone) * y[n-1]
 *     - Sample-slewed Mix (0.0005f/sample) using B25[Mix]
 *     - Dual-mono output to data[i] and data[i + 1]
 */

#include "../decompiled_effect_common.h"

/* PLUGIN+0xB7C: 256-entry Tone coefficient lookup table (0.1f .. 1.0f) */
static const float kRingModToneTable[256] = {
    0.1f, 0.1f, 0.1f, 0.103586f, 0.107171f, 0.110757f, 0.114343f, 0.117928f,
    0.121514f, 0.1251f, 0.128685f, 0.13227101f, 0.135857f, 0.139442f, 0.14302801f, 0.146614f,
    0.150199f, 0.15378501f, 0.157371f, 0.160956f, 0.164542f, 0.168127f, 0.17171299f, 0.175299f,
    0.178884f, 0.18246999f, 0.186056f, 0.189641f, 0.19322699f, 0.196813f, 0.200398f, 0.20398401f,
    0.20757f, 0.211155f, 0.21474101f, 0.218327f, 0.221912f, 0.22549801f, 0.229084f, 0.232669f,
    0.23625501f, 0.239841f, 0.243426f, 0.247012f, 0.25059801f, 0.25418299f, 0.25776899f, 0.26135501f,
    0.26493999f, 0.26852599f, 0.27211201f, 0.27569699f, 0.27928299f, 0.28286901f, 0.28645399f, 0.29003999f,
    0.293625f, 0.29721099f, 0.30079699f, 0.304382f, 0.30796799f, 0.31155401f, 0.315139f, 0.31872499f,
    0.32231101f, 0.32589599f, 0.32948199f, 0.33306801f, 0.33665299f, 0.34023899f, 0.34382501f, 0.34740999f,
    0.35099599f, 0.35458201f, 0.35816699f, 0.36175299f, 0.36533901f, 0.36892399f, 0.37250999f, 0.37609601f,
    0.37968099f, 0.38326699f, 0.38685301f, 0.39043799f, 0.39402401f, 0.39761001f, 0.40119499f, 0.40478101f,
    0.40836701f, 0.41195199f, 0.41553801f, 0.41912401f, 0.42270899f, 0.42629501f, 0.42987999f, 0.43346599f,
    0.43705201f, 0.44063699f, 0.44422299f, 0.44780901f, 0.45139399f, 0.45497999f, 0.45856601f, 0.46215099f,
    0.46573699f, 0.46932301f, 0.47290799f, 0.47649401f, 0.48008001f, 0.48366499f, 0.48725101f, 0.49083701f,
    0.49442199f, 0.49800801f, 0.50159401f, 0.50517899f, 0.50876498f, 0.51235098f, 0.51593602f, 0.51952201f,
    0.52310801f, 0.52669299f, 0.53027898f, 0.53386497f, 0.53745002f, 0.54103601f, 0.544622f, 0.54820698f,
    0.55179298f, 0.55537802f, 0.55896401f, 0.56255001f, 0.56613499f, 0.56972098f, 0.57330698f, 0.57689202f,
    0.58047801f, 0.58406401f, 0.58764899f, 0.59123498f, 0.59482098f, 0.59840602f, 0.60199201f, 0.60557801f,
    0.60916299f, 0.61274898f, 0.61633497f, 0.61992002f, 0.62350601f, 0.627092f, 0.63067698f, 0.63426298f,
    0.63784897f, 0.64143401f, 0.64502001f, 0.648606f, 0.65219098f, 0.65577698f, 0.65936297f, 0.66294801f,
    0.66653401f, 0.67012f, 0.67370498f, 0.67729098f, 0.68087602f, 0.68446201f, 0.68804801f, 0.69163299f,
    0.69521898f, 0.69880497f, 0.70239002f, 0.70597601f, 0.709562f, 0.71314698f, 0.71673298f, 0.72031897f,
    0.72390401f, 0.72749001f, 0.731076f, 0.73466098f, 0.73824698f, 0.74183297f, 0.74541801f, 0.74900401f,
    0.75259f, 0.75617498f, 0.75976098f, 0.76334703f, 0.76693201f, 0.770518f, 0.774104f, 0.77768898f,
    0.78127497f, 0.78486103f, 0.78844601f, 0.792032f, 0.795618f, 0.79920298f, 0.80278897f, 0.80637503f,
    0.80996001f, 0.813546f, 0.81713098f, 0.82071698f, 0.82430297f, 0.82788801f, 0.83147401f, 0.83506f,
    0.83864498f, 0.84223098f, 0.84581703f, 0.84940201f, 0.852988f, 0.856574f, 0.86015898f, 0.86374497f,
    0.86733103f, 0.87091601f, 0.874502f, 0.878088f, 0.88167298f, 0.88525897f, 0.88884503f, 0.89243001f,
    0.896016f, 0.899602f, 0.90318698f, 0.90677297f, 0.91035903f, 0.91394401f, 0.91753f, 0.92111599f,
    0.92470098f, 0.92828703f, 0.93187302f, 0.935458f, 0.939044f, 0.94262898f, 0.94621497f, 0.94980103f,
    0.95338601f, 0.956972f, 0.960558f, 0.96414298f, 0.96772897f, 0.97131503f, 0.97490001f, 0.978486f,
    0.982072f, 0.98565698f, 0.98924297f, 0.99282902f, 0.99641401f, 1.0f, 1.0f, 1.0f
};

/* ============================================================================
 * DTCM State (Original hardware base: FX3_MOD_RAM = 0x2001E000, 56 bytes)
 * ============================================================================ */

static uint8_t s_freq_changed;   /* FX3_MOD_RAM+0x000: Pending phase rescaling flag */
static float s_phase;            /* FX3_MOD_RAM+0x004: Carrier sample phase counter [0, 1/fc_norm) */
static float s_lpf_a1;           /* FX3_MOD_RAM+0x008: 1st-order Tone LPF feedback coeff (tone - 1.0f) */
static float s_mix_cur;          /* FX3_MOD_RAM+0x00C: Sample-slewed Mix amount */
static float s_freq_init;        /* FX3_MOD_RAM+0x010: Initial Freq B25 value */
static float s_freq_val;         /* FX3_MOD_RAM+0x014: Active Freq B25 value */
static float s_fc_prev;          /* FX3_MOD_RAM+0x018: Previous normalized carrier frequency (Hz / Fs) */
static float s_fc_cur;           /* FX3_MOD_RAM+0x01C: Current normalized carrier frequency (Hz / Fs) */
static float s_lpf_y[2];         /* FX3_MOD_RAM+0x020..0x024: Tone LPF output history y[0..1] */
static float s_lpf_x[2];         /* FX3_MOD_RAM+0x028..0x02C: Tone LPF input history x[0..1] */
static float s_lpf_b[2];         /* FX3_MOD_RAM+0x030..0x034: Tone LPF feedforward coeffs b[0..1] */

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Ring_Mod_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mix_cur = B25[knob[0]];
    float f = B25[knob[1]];
    s_freq_init = f;

    s_lpf_y[0] = 0.0f;
    s_lpf_y[1] = 0.0f;
    s_lpf_x[0] = 0.0f;
    s_lpf_x[1] = 0.0f;

    s_freq_changed = 0;
    s_phase = 0.0f;

    float fc_hz = 100.0f + (2000.0f * f) * f * f + (f - 0.5f) * 50.0f;
    s_fc_prev = fc_hz / 44100.0f;
}

void Ring_Mod_process(float *data,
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

    float mix_target = B25[knob[0]];
    s_freq_val = B25[knob[1]];
    float fine = B25[knob[2]] - 0.5f;
    float tone = kRingModToneTable[knob[3]];

    float a1 = tone - 1.0f;

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float in_l = data[i];

        float f = s_freq_val;
        float fc_hz = 100.0f + (2000.0f * f) * f * f + fine * 50.0f;
        float fc_norm = fc_hz / 44100.0f;
        s_fc_cur = fc_norm;

        /* Maintain continuous carrier phase across frequency changes */
        if (s_fc_prev != fc_norm) {
            s_freq_changed = 1;
        }
        if (s_fc_prev != fc_norm || s_freq_changed == 1) {
            s_phase *= (s_fc_prev / fc_norm);
            s_fc_prev = fc_norm;
            s_freq_changed = 0;
        }

        /* Carrier oscillator & ring modulation */
        float carrier = cosf(fc_norm * 6.283185f * s_phase);
        s_phase += 1.0f;
        float period = 1.0f / fc_norm;
        if (s_phase > period) {
            s_phase -= period;
        }

        float mod = in_l * carrier;

        /* 1-pole Tone low-pass filter */
        s_lpf_b[0] = tone;
        s_lpf_b[1] = 0.0f;
        s_lpf_a1 = a1;
        s_lpf_x[0] = mod;
        float y = tone * mod + 0.0f * s_lpf_x[1] - a1 * s_lpf_y[1];
        s_lpf_y[0] = y;
        s_lpf_x[1] = mod;
        s_lpf_y[1] = y;

        /* Slew Mix parameter by +-0.0005f per sample */
        float mix = s_mix_cur;
        if (mix != mix_target) {
            if (mix < mix_target) {
                mix += 0.0005f;
                if (mix > mix_target) {
                    mix = mix_target;
                }
            } else {
                mix -= 0.0005f;
                if (mix < mix_target) {
                    mix = mix_target;
                }
            }
        }
        s_mix_cur = mix;

        float out = y * mix + (1.0f - mix) * in_l;
        data[i] = out;
        data[i + 1] = out;
    }
}
