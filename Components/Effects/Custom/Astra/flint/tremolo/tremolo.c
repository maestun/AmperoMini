#include "tremolo.h"
#include <math.h>
#include <string.h>
#pragma STDC FP_CONTRACT OFF
static const uint32_t seed[] = {
#include "../reverb/seed.inc"
};
static const uint32_t knobs[256][9] = {
#include "knobs.inc"
};

static float
F(uint32_t x) {
    float y;
    memcpy(&y, &x, 4);
    return y;
}

static uint32_t
U(float x) {
    uint32_t y;
    memcpy(&y, &x, 4);
    return y;
}

#include "math.inc"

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

#define R(a) t->ram[(a) / 4]
#define M(a) R((a) - 0x20000000u)

void
trem_set(Tremolo* t, int m, unsigned char intensity, unsigned char speed, unsigned char boost) {
    if ((unsigned)m > 2) {
        t->fault = 1;
        return;
    }
    R(0x3b4) = U(.99f);
    R(0x3b8) = intensity;
    R(0x400) = R(0x3fc) = m == 0 ? 1 : m == 1 ? 0 : 2;
    R(0x3cc) = knobs[intensity][m * 2];
    R(0x484) = knobs[intensity][m * 2 + 1];
    if (m == 2) {
        R(0x240) = knobs[intensity][6];
    }
    R(0x3d0) = knobs[speed][7];
    R(0x3c4) = knobs[boost][8];
}

void
trem_init(Tremolo* t, int m, unsigned char intensity, unsigned char speed, unsigned char boost) {
    memset(t, 0, sizeof *t);
    memcpy(t->ram, seed, sizeof seed);
    trem_set(t, m, intensity, speed, boost);
    // Settled envelope, avoiding the power-up transient on a silent AU input.
    R(0x334) = 0;
    for (unsigned a = 0xce54; a < 0xce74; a += 8) {
        R(a + 4) = U(1.2f); // 1f71e..1f736
    }
    R(0x404) = R(0x3f0) = R(0x400);
    R(0x3c8) = R(0x3cc);
    R(0x480) = R(0x484);
}

int
trem_frame(Tremolo* t, float left, float right, float* out) {
    if (!(t->tick++ & 7)) {
        R(0x3c8) = U(fmaf(1 - .99f, F(R(0x3cc)), .99f * F(R(0x3c8))));
        R(0x480) = U(fmaf(1 - .99f, F(R(0x484)), .99f * F(R(0x480))));
    }
    R(0xd1ec) = U(left);
    R(0xd1f0) = U(right);
    unsigned sp = 0x2001fe00, lr = 0, L, H, budget = 4096;
    int C = 0, fp = 0;
    unsigned r0 = 0, r1 = 0, r2 = 0, r3 = 0, r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0, r10 = 0, r11 = 0, r12 = 0;
    float s0 = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0, s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0,
          s13 = 0, s14 = 0, s15 = 0, s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0, s24 = 0,
          s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
    s25 = .99f;
#include "body.inc"
A31aa:
    out[0] = F(R(0x1b30c));
    out[1] = F(R(0x1b310));
    return t->fault;
}
