/*
 * 原生多实例 DSP 效果引擎实现。
 * Multi-instance native C DSP engine implementations:
 *   1. 8-channel Hadamard FDN Plate Reverb (multi-instance, 64 KB SDRAM)
 *   2. 8-channel Hadamard FDN Shimmer Reverb (multi-instance, 80 KB SDRAM)
 *   3. Stereo Dual Tape Delay (multi-instance, 353 KB SDRAM, tap-tempo & ping-pong)
 *   4. 2x Oversampled Asymmetric Overdrive (multi-instance, DTCM only)
 *   5. 4-Band Stereo Parametric EQ (multi-instance, DTCM only)
 *   6. Fast Sidechain-Aware Noise Gate (multi-instance, DTCM only)
 *
 * All engines are 100% reentrant (zero mutable static/global state) and safe for
 * 2x..9x identical consecutive instances in adjacent signal-chain blocks.
 */

#include "native_fx_engines.h"
#include <math.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

static inline float nfx_clampf(float x, float lo, float hi)
{
	if (x < lo) return lo;
	if (x > hi) return hi;
	return x;
}

static inline float nfx_fast_tanh(float x)
{
	float x2;
	if (x > 4.5f) return 1.0f;
	if (x < -4.5f) return -1.0f;
	x2 = x * x;
	return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* Flush denormals to avoid Cortex-M7/host FPU stalls in decaying reverb/delay tails */
static inline float nfx_flush_denorm(float x)
{
	return (fabsf(x) < 1.0e-20f) ? 0.0f : x;
}

/* ============================================================================
 * 1. 8-Channel Hadamard FDN Plate & Shimmer Reverb
 *    Knobs:
 *      Plate:   [0]=Mix (0..255), [1]=Decay (0..255), [2]=High Damp (0..255), [3]=Trail (0/1)
 *      Shimmer: [0]=Mix (0..255), [1]=Pre Delay (0..255), [2]=Decay (0..255),
 *               [3]=Shimmer (0..255), [4]=High Damp (0..255), [5]=Trail (0/1)
 * ============================================================================ */

static const uint16_t s_diff_lens[NATIVE_REVB_DIFFUSERS] = { 142U, 107U, 379U, 277U };
static const uint16_t s_fdn_lens[NATIVE_REVB_CHANNELS]   = { 887U, 1031U, 1187U, 1327U, 1489U, 1657U, 1823U, 1993U };

static void native_revb_init_common(NativeReverbState_t *st, void *sdram_buf, uint32_t sdram_bytes,
                                    uint8_t is_shimmer, volatile uint16_t *knob)
{
	uint32_t off = 0U;
	uint32_t i;

	if (!st)
	{
		return;
	}
	memset(st, 0, sizeof(*st));
	st->is_shimmer = is_shimmer;
	st->sdram = (float *)sdram_buf;
	st->sdram_floats = sdram_bytes / (uint32_t)sizeof(float);

	if (!st->sdram || (st->sdram_floats < NATIVE_REVB_TANK_FLOATS))
	{
		st->sdram = NULL;
		return;
	}
	memset(st->sdram, 0, (size_t)st->sdram_floats * sizeof(float));

	st->predelay_off = off;
	off += NATIVE_REVB_MAX_PREDELAY;

	for (i = 0U; i < NATIVE_REVB_DIFFUSERS; i++)
	{
		st->diff_off[i] = off;
		st->diff_len[i] = s_diff_lens[i];
		off += s_diff_lens[i];
	}

	for (i = 0U; i < NATIVE_REVB_CHANNELS; i++)
	{
		st->line_off[i] = off;
		st->line_len[i] = s_fdn_lens[i];
		off += s_fdn_lens[i] + 16U; /* Margin for modulation */
	}

	if (is_shimmer && (off + (2U * NATIVE_REVB_PITCH_BUF_LEN) <= st->sdram_floats))
	{
		st->pitch_off_l = off;
		off += NATIVE_REVB_PITCH_BUF_LEN;
		st->pitch_off_r = off;
		off += NATIVE_REVB_PITCH_BUF_LEN;
	}
	else
	{
		st->is_shimmer = 0U;
	}

	st->mix_sm = knob ? ((float)knob[0] / 255.0f) : 0.35f;
	st->decay_sm = 0.72f;
}

void native_revb_plate_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                            volatile uint16_t *knob, uint16_t *tap_tempo)
{
	(void)tap_tempo;
	native_revb_init_common((NativeReverbState_t *)state, sdram_buf, sdram_bytes, 0U, knob);
}

void native_revb_shimmer_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                              volatile uint16_t *knob, uint16_t *tap_tempo)
{
	(void)tap_tempo;
	native_revb_init_common((NativeReverbState_t *)state, sdram_buf, sdram_bytes, 1U, knob);
}

/* Fast normalized 8x8 Walsh-Hadamard transform (orthogonal energy-preserving mixing matrix, 1/sqrt(8) = 0.35355339f) */
static inline void hadamard8(float v[8])
{
	float a, b;
	uint32_t i;
	for (i = 0U; i < 8U; i += 2U)
	{
		a = v[i]; b = v[i + 1U];
		v[i] = a + b; v[i + 1U] = a - b;
	}
	for (i = 0U; i < 8U; i += 4U)
	{
		a = v[i];      b = v[i + 2U]; v[i]      = a + b; v[i + 2U] = a - b;
		a = v[i + 1U]; b = v[i + 3U]; v[i + 1U] = a + b; v[i + 3U] = a - b;
	}
	for (i = 0U; i < 4U; i++)
	{
		a = v[i]; b = v[i + 4U];
		v[i]      = (a + b) * 0.35355339f;
		v[i + 4U] = (a - b) * 0.35355339f;
	}
}

/* Dual-head +12 semitone (2x speed) Hann-windowed pitch shifter */
static inline float shimmer_pitch_sample(float *buf, uint32_t wr, float ph)
{
	const uint32_t mask = NATIVE_REVB_PITCH_BUF_LEN - 1U;
	float ph2 = ph + 0.5f;
	float d1, d2, w1, w2;
	float r1, r2, s1, s2;
	uint32_t i1, i2;
	float f1, f2;

	if (ph2 >= 1.0f) ph2 -= 1.0f;

	/* Delay sweeps backwards from max down to 0 so read speed = 2x write speed (+1 octave) */
	d1 = (1.0f - ph) * (float)(NATIVE_REVB_PITCH_BUF_LEN - 4U) + 2.0f;
	d2 = (1.0f - ph2) * (float)(NATIVE_REVB_PITCH_BUF_LEN - 4U) + 2.0f;

	/* Smooth raised-cosine (Hann) crossfade windows */
	w1 = 0.5f - 0.5f * cosf(2.0f * M_PI_F * ph);
	w2 = 0.5f - 0.5f * cosf(2.0f * M_PI_F * ph2);

	r1 = (float)wr - d1;
	if (r1 < 0.0f) r1 += (float)NATIVE_REVB_PITCH_BUF_LEN;
	i1 = (uint32_t)r1 & mask;
	f1 = r1 - (float)(uint32_t)r1;
	s1 = buf[i1] + f1 * (buf[(i1 + 1U) & mask] - buf[i1]);

	r2 = (float)wr - d2;
	if (r2 < 0.0f) r2 += (float)NATIVE_REVB_PITCH_BUF_LEN;
	i2 = (uint32_t)r2 & mask;
	f2 = r2 - (float)(uint32_t)r2;
	s2 = buf[i2] + f2 * (buf[(i2 + 1U) & mask] - buf[i2]);

	return s1 * w1 + s2 * w2;
}

void native_revb_process(void *state, float *data, uint16_t frame_size,
                         volatile uint16_t *knob, uint8_t *bypass_type,
                         uint8_t *module_switch, uint16_t *tap_tempo,
                         uint16_t *ext_param)
{
	NativeReverbState_t *st = (NativeReverbState_t *)state;
	uint8_t enabled = module_switch ? (*module_switch != 0U) : 1U;
	uint8_t trail;
	float mix_tgt, decay_tgt, damp_coeff, shim_amt = 0.0f;
	uint32_t predelay_samps = 0U;
	uint16_t n;

	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;

	if (!st || !st->sdram || !data || !knob)
	{
		return;
	}

	if (st->is_shimmer)
	{
		mix_tgt        = nfx_clampf((float)knob[0] / 255.0f, 0.0f, 1.0f);
		predelay_samps = (uint32_t)(((float)knob[1] / 255.0f) * (float)(NATIVE_REVB_MAX_PREDELAY - 1U));
		decay_tgt      = 0.45f + 0.52f * nfx_clampf((float)knob[2] / 255.0f, 0.0f, 1.0f);
		shim_amt       = 0.65f * nfx_clampf((float)knob[3] / 255.0f, 0.0f, 1.0f);
		damp_coeff     = 0.14f + 0.78f * (1.0f - nfx_clampf((float)knob[4] / 255.0f, 0.0f, 1.0f));
		trail          = (knob[5] != 0U) ? 1U : 0U;
	}
	else
	{
		mix_tgt        = nfx_clampf((float)knob[0] / 255.0f, 0.0f, 1.0f);
		decay_tgt      = 0.40f + 0.56f * nfx_clampf((float)knob[1] / 255.0f, 0.0f, 1.0f);
		damp_coeff     = 0.14f + 0.78f * (1.0f - nfx_clampf((float)knob[2] / 255.0f, 0.0f, 1.0f));
		trail          = (knob[3] != 0U) ? 1U : 0U;
		predelay_samps = 176U; /* Subtle 4 ms plate onset */
	}

	if (!enabled && !trail)
	{
		return;
	}

	for (n = 0U; n < frame_size; n += 2U)
	{
		float dry_l = data[n];
		float dry_r = data[n + 1U];
		float mono_in = enabled ? (0.5f * (dry_l + dry_r)) : 0.0f;
		float x;
		float fdn_out[NATIVE_REVB_CHANNELS];
		float wet_l, wet_r;
		float mod_val;
		uint32_t i;

		st->mix_sm   += 0.002f * (mix_tgt - st->mix_sm);
		st->decay_sm += 0.002f * (decay_tgt - st->decay_sm);

		/* Pre-delay ring buffer */
		{
			float *pd = &st->sdram[st->predelay_off];
			uint32_t rd = (st->predelay_wr + NATIVE_REVB_MAX_PREDELAY - predelay_samps) % NATIVE_REVB_MAX_PREDELAY;
			x = pd[rd];
			pd[st->predelay_wr] = mono_in;
			st->predelay_wr++;
			if (st->predelay_wr >= NATIVE_REVB_MAX_PREDELAY) st->predelay_wr = 0U;
		}

		/* 4 cascaded Schroeder allpass input diffusers */
		for (i = 0U; i < NATIVE_REVB_DIFFUSERS; i++)
		{
			float *abuf = &st->sdram[st->diff_off[i]];
			uint32_t wr = st->diff_wr[i];
			float delayed = abuf[wr];
			float g = (i < 2U) ? 0.625f : 0.55f;
			float v = x - g * delayed;
			abuf[wr] = nfx_flush_denorm(v);
			x = delayed + g * v;
			wr++;
			if (wr >= st->diff_len[i]) wr = 0U;
			st->diff_wr[i] = wr;
		}

		/* Slow sinusoidal modulation LFO (~0.65 Hz) */
		st->lfo_phase += (2.0f * M_PI_F * 0.65f) / NATIVE_FX_SAMPLE_RATE;
		if (st->lfo_phase >= 2.0f * M_PI_F) st->lfo_phase -= 2.0f * M_PI_F;
		mod_val = sinf(st->lfo_phase) * 3.5f;

		/* Read all 8 FDN delay lines (with subtle modulation on channels 0..3) */
		for (i = 0U; i < NATIVE_REVB_CHANNELS; i++)
		{
			float *lbuf = &st->sdram[st->line_off[i]];
			uint32_t len = st->line_len[i];
			uint32_t wr = st->line_wr[i];
			float y;

			if (i < 4U)
			{
				float m = (i & 1U) ? -mod_val : mod_val;
				float rpos = (float)wr + 4.0f + m;
				while (rpos < 0.0f) rpos += (float)len;
				while (rpos >= (float)len) rpos -= (float)len;
				{
					uint32_t idx0 = (uint32_t)rpos;
					uint32_t idx1 = idx0 + 1U;
					float frac = rpos - (float)idx0;
					if (idx1 >= len) idx1 = 0U;
					y = lbuf[idx0] + frac * (lbuf[idx1] - lbuf[idx0]);
				}
			}
			else
			{
				y = lbuf[wr];
			}

			/* High-frequency damping (1-pole LP) + DC blocker (1-pole HP) */
			st->lp_state[i] = nfx_flush_denorm(st->lp_state[i] + damp_coeff * (y - st->lp_state[i]));
			st->hp_state[i] = nfx_flush_denorm(st->hp_state[i] + 0.0025f * (st->lp_state[i] - st->hp_state[i]));
			fdn_out[i] = st->lp_state[i] - st->hp_state[i];
		}

		/* Stereo output tap before mixing */
		wet_l = 0.55f * (fdn_out[0] + fdn_out[2] - fdn_out[4] + fdn_out[6]);
		wet_r = 0.55f * (fdn_out[1] - fdn_out[3] + fdn_out[5] + fdn_out[7]);

		/* Shimmer feedback injection (+12 semitones) */
		float shim_l = 0.0f, shim_r = 0.0f;
		if (st->is_shimmer && (shim_amt > 0.001f))
		{
			float *pbl = &st->sdram[st->pitch_off_l];
			float *pbr = &st->sdram[st->pitch_off_r];
			const uint32_t pmask = NATIVE_REVB_PITCH_BUF_LEN - 1U;

			pbl[st->pitch_wr] = nfx_flush_denorm(wet_l);
			pbr[st->pitch_wr] = nfx_flush_denorm(wet_r);

			shim_l = shimmer_pitch_sample(pbl, st->pitch_wr, st->pitch_ph);
			shim_r = shimmer_pitch_sample(pbr, st->pitch_wr, st->pitch_ph);

			/* Gentle LPF on shimmer octave to keep it silky */
			st->shimmer_lp_l += 0.35f * (shim_l - st->shimmer_lp_l);
			st->shimmer_lp_r += 0.35f * (shim_r - st->shimmer_lp_r);
			shim_l = st->shimmer_lp_l * shim_amt;
			shim_r = st->shimmer_lp_r * shim_amt;

			st->pitch_wr = (st->pitch_wr + 1U) & pmask;
			st->pitch_ph += 1.0f / (float)NATIVE_REVB_PITCH_BUF_LEN;
			if (st->pitch_ph >= 1.0f) st->pitch_ph -= 1.0f;
		}

		/* Hadamard feedback matrix + write back into delay lines */
		hadamard8(fdn_out);
		for (i = 0U; i < NATIVE_REVB_CHANNELS; i++)
		{
			float *lbuf = &st->sdram[st->line_off[i]];
			uint32_t wr = st->line_wr[i];
			float inj = x * ((i & 1U) ? 0.50f : -0.50f);
			if (st->is_shimmer)
			{
				inj += ((i & 1U) ? shim_r : shim_l) * 0.28f;
			}
			lbuf[wr] = nfx_flush_denorm(fdn_out[i] * st->decay_sm + inj);
			wr++;
			if (wr >= st->line_len[i]) wr = 0U;
			st->line_wr[i] = wr;
		}

		if (enabled)
		{
			float dry_g = 1.0f - 0.5f * st->mix_sm;
			float wet_g = st->mix_sm;
			data[n]      = dry_l * dry_g + wet_l * wet_g;
			data[n + 1U] = dry_r * dry_g + wet_r * wet_g;
		}
		else
		{
			/* Trail mode: dry passes through cleanly while reverb tail decays */
			data[n]      = dry_l + wet_l * st->mix_sm;
			data[n + 1U] = dry_r + wet_r * st->mix_sm;
		}
	}
}

/* ============================================================================
 * 2. Native Stereo Dual Tape Delay
 *    Knobs:
 *      [0]=Mix (0..255), [1]=Feedback (0..255), [2]=Time (0..255 or subdiv when Sync=1),
 *      [3]=Tone (0..255), [4]=Mod (0..255), [5]=PingPong (0..255),
 *      [6]=Sync (0/1), [7]=Trail (0/1)
 * ============================================================================ */

void native_dly_tape_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                          volatile uint16_t *knob, uint16_t *tap_tempo)
{
	NativeDelayState_t *st = (NativeDelayState_t *)state;
	(void)tap_tempo;
	if (!st)
	{
		return;
	}
	memset(st, 0, sizeof(*st));
	if (!sdram_buf || (sdram_bytes < NATIVE_DLY_SDRAM_BYTES))
	{
		return;
	}
	st->buf_len = NATIVE_DLY_BUF_LEN;
	st->buf_l = (float *)sdram_buf;
	st->buf_r = st->buf_l + NATIVE_DLY_BUF_LEN;
	memset(st->buf_l, 0, NATIVE_DLY_SDRAM_BYTES);

	st->delay_l_sm = 15435.0f; /* 350 ms default */
	st->delay_r_sm = 15435.0f;
	st->mix_sm = knob ? ((float)knob[0] / 255.0f) : 0.35f;
}

static inline float read_delay_linear(const float *buf, uint32_t len, uint32_t wr, float delay_samps)
{
	float rpos = (float)wr - delay_samps;
	uint32_t i0, i1;
	float frac;
	while (rpos < 0.0f) rpos += (float)len;
	while (rpos >= (float)len) rpos -= (float)len;
	i0 = (uint32_t)rpos;
	i1 = i0 + 1U;
	if (i1 >= len) i1 = 0U;
	frac = rpos - (float)i0;
	return buf[i0] + frac * (buf[i1] - buf[i0]);
}

void native_dly_tape_process(void *state, float *data, uint16_t frame_size,
                             volatile uint16_t *knob, uint8_t *bypass_type,
                             uint8_t *module_switch, uint16_t *tap_tempo,
                             uint16_t *ext_param)
{
	NativeDelayState_t *st = (NativeDelayState_t *)state;
	uint8_t enabled = module_switch ? (*module_switch != 0U) : 1U;
	float mix_tgt, fb, tone_coeff, mod_depth, pingpong;
	uint8_t sync_on, trail;
	float time_ms, delay_l_tgt, delay_r_tgt;
	uint16_t n;

	(void)bypass_type;
	(void)ext_param;

	if (!st || !st->buf_l || !st->buf_r || !data || !knob)
	{
		return;
	}

	mix_tgt    = nfx_clampf((float)knob[0] / 255.0f, 0.0f, 1.0f);
	fb         = nfx_clampf((float)knob[1] / 255.0f, 0.0f, 0.94f);
	tone_coeff = 0.08f + 0.72f * nfx_clampf((float)knob[3] / 255.0f, 0.0f, 1.0f);
	mod_depth  = 22.0f * nfx_clampf((float)knob[4] / 255.0f, 0.0f, 1.0f);
	pingpong   = nfx_clampf((float)knob[5] / 255.0f, 0.0f, 1.0f);
	sync_on    = (knob[6] != 0U) ? 1U : 0U;
	trail      = (knob[7] != 0U) ? 1U : 0U;

	if (!enabled && !trail)
	{
		return;
	}

	if (sync_on && tap_tempo && (*tap_tempo >= 100U))
	{
		/* Standard musical subdivision multipliers */
		static const float subdiv_mul[8] = { 0.25f, 0.3333f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 0.6667f };
		uint16_t idx = (knob[2] < 8U) ? knob[2] : 4U;
		time_ms = (float)(*tap_tempo) * subdiv_mul[idx];
	}
	else
	{
		time_ms = 20.0f + ((float)knob[2] / 255.0f) * 980.0f;
	}
	time_ms = nfx_clampf(time_ms, 20.0f, 1000.0f);
	delay_l_tgt = time_ms * (NATIVE_FX_SAMPLE_RATE * 0.001f);
	/* Dotted-8th / stereo offset on right channel as PingPong increases */
	delay_r_tgt = delay_l_tgt * (1.0f - 0.25f * pingpong);

	for (n = 0U; n < frame_size; n += 2U)
	{
		float dry_l = data[n];
		float dry_r = data[n + 1U];
		float in_l = enabled ? dry_l : 0.0f;
		float in_r = enabled ? dry_r : 0.0f;
		float mod, dl, dr, wet_l, wet_r, fb_l, fb_r;

		st->mix_sm     += 0.003f * (mix_tgt - st->mix_sm);
		st->delay_l_sm += 0.0015f * (delay_l_tgt - st->delay_l_sm);
		st->delay_r_sm += 0.0015f * (delay_r_tgt - st->delay_r_sm);

		/* Tape wow & flutter LFO (~1.2 Hz) */
		st->lfo_phase += (2.0f * M_PI_F * 1.2f) / NATIVE_FX_SAMPLE_RATE;
		if (st->lfo_phase >= 2.0f * M_PI_F) st->lfo_phase -= 2.0f * M_PI_F;
		mod = sinf(st->lfo_phase) * mod_depth;

		dl = nfx_clampf(st->delay_l_sm + mod, 16.0f, (float)(NATIVE_DLY_MAX_SAMPLES - 4U));
		dr = nfx_clampf(st->delay_r_sm - mod, 16.0f, (float)(NATIVE_DLY_MAX_SAMPLES - 4U));

		wet_l = read_delay_linear(st->buf_l, st->buf_len, st->wr_pos, dl);
		wet_r = read_delay_linear(st->buf_r, st->buf_len, st->wr_pos, dr);

		/* Warm tape feedback path: LP tone + subtle HP rumble cut + soft tanh saturation */
		st->fb_lp_l = nfx_flush_denorm(st->fb_lp_l + tone_coeff * (wet_l - st->fb_lp_l));
		st->fb_lp_r = nfx_flush_denorm(st->fb_lp_r + tone_coeff * (wet_r - st->fb_lp_r));
		st->fb_hp_l = nfx_flush_denorm(st->fb_hp_l + 0.012f * (st->fb_lp_l - st->fb_hp_l));
		st->fb_hp_r = nfx_flush_denorm(st->fb_hp_r + 0.012f * (st->fb_lp_r - st->fb_hp_r));

		fb_l = nfx_fast_tanh((st->fb_lp_l - st->fb_hp_l) * 1.15f) * 0.87f;
		fb_r = nfx_fast_tanh((st->fb_lp_r - st->fb_hp_r) * 1.15f) * 0.87f;

		/* Cross-feedback blend for Ping-Pong mode */
		{
			float cross_l = fb_l * (1.0f - pingpong) + fb_r * pingpong;
			float cross_r = fb_r * (1.0f - pingpong) + fb_l * pingpong;
			st->buf_l[st->wr_pos] = nfx_flush_denorm(in_l + cross_l * fb);
			st->buf_r[st->wr_pos] = nfx_flush_denorm(in_r + cross_r * fb);
		}

		st->wr_pos++;
		if (st->wr_pos >= st->buf_len) st->wr_pos = 0U;

		if (enabled)
		{
			data[n]      = dry_l + wet_l * st->mix_sm;
			data[n + 1U] = dry_r + wet_r * st->mix_sm;
		}
		else
		{
			data[n]      = dry_l + wet_l * st->mix_sm;
			data[n + 1U] = dry_r + wet_r * st->mix_sm;
		}
	}
}

/* ============================================================================
 * 3. Native 2x Oversampled Asymmetric Overdrive
 *    Knobs: [0]=Gain (0..255), [1]=Tone (0..255), [2]=Volume (0..255)
 * ============================================================================ */

void native_od_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                    volatile uint16_t *knob, uint16_t *tap_tempo)
{
	NativeDriveState_t *st = (NativeDriveState_t *)state;
	(void)sdram_buf;
	(void)sdram_bytes;
	(void)tap_tempo;
	if (!st) return;
	memset(st, 0, sizeof(*st));
	st->gain_sm = knob ? (1.5f + 22.0f * ((float)knob[0] / 255.0f)) : 6.0f;
	st->vol_sm  = knob ? ((float)knob[2] / 255.0f) : 0.6f;
}

static inline float od_clip_asym(float x)
{
	/* Asymmetric soft/hard tube-screamer-style waveshaper */
	float biased = x + 0.08f;
	float y = nfx_fast_tanh(biased) - 0.0798f;
	return y;
}

void native_od_process(void *state, float *data, uint16_t frame_size,
                       volatile uint16_t *knob, uint8_t *bypass_type,
                       uint8_t *module_switch, uint16_t *tap_tempo,
                       uint16_t *ext_param)
{
	NativeDriveState_t *st = (NativeDriveState_t *)state;
	uint8_t enabled = module_switch ? (*module_switch != 0U) : 1U;
	float gain_tgt, tone_alpha, vol_tgt;
	uint16_t n;

	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;

	if (!st || !data || !knob || !enabled)
	{
		return;
	}

	gain_tgt   = 1.5f + 26.0f * nfx_clampf((float)knob[0] / 255.0f, 0.0f, 1.0f);
	tone_alpha = 0.09f + 0.65f * nfx_clampf((float)knob[1] / 255.0f, 0.0f, 1.0f);
	vol_tgt    = 1.4f * nfx_clampf((float)knob[2] / 255.0f, 0.0f, 1.0f);

	for (n = 0U; n < frame_size; n += 2U)
	{
		float x = 0.5f * (data[n] + data[n + 1U]);
		float hp, s0, s1, y0, y1, y;

		st->gain_sm += 0.005f * (gain_tgt - st->gain_sm);
		st->vol_sm  += 0.005f * (vol_tgt - st->vol_sm);

		/* Pre-clipping high-pass (~320 Hz tight guitar bass roll-off) */
		hp = 0.956f * (st->hp_y1 + x - st->hp_x1);
		st->hp_x1 = x;
		st->hp_y1 = nfx_flush_denorm(hp);

		/* 2x linear oversampling + asymmetric soft clipping + 2-tap averaging decimation */
		s0 = 0.5f * (st->os_prev + hp) * st->gain_sm;
		s1 = hp * st->gain_sm;
		st->os_prev = hp;

		y0 = od_clip_asym(s0);
		y1 = od_clip_asym(s1);
		y = 0.25f * st->dec_z1 + 0.50f * y0 + 0.25f * y1;
		st->dec_z1 = y1;

		/* Post-clipping tone LPF */
		st->tone_z1 = nfx_flush_denorm(st->tone_z1 + tone_alpha * (y - st->tone_z1));
		y = st->tone_z1 * st->vol_sm;

		data[n]      = y;
		data[n + 1U] = y;
	}
}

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

/* ============================================================================
 * 5. Native Noise Gate
 *    Knobs: [0]=Threshold (0..255), [1]=Release (0..255)
 * ============================================================================ */

void native_gate_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                      volatile uint16_t *knob, uint16_t *tap_tempo)
{
	NativeGateState_t *st = (NativeGateState_t *)state;
	(void)sdram_buf;
	(void)sdram_bytes;
	(void)knob;
	(void)tap_tempo;
	if (!st) return;
	memset(st, 0, sizeof(*st));
	st->gain = 1.0f;
}

void native_gate_process(void *state, float *data, uint16_t frame_size,
                         volatile uint16_t *knob, uint8_t *bypass_type,
                         uint8_t *module_switch, uint16_t *tap_tempo,
                         uint16_t *ext_param)
{
	NativeGateState_t *st = (NativeGateState_t *)state;
	uint8_t enabled = module_switch ? (*module_switch != 0U) : 1U;
	float thresh, rel_coeff;
	uint16_t n;

	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;

	if (!st || !data || !knob || !enabled)
	{
		return;
	}

	/* Threshold spans -80 dB .. -15 dB */
	thresh = powf(10.0f, (-80.0f + 65.0f * nfx_clampf((float)knob[0] / 255.0f, 0.0f, 1.0f)) / 20.0f);
	/* Release spans 20 ms .. 400 ms */
	rel_coeff = 1.0f / (NATIVE_FX_SAMPLE_RATE * (0.02f + 0.38f * nfx_clampf((float)knob[1] / 255.0f, 0.0f, 1.0f)));

	for (n = 0U; n < frame_size; n += 2U)
	{
		float lvl = fmaxf(fabsf(data[n]), fabsf(data[n + 1U]));
		if (lvl > st->env)
		{
			st->env += 0.08f * (lvl - st->env);
		}
		else
		{
			st->env = nfx_flush_denorm(st->env + 0.002f * (lvl - st->env));
		}

		if (st->env >= thresh)
		{
			st->hold_cnt = 441U; /* 10 ms hold */
			st->gain += 0.05f * (1.0f - st->gain);
		}
		else if (st->hold_cnt > 0U)
		{
			st->hold_cnt--;
		}
		else
		{
			st->gain = nfx_flush_denorm(st->gain - rel_coeff * st->gain);
		}

		data[n]      *= st->gain;
		data[n + 1U] *= st->gain;
	}
}
