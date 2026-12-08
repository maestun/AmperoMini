/*
 * Decompiled Ampero Mini DSP Effect: 90 Phaser (internal: Phaser90)
 * Primary slot: FX3_MOD[12] (also FX1[46], FX2_DRV[46])
 * ITCM base: 0x00040400  init: 0x000408A9  process: 0x0004093D  size: 3704 B
 * DTCM base: 0x2001E000 (FX3_MOD_RAM)  SDRAM base: None
 *
 * Knobs:
 *   knob[0] = Rate (0..255 -> 0.1..10.0 Hz via pow1_5, or sync note division 0..10 when Sync == 1)
 *   knob[1] = Sync (0 = Free, 1 = Tempo Sync via *tapTempo in ms)
 */

#include "../decompiled_effect_common.h"

#define PHASER90_NUM_STAGES     4
#define PHASER90_ALLPASS_K      0.01030715f
#define PHASER90_SWEEP_MIN      0.089684f
#define PHASER90_SWEEP_SPAN     0.171348f
#define PHASER90_FEEDBACK       0.44f
#define PHASER90_SLEW_STEP      0.00022676f
#define PHASER90_TWO_PI         6.283185f

typedef struct {
    float b0;
    float b1;
    float a0;
    float a1;
} Phaser90Coeff;

typedef struct {
    float x;
    float xPrev;
    float y;
    float yPrev;
} Phaser90Stage;

/*
 * DTCM state layout (originally FX3_MOD_RAM @ 0x2001E000, 188 bytes / 47 words):
 *   +0x00: s_lfoCounter        +0x04: s_freqTarget       +0x08: s_freqCur
 *   +0x0C: s_rateRaw           +0x10: s_rateInit         +0x14: s_syncRaw
 *   +0x18: s_syncInit          +0x1C..+0x28: s_coeffL
 *   +0x2C..+0x68: s_stagesL[4] +0x6C..+0x78: s_coeffR
 *   +0x7C..+0xB8: s_stagesR[4]
 */
static int32_t s_lfoCounter;
static float s_freqTarget;
static float s_freqCur;
static float s_rateRaw;
static float s_rateInit;
static float s_syncRaw;
static float s_syncInit;

static Phaser90Coeff s_coeffL;
static Phaser90Stage s_stagesL[PHASER90_NUM_STAGES];
static Phaser90Coeff s_coeffR;
static Phaser90Stage s_stagesR[PHASER90_NUM_STAGES];

/* Lookup multiplier for Sync == 1 (Rate index 0..10, default 1.0f). */
static float phaser90_sync_mult(int32_t idx)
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

/* Computes 1st-order allpass filter coefficients for a given modulation parameter c. */
static void phaser90_update_coeff(Phaser90Coeff *coeff, float c)
{
    const float k = PHASER90_ALLPASS_K;
    coeff->b0 = c - k;
    coeff->b1 = -c - k;
    coeff->a0 = c + k;
    coeff->a1 = k - c;
}

/* Runs one 1st-order allpass stage and updates its delay state. */
static float phaser90_allpass_step(Phaser90Stage *st, const Phaser90Coeff *c, float in)
{
    st->x = in;
    float y = (in * c->b0 + st->xPrev * c->b1 - st->yPrev * c->a1) / c->a0;
    st->y = y;
    st->xPrev = in;
    st->yPrev = y;
    return y;
}

/* Processes one channel's 4-stage allpass chain with feedback tapped from stage 3 into stage 1. */
static float phaser90_process_channel(Phaser90Stage stages[PHASER90_NUM_STAGES],
                                      const Phaser90Coeff *coeff,
                                      float in)
{
    float ap0 = phaser90_allpass_step(&stages[0], coeff, in);
    float fbIn = ap0 - stages[3].y * PHASER90_FEEDBACK;
    float ap1 = phaser90_allpass_step(&stages[1], coeff, fbIn);
    float ap2 = phaser90_allpass_step(&stages[2], coeff, ap1);
    float ap3 = phaser90_allpass_step(&stages[3], coeff, ap2);
    return ap3 + in;
}

void fx_90_Phaser_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_rateInit = (float)knob[0];
    s_syncInit = (float)knob[1];
    s_lfoCounter = 0;
    s_freqCur = 0.0f;

    memset(s_stagesL, 0, sizeof(s_stagesL));
    memset(s_stagesR, 0, sizeof(s_stagesR));
}

void fx_90_Phaser_process(float *data,
                          uint16_t frameSize,
                          uint16_t *knob,
                          uchar *bypassType,
                          uchar *moduleSwitch,
                          uint16_t *tapTempo,
                          uint16_t *extParam)
{
    (void)bypassType;
    (void)extParam;

    s_rateRaw = (float)knob[0];
    int32_t rateIdx = (int32_t)s_rateRaw;

    s_syncRaw = (float)knob[1];
    int32_t syncMode = (int32_t)s_syncRaw;
    uint16_t tapMs = *tapTempo;

    if (syncMode == 1) {
        float mult = phaser90_sync_mult(rateIdx);
        s_freqTarget = 1.0f / ((float)tapMs * 44.1f * mult);
    } else {
        s_freqTarget = 2.2676e-06f + pow1_5[rateIdx] * 0.0002244924f;
    }

    float freqStep = (s_freqTarget - s_freqCur) * PHASER90_SLEW_STEP;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int16_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        s_freqCur += freqStep;
        float periodSamples = 1.0f / s_freqCur;
        float inL = data[i];

        float lfo = sinf(s_freqCur * PHASER90_TWO_PI * (float)s_lfoCounter);
        s_lfoCounter++;
        if ((float)s_lfoCounter >= periodSamples) {
            s_lfoCounter = 0;
        }

        float cL = PHASER90_SWEEP_MIN + (lfo + 1.0f) * 0.5f * PHASER90_SWEEP_SPAN;
        float cR = PHASER90_SWEEP_MIN + (1.0f - lfo) * 0.5f * PHASER90_SWEEP_SPAN;

        phaser90_update_coeff(&s_coeffL, cL);
        phaser90_update_coeff(&s_coeffR, cR);

        data[i]     = phaser90_process_channel(s_stagesL, &s_coeffL, inL);
        data[i + 1] = phaser90_process_channel(s_stagesR, &s_coeffR, inL);
    }
}
