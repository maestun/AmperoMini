/*
 * Effect:  Analog Eko (internal: AnalogEko)
 * Slot:    DLY[3] (ITCM=0x00045400, DTCM=0x20020800, SDRAM=0x80420000)
 * Entries: init=0x000455A5, process=0x00045735 (3648 bytes)
 *
 * Faithful C99 decompilation of the Ampero Mini ARM Cortex-M7 DSP plugin.
 * True-stereo analog-voiced delay (20 ms .. 4000 ms, 10x slower delay-time
 * pitch slew, custom 256-entry feedback curve, +/-1.7 limiter, dual cascaded
 * 2nd-order Butterworth LPFs with feedback tapped between LPF1 and LPF2,
 * constant-headroom crossfade, tap-tempo sync, and bypass trail).
 */

#include "../decompiled_effect_common.h"

#define ANALOG_EKO_MAX_DELAY_SAMPLES 176400 /* 4.0 s @ 44.1 kHz */
#define ANALOG_EKO_MIN_DELAY_SAMPLES 882.0f /* 20 ms @ 44.1 kHz */
#define ANALOG_EKO_SMOOTH_COEFF      0.00022676f /* ~1 / 4410 (100 ms) */
#define ANALOG_EKO_TIME_SLEW_SCALE   0.1f        /* 10x slower time glide */
#define ANALOG_EKO_RAMP_STEP         0.0005f     /* 2000-sample de-click ramp */

/* Feedback taper LUT from PLUGIN+0x9A8 (0x00045DA8, 256 int32 entries) */
static const int32_t s_fbCurve[256] = {
      0,   0,   1,   1,   2,   2,   3,   3,   4,   4,   5,   5,   6,   6,   7,   7,
      8,   8,   9,   9,  10,  11,  11,  12,  12,  13,  14,  14,  15,  15,  16,  17,
     17,  18,  19,  19,  20,  21,  21,  22,  23,  23,  24,  25,  26,  26,  27,  28,
     29,  29,  30,  31,  32,  32,  33,  34,  35,  35,  36,  37,  38,  39,  39,  40,
     41,  42,  43,  44,  44,  45,  46,  47,  48,  49,  50,  51,  51,  52,  53,  54,
     55,  56,  57,  58,  59,  60,  61,  61,  62,  63,  64,  65,  66,  67,  68,  69,
     70,  71,  72,  73,  74,  75,  76,  77,  78,  79,  80,  81,  82,  83,  84,  85,
     86,  87,  88,  89,  90,  91,  93,  94,  95,  96,  97,  98,  99, 100, 101, 102,
    103, 104, 105, 107, 108, 109, 110, 111, 112, 113, 114, 115, 117, 118, 119, 120,
    121, 122, 123, 124, 126, 127, 128, 129, 130, 131, 133, 134, 135, 136, 137, 138,
    140, 141, 142, 143, 144, 145, 147, 148, 149, 150, 151, 153, 154, 155, 156, 157,
    159, 160, 161, 162, 163, 165, 166, 167, 168, 169, 171, 172, 173, 174, 175, 177,
    178, 179, 180, 182, 183, 184, 185, 186, 188, 189, 190, 191, 193, 194, 195, 196,
    197, 199, 200, 201, 202, 204, 205, 206, 207, 208, 210, 211, 212, 213, 215, 216,
    217, 218, 220, 221, 222, 223, 224, 226, 227, 228, 229, 231, 232, 233, 234, 236,
    237, 238, 239, 240, 242, 243, 244, 245, 247, 248, 249, 250, 251, 253, 254, 255
};

/*
 * DTCM state layout (original base DLY_RAM = 0x20020800):
 *   +0x00  cleared          (uint8_t)
 *   +0x04  delayTarget      (float)
 *   +0x08  delayCur         (float)
 *   +0x0C  sampleA_tmp      (float)
 *   +0x10  timeVal          (float)
 *   +0x14  syncVal          (float)
 *   +0x18  mixTarget        (float)
 *   +0x1C  mixCur           (float)
 *   +0x20  fbTarget         (float)
 *   +0x24  fbCur            (float)
 *   +0x28  trailTarget      (float)
 *   +0x2C  trailCur         (float)
 *   +0x30  rampTarget       (float)
 *   +0x34  rampGain         (float)
 *   +0x38  readIdx[2]       (int32_t[2])
 *   +0x40  writeIdx[2]      (int32_t[2])
 *   +0x48  fbOut[2]         (float[2])   -- LPF1 output fed back to delay input
 *   +0x50  sampleB_tmp[2]   (float[2])
 *   +0x58  lpf1_a[2]        (float[2])
 *   +0x60  lpf2_a[2]        (float[2])
 *   +0x68  lpf1_b[3]        (float[3])
 *   +0x74  lpf1_x[2][3]     (float[2][3])
 *   +0x8C  lpf1_y[2][3]     (float[2][3])
 *   +0xA4  lpf2_b[3]        (float[3])
 *   +0xB0  lpf2_x[2][3]     (float[2][3])
 *   +0xC8  lpf2_y[2][3]     (float[2][3])
 */
static uint8_t s_cleared;
static float   s_delayTarget;
static float   s_delayCur;
static float   s_sampleATmp;
static float   s_timeVal;
static float   s_syncVal;
static float   s_mixTarget;
static float   s_mixCur;
static float   s_fbTarget;
static float   s_fbCur;
static float   s_trailTarget;
static float   s_trailCur;
static float   s_rampTarget;
static float   s_rampGain;
static int32_t s_readIdx[2];
static int32_t s_writeIdx[2];
static float   s_fbOut[2];
static float   s_sampleBTmp[2];
static float   s_lpf1A[2];
static float   s_lpf2A[2];
static float   s_lpf1B[3];
static float   s_lpf1X[2][3];
static float   s_lpf1Y[2][3];
static float   s_lpf2B[3];
static float   s_lpf2X[2][3];
static float   s_lpf2Y[2][3];

/* SDRAM circular delay buffer (original base DLY_SDRAM = 0x80420000, 0x00158880 bytes) */
static float s_delayBuf[2][ANALOG_EKO_MAX_DELAY_SAMPLES];

/* sub_00045C80: Convert Time/Sync/TapTempo into clamped delay length in samples */
static float analog_eko_calc_delay_samples(int32_t sync, int32_t timeParam, uint16_t tapTempo)
{
    float samples;

    if (sync == 1) {
        float mult = 1.0f;
        switch (timeParam) {
            case 0:  mult = 4.0f;          break;
            case 1:  mult = 2.0f;          break;
            case 2:  mult = 3.0f;          break;
            case 3:  mult = 1.33333325f;   break;
            case 4:  mult = 1.0f;          break;
            case 5:  mult = 1.5f;          break;
            case 6:  mult = 0.666666687f;  break;
            case 7:  mult = 0.5f;          break;
            case 8:  mult = 0.75f;         break;
            case 9:  mult = 0.333333313f;  break;
            case 10: mult = 0.25f;         break;
            default: mult = 1.0f;          break;
        }
        samples = ((float)tapTempo * 44.1f) * mult;
    } else {
        samples = (float)timeParam * 44.1f;
    }

    if (samples > (float)ANALOG_EKO_MAX_DELAY_SAMPLES) {
        return (float)ANALOG_EKO_MAX_DELAY_SAMPLES;
    }
    if (samples < ANALOG_EKO_MIN_DELAY_SAMPLES) {
        return ANALOG_EKO_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* sub_00045A70: Single-channel delay line + LPF1 (feedback tap) + LPF2 (wet output) */
static float analog_eko_channel(int32_t ch, float x, float delaySamples)
{
    int32_t dInt = (int32_t)delaySamples;
    float   frac = delaySamples - (float)dInt;
    int32_t wIdx;
    int32_t rIdx;
    float   sA;
    float   sB;
    float   dOut;
    float   y1;
    float   y2;

    if (x > 1.7f) {
        x = 1.7f;
    } else if (x < -1.7f) {
        x = -1.7f;
    }

    x *= s_rampGain;

    wIdx = s_writeIdx[ch];
    s_delayBuf[ch][wIdx] = x;
    wIdx++;
    if (wIdx > (ANALOG_EKO_MAX_DELAY_SAMPLES - 1)) {
        wIdx = 0;
    }
    s_writeIdx[ch] = wIdx;

    rIdx = wIdx - dInt;
    if (rIdx < 0) {
        rIdx += ANALOG_EKO_MAX_DELAY_SAMPLES;
    }
    s_readIdx[ch] = rIdx;
    sA = s_delayBuf[ch][rIdx];
    s_sampleATmp = sA;

    rIdx--;
    if (rIdx < 0) {
        rIdx += ANALOG_EKO_MAX_DELAY_SAMPLES;
    }
    s_readIdx[ch] = rIdx;
    sB = s_delayBuf[ch][rIdx];
    s_sampleBTmp[ch] = sB;

    dOut = sA * (1.0f - frac) + sB * frac;

    /* Biquad LPF 1 (~1.63 kHz 2nd-order Butterworth) */
    s_lpf1X[ch][0] = dOut;
    y1 = s_lpf1B[0] * s_lpf1X[ch][0]
       + s_lpf1B[1] * s_lpf1X[ch][1]
       + s_lpf1B[2] * s_lpf1X[ch][2]
       - s_lpf1A[0] * s_lpf1Y[ch][1]
       - s_lpf1A[1] * s_lpf1Y[ch][2];
    s_lpf1Y[ch][0] = y1;
    s_lpf1X[ch][2] = s_lpf1X[ch][1];
    s_lpf1X[ch][1] = s_lpf1X[ch][0];
    s_lpf1Y[ch][2] = s_lpf1Y[ch][1];
    s_lpf1Y[ch][1] = s_lpf1Y[ch][0];

    /* Tap feedback signal after LPF1 (before LPF2) */
    s_fbOut[ch] = y1;

    /* Biquad LPF 2 (~2.40 kHz 2nd-order Butterworth) */
    s_lpf2X[ch][0] = y1;
    y2 = s_lpf2B[0] * s_lpf2X[ch][0]
       + s_lpf2B[1] * s_lpf2X[ch][1]
       + s_lpf2B[2] * s_lpf2X[ch][2]
       - s_lpf2A[0] * s_lpf2Y[ch][1]
       - s_lpf2A[1] * s_lpf2Y[ch][2];
    s_lpf2Y[ch][0] = y2;
    s_lpf2X[ch][2] = s_lpf2X[ch][1];
    s_lpf2X[ch][1] = s_lpf2X[ch][0];
    s_lpf2Y[ch][2] = s_lpf2Y[ch][1];
    s_lpf2Y[ch][1] = s_lpf2Y[ch][0];

    return y2;
}

static void analog_eko_update_ramp(void)
{
    float g = s_rampGain;
    float t = s_rampTarget;

    if (g != t) {
        if (t > g) {
            g += ANALOG_EKO_RAMP_STEP;
            if (g > t) {
                g = t;
            }
        } else {
            g -= ANALOG_EKO_RAMP_STEP;
            if (g < t) {
                g = t;
            }
        }
    }
    s_rampGain = g;
}

static void analog_eko_clear_delay(void)
{
    s_readIdx[0]    = 0;
    s_readIdx[1]    = 0;
    s_writeIdx[0]   = 0;
    s_writeIdx[1]   = 0;
    s_sampleATmp    = 0.0f;
    s_sampleBTmp[0] = 0.0f;
    s_sampleBTmp[1] = 0.0f;
    memset(s_delayBuf, 0, sizeof(s_delayBuf));
    s_fbOut[0]      = 0.0f;
    s_fbOut[1]      = 0.0f;
    s_cleared       = 1;
}

/* Analog_Eko_init (0x000455A5) */
void Analog_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    uint16_t fbIdx = (knob[1] < 256U) ? knob[1] : 255U;

    s_mixCur   = (float)knob[0] * d255;
    s_fbCur    = (float)s_fbCurve[fbIdx] * d255;
    s_timeVal  = (float)knob[2];
    s_syncVal  = (float)knob[3];
    s_trailCur = (float)knob[4];
    s_rampGain = 0.0f;

    s_delayCur = analog_eko_calc_delay_samples((int32_t)s_syncVal,
                                               (int32_t)s_timeVal,
                                               tapTempo[0]);

    memset(s_lpf1X, 0, sizeof(s_lpf1X));
    memset(s_lpf1Y, 0, sizeof(s_lpf1Y));
    memset(s_lpf2X, 0, sizeof(s_lpf2X));
    memset(s_lpf2Y, 0, sizeof(s_lpf2Y));

    analog_eko_clear_delay();

    /* 2nd-order Butterworth LPF 1 (fc ~ 1.63 kHz @ 44.1 kHz) */
    s_lpf1B[0] =  0.0173072f;
    s_lpf1B[1] =  0.03461439f;
    s_lpf1B[2] =  0.0173072f;
    s_lpf1A[0] = -1.647552f;
    s_lpf1A[1] =  0.7167805f;

    /* 2nd-order Butterworth LPF 2 (fc ~ 2.40 kHz @ 44.1 kHz) */
    s_lpf2B[0] =  0.03478604f;
    s_lpf2B[1] =  0.06957208f;
    s_lpf2B[2] =  0.03478604f;
    s_lpf2A[0] = -1.407505f;
    s_lpf2A[1] =  0.5466495f;
}

/* Analog_Eko_process (0x00045735) */
void Analog_Eko_process(float *data,
                        uint16_t frameSize,
                        uint16_t *knob,
                        uchar *bypassType,
                        uchar *moduleSwitch,
                        uint16_t *tapTempo,
                        uint16_t *extParam)
{
    uint16_t fbIdx = (knob[1] < 256U) ? knob[1] : 255U;
    float mixStep;
    float fbStep;
    float delayStep;
    int32_t i;

    (void)bypassType;
    (void)extParam;

    s_mixTarget   = (float)knob[0] * d255;
    s_fbTarget    = (float)s_fbCurve[fbIdx] * d255;
    s_timeVal     = (float)knob[2];
    s_syncVal     = (float)knob[3];
    s_trailTarget = (float)knob[4];
    s_trailCur    = s_trailTarget;
    s_rampTarget  = 1.0f;

    s_delayTarget = analog_eko_calc_delay_samples((int32_t)s_syncVal,
                                                  (int32_t)s_timeVal,
                                                  tapTempo[0]);

    mixStep   = (s_mixTarget - s_mixCur) * ANALOG_EKO_SMOOTH_COEFF;
    fbStep    = (s_fbTarget - s_fbCur) * ANALOG_EKO_SMOOTH_COEFF;
    delayStep = (s_delayTarget - s_delayCur) * ANALOG_EKO_SMOOTH_COEFF * ANALOG_EKO_TIME_SLEW_SCALE;

    for (i = 0; i < (int32_t)frameSize; i += 2) {
        float dryL = data[i];
        float dryR = data[i + 1];
        float outL = dryL;
        float outR = dryR;

        s_mixCur += mixStep;
        s_fbCur  += fbStep;

        if (s_syncVal == 1.0f) {
            s_delayCur = s_delayTarget;
        } else {
            s_delayCur += delayStep;
        }

        if (*moduleSwitch != 0) {
            float inL  = dryL + s_fbOut[0] * s_fbCur;
            float inR  = dryR + s_fbOut[1] * s_fbCur;
            float wetL = analog_eko_channel(0, inL, s_delayCur);
            float wetR = analog_eko_channel(1, inR, s_delayCur);

            analog_eko_update_ramp();

            if (s_mixCur < 0.5f) {
                outL = dryL + 2.0f * (wetL * s_mixCur);
                outR = dryR + 2.0f * (wetR * s_mixCur);
            } else {
                float dryGain = 1.0f - s_mixCur;
                outL = wetL + 2.0f * (dryGain * dryL);
                outR = wetR + 2.0f * (dryGain * dryR);
            }

            s_cleared = 0;
        } else {
            if (s_trailCur == 1.0f) {
                float inL  = s_fbOut[0] * s_fbCur;
                float inR  = s_fbOut[1] * s_fbCur;
                float wetL = analog_eko_channel(0, inL, s_delayCur);
                float wetR = analog_eko_channel(1, inR, s_delayCur);

                analog_eko_update_ramp();

                if (s_mixCur < 0.5f) {
                    outL = dryL + 2.0f * (wetL * s_mixCur);
                    outR = dryR + 2.0f * (wetR * s_mixCur);
                } else {
                    outL = wetL + dryL;
                    outR = wetR + dryR;
                }
            } else if (s_trailCur == 0.0f && s_cleared == 0) {
                analog_eko_clear_delay();
                s_rampGain = 0.0f;
            }
        }

        data[i]     = outL;
        data[i + 1] = outR;
    }
}
