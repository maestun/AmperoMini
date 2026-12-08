/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Crier (internal: Crier)
 * Primary slot: FX3_MOD[20] (size 5280B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x00040895 | process: 0x00040969
 * Alternate slots:
 *   FX1[9]     (ITCM=0x00023800, DTCM=0x20016C00, SDRAM=0x80780000, init=0x00023C95, proc=0x00023D69, 5280B)
 *   FX2_DRV[25](ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A095, proc=0x0002A169, 5280B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constants */
static const float kInv255 = 0.003921569f; /* PLUGIN+0x140C (0x3B808081) */

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000, 120 bytes):
 *   +0x00 float s_targetLfoFreq  (cycles/sample; half-cycle rate in free mode, full in sync)
 *   +0x04 float s_curLfoFreq     (slewed LFO step per sample)
 *   +0x08 float s_lfoDir         (triangle LFO direction: +1.0f or -1.0f)
 *   +0x0C float s_lfoPhase       (triangle LFO position: 0.0f..1.0f)
 *   +0x10 float s_targetDepth    (knob[0] * kInv255)
 *   +0x14 float s_curDepth       (slewed Depth)
 *   +0x18 float s_rateKnob       ((float)knob[1], set in process)
 *   +0x1C float s_initRateKnob   ((float)knob[1], set in init)
 *   +0x20 float s_targetVolume   (knob[2] * kInv255)
 *   +0x24 float s_curVolume      (slewed Volume)
 *   +0x28 float s_low            (knob[3] * kInv255)
 *   +0x2C float s_initLow        (knob[3] * kInv255, set in init)
 *   +0x30 float s_q              (1.0f + (float)(knob[4] * 9) * kInv255)
 *   +0x34 float s_initQ          (set in init)
 *   +0x38 float s_high           (knob[5] * kInv255)
 *   +0x3C float s_initHigh       (knob[5] * kInv255, set in init)
 *   +0x40 float s_syncKnob       ((float)knob[6], set in process)
 *   +0x44 float s_initSyncKnob   ((float)knob[6], set in init)
 *   +0x48 float s_b[3]           (BPF feedforward coefficients b0, b1, b2)
 *   +0x54 float s_a[3]           (BPF feedback coefficients a0=1.0, a1, a2)
 *   +0x60 float s_x[3]           (BPF input history x[0..2])
 *   +0x6C float s_y[3]           (BPF output history y[0..2])
 */
static float s_targetLfoFreq;
static float s_curLfoFreq;
static float s_lfoDir;
static float s_lfoPhase;
static float s_targetDepth;
static float s_curDepth;
static float s_rateKnob;
static float s_initRateKnob;
static float s_targetVolume;
static float s_curVolume;
static float s_low;
static float s_initLow;
static float s_q;
static float s_initQ;
static float s_high;
static float s_initHigh;
static float s_syncKnob;
static float s_initSyncKnob;
static float s_b[3];
static float s_a[3];
static float s_x[3];
static float s_y[3];

static float crier_sync_mult(int32_t rateIdx)
{
    switch (rateIdx) {
    case 0:  return 4.0f;
    case 1:  return 2.0f;
    case 2:  return 3.0f;
    case 3:  return 1.3333334f;  /* 4/3 */
    case 4:  return 1.0f;
    case 5:  return 1.5f;
    case 6:  return 0.6666667f;  /* 2/3 */
    case 7:  return 0.5f;
    case 8:  return 0.75f;
    case 9:  return 0.33333334f; /* 1/3 */
    case 10: return 0.25f;
    default: return 1.0f;
    }
}

void Crier_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curDepth     = (float)knob[0] * kInv255;
    s_initRateKnob = (float)knob[1];
    s_curVolume    = (float)knob[2] * kInv255;
    s_initLow      = (float)knob[3] * kInv255;
    s_initQ        = 1.0f + (float)((uint32_t)knob[4] * 9U) * kInv255;
    s_initHigh     = (float)knob[5] * kInv255;
    s_initSyncKnob = (float)knob[6];

    s_lfoDir     = 1.0f;
    s_lfoPhase   = 0.0f;
    s_curLfoFreq = 0.0f;

    s_x[0] = 0.0f;
    s_x[1] = 0.0f;
    s_x[2] = 0.0f;
    s_y[0] = 0.0f;
    s_y[1] = 0.0f;
    s_y[2] = 0.0f;
}

void Crier_process(float *data,
                   uint16_t frameSize,
                   uint16_t *knob,
                   uchar *bypassType,
                   uchar *moduleSwitch,
                   uint16_t *tapTempo,
                   uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_targetDepth = (float)knob[0] * kInv255;

    float rateF = (float)knob[1];
    s_rateKnob = rateF;
    int32_t rateIdx = (int32_t)rateF;

    s_targetVolume = (float)knob[2] * kInv255;
    s_low          = (float)knob[3] * kInv255;
    s_q            = 1.0f + (float)((uint32_t)knob[4] * 9U) * kInv255;
    s_high         = (float)knob[5] * kInv255;

    float syncF = (float)knob[6];
    s_syncKnob = syncF;
    int32_t syncOn = (int32_t)syncF;

    uint16_t tapMs = *tapTempo;

    float targetFreq;
    if (syncOn == 1) {
        float mult = crier_sync_mult(rateIdx);
        double halfPeriodSamples = (double)((float)tapMs * 44.1f * mult) * 0.5;
        targetFreq = (float)(1.0 / halfPeriodSamples);
    } else {
        targetFreq = 2.2676e-06f + pow3[rateIdx] * 0.0002244924f;
    }

    s_targetLfoFreq = targetFreq;

    const float slewCoeff = 0.00022676f;
    float depthStep = (s_targetDepth - s_curDepth) * slewCoeff;
    float freqStep  = (targetFreq - s_curLfoFreq) * slewCoeff;
    float volStep   = (s_targetVolume - s_curVolume) * slewCoeff;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float inL = data[i];

        s_curDepth   += depthStep;
        s_curLfoFreq += freqStep;
        s_curVolume  += volStep;

        s_lfoPhase += s_lfoDir * s_curLfoFreq;
        if (s_lfoPhase >= 1.0f) {
            s_lfoDir   = -1.0f;
            s_lfoPhase = 1.0f;
        } else if (s_lfoPhase < 0.0f) {
            s_lfoDir   = 1.0f;
            s_lfoPhase = 0.0f;
        }

        float fLow  = 200.0f + s_low * 300.0f;
        float fHigh = 1000.0f + s_high * 4000.0f;
        float fc    = fLow + (fHigh - fLow) * s_lfoPhase * s_curDepth;

        float sn  = sinf((fc * 3.141593f) / 44100.0f);
        float sn2 = sn * sn;
        float q   = s_q;

        float a0 = sn + sn2 * q + q;
        float a1 = 2.0f * q * (sn2 - 1.0f);
        float a2 = (sn2 * q - sn) + q;

        s_b[0] = sn / a0;
        s_b[1] = 0.0f;
        s_b[2] = -s_b[0];

        s_a[0] = 1.0f;
        s_a[1] = a1 / a0;
        s_a[2] = a2 / a0;

        s_x[0] = inL;
        float acc = s_x[0] * s_b[0]
                  + s_x[1] * s_b[1]
                  + s_x[2] * s_b[2]
                  - s_y[1] * s_a[1]
                  - s_y[2] * s_a[2];
        float y0 = acc / 1.0f;
        s_y[0] = y0;

        s_x[2] = s_x[1];
        s_x[1] = inL;
        s_y[2] = s_y[1];
        s_y[1] = y0;

        float out = y0 * 5.0f * s_curVolume;
        data[i]     = out;
        data[i + 1] = out;
    }
}
