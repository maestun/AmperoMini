/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Toucher (internal: Toucher)
 * Primary slot: FX3_MOD[19] (size 4636B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x000409F9 | process: 0x00040AB1
 * Alternate slots:
 *   FX1[8]      (ITCM=0x00023800, DTCM=0x20016C00, SDRAM=0x80780000, init=0x00023DF9, proc=0x00023EB1, 4636B)
 *   FX2_DRV[24] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A1F9, proc=0x0002A2B1, 4636B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constant (PLUGIN+0x11B8 = 0x3B808081 = 1.0f / 255.0f) */
static const float kInv255 = 0.003921569f;

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000):
 *   +0x00 s_env        (envelope follower state)
 *   +0x04 s_sens       (knob[0] / 255.0f, sensitivity)
 *   +0x08 s_range      (knob[1] / 255.0f, upper frequency range)
 *   +0x0C s_q          (knob[2] / 255.0f, resonance)
 *   +0x10 s_mix        (knob[3] / 255.0f, wet/dry mix)
 *   +0x14 s_mode       ((float)knob[4], 0 = Guitar 250 Hz base, 1 = Bass 100 Hz base)
 *   +0x18 s_unused[6]  (cleared in init, unused)
 *   +0x30 s_bpfB[3]    (dynamic resonant BPF feedforward coeffs)
 *   +0x3C s_bpfA[3]    (dynamic resonant BPF feedback coeffs, a0 unnormalized)
 *   +0x48 s_bpfX[3]    (BPF input delay line: x[n], x[n-1], x[n-2])
 *   +0x54 s_bpfY[3]    (BPF output delay line: y[n], y[n-1], y[n-2])
 */
static float s_env;
static float s_sens;
static float s_range;
static float s_q;
static float s_mix;
static float s_mode;
static float s_unused[6];
static float s_bpfB[3];
static float s_bpfA[3];
static float s_bpfX[3];
static float s_bpfY[3];

static float toucher_env_taper(float env)
{
    if (env < 0.5f) {
        return env * 0.2f;
    }
    return (float)((double)env * (double)1.8f - (double)0.8f);
}

static float toucher_biquad_step(float in,
                                 const float b[3],
                                 const float a[3],
                                 float x[3],
                                 float y[3])
{
    x[0] = in;
    float acc = x[0] * b[0]
              + x[1] * b[1]
              + x[2] * b[2]
              - y[1] * a[1]
              - y[2] * a[2];
    y[0] = acc / a[0];

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];

    return y[0];
}

void Toucher_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_sens  = (float)knob[0] * kInv255;
    s_range = (float)knob[1] * kInv255;
    s_q     = (float)knob[2] * kInv255;
    s_mix   = (float)knob[3] * kInv255;
    s_mode  = (float)knob[4];

    s_env = 0.0f;

    for (int i = 0; i < 6; i++) {
        s_unused[i] = 0.0f;
    }
    for (int i = 0; i < 3; i++) {
        s_bpfX[i] = 0.0f;
        s_bpfY[i] = 0.0f;
    }
}

void Toucher_process(float *data,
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

    s_sens  = (float)knob[0] * kInv255;
    s_range = (float)knob[1] * kInv255;
    s_q     = (float)knob[2] * kInv255;
    s_mix   = (float)knob[3] * kInv255;
    s_mode  = (float)knob[4];

    if ((int16_t)frameSize <= 0) {
        return;
    }

    const float kEnvStep = 0.0002267574f; /* 1.0f / 4410.0f */
    const float kPeakGain = 7.0795f;      /* +17 dB */

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float inL = data[i];

        /* Linear-slew envelope follower */
        float targetEnv = fabsf(inL) * 80.0f * s_sens;
        if (targetEnv > s_env) {
            s_env += kEnvStep;
            if (s_env > targetEnv) {
                s_env = targetEnv;
            }
        } else {
            s_env -= kEnvStep;
            if (s_env < targetEnv) {
                s_env = targetEnv;
            }
        }

        float envClamped = s_env;
        if (envClamped > 1.0f) {
            envClamped = 1.0f;
        } else if (envClamped < 0.0f) {
            envClamped = 0.0f;
        }

        float sweep = toucher_env_taper(envClamped);

        float fMin;
        float fMax;
        if (s_mode == 1.0f) {
            fMin = 100.0f;
            fMax = (float)(((double)s_range - 0.5) * 1000.0 + 1000.0);
        } else {
            fMin = 250.0f;
            fMax = (float)(((double)s_range - 0.5) * 1000.0 + 2100.0);
        }

        float fc   = fMin + (fMax - fMin) * sweep;
        float qMax = 1.0f + s_q * 9.0f;
        float qMin = (float)((double)(qMax - 1.0f) * 0.2 + 1.0);
        float q    = qMin + (qMax - qMin) * (1.0f - sweep);

        float w0    = (fc / 44100.0f) * 6.283185f;
        float alpha = sinf(w0) / (q * 2.0f);

        s_bpfB[0] = alpha * kPeakGain;
        s_bpfB[1] = 0.0f;
        s_bpfB[2] = -alpha * kPeakGain;
        s_bpfA[0] = alpha + 1.0f;
        s_bpfA[1] = cosf(w0) * -2.0f;
        s_bpfA[2] = 1.0f - alpha;

        float wet = toucher_biquad_step(inL, s_bpfB, s_bpfA, s_bpfX, s_bpfY);

        float mix = s_mix;
        float out = (float)(0.5 * ((double)(wet * mix) + (double)inL * 0.5 * (double)(1.0f - mix)));

        data[i]     = out;
        data[i + 1] = out;
    }
}
