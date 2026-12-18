/*
 * Poly Whammy — High-Quality, Low-Latency Polyphonic Pitch Shifter & Whammy / Dive Bomb.
 *
 * DSP Highlights (Cortex-M7):
 *   1. 2x Half-Band decimated 22,050 Hz internal STFT (0.16 ms delay, 0.00 dB through 5 kHz,
 *      -41 dB at 16 kHz) with 2048-pt FFT -> EXACT 10.77 Hz/bin chord resolution (identical to
 *      4096-pt @ 44.1 kHz) at a fraction of the compute & SDRAM traffic!
 *   2. Both 8 KB FFT time and 8 KB FFT freq scratch buffers live in zero-wait-state DTCM
 *      (g_pw_dtcm_time / g_pw_dtcm_freq). The GCC build stages real and complex
 *     twiddles in ITCM and the bit reversal table in DTCM.
 *   3. Double-buffer analysis only. Read magnitudes and synthesis phases before overwriting.
 *   4. 2-Stage Pipelined PV Hop: for -48..+12 st (ha_step = 64 @ 22.05 kHz = 2 audio blocks),
 *      Stage 0 (Window + Forward 2048-pt FFT + Magnitudes) runs on block 2k and Stage 1
 *      (Peak Phase Lock + Complex Rotation + Inverse 2048-pt FFT + OLA) runs on block 2k+1.
 *   5. Peak-only Scaled Identity Phase Locking (Laroche & Dolson) with dynamic -60 dB peak
 *      gating + 4-FLOP complex rotation on non-peak bins.
 *   6. 100% single-precision float + 64-bit integer sample indices (zero soft-float double,
 *      zero libm calls anywhere in hot paths or init).
 */

#include "poly_whammy.h"
#include <math.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif
#ifndef TWO_PI_F
#define TWO_PI_F 6.28318530717958647692f
#endif

/* 15-tap Kaiser (beta=5.5) Half-Band 2x decimator odd taps (center tap = 0.5f, even taps = 0).
 * Flat 0.00 dB through 5 kHz, -0.88 dB @ 8 kHz, -41.2 dB @ 16 kHz, -56.8 dB @ 20 kHz. */
#define PW_HB_H1  ( 0.30205160f)
#define PW_HB_H3  (-0.06576764f)
#define PW_HB_H5  ( 0.01477955f)
#define PW_HB_H7  (-0.00106350f)

/* 2-pole Butterworth anti-imaging LPF @ fc = 9800 Hz, fs = 44100 Hz (DF-II Transposed) */
#define PW_AI_B0  ( 0.24356556f)
#define PW_AI_B1  ( 0.48713113f)
#define PW_AI_B2  ( 0.24356556f)
#define PW_AI_A1  (-0.20472983f)
#define PW_AI_A2  ( 0.17899208f)

/* Shared 16 KB zero-wait-state DTCM FFT scratch on bare-metal MainDSP (8 KB time + 8 KB freq).
 * Only live inside Stage 0 or Stage 1 — never holds state across audio blocks, so multiple
 * Poly Whammy instances remain 100% reentrant and isolated. */
#ifndef POLY_WHAMMY_HOST_TEST
#if defined(PW_TCM_TABLES)
/* CMSIS instances are per slot. Only the immutable transform tables are
 * shared. Keep them out of the 32 KiB data cache during the spectral pass. */
static float pw_twiddle[2][POLY_WHAMMY_FFT_SIZE]
    __attribute__((section(".pw_tables"), aligned(32)));
static uint16_t pw_reverse[1800] __attribute__((aligned(32)));
static int pw_tables_ready;

static void pw_bind_tables(arm_rfft_fast_instance_f32 *fft)
{
    if (fft->Sint.fftLen != POLY_WHAMMY_HALF_FFT ||
        fft->fftLenRFFT != POLY_WHAMMY_FFT_SIZE ||
        fft->Sint.bitRevLength > sizeof(pw_reverse) / sizeof(*pw_reverse))
        return;
    if (!pw_tables_ready) {
        memcpy(pw_twiddle[0], fft->Sint.pTwiddle, sizeof(pw_twiddle[0]));
        memcpy(pw_twiddle[1], fft->pTwiddleRFFT, sizeof(pw_twiddle[1]));
        memcpy(pw_reverse, fft->Sint.pBitRevTable, fft->Sint.bitRevLength * sizeof(*pw_reverse));
        pw_tables_ready = 1;
    }
    fft->Sint.pTwiddle = pw_twiddle[0];
    fft->pTwiddleRFFT = pw_twiddle[1];
    fft->Sint.pBitRevTable = pw_reverse;
}
#endif
static float g_pw_dtcm_time[POLY_WHAMMY_FFT_SIZE] __attribute__((aligned(8)));
static float g_pw_dtcm_freq[POLY_WHAMMY_FFT_SIZE] __attribute__((aligned(8)));
#endif

static inline float pw_clampf(float x, float lo, float hi)
{
	if (x < lo) return lo;
	if (x > hi) return hi;
	return x;
}

static inline float pw_sqrtf(float x)
{
#if defined(__ARM_ARCH) && defined(__VFP_FP__) && !defined(__SOFTFP__)
	float res;
	__asm__("vsqrt.f32 %0, %1" : "=t"(res) : "t"(x));
	return res;
#else
	return sqrtf(x);
#endif
}

/* Single-precision principal phase wrap into [-pi, +pi] (zero libm floorf call) */
static inline float pw_wrap_pi_fast(float p)
{
	float k = (p + M_PI_F) * (1.0f / TWO_PI_F);
	int32_t ki = (int32_t)k;
	if (k < (float)ki)
	{
		ki--;
	}
	return p - TWO_PI_F * (float)ki;
}

/* Fast single-precision 2^x (~1e-5 relative accuracy = <0.02 cents, zero libm powf) */
static inline float pw_fast_exp2f(float x)
{
	union
	{
		float f;
		uint32_t u;
	} scale;
	int32_t ki;
	float f, poly;

	x = pw_clampf(x, -16.0f, 16.0f);
	ki = (int32_t)x;
	if (x < (float)ki)
	{
		ki--;
	}
	f = x - (float)ki;
	poly = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f +
	       f * (0.00961813f + f * 0.00133336f))));
	scale.u = (uint32_t)(ki + 127) << 23;
	return poly * scale.f;
}

/* Advance split (int64_t whole, float frac in [0, 1)) position by positive delta */
static inline void pw_pos_add(int64_t *pi, float *pf, float delta)
{
	float sum = *pf + delta;
	int32_t whole = (int32_t)sum;
	if (sum < (float)whole)
	{
		whole--;
	}
	*pi += (int64_t)whole;
	*pf = sum - (float)whole;
}

/* Fast atan2f approximation (~0.001 rad max error, ~18 cycles vs ~120 for libm atan2f) */
static inline float pw_fast_atan2f(float y, float x)
{
	float abs_y = fabsf(y) + 1.0e-20f;
	float angle;
	if (x >= 0.0f)
	{
		float r = (x - abs_y) / (x + abs_y);
		angle = (0.1963f * r * r - 0.9817f) * r + 0.78539816f;
	}
	else
	{
		float r = (x + abs_y) / (abs_y - x);
		angle = (0.1963f * r * r - 0.9817f) * r + 2.35619449f;
	}
	return (y < 0.0f) ? -angle : angle;
}

/* Fast sin/cos pair via 5th-order minimax polynomial on [-pi, pi] (~5e-5 max error) */
static inline void pw_fast_sincosf(float x, float *s_out, float *c_out)
{
	float cos_sign = 1.0f;
	x = pw_wrap_pi_fast(x);
	if (x > 1.57079633f)
	{
		x = M_PI_F - x;
		cos_sign = -1.0f;
	}
	else if (x < -1.57079633f)
	{
		x = -M_PI_F - x;
		cos_sign = -1.0f;
	}
	{
		float x2 = x * x;
		float s = x * (1.0f + x2 * (-0.16666657f + x2 * (0.00833303f - 0.00019807f * x2)));
		float c = 1.0f + x2 * (-0.4999999f + x2 * (0.04166638f - 0.00138867f * x2));
		*s_out = s;
		*c_out = c * cos_sign;
	}
}

/* ============================================================================
 * Host-Test Pure C99 2048-pt Real FFT (matches CMSIS arm_rfft_fast_f32 packed layout)
 * Packed layout:
 *   freq[0]     = Re(DC), freq[1]     = Re(Nyquist)
 *   freq[2*k]   = Re(k),  freq[2*k+1] = Im(k)   for k = 1 .. N/2-1
 * ============================================================================ */
#ifdef POLY_WHAMMY_HOST_TEST

static void host_cfft_half(float *buf, int inverse)
{
	const uint32_t N = POLY_WHAMMY_HALF_FFT;
	uint32_t j = 0U;
	for (uint32_t i = 0U; i < N; i++)
	{
		if (i < j)
		{
			float tr = buf[2U * i], ti = buf[2U * i + 1U];
			buf[2U * i] = buf[2U * j];
			buf[2U * i + 1U] = buf[2U * j + 1U];
			buf[2U * j] = tr;
			buf[2U * j + 1U] = ti;
		}
		uint32_t bit = N >> 1;
		while (j & bit)
		{
			j ^= bit;
			bit >>= 1;
		}
		j |= bit;
	}

	float sign = inverse ? 1.0f : -1.0f;
	for (uint32_t len = 2U; len <= N; len <<= 1)
	{
		float ang = sign * TWO_PI_F / (float)len;
		float wlen_r = cosf(ang), wlen_i = sinf(ang);
		uint32_t half = len >> 1;
		for (uint32_t i = 0U; i < N; i += len)
		{
			float wr = 1.0f, wi = 0.0f;
			for (uint32_t k = 0U; k < half; k++)
			{
				uint32_t u = 2U * (i + k);
				uint32_t v = 2U * (i + k + half);
				float vr = buf[v] * wr - buf[v + 1U] * wi;
				float vi = buf[v] * wi + buf[v + 1U] * wr;
				float ur = buf[u], ui = buf[u + 1U];
				buf[u]      = ur + vr;
				buf[u + 1U] = ui + vi;
				buf[v]      = ur - vr;
				buf[v + 1U] = ui - vi;
				float nwr = wr * wlen_r - wi * wlen_i;
				wi = wr * wlen_i + wi * wlen_r;
				wr = nwr;
			}
		}
	}

	if (inverse)
	{
		float inv_n = 1.0f / (float)N;
		for (uint32_t i = 0U; i < 2U * N; i++)
		{
			buf[i] *= inv_n;
		}
	}
}

static void host_rfft_fwd(const float *in, float *out)
{
	memcpy(out, in, POLY_WHAMMY_FFT_SIZE * sizeof(float));
	host_cfft_half(out, 0);

	const uint32_t M = POLY_WHAMMY_HALF_FFT;
	float z0r = out[0], z0i = out[1];
	out[0] = z0r + z0i;
	out[1] = z0r - z0i;

	for (uint32_t k = 1U; k <= (M >> 1); k++)
	{
		uint32_t km = M - k;
		float zkr = out[2U * k],  zki = out[2U * k + 1U];
		float zmr = out[2U * km], zmi = out[2U * km + 1U];

		float ar = 0.5f * (zkr + zmr);
		float ai = 0.5f * (zki - zmi);
		float br = 0.5f * (zki + zmi);
		float bi = -0.5f * (zkr - zmr);

		float ang = -TWO_PI_F * (float)k / (float)POLY_WHAMMY_FFT_SIZE;
		float wr = cosf(ang), wi = sinf(ang);
		float tr = wr * br - wi * bi;
		float ti = wr * bi + wi * br;

		out[2U * k]       = ar + tr;
		out[2U * k + 1U]  = ai + ti;
		if (km != k)
		{
			out[2U * km]      = ar - tr;
			out[2U * km + 1U] = -(ai - ti);
		}
	}
}

static void host_rfft_inv(const float *freq, float *out)
{
	const uint32_t M = POLY_WHAMMY_HALF_FFT;
	float dc = freq[0], nyq = freq[1];
	out[0] = 0.5f * (dc + nyq);
	out[1] = 0.5f * (dc - nyq);

	for (uint32_t k = 1U; k <= (M >> 1); k++)
	{
		uint32_t km = M - k;
		float xkr = freq[2U * k],  xki = freq[2U * k + 1U];
		float xmr = freq[2U * km], xmi = -freq[2U * km + 1U];

		float ar = 0.5f * (xkr + xmr);
		float ai = 0.5f * (xki + xmi);
		float dr = xkr - xmr;
		float di = xki - xmi;

		float ang = TWO_PI_F * (float)k / (float)POLY_WHAMMY_FFT_SIZE;
		float wr = cosf(ang), wi = sinf(ang);
		float tr = 0.5f * (wr * dr - wi * di);
		float ti = 0.5f * (wr * di + wi * dr);

		out[2U * k]       = ar - ti;
		out[2U * k + 1U]  = ai + tr;
		if (km != k)
		{
			out[2U * km]      = ar + ti;
			out[2U * km + 1U] = -(ai - tr);
		}
	}
	host_cfft_half(out, 1);
}

#endif /* POLY_WHAMMY_HOST_TEST */

/* ============================================================================
 * Initialization (fast, zero libm cosf calls)
 * ============================================================================ */

void poly_whammy_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                      volatile uint16_t *knob, uint16_t *tap_tempo)
{
	PolyWhammyState_t *st = (PolyWhammyState_t *)state;
	PolyWhammySdram_t *sd;
	uint32_t n;

	(void)tap_tempo;

	if (!st || !sdram_buf || (sdram_bytes < (uint32_t)sizeof(PolyWhammySdram_t)))
	{
		return;
	}

	memset(st, 0, sizeof(*st));
	sd = (PolyWhammySdram_t *)sdram_buf;
	memset(sd, 0, sizeof(*sd));
	st->sdram = sd;

#ifndef POLY_WHAMMY_HOST_TEST
	if (arm_rfft_fast_init_f32(&st->rfft, POLY_WHAMMY_FFT_SIZE) != ARM_MATH_SUCCESS) {
		st->sdram = NULL;
		return;
	}
#if defined(PW_TCM_TABLES)
	pw_bind_tables(&st->rfft);
#endif
#endif

	/* Low-latency asymmetric 2048-pt Tukey-Hann analysis window @ 22.05 kHz:
	 *   n = 0..767:    smooth half-Hann rise (34.8 ms)
	 *   n = 768..1919: flat unity plateau (52.2 ms) -> razor-sharp 10.77 Hz/bin chord resolution
	 *   n = 1920..2047: short half-Hann fall (5.8 ms) -> ultra-low ~15 ms total latency */
	for (n = 0U; n < POLY_WHAMMY_ANA_RISE_LEN; n++)
	{
		float s, c;
		pw_fast_sincosf(M_PI_F * (float)n * (1.0f / (float)POLY_WHAMMY_ANA_RISE_LEN), &s, &c);
		sd->ana_rise[n] = 0.5f * (1.0f - c);
	}
	for (n = 0U; n < POLY_WHAMMY_ANA_FALL_LEN; n++)
	{
		float s, c;
		pw_fast_sincosf(M_PI_F * (float)n * (1.0f / (float)POLY_WHAMMY_ANA_FALL_LEN), &s, &c);
		sd->ana_fall[n] = 0.5f * (1.0f + c);
	}

	/* 256-pt periodic Hann synthesis window applied to newest 256 samples [1792..2047] */
	for (n = 0U; n < POLY_WHAMMY_SYN_WIN_SIZE; n++)
	{
		float s, c;
		pw_fast_sincosf(TWO_PI_F * (float)n * (1.0f / (float)POLY_WHAMMY_SYN_WIN_SIZE), &s, &c);
		sd->syn_win[n] = 0.5f * (1.0f - c);
	}

	/* Pre-seed input buffer (in 22.05 kHz samples) for clean low-latency alignment */
	st->in_written    = (int64_t)POLY_WHAMMY_FFT_SIZE;
	st->ana_pos_i     = st->in_written;
	st->ana_pos_f     = 0.0f;
	st->prev_ana_idx  = st->in_written;
	st->syn_pos_i     = 0;
	st->syn_pos_f     = 0.0f;
	st->prev_syn_idx  = 0;
	st->ola_finalized = 0;
	st->str_written   = 80;    /* Pre-seed 80 @ 22.05 kHz (~3.6 ms) for low latency + no underrun */
	st->resamp_pos_i  = 2;
	st->resamp_pos_f  = 0.0f;

	st->pos_sm        = knob ? pw_clampf((float)knob[0] * (1.0f / 255.0f), 0.0f, 1.0f) : 1.0f;
	st->ratio_sm      = 1.0f;
	st->dive_gain_sm  = 1.0f;
	st->mix_sm        = knob ? pw_clampf((float)knob[4] * (1.0f / 255.0f), 0.0f, 1.0f) : 1.0f;
	st->level_sm      = 1.0f;
}

/* ============================================================================
 * 2-Stage Pipelined Phase-Locked Phase Vocoder Hop (2048-pt @ 22.05 kHz, Zero memcpy)
 *   Stage 0: Window (DTCM) + Forward 2048-pt RFFT (DTCM) + Magnitudes & Flux
 *   Stage 1: Peak Phase-Lock + Complex Rotation (DTCM) + Inverse 2048-pt RFFT (DTCM) + OLA
 * ============================================================================ */

static void poly_whammy_pv_stage0(PolyWhammyState_t *st, int64_t ana_end_idx, float ratio)
{
	PolyWhammySdram_t *sd = st->sdram;
#ifdef POLY_WHAMMY_HOST_TEST
	float * const fft_time = sd->fft_time;
	float * const fft_freq = sd->fft_freq;
#else
	float * const fft_time = g_pw_dtcm_time;
	float * const fft_freq = g_pw_dtcm_freq;
#endif
	uint8_t cur_slot = (uint8_t)(st->ana_slot ^ 1U);
	float * const cur_ana = sd->ana_buf[cur_slot];
	float * const cur_mag = sd->mag_buf;
	uint32_t k, n;
	uint8_t is_transient = 0U;
	float frame_energy = 0.0f;
	float flux_sum = 0.0f;
	float mag_sum = 0.0f;
	float max_mag = 0.0f;

	/* 1. Extract windowed 2048-pt analysis frame into zero-wait-state DTCM fft_time */
	{
		uint32_t ridx = (uint32_t)(ana_end_idx - (int64_t)POLY_WHAMMY_FFT_SIZE) & POLY_WHAMMY_IN_RING_MASK;
		const float *in_ring = sd->in_ring;

		/* 1a. Rising half-Hann [0..767] */
		{
			const float *rise = sd->ana_rise;
			uint32_t first = POLY_WHAMMY_IN_RING_SIZE - ridx;
			if (first > POLY_WHAMMY_ANA_RISE_LEN) first = POLY_WHAMMY_ANA_RISE_LEN;
			for (n = 0U; n < first; n++)
			{
				fft_time[n] = in_ring[ridx + n] * rise[n];
			}
			for (; n < POLY_WHAMMY_ANA_RISE_LEN; n++)
			{
				fft_time[n] = in_ring[n - first] * rise[n];
			}
			ridx = (ridx + POLY_WHAMMY_ANA_RISE_LEN) & POLY_WHAMMY_IN_RING_MASK;
		}

		/* 1b. Flat unity plateau [768..1919] -> 1152 floats via burst memcpy */
		{
			const uint32_t plat_len = POLY_WHAMMY_ANA_FALL_START - POLY_WHAMMY_ANA_RISE_LEN;
			uint32_t first = POLY_WHAMMY_IN_RING_SIZE - ridx;
			if (first > plat_len) first = plat_len;
			memcpy(&fft_time[POLY_WHAMMY_ANA_RISE_LEN], &in_ring[ridx], first * sizeof(float));
			if (first < plat_len)
			{
				memcpy(&fft_time[POLY_WHAMMY_ANA_RISE_LEN + first], &in_ring[0],
				       (plat_len - first) * sizeof(float));
			}
			ridx = (ridx + plat_len) & POLY_WHAMMY_IN_RING_MASK;
		}

		/* 1c. Falling half-Hann [1920..2047] */
		{
			const float *fall = sd->ana_fall;
			float *dst = &fft_time[POLY_WHAMMY_ANA_FALL_START];
			uint32_t first = POLY_WHAMMY_IN_RING_SIZE - ridx;
			if (first > POLY_WHAMMY_ANA_FALL_LEN) first = POLY_WHAMMY_ANA_FALL_LEN;
			for (n = 0U; n < first; n++)
			{
				dst[n] = in_ring[ridx + n] * fall[n];
			}
			for (; n < POLY_WHAMMY_ANA_FALL_LEN; n++)
			{
				dst[n] = in_ring[n - first] * fall[n];
			}
		}
	}

	/* 2. Forward 2048-pt Real FFT: 1024-pt CFFT + unpack execute 100% in DTCM! */
#ifdef POLY_WHAMMY_HOST_TEST
	host_rfft_fwd(fft_time, fft_freq);
#else
	arm_rfft_fast_f32(&st->rfft, fft_time, fft_freq, 0);
#endif

	/* 3. Magnitudes + Spectral Flux + Persist current analysis spectrum to double-buffer */
	cur_ana[0] = fft_freq[0];
	cur_ana[1] = fft_freq[1];
	cur_mag[0] = fabsf(fft_freq[0]);
	cur_mag[POLY_WHAMMY_HALF_FFT] = fabsf(fft_freq[1]);

	for (k = 1U; k < 24U; k++)
	{
		float re = fft_freq[2U * k];
		float im = fft_freq[2U * k + 1U];
		float m2 = re * re + im * im;
		float m = pw_sqrtf(m2);
		cur_ana[2U * k]      = re;
		cur_ana[2U * k + 1U] = im;
		cur_mag[k] = m;
		if (m > max_mag) max_mag = m;
		frame_energy += m2;
		mag_sum += m;
	}
	for (; k < POLY_WHAMMY_HALF_FFT; k++)
	{
		float re = fft_freq[2U * k];
		float im = fft_freq[2U * k + 1U];
		float m2 = re * re + im * im;
		float m = pw_sqrtf(m2);
		float diff = m - cur_mag[k];
		cur_ana[2U * k]      = re;
		cur_ana[2U * k + 1U] = im;
		cur_mag[k] = m;
		if (m > max_mag) max_mag = m;
		frame_energy += m2;
		mag_sum += m;
		if (diff > 0.0f)
		{
			flux_sum += diff;
		}
	}

	if (!st->pv_primed)
	{
		is_transient = 1U;
		st->pv_primed = 1U;
	}
	else if (st->transient_cooldown > 0U)
	{
		st->transient_cooldown--;
	}
	else if ((frame_energy > 1.0e-5f) &&
	         (frame_energy > st->prev_frame_energy * 2.6f) &&
	         (flux_sum > 0.36f * (mag_sum + 1.0e-7f)))
	{
		is_transient = 1U;
		st->transient_cooldown = 4U; /* ~12 ms refractory window */
	}
	st->prev_frame_energy = frame_energy;

	/* Flip double-buffer pointer (zero memcpy of prev_ana or prev_mag!) */
	st->ana_slot          = cur_slot;
	st->pend_ana_end      = ana_end_idx;
	st->pend_ratio        = ratio;
	st->pend_max_mag      = max_mag;
	st->pend_is_transient = is_transient;
	st->hop_stage         = 1U;
}

static void poly_whammy_pv_stage1(PolyWhammyState_t *st, float ratio_now)
{
	PolyWhammySdram_t *sd = st->sdram;
#ifdef POLY_WHAMMY_HOST_TEST
	float * const fft_time = sd->fft_time;
	float * const fft_freq = sd->fft_freq;
#else
	float * const fft_time = g_pw_dtcm_time;
	float * const fft_freq = g_pw_dtcm_freq;
#endif
	const uint8_t cur_ana_slot  = st->ana_slot;
	const uint8_t prev_ana_slot = (uint8_t)(cur_ana_slot ^ 1U);

	const float * const cur_ana  = sd->ana_buf[cur_ana_slot];
	const float * const prev_ana = sd->ana_buf[prev_ana_slot];
	float * const cur_syn        = sd->syn_buf;
	const float * const mag      = sd->mag_buf;

	const int64_t ana_end_idx = st->pend_ana_end;
	/* Trapezoidal average of Stage-0 and Stage-1 ratios matches exact 2-block resampler drain */
	const float ratio = 0.5f * (st->pend_ratio + ratio_now);
	const uint8_t is_transient = st->pend_is_transient;
	int32_t ha_int = (int32_t)(ana_end_idx - st->prev_ana_idx);
	int64_t syn_idx;
	int32_t hs_int;
	uint32_t k, n;
	uint32_t num_peaks = 0U;

	st->hop_stage = 0U;

	if (ha_int < 1)
	{
		ha_int = 1;
	}

	/* Advance synthesis position by exact Ha_int * ratio so stretch factor == ratio exactly */
	pw_pos_add(&st->syn_pos_i, &st->syn_pos_f, (float)ha_int * ratio);
	syn_idx = st->syn_pos_i + ((st->syn_pos_f >= 0.5f) ? 1 : 0);
	hs_int = (int32_t)(syn_idx - st->prev_syn_idx);
	if (hs_int < 1)
	{
		hs_int = 1;
		syn_idx = st->prev_syn_idx + 1;
		st->syn_pos_i = syn_idx;
		st->syn_pos_f = 0.0f;
	}

	/* 4. Zero-Phase Brickwall Cutoff + Peak-Only Scaled Identity Phase Locking.
	 *    Writes simultaneously to DTCM fft_freq (for zero-wait IFFT) and cur_syn (for next hop).
	 *    ZERO separate memcpy of prev_ana, prev_syn, or prev_mag! */
	{
		uint32_t k_cut = POLY_WHAMMY_HALF_FFT;
		uint32_t k_taper_start = POLY_WHAMMY_HALF_FFT;
		if (ratio > 1.01f)
		{
			uint32_t cut = (uint32_t)((float)POLY_WHAMMY_HALF_FFT / ratio);
			if (cut < POLY_WHAMMY_HALF_FFT)
			{
				k_cut = cut;
				k_taper_start = (k_cut > 16U) ? (k_cut - 16U) : 1U;
			}
		}

		fft_freq[0] = cur_ana[0];

		if (ratio > 1.01f)
		{
			fft_freq[1] = 0.0f;
		}
		else
		{
			fft_freq[1] = cur_ana[1];
		}

		if (is_transient || (fabsf(ratio - 1.0f) < 1.0e-4f))
		{
			/* Exact phase lock on pick attacks and exact unison (zero atan2f/sincosf!) */
			uint32_t flat_end = (k_taper_start < k_cut) ? (k_taper_start + 1U) : k_cut;
			for (k = 1U; k < flat_end; k++)
			{
				float re = cur_ana[2U * k];
				float im = cur_ana[2U * k + 1U];
				fft_freq[2U * k]      = re;
				fft_freq[2U * k + 1U] = im;
				cur_syn[2U * k]       = re;
				cur_syn[2U * k + 1U]  = im;
			}
			for (; k < k_cut; k++)
			{
				float t = (float)(k - k_taper_start) * (1.0f / 16.0f);
				float g = 1.0f - t * t * (3.0f - 2.0f * t);
				float re = cur_ana[2U * k] * g;
				float im = cur_ana[2U * k + 1U] * g;
				fft_freq[2U * k]      = re;
				fft_freq[2U * k + 1U] = im;
				cur_syn[2U * k]       = re;
				cur_syn[2U * k + 1U]  = im;
			}
			for (; k < POLY_WHAMMY_HALF_FFT; k++)
			{
				fft_freq[2U * k]      = 0.0f;
				fft_freq[2U * k + 1U] = 0.0f;
			}
		}
		else
		{
			const float bin_to_rad = TWO_PI_F / (float)POLY_WHAMMY_FFT_SIZE;
			const float f_ha = (float)ha_int;
			const float f_hs = (float)hs_int;
			const float inv_ha = 1.0f / f_ha;
			float peak_thresh = st->pend_max_mag * 1.0e-3f;
			uint16_t * const peaks = sd->peaks;
			float * const peak_cr = sd->peak_cr;
			float * const peak_sr = sd->peak_sr;

			if (peak_thresh < 1.0e-5f)
			{
				peak_thresh = 1.0e-5f;
			}

			/* 4a. Find real spectral peaks below k_cut (dynamic -60 dB noise gate) */
			for (k = 1U; k < k_cut; k++)
			{
				float mk = mag[k];
				if ((mk > peak_thresh) && (mk > mag[k - 1U]) && (mk >= mag[k + 1U]))
				{
					if (num_peaks < POLY_WHAMMY_MAX_PEAKS)
					{
						peaks[num_peaks++] = (uint16_t)k;
					}
				}
			}

			/* 4b. Compute phase advance & ONE rotation phasor (cr, sr) per spectral peak */
			for (uint32_t p_idx = 0U; p_idx < num_peaks; p_idx++)
			{
				uint32_t p = peaks[p_idx];
				uint32_t p2 = 2U * p;
				float ph_ana = pw_fast_atan2f(cur_ana[p2 + 1U], cur_ana[p2]);
				float ph_prev_ana = pw_fast_atan2f(prev_ana[p2 + 1U], prev_ana[p2]);
				/* All peak rotations are computed before any interior bin is written. */
				float ps_re = p < st->syn_cut ? cur_syn[p2] : 0.0f;
				float ps_im = p < st->syn_cut ? cur_syn[p2 + 1U] : 0.0f;
				float ph_prev_syn = ((ps_re * ps_re + ps_im * ps_im) > 1.0e-18f)
				                    ? pw_fast_atan2f(ps_im, ps_re)
				                    : ph_prev_ana;
				float omega_p = bin_to_rad * (float)p;
				float dp = pw_wrap_pi_fast(ph_ana - ph_prev_ana - omega_p * f_ha);
				float inst_w = omega_p + dp * inv_ha;
				float ph_syn = pw_wrap_pi_fast(ph_prev_syn + inst_w * f_hs);
				pw_fast_sincosf(ph_syn - ph_ana, &peak_sr[p_idx], &peak_cr[p_idx]);
			}

			/* 4c. Valley-split Scaled Identity Phase Locking via 4-FLOP complex rotation */
			if (num_peaks > 0U)
			{
				uint32_t p_idx = 0U;
				uint32_t cur_p = peaks[0];
				float cur_cr = peak_cr[0];
				float cur_sr = peak_sr[0];
				uint32_t next_bound = k_cut;

				if (num_peaks > 1U)
				{
					uint32_t v_bin = cur_p;
					float v_mag = mag[cur_p];
					for (uint32_t b = cur_p + 1U; b < peaks[1]; b++)
					{
						if (mag[b] <= v_mag)
						{
							v_mag = mag[b];
							v_bin = b;
						}
					}
					next_bound = v_bin;
				}

				/* Flat passband [1 .. k_taper_start]: pure 4-FLOP complex rotation */
				uint32_t flat_end = (k_taper_start < k_cut) ? (k_taper_start + 1U) : k_cut;
				for (k = 1U; k < flat_end; k++)
				{
					while ((p_idx + 1U < num_peaks) && (k > next_bound))
					{
						p_idx++;
						cur_p = peaks[p_idx];
						cur_cr = peak_cr[p_idx];
						cur_sr = peak_sr[p_idx];
						if (p_idx + 1U < num_peaks)
						{
							uint32_t nxt_p = peaks[p_idx + 1U];
							uint32_t v_bin = cur_p;
							float v_mag = mag[cur_p];
							for (uint32_t b = cur_p + 1U; b < nxt_p; b++)
							{
								if (mag[b] <= v_mag)
								{
									v_mag = mag[b];
									v_bin = b;
								}
							}
							next_bound = v_bin;
						}
						else
						{
							next_bound = k_cut;
						}
					}
					{
						float re = cur_ana[2U * k];
						float im = cur_ana[2U * k + 1U];
						float ore = re * cur_cr - im * cur_sr;
						float oim = re * cur_sr + im * cur_cr;
						fft_freq[2U * k]      = ore;
						fft_freq[2U * k + 1U] = oim;
						cur_syn[2U * k]       = ore;
						cur_syn[2U * k + 1U]  = oim;
					}
				}

				/* Smooth 16-bin anti-aliasing rolloff [flat_end .. k_cut - 1] */
				for (; k < k_cut; k++)
				{
					while ((p_idx + 1U < num_peaks) && (k > next_bound))
					{
						p_idx++;
						cur_p = peaks[p_idx];
						cur_cr = peak_cr[p_idx];
						cur_sr = peak_sr[p_idx];
						if (p_idx + 1U < num_peaks)
						{
							uint32_t nxt_p = peaks[p_idx + 1U];
							uint32_t v_bin = cur_p;
							float v_mag = mag[cur_p];
							for (uint32_t b = cur_p + 1U; b < nxt_p; b++)
							{
								if (mag[b] <= v_mag)
								{
									v_mag = mag[b];
									v_bin = b;
								}
							}
							next_bound = v_bin;
						}
						else
						{
							next_bound = k_cut;
						}
					}
					{
						float t = (float)(k - k_taper_start) * (1.0f / 16.0f);
						float g = 1.0f - t * t * (3.0f - 2.0f * t);
						float re = cur_ana[2U * k];
						float im = cur_ana[2U * k + 1U];
						float ore = (re * cur_cr - im * cur_sr) * g;
						float oim = (re * cur_sr + im * cur_cr) * g;
						fft_freq[2U * k]      = ore;
						fft_freq[2U * k + 1U] = oim;
						cur_syn[2U * k]       = ore;
						cur_syn[2U * k + 1U]  = oim;
					}
				}
			}
			else
			{
				/* No phase history survives a silent frame. */
				k_cut = 1U;
			}

			/* Brickwall zero above k_cut */
			for (k = k_cut; k < POLY_WHAMMY_HALF_FFT; k++)
			{
				fft_freq[2U * k]      = 0.0f;
				fft_freq[2U * k + 1U] = 0.0f;
			}
		}
		st->syn_cut = (uint16_t)k_cut;
	}

	/* 5. Inverse 2048-pt Real FFT: merge + 1024-pt CFFT execute 100% in DTCM! */
#ifdef POLY_WHAMMY_HOST_TEST
	host_rfft_inv(fft_freq, fft_time);
#else
	arm_rfft_fast_f32(&st->rfft, fft_freq, fft_time, 1);
#endif

	/* 6. Low-Latency Matched Overlap-Add of the Newest 256 Samples [1792..2047]
	 *    n = 0..127 sits on the flat unity plateau (ana_win == 1.0);
	 *    n = 128..255 sits on the 128-sample falling taper (ana_fall[n - 128]). */
	{
		uint32_t widx = (uint32_t)syn_idx & POLY_WHAMMY_OLA_MASK;
		const float *syn_src = &fft_time[POLY_WHAMMY_SYN_OFFSET];
		const float *syn_win = sd->syn_win;
		const float *ana_fall = sd->ana_fall;
		float *ola_acc = sd->ola_acc;
		float *ola_norm = sd->ola_norm;

		for (n = 0U; n < 128U; n++)
		{
			float sw = syn_win[n];
			ola_acc[widx]  += syn_src[n] * sw;
			ola_norm[widx] += sw;
			widx = (widx + 1U) & POLY_WHAMMY_OLA_MASK;
		}
		for (n = 128U; n < POLY_WHAMMY_SYN_WIN_SIZE; n++)
		{
			float sw = syn_win[n];
			ola_acc[widx]  += syn_src[n] * sw;
			ola_norm[widx] += ana_fall[n - 128U] * sw;
			widx = (widx + 1U) & POLY_WHAMMY_OLA_MASK;
		}
	}

	/* 7. Finalize all OLA samples strictly before syn_idx (will never be written again) */
	{
		float *ola_acc = sd->ola_acc;
		float *ola_norm = sd->ola_norm;
		float *str_ring = sd->str_ring;
		uint32_t count = (syn_idx > st->ola_finalized) ? (uint32_t)(syn_idx - st->ola_finalized) : 0U;
		uint32_t oidx = (uint32_t)st->ola_finalized & POLY_WHAMMY_OLA_MASK;
		uint32_t sidx = (uint32_t)st->str_written & POLY_WHAMMY_STR_RING_MASK;

		for (n = 0U; n < count; n++)
		{
			float norm = ola_norm[oidx];
			str_ring[sidx] = (norm > 1.0e-5f) ? (ola_acc[oidx] / norm) : 0.0f;
			ola_acc[oidx]  = 0.0f;
			ola_norm[oidx] = 0.0f;
			oidx = (oidx + 1U) & POLY_WHAMMY_OLA_MASK;
			sidx = (sidx + 1U) & POLY_WHAMMY_STR_RING_MASK;
		}
		st->ola_finalized += (int64_t)count;
		st->str_written   += (int64_t)count;
	}

	st->prev_ana_idx = ana_end_idx;
	st->prev_syn_idx = syn_idx;
}

/* ============================================================================
 * Audio Block Processing (64 stereo frames = 128 interleaved floats @ 44.1 kHz)
 * ============================================================================ */

void poly_whammy_process(void *state, float *data, uint16_t frame_size,
                         volatile uint16_t *knob, uint8_t *bypass_type,
                         uint8_t *module_switch, uint16_t *tap_tempo,
                         uint16_t *ext_param)
{
	PolyWhammyState_t *st = (PolyWhammyState_t *)state;
	PolyWhammySdram_t *sd;
	uint8_t enabled = module_switch ? (*module_switch != 0U) : 1U;
	float pos_tgt, toe_st, heel_st, detune_st, cur_st, ratio_tgt, dive_gain_tgt;
	float mix_tgt, tone_alpha, level_tgt;
	uint8_t is_dive;
	uint16_t n;

	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;

	if (!st || !st->sdram || !data || !knob)
	{
		return;
	}
	sd = st->sdram;

	if (!enabled)
	{
		return;
	}

	/* Decode knobs (pure single-precision float, zero libm powf) */
	pos_tgt   = pw_clampf((float)knob[0] * (1.0f / 255.0f), 0.0f, 1.0f);
	is_dive   = (knob[1] >= POLY_WHAMMY_SHIFT_DIVE) ? 1U : 0U;
	toe_st    = is_dive ? -48.0f : ((float)knob[1] - (float)POLY_WHAMMY_SHIFT_ZERO);
	heel_st   = is_dive ? 0.0f   : ((float)knob[2] - (float)POLY_WHAMMY_SHIFT_ZERO);
	detune_st = ((float)knob[3] * (1.0f / 255.0f)) - 0.5f; /* -0.5 .. +0.5 semitones */
	mix_tgt   = pw_clampf((float)knob[4] * (1.0f / 255.0f), 0.0f, 1.0f);
	tone_alpha = 0.14f + 0.84f * pw_clampf((float)knob[5] * (1.0f / 255.0f), 0.0f, 1.0f);
	{
		float level_db = ((float)knob[6] * (24.0f / 255.0f)) - 12.0f;
		level_tgt = pw_fast_exp2f(level_db * 0.166096405f); /* 10^(dB/20) */
	}

	/* Fast, zipper-free Whammy pedal smoothing */
	st->pos_sm += 0.25f * (pos_tgt - st->pos_sm);
	cur_st = heel_st + (toe_st - heel_st) * st->pos_sm + detune_st;
	cur_st = pw_clampf(cur_st, -48.0f, 24.0f);
	ratio_tgt = pw_fast_exp2f(cur_st * (1.0f / 12.0f));
	dive_gain_tgt = 1.0f;
	if (is_dive && (st->pos_sm > 0.94f))
	{
		float fade = (1.0f - st->pos_sm) * (1.0f / 0.06f);
		dive_gain_tgt = pw_clampf(fade * fade, 0.0f, 1.0f);
	}

	/* 1. Push incoming mono-summed 44.1 kHz audio through 15-tap Half-Band 2x decimator
	 *    into 22.05 kHz circular analysis buffer (64 stereo -> 32 decimated samples). */
	{
		float *in_ring = sd->in_ring;
		float *dh = st->dec_hist;
		uint32_t dwi = st->dec_widx;
		uint32_t widx = (uint32_t)st->in_written & POLY_WHAMMY_IN_RING_MASK;
		uint32_t dec_count = 0U;

		for (n = 0U; n + 3U < frame_size; n += 4U)
		{
			float x0 = 0.5f * (data[n]      + data[n + 1U]);
			float x1 = 0.5f * (data[n + 2U] + data[n + 3U]);
			uint32_t c;
			float y;

			dh[dwi] = x0;
			dwi = (dwi + 1U) & POLY_WHAMMY_DEC_HIST_MASK;
			dh[dwi] = x1;
			dwi = (dwi + 1U) & POLY_WHAMMY_DEC_HIST_MASK;

			/* Center sample is 7 samples behind latest pushed sample (dwi - 8) */
			c = (dwi - 8U) & POLY_WHAMMY_DEC_HIST_MASK;
			y = 0.5f * dh[c]
			  + PW_HB_H1 * (dh[(c - 1U) & POLY_WHAMMY_DEC_HIST_MASK] + dh[(c + 1U) & POLY_WHAMMY_DEC_HIST_MASK])
			  + PW_HB_H3 * (dh[(c - 3U) & POLY_WHAMMY_DEC_HIST_MASK] + dh[(c + 3U) & POLY_WHAMMY_DEC_HIST_MASK])
			  + PW_HB_H5 * (dh[(c - 5U) & POLY_WHAMMY_DEC_HIST_MASK] + dh[(c + 5U) & POLY_WHAMMY_DEC_HIST_MASK])
			  + PW_HB_H7 * (dh[(c - 7U) & POLY_WHAMMY_DEC_HIST_MASK] + dh[(c + 7U) & POLY_WHAMMY_DEC_HIST_MASK]);

			in_ring[widx] = y;
			widx = (widx + 1U) & POLY_WHAMMY_IN_RING_MASK;
			dec_count++;
		}
		st->dec_widx = (uint8_t)dwi;
		st->in_written += (int64_t)dec_count;
	}

	/* 2. 2-Stage Pipelined PV Hop Scheduler (in 22.05 kHz samples; 32 arrive per block):
	 *    - For r <= 2.0 (-48..+12 st): ha_step = 64 (2 blocks), so Stage 0 runs on block 2k
	 *      and Stage 1 runs on block 2k+1 (50–93.75% Hann COLA).
	 *    - For 2.0 < r <= 4.0 (+13..+24 st): ha_step = 128/r (64 down to 32 -> Hs=128 exact
	 *      50% Hann COLA), strictly at most 1 hop/block. */
	st->ratio_sm += 0.35f * (ratio_tgt - st->ratio_sm);
	{
		float r = pw_clampf(st->ratio_sm, 0.0625f, 4.0f);
		float ha_step = (r > 2.0f) ? (128.0f / r) : 64.0f;
		float lead;
		if (ha_step < 32.0f)
		{
			ha_step = 32.0f;
		}

		if (st->hop_stage == 1U)
		{
			poly_whammy_pv_stage1(st, r);
		}

		lead = (float)(int32_t)(st->in_written - st->ana_pos_i) - st->ana_pos_f;
		if (lead >= ha_step)
		{
			pw_pos_add(&st->ana_pos_i, &st->ana_pos_f, ha_step);
			if ((float)(int32_t)(st->in_written - st->ana_pos_i) - st->ana_pos_f >= ha_step)
			{
				st->ana_pos_i = st->in_written;
				st->ana_pos_f = 0.0f;
			}
			poly_whammy_pv_stage0(st, st->ana_pos_i + ((st->ana_pos_f >= 0.5f) ? 1 : 0), r);
			if (ha_step < 63.5f)
			{
				poly_whammy_pv_stage1(st, r);
			}
		}
	}

	/* 3. Pure Single-Precision Cubic-Hermite Resampler (22.05 kHz -> 44.1 kHz at step 0.5*r)
	 *    with Low-Latency FIFO Stabilization + 9.8 kHz Anti-Imaging Butterworth LPF. */
	{
		float r_cur = pw_clampf(st->ratio_sm, 0.0625f, 4.0f);
		float target_fill = (r_cur <= 1.0f)
		                    ? 80.0f
		                    : ((r_cur <= 2.0f)
		                       ? (80.0f + 80.0f * (r_cur - 1.0f))
		                       : (160.0f + 32.0f * (r_cur - 2.0f)));
		float avail = (float)(int32_t)(st->str_written - st->resamp_pos_i) - st->resamp_pos_f;
		float trim, step;
		const float *str_ring = sd->str_ring;

		/* Hard safety guard against runaway on extreme jumps */
		if (avail > 416.0f)
		{
			int32_t tf_i = (int32_t)target_fill;
			st->resamp_pos_i = st->str_written - (int64_t)tf_i;
			st->resamp_pos_f = 0.0f;
			avail = target_fill;
		}
		else if (avail < 4.0f)
		{
			if (st->str_written > 16)
			{
				st->resamp_pos_i = st->str_written - 16;
				st->resamp_pos_f = 0.0f;
				avail = 16.0f;
			}
		}

		/* Gentle proportional FIFO lock (< 0.2% max transient trim, 0 steady-state pitch error) */
		trim = 1.0f + pw_clampf((avail - target_fill) * 1.0e-4f, -0.002f, 0.002f);
		step = 0.5f * st->ratio_sm * trim;

		for (n = 0U; n < frame_size; n += 2U)
		{
			float dry_l = data[n];
			float dry_r = data[n + 1U];
			float wet = 0.0f;

			st->mix_sm       += 0.005f * (mix_tgt - st->mix_sm);
			st->level_sm     += 0.005f * (level_tgt - st->level_sm);
			st->dive_gain_sm += 0.004f * (dive_gain_tgt - st->dive_gain_sm);

			if ((st->resamp_pos_i >= 2) && (st->resamp_pos_i + 2 < st->str_written))
			{
				uint32_t i0 = (uint32_t)st->resamp_pos_i & POLY_WHAMMY_STR_RING_MASK;
				float t = st->resamp_pos_f;
				float ym1 = str_ring[(i0 - 1U) & POLY_WHAMMY_STR_RING_MASK];
				float y0  = str_ring[i0];
				float y1  = str_ring[(i0 + 1U) & POLY_WHAMMY_STR_RING_MASK];
				float y2  = str_ring[(i0 + 2U) & POLY_WHAMMY_STR_RING_MASK];

				/* 4-point Catmull-Rom Cubic Hermite interpolation */
				float c0 = y0;
				float c1 = 0.5f * (y1 - ym1);
				float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
				float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
				wet = ((c3 * t + c2) * t + c1) * t + c0;

				pw_pos_add(&st->resamp_pos_i, &st->resamp_pos_f, step);
			}

			/* 2-pole 9.8 kHz Butterworth anti-imaging LPF (DF-II Transposed) */
			{
				float y = PW_AI_B0 * wet + st->ai_z1;
				st->ai_z1 = PW_AI_B1 * wet - PW_AI_A1 * y + st->ai_z2;
				st->ai_z2 = PW_AI_B2 * wet - PW_AI_A2 * y;
				if (fabsf(st->ai_z1) < 1.0e-20f) st->ai_z1 = 0.0f;
				if (fabsf(st->ai_z2) < 1.0e-20f) st->ai_z2 = 0.0f;
				wet = y;
			}

			/* Wet DC blocker + smooth Tone LPF + Dive Bomb fade */
			{
				float hp = 0.996f * (st->dc_y1 + wet - st->dc_x1);
				st->dc_x1 = wet;
				st->dc_y1 = (fabsf(hp) < 1.0e-20f) ? 0.0f : hp;

				st->tone_lp += tone_alpha * (st->dc_y1 - st->tone_lp);
				if (fabsf(st->tone_lp) < 1.0e-20f) st->tone_lp = 0.0f;
				wet = st->tone_lp * st->dive_gain_sm;
			}

			/* Blend dry + wet and apply output Level trim */
			{
				float dry_g = 1.0f - st->mix_sm;
				float wet_g = st->mix_sm;
				data[n]      = (dry_l * dry_g + wet * wet_g) * st->level_sm;
				data[n + 1U] = (dry_r * dry_g + wet * wet_g) * st->level_sm;
			}
		}
	}
}

/* ============================================================================
 * MainDSP Slot Wrappers (zero extra FIRMWARE_RAM: reuses each slot's DTCM/SDRAM)
 * ============================================================================ */

#ifndef POLY_WHAMMY_HOST_TEST
#include "config.h"

extern uint8_t FX1_Memory[];
extern uint8_t FX1_SDRAM_Memory[];
extern uint8_t FX2_DRV_Memory[];
extern uint8_t FX2_DRV_SDRAM_Memory[];
extern uint8_t FX3_MOD_Memory[];

static MP1000_SECTION_INIT(PolyWhammySdram_t g_poly_whammy_fx3_sdram, "FX3_MOD_MEMORY_SDRAM");

_Static_assert(sizeof(PolyWhammyState_t) <= (9U * 1024U), "PolyWhammyState_t exceeds 9 KB slot DTCM");
_Static_assert(sizeof(PolyWhammySdram_t) <= (128U * 1024U), "PolyWhammySdram_t exceeds 128 KB FX3 SDRAM");

void poly_whammy_fx1_algor_init(volatile uint16_t *knob, uint16_t *tap_tempo)
{
	poly_whammy_init((void *)FX1_Memory, (void *)FX1_SDRAM_Memory,
	                 sizeof(PolyWhammySdram_t), knob, tap_tempo);
}

void poly_whammy_fx1_algor_process(float *data, uint16_t frame_size,
                                   volatile uint16_t *knob, uint8_t *bypass_type,
                                   uint8_t *module_switch, uint16_t *tap_tempo,
                                   uint16_t *ext_param)
{
	poly_whammy_process((void *)FX1_Memory, data, frame_size,
	                    knob, bypass_type, module_switch, tap_tempo, ext_param);
}

void poly_whammy_fx2_algor_init(volatile uint16_t *knob, uint16_t *tap_tempo)
{
	poly_whammy_init((void *)FX2_DRV_Memory, (void *)FX2_DRV_SDRAM_Memory,
	                 sizeof(PolyWhammySdram_t), knob, tap_tempo);
}

void poly_whammy_fx2_algor_process(float *data, uint16_t frame_size,
                                   volatile uint16_t *knob, uint8_t *bypass_type,
                                   uint8_t *module_switch, uint16_t *tap_tempo,
                                   uint16_t *ext_param)
{
	poly_whammy_process((void *)FX2_DRV_Memory, data, frame_size,
	                    knob, bypass_type, module_switch, tap_tempo, ext_param);
}

void poly_whammy_fx3_algor_init(volatile uint16_t *knob, uint16_t *tap_tempo)
{
	poly_whammy_init((void *)FX3_MOD_Memory, (void *)&g_poly_whammy_fx3_sdram,
	                 sizeof(PolyWhammySdram_t), knob, tap_tempo);
}

void poly_whammy_fx3_algor_process(float *data, uint16_t frame_size,
                                   volatile uint16_t *knob, uint8_t *bypass_type,
                                   uint8_t *module_switch, uint16_t *tap_tempo,
                                   uint16_t *ext_param)
{
	poly_whammy_process((void *)FX3_MOD_Memory, data, frame_size,
	                    knob, bypass_type, module_switch, tap_tempo, ext_param);
}

#endif /* POLY_WHAMMY_HOST_TEST */
