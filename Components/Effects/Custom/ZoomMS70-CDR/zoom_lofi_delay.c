/*
 * Zoom MS-70CDR Lo-Fi Delay — Bit-Crushed / Sample-Rate-Reduced / Vinyl Delay.
 *
 * Extracted from Zoom MS-70CDR firmware 2.1 (LOFIDLY.ZDL / Fx_DLY_LoFiDelay).
 * Pure single-precision C99, zero libm calls, multi-instance safe.
 */

#include "zoom_lofi_delay.h"
#include <math.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

#define ZLFD_PARAM_SMOOTH    0.00094518f  /* Exact Zoom 24 ms ramp */
#define ZLFD_TIME_SMOOTH     0.0015f      /* Smooth tape-like time slew */
#define ZLFD_FB_NORM         0.87f        /* Exact Zoom Fx_DLY_LoFiDelay_fb_edit loop trim */

/* Exact Zoom MS-70CDR _LoFi_SampleTbl (15 entries: 1/128 .. 1/1) */
static const uint16_t k_zlfd_sample_tbl[15] = {
	128U, 64U, 32U, 24U, 12U, 10U, 9U, 8U, 7U, 6U, 5U, 4U, 3U, 2U, 1U
};

/* Exact Zoom MS-70CDR _LoFi_BitsTbl (non-zero for fractional half-bit depths 4.5, 5.5, 6.5, 7.5) */
static const float k_zlfd_half_step_tbl[21] = {
	0.0f, 0.0883884f, 0.0f, 0.0441942f, 0.0f, 0.022097f, 0.0f, 0.0110486f,
	0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
};

/* Exact Zoom MS-70CDR _LoFi_BitMaskTbl (21 entries: 4..32 bits) */
static const uint32_t k_zlfd_bit_mask_tbl[21] = {
	0xF0000000U, 0x00000000U, 0xF8000000U, 0x00000000U, 0xFC000000U, 0x00000000U, 0xFE000000U,
	0x00000000U, 0xFF000000U, 0xFF800000U, 0xFFC00000U, 0xFFE00000U, 0xFFF00000U, 0xFFF80000U,
	0xFFFC0000U, 0xFFFE0000U, 0xFFFF0000U, 0xFFFFC000U, 0xFFFFF000U, 0xFFFFFF00U, 0xFFFFFFFFU
};

/* Exact Zoom MS-70CDR _LoFi_VinylTbl[19][2]: [0]=Dust (D:1..D:9), [1]=Scratch+Wow (S:1..S:9) */
static const float k_zlfd_vinyl_tbl[19][2] = {
	{ 0.00f, 0.00f },
	{ 0.04f, 0.00f }, { 0.09f, 0.00f }, { 0.16f, 0.00f },
	{ 0.25f, 0.00f }, { 0.36f, 0.00f }, { 0.49f, 0.00f },
	{ 0.64f, 0.00f }, { 0.81f, 0.00f }, { 1.00f, 0.00f },
	{ 0.00f, 0.04f }, { 0.00f, 0.09f }, { 0.00f, 0.16f },
	{ 0.00f, 0.25f }, { 0.00f, 0.36f }, { 0.00f, 0.49f },
	{ 0.00f, 0.64f }, { 0.00f, 0.81f }, { 0.00f, 1.00f }
};

/* Exact Zoom MS-70CDR Fx_DLY_LoFiDelay_FB_tbl (11 control points over 0..100%) */
static const float k_zlfd_fb_tbl[11] = {
	0.0f, 0.01f, 0.09505f, 0.17404f, 0.263846f,
	0.373121f, 0.503037f, 0.621012f, 0.79873f, 0.959843f, 1.0f
};

/* Exact Zoom MS-70CDR Fx_DLY_LoFiDelay_MixDryTbl & MixWetTbl (10 control points over 0..100%) */
static const float k_zlfd_mix_dry_tbl[10] = {
	1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.8786178f, 0.1761976f, 0.0f
};

static const float k_zlfd_mix_wet_tbl[10] = {
	0.0f, 0.07163908f, 0.193019f, 0.3547725f, 0.547583f,
	0.7643636f, 0.9752142f, 1.0f, 1.0f, 1.0f
};

/* Exact Zoom MS-70CDR Vinyl 3-biquad noise shaping EQ from _Fx_DLY_LoFiDelay_Coe[130..144] */
static const float k_zlfd_vinyl_eq[3][5] = {
	{ 1.01824f,   -1.975583f, 0.9576316f, 1.975583f, -0.9758714f },
	{ 0.07740992f, 0.1548198f, 0.07740992f, 1.569791f, -0.724978f },
	{ 0.8546312f, -1.569053f, 0.7201722f, 1.569053f, -0.5748034f }
};

/* Active stage counts for Filter_tbl[0..8] so identity stages cost 0 CPU */
static const uint8_t k_zlfd_filter_stages[9] = { 0U, 5U, 2U, 5U, 5U, 7U, 7U, 5U, 4U };

/* Exact Zoom MS-70CDR Fx_DLY_LoFiDelay_Filter_tbl[9][7][5] */
static const float k_zlfd_filter_tbl[9][7][5] = {
	{ /* Filter 0: OFF */
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Filter 1 */
		{ 0.6262096f, -1.252419f, 0.6262096f, 1.984044f, -0.9858575f },
		{ 0.0666058f, 0.0666058f, 0.0f, 0.8667884f, 0.0f },
		{ 1.054879f, -1.87754f, 0.872525f, 1.87754f, -0.9274037f },
		{ 1.529855f, -1.093765f, -0.2307752f, 1.093765f, -0.2990803f },
		{ 1.283882f, -0.6755489f, -0.2545962f, 0.6755489f, -0.0292859f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Filter 2 */
		{ 1.877139f, -3.754277f, 1.877139f, 1.878154f, -0.8850377f },
		{ 0.012996f, 0.0259919f, 0.012996f, 1.837962f, -0.8899457f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Filter 3 */
		{ 1.92425f, -3.8485f, 1.92425f, 1.92637f, -0.9312684f },
		{ 0.9644096f, -1.928819f, 0.9644096f, 1.92637f, -0.9312684f },
		{ 0.0357264f, 0.0714528f, 0.0357264f, 1.445553f, -0.5884589f },
		{ 0.0357264f, 0.0714528f, 0.0357264f, 1.445553f, -0.5884589f },
		{ 0.0357264f, 0.0714528f, 0.0357264f, 1.445553f, -0.5884589f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Filter 4 */
		{ 2.986897f, -5.973794f, 2.986897f, 1.883235f, -0.894924f },
		{ 0.9445397f, -1.889079f, 0.9445397f, 1.883235f, -0.894924f },
		{ 0.044558f, 0.0891159f, 0.044558f, 1.370885f, -0.5491167f },
		{ 0.044558f, 0.0891159f, 0.044558f, 1.370885f, -0.5491167f },
		{ 0.1981135f, 0.1981135f, 0.0f, 0.6037731f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Filter 5 */
		{ 0.9312827f, -1.862565f, 0.9312827f, 1.857926f, -0.8672046f },
		{ 1.017971f, -1.96781f, 0.9742555f, 1.96781f, -0.9922262f },
		{ 1.008445f, -1.959996f, 0.9883745f, 1.959996f, -0.9968191f },
		{ 1.004385f, -1.940795f, 0.9926732f, 1.940795f, -0.9970581f },
		{ 1.040616f, -1.887999f, 0.9440853f, 1.887999f, -0.984701f },
		{ 0.054513f, 0.109026f, 0.054513f, 1.161615f, -0.3796666f },
		{ 1.031086f, -1.998574f, 0.96749f, 1.998574f, -0.9985763f },
	},
	{ /* Filter 6 */
		{ 0.0530694f, -0.0410458f, -0.0102988f, 1.83345f, -0.91049f },
		{ 3.068216f, -1.682821f, -1.314684f, 1.682821f, -0.7535314f },
		{ 0.1783262f, 0.1783262f, 0.0f, 0.6433475f, 0.0f },
		{ 0.9651911f, -1.820337f, 0.9574558f, 1.820337f, -0.9226469f },
		{ 0.9889765f, -1.790728f, 0.9787803f, 1.790728f, -0.9677568f },
		{ 0.986989f, -1.709478f, 0.9749545f, 1.709478f, -0.9619436f },
		{ 0.9747429f, -1.906963f, 0.9339637f, 1.906963f, -0.9087066f },
	},
	{ /* Filter 7 */
		{ 3.296141f, -6.592283f, 3.296141f, 1.848497f, -0.8674186f },
		{ 0.9333942f, -0.9333942f, 0.0f, 0.8667884f, 0.0f },
		{ 0.0108022f, 0.0216045f, 0.0108022f, 1.856085f, -0.8992944f },
		{ 0.0102844f, 0.0205688f, 0.0102844f, 1.767107f, -0.8082442f },
		{ 1.123625f, -1.444494f, 0.7620287f, 1.444494f, -0.8856533f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Filter 8 */
		{ 0.9773131f, -1.954626f, 0.9773131f, 1.951051f, -0.9582015f },
		{ 0.9705518f, -1.941104f, 0.9705518f, 1.937553f, -0.9446542f },
		{ 0.0407585f, 0.0815171f, 0.0407585f, 1.649163f, -0.812197f },
		{ 0.0372598f, 0.0745196f, 0.0372598f, 1.507597f, -0.6566363f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	}
};

/* Per-preset gentle peak-gain trim for resonant Filter 1..8 so wet level stays balanced */
static const float k_zlfd_filter_trim[9] = {
	1.0f, 0.75f, 0.55f, 0.65f, 0.55f, 0.50f, 0.42f, 0.45f, 0.60f
};

/* Exact Zoom MS-70CDR Fx_DLY_LoFiDelay_dampCoeTbl[11][4][5] */
static const float k_zlfd_damp_tbl[11][4][5] = {
	{ /* Damp 0 */
		{ 0.614722f, 0.614722f, 0.0f, -0.06956889f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Damp 1 */
		{ 0.1282497f, 0.2564995f, 0.1282497f, 0.529305f, 0.02440567f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Damp 2 */
		{ 0.08690301f, 0.173806f, 0.08690301f, 0.7345346f, -0.03694361f },
		{ 1.044453f, -1.507597f, 0.6121835f, 1.507597f, -0.6566363f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Damp 3 */
		{ 0.03989391f, 0.07978783f, 0.03989391f, 1.404274f, -0.5430983f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Damp 4 */
		{ 0.02888135f, 0.05776269f, 0.02888135f, 1.500682f, -0.6011844f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Damp 5 */
		{ 0.02486671f, 0.04973342f, 0.02486671f, 1.539615f, -0.6261475f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 0.9929261f, -1.985852f, 0.9929261f, 1.985851f, -0.9858532f },
	},
	{ /* Damp 6 */
		{ 0.01221506f, 0.02443011f, 0.01221506f, 1.80709f, -0.849158f },
		{ 0.04753553f, 0.04753553f, 0.0f, 0.9049289f, 0.0f },
		{ 6.062759f, 0.2311505f, -4.393413f, -0.2311505f, -0.6693468f },
		{ 0.9929261f, -1.985852f, 0.9929261f, 1.985851f, -0.9858532f },
	},
	{ /* Damp 7 */
		{ 0.02000761f, 0.04001522f, 0.02000761f, 1.734595f, -0.7932435f },
		{ 13.67991f, -0.1705288f, -12.50805f, 0.1705288f, -0.1718642f },
		{ 0.9929255f, -1.985851f, 0.9929255f, 1.985849f, -0.9858532f },
		{ 0.2280836f, -0.3290782f, 0.1466261f, 0.3290782f, 0.6252902f },
	},
	{ /* Damp 8 */
		{ 0.1525438f, 0.1525438f, 0.0f, 0.6949125f, 0.0f },
		{ 0.9911727f, -1.982345f, 0.9911727f, 1.982343f, -0.9823477f },
		{ 1.061962f, -1.660941f, 0.637646f, 1.660941f, -0.6996076f },
		{ 0.9151356f, -1.40153f, 0.624948f, 1.40153f, -0.5400837f },
	},
	{ /* Damp 9 */
		{ 0.1876698f, 0.1876698f, 0.0f, 0.6949124f, 0.0f },
		{ 0.9859506f, -1.971901f, 0.9859506f, 1.971897f, -0.9719052f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	},
	{ /* Damp 10 */
		{ 0.1876698f, 0.1876698f, 0.0f, 0.6949124f, 0.0f },
		{ 0.9859506f, -1.971901f, 0.9859506f, 1.971897f, -0.9719052f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
	}
};

/* Ampero Mini Subdivision[] quarter-note multipliers (0..10) */
static float zlfd_sync_mult(uint16_t idx)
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

static inline float zlfd_clampf(float x, float lo, float hi)
{
	if (x < lo) return lo;
	if (x > hi) return hi;
	return x;
}

static inline float zlfd_interp_tbl(const float *tbl, uint32_t count, float norm)
{
	float pos = zlfd_clampf(norm, 0.0f, 1.0f) * (float)(count - 1U);
	uint32_t idx = (uint32_t)pos;
	float frac;
	if (idx >= count - 1U) return tbl[count - 1U];
	frac = pos - (float)idx;
	return tbl[idx] + frac * (tbl[idx + 1U] - tbl[idx]);
}

/* Direct Form II Transposed biquad matching Zoom's (+a1, +a2) convention */
static inline float zlfd_biquad(ZoomBiquadState_t *st, const float c[5], float x)
{
	float y = c[0] * x + st->s1;
	st->s1  = c[1] * x + c[3] * y + st->s2;
	st->s2  = c[2] * x + c[4] * y;
	return y;
}

/* Smooth analog soft clip for feedback loop & resonant filter protection */
static inline float zlfd_soft_clip(float x)
{
	return x / (1.0f + 0.5f * fabsf(x));
}

/* Fast sin(2*pi*phi) for vinyl wow/flutter modulation */
static inline float zlfd_fast_sin2pi(float phi)
{
	float p = phi;
	float sign = 1.0f;
	if (p >= 0.5f) { p -= 0.5f; sign = -1.0f; }
	if (p > 0.25f) { p = 0.5f - p; }
	float x = p * (2.0f * M_PI_F);
	float x2 = x * x;
	return sign * x * (1.0f + x2 * (-0.16666667f + 0.00833333f * x2));
}

/* Exact Zoom bit crusher: bitmask for integer depths (4..32), step quantizer for half-bits (4.5..7.5) */
static inline float zlfd_bitcrush(float x, uint16_t bits_idx)
{
	if (bits_idx >= 20U) return x; /* 32-bit clean */
	float half_step = k_zlfd_half_step_tbl[bits_idx];
	if (half_step > 0.0f)
	{
		float q = x / half_step;
		int32_t qi = (q >= 0.0f) ? (int32_t)(q + 0.5f) : (int32_t)(q - 0.5f);
		return (float)qi * half_step;
	}
	else
	{
		float clamped = zlfd_clampf(x, -0.999999f, 0.999999f);
		int32_t s32 = (int32_t)(clamped * 2147483648.0f);
		uint32_t masked = (uint32_t)s32 & k_zlfd_bit_mask_tbl[bits_idx];
		return (float)((int32_t)masked) * (1.0f / 2147483648.0f);
	}
}

static inline float zlfd_read_delay(const float *buf, uint32_t wr, float delay_samps)
{
	float rpos = (float)wr - delay_samps;
	uint32_t i0, i1;
	float frac;
	if (rpos < 0.0f) rpos += (float)ZOOM_LOFI_DLY_BUF_LEN;
	if (rpos >= (float)ZOOM_LOFI_DLY_BUF_LEN) rpos -= (float)ZOOM_LOFI_DLY_BUF_LEN;
	i0 = (uint32_t)rpos;
	i1 = i0 + 1U;
	if (i1 >= ZOOM_LOFI_DLY_BUF_LEN) i1 = 0U;
	frac = rpos - (float)i0;
	return buf[i0] + frac * (buf[i1] - buf[i0]);
}

void zoom_lofi_delay_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                          volatile uint16_t *knob, uint16_t *tap_tempo)
{
	ZoomLoFiDelayState_t *st = (ZoomLoFiDelayState_t *)state;
	float mix_norm   = knob ? ((float)knob[0] * (1.0f / 255.0f)) : 0.50f;
	float fb_norm    = knob ? ((float)knob[1] * (1.0f / 255.0f)) : 0.25f;
	float blend_norm = knob ? ((float)knob[5] * (1.0f / 255.0f)) : 0.60f;
	uint16_t t_raw   = knob ? knob[2] : 248U;

	(void)tap_tempo;
	if (!st) return;
	memset(st, 0, sizeof(*st));

	if (sdram_buf && (sdram_bytes >= ZOOM_LOFI_DLY_SDRAM_BYTES))
	{
		st->buf = (float *)sdram_buf;
		memset(sdram_buf, 0, ZOOM_LOFI_DLY_SDRAM_BYTES);
	}

	if (t_raw > 1980U) t_raw = 1980U;
	st->delay_sm = (20.0f + (float)t_raw) * (ZOOM_LOFI_DLY_SAMPLE_RATE * 0.001f);
	st->fb_sm    = zlfd_interp_tbl(k_zlfd_fb_tbl, 11U, fb_norm) * ZLFD_FB_NORM;
	st->dry_sm   = zlfd_interp_tbl(k_zlfd_mix_dry_tbl, 10U, mix_norm);
	st->wet_sm   = zlfd_interp_tbl(k_zlfd_mix_wet_tbl, 10U, mix_norm);
	st->blend_sm = blend_norm;
	st->rng      = 0x6D2B79F5U;
	st->last_flt_idx  = 0xFFU;
	st->last_damp_idx = 0xFFU;
}

void zoom_lofi_delay_process(void *state, float *data, uint16_t frame_size,
                             volatile uint16_t *knob, uint8_t *bypass_type,
                             uint8_t *module_switch, uint16_t *tap_tempo,
                             uint16_t *ext_param)
{
	ZoomLoFiDelayState_t *st = (ZoomLoFiDelayState_t *)state;
	uint8_t  enabled, sync_on, trail;
	float mix_norm, fb_norm, blend_norm;
	float fb_tgt, dry_tgt, wet_tgt, blend_tgt, time_ms, delay_tgt;
	uint16_t smpl_idx, bits_idx, damp_idx, flt_idx, vinyl_idx;
	uint32_t srr_div;
	float dust_amt, scratch_amt;
	uint8_t flt_stages;
	float flt_trim;
	uint32_t wr, srr_cnt, rng;
	float srr_hold, delay_sm, fb_sm, dry_sm, wet_sm, blend_sm;
	float dc_x1, dc_y1, wow_phase, crackle_env;
	uint16_t n;

	(void)bypass_type;
	(void)ext_param;

	if (!st || !st->buf || !data) return;

	enabled = module_switch ? ((*module_switch != 0U) ? 1U : 0U) : 1U;
	sync_on = (knob && knob[9] != 0U) ? 1U : 0U;
	trail   = (knob && knob[10] != 0U) ? 1U : 0U;

	if (!enabled && !trail)
	{
		return;
	}

	mix_norm   = knob ? ((float)knob[0] * (1.0f / 255.0f)) : 0.50f;
	fb_norm    = knob ? ((float)knob[1] * (1.0f / 255.0f)) : 0.25f;
	blend_norm = knob ? ((float)knob[5] * (1.0f / 255.0f)) : 0.60f;
	smpl_idx   = knob ? knob[3] : 5U;
	bits_idx   = knob ? knob[4] : 10U;
	damp_idx   = knob ? knob[6] : 0U;
	flt_idx    = knob ? knob[7] : 2U;
	vinyl_idx  = knob ? knob[8] : 0U;

	if (smpl_idx > 14U)  smpl_idx  = 14U;
	if (bits_idx > 20U)  bits_idx  = 20U;
	if (damp_idx > 10U)  damp_idx  = 10U;
	if (flt_idx > 8U)    flt_idx   = 8U;
	if (vinyl_idx > 18U) vinyl_idx = 18U;

	/* Reset filter states cleanly when switching Filter or Damp voicing presets */
	if (st->last_flt_idx != (uint8_t)flt_idx)
	{
		memset(st->flt_st, 0, sizeof(st->flt_st));
		st->last_flt_idx = (uint8_t)flt_idx;
	}
	if (st->last_damp_idx != (uint8_t)damp_idx)
	{
		memset(st->damp_st, 0, sizeof(st->damp_st));
		st->last_damp_idx = (uint8_t)damp_idx;
	}

	if (sync_on && tap_tempo && (*tap_tempo >= 100U))
	{
		uint16_t sub_idx = knob ? knob[2] : 4U;
		time_ms = (float)(*tap_tempo) * zlfd_sync_mult(sub_idx);
	}
	else
	{
		uint16_t t_raw = knob ? knob[2] : 248U;
		if (t_raw > 1980U) t_raw = 1980U;
		time_ms = 20.0f + (float)t_raw;
	}
	time_ms   = zlfd_clampf(time_ms, 20.0f, 2000.0f);
	delay_tgt = time_ms * (ZOOM_LOFI_DLY_SAMPLE_RATE * 0.001f);

	fb_tgt    = zlfd_interp_tbl(k_zlfd_fb_tbl, 11U, fb_norm) * ZLFD_FB_NORM;
	dry_tgt   = zlfd_interp_tbl(k_zlfd_mix_dry_tbl, 10U, mix_norm);
	wet_tgt   = zlfd_interp_tbl(k_zlfd_mix_wet_tbl, 10U, mix_norm);
	blend_tgt = zlfd_clampf(blend_norm, 0.0f, 1.0f);
	srr_div   = (uint32_t)k_zlfd_sample_tbl[smpl_idx];

	dust_amt    = k_zlfd_vinyl_tbl[vinyl_idx][0];
	scratch_amt = k_zlfd_vinyl_tbl[vinyl_idx][1];
	flt_stages  = k_zlfd_filter_stages[flt_idx];
	flt_trim    = k_zlfd_filter_trim[flt_idx];

	wr          = st->wr;
	srr_cnt     = st->srr_cnt;
	srr_hold    = st->srr_hold;
	rng         = st->rng;
	delay_sm    = st->delay_sm;
	fb_sm       = st->fb_sm;
	dry_sm      = st->dry_sm;
	wet_sm      = st->wet_sm;
	blend_sm    = st->blend_sm;
	dc_x1       = st->dc_x1;
	dc_y1       = st->dc_y1;
	wow_phase   = st->wow_phase;
	crackle_env = st->crackle_env;

	for (n = 0U; n < frame_size; n += 2U)
	{
		float dry_l = data[n];
		float dry_r = data[n + 1U];
		float in_mono = enabled ? (0.5f * (dry_l + dry_r)) : 0.0f;
		float wow_mod = 0.0f;
		float read_del, tap, crushed, lofi_sig, damp_sig, fb_sig, dc_y;
		float vinyl_noise = 0.0f;
		uint8_t s;

		delay_sm += ZLFD_TIME_SMOOTH  * (delay_tgt - delay_sm);
		fb_sm    += ZLFD_PARAM_SMOOTH * (fb_tgt - fb_sm);
		dry_sm   += ZLFD_PARAM_SMOOTH * (dry_tgt - dry_sm);
		wet_sm   += ZLFD_PARAM_SMOOTH * (wet_tgt - wet_sm);
		blend_sm += ZLFD_PARAM_SMOOTH * (blend_tgt - blend_sm);

		/* Subtle record wow/flutter pitch warble in S:1..S:9 mode */
		if (scratch_amt > 0.0f)
		{
			wow_mod = 18.0f * scratch_amt * zlfd_fast_sin2pi(wow_phase);
			wow_phase += (0.55f / ZOOM_LOFI_DLY_SAMPLE_RATE); /* 33.3 RPM = 0.555 Hz */
			if (wow_phase >= 1.0f) wow_phase -= 1.0f;
		}

		read_del = zlfd_clampf(delay_sm + wow_mod, 4.0f, (float)(ZOOM_LOFI_DLY_BUF_LEN - 4U));
		tap = zlfd_read_delay(st->buf, wr, read_del);

		/* 1. Sample-rate reduction (exact Zoom _LoFi_SampleTbl) */
		if (srr_cnt == 0U)
		{
			srr_hold = tap;
		}
		srr_cnt++;
		if (srr_cnt >= srr_div) srr_cnt = 0U;

		/* 2. Bit-crushing (exact Zoom _LoFi_BitMaskTbl / _LoFi_BitsTbl) */
		crushed = zlfd_bitcrush(srr_hold, bits_idx);

		/* 3. Blend clean delayed tap vs crushed lo-fi tap */
		lofi_sig = tap + blend_sm * (crushed - tap);

		/* 4. Exact Zoom feedback damping 4-stage biquad chain */
		damp_sig = lofi_sig;
		damp_sig = zlfd_biquad(&st->damp_st[0], k_zlfd_damp_tbl[damp_idx][0], damp_sig);
		if (damp_idx >= 2U)
		{
			if (damp_idx == 2U || damp_idx >= 6U)
				damp_sig = zlfd_biquad(&st->damp_st[1], k_zlfd_damp_tbl[damp_idx][1], damp_sig);
			if (damp_idx >= 6U && damp_idx <= 8U)
				damp_sig = zlfd_biquad(&st->damp_st[2], k_zlfd_damp_tbl[damp_idx][2], damp_sig);
			if (damp_idx >= 5U && damp_idx <= 8U)
				damp_sig = zlfd_biquad(&st->damp_st[3], k_zlfd_damp_tbl[damp_idx][3], damp_sig);
		}

		/* Exact Zoom DC blocker + smooth saturation inside feedback loop */
		dc_y  = 0.9985772f * (damp_sig - dc_x1) + 0.9971545f * dc_y1;
		dc_x1 = damp_sig;
		dc_y1 = dc_y;

		fb_sig = zlfd_soft_clip(in_mono + dc_y * fb_sm);
		st->buf[wr] = fb_sig;
		wr++;
		if (wr >= ZOOM_LOFI_DLY_BUF_LEN) wr = 0U;

		/* 5. Exact Zoom 7-stage voicing Filter on wet output */
		for (s = 0U; s < flt_stages; s++)
		{
			lofi_sig = zlfd_biquad(&st->flt_st[s], k_zlfd_filter_tbl[flt_idx][s], lofi_sig);
		}
		if (flt_stages > 0U)
		{
			lofi_sig = zlfd_soft_clip(lofi_sig * flt_trim);
		}

		/* 6. Exact Zoom Vinyl dust / scratch generator (shaped by 3-biquad vinyl EQ) */
		if (vinyl_idx > 0U)
		{
			float white, pulse = 0.0f;
			/* Fast xorshift32 PRNG */
			rng ^= rng << 13;
			rng ^= rng >> 17;
			rng ^= rng << 5;
			white = (float)((int32_t)rng) * (1.0f / 2147483648.0f);

			/* Sparse dust crackles / deeper scratch pops */
			if (dust_amt > 0.0f)
			{
				if ((rng & 0x3FFFU) < (uint32_t)(6U + 18U * dust_amt))
				{
					pulse = white * (0.28f * dust_amt);
				}
				vinyl_noise = white * (0.012f * dust_amt) + pulse;
			}
			else
			{
				if ((rng & 0x3FFFU) < (uint32_t)(10U + 28U * scratch_amt))
				{
					pulse = white * (0.45f * scratch_amt);
				}
				vinyl_noise = white * (0.020f * scratch_amt) + pulse;
			}

			/* Gate crackle softly with signal presence + subtle continuous floor */
			crackle_env += 0.002f * (fabsf(lofi_sig) - crackle_env);
			vinyl_noise *= (0.35f + 1.8f * crackle_env);

			/* Shape through exact Zoom 3-biquad vinyl filter */
			vinyl_noise = zlfd_biquad(&st->vinyl_st[0], k_zlfd_vinyl_eq[0], vinyl_noise);
			vinyl_noise = zlfd_biquad(&st->vinyl_st[1], k_zlfd_vinyl_eq[1], vinyl_noise);
			vinyl_noise = zlfd_biquad(&st->vinyl_st[2], k_zlfd_vinyl_eq[2], vinyl_noise);

			lofi_sig += vinyl_noise;
		}

		/* 7. Exact Zoom Dry/Wet output mix (stereo dry preserved; Trail keeps dry unity when bypassed) */
		if (enabled)
		{
			data[n]      = dry_l * dry_sm + lofi_sig * wet_sm;
			data[n + 1U] = dry_r * dry_sm + lofi_sig * wet_sm;
		}
		else
		{
			data[n]      = dry_l + lofi_sig * wet_sm;
			data[n + 1U] = dry_r + lofi_sig * wet_sm;
		}
	}

	st->wr          = wr;
	st->srr_cnt     = srr_cnt;
	st->srr_hold    = srr_hold;
	st->rng         = rng;
	st->delay_sm    = delay_sm;
	st->fb_sm       = fb_sm;
	st->dry_sm      = dry_sm;
	st->wet_sm      = wet_sm;
	st->blend_sm    = blend_sm;
	st->dc_x1       = dc_x1;
	st->dc_y1       = dc_y1;
	st->wow_phase   = wow_phase;
	st->crackle_env = crackle_env;
}
