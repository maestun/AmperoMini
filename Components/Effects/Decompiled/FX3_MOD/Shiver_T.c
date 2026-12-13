/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Shiver T (internal: ShiverT)
 * Primary slot: FX3_MOD[11] (size 3676B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x000408F9 | process: 0x0004097D
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constants */
static const float kInv255 = 0.003921569f; /* PLUGIN+0xDD4 (0x3B808081) */

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000, 2060 bytes):
 *   +0x000 int32_t s_lfoSampleIdx   (integer LFO phase counter)
 *   +0x004 float   s_targetLfoFreq  (cycles/sample)
 *   +0x008 float   s_curLfoFreq     (slewed cycles/sample)
 *   +0x00C float   s_env            (input amplitude envelope follower)
 *   +0x010 float   s_sens           (knob[0] * kInv255)
 *   +0x014 float   s_rateKnob       ((float)knob[1])
 *   +0x018 float   s_initRateKnob   ((float)knob[1], set in init)
 *   +0x01C float   s_targetOutput   (knob[2] * kInv255)
 *   +0x020 float   s_curOutput      (slewed output gain)
 *   +0x024 float   s_syncKnob       ((float)knob[3], set in process)
 *   +0x028 float   s_initSyncKnob   ((float)knob[3], set in init)
 *   +0x02C int32_t s_writeIdx[2]    (delay write indices L/R)
 *   +0x034 int32_t s_readIdx[2]     (delay read indices L/R)
 *   +0x03C float   s_delayBufL[250] (L delay buffer, 1000 bytes)
 *   +0x424 float   s_delayBufR[250] (R delay buffer, 1000 bytes)
 */
static int32_t s_lfoSampleIdx;
static float s_targetLfoFreq;
static float s_curLfoFreq;
static float s_env;
static float s_sens;
static float s_rateKnob;
static float s_initRateKnob;
static float s_targetOutput;
static float s_curOutput;
static float s_syncKnob;
static float s_initSyncKnob;
static int32_t s_writeIdx[2];
static int32_t s_readIdx[2];
static float s_delayBufL[250];
static float s_delayBufR[250];

static float shiver_t_sync_mult(int32_t rateIdx)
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

void Shiver_T_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_sens         = (float)knob[0] * kInv255;
    s_initRateKnob = (float)knob[1];
    s_curOutput    = (float)knob[2] * kInv255;
    s_initSyncKnob = (float)knob[3];

    s_lfoSampleIdx = 0;
    s_curLfoFreq   = 0.0f;
    s_env          = 0.0f;

    s_writeIdx[0]  = 0;
    s_writeIdx[1]  = 0;
    s_readIdx[0]   = 0;
    s_readIdx[1]   = 0;

    memset(s_delayBufL, 0, sizeof(s_delayBufL));
    memset(s_delayBufR, 0, sizeof(s_delayBufR));
}

void Shiver_T_process(float *data,
                      uint16_t frameSize,
                      uint16_t *knob,
                      uchar *bypassType,
                      uchar *moduleSwitch,
                      uint16_t *tapTempo,
                      uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_sens = (float)knob[0] * kInv255;

    float rateF = (float)knob[1];
    s_rateKnob = rateF;
    int32_t rateIdx = (int32_t)rateF;

    s_targetOutput = (float)knob[2] * kInv255;

    float syncF = (float)knob[3];
    s_syncKnob = syncF;
    int32_t syncOn = (int32_t)syncF;

    uint16_t tapMs = *tapTempo;

    float targetFreq;
    if (syncOn == 1) {
        float beatMult = shiver_t_sync_mult(rateIdx);
        float periodSamples = (float)tapMs * 44.1f * beatMult;
        targetFreq = 1.0f / periodSamples;
    } else {
        targetFreq = 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
    }

    s_targetLfoFreq = targetFreq;

    const float slewCoeff = 0.00022676f;
    float freqStep = (targetFreq - s_curLfoFreq) * slewCoeff;
    float outStep  = (s_targetOutput - s_curOutput) * slewCoeff;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        s_curLfoFreq += freqStep;
        float inL = data[i];
        s_curOutput += outStep;

        float targetEnv = fabsf(inL) * 30.0f * s_sens;
        if (targetEnv > s_env) {
            s_env += 0.0002267574f;
            if (s_env > targetEnv) {
                s_env = targetEnv;
            }
        } else {
            s_env -= 0.0001133787f;
            if (s_env < targetEnv) {
                s_env = targetEnv;
            }
        }

        float envClamped = s_env;
        if (envClamped > 1.0f) {
            envClamped = 1.0f;
        }
        if (envClamped < 0.0f) {
            envClamped = 0.0f;
        }

        float periodSamples = 1.0f / s_curLfoFreq;
        float lfoSin = sinf(s_curLfoFreq * 6.283185f * (float)s_lfoSampleIdx);
        float lfoNeg = -lfoSin;

        s_lfoSampleIdx++;
        if ((float)s_lfoSampleIdx >= periodSamples) {
            s_lfoSampleIdx = 0;
        }

        float modDepth = 1.0f - envClamped;
        float modL = (lfoSin + 1.0f) * 0.5f * 222.0f;
        float modR = (lfoNeg + 1.0f) * 0.5f * 222.0f;

        float delayL = 10.0f + modL * modDepth;
        float delayR = 10.0f + modR * modDepth;

        /* Left channel delay write & linear-interpolated read */
        s_delayBufL[s_writeIdx[0]] = inL;
        s_writeIdx[0]++;
        if (s_writeIdx[0] > 249) {
            s_writeIdx[0] = 0;
        }

        int32_t intDelayL = (int32_t)delayL;
        float fracL = delayL - (float)intDelayL;
        int32_t rIdxL = s_writeIdx[0] - intDelayL;
        if (rIdxL < 0) {
            rIdxL += 250;
        }
        s_readIdx[0] = rIdxL;
        float sampleL0 = s_delayBufL[rIdxL];

        rIdxL--;
        if (rIdxL < 0) {
            rIdxL += 250;
        }
        s_readIdx[0] = rIdxL;
        float sampleL1 = s_delayBufL[rIdxL];
        float outL = sampleL1 * fracL + sampleL0 * (1.0f - fracL);

        /* Right channel delay write & linear-interpolated read (180 deg out of phase) */
        s_delayBufR[s_writeIdx[1]] = inL;
        s_writeIdx[1]++;
        if (s_writeIdx[1] > 249) {
            s_writeIdx[1] = 0;
        }

        int32_t intDelayR = (int32_t)delayR;
        float fracR = delayR - (float)intDelayR;
        int32_t rIdxR = s_writeIdx[1] - intDelayR;
        if (rIdxR < 0) {
            rIdxR += 250;
        }
        s_readIdx[1] = rIdxR;
        float sampleR0 = s_delayBufR[rIdxR];

        rIdxR--;
        if (rIdxR < 0) {
            rIdxR += 250;
        }
        s_readIdx[1] = rIdxR;
        float sampleR1 = s_delayBufR[rIdxR];
        float outR = sampleR1 * fracR + sampleR0 * (1.0f - fracR);

        data[i]     = outL * s_curOutput;
        data[i + 1] = outR * s_curOutput;
    }
}
