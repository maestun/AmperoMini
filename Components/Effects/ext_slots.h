/*
 * 通用效果槽位模型（任意效果放入任意模块）、CRC-16 校验与原生/遗留冲突检查。
 * Shared "Any Effect in Any Block" data model, Flash persistence layout (64 B/preset),
 * native effect classification, and legacy-category conflict / CPU budgeting helpers
 * shared by MainDSP, MainMCU, and host unit tests.
 */

#ifndef __EXT_SLOTS_H
#define __EXT_SLOTS_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define EXT_SLOTS_MAGIC          0x4558U /* 'EX' little-endian */
#define EXT_SLOTS_VERSION        1U
#define EXT_SLOTS_COUNT          9U      /* 9 chain slots (0..8) */
#define EXT_SLOTS_MAX_CPU_PCT    92U     /* UI gating ceiling */

/* Category IDs (identical to FX1_ALGOR_NUM..REVB_ALGOR_NUM and ALG_FX1..ALG_RVB) */
#define EXT_CAT_FX1              0U
#define EXT_CAT_FX2              1U
#define EXT_CAT_AMP              2U
#define EXT_CAT_NR               3U
#define EXT_CAT_CAB              4U
#define EXT_CAT_EQ               5U
#define EXT_CAT_FX3              6U
#define EXT_CAT_DLY              7U
#define EXT_CAT_REVB             8U
#define EXT_CAT_COUNT            9U

/* Per-slot flags */
#define EXT_SLOT_FLAG_NATIVE     0x01U   /* Multi-instance native C DSP engine */

/* Container flags */
#define EXT_SLOTS_CONTAINER_CUSTOM 0x01U /* At least one slot has category != slot_idx */

/* Native multi-instance effect IDs appended after stock ADSP_Algor tables */
#define FX1_NATIVE_POLY_WHAMMY_ID 60U    /* Poly Whammy (multi-instance polyphonic pitch) */
#define FX1_NATIVE_OD_ID         61U     /* Native Overdrive (multi-instance) */
#define FX1_NATIVE_STONE_PHA_ID  62U     /* Zoom MS-70CDR Stone Pha (multi-instance) */
#define FX1_NATIVE_BARBER_PHA_ID 63U     /* Dual Barberpole Phaser (Meris Polymoon-inspired) */
#define FX1_NATIVE_Z_PITCH_ID    64U     /* Zoom MS-70CDR Pitch SHFT (multi-instance) */
#define FX1_NATIVE_Z_VIBRATO_ID  65U     /* Zoom MS-70CDR Vibrato (multi-instance) */
#define FX1_NATIVE_Z_RACKCOMP_ID 66U     /* Zoom MS-70CDR RackComp (multi-instance) */
#define FX2_NATIVE_POLY_WHAMMY_ID 60U    /* Poly Whammy (multi-instance polyphonic pitch) */
#define FX2_NATIVE_OD_ID         61U     /* Native Overdrive (multi-instance) */
#define FX2_NATIVE_STONE_PHA_ID  62U     /* Zoom MS-70CDR Stone Pha (multi-instance) */
#define FX2_NATIVE_BARBER_PHA_ID 63U     /* Dual Barberpole Phaser (Meris Polymoon-inspired) */
#define FX2_NATIVE_Z_PITCH_ID    64U     /* Zoom MS-70CDR Pitch SHFT (multi-instance) */
#define FX2_NATIVE_Z_VIBRATO_ID  65U     /* Zoom MS-70CDR Vibrato (multi-instance) */
#define FX2_NATIVE_Z_RACKCOMP_ID 66U     /* Zoom MS-70CDR RackComp (multi-instance) */
#define AMP_LEGACY_CLONE_BASE    55U     /* Stock Sound Clones 55..59 */
#define AMP_NATIVE_NAM_A2_BASE   60U     /* NAM A2 Lite slots 60..67 */
#define AMP_NATIVE_NAM_A2_END    68U     /* Exclusive upper bound */
#define NR_NATIVE_GATE_ID        2U      /* Native Noise Gate (multi-instance) */
#define EQ_NATIVE_PEQ_ID         7U      /* Native 4-Band Parametric EQ (multi-instance) */
#define FX3_NATIVE_STONE_PHA_ID  30U     /* Zoom MS-70CDR Stone Pha (multi-instance) */
#define FX3_NATIVE_POLY_WHAMMY_ID 31U    /* Poly Whammy (multi-instance polyphonic pitch) */
#define FX3_NATIVE_BARBER_PHA_ID 32U     /* Dual Barberpole Phaser (Meris Polymoon-inspired) */
#define FX3_NATIVE_Z_PITCH_ID    33U     /* Zoom MS-70CDR Pitch SHFT (multi-instance) */
#define FX3_NATIVE_Z_VIBRATO_ID  34U     /* Zoom MS-70CDR Vibrato (multi-instance) */
#define DLY_NATIVE_TAPE_ID       17U     /* Native Stereo Dual Tape Delay (multi-instance) */
#define DLY_NATIVE_Z_LOFI_ID     18U     /* Zoom MS-70CDR Lo-Fi Delay (multi-instance) */
#define REVB_NATIVE_PLATE_ID     11U     /* Native 8-ch FDN Plate Reverb (multi-instance) */
#include "ThirdParty/Strymon/Shared/generated/selection.h"
static inline uint8_t AstraCost(uint8_t category,uint16_t effect_id){
#include "ThirdParty/Strymon/Shared/generated/cpu.inc"
 (void)category;(void)effect_id;return 0;
}
#define SKY_BANK_CPU_PCT 55U /* Provisional; measure each kernel on target. */
static inline uint8_t SkyBankId(uint16_t model) {
    return model >= REVB_NATIVE_SKY_FIRST && model <= REVB_NATIVE_SKY_LAST;
}
#define SKY_CLOUD_CPU_PCT        40U /* Provisional budget pending target measurements */
#define REVB_NATIVE_SHIMMER_ID   12U     /* Native 8-ch FDN Shimmer Reverb (multi-instance) */

/* Portable C99 compile-time assertion (GCC & Keil ARMCC5 compatible) */
#define EXT_SLOTS_STATIC_ASSERT(name, cond) typedef char ext_slots_static_assert_##name[(cond) ? 1 : -1]

/* 6-byte descriptor for a single effect slot (naturally 2-byte aligned) */
typedef struct
{
	uint8_t  category;   /* EXT_CAT_FX1..EXT_CAT_REVB (0..8) */
	uint8_t  flags;      /* EXT_SLOT_FLAG_NATIVE */
	uint16_t effect_id;  /* Category-local model index */
	uint16_t reserved;   /* Reserved (0) */
} ExtSlotEntry_t;

/* 64-byte per-preset extended slot map stored in Flash (99 * 64 B = 6,336 B) */
typedef struct
{
	uint16_t       magic;
	uint8_t        version;
	uint8_t        flags;
	ExtSlotEntry_t slot[EXT_SLOTS_COUNT];
	uint16_t       reserved[2];
	uint16_t       crc16;
} PresetExtSlots_t;

EXT_SLOTS_STATIC_ASSERT(ext_slot_entry_size, sizeof(ExtSlotEntry_t) == 6U);
EXT_SLOTS_STATIC_ASSERT(preset_ext_slots_size, sizeof(PresetExtSlots_t) == 64U);

/* Return 1 if (category, effect_id) runs a multi-instance native C DSP engine.
 * Multi-instance native effects can be placed in ANY slot, ANY number of times
 * (including 2x identical effects in consecutive blocks), bounded only by arena & CPU. */
static inline uint8_t ExtEffectIsNative(uint8_t category, uint16_t effect_id)
{
    if(AstraCost(category,effect_id))return 1;
	switch (category)
	{
	case EXT_CAT_FX1:
		return ((effect_id == FX1_NATIVE_POLY_WHAMMY_ID) ||
		        (effect_id == FX1_NATIVE_OD_ID) ||
		        (effect_id == FX1_NATIVE_STONE_PHA_ID) ||
		        (effect_id == FX1_NATIVE_BARBER_PHA_ID) ||
		        (effect_id == FX1_NATIVE_Z_PITCH_ID) ||
		        (effect_id == FX1_NATIVE_Z_VIBRATO_ID) ||
		        (effect_id == FX1_NATIVE_Z_RACKCOMP_ID)) ? 1U : 0U;
	case EXT_CAT_FX2:
		return ((effect_id == FX2_NATIVE_POLY_WHAMMY_ID) ||
		        (effect_id == FX2_NATIVE_OD_ID) ||
		        (effect_id == FX2_NATIVE_STONE_PHA_ID) ||
		        (effect_id == FX2_NATIVE_BARBER_PHA_ID) ||
		        (effect_id == FX2_NATIVE_Z_PITCH_ID) ||
		        (effect_id == FX2_NATIVE_Z_VIBRATO_ID) ||
		        (effect_id == FX2_NATIVE_Z_RACKCOMP_ID)) ? 1U : 0U;
	case EXT_CAT_AMP:
		return ((effect_id >= AMP_NATIVE_NAM_A2_BASE) && (effect_id < AMP_NATIVE_NAM_A2_END)) ? 1U : 0U;
	case EXT_CAT_NR:
		return (effect_id == NR_NATIVE_GATE_ID) ? 1U : 0U;
	case EXT_CAT_CAB:
		return 1U; /* All 70 CAB IR models run native multi-instance convolution */
	case EXT_CAT_EQ:
		return (effect_id == EQ_NATIVE_PEQ_ID) ? 1U : 0U;
	case EXT_CAT_FX3:
		return ((effect_id == FX3_NATIVE_STONE_PHA_ID) ||
		        (effect_id == FX3_NATIVE_POLY_WHAMMY_ID) ||
		        (effect_id == FX3_NATIVE_BARBER_PHA_ID) ||
		        (effect_id == FX3_NATIVE_Z_PITCH_ID) ||
		        (effect_id == FX3_NATIVE_Z_VIBRATO_ID)) ? 1U : 0U;
	case EXT_CAT_DLY:
		return ((effect_id == DLY_NATIVE_TAPE_ID) ||
		        (effect_id == DLY_NATIVE_Z_LOFI_ID)) ? 1U : 0U;
	case EXT_CAT_REVB:
		if (SkyBankId(effect_id)) return 1U;
		return ((effect_id == REVB_NATIVE_PLATE_ID) || (effect_id == REVB_NATIVE_SHIMMER_ID) ||
                (USE_SKY_CLOUD && effect_id == REVB_NATIVE_SKY_CLOUD_ID)) ? 1U : 0U;
	default:
		return 0U;
	}
}

/* Return 1 if (category, effect_id) is a legacy Sound Clone sharing Clone_Nam_data */
static inline uint8_t ExtEffectIsLegacyClone(uint8_t category, uint16_t effect_id)
{
	if ((category == EXT_CAT_FX1) || (category == EXT_CAT_FX2) || (category == EXT_CAT_AMP))
	{
		return ((effect_id >= AMP_LEGACY_CLONE_BASE) && (effect_id < AMP_NATIVE_NAM_A2_BASE)) ? 1U : 0U;
	}
	return 0U;
}

/* Static conservative DSP CPU % estimate for UI budgeting */
static inline uint8_t ExtEffectEstCpuPct(uint8_t category, uint16_t effect_id)
{
    if(AstraCost(category,effect_id))return AstraCost(category,effect_id);
	switch (category)
	{
	case EXT_CAT_FX1:
		if (effect_id == FX1_NATIVE_POLY_WHAMMY_ID) return 22U;
		if (effect_id == FX1_NATIVE_Z_RACKCOMP_ID)  return 2U;
		if ((effect_id == FX1_NATIVE_STONE_PHA_ID) ||
		    (effect_id == FX1_NATIVE_BARBER_PHA_ID) ||
		    (effect_id == FX1_NATIVE_Z_VIBRATO_ID)) return 3U;
		if ((effect_id == FX1_NATIVE_OD_ID) || (effect_id == FX1_NATIVE_Z_PITCH_ID)) return 4U;
		return 6U;
	case EXT_CAT_FX2:
		if (effect_id == FX2_NATIVE_POLY_WHAMMY_ID) return 22U;
		if (effect_id == FX2_NATIVE_Z_RACKCOMP_ID)  return 2U;
		if ((effect_id == FX2_NATIVE_STONE_PHA_ID) ||
		    (effect_id == FX2_NATIVE_BARBER_PHA_ID) ||
		    (effect_id == FX2_NATIVE_Z_VIBRATO_ID)) return 3U;
		if ((effect_id == FX2_NATIVE_OD_ID) || (effect_id == FX2_NATIVE_Z_PITCH_ID)) return 4U;
		return 6U;
	case EXT_CAT_AMP:
		if ((effect_id >= AMP_NATIVE_NAM_A2_BASE) && (effect_id < AMP_NATIVE_NAM_A2_END))
		{
			return 28U;
		}
		return 14U;
	case EXT_CAT_NR:
		return (effect_id == NR_NATIVE_GATE_ID) ? 2U : 3U;
	case EXT_CAT_CAB:
		return 8U;
	case EXT_CAT_EQ:
		return (effect_id == EQ_NATIVE_PEQ_ID) ? 2U : 3U;
	case EXT_CAT_FX3:
		if (effect_id == FX3_NATIVE_POLY_WHAMMY_ID) return 22U;
		if (effect_id == FX3_NATIVE_Z_PITCH_ID)     return 4U;
		return ((effect_id == FX3_NATIVE_STONE_PHA_ID) ||
		        (effect_id == FX3_NATIVE_BARBER_PHA_ID) ||
		        (effect_id == FX3_NATIVE_Z_VIBRATO_ID)) ? 3U : 7U;
	case EXT_CAT_DLY:
		if (effect_id == DLY_NATIVE_TAPE_ID)   return 5U;
		if (effect_id == DLY_NATIVE_Z_LOFI_ID) return 6U;
		return 8U;
	case EXT_CAT_REVB:
		if (SkyBankId(effect_id)) return SKY_BANK_CPU_PCT;
		if (USE_SKY_CLOUD && effect_id == REVB_NATIVE_SKY_CLOUD_ID) return SKY_CLOUD_CPU_PCT;
		if (effect_id == REVB_NATIVE_SHIMMER_ID)
		{
			return 10U;
		}
		if (effect_id == REVB_NATIVE_PLATE_ID)
		{
			return 7U;
		}
		return 12U;
	default:
		return 5U;
	}
}

/* CRC-16-CCITT (0x1021, init 0xFFFF) over PresetExtSlots_t excluding trailing crc16 */
static inline uint16_t ExtSlotsComputeCrc16(const PresetExtSlots_t *ext)
{
	const uint8_t *p = (const uint8_t *)ext;
	uint32_t len = (uint32_t)sizeof(PresetExtSlots_t) - 2U;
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

static inline uint8_t ExtSlotsIsValid(const PresetExtSlots_t *ext)
{
	uint8_t i;
	if (!ext)
	{
		return 0U;
	}
	if ((ext->magic != EXT_SLOTS_MAGIC) || (ext->version != EXT_SLOTS_VERSION))
	{
		return 0U;
	}
	for (i = 0U; i < EXT_SLOTS_COUNT; i++)
	{
		if (ext->slot[i].category >= EXT_CAT_COUNT)
		{
			return 0U;
		}
	}
	return (ExtSlotsComputeCrc16(ext) == ext->crc16) ? 1U : 0U;
}

static inline void ExtSlotsRefreshFlagsAndCrc(PresetExtSlots_t *ext)
{
	uint8_t i;
	uint8_t custom = 0U;
	if (!ext)
	{
		return;
	}
	ext->magic = EXT_SLOTS_MAGIC;
	ext->version = EXT_SLOTS_VERSION;
	ext->reserved[0] = 0U;
	ext->reserved[1] = 0U;
	for (i = 0U; i < EXT_SLOTS_COUNT; i++)
	{
		if (ext->slot[i].category >= EXT_CAT_COUNT)
		{
			ext->slot[i].category = i;
		}
		if (ext->slot[i].category != i)
		{
			custom = 1U;
		}
		ext->slot[i].flags = ExtEffectIsNative(ext->slot[i].category, ext->slot[i].effect_id)
		                   ? EXT_SLOT_FLAG_NATIVE : 0U;
		ext->slot[i].reserved = 0U;
	}
	ext->flags = custom ? EXT_SLOTS_CONTAINER_CUSTOM : 0U;
	ext->crc16 = ExtSlotsComputeCrc16(ext);
}

static inline void ExtSlotsInitDefault(PresetExtSlots_t *ext, const uint16_t load_algor[EXT_SLOTS_COUNT])
{
	uint8_t i;
	if (!ext)
	{
		return;
	}
	memset(ext, 0, sizeof(*ext));
	for (i = 0U; i < EXT_SLOTS_COUNT; i++)
	{
		ext->slot[i].category = i;
		ext->slot[i].effect_id = load_algor ? load_algor[i] : 0U;
	}
	ExtSlotsRefreshFlagsAndCrc(ext);
}

/* Return 1 if placing (category, effect_id) into target_slot conflicts with another slot's
 * legacy ADSP_Algor fixed ITCM/DTCM/SDRAM region or shared Clone buffer.
 * Native multi-instance effects NEVER conflict with legacy categories! */
static inline uint8_t ExtSlotsHasLegacyConflict(const PresetExtSlots_t *ext,
                                                uint8_t target_slot,
                                                uint8_t category,
                                                uint16_t effect_id)
{
	uint8_t i;
	uint8_t want_native;
	uint8_t want_clone;

	if (!ext || (target_slot >= EXT_SLOTS_COUNT) || (category >= EXT_CAT_COUNT))
	{
		return 1U;
	}

	want_native = ExtEffectIsNative(category, effect_id);
	if (want_native)
	{
		/* NAM A2 Lite currently shares a single model weight buffer in AMP_SDRAM */
		if ((category == EXT_CAT_AMP) &&
		    (effect_id >= AMP_NATIVE_NAM_A2_BASE) && (effect_id < AMP_NATIVE_NAM_A2_END))
		{
			for (i = 0U; i < EXT_SLOTS_COUNT; i++)
			{
				if (i == target_slot)
				{
					continue;
				}
				if ((ext->slot[i].category == EXT_CAT_AMP) &&
				    (ext->slot[i].effect_id >= AMP_NATIVE_NAM_A2_BASE) &&
				    (ext->slot[i].effect_id < AMP_NATIVE_NAM_A2_END) &&
				    (ext->slot[i].effect_id != effect_id))
				{
					return 1U;
				}
			}
		}
		return 0U;
	}

	want_clone = ExtEffectIsLegacyClone(category, effect_id);
	for (i = 0U; i < EXT_SLOTS_COUNT; i++)
	{
		uint8_t other_cat;
		uint16_t other_id;
		if (i == target_slot)
		{
			continue;
		}
		other_cat = ext->slot[i].category;
		other_id = ext->slot[i].effect_id;
		/* Legacy ADSP_Algor blobs have hardcoded addresses per category: max 1 per category */
		if (!ExtEffectIsNative(other_cat, other_id) && (other_cat == category))
		{
			return 1U;
		}
		/* Legacy Sound Clones share a single global Clone_Nam_data buffer */
		if (want_clone && ExtEffectIsLegacyClone(other_cat, other_id))
		{
			return 1U;
		}
	}
	return 0U;
}

/* Return a default multi-instance native effect ID for a category (used when switching a slot
 * to a category whose legacy ADSP_Algor slot is already occupied by another slot).
 * Returns 0xFFFF if the category has no native effect that fits without conflict. */
static inline uint16_t ExtSlotsDefaultNativeForCategory(uint8_t category)
{
	switch (category)
	{
	case EXT_CAT_FX1:  return FX1_NATIVE_OD_ID;
	case EXT_CAT_FX2:  return FX2_NATIVE_OD_ID;
	case EXT_CAT_AMP:  return AMP_NATIVE_NAM_A2_BASE;
	case EXT_CAT_NR:   return NR_NATIVE_GATE_ID;
	case EXT_CAT_CAB:  return 0U;
	case EXT_CAT_EQ:   return EQ_NATIVE_PEQ_ID;
	case EXT_CAT_FX3:  return FX3_NATIVE_STONE_PHA_ID;
	case EXT_CAT_DLY:  return DLY_NATIVE_TAPE_ID;
	case EXT_CAT_REVB: return REVB_NATIVE_PLATE_ID;
	default:           return 0xFFFFU;
	}
}

/* Estimate total DSP CPU % across all currently enabled slots */
static inline uint16_t ExtSlotsEstimateTotalCpuPct(const PresetExtSlots_t *ext,
                                                   const uint8_t off_on[EXT_SLOTS_COUNT])
{
	uint16_t total = 8U; /* Base audio I/O + GlobalEQ + Pre/Post overhead */
	uint8_t i;
	if (!ext)
	{
		return total;
	}
	for (i = 0U; i < EXT_SLOTS_COUNT; i++)
	{
		if (!off_on || off_on[i])
		{
			total = (uint16_t)(total + ExtEffectEstCpuPct(ext->slot[i].category, ext->slot[i].effect_id));
		}
	}
	return total;
}

#endif /* __EXT_SLOTS_H */
