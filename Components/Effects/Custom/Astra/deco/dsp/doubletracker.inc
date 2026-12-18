// 2401e240. The three depth curves stop at the midpoint. The rates continue
// to accelerate on the upper half of the Wobble control.
static void
double_wobble(Deco* t, unsigned value) {
    unsigned depth = value < 128 ? value : 128;
    M(0x2000e42c) = U(5.f * curve(t, 0x200001c0, depth));
    M(0x2000e43c) = U(10.f * curve(t, 0x200001f4, depth));
    M(0x200001ec) = U(4.f);
    M(0x20000188) = U(120.f * curve(t, 0x200001ac, depth));
    const float unit = F(0x3b808081);
    float primary, secondary = .8f, fast = 4.f;
    if (value < 128) {
        primary = 1.6f * tape_exp((value * unit) * F(0x404e0210));
    } else {
        const float x = (value - 128) * unit;
        primary = 8.f * tape_exp(x * F(0x40bfba14));
        const float scale = tape_exp(x * F(0x40135d8e));
        secondary *= scale;
        fast *= scale;
    }
    const float radians = F(0x3889421f);
    M(0x20000094) = U(primary * radians);
    M(0x2000007c) = U(secondary * radians);
    M(0x20000088) = U(fast * radians);
    M(0x20000260) = U(fmaf(value, 1.f / 128.f, 1.f) * F(0x3727c5ac));
    M(0x20000270) = U(fmaf(value, F(0x3c2e4c41), 1.f) * F(0x3727c5ac));
}

// 2401e3e4. Lag changes the dry exponent. The 255 endpoint explicitly mutes dry.
static void
double_blend(Deco* t, unsigned value) {
    const int enabled = BYTE(0x2000c1f8) != 0;
    M(0x2000c7e4) = value;
    M(0x20000174) = U(enabled ? 1.f : 0.f);
    M(0x2000d788) = U(!enabled || value <= 1 ? 1.f : 0.f);
    float wet = 0.f, dry = 1.f;
    if (enabled) {
        wet = value <= 127 ? tape_pow(value * F(0x3c010204), 1.5f) * F(0x3f34fdf4) : sqrtf(value * F(0x3b808081));
        dry = 0.f;
        if (value != 255) {
            float remaining = fmaf(-(float)value, F(0x3b808081), 1.f);
            dry = tape_pow(remaining, (1.f - F(M(0x2000e41c))) * .5f);
            if (value > 127) {
                dry *= remaining + remaining;
            }
        }
    }
    M(0x20000030) = M(0x20000038) = U(wet);
    M(0x20000044) = M(0x2000004c) = U(dry);
}

// 2401de1c. Invert the descending 21-point Lag table. The original weights
// the previous point, then adds that fraction to the lower index.
static unsigned
lag_position(Deco* t, float delay) {
    uint32_t table = M(0x200000d4);
    for (unsigned i = 1; i <= 20; i++) {
        float current = F(M(table + 4 * i));
        if (current > delay) {
            continue;
        }
        float previous = F(M(table + 4 * (i - 1)));
        float fraction = (delay - current) / (previous - current);
        unsigned index = (unsigned)fmaxf(((i - 1) + fraction) * 12.75f, 0.f);
        return index > 255 ? 255 : 255 - index;
    }
    return 0;
}

// 2401e50c. Shared tail of the three entry points below.
static void
lag_update(Deco* t, unsigned position, float delay) {
    M(0x2000e418) = position;
    M(0x2000e41c) = U(position * F(0x3b808081));
    const float scale = F(0xb889421f);
    float a = curve(t, 0x200002ac, position) * 1000.f;
    float b = curve(t, 0x20000208, position) * 1000.f;
    // These two calls use the double-precision library after a float multiply.
    M(0x200002a4) = U(a);
    M(0x200002a8) = U((float)exp((double)(a * scale)));
    M(0x200001e4) = U(b);
    M(0x200001e8) = U((float)exp((double)(b * scale)));
    M(0x2000e430) = U(curve(t, 0x2000021c, position));
    M(0x20000238) = M(0x20014270) == 3 ? (unsigned)fminf(truncf(delay * F(0x3daaaaab)), 6400.f)
                                       : (unsigned)(delay * .0625f) + 2;
    double_blend(t, M(0x2000c7e4));
    float pole = F(M(0x200000f8));
    float slow = tape_pow(pole, .1f);
    M(0x200000fc) = U(slow);
    float first = fmaf(1.f - pole, delay, pole * F(M(0x200000e4)));
    M(0x200000e4) = U(first);
    M(0x200000dc) = U(fmaf(first, 1.f - slow, slow * F(M(0x200000dc))));
    M(0x200000e8) = U(delay);
}

// 2401e680. The knob and tempo paths use different rounding and smoothing.
static void
lag_knob(Deco* t, unsigned value) {
    if (F(M(0x200000f8)) != 0.f) {
        M(0x200000f8) = 0x3f7fcb92;
    }
    if (value > 255) {
        value = 255;
    }
    float delay = curve(t, 0x200000c4, 255 - value);
    M(0x20000100) = U(delay);
    M(0x2000d714) = (unsigned)fmaxf(fmaf(delay, F(0x3c0bf259), .5f), 0);
    lag_update(t, value, delay);
}

// 2401e708 and 2401e7a4.
static void
lag_time(Deco* t, float delay, unsigned ms) {
    if (F(M(0x200000f8)) != 0.f) {
        M(0x200000f8) = 0x3f7f3b64;
    }
    M(0x2000d714) = ms;
    M(0x20000100) = U(delay);
    lag_update(t, lag_position(t, delay), delay);
}

// 2401e834. Bounce retains the previous wobble settings.
static void
double_type(Deco* t, unsigned mode) {
    if (mode <= 2) {
        M(0x20014270) = mode + 1;
        M(0x20000348) = U(mode == 1 ? -1.f : 1.f);
        M(0x2000005c) = U(mode == 2 ? -1.f : 1.f);
        if (mode != 2) {
            M(0x20000190) = mode ? 0x3d23d70a : 0x3cdd2f1b;
            M(0x200001f0) = U(.125f);
            M(0x20000184) = U(mode ? .3f : .2f);
        }
        M(0x20000034) = mode == 1 ? 0x3f0b851f : U(.7f);
        M(0x20000048) = mode == 1 ? 0x3f4872b0 : U(.7f);
    }
    float delay = fminf(F(M(0x20000100)), F(0x4764a896));
    lag_time(t, delay, (unsigned)fmaxf(roundf(delay * F(0x3c0bf259)), 0.f));
}
