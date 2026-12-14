/*
 * Poly Whammy — High-Quality, Low-Latency Polyphonic Pitch Shifter & Whammy / Dive Bomb
 * Inspired by DigiTech Whammy V (Chords mode) and Boss XS-1 / Poly Capo.
 *
 * Architecture (Cortex-M7 optimized — ~10–15% peak DSP for -48..+12 st, ~22% at +24 st):
 *   - 2x Half-Band decimated 22,050 Hz internal STFT (0.16 ms FIR delay, 0.00 dB flat
 *     through 5 kHz, -41 dB at 16 kHz) with 2048-pt FFT -> IDENTICAL 10.77 Hz/bin chord
 *     resolution as a 4096-pt @ 44.1 kHz FFT at ~1/6th the memory & SDRAM bandwidth!
 *   - Asymmetric low-latency Tukey-Hann analysis window paired with 256-pt Hann synthesis
 *     window on the newest 256 samples (~14–15 ms total latency).
 *   - Both 8 KB FFT time and 8 KB FFT freq scratch buffers live in zero-wait-state DTCM
 *     (g_pw_dtcm_time / g_pw_dtcm_freq), while all 2048-pt CMSIS twiddle tables (~19.6 KB)
 *     fit completely inside the 32 KB Cortex-M7 D-cache!
 *   - Double-buffered ana_buf[2], syn_buf[2], mag_buf[2] -> ZERO large SDRAM memcpy calls!
 *   - 2-Stage pipelined PV hop across consecutive 64-sample audio blocks for -48..+12 st
 *     and strictly <= 1 hop/block up to +24 st.
 *   - Scaled Identity Phase Locking (Laroche & Dolson) via peak-only complex phasor rotation
 *     with dynamic -60 dB peak threshold so noise-floor bins never burn CPU.
 *   - Spectral-flux transient detector with phase reset to preserve crisp pick attacks.
 *   - Zero-phase brickwall STFT anti-aliasing + 4-pt Cubic-Hermite resampler + 9.8 kHz
 *     2-pole Butterworth anti-imaging LPF in 100% single-precision float + int64 indices.
 *   - 100% reentrant across slots/instances (per-instance state in DTCM/SDRAM arena).
 */

#ifndef __POLY_WHAMMY_H
#define __POLY_WHAMMY_H

#include <stdint.h>

#ifndef POLY_WHAMMY_HOST_TEST
#include "arm_math.h"
#endif

#define POLY_WHAMMY_SAMPLE_RATE    44100.0f
#define POLY_WHAMMY_INTERNAL_SR    22050.0f
#define POLY_WHAMMY_FFT_SIZE       2048U
#define POLY_WHAMMY_HALF_FFT       1024U
#define POLY_WHAMMY_NUM_BINS       (POLY_WHAMMY_HALF_FFT + 1U) /* 1025 */
#define POLY_WHAMMY_SYN_WIN_SIZE   256U
#define POLY_WHAMMY_SYN_OFFSET     (POLY_WHAMMY_FFT_SIZE - POLY_WHAMMY_SYN_WIN_SIZE) /* 1792 */
#define POLY_WHAMMY_ANA_RISE_LEN   768U
#define POLY_WHAMMY_ANA_FALL_START 1920U
#define POLY_WHAMMY_ANA_FALL_LEN   128U
#define POLY_WHAMMY_MAX_PEAKS      128U
#define POLY_WHAMMY_IN_RING_SIZE   2048U  /* Power of 2 (exact 2048-pt 22.05 kHz history) */
#define POLY_WHAMMY_IN_RING_MASK   (POLY_WHAMMY_IN_RING_SIZE - 1U)
#define POLY_WHAMMY_OLA_SIZE       512U   /* Power of 2 */
#define POLY_WHAMMY_OLA_MASK       (POLY_WHAMMY_OLA_SIZE - 1U)
#define POLY_WHAMMY_STR_RING_SIZE  512U   /* Power of 2 */
#define POLY_WHAMMY_STR_RING_MASK  (POLY_WHAMMY_STR_RING_SIZE - 1U)
#define POLY_WHAMMY_DEC_HIST_SIZE  16U    /* Power of 2 (15-tap half-band decimator history) */
#define POLY_WHAMMY_DEC_HIST_MASK  (POLY_WHAMMY_DEC_HIST_SIZE - 1U)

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

/* Per-instance SDRAM working buffers (~60 KB on MCU, double-buffered for zero memcpy) */
typedef struct
{
	float in_ring[POLY_WHAMMY_IN_RING_SIZE];             /*  8 KB mono 22.05 kHz ring */
	float ola_acc[POLY_WHAMMY_OLA_SIZE];                 /*  2 KB overlap-add accumulator */
	float ola_norm[POLY_WHAMMY_OLA_SIZE];                /*  2 KB exact window normalization sum */
	float str_ring[POLY_WHAMMY_STR_RING_SIZE];           /*  2 KB finalized stretched audio FIFO */

	float ana_rise[POLY_WHAMMY_ANA_RISE_LEN];            /*  3 KB asymmetric rise ramp [0..767] */
	float ana_fall[POLY_WHAMMY_ANA_FALL_LEN];            /* 0.5 KB asymmetric fall ramp [1920..2047] */
	float syn_win[POLY_WHAMMY_SYN_WIN_SIZE];             /*  1 KB 256-pt Hann synthesis window */
#ifdef POLY_WHAMMY_HOST_TEST
	float fft_time[POLY_WHAMMY_FFT_SIZE];                /*  8 KB time-domain FFT scratch (host) */
	float fft_freq[POLY_WHAMMY_FFT_SIZE + 2U];           /*  8 KB freq-domain FFT scratch (host) */
#endif
	float ana_buf[2][POLY_WHAMMY_FFT_SIZE];              /* 16 KB double-buffered analysis spectra */
	float syn_buf[2][POLY_WHAMMY_FFT_SIZE];              /* 16 KB double-buffered synthesis spectra */
	float mag_buf[2][POLY_WHAMMY_NUM_BINS];              /*  8 KB double-buffered magnitudes */
	uint16_t peaks[POLY_WHAMMY_MAX_PEAKS];               /* 0.25 KB detected spectral peak indices */
	float peak_cr[POLY_WHAMMY_MAX_PEAKS];                /* 0.5 KB per-peak cos(phase_rot) */
	float peak_sr[POLY_WHAMMY_MAX_PEAKS];                /* 0.5 KB per-peak sin(phase_rot) */
} PolyWhammySdram_t;

/* Per-instance DTCM runtime state (~360 B, allocated from dynamic native DTCM arena) */
typedef struct
{
	PolyWhammySdram_t *sdram;
#ifndef POLY_WHAMMY_HOST_TEST
	arm_rfft_fast_instance_f32 rfft;
#endif
	int64_t  in_written;       /* Total 22.05 kHz samples written into in_ring */
	int64_t  ana_pos_i;        /* Integer part of fractional analysis frame end in in_ring */
	float    ana_pos_f;        /* Fractional part [0, 1) of ana_pos */
	int64_t  prev_ana_idx;     /* Exact integer index of previous analysis frame */
	int64_t  syn_pos_i;        /* Integer part of fractional synthesis write position in ola_acc */
	float    syn_pos_f;        /* Fractional part [0, 1) of syn_pos */
	int64_t  prev_syn_idx;     /* Exact integer index of previous synthesis frame */
	int64_t  ola_finalized;    /* Next OLA index to normalize & move into str_ring */
	int64_t  str_written;      /* Total finalized 22.05 kHz samples written into str_ring */
	int64_t  resamp_pos_i;     /* Integer part of fractional read pointer inside str_ring */
	float    resamp_pos_f;     /* Fractional part [0, 1) of resamp_pos */

	/* 15-tap Half-Band 2x decimator ring (44.1 kHz -> 22.05 kHz) */
	float    dec_hist[POLY_WHAMMY_DEC_HIST_SIZE];
	uint8_t  dec_widx;

	/* Double-buffer slot indices (0 or 1, toggled without memcpy) */
	uint8_t  ana_slot;         /* Index of current analysis spectrum & magnitudes */
	uint8_t  syn_slot;         /* Index of last synthesized spectrum */

	/* 2-stage pipelined PV hop state (Stage 0 -> Stage 1 across 2 audio blocks) */
	int64_t  pend_ana_end;
	float    pend_ratio;
	float    pend_max_mag;
	uint8_t  hop_stage;        /* 0 = idle, 1 = Stage 0 done (Stage 1 pending next block) */
	uint8_t  pend_is_transient;

	uint8_t  pv_primed;
	uint8_t  transient_cooldown;
	float    prev_frame_energy;

	/* Smoothers */
	float    pos_sm;           /* Smoothed pedal position 0..1 */
	float    ratio_sm;         /* Smoothed pitch ratio */
	float    dive_gain_sm;     /* Smooth mute fade at bottom of Dive Bomb */
	float    mix_sm;
	float    level_sm;

	/* Anti-imaging 2-pole Butterworth LPF (9.8 kHz @ 44.1 kHz) + Tone LPF + DC blocker */
	float    ai_z1;
	float    ai_z2;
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
