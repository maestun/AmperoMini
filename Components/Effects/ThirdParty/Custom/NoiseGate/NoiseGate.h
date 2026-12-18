#pragma once
#include <stdint.h>

/* ---------------- 5. Native Noise Gate ---------------- */
typedef struct
{
	float    env;
	float    gain;
	uint32_t hold_cnt;
} NativeGateState_t;

void native_gate_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                      volatile uint16_t *knob, uint16_t *tap_tempo);
void native_gate_process(void *state, float *data, uint16_t frame_size,
                         volatile uint16_t *knob, uint8_t *bypass_type,
                         uint8_t *module_switch, uint16_t *tap_tempo,
                         uint16_t *ext_param);
