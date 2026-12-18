// Deco 1705_0134. Preserve binary32 constants and the firmware's operation order.
// 1e218 stores the panel value, 1e1cc computes the gain.
static void
tape_volume(Deco* t, unsigned value) {
    M(0x200142b0) = value;
    M(0x200142ac) = value;
    float normalized = value * F(0x3b808081);
    float taper = tape_pow(normalized, 1.8f);
    M(0x20000250) = U(fmaf(taper, .95f, .05f));
}

// 1e100. The two tone filters read separate curves in reverse knob order.
static void
tape_tone(Deco* t, unsigned value) {
    unsigned index = 255 - value;
    const float scale = F(0xb889421f);
    M(0x20000320) = U(tape_exp(curve(t, 0x2000034c, index) * scale));
    M(0x20000318) = U(tape_exp(curve(t, 0x20000280, index) * scale));
}

// 1e0b8 and 1e17c. Each outer exponential converts a rate into a pole.
static void
tape_low_trim(Deco* t, unsigned value) {
    float normalized = value * F(0x3b808081);
    float rate = tape_exp(sqrtf(normalized) * F(0x40135d8e));
    M(0x20000154) = U(tape_exp(rate * F(0xba80adfd)));
}

static void
flange_time(Deco* t, unsigned value) {
    float rate = tape_exp(value * F(0xbc059b2e));
    M(0x2000029c) = U(tape_exp(rate * F(0xb9b60b61)));
}
