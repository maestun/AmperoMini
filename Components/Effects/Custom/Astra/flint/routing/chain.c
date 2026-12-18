#include "chain.h"
#include <math.h>
#include <string.h>
#pragma STDC FP_CONTRACT OFF

static float
F(unsigned x) {
    float y;
    memcpy(&y, &x, 4);
    return y;
}

static unsigned
U(float x) {
    unsigned y;
    memcpy(&y, &x, 4);
    return y;
}

static uint32_t*
ptr(Tank* t, unsigned a) {
    if (!(a & 3)) {
        if (a < 0x20000) {
            return &t->low[a / 4];
        }
        if (a >= 0x20000000 && a < 0x20020000) {
            return &t->ram[(a - 0x20000000) / 4];
        }
        if (a >= 0x24000000 && a < 0x24080000) {
            return &t->ax[(a - 0x24000000) / 4];
        }
    }
    t->fault = a ? a : 1;
    return &t->dummy;
}

#define M(a) (*ptr(t, a))
#include "../tremolo/math.inc"

// 6a34 / 6c46, positive normal inputs and fixed exponent used by the tube LFO.
static float
tube_power(float x, float y) {
    if (!(x >= 0x1p-126f)) {
        return powf(x, y);
    }
    uint32_t v = U(x), a = v + 0xc0cd0000u, hi = a & 0xff800000u;
    const double* p = log_table + 2 * ((a >> 19) & 15);
    double r = fma(p[0], F(v - hi), -1), r2 = r * r;
    double h = fma(r, log_table[36], (int32_t)hi / 8388608 + p[1]);
    h = fma(r2, fma(r, log_table[34], log_table[35]), h);
    h = fma(fma(r, log_table[32], log_table[33]), r2 * r2, h) * y;
    double rounded = h + exp_table[32], z = h - (rounded - exp_table[32]);
    uint64_t bits, base;
    memcpy(&bits, &rounded, 8);
    memcpy(&base, exp_table + (bits & 31), 8);
    base += bits << 47;
    double scale;
    memcpy(&scale, &base, 8);
    return (float)(scale * fma(fma(z, exp_table[33], exp_table[34]), z * z, fma(z, exp_table[35], 1)));
}

static const uint32_t knobs[256][9] = {
#include "../tremolo/knobs.inc"
};
#define R(a)    t->ram[(a) / 4]
#define P(a, v) R(a) = U(v)

void
route_tempo(Tank* t, unsigned ms, unsigned division) {
    static const uint32_t ratios[] = {0x3e800000, 0x3eaa7efa, 0x3f000000, 0x3f800000};
    R(0x3a0) = ratios[division & 3];
    if (!ms || ms >= 2000) {
        return;
    }
    R(0x11a7c) = ms;
    P(0xc4, 1.f);
    P(0x3d0, .06544984877109528f / (ms * F(R(0x3a0))));
}

void
route_set(Tank* t, const float* p, int initial) {
    unsigned a = p[0] >= .5f, b = p[6] >= .5f, order = p[13] >= .5f;
    unsigned m = (unsigned)p[1], v = (unsigned)p[7], i = lroundf(255 * p[2]);
    if (m > 2 || v > 2 || i > 255) {
        t->fault = 1;
        return;
    }
    tank_levels(t, lroundf(255 * p[8]), p[12]);
    tank_controls(t, v == 1 ? 2 : v == 2 ? 1 : 0, lroundf(255 * p[9]), p[10], p[11]);
    R(0x400) = R(0x3fc) = m == 0 ? 1 : m == 1 ? 0 : 2;
    P(0x3b4, .99f);
    R(0x3b8) = i;
    if (m == 0) {
        R(0x1dc) = R(0x1f0) = i;
    } else if (m == 1) {
        R(0x424) = R(0x438) = i;
    } else {
        R(0x258) = R(0x26c) = R(0x280) = i;
    }
    R(0x3cc) = knobs[i][2 * m];
    R(0x484) = knobs[i][2 * m + 1];
    if (m == 2) {
        R(0x240) = knobs[i][6];
    }
    R(0x3d0) = knobs[(unsigned char)p[3]][7];
    R(0x3c4) = knobs[(unsigned char)p[5]][8];
    // 1f660: r0 = verb bypass, r1 = trem bypass, normal dry path.
    R(0x46c) = R(0xa8) = lroundf(255 * p[8]);
    R(0xc160) = R(0x1c4);
    P(0xc078, a ? (b ? 208.f : 255.f * F(R(0x1c4)) * F(R(0xa4))) : 0.f);
    R(0xc07c) = R(0xc078);
    R(0xc0) = a | (b << 8);
    R(0xd060) = order;
    P(0x468, !b);
    P(0x1b2d8, !a);
    P(0x1b344, !b);
    P(0x248, 1);
    P(0x3a8, 1);
    P(0x450, !order || a);
    P(0x460, order && !a);
    P(0x3b0, order || b);
    P(0x3c0, !order && !b);
    P(0x1b2d0, b);
    if (initial || R(0x3f8) != a) {
        for (int j = 0xce54; j < 0xce74; j += 8) {
            R(j) = 0;
            P(j + 4, 1.2f);
        }
        R(0x1b31c) = !initial;
    }
    R(0x3f8) = a;
    if (initial) {
        R(0x334) = 0;
        R(0x404) = R(0x3f0) = R(0x400);
        R(0x3c8) = R(0x3cc);
        R(0x480) = R(0x484);
        R(0x1b34c) = R(0x1b350);
        R(0xa0) = R(0xa4);
        R(0x244) = R(0x248);
        R(0x464) = R(0x468);
        R(0x1b2d4) = R(0x1b2d8);
        R(0x1b340) = R(0x1b344);
        R(0x44c) = R(0x450);
        R(0x45c) = R(0x460);
        R(0x3ac) = R(0x3b0);
        R(0x3bc) = R(0x3c0);
        R(0x1b2cc) = R(0x1b2d0);
    }
}

void
route_init(Tank* t, const float* p) {
    tank_init(t);
    route_set(t, p, 1);
}

int
route_block(Tank* t, const float* in, float* out, float* aux) {
    memcpy(&R(0xc084), in, 64);
    float wet[2];
    unsigned sp = 0x2001fe00, lr = 0, L, H, budget = 4096;
    int C = 0, fp = 0;
    unsigned r0 = 0, r1 = 0, r2 = 0, r3 = 0, r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0, r10 = 0, r11 = 0, r12 = 0;
    float s0 = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0, s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0,
          s13 = 0, s14 = 0, s15 = 0, s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0, s24 = 0,
          s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
    r0 = 0x2000c084;
    r1 = 0x2000c0d8;
    r2 = 0x2000c164;
    r3 = 16;
#include "chain.inc"
A2f06:
    memcpy(out, &R(0xc0d8), 64);
    memcpy(aux, &R(0xc164), 64);
    return t->fault;
}

void
route_spill(Tank* t, int enabled, int initial) {
    unsigned bypass = R(0xc0) & 0xffff;
    P(0x1b2d0, enabled && (bypass & 0x100));
    P(0x248, enabled || bypass != 0x101);
    if (initial) {
        R(0x244) = R(0x248);
        R(0x1b2cc) = R(0x1b2d0);
    }
}

unsigned
route_dry_code(Tank* t) {
    return ((unsigned)F(R(0xc078))) & 255u;
}

void
route_kill(Tank* t) {
    R(0xa0) = R(0xa4) = 0;
    // Suppress the unity feed-through on reverb bypass, retaining wet returns.
    P(0x1b340, 1);
    P(0x1b344, 1);
    if (!R(0xd060)) {
        R(0x3ac) = R(0x3b0) = 0;
    }
}

float
route_speed(unsigned speed) {
    return F(knobs[speed & 255][7]);
}
