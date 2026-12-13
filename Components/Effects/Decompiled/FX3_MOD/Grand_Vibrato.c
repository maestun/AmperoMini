/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Grand Vibrato (internal: GrandVibrato)
 * Primary slot: FX3_MOD[10] (size 6808B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x000408F9 | process: 0x00040B99
 * Alternate slots:
 *   FX1[45]    (ITCM=0x00023800, DTCM=0x20016C00, SDRAM=0x80780000, init=0x00023CF9, proc=0x00023F99, 6808B)
 *   FX2_DRV[45](ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A0F9, proc=0x0002A399, 6808B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constants */
static const float kInv255 = 0.003921569f; /* PLUGIN+0x19B8 (0x3B808081) */

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000, 2756 bytes):
 *   +0x000 int32_t s_lfoIdx         (LFO sample counter)
 *   +0x004 float   s_targetLfoFreq  (cycles/sample)
 *   +0x008 float   s_curLfoFreq     (slewed cycles/sample)
 *   +0x00C float   s_targetDepth    (0.1f + knob[0] * kInv255 * 0.9f)
 *   +0x010 float   s_curDepth       (slewed Depth, ±0.001f/block)
 *   +0x014 float   s_rateKnob       ((float)knob[1], set in process)
 *   +0x018 float   s_initRateKnob   ((float)knob[1], set in init)
 *   +0x01C float   s_targetVol      (knob[2] * kInv255)
 *   +0x020 float   s_curVol         (slewed Volume)
 *   +0x024 float   s_syncKnob       ((float)knob[3], set in process)
 *   +0x028 float   s_initSyncKnob   ((float)knob[3], set in init)
 *   +0x02C int32_t s_writeIdx[2]    (circular delay write indices L/R)
 *   +0x034 int32_t s_readIdx[2]     (circular delay read indices L/R)
 *   +0x03C .. +0x05B: Filter 1 (1st-order mono input HPF: b[2], a[2], x[2], y[2])
 *   +0x05C .. +0x08B: Filter 2 (1st-order stereo Depth-dependent LPF: b[2], a[2], xL/R[2], yL/R[2])
 *   +0x08C float   s_delayBufL[300] (L modulated delay buffer, 1200 bytes)
 *   +0x53C float   s_delayBufR[300] (R modulated delay buffer, 1200 bytes)
 *   +0x9EC .. +0xA4B: Filter 3 (3rd-order stereo pre-delay IIR: b[4], a[4], xL/R[4], yL/R[4])
 *   +0xA4C .. +0xAC3: Filter 4 (4th-order stereo post-delay IIR: b[5], a[5], xL/R[5], yL/R[5])
 */
static int32_t s_lfoIdx;
static float s_targetLfoFreq;
static float s_curLfoFreq;
static float s_targetDepth;
static float s_curDepth;
static float s_rateKnob;
static float s_initRateKnob;
static float s_targetVol;
static float s_curVol;
static float s_syncKnob;
static float s_initSyncKnob;
static int32_t s_writeIdx[2];
static int32_t s_readIdx[2];

/* Filter 1: 1st-order mono input filter */
static float s_f1B[2];
static float s_f1A[2];
static float s_f1X[2];
static float s_f1Y[2];

/* Filter 2: 1st-order stereo Depth-dependent LPF */
static float s_f2B[2];
static float s_f2A[2];
static float s_f2XL[2];
static float s_f2YL[2];
static float s_f2XR[2];
static float s_f2YR[2];

/* Modulated delay buffers */
static float s_delayBufL[300];
static float s_delayBufR[300];

/* Filter 3: 3rd-order stereo pre-delay filter */
static float s_f3B[4];
static float s_f3A[4];
static float s_f3XL[4];
static float s_f3YL[4];
static float s_f3XR[4];
static float s_f3YR[4];

/* Filter 4: 4th-order stereo post-delay filter */
static float s_f4B[5];
static float s_f4A[5];
static float s_f4XL[5];
static float s_f4YL[5];
static float s_f4XR[5];
static float s_f4YR[5];

static float grand_vibrato_sync_mult(int32_t rateIdx)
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

static void grand_vibrato_update_f2_coeffs(float depth)
{
    s_f2B[0] = 0.605526f;
    s_f2B[1] = 0.605526f;
    s_f2A[0] = depth + 2.605526f;
    s_f2A[1] = -depth - 1.394474f;
}

/* Direct Form I IIR step for orders 1..4 */
static float grand_vibrato_iir_step(float in,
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

static float grand_vibrato_delay_step(float buf[300],
                                      int32_t *writeIdx,
                                      int32_t *readIdx,
                                      float inSample,
                                      float delaySamples)
{
    buf[*writeIdx] = inSample;
    (*writeIdx)++;
    if (*writeIdx >= 300) {
        *writeIdx = 0;
    }

    int32_t intDelay = (int32_t)delaySamples;
    float frac = delaySamples - (float)intDelay;

    int32_t idx = *writeIdx - intDelay;
    if (idx < 0) {
        idx += 300;
    }
    *readIdx = idx;
    float s0 = buf[idx];

    idx--;
    if (idx < 0) {
        idx += 300;
    }
    *readIdx = idx;
    float s1 = buf[idx];

    return s1 * frac + s0 * (1.0f - frac);
}

void Grand_Vibrato_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curDepth     = 0.1f + ((float)knob[0] * kInv255) * 0.9f;
    s_initRateKnob = (float)knob[1];
    s_curVol       = (float)knob[2] * kInv255;
    s_initSyncKnob = (float)knob[3];

    s_lfoIdx      = 0;
    s_curLfoFreq  = 0.0f;
    s_writeIdx[0] = 0;
    s_writeIdx[1] = 0;
    s_readIdx[0]  = 0;
    s_readIdx[1]  = 0;

    memset(s_delayBufL, 0, sizeof(s_delayBufL));
    memset(s_delayBufR, 0, sizeof(s_delayBufR));

    memset(s_f1X, 0, sizeof(s_f1X));
    memset(s_f1Y, 0, sizeof(s_f1Y));

    memset(s_f2XL, 0, sizeof(s_f2XL));
    memset(s_f2YL, 0, sizeof(s_f2YL));
    memset(s_f2XR, 0, sizeof(s_f2XR));
    memset(s_f2YR, 0, sizeof(s_f2YR));

    memset(s_f3XL, 0, sizeof(s_f3XL));
    memset(s_f3YL, 0, sizeof(s_f3YL));
    memset(s_f3XR, 0, sizeof(s_f3XR));
    memset(s_f3YR, 0, sizeof(s_f3YR));

    memset(s_f4XL, 0, sizeof(s_f4XL));
    memset(s_f4YL, 0, sizeof(s_f4YL));
    memset(s_f4XR, 0, sizeof(s_f4XR));
    memset(s_f4YR, 0, sizeof(s_f4YR));

    /* Filter 1: 1st-order input HPF */
    s_f1B[0] =  47.88689f;
    s_f1B[1] = -47.88208f;
    s_f1A[0] =  1.0f;
    s_f1A[1] = -0.995187f;

    /* Filter 3: 3rd-order pre-delay filter */
    s_f3B[0] =  0.1231729f;
    s_f3B[1] =  0.1405277f;
    s_f3B[2] = -0.08846341f;
    s_f3B[3] = -0.1058182f;
    s_f3A[0] =  1.0f;
    s_f3A[1] = -1.365546f;
    s_f3A[2] =  0.7855644f;
    s_f3A[3] = -0.1978773f;

    /* Filter 2: 1st-order depth-dependent LPF */
    grand_vibrato_update_f2_coeffs(s_curDepth);

    /* Filter 4: 4th-order post-delay filter */
    s_f4B[0] =  0.0257303f;
    s_f4B[1] =  0.1029212f;
    s_f4B[2] =  0.1543818f;
    s_f4B[3] =  0.1029212f;
    s_f4B[4] =  0.0257303f;
    s_f4A[0] =  1.0f;
    s_f4A[1] = -0.09892656f;
    s_f4A[2] = -0.2396467f;
    s_f4A[3] = -0.106889f;
    s_f4A[4] = -0.1428529f;
}

void Grand_Vibrato_process(float *data,
                           uint16_t frameSize,
                           uint16_t *knob,
                           uchar *bypassType,
                           uchar *moduleSwitch,
                           uint16_t *tapTempo,
                           uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    float targetDepth = 0.1f + ((float)knob[0] * kInv255) * 0.9f;
    s_targetDepth = targetDepth;

    float rateF = (float)knob[1];
    s_rateKnob = rateF;
    int32_t rateIdx = (int32_t)rateF;

    float targetVol = (float)knob[2] * kInv255;
    s_targetVol = targetVol;

    float syncF = (float)knob[3];
    s_syncKnob = syncF;
    int32_t syncOn = (int32_t)syncF;

    uint16_t tapMs = *tapTempo;

    float targetFreq;
    if (syncOn == 1) {
        float mult = grand_vibrato_sync_mult(rateIdx);
        targetFreq = 1.0f / ((float)tapMs * 44.1f * mult);
    } else {
        targetFreq = 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
    }
    s_targetLfoFreq = targetFreq;

    float depthCur = s_curDepth;
    if (depthCur != targetDepth) {
        if (targetDepth > depthCur) {
            depthCur += 0.001f;
            if (depthCur > targetDepth) {
                depthCur = targetDepth;
            }
        } else {
            depthCur -= 0.001f;
            if (depthCur < targetDepth) {
                depthCur = targetDepth;
            }
        }
    }
    s_curDepth = depthCur;

    const float slewCoeff = 0.00022676f;
    float freqStep = (targetFreq - s_curLfoFreq) * slewCoeff;
    float volStep  = (targetVol - s_curVol) * slewCoeff;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        if (s_curDepth != s_targetDepth) {
            grand_vibrato_update_f2_coeffs(s_curDepth);
        }

        s_curLfoFreq += freqStep;
        s_curVol     += volStep;

        float inScaled = data[i] * 0.3f * s_curVol;

        /* Filter 1: 1st-order mono input stage */
        float f1Out = grand_vibrato_iir_step(inScaled, s_f1B, s_f1A, s_f1X, s_f1Y, 1);

        /* Feedback sum into 3rd-order pre-delay filter (Filter 3) */
        float fbGain = 0.5f + s_curDepth * 0.3f;
        float f3InL  = f1Out + s_f4YL[0] * fbGain;
        float f3InR  = f1Out + s_f4YR[0] * fbGain;

        float f3OutL = grand_vibrato_iir_step(f3InL, s_f3B, s_f3A, s_f3XL, s_f3YL, 3);
        float f3OutR = grand_vibrato_iir_step(f3InR, s_f3B, s_f3A, s_f3XR, s_f3YR, 3);

        /* Anti-phase sine LFO */
        float periodSamples = 1.0f / s_curLfoFreq;
        float lfoSin = sinf(s_curLfoFreq * 6.283185f * (float)s_lfoIdx);
        float lfoNeg = -lfoSin;

        s_lfoIdx++;
        if ((float)s_lfoIdx >= periodSamples) {
            s_lfoIdx = 0;
        }

        float lfoL = (lfoSin + 1.0f) * 0.5f;
        float lfoR = (lfoNeg + 1.0f) * 0.5f;

        float delayL = 80.0f + (float)(2.0 + 0.5 * (double)(174.0f * lfoL * s_curDepth));
        float delayR = 80.0f + (float)(2.0 + 0.5 * (double)(174.0f * lfoR * s_curDepth));

        /* Modulated delay lines */
        float dlyL = grand_vibrato_delay_step(s_delayBufL, &s_writeIdx[0], &s_readIdx[0], f3OutL, delayL);
        float dlyR = grand_vibrato_delay_step(s_delayBufR, &s_writeIdx[1], &s_readIdx[1], f3OutR, delayR);

        /* Filter 2 (1st-order depth-dependent LPF) -> Filter 4 (4th-order LPF) */
        float f2OutL = grand_vibrato_iir_step(dlyL, s_f2B, s_f2A, s_f2XL, s_f2YL, 1);
        float f2OutR = grand_vibrato_iir_step(dlyR, s_f2B, s_f2A, s_f2XR, s_f2YR, 1);

        float f4OutL = grand_vibrato_iir_step(f2OutL, s_f4B, s_f4A, s_f4XL, s_f4YL, 4);
        float f4OutR = grand_vibrato_iir_step(f2OutR, s_f4B, s_f4A, s_f4XR, s_f4YR, 4);

        data[i]     = f4OutL * 0.68f + f1Out * 0.066666f;
        data[i + 1] = f4OutR * 0.68f + f1Out * 0.066666f;
    }
}
