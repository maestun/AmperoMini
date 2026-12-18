#pragma once
#include <stdint.h>

/* ---------------- 4. Native 4-Band Stereo Parametric EQ ---------------- */
typedef struct
{
	float b0, b1, b2, a1, a2;
	float z1_l, z2_l;
	float z1_r, z2_r;
} NativeBiquadStereo_t;

typedef struct
{
	NativeBiquadStereo_t band[4];
	uint16_t             last_knob[5];
	float                level_sm;
} NativePeqState_t;

void native_peq_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                     volatile uint16_t *knob, uint16_t *tap_tempo);
void native_peq_process(void *state, float *data, uint16_t frame_size,
                        volatile uint16_t *knob, uint8_t *bypass_type,
                        uint8_t *module_switch, uint16_t *tap_tempo,
                        uint16_t *ext_param);
