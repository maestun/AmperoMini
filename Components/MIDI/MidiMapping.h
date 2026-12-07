/*
 * 通用 USB MIDI 通道匹配、Bank/PC 预设索引计算和块/效果/参数 CC 映射辅助函数。
 * Pure helpers for USB MIDI channel matching, Bank/PC patch mapping, and block/effect/parameter CC scaling.
 */

#ifndef _MIDI_MAPPING_H_
#define _MIDI_MAPPING_H_

#include <stdint.h>

/* Bank Select & Preset ranges (User: 0..98 = U01..U99, Factory: 99..197 = P01..P99). */
#define MIDI_CC_BANK_SELECT_MSB   0U
#define MIDI_CC_BANK_SELECT_LSB  32U
#define MIDI_USER_PATCH_COUNT    99U
#define MIDI_MAX_PATCH_INDEX    197U

/* Basic MIDI CC control map (zero conflict with stock Hotone CCs 0..88). */
#define MIDI_CC_SET_CHANNEL      90U  /* 0 = Omni (all channels), 1..16 = Channel 1..16 (saved to Flash) */
#define MIDI_MAX_CHANNEL         16U

#define MIDI_CC_SELECT_BLOCK    102U  /* 0=FX1, 1=FX2, 2=AMP, 3=NR, 4=CAB, 5=EQ, 6=FX3, 7=DLY, 8=REVB */
#define MIDI_CC_SELECT_EFFECT   103U  /* 0..(block_count-1): select effect model in active block */
#define MIDI_CC_BLOCK_BYPASS    104U  /* 0..63=OFF, 64..127=ON for active block */
#define MIDI_CC_PARAM_BASE      105U  /* CC 105..119 -> Parameter 0..14 of active block (scaled 0..127) */
#define MIDI_CC_PARAM_LAST      119U
#define MIDI_BLOCK_COUNT          9U

/* Effect model counts per block (must stay in sync with AudioAlgorCun[0..8]). */
static inline uint16_t MidiGetBlockEffectCount(uint8_t block)
{
	switch (block)
	{
	case 0U: return 60U;  /* FX1 */
	case 1U: return 60U;  /* FX2 / DRV */
	case 2U: return 68U;  /* AMP (55 built-in + 5 Sound Clones + 8 NAM A2 Lite) */
	case 3U: return 2U;   /* NR */
	case 4U: return 70U;  /* CAB / IR */
	case 5U: return 7U;   /* EQ */
	case 6U: return 30U;  /* FX3 / MOD */
	case 7U: return 17U;  /* DLY */
	case 8U: return 11U;  /* REVB */
	default: return 0U;
	}
}

/* cfg_ch: 0 = Omni (all channels), 1..16 = 1-based MIDI channel. */
static inline uint8_t MidiIsValidChannel(uint8_t ch)
{
	return (ch <= MIDI_MAX_CHANNEL) ? 1U : 0U;
}

static inline uint8_t MidiChannelMatches(uint16_t cfg_ch, uint8_t status_byte)
{
	uint8_t msg_ch_1based = (uint8_t)((status_byte & 0x0FU) + 1U);
	return ((cfg_ch == 0U) || (cfg_ch == (uint16_t)msg_ch_1based)) ? 1U : 0U;
}

/* Maps Bank Select (0 = User, >=1 = Factory) + Program Change (0..127) to patch index 0..197.
 * With bank_sel == 0 (default): PC 0..98 -> User U01..U99, PC 99..127 -> Factory P01..P29.
 * With bank_sel >= 1:           PC 0..98 -> Factory P01..P99 (clamped at 197). */
static inline uint8_t MidiCalcPatchIndex(uint8_t bank_sel, uint8_t pc_num)
{
	uint16_t patch;

	if (bank_sel == 0U)
	{
		patch = (uint16_t)(pc_num & 0x7FU);
	}
	else
	{
		patch = (uint16_t)MIDI_USER_PATCH_COUNT + (uint16_t)(pc_num & 0x7FU);
	}

	if (patch > MIDI_MAX_PATCH_INDEX)
	{
		patch = MIDI_MAX_PATCH_INDEX;
	}

	return (uint8_t)patch;
}

/* Linearly scales a 7-bit MIDI CC value (0..127) into [min_val .. max_val] with rounding. */
static inline uint16_t MidiScaleCC7ToParam(uint8_t cc_val, uint16_t min_val, uint16_t max_val)
{
	uint32_t span;
	uint32_t scaled;

	if (max_val <= min_val)
	{
		return min_val;
	}
	if (cc_val >= 127U)
	{
		return max_val;
	}

	span = (uint32_t)(max_val - min_val);
	scaled = ((uint32_t)cc_val * span + 63U) / 127U;
	return (uint16_t)(min_val + scaled);
}

#endif
