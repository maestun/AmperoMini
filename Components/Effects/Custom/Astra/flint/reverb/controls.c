#include <math.h>
#include <string.h>
#include "tank.h"
static const unsigned seed[] = {
#include "seed.inc"
};

void
tank_init(Tank* t) {
    memset(t, 0, sizeof *t);
    memcpy(t->ram, seed, sizeof seed);
}

#define R(i) t->ram[(i) / 4]

static float
get(Tank* t, unsigned i) {
    float f;
    memcpy(&f, &R(i), 4);
    return f;
}

static void
put(Tank* t, unsigned i, float f) {
    memcpy(&R(i), &f, 4);
}

static float
curve(Tank* t, unsigned base, unsigned v) {
    float x = v * (1.f / 255.f) * 10.f;
    unsigned j = (unsigned)x;
    float w = x - j;
    return fmaf(1 - w, get(t, base + j * 4), w * get(t, base + j * 4 + 4));
}

// Exact 21708 results for x^(.7,.6,.8,.5,.3), then curve(0x718)^1.2 and the two 60s filter poles.
static const unsigned powers[256][8] = {
#include "powers.inc"
};

static float
power(int i, int column) {
    float y;
    memcpy(&y, &powers[i][column], 4);
    return y;
}

// Selected stores used by the tank, from 1fb0c, 1f878 and 1fdb6.
void
tank_controls(Tank* t, int m, unsigned char color, unsigned char decay, unsigned char pre) {
    float x = color * (1.f / 255.f), d = decay * (1.f / 255.f);
    R(0x1b1b8) = m;
    R(0x14c) = color;
    R(0xd1f4) = decay;
    put(t, 0x150, d);
    put(t, 0xd15c, curve(t, 0x560, color));
    int first = get(t, 0x344) != 1.2f;
    put(t, 0x344, 1.2f);
    put(t, 0x234, fmaf(d * (d * d), 10.f, 5.f * fmaf(get(t, 0x324), get(t, 0x324), 1.f)));
    put(t, 0x340, get(t, 0x344));
    if (first) {
        put(t, 0x230, get(t, 0x234));
    }
    R(m == 0 ? 0x2dc : m == 1 ? 0x2e4 : 0x2e0) = (unsigned)curve(t, m == 0 ? 0x610 : m == 1 ? 0x668 : 0x63c, pre);
    if (!m) {
        R(0x2b8) = 0xbffd1bb6;
        R(0x2bc) = 0x3f7a3b27;
        R(0x2c0) = 0xbffef180;
        R(0x2c4) = 0x3f7de36b;
        put(t, 0x2b4, 1);
        float k = -.00026179940323345363f, z = x * x, h = x + 2.f;
        put(t, 0x374, power(color, 7));
        put(t, 0x370, power(color, 6));
        put(t, 0x33c, expf(k * fmaf(z, 20, 30)));
        put(t, 0x368, z + .3f);
        float a = -.9965f / h, b = .1655f / (h * h), c = -1.4689f / h, e = .5013f / (h * h);
        put(t, 0x2d4, a);
        put(t, 0x2d8, b);
        put(t, 0x2cc, c);
        put(t, 0x2d0, e);
        put(t, 0x2c8, ((c + 1) + e) / ((a + 1) + b));
    } else {
        put(t, 0x374, (1 - power(color, m == 1 ? 3 : 4)) * (m == 1 ? .6f : .3f));
        put(t, 0x370, fmaf(-(float)color * color, m == 1 ? 1.53787013e-7f : 3.84467569e-7f, m == 1 ? .983f : .99f));
    }
    put(t, 0x358, fmaf(decay, .00129411777f, .6f));
    float g = fmaf(power(decay, 0), .71f, .3f), q = fmaf(power(decay, 1), .3f, .7f);
    put(t, 0x151b4, q);
    for (int i = 0; i < 8; i++) {
        put(t, 0x294 + 4 * i, exp((139 + 37 * i) * (1. / 139) * (-.10536054214877988)));
        put(t, 0x1b22c + 4 * i, pow(g, get(t, 0x378 + 4 * i) * (1. / get(t, 0x378))) * .353549987077713);
    }
    for (int i = 0; i < 18; i++) {
        put(t, 0x58 + 4 * i, exp(R(0x10 + 4 * i) * (1. / 47) * (-.10536054214877988)));
        put(t, 0xd0ac + 4 * i, pow(q, R(0x154 + 4 * i) * (1. / 719)));
    }
}

// 1f528 and 1f82c. Curves selected for normal operation with reverb on.
void
tank_levels(Tank* t, unsigned char mix, unsigned char boost) {
    float x = mix * (1.f / 255.f);
    R(0xd1f8) = mix;
    put(t, 0x324, x);
    put(t, 0x1b350, power(mix, 5));
    put(t, 0xa4, curve(t, 0x4b0, mix));
    float g = curve(t, 0x4dc, boost);
    put(t, 0x1c4, g);
    put(t, 0x454, 1.414f * g);
    put(t, 0x458, 1.414f * g);
    float d = get(t, 0x150);
    put(t, 0x234, fmaf(d * (d * d), 10.f, 5.f * fmaf(x, x, 1.f)));
}

// Active effect, with no bypass transition. Called once per 8 internal frames.
// 0686, 0ed4, 0cec..0d30, 0e5a..0eb0. Start at the requested settings.
void
tank_block(Tank* t, int first, float* dry, float* wet) {
    const float target = get(t, 0x1b350);
    float w = get(t, 0x1b34c);
    for (int i = 0; i < 2; i++) {
        w = fmaf(target, 1.f - .995f, .995f * w);
    }
    if (first) {
        w = target;
    }
    put(t, 0x1b34c, w);
    *wet = w * get(t, 0x454);
    *dry = first ? get(t, 0xa4) : fmaf(get(t, 0xa4), 1.f - .995f, .995f * get(t, 0xa0));
    put(t, 0xa0, *dry);
    float depth = get(t, 0x234);
    put(t, 0x230, first ? depth : fmaf(depth, 1.f - .999f, .999f * get(t, 0x230)));
    float phase = get(t, 0x1b1d0) + get(t, 0x364);
    if (phase > 6.28318548f) {
        phase -= 6.28318548f;
    }
    put(t, 0x1b1d0, phase);
    put(t, 0x1b1cc, -fabsf(fmaf(-phase, .31830987334f, 1.f)));
}

// 0f18..0f60, stereo sum before input saturation.
void
tank_envelope(Tank* t, float sum) {
    float e = fmaf(fabsf(sum), 1.f - .999f, .999f * get(t, 0x1b1c8));
    put(t, 0x1b1c8, e);
    put(t, 0x1b1cc, fmaf(.3f, get(t, 0x1b1cc), e));
}
