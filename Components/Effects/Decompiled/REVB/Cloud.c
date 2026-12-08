/*
 * Decompiled Ampero Mini DSP Effect: Cloud (internal: Church)
 * Primary slot: REVB[10] (9344 bytes)
 * ITCM base: 0x00049000 | DTCM base: 0x20021800 (REVB_RAM) | SDRAM base: 0x80720000 (REVB_SDRAM)
 * Entry points: Cloud_init @ 0x00049EB5, Cloud_process @ 0x0004A0DD
 *
 * Architecture:
 *   Stereo-to-mono input sum -> modulated pre-delay (1..4410.67 samples + up to
 *   100 samples of 1.6 Hz sine LFO modulation, with 20% average FDN feedback) ->
 *   8-channel Feedback Delay Network (FDN) using an 8x8 Walsh-Hadamard matrix
 *   scaled by 0.5*(0.6 + 0.29*decay) and prime-ish delay lengths (3114..4793 samples)
 *   -> per-channel 2-band shelving damping biquad (Low Damp 10..150 Hz @ -6 dB,
 *   Hi Damp 5..13 kHz @ -6 dB) -> even/odd stereo summing -> cascaded 2nd-order
 *   Butterworth LPF (7..13 kHz) and HPF (100..300 Hz) -> quadratic dry/wet mix
 *   with smooth Trail gain ramping.
 */

#include "../decompiled_effect_common.h"

/* Shared lookup table from MainDSP/Audio/global.c (embedded at 0x0004AE7C) */
extern const float pow0_5[256];

/* PLUGIN+0x227C: 1.0f / 255.0f */
static const float kCloudInv255 = 0.003921568859368563f;

/* ============================================================================
 * Constants & Buffer Sizes
 * ============================================================================ */

#define CLOUD_PREDELAY_BUF_LEN 14000 /* 317.46 ms @ 44.1 kHz (56000 B) */
#define CLOUD_FDN_BUF_LEN      10000 /* Per-channel FDN buffer (8 x 10000 = 320000 B) */

/* PLUGIN+0x1D7C: 8x8 Walsh-Hadamard orthogonal matrix */
static const float kCloudHadamard8[8][8] = {
    {  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  1.0f },
    {  1.0f, -1.0f,  1.0f, -1.0f,  1.0f, -1.0f,  1.0f, -1.0f },
    {  1.0f,  1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f },
    {  1.0f, -1.0f, -1.0f,  1.0f,  1.0f, -1.0f, -1.0f,  1.0f },
    {  1.0f,  1.0f,  1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f },
    {  1.0f, -1.0f,  1.0f, -1.0f, -1.0f,  1.0f, -1.0f,  1.0f },
    {  1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f,  1.0f,  1.0f },
    {  1.0f, -1.0f, -1.0f,  1.0f, -1.0f,  1.0f,  1.0f, -1.0f }
};

/* ============================================================================
 * SDRAM Buffers (Original hardware base: REVB_SDRAM = 0x80720000)
 * ============================================================================ */

/* REVB_SDRAM+0x0000 (0x80720000): Pre-delay circular buffer (14000 floats = 56000 B) */
static float s_predelay_buf[CLOUD_PREDELAY_BUF_LEN];

/* REVB_SDRAM+0xDAC0 (0x8072DAC0): 8-channel FDN delay buffers (8 x 10000 floats = 320000 B) */
static float s_fdn_buf[8][CLOUD_FDN_BUF_LEN];

/* ============================================================================
 * DTCM State (Original hardware base: REVB_RAM = 0x20021800)
 * ============================================================================ */

static uint8_t s_cleared;           /* REVB_RAM+0x000: initialized=1, cleared on active=0 */
static float   s_predelay_ms_target;/* REVB_RAM+0x004: knob[1]/255 * 100.0f */
static float   s_predelay_ms_init;  /* REVB_RAM+0x008: init pre-delay ms */
static float   s_decay_target;      /* REVB_RAM+0x00C: pow0_5[knob[2]] */
static float   s_decay_cur;         /* REVB_RAM+0x010: block-slewed Decay */
static float   s_mod_target;        /* REVB_RAM+0x014: 0.3f + 0.7f * knob[5]/255 */
static float   s_mod_cur;           /* REVB_RAM+0x018: sample-slewed Mod */
static float   s_hi_damp_target;    /* REVB_RAM+0x01C: knob[4]/255 */
static float   s_hi_damp_cur;       /* REVB_RAM+0x020: block-slewed Hi Damp */
static float   s_low_damp_target;   /* REVB_RAM+0x024: knob[3]/255 */
static float   s_low_damp_cur;      /* REVB_RAM+0x028: block-slewed Low Damp */
static float   s_mix_target;        /* REVB_RAM+0x02C: knob[0]/255 */
static float   s_mix_cur;           /* REVB_RAM+0x030: sample-slewed Mix */
static float   s_trail_knob;        /* REVB_RAM+0x034: (float)knob[6] (process) */
static float   s_trail_init;        /* REVB_RAM+0x038: (float)knob[6] (init) */
static float   s_trail_target;      /* REVB_RAM+0x03C: 1.0f active or (float)(int)knob[6] bypassed */
static float   s_trail_gain;        /* REVB_RAM+0x040: sample-slewed wet output gate */
static float   s_lfo_phase;         /* REVB_RAM+0x044: 0 .. 27562.5 samples (1.6 Hz) */
static int32_t s_predelay_wr;       /* REVB_RAM+0x048: pre-delay write index */
static int32_t s_predelay_rd;       /* REVB_RAM+0x04C: pre-delay read index */
static float   s_predelay_target;   /* REVB_RAM+0x050: 1.0f + predelay_ms * 44.09667f */
static float   s_predelay_cur;      /* REVB_RAM+0x054: smoothed pre-delay in samples */

static float   s_out_hpf_a[2];      /* REVB_RAM+0x058..0x05C: output HPF a1, a2 */
static float   s_out_lpf_a[2];      /* REVB_RAM+0x060..0x064: output LPF a1, a2 */
static float   s_damp_a[2];         /* REVB_RAM+0x068..0x06C: FDN damping biquad a1, a2 */

static int32_t s_fdn_wr[8];         /* REVB_RAM+0x070..0x08C: FDN write indices */
static int32_t s_fdn_rd[8];         /* REVB_RAM+0x090..0x0AC: FDN read indices */
static float   s_fdn_filt_out[8];   /* REVB_RAM+0x0B0..0x0CC: post-damping FDN outputs */
static float   s_fdn_mat[8][8];     /* REVB_RAM+0x0D0..0x1CC: scaled 8x8 Hadamard matrix */
static float   s_fdn_delay_len[8];  /* REVB_RAM+0x1D0..0x1EC: FDN delay lengths (samples) */
static float   s_fdn_out[8];        /* REVB_RAM+0x1F0..0x20C: raw FDN delay outputs */

static float   s_out_hpf_b[3];      /* REVB_RAM+0x210..0x218: output HPF b0..b2 */
static float   s_out_hpf_w[2][3];   /* REVB_RAM+0x21C..0x230: output HPF DF-II state (L, R) */
static float   s_out_lpf_b[3];      /* REVB_RAM+0x24C..0x254: output LPF b0..b2 */
static float   s_out_lpf_w[2][3];   /* REVB_RAM+0x258..0x26C: output LPF DF-II state (L, R) */
static float   s_damp_b[3];         /* REVB_RAM+0x288..0x290: FDN damping biquad b0..b2 */
static float   s_damp_w[8][3];      /* REVB_RAM+0x294..0x2F0: FDN damping DF-II state */

/* ============================================================================
 * Internal Helper Functions
 * ============================================================================ */

static float cloud_slew_step(float cur, float target, float step)
{
    if (cur == target) {
        return cur;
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

/* sub_0004AC98: Update scaled 8x8 Walsh-Hadamard FDN feedback matrix */
static void cloud_update_fdn_matrix(void)
{
    float scale = (0.6f + s_decay_cur * 0.29f) * 0.5f;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            s_fdn_mat[i][j] = kCloudHadamard8[i][j] * scale;
        }
    }
}

/* sub_0004AA0C: Update 2-band shelving damping biquad inside each FDN channel */
static void cloud_update_damping_coeffs(void)
{
    float f_lo = 10.0f + s_low_damp_cur * 140.0f;
    float f_hi = 5000.0f + (1.0f - s_hi_damp_cur) * 8000.0f;

    float g_hi = powf(10.0f, -0.3f);
    float g_lo = powf(10.0f, -0.3f);

    float k_hi = sinf(f_hi * 3.141593f * 2.267574e-05f);
    float k_lo = sinf(f_lo * 3.141593f * 2.267574e-05f);

    float p_lo = 2.0f / (g_lo + 1.0f);
    float z_lo = 2.0f / ((1.0f / g_lo) + 1.0f);
    float p_hi = 2.0f / (g_hi + 1.0f);
    float z_hi = 2.0f / ((1.0f / g_hi) + 1.0f);

    float lo_p_plus  = 1.0f + k_lo * p_lo;
    float lo_p_minus = 1.0f - k_lo * p_lo;
    float lo_z_plus  = 1.0f + k_lo * z_lo;
    float lo_z_minus = 1.0f - k_lo * z_lo;

    float a0 = (k_hi + p_hi) * lo_p_plus;
    float a1 = (k_hi + p_hi) * lo_p_minus + (k_hi - p_hi) * lo_p_plus;
    float a2 = (k_hi - p_hi) * lo_p_minus;
    float inv_a0 = 1.0f / a0;

    float b0 = (k_hi + z_hi) * lo_z_minus;
    float b1 = (k_hi + z_hi) * lo_z_plus + (k_hi - z_hi) * lo_z_minus;
    float b2 = (k_hi - z_hi) * lo_z_plus;

    s_damp_b[0] = b0 * inv_a0;
    s_damp_b[1] = b1 * inv_a0;
    s_damp_b[2] = b2 * inv_a0;
    s_damp_a[0] = a1 * inv_a0;
    s_damp_a[1] = a2 * inv_a0;
}

/* sub_0004AB5C: Update post-tank 2nd-order Butterworth HPF and LPF */
static void cloud_update_output_filters(void)
{
    float f_hpf = 100.0f + s_low_damp_cur * 200.0f;
    float f_lpf = 7000.0f + (1.0f - s_hi_damp_cur) * 6000.0f;

    /* 2nd-order RBJ Butterworth HPF */
    float w0_h = f_hpf * 2.267574e-05f * 6.283185f;
    float alpha_h = sinf(w0_h) / 1.414f;
    float inv_a0_h = 1.0f / (1.0f + alpha_h);
    float cos_h = cosf(w0_h);

    float h_b0 = (1.0f + cos_h) * 0.5f * inv_a0_h;
    s_out_hpf_b[0] = h_b0;
    s_out_hpf_b[1] = (-1.0f - cos_h) * inv_a0_h;
    s_out_hpf_b[2] = h_b0;
    s_out_hpf_a[0] = (-2.0f * cos_h) * inv_a0_h;
    s_out_hpf_a[1] = (1.0f - alpha_h) * inv_a0_h;

    /* 2nd-order RBJ Butterworth LPF */
    float w0_l = f_lpf * 2.267574e-05f * 6.283185f;
    float alpha_l = sinf(w0_l) / 1.414f;
    float inv_a0_l = 1.0f / (1.0f + alpha_l);
    float cos_l = cosf(w0_l);

    float l_b0 = (1.0f - cos_l) * 0.5f * inv_a0_l;
    s_out_lpf_b[0] = l_b0;
    s_out_lpf_b[1] = (1.0f - cos_l) * inv_a0_l;
    s_out_lpf_b[2] = l_b0;
    s_out_lpf_a[0] = (-2.0f * cos_l) * inv_a0_l;
    s_out_lpf_a[1] = (1.0f - alpha_l) * inv_a0_l;
}

static float cloud_biquad_df2(float x, const float b[3], const float a[2], float w[3])
{
    w[0] = x - a[0] * w[1] - a[1] * w[2];
    float y = b[0] * w[0] + b[1] * w[1] + b[2] * w[2];
    w[2] = w[1];
    w[1] = w[0];
    return y;
}

/* sub_0004A4A0: Per-sample stereo reverb core */
static void cloud_process_sample(int bypassed,
                                 uint8_t module_sw,
                                 float *out_l,
                                 float *out_r,
                                 float in_l,
                                 float in_r)
{
    float mono_in = (bypassed == 0) ? ((in_l + in_r) * 0.5f) : 0.0f;

    float fdn_sum = 0.0f;
    for (int i = 0; i < 8; i++) {
        fdn_sum += s_fdn_out[i];
    }
    float pre_in = mono_in * 0.5f + (fdn_sum * 0.125f) * 0.2f;

    /* 1.6 Hz sine LFO modulated pre-delay */
    float mod_amp = s_mod_cur * 100.0f;
    float lfo_val = sinf(s_lfo_phase * 0.0002279614f);
    s_lfo_phase += 1.0f;
    if (s_lfo_phase >= 27562.5f) {
        s_lfo_phase = 0.0f;
    }

    float delay_samples = s_predelay_cur + mod_amp * ((lfo_val + 1.0f) * 0.5f);

    s_predelay_buf[s_predelay_wr] = pre_in;
    int32_t d_int = (int32_t)delay_samples;
    float frac = delay_samples - (float)d_int;

    s_predelay_rd = s_predelay_wr - d_int;
    if (s_predelay_rd < 0) {
        s_predelay_rd += CLOUD_PREDELAY_BUF_LEN;
    }

    s_predelay_wr++;
    if (s_predelay_wr > (CLOUD_PREDELAY_BUF_LEN - 1)) {
        s_predelay_wr = 0;
    }

    float tap0 = s_predelay_buf[s_predelay_rd];
    s_predelay_rd--;
    if (s_predelay_rd < 0) {
        s_predelay_rd += CLOUD_PREDELAY_BUF_LEN;
    }
    float tap1 = s_predelay_buf[s_predelay_rd];
    float pre_out = tap1 * frac + tap0 * (1.0f - frac);

    /* 8x8 Walsh-Hadamard FDN feedback matrix multiplication */
    float tank_sum[8];
    for (int i = 0; i < 8; i++) {
        float acc = 0.0f;
        for (int j = 0; j < 8; j++) {
            acc += s_fdn_mat[i][j] * s_fdn_filt_out[j];
        }
        tank_sum[i] = acc;
    }

    /* 8 FDN delay lines + per-channel 2-band shelving damping biquads */
    for (int ch = 0; ch < 8; ch++) {
        float ch_in = (tank_sum[ch] + pre_out) * 0.75f;
        float ch_len = s_fdn_delay_len[ch];
        int32_t ch_int = (int32_t)ch_len;
        float ch_frac = ch_len - (float)ch_int;

        s_fdn_buf[ch][s_fdn_wr[ch]] = ch_in;
        s_fdn_rd[ch] = s_fdn_wr[ch] - ch_int;
        if (s_fdn_rd[ch] < 0) {
            s_fdn_rd[ch] += CLOUD_FDN_BUF_LEN;
        }

        s_fdn_wr[ch]++;
        if (s_fdn_wr[ch] > (CLOUD_FDN_BUF_LEN - 1)) {
            s_fdn_wr[ch] = 0;
        }

        float c_tap0 = s_fdn_buf[ch][s_fdn_rd[ch]];
        s_fdn_rd[ch]--;
        if (s_fdn_rd[ch] < 0) {
            s_fdn_rd[ch] += CLOUD_FDN_BUF_LEN;
        }
        float c_tap1 = s_fdn_buf[ch][s_fdn_rd[ch]];
        float raw_out = c_tap1 * ch_frac + c_tap0 * (1.0f - ch_frac);

        s_fdn_out[ch] = raw_out;
        s_fdn_filt_out[ch] = cloud_biquad_df2(raw_out, s_damp_b, s_damp_a, s_damp_w[ch]);
    }

    /* Even/odd stereo summing + cascaded Butterworth LPF -> HPF */
    float wet_l = s_fdn_filt_out[0] + s_fdn_filt_out[2] + s_fdn_filt_out[4] + s_fdn_filt_out[6];
    float wet_r = s_fdn_filt_out[1] + s_fdn_filt_out[3] + s_fdn_filt_out[5] + s_fdn_filt_out[7];

    wet_l = cloud_biquad_df2(wet_l, s_out_lpf_b, s_out_lpf_a, s_out_lpf_w[0]);
    wet_l = cloud_biquad_df2(wet_l, s_out_hpf_b, s_out_hpf_a, s_out_hpf_w[0]);

    wet_r = cloud_biquad_df2(wet_r, s_out_lpf_b, s_out_lpf_a, s_out_lpf_w[1]);
    wet_r = cloud_biquad_df2(wet_r, s_out_hpf_b, s_out_hpf_a, s_out_hpf_w[1]);

    wet_l *= 0.5f;
    wet_r *= 0.5f;

    /* Quadratic dry/wet mix with smooth Trail gain gate */
    float gated_l = wet_l * s_trail_gain;
    if (s_mix_cur < 0.5f) {
        *out_l = in_l + gated_l * (s_mix_cur * s_mix_cur * 4.0f);
    } else if (module_sw == 0 && bypassed == 1) {
        *out_l = in_l + gated_l;
    } else {
        float dry_g = (1.0f - s_mix_cur) * (1.0f - s_mix_cur) * 4.0f;
        *out_l = gated_l + in_l * dry_g;
    }

    float gated_r = wet_r * s_trail_gain;
    if (s_mix_cur < 0.5f) {
        *out_r = in_r + gated_r * (s_mix_cur * s_mix_cur * 4.0f);
    } else if (module_sw == 0 && bypassed == 1) {
        *out_r = in_r + gated_r;
    } else {
        float dry_g = (1.0f - s_mix_cur) * (1.0f - s_mix_cur) * 4.0f;
        *out_r = gated_r + in_r * dry_g;
    }
}

/* ============================================================================
 * Public Entry Points
 * ============================================================================ */

void Cloud_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)tapTempo;

    s_mix_cur = (float)knob[0] * kCloudInv255;
    float predelay_ms = (float)knob[1] * kCloudInv255 * 100.0f;
    s_predelay_ms_init = predelay_ms;
    s_decay_cur = pow0_5[knob[2]];
    s_low_damp_cur = (float)knob[3] * kCloudInv255;
    s_hi_damp_cur = (float)knob[4] * kCloudInv255;
    s_mod_cur = 0.3f + ((float)knob[5] * kCloudInv255) * 0.7f;
    s_trail_init = (float)knob[6];

    s_trail_gain = 0.0f;
    s_lfo_phase = 0.0f;
    s_predelay_wr = 0;
    s_predelay_rd = 0;
    s_predelay_target = 0.0f;
    s_predelay_cur = 1.0f + predelay_ms * 44.09667f;

    memset(s_predelay_buf, 0, sizeof(s_predelay_buf));
    memset(s_fdn_wr, 0, sizeof(s_fdn_wr));
    memset(s_fdn_rd, 0, sizeof(s_fdn_rd));
    memset(s_fdn_filt_out, 0, sizeof(s_fdn_filt_out));
    memset(s_fdn_buf, 0, sizeof(s_fdn_buf));
    memset(s_fdn_out, 0, sizeof(s_fdn_out));

    s_cleared = 1;
    s_fdn_delay_len[0] = 3114.0f;
    s_fdn_delay_len[1] = 3278.0f;
    s_fdn_delay_len[2] = 3485.0f;
    s_fdn_delay_len[3] = 3691.0f;
    s_fdn_delay_len[4] = 3956.0f;
    s_fdn_delay_len[5] = 4175.0f;
    s_fdn_delay_len[6] = 4497.0f;
    s_fdn_delay_len[7] = 4793.0f;

    cloud_update_fdn_matrix();

    memset(s_out_hpf_w, 0, sizeof(s_out_hpf_w));
    memset(s_out_lpf_w, 0, sizeof(s_out_lpf_w));
    memset(s_damp_w, 0, sizeof(s_damp_w));

    cloud_update_output_filters();
    cloud_update_damping_coeffs();
}

void Cloud_process(float *data,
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

    s_mix_target = (float)knob[0] * kCloudInv255;
    float predelay_ms = (float)knob[1] * kCloudInv255 * 100.0f;
    s_predelay_ms_target = predelay_ms;
    float predelay_samples = 1.0f + predelay_ms * 44.09667f;
    s_predelay_target = predelay_samples;

    s_decay_target = pow0_5[knob[2]];
    s_low_damp_target = (float)knob[3] * kCloudInv255;
    s_hi_damp_target = (float)knob[4] * kCloudInv255;
    s_mod_target = 0.3f + ((float)knob[5] * kCloudInv255) * 0.7f;
    s_trail_knob = (float)knob[6];
    s_trail_target = 1.0f;

    int32_t trail_int = (int32_t)s_trail_knob;
    float predelay_inc = (predelay_samples - s_predelay_cur) * 0.0002267f;

    s_decay_cur = cloud_slew_step(s_decay_cur, s_decay_target, 0.003f);
    s_hi_damp_cur = cloud_slew_step(s_hi_damp_cur, s_hi_damp_target, 0.003f);
    s_low_damp_cur = cloud_slew_step(s_low_damp_cur, s_low_damp_target, 0.003f);

    if (s_decay_cur != s_decay_target) {
        cloud_update_fdn_matrix();
    }
    if (s_low_damp_cur != s_low_damp_target || s_hi_damp_cur != s_hi_damp_target) {
        cloud_update_damping_coeffs();
        cloud_update_output_filters();
    }

    for (int i = 0; i < (int)frameSize; i += 2) {
        s_mod_cur = cloud_slew_step(s_mod_cur, s_mod_target, 0.0005f);
        s_mix_cur = cloud_slew_step(s_mix_cur, s_mix_target, 0.0005f);
        s_predelay_cur += predelay_inc;

        float in_l = data[i];
        float in_r = data[i + 1];
        float out_l = in_l;
        float out_r = in_r;

        if (*moduleSwitch == 1) {
            s_cleared = 0;
            cloud_process_sample(0, *moduleSwitch, &out_l, &out_r, in_l, in_r);
        } else {
            s_trail_target = (float)trail_int;
            cloud_process_sample(1, *moduleSwitch, &out_l, &out_r, in_l, in_r);
        }

        s_trail_gain = cloud_slew_step(s_trail_gain, s_trail_target, 0.0001f);

        data[i] = out_l;
        data[i + 1] = out_r;
    }
}
