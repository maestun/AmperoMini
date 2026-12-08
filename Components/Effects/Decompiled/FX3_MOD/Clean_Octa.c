/*
 * Decompiled Ampero Mini DSP Effect: Clean Octa (internal: CleanOcta)
 * Primary slot: FX3_MOD[21] (also FX1[13], FX2_DRV[29])
 * ITCM base: 0x00040400  init: 0x000405A5  process: 0x000406A9  size: 3768 B
 * DTCM base: 0x2001E000 (FX3_MOD_RAM)  SDRAM base: 0x80800000 (FX3_MOD_SDRAM, 16384 B)
 *
 * Knobs:
 *   knob[0] = Low Oct  (0..255 -> 0.0..1.0; -12 semitones / -1 octave wet level)
 *   knob[1] = High Oct (0..255 -> 0.0..1.0; +12 semitones / +1 octave wet level)
 *   knob[2] = Dry      (0..255 -> 0.0..1.0; dry signal mix)
 */

#include "../decompiled_effect_common.h"

#define CLEAN_OCTA_DELAY_LEN    4096
#define CLEAN_OCTA_PHASE_MOD    1048576 /* 4096 << 8 (Q24.8 delay-line period) */
#define CLEAN_OCTA_INV_32768    3.051758e-05f
#define CLEAN_OCTA_LOW_SPEED    128.0f  /* (1 - 2^(-1)) * 256 = +0.5 * 256 */
#define CLEAN_OCTA_HIGH_SPEED   (-256.0f) /* (1 - 2^(+1)) * 256 = -1.0 * 256 */
#define CLEAN_OCTA_LPF_B        0.5347844f
#define CLEAN_OCTA_LPF_A1       0.06956889f
#define CLEAN_OCTA_INV_255      0.003921569f

/*
 * Plugin-local fixed-point sine window LUT (RODATA @ 0x00040A44, PLUGIN+0x644, 513 int32s).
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
 * DTCM state layout (originally FX3_MOD_RAM @ 0x2001E000, 136 bytes / 34 words):
 *   +0x00: s_delayLen (4096)    +0x04: s_lpfA1 (0.06956889f)
 *   +0x08: s_lowOctCur          +0x0C: s_lowOctInit
 *   +0x10: s_highOctCur         +0x14: s_highOctInit
 *   +0x18: s_dryCur             +0x1C: s_dryInit
 *   +0x20: s_readIdx[2]         +0x28: s_writeIdx[2]
 *   +0x30: s_lowSpeed           +0x34: s_highSpeed
 *   +0x38: s_lpfB[2]            +0x40: s_lowPhase[2][3]
 *   +0x58: s_highPhase[2][2]    +0x68: s_lpfX[2][2]
 *   +0x78: s_lpfY[2][2]
 */
static int32_t s_delayLen;
static float s_lpfA1;
static float s_lowOctCur;
static float s_lowOctInit;
static float s_highOctCur;
static float s_highOctInit;
static float s_dryCur;
static float s_dryInit;

static int32_t s_readIdx[2];
static int32_t s_writeIdx[2];
static float s_lowSpeed;
static float s_highSpeed;
static float s_lpfB[2];
static int32_t s_lowPhase[2][3];
static int32_t s_highPhase[2][2];
static float s_lpfX[2][2];
static float s_lpfY[2][2];

/* SDRAM circular delay buffer (originally FX3_MOD_SDRAM @ 0x80800000, 16384 bytes) */
static float s_delayBuf[CLEAN_OCTA_DELAY_LEN];

/* Wraps a circular buffer index into [0, delayLen - 1] when negative. */
static int32_t clean_octa_wrap_read_idx(int32_t idx, int32_t delayLen)
{
    if (idx < 0) {
        idx += delayLen;
    }
    return idx;
}

/* Advances a multi-grain Q24.8 pitch shifter over the shared delay line. */
static float clean_octa_run_shifter(int32_t *phases,
                                    int32_t numGrains,
                                    float speedQ8,
                                    int32_t writeIdx,
                                    int32_t ch)
{
    float sum = 0.0f;

    for (int32_t g = 0; g < numGrains; g++) {
        int32_t phase = (int32_t)((float)phases[g] + speedQ8);
        phases[g] = phase;
        if (phase > CLEAN_OCTA_PHASE_MOD) {
            phase -= CLEAN_OCTA_PHASE_MOD;
            phases[g] = phase;
        } else if (phase < 0) {
            phase += CLEAN_OCTA_PHASE_MOD;
            phases[g] = phase;
        }

        int32_t idx0 = clean_octa_wrap_read_idx(writeIdx - (phase >> 8), s_delayLen);
        s_readIdx[ch] = idx0;
        float sample0 = s_delayBuf[idx0];

        int32_t idx1 = clean_octa_wrap_read_idx(idx0 - 1, s_delayLen);
        s_readIdx[ch] = idx1;
        float sample1 = s_delayBuf[idx1];

        float frac = (float)(phase & 0xFF);
        float interp = ((256.0f - frac) * sample0 + frac * sample1) / 256.0f;

        int32_t w = phase >> 5;
        int32_t winIdx = w >> 7;
        int32_t winFrac = w & 0x7F;
        int32_t winVal = (((128 - winFrac) * kWindowTable[winIdx]) >> 7) +
                         ((winFrac * kWindowTable[winIdx + 1]) >> 7);

        sum += interp * (float)winVal;
    }

    return sum;
}

void Clean_Octa_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_lowOctInit  = (float)knob[0] * CLEAN_OCTA_INV_255;
    s_highOctInit = (float)knob[1] * CLEAN_OCTA_INV_255;
    s_dryInit     = (float)knob[2] * CLEAN_OCTA_INV_255;

    s_delayLen = CLEAN_OCTA_DELAY_LEN;
    s_lpfA1    = CLEAN_OCTA_LPF_A1;
    s_lpfB[0]  = CLEAN_OCTA_LPF_B;
    s_lpfB[1]  = CLEAN_OCTA_LPF_B;

    for (int32_t ch = 0; ch < 2; ch++) {
        s_readIdx[ch]  = 0;
        s_writeIdx[ch] = 0;
        memset(s_delayBuf, 0, sizeof(s_delayBuf));

        s_lowPhase[ch][0] = 0;
        s_lowPhase[ch][1] = 0x55555; /* 1048576 / 3 (120 deg) */
        s_lowPhase[ch][2] = 0xAAAAA; /* 2 * 1048576 / 3 (240 deg) */

        s_highPhase[ch][0] = 0;
        s_highPhase[ch][1] = 0x80000; /* 1048576 / 2 (180 deg) */

        s_lpfX[ch][0] = 0.0f;
        s_lpfX[ch][1] = 0.0f;
        s_lpfY[ch][0] = 0.0f;
        s_lpfY[ch][1] = 0.0f;
    }
}

void Clean_Octa_process(float *data,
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

    s_lowOctCur  = (float)knob[0] * CLEAN_OCTA_INV_255;
    s_highOctCur = (float)knob[1] * CLEAN_OCTA_INV_255;
    s_dryCur     = (float)knob[2] * CLEAN_OCTA_INV_255;

    s_lowOctInit  = s_lowOctCur;
    s_highOctInit = s_highOctCur;
    s_dryInit     = s_dryCur;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int32_t i = 0; i < (int16_t)frameSize; i += 2) {
        if (*moduleSwitch == 0) {
            continue;
        }

        const int32_t ch = 0;
        float inL = data[i];

        int32_t wr = s_writeIdx[ch];
        s_delayBuf[wr] = inL;
        wr++;
        s_writeIdx[ch] = (wr >= s_delayLen) ? 0 : wr;
        int32_t curWriteIdx = s_writeIdx[ch];

        s_lowSpeed = CLEAN_OCTA_LOW_SPEED;
        float lowSum = clean_octa_run_shifter(s_lowPhase[ch], 3, CLEAN_OCTA_LOW_SPEED, curWriteIdx, ch);

        s_highSpeed = CLEAN_OCTA_HIGH_SPEED;
        float highSum = clean_octa_run_shifter(s_highPhase[ch], 2, CLEAN_OCTA_HIGH_SPEED, curWriteIdx, ch);

        float lowOct  = lowSum * CLEAN_OCTA_INV_32768;
        float highOct = (highSum * 1.5f) * CLEAN_OCTA_INV_32768;

        s_lpfX[ch][0] = highOct;
        float lpfOut = highOct * s_lpfB[0] + s_lpfX[ch][1] * s_lpfB[1] - s_lpfY[ch][1] * s_lpfA1;
        s_lpfY[ch][0] = lpfOut;
        s_lpfX[ch][1] = s_lpfX[ch][0];
        s_lpfY[ch][1] = s_lpfY[ch][0];

        float out = lowOct * s_lowOctCur + lpfOut * s_highOctCur + inL * s_dryCur;
        data[i]     = out;
        data[i + 1] = out;
    }
}
