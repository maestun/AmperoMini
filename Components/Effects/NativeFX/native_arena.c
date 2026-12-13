/*
 * 原生多实例效果的动态 DTCM/SDRAM 区域分配器实现。
 * Implementation of the zero-fragmentation multi-region bump allocator for MainDSP.
 */

#include "native_arena.h"
#include <string.h>

void NativeArenaReset(NativeArena_t *arena)
{
	if (!arena)
	{
		return;
	}
	memset(arena, 0, sizeof(*arena));
}

uint8_t NativeArenaAddRegion(NativeArena_t *arena, void *base, uint32_t size, uint8_t legacy_cat)
{
	NativeArenaRegion_t *r;
	if (!arena || !base || (size == 0U) || (arena->region_count >= NATIVE_ARENA_MAX_REGIONS))
	{
		return 0U;
	}
	r = &arena->regions[arena->region_count++];
	r->base = (uint8_t *)base;
	r->size = size;
	r->used = 0U;
	r->legacy_cat = legacy_cat;
	arena->total_bytes += size;
	return 1U;
}

void *NativeArenaAlloc(NativeArena_t *arena, uint32_t bytes, uint32_t align)
{
	uint8_t i;
	uint8_t best_idx = 0xFFU;
	uint32_t best_slack = 0xFFFFFFFFU;

	if (!arena || (bytes == 0U))
	{
		return NULL;
	}
	if (align < 4U)
	{
		align = 4U;
	}

	/* Best-fit across available regions to pack small DTCM states tightly without wasting
	 * large contiguous chunks needed by bigger instances. */
	for (i = 0U; i < arena->region_count; i++)
	{
		NativeArenaRegion_t *r = &arena->regions[i];
		uintptr_t cur_addr = (uintptr_t)(r->base + r->used);
		uintptr_t aligned_addr = (cur_addr + (uintptr_t)(align - 1U)) & ~((uintptr_t)(align - 1U));
		uint32_t pad = (uint32_t)(aligned_addr - cur_addr);
		if ((r->used + pad <= r->size) && (bytes <= (r->size - r->used - pad)))
		{
			uint32_t slack = (r->size - r->used - pad) - bytes;
			if (slack < best_slack)
			{
				best_slack = slack;
				best_idx = i;
			}
		}
	}

	if (best_idx == 0xFFU)
	{
		return NULL;
	}

	{
		NativeArenaRegion_t *r = &arena->regions[best_idx];
		uintptr_t cur_addr = (uintptr_t)(r->base + r->used);
		uintptr_t aligned_addr = (cur_addr + (uintptr_t)(align - 1U)) & ~((uintptr_t)(align - 1U));
		uint32_t pad = (uint32_t)(aligned_addr - cur_addr);
		void *ptr = (void *)aligned_addr;

		r->used += pad + bytes;
		arena->used_bytes += pad + bytes;
		if (r->legacy_cat < 16U)
		{
			arena->reclaimed_cat_mask |= (uint16_t)(1U << r->legacy_cat);
		}
		memset(ptr, 0, bytes);
		return ptr;
	}
}

uint32_t NativeArenaBytesFree(const NativeArena_t *arena)
{
	if (!arena || (arena->used_bytes >= arena->total_bytes))
	{
		return 0U;
	}
	return arena->total_bytes - arena->used_bytes;
}
