#include "DualTapeDelay.h"
#include "../common.h"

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
