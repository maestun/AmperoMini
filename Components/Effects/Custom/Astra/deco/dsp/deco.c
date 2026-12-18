#include "deco.h"
#include <math.h>
#include <string.h>

static float
F(uint32_t v) {
    float f;
    memcpy(&f, &v, 4);
    return f;
}

static uint32_t
U(float f) {
    uint32_t v;
    memcpy(&v, &f, 4);
    return v;
}

static inline uint32_t*
addr(Deco* t, uint32_t a) {
    if (a - 0x20000000u < 0x20000) {
        return t->ram + ((a - 0x20000000u) >> 2);
    }
    if (a - 0xd0000000u < 0x80000) {
        return t->delay + ((a - 0xd0000000u) >> 2);
    }
    if (a - 0x240275f0u < 256) {
        return t->config + ((a - 0x240275f0u) >> 2);
    }
    t->fault = a ? a : 1;
    return &t->sink;
}

#define M(a)    (*addr(t, (a)))
#define BYTE(a) (((unsigned char*)addr(t, (a)))[(a) & 3])

static float
osc(float a, int cosine) {
    static const uint32_t table[] = {
#include "sine.inc"
    };
    float x = a * F(0x3e22f983) + (cosine ? .25f : 0);
    x = (x - ((int)x - (x < 0))) * 512;
    unsigned j = (unsigned)x & 511;
    float f = x - floorf(x);
    return (1 - f) * F(table[j]) + f * F(table[j + 1]);
}

#include "math.h.inc"

static float
curve(Deco* t, uint32_t p, uint32_t n) {
    M(p) = n;
    float lo = F(M(p + 4)), hi = F(M(p + 8)), x = n * F(0x3b808081), y = (255 - n) * F(0x3b808081);
    unsigned mode = M(p + 12);
    if (!mode) {
        return fmaf(hi - lo, x, lo);
    }
    if (mode == 1) {
        return tape_pow(lo / hi, y) * hi;
    }
    if (mode == 2) {
        return fmaf(-tape_pow(hi / lo, y), lo, hi + lo);
    }
    float pos = fmaf(hi - lo, x, lo) * (10 * (mode - 2));
    uint32_t a = M(p + 16) + 4 * (int)floorf(pos);
    float frac = pos - truncf(pos);
    return fmaf(1 - frac, F(M(a)), frac * F(M(a + 4)));
}

#include "controls.inc"
#include "doubletracker.inc"
#include "flange.inc"
#include "tape.inc"

#include "core.inc"

void
deco_init(Deco* t) {
    static const uint32_t seed[] = {
#include "seed.inc"
    };
    memset(t, 0, sizeof *t);
    memcpy(t->ram, seed, sizeof seed);
    M(0x2000c284) = U(1);
    deco_control(t, 24, 0);
}

int
deco_control(Deco* t, int id, int v) {
    switch (id) {
        case 10: BYTE(0x2000c315) = !v; break;
        case 11:
            M(0x200142a8) = 2 * v; // 1e1c0, Classic or Cassette
            break;
        case 24: {
            static const uint32_t curves[2][6001] = {
#include "transfer.inc"
            };
            memcpy(&M(0x2000e4ac), curves[v != 0], 24004);
            BYTE(0x2000c31c) = v;
            break;
        }
        case 12:
            M(0x2000e4a0) = v; // 1eb98, raw saturation
            tape_saturation(t, v);
            break;
        case 13: tape_volume(t, v); break;
        case 14: tape_tone(t, v); break;
        case 15: tape_low_trim(t, v); break;
        case 16: BYTE(0x2000c1f8) = !v; break;
        case 17: double_type(t, v); break;
        case 18:
            M(0x200002dc) = U(1);
            lag_knob(t, v);
            break;
        case 19: double_wobble(t, v); break;
        case 20: double_blend(t, v); break;
        case 21: M(0x2000011c) = U(curve(t, 0x20000120, v)); break;
        case 22: flange_time(t, v); break;
        case 23:
            BYTE(0x24027649) = 1;
            BYTE(0x2000e4a4) = v;
            break;
        case 97: M(0x2000c700) = v != 0; break;
        default: return -1;
    }
    return t->fault;
}

int
deco_block(Deco* t, const float* in, float* out) {
    float f = 0;
    t->budget = 50000;
    memcpy(&M(0x2000c200), in, 128);
    fnb7c(t, 0x2000c200, 0x2000c294, 32, 0, &f);
    memcpy(out, &M(0x2000c294), 128);
    return t->fault;
}

void
deco_tempo(Deco* t, unsigned ms, float ratio) {
    M(0x200002dc) = U(ratio);
    lag_time(t, fminf(ms * ratio, 500.f) * F(0x42ea2578), ms);
}
