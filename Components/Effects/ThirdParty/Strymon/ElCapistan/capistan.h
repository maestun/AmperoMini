#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct Capistan Capistan;
// One instance per stream. Serialize controls and processing between blocks.
// Nonzero status means invalid input (-1) or DSP fault (reset before reuse).
enum CapistanEvent {
  CAP_ROUTE = 40,
  CAP_SPRING = 75,
  CAP_WOW = 76,
  CAP_MIX = 77,
  CAP_TIME = 78,
  CAP_AGE = 79,
  CAP_REPEATS = 80,
  CAP_MODE = 81,
  CAP_HEAD = 82,
  CAP_CRINKLE = 84,
  CAP_BOOST = 85,
  CAP_CONTOUR = 87,
  CAP_BIAS = 88,
  CAP_HOLD = 93,
  CAP_DIVISION = 95
};
void capistan_reset(Capistan *);
// Knobs and division 0..255, head/mode/route 0..2, hold 0..1.
int capistan_control(Capistan *, int event, int value);
// One measured interval or a single press (milliseconds ignored in Single C).
int capistan_tap(Capistan *, float milliseconds);
// Each call consumes and produces 16 interleaved stereo frames at 96 kHz.
// Use one processing path per stream. wet runs the isolated floating core.
int capistan_wet(Capistan *, const float *in, float *out);
// Low 24 bits, signed. TX transmits right before left.
int capistan_pcm(Capistan *, const uint32_t *rx, uint32_t *tx);
// Host L/R float audio. Nonzero dry adds the estimated analog dry path.
int capistan_process(Capistan *, const float *in, float *out, int dry);
#ifdef __cplusplus
}
#endif
