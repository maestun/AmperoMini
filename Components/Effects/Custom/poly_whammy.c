/*
 * Poly Whammy — High-Quality, Low-Latency Polyphonic Pitch Shifter & Whammy / Dive Bomb.
 *
 * DSP Highlights (Cortex-M7 optimized — ~17–20% peak DSP for -48..+12 st, ~30–35% at +24 st):
 *   1. Asymmetric low-latency 4096-pt Tukey-Hann analysis window (10.77 Hz/bin chord resolution)
 *      paired with 512-pt Hann synthesis window on the newest 512 samples (~14–16 ms latency).
 *   2. 2-Stage Pipelined PV Hop: for all shifts -48..+12 st (ha_step = 128 = 2 audio blocks),
 *      Stage 0 (Window + Forward 4096-pt FFT + Magnitudes) runs on block 2k and Stage 1
 *      (Peak Phase Lock + Complex Rotation + Inverse 4096-pt FFT + OLA) runs on block 2k+1,
 *      halving peak single-block DSP load. For +13..+24 st, strictly <= 1 hop/block runs.
 *   3. Shared 16 KB zero-wait-state DTCM FFT buffer (g_pw_fft_time) on MainDSP so both forward
 *      and inverse 2048-pt complex FFT stages execute in DTCM while twiddles stay hot in D-cache.
 *   4. Peak-only Scaled Identity Phase Locking (Laroche & Dolson) via direct complex phasor
 *      rotation: atan2f/sincosf run ONLY on spectral peaks; non-peak bins rotate in 4 FLOPs.
 *   5. 100% single-precision float + 64-bit integer sample indices (zero soft-float double,
 *      zero libm floor/floorf/powf/cosf/sqrtf in hot paths).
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

/* Shared 16 KB zero-wait-state DTCM time-domain FFT scratch on bare-metal MainDSP.
 * Only live inside Stage 0 (Forward FFT) or Stage 1 (Inverse FFT) — never holds state
 * across blocks, so multiple Poly Whammy instances remain 100% reentrant and isolated. */
#ifndef POLY_WHAMMY_HOST_TEST
static float g_pw_fft_time[POLY_WHAMMY_FFT_SIZE] __attribute__((aligned(8)));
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
 * Host-Test Pure C99 4096-pt Real FFT (matches CMSIS arm_rfft_fast_f32 packed layout)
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
	/* Pack N real samples as N/2 complex samples and unpack real spectrum */
	memcpy(out, in, POLY_WHAMMY_FFT_SIZE * sizeof(float));
	host_cfft_half(out, 0);

	const uint32_t M = POLY_WHAMMY_HALF_FFT;
	float z0r = out[0], z0i = out[1];
	out[0] = z0r + z0i; /* DC */
	out[1] = z0r - z0i; /* Nyquist */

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

static void host_rfft_inv(float *freq, float *out)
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

		/* Z[k] = A + j * W * (X[k] - X*[M-k])/2 */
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
 * Initialization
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
	arm_rfft_fast_init_f32(&st->rfft, POLY_WHAMMY_FFT_SIZE);
#endif

	/* Low-latency asymmetric 4096-pt Tukey-Hann analysis window:
	 *   n = 0..1535:    smooth half-Hann rise (34.8 ms)
	 *   n = 1536..3839: flat unity plateau (52.2 ms) -> razor-sharp 10.77 Hz/bin chord resolution
	 *   n = 3840..4095: short half-Hann fall (5.8 ms) -> ultra-low ~15 ms total latency */
	for (n = 0U; n < POLY_WHAMMY_ANA_RISE_LEN; n++)
	{
		sd->ana_rise[n] = 0.5f * (1.0f - cosf(M_PI_F * (float)n / (float)POLY_WHAMMY_ANA_RISE_LEN));
	}
	for (n = 0U; n < POLY_WHAMMY_ANA_FALL_LEN; n++)
	{
		sd->ana_fall[n] = 0.5f * (1.0f + cosf(M_PI_F * (float)n / (float)POLY_WHAMMY_ANA_FALL_LEN));
	}

	/* 512-pt periodic Hann synthesis window applied to newest 512 samples [3584..4095] */
	for (n = 0U; n < POLY_WHAMMY_SYN_WIN_SIZE; n++)
	{
		sd->syn_win[n] = 0.5f * (1.0f - cosf(TWO_PI_F * (float)n / (float)POLY_WHAMMY_SYN_WIN_SIZE));
	}

	/* Pre-seed input buffer so first analysis frame aligns cleanly at low latency */
	st->in_written    = (int64_t)POLY_WHAMMY_FFT_SIZE;
	st->ana_pos_i     = st->in_written;
	st->ana_pos_f     = 0.0f;
	st->prev_ana_idx  = st->in_written;
	st->syn_pos_i     = 0;
	st->syn_pos_f     = 0.0f;
	st->prev_syn_idx  = 0;
	st->ola_finalized = 0;
	st->str_written   = 160;   /* Pre-seed 160 zero samples (~3.6 ms) for low latency + no underrun */
	st->resamp_pos_i  = 2;
	st->resamp_pos_f  = 0.0f;

	st->pos_sm        = knob ? pw_clampf((float)knob[0] * (1.0f / 255.0f), 0.0f, 1.0f) : 1.0f;
	st->ratio_sm      = 1.0f;
	st->dive_gain_sm  = 1.0f;
	st->mix_sm        = knob ? pw_clampf((float)knob[4] * (1.0f / 255.0f), 0.0f, 1.0f) : 1.0f;
	st->level_sm      = 1.0f;
}

/* ============================================================================
 * 2-Stage Pipelined Phase-Locked Phase Vocoder Hop
 *   Stage 0: Window + Forward 4096-pt FFT (DTCM) + Magnitudes & Flux
 *   Stage 1: Peak Phase-Lock + Complex Rotation + Inverse 4096-pt FFT (DTCM) + OLA
 * ============================================================================ */

static void poly_whammy_pv_stage0(PolyWhammyState_t *st, int64_t ana_end_idx, float ratio)
{
	PolyWhammySdram_t *sd = st->sdram;
#ifdef POLY_WHAMMY_HOST_TEST
	float * const fft_time = sd->fft_time;
#else
	float * const fft_time = g_pw_fft_time;
#endif
	float * const fft_freq = sd->fft_freq;
	float * const mag = sd->mag;
	const float * const prev_mag = sd->prev_mag;
	uint32_t k, n;
	uint8_t is_transient = 0U;
	float frame_energy = 0.0f;
	float flux_sum = 0.0f;
	float mag_sum = 0.0f;

	/* 1. Extract windowed 4096-pt analysis frame into zero-wait-state fft_time
	 *    (contiguous wrap-split copies -> zero per-sample 64-bit modulo!) */
	{
		uint32_t ridx = (uint32_t)(ana_end_idx - (int64_t)POLY_WHAMMY_FFT_SIZE) & POLY_WHAMMY_IN_RING_MASK;
		const float *in_ring = sd->in_ring;

		/* 1a. Rising half-Hann [0..1535] */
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

		/* 1b. Flat unity plateau [1536..3839] -> 2304 floats via fast burst memcpy */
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

		/* 1c. Falling half-Hann [3840..4095] */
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

	/* 2. Forward 4096-pt Real FFT (2048-pt CFFT runs in-place in DTCM fft_time!) */
#ifdef POLY_WHAMMY_HOST_TEST
	host_rfft_fwd(fft_time, fft_freq);
#else
	arm_rfft_fast_f32(&st->rfft, fft_time, fft_freq, 0);
#endif

	/* 3. Magnitudes + Spectral Flux Transient Detection (ZERO atan2f here!) */
	mag[0] = fabsf(fft_freq[0]);
	mag[POLY_WHAMMY_HALF_FFT] = fabsf(fft_freq[1]);

	for (k = 1U; k < 24U; k++)
	{
		float re = fft_freq[2U * k];
		float im = fft_freq[2U * k + 1U];
		float m2 = re * re + im * im;
		float m = pw_sqrtf(m2);
		mag[k] = m;
		frame_energy += m2;
		mag_sum += m;
	}
	for (; k < POLY_WHAMMY_HALF_FFT; k++)
	{
		float re = fft_freq[2U * k];
		float im = fft_freq[2U * k + 1U];
		float m2 = re * re + im * im;
		float m = pw_sqrtf(m2);
		float diff = m - prev_mag[k];
		mag[k] = m;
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

	st->pend_ana_end      = ana_end_idx;
	st->pend_ratio        = ratio;
	st->pend_is_transient = is_transient;
	st->hop_stage         = 1U;
}

static void poly_whammy_pv_stage1(PolyWhammyState_t *st, float ratio_now)
{
	PolyWhammySdram_t *sd = st->sdram;
#ifdef POLY_WHAMMY_HOST_TEST
	float * const fft_time = sd->fft_time;
#else
	float * const fft_time = g_pw_fft_time;
#endif
	float * const fft_freq = sd->fft_freq;
	const float * const mag = sd->mag;
	float * const prev_mag = sd->prev_mag;
	float * const prev_ana = sd->prev_ana_freq;
	float * const prev_syn = sd->prev_syn_freq;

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

	/* 4. Zero-Phase Brickwall Cutoff + Peak-Only Scaled Identity Phase Locking (Complex Rotation) */
	{
		uint32_t k_cut = POLY_WHAMMY_HALF_FFT;
		uint32_t k_taper_start = POLY_WHAMMY_HALF_FFT;
		if (ratio > 1.01f)
		{
			uint32_t cut = (uint32_t)((float)POLY_WHAMMY_HALF_FFT / ratio);
			if (cut < POLY_WHAMMY_HALF_FFT)
			{
				k_cut = cut;
				k_taper_start = (k_cut > 24U) ? (k_cut - 24U) : 1U;
			}
			fft_freq[1] = 0.0f; /* Zero Nyquist on pitch-up */
		}

		if (is_transient || (fabsf(ratio - 1.0f) < 1.0e-4f))
		{
			/* Exact phase lock on pick attacks and exact unison (zero atan2f/sincosf!) */
			memcpy(prev_ana, fft_freq, POLY_WHAMMY_FFT_SIZE * sizeof(float));

			if (k_cut < POLY_WHAMMY_HALF_FFT)
			{
				for (k = k_taper_start + 1U; k < k_cut; k++)
				{
					float t = (float)(k - k_taper_start) * (1.0f / 24.0f);
					float g = 1.0f - t * t * (3.0f - 2.0f * t);
					fft_freq[2U * k]      *= g;
					fft_freq[2U * k + 1U] *= g;
				}
				memset(&fft_freq[2U * k_cut], 0,
				       (POLY_WHAMMY_HALF_FFT - k_cut) * 2U * sizeof(float));
			}

			memcpy(prev_syn, fft_freq, POLY_WHAMMY_FFT_SIZE * sizeof(float));
		}
		else
		{
			const float bin_to_rad = TWO_PI_F / (float)POLY_WHAMMY_FFT_SIZE;
			const float f_ha = (float)ha_int;
			const float f_hs = (float)hs_int;
			const float inv_ha = 1.0f / f_ha;
			uint16_t * const peaks = sd->peaks;
			float * const peak_cr = sd->peak_cr;
			float * const peak_sr = sd->peak_sr;

			/* 4a. Find local spectral peaks strictly below anti-aliasing cutoff k_cut */
			for (k = 1U; k < k_cut; k++)
			{
				float mk = mag[k];
				if ((mk > 1.0e-6f) && (mk > mag[k - 1U]) && (mk >= mag[k + 1U]))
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
				float ph_ana = pw_fast_atan2f(fft_freq[p2 + 1U], fft_freq[p2]);
				float ph_prev_ana = pw_fast_atan2f(prev_ana[p2 + 1U], prev_ana[p2]);
				float ps_re = prev_syn[p2];
				float ps_im = prev_syn[p2 + 1U];
				float ph_prev_syn = ((ps_re * ps_re + ps_im * ps_im) > 1.0e-18f)
				                    ? pw_fast_atan2f(ps_im, ps_re)
				                    : ph_prev_ana;
				float omega_p = bin_to_rad * (float)p;
				float dp = pw_wrap_pi_fast(ph_ana - ph_prev_ana - omega_p * f_ha);
				float inst_w = omega_p + dp * inv_ha;
				float ph_syn = pw_wrap_pi_fast(ph_prev_syn + inst_w * f_hs);
				pw_fast_sincosf(ph_syn - ph_ana, &peak_sr[p_idx], &peak_cr[p_idx]);
			}

			/* Snapshot unmodified analysis spectrum for next hop before rotating in-place */
			memcpy(prev_ana, fft_freq, POLY_WHAMMY_FFT_SIZE * sizeof(float));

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
						float re = fft_freq[2U * k];
						float im = fft_freq[2U * k + 1U];
						fft_freq[2U * k]      = re * cur_cr - im * cur_sr;
						fft_freq[2U * k + 1U] = re * cur_sr + im * cur_cr;
					}
				}

				/* Smooth 24-bin anti-aliasing rolloff [flat_end .. k_cut - 1] */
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
						float t = (float)(k - k_taper_start) * (1.0f / 24.0f);
						float g = 1.0f - t * t * (3.0f - 2.0f * t);
						float re = fft_freq[2U * k];
						float im = fft_freq[2U * k + 1U];
						fft_freq[2U * k]      = (re * cur_cr - im * cur_sr) * g;
						fft_freq[2U * k + 1U] = (re * cur_sr + im * cur_cr) * g;
					}
				}
			}

			/* Brickwall zero above k_cut */
			if (k_cut < POLY_WHAMMY_HALF_FFT)
			{
				memset(&fft_freq[2U * k_cut], 0,
				       (POLY_WHAMMY_HALF_FFT - k_cut) * 2U * sizeof(float));
			}

			/* Snapshot synthesized spectrum before IFFT (arm_rfft_fast_f32 mutates input!) */
			memcpy(prev_syn, fft_freq, POLY_WHAMMY_FFT_SIZE * sizeof(float));
		}
	}

	/* Save analysis magnitudes for next hop's transient flux */
	memcpy(prev_mag, mag, POLY_WHAMMY_NUM_BINS * sizeof(float));

	/* 5. Inverse 4096-pt Real FFT (2048-pt CFFT runs in-place in DTCM fft_time!) */
#ifdef POLY_WHAMMY_HOST_TEST
	host_rfft_inv(fft_freq, fft_time);
#else
	arm_rfft_fast_f32(&st->rfft, fft_freq, fft_time, 1);
#endif

	/* 6. Low-Latency Matched Overlap-Add of the Newest 512 Samples [3584..4095]
	 *    n = 0..255 sits on the flat unity plateau (ana_win == 1.0);
	 *    n = 256..511 sits on the 256-sample falling taper (ana_fall[n - 256]). */
	{
		uint32_t widx = (uint32_t)syn_idx & POLY_WHAMMY_OLA_MASK;
		const float *syn_src = &fft_time[POLY_WHAMMY_SYN_OFFSET];
		const float *syn_win = sd->syn_win;
		const float *ana_fall = sd->ana_fall;
		float *ola_acc = sd->ola_acc;
		float *ola_norm = sd->ola_norm;

		for (n = 0U; n < 256U; n++)
		{
			float sw = syn_win[n];
			ola_acc[widx]  += syn_src[n] * sw;
			ola_norm[widx] += sw;
			widx = (widx + 1U) & POLY_WHAMMY_OLA_MASK;
		}
		for (n = 256U; n < POLY_WHAMMY_SYN_WIN_SIZE; n++)
		{
			float sw = syn_win[n];
			ola_acc[widx]  += syn_src[n] * sw;
			ola_norm[widx] += ana_fall[n - 256U] * sw;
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
 * Audio Block Processing (64 stereo frames = 128 interleaved floats)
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
		level_tgt = pw_fast_exp2f(level_db * 0.166096405f); /* 10^(dB/20) == 2^(dB*log2(10)/20) */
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

	/* 1. Push incoming mono-summed audio into circular analysis buffer */
	{
		float *in_ring = sd->in_ring;
		uint32_t widx = (uint32_t)st->in_written & POLY_WHAMMY_IN_RING_MASK;
		for (n = 0U; n < frame_size; n += 2U)
		{
			in_ring[widx] = 0.5f * (data[n] + data[n + 1U]);
			widx = (widx + 1U) & POLY_WHAMMY_IN_RING_MASK;
		}
		st->in_written += (int64_t)(frame_size >> 1);
	}

	/* 2. 2-Stage Pipelined PV Hop Scheduler:
	 *    - For r <= 2.0 (-48..+12 st): ha_step = 128 (2 blocks), so Stage 0 runs on block 2k
	 *      and Stage 1 runs on block 2k+1 -> HALF peak single-block DSP! (50%-93.75% Hann COLA).
	 *    - For 2.0 < r <= 4.0 (+13..+24 st): ha_step = 256/r (128 down to 64 -> Hs=256 exact
	 *      50% Hann COLA), strictly at most 1 hop/block! */
	st->ratio_sm += 0.35f * (ratio_tgt - st->ratio_sm);
	{
		float r = pw_clampf(st->ratio_sm, 0.0625f, 4.0f);
		float ha_step = (r > 2.0f) ? (256.0f / r) : 128.0f;
		float lead;
		if (ha_step < 64.0f)
		{
			ha_step = 64.0f;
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
			/* When ha_step < 128 (r > 2.0, +13..+24 st), finish Stage 1 in this block
			 * so the next block stays ready; otherwise defer Stage 1 to the next block. */
			if (ha_step < 127.5f)
			{
				poly_whammy_pv_stage1(st, r);
			}
		}
	}

	/* 3. Pure Single-Precision Cubic-Hermite Resampler with Low-Latency FIFO Stabilization */
	{
		float r_cur = pw_clampf(st->ratio_sm, 0.0625f, 4.0f);
		float target_fill = (r_cur <= 1.0f)
		                    ? 160.0f
		                    : ((r_cur <= 2.0f)
		                       ? (160.0f + 160.0f * (r_cur - 1.0f))
		                       : (320.0f + 64.0f * (r_cur - 2.0f)));
		float avail = (float)(int32_t)(st->str_written - st->resamp_pos_i) - st->resamp_pos_f;
		float trim, step;
		const float *str_ring = sd->str_ring;

		/* Hard safety guard against runaway on extreme jumps */
		if (avail > 832.0f)
		{
			int32_t tf_i = (int32_t)target_fill;
			st->resamp_pos_i = st->str_written - (int64_t)tf_i;
			st->resamp_pos_f = 0.0f;
			avail = target_fill;
		}
		else if (avail < 4.0f)
		{
			if (st->str_written > 32)
			{
				st->resamp_pos_i = st->str_written - 32;
				st->resamp_pos_f = 0.0f;
				avail = 32.0f;
			}
		}

		/* Gentle proportional FIFO lock (< 0.2% max transient trim, 0 steady-state pitch error) */
		trim = 1.0f + pw_clampf((avail - target_fill) * 5.0e-5f, -0.002f, 0.002f);
		step = st->ratio_sm * trim;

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
