#pragma once
#include <stdint.h>

/* ---------------- 2. Native Stereo Dual Tape Delay ---------------- */
#define NATIVE_DLY_MAX_SAMPLES      88200U /* 2.0 s @ 44.1 kHz per channel */
#define NATIVE_DLY_BUF_LEN          88320U /* Slight margin for interpolation */
#define NATIVE_DLY_SDRAM_BYTES      (2U * NATIVE_DLY_BUF_LEN * (uint32_t)sizeof(float)) /* ~706 KB? Wait: let's keep 1.0s stereo = 353 KB so 4x delays fit easily! */

/* Keep 1024 ms stereo (45,184 samples * 2 ch * 4 B = 361,472 B ~ 353 KB) so up to 9x delays fit in SDRAM */
#undef NATIVE_DLY_MAX_SAMPLES
#undef NATIVE_DLY_BUF_LEN
#undef NATIVE_DLY_SDRAM_BYTES
#define NATIVE_DLY_MAX_SAMPLES      45056U /* ~1021 ms @ 44.1 kHz per channel */
#define NATIVE_DLY_BUF_LEN          45184U
#define NATIVE_DLY_SDRAM_BYTES      (2U * NATIVE_DLY_BUF_LEN * (uint32_t)sizeof(float)) /* 361,472 B */

typedef struct
{
	float    *buf_l;
	float    *buf_r;
	uint32_t  buf_len;
	uint32_t  wr_pos;
	float     delay_l_sm;
	float     delay_r_sm;
	float     fb_lp_l;
	float     fb_lp_r;
	float     fb_hp_l;
	float     fb_hp_r;
	float     lfo_phase;
	float     mix_sm;
} NativeDelayState_t;

void native_dly_tape_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                          volatile uint16_t *knob, uint16_t *tap_tempo);
void native_dly_tape_process(void *state, float *data, uint16_t frame_size,
                             volatile uint16_t *knob, uint8_t *bypass_type,
                             uint8_t *module_switch, uint16_t *tap_tempo,
                             uint16_t *ext_param);
