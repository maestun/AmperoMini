// Standalone Doubletracker only. The Ampero adapter fixes saturation
// bypass at init for the entire instance. Build with -DDECO_TRACKER_96K=0
// for the original eight phases around the transfer table.
#ifndef DECO_TRACKER_96K
#define DECO_TRACKER_96K 1
#endif

#if DECO_TRACKER_96K
static inline void tracker_fir(Deco* t, unsigned history, unsigned input, unsigned output,
                               const float* coeff, unsigned taps) {
    uint32_t* h = t->ram + (history - 0x20000000u) / 4;
    memcpy(h + taps - 1, &M(input), 16 * sizeof(*h));
    uint32_t* dst = &M(output);
    for (unsigned i = 0; i < 16; i += 4) {
        float a = 0, b = 0, c = 0, d = 0;
        for (unsigned k = 0; k < taps; ++k) {
            a += F(h[i + k]) * coeff[k];
            b += F(h[i + k + 1]) * coeff[k];
            c += F(h[i + k + 2]) * coeff[k];
            d += F(h[i + k + 3]) * coeff[k];
        }
        dst[i] = U(a);
        dst[i + 1] = U(b);
        dst[i + 2] = U(c);
        dst[i + 3] = U(d);
    }
    memcpy(h, h + 16, (taps - 1) * sizeof(*h));
}

static void tracker_filter(Deco* t) {
    // Convolve each outer FIR (zero-stuffed by four) with its inner
    // FIR, then keep phase zero. Scale decimation by eight. Reuse
    // the four disjoint 32-word intermediate buffers as histories.
    // In causal order use descriptors (c3d0, c400) and (c3b8, c3e8)
    // from the Deco seed. Reverse each phase after selecting [0::8]
    // because h[0] holds the oldest sample.
    static const float pre[13] = {
        8.859082279e-06f, -3.404145101e-05f, -0.004651573805f, 0.02796736059f,
        -0.1005335624f, 0.2825139343f, 0.8273566626f, -0.01943979352f,
        -0.02301534033f, 0.0122046601f, -0.003144408671f, 0.0001356077449f,
        1.03814909e-07f
    };
    static const float post[17] = {
        1.293938521e-05f, -0.0003975451531f, -0.004410803757f, 0.006662018332f,
        0.03097255765f, -0.05385134277f, -0.05275746315f, 0.3787305029f,
        0.6057441534f, 0.1844360885f, -0.09823199211f, -0.007594354107f,
        0.02750406554f, -0.001838983721f, -0.002675051304f, -5.500291883e-06f,
        2.41636846e-07f
    };
    tracker_fir(t, 0x2000cd78, 0x2000cff8, 0x2000cdf8, pre, 13);
    tracker_fir(t, 0x2000d03c, 0x2000d2bc, 0x2000d0bc, pre, 13);
    tape_transfer(t, 16);
    tracker_fir(t, 0x2000c874, 0x2000d314, 0x2000c32c, post, 17);
    tracker_fir(t, 0x2000c8f4, 0x2000d514, 0x2000c378, post, 17);
}
#endif
