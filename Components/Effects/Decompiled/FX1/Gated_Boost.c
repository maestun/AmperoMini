/*
 * Decompiled Ampero Mini DSP Effect: Gated Boost (internal: GatedBoost)
 * Primary slot: FX1[52] (also FX2_DRV[52])
 * ITCM base: 0x00023800  init: 0x000244C1  process: 0x00024655  size: 5416 B
 * DTCM base: 0x20016C00 (FX1_RAM)  SDRAM: unused
 *
 * Knobs:
 *   knob[0] = Boost   (0..255 -> 0.0..1.0; +0..+20 dB broadband + +0..+4 dB @ 2 kHz high shelf)
 *   knob[1] = Gate    (0..255 -> 0.0..1.0; noise gate threshold -105.23 dB .. -5.23 dB)
 *   knob[2] = Low Cut (0..255 -> 0.0..1.0; 2nd-order Butterworth HPF 100 Hz .. 300 Hz)
 */

#include "../decompiled_effect_common.h"

/*
 * DTCM state layout (originally FX1_RAM @ 0x20016C00, 152 bytes / 38 floats):
 *   +0x00: s_gateThreshLin     +0x04: s_gateThreshDb
 *   +0x08: s_gateAttackCoeff   +0x0C: s_gateReleaseCoeff
 *   +0x10: s_gateHoldSamples   +0x14: s_gateHoldCounter
 *   +0x18: s_gateEnvPrev       +0x1C: s_gateTargetGain
 *   +0x20: s_gateEnvCurr       +0x24: s_boostOutGain
 *   +0x28: s_boostTarget       +0x2C: s_boostCur
 *   +0x30: s_lowCutTarget      +0x34: s_lowCutCur
 *   +0x38: s_gateTarget        +0x3C: s_gateCur
 *   +0x40: s_hpfA[2]           +0x48: s_shelfA[2]
 *   +0x50: s_hpfB[3]           +0x5C: s_hpfX[3]
 *   +0x68: s_hpfY[3]           +0x74: s_shelfB[3]
 *   +0x80: s_shelfX[3]         +0x8C: s_shelfY[3]
 */
static float s_gateThreshLin;
static float s_gateThreshDb;
static float s_gateAttackCoeff;
static float s_gateReleaseCoeff;
static float s_gateHoldSamples;
static float s_gateHoldCounter;
static float s_gateEnvPrev;
static float s_gateTargetGain;
static float s_gateEnvCurr;
static float s_boostOutGain;

static float s_boostTarget;
static float s_boostCur;
static float s_lowCutTarget;
static float s_lowCutCur;
static float s_gateTarget;
static float s_gateCur;

static float s_hpfA[2];
static float s_shelfA[2];
static float s_hpfB[3];
static float s_hpfX[3];
static float s_hpfY[3];
static float s_shelfB[3];
static float s_shelfX[3];
static float s_shelfY[3];

/* Linear slew-rate limiter matching the per-block +-0.003f parameter ramp. */
static float gated_boost_slew(float cur, float target, float step)
{
    if (cur == target) {
        return cur;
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

/* Recomputes the 2nd-order Butterworth HPF (100..300 Hz) from normalized Low Cut. */
static void gated_boost_update_hpf(float lowCut)
{
    float fc = 100.0f + lowCut * 200.0f;
    float omega = fc * 2.267574e-05f * 6.283185f;
    float sinW = sinf(omega);
    float alpha = sinW / 1.414f;
    float invA0 = 1.0f / (1.0f + alpha);
    float cosW = cosf(omega);

    float b0 = ((cosW + 1.0f) * 0.5f) * invA0;
    float b1 = (-1.0f - cosW) * invA0;

    s_hpfB[0] = b0;
    s_hpfB[1] = b1;
    s_hpfB[2] = b0;
    s_hpfA[0] = (cosW * -2.0f) * invA0;
    s_hpfA[1] = (1.0f - alpha) * invA0;
}

/* Recomputes the 2 kHz high-shelf boost biquad (sub_00024A00, 0..+4 dB). */
static void gated_boost_update_shelf(float boost)
{
    const float omega = 0.2849517f; /* 2 * pi * 2000 / 44100 */
    float amp = powf(10.0f, (boost * 4.0f) * 0.025f);
    float sinW = sinf(omega);
    float alphaBase = sinW / 1.414f;
    float beta = (2.0f * sqrtf(amp)) * alphaBase;
    float cosW = cosf(omega);

    float ampPlus1 = amp + 1.0f;
    float ampMinus1 = amp - 1.0f;

    float a0 = (ampPlus1 - ampMinus1 * cosW) + beta;
    float invA0 = 1.0f / a0;

    s_shelfB[0] = ((ampPlus1 + ampMinus1 * cosW + beta) * amp) * invA0;
    s_shelfB[1] = ((ampMinus1 + ampPlus1 * cosW) * (amp * -2.0f)) * invA0;
    s_shelfB[2] = (((ampPlus1 + ampMinus1 * cosW) - beta) * amp) * invA0;
    s_shelfA[0] = ((ampMinus1 - ampPlus1 * cosW) * 2.0f) * invA0;
    s_shelfA[1] = ((ampPlus1 - ampMinus1 * cosW) - beta) * invA0;
}

/* Converts normalized Gate (0..1) to dB (-105.23..-5.23 dB) and linear threshold. */
static void gated_boost_update_gate_thresh(float gate)
{
    s_gateThreshDb = (1.0f - gate) * (-100.0f) - 5.231248f;
    s_gateThreshLin = powf(10.0f, s_gateThreshDb * 0.05f);
}

/* Direct Form I 2nd-order IIR biquad step with 3-tap input/output shift registers. */
static float gated_boost_biquad(float in, const float b[3], const float a[2],
                                float x[3], float y[3])
{
    x[0] = in;
    float out = b[0] * x[0] + b[1] * x[1] + b[2] * x[2]
              - a[0] * y[1] - a[1] * y[2];
    y[0] = out;

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return out;
}

void Gated_Boost_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    const float inv255 = 0.003921569f;

    s_boostCur = (float)knob[0] * inv255;
    s_gateCur = (float)knob[1] * inv255;
    s_lowCutCur = (float)knob[2] * inv255;

    memset(s_hpfX, 0, sizeof(s_hpfX));
    memset(s_hpfY, 0, sizeof(s_hpfY));
    memset(s_shelfX, 0, sizeof(s_shelfX));
    memset(s_shelfY, 0, sizeof(s_shelfY));

    gated_boost_update_hpf(s_lowCutCur);
    gated_boost_update_shelf(s_boostCur);

    s_gateTargetGain = 0.0f;
    s_gateEnvCurr = 0.0f;
    s_gateEnvPrev = 0.0f;
    s_gateHoldCounter = 0.0f;
    s_gateAttackCoeff = 0.995f;
    s_gateReleaseCoeff = 0.999f;
    s_gateHoldSamples = 0.0f;

    gated_boost_update_gate_thresh(s_gateCur);
    s_boostOutGain = powf(10.0f, s_boostCur);
}

void Gated_Boost_process(float *data,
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

    const float inv255 = 0.003921569f;
    const float slewStep = 0.003f;

    s_boostTarget = (float)knob[0] * inv255;
    s_gateTarget = (float)knob[1] * inv255;
    s_lowCutTarget = (float)knob[2] * inv255;

    float prevBoost = s_boostCur;
    s_boostCur = gated_boost_slew(prevBoost, s_boostTarget, slewStep);

    float prevLowCut = s_lowCutCur;
    s_lowCutCur = gated_boost_slew(prevLowCut, s_lowCutTarget, slewStep);
    if (s_lowCutCur != prevLowCut) {
        gated_boost_update_hpf(s_lowCutCur);
    }

    if (s_boostCur != s_boostTarget) {
        s_boostOutGain = powf(10.0f, s_boostCur);
        gated_boost_update_shelf(s_boostCur);
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch != 0) {
            float in = data[i];
            float absIn = fabsf(in);

            if (s_gateCur != s_gateTarget) {
                s_gateCur = s_gateTarget;
                gated_boost_update_gate_thresh(s_gateCur);
            }

            s_gateTargetGain = (absIn < s_gateThreshLin) ? 0.0f : 1.0f;

            float envPrev = s_gateEnvPrev;
            if (s_gateTargetGain > envPrev) {
                s_gateEnvCurr = s_gateAttackCoeff * envPrev
                              + (1.0f - s_gateAttackCoeff) * s_gateTargetGain;
                s_gateHoldCounter = 0.0f;
            } else if (s_gateHoldCounter <= s_gateHoldSamples) {
                s_gateEnvCurr = envPrev;
                s_gateHoldCounter += 1.0f;
            } else if (s_gateHoldCounter > s_gateHoldSamples
                       && s_gateTargetGain <= envPrev) {
                s_gateEnvCurr = s_gateReleaseCoeff * envPrev
                              + (1.0f - s_gateReleaseCoeff) * s_gateTargetGain;
            }

            s_gateEnvPrev = s_gateEnvCurr;
            float gated = in * s_gateEnvCurr;

            float hpfOut = gated_boost_biquad(gated, s_hpfB, s_hpfA, s_hpfX, s_hpfY);
            float shelfOut = gated_boost_biquad(hpfOut, s_shelfB, s_shelfA, s_shelfX, s_shelfY);
            float out = shelfOut * s_boostOutGain;

            data[i] = out;
            data[i + 1] = out;
        }
    }
}
