#pragma once
#include <stdint.h>

/* ---------------- 1. Native FDN Plate & Shimmer Reverb ---------------- */
#define NATIVE_REVB_CHANNELS        8U
#define NATIVE_REVB_DIFFUSERS       4U
#define NATIVE_REVB_MAX_PREDELAY    4410U  /* 100 ms @ 44.1 kHz */
#define NATIVE_REVB_PITCH_BUF_LEN   2048U  /* Power of 2 for shimmer grain buffer */
#define NATIVE_REVB_TANK_FLOATS     16384U /* 64 KB SDRAM (pre-delay + 4 diffusers + 8 FDN lines) */
#define NATIVE_REVB_SHIMMER_FLOATS  20480U /* 80 KB SDRAM (+ 2x 2048-sample pitch buffers) */

#define NATIVE_REVB_PLATE_SDRAM_BYTES   (NATIVE_REVB_TANK_FLOATS * (uint32_t)sizeof(float))
#define NATIVE_REVB_SHIMMER_SDRAM_BYTES (NATIVE_REVB_SHIMMER_FLOATS * (uint32_t)sizeof(float))

typedef struct
{
	float    *sdram;
	uint32_t  sdram_floats;
	uint8_t   is_shimmer;
	uint8_t   pad[3];

	/* Buffer offsets inside sdram[] */
	uint32_t  predelay_off;
	uint32_t  predelay_wr;
	uint32_t  diff_off[NATIVE_REVB_DIFFUSERS];
	uint32_t  diff_len[NATIVE_REVB_DIFFUSERS];
	uint32_t  diff_wr[NATIVE_REVB_DIFFUSERS];
	uint32_t  line_off[NATIVE_REVB_CHANNELS];
	uint32_t  line_len[NATIVE_REVB_CHANNELS];
	uint32_t  line_wr[NATIVE_REVB_CHANNELS];

	/* Per-channel damping & DC blocking state */
	float     lp_state[NATIVE_REVB_CHANNELS];
	float     hp_state[NATIVE_REVB_CHANNELS];

	/* Modulation LFO phase */
	float     lfo_phase;

	/* Shimmer dual-head +12st pitch shifter state */
	uint32_t  pitch_off_l;
	uint32_t  pitch_off_r;
	uint32_t  pitch_wr;
	float     pitch_ph;
	float     shimmer_lp_l;
	float     shimmer_lp_r;

	/* Smoothed mix / decay */
	float     mix_sm;
	float     decay_sm;
} NativeReverbState_t;

void native_revb_plate_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                            volatile uint16_t *knob, uint16_t *tap_tempo);
void native_revb_shimmer_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                              volatile uint16_t *knob, uint16_t *tap_tempo);
void native_revb_process(void *state, float *data, uint16_t frame_size,
                         volatile uint16_t *knob, uint8_t *bypass_type,
                         uint8_t *module_switch, uint16_t *tap_tempo,
                         uint16_t *ext_param);
