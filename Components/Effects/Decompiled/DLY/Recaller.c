/*
 * Effect:  Recaller (internal: Recaller)
 * Slot:    DLY[1] (ITCM=0x00045400, DTCM=0x20020800, SDRAM=0x80420000)
 * Entries: init=0x000455A5, process=0x0004571D (3180 bytes)
 *
 * Faithful C99 decompilation of the Ampero Mini ARM Cortex-M7 DSP plugin.
 * Classic analog BBD delay (mono-in / dual-mono-out when active or trailing)
 * with pre-delay anti-aliasing filters, 4.0 s SDRAM delay line, delay-time-
 * dependent 1st-order BBD clock-bandwidth LPF, multi-stage post-delay
 * reconstruction and voicing IIR cascade, and a dedicated low-pass filtered
 * feedback path with +/-1.7 clamping.
 */

#include "../decompiled_effect_common.h"

#define RECALLER_MAX_DELAY_SAMPLES 176400     /* 4.0 s @ 44.1 kHz */
#define RECALLER_MIN_DELAY_SAMPLES 882.0f     /* 20 ms @ 44.1 kHz */
#define RECALLER_DELAY_SPAN        175518.0f  /* 176400 - 882 */
#define RECALLER_SMOOTH_COEFF      0.00022676f
#define RECALLER_RAMP_STEP         0.0005f

/* Embedded filter coefficient tables from PLUGIN+0xB28 .. PLUGIN+0xB90 */
static const float s_preLpf1A     = -0.629725277f;                          /* 0x00045F28 */
static const float s_preBqA[2]    = { -1.36956215f,   0.501968443f };       /* 0x00045F2C */
static const float s_preLpf1B[2]  = {  0.0451554507f, 0.0451554507f };      /* 0x00045F34 */
static const float s_dynLpfB[2]   = {  0.108129643f,  0.108129643f };       /* 0x00045F3C */
static const float s_postBq2A[2]  = { -1.58751702f,   0.58803308f };        /* 0x00045F44 */
static const float s_fbBqA[2]     = { -1.73360002f,   0.751299977f };       /* 0x00045F4C */
static const float s_preBqB[3]    = {  0.0458329283f, 0.0916658565f,  0.0458329283f }; /* 0x00045F54 */
static const float s_postIir3B[4] = {  0.0927448124f, 0.0927817002f, -0.0926710367f, -0.0927079245f }; /* 0x00045F60 */
static const float s_postIir3A[3] = { -2.61495614f,   2.3869915f,    -0.771887839f };  /* 0x00045F70 */
static const float s_postBq2B[3]  = { -2.08249402f,   3.75538611f,   -1.67289197f };   /* 0x00045F7C */
static const float s_fbBqB[3]     = {  0.00439999998f, 0.00889999978f, 0.00439999998f }; /* 0x00045F88 */

/*
 * DTCM state layout (original base DLY_RAM = 0x20020800):
 *   +0x00  stateFlag0       (uint8_t)
 *   +0x01  stateFlag1       (uint8_t)
 *   +0x02  cleared          (uint8_t)
 *   +0x04  writeIdx         (int32_t)
 *   +0x08  readIdx          (int32_t)
 *   +0x0C  fbState          (float)
 *   +0x10  delayTarget      (float)
 *   +0x14  delayCur         (float)
 *   +0x18  reserved18       (float)
 *   +0x1C  mixTarget        (float)
 *   +0x20  mixCur           (float)
 *   +0x24  fbTarget         (float)
 *   +0x28  fbCur            (float)
 *   +0x2C  timeTarget       (float)
 *   +0x30  timeCur          (float)
 *   +0x34  syncTarget       (float)
 *   +0x38  syncCur          (float)
 *   +0x3C  trailTarget      (float)
 *   +0x40  trailCur         (float)
 *   +0x44  auxParam44       (float, written 0.2f each sample)
 *   +0x48  rampTarget       (float)
 *   +0x4C  rampGain         (float)
 *   +0x50  preLpf1X[2]      (float[2])
 *   +0x58  preLpf1Y[2]      (float[2])
 *   +0x60  dynLpfA[2]       (float[2])
 *   +0x68  dynLpfX[2]       (float[2])
 *   +0x70  dynLpfY[2]       (float[2])
 *   +0xD0  preBqX[3]        (float[3])
 *   +0xDC  preBqY[3]        (float[3])
 *   +0xE8  postBq1X[3]      (float[3])
 *   +0xF4  postBq1Y[3]      (float[3])
 *   +0x100 postIir3X[4]     (float[4])
 *   +0x110 postIir3Y[4]     (float[4])
 *   +0x120 postBq2aX[3]     (float[3])
 *   +0x12C postBq2aY[3]     (float[3])
 *   +0x138 postBq2bX[3]     (float[3])
 *   +0x144 postBq2bY[3]     (float[3])
 *   +0x150 fbBqX[3]         (float[3])
 *   +0x15C fbBqY[3]         (float[3])
 */
static uint8_t s_stateFlag0;
static uint8_t s_stateFlag1;
static uint8_t s_cleared;
static int32_t s_writeIdx;
static int32_t s_readIdx;
static float   s_fbState;
static float   s_delayTarget;
static float   s_delayCur;
static float   s_reserved18;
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
static float   s_auxParam44;
static float   s_rampTarget;
static float   s_rampGain;

static float s_preLpf1X[2];
static float s_preLpf1Y[2];
static float s_dynLpfA[2];
static float s_dynLpfX[2];
static float s_dynLpfY[2];
static float s_preBqX[3];
static float s_preBqY[3];
static float s_postBq1X[3];
static float s_postBq1Y[3];
static float s_postIir3X[4];
static float s_postIir3Y[4];
static float s_postBq2aX[3];
static float s_postBq2aY[3];
static float s_postBq2bX[3];
static float s_postBq2bY[3];
static float s_fbBqX[3];
static float s_fbBqY[3];

/* SDRAM mono circular delay buffer (original base DLY_SDRAM = 0x80420000, 0x000AC440 bytes) */
static float s_delayBuf[RECALLER_MAX_DELAY_SAMPLES];

/* sub_00045E00: Convert Time/Sync/TapTempo into clamped delay length in samples */
static float recaller_calc_delay_samples(int32_t sync, int32_t timeParam, uint16_t tapTempo)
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

    if (samples > (float)RECALLER_MAX_DELAY_SAMPLES) {
        return (float)RECALLER_MAX_DELAY_SAMPLES;
    }
    if (samples < RECALLER_MIN_DELAY_SAMPLES) {
        return RECALLER_MIN_DELAY_SAMPLES;
    }
    return samples;
}

static float recaller_biquad_step(float x,
                                  const float b[3],
                                  const float a[2],
                                  float xHist[3],
                                  float yHist[3])
{
    float y;
    xHist[0] = x;
    y = b[0] * xHist[0]
      + b[1] * xHist[1]
      + b[2] * xHist[2]
      - a[0] * yHist[1]
      - a[1] * yHist[2];
    yHist[0] = y;
    xHist[2] = xHist[1];
    xHist[1] = xHist[0];
    yHist[2] = yHist[1];
    yHist[1] = yHist[0];
    return y;
}

/* sub_000459B0: Complete mono BBD delay core (pre-filters, delay, dynamic LPF, post-filters, feedback) */
static float recaller_core(float x, float delaySamples)
{
    float preBqOut;
    float preLpf1Out;
    int32_t dInt;
    float frac;
    int32_t wIdx;
    int32_t rIdx;
    float sA;
    float sB;
    float dOut;
    float normT;
    float dynOut;
    float postBq1Out;
    float postIir3Out;
    float postBq2aOut;
    float postBq2bOut;
    float fbBqOut;
    float fbNext;

    if (x > 1.7f) {
        x = 1.7f;
    } else if (x < -1.7f) {
        x = -1.7f;
    }

    x *= s_rampGain;

    /* 1. Pre-delay anti-aliasing biquad LPF */
    preBqOut = recaller_biquad_step(x, s_preBqB, s_preBqA, s_preBqX, s_preBqY);

    /* 2. Pre-delay 1st-order LPF */
    s_preLpf1X[0] = preBqOut;
    preLpf1Out = s_preLpf1B[0] * s_preLpf1X[0]
               + s_preLpf1B[1] * s_preLpf1X[1]
               - s_preLpf1A    * s_preLpf1Y[1];
    s_preLpf1Y[0] = preLpf1Out;
    s_preLpf1X[1] = s_preLpf1X[0];
    s_preLpf1Y[1] = s_preLpf1Y[0];

    /* 3. Mono circular delay line with linear interpolation */
    dInt = (int32_t)delaySamples;
    frac = delaySamples - (float)dInt;

    wIdx = s_writeIdx;
    s_delayBuf[wIdx] = preLpf1Out;
    wIdx++;
    if (wIdx > (RECALLER_MAX_DELAY_SAMPLES - 1)) {
        wIdx = 0;
    }
    s_writeIdx = wIdx;

    rIdx = wIdx - dInt;
    if (rIdx < 0) {
        rIdx += RECALLER_MAX_DELAY_SAMPLES;
    }
    s_readIdx = rIdx;
    sA = s_delayBuf[rIdx];

    rIdx--;
    if (rIdx < 0) {
        rIdx += RECALLER_MAX_DELAY_SAMPLES;
    }
    s_readIdx = rIdx;
    sB = s_delayBuf[rIdx];

    dOut = sA * (1.0f - frac) + sB * frac;

    /* 4. Delay-time-dependent 1st-order BBD clock-bandwidth LPF */
    normT = (delaySamples - RECALLER_MIN_DELAY_SAMPLES) / RECALLER_DELAY_SPAN;
    s_dynLpfA[0] =  normT + 0.4831297f;
    s_dynLpfA[1] = -normT - 0.2668703f;

    s_dynLpfX[0] = dOut;
    dynOut = (s_dynLpfB[0] * s_dynLpfX[0]
            + s_dynLpfB[1] * s_dynLpfX[1]
            - s_dynLpfA[1] * s_dynLpfY[1]) / s_dynLpfA[0];
    s_dynLpfY[0] = dynOut;
    s_dynLpfX[1] = s_dynLpfX[0];
    s_dynLpfY[1] = s_dynLpfY[0];

    /* 5. Post-delay reconstruction biquad LPF (same coeffs as preBq) */
    postBq1Out = recaller_biquad_step(dynOut, s_preBqB, s_preBqA, s_postBq1X, s_postBq1Y);

    /* 6. 3rd-order post-delay bandpass/highpass IIR */
    s_postIir3X[0] = postBq1Out;
    postIir3Out = s_postIir3B[0] * s_postIir3X[0]
                + s_postIir3B[1] * s_postIir3X[1]
                + s_postIir3B[2] * s_postIir3X[2]
                + s_postIir3B[3] * s_postIir3X[3]
                - s_postIir3A[0] * s_postIir3Y[1]
                - s_postIir3A[1] * s_postIir3Y[2]
                - s_postIir3A[2] * s_postIir3Y[3];
    s_postIir3X[3] = s_postIir3X[2];
    s_postIir3X[2] = s_postIir3X[1];
    s_postIir3X[1] = s_postIir3X[0];
    s_postIir3Y[3] = s_postIir3Y[2];
    s_postIir3Y[2] = s_postIir3Y[1];
    s_postIir3Y[1] = postIir3Out;

    /* 7. Two cascaded identical voicing biquads */
    postBq2aOut = recaller_biquad_step(postIir3Out, s_postBq2B, s_postBq2A, s_postBq2aX, s_postBq2aY);
    postBq2bOut = recaller_biquad_step(postBq2aOut, s_postBq2B, s_postBq2A, s_postBq2bX, s_postBq2bY);
    s_postIir3Y[0] = postBq2bOut;

    /* 8. Dedicated feedback-path biquad LPF (~930 Hz) + inverting feedback gain + clamp */
    fbBqOut = recaller_biquad_step(postBq2bOut, s_fbBqB, s_fbBqA, s_fbBqX, s_fbBqY);

    fbNext = fbBqOut * (-2.564103f) * s_fbCur * 0.35f;
    if (fbNext > 1.7f) {
        fbNext = 1.7f;
    } else if (fbNext < -1.7f) {
        fbNext = -1.7f;
    }
    s_fbState = fbNext;

    /* 9. Wet output scaling (-0.39f restores phase/gain inverse of -2.564103f) */
    return postBq2bOut * (-0.39f);
}

static void recaller_update_ramp(void)
{
    float g = s_rampGain;
    float t = s_rampTarget;

    if (g != t) {
        if (t > g) {
            g += RECALLER_RAMP_STEP;
            if (g > t) {
                g = t;
            }
        } else {
            g -= RECALLER_RAMP_STEP;
            if (g < t) {
                g = t;
            }
        }
    }
    s_rampGain = g;
}

/* Recaller_init (0x000455A5) */
void Recaller_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mixCur   = (float)knob[0] * d255;
    s_fbCur    = (float)knob[1] * d255;
    s_timeCur  = (float)knob[2];
    s_syncCur  = (float)knob[3];
    s_trailCur = (float)knob[4];
    s_rampGain = 0.0f;

    s_delayCur = recaller_calc_delay_samples((int32_t)s_syncCur,
                                             (int32_t)s_timeCur,
                                             tapTempo[0]);

    memset(s_preLpf1X,  0, sizeof(s_preLpf1X));
    memset(s_preLpf1Y,  0, sizeof(s_preLpf1Y));
    memset(s_dynLpfA,   0, sizeof(s_dynLpfA));
    memset(s_dynLpfX,   0, sizeof(s_dynLpfX));
    memset(s_dynLpfY,   0, sizeof(s_dynLpfY));
    memset(s_preBqX,    0, sizeof(s_preBqX));
    memset(s_preBqY,    0, sizeof(s_preBqY));
    memset(s_postBq1X,  0, sizeof(s_postBq1X));
    memset(s_postBq1Y,  0, sizeof(s_postBq1Y));
    memset(s_postIir3X, 0, sizeof(s_postIir3X));
    memset(s_postIir3Y, 0, sizeof(s_postIir3Y));
    memset(s_postBq2aX, 0, sizeof(s_postBq2aX));
    memset(s_postBq2aY, 0, sizeof(s_postBq2aY));
    memset(s_postBq2bX, 0, sizeof(s_postBq2bX));
    memset(s_postBq2bY, 0, sizeof(s_postBq2bY));
    memset(s_fbBqX,     0, sizeof(s_fbBqX));
    memset(s_fbBqY,     0, sizeof(s_fbBqY));

    s_writeIdx   = 0;
    s_readIdx    = 0;
    s_fbState    = 0.0f;
    memset(s_delayBuf, 0, sizeof(s_delayBuf));

    s_cleared    = 1;
    s_stateFlag0 = 0;
    s_reserved18 = 0.0f;
    s_stateFlag1 = 1;
}

/* Recaller_process (0x0004571D) */
void Recaller_process(float *data,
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

    s_delayTarget = recaller_calc_delay_samples((int32_t)s_syncTarget,
                                                (int32_t)s_timeTarget,
                                                tapTempo[0]);

    mixStep   = (s_mixTarget - s_mixCur) * RECALLER_SMOOTH_COEFF;
    fbStep    = (s_fbTarget - s_fbCur) * RECALLER_SMOOTH_COEFF;
    delayStep = (s_delayTarget - s_delayCur) * RECALLER_SMOOTH_COEFF;

    for (i = 0; i < (int32_t)frameSize; i += 2) {
        float dryL = data[i];
        float dryR = data[i + 1];
        float outL = dryL;
        float outR = dryR;

        s_mixCur += mixStep;
        s_fbCur  += fbStep;

        if (s_syncCur == 1.0f) {
            s_delayCur = s_delayTarget;
        } else {
            s_delayCur += delayStep;
        }

        s_auxParam44 = 0.2f;

        if (*moduleSwitch != 0) {
            float dryInv  = -(dryL * 2.3404f);
            float delayIn = dryInv * (-1.785714f) + s_fbState;
            float wet     = recaller_core(delayIn, s_delayCur);
            float out;

            recaller_update_ramp();
            s_cleared = 0;

            out  = ((1.0f - s_mixCur) * dryInv + wet * s_mixCur) * 0.8f;
            outL = out;
            outR = out;
        } else {
            if (s_trailCur == 1.0f) {
                float dryInv = -(dryL * 2.3404f);
                float wet    = recaller_core(s_fbState, s_delayCur);
                float out;

                recaller_update_ramp();

                out  = (dryInv + wet * s_mixCur) * 0.8f;
                outL = out;
                outR = out;
            } else if (s_trailCur == 0.0f) {
                outL = dryL;
                outR = dryR;
                if (s_cleared == 0) {
                    s_writeIdx = 0;
                    s_readIdx  = 0;
                    s_fbState  = 0.0f;
                    memset(s_delayBuf, 0, sizeof(s_delayBuf));
                    s_cleared  = 1;
                    s_rampGain = 0.0f;
                }
            }
        }

        data[i]     = outL;
        data[i + 1] = outR;
    }
}
