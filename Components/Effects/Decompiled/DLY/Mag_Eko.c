/*
 * Effect:  Mag Eko (internal: MagEko)
 * Slot:    DLY[4] (ITCM=0x00045400, DTCM=0x20020800, SDRAM=0x80420000)
 * Entries: init=0x000458F9, process=0x00045AAD (4680 bytes)
 *
 * Faithful C99 decompilation of the Ampero Mini ARM Cortex-M7 DSP plugin.
 * True-stereo magnetic tape echo featuring a pre-delay 0.6 Hz rectified-sine
 * tape wow/flutter chorus modulator (8.0..14.0 ms, 618-sample buffer per ch),
 * a 20..4000 ms SDRAM stereo delay line, a 1.63 kHz 2nd-order Butterworth LPF,
 * feedback scaling, and a 100 Hz 1st-order HPF inside the feedback/wet path.
 */

#include "../decompiled_effect_common.h"

#define MAG_EKO_MOD_BUF_LEN        618         /* 0x26A floats (2472 bytes) per ch */
#define MAG_EKO_MOD_BASE_DELAY     352         /* ~8.0 ms base modulation delay */
#define MAG_EKO_MOD_DEPTH_SAMPLES  265.0f      /* ~6.0 ms modulation sweep */
#define MAG_EKO_MOD_HALF_PERIOD    73500.0f    /* 0.6 Hz full |sin| rate @ 44.1 kHz */
#define MAG_EKO_MOD_PHASE_INC      4.2742757191697865e-05 /* PI / 73500.0 (0x3F0668D5F45B5A92) */
#define MAG_EKO_MAX_DELAY_SAMPLES  176400      /* 4.0 s @ 44.1 kHz */
#define MAG_EKO_MIN_DELAY_SAMPLES  882.0f      /* 20 ms @ 44.1 kHz */
#define MAG_EKO_SMOOTH_COEFF       0.00022676f
#define MAG_EKO_RAMP_STEP          0.0005f

/*
 * DTCM state layout (original base DLY_RAM = 0x20020800):
 *   +0x00  cleared          (uint8_t)
 *   +0x04  delayTarget      (float)
 *   +0x08  delayCur         (float)
 *   +0x0C  hpfA1            (float)
 *   +0x10  sampleATmp       (float)
 *   +0x14  mixTarget        (float)
 *   +0x18  mixCur           (float)
 *   +0x1C  fbTarget         (float)
 *   +0x20  fbCur            (float)
 *   +0x24  timeTarget       (float)
 *   +0x28  timeCur          (float)
 *   +0x2C  syncTarget       (float)
 *   +0x30  syncCur          (float)
 *   +0x34  trailTarget      (float)
 *   +0x38  trailCur         (float)
 *   +0x3C  rampTarget       (float)
 *   +0x40  rampGain         (float)
 *   +0x44  modPhase[2]      (float[2])
 *   +0x4C  modReadIdx[2]    (int32_t[2])
 *   +0x54  modWriteIdx[2]   (int32_t[2])
 *   +0x5C  dlyReadIdx[2]    (int32_t[2])
 *   +0x64  dlyWriteIdx[2]   (int32_t[2])
 *   +0x6C  fbOut[2]         (float[2])
 *   +0x74  hpfB[2]          (float[2])
 *   +0x7C  lpfA[2]          (float[2])
 *   +0x84  sampleBTmp[2]    (float[2])
 *   +0x8C  hpfX[2][2]       (float[2][2])
 *   +0x9C  hpfY[2][2]       (float[2][2])
 *   +0xAC  lpfB[3]          (float[3])
 *   +0xB8  lpfX[2][3]       (float[2][3])
 *   +0xD0  lpfY[2][3]       (float[2][3])
 */
static uint8_t s_cleared;
static float   s_delayTarget;
static float   s_delayCur;
static float   s_hpfA1;
static float   s_sampleATmp;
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
static float   s_modPhase[2];
static int32_t s_modReadIdx[2];
static int32_t s_modWriteIdx[2];
static int32_t s_dlyReadIdx[2];
static int32_t s_dlyWriteIdx[2];
static float   s_fbOut[2];
static float   s_hpfB[2];
static float   s_lpfA[2];
static float   s_sampleBTmp[2];
static float   s_hpfX[2][2];
static float   s_hpfY[2][2];
static float   s_lpfB[3];
static float   s_lpfX[2][3];
static float   s_lpfY[2][3];

/*
 * SDRAM buffer layout (original base DLY_SDRAM = 0x80420000):
 *   0x80420000  s_modBuf[0][618]       (2472 bytes)
 *   0x804209A8  s_modBuf[1][618]       (2472 bytes)
 *   0x80421350  s_delayBuf[0][176400]  (705600 bytes)
 *   0x804CD790  s_delayBuf[1][176400]  (705600 bytes)
 */
static float s_modBuf[2][MAG_EKO_MOD_BUF_LEN];
static float s_delayBuf[2][MAG_EKO_MAX_DELAY_SAMPLES];

/* sub_000460FC: Convert Time/Sync/TapTempo into clamped delay length in samples */
static float mag_eko_calc_delay_samples(int32_t sync, int32_t timeParam, uint16_t tapTempo)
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

    if (samples > (float)MAG_EKO_MAX_DELAY_SAMPLES) {
        return (float)MAG_EKO_MAX_DELAY_SAMPLES;
    }
    if (samples < MAG_EKO_MIN_DELAY_SAMPLES) {
        return MAG_EKO_MIN_DELAY_SAMPLES;
    }
    return samples;
}

/* sub_00045E10: Pre-delay tape modulation / chorus (0.6 Hz |sin| LFO, 8..14 ms) */
static float mag_eko_mod_process(int32_t ch, float x)
{
    float   angle    = (float)((double)s_modPhase[ch] * MAG_EKO_MOD_PHASE_INC);
    float   modDelay = fabsf(sinf(angle)) * MAG_EKO_MOD_DEPTH_SAMPLES;
    int32_t mInt     = (int32_t)modDelay;
    float   mFrac    = modDelay - (float)mInt;
    float   nextPhase;
    int32_t wIdx;
    int32_t rIdx;
    float   sA;
    float   sB;
    float   modOut;

    nextPhase = s_modPhase[ch] + 1.0f;
    s_modPhase[ch] = nextPhase;
    if (nextPhase >= MAG_EKO_MOD_HALF_PERIOD) {
        s_modPhase[ch] = 1.0f;
    }

    wIdx = s_modWriteIdx[ch];
    s_modBuf[ch][wIdx] = x * s_rampGain;

    rIdx = (int32_t)((float)(wIdx - MAG_EKO_MOD_BASE_DELAY) - (float)mInt);
    s_modReadIdx[ch] = rIdx;

    wIdx++;
    s_modWriteIdx[ch] = wIdx;
    if (wIdx > (MAG_EKO_MOD_BUF_LEN - 1)) {
        s_modWriteIdx[ch] = 0;
    }

    if (rIdx < 0) {
        rIdx += MAG_EKO_MOD_BUF_LEN;
        s_modReadIdx[ch] = rIdx;
    } else {
        rIdx = s_modReadIdx[ch];
    }
    sA = s_modBuf[ch][rIdx];

    rIdx--;
    s_modReadIdx[ch] = rIdx;
    if (rIdx < 0) {
        rIdx += MAG_EKO_MOD_BUF_LEN;
        s_modReadIdx[ch] = rIdx;
    }
    sB = s_modBuf[ch][rIdx];

    modOut = sA * (1.0f - mFrac) + sB * mFrac;
    return (x + modOut) * 0.5f;
}

/* sub_00045F48: Main stereo delay line + 1.63 kHz LPF + feedback scaling + 100 Hz HPF */
static float mag_eko_delay_process(int32_t ch, float x, float delaySamples)
{
    int32_t dInt = (int32_t)delaySamples;
    float   frac = delaySamples - (float)dInt;
    int32_t wIdx;
    int32_t rIdx;
    float   sA;
    float   sB;
    float   dOut;
    float   lpfOut;
    float   scaled;
    float   hpfOut;

    wIdx = s_dlyWriteIdx[ch];
    s_delayBuf[ch][wIdx] = x * s_rampGain;
    wIdx++;
    if (wIdx > (MAG_EKO_MAX_DELAY_SAMPLES - 1)) {
        wIdx = 0;
    }
    s_dlyWriteIdx[ch] = wIdx;

    rIdx = wIdx - dInt;
    if (rIdx < 0) {
        rIdx += MAG_EKO_MAX_DELAY_SAMPLES;
    }
    s_dlyReadIdx[ch] = rIdx;
    sA = s_delayBuf[ch][rIdx];
    s_sampleATmp = sA;

    rIdx--;
    if (rIdx < 0) {
        rIdx += MAG_EKO_MAX_DELAY_SAMPLES;
    }
    s_dlyReadIdx[ch] = rIdx;
    sB = s_delayBuf[ch][rIdx];
    s_sampleBTmp[ch] = sB;
    s_dlyReadIdx[ch] = rIdx - 1;

    dOut = sA * (1.0f - frac) + sB * frac;

    /* 2nd-order Butterworth LPF (~1.63 kHz) */
    s_lpfX[ch][0] = dOut;
    lpfOut = s_lpfB[0] * s_lpfX[ch][0]
           + s_lpfB[1] * s_lpfX[ch][1]
           + s_lpfB[2] * s_lpfX[ch][2]
           - s_lpfA[0] * s_lpfY[ch][1]
           - s_lpfA[1] * s_lpfY[ch][2];
    s_lpfY[ch][0] = lpfOut;
    s_lpfX[ch][2] = s_lpfX[ch][1];
    s_lpfX[ch][1] = s_lpfX[ch][0];
    s_lpfY[ch][2] = s_lpfY[ch][1];
    s_lpfY[ch][1] = s_lpfY[ch][0];

    /* Feedback gain scaling applied before HPF */
    scaled = lpfOut * s_fbCur;

    /* 1st-order HPF (~100 Hz) */
    s_hpfX[ch][0] = scaled;
    hpfOut = s_hpfB[0] * s_hpfX[ch][0]
           + s_hpfB[1] * s_hpfX[ch][1]
           - s_hpfA1   * s_hpfY[ch][1];
    s_hpfY[ch][0] = hpfOut;
    s_hpfX[ch][1] = s_hpfX[ch][0];
    s_hpfY[ch][1] = s_hpfY[ch][0];

    return hpfOut;
}

static void mag_eko_update_ramp(void)
{
    float g = s_rampGain;
    float t = s_rampTarget;

    if (g != t) {
        if (t > g) {
            g += MAG_EKO_RAMP_STEP;
            if (g > t) {
                g = t;
            }
        } else {
            g -= MAG_EKO_RAMP_STEP;
            if (g < t) {
                g = t;
            }
        }
    }
    s_rampGain = g;
}

static void mag_eko_clear_delay(void)
{
    s_modPhase[0]    = 0.0f;
    s_modPhase[1]    = 0.0f;
    s_modReadIdx[0]  = 0;
    s_modReadIdx[1]  = 0;
    s_modWriteIdx[0] = 0;
    s_modWriteIdx[1] = 0;
    s_dlyReadIdx[0]  = 0;
    s_dlyReadIdx[1]  = 0;
    s_dlyWriteIdx[0] = 0;
    s_dlyWriteIdx[1] = 0;
    s_fbOut[0]       = 0.0f;
    s_fbOut[1]       = 0.0f;
    s_sampleATmp     = 0.0f;
    s_sampleBTmp[0]  = 0.0f;
    s_sampleBTmp[1]  = 0.0f;

    memset(s_modBuf[0],   0, sizeof(s_modBuf[0]));
    memset(s_modBuf[1],   0, sizeof(s_modBuf[1]));
    memset(s_delayBuf[0], 0, sizeof(s_delayBuf[0]));
    memset(s_delayBuf[1], 0, sizeof(s_delayBuf[1]));

    s_cleared = 1;
}

/* Mag_Eko_init (0x000458F9) */
void Mag_Eko_init(uint16_t *knob, uint16_t *tapTempo)
{
    s_mixCur   = (float)knob[0] * d255;
    s_fbCur    = (float)knob[1] * d255;
    s_timeCur  = (float)knob[2];
    s_syncCur  = (float)knob[3];
    s_trailCur = (float)knob[4];
    s_rampGain = 0.0f;

    memset(s_hpfX, 0, sizeof(s_hpfX));
    memset(s_hpfY, 0, sizeof(s_hpfY));
    memset(s_lpfX, 0, sizeof(s_lpfX));
    memset(s_lpfY, 0, sizeof(s_lpfY));

    s_delayCur = mag_eko_calc_delay_samples((int32_t)s_syncCur,
                                            (int32_t)s_timeCur,
                                            tapTempo[0]);

    mag_eko_clear_delay();

    /* 1st-order HPF (~100 Hz @ 44.1 kHz) */
    s_hpfB[0] =  0.9929265f;
    s_hpfB[1] = -0.9929265f;
    s_hpfA1   = -0.985853f;

    /* 2nd-order Butterworth LPF (~1.63 kHz @ 44.1 kHz) */
    s_lpfB[0] =  0.0173072f;
    s_lpfB[1] =  0.03461439f;
    s_lpfB[2] =  0.0173072f;
    s_lpfA[0] = -1.647552f;
    s_lpfA[1] =  0.7167805f;
}

/* Mag_Eko_process (0x00045AAD) */
void Mag_Eko_process(float *data,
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

    /* Faithfully matches firmware: mixCur & fbCur snap immediately before step calc */
    s_mixCur   = s_mixTarget;
    s_fbCur    = s_fbTarget;
    s_timeCur  = s_timeTarget;
    s_syncCur  = s_syncTarget;
    s_trailCur = s_trailTarget;

    s_delayTarget = mag_eko_calc_delay_samples((int32_t)s_syncTarget,
                                               (int32_t)s_timeTarget,
                                               tapTempo[0]);

    mixStep   = (s_mixTarget - s_mixCur) * MAG_EKO_SMOOTH_COEFF;
    fbStep    = (s_fbTarget - s_fbCur) * MAG_EKO_SMOOTH_COEFF;
    delayStep = (s_delayTarget - s_delayCur) * MAG_EKO_SMOOTH_COEFF;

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

        if (*moduleSwitch != 0) {
            float modL = mag_eko_mod_process(0, dryL);
            float modR = mag_eko_mod_process(1, dryR);

            s_fbOut[0] = mag_eko_delay_process(0, s_fbOut[0] + modL, s_delayCur);
            s_fbOut[1] = mag_eko_delay_process(1, s_fbOut[1] + modR, s_delayCur);

            mag_eko_update_ramp();
            s_cleared = 0;

            outL = dryL + s_fbOut[0] * s_mixCur;
            outR = dryR + s_fbOut[1] * s_mixCur;
        } else {
            if (s_trailCur == 1.0f) {
                s_fbOut[0] = mag_eko_delay_process(0, s_fbOut[0], s_delayCur);
                s_fbOut[1] = mag_eko_delay_process(1, s_fbOut[1], s_delayCur);

                mag_eko_update_ramp();

                outL = dryL + s_fbOut[0] * s_mixCur;
                outR = dryR + s_fbOut[1] * s_mixCur;
            } else if (s_trailCur == 0.0f) {
                outL = dryL;
                outR = dryR;
                if (s_cleared == 0) {
                    mag_eko_clear_delay();
                    s_rampGain = 0.0f;
                }
            }
        }

        data[i]     = outL;
        data[i + 1] = outR;
    }
}
