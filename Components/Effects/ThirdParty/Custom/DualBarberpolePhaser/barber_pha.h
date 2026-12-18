/*
 * Dual Barberpole Phaser — Inspired by the Meris Polymoon stereo barberpole phaser.
 *
 * Architecture (Cortex-M7 optimized — ~2% DSP, ~380 B DTCM, 0 B SDRAM):
 *   - 3-voice Shepard-tone endless allpass barberpole per channel (6 staggered LFO phases
 *     total across the stereo pair, matching the Polymoon's opposing stereo motion).
 *   - In Dual mode (default): Left notches glide endlessly UP (65 Hz -> 4200 Hz) while
 *     Right notches glide endlessly DOWN (4200 Hz -> 65 Hz) for wide hypnotic stereo motion.
 *     Up and Down modes sweep both channels in the same direction with a 60-degree L/R offset.
 *   - Each voice uses 4 cascaded bilinear 1st-order allpass stages (2 deep logarithmic notches
 *     per voice) with warm soft-clipped regeneration (Regen).
 *   - C1-continuous Hann-squared constant-sum crossfade window w(phi) = (2/3)*sin^2(pi*phi):
 *     exact unity sum across the 3 voices at every instant, with zero gain & zero slope at
 *     wrap-around so voice frequency reset is 100% click-free.
 *   - Rate: 0.10 Hz .. 2.00 Hz logarithmic (Sync Off), or Tap Tempo / MIDI Clock synced
 *     subdivision defaulting to 1/4 note (plus 1/1 whole note, 1/2, 1/8, etc. when Sync On).
 *   - Blend: 0..100% wet/dry mix (0 = pure dry, 100 = full maximum-depth barberpole phaser).
 *   - 100% pure single-precision float, zero libm calls, 100% reentrant multi-instance.
 */

#ifndef __BARBER_PHA_H
#define __BARBER_PHA_H

#include <stdint.h>

#define BARBER_PHA_SAMPLE_RATE   44100.0f
#define BARBER_PHA_VOICES        3U
#define BARBER_PHA_STAGES        6U

/* Algorithm indices in FX1, FX2, and FX3/MOD blocks */
#define FX1_BARBER_PHA_ID        63U
#define FX2_BARBER_PHA_ID        63U
#define FX3_MOD_BARBER_PHA_ID    32U

/* Parameter indices (5 knobs):
 *   knob[0]: Rate  (Sync Off: 0..255 -> 0.10..2.00 Hz log; Sync On: 0..10 Subdivision, 4 = 1/4)
 *   knob[1]: Regen (0..255 -> 0..78% warm soft-clipped regeneration)
 *   knob[2]: Mode  (0 = Dual L-Up/R-Down, 1 = Up, 2 = Down)
 *   knob[3]: Blend (0..255 -> 0..100% phaser wet/dry blend)
 *   knob[4]: Sync  (0 = Off / Free Hz, 1 = On / Tap Tempo Sync)
 */
#define BARBER_PHA_MODE_DUAL     0U
#define BARBER_PHA_MODE_UP       1U
#define BARBER_PHA_MODE_DOWN     2U

typedef struct
{
	float x1[BARBER_PHA_STAGES];
	float y1[BARBER_PHA_STAGES];
	float fb;
} BarberPhaVoice_t;

typedef struct
{
	BarberPhaVoice_t voice_l[BARBER_PHA_VOICES];
	BarberPhaVoice_t voice_r[BARBER_PHA_VOICES];
	float            lfo_phase;      /* Master phase in [0, 1) */
	float            rate_hz_sm;     /* Smoothed LFO frequency in Hz */
	float            regen_sm;       /* Smoothed regeneration gain */
	float            blend_sm;       /* Smoothed wet/dry blend 0..1 */
	float            fade_gain;      /* Click-free bypass crossfade 0..1 */
	uint8_t          prev_enabled;
	uint8_t          prev_wrap_l[BARBER_PHA_VOICES];
	uint8_t          prev_wrap_r[BARBER_PHA_VOICES];
} BarberPhaState_t;

/* Shared exact rate-mapping helper (MCU UI + DSP + Emulator):
 * norm in [0, 1] -> 0.10 Hz .. 2.00 Hz logarithmically (0.10 * 20^norm). */
static inline float barber_pha_fast_exp2f(float x)
{
	union
	{
		float f;
		uint32_t u;
	} scale;
	int32_t ki;
	float f, poly;

	if (x < -16.0f) x = -16.0f;
	if (x > 16.0f)  x = 16.0f;
	ki = (int32_t)x;
	if (x < (float)ki)
	{
		ki--;
	}
	f = x - (float)ki;
	poly = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f +
	       f * (0.00961813f + f * 0.00133336f))));
	scale.u = (uint32_t)(ki + 127) << 23;
	return poly * scale.f;
}

static inline float barber_pha_rate_hz_from_norm(float norm)
{
	if (norm < 0.0f) norm = 0.0f;
	if (norm > 1.0f) norm = 1.0f;
	/* log2(20.0) = 4.321928095f -> 0.10 Hz at 0.0, 2.00 Hz at 1.0 */
	return 0.10f * barber_pha_fast_exp2f(norm * 4.321928095f);
}

/* Format MCU Rate value (0..100) into "0.10Hz" .. "2.00Hz" (buf >= 10 bytes). */
static inline void barber_pha_format_rate_hz(uint32_t val, uint8_t *buf)
{
	uint32_t clamped = (val > 100U) ? 100U : val;
	float hz = barber_pha_rate_hz_from_norm((float)clamped * 0.01f);
	uint32_t chz = (uint32_t)(hz * 100.0f + 0.5f);
	uint32_t whole = chz / 100U;
	uint32_t frac = chz % 100U;

	buf[0] = (uint8_t)('0' + (whole % 10U));
	buf[1] = (uint8_t)'.';
	buf[2] = (uint8_t)('0' + (frac / 10U));
	buf[3] = (uint8_t)('0' + (frac % 10U));
	buf[4] = (uint8_t)'H';
	buf[5] = (uint8_t)'z';
	buf[6] = (uint8_t)'\0';
}

/* Multi-instance VTable entry points */
void barber_pha_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                     volatile uint16_t *knob, uint16_t *tap_tempo);
void barber_pha_process(void *state, float *data, uint16_t frame_size,
                        volatile uint16_t *knob, uint8_t *bypass_type,
                        uint8_t *module_switch, uint16_t *tap_tempo,
                        uint16_t *ext_param);

#endif /* __BARBER_PHA_H */
