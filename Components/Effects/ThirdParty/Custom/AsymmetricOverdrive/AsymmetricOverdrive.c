#include "AsymmetricOverdrive.h"
#include "../common.h"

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
