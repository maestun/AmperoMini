/*
 * Ampero Mini DSP Effect Plugin (Decompiled): Jetter (internal: Jetter)
 * Primary slot: FX3_MOD[5] (size 3840B)
 *   ITCM base: 0x00040400 | DTCM base: 0x2001E000 (FX3_MOD_RAM) | SDRAM: 0x80800000 (unused)
 *   init: 0x000408F9 | process: 0x0004099D
 * Alternate slots:
 *   FX1[42]     (ITCM=0x00023800, DTCM=0x20016C00, SDRAM=0x80780000, init=0x00023CF9, proc=0x00023D9D, 3840B)
 *   FX2_DRV[42] (ITCM=0x00029C00, DTCM=0x20019000, SDRAM=0x803E0000, init=0x0002A0F9, proc=0x0002A19D, 3840B)
 */

#include "../decompiled_effect_common.h"

/* Plugin-local constant (PLUGIN+0xE68 = 0x3B808081 = 1.0f / 255.0f) */
static const float kInv255 = 0.003921569f;

/*
 * DTCM state layout (FX3_MOD_RAM base 0x2001E000):
 *   +0x00 s_lfoPhaseIdx    (int32_t LFO sample counter)
 *   +0x04 s_targetRate     (target LFO cycles/sample)
 *   +0x08 s_curRate        (smoothed LFO cycles/sample)
 *   +0x0C s_prevWetL       (previous left delay tap output for feedback)
 *   +0x10 s_prevWetR       (previous right delay tap output for feedback)
 *   +0x14 s_targetDepth    (knob[0] / 255.0f)
 *   +0x18 s_curDepth       (smoothed Depth 0..1)
 *   +0x1C s_targetRateRaw  ((float)knob[1])
 *   +0x20 s_initRateRaw    ((float)knob[1], set in init)
 *   +0x24 s_targetPreDelay (knob[2] / 255.0f)
 *   +0x28 s_curPreDelay    (smoothed Pre Delay 0..1)
 *   +0x2C s_targetFeedback (knob[3] / 255.0f)
 *   +0x30 s_curFeedback    (smoothed Feedback 0..1)
 *   +0x34 s_targetSync     ((float)knob[4])
 *   +0x38 s_initSync       ((float)knob[4], set in init)
 *   +0x3C s_writeIdx[2]    (circular buffer write indices, L & R)
 *   +0x44 s_readIdx[2]     (circular buffer read indices, L & R)
 *   +0x4C s_delayBufL[250] (left 250-sample delay line)
 *   +0x434 s_delayBufR[250](right 250-sample delay line)
 */
static int32_t s_lfoPhaseIdx;
static float   s_targetRate;
static float   s_curRate;
static float   s_prevWetL;
static float   s_prevWetR;
static float   s_targetDepth;
static float   s_curDepth;
static float   s_targetRateRaw;
static float   s_initRateRaw;
static float   s_targetPreDelay;
static float   s_curPreDelay;
static float   s_targetFeedback;
static float   s_curFeedback;
static float   s_targetSync;
static float   s_initSync;
static int32_t s_writeIdx[2];
static int32_t s_readIdx[2];
static float   s_delayBufL[250];
static float   s_delayBufR[250];

static float jetter_clamp_fb(float x)
{
    if (x > 1.7f) {
        return 1.7f;
    }
    if (x < -1.7f) {
        return -1.7f;
    }
    return x;
}

static float jetter_sync_mult(int32_t syncDiv)
{
    switch (syncDiv) {
        case 0:  return 4.0f;
        case 1:  return 2.0f;
        case 2:  return 3.0f;
        case 3:  return 4.0f / 3.0f;  /* 0x3FAAAAAA */
        case 4:  return 1.0f;
        case 5:  return 1.5f;
        case 6:  return 2.0f / 3.0f;  /* 0x3F2AAAAB */
        case 7:  return 0.5f;
        case 8:  return 0.75f;
        case 9:  return 1.0f / 3.0f;  /* 0x3EAAAAAA */
        case 10: return 0.25f;
        default: return 1.0f;
    }
}

static float jetter_delay_tap(float *buf,
                              int32_t *writeIdx,
                              int32_t *readIdx,
                              float inSample,
                              float delaySamples)
{
    int32_t intDelay = (int32_t)delaySamples;
    float frac = delaySamples - (float)intDelay;

    int32_t w = *writeIdx;
    buf[w] = inSample;
    w++;
    if (w > 249) {
        w = 0;
    }
    *writeIdx = w;

    int32_t r = w - intDelay;
    if (r < 0) {
        r += 250;
    }
    *readIdx = r;
    float y0 = buf[r];

    r--;
    if (r < 0) {
        r += 250;
    }
    *readIdx = r;
    float y1 = buf[r];

    return y1 * frac + y0 * (1.0f - frac);
}

void Jetter_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_curDepth    = (float)knob[0] * kInv255;
    s_initRateRaw = (float)knob[1];
    s_curPreDelay = (float)knob[2] * kInv255;
    s_curFeedback = (float)knob[3] * kInv255;
    s_initSync    = (float)knob[4];

    s_lfoPhaseIdx = 0;
    s_curRate     = 0.0f;
    s_writeIdx[0] = 0;
    s_writeIdx[1] = 0;
    s_readIdx[0]  = 0;
    s_readIdx[1]  = 0;

    memset(s_delayBufL, 0, sizeof(s_delayBufL));
    memset(s_delayBufR, 0, sizeof(s_delayBufR));

    s_prevWetL = 0.0f;
    s_prevWetR = 0.0f;
}

void Jetter_process(float *data,
                    uint16_t frameSize,
                    uint16_t *knob,
                    uchar *bypassType,
                    uchar *moduleSwitch,
                    uint16_t *tapTempo,
                    uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_targetDepth    = (float)knob[0] * kInv255;
    s_targetRateRaw  = (float)knob[1];
    int32_t rateIdx  = (int32_t)s_targetRateRaw;
    s_targetPreDelay = (float)knob[2] * kInv255;
    s_targetFeedback = (float)knob[3] * kInv255;
    s_targetSync     = (float)knob[4];
    int32_t syncOn   = (int32_t)s_targetSync;

    uint16_t tempoMs = *tapTempo;
    if (syncOn == 1) {
        float periodSamples = (float)tempoMs * 44.1f * jetter_sync_mult(rateIdx);
        s_targetRate = 1.0f / periodSamples;
    } else {
        s_targetRate = 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
    }

    const float kSmoothStep = 0.00022676f; /* 1.0f / 4410.0f */
    float stepDepth    = (s_targetDepth    - s_curDepth)    * kSmoothStep;
    float stepRate     = (s_targetRate     - s_curRate)     * kSmoothStep;
    float stepPreDelay = (s_targetPreDelay - s_curPreDelay) * kSmoothStep;
    float stepFeedback = (s_targetFeedback - s_curFeedback) * kSmoothStep;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int32_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float inL = data[i];

        s_curDepth    += stepDepth;
        s_curRate     += stepRate;
        s_curPreDelay += stepPreDelay;
        s_curFeedback += stepFeedback;

        float periodSamples = 1.0f / s_curRate;
        float lfoL = sinf(s_curRate * 6.283185f * (float)s_lfoPhaseIdx);
        float lfoR = -lfoL;

        s_lfoPhaseIdx++;
        if ((float)s_lfoPhaseIdx >= periodSamples) {
            s_lfoPhaseIdx = 0;
        }

        float baseDelay  = 5.0f + s_curPreDelay * 105.0f;
        float modSpan    = 13.0f + s_curDepth * 119.0f;
        float delayL     = baseDelay + modSpan * ((lfoL + 1.0f) * 0.5f);
        float delayR     = baseDelay + modSpan * ((lfoR + 1.0f) * 0.5f);

        /* Positive feedback into delay lines, hard-clipped to [-1.7, 1.7] */
        float fbInL = jetter_clamp_fb(inL + s_prevWetL * s_curFeedback);
        float fbInR = jetter_clamp_fb(inL + s_prevWetR * s_curFeedback);

        float wetL = jetter_delay_tap(s_delayBufL, &s_writeIdx[0], &s_readIdx[0], fbInL, delayL);
        s_prevWetL = wetL;

        float wetR = jetter_delay_tap(s_delayBufR, &s_writeIdx[1], &s_readIdx[1], fbInR, delayR);
        s_prevWetR = wetR;

        data[i]     = inL * 0.8f + wetL * 0.7f;
        data[i + 1] = inL * 0.8f + wetR * 0.7f;
    }
}
