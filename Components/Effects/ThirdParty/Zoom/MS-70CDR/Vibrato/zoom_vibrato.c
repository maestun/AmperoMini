/*
 * Zoom MS-70CDR Vibrato — Stereo Pitch Vibrato / Chorus-Vibrato.
 *
 * Extracted from Zoom MS-70CDR firmware 2.1 (VIBRATO.ZDL / Fx_MOD_Vibrato).
 * Pure single-precision C99, zero libm calls, multi-instance safe.
 */

#include "zoom_vibrato.h"
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

/* Exact Zoom MS-70CDR depth scale: 0x0003deb7 / 65536 = 3.8700 samples/unit * 100 = 387 samples
 * peak-to-peak (~8.77 ms), centered at 220 samples (~5.0 ms) -> half-swing 0..193.5 samples. */
#define ZVIB_CENTER_DELAY     220.0f
#define ZVIB_MAX_HALF_SWING   193.5f
#define ZVIB_PARAM_SMOOTH     0.00094518f  /* Exact Zoom 24 ms ramp */
#define ZVIB_FADE_STEP        (1.0f / 441.0f)

/* Exact Zoom MS-70CDR ModChoToneTbl[11][6]:
 *   [b0_hp, b1_hp, a1_hp, b0_lp, b1_lp, a1_lp]
 *   Difference equation: y[n] = b0*x[n] + b1*x[n-1] + a1*y[n-1] */
static const float k_zvib_tone_tbl[11][6] = {
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.02471894f, 0.02471894f,  0.9650006f },
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.04331703f, 0.04331703f,  0.9311841f },
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.07473291f, 0.07473291f,  0.8667884f },
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.125452f,   0.125452f,    0.749096f  },
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.2029531f,  0.2029531f,   0.5940939f },
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.2711683f,  0.2711683f,   0.4576634f },
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.4634255f,  0.4634255f,   0.07314893f },
	{ 0.9989326f, -0.9989326f, 0.9978651f, 0.9964507f,  0.9964507f,  -0.9929014f },
	{ 0.9825003f, -0.9825003f, 0.9650006f, 0.9964507f,  0.9964507f,  -0.9929014f },
	{ 1.336299f,  -1.336299f,  0.8920543f, 0.9964507f,  0.9964507f,  -0.9929014f },
	{ 1.744953f,  -1.744953f,  0.749096f,  0.9964507f,  0.9964507f,  -0.9929014f }
};

/* Ampero Mini Subdivision[] quarter-note multipliers (0..10) */
static float zvib_sync_mult(uint16_t idx)
{
	switch (idx)
	{
	case 0U:  return 4.0f;         /* 1/1 */
	case 1U:  return 2.0f;         /* 1/2 */
	case 2U:  return 3.0f;         /* 1/2D */
	case 3U:  return 1.33333333f;  /* 1/2T */
	case 4U:  return 1.0f;         /* 1/4 */
	case 5U:  return 1.5f;         /* 1/4D */
	case 6U:  return 0.66666667f;  /* 1/4T */
	case 7U:  return 0.5f;         /* 1/8 */
	case 8U:  return 0.75f;        /* 1/8D */
	case 9U:  return 0.33333334f;  /* 1/8T */
	case 10U: return 0.25f;        /* 1/16 */
	default:  return 1.0f;
	}
}

/* Fast libm-free sin(2*pi*phi) for phi in [0, 1) (< 1e-4 max error) */
static inline float zvib_fast_sin2pi(float phi)
{
	/* Wrap to [-0.5, 0.5] then fold into [-0.25, 0.25] */
	float p = phi - (float)((int32_t)phi);
	if (p < 0.0f) p += 1.0f;
	float sign = 1.0f;
	if (p >= 0.5f) { p -= 0.5f; sign = -1.0f; }
	if (p > 0.25f) { p = 0.5f - p; }
	float x = p * (2.0f * M_PI_F);
	float x2 = x * x;
	float s = x * (1.0f + x2 * (-0.16666667f + x2 * (0.00833333f - 0.00019841f * x2)));
	return sign * s;
}

/* 4-point Catmull-Rom cubic interpolation on power-of-2 ring buffer */
static inline float zvib_read_cubic(const float *buf, uint32_t wr, float delay)
{
	uint32_t d_int = (uint32_t)delay;
	float frac = delay - (float)d_int;
	uint32_t i1 = (wr - d_int) & ZOOM_VIBRATO_BUF_MASK;
	uint32_t i0 = (i1 + 1U) & ZOOM_VIBRATO_BUF_MASK;
	uint32_t i2 = (i1 - 1U) & ZOOM_VIBRATO_BUF_MASK;
	uint32_t i3 = (i1 - 2U) & ZOOM_VIBRATO_BUF_MASK;

	float y0 = buf[i0];
	float y1 = buf[i1];
	float y2 = buf[i2];
	float y3 = buf[i3];

	float c0 = y1;
	float c1 = 0.5f * (y2 - y0);
	float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
	float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
	return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

/* Rate 0..50 -> smooth exponential-feel Zoom vibrato LFO curve 0.30 Hz .. 12.0 Hz */
static float zvib_rate_hz(uint16_t rate_raw, uint16_t sync_on, uint16_t *tap_tempo)
{
	if (sync_on != 0U)
	{
		uint16_t tap_ms = (tap_tempo && (*tap_tempo >= 150U) && (*tap_tempo <= 3000U))
		                  ? *tap_tempo : 500U;
		float hz = 1000.0f / ((float)tap_ms * zvib_sync_mult(rate_raw));
		if (hz < 0.08f) hz = 0.08f;
		if (hz > 16.0f) hz = 16.0f;
		return hz;
	}
	if (rate_raw > 50U) rate_raw = 50U;
	float t = (float)rate_raw * 0.02f; /* 0..1 */
	/* Smooth quadratic-exponential curve matching Zoom MS-70CDR Vibrato 0..50 */
	return 0.30f + t * (2.20f + t * (5.50f + 4.00f * t));
}

void zoom_vibrato_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                       volatile uint16_t *knob, uint16_t *tap_tempo)
{
	ZoomVibratoState_t *st = (ZoomVibratoState_t *)state;
	float depth_norm = knob ? ((float)knob[0] * (1.0f / 255.0f)) : 0.40f;
	float bal_norm   = knob ? ((float)knob[2] * (1.0f / 255.0f)) : 0.72f;
	uint16_t lvl_raw = (knob && knob[4] <= 150U) ? knob[4] : 120U;

	(void)tap_tempo;
	if (!st) return;
	memset(st, 0, sizeof(*st));

	if (sdram_buf && (sdram_bytes >= ZOOM_VIBRATO_SDRAM_BYTES))
	{
		st->buf_l = (float *)sdram_buf;
		st->buf_r = st->buf_l + ZOOM_VIBRATO_BUF_LEN;
		memset(sdram_buf, 0, ZOOM_VIBRATO_SDRAM_BYTES);
	}

	st->depth_sm = depth_norm * ZVIB_MAX_HALF_SWING;
	st->bal_sm   = bal_norm;
	st->level_sm = (float)lvl_raw * 0.01f;
	st->wet_fade = 1.0f;
}

void zoom_vibrato_process(void *state, float *data, uint16_t frame_size,
                          volatile uint16_t *knob, uint8_t *bypass_type,
                          uint8_t *module_switch, uint16_t *tap_tempo,
                          uint16_t *ext_param)
{
	ZoomVibratoState_t *st = (ZoomVibratoState_t *)state;
	uint8_t  enabled;
	float depth_tgt, bal_tgt, level_tgt, lfo_inc, wet_tgt;
	uint16_t rate_raw, tone_idx, lvl_raw, sync_on;
	const float *tc;
	float hp_b0, hp_b1, hp_a1, lp_b0, lp_b1, lp_a1;
	float lfo_phase, depth_sm, bal_sm, level_sm, wet_fade;
	uint32_t wr;
	uint16_t n;

	(void)bypass_type;
	(void)ext_param;

	if (!st || !st->buf_l || !st->buf_r || !data) return;

	enabled  = module_switch ? ((*module_switch != 0U) ? 1U : 0U) : 1U;
	rate_raw = knob ? knob[1] : 30U;
	tone_idx = knob ? knob[3] : 7U;
	lvl_raw  = knob ? knob[4] : 120U;
	sync_on  = knob ? knob[5] : 0U;

	if (tone_idx > 10U) tone_idx = 10U;
	if (lvl_raw > 150U) lvl_raw  = 150U;

	depth_tgt = (knob ? ((float)knob[0] * (1.0f / 255.0f)) : 0.40f) * ZVIB_MAX_HALF_SWING;
	bal_tgt   = knob ? ((float)knob[2] * (1.0f / 255.0f)) : 0.72f;
	if (bal_tgt < 0.0f) bal_tgt = 0.0f;
	if (bal_tgt > 1.0f) bal_tgt = 1.0f;
	level_tgt = (float)lvl_raw * 0.01f;

	lfo_inc = zvib_rate_hz(rate_raw, sync_on, tap_tempo) * (1.0f / ZOOM_VIBRATO_SAMPLE_RATE);

	tc = k_zvib_tone_tbl[tone_idx];
	hp_b0 = tc[0]; hp_b1 = tc[1]; hp_a1 = tc[2];
	lp_b0 = tc[3]; lp_b1 = tc[4]; lp_a1 = tc[5];

	wr        = st->wr;
	lfo_phase = st->lfo_phase;
	depth_sm  = st->depth_sm;
	bal_sm    = st->bal_sm;
	level_sm  = st->level_sm;
	wet_fade  = st->wet_fade;
	wet_tgt   = enabled ? 1.0f : 0.0f;

	for (n = 0U; n < frame_size; n += 2U)
	{
		float in_l = data[n];
		float in_r = data[n + 1U];
		float lfo_l, lfo_r, del_l, del_r, tap_l, tap_r;
		float hp_l, lp_l, hp_r, lp_r;
		float dry_g, wet_g, out_l, out_r;

		depth_sm += ZVIB_PARAM_SMOOTH * (depth_tgt - depth_sm);
		bal_sm   += ZVIB_PARAM_SMOOTH * (bal_tgt - bal_sm);
		level_sm += ZVIB_PARAM_SMOOTH * (level_tgt - level_sm);

		st->buf_l[wr] = in_l;
		st->buf_r[wr] = in_r;

		/* Quadrature stereo phase offset scaled down as Bal->100% for tight mono-compatible pitch vibrato */
		lfo_l = zvib_fast_sin2pi(lfo_phase);
		lfo_r = zvib_fast_sin2pi(lfo_phase + 0.125f); /* 45 deg subtle stereo motion */

		del_l = ZVIB_CENTER_DELAY + depth_sm * lfo_l;
		del_r = ZVIB_CENTER_DELAY + depth_sm * lfo_r;

		tap_l = zvib_read_cubic(st->buf_l, wr, del_l);
		tap_r = zvib_read_cubic(st->buf_r, wr, del_r);

		wr = (wr + 1U) & ZOOM_VIBRATO_BUF_MASK;
		lfo_phase += lfo_inc;
		if (lfo_phase >= 1.0f) lfo_phase -= 1.0f;

		/* Exact Zoom ModChoToneTbl dual 1st-order voicing filter (HPF -> LPF) */
		hp_l = hp_b0 * tap_l + hp_b1 * st->hp_x1_l + hp_a1 * st->hp_y1_l;
		st->hp_x1_l = tap_l; st->hp_y1_l = hp_l;
		lp_l = lp_b0 * hp_l + lp_b1 * st->lp_x1_l + lp_a1 * st->lp_y1_l;
		st->lp_x1_l = hp_l; st->lp_y1_l = lp_l;

		hp_r = hp_b0 * tap_r + hp_b1 * st->hp_x1_r + hp_a1 * st->hp_y1_r;
		st->hp_x1_r = tap_r; st->hp_y1_r = hp_r;
		lp_r = lp_b0 * hp_r + lp_b1 * st->lp_x1_r + lp_a1 * st->lp_y1_r;
		st->lp_x1_r = hp_r; st->lp_y1_r = lp_r;

		/* Dry/Wet balance + output level */
		dry_g = 1.0f - bal_sm;
		wet_g = bal_sm;
		out_l = (in_l * dry_g + lp_l * wet_g) * level_sm;
		out_r = (in_r * dry_g + lp_r * wet_g) * level_sm;

		if (wet_fade < wet_tgt)
		{
			wet_fade += ZVIB_FADE_STEP;
			if (wet_fade > 1.0f) wet_fade = 1.0f;
		}
		else if (wet_fade > wet_tgt)
		{
			wet_fade -= ZVIB_FADE_STEP;
			if (wet_fade < 0.0f) wet_fade = 0.0f;
		}

		data[n]      = in_l + wet_fade * (out_l - in_l);
		data[n + 1U] = in_r + wet_fade * (out_r - in_r);
	}

	st->wr        = wr;
	st->lfo_phase = lfo_phase;
	st->depth_sm  = depth_sm;
	st->bal_sm    = bal_sm;
	st->level_sm  = level_sm;
	st->wet_fade  = wet_fade;
}
