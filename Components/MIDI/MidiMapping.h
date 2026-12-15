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
#define MIDI_CC_CLOCK_SYNC       91U  /* 0..63 = MIDI Clock Sync OFF, 64..127 = ON (saved to Flash) */
#define MIDI_CC_SNAPSHOT         92U  /* 0..3 = Recall S1..S4, 126 = Prev, 127 = Next (zero-latency) */
#define MIDI_CC_WHAMMY_PEDAL     93U  /* 0..127 -> Poly Whammy Position 0..100 on any active FX1/FX2/FX3 Whammy */
#define MIDI_MAX_CHANNEL         16U

/* MIDI Real-Time status bytes */
#define MIDI_RT_CLOCK           0xF8U
#define MIDI_RT_START           0xFAU
#define MIDI_RT_CONTINUE        0xFBU
#define MIDI_RT_STOP            0xFCU
#define MIDI_RT_ACTIVE_SENSE    0xFEU

/* MIDI Clock BPM bounds (matches MidiSetTempo clamp 40..250 BPM) */
#define MIDI_CLOCK_MIN_BPM       40U
#define MIDI_CLOCK_MAX_BPM      250U
#define MIDI_CLOCK_TIMEOUT_MS  2000U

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
	case 0U: return 67U;  /* FX1 (+ Poly Whammy, Native OD, Stone Pha, Barber Pha, Z-Pitch, Z-Vibrato, RackComp) */
	case 1U: return 67U;  /* FX2 / DRV (+ Poly Whammy, Native OD, Stone Pha, Barber Pha, Z-Pitch, Z-Vibrato, RackComp) */
	case 2U: return 68U;  /* AMP (55 built-in + 5 Sound Clones + 8 NAM A2 Lite) */
	case 3U: return 2U;   /* NR */
	case 4U: return 70U;  /* CAB / IR */
	case 5U: return 7U;   /* EQ */
	case 6U: return 35U;  /* FX3 / MOD (30 built-in + Stone Pha, Poly Whammy, Barber Pha, Z-Pitch, Z-Vibrato) */
	case 7U: return 19U;  /* DLY (17 built-in + Dual Tape + Lo-Fi Delay) */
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

/* Linearly scales a 14-bit MIDI Pitch Bend value (lsb, msb in 0..127 -> 0..16383)
 * into [min_val .. max_val] with rounding. */
static inline uint16_t MidiScalePitchBend14ToParam(uint8_t lsb, uint8_t msb,
                                                   uint16_t min_val, uint16_t max_val)
{
	uint32_t pb14;
	uint32_t span;
	uint32_t scaled;

	if (max_val <= min_val)
	{
		return min_val;
	}

	pb14 = ((uint32_t)(msb & 0x7FU) << 7) | (uint32_t)(lsb & 0x7FU);
	if (pb14 >= 16383U)
	{
		return max_val;
	}

	span = (uint32_t)(max_val - min_val);
	scaled = (pb14 * span + 8191U) / 16383U;
	return (uint16_t)(min_val + scaled);
}

/* ------------------------------------------------------------------------- */
/* MIDI 1.0 Byte-Stream Parser (Running Status + Interleaved Real-Time)      */
/* ------------------------------------------------------------------------- */

typedef struct
{
	uint8_t running_status;
	uint8_t expected_len;
	uint8_t data_idx;
	uint8_t in_sysex;
	uint8_t data[2];
} MidiStreamParser_t;

static inline void MidiStreamParserInit(MidiStreamParser_t *p)
{
	p->running_status = 0U;
	p->expected_len = 0U;
	p->data_idx = 0U;
	p->in_sysex = 0U;
	p->data[0] = 0U;
	p->data[1] = 0U;
}

static inline uint8_t MidiChannelMsgDataLen(uint8_t status)
{
	switch (status & 0xF0U)
	{
	case 0xC0U: /* Program Change */
	case 0xD0U: /* Channel Pressure */
		return 1U;
	case 0x80U: /* Note Off */
	case 0x90U: /* Note On */
	case 0xA0U: /* Poly Pressure */
	case 0xB0U: /* Control Change */
	case 0xE0U: /* Pitch Bend */
		return 2U;
	default:
		return 0U;
	}
}

/* Feeds one MIDI 1.0 byte. Returns 1 when a complete 1-byte Real-Time (0xF8..0xFF)
 * or 2/3-byte channel voice message is written to out_msg[0..*out_len-1]. */
static inline uint8_t MidiStreamParserFeed(MidiStreamParser_t *p, uint8_t byte,
                                           uint8_t out_msg[3], uint8_t *out_len)
{
	/* System Real-Time (0xF8..0xFF): 1-byte, may interleave anywhere without disturbing state */
	if (byte >= 0xF8U)
	{
		out_msg[0] = byte;
		*out_len = 1U;
		return 1U;
	}

	/* Status byte (0x80..0xF7) */
	if ((byte & 0x80U) != 0U)
	{
		if (byte == 0xF0U)
		{
			/* SysEx start cancels running status */
			p->in_sysex = 1U;
			p->running_status = 0U;
			p->expected_len = 0U;
			p->data_idx = 0U;
			return 0U;
		}
		if (byte == 0xF7U)
		{
			p->in_sysex = 0U;
			p->running_status = 0U;
			p->expected_len = 0U;
			p->data_idx = 0U;
			return 0U;
		}
		if (byte >= 0xF1U)
		{
			/* System Common (MTC/SPP/SongSel/TuneReq) cancels running status */
			p->in_sysex = 0U;
			p->running_status = 0U;
			p->expected_len = 0U;
			p->data_idx = 0U;
			return 0U;
		}

		/* Channel Voice status (0x80..0xEF) */
		p->in_sysex = 0U;
		p->running_status = byte;
		p->expected_len = MidiChannelMsgDataLen(byte);
		p->data_idx = 0U;
		return 0U;
	}

	/* Data byte (0x00..0x7F) */
	if (p->in_sysex || (p->running_status == 0U) || (p->expected_len == 0U))
	{
		return 0U;
	}

	p->data[p->data_idx++] = byte;
	if (p->data_idx >= p->expected_len)
	{
		out_msg[0] = p->running_status;
		out_msg[1] = p->data[0];
		out_msg[2] = (p->expected_len >= 2U) ? p->data[1] : 0U;
		*out_len = (uint8_t)(1U + p->expected_len);
		p->data_idx = 0U; /* keep running_status for subsequent Running Status messages */
		return 1U;
	}

	return 0U;
}

/* ------------------------------------------------------------------------- */
/* MIDI Beat Clock (0xF8, 24 PPQN) -> Smoothed BPM Estimator                 */
/* ------------------------------------------------------------------------- */

typedef struct
{
	uint32_t quarter_start_ms;
	uint32_t last_tick_ms;
	uint8_t  tick_count;
	uint8_t  has_start;
	uint8_t  last_bpm;
	uint8_t  smoothed_bpm;
} MidiClockTracker_t;

static inline void MidiClockInit(MidiClockTracker_t *clk)
{
	clk->quarter_start_ms = 0U;
	clk->last_tick_ms = 0U;
	clk->tick_count = 0U;
	clk->has_start = 0U;
	clk->last_bpm = 0U;
	clk->smoothed_bpm = 0U;
}

static inline void MidiClockResetPhase(MidiClockTracker_t *clk)
{
	clk->tick_count = 0U;
	clk->has_start = 0U;
}

/* Call on every 0xF8 clock byte with a 1 ms monotonic timestamp.
 * Returns 1 and writes *out_bpm (40..250) whenever the locked BPM updates. */
static inline uint8_t MidiClockOnTick(MidiClockTracker_t *clk, uint32_t now_ms, uint8_t *out_bpm)
{
	if (!clk->has_start || ((uint32_t)(now_ms - clk->last_tick_ms) > MIDI_CLOCK_TIMEOUT_MS))
	{
		clk->quarter_start_ms = now_ms;
		clk->last_tick_ms = now_ms;
		clk->tick_count = 0U;
		clk->has_start = 1U;
		return 0U;
	}

	clk->last_tick_ms = now_ms;
	clk->tick_count++;

	if (clk->tick_count >= 24U)
	{
		uint32_t quarter_ms = (uint32_t)(now_ms - clk->quarter_start_ms);
		uint32_t bpm;
		uint8_t next_bpm;

		clk->quarter_start_ms = now_ms;
		clk->tick_count = 0U;

		/* Reject impossible intervals (< 240 ms = 250 BPM, > 1500 ms = 40 BPM) with small margin */
		if ((quarter_ms < 200U) || (quarter_ms > 1800U))
		{
			return 0U;
		}

		bpm = (60000U + (quarter_ms / 2U)) / quarter_ms;
		if (bpm < MIDI_CLOCK_MIN_BPM) bpm = MIDI_CLOCK_MIN_BPM;
		if (bpm > MIDI_CLOCK_MAX_BPM) bpm = MIDI_CLOCK_MAX_BPM;

		if (clk->smoothed_bpm == 0U)
		{
			next_bpm = (uint8_t)bpm;
		}
		else
		{
			/* Fast lock on large tempo jumps (>= 4 BPM), 50/50 smoothing on small jitter */
			uint32_t diff = (bpm > clk->smoothed_bpm)
			              ? (bpm - clk->smoothed_bpm)
			              : (clk->smoothed_bpm - bpm);
			next_bpm = (diff >= 4U)
			         ? (uint8_t)bpm
			         : (uint8_t)((bpm + clk->smoothed_bpm + 1U) / 2U);
		}
		clk->smoothed_bpm = next_bpm;

		if (next_bpm != clk->last_bpm)
		{
			clk->last_bpm = next_bpm;
			if (out_bpm)
			{
				*out_bpm = next_bpm;
			}
			return 1U;
		}
	}

	return 0U;
}

#endif
