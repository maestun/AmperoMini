/*
 * 原生多实例 DSP 效果引擎声明（FDN Plate/Shimmer 混响、立体声磁带延迟、过载、参量均衡、噪声门）。
 * Multi-instance native C DSP engines for "Any Effect in Any Block".
 * Every engine keeps 100% of its mutable state inside caller-provided DTCM/SDRAM buffers,
 * allowing 2x..9x identical instances to run back-to-back in consecutive blocks with zero cross-talk.
 */

#ifndef __NATIVE_FX_ENGINES_H
#define __NATIVE_FX_ENGINES_H

#include <stdint.h>

#define NATIVE_FX_SAMPLE_RATE 44100.0f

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

#endif /* __NATIVE_FX_ENGINES_H */
