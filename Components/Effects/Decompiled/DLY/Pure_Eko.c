/*
 * Effect:  Pure Eko (internal: PureEko)
 * Slot:    DLY[2] (ITCM=0x00045400, DTCM=0x20020800, SDRAM=0x80420000)
 * Entries: init=0x000455A5, process=0x00045685 (2176 bytes)
 *
 * Faithful C99 decompilation of the Ampero Mini ARM Cortex-M7 DSP plugin.
 * Clean stereo digital delay (20 ms .. 4000 ms, linear interpolation,
 * +/-2.0 hard limiter at delay input, constant-headroom wet/dry crossfade,
 * tap-tempo sync, and configurable bypass trail).
 */

#include "../decompiled_effect_common.h"

#define PURE_EKO_MAX_DELAY_SAMPLES 176400 /* 4.0 s @ 44.1 kHz */
#define PURE_EKO_MIN_DELAY_SAMPLES 882.0f /* 20 ms @ 44.1 kHz */
#define PURE_EKO_SMOOTH_COEFF      0.00022676f /* ~1 / 4410 (100 ms ramp) */
#define PURE_EKO_RAMP_STEP         0.0005f     /* 2000-sample de-click ramp */

/*
 * DTCM state layout (original base DLY_RAM = 0x20020800):
 *   +0x00  cleared          (uint8_t)
 *   +0x04  delayTarget      (float)
 *   +0x08  delayCur         (float)
 *   +0x0C  mixTarget        (float)
 *   +0x10  mixCur           (float)
 *   +0x14  fbTarget         (float)
 *   +0x18  fbCur            (float)
 *   +0x1C  timeTarget       (float)
 *   +0x20  timeCur          (float)
 *   +0x24  syncTarget       (float)
 *   +0x28  syncCur          (float)
 *   +0x2C  trailTarget      (float)
 *   +0x30  trailCur         (float)
 *   +0x34  rampTarget       (float)
 *   +0x38  rampGain         (float)
 *   +0x3C  writeIdx[2]      (int32_t[2])
 *   +0x44  readIdx[2]       (int32_t[2])
 *   +0x4C  sampleA[2]       (float[2])
 *   +0x54  sampleB[2]       (float[2])
 *   +0x5C  delayOut[2]      (float[2])
 */
static uint8_t s_cleared;
static float   s_delayTarget;
static float   s_delayCur;
static float   s_mixTarget;
static float   s_mixCur;
static float   s_fbTarget;
static float   s_fbCur;
static float   s_timeTarget;
static float   s_timeCur;
static float   s_syncTarget;
static float   s_syncCur;
static float   s_trailTarget;
static float   s_trailCur;
static float   s_rampTarget;
static float   s_rampGain;
static int32_t s_writeIdx[2];
static int32_t s_readIdx[2];
static float   s_sampleA[2];
static float   s_sampleB[2];
static float   s_delayOut[2];

/* SDRAM circular delay buffer (original base DLY_SDRAM = 0x80420000, 0x00158880 bytes) */
static float s_delayBuf[2][PURE_EKO_MAX_DELAY_SAMPLES];

/* sub_00045AC8: Convert Time/Sync/TapTempo into clamped delay length in samples */
static float pure_eko_calc_delay_samples(int32_t sync, int32_t timeParam, uint16_t tapTempo)
{
    float samples;

    if (sync == 1) {
        float mult = 1.0f;
        switch (timeParam) {
            case 0:  mult = 4.0f;          break; /* 1/1  */
            case 1:  mult = 2.0f;          break; /* 1/2  */
            case 2:  mult = 3.0f;          break; /* 1/2. */
            case 3:  mult = 1.33333325f;   break; /* 1/2T */
            case 4:  mult = 1.0f;          break; /* 1/4  */
            case 5:  mult = 1.5f;          break; /* 1/4. */
            case 6:  mult = 0.666666687f;  break; /* 1/4T */
            case 7:  mult = 0.5f;          break; /* 1/8  */
            case 8:  mult = 0.75f;         break; /* 1/8. */
            case 9:  mult = 0.333333313f;  break; /* 1/8T */
            case 10: mult = 0.25f;         break; /* 1/16 */
            default: mult = 1.0f;          break;
        }
        samples = ((float)tapTempo * 44.1f) * mult;
    } else {
        samples = (float)timeParam * 44.1f;
    }

    if (samples > (float)PURE_EKO_MAX_DELAY_SAMPLES) {
        return (float)PURE_EKO_MAX_DELAY_SAMPLES;
    }
    if (samples < PURE_EKO_MIN_DELAY_SAMPLES) {
        return PURE_EKO_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* sub_000459D4: Single-channel linearly interpolated circular delay line */
static float pure_eko_delay_line(int32_t ch, float x, float delaySamples)
{
    int32_t dInt = (int32_t)delaySamples;
    float   frac = delaySamples - (float)dInt;
    int32_t wIdx;
    int32_t rIdx;

    if (x >= 2.0f) {
        x = 2.0f;
    } else if (x < -2.0f) {
        x = -2.0f;
    }

    x *= s_rampGain;

    wIdx = s_writeIdx[ch];
    s_delayBuf[ch][wIdx] = x;
    wIdx++;
    if (wIdx > (PURE_EKO_MAX_DELAY_SAMPLES - 1)) {
        wIdx = 0;
    }
    s_writeIdx[ch] = wIdx;

    rIdx = wIdx - dInt;
    if (rIdx < 0) {
        rIdx += PURE_EKO_MAX_DELAY_SAMPLES;
    }
    s_readIdx[ch] = rIdx;
    s_sampleA[ch] = s_delayBuf[ch][rIdx];

    rIdx--;
    if (rIdx < 0) {
        rIdx += PURE_EKO_MAX_DELAY_SAMPLES;
    }
    s_readIdx[ch] = rIdx;
    s_sampleB[ch] = s_delayBuf[ch][rIdx];

    return s_sampleA[ch] * (1.0f - frac) + s_sampleB[ch] * frac;
}

static void pure_eko_update_ramp(void)
{
    float g = s_rampGain;
    float t = s_rampTarget;

    if (g != t) {
        if (t > g) {
            g += PURE_EKO_RAMP_STEP;
            if (g > t) {
                g = t;
            }
        } else {
            g -= PURE_EKO_RAMP_STEP;
            if (g < t) {
                g = t;
            }
        }
    }
    s_rampGain = g;
}

static void pure_eko_clear_delay(void)
{
    s_writeIdx[0] = 0;
    s_writeIdx[1] = 0;
    s_readIdx[0]  = 0;
    s_readIdx[1]  = 0;
    s_sampleA[0]  = 0.0f;
    s_sampleA[1]  = 0.0f;
    s_sampleB[0]  = 0.0f;
    s_sampleB[1]  = 0.0f;
    s_delayOut[0] = 0.0f;
    s_delayOut[1] = 0.0f;
    memset(s_delayBuf, 0, sizeof(s_delayBuf));
    s_cleared = 1;
}

/* Pure_Eko_init (0x000455A5) */
void Pure_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mixCur      = (float)knob[0] * d255;
    s_fbCur       = (float)knob[1] * d255;
    s_timeCur     = (float)knob[2];
    s_syncCur     = (float)knob[3];
    s_trailCur    = (float)knob[4];
    s_rampGain    = 0.0f;

    pure_eko_clear_delay();

    s_delayCur = pure_eko_calc_delay_samples((int32_t)s_syncCur,
                                             (int32_t)s_timeCur,
                                             tapTempo[0]);
}

/* Pure_Eko_process (0x00045685) */
void Pure_Eko_process(float *data,
                      uint16_t frameSize,
                      uint16_t *knob,
                      uchar *bypassType,
                      uchar *moduleSwitch,
                      uint16_t *tapTempo,
                      uint16_t *extParam)
{
    float mixStep;
    float fbStep;
    float delayStep;
    int32_t i;

    (void)bypassType;
    (void)extParam;

    s_mixTarget   = (float)knob[0] * d255;
    s_fbTarget    = (float)knob[1] * d255;
    s_timeTarget  = (float)knob[2];
    s_syncTarget  = (float)knob[3];
    s_trailTarget = (float)knob[4];
    s_rampTarget  = 1.0f;

    s_timeCur  = s_timeTarget;
    s_syncCur  = s_syncTarget;
    s_trailCur = s_trailTarget;

    s_delayTarget = pure_eko_calc_delay_samples((int32_t)s_syncTarget,
                                                (int32_t)s_timeTarget,
                                                tapTempo[0]);

    mixStep   = (s_mixTarget - s_mixCur) * PURE_EKO_SMOOTH_COEFF;
    fbStep    = (s_fbTarget - s_fbCur) * PURE_EKO_SMOOTH_COEFF;
    delayStep = (s_delayTarget - s_delayCur) * PURE_EKO_SMOOTH_COEFF;

    for (i = 0; i < (int32_t)frameSize; i += 2) {
        float dryL = data[i];
        float dryR = data[i + 1];

        s_mixCur += mixStep;
        s_fbCur  += fbStep;

        if (s_syncTarget == 1.0f) {
            s_delayCur = s_delayTarget;
        } else {
            s_delayCur += delayStep;
        }

        if (*moduleSwitch != 0) {
            float inL = dryL + s_delayOut[0] * s_fbCur;
            float inR = dryR + s_delayOut[1] * s_fbCur;
            float outL;
            float outR;

            s_delayOut[0] = pure_eko_delay_line(0, inL, s_delayCur);
            s_delayOut[1] = pure_eko_delay_line(1, inR, s_delayCur);

            pure_eko_update_ramp();

            if (s_mixCur < 0.5f) {
                outL = dryL + 2.0f * (s_delayOut[0] * s_mixCur);
                outR = dryR + 2.0f * (s_delayOut[1] * s_mixCur);
            } else {
                float dryGain = 1.0f - s_mixCur;
                outL = s_delayOut[0] + 2.0f * (dryGain * dryL);
                outR = s_delayOut[1] + 2.0f * (dryGain * dryR);
            }

            s_cleared   = 0;
            data[i]     = outL;
            data[i + 1] = outR;
        } else {
            if (s_trailCur == 1.0f) {
                float inL = s_delayOut[0] * s_fbCur;
                float inR = s_delayOut[1] * s_fbCur;
                float outL;
                float outR;

                s_delayOut[0] = pure_eko_delay_line(0, inL, s_delayCur);
                s_delayOut[1] = pure_eko_delay_line(1, inR, s_delayCur);

                pure_eko_update_ramp();

                if (s_mixCur < 0.5f) {
                    outL = dryL + 2.0f * (s_delayOut[0] * s_mixCur);
                    outR = dryR + 2.0f * (s_delayOut[1] * s_mixCur);
                } else {
                    outL = dryL + s_delayOut[0];
                    outR = dryR + s_delayOut[1];
                }

                data[i]     = outL;
                data[i + 1] = outR;
            } else if (s_trailCur == 0.0f && s_cleared == 0) {
                pure_eko_clear_delay();
                s_rampGain = 0.0f;
            }
        }
    }
}
