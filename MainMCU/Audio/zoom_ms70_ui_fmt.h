/*
 * UI display formatting helpers for Zoom MS-70CDR custom effects on MainMCU.
 * Shared across fx1_parameters.c, fx2_parameters.c, fx3_mod_parameters.c, delay_parameters.c.
 */

#ifndef __ZOOM_MS70_UI_FMT_H
#define __ZOOM_MS70_UI_FMT_H

#include <stdint.h>

static inline void zoom_fmt_copy(uint8_t *dst, const char *src)
{
	while (*src != '\0')
	{
		*dst++ = (uint8_t)*src++;
	}
	*dst = '\0';
}

/* Unsigned integer 0..999 */
static inline void zoom_fmt_uint(uint32_t val, uint8_t *dst)
{
	uint8_t i = 0U;
	if (val >= 100U)
	{
		dst[i++] = (uint8_t)('0' + (val / 100U) % 10U);
		dst[i++] = (uint8_t)('0' + (val / 10U) % 10U);
		dst[i++] = (uint8_t)('0' + (val % 10U));
	}
	else if (val >= 10U)
	{
		dst[i++] = (uint8_t)('0' + (val / 10U));
		dst[i++] = (uint8_t)('0' + (val % 10U));
	}
	else
	{
		dst[i++] = (uint8_t)('0' + val);
	}
	dst[i] = '\0';
}

/* Pitch SHFT Shift (0..25 -> "-12" .. "-1", "0", "+1" .. "+12", "+24") */
static inline void zoom_fmt_pitch_shift(uint32_t val, uint8_t *dst)
{
	static const char * const k_shift_str[26] = {
		"-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1",
		"0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12", "+24"
	};
	if (val > 25U) val = 25U;
	zoom_fmt_copy(dst, k_shift_str[val]);
}

/* Pitch SHFT Fine (0..50 -> "-25" .. "0" .. "+25") */
static inline void zoom_fmt_pitch_fine(uint32_t val, uint8_t *dst)
{
	int32_t v;
	uint8_t i = 0U;
	if (val > 50U) val = 50U;
	v = (int32_t)val - 25;
	if (v < 0)
	{
		dst[i++] = '-';
		v = -v;
	}
	else if (v > 0)
	{
		dst[i++] = '+';
	}
	zoom_fmt_uint((uint32_t)v, dst + i);
}

/* RackComp Ratio / Attack (0..9 -> "1".."10") */
static inline void zoom_fmt_offset1(uint32_t val, uint8_t *dst)
{
	zoom_fmt_uint(val + 1U, dst);
}

/* Lo-Fi Delay Sample (0..14 -> "1/128" .. "1/1") */
static inline void zoom_fmt_lofi_sample(uint32_t val, uint8_t *dst)
{
	static const char * const k_smpl[15] = {
		"1/128", "1/64", "1/32", "1/24", "1/12", "1/10", "1/9", "1/8",
		"1/7", "1/6", "1/5", "1/4", "1/3", "1/2", "1/1"
	};
	if (val > 14U) val = 14U;
	zoom_fmt_copy(dst, k_smpl[val]);
}

/* Lo-Fi Delay Bits (0..20 -> "4", "4.5" .. "32") */
static inline void zoom_fmt_lofi_bits(uint32_t val, uint8_t *dst)
{
	static const char * const k_bits[21] = {
		"4", "4.5", "5", "5.5", "6", "6.5", "7", "7.5", "8", "9",
		"10", "11", "12", "13", "14", "15", "16", "18", "20", "24", "32"
	};
	if (val > 20U) val = 20U;
	zoom_fmt_copy(dst, k_bits[val]);
}

/* Lo-Fi Delay Filter (0..8 -> "OFF", "1".."8") */
static inline void zoom_fmt_lofi_filter(uint32_t val, uint8_t *dst)
{
	if (val == 0U)
	{
		zoom_fmt_copy(dst, "OFF");
	}
	else
	{
		if (val > 8U) val = 8U;
		zoom_fmt_uint(val, dst);
	}
}

/* Lo-Fi Delay Vinyl (0..18 -> "OFF", "D:1".."D:9", "S:1".."S:9") */
static inline void zoom_fmt_lofi_vinyl(uint32_t val, uint8_t *dst)
{
	static const char * const k_vinyl[19] = {
		"OFF",
		"D:1", "D:2", "D:3", "D:4", "D:5", "D:6", "D:7", "D:8", "D:9",
		"S:1", "S:2", "S:3", "S:4", "S:5", "S:6", "S:7", "S:8", "S:9"
	};
	if (val > 18U) val = 18U;
	zoom_fmt_copy(dst, k_vinyl[val]);
}

#endif /* __ZOOM_MS70_UI_FMT_H */
