/*
 * DSP 负载百分比计算、告警等级判定及文本格式化辅助函数。
 * Pure helpers for DSP load percentage calculation, severity levels, and label formatting.
 */

#ifndef __DSP_LOAD_CALC_H
#define __DSP_LOAD_CALC_H

#include <stdint.h>

/* 64 stereo samples @ 44.1 kHz = 1451.247 us audio frame budget. */
#define DSP_FRAME_BUDGET_US       1451U
#define DSP_OVERLOAD_THRESHOLD_US 1440U
#define DSP_LOAD_WARN_PCT         70U
#define DSP_LOAD_CRIT_PCT         90U

typedef enum
{
	DSP_LOAD_LEVEL_OK = 0,
	DSP_LOAD_LEVEL_WARN = 1,
	DSP_LOAD_LEVEL_CRIT = 2
} DspLoadLevel_t;

static inline uint8_t DspLoadCalcPercent(uint32_t process_time_us)
{
	uint32_t pct;

	if (process_time_us > DSP_OVERLOAD_THRESHOLD_US)
	{
		return 100U;
	}

	pct = (process_time_us * 100U + (DSP_FRAME_BUDGET_US / 2U)) / DSP_FRAME_BUDGET_US;
	if (pct > 99U)
	{
		pct = 99U;
	}

	return (uint8_t)pct;
}

static inline DspLoadLevel_t DspLoadGetLevel(uint8_t pct, uint8_t overloaded)
{
	if (overloaded || (pct >= DSP_LOAD_CRIT_PCT))
	{
		return DSP_LOAD_LEVEL_CRIT;
	}
	if (pct >= DSP_LOAD_WARN_PCT)
	{
		return DSP_LOAD_LEVEL_WARN;
	}
	return DSP_LOAD_LEVEL_OK;
}

/* Formats "DSP 0%" .. "DSP 100%" into buf (caller must provide >= 10 bytes). */
static inline void DspLoadFormatText(char *buf, uint8_t pct, uint8_t overloaded)
{
	uint8_t val = overloaded ? 100U : ((pct > 100U) ? 100U : pct);
	uint8_t pos = 0;

	buf[pos++] = 'D';
	buf[pos++] = 'S';
	buf[pos++] = 'P';
	buf[pos++] = ' ';

	if (val >= 100U)
	{
		buf[pos++] = '1';
		buf[pos++] = '0';
		buf[pos++] = '0';
	}
	else if (val >= 10U)
	{
		buf[pos++] = (char)('0' + (val / 10U));
		buf[pos++] = (char)('0' + (val % 10U));
	}
	else
	{
		buf[pos++] = (char)('0' + val);
	}

	buf[pos++] = '%';
	buf[pos] = '\0';
}

#endif
