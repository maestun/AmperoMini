/*
 * Effect: Plate (internal: Plate, category: REVB)
 * Primary slot: REVB[3] (14188 bytes)
 * ITCM base: 0x00049000, DTCM base: 0x20021800, SDRAM base: 0x80720000
 * Entry points: Plate_init (0x0004A775), Plate_process (0x0004A875)
 *
 * Knobs:
 *   knob[0] = Mix       (0..255 -> 0.0..1.0, unity-center crossfade)
 *   knob[1] = Decay     (0..255 -> 0.40..0.95 via pow0_5[knob[1]])
 *   knob[2] = High Damp (0..255 -> 0.0..1.0, HF shelf -0.5..-1.5 dB @ 2400 Hz)
 *   knob[3] = Trail     (0 = hard bypass, 1 = trails ON)
 */

#include "../decompiled_effect_common.h"

/* Shared square-root taper lookup table from MainDSP/Audio/global.c (0x0004C068) */
extern const float pow0_5[256];

#define PLATE_SINE_LEN     2048
#define PLATE_PREDLY_LEN   9000
#define PLATE_FDN_CHANNELS 4
#define PLATE_FDN_BUF_LEN  3500

/*
 * DTCM state layout (REVB_RAM base 0x20021800, 408 bytes: 0x000..0x197)
 */
static uint8_t s_cleared_flag;                          /* REVB_RAM+0x000 */
static float   s_predelay_param;                        /* REVB_RAM+0x004 (fixed 0.5f) */
static float   s_decay_target;                          /* REVB_RAM+0x008 */
static float   s_decay_cur;                             /* REVB_RAM+0x00C */
static float   s_mix_target;                            /* REVB_RAM+0x010 */
static float   s_mix_cur;                               /* REVB_RAM+0x014 */
static float   s_mod_rate;                              /* REVB_RAM+0x018 (fixed 1.0f Hz) */
static float   s_mod_depth;                             /* REVB_RAM+0x01C (fixed 0.15f) */
static float   s_damp_target;                           /* REVB_RAM+0x020 */
static float   s_damp_cur;                              /* REVB_RAM+0x024 */
static float   s_trail_target;                          /* REVB_RAM+0x028 */
static float   s_trail_cur;                             /* REVB_RAM+0x02C */

static float   s_lfo_phase;                             /* REVB_RAM+0x030 (0..2048.0f) */
static int32_t s_predly_wr_idx;                         /* REVB_RAM+0x034 */
static int32_t s_predly_rd_idx;                         /* REVB_RAM+0x038 */

static float   s_damp_a[2];                             /* REVB_RAM+0x03C..0x040 (a1, a2) */

static int32_t s_fdn_wr_idx[PLATE_FDN_CHANNELS];        /* REVB_RAM+0x044..0x050 */
static int32_t s_fdn_rd_idx[PLATE_FDN_CHANNELS];        /* REVB_RAM+0x054..0x060 */
static float   s_fdn_tap[PLATE_FDN_CHANNELS];           /* REVB_RAM+0x064..0x070 */
static float   s_fdn_prev_tap[PLATE_FDN_CHANNELS];      /* REVB_RAM+0x074..0x080 */
static float   s_fdn_out[PLATE_FDN_CHANNELS];           /* REVB_RAM+0x084..0x090 */
static float   s_fdn_mat[4][4];                         /* REVB_RAM+0x094..0x0D0 */
static float   s_fdn_len[PLATE_FDN_CHANNELS];           /* REVB_RAM+0x0D4..0x0E0 */

static float   s_damp_b[3];                             /* REVB_RAM+0x0E4..0x0EC (b0, b1, b2) */
static float   s_damp_x[PLATE_FDN_CHANNELS][3];         /* REVB_RAM+0x0F0..0x140 (interleaved x,y per ch) */
static float   s_damp_y[PLATE_FDN_CHANNELS][3];         /* REVB_RAM+0x0FC..0x14C */

static float   s_out_lpf_b[3];                          /* REVB_RAM+0x150..0x158 */
static float   s_out_lpf_a[3];                          /* REVB_RAM+0x15C..0x164 (a0, a1, a2) */
static float   s_out_lpf_l_x[3];                        /* REVB_RAM+0x168..0x170 */
static float   s_out_lpf_l_y[3];                        /* REVB_RAM+0x174..0x17C */
static float   s_out_lpf_r_x[3];                        /* REVB_RAM+0x180..0x188 */
static float   s_out_lpf_r_y[3];                        /* REVB_RAM+0x18C..0x194 */

/*
 * SDRAM buffers (REVB_SDRAM base 0x80720000)
 */
static float s_sine_table[PLATE_SINE_LEN + 1];          /* REVB_SDRAM+0x0000 (2049 floats; idx 2048 overlaps predly[0] in HW) */
static float s_predly_buf[PLATE_PREDLY_LEN];            /* REVB_SDRAM+0x2000 (36000 bytes) */
static float s_fdn_buf[PLATE_FDN_CHANNELS][PLATE_FDN_BUF_LEN]; /* REVB_SDRAM+0xACA0 (56000 bytes) */

/*
 * Update 4x4 sparse orthogonal FDN feedback matrix scaled by decay_cur * 0.7071f.
 */
static void plate_update_fdn_matrix(float decay)
{
    float g  = decay * 0.7071f;
    float ng = -g;

    s_fdn_mat[0][0] = 0.0f; s_fdn_mat[0][1] = g;    s_fdn_mat[0][2] = g;    s_fdn_mat[0][3] = 0.0f;
    s_fdn_mat[1][0] = ng;   s_fdn_mat[1][1] = 0.0f; s_fdn_mat[1][2] = 0.0f; s_fdn_mat[1][3] = ng;
    s_fdn_mat[2][0] = g;    s_fdn_mat[2][1] = 0.0f; s_fdn_mat[2][2] = 0.0f; s_fdn_mat[2][3] = ng;
    s_fdn_mat[3][0] = 0.0f; s_fdn_mat[3][1] = g;    s_fdn_mat[3][2] = ng;   s_fdn_mat[3][3] = 0.0f;
}

/*
 * Recompute per-line 2nd-order dual-shelf damping filter (sub_0004B208):
 *   Cascaded 1st-order high-shelf (fc = 2400 Hz, gain = -0.5 - damp dB)
 *   and 1st-order low-shelf (fc = 720 Hz, gain = +0.1 dB).
 */
static void plate_update_damp_coeffs(void)
{
    float gH = powf(10.0f, (-0.5f - s_damp_cur) / 20.0f);
    float gL = powf(10.0f, 0.005f); /* +0.1 dB */

    float tH = tanf(0.170971f);    /* tan(PI * 2400 / 44100) */
    float tL = tanf(0.05129131f);  /* tan(PI * 720 / 44100) */

    float cH1 = 2.0f / (gH + 1.0f);
    float cH0 = 2.0f / (1.0f / gH + 1.0f);
    float cL1 = 2.0f / (gL + 1.0f);
    float cL0 = 2.0f / (1.0f / gL + 1.0f);

    float aH0 = tH + cH1;
    float aH1 = tH - cH1;
    float bH0 = tH + cH0;
    float bH1 = tH - cH0;

    float aL0 = 1.0f + tL * cL1;
    float aL1 = tL * cL1 - 1.0f;
    float bL0 = tL * cL0 - 1.0f;
    float bL1 = 1.0f + tL * cL0;

    float a0 = aH0 * aL0;

    s_damp_b[0] = (bH0 * bL0) / a0;
    s_damp_b[1] = (bH0 * bL1 + bH1 * bL0) / a0;
    s_damp_b[2] = (bH1 * bL1) / a0;

    s_damp_a[0] = (aH0 * aL1 + aH1 * aL0) / a0;
    s_damp_a[1] = (aH1 * aL1) / a0;
}

/*
 * Single FDN channel delay line with +/-1.7f hard clip and linear interpolation
 * (sub_0004B338).
 */
static float plate_fdn_delay_line(int ch, float x, float delay_len)
{
    int32_t d_int = (int32_t)delay_len;
    float   d_frac = delay_len - (float)d_int;

    if (x >= 1.7f) {
        x = 1.7f;
    } else if (x < -1.7f) {
        x = -1.7f;
    }

    int32_t wr = s_fdn_wr_idx[ch];
    s_fdn_buf[ch][wr] = x;
    wr++;
    s_fdn_wr_idx[ch] = wr;

    int32_t rd = wr - d_int;
    if (rd < 0) {
        rd += PLATE_FDN_BUF_LEN;
    }
    s_fdn_rd_idx[ch] = rd;

    float cur_tap = s_fdn_buf[ch][rd];
    s_fdn_tap[ch] = cur_tap;

    if (wr > (PLATE_FDN_BUF_LEN - 1)) {
        s_fdn_wr_idx[ch] = 0;
    }

    float prev_tap = s_fdn_prev_tap[ch];
    s_fdn_prev_tap[ch] = cur_tap;

    return cur_tap * (1.0f - d_frac) + prev_tap * d_frac;
}

/*
 * Build sine LFO table, clear delay buffers and biquad states, and initialize
 * FDN lengths and feedback matrix (sub_0004B440).
 */
static void plate_reset_state(void)
{
    s_lfo_phase = 0.0f;
    for (int i = 0; i <= PLATE_SINE_LEN; i++) {
        s_sine_table[i] = (float)sin((double)((float)i * 6.283185f * 0.00048828125f));
    }

    s_predly_wr_idx = 0;
    s_predly_rd_idx = 0;
    memset(s_predly_buf, 0, sizeof(s_predly_buf));

    for (int ch = 0; ch < PLATE_FDN_CHANNELS; ch++) {
        s_fdn_wr_idx[ch]   = 0;
        s_fdn_rd_idx[ch]   = 0;
        s_fdn_tap[ch]      = 0.0f;
        s_fdn_prev_tap[ch] = 0.0f;
        s_fdn_out[ch]      = 0.0f;
    }

    s_cleared_flag = 1;
    memset(s_fdn_buf, 0, sizeof(s_fdn_buf));

    /* Mutually prime powers of primes: 2^11, 7^4, 5^5, 59^2 */
    s_fdn_len[0] = 2048.0f;
    s_fdn_len[1] = 2401.0f;
    s_fdn_len[2] = 3125.0f;
    s_fdn_len[3] = 3481.0f;

    plate_update_fdn_matrix(s_decay_cur);

    memset(s_damp_x, 0, sizeof(s_damp_x));
    memset(s_damp_y, 0, sizeof(s_damp_y));
    memset(s_out_lpf_l_x, 0, sizeof(s_out_lpf_l_x));
    memset(s_out_lpf_l_y, 0, sizeof(s_out_lpf_l_y));
    memset(s_out_lpf_r_x, 0, sizeof(s_out_lpf_r_x));
    memset(s_out_lpf_r_y, 0, sizeof(s_out_lpf_r_y));
}

/*
 * Run one FDN + damping + stereo output LPF step given injected mono excitation.
 */
static void plate_run_fdn_step(float inject, float *wet_l_out, float *wet_r_out)
{
    float y0 = s_fdn_out[0];
    float y1 = s_fdn_out[1];
    float y2 = s_fdn_out[2];
    float y3 = s_fdn_out[3];

    float in0 = s_fdn_mat[0][0] * y0 + s_fdn_mat[0][1] * y1 + s_fdn_mat[0][2] * y2 + s_fdn_mat[0][3] * y3 + inject * 0.3f;
    float in1 = s_fdn_mat[1][0] * y0 + s_fdn_mat[1][1] * y1 + s_fdn_mat[1][2] * y2 + s_fdn_mat[1][3] * y3 + inject * 0.3f;
    float in2 = s_fdn_mat[2][0] * y0 + s_fdn_mat[2][1] * y1 + s_fdn_mat[2][2] * y2 + s_fdn_mat[2][3] * y3 + inject * 0.3f;
    float in3 = s_fdn_mat[3][0] * y0 + s_fdn_mat[3][1] * y1 + s_fdn_mat[3][2] * y2 + s_fdn_mat[3][3] * y3 + inject * 0.3f;

    float d[4];
    d[0] = plate_fdn_delay_line(0, in0, s_fdn_len[0]);
    d[1] = plate_fdn_delay_line(1, in1, s_fdn_len[1]);
    d[2] = plate_fdn_delay_line(2, in2, s_fdn_len[2]);
    d[3] = plate_fdn_delay_line(3, in3, s_fdn_len[3]);

    /* Per-channel 2nd-order dual-shelf damping filter */
    for (int ch = 0; ch < PLATE_FDN_CHANNELS; ch++) {
        float x0 = d[ch];
        float x1 = s_damp_x[ch][1];
        float x2 = s_damp_x[ch][2];
        float fy1 = s_damp_y[ch][1];
        float fy2 = s_damp_y[ch][2];

        float fy0 = s_damp_b[0] * x0 + s_damp_b[1] * x1 + s_damp_b[2] * x2
                  - s_damp_a[0] * fy1 - s_damp_a[1] * fy2;

        s_damp_x[ch][0] = x0;
        s_damp_x[ch][2] = x1;
        s_damp_x[ch][1] = x0;
        s_damp_y[ch][0] = fy0;
        s_damp_y[ch][2] = fy1;
        s_damp_y[ch][1] = fy0;

        s_fdn_out[ch] = fy0;
    }

    /* Stereo summing (L scaled by 0.9f) + 7.8 kHz Butterworth output LPF */
    float sum_l = (s_fdn_out[0] + s_fdn_out[2]) * 0.9f;
    float sum_r = s_fdn_out[1] + s_fdn_out[3];

    float lx1 = s_out_lpf_l_x[1];
    float lx2 = s_out_lpf_l_x[2];
    float ly1 = s_out_lpf_l_y[1];
    float ly2 = s_out_lpf_l_y[2];
    float ly0 = (s_out_lpf_b[0] * sum_l + s_out_lpf_b[1] * lx1 + s_out_lpf_b[2] * lx2
               - s_out_lpf_a[1] * ly1 - s_out_lpf_a[2] * ly2) / s_out_lpf_a[0];
    s_out_lpf_l_x[0] = sum_l;
    s_out_lpf_l_x[2] = lx1;
    s_out_lpf_l_x[1] = sum_l;
    s_out_lpf_l_y[0] = ly0;
    s_out_lpf_l_y[2] = ly1;
    s_out_lpf_l_y[1] = ly0;

    float rx1 = s_out_lpf_r_x[1];
    float rx2 = s_out_lpf_r_x[2];
    float ry1 = s_out_lpf_r_y[1];
    float ry2 = s_out_lpf_r_y[2];
    float ry0 = (s_out_lpf_b[0] * sum_r + s_out_lpf_b[1] * rx1 + s_out_lpf_b[2] * rx2
               - s_out_lpf_a[1] * ry1 - s_out_lpf_a[2] * ry2) / s_out_lpf_a[0];
    s_out_lpf_r_x[0] = sum_r;
    s_out_lpf_r_x[2] = rx1;
    s_out_lpf_r_x[1] = sum_r;
    s_out_lpf_r_y[0] = ry0;
    s_out_lpf_r_y[2] = ry1;
    s_out_lpf_r_y[1] = ry0;

    *wet_l_out = ly0;
    *wet_r_out = ry0;
}

void Plate_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mix_cur   = (float)knob[0] * d255;
    s_decay_cur = 0.4f + pow0_5[knob[1]] * 0.55f;
    s_damp_cur  = (float)knob[2] * d255;
    s_trail_cur = (float)knob[3];

    plate_reset_state();
    plate_update_damp_coeffs();

    /* Fixed 7.8 kHz 2nd-order Butterworth LPF (RBJ cookbook, w0 = 2*PI*7800/44100) */
    const float w0 = 1.111312f;
    float alpha  = sinf(w0) / 1.414f;
    float cos_w0 = cosf(w0);

    s_out_lpf_b[0] = (1.0f - cos_w0) * 0.5f;
    s_out_lpf_b[1] = 1.0f - cos_w0;
    s_out_lpf_b[2] = s_out_lpf_b[0];

    s_out_lpf_a[0] = 1.0f + alpha;
    s_out_lpf_a[1] = -2.0f * cos_w0;
    s_out_lpf_a[2] = 1.0f - alpha;
}

void Plate_process(float *data,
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

    s_mix_target     = (float)knob[0] * d255;
    s_decay_target   = 0.4f + pow0_5[knob[1]] * 0.55f;
    s_damp_target    = (float)knob[2] * d255;
    s_trail_target   = (float)knob[3];

    s_predelay_param = 0.5f;
    s_mod_rate       = 1.0f;
    s_mod_depth      = 0.15f;
    s_trail_cur      = s_trail_target;

    float mix_step = (s_mix_target - s_mix_cur) * 0.00022676f;

    for (int i = 0; i < (int)frameSize; i += 2) {
        if (s_decay_cur != s_decay_target) {
            s_decay_cur = s_decay_target;
            plate_update_fdn_matrix(s_decay_cur);
        }

        if (s_damp_cur != s_damp_target) {
            s_damp_cur = s_damp_target;
            plate_update_damp_coeffs();
        }

        s_mix_cur += mix_step;

        /* Advance modulation LFO (1.0 Hz sine wavetable) */
        s_lfo_phase += (s_mod_rate * 2048.0f) / 44100.0f;
        if (s_lfo_phase >= 2048.0f) {
            s_lfo_phase -= 2048.0f;
        }

        uint32_t lfo_idx0 = (uint32_t)s_lfo_phase;
        uint32_t lfo_idx1 = (lfo_idx0 + 1u) & 2047u;
        float    lfo_frac = s_lfo_phase - (float)lfo_idx0;
        float    lfo_val  = s_sine_table[lfo_idx0]
                          + lfo_frac * (s_sine_table[lfo_idx1] - s_sine_table[lfo_idx0]);

        float delay_samples = s_predelay_param * 4410.0f
                            + (1.0f - (s_mod_depth * 0.1f) * lfo_val) * 2205.0f;

        float in_l = data[i];
        float in_r = data[i + 1];

        if (*moduleSwitch != 0) {
            /* Active: mono sum -> modulated pre-delay -> 50/50 blend -> FDN tank */
            float mono_in = (in_l + in_r) * 0.5f;

            int32_t d_int  = (int32_t)delay_samples;
            float   d_frac = delay_samples - (float)d_int;

            int32_t wr = s_predly_wr_idx;
            s_predly_buf[wr] = mono_in;
            wr++;
            if (wr > (PLATE_PREDLY_LEN - 1)) {
                wr = 0;
            }
            s_predly_wr_idx = wr;

            int32_t rd = wr - d_int;
            if (rd < 0) {
                rd += PLATE_PREDLY_LEN;
            }
            float p0 = s_predly_buf[rd];

            rd--;
            if (rd < 0) {
                rd += PLATE_PREDLY_LEN;
            }
            s_predly_rd_idx = rd;
            float p1 = s_predly_buf[rd];

            float predly_out = p1 * d_frac + p0 * (1.0f - d_frac);
            float fdn_in     = (mono_in + predly_out) * 0.5f;

            float wet_l, wet_r;
            plate_run_fdn_step(fdn_in, &wet_l, &wet_r);

            float out_l, out_r;
            float mix = s_mix_cur;
            if (mix < 0.5f) {
                out_l = in_l + (wet_l * mix) * 2.0f;
                out_r = in_r + (wet_r * mix) * 2.0f;
            } else {
                float dry_g = 1.0f - mix;
                out_l = wet_l + (dry_g * in_l) * 2.0f;
                out_r = wet_r + (dry_g * in_r) * 2.0f;
            }

            s_cleared_flag = 0;
            data[i]     = out_l;
            data[i + 1] = out_r;
        } else {
            if (s_trail_cur == 1.0f) {
                /* Bypass + Trail ON: zero new excitation, dry unity + wet tail */
                float wet_l, wet_r;
                plate_run_fdn_step(0.0f, &wet_l, &wet_r);

                float out_l, out_r;
                float mix = s_mix_cur;
                if (mix >= 0.5f) {
                    out_l = in_l + wet_l;
                    out_r = in_r + wet_r;
                } else {
                    out_l = in_l + (wet_l * mix) * 2.0f;
                    out_r = in_r + (wet_r * mix) * 2.0f;
                }

                data[i]     = out_l;
                data[i + 1] = out_r;
            } else if (s_trail_cur == 0.0f && s_cleared_flag == 0) {
                /* Hard bypass: clear reverb state once, pass dry untouched */
                plate_reset_state();
            }
        }
    }
}
