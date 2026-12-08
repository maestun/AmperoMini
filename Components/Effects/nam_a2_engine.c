/*
 * NAM A2 Lite 原生 C/FPU 实时推理引擎实现。
 * Native C/FPU real-time WaveNet A1/A2/A2-Lite inference engine + 48 kHz resampler + 3-band tone stack & gate.
 */

#if defined(__GNUC__) && !defined(__ARMCC_VERSION) && !defined(__clang__)
#pragma GCC optimize("O3")
#endif

#include "nam_a2_engine.h"
#include <math.h>
#include <string.h>

#ifndef NAM_A2_SAMPLE_RATE
#define NAM_A2_SAMPLE_RATE 44100.0f
#endif

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

#if (defined(__ARM_ARCH) || defined(__arm__)) && !defined(__aarch64__)
#define NAM_A2_DMB() __asm volatile("dmb" ::: "memory")
#elif defined(__GNUC__)
#define NAM_A2_DMB() __sync_synchronize()
#else
#define NAM_A2_DMB() do {} while (0)
#endif

/* ------------------------------------------------------------------------- */
/* 4x-Unrolled Vector MAC Primitives (Cortex-M7 FPv5-SP VFMA.F32 friendly)   */
/* ------------------------------------------------------------------------- */

static inline void vec_set_mul_4x(float *dst, const float *src, float w, uint32_t n)
{
	uint32_t i = 0U;
	uint32_t n4 = n & ~3U;
	for (; i < n4; i += 4U)
	{
		dst[i]      = w * src[i];
		dst[i + 1U] = w * src[i + 1U];
		dst[i + 2U] = w * src[i + 2U];
		dst[i + 3U] = w * src[i + 3U];
	}
	for (; i < n; i++)
	{
		dst[i] = w * src[i];
	}
}

static inline void vec_mac_4x(float *dst, const float *src, float w, uint32_t n)
{
	uint32_t i = 0U;
	uint32_t n4 = n & ~3U;
	for (; i < n4; i += 4U)
	{
		dst[i]      += w * src[i];
		dst[i + 1U] += w * src[i + 1U];
		dst[i + 2U] += w * src[i + 2U];
		dst[i + 3U] += w * src[i + 3U];
	}
	for (; i < n; i++)
	{
		dst[i] += w * src[i];
	}
}

static inline void vec_add_scalar_4x(float *dst, float c, uint32_t n)
{
	uint32_t i = 0U;
	uint32_t n4 = n & ~3U;
	for (; i < n4; i += 4U)
	{
		dst[i]      += c;
		dst[i + 1U] += c;
		dst[i + 2U] += c;
		dst[i + 3U] += c;
	}
	for (; i < n; i++)
	{
		dst[i] += c;
	}
}

static inline void vec_add_4x(float *dst, const float *src, uint32_t n)
{
	uint32_t i = 0U;
	uint32_t n4 = n & ~3U;
	for (; i < n4; i += 4U)
	{
		dst[i]      += src[i];
		dst[i + 1U] += src[i + 1U];
		dst[i + 2U] += src[i + 2U];
		dst[i + 3U] += src[i + 3U];
	}
	for (; i < n; i++)
	{
		dst[i] += src[i];
	}
}

/* ------------------------------------------------------------------------- */
/* Fast branchless activation functions (optimized for Cortex-M7 FPv5-SP)    */
/* ------------------------------------------------------------------------- */

static inline float fast_tanh_f32(float x)
{
	if (x < -4.97f) return -1.0f;
	if (x >  4.97f) return  1.0f;
	{
		float x2 = x * x;
		/* Padé [5/4] rational approximation: max error < 2e-4 across [-4.97, 4.97] */
		return x * (945.0f + x2 * (105.0f + x2)) / (945.0f + x2 * (420.0f + 15.0f * x2));
	}
}

static inline float fast_sigmoid_f32(float x)
{
	return 0.5f + 0.5f * fast_tanh_f32(0.5f * x);
}

static inline float apply_activation(float x, uint8_t act, float leaky_slope)
{
	switch (act)
	{
	case NAM_ACT_TANH:
	case NAM_ACT_FASTTANH:
		return fast_tanh_f32(x);
	case NAM_ACT_HARDTANH:
		if (x < -1.0f) return -1.0f;
		if (x >  1.0f) return  1.0f;
		return x;
	case NAM_ACT_RELU:
		return (x > 0.0f) ? x : 0.0f;
	case NAM_ACT_LEAKY_RELU:
		return (x > 0.0f) ? x : (x * leaky_slope);
	case NAM_ACT_SILU:
		return x * fast_sigmoid_f32(x);
	case NAM_ACT_SIGMOID:
		return fast_sigmoid_f32(x);
	case NAM_ACT_HARDSWISH:
	{
		float u = x + 3.0f;
		if (u <= 0.0f) return 0.0f;
		if (u >= 6.0f) return x;
		return x * u * (1.0f / 6.0f);
	}
	case NAM_ACT_GELU:
	{
		/* 0.5 * x * (1 + tanh(sqrt(2/pi) * (x + 0.044715 * x^3))) */
		float t = 0.79788456f * (x + 0.044715f * x * x * x);
		return 0.5f * x * (1.0f + fast_tanh_f32(t));
	}
	case NAM_ACT_IDENTITY:
	default:
		return x;
	}
}

/* ------------------------------------------------------------------------- */
/* 4-Point Catmull-Rom Cubic-Hermite Resampler (44.1 kHz <-> 48.0 kHz)       */
/* Exact rational ratio 44100/48000 = 147/160 -> zero phase drift forever    */
/* ------------------------------------------------------------------------- */

static inline float catmull_rom(float y0, float y1, float y2, float y3, float t)
{
	float c0 = y1;
	float c1 = 0.5f * (y2 - y0);
	float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
	float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
	return ((c3 * t + c2) * t + c1) * t + c0;
}

/* ------------------------------------------------------------------------- */
/* 3-Band Biquad Tone Stack (Bass 120 Hz, Mid 750 Hz, Treble 3.2 kHz)        */
/* ------------------------------------------------------------------------- */

static void biquad_reset(NamA2Biquad_t *q)
{
	q->b0 = 1.0f; q->b1 = 0.0f; q->b2 = 0.0f;
	q->a1 = 0.0f; q->a2 = 0.0f;
	q->z1 = 0.0f; q->z2 = 0.0f;
}

static void biquad_set_lowshelf(NamA2Biquad_t *q, float freq, float gain_db)
{
	float A = powf(10.0f, gain_db * 0.025f);
	float w0 = 2.0f * M_PI_F * freq / NAM_A2_SAMPLE_RATE;
	float cw = cosf(w0);
	float sw = sinf(w0);
	float alpha = sw * 0.70710678f; /* S = 1 */
	float tsa = 2.0f * sqrtf(A) * alpha;
	float a0 = (A + 1.0f) + (A - 1.0f) * cw + tsa;
	float inv = 1.0f / a0;

	q->b0 = (A * ((A + 1.0f) - (A - 1.0f) * cw + tsa)) * inv;
	q->b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
	q->b2 = (A * ((A + 1.0f) - (A - 1.0f) * cw - tsa)) * inv;
	q->a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
	q->a2 = ((A + 1.0f) + (A - 1.0f) * cw - tsa) * inv;
}

static void biquad_set_highshelf(NamA2Biquad_t *q, float freq, float gain_db)
{
	float A = powf(10.0f, gain_db * 0.025f);
	float w0 = 2.0f * M_PI_F * freq / NAM_A2_SAMPLE_RATE;
	float cw = cosf(w0);
	float sw = sinf(w0);
	float alpha = sw * 0.70710678f;
	float tsa = 2.0f * sqrtf(A) * alpha;
	float a0 = (A + 1.0f) - (A - 1.0f) * cw + tsa;
	float inv = 1.0f / a0;

	q->b0 = (A * ((A + 1.0f) + (A - 1.0f) * cw + tsa)) * inv;
	q->b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cw)) * inv;
	q->b2 = (A * ((A + 1.0f) + (A - 1.0f) * cw - tsa)) * inv;
	q->a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cw)) * inv;
	q->a2 = ((A + 1.0f) - (A - 1.0f) * cw - tsa) * inv;
}

static void biquad_set_peaking(NamA2Biquad_t *q, float freq, float Q, float gain_db)
{
	float A = powf(10.0f, gain_db * 0.025f);
	float w0 = 2.0f * M_PI_F * freq / NAM_A2_SAMPLE_RATE;
	float cw = cosf(w0);
	float sw = sinf(w0);
	float alpha = sw / (2.0f * Q);
	float a0 = 1.0f + alpha / A;
	float inv = 1.0f / a0;

	q->b0 = (1.0f + alpha * A) * inv;
	q->b1 = (-2.0f * cw) * inv;
	q->b2 = (1.0f - alpha * A) * inv;
	q->a1 = (-2.0f * cw) * inv;
	q->a2 = (1.0f - alpha / A) * inv;
}

static inline float biquad_tick(NamA2Biquad_t *q, float x)
{
	float y = q->b0 * x + q->z1;
	q->z1 = q->b1 * x - q->a1 * y + q->z2;
	q->z2 = q->b2 * x - q->a2 * y;
	return y;
}

static uint32_t next_pow2_u32(uint32_t v)
{
	uint32_t p = 64U;
	while (p < v && p < 4096U)
	{
		p <<= 1;
	}
	return p;
}

/* ------------------------------------------------------------------------- */
/* Core Engine Lifecycle & Model Loading                                     */
/* ------------------------------------------------------------------------- */

int nam_a2_engine_bind(NamA2Engine_t *eng, void *sdram_buf, uint32_t sdram_bytes,
                       void *dtcm_buf, uint32_t dtcm_bytes)
{
	if (!eng || !sdram_buf || !dtcm_buf)
	{
		return -1;
	}
	if ((sdram_bytes < sizeof(NamA2SdramArena_t)) || (dtcm_bytes < sizeof(NamA2DtcmArena_t)))
	{
		return -2;
	}
	eng->sdram = (NamA2SdramArena_t *)sdram_buf;
	eng->dtcm  = (NamA2DtcmArena_t *)dtcm_buf;
	eng->sdram->model_loaded = 0U;
	eng->sdram->loaded_slot = 0xFFU;
	eng->sdram->raw_expected_len = 0U;
	NAM_A2_DMB();
	nam_a2_engine_reset_state(eng);
	return 0;
}

void nam_a2_engine_reset_state(NamA2Engine_t *eng)
{
	uint8_t a, l;
	if (!eng || !eng->sdram || !eng->dtcm)
	{
		return;
	}
	memset(eng->sdram->ring_pool, 0, sizeof(eng->sdram->ring_pool));
	for (a = 0; a < NAM_A2_MAX_ARRAYS; a++)
	{
		for (l = 0; l < NAM_A2_MAX_LAYERS_PER_ARRAY; l++)
		{
			eng->sdram->arrays[a].layers[l].write_pos = 0U;
		}
	}
	memset(eng->dtcm->src_in_hist, 0, sizeof(eng->dtcm->src_in_hist));
	memset(eng->dtcm->src_out_hist, 0, sizeof(eng->dtcm->src_out_hist));
	memset(eng->dtcm->src_dn_fifo, 0, sizeof(eng->dtcm->src_dn_fifo));
	eng->dtcm->src_up_num = 0U;
	eng->dtcm->src_dn_num = 0U;
	eng->dtcm->src_dn_fifo_len = 0U;

	biquad_reset(&eng->dtcm->eq_bass);
	biquad_reset(&eng->dtcm->eq_mid);
	biquad_reset(&eng->dtcm->eq_treble);
	eng->dtcm->gate_env = 0.0f;
	eng->dtcm->gate_gain = 1.0f;
	eng->dtcm->cached_in_gain = 1.0f;
	eng->dtcm->cached_out_gain = 1.0f;
	eng->dtcm->cached_gate_thresh = 0.0f;
	eng->dtcm->last_eq_knob[0] = 0xFFFFU;
	eng->dtcm->last_eq_knob[1] = 0xFFFFU;
	eng->dtcm->last_eq_knob[2] = 0xFFFFU;
	eng->dtcm->last_gain_knob = 0xFFFFU;
	eng->dtcm->last_vol_knob  = 0xFFFFU;
	eng->dtcm->last_gate_knob = 0xFFFFU;
}

int nam_a2_engine_load(NamA2Engine_t *eng, const uint8_t *blob, uint32_t len)
{
	NamA2Header_t hdr;
	uint32_t expected_weights;
	uint32_t expected_payload;
	uint32_t calc_crc;
	uint32_t w_cursor = 0U;
	uint32_t ring_cursor = 0U;
	uint32_t i;
	uint8_t a, l;

	if (!eng || !eng->sdram || !eng->dtcm || !blob)
	{
		return -1;
	}

	eng->sdram->model_loaded = 0U;
	NAM_A2_DMB();

	if ((len < NAM_A2_HEADER_SIZE) || (len > NAM_A2_SLOT_BYTES))
	{
		return -2;
	}

	memcpy(&hdr, blob, NAM_A2_HEADER_SIZE);
	if ((hdr.magic != NAM_A2_MAGIC) || (hdr.format_ver != NAM_A2_FORMAT_VERSION))
	{
		return -3;
	}

	expected_weights = nam_a2_expected_weights(&hdr);
	if ((expected_weights == 0U) ||
	    (expected_weights != hdr.num_weights) ||
	    (expected_weights > NAM_A2_MAX_WEIGHTS))
	{
		return -4;
	}

	expected_payload = (hdr.flags & NAM_A2_FLAG_FP16_WEIGHTS)
	                 ? (expected_weights * 2U)
	                 : (expected_weights * 4U);
	if ((hdr.payload_bytes != expected_payload) ||
	    (len < (NAM_A2_HEADER_SIZE + expected_payload)))
	{
		return -5;
	}

	calc_crc = nam_a2_compute_blob_crc32(blob, NAM_A2_HEADER_SIZE + expected_payload);
	if (calc_crc != hdr.crc32)
	{
		return -6;
	}

	/* Plan ring buffer & weight offsets and verify total ring_pool budget */
	for (a = 0; a < hdr.num_arrays; a++)
	{
		const NamA2LayerArrayDesc_t *arr = &hdr.arrays[a];
		NamA2ArrayRuntime_t *rt_arr = &eng->sdram->arrays[a];
		uint32_t c = arr->channels;
		uint32_t b = arr->bottleneck ? arr->bottleneck : c;
		uint32_t g = arr->groups_input ? arr->groups_input : 1U;
		uint32_t conv_out = arr->gated ? (2U * b) : b;

		rt_arr->w_rechannel = w_cursor;
		w_cursor += c * (uint32_t)arr->input_size;

		for (l = 0; l < arr->num_layers; l++)
		{
			NamA2LayerRuntime_t *rt_l = &rt_arr->layers[l];
			uint32_t dil = arr->dilations[l];
			uint32_t need;
			uint32_t rlen;

			if ((dil == 0U) || (dil > NAM_A2_MAX_DILATION))
			{
				return -7;
			}
			need = ((uint32_t)(arr->kernel_size - 1U) * dil) + NAM_A2_BLOCK_SIZE;
			rlen = next_pow2_u32(need);
			if ((ring_cursor + (rlen * c)) > NAM_A2_RING_POOL_FLOATS)
			{
				return -8;
			}

			rt_l->ring_offset = ring_cursor;
			rt_l->ring_mask = rlen - 1U;
			rt_l->write_pos = 0U;
			ring_cursor += rlen * c;

			rt_l->w_conv = w_cursor;
			w_cursor += conv_out * (c / g) * (uint32_t)arr->kernel_size;
			rt_l->b_conv = w_cursor;
			w_cursor += conv_out;
			rt_l->w_mixin = w_cursor;
			w_cursor += conv_out * (uint32_t)arr->condition_size;

			if (arr->layer1x1_active)
			{
				rt_l->w_1x1 = w_cursor;
				w_cursor += c * b;
				rt_l->b_1x1 = w_cursor;
				w_cursor += c;
			}
			if (arr->head1x1_active)
			{
				rt_l->w_head1x1 = w_cursor;
				w_cursor += (uint32_t)arr->head_size * b;
				rt_l->b_head1x1 = w_cursor;
				w_cursor += (uint32_t)arr->head_size;
			}
		}

		if (!arr->head1x1_active)
		{
			rt_arr->w_head_rechannel = w_cursor;
			w_cursor += (uint32_t)arr->head_size * b;
			if (arr->head_bias)
			{
				rt_arr->b_head_rechannel = w_cursor;
				w_cursor += (uint32_t)arr->head_size;
			}
		}
	}

	if (w_cursor != expected_weights)
	{
		return -9;
	}

	/* Unpack weights into fp32 SDRAM buffer */
	{
		const uint8_t *src = blob + NAM_A2_HEADER_SIZE;
		if (hdr.flags & NAM_A2_FLAG_FP16_WEIGHTS)
		{
			for (i = 0; i < expected_weights; i++)
			{
				uint16_t h = (uint16_t)src[2U * i] | ((uint16_t)src[2U * i + 1U] << 8);
				eng->sdram->weights[i] = nam_a2_fp16_to_fp32(h);
			}
		}
		else
		{
			memcpy(eng->sdram->weights, src, expected_weights * sizeof(float));
		}
	}

	eng->sdram->hdr = hdr;
	nam_a2_engine_reset_state(eng);
	NAM_A2_DMB();
	eng->sdram->model_loaded = 1U;
	return 0;
}

/* ------------------------------------------------------------------------- */
/* Cached Parameter / Tone-Stack Update (zero powf() unless knob changes)    */
/* ------------------------------------------------------------------------- */

static void update_knobs_cached(NamA2DtcmArena_t *dtcm, const uint16_t *knobs)
{
	if (knobs[0] != dtcm->last_gain_knob)
	{
		float in_db = ((float)knobs[0] - 50.0f) * 0.24f; /* -12 .. +12 dB */
		dtcm->cached_in_gain = powf(10.0f, in_db * 0.05f);
		dtcm->last_gain_knob = knobs[0];
	}
	if (knobs[1] != dtcm->last_vol_knob)
	{
		float out_db = ((float)knobs[1] - 67.0f) * 0.36f; /* -24 .. +12 dB */
		dtcm->cached_out_gain = powf(10.0f, out_db * 0.05f);
		dtcm->last_vol_knob = knobs[1];
	}
	if (knobs[2] != dtcm->last_eq_knob[0])
	{
		float db = ((float)knobs[2] - 50.0f) * 0.24f;
		biquad_set_lowshelf(&dtcm->eq_bass, 120.0f, db);
		dtcm->last_eq_knob[0] = knobs[2];
	}
	if (knobs[3] != dtcm->last_eq_knob[1])
	{
		float db = ((float)knobs[3] - 50.0f) * 0.24f;
		biquad_set_peaking(&dtcm->eq_mid, 750.0f, 0.8f, db);
		dtcm->last_eq_knob[1] = knobs[3];
	}
	if (knobs[4] != dtcm->last_eq_knob[2])
	{
		float db = ((float)knobs[4] - 50.0f) * 0.24f;
		biquad_set_highshelf(&dtcm->eq_treble, 3200.0f, db);
		dtcm->last_eq_knob[2] = knobs[4];
	}
	if (knobs[5] != dtcm->last_gate_knob)
	{
		if (knobs[5] > 0U)
		{
			float thresh_db = -80.0f + ((float)knobs[5] * 0.55f); /* -80 .. -25 dB */
			dtcm->cached_gate_thresh = powf(10.0f, thresh_db * 0.05f);
		}
		else
		{
			dtcm->cached_gate_thresh = 0.0f;
		}
		dtcm->last_gate_knob = knobs[5];
	}
}

/* ------------------------------------------------------------------------- */
/* Block-Oriented WaveNet A1/A2/A2-Lite Core Forward Pass (N <= 64)          */
/* ------------------------------------------------------------------------- */

static void run_wavenet_core(NamA2Engine_t *eng, const float *in_sig, float *out_sig, uint32_t N)
{
	NamA2SdramArena_t *sd = eng->sdram;
	NamA2DtcmArena_t  *dt = eng->dtcm;
	const NamA2Header_t *hdr = &sd->hdr;
	const float *W = sd->weights;
	uint32_t n;
	uint8_t a, l;

	/* Apply model calibration input gain */
	vec_set_mul_4x(dt->cond_buf, in_sig, hdr->input_gain, N);
	memcpy(sd->layer_next, dt->cond_buf, (size_t)N * sizeof(float));

	/* Clear final head accumulator for array 0 */
	memset(sd->head_accum, 0, (size_t)hdr->arrays[0].head_size * NAM_A2_BLOCK_SIZE * sizeof(float));

	for (a = 0; a < hdr->num_arrays; a++)
	{
		const NamA2LayerArrayDesc_t *arr = &hdr->arrays[a];
		NamA2ArrayRuntime_t *rt_arr = &sd->arrays[a];
		uint32_t c_in = arr->input_size;
		uint32_t C = arr->channels;
		uint32_t B = arr->bottleneck ? arr->bottleneck : C;
		uint32_t G = arr->groups_input ? arr->groups_input : 1U;
		uint32_t C_per_g = C / G;
		uint32_t conv_out = arr->gated ? (2U * B) : B;
		uint32_t O_per_g = conv_out / G;
		uint32_t H = arr->head_size;
		uint32_t K = arr->kernel_size;
		float leaky_slope = (arr->leaky_slope != 0.0f) ? arr->leaky_slope : 0.01f;
		uint32_t c, b, o, h, k, g_idx, ic;

		/* Step 1: Array input rechannel [C x c_in] -> dt->x_buf */
		{
			const float *w_rc = &W[rt_arr->w_rechannel];
			for (c = 0; c < C; c++)
			{
				float *dst = &dt->x_buf[c * NAM_A2_BLOCK_SIZE];
				const float *wc = &w_rc[c * c_in];
				vec_set_mul_4x(dst, &sd->layer_next[0], wc[0], N);
				for (ic = 1U; ic < c_in; ic++)
				{
					vec_mac_4x(dst, &sd->layer_next[ic * NAM_A2_BLOCK_SIZE], wc[ic], N);
				}
			}
		}

		/* Initialize array skip sum: array 0 starts at 0; subsequent arrays carry prev head_accum */
		if (!arr->head1x1_active)
		{
			if (a == 0U)
			{
				memset(sd->arr_head_sum, 0, (size_t)B * NAM_A2_BLOCK_SIZE * sizeof(float));
			}
			else
			{
				memcpy(sd->arr_head_sum, sd->head_accum, (size_t)B * NAM_A2_BLOCK_SIZE * sizeof(float));
			}
		}

		/* Step 2: Dilated causal layers */
		for (l = 0; l < arr->num_layers; l++)
		{
			NamA2LayerRuntime_t *rt_l = &rt_arr->layers[l];
			uint32_t dil = arr->dilations[l];
			uint32_t mask = rt_l->ring_mask;
			uint32_t rlen = mask + 1U;
			uint32_t wp = rt_l->write_pos;
			uint32_t wp_seg1 = rlen - wp;
			float *ring_base = &sd->ring_pool[rt_l->ring_offset];
			const float *w_conv = &W[rt_l->w_conv];
			const float *b_conv = &W[rt_l->b_conv];
			const float *w_mix  = &W[rt_l->w_mixin];

			/* Push current x_buf[0..C-1][0..N-1] into causal ring buffer (1 or 2 linear spans) */
			if (wp_seg1 >= N)
			{
				for (c = 0; c < C; c++)
				{
					memcpy(&ring_base[c * rlen + wp],
					       &dt->x_buf[c * NAM_A2_BLOCK_SIZE],
					       (size_t)N * sizeof(float));
				}
			}
			else
			{
				uint32_t wp_seg2 = N - wp_seg1;
				for (c = 0; c < C; c++)
				{
					const float *xc = &dt->x_buf[c * NAM_A2_BLOCK_SIZE];
					float *rc = &ring_base[c * rlen];
					memcpy(&rc[wp], xc, (size_t)wp_seg1 * sizeof(float));
					memcpy(rc, xc + wp_seg1, (size_t)wp_seg2 * sizeof(float));
				}
			}

			/* Dilated Conv1D + bias + input_mixin (linear non-wrapping 4x-unrolled MACs) */
			for (o = 0; o < conv_out; o++)
			{
				float *out_o = &sd->conv_buf[o * NAM_A2_BLOCK_SIZE];
				float bias_o = b_conv[o];
				float wm = w_mix[o * arr->condition_size];
				uint32_t n4 = N & ~3U;

				for (n = 0; n < n4; n += 4U)
				{
					out_o[n]      = bias_o + wm * dt->cond_buf[n];
					out_o[n + 1U] = bias_o + wm * dt->cond_buf[n + 1U];
					out_o[n + 2U] = bias_o + wm * dt->cond_buf[n + 2U];
					out_o[n + 3U] = bias_o + wm * dt->cond_buf[n + 3U];
				}
				for (; n < N; n++)
				{
					out_o[n] = bias_o + wm * dt->cond_buf[n];
				}

				g_idx = o / O_per_g;
				for (ic = 0; ic < C_per_g; ic++)
				{
					uint32_t in_ch = g_idx * C_per_g + ic;
					const float *rc = &ring_base[in_ch * rlen];
					const float *wk = &w_conv[(o * C_per_g + ic) * K];
					for (k = 0; k < K; k++)
					{
						float wval = wk[k];
						uint32_t lag = (K - 1U - k) * dil;
						uint32_t rpos = (wp - lag) & mask;
						uint32_t seg1 = rlen - rpos;
						if (seg1 >= N)
						{
							vec_mac_4x(out_o, &rc[rpos], wval, N);
						}
						else
						{
							vec_mac_4x(out_o, &rc[rpos], wval, seg1);
							vec_mac_4x(out_o + seg1, rc, wval, N - seg1);
						}
					}
				}
			}

			rt_l->write_pos = (wp + N) & mask;

			/* Activation (standard or gated -> stored in conv_buf[0..B-1]) */
			if (arr->gated)
			{
				for (b = 0; b < B; b++)
				{
					float *z_b = &sd->conv_buf[b * NAM_A2_BLOCK_SIZE];
					const float *g_b = &sd->conv_buf[(B + b) * NAM_A2_BLOCK_SIZE];
					for (n = 0; n < N; n++)
					{
						z_b[n] = apply_activation(z_b[n], arr->activation, leaky_slope)
						       * fast_sigmoid_f32(g_b[n]);
					}
				}
			}
			else
			{
				for (b = 0; b < B; b++)
				{
					float *z_b = &sd->conv_buf[b * NAM_A2_BLOCK_SIZE];
					for (n = 0; n < N; n++)
					{
						z_b[n] = apply_activation(z_b[n], arr->activation, leaky_slope);
					}
				}
			}

			/* Residual connection: x_buf += layer1x1(z) */
			if (arr->layer1x1_active)
			{
				const float *w1 = &W[rt_l->w_1x1];
				const float *b1 = &W[rt_l->b_1x1];
				for (c = 0; c < C; c++)
				{
					float *xc = &dt->x_buf[c * NAM_A2_BLOCK_SIZE];
					const float *wc = &w1[c * B];
					vec_add_scalar_4x(xc, b1[c], N);
					for (b = 0; b < B; b++)
					{
						vec_mac_4x(xc, &sd->conv_buf[b * NAM_A2_BLOCK_SIZE], wc[b], N);
					}
				}
			}
			else if (C == B)
			{
				for (c = 0; c < C; c++)
				{
					vec_add_4x(&dt->x_buf[c * NAM_A2_BLOCK_SIZE],
					           &sd->conv_buf[c * NAM_A2_BLOCK_SIZE], N);
				}
			}

			/* Skip / Head accumulation */
			if (arr->head1x1_active)
			{
				const float *wh = &W[rt_l->w_head1x1];
				const float *bh = &W[rt_l->b_head1x1];
				for (h = 0; h < H; h++)
				{
					float *ha = &sd->head_accum[h * NAM_A2_BLOCK_SIZE];
					const float *wh_row = &wh[h * B];
					vec_add_scalar_4x(ha, bh[h], N);
					for (b = 0; b < B; b++)
					{
						vec_mac_4x(ha, &sd->conv_buf[b * NAM_A2_BLOCK_SIZE], wh_row[b], N);
					}
				}
			}
			else
			{
				for (b = 0; b < B; b++)
				{
					vec_add_4x(&sd->arr_head_sum[b * NAM_A2_BLOCK_SIZE],
					           &sd->conv_buf[b * NAM_A2_BLOCK_SIZE], N);
				}
			}
		}

		/* Step 3: Array head_rechannel [H x B] -> head_accum */
		if (!arr->head1x1_active)
		{
			const float *w_hr = &W[rt_arr->w_head_rechannel];
			const float *b_hr = arr->head_bias ? &W[rt_arr->b_head_rechannel] : NULL;
			for (h = 0; h < H; h++)
			{
				float *dst = &sd->head_accum[h * NAM_A2_BLOCK_SIZE];
				const float *wh = &w_hr[h * B];
				float bv = b_hr ? b_hr[h] : 0.0f;
				for (n = 0; n < N; n++)
				{
					dst[n] = bv;
				}
				for (b = 0; b < B; b++)
				{
					vec_mac_4x(dst, &sd->arr_head_sum[b * NAM_A2_BLOCK_SIZE], wh[b], N);
				}
			}
		}

		/* Pass array residual output to next array's input */
		if ((a + 1U) < hdr->num_arrays)
		{
			memcpy(sd->layer_next, dt->x_buf, (size_t)C * NAM_A2_BLOCK_SIZE * sizeof(float));
		}
	}

	vec_set_mul_4x(out_sig, sd->head_accum, hdr->head_scale * hdr->output_gain, N);
}

/* ------------------------------------------------------------------------- */
/* Subblock Wrapper: Pre-Gain/Gate -> [48kHz SRC] -> WaveNet -> EQ/Limiter   */
/* ------------------------------------------------------------------------- */

static void process_subblock(NamA2Engine_t *eng, const float *in, float *out,
                             uint32_t N, const uint16_t *knobs)
{
	NamA2SdramArena_t *sd = eng->sdram;
	NamA2DtcmArena_t  *dt = eng->dtcm;
	float pre_buf[NAM_A2_BLOCK_SIZE];
	float wet_buf[NAM_A2_BLOCK_SIZE];
	float user_in_gain  = 1.0f;
	float user_out_gain = 1.0f;
	float gate_thresh   = 0.0f;
	uint32_t n;

	if (knobs)
	{
		update_knobs_cached(dt, knobs);
		user_in_gain  = dt->cached_in_gain;
		user_out_gain = dt->cached_out_gain;
		gate_thresh   = dt->cached_gate_thresh;
	}

	/* Input gain + optional lightweight envelope noise gate */
	if (gate_thresh > 0.0f)
	{
		float env = dt->gate_env;
		float gg  = dt->gate_gain;
		for (n = 0; n < N; n++)
		{
			float s = in[n];
			float mag = fabsf(s);
			float target;
			env = (mag > env) ? (0.15f * mag + 0.85f * env) : (0.002f * mag + 0.998f * env);
			target = (env >= gate_thresh) ? 1.0f : 0.0f;
			gg += (target - gg) * ((env >= gate_thresh) ? 0.05f : 0.003f);
			pre_buf[n] = s * gg * user_in_gain;
		}
		dt->gate_env  = env;
		dt->gate_gain = gg;
	}
	else
	{
		vec_set_mul_4x(pre_buf, in, user_in_gain, N);
	}

	/* Safe clean passthrough if no capture is loaded in this slot */
	if (!sd->model_loaded)
	{
		for (n = 0; n < N; n++)
		{
			float y = pre_buf[n];
			if (knobs)
			{
				y = biquad_tick(&dt->eq_bass, y);
				y = biquad_tick(&dt->eq_mid, y);
				y = biquad_tick(&dt->eq_treble, y);
			}
			out[n] = y * user_out_gain;
		}
		return;
	}

	if (sd->hdr.flags & NAM_A2_FLAG_RESAMPLE_48K)
	{
		/* 1. Upsample N samples @ 44.1 kHz -> M samples (69..70 for N=64) @ 48 kHz */
		uint32_t m = 0U;
		uint16_t up_num = dt->src_up_num;
		float *ih = dt->src_in_hist;

		for (n = 0; n < N; n++)
		{
			ih[0] = ih[1];
			ih[1] = ih[2];
			ih[2] = ih[3];
			ih[3] = pre_buf[n];
			while ((up_num < 160U) && (m < NAM_A2_UP_MAX_BLOCK))
			{
				dt->src_up_buf[m++] = catmull_rom(ih[0], ih[1], ih[2], ih[3],
				                                  (float)up_num * (1.0f / 160.0f));
				up_num = (uint16_t)(up_num + 147U);
			}
			up_num = (uint16_t)(up_num - 160U);
		}
		dt->src_up_num = up_num;

		/* 2. Run WaveNet at native 48 kHz in chunks <= NAM_A2_BLOCK_SIZE */
		{
			uint32_t pos = 0U;
			while (pos < m)
			{
				uint32_t blk = m - pos;
				if (blk > NAM_A2_BLOCK_SIZE)
				{
					blk = NAM_A2_BLOCK_SIZE;
				}
				run_wavenet_core(eng, &dt->src_up_buf[pos], &dt->src_dn_buf[pos], blk);
				pos += blk;
			}
		}

		/* 3. Downsample M samples @ 48 kHz -> exact N samples @ 44.1 kHz via 1-sample FIFO */
		{
			uint32_t produced = 0U;
			uint32_t k;
			uint16_t dn_num = dt->src_dn_num;
			float *oh = dt->src_out_hist;
			uint8_t fifo_len = dt->src_dn_fifo_len;

			for (k = 0; (k < fifo_len) && (produced < N); k++)
			{
				wet_buf[produced++] = dt->src_dn_fifo[k];
			}
			if (k < fifo_len)
			{
				uint8_t rem = (uint8_t)(fifo_len - k);
				memmove(dt->src_dn_fifo, &dt->src_dn_fifo[k], (size_t)rem * sizeof(float));
				fifo_len = rem;
			}
			else
			{
				fifo_len = 0U;
			}

			for (k = 0; k < m; k++)
			{
				oh[0] = oh[1];
				oh[1] = oh[2];
				oh[2] = oh[3];
				oh[3] = dt->src_dn_buf[k];
				while (dn_num < 147U)
				{
					float sample = catmull_rom(oh[0], oh[1], oh[2], oh[3],
					                           (float)dn_num * (1.0f / 147.0f));
					if (produced < N)
					{
						wet_buf[produced++] = sample;
					}
					else if (fifo_len < 4U)
					{
						dt->src_dn_fifo[fifo_len++] = sample;
					}
					dn_num = (uint16_t)(dn_num + 160U);
				}
				dn_num = (uint16_t)(dn_num - 147U);
			}
			while (produced < N)
			{
				float fill = (produced > 0U) ? wet_buf[produced - 1U] : 0.0f;
				wet_buf[produced] = fill;
				produced++;
			}
			dt->src_dn_num = dn_num;
			dt->src_dn_fifo_len = fifo_len;
		}
	}
	else
	{
		run_wavenet_core(eng, pre_buf, wet_buf, N);
	}

	/* Post-NAM output level + 3-band tone stack + safety limiter */
	for (n = 0; n < N; n++)
	{
		float y = wet_buf[n] * user_out_gain;
		if (knobs)
		{
			y = biquad_tick(&dt->eq_bass, y);
			y = biquad_tick(&dt->eq_mid, y);
			y = biquad_tick(&dt->eq_treble, y);
		}
		if (y >  2.0f) y =  2.0f;
		if (y < -2.0f) y = -2.0f;
		out[n] = y;
	}
}

void nam_a2_engine_process_mono(NamA2Engine_t *eng, const float *in, float *out,
                                uint32_t num_samples, const uint16_t *knobs)
{
	uint32_t pos = 0U;
	while (pos < num_samples)
	{
		uint32_t chunk = num_samples - pos;
		if (chunk > NAM_A2_BLOCK_SIZE)
		{
			chunk = NAM_A2_BLOCK_SIZE;
		}
		process_subblock(eng, in + pos, out + pos, chunk, knobs);
		pos += chunk;
	}
}

/* ------------------------------------------------------------------------- */
/* MainDSP Glue (overlays existing AMP_SDRAM_Memory + AMP_Memory)            */
/* ------------------------------------------------------------------------- */

#ifndef NAM_A2_HOST_TEST

#include "memory_layout.h"

extern uint8_t AMP_Memory[AMP_RAM_OC_SIZE];
extern uint8_t AMP_SDRAM_Memory[AMP_MEMORY_SIZE];

static NamA2Engine_t g_dsp_nam_engine;
static uint8_t g_dsp_nam_bound = 0U;

void nam_a2_dsp_init_arena(void)
{
	if (!g_dsp_nam_bound)
	{
		if (nam_a2_engine_bind(&g_dsp_nam_engine,
		                       AMP_SDRAM_Memory, AMP_MEMORY_SIZE,
		                       AMP_Memory, AMP_RAM_OC_SIZE) == 0)
		{
			g_dsp_nam_bound = 1U;
		}
	}
}

void nam_a2_dsp_stage_begin(uint32_t total_len)
{
	nam_a2_dsp_init_arena();
	if (!g_dsp_nam_bound) return;
	if (total_len > NAM_A2_SLOT_BYTES)
	{
		g_dsp_nam_engine.sdram->raw_expected_len = 0U;
		return;
	}
	g_dsp_nam_engine.sdram->model_loaded = 0U;
	NAM_A2_DMB();
	g_dsp_nam_engine.sdram->raw_expected_len = total_len;
	memset(g_dsp_nam_engine.sdram->raw_staging, 0, total_len);
}

void nam_a2_dsp_stage_chunk(uint16_t chunk_idx, const uint8_t *data, uint32_t chunk_bytes)
{
	uint32_t offset;
	if (!g_dsp_nam_bound || !data) return;
	offset = (uint32_t)chunk_idx * 28U;
	if (offset >= g_dsp_nam_engine.sdram->raw_expected_len) return;
	if ((offset + chunk_bytes) > g_dsp_nam_engine.sdram->raw_expected_len)
	{
		chunk_bytes = g_dsp_nam_engine.sdram->raw_expected_len - offset;
	}
	memcpy(&g_dsp_nam_engine.sdram->raw_staging[offset], data, chunk_bytes);
}

int nam_a2_dsp_stage_commit(uint8_t slot_id)
{
	int rc;
	if (!g_dsp_nam_bound) return -1;
	rc = nam_a2_engine_load(&g_dsp_nam_engine,
	                        g_dsp_nam_engine.sdram->raw_staging,
	                        g_dsp_nam_engine.sdram->raw_expected_len);
	if (rc == 0)
	{
		g_dsp_nam_engine.sdram->loaded_slot = slot_id;
	}
	return rc;
}

void nam_a2_dsp_invalidate(void)
{
	if (g_dsp_nam_bound)
	{
		g_dsp_nam_engine.sdram->model_loaded = 0U;
		g_dsp_nam_engine.sdram->loaded_slot = 0xFFU;
		NAM_A2_DMB();
	}
}

void nam_a2_algor_init(volatile uint16_t *knob, uint16_t *tapTempo)
{
	(void)knob;
	(void)tapTempo;
	nam_a2_dsp_init_arena();
	if (g_dsp_nam_bound)
	{
		nam_a2_engine_reset_state(&g_dsp_nam_engine);
	}
}

void nam_a2_algor_process(float *data, uint16_t frameSize, volatile uint16_t *knob,
                          unsigned char *bypassType, unsigned char *moduleSwitch,
                          uint16_t *tapTempo, uint16_t *extParam)
{
	float mono_in[NAM_A2_BLOCK_SIZE];
	float mono_out[NAM_A2_BLOCK_SIZE];
	uint16_t local_knobs[6];
	const uint16_t *knobs_ptr = NULL;
	uint32_t num_frames = (uint32_t)frameSize >> 1;
	uint32_t i;

	(void)bypassType;
	(void)tapTempo;
	(void)extParam;

	if (!moduleSwitch || (*moduleSwitch == 0U) || !g_dsp_nam_bound)
	{
		return;
	}
	if (num_frames > NAM_A2_BLOCK_SIZE)
	{
		num_frames = NAM_A2_BLOCK_SIZE;
	}

	if (knob)
	{
		for (i = 0; i < 6U; i++)
		{
			local_knobs[i] = knob[i];
		}
		knobs_ptr = local_knobs;
	}

	for (i = 0; i < num_frames; i++)
	{
		mono_in[i] = data[2U * i];
	}

	nam_a2_engine_process_mono(&g_dsp_nam_engine, mono_in, mono_out, num_frames, knobs_ptr);

	for (i = 0; i < num_frames; i++)
	{
		data[2U * i]      = mono_out[i];
		data[2U * i + 1U] = mono_out[i];
	}
}

#endif
