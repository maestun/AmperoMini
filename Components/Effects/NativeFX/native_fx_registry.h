/*
 * 原生多实例 DSP 效果虚表接口与注册表声明。
 * EffectVTable_t interface and registry lookup for multi-instance native C DSP effects.
 */

#ifndef __NATIVE_FX_REGISTRY_H
#define __NATIVE_FX_REGISTRY_H

#include <stdint.h>
#include "ext_slots.h"

typedef void (*NativeFxInitFn)(void *state, void *sdram_buf, uint32_t sdram_bytes,
                               volatile uint16_t *knob, uint16_t *tap_tempo);

typedef void (*NativeFxProcessFn)(void *state, float *data, uint16_t frame_size,
                                  volatile uint16_t *knob, uint8_t *bypass_type,
                                  uint8_t *module_switch, uint16_t *tap_tempo,
                                  uint16_t *ext_param);

typedef struct
{
	uint8_t           category;    /* EXT_CAT_* */
	uint16_t          effect_id;   /* Category-local model index (0xFFFF = wildcard for category) */
	uint32_t          dtcm_bytes;  /* Per-instance state size in DTCM */
	uint32_t          sdram_bytes; /* Per-instance tank/delay buffer size in SDRAM (0 if none) */
	uint8_t           est_cpu_pct; /* Static DSP CPU load estimate (%) */
	NativeFxInitFn    init;
	NativeFxProcessFn process;
} EffectVTable_t;

const EffectVTable_t *NativeFxLookup(uint8_t category, uint16_t effect_id);

#endif /* __NATIVE_FX_REGISTRY_H */
