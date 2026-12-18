/*
 * Stone Pha — Electro-Harmonix Small Stone 4-stage OTA phaser emulation
 * ported from Zoom MS-70CDR (STONEPHA.ZDL, 44.1 kHz).
 *
 * Integrated as a native C effect in Ampero Mini FX3/MOD slot (index 30).
 */

#ifndef STONE_PHA_H_
#define STONE_PHA_H_

#include <stdint.h>

/* Algorithm index in MainDSP ALG_FX3_MOD / MainMCU FX3_MOD */
#define FX3_MOD_STONE_PHA_ID 30U

typedef struct {
	/* LFO state */
	int32_t  lfo_phase;
	uint32_t lfo_inc;
	float    lfo_span;   /* Q31 -> float span (Coe[8]) */
	float    lfo_base;   /* Q31 -> float base (Coe[9]) */

	/* Active parameter cache */
	uint16_t last_rate_knob;
	uint8_t  color;
	uint8_t  pending_color;

	/* Anti-click fade across Color switch toggle (16 ms @ 44.1 kHz) */
	float    fade_gain;
	uint16_t fade_samples;
	uint8_t  fade_dir;   /* 0 = steady, 1 = fading down, 2 = fading up */

	/* Zipper-free wet/dry Blend smoother (0.0 = 100% dry, 1.0 = 100% wet) */
	float    blend_sm;

	/* Feedback loop state (1st-order FB EQ + 1st-order Pre-EQ) */
	float    ap_last_out;
	float    fb_x1;
	float    fb_y1;
	float    pre_x1;
	float    pre_y1;

	/* 4 cascaded 1st-order allpass filter delay states */
	float    ap_z[4];

	/* Wet-path biquad EQ state (Direct-Form I) */
	float    wet_eq_x1;
	float    wet_eq_x2;
	float    wet_eq_y1;
	float    wet_eq_y2;

	/* 5 cascaded post-phaser Small Stone voicing biquads (Direct-Form I) */
	float    eq_x1[5];
	float    eq_x2[5];
	float    eq_y1[5];
	float    eq_y2[5];
} StonePhaState_t;

/* Core engine API (usable on MainDSP and host unit tests) */
void stone_pha_reset(StonePhaState_t *st, uint16_t rate_knob, uint16_t color_knob,
                     uint16_t blend_knob);
void stone_pha_process_block(StonePhaState_t *st, float *data, uint16_t frameSize,
                             uint16_t rate_knob, uint16_t color_knob,
                             uint16_t blend_knob, uint8_t enabled);

/* MainDSP algorithm_list_load() entry points */
#ifndef STONE_PHA_HOST_TEST
void stone_pha_algor_init(volatile uint16_t *knob, uint16_t *tapTempo);
void stone_pha_algor_process(float *data, uint16_t frameSize, volatile uint16_t *knob,
                             unsigned char *bypassType, unsigned char *moduleSwitch,
                             uint16_t *tapTempo, uint16_t *extParam);
#endif

#endif /* STONE_PHA_H_ */
