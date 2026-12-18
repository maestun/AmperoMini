#include "ParametricEQ.h"
#include "../common.h"

/* ============================================================================
 * 4. Native 4-Band Stereo Parametric EQ
 *    Knobs:
 *      [0]=Low 100Hz (-12..+12 dB, 0..255), [1]=Low-Mid 400Hz (0..255),
 *      [2]=Hi-Mid 1.6kHz (0..255), [3]=High 4.8kHz (0..255), [4]=Level (0..255)
 * ============================================================================ */

static void biquad_set_peak_or_shelf(NativeBiquadStereo_t *bq, uint8_t type, float freq_hz, float q, float db_gain)
{
	float A = powf(10.0f, db_gain / 40.0f);
	float w0 = 2.0f * M_PI_F * freq_hz / NATIVE_FX_SAMPLE_RATE;
	float cosw = cosf(w0);
	float sinw = sinf(w0);
	float alpha = sinw / (2.0f * q);
	float b0, b1, b2, a0, a1, a2;

	if (type == 0U) /* Low Shelf */
	{
		float sqA = sqrtf(A);
		float t = 2.0f * sqA * alpha;
		b0 = A * ((A + 1.0f) - (A - 1.0f) * cosw + t);
		b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw);
		b2 = A * ((A + 1.0f) - (A - 1.0f) * cosw - t);
		a0 = (A + 1.0f) + (A - 1.0f) * cosw + t;
		a1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cosw);
		a2 = (A + 1.0f) + (A - 1.0f) * cosw - t;
	}
	else if (type == 2U) /* High Shelf */
	{
		float sqA = sqrtf(A);
		float t = 2.0f * sqA * alpha;
		b0 = A * ((A + 1.0f) + (A - 1.0f) * cosw + t);
		b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw);
		b2 = A * ((A + 1.0f) + (A - 1.0f) * cosw - t);
		a0 = (A + 1.0f) - (A - 1.0f) * cosw + t;
		a1 = 2.0f * ((A - 1.0f) - (A + 1.0f) * cosw);
		a2 = (A + 1.0f) - (A - 1.0f) * cosw - t;
	}
	else /* Peaking */
	{
		b0 = 1.0f + alpha * A;
		b1 = -2.0f * cosw;
		b2 = 1.0f - alpha * A;
		a0 = 1.0f + alpha / A;
		a1 = -2.0f * cosw;
		a2 = 1.0f - alpha / A;
	}

	{
		float inv_a0 = 1.0f / a0;
		bq->b0 = b0 * inv_a0;
		bq->b1 = b1 * inv_a0;
		bq->b2 = b2 * inv_a0;
		bq->a1 = a1 * inv_a0;
		bq->a2 = a2 * inv_a0;
	}
}

static void peq_update_coeffs(NativePeqState_t *st, volatile uint16_t *knob, uint8_t force)
{
	static const float freqs[4] = { 100.0f, 400.0f, 1600.0f, 4800.0f };
	static const float qs[4]    = { 0.707f, 1.1f,   1.1f,    0.707f  };
	static const uint8_t types[4] = { 0U, 1U, 1U, 2U };
	uint32_t b;

	for (b = 0U; b < 4U; b++)
	{
		uint16_t kv = knob ? knob[b] : 128U;
		if (force || (kv != st->last_knob[b]))
		{
			float db = (((float)kv / 255.0f) * 24.0f) - 12.0f;
			biquad_set_peak_or_shelf(&st->band[b], types[b], freqs[b], qs[b], db);
			st->last_knob[b] = kv;
		}
	}
}

void native_peq_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                     volatile uint16_t *knob, uint16_t *tap_tempo)
{
	NativePeqState_t *st = (NativePeqState_t *)state;
	(void)sdram_buf;
	(void)sdram_bytes;
	(void)tap_tempo;
	if (!st) return;
	memset(st, 0, sizeof(*st));
	peq_update_coeffs(st, knob, 1U);
	st->level_sm = 1.0f;
}

void native_peq_process(void *state, float *data, uint16_t frame_size,
                        volatile uint16_t *knob, uint8_t *bypass_type,
                        uint8_t *module_switch, uint16_t *tap_tempo,
                        uint16_t *ext_param)
{
	NativePeqState_t *st = (NativePeqState_t *)state;
	uint8_t enabled = module_switch ? (*module_switch != 0U) : 1U;
	float level_tgt;
	uint16_t n;
	uint32_t b;

	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;

	if (!st || !data || !knob || !enabled)
	{
		return;
	}

	peq_update_coeffs(st, knob, 0U);
	level_tgt = powf(10.0f, ((((float)knob[4] / 255.0f) * 24.0f) - 12.0f) / 20.0f);

	for (n = 0U; n < frame_size; n += 2U)
	{
		float xl = data[n];
		float xr = data[n + 1U];

		st->level_sm += 0.005f * (level_tgt - st->level_sm);

		for (b = 0U; b < 4U; b++)
		{
			NativeBiquadStereo_t *bq = &st->band[b];
			float yl = bq->b0 * xl + bq->z1_l;
			bq->z1_l = nfx_flush_denorm(bq->b1 * xl - bq->a1 * yl + bq->z2_l);
			bq->z2_l = nfx_flush_denorm(bq->b2 * xl - bq->a2 * yl);
			xl = yl;

			float yr = bq->b0 * xr + bq->z1_r;
			bq->z1_r = nfx_flush_denorm(bq->b1 * xr - bq->a1 * yr + bq->z2_r);
			bq->z2_r = nfx_flush_denorm(bq->b2 * xr - bq->a2 * yr);
			xr = yr;
		}

		data[n]      = xl * st->level_sm;
		data[n + 1U] = xr * st->level_sm;
	}
}
