#include "FDNReverb.h"
#include "../common.h"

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
