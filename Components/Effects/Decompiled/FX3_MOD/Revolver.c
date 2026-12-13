/*
 * Decompiled Ampero Mini DSP Effect: Revolver (internal: Revolver)
 * Primary slot: FX3_MOD[14] (also FX1[48], FX2_DRV[48])
 * ITCM base: 0x00040400  init: 0x00040851  process: 0x00040931  size: 4448 B
 * DTCM base: 0x2001E000 (FX3_MOD_RAM)  SDRAM base: None
 *
 * Knobs:
 *   knob[0] = Depth  (0..255 -> 0.0..1.0; photocell LFO modulation depth, slewed)
 *   knob[1] = Rate   (0..255 -> 0.1..10.0 Hz via pow1_5, or sync note division 0..10 when Sync == 1)
 *   knob[2] = Volume (0..255 -> 0.0..1.0; output level, slewed)
 *   knob[3] = Mode   (0 = Chorus [dry + wet, +0.35 feedback], 1 = Vibrato [100% wet, no feedback])
 *   knob[4] = Sync   (0 = Free, 1 = Tempo Sync via *tapTempo in ms)
 */

#include "../decompiled_effect_common.h"

#define REVOLVER_NUM_STAGES     4
#define REVOLVER_BASE_C         0.009761f
#define REVOLVER_FEEDBACK       0.35f
#define REVOLVER_SLEW_STEP      0.00022676f
#define REVOLVER_TWO_PI         6.283185f
#define REVOLVER_INV_255        0.003921569f

typedef struct {
    float b0;
    float b1;
    float a0;
    float a1;
    float x;
    float xPrev;
    float y;
    float yPrev;
} RevolverStage;

typedef struct {
    float kNum;
    float kDen0;
    float kDen1;
    int8_t a1NegC; /* 1: a1 = kDen1 - c, 0: a1 = -c - kDen1 */
} RevolverStageConst;

/* Staggered 4-stage Uni-Vibe photocell-capacitor filter constants. */
static const RevolverStageConst kStageConsts[REVOLVER_NUM_STAGES] = {
    { 0.001328049f, 0.002059345f,  0.0009793449f, 1 },
    { 9.05488e-05f, 0.0006435917f, 0.0004364083f, 0 },
    { 0.04238455f,  0.04902973f,   0.04794974f,   1 },
    { 0.004238456f, 0.005388973f,  0.004308973f,  1 }
};

/*
 * DTCM state layout (originally FX3_MOD_RAM @ 0x2001E000, 308 bytes / 77 words):
 *   +0x00: s_lfoCounter        +0x04: s_freqTarget       +0x08: s_freqCur
 *   +0x0C: s_depthTarget       +0x10: s_depthCur         +0x14: s_rateRaw
 *   +0x18: s_rateInit          +0x1C: s_volTarget        +0x20: s_volCur
 *   +0x24: s_modeRaw           +0x28: s_modeInit         +0x2C: s_syncRaw
 *   +0x30: s_syncInit
 *   +0x34..+0xB0: s_stagesL[4] (4 * 32 bytes: coeff[4] + state[4])
 *   +0xB4..+0x130: s_stagesR[4] (4 * 32 bytes: coeff[4] + state[4])
 */
static int32_t s_lfoCounter;
static float s_freqTarget;
static float s_freqCur;
static float s_depthTarget;
static float s_depthCur;
static float s_rateRaw;
static float s_rateInit;
static float s_volTarget;
static float s_volCur;
static float s_modeRaw;
static float s_modeInit;
static float s_syncRaw;
static float s_syncInit;

static RevolverStage s_stagesL[REVOLVER_NUM_STAGES];
static RevolverStage s_stagesR[REVOLVER_NUM_STAGES];

/* Lookup multiplier for Sync == 1 (Rate index 0..10, default 1.0f). */
static float revolver_sync_mult(int32_t idx)
{
    switch (idx) {
    case 0:  return 4.0f;
    case 1:  return 2.0f;
    case 2:  return 3.0f;
    case 3:  return 1.3333333f;  /* 0x3FAAAAAA */
    case 4:  return 1.0f;
    case 5:  return 1.5f;
    case 6:  return 0.6666667f;  /* 0x3F2AAAAB */
    case 7:  return 0.5f;
    case 8:  return 0.75f;
    case 9:  return 0.33333334f; /* 0x3EAAAAAA */
    case 10: return 0.25f;
    default: return 1.0f;
    }
}

/* Asymmetric incandescent-lamp / CdS-photocell LFO waveshaper. */
static float revolver_shape_lfo(float cosVal, float signScale)
{
    float x = cosVal * signScale;
    float a = (x < 0.0f) ? -x : x;
    float s = (x < 0.0f) ? -1.0f : 1.0f;

    float a2 = a * a;
    float a3 = a2 * a;

    float num = (0.8374f * a3 + 0.1297f * a2 + 0.2423f * a) * s;
    float den = a3 + 0.7854f * a2 - 0.2664f * a + 0.34f;

    return (num / den) + 0.6f;
}

/* Updates all 4 staggered filter stages' coefficients for one channel. */
static void revolver_update_stages(RevolverStage stages[REVOLVER_NUM_STAGES], float c)
{
    for (int32_t s = 0; s < REVOLVER_NUM_STAGES; s++) {
        const RevolverStageConst *k = &kStageConsts[s];
        stages[s].b0 = c - k->kNum;
        stages[s].b1 = -c - k->kNum;
        stages[s].a0 = c + k->kDen0;
        stages[s].a1 = k->a1NegC ? (k->kDen1 - c) : (-c - k->kDen1);
    }
}

/* Processes one channel's 4-stage staggered filter cascade. */
static float revolver_process_channel(RevolverStage stages[REVOLVER_NUM_STAGES],
                                      float inL,
                                      int32_t chorusMode)
{
    float sig = chorusMode ? (inL + stages[3].y * REVOLVER_FEEDBACK) : inL;

    for (int32_t s = 0; s < REVOLVER_NUM_STAGES; s++) {
        RevolverStage *st = &stages[s];
        st->x = sig;
        float y = (sig * st->b0 + st->xPrev * st->b1 - st->yPrev * st->a1) / st->a0;
        st->y = y;
        st->xPrev = sig;
        st->yPrev = y;
        sig = y;
    }

    return chorusMode ? (sig + inL) : sig;
}

void Revolver_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_depthCur = (float)knob[0] * REVOLVER_INV_255;
    s_rateInit = (float)knob[1];
    s_volCur   = (float)knob[2] * REVOLVER_INV_255;
    s_modeInit = (float)knob[3];
    s_syncInit = (float)knob[4];

    s_lfoCounter = 0;
    s_freqCur = 0.0f;

    memset(s_stagesL, 0, sizeof(s_stagesL));
    memset(s_stagesR, 0, sizeof(s_stagesR));
}

void Revolver_process(float *data,
                      uint16_t frameSize,
                      uint16_t *knob,
                      uchar *bypassType,
                      uchar *moduleSwitch,
                      uint16_t *tapTempo,
                      uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_depthTarget = (float)knob[0] * REVOLVER_INV_255;
    s_rateRaw     = (float)knob[1];
    int32_t rateIdx = (int32_t)s_rateRaw;

    s_volTarget = (float)knob[2] * REVOLVER_INV_255;
    s_modeRaw   = (float)knob[3];
    s_syncRaw   = (float)knob[4];
    int32_t syncMode = (int32_t)s_syncRaw;
    uint16_t tapMs = *tapTempo;

    if (syncMode == 1) {
        float mult = revolver_sync_mult(rateIdx);
        s_freqTarget = 1.0f / ((float)tapMs * 44.1f * mult);
    } else {
        s_freqTarget = 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
    }

    float depthStep = (s_depthTarget - s_depthCur) * REVOLVER_SLEW_STEP;
    float freqStep  = (s_freqTarget - s_freqCur) * REVOLVER_SLEW_STEP;
    float volStep   = (s_volTarget - s_volCur) * REVOLVER_SLEW_STEP;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int16_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        s_depthCur += depthStep;
        s_freqCur  += freqStep;
        s_volCur   += volStep;

        float periodSamples = 1.0f / s_freqCur;
        float inL = data[i];

        float cosLfo = cosf(s_freqCur * REVOLVER_TWO_PI * (float)s_lfoCounter);
        s_lfoCounter++;
        if ((float)s_lfoCounter >= periodSamples) {
            s_lfoCounter = 0;
        }

        float lfoL = revolver_shape_lfo(cosLfo,  0.7f);
        float lfoR = revolver_shape_lfo(cosLfo, -0.7f);

        float cL = REVOLVER_BASE_C + lfoL * s_depthCur;
        float cR = REVOLVER_BASE_C + lfoR * s_depthCur;

        revolver_update_stages(s_stagesL, cL);
        revolver_update_stages(s_stagesR, cR);

        int32_t chorusMode = (s_modeRaw == 0.0f) ? 1 : 0;
        float outL = revolver_process_channel(s_stagesL, inL, chorusMode) * s_volCur;
        float outR = revolver_process_channel(s_stagesR, inL, chorusMode) * s_volCur;

        data[i]     = outL;
        data[i + 1] = outR;
    }
}
