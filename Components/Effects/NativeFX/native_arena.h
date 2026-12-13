/*
 * 原生多实例效果的动态 DTCM/SDRAM 区域分配器。
 * Dynamic per-patch DTCM & SDRAM arena allocator for native multi-instance DSP effects.
 *
 * Pools memory segments that are NOT occupied by legacy ADSP_Algor blobs in the active
 * preset (plus an optional always-available fallback pool), guaranteeing zero heap
 * fragmentation and deterministic 8-byte-aligned allocations on every preset load.
 */

#ifndef __NATIVE_ARENA_H
#define __NATIVE_ARENA_H

#include <stdint.h>
#include <stddef.h>

#define NATIVE_ARENA_MAX_REGIONS 12U

typedef struct
{
	uint8_t *base;
	uint32_t size;
	uint32_t used;
	uint8_t  legacy_cat; /* 0..8 if reclaimed from a legacy category slot, 0xFF if dedicated */
} NativeArenaRegion_t;

typedef struct
{
	NativeArenaRegion_t regions[NATIVE_ARENA_MAX_REGIONS];
	uint8_t             region_count;
	uint32_t            total_bytes;
	uint32_t            used_bytes;
	uint16_t            reclaimed_cat_mask; /* bit c = 1 if legacy category c was handed out */
} NativeArena_t;

void     NativeArenaReset(NativeArena_t *arena);
uint8_t  NativeArenaAddRegion(NativeArena_t *arena, void *base, uint32_t size, uint8_t legacy_cat);
void    *NativeArenaAlloc(NativeArena_t *arena, uint32_t bytes, uint32_t align);
uint32_t NativeArenaBytesFree(const NativeArena_t *arena);

#endif /* __NATIVE_ARENA_H */
