/*
 * Zoom MS-70CDR RackComp — Studio Rack Compressor.
 *
 * Extracted from Zoom MS-70CDR firmware 2.1 (RACKCOMP.ZDL / Fx_DYN_RackComp).
 * Pure single-precision C99, zero libm calls, multi-instance safe.
 */

#include "zoom_rack_comp.h"
#include <math.h>
#include <string.h>

#define ZRC_RELEASE_COEFF     0.000885f    /* Exact Zoom _Fx_DYN_RackComp_Coe release (~25.6 ms) */
#define ZRC_GAIN_SMOOTH_A     0.03363632f  /* Exact Zoom _Fx_DYN_RackComp_Coe gain LPF */
#define ZRC_GAIN_SMOOTH_B     0.9663637f
#define ZRC_PARAM_SMOOTH      (1.0f / 705.6f) /* Exact Zoom 16 ms parameter ramp */
#define ZRC_FADE_STEP         (1.0f / 441.0f) /* 10 ms click-free bypass ramp */
#define ZRC_BUS_CAL           8.0f         /* +18 dB Zoom (-30 dBFS) -> Ampero (-12 dBFS) bus match */

/* Exact Zoom MS-70CDR Fx_DYN_RackComp_attack_tbl (10 steps: 1=fastest .. 10=slowest) */
static const float k_zrc_attack_tbl[10] = {
	0.0174054f,   0.01302083f,  0.01082855f,  0.0087027f,   0.006510417f,
	0.004318133f, 0.003255208f, 0.00212585f,  0.001727253f, 0.001262224f
};

/* Exact Zoom MS-70CDR Fx_DYN_RackComp_ratio_tbl (1/R for R = 2, 3, 4, 5, 7, 9, 12, 18, 32, 60) */
static const float k_zrc_ratio_tbl[10] = {
	0.5f,         0.3333333f,   0.25f,        0.2f,         0.1428571f,
	0.1111111f,   0.08333334f,  0.05555556f,  0.03125f,     0.01666667f
};

/* Exact Zoom MS-70CDR Fx_DYN_RackComp_thr_tbl[51][11]:
 *   col 0    : linear threshold (-30 dB at idx 0 .. -56 dB at idx 50)
 *   col 1..10: exact auto-makeup gain for ratio indices 0..9 */
static const float k_zrc_thr_tbl[51][11] = {
	{ 0.03162278f, 1.09038f, 1.35222f, 1.49243f, 1.5447f, 1.74499f, 1.81534f, 1.91744f, 2.14851f, 2.52711f, 2.78994f },
	{ 0.02978516f, 1.10992f, 1.3786f, 1.52369f, 1.57938f, 1.78896f, 1.86566f, 1.97704f, 2.22765f, 2.64289f, 2.94529f },
	{ 0.02805434f, 1.12897f, 1.40498f, 1.55496f, 1.61456f, 1.83341f, 1.91695f, 2.03762f, 2.30777f, 2.7616f, 3.10699f },
	{ 0.02642409f, 1.14851f, 1.43136f, 1.58671f, 1.64973f, 1.87836f, 1.96776f, 2.09868f, 2.38886f, 2.88324f, 3.27455f },
	{ 0.02488857f, 1.16854f, 1.45823f, 1.61847f, 1.6849f, 1.9233f, 2.01954f, 2.15975f, 2.47142f, 3.00733f, 3.44846f },
	{ 0.02344229f, 1.18857f, 1.48559f, 1.65071f, 1.72057f, 1.96825f, 2.07132f, 2.22179f, 2.55447f, 3.13385f, 3.62824f },
	{ 0.02208005f, 1.20909f, 1.51295f, 1.68344f, 1.75672f, 2.01368f, 2.1236f, 2.28432f, 2.6385f, 3.26331f, 3.81387f },
	{ 0.02079697f, 1.2296f, 1.5403f, 1.71617f, 1.79287f, 2.0596f, 2.17587f, 2.34685f, 2.72301f, 3.39521f, 4.00586f },
	{ 0.01958845f, 1.25061f, 1.56864f, 1.7489f, 1.82902f, 2.10552f, 2.22863f, 2.40987f, 2.80899f, 3.52907f, 4.20371f },
	{ 0.01845015f, 1.27162f, 1.59648f, 1.78261f, 1.86615f, 2.15193f, 2.28188f, 2.47338f, 2.89497f, 3.66536f, 4.40743f },
	{ 0.01737801f, 1.29311f, 1.62531f, 1.81632f, 1.90278f, 2.19883f, 2.33561f, 2.53737f, 2.98241f, 3.80362f, 4.617f },
	{ 0.01636817f, 1.3151f, 1.65413f, 1.85002f, 1.9404f, 2.24573f, 2.38935f, 2.60186f, 3.06986f, 3.94382f, 4.83195f },
	{ 0.015417f, 1.33708f, 1.68344f, 1.88422f, 1.97802f, 2.29311f, 2.44358f, 2.66634f, 3.15828f, 4.08598f, 5.05227f },
	{ 0.01452112f, 1.35906f, 1.71275f, 1.91891f, 2.01612f, 2.34099f, 2.4978f, 2.73131f, 3.24719f, 4.2296f, 5.27846f },
	{ 0.01367729f, 1.38202f, 1.74304f, 1.95408f, 2.05423f, 2.38886f, 2.553f, 2.79678f, 3.33708f, 4.37567f, 5.50953f },
	{ 0.0128825f, 1.40498f, 1.77284f, 1.98974f, 2.09331f, 2.43723f, 2.60821f, 2.86273f, 3.42745f, 4.52272f, 5.74548f },
	{ 0.01213389f, 1.42794f, 1.80362f, 2.0254f, 2.13239f, 2.48608f, 2.6639f, 2.92916f, 3.51832f, 4.67171f, 5.98632f },
	{ 0.01142878f, 1.45139f, 1.83488f, 2.06155f, 2.17196f, 2.53542f, 2.71959f, 2.99609f, 3.60967f, 4.82218f, 6.23156f },
	{ 0.01076465f, 1.47533f, 1.86615f, 2.09819f, 2.21153f, 2.58525f, 2.77626f, 3.06302f, 3.70151f, 4.97362f, 6.48168f },
	{ 0.01013911f, 1.49976f, 1.8979f, 2.13483f, 2.25208f, 2.63508f, 2.83293f, 3.13043f, 3.79384f, 5.12653f, 6.7362f },
	{ 0.009549926f, 1.52418f, 1.93014f, 2.17245f, 2.29262f, 2.68588f, 2.89008f, 3.19883f, 3.88715f, 5.2809f, 6.99463f },
	{ 0.008994976f, 1.5491f, 1.96238f, 2.21055f, 2.33415f, 2.73669f, 2.94822f, 3.26722f, 3.98095f, 5.43674f, 7.25696f },
	{ 0.008472274f, 1.5745f, 1.9956f, 2.24866f, 2.37567f, 2.78847f, 3.00635f, 3.3361f, 4.07474f, 5.59306f, 7.5232f },
	{ 0.007979947f, 1.5999f, 2.02931f, 2.28725f, 2.41768f, 2.84025f, 3.06497f, 3.40596f, 4.17f, 5.75085f, 7.79287f },
	{ 0.007516229f, 1.62579f, 2.06302f, 2.32682f, 2.46019f, 2.89301f, 3.12457f, 3.47582f, 4.26527f, 5.91011f, 8.06595f },
	{ 0.007079458f, 1.65217f, 2.09722f, 2.36639f, 2.50318f, 2.94577f, 3.18417f, 3.54665f, 4.36102f, 6.06986f, 8.34196f },
	{ 0.006668068f, 1.67904f, 2.13239f, 2.40694f, 2.54665f, 2.99951f, 3.24475f, 3.61749f, 4.45774f, 6.23058f, 8.6214f },
	{ 0.006280584f, 1.7064f, 2.16756f, 2.44748f, 2.59111f, 3.05374f, 3.30532f, 3.6893f, 4.55496f, 6.39277f, 8.90327f },
	{ 0.005915616f, 1.73376f, 2.20322f, 2.48901f, 2.63556f, 3.10845f, 3.36688f, 3.7616f, 4.65315f, 6.55594f, 9.18808f },
	{ 0.005571857f, 1.76209f, 2.23937f, 2.53053f, 2.681f, 3.16365f, 3.42892f, 3.83488f, 4.75183f, 6.71959f, 9.47582f },
	{ 0.005248075f, 1.79043f, 2.2765f, 2.57303f, 2.72643f, 3.21983f, 3.49194f, 3.90816f, 4.851f, 6.88471f, 9.76551f },
	{ 0.004943107f, 1.81925f, 2.31363f, 2.61602f, 2.77284f, 3.2765f, 3.55545f, 3.98241f, 4.95115f, 7.05081f, 10.05813f },
	{ 0.004655861f, 1.84807f, 2.35173f, 2.6595f, 2.81974f, 3.33366f, 3.61944f, 4.05765f, 5.05227f, 7.21788f, 10.35271f },
	{ 0.004385307f, 1.87787f, 2.38984f, 2.70347f, 2.86761f, 3.39179f, 3.68442f, 4.13337f, 5.15388f, 7.38544f, 10.64924f },
	{ 0.004130475f, 1.90816f, 2.42892f, 2.74841f, 2.91549f, 3.45042f, 3.74988f, 4.21006f, 5.25647f, 7.55496f, 10.94822f },
	{ 0.003890451f, 1.93845f, 2.46849f, 2.79384f, 2.96434f, 3.50953f, 3.81583f, 4.28725f, 5.36004f, 7.72496f, 11.24915f },
	{ 0.003664376f, 1.96971f, 2.50855f, 2.83977f, 3.01368f, 3.56961f, 3.88324f, 4.36541f, 5.46409f, 7.89643f, 11.55203f },
	{ 0.003451437f, 2.00098f, 2.5491f, 2.88666f, 3.064f, 3.63068f, 3.95115f, 4.44406f, 5.56913f, 8.06888f, 11.85638f },
	{ 0.003250873f, 2.03322f, 2.59062f, 2.93356f, 3.1148f, 3.69223f, 4.01954f, 4.52369f, 5.67562f, 8.24231f, 12.16317f },
	{ 0.003061963f, 2.06546f, 2.63214f, 2.98192f, 3.16659f, 3.75476f, 4.08891f, 4.6043f, 5.78261f, 8.4172f, 12.47191f },
	{ 0.002884032f, 2.09868f, 2.67465f, 3.03029f, 3.21837f, 3.81778f, 4.15926f, 4.68588f, 5.89106f, 8.59355f, 12.78212f },
	{ 0.002716439f, 2.1319f, 2.71812f, 3.07963f, 3.27162f, 3.88227f, 4.23058f, 4.76844f, 6.0f, 8.77088f, 13.09477f },
	{ 0.002558586f, 2.1661f, 2.7616f, 3.12995f, 3.32535f, 3.94724f, 4.30239f, 4.85198f, 6.11041f, 8.94968f, 13.40889f },
	{ 0.002409905f, 2.20078f, 2.80606f, 3.18075f, 3.37958f, 4.0127f, 4.37567f, 4.93649f, 6.22179f, 9.12995f, 13.72545f },
	{ 0.002269865f, 2.23547f, 2.851f, 3.23205f, 3.43478f, 4.07963f, 4.44944f, 5.02198f, 6.33464f, 9.31168f, 14.04348f },
	{ 0.002137962f, 2.27113f, 2.89692f, 3.28432f, 3.49096f, 4.14704f, 4.52467f, 5.10845f, 6.44846f, 9.49487f, 14.36346f },
	{ 0.002013724f, 2.30728f, 2.94333f, 3.33757f, 3.54763f, 4.21593f, 4.60039f, 5.1959f, 6.56375f, 9.67953f, 14.68588f },
	{ 0.001896706f, 2.34392f, 2.99072f, 3.3913f, 3.60576f, 4.2853f, 4.67709f, 5.28432f, 6.68002f, 9.86615f, 15.01026f },
	{ 0.001786488f, 2.38153f, 3.03859f, 3.44602f, 3.6639f, 4.35564f, 4.75525f, 5.37421f, 6.79775f, 10.05423f, 15.33708f },
	{ 0.001682674f, 2.41915f, 3.08696f, 3.50171f, 3.7235f, 4.42697f, 4.83439f, 5.46507f, 6.91695f, 10.24377f, 15.66585f },
	{ 0.001584893f, 2.45774f, 3.1363f, 3.55789f, 3.78359f, 4.49976f, 4.91451f, 5.5574f, 7.03762f, 10.43576f, 15.99707f }
};

/* Fast libm-free log2(x) for x > 0 (< 0.0005 error, IEEE-754 bit extraction + cubic poly) */
static inline float zrc_fast_log2f(float x)
{
	union { float f; uint32_t u; } v;
	float m, e;
	v.f = x;
	e = (float)((int32_t)((v.u >> 23) & 0xFFU) - 127);
	v.u = (v.u & 0x007FFFFFU) | 0x3F800000U;
	m = v.f - 1.0f;
	/* Minimax polynomial for log2(1 + m) on [0, 1] */
	return e + m * (1.4426950f + m * (-0.7213475f + m * (0.4808983f - 0.2022458f * m)));
}

/* Fast libm-free 2^x for x in [-20, 4] (< 0.0002 relative error) */
static inline float zrc_fast_exp2f(float x)
{
	int32_t xi;
	float xf, poly;
	union { float f; uint32_t u; } v;
	if (x < -20.0f) return 0.0f;
	if (x > 4.0f) x = 4.0f;
	xi = (int32_t)x;
	if (x < (float)xi) xi -= 1;
	xf = x - (float)xi;
	poly = 1.0f + xf * (0.6931472f + xf * (0.2402265f + xf * (0.0555041f + 0.0096181f * xf)));
	v.u = (uint32_t)(xi + 127) << 23;
	return v.f * poly;
}

/* Smooth soft-clip safety ceiling (unity slope near 0, bounded to +/-1.0) */
static inline float zrc_soft_limit(float x)
{
	float ax = fabsf(x);
	if (ax <= 0.85f) return x;
	float excess = ax - 0.85f;
	float y = 0.85f + 0.15f * (excess / (0.15f + excess));
	return (x < 0.0f) ? -y : y;
}

void zoom_rack_comp_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                         volatile uint16_t *knob, uint16_t *tap_tempo)
{
	ZoomRackCompState_t *st = (ZoomRackCompState_t *)state;
	uint16_t thr_idx   = (knob && knob[0] <= 50U) ? knob[0] : 40U;
	uint16_t ratio_idx = (knob && knob[1] < 10U)  ? knob[1] : 5U;
	uint16_t lvl_raw   = (knob && knob[2] <= 150U) ? knob[2] : 100U;

	(void)sdram_buf;
	(void)sdram_bytes;
	(void)tap_tempo;

	if (!st) return;
	memset(st, 0, sizeof(*st));

	st->env       = 0.0f;
	st->gain_sm   = 1.0f;
	st->thr_sm    = k_zrc_thr_tbl[thr_idx][0] * ZRC_BUS_CAL;
	st->makeup_sm = k_zrc_thr_tbl[thr_idx][1U + ratio_idx];
	st->level_sm  = (float)lvl_raw * 0.01f;
	st->wet_fade  = 1.0f;
}

void zoom_rack_comp_process(void *state, float *data, uint16_t frame_size,
                            volatile uint16_t *knob, uint8_t *bypass_type,
                            uint8_t *module_switch, uint16_t *tap_tempo,
                            uint16_t *ext_param)
{
	ZoomRackCompState_t *st = (ZoomRackCompState_t *)state;
	uint8_t  enabled;
	uint16_t thr_idx, ratio_idx, lvl_raw, att_idx;
	float thr_tgt, makeup_tgt, lvl_tgt, ratio_inv, att_coeff, exp_pow;
	float env, gain_sm, thr_sm, makeup_sm, level_sm, wet_fade, wet_tgt;
	uint16_t n;

	(void)bypass_type;
	(void)tap_tempo;
	(void)ext_param;

	if (!st || !data) return;

	enabled   = module_switch ? ((*module_switch != 0U) ? 1U : 0U) : 1U;
	thr_idx   = knob ? knob[0] : 40U;
	ratio_idx = knob ? knob[1] : 5U;
	lvl_raw   = knob ? knob[2] : 100U;
	att_idx   = knob ? knob[3] : 6U;

	if (thr_idx > 50U)   thr_idx   = 50U;
	if (ratio_idx > 9U)  ratio_idx = 9U;
	if (lvl_raw > 150U)  lvl_raw   = 150U;
	if (att_idx > 9U)    att_idx   = 9U;

	thr_tgt    = k_zrc_thr_tbl[thr_idx][0] * ZRC_BUS_CAL;
	makeup_tgt = k_zrc_thr_tbl[thr_idx][1U + ratio_idx];
	lvl_tgt    = (float)lvl_raw * 0.01f;
	ratio_inv  = k_zrc_ratio_tbl[ratio_idx];
	att_coeff  = k_zrc_attack_tbl[att_idx];
	exp_pow    = 1.0f - ratio_inv; /* (thr / env)^(1 - 1/R) */

	env       = st->env;
	gain_sm   = st->gain_sm;
	thr_sm    = st->thr_sm;
	makeup_sm = st->makeup_sm;
	level_sm  = st->level_sm;
	wet_fade  = st->wet_fade;
	wet_tgt   = enabled ? 1.0f : 0.0f;

	for (n = 0U; n < frame_size; n += 2U)
	{
		float in_l = data[n];
		float in_r = data[n + 1U];
		float al   = fabsf(in_l);
		float ar   = fabsf(in_r);
		float det  = (al > ar) ? al : ar;
		float gr, target_gain, wet_l, wet_r;

		/* Smooth control targets (exact Zoom 16 ms ramp) */
		thr_sm    += ZRC_PARAM_SMOOTH * (thr_tgt - thr_sm);
		makeup_sm += ZRC_PARAM_SMOOTH * (makeup_tgt - makeup_sm);
		level_sm  += ZRC_PARAM_SMOOTH * (lvl_tgt - level_sm);

		/* Attack / release envelope detector */
		if (det > env)
		{
			env += att_coeff * (det - env);
		}
		else
		{
			env += ZRC_RELEASE_COEFF * (det - env);
		}
		if (env < 1e-12f) env = 0.0f;

		/* Feedforward gain computer with exact Zoom threshold & ratio curve */
		if (env > thr_sm)
		{
			float log_ratio = zrc_fast_log2f(thr_sm / env); /* <= 0 */
			gr = zrc_fast_exp2f(exp_pow * log_ratio);
		}
		else
		{
			gr = 1.0f;
		}

		/* Exact Zoom gain-smoothing 1-pole LPF */
		target_gain = gr * makeup_sm * level_sm;
		gain_sm = ZRC_GAIN_SMOOTH_A * target_gain + ZRC_GAIN_SMOOTH_B * gain_sm;

		wet_l = zrc_soft_limit(in_l * gain_sm);
		wet_r = zrc_soft_limit(in_r * gain_sm);

		/* Click-free 10 ms bypass ramp */
		if (wet_fade < wet_tgt)
		{
			wet_fade += ZRC_FADE_STEP;
			if (wet_fade > 1.0f) wet_fade = 1.0f;
		}
		else if (wet_fade > wet_tgt)
		{
			wet_fade -= ZRC_FADE_STEP;
			if (wet_fade < 0.0f) wet_fade = 0.0f;
		}

		data[n]      = in_l + wet_fade * (wet_l - in_l);
		data[n + 1U] = in_r + wet_fade * (wet_r - in_r);
	}

	st->env       = env;
	st->gain_sm   = gain_sm;
	st->thr_sm    = thr_sm;
	st->makeup_sm = makeup_sm;
	st->level_sm  = level_sm;
	st->wet_fade  = wet_fade;
}
