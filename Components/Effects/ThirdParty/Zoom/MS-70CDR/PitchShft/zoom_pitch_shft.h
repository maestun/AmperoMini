/*
 * Zoom MS-70CDR Pitch SHFT — Interval-Adaptive Dual-Tap Pitch Shifter.
 *
 * Authentic C99 port of Zoom MS-70CDR PTCHSHFT.ZDL (Fx_MOD_PitchSHFT) using the
 * exact 26-interval semitone map (-12..+12, +24), exact interval-adaptive crossfade
 * window lengths (Fx_Mod_Pit_depth_tbl: 723..5058 samples), +/-25 cent fine detune,
 * exact 11-step Fx_Mod_Pit_tone_tbl low-pass voicing filter, Bal, and Level (0..150%).
 *
 * Multi-instance safe: state in DTCM (~128 B), stereo 8192-sample ring buffers in
 * SDRAM (65,536 B). Pure single-precision float, zero libm calls (~4% DSP).
 *
 * Parameters (knob[]):
 *   knob[0] Shift : 0..25  (raw MCU int, default 19 -> +7 st; map: -12..-1, 0, +1..+12, +24)
 *   knob[1] Tone  : 0..10  (raw MCU int, default 7 -> Fx_Mod_Pit_tone_tbl[0..10])
 *   knob[2] Bal   : 0..255 (MCU 0..100, default 40 -> wet/dry balance)
 *   knob[3] Fine  : 0..50  (raw MCU int, default 25 -> -25..+25 cents)
 *   knob[4] Level : 0..150 (raw MCU int, default 100 -> 0.00..1.50 linear output level)
 */

#ifndef __ZOOM_PITCH_SHFT_H
#define __ZOOM_PITCH_SHFT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZOOM_PITCH_SAMPLE_RATE  44100.0f
#define ZOOM_PITCH_BUF_LEN      8192U
#define ZOOM_PITCH_BUF_MASK     (ZOOM_PITCH_BUF_LEN - 1U)
#define ZOOM_PITCH_SDRAM_BYTES  (2U * ZOOM_PITCH_BUF_LEN * (uint32_t)sizeof(float)) /* 64 KB */

typedef struct
{
	float    *buf_l;
	float    *buf_r;
	uint32_t  wr;

	/* Dual-tap phase accumulator [0, 1) and phase-aligned per-tap delay offsets */
	float     phase;
	float     win_sm;    /* Smoothed window length in samples */
	float     off_a;     /* Phase-aligned splice offset for tap A (samples) */
	float     off_b;     /* Phase-aligned splice offset for tap B (samples) */
	uint8_t   half_state;/* Tracks 0->0.5->1 crossings for splice alignment */
	uint8_t   pad[3];

	/* 1-pole tone LPF states (left & right) */
	float     tone_l;
	float     tone_r;

	/* Smoothed controls */
	float     ratio_sm;  /* Smoothed pitch ratio */
	float     bal_sm;    /* Smoothed wet/dry balance */
	float     level_sm;  /* Smoothed output level */
	float     wet_fade;  /* Click-free 10 ms bypass crossfade */
} ZoomPitchShftState_t;

void zoom_pitch_shft_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                          volatile uint16_t *knob, uint16_t *tap_tempo);

void zoom_pitch_shft_process(void *state, float *data, uint16_t frame_size,
                             volatile uint16_t *knob, uint8_t *bypass_type,
                             uint8_t *module_switch, uint16_t *tap_tempo,
                             uint16_t *ext_param);

#ifdef __cplusplus
}
#endif

#endif /* __ZOOM_PITCH_SHFT_H */
