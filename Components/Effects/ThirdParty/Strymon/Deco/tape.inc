// 2401e914. Called both from the control path and from the block-rate ramp.
static void
tape_saturation(Deco* t, int value) {
    if (M(0x2000c318) && !M(0x2000e490)) {
        M(0x2000e490) = M(0x2000e494) = 1;
    }
    M(0x2000e49c) = value;
    const int studio = BYTE(0x2000c31c) != 0;
    const int cassette = M(0x200142a8) == 2;
    const float x = value * F(0x3b808081);
    const float drive = studio ? sqrtf(sqrtf(x)) : tape_pow(x, .45f);
    M(0x2000e414) = U(drive);

    float gain = curve(t, studio ? 0x200002fc : 0x200002e8, value);
    if (!studio && drive > .8f) {
        gain *= fmaf(drive - .8f, 5.f, 1.f);
    }
    M(0x200002e4) = U(gain);
    M(0x20000248) = U(1.f / gain);

    float cutoff = fmaf(-drive * drive, 50.f, 100.f);
    if (cassette) {
        cutoff *= 1.3f;
    }
    const float pole = tape_exp(cutoff * F(0xb889421f));
    M(0x20000298) = U(pole);
    M(0x200001e0) = U((-1.f - pole) * F(0xbf006b57));

    float seconds = F(0x3851b717);
    if (!studio) {
        seconds *= fmaf(drive, 2.f, 1.f);
    }
    if (cassette) {
        seconds += seconds;
    }
    const float decay = tape_exp(F(0xb72ec33e) / seconds);
    M(0x20000108) = U(decay);
    const float step = 1.f - decay;
    M(0x20000140) = U(.5f / step);
    M(0x20000138) = U(step + step);

    const float level = curve(t, studio ? 0x200002c0 : 0x20000014, value);
    M(0x20000240) = U(level);
    float trim = fmaf(-drive, .25f, 1.f);
    if (!studio && drive > .9f) {
        trim = fmaf(.9f - drive, 3.5f, trim);
    }
    M(0x20000110) = U(trim);

    if (M(0x2000c1fc) || M(0x2000c318)) {
        M(0x2000e48c) = 0;
    }
    if (M(0x2000e494) == 1) {
        M(0x2000023c) = U(fminf(F(M(0x2000023c)), level));
        M(0x200002e0) = U(fminf(F(M(0x200002e0)), gain));
        M(0x2000e48c) = M(0x2000e494) = 0;
    }
}

// 2694..27aa. The two interpolation stages deliver 128 samples per channel.
// Keep (1 - position) + index, whose rounding differs from 1 - fraction.
static void
tape_transfer(Deco* t, unsigned count) {
    const float limit = F(M(0x20000060)), bias = F(M(0x20000144));
    const float scale = F(M(0x200002d8)), gain = F(M(0x2000023c));
    for (unsigned channel = 0; channel < 2; channel++) {
        const uint32_t in = channel ? 0x2000d0bc : 0x2000cdf8;
        const uint32_t out = channel ? 0x2000d514 : 0x2000d314;
        for (unsigned i = 0; i < count; i++) {
            float x = F(M(in + 4 * i));
            if (!(fabsf(x) < limit)) {
                x = x < 0 ? -limit : limit;
            }
            float position = (bias + x) * scale;
            int index = (int)position;
            uint32_t addr0 = 0x2000e4ac + 4u * index;
            float frac = position - index;
            float left = (1.f - position) + index;
            float y = fmaf(left, F(M(addr0)), frac * F(M(addr0 + 4)));
            M(out + 4 * i) = U(gain * y);
            if (i + 1 == count) {
                M(0x20014274 + 4 * channel) = U(x);
                if (channel) {
                    M(0x2001427c) = U(position);
                    M(0x200002d4) = index;
                    M(0x20014284) = U(frac);
                    M(0x2000e4a8) = U(y);
                }
            }
        }
    }
}

// 37a4 and 3c80 use the same FIR descriptor layout. For interpolation the
// length is per phase, for decimation it counts all coefficients. Preserve
// the scalar tap order and round the product before adding (-ffp-contract=off).
static inline int
tape_ram_span(uint32_t address, unsigned words) {
    return !(address & 3u) && address - 0x20000000u <= 0x20000u - words * 4u;
}

static inline __attribute__((always_inline)) void
tape_fir(Deco* t, uint32_t descriptor, uint32_t input, uint32_t output, unsigned count,
         unsigned phases, unsigned stride, unsigned taps) {
    const uint32_t config = M(descriptor);
    const uint32_t coeff = M(descriptor + 4);
    const uint32_t history = M(descriptor + 8);
    // Validate the fixed firmware descriptors once, outside the convolution.
    if ((config & 255u) != phases * stride || (config >> 16) != taps ||
        !tape_ram_span(coeff, taps * phases) || !tape_ram_span(history, count + taps - 1) ||
        !tape_ram_span(input, count) || !tape_ram_span(output, count * phases / stride)) {
        t->fault = descriptor;
        return;
    }
    const uint32_t* weights = &t->ram[(coeff - 0x20000000u) / 4];
    uint32_t* samples = &t->ram[(history - 0x20000000u) / 4];
    const uint32_t* src = &t->ram[(input - 0x20000000u) / 4];
    uint32_t* dst = &t->ram[(output - 0x20000000u) / 4];
    for (unsigned i = 0; i < count; ++i)
        samples[taps - 1 + i] = src[i];
    // Four independent outputs share each coefficient. Keep ascending
    // tap order in every lane, including the reversed polyphase layout.
    for (unsigned i = 0; i < count; i += 4 * stride) {
        for (unsigned j = 0; j < phases; ++j) {
            float a = 0, b = 0, c = 0, d = 0;
            for (unsigned k = 0; k < taps; ++k) {
                float w = F(weights[k * phases + phases - 1 - j]);
                a += w * F(samples[i + k]);
                b += w * F(samples[i + k + stride]);
                c += w * F(samples[i + k + 2 * stride]);
                d += w * F(samples[i + k + 3 * stride]);
            }
            dst[j] = U(a);
            dst[j + phases] = U(b);
            dst[j + 2 * phases] = U(c);
            dst[j + 3 * phases] = U(d);
        }
        dst += phases * 4;
    }
    for (unsigned i = 0; i < taps - 1; ++i)
        samples[i] = samples[count + i];
}

#include "tracker_fir.h"

// 2660..27d0. Oversample both channels 2x then 4x around the nonlinearity.
static void
tape_oversample(Deco* t) {
#if DECO_TRACKER_96K
    if (!BYTE(0x2000c315) && BYTE(0x2000c1f8)) {
        tracker_filter(t);
        return;
    }
#endif
    tape_fir(t, 0x2000c3d0, 0x2000cff8, 0x2000cd78, 16, 2, 1, 9);
    tape_fir(t, 0x2000c3dc, 0x2000d2bc, 0x2000d03c, 16, 2, 1, 9);
    tape_fir(t, 0x2000c400, 0x2000cd78, 0x2000cdf8, 32, 4, 1, 8);
    tape_fir(t, 0x2000c40c, 0x2000d03c, 0x2000d0bc, 32, 4, 1, 8);
    tape_transfer(t, 128);
    tape_fir(t, 0x2000c3e8, 0x2000d314, 0x2000c874, 128, 1, 4, 24);
    tape_fir(t, 0x2000c3f4, 0x2000d514, 0x2000c8f4, 128, 1, 4, 24);
    tape_fir(t, 0x2000c3b8, 0x2000c874, 0x2000c32c, 32, 1, 2, 28);
    tape_fir(t, 0x2000c3c4, 0x2000c8f4, 0x2000c378, 32, 1, 2, 28);
}
