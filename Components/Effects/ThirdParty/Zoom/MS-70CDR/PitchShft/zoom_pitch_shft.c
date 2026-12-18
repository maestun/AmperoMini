/*
 * Zoom MS-70CDR Pitch SHFT — Interval-Adaptive Dual-Tap Pitch Shifter.
 *
 * Extracted from Zoom MS-70CDR firmware 2.1 (PTCHSHFT.ZDL / Fx_MOD_PitchSHFT).
 * Pure single-precision C99, zero libm calls, multi-instance safe.
 */

#include "zoom_pitch_shft.h"
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

#define ZPIT_MIN_DELAY        4.0f
#define ZPIT_PARAM_SMOOTH     0.00094518f  /* Exact Zoom 24 ms ramp */
#define ZPIT_SHIFT_SMOOTH     (1.0f / 705.6f) /* Exact Zoom 16 ms shift ramp */
#define ZPIT_FADE_STEP        (1.0f / 441.0f)

/* Exact Zoom MS-70CDR disp_prm_shift semitone map (26 entries: -12..+12, +24) */
static const int8_t k_zpit_semitones[26] = {
	-12, -11, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1,
	  0,   1,   2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 24
};

/* Exact Zoom MS-70CDR interval-adaptive window sizes derived from Fx_Mod_Pit_depth_tbl
 * (base unit = 189408057 / 2^18 = 722.53 samples @ 44.1 kHz):
 *   short 723-sample window for 0 st fine detune, up to 5058 samples for +24 st. */
static const float k_zpit_win_samples[26] = {
	2890.0f, 2890.0f, 2890.0f, 2890.0f, 2890.0f, 2890.0f, 2890.0f, 2890.0f, 2890.0f, 2890.0f,
	2168.0f, 1445.0f,  723.0f, 2168.0f, 2890.0f, 3251.0f, 3251.0f, 3251.0f, 3251.0f, 3613.0f,
	4335.0f, 4335.0f, 4335.0f, 4335.0f, 4335.0f, 5058.0f
};

/* Exact Zoom MS-70CDR Fx_Mod_Pit_tone_tbl (11-step 1-pole LPF coefficient) */
static const float k_zpit_tone_tbl[11] = {
	0.02815697f, 0.04193325f, 0.05551014f, 0.06888923f, 0.08207215f,
	0.10785612f, 0.13287576f, 0.19217449f, 0.24701598f, 0.29764161f,
	0.70804089f
};

/* Fast libm-free 2^x for x in [-2, +3] (< 1e-4 relative error) */
static inline float zpit_fast_exp2f(float x)
{
	int32_t xi;
	float xf, poly;
	union { float f; uint32_t u; } v;
	if (x < -4.0f) x = -4.0f;
	if (x >  4.0f) x =  4.0f;
	xi = (int32_t)x;
	if (x < (float)xi) xi -= 1;
	xf = x - (float)xi;
	poly = 1.0f + xf * (0.6931472f + xf * (0.2402265f + xf * (0.0555041f + 0.0096181f * xf)));
	v.u = (uint32_t)(xi + 127) << 23;
	return v.f * poly;
}

/* C1-smooth raised-cosine Hann window sin^2(pi*phi) for phi in [0, 1]
 * Exact 0 at 0 & 1, exact 1 at 0.5, exact constant-sum w(phi) + w(frac(phi+0.5)) == 1.0 */
static inline float zpit_hann(float phi)
{
	float u  = M_PI_F * (phi - 0.5f);
	float u2 = u * u;
	float c  = 1.0f + u2 * (-0.4999999f + u2 * (0.04166638f - 0.00138867f * u2));
	if (c < 0.0f) c = 0.0f;
	return c * c;
}

/* Linear-interpolated fractional ring-buffer read */
static inline float zpit_read_lin(const float *buf, uint32_t wr, float delay)
{
	uint32_t d_int = (uint32_t)delay;
	float frac = delay - (float)d_int;
	uint32_t i0 = (wr - d_int) & ZOOM_PITCH_BUF_MASK;
	uint32_t i1 = (i0 - 1U) & ZOOM_PITCH_BUF_MASK;
	return buf[i0] + frac * (buf[i1] - buf[i0]);
}

/* Phase-aligned splice search: called once per half-window when a tap wraps at w==0.
 * Finds offset in [0 .. 512] samples maximizing 4-tap correlation with the currently
 * audible reference tap so head A and head B crossfade in phase with zero comb warble. */
static float zpit_find_splice_offset(const float *buf, uint32_t wr, float base_d, float ref_d)
{
	uint32_t r0 = (wr - (uint32_t)ref_d) & ZOOM_PITCH_BUF_MASK;
	float ref0 = buf[r0];
	float ref1 = buf[(r0 - 8U)  & ZOOM_PITCH_BUF_MASK];
	float ref2 = buf[(r0 - 16U) & ZOOM_PITCH_BUF_MASK];
	float ref3 = buf[(r0 - 24U) & ZOOM_PITCH_BUF_MASK];
	float best_score = -1e30f;
	uint32_t best_off = 0U;
	uint32_t off;

	/* Coarse scan (stride 4 over 512 samples -> covers down to 86 Hz low E) */
	for (off = 0U; off <= 512U; off += 4U)
	{
		uint32_t c0 = (wr - (uint32_t)(base_d + (float)off)) & ZOOM_PITCH_BUF_MASK;
		float s = ref0 * buf[c0]
		        + ref1 * buf[(c0 - 8U)  & ZOOM_PITCH_BUF_MASK]
		        + ref2 * buf[(c0 - 16U) & ZOOM_PITCH_BUF_MASK]
		        + ref3 * buf[(c0 - 24U) & ZOOM_PITCH_BUF_MASK];
		if (s > best_score)
		{
			best_score = s;
			best_off = off;
		}
	}

	/* Fine scan (+/- 3 samples around coarse peak) */
	{
		uint32_t lo = (best_off >= 3U) ? (best_off - 3U) : 0U;
		uint32_t hi = (best_off + 3U <= 512U) ? (best_off + 3U) : 512U;
		for (off = lo; off <= hi; off++)
		{
			uint32_t c0 = (wr - (uint32_t)(base_d + (float)off)) & ZOOM_PITCH_BUF_MASK;
			float s = ref0 * buf[c0]
			        + ref1 * buf[(c0 - 8U)  & ZOOM_PITCH_BUF_MASK]
			        + ref2 * buf[(c0 - 16U) & ZOOM_PITCH_BUF_MASK]
			        + ref3 * buf[(c0 - 24U) & ZOOM_PITCH_BUF_MASK];
			if (s > best_score)
			{
				best_score = s;
				best_off = off;
			}
		}
	}
	return (float)best_off;
}

static float zpit_target_ratio(uint16_t shift_idx, uint16_t fine_raw)
{
	float semi, cents;
	if (shift_idx > 25U) shift_idx = 25U;
	if (fine_raw > 50U)  fine_raw  = 50U;
	semi  = (float)k_zpit_semitones[shift_idx];
	cents = (float)((int32_t)fine_raw - 25) * 0.01f; /* -0.25 .. +0.25 semitones */
	return zpit_fast_exp2f((semi + cents) * (1.0f / 12.0f));
}

void zoom_pitch_shft_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                          volatile uint16_t *knob, uint16_t *tap_tempo)
{
	ZoomPitchShftState_t *st = (ZoomPitchShftState_t *)state;
	uint16_t shift_idx = (knob && knob[0] <= 25U) ? knob[0] : 19U;
	float bal_norm     = knob ? ((float)knob[2] * (1.0f / 255.0f)) : 0.40f;
	uint16_t fine_raw  = (knob && knob[3] <= 50U) ? knob[3] : 25U;
	uint16_t lvl_raw   = (knob && knob[4] <= 150U) ? knob[4] : 100U;

	(void)tap_tempo;
	if (!st) return;
	memset(st, 0, sizeof(*st));

	if (sdram_buf && (sdram_bytes >= ZOOM_PITCH_SDRAM_BYTES))
	{
		st->buf_l = (float *)sdram_buf;
		st->buf_r = st->buf_l + ZOOM_PITCH_BUF_LEN;
		memset(sdram_buf, 0, ZOOM_PITCH_SDRAM_BYTES);
	}

	st->phase      = 0.25f;
	st->win_sm     = k_zpit_win_samples[shift_idx];
	st->off_a      = 0.0f;
	st->off_b      = 0.0f;
	st->half_state = 0U;
	st->ratio_sm   = zpit_target_ratio(shift_idx, fine_raw);
	st->bal_sm   = bal_norm;
	st->level_sm = (float)lvl_raw * 0.01f;
	st->wet_fade = 1.0f;
}

void zoom_pitch_shft_process(void *state, float *data, uint16_t frame_size,
                             volatile uint16_t *knob, uint8_t *bypass_type,
                             uint8_t *module_switch, uint16_t *tap_tempo,
                             uint16_t *ext_param)
{
	ZoomPitchShftState_t *st = (ZoomPitchShftState_t *)state;
	uint8_t  enabled;
	uint16_t shift_idx, tone_idx, fine_raw, lvl_raw;
	float ratio_tgt, win_tgt, tone_c, bal_tgt, lvl_tgt, wet_tgt;
	float phase, win_sm, off_a, off_b, ratio_sm, bal_sm, level_sm, tone_l, tone_r, wet_fade;
	uint8_t half_state;
	uint32_t wr;
	uint16_t n;

	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;

	if (!st || !st->buf_l || !st->buf_r || !data) return;

	enabled   = module_switch ? ((*module_switch != 0U) ? 1U : 0U) : 1U;
	shift_idx = knob ? knob[0] : 19U;
	tone_idx  = knob ? knob[1] : 7U;
	fine_raw  = knob ? knob[3] : 25U;
	lvl_raw   = knob ? knob[4] : 100U;

	if (shift_idx > 25U) shift_idx = 25U;
	if (tone_idx > 10U)  tone_idx  = 10U;
	if (fine_raw > 50U)  fine_raw  = 50U;
	if (lvl_raw > 150U)  lvl_raw   = 150U;

	ratio_tgt = zpit_target_ratio(shift_idx, fine_raw);
	win_tgt   = k_zpit_win_samples[shift_idx];
	tone_c    = k_zpit_tone_tbl[tone_idx];
	bal_tgt   = knob ? ((float)knob[2] * (1.0f / 255.0f)) : 0.40f;
	if (bal_tgt < 0.0f) bal_tgt = 0.0f;
	if (bal_tgt > 1.0f) bal_tgt = 1.0f;
	lvl_tgt   = (float)lvl_raw * 0.01f;

	wr         = st->wr;
	phase      = st->phase;
	win_sm     = st->win_sm;
	off_a      = st->off_a;
	off_b      = st->off_b;
	half_state = st->half_state;
	ratio_sm   = st->ratio_sm;
	bal_sm   = st->bal_sm;
	level_sm = st->level_sm;
	tone_l   = st->tone_l;
	tone_r   = st->tone_r;
	wet_fade = st->wet_fade;
	wet_tgt  = enabled ? 1.0f : 0.0f;

	for (n = 0U; n < frame_size; n += 2U)
	{
		float in_l = data[n];
		float in_r = data[n + 1U];
		float ph_a, ph_b, d_a, d_b, w_a, w_b;
		float raw_l, raw_r, dry_g, wet_g, out_l, out_r;

		ratio_sm += ZPIT_SHIFT_SMOOTH * (ratio_tgt - ratio_sm);
		win_sm   += ZPIT_SHIFT_SMOOTH * (win_tgt - win_sm);
		bal_sm   += ZPIT_PARAM_SMOOTH * (bal_tgt - bal_sm);
		level_sm += ZPIT_PARAM_SMOOTH * (lvl_tgt - level_sm);

		st->buf_l[wr] = in_l;
		st->buf_r[wr] = in_r;

		/* Dual 180-deg staggered delay taps with C1-smooth constant-sum Hann window
		 * and phase-aligned splice offsets (zero comb warble at wrap points). */
		ph_a = phase;
		ph_b = phase + 0.5f;
		if (ph_b >= 1.0f) ph_b -= 1.0f;

		d_a = ZPIT_MIN_DELAY + ph_a * win_sm + off_a;
		d_b = ZPIT_MIN_DELAY + ph_b * win_sm + off_b;

		w_a = zpit_hann(ph_a);
		w_b = 1.0f - w_a; /* Exact unity sum */

		raw_l = w_a * zpit_read_lin(st->buf_l, wr, d_a)
		      + w_b * zpit_read_lin(st->buf_l, wr, d_b);
		raw_r = w_a * zpit_read_lin(st->buf_r, wr, d_a)
		      + w_b * zpit_read_lin(st->buf_r, wr, d_b);

		/* Advance write pointer and phase accumulator:
		 * d(delay)/dt = win * d(phase)/dt = 1 - ratio -> read speed = ratio */
		wr = (wr + 1U) & ZOOM_PITCH_BUF_MASK;
		phase += (1.0f - ratio_sm) / win_sm;
		if (phase >= 1.0f)
		{
			phase -= 1.0f;
			half_state = 0U;
			/* Tap A just wrapped at w_a == 0: align tap A to audible tap B */
			off_a = zpit_find_splice_offset(st->buf_l, wr,
			                                ZPIT_MIN_DELAY + phase * win_sm,
			                                ZPIT_MIN_DELAY + (phase + 0.5f) * win_sm + off_b);
		}
		else if (phase < 0.0f)
		{
			phase += 1.0f;
			half_state = 1U;
			/* Tap A just wrapped backwards at w_a == 0: align tap A to audible tap B */
			off_a = zpit_find_splice_offset(st->buf_l, wr,
			                                ZPIT_MIN_DELAY + phase * win_sm,
			                                ZPIT_MIN_DELAY + (phase - 0.5f) * win_sm + off_b);
		}
		else
		{
			uint8_t cur_half = (phase >= 0.5f) ? 1U : 0U;
			if (cur_half != half_state)
			{
				half_state = cur_half;
				/* Tap B just crossed ph_b == 0 (w_b == 0): align tap B to audible tap A */
				float nb = phase + 0.5f;
				if (nb >= 1.0f) nb -= 1.0f;
				off_b = zpit_find_splice_offset(st->buf_l, wr,
				                                ZPIT_MIN_DELAY + nb * win_sm,
				                                ZPIT_MIN_DELAY + phase * win_sm + off_a);
			}
		}

		/* Exact Zoom Fx_Mod_Pit_tone_tbl 1-pole LPF on shifted wet signal */
		tone_l += tone_c * (raw_l - tone_l);
		tone_r += tone_c * (raw_r - tone_r);

		dry_g = 1.0f - bal_sm;
		wet_g = bal_sm;
		out_l = (in_l * dry_g + tone_l * wet_g) * level_sm;
		out_r = (in_r * dry_g + tone_r * wet_g) * level_sm;

		if (wet_fade < wet_tgt)
		{
			wet_fade += ZPIT_FADE_STEP;
			if (wet_fade > 1.0f) wet_fade = 1.0f;
		}
		else if (wet_fade > wet_tgt)
		{
			wet_fade -= ZPIT_FADE_STEP;
			if (wet_fade < 0.0f) wet_fade = 0.0f;
		}

		data[n]      = in_l + wet_fade * (out_l - in_l);
		data[n + 1U] = in_r + wet_fade * (out_r - in_r);
	}

	st->wr         = wr;
	st->phase      = phase;
	st->win_sm     = win_sm;
	st->off_a      = off_a;
	st->off_b      = off_b;
	st->half_state = half_state;
	st->ratio_sm   = ratio_sm;
	st->bal_sm   = bal_sm;
	st->level_sm = level_sm;
	st->tone_l   = tone_l;
	st->tone_r   = tone_r;
	st->wet_fade = wet_fade;
}
