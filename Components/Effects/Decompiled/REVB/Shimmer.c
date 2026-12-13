/*
 * Decompiled Ampero Mini DSP Effect: Shimmer (internal: Shimmer)
 * Primary slot: REVB[9] (20160 bytes)
 * ITCM base: 0x00049000 | DTCM base: 0x20021800 | SDRAM base: 0x80720000
 * Entry points: Shimmer_init @ 0x0004B14D, Shimmer_process @ 0x0004B1F5
 *
 * Architecture:
 *   Stereo input + stereo reverb feedback -> stereo dual-tap +12 semitone
 *   (octave-up) granular pitch shifter (4096-sample SDRAM buffers, Q15 sine
 *   window, 12 kHz 1st-order LPF) -> 60% dry / 40% pitch-shifted blend ->
 *   mono sum -> 1.0 Hz LFO-modulated pre-delay chorus (50..150 ms +/- 2.5 ms,
 *   50/50 with direct mono blend) -> 4-channel orthogonal FDN tank (2048,
 *   2187, 2401, 3125 samples) -> stereo tap summing -> post-FDN stereo
 *   tunable 2-band shelving filter (Lo End @ 250 Hz, Hi End @ 3000 Hz) ->
 *   feedback to pitch shifter + 0.8x L balance -> 50/50 wet/dry crossfade.
 */

#include "../decompiled_effect_common.h"

/* Shared lookup table from MainDSP/Audio/global.c (embedded at 0x0004CEEC) */
extern const float pow0_5[256];

/* ============================================================================
 * Constants & Buffer Sizes
 * ============================================================================ */

#define SHIMMER_PITCH_BUF_LEN   4096        /* Per-channel pitch delay buffer (2 x 16384 B) */
#define SHIMMER_PITCH_PHASE_MOD 1048576     /* 2^20 fixed-point pitch tap phase period */
#define SHIMMER_LFO_TABLE_LEN   2048
#define SHIMMER_PRE_BUF_LEN     9000        /* 204.08 ms @ 44.1 kHz */
#define SHIMMER_FDN_BUF_LEN     3200        /* Per-channel FDN buffer (4 x 3200 = 51200 B) */
#define SHIMMER_SMOOTH_COEFF    0.00022676f /* ~1 / 4410 (100 ms ramp @ 44.1 kHz) */

/* Q15 512-period sine window LUT from plugin .rodata (0x0004D2F8 = PLUGIN+0x42F8).
 * Pitch shifter indexes [0..256] (positive half-sine window) via (phase >> 12). */
static const int32_t s_pitch_win[513] = {
         0,    403,    806,   1208,   1611,   2013,   2415,   2817,   3218,   3619,   4019,   4419,
      4817,   5216,   5613,   6009,   6405,   6800,   7193,   7586,   7977,   8367,   8756,   9144,
      9530,   9915,  10298,  10680,  11060,  11438,  11815,  12190,  12563,  12934,  13303,  13671,
     14036,  14399,  14760,  15118,  15474,  15828,  16180,  16529,  16876,  17220,  17561,  17900,
     18236,  18570,  18900,  19228,  19553,  19875,  20193,  20509,  20822,  21131,  21438,  21741,
     22041,  22337,  22630,  22920,  23206,  23489,  23768,  24043,  24315,  24584,  24848,  25109,
     25366,  25619,  25868,  26114,  26355,  26593,  26826,  27055,  27281,  27502,  27719,  27931,
     28140,  28344,  28544,  28740,  28931,  29118,  29301,  29479,  29653,  29822,  29987,  30147,
     30303,  30454,  30600,  30742,  30879,  31011,  31139,  31262,  31381,  31494,  31603,  31707,
     31807,  31901,  31991,  32075,  32155,  32231,  32301,  32366,  32427,  32482,  32533,  32579,
     32619,  32655,  32686,  32712,  32733,  32749,  32760,  32767,  32767,  32764,  32755,  32742,
     32723,  32700,  32671,  32638,  32600,  32556,  32508,  32455,  32397,  32334,  32266,  32194,
     32116,  32034,  31946,  31854,  31757,  31656,  31549,  31438,  31322,  31201,  31076,  30946,
     30811,  30671,  30527,  30379,  30225,  30067,  29905,  29738,  29567,  29391,  29210,  29025,
     28836,  28643,  28445,  28243,  28036,  27826,  27611,  27392,  27168,  26941,  26710,  26474,
     26235,  25991,  25744,  25493,  25238,  24979,  24716,  24450,  24180,  23906,  23629,  23348,
     23063,  22775,  22484,  22189,  21891,  21590,  21285,  20977,  20666,  20352,  20034,  19714,
     19391,  19064,  18735,  18403,  18069,  17731,  17391,  17048,  16703,  16355,  16005,  15652,
     15297,  14939,  14579,  14218,  13853,  13487,  13119,  12749,  12377,  12003,  11627,  11249,
     10870,  10489,  10107,   9723,   9337,   8950,   8562,   8172,   7782,   7390,   6997,   6603,
      6207,   5811,   5414,   5017,   4618,   4219,   3819,   3419,   3018,   2616,   2214,   1812,
      1410,   1007,    604,    201,      0,   -201,   -604,  -1007,  -1410,  -1812,  -2214,  -2616,
     -3018,  -3419,  -3819,  -4219,  -4618,  -5017,  -5414,  -5811,  -6207,  -6603,  -6997,  -7390,
     -7782,  -8172,  -8562,  -8950,  -9337,  -9723, -10107, -10489, -10870, -11249, -11627, -12003,
    -12377, -12749, -13119, -13487, -13853, -14218, -14579, -14939, -15297, -15652, -16005, -16355,
    -16703, -17048, -17391, -17731, -18069, -18403, -18735, -19064, -19391, -19714, -20034, -20352,
    -20666, -20977, -21285, -21590, -21891, -22189, -22484, -22775, -23063, -23348, -23629, -23906,
    -24180, -24450, -24716, -24979, -25238, -25493, -25744, -25991, -26235, -26474, -26710, -26941,
    -27168, -27392, -27611, -27826, -28036, -28243, -28445, -28643, -28836, -29025, -29210, -29391,
    -29567, -29738, -29905, -30067, -30225, -30379, -30527, -30671, -30811, -30946, -31076, -31201,
    -31322, -31438, -31549, -31656, -31757, -31854, -31946, -32034, -32116, -32194, -32266, -32334,
    -32397, -32455, -32508, -32556, -32600, -32638, -32671, -32700, -32723, -32742, -32755, -32764,
    -32767, -32767, -32760, -32749, -32733, -32712, -32686, -32655, -32619, -32579, -32533, -32482,
    -32427, -32366, -32301, -32231, -32155, -32075, -31991, -31901, -31807, -31707, -31603, -31494,
    -31381, -31262, -31139, -31011, -30879, -30742, -30600, -30454, -30303, -30147, -29987, -29822,
    -29653, -29479, -29301, -29118, -28931, -28740, -28544, -28344, -28140, -27931, -27719, -27502,
    -27281, -27055, -26826, -26593, -26355, -26114, -25868, -25619, -25366, -25109, -24848, -24584,
    -24315, -24043, -23768, -23489, -23206, -22920, -22630, -22337, -22041, -21741, -21438, -21131,
    -20822, -20509, -20193, -19875, -19553, -19228, -18900, -18570, -18236, -17900, -17561, -17220,
    -16876, -16529, -16180, -15828, -15474, -15118, -14760, -14399, -14036, -13671, -13303, -12934,
    -12563, -12190, -11815, -11438, -11060, -10680, -10298,  -9915,  -9530,  -9144,  -8756,  -8367,
     -7977,  -7586,  -7193,  -6800,  -6405,  -6009,  -5613,  -5216,  -4817,  -4419,  -4019,  -3619,
     -3218,  -2817,  -2415,  -2013,  -1611,  -1208,   -806,   -403,      0
};

/* ============================================================================
 * SDRAM Buffers (Original hardware base: REVB_SDRAM = 0x80720000)
 * ============================================================================ */

/* REVB_SDRAM+0x0000 (0x80720000): Stereo pitch-shifter circular buffers (2 x 4096 floats = 32768 B) */
static float s_pitch_buf[2][SHIMMER_PITCH_BUF_LEN];

/* REVB_SDRAM+0x8000 (0x80728000): 2048-point sine LUT (reset writes 2049 entries;
 * index 2048 overlaps +0xA000 before memclr4 zeroes s_pre_delay_buf; runtime wraps & 2047) */
static float s_sine_table[SHIMMER_LFO_TABLE_LEN + 1];

/* REVB_SDRAM+0xA000 (0x8072A000): Modulated pre-delay circular buffer (9000 floats = 36000 B) */
static float s_pre_delay_buf[SHIMMER_PRE_BUF_LEN];

/* REVB_SDRAM+0x12CA0 (0x80732CA0): 4-channel FDN delay buffers (4 x 3200 floats = 51200 B) */
static float s_fdn_buf[4][SHIMMER_FDN_BUF_LEN];

/* ============================================================================
 * DTCM State (Original hardware base: REVB_RAM = 0x20021800)
 * ============================================================================ */

/* +0x00..+0x0B: Flags & pitch shifter config */
static uint8_t s_cleared;                   /* REVB_RAM+0x00 */
static uint8_t s_trail_flag;                /* REVB_RAM+0x01 (set 1 in reset, cleared 0 in Trail ON) */
static int32_t s_pitch_buf_len;             /* REVB_RAM+0x04 (4096) */
static float   s_pitch_lpf_a1;              /* REVB_RAM+0x08 (0.06956889f, 1st-order 12 kHz LPF) */

/* +0x0C..+0x43: Parameters (target & smoothed current values) */
static float   s_pre_delay_target;          /* REVB_RAM+0x0C */
static float   s_pre_delay_cur;             /* REVB_RAM+0x10 */
static float   s_decay_target;              /* REVB_RAM+0x14 */
static float   s_decay_cur;                 /* REVB_RAM+0x18 */
static float   s_mix_target;                /* REVB_RAM+0x1C */
static float   s_mix_cur;                   /* REVB_RAM+0x20 */
static float   s_mod_rate;                  /* REVB_RAM+0x24 (fixed 1.0f Hz in process) */
static float   s_mod_depth;                 /* REVB_RAM+0x28 (fixed 0.5f in process) */
static float   s_lo_end_target;             /* REVB_RAM+0x2C */
static float   s_lo_end_cur;                /* REVB_RAM+0x30 */
static float   s_hi_end_target;             /* REVB_RAM+0x34 */
static float   s_hi_end_cur;                /* REVB_RAM+0x38 */
static float   s_trail_target;              /* REVB_RAM+0x3C */
static float   s_trail_cur;                 /* REVB_RAM+0x40 */

/* +0x44..+0x4F: LFO phase & pre-delay indices */
static float   s_lfo_phase;                 /* REVB_RAM+0x44 (0.0f .. 2048.0f) */
static int32_t s_pre_write_idx;             /* REVB_RAM+0x48 */
static int32_t s_pre_read_idx;              /* REVB_RAM+0x4C */

/* +0x50..+0x57: Stereo shimmer feedback from post-FDN shelf output */
static float   s_shimmer_fb[2];             /* REVB_RAM+0x50 (L), +0x54 (R) */

/* +0x58..+0x77: Pitch shifter indices, phase step, and 1st-order LPF coefficients */
static int32_t s_pitch_rd_idx[2];           /* REVB_RAM+0x58 */
static int32_t s_pitch_wr_idx[2];           /* REVB_RAM+0x60 */
static float   s_pitch_step;                /* REVB_RAM+0x6C (delta * 256.0f; +0x68 unused) */
static float   s_pitch_lpf_b[2];            /* REVB_RAM+0x70 (0.5347844f, 0.5347844f) */

/* +0x78..+0x7F: 2-band shelving filter denominator coefficients (a1, a2) */
static float   s_shelf_a[2];                /* REVB_RAM+0x78 */

/* +0x80..+0xC7: Pitch shifter tap phases & 1st-order LPF state */
static int32_t s_pitch_3tap_phase[2][3];    /* REVB_RAM+0x80 (init 0, 0x55555, 0xAAAAA; unused) */
static int32_t s_pitch_tap_phase[2][2];     /* REVB_RAM+0x98 (init 0, 0x80000 per channel) */
static float   s_pitch_lpf_x[2][2];         /* REVB_RAM+0xA8 */
static float   s_pitch_lpf_y[2][2];         /* REVB_RAM+0xB8 */

/* +0xC8..+0x117: 4-channel FDN delay line state */
static int32_t s_fdn_write_idx[4];          /* REVB_RAM+0xC8 */
static int32_t s_fdn_read_idx[4];           /* REVB_RAM+0xD8 */
static float   s_fdn_tap0[4];               /* REVB_RAM+0xE8 */
static float   s_fdn_tap1[4];               /* REVB_RAM+0xF8 */
static float   s_fdn_out[4];                /* REVB_RAM+0x108 */

/* +0x118..+0x157: 4x4 orthogonal FDN feedback matrix (scaled by decay * 0.7071f) */
static float   s_fdn_mat[4][4];             /* REVB_RAM+0x118 */

/* +0x158..+0x167: FDN delay line lengths in samples */
static float   s_fdn_delay_len[4];          /* REVB_RAM+0x158 */

/* +0x168..+0x173: 2-band shelving filter numerator coefficients (b0, b1, b2) */
static float   s_shelf_b[3];                /* REVB_RAM+0x168 */

/* +0x174..+0x1A3: Post-FDN stereo 2-band shelving biquad state x[0..2], y[0..2] */
static float   s_shelf_x[2][3];             /* REVB_RAM+0x174 (L), +0x18C (R) */
static float   s_shelf_y[2][3];             /* REVB_RAM+0x180 (L), +0x198 (R) */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

/* Rebuild 4x4 orthogonal FDN matrix scaled by decay * 0.7071f */
static void shimmer_update_matrix(float decay)
{
    float g = decay * 0.7071f;

    s_fdn_mat[0][0] =  0.0f;  s_fdn_mat[0][1] =  g;     s_fdn_mat[0][2] =  g;     s_fdn_mat[0][3] =  0.0f;
    s_fdn_mat[1][0] = -g;     s_fdn_mat[1][1] =  0.0f;  s_fdn_mat[1][2] =  0.0f;  s_fdn_mat[1][3] = -g;
    s_fdn_mat[2][0] =  g;     s_fdn_mat[2][1] =  0.0f;  s_fdn_mat[2][2] =  0.0f;  s_fdn_mat[2][3] = -g;
    s_fdn_mat[3][0] =  0.0f;  s_fdn_mat[3][1] =  g;     s_fdn_mat[3][2] = -g;     s_fdn_mat[3][3] =  0.0f;
}

/* sub_0004B97C: Design post-FDN 2-band shelving biquad from s_lo_end_cur & s_hi_end_cur
 *   High shelf: (-3.0 - 6.0 * s_hi_end_cur) dB at fH = 3000.0 Hz (wH = 2*pi*3000/44100 = 0.4274276)
 *   Low shelf:  (-3.0 - 6.0 * s_lo_end_cur) dB at fL =  250.0 Hz (wL = 2*pi*250/44100  = 0.03561896)
 */
static void shimmer_update_shelf(void)
{
    float hi_db = -3.0f - s_hi_end_cur * 6.0f;
    float lo_db = -3.0f - s_lo_end_cur * 6.0f;

    float gH = powf(10.0f, hi_db / 20.0f);
    float gL = powf(10.0f, lo_db / 20.0f);
    float wH = sinf(0.4274276f);
    float wL = sinf(0.03561896f);

    float A_H = 2.0f / (gH + 1.0f);
    float B_H = 2.0f / (1.0f / gH + 1.0f);
    float A_L = 2.0f / (gL + 1.0f);
    float B_L = 2.0f / (1.0f / gL + 1.0f);

    float dH0 = wH + A_H;
    float dH1 = wH - A_H;
    float nH0 = wH + B_H;
    float nH1 = wH - B_H;

    float dL0 = 1.0f + wL * A_L;
    float dL1 = wL * A_L - 1.0f;
    float nL0 = 1.0f + wL * B_L;
    float nL1 = wL * B_L - 1.0f;

    float a0 = dH0 * dL0;
    s_shelf_b[0] = (nH0 * nL1) / a0;
    s_shelf_b[1] = (nH0 * nL0 + nH1 * nL1) / a0;
    s_shelf_b[2] = (nH1 * nL0) / a0;
    s_shelf_a[0] = (dH0 * dL1 + dH1 * dL0) / a0;
    s_shelf_a[1] = (dH1 * dL1) / a0;
}

/* sub_0004BAB4: Single FDN delay line with [-1.7f, +1.7f] input clamp & linear frac interp */
static float shimmer_fdn_delay_line(int ch, float x, float delay_len)
{
    int32_t d_int  = (int32_t)delay_len;
    float   d_frac = delay_len - (float)d_int;

    if (x >= 1.7f) {
        x = 1.7f;
    } else if (x < -1.7f) {
        x = -1.7f;
    }

    int32_t w = s_fdn_write_idx[ch];
    s_fdn_buf[ch][w] = x;
    w += 1;
    s_fdn_write_idx[ch] = w;

    int32_t r = w - d_int;
    if (r < 0) {
        r += SHIMMER_FDN_BUF_LEN;
    }
    s_fdn_read_idx[ch] = r;

    float cur_tap = s_fdn_buf[ch][r];
    s_fdn_tap0[ch] = cur_tap;

    if (w >= SHIMMER_FDN_BUF_LEN) {
        s_fdn_write_idx[ch] = 0;
    }

    float prev_tap = s_fdn_tap1[ch];
    s_fdn_tap1[ch] = cur_tap;

    return cur_tap * (1.0f - d_frac) + prev_tap * d_frac;
}

/* sub_0004BE48: Initialize stereo pitch-shifter buffers, phases, and 12 kHz 1st-order LPF */
static void shimmer_pitch_init(void)
{
    s_pitch_lpf_b[0] = 0.5347844f;
    s_pitch_lpf_b[1] = 0.5347844f;
    s_pitch_lpf_a1   = 0.06956889f;
    s_pitch_buf_len  = SHIMMER_PITCH_BUF_LEN;

    for (int ch = 0; ch < 2; ch++) {
        s_pitch_lpf_x[ch][0] = 0.0f;
        s_pitch_lpf_x[ch][1] = 0.0f;
        s_pitch_lpf_y[ch][0] = 0.0f;
        s_pitch_lpf_y[ch][1] = 0.0f;

        s_pitch_rd_idx[ch] = 0;
        s_pitch_wr_idx[ch] = 0;

        s_pitch_3tap_phase[ch][0] = 0;
        s_pitch_3tap_phase[ch][1] = 0x00055555;
        s_pitch_3tap_phase[ch][2] = 0x000AAAAA;

        s_pitch_tap_phase[ch][0] = 0;
        s_pitch_tap_phase[ch][1] = 0x00080000; /* 180-degree offset */
    }

    memset(s_pitch_buf, 0, sizeof(s_pitch_buf));
}

/* sub_0004BC48: Single-channel dual-tap granular pitch shifter (+12 semitones in Shimmer) */
static float shimmer_pitch_shift(int ch, float in, float semitones)
{
    int32_t buf_len = s_pitch_buf_len;
    int32_t wr      = s_pitch_wr_idx[ch];

    s_pitch_buf[ch][wr] = in;
    wr += 1;
    s_pitch_wr_idx[ch] = wr;
    if (wr >= buf_len) {
        wr = 0;
        s_pitch_wr_idx[ch] = 0;
    }

    double ratio     = pow(2.0, (double)(semitones / 12.0f));
    float  phase_inc = (float)(1.0 - ratio) * 256.0f;
    s_pitch_step     = phase_inc;

    float sum = 0.0f;
    for (int tap = 0; tap < 2; tap++) {
        int32_t p = s_pitch_tap_phase[ch][tap];
        p = (int32_t)((float)p + phase_inc);
        s_pitch_tap_phase[ch][tap] = p;

        if (p > SHIMMER_PITCH_PHASE_MOD) {
            p -= SHIMMER_PITCH_PHASE_MOD;
            s_pitch_tap_phase[ch][tap] = p;
        } else if (p < 0) {
            p += SHIMMER_PITCH_PHASE_MOD;
            s_pitch_tap_phase[ch][tap] = p;
        }

        int32_t d_int   = p >> 8;
        int32_t frac_q8 = (int32_t)(uint8_t)p;

        int32_t rd = wr - d_int;
        if (rd < 0) {
            rd += buf_len;
        }
        s_pitch_rd_idx[ch] = rd;
        float y0 = s_pitch_buf[ch][rd];

        rd -= 1;
        if (rd < 0) {
            rd += buf_len;
        }
        s_pitch_rd_idx[ch] = rd;
        float y1 = s_pitch_buf[ch][rd];

        float sample = ((256.0f - (float)frac_q8) * y0 + (float)frac_q8 * y1) / 256.0f;

        /* Half-sine window lookup (Q15) with linear interpolation */
        int32_t win_pos  = p >> 5;
        int32_t win_idx  = win_pos >> 7;
        int32_t win_frac = win_pos & 127;
        int32_t win_q15  = (((128 - win_frac) * s_pitch_win[win_idx]) >> 7)
                         + ((win_frac * s_pitch_win[win_idx + 1]) >> 7);

        sum += sample * (float)win_q15;
    }

    /* Normalize Q15 window sum with 1.5x makeup gain and apply 12 kHz 1st-order LPF */
    float x0 = (sum * 1.5f) * 3.051758e-05f;
    s_pitch_lpf_x[ch][0] = x0;

    float y0 = s_pitch_lpf_b[0] * x0
             + s_pitch_lpf_b[1] * s_pitch_lpf_x[ch][1]
             - s_pitch_lpf_a1   * s_pitch_lpf_y[ch][1];

    s_pitch_lpf_y[ch][0] = y0;
    s_pitch_lpf_x[ch][1] = x0;
    s_pitch_lpf_y[ch][1] = y0;
    return y0;
}

/* sub_0004BF0C: Reset sine LUT, pre-delay, FDN tank, pitch shifter, and shelf filter states */
static void shimmer_reset_buffers(void)
{
    s_lfo_phase = 0.0f;
    for (int i = 0; i < SHIMMER_LFO_TABLE_LEN + 1; i++) {
        s_sine_table[i] = (float)sin((double)((float)i * 6.283185f * 0.0004882812f));
    }

    s_pre_write_idx = 0;
    s_pre_read_idx  = 0;
    memset(s_pre_delay_buf, 0, sizeof(s_pre_delay_buf));

    for (int ch = 0; ch < 4; ch++) {
        s_fdn_write_idx[ch] = 0;
        s_fdn_read_idx[ch]  = 0;
        s_fdn_tap0[ch]      = 0.0f;
        s_fdn_tap1[ch]      = 0.0f;
        s_fdn_out[ch]       = 0.0f;
    }

    s_cleared = 1;
    memset(s_fdn_buf, 0, sizeof(s_fdn_buf));

    /* Mutually prime power-of-prime delay lengths: 2^11, 3^7, 7^4, 5^5 */
    s_fdn_delay_len[0] = 2048.0f;
    s_fdn_delay_len[1] = 2187.0f;
    s_fdn_delay_len[2] = 2401.0f;
    s_fdn_delay_len[3] = 3125.0f;

    shimmer_update_matrix(s_decay_cur);
    shimmer_pitch_init();

    s_cleared       = 1;
    s_trail_flag    = 1;
    s_shimmer_fb[0] = 0.0f;
    s_shimmer_fb[1] = 0.0f;

    memset(s_shelf_x, 0, sizeof(s_shelf_x));
    memset(s_shelf_y, 0, sizeof(s_shelf_y));
}

/* Direct-Form I biquad for post-FDN stereo 2-band shelf (normalized a0 = 1) */
static inline float shimmer_shelf_biquad(int ch, float in)
{
    float *x = s_shelf_x[ch];
    float *y = s_shelf_y[ch];

    x[0] = in;
    y[0] = s_shelf_b[0] * x[0] + s_shelf_b[1] * x[1] + s_shelf_b[2] * x[2]
         - s_shelf_a[0] * y[1] - s_shelf_a[1] * y[2];

    x[2] = x[1];
    x[1] = x[0];
    y[2] = y[1];
    y[1] = y[0];
    return y[0];
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

/* Shimmer_init @ 0x0004B14D */
void Shimmer_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mix_cur       = (float)knob[0] * d255;
    s_pre_delay_cur = (float)knob[1] * d255;
    s_decay_cur     = 0.5f + pow0_5[knob[2]] * 0.45f;
    s_lo_end_cur    = 1.0f - (float)knob[3] * d255;
    s_hi_end_cur    = 1.0f - (float)knob[4] * d255;
    s_trail_cur     = (float)knob[5];

    shimmer_reset_buffers();
    shimmer_update_shelf();
}

/* Shimmer_process @ 0x0004B1F5 */
void Shimmer_process(float *data,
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

    s_mix_target       = (float)knob[0] * d255;
    s_pre_delay_target = (float)knob[1] * d255;
    s_decay_target     = 0.5f + pow0_5[knob[2]] * 0.45f;
    s_lo_end_target    = 1.0f - (float)knob[3] * d255;
    s_hi_end_target    = 1.0f - (float)knob[4] * d255;
    s_trail_target     = (float)knob[5];

    /* Fixed voicing constants for Shimmer */
    s_mod_rate  = 1.0f;
    s_mod_depth = 0.5f;
    s_trail_cur = s_trail_target;

    float pre_step = (s_pre_delay_target - s_pre_delay_cur) * SHIMMER_SMOOTH_COEFF;
    float mix_step = (s_mix_target - s_mix_cur) * SHIMMER_SMOOTH_COEFF;

    if ((int16_t)frameSize <= 0) {
        return;
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (s_decay_cur != s_decay_target) {
            s_decay_cur = s_decay_target;
            shimmer_update_matrix(s_decay_cur);
        }

        if (s_lo_end_cur != s_lo_end_target || s_hi_end_cur != s_hi_end_target) {
            s_lo_end_cur = s_lo_end_target;
            s_hi_end_cur = s_hi_end_target;
            shimmer_update_shelf();
        }

        s_pre_delay_cur += pre_step;
        s_mix_cur       += mix_step;

        /* Advance 1.0 Hz sine LFO over 2048-entry table */
        float mod_amp = s_mod_depth * 0.1f;
        float phase   = s_lfo_phase + (s_mod_rate * (float)SHIMMER_LFO_TABLE_LEN) / FS;
        s_lfo_phase   = phase;
        if (phase >= (float)SHIMMER_LFO_TABLE_LEN) {
            phase -= (float)SHIMMER_LFO_TABLE_LEN;
            s_lfo_phase = phase;
        }

        uint32_t idx0 = (uint32_t)phase;
        uint32_t idx1 = (idx0 + 1U) & 2047U;
        float lfo_frac = phase - (float)idx0;
        float lfo_val  = s_sine_table[idx0] + lfo_frac * (s_sine_table[idx1] - s_sine_table[idx0]);

        float base_pre  = s_pre_delay_cur * 4410.0f;
        float mod_delay = (1.0f - mod_amp * lfo_val) * 2205.0f;

        float in_L = data[i];
        float in_R = data[i + 1];

        if (*moduleSwitch != 0) {
            /* Active processing: stereo +12 semitone pitch shifter fed by input + reverb feedback */
            float pitch_L = shimmer_pitch_shift(0, in_L + s_shimmer_fb[0], 12.0f);
            float pitch_R = shimmer_pitch_shift(1, in_R + s_shimmer_fb[1], 12.0f);

            /* 60% dry input + 40% octave-up shimmer, summed to mono */
            float blend_L  = in_L * 0.6f + pitch_L * 0.4f;
            float blend_R  = in_R * 0.6f + pitch_R * 0.4f;
            float mono_in  = (blend_L + blend_R) * 0.5f;

            /* Modulated pre-delay line (9000-sample circular buffer, linear interp) */
            float pre_samples = base_pre + mod_delay;
            int32_t d_int     = (int32_t)pre_samples;
            float d_frac      = pre_samples - (float)d_int;

            int32_t pw = s_pre_write_idx;
            s_pre_delay_buf[pw] = mono_in;
            pw += 1;
            s_pre_write_idx = pw;
            if (pw > SHIMMER_PRE_BUF_LEN - 1) {
                pw = 0;
                s_pre_write_idx = 0;
            }

            int32_t pr = pw - d_int;
            if (pr < 0) {
                pr += SHIMMER_PRE_BUF_LEN;
            }
            float y0 = s_pre_delay_buf[pr];

            pr -= 1;
            if (pr < 0) {
                pr += SHIMMER_PRE_BUF_LEN;
            }
            s_pre_read_idx = pr;
            float y1 = s_pre_delay_buf[pr];

            float pre_out = y1 * d_frac + y0 * (1.0f - d_frac);

            /* 50/50 chorus-like mix of direct mono blend and modulated pre-delay */
            float fdn_in = (pre_out + mono_in) * 0.5f;

            /* 4x4 orthogonal FDN feedback matrix + 0.3x input injection */
            float prev0 = s_fdn_out[0];
            float prev1 = s_fdn_out[1];
            float prev2 = s_fdn_out[2];
            float prev3 = s_fdn_out[3];

            float x0 = s_fdn_mat[0][0] * prev0 + s_fdn_mat[0][1] * prev1
                     + s_fdn_mat[0][2] * prev2 + s_fdn_mat[0][3] * prev3 + fdn_in * 0.3f;
            float x1 = s_fdn_mat[1][0] * prev0 + s_fdn_mat[1][1] * prev1
                     + s_fdn_mat[1][2] * prev2 + s_fdn_mat[1][3] * prev3 + fdn_in * 0.3f;
            float x2 = s_fdn_mat[2][0] * prev0 + s_fdn_mat[2][1] * prev1
                     + s_fdn_mat[2][2] * prev2 + s_fdn_mat[2][3] * prev3 + fdn_in * 0.3f;
            float x3 = s_fdn_mat[3][0] * prev0 + s_fdn_mat[3][1] * prev1
                     + s_fdn_mat[3][2] * prev2 + s_fdn_mat[3][3] * prev3 + fdn_in * 0.3f;

            /* 4 FDN delay lines (no in-loop filter in Shimmer) */
            float d0 = shimmer_fdn_delay_line(0, x0, s_fdn_delay_len[0]);
            float d1 = shimmer_fdn_delay_line(1, x1, s_fdn_delay_len[1]);
            float d2 = shimmer_fdn_delay_line(2, x2, s_fdn_delay_len[2]);
            float d3 = shimmer_fdn_delay_line(3, x3, s_fdn_delay_len[3]);

            s_fdn_out[0] = d0;
            s_fdn_out[1] = d1;
            s_fdn_out[2] = d2;
            s_fdn_out[3] = d3;

            /* Post-FDN stereo tap summing -> tunable 2-band shelving filter */
            float shelf_L = shimmer_shelf_biquad(0, d0 + d2);
            float shelf_R = shimmer_shelf_biquad(1, d1 + d3);

            /* Store post-shelf L/R for pitch-shifter shimmer feedback on next sample */
            s_shimmer_fb[0] = shelf_L;
            s_shimmer_fb[1] = shelf_R;

            float wet_L = shelf_L * 0.8f;
            float wet_R = shelf_R;

            /* 50/50 constant-boost wet/dry crossfade */
            float mix = s_mix_cur;
            float out_L, out_R;
            if (mix < 0.5f) {
                out_L = in_L + (wet_L * mix) * 2.0f;
                out_R = in_R + (wet_R * mix) * 2.0f;
            } else {
                float dry_scale = 1.0f - mix;
                out_L = wet_L + (dry_scale * in_L) * 2.0f;
                out_R = wet_R + (dry_scale * in_R) * 2.0f;
            }

            s_cleared   = 0;
            data[i]     = out_L;
            data[i + 1] = out_R;
        } else {
            /* Bypassed */
            if (s_trail_cur == 1.0f) {
                /* Trail ON: feed zero into FDN so existing reverb tail decays naturally */
                s_trail_flag = 0;

                float prev0 = s_fdn_out[0];
                float prev1 = s_fdn_out[1];
                float prev2 = s_fdn_out[2];
                float prev3 = s_fdn_out[3];

                float x0 = s_fdn_mat[0][0] * prev0 + s_fdn_mat[0][1] * prev1
                         + s_fdn_mat[0][2] * prev2 + s_fdn_mat[0][3] * prev3;
                float x1 = s_fdn_mat[1][0] * prev0 + s_fdn_mat[1][1] * prev1
                         + s_fdn_mat[1][2] * prev2 + s_fdn_mat[1][3] * prev3;
                float x2 = s_fdn_mat[2][0] * prev0 + s_fdn_mat[2][1] * prev1
                         + s_fdn_mat[2][2] * prev2 + s_fdn_mat[2][3] * prev3;
                float x3 = s_fdn_mat[3][0] * prev0 + s_fdn_mat[3][1] * prev1
                         + s_fdn_mat[3][2] * prev2 + s_fdn_mat[3][3] * prev3;

                float d0 = shimmer_fdn_delay_line(0, x0, s_fdn_delay_len[0]);
                float d1 = shimmer_fdn_delay_line(1, x1, s_fdn_delay_len[1]);
                float d2 = shimmer_fdn_delay_line(2, x2, s_fdn_delay_len[2]);
                float d3 = shimmer_fdn_delay_line(3, x3, s_fdn_delay_len[3]);

                s_fdn_out[0] = d0;
                s_fdn_out[1] = d1;
                s_fdn_out[2] = d2;
                s_fdn_out[3] = d3;

                float shelf_L = shimmer_shelf_biquad(0, d0 + d2);
                float shelf_R = shimmer_shelf_biquad(1, d1 + d3);

                s_shimmer_fb[0] = shelf_L;
                s_shimmer_fb[1] = shelf_R;

                float wet_L = shelf_L * 0.8f;
                float wet_R = shelf_R;

                /* Trail mix always preserves unity dry signal */
                float mix = s_mix_cur;
                if (mix >= 0.5f) {
                    data[i]     = in_L + wet_L;
                    data[i + 1] = in_R + wet_R;
                } else {
                    data[i]     = in_L + (wet_L * mix) * 2.0f;
                    data[i + 1] = in_R + (wet_R * mix) * 2.0f;
                }
            } else if (s_trail_cur == 0.0f) {
                /* Trail OFF: hard bypass, clear reverb & pitch-shifter state once */
                if (s_cleared == 0) {
                    shimmer_reset_buffers();
                }
            }
        }
    }
}
