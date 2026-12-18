#pragma once
#include <stdint.h>
#define NATIVE_FX_SAMPLE_RATE 44100.0f
#include <math.h>
#include <string.h>

#ifndef M_PI_F
#define M_PI_F 3.14159265358979323846f
#endif

static inline float nfx_clampf(float x, float lo, float hi)
{
	if (x < lo) return lo;
	if (x > hi) return hi;
	return x;
}

static inline float nfx_fast_tanh(float x)
{
	float x2;
	if (x > 4.5f) return 1.0f;
	if (x < -4.5f) return -1.0f;
	x2 = x * x;
	return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/* Flush denormals to avoid Cortex-M7/host FPU stalls in decaying reverb/delay tails */
static inline float nfx_flush_denorm(float x)
{
	return (fabsf(x) < 1.0e-20f) ? 0.0f : x;
}

