/*
 * Zoom MS-70CDR Vibrato — Stereo Pitch Vibrato / Chorus-Vibrato.
 *
 * Authentic C99 port of Zoom MS-70CDR VIBRATO.ZDL (Fx_MOD_Vibrato) using the
 * exact 11x6 ModChoToneTbl dual-stage HPF+LPF voicing filter, fractional
 * cubic-interpolated modulated delay line (0..8.8 ms peak-to-peak),
 * Bal (dry/wet mix), Level (0..150%), and Tap Tempo Sync.
 *
 * Multi-instance safe: state in DTCM (~128 B), stereo 1024-sample delay lines
 * in SDRAM (8,192 B). Pure single-precision float, zero libm calls (~3% DSP).
 *
 * Parameters (knob[]):
 *   knob[0] Depth : 0..255 (MCU 0..100, default 40)
 *   knob[1] Rate  : 0..50  (MCU 0..50 when Sync=Off, default 30; 0..10 Subdivision when Sync=On)
 *   knob[2] Bal   : 0..255 (MCU 0..100, default 72; 100 = 100% true pitch vibrato)
 *   knob[3] Tone  : 0..10  (raw MCU int, default 7 -> ModChoToneTbl[0..10])
 *   knob[4] Level : 0..150 (raw MCU int, default 120 -> 0.00..1.50 linear output level)
 *   knob[5] Sync  : 0..1   (raw MCU int, default 0: Off / On)
 */

#ifndef __ZOOM_VIBRATO_H
#define __ZOOM_VIBRATO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZOOM_VIBRATO_SAMPLE_RATE  44100.0f
#define ZOOM_VIBRATO_BUF_LEN      1024U
#define ZOOM_VIBRATO_BUF_MASK     (ZOOM_VIBRATO_BUF_LEN - 1U)
#define ZOOM_VIBRATO_SDRAM_BYTES  (2U * ZOOM_VIBRATO_BUF_LEN * (uint32_t)sizeof(float)) /* 8 KB */

typedef struct
{
	float    *buf_l;
	float    *buf_r;
	uint32_t  wr;

	/* Sine LFO phase [0, 1) */
	float     lfo_phase;

	/* Two 1st-order voicing filters per channel (HPF + LPF from Zoom ModChoToneTbl) */
	float     hp_x1_l, hp_y1_l;
	float     lp_x1_l, lp_y1_l;
	float     hp_x1_r, hp_y1_r;
	float     lp_x1_r, lp_y1_r;

	/* Smoothed controls */
	float     depth_sm;   /* Modulation half-swing in samples */
	float     bal_sm;     /* Wet mix 0..1 */
	float     level_sm;   /* Output level 0..1.5 */
	float     wet_fade;   /* Click-free 10 ms bypass crossfade */
} ZoomVibratoState_t;

void zoom_vibrato_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                       volatile uint16_t *knob, uint16_t *tap_tempo);

void zoom_vibrato_process(void *state, float *data, uint16_t frame_size,
                          volatile uint16_t *knob, uint8_t *bypass_type,
                          uint8_t *module_switch, uint16_t *tap_tempo,
                          uint16_t *ext_param);

#ifdef __cplusplus
}
#endif

#endif /* __ZOOM_VIBRATO_H */
