#pragma once
#include <stdint.h>

/* ---------------- 3. Native 2x Oversampled Overdrive ---------------- */
typedef struct
{
	float hp_x1, hp_y1;
	float lp_x1, lp_y1;
	float os_prev;
	float dec_z1, dec_z2;
	float tone_z1, tone_z2;
	float gain_sm;
	float vol_sm;
} NativeDriveState_t;

void native_od_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                    volatile uint16_t *knob, uint16_t *tap_tempo);
void native_od_process(void *state, float *data, uint16_t frame_size,
                       volatile uint16_t *knob, uint8_t *bypass_type,
                       uint8_t *module_switch, uint16_t *tap_tempo,
                       uint16_t *ext_param);
