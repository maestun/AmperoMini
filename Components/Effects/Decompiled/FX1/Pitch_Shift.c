/*
 * Decompiled Ampero Mini DSP Effect: Pitch Shift (internal: PitchShift)
 * Primary slot: FX1[53] (also FX2_DRV[53])
 * ITCM base: 0x00023800  init: 0x000239A5  process: 0x00023AB1  size: 3884 B
 * DTCM base: 0x20016C00 (FX1_RAM)  SDRAM base: 0x80780000 (FX1_SDRAM, 16384 B)
 *
 * Knobs:
 *   knob[0] = Pitch    (0..48 -> -24..+24 semitones via kPitchTable[49], 24 = 0 st)
 *   knob[1] = Volume   (0..255 -> 0.0..1.0; master output gain = Volume * 2.0f)
 *   knob[2] = Position (0..255 -> 0.0..1.0; expression sweep 0..100% of Pitch shift)
 *   knob[3] = Dry      (0..255 -> 0.0..1.0; dry signal mix before Volume gain)
 */

#include "../decompiled_effect_common.h"

#define PITCH_SHIFT_DELAY_LEN   4096
#define PITCH_SHIFT_PHASE_MOD   1048576 /* 4096 << 8 (Q24.8 delay-line period) */

/*
 * Plugin-local fixed-point sine window LUT (RODATA @ 0x00023DCC, PLUGIN+0x5CC, 513 int32s).
 * Grains traverse indices 0..256 (the positive half-sine lobe, scaled by +-32767).
 */
static const int32_t kWindowTable[513] = {
    0, 403, 806, 1208, 1611, 2013, 2415, 2817, 3218, 3619, 4019, 4419, 4817, 5216, 5613, 6009,
    6405, 6800, 7193, 7586, 7977, 8367, 8756, 9144, 9530, 9915, 10298, 10680, 11060, 11438, 11815, 12190,
    12563, 12934, 13303, 13671, 14036, 14399, 14760, 15118, 15474, 15828, 16180, 16529, 16876, 17220, 17561, 17900,
    18236, 18570, 18900, 19228, 19553, 19875, 20193, 20509, 20822, 21131, 21438, 21741, 22041, 22337, 22630, 22920,
    23206, 23489, 23768, 24043, 24315, 24584, 24848, 25109, 25366, 25619, 25868, 26114, 26355, 26593, 26826, 27055,
    27281, 27502, 27719, 27931, 28140, 28344, 28544, 28740, 28931, 29118, 29301, 29479, 29653, 29822, 29987, 30147,
    30303, 30454, 30600, 30742, 30879, 31011, 31139, 31262, 31381, 31494, 31603, 31707, 31807, 31901, 31991, 32075,
    32155, 32231, 32301, 32366, 32427, 32482, 32533, 32579, 32619, 32655, 32686, 32712, 32733, 32749, 32760, 32767,
    32767, 32764, 32755, 32742, 32723, 32700, 32671, 32638, 32600, 32556, 32508, 32455, 32397, 32334, 32266, 32194,
    32116, 32034, 31946, 31854, 31757, 31656, 31549, 31438, 31322, 31201, 31076, 30946, 30811, 30671, 30527, 30379,
    30225, 30067, 29905, 29738, 29567, 29391, 29210, 29025, 28836, 28643, 28445, 28243, 28036, 27826, 27611, 27392,
    27168, 26941, 26710, 26474, 26235, 25991, 25744, 25493, 25238, 24979, 24716, 24450, 24180, 23906, 23629, 23348,
    23063, 22775, 22484, 22189, 21891, 21590, 21285, 20977, 20666, 20352, 20034, 19714, 19391, 19064, 18735, 18403,
    18069, 17731, 17391, 17048, 16703, 16355, 16005, 15652, 15297, 14939, 14579, 14218, 13853, 13487, 13119, 12749,
    12377, 12003, 11627, 11249, 10870, 10489, 10107, 9723, 9337, 8950, 8562, 8172, 7782, 7390, 6997, 6603,
    6207, 5811, 5414, 5017, 4618, 4219, 3819, 3419, 3018, 2616, 2214, 1812, 1410, 1007, 604, 201,
    0, -201, -604, -1007, -1410, -1812, -2214, -2616, -3018, -3419, -3819, -4219, -4618, -5017, -5414, -5811,
    -6207, -6603, -6997, -7390, -7782, -8172, -8562, -8950, -9337, -9723, -10107, -10489, -10870, -11249, -11627, -12003,
    -12377, -12749, -13119, -13487, -13853, -14218, -14579, -14939, -15297, -15652, -16005, -16355, -16703, -17048, -17391, -17731,
    -18069, -18403, -18735, -19064, -19391, -19714, -20034, -20352, -20666, -20977, -21285, -21590, -21891, -22189, -22484, -22775,
    -23063, -23348, -23629, -23906, -24180, -24450, -24716, -24979, -25238, -25493, -25744, -25991, -26235, -26474, -26710, -26941,
    -27168, -27392, -27611, -27826, -28036, -28243, -28445, -28643, -28836, -29025, -29210, -29391, -29567, -29738, -29905, -30067,
    -30225, -30379, -30527, -30671, -30811, -30946, -31076, -31201, -31322, -31438, -31549, -31656, -31757, -31854, -31946, -32034,
    -32116, -32194, -32266, -32334, -32397, -32455, -32508, -32556, -32600, -32638, -32671, -32700, -32723, -32742, -32755, -32764,
    -32767, -32767, -32760, -32749, -32733, -32712, -32686, -32655, -32619, -32579, -32533, -32482, -32427, -32366, -32301, -32231,
    -32155, -32075, -31991, -31901, -31807, -31707, -31603, -31494, -31381, -31262, -31139, -31011, -30879, -30742, -30600, -30454,
    -30303, -30147, -29987, -29822, -29653, -29479, -29301, -29118, -28931, -28740, -28544, -28344, -28140, -27931, -27719, -27502,
    -27281, -27055, -26826, -26593, -26355, -26114, -25868, -25619, -25366, -25109, -24848, -24584, -24315, -24043, -23768, -23489,
    -23206, -22920, -22630, -22337, -22041, -21741, -21438, -21131, -20822, -20509, -20193, -19875, -19553, -19228, -18900, -18570,
    -18236, -17900, -17561, -17220, -16876, -16529, -16180, -15828, -15474, -15118, -14760, -14399, -14036, -13671, -13303, -12934,
    -12563, -12190, -11815, -11438, -11060, -10680, -10298, -9915, -9530, -9144, -8756, -8367, -7977, -7586, -7193, -6800,
    -6405, -6009, -5613, -5216, -4817, -4419, -4019, -3619, -3218, -2817, -2415, -2013, -1611, -1208, -806, -403,
    0
};

/*
 * Plugin-local semitone rate-offset LUT (RODATA @ 0x000245D0, PLUGIN+0xDD0, 49 floats).
 * Entry [k] = 1.0 - 2^((k - 24) / 12) for -24..+24 semitones (index 24 = 0.0f).
 */
static const float kPitchTable[49] = {
    0.75f, 0.735134184f, 0.719384372f, 0.702698171f, 0.685019672f, 0.666289985f, 0.646446586f, 0.625423193f,
    0.603149712f, 0.579551697f, 0.554550588f, 0.52806282f, 0.5f, 0.470268399f, 0.438768893f, 0.405396402f,
    0.370039403f, 0.33258f, 0.292893201f, 0.250846386f, 0.206299394f, 0.159103498f, 0.109101199f, 0.0561255999f,
    0.0f, -0.0594630986f, -0.122461997f, -0.189207107f, -0.259921014f, -0.33483991f, -0.414213598f, -0.498307109f,
    -0.587401092f, -0.681792796f, -0.781797409f, -0.887748599f, -1.0f, -1.11892617f, -1.24492407f, -1.37841415f,
    -1.51984215f, -1.66967964f, -1.82842708f, -1.99661422f, -2.17480206f, -2.36358571f, -2.56359482f, -2.7754972f,
    -3.0f
};

/*
 * DTCM state layout (originally FX1_RAM @ 0x20016C00, 116 bytes / 29 words):
 *   +0x00: s_numTaps (3)        +0x04: s_winNorm (32768)
 *   +0x08: s_phasePeriod (1<<20)+0x0C: s_phaseScale (1<<24)
 *   +0x10: s_readIdxTmp         +0x14: s_writeIdx
 *   +0x18: s_delayLen (4096)    +0x1C: s_lpfA1 (0.06956889f)
 *   +0x20: s_pitchRaw           +0x24: s_pitchCur
 *   +0x28: s_dryTarget          +0x2C: s_dryCur
 *   +0x30: s_volTarget          +0x34: s_volCur
 *   +0x38: s_posTarget          +0x3C: s_posCur
 *   +0x40: s_grainPhase[2]      +0x48: s_speedBase
 *   +0x4C: s_speedCur           +0x50: s_lpfB[2]
 *   +0x58: s_lpfX[2]            +0x60: s_lpfY[2]
 *   +0x68: s_unusedTapPhases[3]
 */
static int32_t s_numTaps;
static int32_t s_winNorm;
static int32_t s_phasePeriod;
static int32_t s_phaseScale;
static int32_t s_readIdxTmp;
static int32_t s_writeIdx;
static int32_t s_delayLen;
static float s_lpfA1;

static float s_pitchRaw;
static float s_pitchCur;
static float s_dryTarget;
static float s_dryCur;
static float s_volTarget;
static float s_volCur;
static float s_posTarget;
static float s_posCur;

static int32_t s_grainPhase[2];
static float s_speedBase;
static float s_speedCur;
static float s_lpfB[2];
static float s_lpfX[2];
static float s_lpfY[2];
static int32_t s_unusedTapPhases[3];

/* SDRAM circular delay buffer (originally FX1_SDRAM @ 0x80780000, 16384 bytes) */
static float s_delayBuf[PITCH_SHIFT_DELAY_LEN];

/* Wraps a Q24.8 delay index into [0, PITCH_SHIFT_DELAY_LEN - 1]. */
static int32_t pitch_shift_wrap_idx(int32_t idx, int32_t delayLen)
{
    s_readIdxTmp = idx;
    if (idx < 0) {
        idx += delayLen;
        s_readIdxTmp = idx;
    }
    return idx;
}

/* Evaluates one dual-grain windowed delay tap and advances its Q24.8 phase. */
static float pitch_shift_read_grain(int32_t grain, float speed, int32_t writeIdx)
{
    int32_t phase = (int32_t)((float)s_grainPhase[grain] + speed);
    s_grainPhase[grain] = phase;

    if (phase > s_phasePeriod) {
        phase -= s_phasePeriod;
        s_grainPhase[grain] = phase;
    } else if (phase < 0) {
        phase += s_phasePeriod;
        s_grainPhase[grain] = phase;
    }

    int32_t idx0 = pitch_shift_wrap_idx(writeIdx - (phase >> 8), s_delayLen);
    int32_t frac = phase & 0xFF;
    float sample0 = s_delayBuf[idx0];

    int32_t idx1 = pitch_shift_wrap_idx(idx0 - 1, s_delayLen);
    float sample1 = s_delayBuf[idx1];

    float fracF = (float)frac;
    float interp = ((256.0f - fracF) * sample0 + sample1 * fracF) / 256.0f;

    /* Map Q24.8 phase into 0..256 half-sine window index + 7-bit fractional blend. */
    int32_t winPhase = phase >> 5;
    int32_t winIdx = winPhase >> 7;
    int32_t winFrac = winPhase & 0x7F;
    int32_t w0 = kWindowTable[winIdx];
    int32_t w1 = kWindowTable[winIdx + 1];
    int32_t winVal = (((128 - winFrac) * w0) >> 7) + ((winFrac * w1) >> 7);

    return interp * (float)winVal;
}

void Pitch_Shift_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    const float inv255 = 0.003921569f;

    s_pitchCur = (float)knob[0];
    s_volCur = (float)knob[1] * inv255;
    s_posCur = (float)knob[2] * inv255;
    s_dryCur = (float)knob[3] * inv255;

    s_numTaps = 3;
    s_winNorm = 32768;
    s_phasePeriod = PITCH_SHIFT_PHASE_MOD;
    s_phaseScale = 16777216;
    s_delayLen = PITCH_SHIFT_DELAY_LEN;

    s_lpfB[0] = 0.5347844f;
    s_lpfB[1] = 0.5347844f;
    s_lpfA1 = 0.06956889f;
    s_lpfX[0] = 0.0f;
    s_lpfX[1] = 0.0f;
    s_lpfY[0] = 0.0f;
    s_lpfY[1] = 0.0f;

    s_readIdxTmp = 0;
    s_writeIdx = 0;

    memset(s_delayBuf, 0, sizeof(s_delayBuf));

    for (int i = 0; i < s_numTaps; i++) {
        s_unusedTapPhases[i] = (i * s_phasePeriod) / s_numTaps;
    }

    s_grainPhase[0] = 0;
    s_grainPhase[1] = s_phasePeriod / 2;
}

void Pitch_Shift_process(float *data,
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

    const float inv255 = 0.003921569f;

    s_pitchRaw = (float)knob[0];
    s_volTarget = (float)knob[1] * inv255;
    s_posTarget = (float)knob[2] * inv255;
    s_dryTarget = (float)knob[3] * inv255;

    s_pitchCur = s_pitchRaw;
    s_dryCur = s_dryTarget;
    s_volCur = s_volTarget;
    s_posCur = s_posTarget;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    int32_t pitchIdx = (int32_t)s_pitchRaw;
    if (pitchIdx < 0) {
        pitchIdx = 0;
    } else if (pitchIdx > 48) {
        pitchIdx = 48;
    }

    const float volGain = s_volCur * 2.0f;
    const float baseSpeed = kPitchTable[24] * 256.0f; /* 0.0f (unshifted) */

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (*moduleSwitch != 0) {
            float in = data[i];

            int32_t writePos = s_writeIdx;
            s_delayBuf[writePos] = in;
            int32_t nextWrite = writePos + 1;
            s_writeIdx = (nextWrite >= s_delayLen) ? 0 : nextWrite;

            s_speedBase = baseSpeed;
            float targetSpeed = kPitchTable[pitchIdx] * 256.0f;
            float speed = baseSpeed + s_posCur * (targetSpeed - baseSpeed);
            s_speedCur = speed;

            float grainSum = 0.0f;
            for (int g = 0; g < 2; g++) {
                grainSum += pitch_shift_read_grain(g, speed, s_writeIdx);
            }

            float wetRaw = (grainSum * 1.5f) / (float)s_winNorm;

            /* 1st-order ~12 kHz low-pass smoothing filter on pitch-shifted signal */
            s_lpfX[0] = wetRaw;
            s_lpfY[0] = s_lpfB[0] * s_lpfX[0] + s_lpfB[1] * s_lpfX[1] - s_lpfA1 * s_lpfY[1];
            s_lpfX[1] = s_lpfX[0];
            s_lpfY[1] = s_lpfY[0];

            float out = (s_lpfY[0] * 0.7f + in * s_dryCur) * volGain;
            data[i] = out;
            data[i + 1] = out;
        }
    }
}
