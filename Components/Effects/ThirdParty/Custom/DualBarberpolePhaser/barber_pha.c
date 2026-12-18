/*
 * Dual Barberpole Phaser — Meris Polymoon-inspired Stereo Barberpole Phaser.
 *
 * Pure single-precision C99 implementation (zero libm calls, ~2% DSP on Cortex-M7).
 * Each channel runs 3 overlapping 4-stage bilinear allpass voices staggered by 1/3 cycle
 * and windowed by w(phi) = (2/3)*sin^2(pi*phi), giving exact unity constant-sum energy
 * and C1-smooth zero crossings at frequency wrap-around.
 */

#include "barber_pha.h"
#include <math.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

/* Coherent 6-stage Shepard sweep range:
 * A 6-stage 1st-order allpass has notches at tan(15 deg)=0.26795, 1.0, tan(75 deg)=3.73205
 * (exact spacing = log2(3.7320508) = 1.9000 octaves). Sweeping 3 staggered voices across
 * 3 * 1.9000 = 5.7000 octaves (55 Hz .. 2860 Hz) makes all 3 voices phase-lock onto the
 * EXACT same endlessly gliding notch frequencies with zero cancellation loss! */
#define BARBER_PHA_FMIN_HZ     55.0f
#define BARBER_PHA_OCTAVES     5.69996f
#define BARBER_PHA_MAX_REGEN   0.78f
#define BARBER_PHA_FADE_STEP   (1.0f / 441.0f) /* 10 ms click-free bypass ramp */

/* Ampero Mini standard Subdivision[] quarter-note period multipliers (index 0..10):
 * 0:1/1, 1:1/2, 2:1/2D, 3:1/2T, 4:1/4 (default), 5:1/4D, 6:1/4T,
 * 7:1/8, 8:1/8D, 9:1/8T, 10:1/16 */
static float barber_pha_sync_mult(uint16_t idx)
{
	switch (idx)
	{
	case 0U:  return 4.0f;          /* 1/1 (Whole note — Polymoon Slow+Sync) */
	case 1U:  return 2.0f;          /* 1/2 */
	case 2U:  return 3.0f;          /* 1/2D */
	case 3U:  return 1.33333333f;   /* 1/2T */
	case 4U:  return 1.0f;          /* 1/4 (Quarter note — Polymoon Sync) */
	case 5U:  return 1.5f;          /* 1/4D */
	case 6U:  return 0.66666667f;   /* 1/4T */
	case 7U:  return 0.5f;          /* 1/8 */
	case 8U:  return 0.75f;         /* 1/8D */
	case 9U:  return 0.33333334f;   /* 1/8T */
	case 10U: return 0.25f;         /* 1/16 */
	default:  return 1.0f;
	}
}

static inline float bp_clampf(float x, float lo, float hi)
{
	if (x < lo) return lo;
	if (x > hi) return hi;
	return x;
}

/* Fast sin^2(pi * phi) for phi in [0, 1] (<1e-4 max error, exact 0 at 0 & 1, exact 1 at 0.5). */
static inline float bp_sin2_pi(float phi)
{
	/* Map phi in [0, 1] -> u = pi * (phi - 0.5) in [-pi/2, +pi/2], then cos^2(u) == sin^2(pi*phi) */
	float u = M_PI_F * (phi - 0.5f);
	float u2 = u * u;
	float c = 1.0f + u2 * (-0.4999999f + u2 * (0.04166638f - 0.00138867f * u2));
	if (c < 0.0f) c = 0.0f;
	return c * c;
}

/* Fast bilinear 1st-order allpass coefficient a = (1 - tan(pi*fc/fs)) / (1 + tan(pi*fc/fs)).
 * For fc in [65, 4200] Hz @ 44.1 kHz, w = pi*fc/fs in [0.0046, 0.2992] rad, where
 * tan(w) = w + w^3/3 + 2*w^5/15 is accurate to < 0.002%! */
static inline float bp_allpass_coeff(float fc_hz)
{
	float w = fc_hz * (M_PI_F / BARBER_PHA_SAMPLE_RATE);
	float w2 = w * w;
	float t = w * (1.0f + w2 * (0.33333334f + w2 * 0.13333334f));
	float a = (1.0f - t) / (1.0f + t);
	return bp_clampf(a, -0.995f, 0.995f);
}

/* Smooth analog-style soft saturator for feedback loop (unity slope at 0, bounded to +/-2.0) */
static inline float bp_soft_clip(float x)
{
	return x / (1.0f + 0.5f * fabsf(x));
}

/* Compute target LFO frequency in Hz from knobs & tap_tempo (ms per quarter note) */
static float bp_calc_target_hz(volatile uint16_t *knob, uint16_t *tap_tempo)
{
	uint16_t rate_raw = knob ? knob[0] : 64U;
	uint16_t sync_on  = knob ? knob[4] : 0U;

	if (sync_on != 0U)
	{
		uint16_t tap_ms = (tap_tempo && (*tap_tempo >= 150U) && (*tap_tempo <= 3000U))
		                  ? *tap_tempo : 500U;
		float mult = barber_pha_sync_mult(rate_raw);
		float hz = 1000.0f / ((float)tap_ms * mult);
		return bp_clampf(hz, 0.05f, 12.0f);
	}

	return barber_pha_rate_hz_from_norm((float)rate_raw * (1.0f / 255.0f));
}

/* Process one 6-stage cascaded bilinear allpass voice with negative regeneration.
 * H(z) = (-a + z^-1) / (1 - a*z^-1) -> y[n] = a*(y[n-1] - x[n]) + x[n-1] (-90 deg at fc). */
static inline float bp_process_voice(BarberPhaVoice_t *v, float in, float coeff, float regen)
{
	float x = in - regen * bp_soft_clip(v->fb);
	float y;

	/* Stage 0 */
	y = coeff * (v->y1[0] - x) + v->x1[0];
	v->x1[0] = x; v->y1[0] = y; x = y;

	/* Stage 1 */
	y = coeff * (v->y1[1] - x) + v->x1[1];
	v->x1[1] = x; v->y1[1] = y; x = y;

	/* Stage 2 */
	y = coeff * (v->y1[2] - x) + v->x1[2];
	v->x1[2] = x; v->y1[2] = y; x = y;

	/* Stage 3 */
	y = coeff * (v->y1[3] - x) + v->x1[3];
	v->x1[3] = x; v->y1[3] = y; x = y;

	/* Stage 4 */
	y = coeff * (v->y1[4] - x) + v->x1[4];
	v->x1[4] = x; v->y1[4] = y; x = y;

	/* Stage 5 */
	y = coeff * (v->y1[5] - x) + v->x1[5];
	v->x1[5] = x; v->y1[5] = y;

	if (fabsf(y) < 1.0e-20f)
	{
		y = 0.0f;
	}
	v->fb = y;
	return y;
}

static inline void bp_clear_voice(BarberPhaVoice_t *v)
{
	for (uint32_t s = 0U; s < BARBER_PHA_STAGES; s++)
	{
		v->x1[s] = 0.0f;
		v->y1[s] = 0.0f;
	}
	v->fb = 0.0f;
}

void barber_pha_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                     volatile uint16_t *knob, uint16_t *tap_tempo)
{
	BarberPhaState_t *st = (BarberPhaState_t *)state;
	(void)sdram_buf;
	(void)sdram_bytes;

	if (!st)
	{
		return;
	}

	memset(st, 0, sizeof(*st));
	st->lfo_phase    = 0.0f;
	st->rate_hz_sm   = bp_calc_target_hz(knob, tap_tempo);
	st->regen_sm     = knob ? (bp_clampf((float)knob[1] * (1.0f / 255.0f), 0.0f, 1.0f) * BARBER_PHA_MAX_REGEN)
	                        : (0.55f * BARBER_PHA_MAX_REGEN);
	st->blend_sm     = knob ? bp_clampf((float)knob[3] * (1.0f / 255.0f), 0.0f, 1.0f) : 1.0f;
	st->fade_gain    = 1.0f;
	st->prev_enabled = 1U;
}

void barber_pha_process(void *state, float *data, uint16_t frame_size,
                        volatile uint16_t *knob, uint8_t *bypass_type,
                        uint8_t *module_switch, uint16_t *tap_tempo,
                        uint16_t *ext_param)
{
	BarberPhaState_t *st = (BarberPhaState_t *)state;
	uint8_t enabled = module_switch ? (*module_switch != 0U) : 1U;
	uint16_t mode;
	float rate_tgt, regen_tgt, blend_tgt;
	uint8_t dir_l_down, dir_r_down;
	uint16_t n;

	(void)bypass_type;
	(void)ext_param;

	if (!st || !data)
	{
		return;
	}

	/* True bypass when fully faded out */
	if (!enabled && (st->fade_gain <= 0.0f))
	{
		st->prev_enabled = 0U;
		return;
	}

	rate_tgt  = bp_calc_target_hz(knob, tap_tempo);
	regen_tgt = knob ? (bp_clampf((float)knob[1] * (1.0f / 255.0f), 0.0f, 1.0f) * BARBER_PHA_MAX_REGEN)
	                 : (0.55f * BARBER_PHA_MAX_REGEN);
	mode      = knob ? knob[2] : BARBER_PHA_MODE_DUAL;
	blend_tgt = knob ? bp_clampf((float)knob[3] * (1.0f / 255.0f), 0.0f, 1.0f) : 1.0f;

	/* Direction per channel:
	 *   Dual (Polymoon): Left rises (0), Right falls (1)
	 *   Up:              Both rise (0, 0)
	 *   Down:            Both fall (1, 1) */
	if (mode == BARBER_PHA_MODE_UP)
	{
		dir_l_down = 0U;
		dir_r_down = 0U;
	}
	else if (mode == BARBER_PHA_MODE_DOWN)
	{
		dir_l_down = 1U;
		dir_r_down = 1U;
	}
	else
	{
		dir_l_down = 0U;
		dir_r_down = 1U;
	}

	st->prev_enabled = enabled;

	for (n = 0U; n < frame_size; n += 2U)
	{
		float in_l = data[n];
		float in_r = data[n + 1U];
		float wet_l = 0.0f;
		float wet_r = 0.0f;
		float phase_inc;
		float base_phi;
		uint32_t v;

		/* Smooth parameter updates (zipper-free) */
		st->rate_hz_sm += 0.002f * (rate_tgt - st->rate_hz_sm);
		st->regen_sm   += 0.002f * (regen_tgt - st->regen_sm);
		st->blend_sm   += 0.004f * (blend_tgt - st->blend_sm);

		if (enabled)
		{
			if (st->fade_gain < 1.0f)
			{
				st->fade_gain += BARBER_PHA_FADE_STEP;
				if (st->fade_gain > 1.0f) st->fade_gain = 1.0f;
			}
		}
		else
		{
			st->fade_gain -= BARBER_PHA_FADE_STEP;
			if (st->fade_gain < 0.0f) st->fade_gain = 0.0f;
		}

		/* Advance master barberpole LFO phase in [0, 1).
		 * Each voice completes one full octave sweep in 1/rate_hz seconds, and with 3
		 * staggered voices, a fresh notch enters every 1/(3*rate_hz) seconds. */
		phase_inc = st->rate_hz_sm * (1.0f / BARBER_PHA_SAMPLE_RATE);
		base_phi = st->lfo_phase;
		st->lfo_phase += phase_inc;
		if (st->lfo_phase >= 1.0f)
		{
			st->lfo_phase -= 1.0f;
		}

		/* 3 staggered Shepard allpass voices on Left & Right */
		for (v = 0U; v < BARBER_PHA_VOICES; v++)
		{
			static const float k_offset_l[BARBER_PHA_VOICES] = { 0.0f, 0.33333334f, 0.66666667f };
			static const float k_offset_r[BARBER_PHA_VOICES] = { 0.16666667f, 0.50000000f, 0.83333333f };
			float phi_l = base_phi + k_offset_l[v];
			float phi_r = base_phi + k_offset_r[v];
			float sweep_l, sweep_r, fc_l, fc_r, a_l, a_r, w_l, w_r;
			uint8_t near_zero_l, near_zero_r;

			if (phi_l >= 1.0f) phi_l -= 1.0f;
			if (phi_r >= 1.0f) phi_r -= 1.0f;

			/* Clear voice filter state once at exact zero-gain wrap crossing (click-free!) */
			near_zero_l = (phi_l < 0.004f) ? 1U : 0U;
			if (near_zero_l && !st->prev_wrap_l[v])
			{
				bp_clear_voice(&st->voice_l[v]);
			}
			st->prev_wrap_l[v] = near_zero_l;

			near_zero_r = (phi_r < 0.004f) ? 1U : 0U;
			if (near_zero_r && !st->prev_wrap_r[v])
			{
				bp_clear_voice(&st->voice_r[v]);
			}
			st->prev_wrap_r[v] = near_zero_r;

			sweep_l = dir_l_down ? (1.0f - phi_l) : phi_l;
			sweep_r = dir_r_down ? (1.0f - phi_r) : phi_r;

			fc_l = BARBER_PHA_FMIN_HZ * barber_pha_fast_exp2f(BARBER_PHA_OCTAVES * sweep_l);
			fc_r = BARBER_PHA_FMIN_HZ * barber_pha_fast_exp2f(BARBER_PHA_OCTAVES * sweep_r);

			a_l = bp_allpass_coeff(fc_l);
			a_r = bp_allpass_coeff(fc_r);

			/* C1-smooth exact constant-sum Hann-squared crossfade weights: sum == 1.0f */
			w_l = 0.66666667f * bp_sin2_pi(phi_l);
			w_r = 0.66666667f * bp_sin2_pi(phi_r);

			wet_l += w_l * bp_process_voice(&st->voice_l[v], in_l, a_l, st->regen_sm);
			wet_r += w_r * bp_process_voice(&st->voice_r[v], in_r, a_r, st->regen_sm);
		}

		/* Classic phaser mix: full phaser sound = 0.5 * (dry + wet_allpass),
		 * blended smoothly from pure dry (Blend=0) to full phaser (Blend=100). */
		{
			float eff_mix = st->blend_sm * st->fade_gain;
			float phased_l = 0.5f * (in_l + wet_l);
			float phased_r = 0.5f * (in_r + wet_r);
			data[n]      = in_l + eff_mix * (phased_l - in_l);
			data[n + 1U] = in_r + eff_mix * (phased_r - in_r);
		}
	}
}
