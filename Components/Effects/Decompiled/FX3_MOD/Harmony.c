/*
 * Decompiled Ampero Mini DSP Effect: Harmony (internal: Harmony)
 * Primary slot: FX3_MOD[22] (also FX1[14], FX2_DRV[30])
 * ITCM base: 0x00040400  init: 0x00040881  process: 0x00040981  size: 2776 B
 * DTCM base: 0x2001E000 (FX3_MOD_RAM)  SDRAM base: 0x80800000 (FX3_MOD_SDRAM, 65536 B)
 *
 * Knobs:
 *   knob[0] = Hi Pitch   (0..24 -> 0..+24 semitones; indexed as 24 + HiPitch in kPitchRatioTable)
 *   knob[1] = Low Pitch  (0..24 -> 0..-24 semitones; indexed as 24 - LowPitch in kPitchRatioTable)
 *   knob[2] = Dry        (0..255 -> 0.0..1.0; dry signal mix)
 *   knob[3] = Hi Volume  (0..255 -> 0.0..1.0; high harmony wet gain * 0.7)
 *   knob[4] = Low Volume (0..255 -> 0.0..1.0; low harmony wet gain * 0.7)
 */

#include "../decompiled_effect_common.h"

#define HARMONY_DELAY_LEN       4096
#define HARMONY_DELAY_MIN       12.0f
#define HARMONY_DELAY_MAX       4084.0f
#define HARMONY_DELAY_SPAN      4072.0f
#define HARMONY_DELAY_HALF      2036.0f
#define HARMONY_DELAY_MID       2048.0f
#define HARMONY_INV_SPAN        0.0002455796f /* 1.0f / 4072.0f */
#define HARMONY_WET_SCALE       0.7f
#define HARMONY_LPF_B           0.5347844f
#define HARMONY_LPF_A1          0.06956889f
#define HARMONY_INV_255         0.003921569f

/*
 * Plugin-local semitone pitch-ratio LUT (RODATA @ 0x00040D8C, PLUGIN+0x98C, 49 floats).
 * Entry [k] = 2^((k - 24) / 12) for -24..+24 semitones (index 24 = 1.0f).
 */
static const float kPitchRatioTable[49] = {
    0.25f, 0.264865994f, 0.280615985f, 0.297302008f, 0.31498f, 0.333710015f, 0.353552997f, 0.374576986f,
    0.39684999f, 0.420448005f, 0.445448995f, 0.471937001f, 0.5f, 0.529731989f, 0.561231017f, 0.594604015f,
    0.629961014f, 0.66742003f, 0.707107008f, 0.749153972f, 0.793700993f, 0.84089601f, 0.890899003f, 0.943874002f,
    1.0f, 1.05946004f, 1.12246001f, 1.18921006f, 1.25992f, 1.33484006f, 1.41420996f, 1.49830997f,
    1.58739996f, 1.68178999f, 1.78180003f, 1.88775003f, 2.0f, 2.1189301f, 2.24492002f, 2.3784101f,
    2.51984f, 2.66968012f, 2.82842994f, 2.99660993f, 3.17479992f, 3.36359f, 3.56359005f, 3.77550006f,
    4.0f
};

/*
 * DTCM state layout (originally FX3_MOD_RAM @ 0x2001E000, 136 bytes / 34 words):
 *   +0x00: s_delayLen (4096)    +0x04: s_lpfA1 (0.06956889f)
 *   +0x08: s_hiPitchCur         +0x0C: s_hiPitchInit
 *   +0x10: s_loPitchCur         +0x14: s_loPitchInit
 *   +0x18: s_dryCur             +0x1C: s_dryInit
 *   +0x20: s_hiVolCur           +0x24: s_hiVolInit
 *   +0x28: s_loVolCur           +0x2C: s_loVolInit
 *   +0x30: s_lpfB[2]            +0x38: s_lpfX[2][2]
 *   +0x48: s_lpfY[2][2]         +0x58: s_delayFloat[2][2]
 *   +0x68: s_writeIdx[2][2]     +0x78: s_readIdx[2][2]
 */
static int32_t s_delayLen;
static float s_lpfA1;
static float s_hiPitchCur;
static float s_hiPitchInit;
static float s_loPitchCur;
static float s_loPitchInit;
static float s_dryCur;
static float s_dryInit;
static float s_hiVolCur;
static float s_hiVolInit;
static float s_loVolCur;
static float s_loVolInit;

static float s_lpfB[2];
static float s_lpfX[2][2];
static float s_lpfY[2][2];
static float s_delayFloat[2][2];
static int32_t s_writeIdx[2][2];
static int32_t s_readIdx[2][2];

/* SDRAM dual delay banks (originally FX3_MOD_SDRAM @ 0x80800000 and 0x80808000, 65536 B) */
static float s_delayBuf0[2][HARMONY_DELAY_LEN];
static float s_delayBuf1[2][HARMONY_DELAY_LEN];

/* Wraps a fractional delay length into [12.0f, 4084.0f]. */
static float harmony_wrap_delay(float d)
{
    while (d > HARMONY_DELAY_MAX) {
        d -= HARMONY_DELAY_SPAN;
    }
    while (d < HARMONY_DELAY_MIN) {
        d += HARMONY_DELAY_SPAN;
    }
    return d;
}

/* Writes one sample to a delay line and reads a linearly interpolated fractional tap. */
static float harmony_delay_tap(float *buf,
                               int32_t *writeIdx,
                               int32_t *readIdx,
                               float in,
                               float delaySamples)
{
    int32_t wr = *writeIdx;
    buf[wr] = in;
    wr++;

    int32_t intDelay = (int32_t)delaySamples;
    float frac = delaySamples - (float)intDelay;

    int32_t rd = wr - intDelay;
    if (rd < 0) {
        rd += s_delayLen;
    }
    *readIdx = rd;
    *writeIdx = (wr >= HARMONY_DELAY_LEN) ? 0 : wr;

    float s0 = buf[rd];
    int32_t rdPrev = rd - 1;
    if (rdPrev < 0) {
        rdPrev += s_delayLen;
    }
    *readIdx = rdPrev;
    float s1 = buf[rdPrev];

    return s0 * (1.0f - frac) + s1 * frac;
}

/* Processes one harmony pitch-shift voice with cosine crossfade and 12 kHz LPF. */
static float harmony_process_voice(float in, float pitchSemitones, int32_t voice)
{
    int32_t idx = (int32_t)(pitchSemitones + 24.0f);
    float ratio = kPitchRatioTable[idx];

    float step = 0.0f;
    float delay0;
    if (ratio == 1.0f) {
        delay0 = HARMONY_DELAY_MID;
        s_delayFloat[voice][0] = delay0;
    } else {
        step = 1.0f - ratio;
        delay0 = s_delayFloat[voice][0];
    }

    delay0 = harmony_wrap_delay(delay0 + step);
    s_delayFloat[voice][0] = delay0;

    float delay1 = harmony_wrap_delay(delay0 + HARMONY_DELAY_HALF);
    s_delayFloat[voice][1] = delay1;

    float tap0 = harmony_delay_tap(s_delayBuf0[voice], &s_writeIdx[voice][0], &s_readIdx[voice][0], in, delay0);
    float tap1 = harmony_delay_tap(s_delayBuf1[voice], &s_writeIdx[voice][1], &s_readIdx[voice][1], in, delay1);

    float w = fabsf(cosf((s_delayFloat[voice][0] - HARMONY_DELAY_MIN) * PI * HARMONY_INV_SPAN));
    float wet = (1.0f - w) * tap0 + w * tap1;

    s_lpfX[voice][0] = wet;
    float y = wet * s_lpfB[0] + s_lpfX[voice][1] * s_lpfB[1] - s_lpfY[voice][1] * s_lpfA1;
    s_lpfY[voice][0] = y;
    s_lpfX[voice][1] = wet;
    s_lpfY[voice][1] = y;

    return y;
}

void Harmony_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_delayLen    = HARMONY_DELAY_LEN;
    s_lpfA1       = HARMONY_LPF_A1;
    s_hiPitchInit = (float)knob[0];
    s_loPitchInit = (float)knob[1];
    s_dryInit     = (float)knob[2] * HARMONY_INV_255;
    s_hiVolInit   = (float)knob[3] * HARMONY_INV_255;
    s_loVolInit   = (float)knob[4] * HARMONY_INV_255;

    s_lpfB[0] = HARMONY_LPF_B;
    s_lpfB[1] = HARMONY_LPF_B;

    memset(s_lpfX, 0, sizeof(s_lpfX));
    memset(s_lpfY, 0, sizeof(s_lpfY));
    memset(s_delayFloat, 0, sizeof(s_delayFloat));
    memset(s_writeIdx, 0, sizeof(s_writeIdx));
    memset(s_readIdx, 0, sizeof(s_readIdx));
    memset(s_delayBuf0, 0, sizeof(s_delayBuf0));
    memset(s_delayBuf1, 0, sizeof(s_delayBuf1));
}

void Harmony_process(float *data,
                     uint16_t frameSize,
                     uint16_t *knob,
                     uchar *bypassType,
                     uchar *moduleSwitch,
                     uint16_t *tapTempo,
                     uint16_t *extParam)
{
    (void)bypassType;
    (void)tapTempo;
    (void)extParam;

    s_hiPitchCur = (float)knob[0];
    float loPitch = (float)knob[1];
    s_loPitchCur = loPitch;
    float loPitchNeg = -loPitch;

    s_dryCur   = (float)knob[2] * HARMONY_INV_255;
    s_hiVolCur = (float)knob[3] * HARMONY_INV_255;
    s_loVolCur = (float)knob[4] * HARMONY_INV_255;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int16_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        float inL = data[i];
        float hiVoice = harmony_process_voice(inL, s_hiPitchCur, 0);
        float loVoice = harmony_process_voice(inL, loPitchNeg, 1);

        float out = (hiVoice * s_hiVolCur) * HARMONY_WET_SCALE +
                    (loVoice * s_loVolCur) * HARMONY_WET_SCALE +
                    inL * s_dryCur;

        data[i]     = out;
        data[i + 1] = out;
    }
}
