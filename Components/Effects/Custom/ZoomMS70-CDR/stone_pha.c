/*
 * Stone Pha — Electro-Harmonix Small Stone 4-stage OTA phaser emulation
 * ported from Zoom MS-70CDR (STONEPHA.ZDL, TI C674x @ 44.1 kHz).
 *
 * Signal flow (44.1 kHz, stereo-in mono-core dual-mono-out):
 *   1. Mono sum: x = 0.5f * (L + R)
 *   2. 1st-order Feedback EQ (Color 0: bypass; Color 1: ~215 Hz HPF) on previous AP output
 *   3. Feedback sum + 1st-order Pre-EQ: pre_in = fb_in_gain * x + fb_amt * fb_eq
 *      (Color 0: fb_amt = 0.24; Color 1: fb_amt = 0.87)
 *   4. 4 cascaded 1st-order Direct-Form II allpass stages modulated by a 32-bit
 *      triangle LFO shaped with u(t) = 1.0 - (0.1*t + 0.9*t^2):
 *        Color 0: g in [0.694912, 0.965001] (~250 Hz .. 2500 Hz)
 *        Color 1: g in [0.567231, 0.987681] (~87 Hz .. 3785 Hz)
 *   5. Wet-path EQ biquad on allpass output
 *   6. Phaser combiner + direct input bleed (Mix_tbl + INDATA_MIX_tbl)
 *   7. 5-stage cascaded post-phaser Small Stone Color voicing EQ (5 biquads)
 *   8. Color loudness trim (0.9156 / 0.8000) & clickless Color-switch fade
 *
 * Parameters (MainMCU -> MainDSP):
 *   knob[0] = Rate  (UI 0..100 -> DSP 0..255 via MCUParaValToADSPParaVal)
 *   knob[1] = Color (UI 0..1 -> DSP 0..1, displayed as "1" / "2")
 *   knob[2] = Blend (UI 0..100 -> DSP 0..255, 0 = 100% dry stereo, 100 = 100% Small Stone wet)
 */

#include "stone_pha.h"
#include <string.h>

/* 12-point piecewise-linear 32-bit LFO phase increment table @ 44.1 kHz
 * (exact values from Zoom STONEPHA.ZDL StonePha_Sawf_Tbl[12][2]) */
static const uint32_t k_sawf_tbl[12][2] = {
	{ 0x000026CDU, 0x00001A9AU }, /* Rate   0: 0.102 Hz / 0.070 Hz */
	{ 0x0000295AU, 0x00001C64U }, /* Rate  10 */
	{ 0x000034D7U, 0x0000243BU }, /* Rate  20 */
	{ 0x00004A9AU, 0x00003365U }, /* Rate  30 */
	{ 0x00007D20U, 0x00005679U }, /* Rate  40 */
	{ 0x0000F0C7U, 0x0000A6DBU }, /* Rate  50: 0.633 Hz / 0.439 Hz */
	{ 0x000153B0U, 0x0000EAD7U }, /* Rate  60 */
	{ 0x0002491CU, 0x00019099U }, /* Rate  70 */
	{ 0x00063146U, 0x00045EDCU }, /* Rate  80 */
	{ 0x000B422EU, 0x0007E789U }, /* Rate  90 */
	{ 0x001413AFU, 0x000DC274U }, /* Rate 100: 13.51 Hz / 9.26 Hz */
	{ 0x001413AFU, 0x000DC274U }, /* Guard entry */
};

/* Q31 LFO sweep bounds (StonePha_color_LFO_tbl: [span, base] per Color) */
static const uint32_t k_lfo_tbl[2][2] = {
	{ 0x22923FFCU, 0x58F2E43AU }, /* Color 0: g in [0.6949125, 0.9650007] */
	{ 0x35D149C1U, 0x489B093FU }, /* Color 1: g in [0.5672313, 0.9876809] */
};

/* 1st-order Feedback EQ: y[n] = b0*x[n] + b1*x[n-1] + a1*y[n-1] */
static const float k_fb_eq_tbl[2][3] = {
	{ 1.0f,         0.0f,        0.0f        }, /* Color 0: bypass */
	{ 0.98505199f, -0.98505199f, 0.970103979f }, /* Color 1: ~215 Hz HPF */
};

/* Feedback combiner: pre_in = fb[0]*in_mono + fb[1]*fb_eq */
static const float k_fb_tbl[2][2] = {
	{ 1.0f, 0.239999995f }, /* Color 0 */
	{ 1.0f, 0.870000005f }, /* Color 1 */
};

/* 1st-order Pre-EQ before allpass stages: y[n] = b0*x[n] + b1*x[n-1] + a1*y[n-1] */
static const float k_pre_eq_tbl[2][3] = {
	{ 1.31383872f,  -0.386987686f, 0.0731489286f }, /* Color 0 */
	{ 0.746582568f, -0.481996328f, 0.73541379f   }, /* Color 1 */
};

/* Dry/Wet combiner around the allpass bank: mix[0]*pre_out + mix[1]*wet_eq */
static const float k_mix_tbl[2][2] = {
	{ 0.5f,        0.5f        }, /* Color 0 */
	{ 0.600000024f, 0.709999979f }, /* Color 1 */
};

/* Direct input bleed into post-EQ: (indata_mix[0] + indata_mix[1]) * in_mono */
static const float k_indata_mix_tbl[2][2] = {
	{ 0.0700000003f, 0.0500000007f }, /* Color 0 */
	{ 0.0f,          0.0f          }, /* Color 1 */
};

/* Wet-path EQ biquad: y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] + a1*y[n-1] + a2*y[n-2] */
static const float k_wet_eq_tbl[2][5] = {
	{ 0.994237542f, -0.966300845f, 0.0f, 0.960538328f, 0.0f }, /* Color 0 */
	{ 0.97907269f,  -0.97907269f,  0.0f, 0.95814538f,  0.0f }, /* Color 1 */
};

/* 5-stage cascaded post-phaser Small Stone voicing EQ per Color */
static const float k_post_eq_tbl[2][5][5] = {
	{ /* Color 0 */
		{ 1.00480151f,  -0.981051445f, 0.0f,         0.985852957f,  0.0f         },
		{ 0.666944802f, -0.145681351f, 0.0f,         0.47873655f,   0.0f         },
		{ 0.924661517f, -1.46672142f,  0.667046964f, 1.46672142f,  -0.591708422f },
		{ 1.0f,          0.0f,         0.0f,         0.0f,          0.0f         },
		{ 0.95536828f,  -1.4060328f,   0.610622466f, 1.4060328f,   -0.565990746f },
	},
	{ /* Color 1 */
		{ 1.01538074f,  -0.963472962f, 0.0f,         0.978853762f,  0.0f         },
		{ 1.10106695f,  -0.630842268f, 0.408956021f, 0.630842268f, -0.510022998f },
		{ 0.928523123f, -1.61421454f,  0.784888923f, 1.61421454f,  -0.713412106f },
		{ 1.00400734f,  -1.98372006f,  0.97984153f,  1.98372006f,  -0.98384887f  },
		{ 0.504019141f, -0.406625539f, 0.0f,         0.902606428f,  0.0f         },
	},
};

/* Output trim per Color mode (Color_Level_tbl) */
static const float k_color_level_tbl[2] = {
	0.915600002f, /* Color 0 */
	0.800000012f, /* Color 1 */
};

/* 16 ms fade duration @ 44.1 kHz (matches Zoom 705.6-sample Color switch mute ramp) */
#define STONE_PHA_FADE_SAMPLES 706U
#define STONE_PHA_Q31_SCALE    (1.0f / 2147483648.0f)

static uint32_t compute_lfo_inc(uint16_t rate_knob, uint8_t color)
{
	/* MainMCU maps UI 0..100 to DSP 0..255; clamp and interpolate across 10 segments */
	float rate_100;
	uint32_t seg;
	float frac;
	uint32_t t0;
	uint32_t t1;

	if (rate_knob > 255U) {
		rate_knob = 255U;
	}
	rate_100 = (float)rate_knob * (100.0f / 255.0f);
	seg = (uint32_t)(rate_100 * 0.1f);
	if (seg >= 10U) {
		return k_sawf_tbl[10][color];
	}
	frac = (rate_100 - (float)(seg * 10U)) * 0.1f;
	t0 = k_sawf_tbl[seg][color];
	t1 = k_sawf_tbl[seg + 1U][color];
	return t0 + (uint32_t)((float)(t1 - t0) * frac);
}

static void apply_color_coeffs(StonePhaState_t *st, uint8_t color, uint16_t rate_knob)
{
	st->color = color & 1U;
	st->lfo_span = (float)k_lfo_tbl[st->color][0] * STONE_PHA_Q31_SCALE;
	st->lfo_base = (float)k_lfo_tbl[st->color][1] * STONE_PHA_Q31_SCALE;
	st->lfo_inc = compute_lfo_inc(rate_knob, st->color);
	st->last_rate_knob = rate_knob;
}

static void clear_filter_states(StonePhaState_t *st)
{
	st->ap_last_out = 0.0f;
	st->fb_x1 = 0.0f;
	st->fb_y1 = 0.0f;
	st->pre_x1 = 0.0f;
	st->pre_y1 = 0.0f;
	memset(st->ap_z, 0, sizeof(st->ap_z));
	st->wet_eq_x1 = 0.0f;
	st->wet_eq_x2 = 0.0f;
	st->wet_eq_y1 = 0.0f;
	st->wet_eq_y2 = 0.0f;
	memset(st->eq_x1, 0, sizeof(st->eq_x1));
	memset(st->eq_x2, 0, sizeof(st->eq_x2));
	memset(st->eq_y1, 0, sizeof(st->eq_y1));
	memset(st->eq_y2, 0, sizeof(st->eq_y2));
}

void stone_pha_reset(StonePhaState_t *st, uint16_t rate_knob, uint16_t color_knob,
                     uint16_t blend_knob)
{
	uint8_t color = (color_knob != 0U) ? 1U : 0U;
	float blend_init = (blend_knob >= 255U) ? 1.0f : ((float)blend_knob * (1.0f / 255.0f));

	memset(st, 0, sizeof(*st));
	st->fade_gain = 1.0f;
	st->blend_sm = blend_init;
	st->pending_color = color;
	apply_color_coeffs(st, color, rate_knob);
}

void stone_pha_process_block(StonePhaState_t *st, float *data, uint16_t frameSize,
                             uint16_t rate_knob, uint16_t color_knob,
                             uint16_t blend_knob, uint8_t enabled)
{
	uint8_t req_color = (color_knob != 0U) ? 1U : 0U;
	float blend_tgt = (blend_knob >= 255U) ? 1.0f : ((float)blend_knob * (1.0f / 255.0f));
	uint32_t num_frames = (uint32_t)frameSize >> 1;
	uint32_t n;

	if (!enabled || (num_frames == 0U)) {
		return;
	}

	if (req_color != st->pending_color) {
		st->pending_color = req_color;
		if (st->pending_color != st->color) {
			st->fade_dir = 1U; /* fade down before swapping filter banks */
			st->fade_samples = STONE_PHA_FADE_SAMPLES;
		} else {
			st->fade_dir = 2U; /* resume fading back up */
			st->fade_samples = STONE_PHA_FADE_SAMPLES;
		}
	}

	if (rate_knob != st->last_rate_knob) {
		st->lfo_inc = compute_lfo_inc(rate_knob, st->color);
		st->last_rate_knob = rate_knob;
	}

	for (n = 0; n < num_frames; n++) {
		uint8_t c;
		float in_l = data[2U * n];
		float in_r = data[2U * n + 1U];
		float in_mono = 0.5f * (in_l + in_r);

		/* Anti-click fade state machine for Color switch toggles */
		if (st->fade_dir == 1U) {
			st->fade_gain -= (1.0f / (float)STONE_PHA_FADE_SAMPLES);
			if (st->fade_gain <= 0.0f) {
				st->fade_gain = 0.0f;
				clear_filter_states(st);
				apply_color_coeffs(st, st->pending_color, rate_knob);
				st->fade_dir = 2U;
			}
		} else if (st->fade_dir == 2U) {
			st->fade_gain += (1.0f / (float)STONE_PHA_FADE_SAMPLES);
			if (st->fade_gain >= 1.0f) {
				st->fade_gain = 1.0f;
				st->fade_dir = 0U;
			}
		}

		c = st->color;

		/* 1. 32-bit triangle LFO + quadratic OTA sweep shaping */
		st->lfo_phase = (int32_t)((uint32_t)st->lfo_phase + st->lfo_inc);
		{
			uint32_t tri_u = (st->lfo_phase < 0)
				? (uint32_t)(-(int64_t)st->lfo_phase)
				: (uint32_t)st->lfo_phase;
			if (tri_u > 0x7FFFFFFFU) {
				tri_u = 0x7FFFFFFFU;
			}
			float t = (float)tri_u * STONE_PHA_Q31_SCALE;
			float u = 1.0f - (0.1f * t + 0.9f * t * t);
			float g = st->lfo_base + u * st->lfo_span;

			/* 2. 1st-order Feedback EQ on previous allpass bank output */
			float fb_in = st->ap_last_out;
			float fb_eq = k_fb_eq_tbl[c][0] * fb_in
			            + k_fb_eq_tbl[c][1] * st->fb_x1
			            + k_fb_eq_tbl[c][2] * st->fb_y1;
			st->fb_x1 = fb_in;
			st->fb_y1 = fb_eq;

			/* 3. Feedback combiner + 1st-order Pre-EQ */
			float pre_in = k_fb_tbl[c][0] * in_mono + k_fb_tbl[c][1] * fb_eq;
			float pre_out = k_pre_eq_tbl[c][0] * pre_in
			              + k_pre_eq_tbl[c][1] * st->pre_x1
			              + k_pre_eq_tbl[c][2] * st->pre_y1;
			st->pre_x1 = pre_in;
			st->pre_y1 = pre_out;

			/* 4. 4-stage cascaded 1st-order Direct-Form II allpass phaser */
			float x = pre_out;
			for (uint32_t s = 0; s < 4U; s++) {
				float z = st->ap_z[s];
				float v = x + g * z;
				x = z - g * v;
				st->ap_z[s] = v;
			}
			st->ap_last_out = x;

			/* 5. Wet-path EQ biquad */
			float wet_eq = k_wet_eq_tbl[c][0] * x
			             + k_wet_eq_tbl[c][1] * st->wet_eq_x1
			             + k_wet_eq_tbl[c][2] * st->wet_eq_x2
			             + k_wet_eq_tbl[c][3] * st->wet_eq_y1
			             + k_wet_eq_tbl[c][4] * st->wet_eq_y2;
			st->wet_eq_x2 = st->wet_eq_x1;
			st->wet_eq_x1 = x;
			st->wet_eq_y2 = st->wet_eq_y1;
			st->wet_eq_y1 = wet_eq;

			/* 6. Combiner + direct input bleed */
			float y = k_mix_tbl[c][0] * pre_out
			        + k_mix_tbl[c][1] * wet_eq
			        + (k_indata_mix_tbl[c][0] + k_indata_mix_tbl[c][1]) * in_mono;

			/* 7. 5-stage cascaded post-phaser Small Stone voicing EQ */
			for (uint32_t s = 0; s < 5U; s++) {
				const float *bq = k_post_eq_tbl[c][s];
				float y_next = bq[0] * y
				             + bq[1] * st->eq_x1[s]
				             + bq[2] * st->eq_x2[s]
				             + bq[3] * st->eq_y1[s]
				             + bq[4] * st->eq_y2[s];
				st->eq_x2[s] = st->eq_x1[s];
				st->eq_x1[s] = y;
				st->eq_y2[s] = st->eq_y1[s];
				st->eq_y1[s] = y_next;
				y = y_next;
			}

			/* 8. Color loudness trim, clickless switch ramp, and smooth Wet/Dry Blend */
			float wet = y * k_color_level_tbl[c] * st->fade_gain;
			float diff_b = blend_tgt - st->blend_sm;
			if ((diff_b > -1.0e-5f) && (diff_b < 1.0e-5f)) {
				st->blend_sm = blend_tgt;
			} else {
				st->blend_sm += 0.005f * diff_b;
			}
			{
				float wet_g = st->blend_sm;
				float dry_g = 1.0f - wet_g;
				data[2U * n]      = in_l * dry_g + wet * wet_g;
				data[2U * n + 1U] = in_r * dry_g + wet * wet_g;
			}
		}
	}
}

#ifndef STONE_PHA_HOST_TEST

static StonePhaState_t g_stone_pha_state;

void stone_pha_algor_init(volatile uint16_t *knob, uint16_t *tapTempo)
{
	uint16_t rate_k = knob ? knob[0] : 128U;
	uint16_t color_k = knob ? knob[1] : 0U;
	uint16_t blend_k = knob ? knob[2] : 255U;
	(void)tapTempo;
	stone_pha_reset(&g_stone_pha_state, rate_k, color_k, blend_k);
}

void stone_pha_algor_process(float *data, uint16_t frameSize, volatile uint16_t *knob,
                             unsigned char *bypassType, unsigned char *moduleSwitch,
                             uint16_t *tapTempo, uint16_t *extParam)
{
	uint16_t rate_k = knob ? knob[0] : 128U;
	uint16_t color_k = knob ? knob[1] : 0U;
	uint16_t blend_k = knob ? knob[2] : 255U;
	uint8_t enabled = (moduleSwitch && (*moduleSwitch != 0U)) ? 1U : 0U;
	(void)bypassType;
	(void)tapTempo;
	(void)extParam;

	stone_pha_process_block(&g_stone_pha_state, data, frameSize, rate_k, color_k, blend_k, enabled);
}

#endif /* STONE_PHA_HOST_TEST */
