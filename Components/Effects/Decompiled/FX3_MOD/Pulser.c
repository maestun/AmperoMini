/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Pulser (internal: Pulser)
 * Primary slot: FX3_MOD[9] (size 4928B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x000408F9 | process: 0x00040BE1
 * Alternate slots:
 *   FX1[44]    (ITCM=0x00023800, DTCM=0x20016C00, SDRAM=0x80780000, init=0x00023CF9, proc=0x00023FE1, 4928B)
 *   FX2_DRV[44](ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A0F9, proc=0x0002A3E1, 4928B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constants */
static const float kInv255 = 0.003921569f; /* PLUGIN+0x12C0 (0x3B808081) */

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000, 1236 bytes):
 *   +0x000 int32_t s_lfoIdx        (LFO sample counter)
 *   +0x004 float   s_targetLfoFreq (cycles/sample)
 *   +0x008 float   s_curLfoFreq    (slewed cycles/sample)
 *   +0x00C float   s_targetDepth   (knob[0] * kInv255)
 *   +0x010 float   s_curDepth      (slewed Depth)
 *   +0x014 float   s_rateKnob      ((float)knob[1], set in process)
 *   +0x018 float   s_initRateKnob  ((float)knob[1], set in init)
 *   +0x01C float   s_syncKnob      ((float)knob[2], set in process)
 *   +0x020 float   s_initSyncKnob  ((float)knob[2], set in init)
 *   +0x024 int32_t s_writeIdx[2]   (circular delay write indices L/R)
 *   +0x02C int32_t s_readIdx[2]    (circular delay read indices L/R)
 *   +0x034 float   s_delayBufL[100](L modulated delay buffer, 400 bytes)
 *   +0x1C4 float   s_delayBufR[100](R modulated delay buffer, 400 bytes)
 *   +0x354 .. +0x383: Pre-delay IIR Filter 1 (2nd order: b[3], a[3], x[3], y[3])
 *   +0x384 .. +0x3B3: Pre-delay IIR Filter 2 (2nd order: b[3], a[3], x[3], y[3])
 *   +0x3B4 .. +0x42B: Post-delay stereo IIR Filter 3 (4th order: b[5], a[5], xL[5], yL[5], xR[5], yR[5])
 *   +0x42C .. +0x473: Post-delay stereo IIR Filter 4 (2nd order: b[3], a[3], xL[3], yL[3], xR[3], yR[3])
 *   +0x474 .. +0x4D3: Post-delay stereo IIR Filter 5 (3rd order: b[4], a[4], xL[4], yL[4], xR[4], yR[4])
 */
static int32_t s_lfoIdx;
static float s_targetLfoFreq;
static float s_curLfoFreq;
static float s_targetDepth;
static float s_curDepth;
static float s_rateKnob;
static float s_initRateKnob;
static float s_syncKnob;
static float s_initSyncKnob;
static int32_t s_writeIdx[2];
static int32_t s_readIdx[2];
static float s_delayBufL[100];
static float s_delayBufR[100];

/* Pre-delay mono IIR filters */
static float s_preB1[3];
static float s_preA1[3];
static float s_preX1[3];
static float s_preY1[3];

static float s_preB2[3];
static float s_preA2[3];
static float s_preX2[3];
static float s_preY2[3];

/* Post-delay stereo IIR filters (L/R share coefficients) */
static float s_postB3[5];
static float s_postA3[5];
static float s_postX3L[5];
static float s_postY3L[5];
static float s_postX3R[5];
static float s_postY3R[5];

static float s_postB4[3];
static float s_postA4[3];
static float s_postX4L[3];
static float s_postY4L[3];
static float s_postX4R[3];
static float s_postY4R[3];

static float s_postB5[4];
static float s_postA5[4];
static float s_postX5L[4];
static float s_postY5L[4];
static float s_postX5R[4];
static float s_postY5R[4];

static float pulser_sync_mult(int32_t rateIdx)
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

/* Direct Form I IIR step for orders 2..4 */
static float pulser_iir_step(float in,
                             const float *b,
                             const float *a,
                             float *x,
                             float *y,
                             int32_t order)
{
    x[0] = in;
    float acc = x[0] * b[0];
    for (int32_t k = 1; k <= order; k++) {
        acc += x[k] * b[k];
    }
    for (int32_t k = 1; k <= order; k++) {
        acc -= y[k] * a[k];
    }
    float out = acc / a[0];
    y[0] = out;

    for (int32_t k = order; k >= 1; k--) {
        x[k] = x[k - 1];
        y[k] = y[k - 1];
    }
    return out;
}

static float pulser_delay_step(float buf[100],
                                 int32_t *writeIdx,
                                 int32_t *readIdx,
                                 float inSample,
                                 float delaySamples)
{
    buf[*writeIdx] = inSample;
    (*writeIdx)++;
    if (*writeIdx > 99) {
        *writeIdx = 0;
    }

    int32_t intDelay = (int32_t)delaySamples;
    float frac = delaySamples - (float)intDelay;

    int32_t idx = *writeIdx - intDelay;
    if (idx < 0) {
        idx += 100;
    }
    *readIdx = idx;
    float s0 = buf[idx];

    idx--;
    if (idx < 0) {
        idx += 100;
    }
    *readIdx = idx;
    float s1 = buf[idx];

    return s1 * frac + s0 * (1.0f - frac);
}

void Pulser_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curDepth     = (float)knob[0] * kInv255;
    s_initRateKnob = (float)knob[1];
    s_initSyncKnob = (float)knob[2];

    s_lfoIdx      = 0;
    s_curLfoFreq  = 0.0f;
    s_writeIdx[0] = 0;
    s_writeIdx[1] = 0;
    s_readIdx[0]  = 0;
    s_readIdx[1]  = 0;

    memset(s_delayBufL, 0, sizeof(s_delayBufL));
    memset(s_delayBufR, 0, sizeof(s_delayBufR));

    memset(s_preX1, 0, sizeof(s_preX1));
    memset(s_preY1, 0, sizeof(s_preY1));
    memset(s_preX2, 0, sizeof(s_preX2));
    memset(s_preY2, 0, sizeof(s_preY2));

    memset(s_postX3L, 0, sizeof(s_postX3L));
    memset(s_postY3L, 0, sizeof(s_postY3L));
    memset(s_postX3R, 0, sizeof(s_postX3R));
    memset(s_postY3R, 0, sizeof(s_postY3R));

    memset(s_postX4L, 0, sizeof(s_postX4L));
    memset(s_postY4L, 0, sizeof(s_postY4L));
    memset(s_postX4R, 0, sizeof(s_postX4R));
    memset(s_postY4R, 0, sizeof(s_postY4R));

    memset(s_postX5L, 0, sizeof(s_postX5L));
    memset(s_postY5L, 0, sizeof(s_postY5L));
    memset(s_postX5R, 0, sizeof(s_postX5R));
    memset(s_postY5R, 0, sizeof(s_postY5R));

    /* Pre-delay Filter 1 (2nd-order) */
    s_preB1[0] = -5.389611f;
    s_preB1[1] = -0.3199824f;
    s_preB1[2] =  5.069628f;
    s_preA1[0] =  1.0f;
    s_preA1[1] =  0.1230826f;
    s_preA1[2] = -0.4831178f;

    /* Pre-delay Filter 2 (2nd-order) */
    s_preB2[0] = 0.690354f;
    s_preB2[1] = 1.380708f;
    s_preB2[2] = 0.690354f;
    s_preA2[0] = 1.0f;
    s_preA2[1] = 0.8758876f;
    s_preA2[2] = 0.8855283f;

    /* Post-delay Filter 3 (4th-order) */
    s_postB3[0] =  0.1167112f;
    s_postB3[1] =  0.2334224f;
    s_postB3[2] =  0.0f;
    s_postB3[3] = -0.2334224f;
    s_postB3[4] = -0.1167112f;
    s_postA3[0] =  1.0f;
    s_postA3[1] = -1.247839f;
    s_postA3[2] =  0.6399807f;
    s_postA3[3] = -0.5399928f;
    s_postA3[4] =  0.1492166f;

    /* Post-delay Filter 4 (2nd-order) */
    s_postB4[0] = 0.5103133f;
    s_postB4[1] = 1.020627f;
    s_postB4[2] = 0.5103133f;
    s_postA4[0] = 1.0f;
    s_postA4[1] = 0.40133f;
    s_postA4[2] = 0.639923f;

    /* Post-delay Filter 5 (3rd-order) */
    s_postB5[0] = -0.1931397f;
    s_postB5[1] =  0.137938f;
    s_postB5[2] =  0.1931397f;
    s_postB5[3] = -0.137938f;
    s_postA5[0] =  1.0f;
    s_postA5[1] = -0.9852522f;
    s_postA5[2] = -0.909152f;
    s_postA5[3] =  0.8949369f;
}

void Pulser_process(float *data,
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

    float syncF = (float)knob[2];
    s_syncKnob = syncF;
    int32_t syncOn = (int32_t)syncF;

    uint16_t tapMs = *tapTempo;

    float targetFreq;
    if (syncOn == 1) {
        float mult = pulser_sync_mult(rateIdx);
        targetFreq = 1.0f / ((float)tapMs * 44.1f * mult);
    } else {
        targetFreq = 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
    }

    s_targetLfoFreq = targetFreq;

    const float slewCoeff = 0.00022676f;
    float depthStep = (s_targetDepth - s_curDepth) * slewCoeff;
    float freqStep  = (targetFreq - s_curLfoFreq) * slewCoeff;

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

        float periodSamples = 1.0f / s_curLfoFreq;
        float lfoSin = sinf(s_curLfoFreq * 6.283185f * (float)s_lfoIdx);
        float lfoNeg = -lfoSin;

        s_lfoIdx++;
        if ((float)s_lfoIdx >= periodSamples) {
            s_lfoIdx = 0;
        }

        float modR = (lfoNeg + 1.0f) * 0.5f * 69.0f;
        float modL = (lfoSin + 1.0f) * 0.5f * 69.0f;

        float delayR = 20.0f + modR * s_curDepth;
        float delayL = 20.0f + modL * s_curDepth;

        /* Pre-delay mono shaping filters (2nd-order -> 2nd-order) */
        float pre1 = pulser_iir_step(inL, s_preB1, s_preA1, s_preX1, s_preY1, 2);
        float pre2 = pulser_iir_step(pre1, s_preB2, s_preA2, s_preX2, s_preY2, 2);

        /* Dual anti-phase modulated delay lines (L and R) */
        float dlyL = pulser_delay_step(s_delayBufL, &s_writeIdx[0], &s_readIdx[0], pre2, delayL);
        float dlyR = pulser_delay_step(s_delayBufR, &s_writeIdx[1], &s_readIdx[1], pre2, delayR);

        /* Post-delay stereo shaping cascade (4th-order -> 2nd-order -> 3rd-order) */
        float eq3L = pulser_iir_step(dlyL, s_postB3, s_postA3, s_postX3L, s_postY3L, 4);
        float eq3R = pulser_iir_step(dlyR, s_postB3, s_postA3, s_postX3R, s_postY3R, 4);

        float eq4L = pulser_iir_step(eq3L, s_postB4, s_postA4, s_postX4L, s_postY4L, 2);
        float eq4R = pulser_iir_step(eq3R, s_postB4, s_postA4, s_postX4R, s_postY4R, 2);

        float outL = pulser_iir_step(eq4L, s_postB5, s_postA5, s_postX5L, s_postY5L, 3);
        float outR = pulser_iir_step(eq4R, s_postB5, s_postA5, s_postX5R, s_postY5R, 3);

        data[i]     = outL;
        data[i + 1] = outR;
    }
}
