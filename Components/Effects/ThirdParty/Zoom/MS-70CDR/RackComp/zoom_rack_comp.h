/*
 * Zoom MS-70CDR RackComp — Studio Rack Compressor.
 *
 * Authentic C99 port of Zoom MS-70CDR RACKCOMP.ZDL (Fx_DYN_RackComp) using the
 * exact 51x11 threshold/makeup-gain matrix, 10-step ratio table (2:1..60:1),
 * 10-step attack coefficient table, release/hold dynamics, and gain-smoothing filter.
 *
 * Multi-instance safe: 100% mutable state in ZoomRackCompState_t (DTCM, 0 B SDRAM).
 * Pure single-precision float, zero libm calls (~2% DSP on Cortex-M7 @ 44.1 kHz).
 *
 * Parameters (knob[]):
 *   knob[0] Thresh : 0..50  (raw MCU int, default 40; higher = lower threshold = heavier comp)
 *   knob[1] Ratio  : 0..9   (raw MCU int, default 5 -> displays 1..10, 2:1..60:1)
 *   knob[2] Level  : 0..150 (raw MCU int, default 100 -> 0.00..1.50 linear output level)
 *   knob[3] Attack : 0..9   (raw MCU int, default 6 -> displays 1..10, fastest..slowest)
 */

#ifndef __ZOOM_RACK_COMP_H
#define __ZOOM_RACK_COMP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZOOM_RACK_COMP_SAMPLE_RATE 44100.0f

typedef struct
{
	float env;          /* Stereo-linked envelope follower */
	float gain_sm;      /* 1-pole smoothed gain reduction * makeup (Zoom 0.033636 / 0.966364) */
	float thr_sm;       /* Smoothed threshold */
	float makeup_sm;    /* Smoothed auto makeup gain */
	float level_sm;     /* Smoothed output level */
	float wet_fade;     /* Click-free 10 ms bypass crossfade (0..1) */
} ZoomRackCompState_t;

void zoom_rack_comp_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                         volatile uint16_t *knob, uint16_t *tap_tempo);

void zoom_rack_comp_process(void *state, float *data, uint16_t frame_size,
                            volatile uint16_t *knob, uint8_t *bypass_type,
                            uint8_t *module_switch, uint16_t *tap_tempo,
                            uint16_t *ext_param);

#ifdef __cplusplus
}
#endif

#endif /* __ZOOM_RACK_COMP_H */
