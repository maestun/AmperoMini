#include "NoiseGate.h"
#include "../common.h"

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
