static uint32_t
fnb7c(Deco* t, uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3, float* ret) {
    uint32_t sp = 0x2001fe00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0, r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0,
             r9 = 0;
    int C = 0, fc = 0;
    double d0 = 0, d6 = 0, d7 = 0;
    float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0, s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0,
          s13 = 0, s14 = 0, s15 = 0, s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0, s24 = 0,
          s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
    r6 = 0x2000e498;
    sl = r0;
    r4 = r2;
    r3 = M(r6 + 0);
    r3 = r3 + (1);
    C = (int32_t)r3;
    L = r3;
    H = 3;
    C = (int32_t)(L - H);
    sp = sp - (92);
    M(r6 + 0) = r3;
    M(sp + 84) = r1;
    if (C <= 0) {
        goto Abc0;
    }
    r3 = 0x2000e49c;
    r0 = M(r3 + 0);
    r3 = 0x2000e4a0;
    r3 = M(r3 + 0);
    L = r0;
    H = r3;
    C = (int32_t)(L - H);
    if (L < H) {
        goto A3666;
    }
    if (L > H) {
        goto A36a2;
    }
Abaa:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xbaa;
        }
        goto done;
    }
    r3 = 0x200142b0;
    r2 = 0x200142ac;
    r1 = M(r3 + 0);
    r3 = M(r2 + 0);
    L = r3;
    H = r1;
    C = (int32_t)(L - H);
    if (C < 0) {
        goto A3670;
    }
    if (C > 0) {
        goto A36a6;
    }
Abbc:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xbbc;
        }
        goto done;
    }
    r3 = 0;
    C = (int32_t)r3;
    M(r6 + 0) = r3;
Abc0:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xbc0;
        }
        goto done;
    }
    r3 = r4 >> (1);
    C = (int32_t)r3;
    M(sp + 52) = r3;
    if (C == 0) {
        goto A2648;
    }
    r3 = 0x20000028;
    r4 = 0;
    C = (int32_t)r4;
    s16 = F(0x3f800000);
    sl = sl + (8);
    s25 = F(M(r3));
    r3 = 0x2000016c;
    s19 = F(0x3f7fbe77);
    s24 = F(M(r3));
    r3 = 0x20000040;
    s22 = F(0x3a83126f);
    s26 = F(M(r3));
    r3 = 0x2000013c;
    s20 = F(0x3f7fe910);
    s23 = F(M(r3));
    r3 = 0x2000010c;
    s21 = F(0x39b78000);
    s18 = F(M(r3));
    r3 = 0x200000e4;
    fp = 0x20014274;
    s30 = F(M(r3));
    r3 = 0x200002e0;
    r8 = 0x20000294;
    s17 = F(M(r3));
    r3 = 0x2000cff8;
    M(sp + 40) = r3;
    r3 = 0x2000d2bc;
    M(sp + 44) = r3;
    r3 = 15;
    C = (int32_t)r3;
    M(sp + 16) = r3;
    r3 = 7;
    C = (int32_t)r3;
    M(sp + 8) = r3;
    M(sp + 8 + 4) = r4;
    r3 = 0x2001427c;
    M(sp + 4) = r3;
    r3 = 0x2000023c;
    M(sp + 56) = r3;
    r3 = 0x200002d8;
    M(sp + 68) = r3;
    r3 = 0x20000144;
    M(sp + 60) = r3;
    r3 = 0x20000060;
    M(sp + 64) = r3;
    r3 = 0x2001428c;
    M(sp + 20) = r3;
    r3 = 0x200142d8;
    M(sp + 24) = r3;
    r3 = 0x2000d748;
    M(sp + 28) = r3;
    r3 = 0x2000d790;
    M(sp + 32) = r3;
    r3 = 0x2000d7f4;
    M(sp + 36) = r3;
    goto A1666;
Accc:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xccc;
        }
        goto done;
    }
    r3 = 0x2000c315;
    r2 = BYTE(r3 + 0);
Acd0:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xcd0;
        }
        goto done;
    }
    r3 = 0x2000e40c;
    s8 = F(M(r3));
    s9 = F(M(r3 + 4));
    r3 = 0x2000e4a4;
    r3 = BYTE(r3 + 0);
    if (r3 == 0) {
        goto Acf2;
    }
    r3 = 0x2000c1f8;
    r3 = BYTE(r3 + 0);
    if (r3 == 0) {
        goto Acf2;
    }
    s12 = s8 + s9;
    s14 = F(0x3f000000);
    s9 = s12 * s14;
Acf2:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xcf2;
        }
        goto done;
    }
    r3 = 0x200000fc;
    r0 = 0x200000dc;
    s14 = F(M(r3));
    r3 = 0x200142d4;
    s13 = s16 - s14;
    s11 = F(M(r3));
    s14 = s14 * s6;
    s11 = s24 * s11;
    s14 = fmaf(s13, s30, s14);
    s11 = fmaf(s7, s15, s11);
    M(r0) = U(s14);
    M(r3) = U(s11);
    L = r1;
    H = 0;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto A1bfc;
    }
    s7 = F(0x3f000000);
    s13 = s8 * s8;
    s12 = s9 * s9;
    s15 = F(0x3fc00000);
    s13 = s13 * s7;
    s12 = s12 * s7;
    s13 = s15 - s13;
    s12 = s15 - s12;
    s13 = s13 * s8;
    s12 = s12 * s9;
    s13 = s13 * s17;
    s12 = s12 * s17;
Ad52:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xd52;
        }
        goto done;
    }
    r3 = 0x20000104;
    s9 = F(0x3f000000);
    r0 = 0x20000108;
    s15 = F(M(r3));
    s4 = F(M(r0));
    r0 = 0x2000e468;
    s15 = s15 * s19;
    s5 = F(M(r0));
    r0 = 0x2000e46c;
    s15 = fmaf(s4, s22, s15);
    s6 = F(M(r0));
    r7 = r0;
    r0 = 0x2000e478;
    M(r7) = U(s12);
    s7 = F(M(r0));
    r6 = r0;
    r0 = 0x2000e47c;
    s12 = fmaf(-s15, s6, s12);
    s7 = s7 * s9;
    M(r3) = U(s15);
    s8 = F(M(r0));
    r5 = r0;
    r0 = 0x2000e468;
    s8 = s8 * s9;
    M(r0) = U(s13);
    s13 = fmaf(-s15, s5, s13);
    s8 = fmaf(s12, s23, s8);
    s7 = fmaf(s13, s23, s7);
    M(r5) = U(s8);
    M(r6) = U(s7);
    if (r1 == 0) {
        goto Adc4;
    }
    s13 = F(0x3e99999a);
    s7 = s7 * s13;
    s8 = s8 * s13;
Adc4:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xdc4;
        }
        goto done;
    }
    r3 = 0x200000d8;
    r0 = 0x2000d738;
    s6 = F(M(r3));
    r3 = 0x2000d740;
    s4 = F(M(r0));
    s13 = F(M(r3));
    r7 = 0x2000d744;
    s13 = fmaf(s6, s4, -s13);
    r5 = 0x20000324;
    s12 = F(M(r7));
    r7 = 0x2000d73c;
    s9 = F(M(r5));
    s5 = F(M(r7));
    r6 = r7;
    r7 = 0x2000d744;
    s13 = s13 + s7;
    M(r3) = U(s7);
    s12 = fmaf(s6, s5, -s12);
    M(r7) = U(s8);
    s6 = fabsf(s13);
    M(r0) = U(s13);
    fc = (s6 > s9) - (s6 < s9);
    s12 = s12 + s8;
    C = fc;
    L = C + 1;
    H = 1;
    M(r6) = U(s12);
    if (C <= 0) {
        goto A1c38;
    }
    r3 = 0x200142a0;
    s5 = F(M(r3));
    r3 = 0x2000032c;
    s9 = F(M(r3));
    s13 = s16 - s9;
    s9 = s9 * s5;
    s9 = fmaf(s6, s13, s9);
Ae34:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xe34;
        }
        goto done;
    }
    r3 = 0x20000334;
    s12 = fabsf(s12);
    r0 = 0x20000330;
    s13 = F(M(r3));
    r3 = 0x2000033c;
    s5 = s16 - s13;
    s6 = F(M(r0));
    s4 = F(M(r3));
    r0 = 0x200142a0;
    fc = (s12 > s6) - (s12 < s6);
    s13 = s13 * s4;
    M(r0) = U(s9);
    r0 = 0x20000324;
    C = fc;
    L = C + 1;
    H = 1;
    s13 = fmaf(s5, s7, s13);
    M(r0) = U(s9);
    r0 = M(sp + 4);
    M(r0) = U(s12);
    M(r3) = U(s13);
    r3 = 0x200142a4;
    if (C <= 0) {
        goto A1bea;
    }
    s6 = F(M(r3));
    r3 = 0x2000032c;
    s7 = F(M(r3));
    s9 = s16 - s7;
    s7 = s7 * s6;
    s7 = fmaf(s12, s9, s7);
Ae90:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xe90;
        }
        goto done;
    }
    r3 = 0x20000338;
    r0 = 0x200142a4;
    s9 = F(M(r3));
    r3 = 0x20000340;
    s12 = s16 - s9;
    M(r0) = U(s7);
    s6 = F(M(r3));
    r0 = 0x20000330;
    s9 = s9 * s6;
    M(r0) = U(s7);
    s9 = fmaf(s12, s8, s9);
    M(r3) = U(s9);
    L = r1;
    H = 0;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto Af54;
    }
    r0 = 0x20000004;
    ip = 0x2000015c;
    s3 = F(M(r0));
    s8 = F(M(ip));
    r3 = 0x200001dc;
    s12 = s16 - s8;
    s5 = F(0x3f7e540d);
    s8 = s8 * s3;
    s6 = F(M(r3));
    r3 = 0x20000008;
    s7 = F(M(r8));
    s8 = fmaf(s13, s12, s8);
    s4 = F(M(r3));
    M(r0) = U(s8);
    s13 = s13 - s8;
    r0 = 0x20000164;
    s12 = F(M(r0));
    s8 = s16 - s12;
    s12 = s12 * s4;
    s12 = fmaf(s9, s8, s12);
    M(r3) = U(s12);
    s9 = s9 - s12;
    r3 = 0x2000e460;
    s12 = F(M(r3));
    M(r3) = U(s13);
    s13 = fmaf(-s12, s5, s13);
    r3 = 0x2000e464;
    s12 = s9;
    s8 = s13;
    s13 = F(M(r3));
    M(r3) = U(s9);
    r3 = 0x2000e470;
    s12 = fmaf(-s13, s5, s12);
    s13 = F(M(r3));
    s13 = s7 * s13;
    s13 = fmaf(s8, s6, s13);
    M(r3) = U(s13);
    r3 = 0x2000e474;
    s9 = F(M(r3));
    s9 = s7 * s9;
    s9 = fmaf(s6, s12, s9);
    M(r3) = U(s9);
Af54:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xf54;
        }
        goto done;
    }
    r3 = 0x200000a4;
    s8 = fabsf(s13);
    s7 = fabsf(s9);
    r0 = 0x20014280;
    s12 = F(M(r3));
    s12 = s12 * s20;
    M(r0) = U(s7);
    s12 = fmaf(s8, s21, s12);
    s12 = fmax(s12, s10);
    fc = (s12 > 0.0) - (s12 < 0.0);
    M(r3) = U(s12);
    r3 = 0x200000b0;
    C = fc;
    L = C + 1;
    H = 1;
    if (C >= 0) {
        s6 = sqrtf(s12);
    }
    if (C < 0) {
        s6 = F(0x0);
    }
    s12 = F(M(r3));
    s8 = s13 / s6;
    s13 = s12 * s20;
    s13 = fmaf(s7, s21, s13);
    s13 = fmax(s13, s10);
    fc = (s13 > 0.0) - (s13 < 0.0);
    M(r3) = U(s13);
    r3 = M(sp + 4);
    C = fc;
    L = C + 1;
    H = 1;
    if (C >= 0) {
        s12 = sqrtf(s13);
    }
    if (C < 0) {
        s12 = F(0x0);
    }
    s5 = s9 / s12;
    M(r3) = U(s12);
    L = r2;
    H = 0;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A1bdc;
    }
    r3 = 0x20000154;
    s13 = F(0x399d4952);
    s9 = F(M(r3));
    r3 = 1065353216;
    s13 = s9 * s13;
Afd8:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0xfd8;
        }
        goto done;
    }
    r2 = M(sp + 20);
    s7 = F(0x3f7fec57);
    M(r2 + 0) = r3;
    r3 = 0x20000150;
    r0 = 0x20000010;
    s6 = F(M(r3));
    s12 = F(M(r0));
    s13 = fmaf(s6, s7, s13);
    r2 = 0x2000000c;
    r5 = 0x20000158;
    s10 = F(M(r2));
    M(r5) = U(s9);
    s12 = s13 * s12;
    M(r3) = U(s13);
    s9 = s16 - s13;
    s10 = s13 * s10;
    s13 = s12;
    s10 = fmaf(s8, s9, s10);
    s13 = fmaf(s5, s9, s13);
    s6 = s8 - s10;
    M(r2) = U(s10);
    s5 = s5 - s13;
    M(r0) = U(s13);
    goto A10f0;
A10f0:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x10f0;
        }
        goto done;
    }
    if (r1 == 0) {
        goto A1162;
    }
    r2 = 0x2000c430;
    r1 = 0x20000064;
    s12 = F(M(r2));
    s8 = F(M(r2 + 4));
    s7 = F(M(r1));
    s4 = F(M(r1 + 4));
    s8 = fmaf(s7, s12, s8);
    r3 = 0x2000c438;
    s3 = F(M(r1 + 8));
    s13 = F(M(r3));
    s10 = F(M(r3 + 4));
    s9 = s8;
    M(r2 + 4) = U(s8);
    s9 = fmaf(s12, s4, s9);
    s9 = fmaf(s6, s4, -s9);
    s12 = fmaf(s7, s9, s12);
    s6 = s9 * s3;
    M(r2) = U(s12);
    r2 = 0x20000070;
    s9 = F(M(r2));
    s8 = F(M(r2 + 4));
    s10 = fmaf(s9, s13, s10);
    s7 = F(M(r2 + 8));
    s12 = s10;
    M(r3 + 4) = U(s10);
    s12 = fmaf(s13, s8, s12);
    s12 = fmaf(s5, s8, -s12);
    s13 = fmaf(s9, s12, s13);
    s5 = s12 * s7;
    M(r3) = U(s13);
A1162:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1162;
        }
        goto done;
    }
    r3 = 0x2000e2ec;
    sl = sl + (8);
    r2 = 0x2000c5e4;
    s2 = F(M(r3));
    s28 = F(M(r2));
    r1 = 0x2000e35c;
    s4 = s2 - s28;
    r6 = 0x2000c64c;
    s7 = F(0x3f6d7732);
    s12 = F(M(r1));
    r0 = 0x2000e2b8;
    s3 = F(M(r6));
    s12 = fmaf(s4, s7, s12);
    r7 = 0x2000c508;
    r6 = 0x2000e328;
    s3 = s6 - s3;
    s10 = F(M(r0));
    s1 = F(M(r6));
    s13 = F(M(r7));
    M(r3) = U(s10);
    s4 = s1;
    r3 = 0x2000e2bc;
    s13 = s10 - s13;
    s8 = F(0x3ee0c49c);
    s10 = F(0x3f000000);
    s9 = F(0x3dcbfb16);
    s0 = F(M(r3));
    s4 = fmaf(s13, s8, s4);
    r3 = 0x2000e32c;
    s12 = fmaf(s3, s9, s12);
    M(r1) = U(s1);
    s31 = F(M(r3));
    r3 = 0x2000c50c;
    M(r0) = U(s6);
    s3 = s31;
    s13 = F(M(r3));
    r0 = 0x2000c5e8;
    s6 = s4 + s12;
    r1 = 0x2000e2f0;
    s13 = s0 - s13;
    s1 = F(M(r0));
    s27 = F(M(r1));
    s6 = s6 * s10;
    r1 = 0x2000e360;
    s3 = fmaf(s13, s8, s3);
    s29 = s27 - s1;
    M(r6) = U(s2);
    s13 = F(M(r1));
    r6 = 0x2000c650;
    s13 = fmaf(s29, s7, s13);
    r3 = M(sp + 12);
    s2 = F(M(r6));
    M(r1) = U(s31);
    r3 = r3 + (1);
    C = (int32_t)r3;
    r1 = 0x2000c4d4;
    s2 = s6 - s2;
    r5 = 0x2000c4ac;
    M(sp + 12) = r3;
    r3 = M(r1 + 0);
    s13 = fmaf(s2, s9, s13);
    M(r5) = U(s4);
    M(r7 + 0) = r3;
    r5 = 0x2000c588;
    r7 = 0x2000c618;
    M(r5) = U(s12);
    r3 = M(r7 + 0);
    r5 = 0x2000c4b0;
    M(r7) = U(s28);
    r6 = 0x2000c64c;
    r7 = 0x2000c5b0;
    M(r5) = U(s3);
    M(r1) = U(s4);
    M(r6 + 0) = r3;
    r5 = 0x2000c58c;
    r3 = M(r7 + 0);
    r1 = 0x2000e32c;
    M(r5) = U(s13);
    M(r2 + 0) = r3;
    M(r1) = U(s27);
    r1 = 0x2000e2f0;
    M(r7) = U(s12);
    s12 = s3 + s13;
    M(r1) = U(s0);
    r7 = 0x2000e2f4;
    r1 = 0x2000c510;
    s12 = s12 * s10;
    s27 = F(M(r7));
    s29 = F(M(r1));
    r2 = 0x2000c5ec;
    r1 = 0x2000e330;
    r6 = 0x2000e2c0;
    s28 = F(M(r1));
    s2 = F(M(r2));
    M(r1) = U(s27);
    r2 = 0x2000e2bc;
    s0 = s27 - s2;
    r1 = 0x2000c4d8;
    s4 = F(M(r6));
    r3 = M(r1 + 0);
    M(r2) = U(s6);
    s29 = s4 - s29;
    r2 = 0x2000c50c;
    s6 = s28;
    M(r7) = U(s4);
    r7 = 0x2000e364;
    M(r2 + 0) = r3;
    s6 = fmaf(s29, s8, s6);
    r2 = 0x2000c61c;
    s4 = F(M(r7));
    M(r6) = U(s12);
    r3 = M(r2 + 0);
    s4 = fmaf(s0, s7, s4);
    M(r7) = U(s28);
    r6 = 0x2000c650;
    r7 = 0x2000c654;
    M(r6 + 0) = r3;
    s0 = F(M(r7));
    r6 = 0x2000c5b4;
    s12 = s12 - s0;
    M(r1) = U(s3);
    r3 = M(r6 + 0);
    r1 = 0x2000c510;
    M(r0 + 0) = r3;
    s4 = fmaf(s12, s9, s4);
    r0 = 0x2000c4dc;
    r5 = 0x2000c4b4;
    r3 = M(r0 + 0);
    M(r5) = U(s6);
    M(r1 + 0) = r3;
    r1 = 0x2000c620;
    s0 = s4;
    r5 = 0x2000c590;
    r3 = M(r1 + 0);
    M(r1) = U(s2);
    r1 = 0x2000c5b8;
    M(r5) = U(s4);
    s4 = s6 + s4;
    M(r2) = U(s1);
    M(r6) = U(s13);
    M(r0) = U(s6);
    s4 = s4 * s10;
    r2 = 0x2000c5ec;
    M(r7 + 0) = r3;
    r3 = M(r1 + 0);
    M(r1) = U(s0);
    M(r2 + 0) = r3;
    r1 = 0x2000c5d8;
    r2 = 0x2000e2e0;
    s28 = F(M(r1));
    s0 = F(M(r2));
    r6 = 0x2000e2ac;
    r7 = 0x2000c4fc;
    s1 = s0 - s28;
    r0 = 0x2000e350;
    r3 = 0x2000c640;
    r5 = 0x2000cd74;
    s3 = F(M(r6));
    s2 = F(M(r7));
    s13 = F(M(r3));
    M(r5) = U(s4);
    s2 = s3 - s2;
    s12 = F(M(r0));
    s13 = s5 - s13;
    r3 = 0x2000e31c;
    r5 = 0x2000e2b0;
    s12 = fmaf(s1, s7, s12);
    s6 = F(M(r3));
    s1 = F(M(r5));
    r5 = 0x2000c5dc;
    M(r3) = U(s0);
    M(r0) = U(s6);
    s6 = fmaf(s2, s8, s6);
    r3 = 0x2000c500;
    s12 = fmaf(s13, s9, s12);
    s2 = F(M(r5));
    r5 = 0x2000e320;
    s29 = F(M(r3));
    s27 = F(M(r5));
    M(r2) = U(s3);
    s29 = s1 - s29;
    s3 = s27;
    M(r6) = U(s5);
    r6 = 0x2000c4a0;
    s5 = s6 + s12;
    r0 = 0x2000e2e4;
    s3 = fmaf(s29, s8, s3);
    M(r6) = U(s6);
    r6 = 0x2000c57c;
    s5 = s5 * s10;
    s0 = F(M(r0));
    M(r6) = U(s12);
    r6 = 0x2000c4a4;
    s29 = s0 - s2;
    r2 = 0x2000c644;
    M(r6) = U(s3);
    r6 = 0x2000e354;
    r3 = 0x2000c580;
    s13 = F(M(r6));
    s13 = fmaf(s29, s7, s13);
    s29 = F(M(r2));
    r2 = 0x2000c4c8;
    s29 = s5 - s29;
    s13 = fmaf(s29, s9, s13);
    M(r3) = U(s13);
    r3 = M(r2 + 0);
    M(r2) = U(s6);
    M(r7 + 0) = r3;
    r7 = 0x2000c60c;
    r2 = 0x2000c640;
    r3 = M(r7 + 0);
    M(r7) = U(s28);
    s28 = s3 + s13;
    r7 = 0x2000c5a4;
    M(r2 + 0) = r3;
    r3 = M(r7 + 0);
    M(r7) = U(s12);
    M(r6) = U(s27);
    r7 = 0x2000c5e0;
    r6 = 0x2000e2e8;
    s6 = F(M(r7));
    s27 = F(M(r6));
    M(r1 + 0) = r3;
    goto A1528;
A1528:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1528;
        }
        goto done;
    }
    r1 = 0x2000e358;
    M(r5) = U(s0);
    s0 = s27 - s6;
    s12 = F(M(r1));
    M(r0) = U(s1);
    r3 = 0x2000e2b4;
    s12 = fmaf(s0, s7, s12);
    r0 = 0x2000c504;
    s7 = s28 * s10;
    r2 = 0x2000e324;
    r5 = 0x2000e2b0;
    s28 = F(M(r2));
    s0 = F(M(r3));
    M(r5) = U(s5);
    s5 = F(M(r0));
    r5 = 0x2000c648;
    M(r2) = U(s27);
    s27 = s0 - s5;
    s5 = s28;
    s1 = F(M(r5));
    M(r1) = U(s28);
    r1 = 0x2000c4a8;
    s5 = fmaf(s27, s8, s5);
    r2 = 0x2000c500;
    s8 = s7 - s1;
    M(r3) = U(s7);
    r5 = 0x2000c5dc;
    M(r6) = U(s0);
    s12 = fmaf(s8, s9, s12);
    M(r1) = U(s5);
    r1 = 0x2000c584;
    s1 = s12;
    s12 = s5 + s12;
    M(r1) = U(s1);
    r1 = 0x2000c4cc;
    s10 = s12 * s10;
    r3 = M(r1 + 0);
    M(r1) = U(s3);
    r1 = 0x2000c610;
    M(r2 + 0) = r3;
    r3 = M(r1 + 0);
    r2 = 0x2000c644;
    M(r1) = U(s2);
    M(r2 + 0) = r3;
    r2 = 0x2000c5a8;
    r3 = M(r2 + 0);
    M(r2) = U(s13);
    r2 = 0x2000c4d0;
    M(r5 + 0) = r3;
    r3 = M(r2 + 0);
    M(r2) = U(s5);
    r2 = 0x2000c614;
    M(r0 + 0) = r3;
    r5 = 0x2000c648;
    r3 = M(r2 + 0);
    M(r2) = U(s6);
    r2 = 0x2000c5ac;
    M(r5 + 0) = r3;
    r3 = M(r2 + 0);
    M(r2) = U(s1);
    r2 = 0x2000d038;
    M(r7 + 0) = r3;
    M(r2) = U(s10);
    r2 = M(sp + 40);
    r0 = 0x2000c760;
    M(r2) = U(s4);
    r2 += 4;
    M(sp + 40) = r2;
    r2 = M(sp + 44);
    M(r2) = U(s10);
    r2 += 4;
    M(sp + 44) = r2;
    r2 = 0x2000c70c;
    r2 = M(r2 + 0);
    s13 = F(r2);
    M(sp + 48) = r2;
    r2 = M(sp + 24);
    s13 = (float)U(s13);
    r3 = r2 + (r4);
    C = (int32_t)r3;
    r2 = M(sp + 28);
    M(r3) = U(s11);
    r3 = r2 + (r4);
    C = (int32_t)r3;
    r2 = 0x2000c710;
    M(r3) = U(s14);
    r3 = r2 + (r4);
    C = (int32_t)r3;
    r2 = 0x2000c7e8;
    r1 = r2 + (r4);
    C = (int32_t)r1;
    r2 = 0x2000d844;
    M(r3) = U(s13);
    r3 = r2 + (r4);
    C = (int32_t)r3;
    r2 = 0x2000d888;
    M(r3) = U(s18);
    r3 = r0 + (r4);
    C = (int32_t)r3;
    r0 = 0x2000c7a0;
    r2 = r2 + (r4);
    M(r3) = U(s25);
    r3 = r0 + (r4);
    C = (int32_t)r3;
    r0 = M(sp + 32);
    M(r3) = U(s26);
    r3 = r0 + (r4);
    C = (int32_t)r3;
    r0 = M(sp + 36);
    r0 = r0 + (r4);
    r4 = r4 + (4);
    C = (int32_t)r4;
    M(r0) = U(s15);
    r0 = 0x2000005c;
    r0 = M(r0 + 0);
    M(r1 + 0) = r0;
    r1 = 0x20000118;
    r1 = M(r1 + 0);
    M(r2 + 0) = r1;
    r2 = 0x2000d78c;
    r2 = M(r2 + 0);
    M(r3 + 0) = r2;
    r3 = M(sp + 12);
    r2 = M(sp + 52);
    L = r3;
    H = r2;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A2660;
    }
A1666:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1666;
        }
        goto done;
    }
    s31 = F(M(sl + -8));
    r3 = 0x2000e40c;
    M(fp) = U(s31);
    s28 = F(M(sl + -4));
    M(r3) = U(s31);
    M(r3 + 4) = U(s28);
    r3 = 0x200142a8;
    M(fp + 4) = U(s28);
    r3 = M(r3 + 0);
    L = r3;
    H = 2;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A2048;
    }
A168a:
    flange_tick(t, s25, s24);
A16a0:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x16a0;
        }
        goto done;
    }
    r3 = M(sp + 8);
    L = r3;
    H = 2;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A1da0;
    }
A16a8:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x16a8;
        }
        goto done;
    }
    r3 = 0x200002e0;
    s15 = F(0x3f7eb852);
    s17 = F(M(r3));
    r2 = 0x200002e4;
    s18 = s18 * s15;
    s17 = s17 * s15;
    s10 = F(0x3ba3d700);
    s14 = F(M(r2));
    s23 = s23 * s15;
    r0 = 0x20000110;
    s17 = fmaf(s14, s10, s17);
    r2 = M(sp + 56);
    s12 = F(M(r0));
    s8 = s16 / s14;
    r0 = 0x20000240;
    r1 = 0x200001d4;
    r5 = 0x200001dc;
    s4 = F(M(r0));
    r0 = 0x20000140;
    s18 = fmaf(s12, s10, s18);
    s12 = s16 / s17;
    s14 = F(M(r8));
    s9 = F(M(r2));
    s11 = F(M(r1));
    s13 = F(M(r5));
    s5 = F(M(r0));
    r0 = 0x200001d8;
    s9 = s9 * s15;
    s11 = s11 * s15;
    M(r3) = U(s17);
    s13 = s13 * s15;
    r3 = 0x2000010c;
    s15 = s14 * s15;
    s14 = F(M(r0));
    r0 = 0x200001e0;
    s23 = fmaf(s5, s10, s23);
    s11 = fmaf(s14, s10, s11);
    M(r3) = U(s18);
    s6 = F(M(r0));
    s14 = s13;
    r0 = 0x20000298;
    s9 = fmaf(s4, s10, s9);
    r3 = 0x200000b4;
    s7 = F(M(r0));
    s14 = fmaf(s6, s10, s14);
    s15 = fmaf(s7, s10, s15);
    M(r1) = U(s11);
    s10 = s18 * s18;
    M(r2) = U(s9);
    M(r3) = U(s10);
    r3 = 0x2000013c;
    M(r8) = U(s15);
    s15 = fminf(s12, s8);
    M(r3) = U(s23);
    r3 = 0x20000244;
    M(r5) = U(s14);
    M(r3) = U(s15);
    r3 = M(sp + 8);
    L = r3;
    H = 5;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A1d40;
    }
    r3 = r3 + (1);
    C = (int32_t)r3;
    L = r3;
    H = 8;
    C = (int32_t)(L - H);
    M(sp + 8) = r3;
    if (C != 0) {
        goto A25a0;
    }
    r2 = 0x200142d0;
    s15 = F(0x40800000);
    s8 = s16;
    r3 = 0x2000e434;
    s14 = F(M(r2));
    s6 = s16 - s24;
    r6 = 0x2000018c;
    r2 = r3;
    s11 = F(M(r3));
    s8 = fmaf(s14, s15, s8);
    r9 = 0x20000180;
    s15 = F(M(r6));
    s11 = s24 * s11;
    r1 = 0x20000194;
    r3 = 0x2000002c;
    s24 = s24 * s15;
    s12 = F(M(r1));
    s15 = F(M(r9));
    r5 = 0x20000028;
    s4 = s16 - s12;
    r7 = 0x20000040;
    s12 = s12 * s15;
    r1 = 0x20000050;
    s14 = F(M(r3));
    s15 = F(M(r1));
    s10 = F(M(r7));
    s13 = F(M(r5));
    s7 = s16 - s15;
    r1 = 0x200000f8;
    s14 = s15 * s14;
    s13 = s15 * s13;
    r0 = 0x20000254;
    s15 = s15 * s10;
    s10 = F(M(r1));
    r1 = 0x2000e43c;
    s5 = s16 - s10;
    s9 = F(0x40c90fdb);
    s3 = F(M(r1));
    s30 = s10 * s30;
    r1 = 0x2000e42c;
    s11 = fmaf(s6, s3, s11);
    s10 = F(M(r0));
    s10 = s10 + s10;
    M(r2) = U(s11);
    s11 = F(M(r1));
    r1 = 0x20000188;
    s24 = fmaf(s6, s11, s24);
    s11 = F(M(r1));
    r1 = 0x20000038;
    s12 = fmaf(s4, s11, s12);
    M(r6) = U(s24);
    M(r9) = U(s12);
    s12 = F(M(r1));
    r1 = 0x2000003c;
    s13 = fmaf(s7, s12, s13);
    M(r5) = U(s13);
    goto A1948;
A1948:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1948;
        }
        goto done;
    }
    s13 = F(M(r1));
    s14 = fmaf(s7, s13, s14);
    M(r3) = U(s14);
    r3 = 0x2000004c;
    s14 = F(M(r3));
    r3 = 0x20000100;
    s15 = fmaf(s7, s14, s15);
    M(r7) = U(s15);
    s15 = F(M(r3));
    r3 = 0x200000e4;
    s30 = fmaf(s5, s15, s30);
    M(r3) = U(s30);
    r3 = 0x2000e458;
    s0 = F(M(r3));
    s0 = fmaf(s8, s10, s0);
    fc = (s0 > s9) - (s0 < s9);
    C = fc;
    L = C + 1;
    H = 1;
    if (C > 0) {
        s0 = s0 - s9;
    }
    M(r3) = U(s0);
    s0 = osc(s0, 1);
    r2 = 0x200142d0;
    s11 = F(0x40000000);
    s12 = s16;
    r0 = 0x20000254;
    s10 = F(M(r2));
    s15 = F(0x3f000000);
    s14 = F(M(r0));
    s12 = fmaf(s10, s11, s12);
    s13 = F(0x40cf1aa0);
    r3 = 0x20000278;
    s15 = s0 * s15;
    s14 = s14 * s13;
    s13 = F(0x40c90fdb);
    s0 = F(M(r3));
    r2 = 0x200001a4;
    s0 = fmaf(s12, s14, s0);
    M(r2) = U(s15);
    fc = (s0 > s13) - (s0 < s13);
    C = fc;
    L = C + 1;
    H = 1;
    if (C > 0) {
        s0 = s0 - s13;
    }
    M(r3) = U(s0);
    s0 = osc(s0, 0);
    r3 = 0x20000264;
    s15 = F(0x3f000000);
    r1 = 0x20000274;
    s14 = F(M(r3));
    s13 = F(M(r1));
    s0 = s0 * s15;
    r2 = 0x2000e45c;
    r3 = 0x20000198;
    s13 = s14 * s13;
    s15 = F(M(r2));
    s12 = F(M(r3));
    s11 = F(0x40c90fdb);
    s15 = fmaf(s13, s12, s15);
    r3 = 0x2000019c;
    r0 = 0x2000e454;
    M(r3) = U(s0);
    r3 = M(r0 + 0);
    fc = (s15 > s11) - (s15 < s11);
    M(r2) = U(s15);
    C = fc;
    L = C + 1;
    H = 1;
    if (C <= 0) {
        goto A1a42;
    }
    if (r3 != 0) {
        goto A1a32;
    }
    ip = 0x41400000;
    M(r1) = ip;
A1a32:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1a32;
        }
        goto done;
    }
    s13 = F(0x40c90fdb);
    r3 = r3 + (1);
    C = (int32_t)r3;
    s15 = s15 - s13;
    M(r0 + 0) = r3;
    M(r2) = U(s15);
A1a42:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1a42;
        }
        goto done;
    }
    L = r3;
    H = 2;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A241c;
    }
    L = r3;
    H = 3;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A2340;
    }
    L = r3;
    H = 4;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto A1a5a;
    }
    r3 = 0x40a00000;
    M(r1 + 0) = r3;
    r3 = 0;
    C = (int32_t)r3;
    M(r0 + 0) = r3;
A1a5a:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1a5a;
        }
        goto done;
    }
    s12 = s14 * s12;
    s11 = F(0x3ea2f987);
    s14 = s16;
    r3 = 0x2000027c;
    s13 = F(0x3f000000);
    r2 = 0x200001a8;
    s10 = F(0x41000000);
    s5 = F(M(r9));
    s14 = fmaf(-s15, s11, s14);
    s11 = F(0x40c90fdb);
    s9 = F(0x3f000000);
    s8 = F(0x44960000);
    s14 = fabsf(s14);
    s15 = s13 - s14;
    s13 = F(M(r3));
    s13 = fmaf(s12, s10, s13);
    s10 = F(0x3ea2f983);
    M(r2) = U(s15);
    r2 = 0x20000094;
    s4 = F(M(r2 + 4));
    fc = (s13 > s11) - (s13 < s11);
    C = fc;
    L = C + 1;
    H = 1;
    if (C > 0) {
        s13 = s13 - s11;
    }
    s11 = F(M(r6));
    M(r3) = U(s13);
    r3 = 0x200001a4;
    s12 = F(M(r3));
    r3 = 0x2000e434;
    s0 = s12 - s0;
    s15 = F(M(r3));
    s12 = s16;
    r3 = 0x200000dc;
    s6 = F(M(r3));
    s12 = fmaf(-s13, s10, s12);
    r3 = 0x2000016c;
    s24 = F(M(r3));
    r3 = 0x200000e4;
    s7 = s16 - s24;
    s30 = F(M(r3));
    s13 = fabsf(s12);
    r3 = 0x200002e0;
    s17 = F(M(r3));
    s14 = s13 - s14;
    r3 = 0x2000013c;
    s9 = s9 - s13;
    s23 = F(M(r3));
    r3 = 0x200000b4;
    s10 = F(M(r3));
    r3 = 0x2000010c;
    s18 = F(M(r3));
    r3 = 0x20000028;
    s25 = F(M(r3));
    r3 = 0x20000040;
    s26 = F(M(r3));
    r3 = 0x2000e440;
    s13 = F(M(r3));
    r3 = 0x2000c498;
    s15 = s15 * s13;
    s12 = F(M(r3));
    s15 = fmaf(s0, s5, s15);
    s5 = F(M(r2));
    s15 = fmaf(s14, s11, s15);
    s14 = F(M(r3 + 4));
    s11 = F(M(r2 + 8));
    s14 = fmaf(s5, s12, s14);
    s11 = s11 * s8;
    s15 = fabsf(s15);
    s8 = s14;
    M(r3 + 4) = U(s14);
    s11 = s11 * s14;
    s8 = fmaf(s12, s4, s8);
    s13 = s11 / s6;
    s14 = s8;
    s14 = fmaf(s15, s4, -s14);
    s12 = fmaf(s5, s14, s12);
    M(r3) = U(s12);
    r3 = 0x20000344;
    s15 = F(M(r3));
    r3 = 0x20014318;
    s15 = s13 - s15;
    M(r3) = U(s15);
    r3 = 0x200001a0;
    M(r3) = U(s9);
    r3 = 0x2000c31c;
    r1 = BYTE(r3 + 0);
    r3 = 0;
    C = (int32_t)r3;
A1b88:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1b88;
        }
        goto done;
    }
    M(sp + 8) = r3;
A1b8a:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1b8a;
        }
        goto done;
    }
    r3 = M(sp + 16);
    r3 = r3 + (1);
    C = (int32_t)r3;
    L = r3;
    H = 16;
    C = (int32_t)(L - H);
    M(sp + 16) = r3;
    if (C != 0) {
        goto Accc;
    }
    ip = 0x2000c318;
    r0 = 0x2000c1fc;
    r2 = M(ip);
    r3 = M(r0 + 0);
    r3 = r3 | (r2);
    C = (int32_t)r3;
    if (C != 0) {
        goto A1c46;
    }
    r3 = 0x2000c315;
    lr = 0x2000e48c;
    r9 = 0x20000238;
    r2 = BYTE(r3 + 0);
    r9 = M(r9);
    r3 = M(lr);
    L = r9;
    H = r3;
    C = (int32_t)(L - H);
    r3 = 0;
    if (C >= 0) {
        goto A1c72;
    }
A1bc2:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1bc2;
        }
        goto done;
    }
    M(r0 + 0) = r3;
    r0 = 0x2000e490;
    M(ip) = r3;
    M(lr) = r3;
    M(r0 + 0) = r3;
    M(sp + 16) = r3;
    r3 = 0x2000017c;
    M(r3) = U(s16);
    goto Acd0;
A1bdc:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1bdc;
        }
        goto done;
    }
    s9 = s19;
    s13 = F(0x399d210e);
    r3 = 0;
    C = (int32_t)r3;
    goto Afd8;
A1bea:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1bea;
        }
        goto done;
    }
    s7 = F(M(r3));
    r3 = 0x20000328;
    s12 = F(M(r3));
    s7 = s7 * s12;
    goto Ae90;
A1bfc:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1bfc;
        }
        goto done;
    }
    s6 = F(0x3f000000);
    s7 = F(0x3dcccccd);
    s13 = s8 * s8;
    s12 = s9 * s9;
    s15 = F(0x3fc00000);
    s13 = s13 * s6;
    s12 = s12 * s6;
    s7 = s17 * s7;
    s13 = s15 - s13;
    s12 = s15 - s12;
    s13 = s13 * s8;
    s12 = s12 * s9;
    s13 = s13 * s7;
    s12 = s12 * s7;
    goto Ad52;
A1c38:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1c38;
        }
        goto done;
    }
    r3 = 0x20000328;
    s13 = F(M(r3));
    s9 = s9 * s13;
    goto Ae34;
A1c46:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1c46;
        }
        goto done;
    }
    r3 = 0x2000c1f8;
    r3 = BYTE(r3 + 0);
    L = r3;
    H = 0;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto A232a;
    }
    r3 = 0x2000c315;
    r2 = BYTE(r3 + 0);
A1c54:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1c54;
        }
        goto done;
    }
    lr = 0x2000e48c;
    r9 = 0x20000238;
    r3 = M(lr);
    r9 = M(r9);
    r3 = r3 + (1);
    C = (int32_t)r3;
    L = r9;
    H = r3;
    C = (int32_t)(L - H);
    M(lr) = r3;
    r3 = 0;
    if (C < 0) {
        goto A1bc2;
    }
A1c72:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1c72;
        }
        goto done;
    }
    M(sp + 16) = r3;
    goto Acd0;
A1d40:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1d40;
        }
        goto done;
    }
    r2 = 0x20000264;
    s7 = s16 - s24;
    r1 = 0x20000270;
    s14 = F(M(r2));
    s13 = F(M(r1));
    s14 = s24 * s14;
    r3 = 0x20000254;
    s15 = F(M(r3));
    s14 = fmaf(s7, s13, s14);
    s15 = s24 * s15;
    M(r2) = U(s14);
    r2 = 0x20000260;
    s14 = F(M(r2));
    s15 = fmaf(s7, s14, s15);
    M(r3) = U(s15);
    r3 = 0x2000c31c;
    r1 = BYTE(r3 + 0);
    L = r1;
    H = 0;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto A24d6;
    }
    r3 = 0x40400000;
    r2 = M(sp + 60);
    M(r2 + 0) = r3;
    r3 = 0x447a0000;
    r2 = M(sp + 68);
    M(r2 + 0) = r3;
    r3 = 0x403fef9e;
    r2 = M(sp + 64);
A1d8e:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1d8e;
        }
        goto done;
    }
    M(r2 + 0) = r3;
    r3 = 0x200000dc;
    s6 = F(M(r3));
    r3 = 0x20014318;
    s15 = F(M(r3));
    r3 = 6;
    C = (int32_t)r3;
    goto A1b88;
A1da0:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1da0;
        }
        goto done;
    }
    r3 = 0x20000244;
    s12 = F(0x3f000000);
    s13 = F(0x3f733333);
    s6 = F(0x40400000);
    s15 = F(M(r3));
    r3 = 0x2000e40c;
    s5 = F(0x3d4cccd0);
    s6 = s17 * s6;
    s11 = F(M(r3));
    s4 = F(M(r3 + 4));
    r3 = 0x2000e2a4;
    s8 = F(0x3f7ef9db);
    s14 = F(M(r3));
    r3 = 0x2000e2a8;
    s14 = s15 * s14;
    s10 = F(0x3b831280);
    s7 = F(M(r3));
    r3 = M(sp + 4);
    s15 = s15 * s7;
    s9 = F(0x3c23d70a);
    s14 = s14 * s12;
    r1 = 0x2000e44c;
    s15 = s15 * s12;
    s14 = s14 * s25;
    s15 = s15 * s25;
    s14 = fmaf(s11, s26, s14);
    s11 = F(0x3f7ff972);
    s15 = fmaf(s4, s26, s15);
    M(r3) = U(s15);
    r3 = 0x2000d7ec;
    s7 = F(M(r3));
    s7 = s7 * s13;
    s7 = fmaf(s14, s5, s7);
    M(r3) = U(s7);
    s7 = s14 - s7;
    r3 = 0x2000d7f0;
    s14 = F(M(r3));
    s7 = fabsf(s7);
    s13 = s14 * s13;
    s13 = fmaf(s15, s5, s13);
    s5 = F(0x47bb8000);
    M(r3) = U(s13);
    s13 = s15 - s13;
    r3 = 0x2000d7e4;
    s14 = F(M(r3));
    s15 = fabsf(s13);
    s14 = s14 * s8;
    s14 = fmaf(s7, s10, s14);
    s7 = s11;
    M(r3) = U(s14);
    s14 = s14 * s6;
    r3 = 0x2000d7e8;
    s17 = F(M(r3));
    s14 = fminf(s14, s16);
    s7 = fmaf(-s14, s9, s7);
    s17 = s17 * s8;
    s17 = fmaf(s15, s10, s17);
    M(r3) = U(s17);
    s17 = s17 * s6;
    r3 = 0x2000015c;
    s15 = F(M(r3));
    s17 = fminf(s17, s16);
    s11 = fmaf(-s17, s9, s11);
    s15 = s15 * s19;
    s15 = fmaf(s7, s22, s15);
    M(r3) = U(s15);
    r3 = 0x20000164;
    s15 = F(M(r3));
    s15 = s15 * s19;
    s15 = fmaf(s11, s22, s15);
    M(r3) = U(s15);
    r3 = 0x200001ec;
    s15 = F(M(r3));
    r3 = M(r1 + 0);
    s5 = s15 * s5;
    r3 = r3 + (1);
    C = (int32_t)r3;
    s15 = F(r3);
    M(r1 + 0) = r3;
    r3 = 0x2000d7e0;
    s15 = (float)(int32_t)U(s15);
    M(r3) = U(s13);
    r3 = 0x20000160;
    fc = (s15 > s5) - (s15 < s5);
    M(r3) = U(s7);
    r3 = 0x20000168;
    C = fc;
    L = C + 1;
    H = 1;
    M(r3) = U(s11);
    if (C > 0) {
        goto A252e;
    }
    r3 = 0x200142cc;
    s15 = F(M(r3));
A1ee0:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1ee0;
        }
        goto done;
    }
    r3 = 0x2000c480;
    r2 = 0x20000088;
    s14 = F(M(r3));
    s13 = F(M(r3 + 4));
    s11 = F(M(r2));
    s15 = s15 - s14;
    s8 = F(M(r2 + 4));
    s13 = fmaf(s11, s14, s13);
    s12 = F(M(r2 + 8));
    r1 = 0x2000e450;
    s10 = F(0x453b8000);
    s9 = s13;
    M(r3 + 4) = U(s13);
    s9 = fmaf(s8, s15, -s9);
    s14 = fmaf(s11, s9, s14);
    M(r3) = U(s14);
    s14 = s12 * s14;
    r3 = 0x2000e440;
    M(r3) = U(s14);
    r3 = M(r1 + 0);
    r3 = r3 + (1);
    C = (int32_t)r3;
    s15 = F(r3);
    s15 = (float)(int32_t)U(s15);
    fc = (s15 > s10) - (s15 < s10);
    C = fc;
    L = C + 1;
    H = 1;
    if (C > 0) {
        goto A24e8;
    }
    M(r1 + 0) = r3;
A1f3e:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x1f3e;
        }
        goto done;
    }
    s17 = F(0x469c4000);
    r3 = 0x20000324;
    s0 = s17;
    s29 = F(0x461c4000);
    s15 = F(M(r3));
    s28 = F(0xb889e420);
    s0 = fmaf(-s15, s29, s0);
    s27 = F(0x3f333333);
    s0 = s0 * s28;
    s0 = tape_exp(s0);
    r3 = 0x20000330;
    s0 = fminf(s0, s27);
    s15 = F(M(r3));
    r3 = 0x20000334;
    s17 = fmaf(-s15, s29, s17);
    M(r3) = U(s0);
    s0 = s17 * s28;
    s0 = tape_exp(s0);
    r3 = 0x20000338;
    s0 = fminf(s0, s27);
    M(r3) = U(s0);
    goto A16a8;
A2048:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2048;
        }
        goto done;
    }
    r3 = 0x2000c315;
    r3 = BYTE(r3 + 0);
    L = r3;
    H = 0;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A168a;
    }
    r3 = 0x200000a8;
    s12 = fabsf(s31);
    r1 = 0x20000148;
    s11 = F(0xbf000000);
    s8 = F(M(r3));
    s29 = F(0x3e800000);
    s15 = F(M(r1));
    r2 = 0x20000000;
    s14 = s16 - s15;
    s9 = F(0x3f266666);
    s15 = s15 * s8;
    s10 = F(M(r2));
    s31 = s31 * s29;
    r9 = 0x2000014c;
    M(sp + 80) = U(s10);
    s15 = fmaf(s12, s14, s15);
    M(sp + 76) = U(s11);
    s14 = s11;
    M(sp + 72) = U(s9);
    r5 = 0x2000e40c;
    s27 = F(0x3f7ffcb9);
    s12 = fmax(s15, s10);
    s15 = -s12 * s12;
    M(r3) = U(s12);
    s0 = s12;
    M(sp + 48) = U(s12);
    s14 = fmaf(s15, s9, s14);
    d6 = -0x1.fae1480000000p-1;
    d7 = s14;
    d7 = fmax(d7, d6);
    s1 = d7;
    s0 = tape_pow(s0, s1);
    r3 = 0x200000ac;
    s15 = F(0x3fd9999a);
    s0 = s31 * s0;
    s12 = F(M(sp + 48));
    s14 = fabsf(s28);
    s31 = F(M(r3));
    s12 = s12 * s15;
    s15 = F(M(r9));
    s10 = F(M(sp + 80));
    s31 = s15 * s31;
    s9 = F(M(sp + 72));
    s15 = s16 - s15;
    s11 = F(M(sp + 76));
    r2 = 0x20014280;
    fc = (s0 > s12) - (s0 < s12);
    r1 = 0x20000148;
    s31 = fmaf(s14, s15, s31);
    M(r2) = U(s14);
    C = fc;
    L = C + 1;
    H = 1;
    M(r5) = U(s0);
    d6 = -0x1.fae1480000000p-1;
    s31 = fmax(s10, s31);
    s15 = -s31 * s31;
    M(r3) = U(s31);
    s0 = s31;
    r3 = M(sp + 4);
    s11 = fmaf(s15, s9, s11);
    d7 = s11;
    d7 = fmax(d7, d6);
    s1 = d7;
    s15 = (C > 0) ? s19 : s27;
    M(r1) = U(s15);
    M(r3) = U(s1);
    s0 = tape_pow(s0, s1);
    s15 = s28 * s29;
    s14 = F(0x3fd9999a);
    r3 = 0x2000c324;
    s10 = s31 * s14;
    s15 = s15 * s0;
    M(r3) = U(s0);
    r3 = 0x2000c700;
    fc = (s15 > s10) - (s15 < s10);
    r1 = M(r3 + 0);
    M(r5 + 4) = U(s15);
    C = fc;
    L = C + 1;
    H = 1;
    s27 = (C > 0) ? s19 : s27;
    L = r1;
    H = 1;
    C = (int32_t)(L - H);
    M(r9) = U(s27);
    goto A168a;
A232a:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x232a;
        }
        goto done;
    }
    r3 = 0x2000c315;
    r2 = BYTE(r3 + 0);
    L = r2;
    H = 0;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto A1c54;
    }
    r3 = 0x2000017c;
    lr = 0;
    M(r3) = lr;
    goto A1c54;
A2340:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2340;
        }
        goto done;
    }
    r3 = 0x41500000;
A2342:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2342;
        }
        goto done;
    }
    M(r1 + 0) = r3;
    goto A1a5a;
A241c:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x241c;
        }
        goto done;
    }
    r3 = 0x41880000;
    goto A2342;
A24d6:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x24d6;
        }
        goto done;
    }
    r3 = M(sp + 60);
    r2 = M(sp + 68);
    M(r3) = U(s16);
    r3 = M(sp + 64);
    M(r3) = U(s19);
    r3 = 0x453b8000;
    goto A1d8e;
A24e8:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x24e8;
        }
        goto done;
    }
    r0 = 0x20000234;
    r2 = 12346;
    r3 = 0x41c64e6d;
    r5 = M(r0 + 0);
    s14 = F(0x38000074);
    r3 = r3 * r5 + r2;
    r2 = 0x2000e448;
    M(r0 + 0) = r3;
    r3 = r3 >> (16);
    C = (int32_t)r3;
    s15 = F(r3);
    r3 = 0;
    C = (int32_t)r3;
    s15 = (float)(int32_t)U(s15);
    M(r1 + 0) = r3;
    s15 = F((uint32_t)(int32_t)s15);
    r3 = U(s15);
    r3 = (r3 >> 0) & ((1u << 15) - 1);
    s15 = F(r3);
    M(r2 + 0) = r3;
    r3 = 0x200142d0;
    s15 = (float)(int32_t)U(s15);
    s15 = s15 * s14;
    M(r3) = U(s15);
    goto A1f3e;
A252e:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x252e;
        }
        goto done;
    }
    r0 = 0x20000230;
    r3 = 0;
    C = (int32_t)r3;
    r2 = 12347;
    ip = 0x41c64e6d;
    M(r1 + 0) = r3;
    r3 = M(r0 + 0);
    s11 = F(0x38000074);
    r3 = ip * r3 + r2;
    s13 = F(0x3dcccccd);
    r2 = 0x2000e444;
    M(r0 + 0) = r3;
    r3 = r3 >> (16);
    C = (int32_t)r3;
    s15 = F(r3);
    s15 = (float)(int32_t)U(s15);
    s15 = F((uint32_t)(int32_t)s15);
    r3 = U(s15);
    r3 = (r3 >> 0) & ((1u << 15) - 1);
    s15 = F(r3);
    M(r2 + 0) = r3;
    s14 = (float)(int32_t)U(s15);
    s15 = s12;
    s15 = fmaf(-s14, s11, s15);
    s12 = fabsf(s15);
    fc = (s12 > s13) - (s12 < s13);
    C = fc;
    L = C + 1;
    H = 1;
    if (C < 0) {
        goto A2598;
    }
    s15 = F(0x467fff18);
    fc = (s14 > s15) - (s14 < s15);
    s15 = F(0xbdcccccd);
    C = fc;
    L = C + 1;
    H = 1;
    s15 = (C > 0) ? s15 : s13;
A2598:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2598;
        }
        goto done;
    }
    r3 = 0x200142cc;
    M(r3) = U(s15);
    goto A1ee0;
A25a0:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x25a0;
        }
        goto done;
    }
    r3 = 0x200000dc;
    s7 = s16 - s24;
    s6 = F(M(r3));
    r3 = 0x20014318;
    s15 = F(M(r3));
    r3 = 0x2000c31c;
    r1 = BYTE(r3 + 0);
    goto A1b8a;
A2648:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2648;
        }
        goto done;
    }
    r3 = 0x2001427c;
    fp = 0x20014274;
    M(sp + 4) = r3;
    r3 = 0x2000023c;
    M(sp + 56) = r3;
    r3 = 0x200002d8;
    M(sp + 68) = r3;
    r3 = 0x20000144;
    M(sp + 60) = r3;
    r3 = 0x20000060;
    M(sp + 64) = r3;
A2660:
    s16 = 1.f;
    tape_oversample(t);
    r2 = M(sp + 52);
    L = r2;
    H = 0;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A344c;
    }
    r0 = M(sp + 84);
    s14 = F(0x3f800000);
    r3 = 0x2000c700;
    r0 = r0 + (8);
    C = (int32_t)r0;
    s11 = F(0x3a831200);
    s7 = F(M(r3));
    r3 = r0 + (r2 << 3);
    r2 = 0x2000c1f8;
    s7 = (float)U(s7);
    s15 = F(0x0);
    M(sp + 44) = r3;
    r3 = 0x200000e0;
    ip = 0x2000024c;
    s7 = s7 * s11;
    r1 = M(r3 + 0);
    r3 = 0x20014270;
    s10 = F(0x3ee0c49c);
    r4 = M(r3 + 0);
    r3 = 0x2000c974;
    s9 = F(0x3f6d7732);
    r3 = r3 + (r1 << 2);
    s8 = F(0x3dcbfb16);
    s12 = F(0x3f7fbe77);
    M(sp + 48) = r3;
    r3 = 0x2000c31c;
    s1 = F(M(ip));
    r3 = BYTE(r3 + 0);
    r9 = 0x2000c760;
    M(sp + 40) = r3;
    r3 = 0x2000e4a4;
    sl = 0x2000c7a0;
    r3 = BYTE(r3 + 0);
    lr = 0x2000d2fc;
    M(sp + 56) = r3;
    r3 = (int8_t)BYTE(r2);
    r2 = BYTE(r2 + 0);
    L = r3;
    H = 0;
    C = (int32_t)(L - H);
    r3 = 0x200000b8;
    M(sp + 60) = r2;
    r2 = r4 - (3);
    r3 = M(r3 + 0);
    s16 = (C == 0) ? s15 : s16;
    r2 = r2 ? __builtin_clz(r2) : 32;
    M(sp + 52) = r4;
    M(sp + 16) = r3;
    r3 = 0x200000c0;
    r2 = r2 >> (5);
    C = (int32_t)r2;
    r3 = M(r3 + 0);
    M(sp + 76) = r2;
    r2 = 0;
    C = (int32_t)r2;
    M(sp + 12) = r3;
    r3 = 0x200000bc;
    r1 = M(r3 + 0);
    r3 = 7;
    C = (int32_t)r3;
    M(sp + 8) = r3;
    r3 = 0x20000250;
    M(sp + 64) = r3;
    r3 = 0x2000e2a4;
    M(sp + 68) = r3;
    r3 = 0x2000e2a8;
    M(sp + 72) = r3;
    r3 = 0x2001428c;
    M(sp + 20) = r3;
    r3 = 0x200142d8;
    M(sp + 24) = r3;
    r3 = 0x2000d748;
    M(sp + 28) = r3;
    r3 = 0x2000d790;
    M(sp + 32) = r3;
    r3 = 0x2000d7f4;
    M(sp + 36) = r3;
    goto A2bea;
A2980:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2980;
        }
        goto done;
    }
    r4 = 0x2000d30c;
    s15 = F(M(r4));
A2986:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2986;
        }
        goto done;
    }
    r4 = 0x2000c844;
    s18 = F(0x3f000000);
    s20 = s13;
    r7 = 0x2000c850;
    s17 = F(M(r4));
    s21 = s15;
    r4 = 0x2000c84c;
    s22 = s0;
    s3 = F(M(r7));
    s5 = F(M(r4));
    r4 = 0x2000c864;
    s21 = fmaf(-s3, s18, s21);
    s20 = fmaf(-s5, s18, s20);
    r5 = 0x2000c848;
    s4 = F(M(r4));
    s22 = fmaf(-s17, s18, s22);
    r4 = 0x2000c868;
    s17 = s2;
    s19 = F(M(r5));
    s5 = F(M(r4));
    r4 = 0x2000c870;
    s17 = fmaf(-s19, s18, s17);
    M(r5) = U(s2);
    s3 = F(M(r4));
    r4 = 0x2000c86c;
    r6 = M(sp + 68);
    s23 = F(M(r4));
    r5 = M(sp + 36);
    r4 = 0x20000134;
    M(r6) = U(s0);
    s19 = F(M(r4));
    M(r7) = U(s15);
    r7 = r5 + (r2);
    C = (int32_t)r7;
    r4 = 0x2000c844;
    r6 = M(sp + 72);
    M(r4) = U(s0);
    M(r6) = U(s15);
    r4 = 0x2000c84c;
    s15 = F(M(r7));
    M(r4) = U(s13);
    s13 = s15 * s4;
    r4 = 0x2000c864;
    s5 = s15 * s5;
    r5 = 0x2000d300;
    s3 = s15 * s3;
    s13 = fmaf(s19, s22, s13);
    s5 = fmaf(s17, s19, s5);
    s15 = s15 * s23;
    s3 = fmaf(s21, s19, s3);
    s15 = fmaf(s20, s19, s15);
    M(r4) = U(s13);
    r4 = 0x2000c868;
    M(r5) = U(s13);
    M(r4) = U(s5);
    s17 = s3;
    r4 = 0x2000d304;
    r5 = 0x2000d30c;
    M(r4) = U(s5);
    r4 = 0x2000c870;
    M(r5) = U(s3);
    M(r4) = U(s3);
    r4 = 0x2000c86c;
    M(r4) = U(s15);
    r4 = 0x2000d308;
    M(r4) = U(s15);
    r4 = 0x240275f0;
    r7 = BYTE(r4 + 89);
    if (r7 != 0) {
        goto A2a6c;
    }
    r4 = M(sp + 76);
    L = r4;
    H = 0;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto A3416;
    }
A2a6c:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2a6c;
        }
        goto done;
    }
    r4 = 0x20000054;
    s20 = F(M(r4));
A2a72:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2a72;
        }
        goto done;
    }
    r4 = M(sp + 56);
    L = r4;
    H = 0;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A3300;
    }
    r4 = 0x20000348;
    s21 = F(M(r9));
    s4 = F(M(r4));
    s19 = F(M(sl));
    s2 = s4 * s21;
    r7 = 0x2000d7d8;
    s18 = s19 * s5;
    r8 = 0x2000d7dc;
    s3 = F(M(r7));
    s0 = s19 * s15;
    s13 = s2 * s13;
    s23 = F(0x3a83126f);
    s3 = s3 * s12;
    s22 = F(0x3fb33333);
    s0 = fmaf(s2, s17, s0);
    r4 = 0x200142b4;
    s18 = fmaf(s13, s20, s18);
    s13 = F(M(r8));
    s4 = s4 * s22;
    M(r8) = U(s16);
    s3 = fmaf(s13, s23, s3);
    s2 = s14 - s3;
    M(r7) = U(s3);
    s13 = s4 * s3;
    r7 = 0x2000c750;
    s3 = s3 * s22;
    s4 = s2 * s19;
    s13 = s13 * s21;
    s2 = s4;
    s13 = s13 * s1;
    s4 = s4 * s5;
    s2 = fmaf(s3, s19, s2);
    s4 = fmaf(s13, s17, s4);
    s13 = F(M(r7));
    r7 = 0x2000c708;
    s13 = s19 * s13;
    s1 = F(M(r7));
    s5 = s1 * s18;
    s17 = s14 - s1;
    s5 = fmaf(s13, s15, s5);
    s3 = s2 * s17;
    s15 = s3 * s15;
    s5 = fmaf(s4, s17, s5);
    s15 = fmaf(s0, s1, s15);
    M(r4) = U(s5);
    r4 = 0x200142c0;
    M(r4) = U(s15);
A2b2a:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2b2a;
        }
        goto done;
    }
    r4 = M(sp + 40);
    if (r4 == 0) {
        goto A2b92;
    }
    r8 = 0x200142c4;
    r7 = 0x200142c8;
    s4 = F(M(r8));
    s1 = F(0x3e9d9fd3);
    r4 = 0x200142b8;
    s13 = F(M(r7));
    s4 = s4 * s1;
    s2 = F(0x3f756d5d);
    s13 = s13 * s1;
    s1 = F(M(r4));
    s3 = F(0x3fd33333);
    s4 = fmaf(-s1, s2, s4);
    M(r4) = U(s5);
    r4 = 0x200142b4;
    s4 = fmaf(s5, s3, s4);
    M(r8) = U(s4);
    s5 = s4 + s4;
    r8 = 0x200142bc;
    s4 = F(M(r8));
    M(r4) = U(s5);
    s13 = fmaf(-s4, s2, s13);
    r4 = 0x200142c0;
    M(r8) = U(s15);
    s13 = fmaf(s15, s3, s13);
    M(r7) = U(s13);
    s13 = s13 + s13;
    M(r4) = U(s13);
A2b92:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2b92;
        }
        goto done;
    }
    r4 = M(sp + 60);
    L = r4;
    H = 0;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A32d8;
    }
    r7 = 0x2000011c;
    s4 = F(0x3f200000);
    s15 = F(M(ip));
    s13 = F(M(r7));
    r4 = 0x200142c0;
    s13 = s13 * s15;
    s13 = s13 * s4;
    s5 = s13 * s5;
    M(r0 + -8) = U(s5);
    s1 = F(M(ip));
    s15 = F(M(r4));
    s13 = F(M(r7));
    s15 = s1 * s15;
    s15 = s15 * s4;
    s15 = s15 * s13;
A2bd2:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2bd2;
        }
        goto done;
    }
    M(r0 + -4) = U(s15);
    r0 = r0 + (8);
    C = (int32_t)r0;
    r4 = M(sp + 44);
    r9 = r9 + (4);
    sl = sl + (4);
    r2 = r2 + (4);
    C = (int32_t)r2;
    L = r4;
    H = r0;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A3432;
    }
A2bea:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2bea;
        }
        goto done;
    }
    r3 = 0x2000e300;
    s21 = F(0x3f000000);
    r4 = 0x2000e304;
    s17 = F(M(r3));
    r3 = 0x2000e374;
    r7 = 0x2000c5f8;
    s15 = F(M(r3));
    r3 = 0x2000e2cc;
    s22 = F(M(r4));
    s0 = F(M(r3));
    r3 = 0x2000c51c;
    r4 = 0x2000c5fc;
    s2 = F(M(r3));
    r3 = 0x2000c660;
    s23 = F(M(r7));
    s2 = s0 - s2;
    s4 = F(M(r3));
    r3 = 0x2000e2d0;
    s5 = s17 - s23;
    s18 = F(M(r4));
    s19 = F(M(r3));
    r4 = 0x2000e370;
    s13 = s22 - s18;
    r3 = 0x2000c520;
    s6 = F(M(r4));
    s3 = F(M(r3));
    s15 = fmaf(s13, s9, s15);
    r3 = 0x2000c664;
    s6 = fmaf(s5, s9, s6);
    r5 = 0x2000e340;
    s3 = s19 - s3;
    s5 = F(M(r3));
    r3 = 0x2000e33c;
    r6 = r5;
    s24 = F(M(r5));
    s13 = F(M(r3));
    r5 = 0x2000c4c0;
    M(r4) = U(s13);
    s13 = fmaf(s2, s10, s13);
    s2 = s24;
    M(r3) = U(s17);
    r3 = 0x2000e300;
    r4 = 0x2000c51c;
    s2 = fmaf(s3, s10, s2);
    M(r3) = U(s0);
    M(r5) = U(s13);
    r5 = 0x2000c4c4;
    M(r5) = U(s2);
    r5 = 0x2000c32c;
    r3 = r5 + (r2);
    C = (int32_t)r3;
    r5 = 0x2000c59c;
    s3 = F(M(r3));
    r3 = 0x2000e2cc;
    s4 = s3 - s4;
    M(r3) = U(s3);
    s6 = fmaf(s4, s8, s6);
    M(r5) = U(s6);
    s20 = s6 + s13;
    r5 = 0x2000c378;
    r3 = r5 + (r2);
    C = (int32_t)r3;
    r5 = 0x2000c4e8;
    s20 = s20 * s21;
    s4 = F(M(r3));
    r3 = M(r5 + 0);
    s5 = s4 - s5;
    M(r5) = U(s13);
    r5 = 0x2000c62c;
    M(r4 + 0) = r3;
    s15 = fmaf(s5, s8, s15);
    r3 = M(r5 + 0);
    r4 = 0x2000c660;
    M(r5) = U(s23);
    r5 = 0x2000c5c4;
    M(r4 + 0) = r3;
    goto A2dac;
A2dac:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2dac;
        }
        goto done;
    }
    r3 = M(r5 + 0);
    M(r5) = U(s6);
    s5 = s15 + s2;
    M(r7 + 0) = r3;
    r5 = 0x2000c5a0;
    r3 = 0x2000e374;
    s21 = s5 * s21;
    M(r5) = U(s15);
    r5 = 0x2000c4ec;
    M(r3) = U(s24);
    r3 = 0x2000e2d0;
    r7 = 0x2000c520;
    M(r3) = U(s4);
    r3 = M(r5 + 0);
    M(r5) = U(s2);
    r5 = 0x2000c630;
    M(r7 + 0) = r3;
    r4 = 0x2000e304;
    r3 = M(r5 + 0);
    r7 = 0x2000c664;
    M(r5) = U(s18);
    r5 = 0x2000c5c8;
    M(r4) = U(s19);
    M(r7 + 0) = r3;
    r4 = 0x2000c5fc;
    r3 = M(r5 + 0);
    M(r6) = U(s22);
    M(r4 + 0) = r3;
    r3 = M(sp + 8);
    M(r5) = U(s15);
    L = r3;
    H = 5;
    C = (int32_t)(L - H);
    if (C == 0) {
        goto A334a;
    }
    r3 = r3 + (1);
    C = (int32_t)r3;
    L = r3;
    H = 8;
    C = (int32_t)(L - H);
    M(sp + 8) = r3;
    r3 = 0x20000170;
    s18 = F(M(r3));
    r3 = 0x20000114;
    s19 = F(M(r3));
    if (C != 0) {
        goto A2e1c;
    }
    r3 = 0;
    C = (int32_t)r3;
A2e1a:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2e1a;
        }
        goto done;
    }
    M(sp + 8) = r3;
A2e1c:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x2e1c;
        }
        goto done;
    }
    r4 = 0x2000031c;
    s25 = s21;
    r3 = 0x20000320;
    s5 = F(M(r4));
    s3 = F(M(r3));
    r3 = 0x20000318;
    s5 = s5 * s12;
    r5 = 0x20000314;
    r7 = 0x20014288;
    s4 = F(M(r3));
    s5 = fmaf(s3, s11, s5);
    r3 = 0x20014294;
    s6 = F(M(r5));
    s15 = F(M(r7));
    s13 = F(0x3f7fec57);
    s6 = s6 * s12;
    s24 = F(M(r3));
    r3 = M(sp + 20);
    s15 = s15 * s13;
    s13 = F(0x399d4952);
    s6 = fmaf(s4, s11, s6);
    s22 = F(M(r3));
    s17 = s5;
    r3 = 0x20014290;
    s15 = fmaf(s22, s13, s15);
    s13 = F(0x3f7d70a4);
    s25 = fmaf(-s24, s17, s25);
    s23 = F(M(r3));
    s24 = s20;
    r3 = 0x2001429c;
    s0 = s6;
    s26 = F(0x3c23d700);
    s6 = s14 - s6;
    s5 = F(M(r3));
    s24 = fmaf(-s23, s17, s24);
    r3 = 0x20014298;
    s2 = s15;
    M(r4) = U(s17);
    s15 = s14 - s17;
    s4 = F(M(r3));
    r6 = r3;
    r3 = 0x20000134;
    s13 = s1 * s13;
    r4 = 0x20014294;
    s23 = s6 / s15;
    s3 = F(M(r3));
    r3 = 0x2000d884;
    M(r4) = U(s21);
    s22 = F(M(r3));
    r3 = 0x20000138;
    s15 = s14 - s2;
    r4 = 0x20000134;
    s6 = F(M(r3));
    s5 = s0 * s5;
    r3 = M(sp + 64);
    s3 = s3 * s12;
    s4 = s0 * s4;
    M(r5) = U(s0);
    s27 = F(M(r3));
    s3 = fmaf(s6, s11, s3);
    r3 = 0x2000c284;
    s13 = fmaf(s27, s26, s13);
    M(r7) = U(s2);
    s6 = s15 * s21;
    s1 = F(M(r3));
    s15 = s15 * s20;
    r3 = M(sp + 16);
    r5 = 0x20014290;
    r7 = 0x20000310;
    s5 = fmaf(s25, s23, s5);
    M(r4) = U(s3);
    M(ip) = U(s13);
    s13 = s6;
    s4 = fmaf(s24, s23, s4);
    r4 = 0x2001429c;
    M(r5) = U(s20);
    M(r7) = U(s23);
    r7 = 0xd007fff8;
    s13 = fmaf(s5, s2, s13);
    M(r4) = U(s5);
    r4 = 0x2000c328;
    s15 = fmaf(s4, s2, s15);
    M(r6) = U(s4);
    r6 = 0xd003fffc;
    s6 = s13;
    M(r4) = U(s15);
    s5 = s15 * s18;
    s6 = fmaf(s22, s19, s6);
    r4 = 0x2000c374;
    M(r4) = U(s13);
    s15 = s1 * s5;
    r4 = 0x2000c36c;
    M(r4) = U(s5);
    s13 = s6 * s18;
    r4 = 0x2000c370;
    M(fp) = U(s15);
    M(r4) = U(s13);
    M(r3) = U(s15);
    r3 += 4;
    r5 = r3;
    r4 = 0xd003fffc;
    r8 = M(sp + 12);
    L = r3;
    H = r7;
    C = (int32_t)(L - H);
    if (L >= H) {
        r5 = r4;
    }
    r3 = M(sp + 24);
    r3 = r3 + (r2);
    M(sp + 16) = r5;
    s15 = F(M(r3));
    r3 = M(sp + 28);
    s15 = s15 + s14;
    r3 = r3 + (r2);
    s13 = F(M(r3));
    r3 = M(sp + 4);
    s15 = s15 * s13;
    s6 = F((uint32_t)(int32_t)s15);
    M(r3) = U(s15);
    r3 = 0x2000d730;
    s4 = (float)(int32_t)U(s6);
    s13 = s15 - s4;
    s15 = s14 - s15;
    M(r3) = U(s13);
    r3 = U(s6);
    s15 = s15 + s4;
    r3 = ~r3;
    C = (int32_t)r3;
    r7 = r5 + (r3 << 2);
    r5 = 0xd007fff8;
    r3 = r3 << (2);
    C = (int32_t)r3;
    L = r7;
    H = r4;
    C = (int32_t)(L - H);
    r4 = 0x2000c284;
    if (L < H) {
        r7 = r7 + (261120);
    }
    s5 = F(M(r4));
    r4 = 0x2000c370;
    if (L < H) {
        r7 = r7 + (1020);
    }
    s2 = F(M(r4));
    s3 = F(M(r7));
    r7 += 4;
    r4 = 0xd003fffc;
    s5 = s5 * s2;
    s13 = s13 * s3;
    L = r7;
    H = r5;
    C = (int32_t)(L - H);
    if (L >= H) {
        r7 = r4;
    }
    r4 = 0xd0000000;
    M(lr) = U(s13);
    s4 = F(M(r7));
    M(fp + 4) = U(s5);
    s13 = fmaf(s15, s4, s13);
    r7 = 0xd003fffc;
    M(lr) = U(s13);
    M(r8) = U(s5);
    r8 += 4;
    r5 = r8;
    L = r8;
    H = r7;
    C = (int32_t)(L - H);
    if (L >= H) {
        r5 = r4;
    }
    r7 = 0xd0000000;
    r3 = r3 + (r5);
    M(sp + 12) = r5;
    r5 = 0x2000e488;
    L = r3;
    H = r4;
    C = (int32_t)(L - H);
    r4 = 0x2000d730;
    s3 = F(M(r5));
    if (L < H) {
        r3 = r3 + (261120);
    }
    s13 = F(M(r4));
    r4 = 0x200002a8;
    if (L < H) {
        r3 = r3 + (1020);
    }
    s2 = s14 - s13;
    s15 = F(M(r4));
    s1 = F(M(r3));
    r3 += 4;
    r4 = 0x2000e484;
    s4 = s14 - s15;
    s13 = s13 * s1;
    L = r3;
    H = r6;
    C = (int32_t)(L - H);
    if (L >= H) {
        r3 = r7;
    }
    s5 = F(M(r4));
    r7 = 0x2000d310;
    s5 = s15 * s5;
    s1 = F(M(lr));
    M(r7) = U(s13);
    s15 = s15 * s3;
    s3 = F(M(r3));
    s5 = fmaf(s4, s1, s5);
    s13 = fmaf(s2, s3, s13);
    M(r4) = U(s5);
    s15 = fmaf(s4, s13, s15);
    r4 = 0x2000d300;
    M(r7) = U(s13);
    M(r4) = U(s5);
    r4 = 0x2000d30c;
    M(r4) = U(s15);
    r4 = 0x2000c328;
    M(r5) = U(s15);
    r8 = M(r4);
    r4 = 0x2000c374;
    M(fp) = r8;
    r7 = M(r4 + 0);
    r4 = 0x2000d304;
    M(fp + 4) = r7;
    r7 = r1;
    s15 = F(M(r1));
    M(r4) = U(s15);
    s15 = F(M(r1 + 4));
    r4 = 0x2000d308;
    M(r4) = U(s15);
    M(r7) = r8;
    r7 += 8;
    s13 = F(M(fp + 4));
    r4 = M(sp + 48);
    M(r1 + 4) = U(s13);
    r1 = M(sp + 32);
    s2 = F(M(fp));
    r1 = r1 + (r2);
    s15 = F(M(r1));
    r1 = 0x2000c974;
    fc = (s15 > 0.0) - (s15 < 0.0);
    L = r4;
    H = r7;
    C = (int32_t)(L - H);
    if (L > H) {
        r1 = r7;
    }
    r4 = 0x2000d7d0;
    C = fc;
    L = C + 1;
    H = 1;
    s15 = F(M(r4));
    r4 = 0x2000d304;
    if (C == 0) {
        s4 = F(0x3f7fdf3b);
    }
    goto A31bc;
A31bc:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x31bc;
        }
        goto done;
    }
    if (C == 0) {
        r7 = 0x2000d788;
    }
    if (C == 0) {
        s15 = s15 * s4;
    }
    if (C == 0) {
        s5 = F(0x3a03126f);
    }
    if (C == 0) {
        s4 = F(M(r7));
    }
    if (C != 0) {
        s5 = F(0x3f7ff972);
    }
    if (C == 0) {
        s15 = fmaf(s4, s5, s15);
    }
    s1 = F(M(r4));
    if (C != 0) {
        s15 = s15 * s5;
    }
    r4 = 0x2000d308;
    s3 = F(M(r4));
    r4 = 0x2000d7d0;
    s4 = s15 * s15;
    M(r4) = U(s15);
    r4 = M(sp + 4);
    s2 = s15 * s2;
    s13 = s15 * s13;
    M(r4) = U(s4);
    s5 = s14 - s4;
    r4 = M(sp + 52);
    L = r4;
    H = 3;
    C = (int32_t)(L - H);
    r4 = 0x2000d300;
    s2 = fmaf(s1, s5, s2);
    s0 = F(M(r4));
    s13 = fmaf(s3, s5, s13);
    r4 = 0x20000178;
    if (C == 0) {
        r7 = 0x2000c704;
    }
    s1 = F(M(r4));
    if (C == 0) {
        s15 = F(M(r7));
    }
    if (C == 0) {
        s5 = s1 * s0;
    }
    r4 = 0x2000d884;
    if (C == 0) {
        s15 = s14 - s15;
    }
    if (C != 0) {
        s15 = F(0x0);
    }
    if (C == 0) {
        s15 = s15 * s5;
    }
    M(r4) = U(s15);
    r4 = M(sp + 40);
    L = r4;
    H = 0;
    C = (int32_t)(L - H);
    if (C != 0) {
        goto A2980;
    }
    r4 = 0x2000d30c;
    s4 = fabsf(s0);
    s19 = F(0x3f7fe910);
    s15 = fabsf(s2);
    s18 = F(M(r4));
    s20 = fabsf(s13);
    r4 = 0x2000d834;
    s17 = F(0x39b78000);
    s5 = fabsf(s18);
    s3 = F(M(r4));
    r5 = 0x2000d838;
    s3 = s3 * s19;
    r6 = 0x2000d840;
    r8 = 0x2000d83c;
    r7 = 0x2000d844;
    s3 = fmaf(s4, s17, s3);
    s4 = F(M(r5));
    r7 = r7 + (r2);
    s4 = s4 * s19;
    s4 = fmaf(s15, s17, s4);
    s15 = F(M(r6));
    s15 = s15 * s19;
    s15 = fmaf(s5, s17, s15);
    s5 = F(M(r8));
    s5 = s5 * s19;
    s5 = fmaf(s20, s17, s5);
    s17 = F(M(r7));
    s3 = fmax(s17, s3);
    s4 = fmax(s4, s17);
    s15 = fmax(s15, s17);
    s0 = s0 * s3;
    M(r6) = U(s15);
    s2 = s2 * s4;
    s15 = s15 * s18;
    M(r4) = U(s3);
    s5 = fmax(s5, s17);
    M(r5) = U(s4);
    s13 = s13 * s5;
    M(r8) = U(s5);
    goto A2986;
A32d8:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x32d8;
        }
        goto done;
    }
    s4 = F(0x3f000000);
    s13 = F(M(ip));
    r4 = 0x200142c0;
    s13 = s13 * s4;
    s5 = s13 * s5;
    M(r0 + -8) = U(s5);
    s1 = F(M(ip));
    s15 = F(M(r4));
    s15 = s1 * s15;
    s15 = s15 * s4;
    goto A2bd2;
A3300:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x3300;
        }
        goto done;
    }
    r7 = 0x2000d788;
    r4 = 0x20000348;
    s4 = F(M(r7));
    fc = (s4 > 0.0) - (s4 < 0.0);
    C = fc;
    L = C + 1;
    H = 1;
    if (C == 0) {
        goto A33f8;
    }
    s3 = F(M(r4));
    s4 = F(M(r9));
    s2 = F(M(sl));
    s3 = s3 * s4;
    s5 = s2 * s5;
    s15 = s2 * s15;
    s1 = s3 * s1;
A332e:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x332e;
        }
        goto done;
    }
    s13 = s1 * s13;
    r4 = 0x200142c0;
    s15 = fmaf(s1, s17, s15);
    s5 = fmaf(s13, s20, s5);
    M(r4) = U(s15);
    r4 = 0x200142b4;
    M(r4) = U(s5);
    goto A2b2a;
A334a:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x334a;
        }
        goto done;
    }
    r3 = 0x20000170;
    s6 = s7;
    r4 = 0x20000054;
    s18 = F(M(r3));
    r3 = 0x2000c704;
    s5 = F(M(r4));
    s13 = F(M(r3));
    r5 = 0x20000114;
    s6 = fmaf(s13, s12, s6);
    r7 = 0x2000c750;
    s19 = F(M(r5));
    r6 = 0x20000178;
    s15 = F(M(r6));
    M(r3) = U(s6);
    s4 = s6 * s6;
    r3 = 0x2000016c;
    s6 = F(M(r7));
    s13 = F(M(r3));
    r3 = 0x2000c7e8;
    s6 = s6 * s12;
    s3 = s14 - s13;
    r3 = r3 + (r2);
    s5 = s13 * s5;
    s19 = s13 * s19;
    s2 = F(M(r3));
    s15 = s13 * s15;
    r3 = 0x2000d888;
    s13 = s13 * s18;
    s5 = fmaf(s3, s2, s5);
    r3 = r3 + (r2);
    M(r4) = U(s5);
    s5 = F(M(r3));
    r3 = 0x2000c710;
    s19 = fmaf(s5, s3, s19);
    r3 = r3 + (r2);
    s5 = F(M(r3));
    r3 = 0x2000017c;
    s6 = fmaf(s5, s11, s6);
    M(r5) = U(s19);
    M(r7) = U(s6);
    s6 = F(M(r3));
    r3 = 0x20000174;
    s15 = fmaf(s6, s3, s15);
    M(r6) = U(s15);
    s15 = F(M(r3));
    r3 = 0x20000170;
    s13 = fmaf(s15, s3, s13);
    M(r3) = U(s13);
    s18 = s13;
    r3 = 0x2000c708;
    M(r3) = U(s4);
    r3 = 6;
    C = (int32_t)r3;
    goto A2e1a;
A33f8:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x33f8;
        }
        goto done;
    }
    s4 = F(M(r4));
    s2 = F(M(r9));
    s3 = F(M(sl));
    s4 = s4 * s2;
    s5 = s3 * s5;
    s15 = s3 * s15;
    s1 = s4 * s1;
    goto A332e;
A3416:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x3416;
        }
        goto done;
    }
    s3 = s3 + s13;
    r4 = 0x20000054;
    s20 = F(0x3f800000);
    M(r4) = U(s14);
    s17 = s3 * s18;
    r4 = 0x2000d30c;
    M(r4) = U(s17);
    goto A2a72;
A3432:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x3432;
        }
        goto done;
    }
    r2 = 0x200000b8;
    r0 = M(sp + 16);
    M(r2 + 0) = r0;
    r2 = 0x200000c0;
    r0 = M(sp + 12);
    M(r2 + 0) = r0;
    r2 = 0x200000bc;
    M(r2 + 0) = r1;
    r1 = 0x2000d734;
    r2 = 0x2000e480;
    M(r1) = U(s6);
    M(r2 + 0) = r3;
A344c:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x344c;
        }
        goto done;
    }
    sp = sp + (92);
    goto done;
A3666:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x3666;
        }
        goto done;
    }
    r0 = r0 + (1);
    C = (int32_t)r0;
A3668:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x3668;
        }
        goto done;
    }
    tape_saturation(t, r0);
    goto Abaa;
A3670:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x3670;
        }
        goto done;
    }
    r3 = r3 + (1);
    C = (int32_t)r3;
A3672:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x3672;
        }
        goto done;
    }
    s15 = F(r3);
    s0 = F(0x3b808081);
    s1 = F(0x3fe66666);
    s15 = (float)U(s15);
    M(r2 + 0) = r3;
    s0 = s15 * s0;
    s0 = tape_pow(s0, s1);
    s14 = F(0x3f733333);
    s15 = F(0x3d4ccccd);
    r3 = 0x20000250;
    s15 = fmaf(s0, s14, s15);
    M(r3) = U(s15);
    goto Abbc;
A36a2:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x36a2;
        }
        goto done;
    }
    r0 = r0 - (1);
    C = (int32_t)r0;
    goto A3668;
A36a6:
    if (t->fault || !t->budget--) {
        if (!t->fault) {
            t->fault = 0x36a6;
        }
        goto done;
    }
    r3 = r3 - (1);
    C = (int32_t)r3;
    goto A3672;
done:
    *ret = s0;
    return r0;
}
