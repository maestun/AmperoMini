/*
 * Zoom MS-70CDR Lo-Fi Delay — Bit-Crushed / Sample-Rate-Reduced / Vinyl Delay.
 *
 * Authentic C99 port of Zoom MS-70CDR LOFIDLY.ZDL (Fx_DLY_LoFiDelay) using:
 *   - 2.0-second (88,320-sample) float delay line in SDRAM (353,280 B)
 *   - Exact Zoom _LoFi_SampleTbl 15-step sample-rate decimator (1/128..1/1)
 *   - Exact Zoom _LoFi_BitMaskTbl + _LoFi_BitsTbl 21-step bit crusher (4..32 bit incl. half-bits)
 *   - Exact Zoom 9x7 biquad voicing Filter table (OFF, 1..8)
 *   - Exact Zoom 11x4 biquad feedback Damp table (0..10) + 0.87x loop normalization
 *   - Exact Zoom _LoFi_VinylTbl (OFF, D:1..D:9 Dust, S:1..S:9 Scratch+Wow) + 3-biquad vinyl EQ
 *   - Exact Zoom MixDryTbl / MixWetTbl / FB_tbl curves + Tap Tempo Sync + Trail
 *
 * Multi-instance safe: state in DTCM (~320 B), delay buffer in SDRAM (353,280 B).
 * Pure single-precision float, zero libm calls (~6% DSP on Cortex-M7 @ 44.1 kHz).
 *
 * Parameters (knob[]):
 *   knob[0]  Mix      : 0..255  (MCU 0..100, default 50)
 *   knob[1]  Feedback : 0..255  (MCU 0..100, default 25)
 *   knob[2]  Time     : 0..1980 (MCU 20..2000 ms when Sync=Off, default 248 -> 268 ms;
 *                                0..10 Subdivision when Sync=On)
 *   knob[3]  Sample   : 0..14   (raw MCU int, default 5 -> 1/10)
 *   knob[4]  Bits     : 0..20   (raw MCU int, default 10 -> 10 bits)
 *   knob[5]  Blend    : 0..255  (MCU 0..100, default 60 -> clean vs lo-fi wet blend)
 *   knob[6]  Damp     : 0..10   (raw MCU int, default 0)
 *   knob[7]  Filter   : 0..8    (raw MCU int, default 2 -> OFF, 1..8)
 *   knob[8]  Vinyl    : 0..18   (raw MCU int, default 0 -> OFF, D:1..D:9, S:1..S:9)
 *   knob[9]  Sync     : 0..1    (raw MCU int, default 0: Off / On)
 *   knob[10] Trail    : 0..1    (raw MCU int, default 1: Off / On)
 */

#ifndef __ZOOM_LOFI_DELAY_H
#define __ZOOM_LOFI_DELAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZOOM_LOFI_DLY_SAMPLE_RATE  44100.0f
#define ZOOM_LOFI_DLY_MAX_SAMPLES  88200U  /* Exact 2.0 s @ 44.1 kHz */
#define ZOOM_LOFI_DLY_BUF_LEN      88320U  /* Interpolation guard margin */
#define ZOOM_LOFI_DLY_SDRAM_BYTES  (ZOOM_LOFI_DLY_BUF_LEN * (uint32_t)sizeof(float)) /* 353,280 B */

typedef struct
{
	float s1;
	float s2;
} ZoomBiquadState_t;

typedef struct
{
	float             *buf;
	uint32_t           wr;

	/* Sample-and-hold decimator */
	uint32_t           srr_cnt;
	float              srr_hold;

	/* Exact Zoom 7-stage voicing filter & 4-stage feedback damping filter */
	ZoomBiquadState_t  flt_st[7];
	ZoomBiquadState_t  damp_st[4];
	uint8_t            last_flt_idx;
	uint8_t            last_damp_idx;
	uint8_t            pad[2];

	/* Feedback loop DC blocker (exact Zoom 0.9985772, -0.9985772, 0.9971545) */
	float              dc_x1;
	float              dc_y1;

	/* Vinyl noise/crackle/scratch/wow generator (exact Zoom 3-biquad vinyl EQ) */
	uint32_t           rng;
	ZoomBiquadState_t  vinyl_st[3];
	float              wow_phase;
	float              crackle_env;

	/* Smoothed controls */
	float              delay_sm;
	float              fb_sm;
	float              dry_sm;
	float              wet_sm;
	float              blend_sm;
} ZoomLoFiDelayState_t;

void zoom_lofi_delay_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                          volatile uint16_t *knob, uint16_t *tap_tempo);

void zoom_lofi_delay_process(void *state, float *data, uint16_t frame_size,
                             volatile uint16_t *knob, uint8_t *bypass_type,
                             uint8_t *module_switch, uint16_t *tap_tempo,
                             uint16_t *ext_param);

#ifdef __cplusplus
}
#endif

#endif /* __ZOOM_LOFI_DELAY_H */
