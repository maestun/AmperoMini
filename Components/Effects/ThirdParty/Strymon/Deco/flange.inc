// Auto-Flange. Names identify live words shared with the lag and wobble controls.
enum {
    FL_REQUEST = 0x2000c700,
    FL_ACTIVE = 0x2000e29c,
    FL_ARMED = 0x2000e2a0,
    FL_SWEEP = 0x2000e420,
    FL_RELEASE = 0x2000c70c,
    FL_FADE = 0x2000c828,
    FL_RETURN = 0x2000c7e0,
    FL_DELAY = 0x20000100,
    FL_SAVED_DELAY = 0x200000e8,
    FL_WET = 0x20000038,
    FL_DRY = 0x2000004c,
    FL_SIGN = 0x2000005c,
    FL_WET_COPY = 0x2000003c,
    FL_MIX_POLE = 0x20000050,
    FL_LAG_POLE = 0x200000f8
};

// The M7 saves five modulation words and one rate separately. The early
// cancellation path does not restore that sixth word.
static const uint32_t modulation[] = {0x2000e42c, 0x2000e43c, 0x20000188, 0x20000260, 0x20000270};
static const uint32_t saved_modulation[] = {0x2000e428, 0x2000e438, 0x2000e424, 0x20000258, 0x20000268};

static void
flange_begin(Deco* t) {
    M(FL_ACTIVE) = 1;
    M(0x20000030) = M(FL_WET);
    M(0x20000044) = M(FL_DRY);
    M(0x20000058) = M(FL_SIGN);
    M(FL_SAVED_DELAY) = M(FL_DELAY);
    for (int i = 0; i < 5; i++) {
        M(saved_modulation[i]) = M(modulation[i]);
    }
    M(0x200000a0) = M(0x20000094);
    M(FL_WET) = M(FL_WET_COPY) = M(0x20000118) = 0;
    M(FL_DRY) = U(1.f);
    M(FL_MIX_POLE) = 0x3f7fbe77;
}

static void
flange_restore_mix(Deco* t) {
    M(FL_SIGN) = M(0x20000058);
    M(FL_WET) = M(0x20000030);
    M(FL_DRY) = M(0x20000044);
    M(FL_RELEASE) = M(FL_ACTIVE) = 0;
}

// 217e..2328 and 35a4..3664. Fade, approach the start, then sweep to the end.
static void
flange_hold(Deco* t, float wet) {
    if (!M(FL_ACTIVE)) {
        flange_begin(t);
    }
    const float start = F(M(0x200000f0)), end = F(M(0x200000f4));
    const float delay = F(M(0x200000dc));
    if (wet < .01f) {
        M(FL_LAG_POLE) = M(0x200000fc) = U(.95f);
        M(FL_ARMED) = 1;
        for (int i = 0; i < 5; i++) {
            M(modulation[i]) = 0;
        }
        M(FL_DELAY) = U(start);
    }
    if (start + 5.f > delay && delay > start - 5.f && M(FL_ARMED) == 1) {
        M(0x2000d78c) = M(FL_SIGN) = U(1.f);
        M(FL_ARMED) = 0;
        M(FL_SWEEP) = 1;
        M(0x200002a0) = M(FL_LAG_POLE) = M(0x2000029c);
        M(0x20000094) = 0x39d1b717;
        M(FL_MIX_POLE) = U(.99f);
        M(0x20000194) = 0x3f7fd8ae;
        M(FL_WET) = M(FL_WET_COPY) = M(0x20000034);
        M(FL_DRY) = M(0x20000048);
        M(FL_DELAY) = U(end);
    }
    if (delay < end * 1.1f && M(FL_SWEEP) == 1) {
        M(FL_DELAY) = M(0x200000ec);
        M(FL_SWEEP) = 0;
        M(modulation[0]) = M(0x20000190);
        M(modulation[1]) = M(0x200001f0);
        M(modulation[2]) = M(0x20000184);
        M(modulation[3]) = M(0x2000025c);
        M(modulation[4]) = M(0x2000026c);
    }
    if (M(FL_RELEASE) == 1) {
        M(0x20000118) = U(1.f);
        flange_restore_mix(t);
        M(FL_DELAY) = M(FL_SAVED_DELAY);
        for (int i = 0; i < 5; i++) {
            M(modulation[i]) = M(saved_modulation[i]);
        }
    }
}

// 2420..24d2 and 34ec..35a0. Switch the delay target only below the
// release threshold, then wait for the smoothed delay to catch up.
static void
flange_release(Deco* t, float pole) {
    if (!M(FL_RELEASE)) {
        M(FL_RELEASE) = M(FL_FADE) = 1;
        M(FL_WET) = M(FL_WET_COPY) = 0;
        M(FL_DRY) = U(1.f);
        M(FL_MIX_POLE) = 0x3f7fdf3b;
    }
    if (F(M(0x2000002c)) < .1f && M(FL_FADE) == 1) {
        M(0x20000118) = U(1.f);
        M(FL_FADE) = 0;
        M(FL_RETURN) = 1;
        M(0x200002a0) = 0x3f7fe5c9;
        M(FL_DELAY) = M(FL_SAVED_DELAY);
        M(FL_LAG_POLE) = 0x3f7fd8ae;
        M(0x20000194) = U(pole);
        for (int i = 0; i < 5; i++) {
            M(modulation[i]) = M(saved_modulation[i]);
        }
        M(0x20000094) = M(0x200000a0);
    }
    if (fabsf(F(M(0x200000dc)) - F(M(FL_SAVED_DELAY))) < 30.f && M(FL_RETURN) == 1) {
        flange_restore_mix(t);
        M(FL_RETURN) = M(0x2000d78c) = 0;
        M(FL_WET_COPY) = M(FL_WET);
        M(FL_LAG_POLE) = 0x3f7fcb92;
        M(FL_MIX_POLE) = 0x3f7df3b6;
        M(0x200000fc) = 0x3f7ffac2;
    }
}

static void
flange_tick(Deco* t, float wet, float pole) {
    if (M(FL_REQUEST) == 1) {
        flange_hold(t, wet);
    } else if (!M(FL_REQUEST) && M(FL_ACTIVE) == 1) {
        flange_release(t, pole);
    }
}
