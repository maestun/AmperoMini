/*
 * Poly Whammy — High-Quality, Low-Latency Polyphonic Pitch Shifter & Whammy / Dive Bomb
 * Inspired by DigiTech Whammy V (Chords mode) and Boss XS-1 / Poly Capo.
 *
 * Architecture:
 *   - 1024-pt STFT with asymmetric low-latency analysis window (~11.6 ms total latency
 *     with full 43 Hz spectral resolution for low guitar strings & complex chords).
 *   - Scaled Identity Phase Locking (Laroche & Dolson) around spectral peaks to eliminate
 *     phase-vocoder phasiness/metallic coloration on polyphonic chords.
 *   - Spectral-flux transient detector with phase reset to preserve crisp pick attacks.
 *   - Zero-phase brickwall STFT anti-aliasing filter for pitch-up ratios up to +2 octaves.
 *   - Exact normalized overlap-add (ola_acc / ola_norm) + 4-pt Cubic-Hermite resampler
 *     with smooth Whammy pedal glide and Dive Bomb (-4 octaves to mute).
 *   - 100% reentrant (all state in dynamic DTCM/SDRAM arena; supports multi-instance / any block).
 */

#ifndef __POLY_WHAMMY_H
#define __POLY_WHAMMY_H

#include <stdint.h>

#ifndef POLY_WHAMMY_HOST_TEST
#include "arm_math.h"
#endif

#define POLY_WHAMMY_SAMPLE_RATE    44100.0f
#define POLY_WHAMMY_FFT_SIZE       4096U
#define POLY_WHAMMY_HALF_FFT       2048U
#define POLY_WHAMMY_NUM_BINS       (POLY_WHAMMY_HALF_FFT + 1U) /* 2049 */
#define POLY_WHAMMY_SYN_WIN_SIZE   512U
#define POLY_WHAMMY_SYN_OFFSET     (POLY_WHAMMY_FFT_SIZE - POLY_WHAMMY_SYN_WIN_SIZE) /* 3584 */
#define POLY_WHAMMY_ANA_RISE_LEN   1536U
#define POLY_WHAMMY_ANA_FALL_START 3840U
#define POLY_WHAMMY_ANA_FALL_LEN   256U
#define POLY_WHAMMY_MAX_PEAKS      512U
#define POLY_WHAMMY_IN_RING_SIZE   4096U  /* Power of 2 (exact 4096-pt circular history) */
#define POLY_WHAMMY_IN_RING_MASK   (POLY_WHAMMY_IN_RING_SIZE - 1U)
#define POLY_WHAMMY_OLA_SIZE       1024U  /* Power of 2 */
#define POLY_WHAMMY_OLA_MASK       (POLY_WHAMMY_OLA_SIZE - 1U)
#define POLY_WHAMMY_STR_RING_SIZE  1024U  /* Power of 2 */
#define POLY_WHAMMY_STR_RING_MASK  (POLY_WHAMMY_STR_RING_SIZE - 1U)

/* Parameter indices (7 knobs)
 *   knob[0]: Position (0..255 -> 0..100% Heel-to-Toe; default 100% for static shift, or EXP/MIDI controlled)
 *   knob[1]: Shift    (0..48 = -24..+24 semitones, 49 = Dive Bomb; default 36 = +12 st)
 *   knob[2]: Heel     (0..48 = -24..+24 semitones; default 24 = 0 st Unison)
 *   knob[3]: Detune   (0..255 -> -50..+50 cents; default 128 = 0 ct)
 *   knob[4]: Mix      (0..255 -> 0..100% wet; default 255 = 100% wet)
 *   knob[5]: Tone     (0..255 -> dark..bright wet tilt/LPF; default 166 = ~65%)
 *   knob[6]: Level    (0..255 -> -12..+12 dB output trim; default 128 = 0 dB)
 */
#define POLY_WHAMMY_SHIFT_ZERO     24U
#define POLY_WHAMMY_SHIFT_MAX_ST   48U    /* +24 semitones */
#define POLY_WHAMMY_SHIFT_DIVE     49U    /* Dive Bomb mode */

/* Algorithm indices in FX1, FX2, and FX3/MOD blocks */
#define FX1_POLY_WHAMMY_ID         60U
#define FX2_POLY_WHAMMY_ID         60U
#define FX3_MOD_POLY_WHAMMY_ID     31U

/* Per-instance SDRAM working buffers (~109 KB, fits inside FX1/FX2/FX3 SDRAM slots) */
typedef struct
{
	float in_ring[POLY_WHAMMY_IN_RING_SIZE];       /* 16 KB mono analysis ring */
	float ola_acc[POLY_WHAMMY_OLA_SIZE];           /*  4 KB overlap-add accumulator */
	float ola_norm[POLY_WHAMMY_OLA_SIZE];          /*  4 KB exact window normalization sum */
	float str_ring[POLY_WHAMMY_STR_RING_SIZE];     /*  4 KB finalized stretched audio FIFO */

	float ana_rise[POLY_WHAMMY_ANA_RISE_LEN];      /*  6 KB asymmetric rise ramp [0..1535] */
	float ana_fall[POLY_WHAMMY_ANA_FALL_LEN];      /*  1 KB asymmetric fall ramp [3840..4095] */
	float syn_win[POLY_WHAMMY_SYN_WIN_SIZE];       /*  2 KB 512-pt Hann synthesis window */
	float fft_time[POLY_WHAMMY_FFT_SIZE];          /* 16 KB time-domain FFT scratch */
	float fft_freq[POLY_WHAMMY_FFT_SIZE + 2U];     /* 16 KB packed complex spectrum scratch */

	float mag[POLY_WHAMMY_NUM_BINS];               /*  8 KB current frame magnitudes */
	float prev_mag[POLY_WHAMMY_NUM_BINS];          /*  8 KB previous frame magnitudes */
	float phase_ana[POLY_WHAMMY_NUM_BINS];         /*  8 KB current analysis phases */
	float prev_phase_ana[POLY_WHAMMY_NUM_BINS];    /*  8 KB previous analysis phases */
	float phase_syn[POLY_WHAMMY_NUM_BINS];         /*  8 KB synthesis phases */
	uint16_t peaks[POLY_WHAMMY_MAX_PEAKS];         /*  1 KB detected spectral peak indices */
} PolyWhammySdram_t;

/* Per-instance DTCM runtime state (~300 B, allocated from dynamic native DTCM arena) */
typedef struct
{
	PolyWhammySdram_t *sdram;
#ifndef POLY_WHAMMY_HOST_TEST
	arm_rfft_fast_instance_f32 rfft;
#endif
	uint64_t in_written;
	double   ana_pos;          /* Fractional analysis frame end position in in_ring */
	int64_t  prev_ana_idx;     /* Exact integer index of previous analysis frame */
	double   syn_pos;          /* Fractional synthesis write position in ola_acc */
	int64_t  prev_syn_idx;     /* Exact integer index of previous synthesis frame */
	int64_t  ola_finalized;    /* Next OLA index to normalize & move into str_ring */
	int64_t  str_written;      /* Total finalized samples written into str_ring */
	double   resamp_pos;       /* Fractional read pointer inside str_ring */

	uint8_t  pv_primed;
	uint8_t  transient_cooldown;
	uint8_t  pad[2];
	float    prev_frame_energy;

	/* Smoothers */
	float    pos_sm;           /* Smoothed pedal position 0..1 */
	float    ratio_sm;         /* Smoothed pitch ratio */
	float    dive_gain_sm;     /* Smooth mute fade at bottom of Dive Bomb */
	float    mix_sm;
	float    level_sm;

	/* Wet-path tone filter (1-pole LP + subtle presence tilt) */
	float    tone_lp;
	float    dc_x1;
	float    dc_y1;
} PolyWhammyState_t;

/* Multi-instance VTable entry points */
void poly_whammy_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                      volatile uint16_t *knob, uint16_t *tap_tempo);
void poly_whammy_process(void *state, float *data, uint16_t frame_size,
                         volatile uint16_t *knob, uint8_t *bypass_type,
                         uint8_t *module_switch, uint16_t *tap_tempo,
                         uint16_t *ext_param);

/* MainDSP per-slot wrappers (FX1, FX2, FX3) using each slot's dedicated DTCM & SDRAM */
void poly_whammy_fx1_algor_init(volatile uint16_t *knob, uint16_t *tap_tempo);
void poly_whammy_fx1_algor_process(float *data, uint16_t frame_size,
                                   volatile uint16_t *knob, uint8_t *bypass_type,
                                   uint8_t *module_switch, uint16_t *tap_tempo,
                                   uint16_t *ext_param);

void poly_whammy_fx2_algor_init(volatile uint16_t *knob, uint16_t *tap_tempo);
void poly_whammy_fx2_algor_process(float *data, uint16_t frame_size,
                                   volatile uint16_t *knob, uint8_t *bypass_type,
                                   uint8_t *module_switch, uint16_t *tap_tempo,
                                   uint16_t *ext_param);

void poly_whammy_fx3_algor_init(volatile uint16_t *knob, uint16_t *tap_tempo);
void poly_whammy_fx3_algor_process(float *data, uint16_t frame_size,
                                   volatile uint16_t *knob, uint8_t *bypass_type,
                                   uint8_t *module_switch, uint16_t *tap_tempo,
                                   uint16_t *ext_param);

#endif /* __POLY_WHAMMY_H */
