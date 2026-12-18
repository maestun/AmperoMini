/* Exported by Twelve Study tools/export_sky.py */
#pragma once
static inline float fp(U u) { return fl((u & 0x7f800000) ? u : u & 0x80000000); }
static inline U rounded(float x) {
    U u = bits(x);
    return (u & 0x7f800000) ? u : u & 0x80000000;
}
static inline U fix_signed(float f) {
    if (isnan(f))
        return 0;
    if (f >= 2147483648.f)
        return 0x7fffffffu;
    if (f <= -2147483648.f)
        return 0x80000000u;
    return (U)(int32_t)f;
}
