/* Exported by Twelve Study tools/export_sky.py */
#pragma once

static inline U flags(VM *v, U value) {
    v->z = value == 0;
    v->lt = (int32_t)value < 0;
    return value;
}
static inline U shift_word(U value, int32_t n) {
    return n >= 32 || n <= -32 ? 0 : n < 0 ? value >> -n : value << n;
}
static inline void bank_start(VM *v, U a, U b, U c) {
    v->reg[4] = a;
    v->reg[8] = b;
    v->reg[12] = c;
    v->reg[22] = SP;
    v->reg[23] = SP - 2;
}
/* Each SHARC operation rounds separately and flushes subnormal values. */
static inline U add32(U a, U b) { return rounded(fp(a) + fp(b)); }
static inline U sub32(U a, U b) { return rounded(fp(a) - fp(b)); }
static inline U mul32(U a, U b) { return rounded(fp(a) * fp(b)); }
static inline U next_word(VM *v, U index) {
    U address = v->reg[index];
    v->reg[index] += v->reg[38];
    return *bank_mem(v, address);
}
