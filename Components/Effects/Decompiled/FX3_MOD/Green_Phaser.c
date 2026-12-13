/*
 * Decompiled Ampero Mini DSP Effect: Green Phaser (internal: GreenPhaser)
 * Primary slot: FX3_MOD[13] (also FX1[47], FX2_DRV[47])
 * ITCM base: 0x00040400  init: 0x000409D5  process: 0x00040A85  size: 4220 B
 * DTCM base: 0x2001E000 (FX3_MOD_RAM)  SDRAM base: None
 *
 * Knobs:
 *   knob[0] = Depth (0..255 -> 0.0..1.0; triangle LFO modulation depth, slewed)
 *   knob[1] = Rate  (0..255 -> 0.1..10.0 Hz via pow1_5, or sync note division 0..10 when Sync == 1)
 *   knob[2] = Sync  (0 = Free, 1 = Tempo Sync via *tapTempo in ms)
 */

#include "../decompiled_effect_common.h"

#define GREEN_PHASER_NUM_STAGES  4
#define GREEN_PHASER_ALLPASS_K   10.0f
#define GREEN_PHASER_SWEEP_SCALE 882.0f
#define GREEN_PHASER_SLEW_STEP   0.00022676f
#define GREEN_PHASER_TWO_PI      6.283185f
#define GREEN_PHASER_TWO_OVER_PI 0.6366197f
#define GREEN_PHASER_INV_255     0.003921569f

typedef struct {
    float b0;
    float b1;
    float a0;
    float a1;
} GreenPhaserCoeff;

typedef struct {
    float x;
    float xPrev;
    float y;
    float yPrev;
} GreenPhaserStage;

/*
 * DTCM state layout (originally FX3_MOD_RAM @ 0x2001E000, 196 bytes / 49 words):
 *   +0x00: s_lfoCounter        +0x04: s_freqTarget       +0x08: s_freqCur
 *   +0x0C: s_rateRaw           +0x10: s_rateInit         +0x14: s_depthTarget
 *   +0x18: s_depthCur          +0x1C: s_syncRaw          +0x20: s_syncInit
 *   +0x24..+0x30: s_coeffL     +0x34..+0x70: s_stagesL[4]
 *   +0x74..+0x80: s_coeffR     +0x84..+0xC0: s_stagesR[4]
 */
static int32_t s_lfoCounter;
static float s_freqTarget;
static float s_freqCur;
static float s_rateRaw;
static float s_rateInit;
static float s_depthTarget;
static float s_depthCur;
static float s_syncRaw;
static float s_syncInit;

static GreenPhaserCoeff s_coeffL;
static GreenPhaserStage s_stagesL[GREEN_PHASER_NUM_STAGES];
static GreenPhaserCoeff s_coeffR;
static GreenPhaserStage s_stagesR[GREEN_PHASER_NUM_STAGES];

/* Lookup multiplier for Sync == 1 (Rate index 0..10, default 1.0f). */
static float green_phaser_sync_mult(int32_t idx)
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

/* Shapes unipolar LFO modulation with 5th-order polynomial and updates 1st-order allpass coeffs. */
static void green_phaser_update_coeff(GreenPhaserCoeff *coeff, float lfoSigned, float depth)
{
    float x = ((lfoSigned + 1.0f) * 0.5f * depth) * 0.5f;
    float x5 = x * x * x * x * x;
    float shaped = (x5 * 0.5f + x * 0.5f) * 0.5f;
    float c = shaped * GREEN_PHASER_SWEEP_SCALE;
    const float k = GREEN_PHASER_ALLPASS_K;

    coeff->b0 = c - k;
    coeff->b1 = -c - k;
    coeff->a0 = k + c;
    coeff->a1 = k - c;
}

/* Processes one channel through 4 cascaded 1st-order allpass stages and sums with dry. */
static float green_phaser_process_channel(GreenPhaserStage stages[GREEN_PHASER_NUM_STAGES],
                                          const GreenPhaserCoeff *c,
                                          float in)
{
    float sig = in;
    for (int32_t s = 0; s < GREEN_PHASER_NUM_STAGES; s++) {
        GreenPhaserStage *st = &stages[s];
        st->x = sig;
        float y = (sig * c->b0 + st->xPrev * c->b1 - st->yPrev * c->a1) / c->a0;
        st->y = y;
        st->xPrev = sig;
        st->yPrev = y;
        sig = y;
    }
    return sig + in;
}

void Green_Phaser_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_depthCur = (float)knob[0] * GREEN_PHASER_INV_255;
    s_rateInit = (float)knob[1];
    s_syncInit = (float)knob[2];
    s_lfoCounter = 0;
    s_freqCur = 0.0f;

    memset(s_stagesL, 0, sizeof(s_stagesL));
    memset(s_stagesR, 0, sizeof(s_stagesR));
}

void Green_Phaser_process(float *data,
                          uint16_t frameSize,
                          uint16_t *knob,
                          uchar *bypassType,
                          uchar *moduleSwitch,
                          uint16_t *tapTempo,
                          uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_depthTarget = (float)knob[0] * GREEN_PHASER_INV_255;
    s_rateRaw     = (float)knob[1];
    int32_t rateIdx = (int32_t)s_rateRaw;

    s_syncRaw = (float)knob[2];
    int32_t syncMode = (int32_t)s_syncRaw;
    uint16_t tapMs = *tapTempo;

    if (syncMode == 1) {
        float mult = green_phaser_sync_mult(rateIdx);
        s_freqTarget = 1.0f / ((float)tapMs * 44.1f * mult);
    } else {
        s_freqTarget = 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
    }

    float depthStep = (s_depthTarget - s_depthCur) * GREEN_PHASER_SLEW_STEP;
    float freqStep  = (s_freqTarget - s_freqCur) * GREEN_PHASER_SLEW_STEP;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int16_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        s_depthCur += depthStep;
        s_freqCur  += freqStep;
        float periodSamples = 1.0f / s_freqCur;
        float inL = data[i];

        float triLfo = asinf(sinf(s_freqCur * GREEN_PHASER_TWO_PI * (float)s_lfoCounter)) *
                       GREEN_PHASER_TWO_OVER_PI;
        s_lfoCounter++;
        if ((float)s_lfoCounter >= periodSamples) {
            s_lfoCounter = 0;
        }

        green_phaser_update_coeff(&s_coeffL,  triLfo, s_depthCur);
        green_phaser_update_coeff(&s_coeffR, -triLfo, s_depthCur);

        data[i]     = green_phaser_process_channel(s_stagesL, &s_coeffL, inL);
        data[i + 1] = green_phaser_process_channel(s_stagesR, &s_coeffR, inL);
    }
}
