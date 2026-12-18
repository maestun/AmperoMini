/* Exported by Twelve Study tools/export_sky.py */
#ifndef EXT40_H
#define EXT40_H
#include <stdint.h>
#include <string.h>
#include <math.h>
/* Finite normal operands in the range of the resident math kernels.
   Keep the hidden bit and 31 fraction bits, nearest even. */
static inline double ext40(double a) {
    uint64_t u;
    memcpy(&u, &a, 8);
    u += 0xfffff + ((u >> 21) & 1);
    u &= ~UINT64_C(0x1fffff);
    memcpy(&a, &u, 8);
    return a;
}
static inline double mul40(double a, double b) {
    double p = a * b;
    uint64_t u;
    memcpy(&u, &p, 8);
    if ((u & 0x1fffff) == 0x100000) {
        double err = fma(a, b, -p);
        if (err != 0)
            p = nextafter(p, err > 0 ? INFINITY : -INFINITY);
    }
    return ext40(p);
}
#endif
