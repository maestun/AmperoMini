/*
 * Decompiled Ampero Mini DSP Effect: SoundClone_AMP (internal: SoundClone_AMP)
 * Primary slot: AMP[55] (15960 bytes)
 * All slots: AMP[55..59], FX1[55..59], FX2_DRV[55..59] (15 slots total)
 * ITCM base: 0x00030000 | DTCM base: 0x2001B400 | SDRAM base: 0x81FC0000 (75464 bytes)
 * Entry points: SoundClone_init @ 0x00031BF1, SoundClone_process @ 0x00031D95
 *
 * Knobs (5):
 *   knob[0] = Gain   (0..255 -> k_db_gain_table[(int)(knob[0]*d255*100.0f)], -24..+24 dB, slewed +-0.05/block)
 *   knob[1] = VOL    (0..255 -> k_db_gain_table[(int)(knob[1]*d255*100.0f)], -24..+24 dB, slewed +-0.05/block)
 *   knob[2] = Bass   (0..255 -> (float)(knob[2]*12)*d255 - 6.0f, -6..+6 dB @ 125 Hz peaking EQ, slewed +-0.1 dB/block)
 *   knob[3] = Middle (0..255 -> (float)(knob[3]*12)*d255 - 6.0f, -6..+6 dB @ 800 Hz peaking EQ, slewed +-0.1 dB/block)
 *   knob[4] = Treble (0..255 -> (float)(knob[4]*12)*d255 - 6.0f, -6..+6 dB @ 1600 Hz high-shelf EQ, slewed +-0.1 dB/block)
 *
 * Architecture (Hotone SoundClone Wiener-Hammerstein Tone Capture Playback Engine):
 *   The second argument to SoundClone_init (nominally tapTempo in the plugin ABI) carries a pointer
 *   to the loaded SoundClone binary model block (pre/post double-precision DF-II biquads, asymmetric
 *   exponential waveshaper parameters, Pre-IR H1, and Post-IR H2).
 *
 *   Signal flow (mono left input, 64-sample block processing -> dual-mono L/R output):
 *     data[2*i] (L) -> *Gain
 *     -> Pre-EQ double-precision DF-II biquad (x1000 / x0.001)
 *     -> Pre-IR H1 uniformly partitioned FFT overlap-save convolver (B=64, N=128)
 *     -> 4x HIIR polyphase IIR half-band upsampler (7-stage + 5-stage allpass)
 *     -> Asymmetric exponential waveshaper: u>0 ? A+*(1-exp(-k+*u)) : -A-*(1-exp(k-*u))
 *     -> 4x HIIR polyphase IIR half-band downsampler (4-stage + 6-stage allpass)
 *     -> Post-WS double-precision DF-II biquad (x1000 / x0.001)
 *     -> Post-IR H2 uniformly partitioned FFT overlap-save convolver (B=64, N=128, up to 1024 taps)
 *     -> 3-band post-EQ (Bass 125 Hz peaking, Middle 800 Hz peaking, Treble 1600 Hz high-shelf, Q=0.707)
 *     -> *VOL -> dual-mono out (L/R).
 */

#include "../decompiled_effect_common.h"

/* ============================================================================
 * Embedded Lookup Tables & HIIR Polyphase Half-Band Coefficients
 * ============================================================================ */

/* 101-point dB-to-linear gain table (-24.0 dB to +24.0 dB in 0.48 dB steps, PLUGIN+0x2FF4) */
static const float k_db_gain_table[101] = {
    0.063095704f, 0.0666807f,   0.070469297f, 0.074473202f, 0.078704603f,
    0.083176397f, 0.0879023f,   0.092896603f, 0.098174803f, 0.1037528f,
    0.1096478f,   0.1158777f,   0.1224616f,   0.1294196f,   0.1367729f,
    0.14454401f,  0.1527566f,   0.1614359f,   0.17060819f,  0.1803018f,
    0.1905461f,   0.2013724f,   0.2128139f,   0.22490551f,  0.237684f,
    0.25118861f,  0.26546061f,  0.28054339f,  0.2964831f,   0.31332859f,
    0.3311311f,   0.34994519f,  0.36982819f,  0.39084089f,  0.41304749f,
    0.43651581f,  0.4613176f,   0.4875285f,   0.51522863f,  0.54450268f,
    0.57543987f,  0.60813498f,  0.64268768f,  0.67920363f,  0.7177943f,
    0.75857759f,  0.80167812f,  0.84722739f,  0.89536482f,  0.94623721f,
    1.0f,         1.0568175f,   1.1168633f,   1.1803206f,   1.2473835f,
    1.3182567f,   1.3931568f,   1.4723125f,   1.5559655f,   1.6443717f,
    1.7378008f,   1.8365383f,   1.9408859f,   2.0511622f,   2.1677041f,
    2.2908678f,   2.4210291f,   2.5585859f,   2.7039585f,   2.8575904f,
    3.0199516f,   3.1915379f,   3.3728731f,   3.5645113f,   3.7670381f,
    3.9810717f,   4.2072663f,   4.4463129f,   4.6989412f,   4.9659233f,
    5.2480745f,   5.546257f,    5.8613815f,   6.1944108f,   6.5463619f,
    6.9183097f,   7.3113909f,   7.7268057f,   8.1658239f,   8.6297855f,
    9.1201086f,   9.6382904f,   10.185914f,   10.764652f,   11.376273f,
    12.022644f,   12.705741f,   13.427649f,   14.190576f,   14.996848f,
    15.848932f
};

/* HIIR polyphase allpass stage counts & coefficients (PLUGIN+0x3188..0x3277) */
static const uint32_t k_hiir_up_counts[4] = { 7U, 5U, 4U, 4U };
static const uint32_t k_hiir_dn_counts[4] = { 6U, 4U, 3U, 3U };

static const float k_hiir_up_coeffs[4][7] = {
    { 0.04572815f, 0.33250111f, 0.66320205f, 0.93385583f, 0.16808754f, 0.50448573f, 0.80378085f },
    { 0.05423078f, 0.39879698f, 0.86291784f, 0.19969958f, 0.62109685f, 0.0f,        0.0f        },
    { 0.07986642f, 0.54532367f, 0.28382933f, 0.83441192f, 0.0f,        0.0f,        0.0f        },
    { 0.07986642f, 0.54532367f, 0.28382933f, 0.83441192f, 0.0f,        0.0f,        0.0f        }
};

static const float k_hiir_dn_coeffs[4][6] = {
    { 0.05421752f, 0.38308734f, 0.74872094f, 0.19679797f, 0.57313639f, 0.91429371f },
    { 0.07076595f, 0.51316756f, 0.25785309f, 0.81731737f, 0.0f,        0.0f        },
    { 0.11447494f, 0.76994318f, 0.39783669f, 0.0f,        0.0f,        0.0f        },
    { 0.11447494f, 0.76994318f, 0.39783669f, 0.0f,        0.0f,        0.0f        }
};

/* ============================================================================
 * DTCM State (Original hardware base: AMP_RAM = 0x2001B400, 186 bytes)
 * ============================================================================ */

static float s_gain_target;      /* +0x000 */
static float s_gain_cur;         /* +0x004 */
static float s_vol_target;       /* +0x008 */
static float s_vol_cur;          /* +0x00C */
static float s_bass_target;      /* +0x010 */
static float s_bass_cur;         /* +0x014 */
static float s_mid_target;       /* +0x018 */
static float s_mid_cur;          /* +0x01C */
static float s_treble_target;    /* +0x020 */
static float s_treble_cur;       /* +0x024 */
static float s_switch_target;    /* +0x028 */
static float s_switch_cur;       /* +0x02C */
static float *s_capture_ptr;     /* +0x030 (unused runtime capture buffer pointer) */

/* 3-band Post-EQ biquads (AMP_RAM+0x034..+0x0B7) */
static float s_bass_b[3];        /* +0x034..+0x03C */
static float s_bass_a[2];        /* +0x040..+0x044 */
static float s_bass_x[3];        /* +0x048..+0x050 (uses [0..1]) */
static float s_bass_y[3];        /* +0x054..+0x05C (uses [0..1]) */

static float s_mid_b[3];         /* +0x060..+0x068 */
static float s_mid_a[2];         /* +0x06C..+0x070 */
static float s_mid_x[3];         /* +0x074..+0x07C (uses [0..1]) */
static float s_mid_y[3];         /* +0x080..+0x088 (uses [0..1]) */

static float s_treble_b[3];      /* +0x08C..+0x094 */
static float s_treble_a[2];      /* +0x098..+0x09C */
static float s_treble_x[3];      /* +0x0A0..+0x0A8 (uses [0..1]) */
static float s_treble_y[3];      /* +0x0AC..+0x0B4 (uses [0..1]) */

static uint8_t s_model_valid;    /* +0x0B8: 1 if ir1_len != 0 && ir2_len != 0 */
static uint8_t s_was_active;     /* +0x0B9: tracks active->bypass state reset */

/* ============================================================================
 * SDRAM State (Original hardware base: AMP_SDRAM = 0x81FC0000, 75464 bytes)
 * ============================================================================ */

#define SC_BLOCK_SIZE  64
#define SC_FFT_SIZE    128
#define SC_MAX_PARTS   16

typedef struct {
    float ir_fft[SC_MAX_PARTS][SC_FFT_SIZE * 2]; /* +0x0000..+0x3FFF (16384 B) */
    int   num_parts;                             /* +0x4000 */
    float prev_block[SC_BLOCK_SIZE];             /* +0x4004..+0x4103 (256 B) */
    float in_buf[SC_FFT_SIZE];                   /* +0x4104..+0x4303 (512 B) */
    float fdl[SC_MAX_PARTS][SC_FFT_SIZE * 2];    /* +0x4304..+0x8303 (16384 B) */
    float fft_buf[SC_FFT_SIZE * 2];              /* +0x8304..+0x8703 (1024 B) */
    int   fdl_idx;                               /* +0x8704 */
    float acc[SC_FFT_SIZE * 2];                  /* +0x8708..+0x8B07 (1024 B) */
    float prod[SC_FFT_SIZE * 2];                 /* +0x8B08..+0x8F07 (1024 B) */
    int   initialized;                           /* +0x8F08 */
} sc_part_conv_t;                                /* Total: 0x8F0C = 36620 bytes */

typedef struct {
    /* Captured model parameters copied from model+0x18..+0x87 (SDRAM+0x000..+0x06F) */
    double pre_bq_b[3];          /* +0x000..+0x017 */
    double pre_bq_a[2];          /* +0x018..+0x027 */
    double post_bq_b[3];         /* +0x028..+0x03F */
    double post_bq_a[2];         /* +0x040..+0x04F */
    float  ws_pos_amp;           /* +0x050: A+ */
    float  ws_neg_amp;           /* +0x054: A- */
    float  ws_pos_drive;         /* +0x058: k+ */
    float  ws_neg_drive;         /* +0x05C: k- */
    const float *ir1_ptr;        /* +0x060 */
    uint32_t     ir1_len;        /* +0x064 */
    const float *ir2_ptr;        /* +0x068 */
    uint32_t     ir2_len;        /* +0x06C */

    /* 4x HIIR polyphase IIR oversampler state (SDRAM+0x070..+0x27F) */
    float    os_tmp[16];         /* +0x070..+0x0AF */
    uint32_t up_counts[4];       /* +0x0B0..+0x0BF */
    float    up_coeffs[4][7];    /* +0x0C0..+0x12F */
    float    up_state[4][7];     /* +0x130..+0x19F */
    uint32_t dn_counts[4];       /* +0x1A0..+0x1AF */
    float    dn_coeffs[4][6];    /* +0x1B0..+0x20F */
    float    dn_state[4][6];     /* +0x210..+0x26F */
    float    dn_delay[4];        /* +0x270..+0x27F */

    /* Partitioned FFT convolvers (SDRAM+0x280..+0x12097) */
    sc_part_conv_t pre_conv;     /* +0x00280..+0x0918B (H1) */
    sc_part_conv_t post_conv;    /* +0x0918C..+0x12097 (H2, up to 1024 taps) */

    /* Oversampled block & double-precision DF-II states (SDRAM+0x12098..+0x126C7) */
    float  scratch[128];         /* +0x12098..+0x12297 (512 B) */
    float  os_buf[SC_BLOCK_SIZE * 4]; /* +0x12298..+0x12697 (1024 B) */
    double pre_bq_w[3];          /* +0x12698..+0x126AF (w0, w1, w2) */
    double post_bq_w[3];         /* +0x126B0..+0x126C7 (w0, w1, w2) */
} sc_engine_t;                   /* Total: 0x126C8 = 75464 bytes */

static sc_engine_t s_engine;

/* ============================================================================
 * Internal DSP Helpers: Parameter Ramping & 3-Band Post-EQ
 * ============================================================================ */

static float ramp_param(float cur, float target, float step)
{
    if (cur == target) {
        return target;
    }
    if (target > cur) {
        cur += step;
        if (cur > target) {
            cur = target;
        }
    } else {
        cur -= step;
        if (cur < target) {
            cur = target;
        }
    }
    return cur;
}

/* Reconstructs sub_00032E70: RBJ Peaking EQ biquad (used for Bass @ 125 Hz, Middle @ 800 Hz) */
static void calc_peaking_eq(float b[3], float a[2], float fc, float q, float gain_db)
{
    float w0 = fc * (1.0f / FS) * (2.0f * PI);
    float alpha = sinf(w0) / (2.0f * q);
    float A = powf(10.0f, gain_db * 0.025f);
    float inv_a0 = 1.0f / (1.0f + alpha / A);
    float cs = cosf(w0);

    b[0] = (1.0f + alpha * A) * inv_a0;
    b[1] = (-2.0f * cs) * inv_a0;
    b[2] = (1.0f - alpha * A) * inv_a0;
    a[0] = (-2.0f * cs) * inv_a0;
    a[1] = (1.0f - alpha / A) * inv_a0;
}

/* Reconstructs sub_00032AF8: RBJ High-Shelf EQ biquad (used for Treble @ 1600 Hz) */
static void calc_high_shelf_eq(float b[3], float a[2], float fc, float q, float gain_db)
{
    float A = powf(10.0f, gain_db * 0.025f);
    float w0 = fc * (1.0f / FS) * (2.0f * PI);
    float alpha = sinf(w0) / (2.0f * q);
    float beta = 2.0f * sqrtf(A) * alpha;
    float cs = cosf(w0);

    float ap1 = A + 1.0f;
    float am1 = A - 1.0f;
    float a0 = ap1 - am1 * cs + beta;
    float inv_a0 = 1.0f / a0;

    b[0] = (A * (ap1 + am1 * cs + beta)) * inv_a0;
    b[1] = (-2.0f * A * (am1 + ap1 * cs)) * inv_a0;
    b[2] = (A * (ap1 + am1 * cs - beta)) * inv_a0;
    a[0] = (2.0f * (am1 - ap1 * cs)) * inv_a0;
    a[1] = (ap1 - am1 * cs - beta) * inv_a0;
}

/* Reconstructs lib_00030D80: in-place Direct Form I biquad block filter */
static void biquad_df1_block(float *buf,
                             int n,
                             const float b[3],
                             const float a[2],
                             float x_hist[3],
                             float y_hist[3])
{
    float x1 = x_hist[0];
    float x2 = x_hist[1];
    float y1 = y_hist[0];
    float y2 = y_hist[1];

    for (int i = 0; i < n; i++) {
        float x0 = buf[i];
        float y0 = b[0] * x0 + b[1] * x1 + b[2] * x2 - a[0] * y1 - a[1] * y2;
        buf[i] = y0;
        x2 = x1;
        x1 = x0;
        y2 = y1;
        y1 = y0;
    }

    x_hist[0] = x1;
    x_hist[1] = x2;
    y_hist[0] = y1;
    y_hist[1] = y2;
}

/* ============================================================================
 * Internal DSP Helpers: 128-Point Complex FFT & Partitioned Overlap-Save Conv
 * (Firmware uses CMSIS-DSP arm_cfft_f32 @ 0x3226E and arm_rfft_fast_f32 @ 0x32AB0)
 * ============================================================================ */

static void fft128_complex(float buf[SC_FFT_SIZE * 2], int inverse)
{
    const int N = SC_FFT_SIZE;

    /* Bit-reversal permutation */
    int j = 0;
    for (int i = 0; i < N; i++) {
        if (i < j) {
            float tr = buf[2 * i];
            float ti = buf[2 * i + 1];
            buf[2 * i]     = buf[2 * j];
            buf[2 * i + 1] = buf[2 * j + 1];
            buf[2 * j]     = tr;
            buf[2 * j + 1] = ti;
        }
        int m = N >> 1;
        while (m >= 1 && j >= m) {
            j -= m;
            m >>= 1;
        }
        j += m;
    }

    /* Cooley-Tukey radix-2 DIT stages */
    float sign = inverse ? 1.0f : -1.0f;
    for (int len = 2; len <= N; len <<= 1) {
        int half = len >> 1;
        float theta = sign * (2.0f * PI) / (float)len;
        float w_step_r = cosf(theta);
        float w_step_i = sinf(theta);

        for (int i = 0; i < N; i += len) {
            float wr = 1.0f;
            float wi = 0.0f;
            for (int k = 0; k < half; k++) {
                int idx0 = 2 * (i + k);
                int idx1 = 2 * (i + k + half);
                float ur = buf[idx0];
                float ui = buf[idx0 + 1];
                float vr = buf[idx1] * wr - buf[idx1 + 1] * wi;
                float vi = buf[idx1] * wi + buf[idx1 + 1] * wr;

                buf[idx0]     = ur + vr;
                buf[idx0 + 1] = ui + vi;
                buf[idx1]     = ur - vr;
                buf[idx1 + 1] = ui - vi;

                float nwr = wr * w_step_r - wi * w_step_i;
                wi = wr * w_step_i + wi * w_step_r;
                wr = nwr;
            }
        }
    }

    if (inverse) {
        float inv_n = 1.0f / (float)N;
        for (int i = 0; i < 2 * N; i++) {
            buf[i] *= inv_n;
        }
    }
}

/* Reconstructs lib_00032578 (arm_cmplx_mult_cmplx_f32) */
static void cmplx_mult_128(const float *a, const float *b, float *dst)
{
    for (int i = 0; i < SC_FFT_SIZE; i++) {
        float ar = a[2 * i];
        float ai = a[2 * i + 1];
        float br = b[2 * i];
        float bi = b[2 * i + 1];
        dst[2 * i]     = ar * br - ai * bi;
        dst[2 * i + 1] = ar * bi + ai * br;
    }
}

/* Reconstructs 0x30590 / 0x308D0 */
static void conv_reset_flag(sc_part_conv_t *conv)
{
    if (conv->initialized != 0) {
        conv->initialized = 0;
    }
}

/* Reconstructs 0x305A4 (post_conv, max 16 parts) & 0x308E4 (pre_conv) */
static void conv_init(sc_part_conv_t *conv, const float *ir, int ir_len, int clear_parts)
{
    conv_reset_flag(conv);

    memset(conv->prev_block, 0, sizeof(conv->prev_block));
    memset(conv->in_buf, 0, sizeof(conv->in_buf));
    memset(conv->fdl, 0, (size_t)clear_parts * sizeof(conv->fdl[0]));
    conv->fdl_idx = 0;
    memset(conv->acc, 0, sizeof(conv->acc));
    memset(conv->prod, 0, sizeof(conv->prod));
    memset(conv->ir_fft, 0, (size_t)clear_parts * sizeof(conv->ir_fft[0]));

    int num_parts = (int)ceilf((float)ir_len * (1.0f / (float)SC_BLOCK_SIZE));
    if (num_parts > SC_MAX_PARTS) {
        num_parts = SC_MAX_PARTS;
    }
    conv->num_parts = num_parts;

    for (int p = 0; p < num_parts; p++) {
        memset(conv->fft_buf, 0, sizeof(conv->fft_buf));
        int count = (p == num_parts - 1) ? (ir_len - p * SC_BLOCK_SIZE) : SC_BLOCK_SIZE;
        if (count > SC_BLOCK_SIZE) {
            count = SC_BLOCK_SIZE;
        }
        const float *src = ir + p * SC_BLOCK_SIZE;
        for (int k = 0; k < count; k++) {
            conv->fft_buf[2 * k] = src[k];
        }
        fft128_complex(conv->fft_buf, 0);
        memcpy(conv->ir_fft[p], conv->fft_buf, sizeof(conv->fft_buf));
    }

    conv->initialized = 1;
}

/* Reconstructs 0x306E0 (post_conv) & 0x30A20 (pre_conv): 64-sample overlap-save block */
static void conv_process_block(sc_part_conv_t *conv, float block[SC_BLOCK_SIZE])
{
    /* Assemble 128-sample overlap-save input frame: [prev_block | current_block] */
    memcpy(&conv->in_buf[0], conv->prev_block, SC_BLOCK_SIZE * sizeof(float));
    memcpy(&conv->in_buf[SC_BLOCK_SIZE], block, SC_BLOCK_SIZE * sizeof(float));
    memcpy(conv->prev_block, block, SC_BLOCK_SIZE * sizeof(float));

    /* Compute 128-point complex spectrum of real input frame
     * (firmware computes arm_rfft_fast_f32 + explicit conjugate-symmetry unpack) */
    for (int k = 0; k < SC_FFT_SIZE; k++) {
        conv->fft_buf[2 * k]     = conv->in_buf[k];
        conv->fft_buf[2 * k + 1] = 0.0f;
    }
    fft128_complex(conv->fft_buf, 0);

    /* Push spectrum into Frequency-Domain Delay Line (FDL) */
    int num_parts = conv->num_parts;
    memcpy(conv->fdl[conv->fdl_idx], conv->fft_buf, sizeof(conv->fft_buf));

    /* Multiply-accumulate across all partitions */
    memset(conv->acc, 0, sizeof(conv->acc));
    int fdl_pos = conv->fdl_idx;
    for (int p = 0; p < num_parts; p++) {
        memset(conv->prod, 0, sizeof(conv->prod));
        cmplx_mult_128(conv->fdl[fdl_pos], conv->ir_fft[p], conv->prod);
        for (int k = 0; k < SC_FFT_SIZE * 2; k++) {
            conv->acc[k] += conv->prod[k];
        }
        fdl_pos++;
        if (fdl_pos >= num_parts) {
            fdl_pos -= num_parts;
        }
    }

    /* Advance circular FDL write pointer backward */
    conv->fdl_idx--;
    if (conv->fdl_idx < 0) {
        conv->fdl_idx += num_parts;
    }

    /* Inverse 128-point FFT and extract valid second half (samples 64..127) */
    fft128_complex(conv->acc, 1);
    for (int k = 0; k < SC_BLOCK_SIZE; k++) {
        block[k] = conv->acc[2 * (SC_BLOCK_SIZE + k)];
    }
}

/* ============================================================================
 * Internal DSP Helpers: 4x HIIR Polyphase Oversampled Asymmetric Waveshaper
 * ============================================================================ */

/* Reconstructs 0x30CD8: HIIR 2x polyphase IIR half-band upsampler */
static void hiir_upsample_2x(const float *in,
                             int n_in,
                             float *out,
                             int num_coeffs,
                             const float *coeffs,
                             float *state)
{
    int n_path_a = num_coeffs - (num_coeffs / 2);
    int n_path_b = num_coeffs - n_path_a;

    for (int i = 0; i < n_in; i++) {
        float x = in[i];
        for (int j = 0; j < n_path_a; j++) {
            float c = coeffs[j];
            float y = state[j] + c * x;
            state[j] = x - c * y;
            x = y;
        }
        out[2 * i] = x;

        x = in[i];
        for (int j = 0; j < n_path_b; j++) {
            int idx = n_path_a + j;
            float c = coeffs[idx];
            float y = state[idx] + c * x;
            state[idx] = x - c * y;
            x = y;
        }
        out[2 * i + 1] = x;
    }
}

/* Reconstructs 0x30C10: HIIR 2x polyphase IIR half-band downsampler */
static void hiir_downsample_2x(const float *in,
                               float *out,
                               int n_out,
                               int num_coeffs,
                               const float *coeffs,
                               float *state,
                               float *delay)
{
    int n_path_a = num_coeffs - (num_coeffs / 2);
    int n_path_b = num_coeffs - n_path_a;

    for (int i = 0; i < n_out; i++) {
        float x_a = in[2 * i];
        for (int j = 0; j < n_path_a; j++) {
            float c = coeffs[j];
            float y = state[j] + c * x_a;
            state[j] = x_a - c * y;
            x_a = y;
        }

        float x_b = in[2 * i + 1];
        for (int j = 0; j < n_path_b; j++) {
            int idx = n_path_a + j;
            float c = coeffs[idx];
            float y = state[idx] + c * x_b;
            state[idx] = x_b - c * y;
            x_b = y;
        }

        out[i] = 0.5f * (*delay + x_a);
        *delay = x_b;
    }
}

/* Reconstructs 0x32CE0: 4x HIIR oversampled asymmetric exponential waveshaper */
static void waveshaper_4x_process(sc_engine_t *eng, float *buf, int n)
{
    /* 1. Upsample 1x -> 2x (7-stage HIIR) -> 4x (5-stage HIIR) */
    for (int i = 0; i < n; i++) {
        float stage0_in = buf[i];
        float stage1_buf[2];
        hiir_upsample_2x(&stage0_in, 1, stage1_buf,
                         (int)eng->up_counts[0], eng->up_coeffs[0], eng->up_state[0]);
        hiir_upsample_2x(stage1_buf, 2, eng->os_tmp,
                         (int)eng->up_counts[1], eng->up_coeffs[1], eng->up_state[1]);
        memcpy(&eng->os_buf[4 * i], eng->os_tmp, 4 * sizeof(float));
    }

    /* 2. Asymmetric exponential saturation at 4x rate (176.4 kHz) */
    float pos_amp   = eng->ws_pos_amp;
    float neg_amp   = eng->ws_neg_amp;
    float pos_drive = eng->ws_pos_drive;
    float neg_drive = eng->ws_neg_drive;

    for (int k = 0; k < 4 * n; k++) {
        float u = eng->os_buf[k];
        if (u > 0.0f) {
            eng->os_buf[k] = pos_amp * (1.0f - expf(-pos_drive * u));
        } else {
            eng->os_buf[k] = -neg_amp * (1.0f - expf(neg_drive * u));
        }
    }

    /* 3. Downsample 4x -> 2x (4-stage HIIR) -> 1x (6-stage HIIR) */
    for (int i = 0; i < n; i++) {
        memcpy(eng->os_tmp, &eng->os_buf[4 * i], 4 * sizeof(float));
        float stage1_buf[2];
        float out_sample = 0.0f;
        hiir_downsample_2x(eng->os_tmp, stage1_buf, 2,
                           (int)eng->dn_counts[1], eng->dn_coeffs[1], eng->dn_state[1], &eng->dn_delay[1]);
        hiir_downsample_2x(stage1_buf, &out_sample, 1,
                           (int)eng->dn_counts[0], eng->dn_coeffs[0], eng->dn_state[0], &eng->dn_delay[0]);
        buf[i] = out_sample;
    }
}

/* ============================================================================
 * Internal DSP Helpers: SoundClone Core Engine (0x3020C & 0x303A0)
 * ============================================================================ */

static void biquad_df2_double_block(float *buf,
                                    int n,
                                    const double b[3],
                                    const double a[2],
                                    double w[3])
{
    double w0 = w[0];
    double w1 = w[1];
    double w2 = w[2];

    for (int i = 0; i < n; i++) {
        double x = (double)buf[i] * 1000.0;
        double acc = b[2] * w2 + b[1] * w1;
        w0 = x - a[1] * w2 - a[0] * w1;
        double y = acc + b[0] * w0;
        w2 = w1;
        w1 = w0;
        buf[i] = (float)((double)(float)y * 0.001);
    }

    w[0] = w0;
    w[1] = w1;
    w[2] = w2;
}

/* Reconstructs lib_0003020C: parse SoundClone model header and initialize SDRAM engine */
static void soundclone_engine_init(sc_engine_t *eng, const uint8_t *model, int *err_out)
{
    /* Verify model format/flags bytes at model+18 and model+19 are zero */
    if (model[18] != 0 || model[19] != 0) {
        return;
    }

    if (eng->ir1_ptr != NULL) {
        eng->ir1_ptr = NULL;
        eng->ir2_ptr = NULL;
        conv_reset_flag(&eng->pre_conv);
        conv_reset_flag(&eng->post_conv);
    }

    /* Copy 112-byte model parameter block (model+0x18..+0x87 -> SDRAM+0x00..+0x6F) */
    memcpy(eng->pre_bq_b, model + 24, 112);

    /* Resolve IR float array pointers relative to model+0x88 using float offsets at +0x78, +0x80 */
    uint32_t ir1_off = 0;
    uint32_t ir2_off = 0;
    memcpy(&ir1_off, model + 0x78, sizeof(uint32_t));
    memcpy(&ir2_off, model + 0x80, sizeof(uint32_t));
    eng->ir1_ptr = (const float *)(model + 0x88 + ir1_off * sizeof(float));
    eng->ir2_ptr = (const float *)(model + 0x88 + ir2_off * sizeof(float));

    /* Initialize HIIR 4x polyphase upsampler & downsampler tables and states */
    memset(eng->os_tmp, 0, sizeof(eng->os_tmp));
    memcpy(eng->up_counts, k_hiir_up_counts, sizeof(k_hiir_up_counts));
    memcpy(eng->up_coeffs, k_hiir_up_coeffs, sizeof(k_hiir_up_coeffs));
    memset(eng->up_state,  0, sizeof(eng->up_state));
    memcpy(eng->dn_counts, k_hiir_dn_counts, sizeof(k_hiir_dn_counts));
    memcpy(eng->dn_coeffs, k_hiir_dn_coeffs, sizeof(k_hiir_dn_coeffs));
    memset(eng->dn_state,  0, sizeof(eng->dn_state));
    memset(eng->dn_delay,  0, sizeof(eng->dn_delay));

    eng->pre_conv.initialized  = 0;
    eng->post_conv.initialized = 0;

    /* Precompute partitioned FFT spectra for Pre-IR (H1) and Post-IR (H2, max 1024 taps) */
    conv_init(&eng->pre_conv, eng->ir1_ptr, (int)eng->ir1_len, 2);

    uint32_t ir2_len = eng->ir2_len;
    if (ir2_len > 1024U) {
        ir2_len = 1024U;
    }
    conv_init(&eng->post_conv, eng->ir2_ptr, (int)ir2_len, SC_MAX_PARTS);

    if (*err_out != 0) {
        eng->ir1_ptr = NULL;
        eng->ir2_ptr = NULL;
        return;
    }

    memset(eng->scratch,   0, sizeof(eng->scratch));
    memset(eng->os_buf,    0, sizeof(eng->os_buf));
    memset(eng->pre_bq_w,  0, sizeof(eng->pre_bq_w));
    memset(eng->post_bq_w, 0, sizeof(eng->post_bq_w));
}

/* Reconstructs lib_000303A0: Wiener-Hammerstein SoundClone block processor */
static void soundclone_engine_process(sc_engine_t *eng,
                                      float *mono_buf,
                                      float *capture_buf,
                                      int capture_offset,
                                      int sample_rate,
                                      int capture_enable,
                                      int num_samples)
{
    /* Block length must be a multiple of 64 samples */
    if ((num_samples & (SC_BLOCK_SIZE - 1)) != 0 || num_samples <= 0) {
        return;
    }

    /* Stage 1: Pre-EQ double-precision DF-II biquad */
    biquad_df2_double_block(mono_buf, num_samples, eng->pre_bq_b, eng->pre_bq_a, eng->pre_bq_w);

    /* Stage 2: Pre-IR partitioned FFT convolution (H1) */
    for (int pos = 0; pos < num_samples; pos += SC_BLOCK_SIZE) {
        conv_process_block(&eng->pre_conv, &mono_buf[pos]);
    }

    /* Stage 3: 4x HIIR oversampled asymmetric exponential waveshaper */
    for (int pos = 0; pos < num_samples; pos += SC_BLOCK_SIZE) {
        waveshaper_4x_process(eng, &mono_buf[pos], SC_BLOCK_SIZE);
    }

    /* Stage 4: Post-waveshaper double-precision DF-II biquad */
    biquad_df2_double_block(mono_buf, num_samples, eng->post_bq_b, eng->post_bq_a, eng->post_bq_w);

    /* Optional debug/calibration capture copy (unused in normal playback where capture_enable == 0) */
    if (capture_enable != 0 && capture_buf != NULL) {
        int copy_n = sample_rate * 20 - capture_offset;
        if (copy_n > num_samples) {
            copy_n = num_samples;
        } else if (copy_n < 0) {
            copy_n = 0;
        }
        memcpy(capture_buf, mono_buf, (size_t)copy_n * sizeof(float));
    }

    /* Stage 5: Post-IR partitioned FFT convolution (H2, cab/power-amp IR) */
    for (int pos = 0; pos < num_samples; pos += SC_BLOCK_SIZE) {
        conv_process_block(&eng->post_conv, &mono_buf[pos]);
    }
}

/* ============================================================================
 * Public Plugin Entry Points
 * ============================================================================ */

void SoundClone_init(uint16_t *knob, uint16_t *tapTempo)
{
    const uint8_t *model = (const uint8_t *)tapTempo;
    int err = 0;

    /* Map Gain & VOL through 101-entry dB table (-24..+24 dB) */
    int gain_idx = (int)((float)knob[0] * d255 * 100.0f);
    int vol_idx  = (int)((float)knob[1] * d255 * 100.0f);
    s_gain_cur   = k_db_gain_table[gain_idx];
    s_vol_cur    = k_db_gain_table[vol_idx];

    /* Map Bass, Middle, Treble linearly to -6.0 .. +6.0 dB */
    s_bass_cur   = (float)(knob[2] * 12) * d255 - 6.0f;
    s_mid_cur    = (float)(knob[3] * 12) * d255 - 6.0f;
    s_treble_cur = (float)(knob[4] * 12) * d255 - 6.0f;
    s_switch_cur = 1.0f;

    /* Compute initial 3-band post-EQ biquad coefficients (Q = 0.707) */
    calc_peaking_eq(s_bass_b, s_bass_a, 125.0f, 0.707f, s_bass_cur);
    calc_peaking_eq(s_mid_b,  s_mid_a,  800.0f, 0.707f, s_mid_cur);
    calc_high_shelf_eq(s_treble_b, s_treble_a, 1600.0f, 0.707f, s_treble_cur);

    /* Clear 3-band EQ delay states */
    s_was_active = 0;
    memset(s_bass_x,   0, sizeof(s_bass_x));
    memset(s_bass_y,   0, sizeof(s_bass_y));
    memset(s_mid_x,    0, sizeof(s_mid_x));
    memset(s_mid_y,    0, sizeof(s_mid_y));
    memset(s_treble_x, 0, sizeof(s_treble_x));
    memset(s_treble_y, 0, sizeof(s_treble_y));

    /* Validate model header IR lengths at model+0x7C (ir1_len) and model+0x84 (ir2_len) */
    uint32_t ir1_len = 0;
    uint32_t ir2_len = 0;
    if (model != NULL) {
        memcpy(&ir1_len, model + 0x7C, sizeof(uint32_t));
        memcpy(&ir2_len, model + 0x84, sizeof(uint32_t));
    }

    s_model_valid = (ir1_len != 0U && ir2_len != 0U) ? 1U : 0U;
    if (!s_model_valid) {
        return;
    }

    s_engine.ir1_ptr = NULL;
    s_engine.ir2_ptr = NULL;
    soundclone_engine_init(&s_engine, model, &err);
}

void SoundClone_process(float *data,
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

    /* Update target parameters from knobs */
    int gain_idx    = (int)((float)knob[0] * d255 * 100.0f);
    int vol_idx     = (int)((float)knob[1] * d255 * 100.0f);
    s_gain_target   = k_db_gain_table[gain_idx];
    s_vol_target    = k_db_gain_table[vol_idx];
    s_bass_target   = (float)(knob[2] * 12) * d255 - 6.0f;
    s_mid_target    = (float)(knob[3] * 12) * d255 - 6.0f;
    s_treble_target = (float)(knob[4] * 12) * d255 - 6.0f;
    s_switch_target = (float)(*moduleSwitch);

    /* Per-block slewing for Gain & VOL (+-0.05 linear / block) */
    s_gain_cur = ramp_param(s_gain_cur, s_gain_target, 0.05f);
    s_vol_cur  = ramp_param(s_vol_cur,  s_vol_target,  0.05f);

    /* Per-block slewing (+-0.1 dB / block) and lazy coefficient updates for 3-band Post-EQ */
    if (s_bass_cur != s_bass_target) {
        s_bass_cur = ramp_param(s_bass_cur, s_bass_target, 0.1f);
        calc_peaking_eq(s_bass_b, s_bass_a, 125.0f, 0.707f, s_bass_cur);
    }
    if (s_mid_cur != s_mid_target) {
        s_mid_cur = ramp_param(s_mid_cur, s_mid_target, 0.1f);
        calc_peaking_eq(s_mid_b, s_mid_a, 800.0f, 0.707f, s_mid_cur);
    }
    if (s_treble_cur != s_treble_target) {
        s_treble_cur = ramp_param(s_treble_cur, s_treble_target, 0.1f);
        calc_high_shelf_eq(s_treble_b, s_treble_a, 1600.0f, 0.707f, s_treble_cur);
    }

    int num_pairs = ((int)frameSize + 1) >> 1;
    int mono_len  = (int)frameSize >> 1;

    if (*moduleSwitch != 0 && s_model_valid != 0) {
        float mono_buf[SC_BLOCK_SIZE];
        s_was_active = 1;

        /* De-interleave left channel with pre-clone Gain */
        for (int i = 0; i < num_pairs && i < SC_BLOCK_SIZE; i++) {
            mono_buf[i] = data[2 * i] * s_gain_cur;
        }

        /* Run Wiener-Hammerstein SoundClone engine */
        soundclone_engine_process(&s_engine, mono_buf, s_capture_ptr, 0, 44100, 0, mono_len);

        /* Run 3-band Post-EQ (Bass -> Middle -> Treble) */
        biquad_df1_block(mono_buf, mono_len, s_bass_b,   s_bass_a,   s_bass_x,   s_bass_y);
        biquad_df1_block(mono_buf, mono_len, s_mid_b,    s_mid_a,    s_mid_x,    s_mid_y);
        biquad_df1_block(mono_buf, mono_len, s_treble_b, s_treble_a, s_treble_x, s_treble_y);

        /* Apply output VOL and write dual-mono L/R */
        for (int i = 0; i < num_pairs && i < SC_BLOCK_SIZE; i++) {
            float out = mono_buf[i] * s_vol_cur;
            data[2 * i]     = out;
            data[2 * i + 1] = out;
        }
    } else {
        /* On active -> inactive transition, clear 3-band EQ filter states */
        if (s_was_active != 0) {
            s_was_active = 0;
            memset(s_bass_x,   0, sizeof(s_bass_x));
            memset(s_bass_y,   0, sizeof(s_bass_y));
            memset(s_mid_x,    0, sizeof(s_mid_x));
            memset(s_mid_y,    0, sizeof(s_mid_y));
            memset(s_treble_x, 0, sizeof(s_treble_x));
            memset(s_treble_y, 0, sizeof(s_treble_y));
        }

        /* If switched ON but no valid clone model is loaded, mute output */
        if (*moduleSwitch != 0) {
            for (int i = 0; i < num_pairs; i++) {
                data[2 * i]     = 0.0f;
                data[2 * i + 1] = 0.0f;
            }
        }
    }
}
