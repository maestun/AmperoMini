/* Exported by Twelve Study tools/export_sky.py */
#ifndef CLOUD_MATH
#define CLOUD_MATH
#include "ext40.h"
#include "math_tables.inc"
#ifdef CLOUD_COMPARE_CAPTURE
#include "captured_seeds.inc"
static int use_capture;
static float captured(uint32_t bits) {
    float x;
    memcpy(&x, &bits, sizeof x);
    return x;
}
#endif
#ifdef CLOUD_SEED_TEST
static int rec_offset, sqrt_offset;
#define SEED_VALUE(table, index, offset) ((int)table[index] + (offset))
#else
#define SEED_VALUE(table, index, offset) table[index]
#endif
/* Domain: positive normal divisors and radicands in Cloud. */
static inline unsigned code32(float x) {
    uint32_t u;
    memcpy(&u, &x, 4);
    return u;
}
static float recips(float x) {
    unsigned u = code32(x);
    int e = (int)(u >> 23) - 127;
#ifdef CLOUD_COMPARE_CAPTURE
    if (use_capture)
        return ldexpf(captured(recips_bits[(u >> 16) & 127]), -e);
#endif
    return ldexpf(SEED_VALUE(recip_seed, (u >> 16) & 127, rec_offset), -e - 8);
}
static inline double rsqrts(float x) {
    unsigned u = code32(x);
    int e = (int)(u >> 23) - 127;
#ifdef CLOUD_COMPARE_CAPTURE
    if (use_capture)
        return ldexp(captured(rsqrts_bits[(u >> 17) & 127]), -(e - (e & 1)) / 2);
#endif
    return ldexp(SEED_VALUE(rsqrt_seed, (u >> 17) & 127, sqrt_offset), -(e - (e & 1)) / 2 - 8);
}
#undef SEED_VALUE
/* B1C6F: update numerator and denominator from the same old factor. */
static inline float quotient(float a, float b) {
    float route = recips(b);
    for (int i = 0; i < 3; i++) {
        b = b * route;
        a = a * route;
        route = 2 - b;
    }
    return a * route;
}
/* B209B..B20AF. Normal, nonzero branch at B209C, with two delay slots.
   The final correction uses the old denominator, not the new factor. */
static inline float div209b(float numerator, float denominator) {
    float seed = recips(denominator);
    float q = seed * numerator, d = seed * denominator;
    float f = 2 - d;
    d = f * d;
    q = f * q;
    f = 2 - d;
    d = f * d;
    q = f * q;
    f = 2 - d;
    float residual = f - d;
    q = f * q;
    return residual * q + q;
}
/* B2124..B218B, positive normal bases. c[i] approximates 2^((1-i)/16).
   The even entries have a second low word at E1C7D + i/2. */
static inline float resident_power(float mantissa, int exponent, int i, float y) {
    const float *c = power;
    float h = c[i];
    float z = 2 * quotient((mantissa - h) - c[18 + i / 2], mantissa + h);
    float s = z * z;
    float a = (s * c[28] + c[27]) * s * z;
    float delta = (z * c[34] + (a + a * c[34])) + z;
    /* B2152..B216E, split products on a 1/16 grid. */
    float hi = nearbyintf(16 * y) / 16;
    float lo = y - hi;
    float base = (16 * exponent - (i - 1)) / 16.f;
    float f = base * lo + delta * y;
    float grid = nearbyintf(16 * f) / 16;
    float rest = f - grid;
    float g = grid + base * hi;
    float top = nearbyintf(16 * g) / 16;
    rest = (g - top) + rest;
    float correction = nearbyintf(16 * rest) / 16;
    int k = (int)((top + correction) * 16);
    float x = rest - correction;
    if (x > 0) {
        x -= .0625f;
        k++;
    }
    int shift = k / 16 + (k % 16 > 0);
    int index = 1 + 16 * shift - k;
    /* B217D..B218A */
    float p = c[33];
    for (int i = 32; i >= 29; --i)
        p = p * x + c[i];
    float t = c[index];
    return ldexpf((p * x) * t + t, shift);
}
/* Cloud decay, 10 = 2^4 * 0.625. */
static inline float decay_power(float y) {
    return resident_power(.625f, 4, 12, y);
}
/* Shimmer window only: x = 1 - cos(phase), 0 <= x <= 2.
   B2123 branches to B21B1 for zero. B212B..B213A bisect the table. */
static inline float window_power(float x) {
    if (x == 0.f)
        return 0.f;
    int exponent;
    float m = frexpf(x, &exponent);
    int i = m < power[9] ? 9 : 1;
    if (m < power[i + 4])
        i += 4;
    if (m < power[i + 2])
        i += 2;
    return resident_power(m, exponent, i + 1, .2f);
}
#endif
