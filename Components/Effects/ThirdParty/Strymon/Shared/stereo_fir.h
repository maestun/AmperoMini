#pragma once
/* One coefficient stream for both channels. Maintain tap order so rounding
 * agrees with the original scalar filters. Wrap once per span, not per tap. */
static inline void stereo_fir(const float history[2][32], unsigned pos,
                              const float *coeff, float out[2]) {
    float l = 0, r = 0;
    unsigned split = pos + 1;
    for (unsigned span = 0; span < 2; ++span) {
        unsigned n = span ? 32 - split : split;
        unsigned end = span ? 32 : split;
        const float *left = history[0] + end;
        const float *right = history[1] + end;
        while (n >= 4) {
            for (unsigned i = 0; i < 4; ++i) {
                float k = *coeff++;
                l += *--left * k;
                r += *--right * k;
            }
            n -= 4;
        }
        while (n--) {
            float k = *coeff++;
            l += *--left * k;
            r += *--right * k;
        }
    }
    out[0] = l;
    out[1] = r;
}
