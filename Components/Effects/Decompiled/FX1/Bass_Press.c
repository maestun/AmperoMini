/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Bass Press (internal: BassPress)
 * Primary slot: FX1[12] (size 4656B)
 *   ITCM base: 0x00023800 | DTCM base: 0x20016C00 (FX1_RAM) | SDRAM: 0x80780000 (unused)
 *   init: 0x00023DF9 | process: 0x00023F69
 * Alternate slots:
 *   FX2_DRV[28] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A1F9, proc=0x0002A369, 4656B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constant (PLUGIN+0x11B4 = 0x3B808081 = 1.0f / 255.0f) */
static const float kInv255 = 1.0f / 255.0f;

/*
 * DTCM state layout (FX1_RAM base 0x20016C00, 140 bytes / 35 floats):
 *   +0x00 s_targetRange    (knob[0] / 255.0f, pedal position 0..1)
 *   +0x04 s_curRange       (active Range position, updated immediately)
 *   +0x08 s_targetQ        (knob[1] / 255.0f, resonance 0..1)
 *   +0x0C s_curQ           (slewed Q parameter, ±0.0001/sample)
 *   +0x10 s_targetVol      (knob[2] / 255.0f, output volume 0..1)
 *   +0x14 s_curVol         (slewed Volume parameter, ±0.0001/sample)
 *   +0x18 s_targetQDecay   (fixed 0.83f Q-decay factor across sweep)
 *   +0x1C s_curQDecay      (active Q-decay factor)
 *   +0x20 s_targetDryMix   (fixed 0.72f dry blend factor)
 *   +0x24 s_curDryMix      (active dry blend factor)
 *   +0x28 s_sweep          (slewed piecewise-linear range curve, ±0.0001/sample)
 *   +0x2C s_hpfB[3]        (80 Hz 2nd-order Butterworth HPF feedforward coeffs)
 *   +0x38 s_hpfA[3]        (80 Hz 2nd-order Butterworth HPF feedback coeffs, a0 unnormalized)
 *   +0x44 s_hpfX[3]        (HPF input delay line: x[n], x[n-1], x[n-2])
 *   +0x50 s_hpfY[3]        (HPF output delay line: y[n], y[n-1], y[n-2])
 *   +0x5C s_bpfB[3]        (dynamic resonant BPF feedforward coeffs)
 *   +0x68 s_bpfA[3]        (dynamic resonant BPF feedback coeffs, a0 unnormalized)
 *   +0x74 s_bpfX[3]        (BPF input delay line: x[n], x[n-1], x[n-2])
 *   +0x80 s_bpfY[3]        (BPF output delay line: y[n], y[n-1], y[n-2])
 */
static float s_targetRange;
static float s_curRange;
static float s_targetQ;
static float s_curQ;
static float s_targetVol;
static float s_curVol;
static float s_targetQDecay;
static float s_curQDecay;
static float s_targetDryMix;
static float s_curDryMix;
static float s_sweep;

static float s_hpfB[3];
static float s_hpfA[3];
static float s_hpfX[3];
static float s_hpfY[3];

static float s_bpfB[3];
static float s_bpfA[3];
static float s_bpfX[3];
static float s_bpfY[3];

/* Piecewise-linear wah pedal taper: [0, 0.5) -> [0, 0.1), [0.5, 1.0] -> [0.1, 1.0] */
static float bass_press_range_taper(float range)
{
    if (range < 0.5f) {
        return (float)((double)0.2f * (double)range);
    }
    return (float)((double)1.8f * (double)range - (double)0.8f);
}

/* Linear slew-rate limiter (±0.0001 per sample) */
static float bass_press_slew(float current, float target, float step)
{
    if (current == target) {
        return target;
    }
    if (target > current) {
        current += step;
        if (current > target) {
            current = target;
        }
    } else {
        current -= step;
        if (current < target) {
            current = target;
        }
    }
    return current;
}

static float bass_press_biquad_step(float in,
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

void Bass_Press_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curRange = (float)knob[0] * kInv255;
    s_curQ     = (float)knob[1] * kInv255;
    s_curVol   = (float)knob[2] * kInv255;
    s_sweep    = bass_press_range_taper(s_curRange);

    /* Clear HPF and BPF delay lines */
    for (int i = 0; i < 3; i++) {
        s_hpfX[i] = 0.0f;
        s_hpfY[i] = 0.0f;
        s_bpfX[i] = 0.0f;
        s_bpfY[i] = 0.0f;
    }

    /* Fixed 80 Hz 2nd-order Butterworth HPF: w0 = 2*pi*80/44100 = 0.01139807 rad/smp */
    const float w0 = 0.01139807f;
    float alpha = sinf(w0) / 1.414f;

    s_hpfB[0] = (cosf(w0) + 1.0f) * 0.5f;
    s_hpfB[1] = -1.0f - cosf(w0);
    s_hpfB[2] = s_hpfB[0];
    s_hpfA[0] = 1.0f + alpha;
    s_hpfA[1] = -2.0f * cosf(w0);
    s_hpfA[2] = 1.0f - alpha;
}

void Bass_Press_process(float *data,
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

    const float kSlewStep = 0.0001f;
    const float kTwoPi    = 6.283185f;
    const float kBpfGain  = 7.9433f; /* ~+18 dB peak gain (10^(18/20)) */

    s_targetRange  = (float)knob[0] * kInv255;
    s_targetQ      = (float)knob[1] * kInv255;
    s_targetVol    = (float)knob[2] * kInv255;
    s_targetQDecay = 0.83f;
    s_targetDryMix = 0.72f;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_curRange  = s_targetRange;
        s_curQ      = bass_press_slew(s_curQ, s_targetQ, kSlewStep);
        s_curVol    = bass_press_slew(s_curVol, s_targetVol, kSlewStep);
        s_curQDecay = s_targetQDecay;
        s_curDryMix = s_targetDryMix;

        if (*moduleSwitch != 0) {
            float in = data[i];

            /* Stage 1: Fixed 80 Hz Butterworth HPF */
            float hpfOut = bass_press_biquad_step(in, s_hpfB, s_hpfA, s_hpfX, s_hpfY);

            /* Update slewed sweep position from piecewise-linear Range taper */
            float targetSweep = bass_press_range_taper(s_curRange);
            s_sweep = bass_press_slew(s_sweep, targetSweep, kSlewStep);

            /* Stage 2: Dynamic resonant BPF (200 Hz .. 1500 Hz) */
            float fc = 200.0f + 1300.0f * s_sweep;
            float w0 = (fc / 44100.0f) * kTwoPi;

            /* Q decreases as pedal sweeps from heel (sweep=0) to toe (sweep=1) */
            float qMax = 1.0f + s_curQ * 9.0f;
            float qMin = 1.0f + (qMax - 1.0f) * (1.0f - s_curQDecay);
            float q    = qMin + (qMax - qMin) * (1.0f - s_sweep);

            float alpha = sinf(w0) / (2.0f * q);
            s_bpfB[0] = alpha * kBpfGain;
            s_bpfB[1] = 0.0f;
            s_bpfB[2] = -(alpha * kBpfGain);
            s_bpfA[0] = 1.0f + alpha;
            s_bpfA[1] = -2.0f * cosf(w0);
            s_bpfA[2] = 1.0f - alpha;

            float bpfOut = bass_press_biquad_step(hpfOut, s_bpfB, s_bpfA, s_bpfX, s_bpfY);

            /* Stage 3: Parallel dry/wet mix + output Volume (mono-to-stereo) */
            float mixed = bpfOut + (in * 0.5f) * s_curDryMix;
            float out   = mixed * s_curVol;

            data[i]     = out;
            data[i + 1] = out;
        }
    }
}
