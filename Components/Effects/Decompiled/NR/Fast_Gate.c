/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Fast Gate (internal: FastGate)
 * Primary slot: NR[1] (size 4660B)
 *   ITCM base: 0x00038000 | DTCM base: 0x2001CC00 (NR_RAM) | SDRAM: None
 *   init: 0x00038C85 | process: 0x00038DD9
 * Alternate slots:
 *   FX1[6]     (ITCM=0x00023800, DTCM=0x20016C00, SDRAM=0x80780000, init=0x0002404D, proc=0x00024121, 3456B)
 *   FX2_DRV[22](ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A44D, proc=0x0002A521, 3456B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constant (PLUGIN+0x1060 = 0x3B808081 = 1.0f / 255.0f) */
static const float kInv255 = 1.0f / 255.0f;

/*
 * DTCM state layout (NR_RAM base 0x2001CC00, 104 bytes total):
 *   +0x00 s_thresholdLin    (linear threshold = 10^(thresholdDb / 20))
 *   +0x04 s_thresholdDb     (threshold in dB = (1 - knobNorm) * -100)
 *   +0x08 s_attackTime      (0.001f s = 1 ms, informational)
 *   +0x0C s_attackCoeff     (0.9514f, 1-pole attack smoothing coefficient)
 *   +0x10 s_releaseTime     (0.02f s in Mode I, 0.2f s in Mode II)
 *   +0x14 s_releaseCoeff    (0.9975f in Mode I, 0.9998f in Mode II)
 *   +0x18 s_holdSamples     (0.0f samples)
 *   +0x1C s_holdCount       (hold sample counter)
 *   +0x20 s_targetGain      (binary gate target: 0.0f closed, 1.0f open)
 *   +0x24 s_gain            (current smoothed gate gain)
 *   +0x28 s_prevGain        (previous sample's gate gain)
 *   +0x2C s_knobThresh      (current normalized knob[0])
 *   +0x30 s_prevKnobThresh  (cached normalized knob[0])
 *   +0x34 s_knobMode        (current raw knob[1] as float: 0.0f = Mode I, nonzero = Mode II)
 *   +0x38 s_prevKnobMode    (cached raw knob[1] as float)
 *   +0x3C s_envA[2]         (20 Hz Butterworth LPF feedback coeffs: a1, a2)
 *   +0x44 s_envB[3]         (20 Hz Butterworth LPF feedforward coeffs: b0, b1, b2)
 *   +0x50 s_envX[3]         (LPF input delay line: x[n], x[n-1], x[n-2])
 *   +0x5C s_envY[3]         (LPF output delay line: y[n], y[n-1], y[n-2])
 */
static float s_thresholdLin;
static float s_thresholdDb;
static float s_attackTime;
static float s_attackCoeff;
static float s_releaseTime;
static float s_releaseCoeff;
static float s_holdSamples;
static float s_holdCount;
static float s_targetGain;
static float s_gain;
static float s_prevGain;
static float s_knobThresh;
static float s_prevKnobThresh;
static float s_knobMode;
static float s_prevKnobMode;
static float s_envA[2];
static float s_envB[3];
static float s_envX[3];
static float s_envY[3];

static void fast_gate_update_threshold(float knobNorm)
{
    s_prevKnobThresh = knobNorm;
    s_thresholdDb = (1.0f - knobNorm) * (-100.0f);
    s_thresholdLin = powf(10.0f, s_thresholdDb / 20.0f);
}

static void fast_gate_update_mode(float modeVal)
{
    s_prevKnobMode = modeVal;
    if (modeVal == 0.0f) {
        /* Mode I: fast release (20 ms) */
        s_releaseTime = 0.02f;
        s_releaseCoeff = 0.9975f;
    } else {
        /* Mode II: slow release (200 ms) */
        s_releaseTime = 0.2f;
        s_releaseCoeff = 0.9998f;
    }
}

static void fast_gate_clear_env_lpf(void)
{
    s_envX[0] = 0.0f;
    s_envX[1] = 0.0f;
    s_envX[2] = 0.0f;
    s_envY[0] = 0.0f;
    s_envY[1] = 0.0f;
    s_envY[2] = 0.0f;
}

static void fast_gate_init_env_lpf(void)
{
    /* 2nd-order Butterworth LPF at fc = 20 Hz, fs = 44.1 kHz (w0 = 2*pi*20/44100) */
    const float w0 = 0.002849517f;
    float alpha = sinf(w0) / 1.414f;
    float invA0 = 1.0f / (1.0f + alpha);
    float cosW0 = cosf(w0);
    float oneMinusCos = 1.0f - cosW0;

    s_envB[0] = (oneMinusCos * 0.5f) * invA0;
    s_envB[1] = oneMinusCos * invA0;
    s_envB[2] = s_envB[0];
    s_envA[0] = (-2.0f * cosW0) * invA0;
    s_envA[1] = (1.0f - alpha) * invA0;

    fast_gate_clear_env_lpf();
}

static float fast_gate_process_env_lpf(float rectified)
{
    s_envX[0] = rectified;
    s_envY[0] = s_envX[0] * s_envB[0]
              + s_envX[1] * s_envB[1]
              + s_envX[2] * s_envB[2]
              - s_envY[1] * s_envA[0]
              - s_envY[2] * s_envA[1];

    s_envX[2] = s_envX[1];
    s_envX[1] = s_envX[0];
    s_envY[2] = s_envY[1];
    s_envY[1] = s_envY[0];

    return s_envY[0];
}

void Fast_Gate_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    float knobNorm = (float)knob[0] * kInv255;
    float modeVal = (float)knob[1];

    s_targetGain = 0.0f;
    s_gain = 0.0f;
    s_prevGain = 0.0f;
    s_holdCount = 0.0f;

    fast_gate_update_threshold(knobNorm);

    s_attackTime = 0.001f;
    s_attackCoeff = 0.9514f;

    fast_gate_update_mode(modeVal);

    s_holdSamples = 0.0f;

    fast_gate_init_env_lpf();
}

void Fast_Gate_process(float *data,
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

    s_knobThresh = (float)knob[0] * kInv255;
    s_knobMode = (float)knob[1];

    if (frameSize == 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch != 0) {
            float inAudio = data[i];
            float inKey = data[i + 1];

            if (s_prevKnobThresh != s_knobThresh) {
                fast_gate_update_threshold(s_knobThresh);
            }

            if (s_prevKnobMode != s_knobMode) {
                fast_gate_update_mode(s_knobMode);
            }

            float env = fast_gate_process_env_lpf(fabsf(inKey)) * 2.0f;
            if (env < s_thresholdLin) {
                s_targetGain = 0.0f;
            } else {
                s_targetGain = 1.0f;
            }

            if (s_targetGain > s_prevGain) {
                /* Attack: open gate smoothly and reset hold counter */
                s_gain = s_attackCoeff * s_prevGain + (1.0f - s_attackCoeff) * s_targetGain;
                s_holdCount = 0.0f;
            } else if (s_holdCount <= s_holdSamples) {
                /* Hold phase (1 sample when s_holdSamples == 0.0f) */
                s_gain = s_prevGain;
                s_holdCount += 1.0f;
            } else if (s_holdCount > s_holdSamples && s_targetGain <= s_prevGain) {
                /* Release: close gate smoothly */
                s_gain = s_releaseCoeff * s_prevGain + (1.0f - s_releaseCoeff) * s_targetGain;
            }

            s_prevGain = s_gain;

            float out = inAudio * s_gain;
            data[i] = out;
            data[i + 1] = out;
        } else {
            /* Bypassed: reset envelope filter delay lines, pass audio untouched */
            fast_gate_clear_env_lpf();
        }
    }
}
