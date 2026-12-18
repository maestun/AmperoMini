#include "math.inc"

static float
scaled(double k, double x, int j) {
    uint64_t bits;
    memcpy(&bits, &k, 8);
    uint64_t scale;
    memcpy(&scale, ex + (bits & 31), 8);
    scale += bits << 47;
    double a;
    memcpy(&a, &scale, 8);
    return a * fma(fma(ex[j], x, ex[j + 1]), x * x, fma(ex[j + 2], x, 1));
}

static float
tape_exp(float x) {
    if (fabsf(x) > 85) {
        return expf(x);
    }
    double k = fma(ex[37], x, ex[36]);
    return scaled(k, fma(ex[37], x, -(k - ex[36])), 38);
}

static float
tape_pow(float x, float y) {
    if (!(x > 0) || x < 0x1p-126f) {
        return powf(x, y);
    }
    uint32_t v = U(x) - 0x3f330000u;
    unsigned j = (v >> 19 & 15) * 2;
    double r = fma(lg[j], F(U(x) - (v & 0xff800000)), -1);
    double z = r * r;
    double p = fma(r, lg[36], ((int32_t)v >> 23) + lg[j + 1]);
    p = fma(z, fma(r, lg[34], lg[35]), p);
    p = fma(fma(r, lg[32], lg[33]), z * z, p) * y;
    if (fabs(p) > 126) {
        return powf(x, y);
    }
    double k = p + ex[32];
    return scaled(k, p - (k - ex[32]), 33);
}
