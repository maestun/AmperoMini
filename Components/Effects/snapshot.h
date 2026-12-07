/*
 * 零延迟快照（Helix 风格 Snapshots）共享数据结构、CRC-16 及增量编码辅助函数。
 * Shared zero-latency Snapshot data model, CRC-16 validation, and minimal delta encoder
 * for MainMCU, MainDSP, and host unit tests.
 */

#ifndef __SNAPSHOT_H
#define __SNAPSHOT_H

#include <stdint.h>
#include <string.h>

#define SNAPSHOT_MAGIC              0x534EU /* 'SN' little-endian */
#define SNAPSHOT_VERSION            1U
#define SNAPSHOT_COUNT              4U      /* S1..S4 per preset */
#define SNAPSHOT_BLOCKS             9U      /* FX1..REVB (0..8) */
#define SNAPSHOT_PARAMS_PER_BLOCK   15U
#define SNAPSHOT_NAME_LEN           8U
#define SNAPSHOT_MAX_DELTAS         (SNAPSHOT_BLOCKS * SNAPSHOT_PARAMS_PER_BLOCK) /* 135 */
#define SNAPSHOT_DELTAS_PER_PACKET  7U      /* 7 * 4 B = 28 B fits 96-byte nibble-encoded SPI frame */
#define SNAPSHOT_CAB_BLOCK_IDX      4U      /* ALG_CAB / IR_CAB_ALGOR_NUM: param 0 (IR slot) locked */

/* Portable C99 compile-time assertion (GCC & Keil ARMCC5 compatible) */
#define SNAPSHOT_STATIC_ASSERT(name, cond) typedef char snapshot_static_assert_##name[(cond) ? 1 : -1]

/* 292-byte single snapshot slot (all fields naturally 2-byte aligned) */
typedef struct
{
	uint16_t magic;
	uint8_t  version;
	uint8_t  color_id;
	char     name[SNAPSHOT_NAME_LEN];
	uint16_t bypass_mask; /* bits 0..8 = off_on for FX1..REVB */
	uint16_t patch_vol;   /* 0..100 */
	uint16_t tap_tempo_ms;/* ms (240..1500), 0 = inherit preset */
	uint16_t reserved;
	uint16_t param_val[SNAPSHOT_BLOCKS][SNAPSHOT_PARAMS_PER_BLOCK];
	uint16_t crc16;
} SnapshotSlot_t;

/* 1,172-byte per-preset snapshot container (4 snapshots S1..S4) */
typedef struct
{
	uint8_t        default_snap; /* 0..3 */
	uint8_t        flags;
	uint16_t       reserved;
	SnapshotSlot_t snap[SNAPSHOT_COUNT];
} PresetSnapshots_t;

/* 4-byte single parameter delta tuple sent over LPSPI1 */
typedef struct
{
	uint8_t  slot;      /* 0..8 (FX1..REVB) */
	uint8_t  param_idx; /* 0..14 */
	uint16_t value;     /* DSP-scaled parameter value */
} SnapshotDelta_t;

SNAPSHOT_STATIC_ASSERT(snapshot_slot_size, sizeof(SnapshotSlot_t) == 292U);
SNAPSHOT_STATIC_ASSERT(preset_snapshots_size, sizeof(PresetSnapshots_t) == 1172U);
SNAPSHOT_STATIC_ASSERT(snapshot_delta_size, sizeof(SnapshotDelta_t) == 4U);

/* Compute CRC-16-CCITT (0x1021, init 0xFFFF) over SnapshotSlot_t excluding trailing crc16 */
static inline uint16_t SnapshotComputeCrc16(const SnapshotSlot_t *slot)
{
	const uint8_t *p = (const uint8_t *)slot;
	uint32_t len = (uint32_t)sizeof(SnapshotSlot_t) - 2U;
	uint16_t crc = 0xFFFFU;
	uint32_t i;
	uint8_t b;

	for (i = 0U; i < len; i++)
	{
		crc ^= (uint16_t)((uint16_t)p[i] << 8);
		for (b = 0U; b < 8U; b++)
		{
			if (crc & 0x8000U)
			{
				crc = (uint16_t)((crc << 1) ^ 0x1021U);
			}
			else
			{
				crc = (uint16_t)(crc << 1);
			}
		}
	}
	return crc;
}

static inline uint8_t SnapshotSlotIsValid(const SnapshotSlot_t *slot)
{
	if (!slot)
	{
		return 0U;
	}
	if ((slot->magic != SNAPSHOT_MAGIC) || (slot->version != SNAPSHOT_VERSION))
	{
		return 0U;
	}
	return (SnapshotComputeCrc16(slot) == slot->crc16) ? 1U : 0U;
}

static inline uint8_t PresetSnapshotsIsValid(const PresetSnapshots_t *ps)
{
	uint8_t i;
	if (!ps || (ps->default_snap >= SNAPSHOT_COUNT))
	{
		return 0U;
	}
	for (i = 0U; i < SNAPSHOT_COUNT; i++)
	{
		if (!SnapshotSlotIsValid(&ps->snap[i]))
		{
			return 0U;
		}
	}
	return 1U;
}

static inline void SnapshotInitSlot(SnapshotSlot_t *slot, uint8_t idx,
                                    const uint8_t off_on[SNAPSHOT_BLOCKS],
                                    const uint16_t params[SNAPSHOT_BLOCKS][SNAPSHOT_PARAMS_PER_BLOCK],
                                    uint16_t patch_vol, uint16_t tap_tempo_ms)
{
	uint16_t mask = 0U;
	uint8_t b;

	memset(slot, 0, sizeof(*slot));
	slot->magic = SNAPSHOT_MAGIC;
	slot->version = SNAPSHOT_VERSION;
	slot->color_id = idx & 3U;
	slot->name[0] = 'S';
	slot->name[1] = 'N';
	slot->name[2] = 'A';
	slot->name[3] = 'P';
	slot->name[4] = ' ';
	slot->name[5] = (char)('1' + (idx & 3U));
	slot->name[6] = '\0';
	slot->name[7] = '\0';

	for (b = 0U; b < SNAPSHOT_BLOCKS; b++)
	{
		if (off_on[b] != 0U)
		{
			mask |= (uint16_t)(1U << b);
		}
	}
	slot->bypass_mask = mask;
	slot->patch_vol = patch_vol;
	slot->tap_tempo_ms = tap_tempo_ms;
	memcpy(slot->param_val, params, sizeof(slot->param_val));
	slot->crc16 = SnapshotComputeCrc16(slot);
}

static inline void PresetSnapshotsInitFromBase(PresetSnapshots_t *ps,
                                               const uint8_t off_on[SNAPSHOT_BLOCKS],
                                               const uint16_t params[SNAPSHOT_BLOCKS][SNAPSHOT_PARAMS_PER_BLOCK],
                                               uint16_t patch_vol, uint16_t tap_tempo_ms)
{
	uint8_t i;
	memset(ps, 0, sizeof(*ps));
	ps->default_snap = 0U;
	for (i = 0U; i < SNAPSHOT_COUNT; i++)
	{
		SnapshotInitSlot(&ps->snap[i], i, off_on, params, patch_vol, tap_tempo_ms);
	}
}

/* Build minimal delta list of changed parameters between `cur` and `target`.
 * Always skips CAB block param 0 (IR slot) so snapshots never trigger ir_fft_init(). */
static inline uint16_t SnapshotBuildDeltas(
	const uint16_t cur[SNAPSHOT_BLOCKS][SNAPSHOT_PARAMS_PER_BLOCK],
	const uint16_t target[SNAPSHOT_BLOCKS][SNAPSHOT_PARAMS_PER_BLOCK],
	const uint8_t param_counts[SNAPSHOT_BLOCKS],
	SnapshotDelta_t *out_deltas,
	uint16_t max_deltas)
{
	uint16_t count = 0U;
	uint8_t b, p;

	for (b = 0U; b < SNAPSHOT_BLOCKS; b++)
	{
		uint8_t pmax = param_counts ? param_counts[b] : SNAPSHOT_PARAMS_PER_BLOCK;
		if (pmax > SNAPSHOT_PARAMS_PER_BLOCK)
		{
			pmax = SNAPSHOT_PARAMS_PER_BLOCK;
		}
		for (p = 0U; p < pmax; p++)
		{
			if ((b == SNAPSHOT_CAB_BLOCK_IDX) && (p == 0U))
			{
				continue; /* CAB IR slot is preset-level only */
			}
			if (cur[b][p] != target[b][p])
			{
				if (count < max_deltas)
				{
					out_deltas[count].slot = b;
					out_deltas[count].param_idx = p;
					out_deltas[count].value = target[b][p];
					count++;
				}
			}
		}
	}
	return count;
}

#endif
