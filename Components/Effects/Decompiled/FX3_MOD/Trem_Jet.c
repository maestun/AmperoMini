/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Trem Jet (internal: TremJet)
 * Primary slot: FX3_MOD[8] (size 5840B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x000408F9 | process: 0x000409C1
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constants */
static const float kInv255 = 0.003921569f; /* PLUGIN+0x1624 (0x3B808081) */

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000, 1696 bytes):
 *   +0x000 int32_t s_flgLfoIdx      (flanger LFO sample counter)
 *   +0x004 int32_t s_trmLfoIdx      (tremolo LFO sample counter)
 *   +0x008 float   s_curFlgFreq     (slewed flanger LFO cycles/sample)
 *   +0x00C float   s_curTrmFreq     (slewed tremolo LFO cycles/sample)
 *   +0x010 float   s_flgPrevOutL    (previous flanger wet output L for feedback)
 *   +0x014 float   s_flgPrevOutR    (previous flanger wet output R for feedback)
 *   +0x018 float   s_targetFlgDepth (knob[0] * kInv255)
 *   +0x01C float   s_curFlgDepth    (slewed flanger depth)
 *   +0x020 float   s_flgRateKnob    ((float)knob[1], set in process)
 *   +0x024 float   s_initFlgRate    ((float)knob[1], set in init)
 *   +0x028 float   s_targetFeedback (knob[2] * kInv255)
 *   +0x02C float   s_curFeedback    (slewed feedback)
 *   +0x030 float   s_targetTrmDepth (knob[3] * kInv255)
 *   +0x034 float   s_curTrmDepth    (slewed tremolo depth)
 *   +0x038 float   s_trmRateKnob    ((float)knob[4], set in process)
 *   +0x03C float   s_initTrmRate    ((float)knob[4], set in init)
 *   +0x040 float   s_flgSyncKnob    ((float)knob[5], set in process)
 *   +0x044 float   s_initFlgSync    ((float)knob[5], set in init)
 *   +0x048 float   s_trmSyncKnob    ((float)knob[6], set in process)
 *   +0x04C float   s_initTrmSync    ((float)knob[6], set in init)
 *   +0x050 int32_t s_writeIdx[2]    (circular delay write indices L/R)
 *   +0x058 int32_t s_readIdx[2]     (circular delay read indices L/R)
 *   +0x060 float   s_delayBufL[200] (L flanger delay buffer, 800 bytes)
 *   +0x380 float   s_delayBufR[200] (R flanger delay buffer, 800 bytes)
 */
static int32_t s_flgLfoIdx;
static int32_t s_trmLfoIdx;
static float s_curFlgFreq;
static float s_curTrmFreq;
static float s_flgPrevOutL;
static float s_flgPrevOutR;
static float s_targetFlgDepth;
static float s_curFlgDepth;
static float s_flgRateKnob;
static float s_initFlgRate;
static float s_targetFeedback;
static float s_curFeedback;
static float s_targetTrmDepth;
static float s_curTrmDepth;
static float s_trmRateKnob;
static float s_initTrmRate;
static float s_flgSyncKnob;
static float s_initFlgSync;
static float s_trmSyncKnob;
static float s_initTrmSync;
static int32_t s_writeIdx[2];
static int32_t s_readIdx[2];
static float s_delayBufL[200];
static float s_delayBufR[200];

static float trem_jet_sync_mult(int32_t rateIdx)
{
    switch (rateIdx) {
    case 0:  return 4.0f;
    case 1:  return 2.0f;
    case 2:  return 3.0f;
    case 3:  return 1.333333f;  /* 0x3FAAAAAA (~4/3) */
    case 4:  return 1.0f;
    case 5:  return 1.5f;
    case 6:  return 0.6666667f; /* 0x3F2AAAAB (~2/3) */
    case 7:  return 0.5f;
    case 8:  return 0.75f;
    case 9:  return 0.3333333f; /* 0x3EAAAAAA (~1/3) */
    case 10: return 0.25f;
    default: return 1.0f;
    }
}

static float trem_jet_calc_lfo_freq(int32_t rateIdx, int32_t syncOn, uint16_t tapMs)
{
    if (syncOn == 1) {
        float mult = trem_jet_sync_mult(rateIdx);
        return 1.0f / ((float)tapMs * 44.1f * mult);
    }
    return 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
}

static float trem_jet_clamp_fb(float x)
{
    if (x > 1.7f) {
        return 1.7f;
    }
    if (x < -1.7f) {
        return -1.7f;
    }
    return x;
}

static float trem_jet_delay_step(float buf[200],
                                   int32_t *writeIdx,
                                   int32_t *readIdx,
                                   float inSample,
                                   float delaySamples)
{
    buf[*writeIdx] = inSample;
    (*writeIdx)++;
    if (*writeIdx > 199) {
        *writeIdx = 0;
    }

    int32_t intDelay = (int32_t)delaySamples;
    float frac = delaySamples - (float)intDelay;

    int32_t idx = *writeIdx - intDelay;
    if (idx < 0) {
        idx += 200;
    }
    *readIdx = idx;
    float s0 = buf[idx];

    idx--;
    if (idx < 0) {
        idx += 200;
    }
    *readIdx = idx;
    float s1 = buf[idx];

    return s1 * frac + s0 * (1.0f - frac);
}

void Trem_Jet_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curFlgDepth = (float)knob[0] * kInv255;
    s_initFlgRate = (float)knob[1];
    s_curFeedback = (float)knob[2] * kInv255;
    s_curTrmDepth = (float)knob[3] * kInv255;
    s_initTrmRate = (float)knob[4];
    s_initFlgSync = (float)knob[5];
    s_initTrmSync = (float)knob[6];

    s_flgLfoIdx   = 0;
    s_trmLfoIdx   = 0;
    s_curFlgFreq  = 0.0f;
    s_curTrmFreq  = 0.0f;
    s_writeIdx[0] = 0;
    s_writeIdx[1] = 0;
    s_readIdx[0]  = 0;
    s_readIdx[1]  = 0;

    memset(s_delayBufL, 0, sizeof(s_delayBufL));
    memset(s_delayBufR, 0, sizeof(s_delayBufR));

    s_flgPrevOutL = 0.0f;
    s_flgPrevOutR = 0.0f;
}

void Trem_Jet_process(float *data,
                      uint16_t frameSize,
                      uint16_t *knob,
                      uchar *bypassType,
                      uchar *moduleSwitch,
                      uint16_t *tapTempo,
                      uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_targetFlgDepth = (float)knob[0] * kInv255;

    float flgRateF = (float)knob[1];
    s_flgRateKnob = flgRateF;
    int32_t flgRateIdx = (int32_t)flgRateF;

    s_targetFeedback = (float)knob[2] * kInv255;
    s_targetTrmDepth = (float)knob[3] * kInv255;

    float trmRateF = (float)knob[4];
    s_trmRateKnob = trmRateF;
    int32_t trmRateIdx = (int32_t)trmRateF;

    float flgSyncF = (float)knob[5];
    s_flgSyncKnob = flgSyncF;
    int32_t flgSyncOn = (int32_t)flgSyncF;

    float trmSyncF = (float)knob[6];
    s_trmSyncKnob = trmSyncF;
    int32_t trmSyncOn = (int32_t)trmSyncF;

    uint16_t tapMs = *tapTempo;

    float targetFlgFreq = trem_jet_calc_lfo_freq(flgRateIdx, flgSyncOn, tapMs);
    float targetTrmFreq = trem_jet_calc_lfo_freq(trmRateIdx, trmSyncOn, tapMs);

    const float slewCoeff = 0.00022676f;
    float flgDepthStep = (s_targetFlgDepth - s_curFlgDepth) * slewCoeff;
    float flgFreqStep  = (targetFlgFreq - s_curFlgFreq) * slewCoeff;
    float fbStep       = (s_targetFeedback - s_curFeedback) * slewCoeff;
    float trmDepthStep = (s_targetTrmDepth - s_curTrmDepth) * slewCoeff;
    float trmFreqStep  = (targetTrmFreq - s_curTrmFreq) * slewCoeff;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float inL = data[i];

        s_curFlgDepth += flgDepthStep;
        s_curFlgFreq  += flgFreqStep;
        s_curFeedback += fbStep;
        s_curTrmDepth += trmDepthStep;
        s_curTrmFreq  += trmFreqStep;

        float flgPeriod = 1.0f / s_curFlgFreq;
        float trmPeriod = 1.0f / s_curTrmFreq;

        float flgSinL = sinf(s_curFlgFreq * 6.283185f * (float)s_flgLfoIdx);
        float flgSinR = -flgSinL;
        float trmSin  = sinf(s_curTrmFreq * 6.283185f * (float)s_trmLfoIdx);

        s_flgLfoIdx++;
        if ((float)s_flgLfoIdx >= flgPeriod) {
            s_flgLfoIdx = 0;
        }

        s_trmLfoIdx++;
        if ((float)s_trmLfoIdx >= trmPeriod) {
            s_trmLfoIdx = 0;
        }

        float flgSpan = 13.0f + s_curFlgDepth * 119.0f;
        float flgInL  = trem_jet_clamp_fb(inL + s_flgPrevOutL * s_curFeedback);
        float flgInR  = trem_jet_clamp_fb(inL + s_flgPrevOutR * s_curFeedback);

        float trmLfo  = (trmSin + 1.0f) * 0.5f;
        float flgLfoL = (flgSinL + 1.0f) * 0.5f;
        float flgLfoR = (flgSinR + 1.0f) * 0.5f;

        float delayL = 44.1f + flgSpan * flgLfoL;
        float delayR = 44.1f + flgSpan * flgLfoR;

        float flgOutL = trem_jet_delay_step(s_delayBufL, &s_writeIdx[0], &s_readIdx[0], flgInL, delayL);
        s_flgPrevOutL = flgOutL;

        float flgOutR = trem_jet_delay_step(s_delayBufR, &s_writeIdx[1], &s_readIdx[1], flgInR, delayR);
        s_flgPrevOutR = flgOutR;

        float dryScaled = inL * 0.8f;
        float flgMixL = (float)(0.7 * (double)flgOutL + (double)dryScaled);
        float flgMixR = (float)(0.7 * (double)flgOutR + (double)dryScaled);

        float trmDry = 1.0f - s_curTrmDepth;
        float outL = trmDry * flgMixL + (flgMixL * trmLfo) * s_curTrmDepth;
        float outR = trmDry * flgMixR + (flgMixR * trmLfo) * s_curTrmDepth;

        data[i]     = outL;
        data[i + 1] = outR;
    }
}
