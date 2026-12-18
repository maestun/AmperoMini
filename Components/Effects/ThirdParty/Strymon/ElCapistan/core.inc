static uint32_t fn1d08c(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1daa4(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d368(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d930(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d800(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d018(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d6a4(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d338(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d54c(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d834(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1db10(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1dcf4(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1ce04(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d7d4(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1cf04(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1ce68(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1da0c(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d3d0(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d960(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fncd8(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                      float *);
static uint32_t fn728(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                      float *);
static uint32_t fn6b4(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                      float *);
static uint32_t fn1b3cc(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1b300(Capistan *, uint32_t, uint32_t, uint32_t, uint32_t,
                        float *);
static uint32_t fn1d08c(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001c000, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1d08c;
A1caac:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1caac;
    goto done;
  }
  r3 = 0x2000d6f4;
  s13 = F(0x41400000);
  s15 = F(0x3d4ccccd);
  s14 = F(M(r3));
  r2 = 0x24022a4c;
  fc = (s14 > s15) - (s14 < s15);
  r3 = 0x24022a50;
  r1 = 0x24022a58;
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A1cb16;
  }
  r0 = 0x200004e8;
  s15 = F(0x46960000);
  s14 = F(M(r0));
  r0 = 1061158912;
  s14 = s14 * s15;
  M(r3 + 0) = r0;
  r3 = 0x2000d548;
  s15 = s14 * s13;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  s15 = F(0x45bb8000);
  s14 = fmax(s14, s15);
  s15 = F(M(r3));
  r3 = 0x200004fc;
  M(r1) = U(s14);
  s14 = F(M(r3));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  s14 = F(0x3f34fdf4);
  s15 = s15 * s14;
  M(r3) = U(s15);
  goto done;
A1cb16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb16;
    goto done;
  }
  r0 = 0x2000d670;
  r0 = M(r0 + 0);
  M(r3 + 0) = r0;
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cb46;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cba0;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1cbb8;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x20000118;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
A1cb38:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb38;
    goto done;
  }
  s15 = F(M(r3));
  s12 = F(0x36aec33e);
  s15 = s15 * s12;
  goto A1cb6a;
A1cb46:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb46;
    goto done;
  }
  r3 = 0x20000118;
  s14 = F(M(r3));
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x200001d8;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    s12 = F(0x372ec33e);
  }
  if (C != 0) {
    s12 = F(0x36e90453);
  }
  s14 = s14 * s12;
A1cb6a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6a;
    goto done;
  }
  s15 = s14 * s15;
A1cb6e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6e;
    goto done;
  }
  s14 = F(0x47bb8000);
  s15 = s15 * s14;
  s14 = F(0x483b8000);
  s15 = fminf(s15, s14);
  M(r1) = U(s15);
  s15 = s15 * s13;
  s14 = F(0x48ea6000);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  s15 = (float)U(s15);
  s15 = fminf(s15, s14);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  goto done;
A1cba0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cba0;
    goto done;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x2000d72c;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
  s15 = F(M(r3));
  r3 = 0x20000324;
  s14 = s14 - s15;
  goto A1cb38;
A1cbb8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cbb8;
    goto done;
  }
  s15 = F(0x0);
  goto A1cb6e;
A1d08c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d08c;
    goto done;
  }
  r3 = 0x2000010c;
  r5 = 0x200001dc;
  s15 = F(M(r3));
  fc = (s15 > 0.0) - (s15 < 0.0);
  C = fc;
  L = C + 1;
  H = 1;
  s16 = F(r0);
  if (C == 0) {
    goto A1d1c2;
  }
  r3 = M(r5 + 0);
  s14 = F(0x3f800000);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  s15 = (C == 0) ? s14 : s15;
A1d0b6:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d0b6;
    goto done;
  }
  s16 = (float)U(s16);
  r4 = 0x2000d4ac;
  s16 = s16 * s15;
  s15 = F(0x437f0000);
  s16 = fminf(s16, s15);
  if (r1 != 0)
    goto A1d0dc;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s16, 0)));
  r0 = 0x20000120;
  r1 = U(s15);
  s0 = curve(t, r0, r1);
  M(r4) = U(s0);
A1d0dc:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d0dc;
    goto done;
  }
  r3 = M(r5 + 0);
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d0f4;
  }
  r2 = 0x20000324;
  s14 = F(0x40400000);
  s15 = F(M(r2));
  s15 = s15 * s14;
  M(r4) = U(s15);
A1d0f4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d0f4;
    goto done;
  }
  s15 = F(M(r4));
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  s13 = F(0x3909421f);
  r2 = 0x20000194;
  s14 = s13 / s15;
  s13 = F(0x38cde32e);
  r1 = 0x20000118;
  M(r2) = U(s14);
  s14 = s13 / s15;
  r2 = 0x20000188;
  s13 = F(0x3bbba866);
  M(r2) = U(s14);
  if (C == 0) {
    r2 = 0x20000324;
  }
  if (C == 0) {
    r2 = M(r2 + 0);
  }
  if (C == 0) {
    M(r4 + 0) = r2;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  s15 = F(M(r4));
  r2 = 0x2000014c;
  s14 = s13 / s15;
  s13 = F(0x3bdbd3e5);
  M(r1) = U(s15);
  M(r2) = U(s14);
  s14 = s13 / s15;
  r2 = 0x20000158;
  s13 = F(0x38f7109d);
  M(r2) = U(s14);
  s14 = s13 / s15;
  r2 = 0x20000418;
  M(r2) = U(s14);
  r2 = 0x20000228;
  r2 = M(r2 + 0);
  if (C != 0) {
    goto A1d18e;
  }
  r3 = r2 - (2000);
  s15 = F(r2);
  s18 = F(0x43000000);
  r3 = r3 << (1);
  C = (int32_t)r3;
  s0 = (float)(int32_t)U(s15) * 0x1p-0f;
  s18 = s18 - s16;
  s1 = F(0x44700000);
  s17 = F(r3);
  s17 = (float)(int32_t)U(s17) * 0x1p-8f;
  s0 = fmaf(s18, s17, s0);
  s0 = fmodf(s0, s1);
  s0 = fmaf(s18, s17, -s0);
  r3 = 0x2000d72c;
  M(r3) = U(s0);
A1d18e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d18e;
    goto done;
  }
  r3 = 0x2000d686;
  r3 = BYTE(r3 + 0);
  if (r3 == 0)
    goto A1d1b6;
  s15 = F(0x43000000);
  r3 = 0x2000d724;
  fc = (s16 > s15) - (s16 < s15);
  r2 = M(r3 + 0);
  r3 = 0x2000d72c;
  C = fc;
  L = C + 1;
  H = 1;
  M(r3 + 0) = r2;
  r3 = 0x20000324;
  if (C < 0) {
    r2 = 1073741824;
  }
  if (C >= 0) {
    r2 = 1082130432;
  }
  M(r3 + 0) = r2;
A1d1b6:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d1b6;
    goto done;
  }
  goto A1caac;
A1d1c2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d1c2;
    goto done;
  }
  s15 = F(0x3f800000);
  goto A1d0b6;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1daa4(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001c200, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1dada;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1daec;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1dad0;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C > 0) {
    goto A1dac2;
  }
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  if (C > 0) {
    goto A1dac8;
  }
  goto done;
A1dac2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dac2;
    goto done;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1dad2;
  }
  goto done;
A1dac8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dac8;
    goto done;
  }
  r3 = 0x2000c6d0;
  r2 = 1000;
A1dace:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dace;
    goto done;
  }
  M(r3 + 0) = r2;
A1dad0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dad0;
    goto done;
  }
  goto done;
A1dad2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dad2;
    goto done;
  }
  r3 = 0x2000c6d0;
  r2 = 1500;
  goto A1dace;
A1dada:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dada;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  r3 = r3 - (1);
  C = (int32_t)r3;
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (L > H) {
    goto A1dad0;
  }
  r3 = 0x2000c6d0;
  r2 = 1200;
  goto A1dace;
A1daec:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1daec;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1dafa;
  }
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1dad2;
  }
  goto done;
A1dafa:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dafa;
    goto done;
  }
  r3 = 0x2000c6d0;
  r2 = 770;
  goto A1dace;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d368(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001c400, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r1 = 0x20000650;
  r3 = 0;
  C = (int32_t)r3;
  r2 = r1;
A1d36e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d36e;
    goto done;
  }
  s15 = F(M(r1));
  r1 += 4;
  fc = (s15 > s0) - (s15 < s0);
  C = fc;
  L = C + 1;
  H = 1;
  if (C <= 0) {
    goto A1d3bc;
  }
A1d37e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d37e;
    goto done;
  }
  r1 = r2 + (r3 << 2);
  s15 = F(r3);
  s14 = F(M(r1));
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s13 = F(M(r1 + -4));
  s0 = s14 - s0;
  s14 = s14 - s13;
  s13 = s0 / s14;
  s14 = F(0x41cc0000);
  s15 = s15 - s13;
  s15 = s15 * s14;
  s14 = F(0x437f0000);
  s15 = fminf(s15, s14);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  r0 = U(s15);
  goto done;
A1d3bc:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d3bc;
    goto done;
  }
  r3 = r3 + (1);
  C = (int32_t)r3;
  L = r3;
  H = 11;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d36e;
  }
  goto A1d37e;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d930(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001c600, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r3 = 1;
  C = (int32_t)r3;
  r2 = 0x2000d5d8;
  M(r2 + 0) = r3;
  r2 = 0x2000d5dc;
  M(r2 + 0) = r3;
  r2 = 0;
  C = (int32_t)r2;
  r3 = 0x2000d6c4;
  M(r3 + 0) = r2;
  r3 = 0x20000118;
  r2 = M(r3 + 0);
  r3 = 0x20000114;
  M(r3 + 0) = r2;
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d800(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001c800, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1d800;
A1caac:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1caac;
    goto done;
  }
  r3 = 0x2000d6f4;
  s13 = F(0x41400000);
  s15 = F(0x3d4ccccd);
  s14 = F(M(r3));
  r2 = 0x24022a4c;
  fc = (s14 > s15) - (s14 < s15);
  r3 = 0x24022a50;
  r1 = 0x24022a58;
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A1cb16;
  }
  r0 = 0x200004e8;
  s15 = F(0x46960000);
  s14 = F(M(r0));
  r0 = 1061158912;
  s14 = s14 * s15;
  M(r3 + 0) = r0;
  r3 = 0x2000d548;
  s15 = s14 * s13;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  s15 = F(0x45bb8000);
  s14 = fmax(s14, s15);
  s15 = F(M(r3));
  r3 = 0x200004fc;
  M(r1) = U(s14);
  s14 = F(M(r3));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  s14 = F(0x3f34fdf4);
  s15 = s15 * s14;
  M(r3) = U(s15);
  goto done;
A1cb16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb16;
    goto done;
  }
  r0 = 0x2000d670;
  r0 = M(r0 + 0);
  M(r3 + 0) = r0;
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cb46;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cba0;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1cbb8;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x20000118;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
A1cb38:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb38;
    goto done;
  }
  s15 = F(M(r3));
  s12 = F(0x36aec33e);
  s15 = s15 * s12;
  goto A1cb6a;
A1cb46:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb46;
    goto done;
  }
  r3 = 0x20000118;
  s14 = F(M(r3));
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x200001d8;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    s12 = F(0x372ec33e);
  }
  if (C != 0) {
    s12 = F(0x36e90453);
  }
  s14 = s14 * s12;
A1cb6a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6a;
    goto done;
  }
  s15 = s14 * s15;
A1cb6e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6e;
    goto done;
  }
  s14 = F(0x47bb8000);
  s15 = s15 * s14;
  s14 = F(0x483b8000);
  s15 = fminf(s15, s14);
  M(r1) = U(s15);
  s15 = s15 * s13;
  s14 = F(0x48ea6000);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  s15 = (float)U(s15);
  s15 = fminf(s15, s14);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  goto done;
A1cba0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cba0;
    goto done;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x2000d72c;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
  s15 = F(M(r3));
  r3 = 0x20000324;
  s14 = s14 - s15;
  goto A1cb38;
A1cbb8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cbb8;
    goto done;
  }
  s15 = F(0x0);
  goto A1cb6e;
A1d6a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d6a4;
    goto done;
  }
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  r1 = r0;
  if (L > H) {
    r1 = r0;
  }
  if (L <= H) {
    r1 = 0;
  }
  r5 = 0x2000d548;
  r0 = 0x20000214;
  r6 = 0x200004fc;
  r4 = 0x2000d6f4;
  sp = sp - (8);
  s16 = F(0x437f0000);
  M(sp + 4) = r1;
  s0 = curve(t, r0, r1);
  s14 = F(0x3f4ccccd);
  s15 = F(M(r5));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  r1 = M(sp + 4);
  r0 = 0x20000214;
  s0 = s15 * s0;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s14 = F(M(r5));
  s15 = F(M(r6));
  s14 = s14 * s16;
  M(r4) = U(s0);
  s0 = fmax(s0, s15);
  r3 = 0x24022934;
  r1 = M(sp + 4);
  s0 = s0 * s14;
  r0 = 0x200001ec;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r5));
  r3 = 0x2000c4f0;
  s15 = s15 * s16;
  r1 = M(sp + 4);
  r0 = 0x20000548;
  s0 = s15 * s0;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r6));
  r1 = 0;
  C = (int32_t)r1;
  r3 = 0x20000544;
  fc = (s15 > 0.0) - (s15 < 0.0);
  r2 = 0x2000d700;
  M(r3) = U(s0);
  r3 = 0x200004f8;
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto A1d760;
  }
  s14 = F(M(r4));
  fc = (s14 > 0.0) - (s14 < 0.0);
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto A1d760;
  }
  M(r3 + 0) = r1;
  M(r2 + 0) = r1;
A1d752:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d752;
    goto done;
  }
  sp = sp + (8);
  goto A1caac;
A1d760:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d760;
    goto done;
  }
  s14 = F(M(r4));
  r1 = 1065353216;
  s13 = F(0x38d1b717);
  fc = (s15 > s14) - (s15 < s14);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s15 = s15 + s13;
  }
  if (C >= 0) {
    M(r3 + 0) = r1;
  }
  if (C < 0) {
    s14 = s14 + s13;
  }
  if (C < 0) {
    M(r2 + 0) = r1;
  }
  if (C >= 0) {
    s13 = s14 / s15;
  }
  if (C < 0) {
    s13 = s15 / s14;
  }
  if (C >= 0) {
    M(r2) = U(s13);
  }
  if (C < 0) {
    M(r3) = U(s13);
  }
  goto A1d752;
A1d800:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d800;
    goto done;
  }
  r1 = r0;
  r0 = 0x20000500;
  s0 = curve(t, r0, r1);
  r3 = 0x200004fc;
  M(r3) = U(s0);
  r3 = 0x200004f8;
  M(r3) = U(s0);
  r3 = 0x24022938;
  r0 = BYTE(r3 + 92);
  goto A1d6a4;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d018(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001ca00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r1 = r0;
  M(sp + 4) = r0;
  r0 = 0x200003ac;
  s0 = curve(t, r0, r1);
  r3 = 0x20000380;
  r1 = M(sp + 4);
  r0 = 0x200003cc;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x2000d5c8;
  r2 = 1082130432;
  r1 = M(sp + 4);
  M(r3) = U(s0);
  r3 = 0x200003c8;
  r0 = 0x20000398;
  M(r3 + 0) = r2;
  s0 = curve(t, r0, r1);
  r3 = 0x2000037c;
  r2 = 0x3ecccccd;
  M(r3) = U(s0);
  r3 = 0x2000d5d4;
  M(r3 + 0) = r2;
  r3 = 0x20000414;
  r2 = 0x3951b717;
  M(r3 + 0) = r2;
  sp = sp + (12);
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d6a4(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001cc00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1d6a4;
A1caac:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1caac;
    goto done;
  }
  r3 = 0x2000d6f4;
  s13 = F(0x41400000);
  s15 = F(0x3d4ccccd);
  s14 = F(M(r3));
  r2 = 0x24022a4c;
  fc = (s14 > s15) - (s14 < s15);
  r3 = 0x24022a50;
  r1 = 0x24022a58;
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A1cb16;
  }
  r0 = 0x200004e8;
  s15 = F(0x46960000);
  s14 = F(M(r0));
  r0 = 1061158912;
  s14 = s14 * s15;
  M(r3 + 0) = r0;
  r3 = 0x2000d548;
  s15 = s14 * s13;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  s15 = F(0x45bb8000);
  s14 = fmax(s14, s15);
  s15 = F(M(r3));
  r3 = 0x200004fc;
  M(r1) = U(s14);
  s14 = F(M(r3));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  s14 = F(0x3f34fdf4);
  s15 = s15 * s14;
  M(r3) = U(s15);
  goto done;
A1cb16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb16;
    goto done;
  }
  r0 = 0x2000d670;
  r0 = M(r0 + 0);
  M(r3 + 0) = r0;
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cb46;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cba0;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1cbb8;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x20000118;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
A1cb38:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb38;
    goto done;
  }
  s15 = F(M(r3));
  s12 = F(0x36aec33e);
  s15 = s15 * s12;
  goto A1cb6a;
A1cb46:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb46;
    goto done;
  }
  r3 = 0x20000118;
  s14 = F(M(r3));
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x200001d8;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    s12 = F(0x372ec33e);
  }
  if (C != 0) {
    s12 = F(0x36e90453);
  }
  s14 = s14 * s12;
A1cb6a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6a;
    goto done;
  }
  s15 = s14 * s15;
A1cb6e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6e;
    goto done;
  }
  s14 = F(0x47bb8000);
  s15 = s15 * s14;
  s14 = F(0x483b8000);
  s15 = fminf(s15, s14);
  M(r1) = U(s15);
  s15 = s15 * s13;
  s14 = F(0x48ea6000);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  s15 = (float)U(s15);
  s15 = fminf(s15, s14);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  goto done;
A1cba0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cba0;
    goto done;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x2000d72c;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
  s15 = F(M(r3));
  r3 = 0x20000324;
  s14 = s14 - s15;
  goto A1cb38;
A1cbb8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cbb8;
    goto done;
  }
  s15 = F(0x0);
  goto A1cb6e;
A1d6a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d6a4;
    goto done;
  }
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  r1 = r0;
  if (L > H) {
    r1 = r0;
  }
  if (L <= H) {
    r1 = 0;
  }
  r5 = 0x2000d548;
  r0 = 0x20000214;
  r6 = 0x200004fc;
  r4 = 0x2000d6f4;
  sp = sp - (8);
  s16 = F(0x437f0000);
  M(sp + 4) = r1;
  s0 = curve(t, r0, r1);
  s14 = F(0x3f4ccccd);
  s15 = F(M(r5));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  r1 = M(sp + 4);
  r0 = 0x20000214;
  s0 = s15 * s0;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s14 = F(M(r5));
  s15 = F(M(r6));
  s14 = s14 * s16;
  M(r4) = U(s0);
  s0 = fmax(s0, s15);
  r3 = 0x24022934;
  r1 = M(sp + 4);
  s0 = s0 * s14;
  r0 = 0x200001ec;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r5));
  r3 = 0x2000c4f0;
  s15 = s15 * s16;
  r1 = M(sp + 4);
  r0 = 0x20000548;
  s0 = s15 * s0;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r6));
  r1 = 0;
  C = (int32_t)r1;
  r3 = 0x20000544;
  fc = (s15 > 0.0) - (s15 < 0.0);
  r2 = 0x2000d700;
  M(r3) = U(s0);
  r3 = 0x200004f8;
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto A1d760;
  }
  s14 = F(M(r4));
  fc = (s14 > 0.0) - (s14 < 0.0);
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto A1d760;
  }
  M(r3 + 0) = r1;
  M(r2 + 0) = r1;
A1d752:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d752;
    goto done;
  }
  sp = sp + (8);
  goto A1caac;
A1d760:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d760;
    goto done;
  }
  s14 = F(M(r4));
  r1 = 1065353216;
  s13 = F(0x38d1b717);
  fc = (s15 > s14) - (s15 < s14);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s15 = s15 + s13;
  }
  if (C >= 0) {
    M(r3 + 0) = r1;
  }
  if (C < 0) {
    s14 = s14 + s13;
  }
  if (C < 0) {
    M(r2 + 0) = r1;
  }
  if (C >= 0) {
    s13 = s14 / s15;
  }
  if (C < 0) {
    s13 = s15 / s14;
  }
  if (C >= 0) {
    M(r2) = U(s13);
  }
  if (C < 0) {
    M(r3) = U(s13);
  }
  goto A1d752;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d338(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001ce00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1d338;
A1d224:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d224;
    goto done;
  }
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ba;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2e4;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x2000d5c4;
  r3 = BYTE(r3 + 0);
  if (r3 != 0)
    goto A1d250;
A1d23a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d23a;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
A1d246:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d246;
    goto done;
  }
  s14 = F(M(r3));
  s13 = F(0x36aec33e);
  goto A1d274;
A1d250:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d250;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2a4;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d23a;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x20000228;
  s13 = F(0x37aec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
A1d274:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d274;
    goto done;
  }
  s14 = s14 * s13;
  s15 = s15 * s14;
A1d27c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d27c;
    goto done;
  }
  s14 = F(0x43fa0000);
  r2 = 0x2000d6c8;
  s15 = s15 * s14;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  r3 = U(s15);
  L = r3;
  H = 80;
  C = (int32_t)(L - H);
  if (L > H) {
    r1 = 80;
  }
  if (L <= H) {
    M(r2 + 0) = r3;
  }
  if (L > H) {
    M(r2 + 0) = r1;
  }
  r2 = M(r2 + 0);
  r3 = (r3 << 1) - (r2);
  r2 = 0x2000d6cc;
  M(r2 + 0) = r3;
  goto done;
A1d2a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2a4;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x36e90453);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2ba:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ba;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ce;
  }
  r3 = r3 - (2);
  C = (int32_t)r3;
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto A1d2a4;
  }
A1d2c8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2c8;
    goto done;
  }
  s15 = F(0x0);
  goto A1d27c;
A1d2ce:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ce;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x372ec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2e4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2e4;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x2000d72c;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  r3 = 0x20000324;
  s15 = s15 - s14;
  goto A1d246;
A1d338:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d338;
    goto done;
  }
  r1 = 0;
  C = (int32_t)r1;
  r0 = fn1d08c(t, r0, r1, r2, r3, &s0);
  r3 = 0;
  C = (int32_t)r3;
  r2 = 0x2000d6c0;
  M(r2 + 0) = r3;
  r2 = 0x2000d5c4;
  BYTE(r2 + 0) = r3;
  goto A1d224;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d54c(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001d000, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  s15 = F(r0);
  s14 = F(0x3b808081);
  r3 = 0x2000d6d4;
  r1 = r0;
  s15 = (float)U(s15);
  s15 = s15 * s14;
  r4 = r0;
  r0 = 0x200003f4;
  r6 = 0x20000424;
  r5 = 0x200001ac;
  M(r3) = U(s15);
  s0 = curve(t, r0, r1);
  r3 = 0x2000d5fc;
  r1 = r4;
  r0 = 0x20000440;
  s17 = F(0x3f800000);
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r1 = r4;
  r0 = 0x2000042c;
  s16 = F(0x3889421f);
  M(r6) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r6));
  r1 = r4;
  r3 = 0x20000428;
  s15 = s15 * s16;
  r0 = 0x200002f4;
  r6 = 0x20000264;
  M(r3) = U(s0);
  M(r5) = U(s15);
  s15 = s17 / s0;
  M(r5 + 8) = U(s0);
  M(r5 + 4) = U(s15);
  s0 = curve(t, r0, r1);
  r1 = r4;
  r0 = 0x20000468;
  M(r6) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r6));
  r1 = r4;
  r3 = 0x200000a8;
  s15 = s15 * s16;
  r0 = 0x200002e0;
  M(r3) = U(s0);
  r3 = 0x20000140;
  M(r5 + 8) = U(s0);
  M(r3) = U(s15);
  s15 = s17 / s0;
  M(r5 + 4) = U(s15);
  s0 = curve(t, r0, r1);
  s16 = -s16 * s0;
  r3 = 0x20000260;
  M(r3) = U(s0);
  s0 = s16;
  s0 = tape_exp(s0);
  r3 = 0x20000258;
  M(r3) = U(s0);
  s0 = F(0x3f000000);
  s0 = s16 * s0;
  s0 = tape_exp(s0);
  r3 = 0x2000025c;
  r1 = r4;
  r0 = 0x200000e4;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s0 = s0 + s17;
  r3 = 0x2000d4a8;
  r1 = r4;
  r0 = 0x200000f8;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s0 = s0 + s17;
  r3 = 0x2000d4a4;
  M(r3) = U(s0);
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d834(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001d200, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1d834;
A1caac:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1caac;
    goto done;
  }
  r3 = 0x2000d6f4;
  s13 = F(0x41400000);
  s15 = F(0x3d4ccccd);
  s14 = F(M(r3));
  r2 = 0x24022a4c;
  fc = (s14 > s15) - (s14 < s15);
  r3 = 0x24022a50;
  r1 = 0x24022a58;
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A1cb16;
  }
  r0 = 0x200004e8;
  s15 = F(0x46960000);
  s14 = F(M(r0));
  r0 = 1061158912;
  s14 = s14 * s15;
  M(r3 + 0) = r0;
  r3 = 0x2000d548;
  s15 = s14 * s13;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  s15 = F(0x45bb8000);
  s14 = fmax(s14, s15);
  s15 = F(M(r3));
  r3 = 0x200004fc;
  M(r1) = U(s14);
  s14 = F(M(r3));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  s14 = F(0x3f34fdf4);
  s15 = s15 * s14;
  M(r3) = U(s15);
  goto done;
A1cb16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb16;
    goto done;
  }
  r0 = 0x2000d670;
  r0 = M(r0 + 0);
  M(r3 + 0) = r0;
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cb46;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cba0;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1cbb8;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x20000118;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
A1cb38:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb38;
    goto done;
  }
  s15 = F(M(r3));
  s12 = F(0x36aec33e);
  s15 = s15 * s12;
  goto A1cb6a;
A1cb46:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb46;
    goto done;
  }
  r3 = 0x20000118;
  s14 = F(M(r3));
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x200001d8;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    s12 = F(0x372ec33e);
  }
  if (C != 0) {
    s12 = F(0x36e90453);
  }
  s14 = s14 * s12;
A1cb6a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6a;
    goto done;
  }
  s15 = s14 * s15;
A1cb6e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6e;
    goto done;
  }
  s14 = F(0x47bb8000);
  s15 = s15 * s14;
  s14 = F(0x483b8000);
  s15 = fminf(s15, s14);
  M(r1) = U(s15);
  s15 = s15 * s13;
  s14 = F(0x48ea6000);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  s15 = (float)U(s15);
  s15 = fminf(s15, s14);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  goto done;
A1cba0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cba0;
    goto done;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x2000d72c;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
  s15 = F(M(r3));
  r3 = 0x20000324;
  s14 = s14 - s15;
  goto A1cb38;
A1cbb8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cbb8;
    goto done;
  }
  s15 = F(0x0);
  goto A1cb6e;
A1d834:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d834;
    goto done;
  }
  L = r0;
  H = 2;
  C = (int32_t)(L - H);
  r4 = r0;
  if (L > H) {
    r4 = r0;
  }
  if (L <= H) {
    r4 = 0;
  }
  r0 = 0x20000200;
  r1 = r4;
  s0 = curve(t, r0, r1);
  r3 = 0x2000d670;
  r1 = r4;
  r0 = 0x20000308;
  M(r3) = U(s0);
  r3 = 0x2000d66c;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x20000278;
  s15 = F(0xb889421f);
  M(r3) = U(s0);
  r3 = 0x2000026c;
  M(r3) = U(s0);
  s0 = s0 * s15;
  s0 = tape_exp(s0);
  r3 = 0x20000274;
  r2 = 0x3f7fdf3b;
  M(r3) = U(s0);
  r3 = 0x20000490;
  M(r3 + 0) = r2;
  goto A1caac;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1db10(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001d400, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1db10;
A1d224:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d224;
    goto done;
  }
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ba;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2e4;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x2000d5c4;
  r3 = BYTE(r3 + 0);
  if (r3 != 0)
    goto A1d250;
A1d23a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d23a;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
A1d246:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d246;
    goto done;
  }
  s14 = F(M(r3));
  s13 = F(0x36aec33e);
  goto A1d274;
A1d250:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d250;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2a4;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d23a;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x20000228;
  s13 = F(0x37aec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
A1d274:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d274;
    goto done;
  }
  s14 = s14 * s13;
  s15 = s15 * s14;
A1d27c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d27c;
    goto done;
  }
  s14 = F(0x43fa0000);
  r2 = 0x2000d6c8;
  s15 = s15 * s14;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  r3 = U(s15);
  L = r3;
  H = 80;
  C = (int32_t)(L - H);
  if (L > H) {
    r1 = 80;
  }
  if (L <= H) {
    M(r2 + 0) = r3;
  }
  if (L > H) {
    M(r2 + 0) = r1;
  }
  r2 = M(r2 + 0);
  r3 = (r3 << 1) - (r2);
  r2 = 0x2000d6cc;
  M(r2 + 0) = r3;
  goto done;
A1d2a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2a4;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x36e90453);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2ba:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ba;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ce;
  }
  r3 = r3 - (2);
  C = (int32_t)r3;
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto A1d2a4;
  }
A1d2c8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2c8;
    goto done;
  }
  s15 = F(0x0);
  goto A1d27c;
A1d2ce:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ce;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x372ec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2e4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2e4;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x2000d72c;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  r3 = 0x20000324;
  s15 = s15 - s14;
  goto A1d246;
A1db10:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1db10;
    goto done;
  }
  r3 = 0x200001dc;
  r2 = 0;
  C = (int32_t)r2;
  r3 = M(r3 + 0);
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  r5 = 0x2000d686;
  r4 = 0x2000c6cc;
  BYTE(r5 + 0) = r2;
  M(r4 + 0) = r2;
  if (C != 0) {
    goto A1dbea;
  }
  r1 = 1065353216;
  r6 = 0x20000408;
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  M(r6 + 0) = r1;
  if (C == 0) {
    goto A1dbd0;
  }
  L = r0;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1db5e;
  }
  L = r0;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1dbb2;
  }
  r3 = 1;
  C = (int32_t)r3;
  r2 = 0x200001d8;
  r0 = 0x3e8a3d71;
  M(r2 + 0) = r3;
  r2 = 0x20000268;
  M(r2 + 0) = r0;
  r0 = 1073741824;
  r2 = 0x20000324;
  M(r2 + 0) = r0;
  r2 = 0x200003e0;
  M(r2 + 0) = r3;
A1db50:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1db50;
    goto done;
  }
  r3 = 0x20000228;
  r2 = 38000;
  M(r3 + 0) = r2;
  r3 = 0x20000384;
  M(r3 + 0) = r1;
  goto A1dbb2;
A1db5e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1db5e;
    goto done;
  }
  r0 = 0x200001d8;
  M(r0 + 0) = r3;
  r3 = 1;
  C = (int32_t)r3;
  r0 = 0x2000d685;
  BYTE(r5 + 0) = r3;
  r5 = 0;
  C = (int32_t)r5;
  BYTE(r0 + 0) = r3;
  r0 = 0x2000d682;
  M(r4 + 0) = r3;
  BYTE(r0 + 0) = r2;
  r0 = 0x2000d683;
  BYTE(r0 + 0) = r2;
  r0 = 0x2000d680;
  BYTE(r0 + 0) = r2;
  r0 = 0x2000d681;
  BYTE(r0 + 0) = r3;
  r0 = 0x2000d740;
  M(r0 + 0) = r5;
  r0 = 0x200004b0;
  M(r0 + 0) = r1;
  r0 = 0x2000d67c;
  M(r0 + 0) = r2;
  r0 = 0x2000d684;
  BYTE(r0 + 0) = r2;
  r2 = 0x20000268;
  r0 = 0x3d8f5c29;
  M(r2 + 0) = r0;
  r0 = 1082130432;
  r2 = 0x20000324;
  M(r2 + 0) = r0;
  r2 = 0x200003e0;
  M(r2 + 0) = r3;
  r3 = 0x2000022c;
  r2 = 0x7fee0;
  M(r3 + 0) = r2;
  r3 = 0x20000384;
  M(r3 + 0) = r1;
  r3 = 0x200001e8;
  r2 = M(r3 + 0);
  r3 = 0x200001e4;
  M(r3 + 0) = r2;
A1dbb2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dbb2;
    goto done;
  }
  r3 = 0x24022938;
  r1 = 0;
  C = (int32_t)r1;
  r0 = BYTE(r3 + 93);
  r0 = fn1d08c(t, r0, r1, r2, r3, &s0);
  r0 = fn1daa4(t, r0, r1, r2, r3, &s0);
  r3 = 0x2000d5c4;
  r2 = 0;
  C = (int32_t)r2;
  BYTE(r3 + 0) = r2;
  goto A1d224;
A1dbd0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dbd0;
    goto done;
  }
  r3 = 0x200001d8;
  r2 = 2;
  C = (int32_t)r2;
  M(r3 + 0) = r2;
  r3 = 0x20000268;
  r2 = 0x3f1cbbc3;
  M(r3 + 0) = r2;
  r2 = 1082130432;
  r3 = 0x20000324;
  M(r3 + 0) = r2;
  r3 = 0x200003e0;
  M(r3 + 0) = r0;
  goto A1db50;
A1dbea:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dbea;
    goto done;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1dc22;
  }
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1dbb2;
  }
  r2 = 0x20000268;
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  r1 = 0x3f1cbbc3;
  r6 = 0x200001d8;
  M(r2 + 0) = r1;
  r2 = 0x20000408;
  r1 = 0x3fb33333;
  r4 = 0x200003e0;
  M(r2 + 0) = r1;
  r1 = 1065353216;
  r2 = 0x20000384;
  r5 = 0x20000228;
  if (C == 0) {
    goto A1dc72;
  }
  L = r0;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1dc64;
  }
  if (r0 != 0)
    goto A1dc16;
  r3 = 1;
  C = (int32_t)r3;
A1dc16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dc16;
    goto done;
  }
  M(r6 + 0) = r3;
  r3 = 20944;
  M(r5 + 0) = r3;
  r3 = 12;
  C = (int32_t)r3;
  goto A1dc4c;
A1dc22:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dc22;
    goto done;
  }
  r2 = 0x20000268;
  r1 = 0x3f1cbbc3;
  r5 = 0x200001d8;
  M(r2 + 0) = r1;
  r1 = 1065353216;
  r2 = 0x200003e0;
  r4 = 0x20000228;
  M(r2 + 0) = r3;
  r2 = 0x20000408;
  M(r2 + 0) = r1;
  r1 = 1069547520;
  r2 = 0x20000384;
  if (r0 == 0)
    goto A1dc52;
  L = r0;
  H = 2;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1dc5a;
  }
  r3 = 3;
  C = (int32_t)r3;
  M(r5 + 0) = r3;
  r3 = 52364;
A1dc4c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dc4c;
    goto done;
  }
  M(r4 + 0) = r3;
  M(r2 + 0) = r1;
  goto A1dbb2;
A1dc52:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dc52;
    goto done;
  }
  M(r5 + 0) = r3;
  r3 = 8728;
  goto A1dc4c;
A1dc5a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dc5a;
    goto done;
  }
  r3 = 2;
  C = (int32_t)r3;
  M(r5 + 0) = r3;
  r3 = 26182;
  goto A1dc4c;
A1dc64:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dc64;
    goto done;
  }
  r3 = 3;
  C = (int32_t)r3;
  M(r6 + 0) = r3;
  r3 = 31418;
  M(r5 + 0) = r3;
  r3 = 13;
  C = (int32_t)r3;
  goto A1dc4c;
A1dc72:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dc72;
    goto done;
  }
  M(r6 + 0) = r3;
  r3 = 31418;
  M(r5 + 0) = r3;
  r3 = 23;
  C = (int32_t)r3;
  goto A1dc4c;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1dcf4(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001d600, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1dcf4;
A1d224:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d224;
    goto done;
  }
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ba;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2e4;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x2000d5c4;
  r3 = BYTE(r3 + 0);
  if (r3 != 0)
    goto A1d250;
A1d23a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d23a;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
A1d246:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d246;
    goto done;
  }
  s14 = F(M(r3));
  s13 = F(0x36aec33e);
  goto A1d274;
A1d250:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d250;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2a4;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d23a;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x20000228;
  s13 = F(0x37aec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
A1d274:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d274;
    goto done;
  }
  s14 = s14 * s13;
  s15 = s15 * s14;
A1d27c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d27c;
    goto done;
  }
  s14 = F(0x43fa0000);
  r2 = 0x2000d6c8;
  s15 = s15 * s14;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  r3 = U(s15);
  L = r3;
  H = 80;
  C = (int32_t)(L - H);
  if (L > H) {
    r1 = 80;
  }
  if (L <= H) {
    M(r2 + 0) = r3;
  }
  if (L > H) {
    M(r2 + 0) = r1;
  }
  r2 = M(r2 + 0);
  r3 = (r3 << 1) - (r2);
  r2 = 0x2000d6cc;
  M(r2 + 0) = r3;
  goto done;
A1d2a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2a4;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x36e90453);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2ba:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ba;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ce;
  }
  r3 = r3 - (2);
  C = (int32_t)r3;
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto A1d2a4;
  }
A1d2c8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2c8;
    goto done;
  }
  s15 = F(0x0);
  goto A1d27c;
A1d2ce:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ce;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x372ec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2e4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2e4;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x2000d72c;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  r3 = 0x20000324;
  s15 = s15 - s14;
  goto A1d246;
A1dcf4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dcf4;
    goto done;
  }
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  r3 = 0x200001dc;
  if (C == 0) {
    goto A1dd92;
  }
  L = r0;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1dd54;
  }
  L = r0;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1dda0;
  }
  r2 = 0;
  C = (int32_t)r2;
  r1 = 0x2000d730;
  M(r1 + 0) = r2;
  r1 = 0x2000d724;
  M(r1 + 0) = r2;
  r1 = 1;
  C = (int32_t)r1;
  M(r3 + 0) = r1;
  r3 = 0x200003e0;
A1dd14:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dd14;
    goto done;
  }
  M(r3 + 0) = r1;
  r3 = 0x2000d4c4;
  M(r3 + 0) = r2;
  r3 = 0x2000d4c0;
  M(r3 + 0) = r2;
  r3 = 0xd01d4c00;
  r2 = 0x200001e0;
  M(r2 + 0) = r3;
  r2 = 0x200001e8;
  M(r2 + 0) = r3;
A1dd28:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dd28;
    goto done;
  }
  r3 = 0x24022510;
  r4 = 0x24022938;
  r0 = BYTE(r3 + 316);
  r0 = fn1cf04(t, r0, r1, r2, r3, &s0);
  r0 = BYTE(r4 + 96);
  r0 = fn1db10(t, r0, r1, r2, r3, &s0);
  r0 = BYTE(r4 + 93);
  r1 = 0;
  C = (int32_t)r1;
  r0 = fn1d08c(t, r0, r1, r2, r3, &s0);
  r3 = 0x2000d5c4;
  r2 = 0;
  C = (int32_t)r2;
  BYTE(r3 + 0) = r2;
  goto A1d224;
A1dd54:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dd54;
    goto done;
  }
  r2 = 3;
  C = (int32_t)r2;
  r1 = 1065353216;
  M(r3 + 0) = r2;
  r2 = 1;
  C = (int32_t)r2;
  r3 = 0x200003e0;
  M(r3 + 0) = r2;
  r3 = 0;
  C = (int32_t)r3;
  r2 = 0x2000d72c;
  M(r2 + 0) = r3;
  r2 = 0x2000d724;
  M(r2 + 0) = r3;
  r2 = 0x2000d728;
  M(r2 + 0) = r3;
  r2 = 0x2000d730;
  M(r2 + 0) = r3;
  r2 = 0x20000488;
  M(r2 + 0) = r1;
  r2 = 0x2000d4c4;
  M(r2 + 0) = r3;
  r2 = 0x2000d4c0;
  M(r2 + 0) = r3;
  r3 = 0xd01d4c00;
  r2 = 0x200001e0;
  M(r2 + 0) = r3;
  r2 = 0x200001e8;
  M(r2 + 0) = r3;
  r2 = 0;
  C = (int32_t)r2;
  r3 = 0x2000d67c;
A1dd8e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dd8e;
    goto done;
  }
  M(r3 + 0) = r2;
  goto A1dd28;
A1dd92:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dd92;
    goto done;
  }
  r2 = 0;
  C = (int32_t)r2;
  r1 = 0x2000d730;
  M(r1 + 0) = r2;
  r1 = 0x2000d724;
  M(r1 + 0) = r2;
  r1 = 2;
  C = (int32_t)r1;
  goto A1dd14;
A1dda0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1dda0;
    goto done;
  }
  r2 = 1;
  C = (int32_t)r2;
  goto A1dd8e;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1ce04(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001d800, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r1 = r0;
  M(sp + 4) = r0;
  r0 = 0x20000340;
  s0 = curve(t, r0, r1);
  r3 = 0x2000d534;
  r1 = M(sp + 4);
  r0 = 0x2000032c;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x20000328;
  r1 = M(sp + 4);
  r0 = 0x200004cc;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x2000d68c;
  r1 = M(sp + 4);
  r0 = 0x200004b8;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x200004ac;
  M(r3) = U(s0);
  sp = sp + (12);
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d7d4(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001da00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1d7d4;
A1caac:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1caac;
    goto done;
  }
  r3 = 0x2000d6f4;
  s13 = F(0x41400000);
  s15 = F(0x3d4ccccd);
  s14 = F(M(r3));
  r2 = 0x24022a4c;
  fc = (s14 > s15) - (s14 < s15);
  r3 = 0x24022a50;
  r1 = 0x24022a58;
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A1cb16;
  }
  r0 = 0x200004e8;
  s15 = F(0x46960000);
  s14 = F(M(r0));
  r0 = 1061158912;
  s14 = s14 * s15;
  M(r3 + 0) = r0;
  r3 = 0x2000d548;
  s15 = s14 * s13;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  s15 = F(0x45bb8000);
  s14 = fmax(s14, s15);
  s15 = F(M(r3));
  r3 = 0x200004fc;
  M(r1) = U(s14);
  s14 = F(M(r3));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  s14 = F(0x3f34fdf4);
  s15 = s15 * s14;
  M(r3) = U(s15);
  goto done;
A1cb16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb16;
    goto done;
  }
  r0 = 0x2000d670;
  r0 = M(r0 + 0);
  M(r3 + 0) = r0;
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cb46;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1cba0;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1cbb8;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x20000118;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
A1cb38:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb38;
    goto done;
  }
  s15 = F(M(r3));
  s12 = F(0x36aec33e);
  s15 = s15 * s12;
  goto A1cb6a;
A1cb46:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb46;
    goto done;
  }
  r3 = 0x20000118;
  s14 = F(M(r3));
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x200001d8;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    s12 = F(0x372ec33e);
  }
  if (C != 0) {
    s12 = F(0x36e90453);
  }
  s14 = s14 * s12;
A1cb6a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6a;
    goto done;
  }
  s15 = s14 * s15;
A1cb6e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cb6e;
    goto done;
  }
  s14 = F(0x47bb8000);
  s15 = s15 * s14;
  s14 = F(0x483b8000);
  s15 = fminf(s15, s14);
  M(r1) = U(s15);
  s15 = s15 * s13;
  s14 = F(0x48ea6000);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  s15 = (float)U(s15);
  s15 = fminf(s15, s14);
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  M(r2) = U(s15);
  goto done;
A1cba0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cba0;
    goto done;
  }
  r3 = 0x20000228;
  s14 = F(M(r3));
  r3 = 0x2000d72c;
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
  s15 = F(M(r3));
  r3 = 0x20000324;
  s14 = s14 - s15;
  goto A1cb38;
A1cbb8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cbb8;
    goto done;
  }
  s15 = F(0x0);
  goto A1cb6e;
A1d6a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d6a4;
    goto done;
  }
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  r1 = r0;
  if (L > H) {
    r1 = r0;
  }
  if (L <= H) {
    r1 = 0;
  }
  r5 = 0x2000d548;
  r0 = 0x20000214;
  r6 = 0x200004fc;
  r4 = 0x2000d6f4;
  sp = sp - (8);
  s16 = F(0x437f0000);
  M(sp + 4) = r1;
  s0 = curve(t, r0, r1);
  s14 = F(0x3f4ccccd);
  s15 = F(M(r5));
  r3 = 0x2000c640;
  s15 = s15 * s14;
  r1 = M(sp + 4);
  r0 = 0x20000214;
  s0 = s15 * s0;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s14 = F(M(r5));
  s15 = F(M(r6));
  s14 = s14 * s16;
  M(r4) = U(s0);
  s0 = fmax(s0, s15);
  r3 = 0x24022934;
  r1 = M(sp + 4);
  s0 = s0 * s14;
  r0 = 0x200001ec;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r5));
  r3 = 0x2000c4f0;
  s15 = s15 * s16;
  r1 = M(sp + 4);
  r0 = 0x20000548;
  s0 = s15 * s0;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(M(r6));
  r1 = 0;
  C = (int32_t)r1;
  r3 = 0x20000544;
  fc = (s15 > 0.0) - (s15 < 0.0);
  r2 = 0x2000d700;
  M(r3) = U(s0);
  r3 = 0x200004f8;
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto A1d760;
  }
  s14 = F(M(r4));
  fc = (s14 > 0.0) - (s14 < 0.0);
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto A1d760;
  }
  M(r3 + 0) = r1;
  M(r2 + 0) = r1;
A1d752:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d752;
    goto done;
  }
  sp = sp + (8);
  goto A1caac;
A1d760:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d760;
    goto done;
  }
  s14 = F(M(r4));
  r1 = 1065353216;
  s13 = F(0x38d1b717);
  fc = (s15 > s14) - (s15 < s14);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s15 = s15 + s13;
  }
  if (C >= 0) {
    M(r3 + 0) = r1;
  }
  if (C < 0) {
    s14 = s14 + s13;
  }
  if (C < 0) {
    M(r2 + 0) = r1;
  }
  if (C >= 0) {
    s13 = s14 / s15;
  }
  if (C < 0) {
    s13 = s15 / s14;
  }
  if (C >= 0) {
    M(r2) = U(s13);
  }
  if (C < 0) {
    M(r3) = U(s13);
  }
  goto A1d752;
A1d7d4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d7d4;
    goto done;
  }
  r1 = r0;
  r0 = 0x20000354;
  s0 = curve(t, r0, r1);
  r3 = 0x2000d548;
  M(r3) = U(s0);
  r3 = 0x24022938;
  r0 = BYTE(r3 + 92);
  goto A1d6a4;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1cf04(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001dc00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  sp = sp - (12);
  r1 = r0;
  s16 = F(0xb889421f);
  M(sp + 4) = r0;
  r0 = 0x2000027c;
  s0 = curve(t, r0, r1);
  r3 = 0x20000254;
  r4 = 0x20000230;
  M(r3) = U(s0);
  s0 = s0 * s16;
  s0 = tape_exp(s0);
  r3 = 0x20000240;
  r1 = M(sp + 4);
  r0 = 0x20000290;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  M(r4) = U(s0);
  s0 = s0 * s16;
  s0 = tape_exp(s0);
  r3 = 0x20000244;
  r1 = M(sp + 4);
  r0 = 0x200002a4;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x20000234;
  r5 = 0x2000024c;
  M(r3) = U(s0);
  s0 = F(M(r4));
  r4 = 0x20000248;
  s0 = s0 * s16;
  s0 = tape_exp(s0);
  r1 = M(sp + 4);
  r0 = 0x200002b8;
  M(r4) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x20000238;
  M(r3) = U(s0);
  s0 = s0 * s16;
  s0 = tape_exp(s0);
  r1 = M(sp + 4);
  r0 = 0x200002cc;
  M(r5) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x2000023c;
  M(r3) = U(s0);
  s0 = s0 * s16;
  s0 = tape_exp(s0);
  r3 = 0x20000250;
  r2 = 1056964608;
  M(r3) = U(s0);
  r3 = 0x200003c4;
  M(r3 + 0) = r2;
  r2 = 0x200001dc;
  r2 = M(r2 + 0);
  L = r2;
  H = 2;
  C = (int32_t)(L - H);
  if (C > 0) {
    goto A1cfbe;
  }
  r2 = 0x3f7ff972;
  M(r5) = U(s0);
  M(r4 + 0) = r2;
  r2 = 0x3f666666;
  M(r3 + 0) = r2;
A1cfbe:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1cfbe;
    goto done;
  }
  sp = sp + (12);
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1ce68(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001de00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  s15 = F(r0);
  s14 = F(0x3b808081);
  r3 = 0x200000cc;
  s15 = (float)U(s15);
  s15 = s15 * s14;
  r1 = r0;
  M(sp + 4) = r0;
  r0 = 0x200000d0;
  M(r3) = U(s15);
  s0 = curve(t, r0, r1);
  r3 = 0x2000d494;
  r1 = M(sp + 4);
  r0 = 0x200000b8;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(0xb889421f);
  r3 = 0x200000b0;
  M(r3) = U(s0);
  s0 = s0 * s15;
  s0 = tape_exp(s0);
  r3 = 0x200000b4;
  r1 = M(sp + 4);
  r0 = 0x2000052c;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x2000d6e8;
  r1 = M(sp + 4);
  r0 = 0x200001bc;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x200001d0;
  M(r3) = U(s0);
  sp = sp + (12);
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1da0c(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001e000, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1da54;
  }
  r5 = 0x2000d670;
  r1 = 255;
  C = (int32_t)r1;
  r3 = 0x2000d66c;
  r2 = M(r5 + 0);
  r4 = 0x20000278;
  M(r3 + 0) = r2;
  r3 = 0x20000490;
  r2 = 0x3f7fdf3b;
  r0 = 0x20000200;
  M(r3 + 0) = r2;
  r2 = M(r4 + 0);
  r3 = 0x2000026c;
  M(r3 + 0) = r2;
  s0 = curve(t, r0, r1);
  r1 = 255;
  C = (int32_t)r1;
  r0 = 0x20000308;
  M(r5) = U(s0);
  s0 = curve(t, r0, r1);
  s15 = F(0xb889421f);
  M(r4) = U(s0);
A1da44:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1da44;
    goto done;
  }
  s0 = s15 * s0;
  s0 = tape_exp(s0);
  r3 = 0x20000274;
  M(r3) = U(s0);
A1da52:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1da52;
    goto done;
  }
  goto done;
A1da54:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1da54;
    goto done;
  }
  L = r0;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1da52;
  }
  r3 = 0x2000d66c;
  s0 = F(0xb889421f);
  r2 = M(r3 + 0);
  r3 = 0x2000d670;
  M(r3 + 0) = r2;
  r3 = 0x20000490;
  r2 = 0x3f7fff58;
  M(r3 + 0) = r2;
  r3 = 0x2000026c;
  s15 = F(M(r3));
  r3 = 0x20000278;
  M(r3) = U(s15);
  goto A1da44;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d3d0(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001e200, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  goto A1d3d0;
A1d224:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d224;
    goto done;
  }
  r3 = 0x200001dc;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ba;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2e4;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x2000d5c4;
  r3 = BYTE(r3 + 0);
  if (r3 != 0)
    goto A1d250;
A1d23a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d23a;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
A1d246:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d246;
    goto done;
  }
  s14 = F(M(r3));
  s13 = F(0x36aec33e);
  goto A1d274;
A1d250:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d250;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2a4;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d23a;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d2c8;
  }
  r3 = 0x20000228;
  s13 = F(0x37aec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
A1d274:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d274;
    goto done;
  }
  s14 = s14 * s13;
  s15 = s15 * s14;
A1d27c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d27c;
    goto done;
  }
  s14 = F(0x43fa0000);
  r2 = 0x2000d6c8;
  s15 = s15 * s14;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  r3 = U(s15);
  L = r3;
  H = 80;
  C = (int32_t)(L - H);
  if (L > H) {
    r1 = 80;
  }
  if (L <= H) {
    M(r2 + 0) = r3;
  }
  if (L > H) {
    M(r2 + 0) = r1;
  }
  r2 = M(r2 + 0);
  r3 = (r3 << 1) - (r2);
  r2 = 0x2000d6cc;
  M(r2 + 0) = r3;
  goto done;
A1d2a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2a4;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x36e90453);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2ba:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ba;
    goto done;
  }
  r3 = 0x200001d8;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d2ce;
  }
  r3 = r3 - (2);
  C = (int32_t)r3;
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto A1d2a4;
  }
A1d2c8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2c8;
    goto done;
  }
  s15 = F(0x0);
  goto A1d27c;
A1d2ce:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2ce;
    goto done;
  }
  r3 = 0x20000228;
  s13 = F(0x372ec33e);
  s15 = F(M(r3));
  r3 = 0x20000118;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  goto A1d274;
A1d2e4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d2e4;
    goto done;
  }
  r3 = 0x20000228;
  s15 = F(M(r3));
  r3 = 0x2000d72c;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = F(M(r3));
  r3 = 0x20000324;
  s15 = s15 - s14;
  goto A1d246;
A1d3d0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d3d0;
    goto done;
  }
  r6 = 0x200001dc;
  r4 = 0x24022938;
  r3 = M(r6 + 0);
  r5 = BYTE(r4 + 93);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d492;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d4ae;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d434;
  }
  r3 = 0x200001d8;
  r2 = M(r3 + 0);
  r3 = 0x2000d4ac;
  L = r2;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d4a2;
  }
  L = r2;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d48c;
  }
  L = r2;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1d414;
  }
  s15 = F(0x423fffff);
A1d3fe:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d3fe;
    goto done;
  }
  r2 = 0x20000228;
  s0 = s0 * s15;
  s15 = F(M(r2));
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s14 = s0 / s15;
  M(r3) = U(s14);
A1d414:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d414;
    goto done;
  }
  s0 = F(M(r3));
  s15 = F(0x3f8ccccd);
  s0 = fmax(s0, s15);
  s15 = F(0x40b00000);
  s0 = fminf(s0, s15);
  M(r3) = U(s0);
  r0 = fn1d368(t, r0, r1, r2, r3, &s0);
  BYTE(r4 + 93) = r0;
A1d434:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d434;
    goto done;
  }
  r1 = M(r6 + 0);
  r0 = BYTE(r4 + 93);
  r3 = r1 - (1);
  C = (int32_t)r3;
  r1 = 0u - r3;
  C = (int32_t)r1;
  r1 = (r3 == 0);
  r0 = fn1d08c(t, r0, r1, r2, r3, &s0);
  r2 = 1;
  C = (int32_t)r2;
  r3 = 0x2000d6c0;
  s14 = F(0x41400000);
  M(r3 + 0) = r2;
  r3 = 0x2000d5c4;
  BYTE(r3 + 0) = r2;
  r3 = BYTE(r4 + 93);
  r3 = r3 - (r5);
  C = (int32_t)r3;
  s15 = F(r3);
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s15 = fabsf(s15);
  fc = (s15 > s14) - (s15 < s14);
  C = fc;
  L = C + 1;
  H = 1;
  if (C <= 0) {
    goto A1d47c;
  }
  r3 = 0x2000d5d8;
  M(r3 + 0) = r2;
  r3 = 0x2000d5dc;
  M(r3 + 0) = r2;
  r2 = 0;
  C = (int32_t)r2;
  r3 = 0x2000d6c4;
  M(r3 + 0) = r2;
A1d47c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d47c;
    goto done;
  }
  r3 = 0x20000118;
  r2 = M(r3 + 0);
  r3 = 0x20000114;
  M(r3 + 0) = r2;
  goto A1d224;
A1d48c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d48c;
    goto done;
  }
  s15 = F(0x433fffff);
  goto A1d3fe;
A1d492:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d492;
    goto done;
  }
  r3 = 0x200001d8;
  r2 = M(r3 + 0);
  r3 = 0x2000d4ac;
  L = r2;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d4a8;
  }
  r2 = r2 - (2);
  C = (int32_t)r2;
  L = r2;
  H = 1;
  C = (int32_t)(L - H);
  if (L > H) {
    goto A1d414;
  }
A1d4a2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d4a2;
    goto done;
  }
  s15 = F(0x430fffff);
  goto A1d3fe;
A1d4a8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d4a8;
    goto done;
  }
  s15 = F(0x42bfffff);
  goto A1d3fe;
A1d4ae:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d4ae;
    goto done;
  }
  r2 = 0x20000324;
  s13 = F(0x433fffff);
  s14 = F(M(r2));
  r3 = 0x20000228;
  s15 = s13 / s14;
  r3 = M(r3 + 0);
  s14 = F(r3);
  r3 = r3 - (2000);
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
  s14 = fmaf(-s0, s15, s14);
  s15 = F(0x43000000);
  s14 = s14 * s15;
  s15 = F(r3);
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s13 = s14 / s15;
  s15 = F(0x42fe0000);
  s15 = s15 - s13;
  s15 = F((uint32_t)fmin(4294967295., fmaxf(s15, 0)));
  r3 = U(s15);
  BYTE(r4 + 93) = r3;
  goto A1d434;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1d960(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001e400, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r4 = 0x24022938;
  r0 = 0x20000200;
  r1 = BYTE(r4 + 95);
  s0 = curve(t, r0, r1);
  r3 = 0x2000d670;
  r1 = BYTE(r4 + 95);
  r0 = 0x20000308;
  M(r3) = U(s0);
  s0 = curve(t, r0, r1);
  r3 = 0x20000278;
  s15 = F(0xb889421f);
  M(r3) = U(s0);
  s0 = s0 * s15;
  s0 = tape_exp(s0);
  r3 = 0x20000274;
  r2 = 0x43340000;
  M(r3) = U(s0);
  r3 = 0x2000c4f0;
  M(r3 + 0) = r2;
  r2 = 0;
  C = (int32_t)r2;
  r3 = 0x24022934;
  M(r3 + 0) = r2;
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fncd8(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                      uint32_t r3, float *ret) {
  uint32_t sp = 0x2001e600, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r2 = 0x2000d4e0;
  s12 = F(0x3f77ef9e);
  s14 = F(M(r2));
  r3 = 0x200001d4;
  s14 = s14 * s12;
  s15 = F(0x3d010620);
  s13 = F(M(r3));
  r3 = r1 + (8);
  sp = sp - (100);
  s14 = fmaf(s13, s15, s14);
  s17 = F(0x3f800000);
  s19 = F(0x3ee0c49c);
  M(sp + 76) = r3;
  r3 = r0 + (8);
  s20 = F(0x3f6d7732);
  M(sp + 56) = r3;
  r3 = r0 + (136);
  s21 = F(0x3dcbfb16);
  M(sp + 92) = r3;
  r3 = 7;
  C = (int32_t)r3;
  s16 = F(0x3f7ff972);
  fp = 0x2000d6d8;
  sl = 0x2000d6e0;
  r9 = 0x2000d368;
  r1 = M(sp + 56);
  M(sp + 60) = r3;
  M(r2) = U(s14);
Ad3a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xd3a;
    goto done;
  }
  r2 = 0x2000d5b4;
  s12 = F(0x3f000000);
  r3 = 0x2000d584;
  s15 = F(M(r2));
  s6 = F(M(r3));
  s9 = F(M(r1 + -4));
  s15 = fmaf(s6, s20, s15);
  r0 = 0x2000d444;
  s9 = s14 * s9;
  r4 = 0x2000d59c;
  s8 = F(M(r0));
  s13 = F(M(r1 + -8));
  s10 = s9;
  s4 = F(M(r4));
  r1 = 0x2000d56c;
  s15 = fmaf(-s8, s20, s15);
  r5 = 0x2000d474;
  s10 = fmaf(s13, s14, s10);
  s7 = F(M(r1));
  s14 = s4;
  s3 = F(M(r5));
  r6 = 0x2000d3fc;
  r3 = 0x2000037c;
  s14 = fmaf(s7, s19, s14);
  s1 = F(M(r6));
  s15 = fmaf(-s3, s21, s15);
  s2 = F(M(r3));
  s10 = s10 * s12;
  r3 = 0x2000d584;
  r7 = 0x20000374;
  M(r3) = U(s7);
  r3 = 0x2000d520;
  s14 = fmaf(-s1, s19, s14);
  M(r1) = U(s10);
  s15 = fmaf(s10, s21, s15);
  M(r3) = U(s10);
  r3 = 0x2000d400;
  s13 = F(M(r7));
  r7 = 0x20000378;
  M(r2) = U(s4);
  s5 = s17 - s13;
  M(r3) = U(s14);
  s10 = s14 + s15;
  r3 = 0x2000d478;
  s11 = F(M(r7));
  M(r3) = U(s15);
  s12 = s10 * s12;
  r2 = 0x2000d3e4;
  r3 = 0x2000d5b8;
  s11 = s13 * s11;
  M(r4) = U(s6);
  M(r3) = U(s12);
  r3 = M(r2 + 0);
  s11 = fmaf(s5, s2, s11);
  M(r2) = U(s14);
  r2 = 0x2000d45c;
  M(r6 + 0) = r3;
  r3 = M(r2 + 0);
  M(r2) = U(s8);
  r2 = 0x2000d42c;
  M(r5 + 0) = r3;
  r3 = M(r2 + 0);
  M(fp + 4) = U(s9);
  M(r0 + 0) = r3;
  r3 = 0x20000114;
  M(r2) = U(s15);
  M(r7) = U(s11);
  M(fp) = U(s12);
  s14 = F(M(r3));
  r3 = 0x20000118;
  s9 = F(0x3ba3d70a);
  s10 = F(M(r3));
  r2 = 0x20000324;
  s15 = s14 - s10;
  r7 = 0x2000d670;
  s6 = F(M(r2));
  r2 = 0x20000490;
  s15 = fabsf(s15);
  s28 = F(M(r7));
  r7 = 0x20000274;
  s23 = F(0x3ba3d70a);
  fc = (s15 > s9) - (s15 < s9);
  s26 = F(M(r7));
  r7 = 0x200004f8;
  r1 = 0x20000270;
  C = fc;
  L = C + 1;
  H = 1;
  s25 = F(M(r7));
  r7 = 0x2000d4a8;
  r0 = 0x200004f4;
  if (C >= 0) {
    r3 = 0x2000047c;
  }
  if (C < 0) {
    s14 = s10;
  }
  r4 = 0x2000d49c;
  if (C >= 0) {
    s15 = F(M(r3));
  }
  r3 = 0x2000031c;
  if (C >= 0) {
    s9 = s17 - s15;
  }
  r5 = 0x2000d4a0;
  if (C >= 0) {
    s14 = s14 * s15;
  }
  s7 = F(M(r3));
  r3 = 0x20000320;
  s4 = s17 - s7;
  s15 = F(M(r2));
  if (C >= 0) {
    s14 = fmaf(s10, s9, s14);
  }
  s9 = F(M(r3));
  r2 = 0x2000d668;
  s27 = s17 - s15;
  s9 = s7 * s9;
  r6 = 0x2000d6fc;
  s1 = F(M(r2));
  s22 = F(M(r7));
  s9 = fmaf(s4, s6, s9);
  r7 = 0x2000d4a4;
  s15 = s15 * s1;
  s8 = F(0x3f7fdf3b);
  s24 = F(M(r1));
  s3 = F(M(r0));
  s2 = F(M(r6));
  s15 = fmaf(s27, s28, s15);
  s4 = F(M(r4));
  s24 = s24 * s8;
  s1 = s9 - s6;
  s7 = F(M(r5));
  s18 = F(M(r7));
  s3 = s3 * s8;
  r7 = 0x2000d700;
  s4 = s4 * s8;
  s1 = fabsf(s1);
  s7 = s7 * s8;
  s0 = F(M(r7));
  s8 = s2 * s8;
  s2 = F(0x3a031400);
  fc = (s1 > s23) - (s1 < s23);
  M(r2) = U(s15);
  s7 = fmaf(s18, s2, s7);
  r2 = 0x20000544;
  s8 = fmaf(s0, s2, s8);
  r7 = 0x20000114;
  C = fc;
  L = C + 1;
  H = 1;
  s24 = fmaf(s26, s2, s24);
  M(r7) = U(s14);
  s3 = fmaf(s25, s2, s3);
  if (C < 0) {
    s9 = s6;
  }
  s4 = fmaf(s22, s2, s4);
  s2 = F(0x39d1b717);
  M(r5) = U(s7);
  s1 = F(0x3f000000);
  fc = (s15 > s2) - (s15 < s2);
  M(r3) = U(s9);
  r3 = 0x20000540;
  s7 = F(M(r2));
  s9 = F(M(r3));
  C = fc;
  L = C + 1;
  H = 1;
  r2 = 0x2000d674;
  s13 = s13 * s9;
  M(r0) = U(s3);
  if (C < 0) {
    s15 = F(0x0);
  }
  r0 = 0x200003e4;
  M(r2) = U(s15);
  s15 = s13;
  r2 = 12345;
  M(r1) = U(s24);
  r1 = 0x41c64e6d;
  s15 = fmaf(s5, s7, s15);
  M(r6) = U(s8);
  M(r4) = U(s4);
  s8 = F(0x38000000);
  s9 = F(0x3dcccccd);
  M(r3) = U(s15);
  r3 = M(r0 + 0);
  r3 = r1 * r3 + r2;
  r2 = 0x2000d5e0;
  M(r0 + 0) = r3;
  r3 = r3 >> (16);
  C = (int32_t)r3;
  s15 = F(r3);
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s15 = F(saturated(s15 * 0x1p0f));
  r3 = U(s15);
  r3 = (r3 >> 0) & ((1u << 15) - 1);
  s15 = F(r3);
  M(r2 + 0) = r3;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s1 = fmaf(-s15, s8, s1);
  s13 = fabsf(s1);
  fc = (s13 > s9) - (s13 < s9);
  C = fc;
  L = C + 1;
  H = 1;
  if (C < 0) {
    goto A2cba;
  }
  s13 = F(0x46800000);
  s5 = F(0xbdcccccd);
  fc = (s15 > s13) - (s15 < s13);
  C = fc;
  L = C + 1;
  H = 1;
  s2 = (C > 0) ? s5 : s9;
Afd4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xfd4;
    goto done;
  }
  r3 = 0x2000d394;
  r0 = 0x20000164;
  s7 = F(M(r3));
  s27 = F(M(r0));
  s30 = F(M(r3 + 4));
  r2 = 0x2000d384;
  s30 = fmaf(s27, s7, s30);
  r4 = 0x2000014c;
  s8 = F(M(r2));
  s23 = F(M(r4));
  s0 = F(M(r2 + 4));
  r1 = 0x2000d38c;
  r5 = 0x20000158;
  s0 = fmaf(s23, s8, s0);
  s5 = F(M(r0 + 4));
  s4 = s30;
  s6 = F(M(r0 + 8));
  r0 = 0x2000055c;
  s9 = F(M(r1));
  s4 = fmaf(s7, s5, s4);
  s22 = F(M(r5));
  s29 = F(M(r1 + 4));
  s28 = s0;
  s15 = F(M(r0));
  r0 = 0x2000d720;
  s29 = fmaf(s22, s9, s29);
  s18 = s17 - s15;
  s26 = F(M(r4 + 4));
  s3 = F(M(r0));
  s4 = fmaf(s1, s5, -s4);
  M(r2 + 4) = U(s0);
  goto A115c;
A115c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x115c;
    goto done;
  }
  s28 = fmaf(s8, s26, s28);
  s15 = s15 * s3;
  s25 = F(M(r5 + 4));
  s13 = F(M(r4 + 8));
  s0 = s29;
  s3 = F(M(r5 + 8));
  s15 = fmaf(s18, s2, s15);
  r4 = 0x20000328;
  s6 = s4 * s6;
  M(r3 + 4) = U(s30);
  s0 = fmaf(s9, s25, s0);
  s18 = F(M(r4));
  s7 = fmaf(s27, s4, s7);
  M(r1 + 4) = U(s29);
  s4 = s28;
  s5 = s2 - s15;
  M(r0) = U(s15);
  r0 = 0x2000d71c;
  s4 = fmaf(s6, s26, -s4);
  M(r0) = U(s5);
  s5 = s0;
  M(r3) = U(s7);
  r3 = 0x2000d6e4;
  s5 = fmaf(s6, s25, -s5);
  r0 = 0x2000d70c;
  s8 = fmaf(s23, s4, s8);
  M(r0) = U(s6);
  s9 = fmaf(s22, s5, s9);
  s13 = s8 * s13;
  M(r2) = U(s8);
  r2 = 0x2000d5f0;
  s8 = F(0x47bb8000);
  M(sl) = U(s13);
  s15 = s9 * s3;
  M(r1) = U(s9);
  s9 = fabsf(s13);
  M(r3) = U(s15);
  fc = (s9 > s18) - (s9 < s18);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    s9 = F(0x40800000);
  }
  if (C <= 0) {
    s9 = F(0x0);
  }
  if (C <= 0) {
    s13 = s9;
  }
  if (C <= 0) {
    M(sl) = U(s9);
  }
  if (C > 0) {
    s13 = s13 * s9;
  }
  s9 = fabsf(s15);
  fc = (s18 > s9) - (s18 < s9);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s9 = F(0x0);
  }
  if (C < 0) {
    s9 = F(0x40a00000);
  }
  if (C >= 0) {
    r3 = 0x2000d6e4;
  }
  if (C >= 0) {
    s15 = s9;
  }
  if (C >= 0) {
    M(r3) = U(s9);
  }
  if (C < 0) {
    s15 = s15 * s9;
  }
  r3 = 0x2000d534;
  s7 = F(M(r3));
  r3 = 0x200004ac;
  s14 = s14 * s7;
  s9 = F(M(r3));
  r3 = 0x2000d53c;
  s13 = s14 * s13;
  s14 = s14 * s15;
  s9 = s9 * s8;
  M(r3) = U(s13);
  r3 = 0x2000d538;
  M(r3) = U(s14);
  r3 = M(r2 + 0);
  r3 = r3 + (1);
  C = (int32_t)r3;
  s15 = F(r3);
  M(r2 + 0) = r3;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  fc = (s15 > s9) - (s15 < s9);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    goto A2c78;
  }
  r3 = 0x2000d710;
  s15 = F(M(r3));
A1274:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1274;
    goto done;
  }
  r3 = 0x2000d39c;
  r2 = 0x20000170;
  s8 = F(M(r3));
  s5 = F(M(r2));
  s7 = F(M(r3 + 4));
  s15 = s15 - s8;
  s3 = F(M(r2 + 4));
  s7 = fmaf(s5, s8, s7);
  s4 = F(M(r2 + 8));
  r2 = 0x200003c8;
  s9 = F(0x47bb8000);
  s6 = F(M(r2));
  r2 = 0x2000d690;
  s6 = s6 * s9;
  s9 = s7;
  M(r3 + 4) = U(s7);
  s9 = fmaf(s3, s15, -s9);
  s8 = fmaf(s5, s9, s8);
  s9 = s9 * s4;
  M(r2) = U(s9);
  r2 = 0x2000d5f4;
  M(r3) = U(s8);
  r3 = M(r2 + 0);
  r3 = r3 + (1);
  C = (int32_t)r3;
  s15 = F(r3);
  M(r2 + 0) = r3;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  fc = (s15 > s6) - (s15 < s6);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    goto A2c04;
  }
  r3 = 0x2000d714;
  s8 = F(M(r3));
A12e2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x12e2;
    goto done;
  }
  r3 = 0x2000d3a4;
  r2 = 0x2000017c;
  s15 = F(M(r3));
  s5 = F(M(r2));
  s7 = F(M(r3 + 4));
  s8 = s8 - s15;
  s2 = F(M(r2 + 4));
  s7 = fmaf(s5, s15, s7);
  s3 = F(M(r2 + 8));
  r2 = 0x2000d5d0;
  s4 = F(0x46bb8000);
  s6 = s7;
  M(r2) = U(s7);
  r2 = 0x2000d550;
  M(r3 + 4) = U(s7);
  s6 = fmaf(s2, s8, -s6);
  s15 = fmaf(s5, s6, s15);
  M(r2) = U(s6);
  r2 = 0x2000d498;
  s8 = s15 * s3;
  M(r2) = U(s15);
  M(r3) = U(s15);
  r2 = 0x2000d5f8;
  r3 = 0x2000d5cc;
  M(r3) = U(s8);
  r3 = M(r2 + 0);
  r3 = r3 + (1);
  C = (int32_t)r3;
  s15 = F(r3);
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  fc = (s15 > s4) - (s15 < s4);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    goto A2bc2;
  }
  M(r2 + 0) = r3;
A1352:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1352;
    goto done;
  }
  r3 = M(sp + 60);
  r3 = r3 + (1);
  C = (int32_t)r3;
  L = r3;
  H = 7;
  C = (int32_t)(L - H);
  M(sp + 60) = r3;
  if (C > 0) {
    goto A276c;
  }
  r3 = 0x200003e0;
  r3 = M(r3 + 0);
  M(sp + 68) = r3;
  r3 = 0x200001dc;
  r1 = M(r3 + 0);
  L = r1;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A2994;
  }
A136e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x136e;
    goto done;
  }
  r3 = 0x2000d724;
  s15 = F(M(r3));
  r3 = 0x2000d730;
  s7 = F(M(r3));
  r3 = 0x2000011c;
  s22 = F(M(r3));
  r3 = 0x2000d5d8;
  r0 = M(r3 + 0);
A1384:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1384;
    goto done;
  }
  r3 = 0x20000228;
  fc = (s7 > 0.0) - (s7 < 0.0);
  r4 = M(r3 + 0);
  r3 = 0x20000484;
  C = fc;
  L = C + 1;
  H = 1;
  s14 = F(r4);
  s14 = (float)(int32_t)U(s14) * 0x1p-0f;
  s15 = s14 - s15;
  s15 = F(saturated(s15 * 0x1p0f));
  M(r3) = U(s15);
  r3 = 0x2000d650;
  r5 = M(r3 + 0);
  r3 = 0x200001e8;
  if (C != 0) {
    goto A2708;
  }
  r2 = M(r3 + 0);
  s13 = (float)(int32_t)U(s15) * 0x1p-0f;
  L = r5;
  H = r2;
  C = (int32_t)(L - H);
  M(sp + 4) = r2;
  if (L > H) {
    r3 = 0x3fffc0;
  }
  if (L <= H) {
    r3 = r2;
  }
  if (L > H) {
    r3 = r3 + (r2);
  }
  r2 = 0x200004a4;
  r3 = r3 - (r5);
  C = (int32_t)r3;
  s9 = F(M(r2));
  r2 = 0x20000480;
  r3 = (int32_t)r3 >> (2);
  C = (int32_t)r3;
  s8 = s13 + s9;
  s11 = F(r3);
  M(r2 + 0) = r3;
  s11 = (float)(int32_t)U(s11) * 0x1p-0f;
  fc = (s11 > s8) - (s11 < s8);
  C = fc;
  L = C + 1;
  H = 1;
  if (C <= 0) {
    goto A1400;
  }
  r2 = 0x200004a8;
  s8 = F(M(r2));
  r2 = 0x2000011c;
  s22 = s22 * s8;
  s8 = s17 / s22;
  M(r2) = U(s22);
  r2 = 0x20000370;
  M(r2) = U(s8);
A1400:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1400;
    goto done;
  }
  s13 = s13 - s9;
  fc = (s11 > s13) - (s11 < s13);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A1428;
  }
  r2 = 0x200004a8;
  s13 = F(M(r2));
  r2 = 0x2000011c;
  s22 = s22 / s13;
  s13 = s17 / s22;
  M(r2) = U(s22);
  r2 = 0x20000370;
  M(r2) = U(s13);
A1428:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1428;
    goto done;
  }
  r2 = U(s15);
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  r3 = r2 - (r3);
  r2 = 0x2000d54c;
  M(r2 + 0) = r3;
  if (C == 0) {
    goto A37fa;
  }
  r3 = 0x2000d6c4;
  r3 = M(r3 + 0);
A143e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x143e;
    goto done;
  }
  fc = (s7 > 0.0) - (s7 < 0.0);
  r2 = 0x2000d5dc;
  r6 = M(r2 + 0);
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto A1454;
  }
  L = r6;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    r6 = 0;
  }
  if (C == 0) {
    M(r2 + 0) = r6;
  }
A1454:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1454;
    goto done;
  }
  r2 = 0x20000524;
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  s18 = F(M(r2));
  if (C <= 0) {
    goto A1492;
  }
  s7 = fabsf(s7);
  s11 = F(0x0);
  s9 = F(0x3a83126f);
  fc = (s7 > s11) - (s7 < s11);
  s18 = s18 - s9;
  C = fc;
  L = C + 1;
  H = 1;
  s18 = fmax(s18, s11);
  M(r2) = U(s18);
  if (C <= 0) {
    goto A1492;
  }
  r2 = 0x2000056c;
  s13 = F(M(r2));
  s13 = s13 - s9;
  s13 = fmax(s13, s11);
  M(r2) = U(s13);
A1492:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1492;
    goto done;
  }
  s14 = s14 * s10;
  r2 = 0x20000520;
  L = r1;
  H = 3;
  C = (int32_t)(L - H);
  M(r2) = U(s14);
  r2 = 0x2000d686;
  r2 = BYTE(r2 + 0);
  M(sp + 32) = r2;
  goto A156c;
A156c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x156c;
    goto done;
  }
  if (C == 0) {
    goto A37b0;
  }
A1570:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1570;
    goto done;
  }
  s15 = F(saturated(s14 * 0x1p0f));
  r2 = U(s15);
  r2 = r2 + (1000);
  L = r2;
  H = r3;
  C = (int32_t)(L - H);
  if (C >= 0) {
    goto A26e6;
  }
  r3 = 0;
  C = (int32_t)r3;
  r2 = 0x2000d5d8;
  M(r2 + 0) = r3;
  r2 = 0x2000d6c4;
  M(r2 + 0) = r3;
A158c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x158c;
    goto done;
  }
  s15 = F(0x3a83126f);
  r3 = 0x20000524;
  s18 = s18 + s15;
  s18 = fminf(s18, s17);
  M(r3) = U(s18);
A159e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x159e;
    goto done;
  }
  if (r6 != 0)
    goto A15b6;
  r3 = 0x2000056c;
  s14 = F(0x3a83126f);
  s15 = F(M(r3));
  s15 = s15 + s14;
  s15 = fminf(s15, s17);
  M(r3) = U(s15);
A15b6:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x15b6;
    goto done;
  }
  L = r1;
  H = 2;
  C = (int32_t)(L - H);
  if (C <= 0) {
    goto A15c2;
  }
  r3 = M(sp + 32);
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A3842;
  }
A15c2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x15c2;
    goto done;
  }
  s13 = F(0x3f800000);
  r3 = 0x2000056c;
  M(r3) = U(s17);
A15cc:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x15cc;
    goto done;
  }
  r3 = 0x200003c0;
  s14 = F(M(r3));
  r3 = 0x2000d660;
  s12 = s12 * s14;
  s14 = F(0x3f28f5c3);
  s11 = F(M(r3));
  r3 = 0x2000d4c8;
  s18 = s18 * s11;
  s15 = F(M(r3));
  s18 = fmaf(s12, s13, s18);
  s12 = fabsf(s18);
  fc = (s12 > s15) - (s12 < s15);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    r3 = 0x200000ac;
  }
  if (C <= 0) {
    r3 = 0x2000048c;
  }
  s13 = F(M(r3));
  r3 = 0x200001d0;
  s11 = s17 - s13;
  s10 = F(M(r3));
  r3 = 0x2000d494;
  s15 = fmax(s15, s10);
  s15 = s15 * s13;
  s25 = F(M(r3));
  r3 = 0x2000d5c0;
  s14 = s25 * s14;
  s15 = fmaf(s12, s11, s15);
  M(r3) = U(s13);
  r3 = 0x2000d4c8;
  s18 = s14 * s18;
  s14 = fabsf(s18);
  M(r3) = U(s15);
  fc = (s14 > s16) - (s14 < s16);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A26cc;
  }
  s23 = F(0x39888000);
  s14 = s14 * s23;
A164c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x164c;
    goto done;
  }
  r3 = 0x2000049c;
  s0 = F(0x40a00000);
  s28 = F(0x3f7feef0);
  s15 = F(M(r3));
  s26 = F(0x3649539c);
  s14 = fmaf(s15, s28, s14);
  s15 = F(0x43c80000);
  s27 = F(0xb889421f);
  r6 = 0x2000013c;
  s23 = fmax(s14, s26);
  s0 = fmaf(s23, s15, s0);
  M(r3) = U(s23);
  s0 = s0 * s27;
  s0 = tape_exp(s0);
  r3 = 0x200004a0;
  s12 = s17 - s0;
  r2 = 0x2000d678;
  s15 = F(M(r3));
  s5 = s17 - s24;
  s14 = F(M(r2));
  s11 = F(0x3fc00000);
  s15 = s0 * s15;
  r1 = 0x20000528;
  s24 = s24 * s14;
  s6 = F(0x473b8000);
  s14 = F(M(r1));
  s8 = F(0x3f000000);
  s15 = fmaf(s12, s18, s15);
  r1 = 0x2000d6ec;
  s7 = s17 - s14;
  M(r6) = U(s0);
  s13 = F(M(r1));
  r0 = 0x2000d6e8;
  s13 = s14 * s13;
  s14 = F(0x468ca000);
  s9 = F(M(r0));
  s18 = s18 - s15;
  M(r3) = U(s15);
  s14 = fmaf(-s23, s6, s14);
  s6 = F(0x453b8000);
  r0 = 0x20000498;
  s24 = fmaf(s18, s5, s24);
  s10 = F(0x39888000);
  s12 = F(M(r0));
  r3 = 0x2000d6e4;
  s12 = s12 * s28;
  s0 = fmax(s14, s6);
  s14 = s13;
  s0 = s0 * s27;
  s18 = s18 - s24;
  M(r2) = U(s24);
  s14 = fmaf(s18, s7, s14);
  s13 = s18 - s14;
  M(r1) = U(s14);
  s14 = s11;
  s18 = fmaf(s13, s9, s18);
  M(sl) = U(s13);
  s15 = -s18 * s18;
  s14 = fmaf(s15, s8, s14);
  s15 = s12;
  s18 = s18 * s14;
  s23 = s18 / s25;
  s14 = fabsf(s23);
  s15 = fmaf(s14, s10, s15);
  M(r3) = U(s14);
  s15 = fmax(s15, s26);
  M(r0) = U(s15);
  s0 = tape_exp(s0);
  r3 = 0x2000d37c;
  r2 = 0x20000140;
  s12 = s17 - s0;
  s15 = F(M(r3));
  L = r4;
  H = 0;
  C = (int32_t)(L - H);
  s10 = F(M(r2));
  s13 = F(M(r3 + 4));
  r1 = 0x2000d4f8;
  s13 = fmaf(s10, s15, s13);
  s9 = F(M(r2 + 4));
  s14 = F(M(r1));
  s11 = F(M(r2 + 8));
  s14 = s0 * s14;
  r2 = 0x20000138;
  M(r2) = U(s0);
  s14 = fmaf(s23, s12, s14);
  r2 = 0x2000d5d0;
  s12 = s13;
  M(r3 + 4) = U(s13);
  M(r2) = U(s13);
  s11 = s13 * s11;
  r2 = 0x2000d4d4;
  s12 = fmaf(s15, s9, s12);
  M(r2) = U(s11);
  r2 = 0x2000d550;
  M(r1) = U(s14);
  r1 = (r4 << 31) - (r4);
  s13 = s12;
  s13 = fmaf(s14, s9, -s13);
  s15 = fmaf(s10, s13, s15);
  M(r2) = U(s13);
  r2 = 0x2000d498;
  s10 = F(0x0);
  M(r2) = U(s15);
  r2 = r1 << 1;
  r1 = 0x2000d73c;
  M(r3) = U(s15);
  r6 = M(r1 + 0);
  r3 = 0x55555556;
  r1 = 0x2000d64c;
  ip = M(r1);
  {
    uint64_t prod = (int64_t)(int32_t)r3 * (int32_t)r2;
    r0 = prod;
    r1 = prod >> 32;
  }
  r1 = r1 - (((int32_t)r2 >> 31));
  {
    uint64_t prod = (int64_t)(int32_t)r3 * (int32_t)r4;
    r2 = prod;
    r3 = prod >> 32;
  }
  r2 = 0x2000d680;
  r3 = (((int32_t)r4 >> 31)) - (r3);
  r2 = BYTE(r2 + 0);
  M(sp + 48) = r2;
  r2 = 0x2000022c;
  r2 = M(r2 + 0);
  M(sp + 12) = r2;
  r2 = 0x2000d682;
  r2 = BYTE(r2 + 0);
  M(sp + 20) = r2;
  r2 = 0x2000d67c;
  r2 = M(r2 + 0);
  M(sp + 24) = r2;
  r2 = 0x2000d683;
  r2 = BYTE(r2 + 0);
  M(sp + 52) = r2;
  r2 = 0x2000c6cc;
  r2 = M(r2 + 0);
  M(sp + 64) = r2;
  r2 = 0x2000d688;
  r2 = M(r2 + 0);
  M(sp + 16) = r2;
  r2 = 0x2000d518;
  r2 = M(r2 + 0);
  M(sp + 44) = r2;
  r2 = 0x20000514;
  r2 = M(r2 + 0);
  r3 = r3 - (r2);
  r1 = r1 - (r2);
  M(sp + 88) = r3;
  r3 = r4;
  if (C < 0) {
    r3 = r4 + (1);
  }
  M(sp + 84) = r1;
  r1 = 0x2000d4b4;
  r3 = (int32_t)r3 >> (1);
  C = (int32_t)r3;
  s12 = F(M(r1));
  r3 = 0u - r3;
  C = (int32_t)r3;
  r1 = 0x2000d685;
  r3 = r3 - (r2);
  C = (int32_t)r3;
  r2 = 0x200001e4;
  r1 = BYTE(r1 + 0);
  M(sp + 80) = r3;
  r3 = ~r4;
  C = (int32_t)r3;
  M(sp + 36) = r1;
  r1 = 2;
  C = (int32_t)r1;
  r3 = r3 << (2);
  C = (int32_t)r3;
  M(sp + 28) = r1;
  M(sp + 72) = r3;
  r3 = 0x2000d51c;
  r3 = M(r3 + 0);
  M(sp + 40) = r3;
  r3 = 0x200001e0;
  r0 = M(r3 + 0);
  r3 = 0x2000d658;
  r3 = M(r3 + 0);
  M(sp + 0) = r3;
  r3 = M(r2 + 0);
  r2 = 0x2000d654;
  M(sp + 8) = r3;
  r2 = M(r2 + 0);
A1862:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1862;
    goto done;
  }
  r7 = 0x2000d57c;
  s14 = F(0x3f000000);
  fc = (s12 > s17) - (s12 < s17);
  s7 = F(M(r7));
  r7 = 0x2000d5ac;
  C = fc;
  L = C + 1;
  H = 1;
  s15 = F(M(r7));
  r7 = 0x2000d43c;
  s15 = fmaf(s7, s20, s15);
  s9 = F(M(r7));
  r7 = 0x2000d564;
  s8 = F(M(r7));
  r7 = 0x2000d594;
  s15 = fmaf(-s9, s20, s15);
  s6 = F(M(r7));
  r1 = r7;
  r7 = 0x2000d46c;
  s13 = s6;
  M(r1) = U(s7);
  s5 = F(M(r7));
  r7 = 0x2000d3f4;
  s13 = fmaf(s8, s19, s13);
  s15 = fmaf(-s5, s21, s15);
  goto A19b8;
A19b8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x19b8;
    goto done;
  }
  s4 = F(M(r7));
  r3 = r7;
  r7 = 0x2000d5ac;
  M(r7) = U(s6);
  r7 = 0x2000d57c;
  s13 = fmaf(-s4, s19, s13);
  s15 = fmaf(s11, s21, s15);
  M(r7) = U(s8);
  r7 = 0x2000d564;
  M(r7) = U(s11);
  r7 = 0x2000d3c8;
  s11 = s13 + s15;
  M(r7) = U(s13);
  r7 = 0x2000d410;
  s14 = s11 * s14;
  M(r7) = U(s15);
  r7 = 0x2000d378;
  M(r7) = U(s14);
  r7 = 0x2000d3dc;
  M(fp) = U(s14);
  lr = M(r7);
  M(r7) = U(s13);
  r7 = 0x2000d454;
  M(r3) = lr;
  r1 = r7;
  lr = M(r7);
  r7 = 0x2000d46c;
  M(r1) = U(s9);
  M(r7) = lr;
  r7 = 0x2000d424;
  lr = M(r7);
  r1 = r7;
  r7 = 0x2000d43c;
  M(r1) = U(s15);
  M(r7) = lr;
  if (C < 0) {
    goto A1ad4;
  }
  s12 = s12 - s17;
  r1 = 0x2000d554;
  r6 = 0x2000d4d8;
  s9 = F(M(r1));
  r1 = 0x20000268;
  s22 = s12 * s22;
  s13 = F(M(r6));
  r7 = r6;
  s15 = F(M(r1));
  r1 = 0x2000d4b4;
  s11 = s17 - s15;
  r6 = 0x2000d4dc;
  M(r1) = U(s12);
  s12 = s17 - s22;
  s13 = s15 * s13;
  lr = 0x2000d5c5;
  s8 = F(M(r6));
  r3 = r6;
  s14 = s14 * s12;
  lr = BYTE(lr);
  s15 = s15 * s8;
  r1 = 0x2000d4bc;
  r6 = M(sp + 4);
  s14 = fmaf(s22, s9, s14);
  M(r1) = U(s12);
  r1 = 0x2000d4b4;
  s13 = fmaf(s14, s11, s13);
  s14 = F(lr);
  lr = 0xd05d4bc0;
  s14 = (float)U(s14);
  s14 = s17 - s14;
  s15 = fmaf(s11, s13, s15);
  M(r7) = U(s13);
  r7 = r3;
  M(r3) = U(s15);
  M(fp) = U(s15);
  s15 = s14 * s15;
  M(r6) = U(s15);
  r6 += 4;
  L = r6;
  H = lr;
  C = (int32_t)(L - H);
  s12 = F(M(r1));
  r1 = 0x2000011c;
  if (L < H) {
    r7 = 0x2000d378;
  }
  s22 = F(M(r1));
  if (L >= H) {
    r1 = 0x2000d378;
  }
  if (L < H) {
    M(sp + 4) = r6;
  }
  r6 = 1;
  if (L >= H) {
    s14 = F(M(r1));
  }
  if (L < H) {
    s14 = F(M(r7));
  }
  if (L >= H) {
    r1 = 0xd01d4c00;
  }
  if (L >= H) {
    M(sp + 4) = r1;
  }
A1ad4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1ad4;
    goto done;
  }
  r7 = 0x2000d4b0;
  s15 = F(M(r7));
  fc = (s15 > s17) - (s15 < s17);
  C = fc;
  L = C + 1;
  H = 1;
  if (C < 0) {
    goto A2630;
  }
  r3 = 0x20000110;
  s15 = s15 - s17;
  s13 = s17;
  s7 = F(M(r3));
  r3 = 0x2000d4b0;
  s13 = fmaf(-s15, s7, s13);
  M(r3) = U(s15);
  r3 = 0x2000d4b8;
  M(r3) = U(s13);
  r3 = M(sp + 32);
  if (r3 == 0)
    goto A1b16;
  r2 = M(sp + 12);
  r3 = 0xf6798;
  r1 = M(sp + 48);
  L = r1;
  H = 0;
  C = (int32_t)(L - H);
  if (C == 0) {
    r2 = r3;
  }
  M(sp + 12) = r2;
A1b16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b16;
    goto done;
  }
  r3 = M(sp + 20);
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A26a4;
  }
  r3 = M(sp + 52);
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A380a;
  }
  r2 = M(sp + 24);
  r3 = 0xf6798;
  r2 = r2 + (1);
  C = (int32_t)r2;
  L = r2;
  H = r3;
  C = (int32_t)(L - H);
  M(sp + 24) = r2;
  if (L > H) {
    goto A3812;
  }
A1b34:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b34;
    goto done;
  }
  r8 = 0x200004b0;
  r3 = M(sp + 12);
  s13 = F(M(r8));
  r1 = r3;
A1b40:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b40;
    goto done;
  }
  r3 = 0x2000d6d0;
  r2 = 0u - r4;
  C = (int32_t)r2;
  M(r3) = U(s10);
  r3 = M(sp + 68);
  M(sp + 44) = r2;
  L = r3;
  H = 13;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A3806;
  }
  L = r3;
  H = 23;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A37ac;
  }
  L = r3;
  H = 12;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A37a2;
  }
  r5 = r2;
  M(sp + 40) = r2;
A1b62:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b62;
    goto done;
  }
  r0 = r0 + (4);
  C = (int32_t)r0;
  lr = 0xd05d4bc0;
  r3 = ~(uint32_t)3221225472;
  r2 = M(sp + 72);
  L = r0;
  H = lr;
  C = (int32_t)(L - H);
  r3 = r3 + (r5);
  if (L >= H) {
    r0 = 0xd01d4c00;
  }
  if (L < H) {
    ip = 0xd01d4c00;
  }
  r5 = r0 + (r2);
  if (L >= H) {
    ip = r0;
  }
  r3 = r0 + (r3 << 2);
  r2 = 0x2000d4e4;
  L = r5;
  H = ip;
  C = (int32_t)(L - H);
  M(sp + 0) = r3;
  r3 = M(sp + 0);
  if (L < H) {
    r5 = r5 + (4177920);
  }
  if (L < H) {
    r5 = r5 + (16320);
  }
  L = r3;
  H = ip;
  C = (int32_t)(L - H);
  if (L < H) {
    r3 = r3 + (4177920);
  }
  s9 = F(M(r5));
  if (L < H) {
    r3 = r3 + (16320);
  }
  M(r2) = U(s9);
  r2 = 0xd01d4c00;
  if (L < H) {
    M(sp + 0) = r3;
  }
  r3 = M(sp + 8);
  r3 = r3 + (4);
  C = (int32_t)r3;
  r7 = r3;
  L = r3;
  H = lr;
  C = (int32_t)(L - H);
  if (L >= H) {
    r7 = r2;
  }
  r3 = M(sp + 0);
  lr = 0x2000d504;
  r2 = r7 - (r1 << 2);
  s11 = F(M(r3));
  r1 = M(sp + 16);
  L = r2;
  H = ip;
  C = (int32_t)(L - H);
  M(lr) = U(s11);
  ip = 0x2000d500;
  if (L < H) {
    r2 = r2 + (4177920);
  }
  M(sp + 8) = r7;
  if (L < H) {
    r2 = r2 + (16320);
  }
  L = r1;
  H = 1;
  C = (int32_t)(L - H);
  s11 = F(M(r2));
  s11 = s13 * s11;
  M(ip) = U(s11);
  if (C == 0) {
    ip = 0x200004b4;
  }
  if (C == 0) {
    s8 = F(M(ip));
  }
  ip = 0x2000d740;
  if (C == 0) {
    s13 = s13 + s8;
  }
  fc = (s13 > s17) - (s13 < s17);
  if (C == 0) {
    M(r8) = U(s13);
  }
  s13 = F(M(ip));
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    r1 = 0;
  }
  if (C > 0) {
    M(r8) = U(s17);
  }
  if (C > 0) {
    M(sp + 16) = r1;
  }
  r1 = M(sp + 36);
  if (r1 == 0)
    goto A1c3a;
  r8 = 0x20000570;
  s8 = F(M(r8));
  s13 = s13 + s8;
  M(ip) = U(s13);
A1c3a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1c3a;
    goto done;
  }
  fc = (s13 > s17) - (s13 < s17);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    r1 = 0;
  }
  if (C > 0) {
    s13 = F(0x3f800000);
  }
  if (C > 0) {
    M(ip) = U(s17);
  }
  if (C > 0) {
    M(sp + 36) = r1;
  }
  r1 = M(sp + 32);
  if (r1 == 0)
    goto A1c72;
  s8 = s17 - s13;
  r1 = 0x2000d4e4;
  s9 = s9 * s8;
  s9 = fmaf(s11, s13, s9);
  M(r1) = U(s9);
  s9 = s8 * s9;
  s9 = fmaf(s11, s13, s9);
  M(lr) = U(s9);
A1c72:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1c72;
    goto done;
  }
  ip = 1;
A1c76:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1c76;
    goto done;
  }
  r7 = 0x20000370;
  L = r6;
  H = 1;
  C = (int32_t)(L - H);
  s11 = F(M(r7));
  r7 = 0x2000036c;
  s12 = s12 + s11;
  s13 = F(M(r7));
  r7 = 0x2000d4b4;
  s15 = s13 + s15;
  M(r7) = U(s12);
  r7 = 0x2000d4b0;
  M(r7) = U(s15);
  if (C == 0) {
    goto A2690;
  }
  s15 = s17 / s22;
  r1 = 0x2000d544;
  s13 = F(M(r1));
  s15 = s15 + s13;
A1caa:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1caa;
    goto done;
  }
  r7 = 0x2000d544;
  L = ip;
  H = 1;
  C = (int32_t)(L - H);
  M(r7) = U(s15);
  if (C == 0) {
    goto A263a;
  }
  s15 = s17 / s7;
  r7 = 0x2000d540;
  r1 = 0x2000d554;
  s13 = F(M(r7));
  M(r1) = U(s14);
  r1 = M(sp + 28);
  s15 = s15 + s13;
  M(r7) = U(s15);
  goto A1d68;
A1d68:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d68;
    goto done;
  }
  L = r1;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A1d7c;
  }
  r1 = 0x2000d4d4;
  s11 = F(M(r1));
  r1 = 1;
  C = (int32_t)r1;
  M(sp + 28) = r1;
  goto A1862;
A1d7c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1d7c;
    goto done;
  }
  r1 = 0x2000d73c;
  s12 = s17 - s15;
  r4 = M(sp + 4);
  s11 = F(0x3f000000);
  M(r1 + 0) = r6;
  r1 = 0x200001e8;
  r3 = M(sp + 24);
  M(r1 + 0) = r4;
  r1 = 0x2000d64c;
  r4 = M(sp + 48);
  M(r1) = ip;
  r1 = 0x2000d680;
  r6 = 0x20000248;
  BYTE(r1 + 0) = r4;
  r4 = M(sp + 12);
  r1 = 0x2000022c;
  s5 = F(0x38b68000);
  M(r1 + 0) = r4;
  r4 = M(sp + 20);
  r1 = 0x2000d682;
  s7 = F(0x3e99999a);
  BYTE(r1 + 0) = r4;
  r4 = M(sp + 52);
  r1 = 0x2000d683;
  r7 = 0x2000d3e8;
  BYTE(r1 + 0) = r4;
  r1 = 0x2000d67c;
  r4 = M(sp + 64);
  M(r1 + 0) = r3;
  r1 = 0x2000c6cc;
  r3 = M(sp + 0);
  M(r1 + 0) = r4;
  r4 = M(sp + 16);
  r1 = 0x2000d688;
  M(r1 + 0) = r4;
  r4 = M(sp + 44);
  r1 = 0x2000d518;
  M(r1 + 0) = r4;
  r4 = M(sp + 40);
  r1 = 0x2000d51c;
  M(r1 + 0) = r4;
  r1 = 0x200001e0;
  r4 = 0x200001b8;
  M(r1 + 0) = r0;
  r1 = 0x2000d650;
  r0 = 0x2000d4fc;
  M(r1 + 0) = r5;
  r1 = 0x2000d658;
  r5 = 0x2000d674;
  M(r1 + 0) = r3;
  r1 = M(sp + 8);
  r3 = 0x200001e4;
  M(r3 + 0) = r1;
  r3 = 0x2000d654;
  r1 = 0x2000025c;
  M(r3 + 0) = r2;
  r2 = M(sp + 36);
  r3 = 0x2000d685;
  BYTE(r3 + 0) = r2;
  r3 = 0x2000d508;
  r2 = 0x20000258;
  s14 = F(M(r3));
  r3 = 0x2000d50c;
  s14 = s15 * s14;
  s13 = F(M(r3));
  r3 = 0x2000d510;
  s15 = s15 * s13;
  s9 = F(M(r3));
  r3 = 0x2000d514;
  s14 = fmaf(s12, s9, s14);
  s8 = F(M(r3));
  r3 = 0x20000244;
  s15 = fmaf(s12, s8, s15);
  s12 = F(M(r1));
  s13 = F(M(r3));
  r3 = 0x2000d528;
  s4 = s17 - s13;
  r1 = 0x2000d4f0;
  s10 = F(M(r3));
  s9 = F(M(r1));
  s13 = s13 * s10;
  M(r0) = U(s15);
  s14 = s14 + s15;
  s10 = F(M(r2));
  r2 = 0x2000d4ec;
  s6 = s17 - s10;
  r0 = 0x2000d530;
  s15 = s14 * s11;
  s8 = F(M(r2));
  s14 = s13;
  s10 = s10 * s8;
  s8 = s17 - s12;
  s14 = fmaf(s15, s4, s14);
  s12 = s12 * s9;
  s9 = F(0x3f7ffa4c);
  s15 = s15 - s14;
  M(r3) = U(s14);
  r3 = 0x2000d4f4;
  s10 = fmaf(s15, s6, s10);
  M(r3) = U(s15);
  s15 = s12;
  r3 = 0x2000024c;
  s12 = F(M(r3));
  r3 = 0x2000d3ac;
  s14 = s17 - s12;
  s15 = fmaf(s10, s8, s15);
  s8 = F(M(r0));
  M(r2) = U(s10);
  r2 = 0x200001a0;
  s12 = s12 * s8;
  s13 = F(M(r3));
  s22 = F(M(r2));
  s24 = F(M(r3 + 4));
  s12 = fmaf(s10, s14, s12);
  s14 = F(M(r4));
  s24 = fmaf(s22, s13, s24);
  M(r1) = U(s15);
  r1 = 0x200003c4;
  s0 = s14 * s9;
  s26 = F(M(r2 + 4));
  s3 = F(M(r1));
  s18 = s12;
  s8 = F(M(r5));
  r5 = 0x2000d4a0;
  s9 = s24;
  r1 = 0x200001ac;
  s23 = F(M(r2 + 8));
  s10 = fmaf(-s18, s3, s10);
  r2 = 0x2000d3b4;
  s4 = F(M(r5));
  s9 = fmaf(s13, s26, s9);
  r5 = 0x20000240;
  s1 = F(M(r2));
  s8 = s8 * s4;
  s2 = F(M(r1));
  s6 = F(M(r2 + 4));
  s14 = F(M(r5));
  s8 = s8 * s15;
  r5 = 0x2000d524;
  s6 = fmaf(s2, s1, s6);
  s9 = fmaf(s10, s26, -s9);
  s3 = F(M(r6));
  s12 = F(M(r5));
  s27 = s17 - s14;
  r6 = 0x2000d52c;
  s25 = s17 - s3;
  s14 = s14 * s12;
  s4 = F(M(r1 + 4));
  s12 = F(M(r6));
  M(r0) = U(s18);
  s18 = s6;
  s14 = fmaf(s8, s27, s14);
  M(r3 + 4) = U(s24);
  s13 = fmaf(s22, s9, s13);
  r0 = 0x2000d5d0;
  s18 = fmaf(s1, s4, s18);
  M(r2 + 4) = U(s6);
  s4 = s10 * s4;
  M(r0) = U(s6);
  s10 = s9 * s23;
  r0 = 0x2000d6f8;
  s12 = s3 * s12;
  M(r5) = U(s14);
  s15 = s8 - s14;
  s9 = fabsf(s10);
  M(r3) = U(s13);
  s14 = s0;
  r3 = 0x2000d660;
  s12 = fmaf(s15, s25, s12);
  M(r0) = U(s10);
  r0 = 0x2000d6e4;
  s14 = fmaf(s9, s5, s14);
  r5 = 0x2000d588;
  M(r0) = U(s9);
  r0 = 0x2000d5a0;
  s5 = F(M(r5));
  s15 = s15 - s12;
  M(r6) = U(s12);
  r6 = 0x2000d6f4;
  s12 = s5;
  s14 = fmax(s14, s7);
  s13 = s7 / s14;
  M(r4) = U(s14);
  M(r3) = U(s15);
  r3 = 0x200003c0;
  s3 = F(M(r6));
  s14 = s18;
  r6 = 0x2000d520;
  s15 = s1;
  r4 = 0x2000d430;
  s8 = F(M(r4));
  s14 = fmaf(s13, s4, -s14);
  M(r3) = U(s13);
  r3 = 0x2000d550;
  s13 = F(M(r1 + 8));
  r1 = 0x2000d558;
  s13 = s6 * s13;
  s9 = F(M(r1));
  s15 = fmaf(s2, s14, s15);
  M(r3) = U(s14);
  r3 = 0x2000d498;
  s12 = fmaf(s9, s19, s12);
  s14 = F(M(r6));
  r6 = 0x2000d460;
  s14 = fmaf(s13, s3, s14);
  s4 = F(M(r6));
  M(r3) = U(s15);
  r3 = 0x2000d570;
  M(r2) = U(s15);
  s7 = F(M(r3));
  s15 = F(M(r0));
  s10 = s14;
  r3 = 0x2000d6fc;
  s15 = fmaf(s7, s20, s15);
  s14 = F(M(r7));
  s3 = F(M(r3));
  s12 = fmaf(-s14, s19, s12);
  r3 = 0x2000d570;
  s13 = s13 * s3;
  r2 = 0x2000d4cc;
  M(r3) = U(s9);
  s9 = s10 * s21;
  r3 = 0x2000d6f0;
  s15 = fmaf(-s8, s20, s15);
  M(r1) = U(s10);
  M(r3) = U(s13);
  r3 = 0x2000d3bc;
  M(r0) = U(s5);
  M(r5) = U(s7);
  M(r3) = U(s12);
  s15 = fmaf(-s4, s21, s15);
  r3 = 0x2000d404;
  r1 = 0x2000d3d0;
  s15 = s9 + s15;
  M(r3) = U(s15);
  r3 = M(r2 + 0);
  r3 = r3 + (1);
  C = (int32_t)r3;
  M(r2 + 0) = r3;
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  r2 = M(r1 + 0);
  M(r1) = U(s12);
  r1 = 0x2000d448;
  M(r7 + 0) = r2;
  r2 = M(r1 + 0);
  M(r1) = U(s8);
  r1 = 0x2000d418;
  M(r6 + 0) = r2;
  r2 = M(r1 + 0);
  M(r1) = U(s15);
  M(r4 + 0) = r2;
  if (C == 0) {
    goto A37e4;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A384c;
  }
A2094:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2094;
    goto done;
  }
  r2 = 0x2000d574;
  r3 = 0x2000d5a4;
  s8 = F(M(r2));
  goto A21c4;
A21c4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x21c4;
    goto done;
  }
  s15 = F(M(r3));
  r0 = 0x2000d55c;
  s15 = fmaf(s8, s20, s15);
  r1 = 0x2000d434;
  s11 = F(M(r0));
  s12 = F(M(r1));
  M(r2) = U(s11);
  r2 = 0x2000d58c;
  r4 = 0x2000d464;
  s14 = F(M(r2));
  s15 = fmaf(-s12, s20, s15);
  r6 = 0x2000d3ec;
  M(r3) = U(s14);
  s14 = fmaf(s11, s19, s14);
  s11 = F(M(r4));
  r5 = 0x2000d3d4;
  M(r0) = U(s10);
  s15 = fmaf(-s11, s21, s15);
  s11 = F(M(r6));
  r0 = 0x2000d44c;
  s14 = fmaf(-s11, s19, s14);
  M(r2) = U(s8);
  r7 = 0x2000d41c;
  r2 = 0x2000d4d0;
  ip = M(r5);
  r3 = M(r2 + 0);
  s15 = s15 + s9;
  M(r6) = ip;
  M(r5) = U(s14);
  r3 = r3 + (1);
  C = (int32_t)r3;
  r5 = M(r0 + 0);
  M(r0) = U(s12);
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  r0 = M(r7 + 0);
  M(r2 + 0) = r3;
  M(r1 + 0) = r0;
  r1 = 0x2000d3c0;
  M(r4 + 0) = r5;
  M(r1) = U(s14);
  r1 = 0x2000d408;
  M(r7) = U(s15);
  M(r1) = U(s15);
  if (C == 0) {
    goto A2cc2;
  }
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A2cd2;
  }
  r3 = 0x2000d69c;
  s12 = F(M(r3));
A2256:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2256;
    goto done;
  }
  r1 = 0x2000d578;
  s8 = F(0x3f000000);
  r3 = 0x2000d5a8;
  s9 = F(M(r1));
  s15 = F(M(r3));
  r0 = 0x2000d560;
  s15 = fmaf(s9, s20, s15);
  r2 = 0x2000d438;
  s10 = F(M(r0));
  s11 = F(M(r2));
  M(r1) = U(s10);
  r1 = 0x2000d590;
  M(r0) = U(s12);
  s15 = fmaf(-s11, s20, s15);
  s14 = F(M(r1));
  r0 = 0x2000d468;
  M(r3) = U(s14);
  s14 = fmaf(s10, s19, s14);
  s10 = F(M(r0));
  r5 = 0x2000d3f0;
  r3 = 0x2000d69c;
  s15 = fmaf(-s10, s21, s15);
  r4 = 0x2000d3d8;
  M(r1) = U(s9);
  r1 = 0x2000d450;
  r6 = M(r4 + 0);
  s15 = fmaf(s12, s21, s15);
  s12 = F(M(r5));
  M(r5 + 0) = r6;
  s14 = fmaf(-s12, s19, s14);
  s1 = s14 + s15;
  M(r4) = U(s14);
  r4 = M(r1 + 0);
  M(r1) = U(s11);
  s1 = s1 * s8;
  M(r0 + 0) = r4;
  M(r3) = U(s1);
  r3 = 0x2000d420;
  r1 = M(r3 + 0);
  M(r3) = U(s15);
  r3 = 0x2000d3c4;
  M(r2 + 0) = r1;
  M(r3) = U(s14);
  r3 = 0x2000d40c;
  M(r3) = U(s15);
A22e4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x22e4;
    goto done;
  }
  r3 = 0x2000d580;
  s6 = F(0x3f000000);
  r2 = 0x2000d5b0;
  s9 = F(M(r3));
  s15 = F(M(r2));
  r1 = 0x2000d440;
  s15 = fmaf(s9, s20, s15);
  r4 = 0x2000d598;
  s7 = F(M(r1));
  s8 = F(M(r4));
  r0 = 0x2000d568;
  r5 = 0x2000d470;
  s12 = s8;
  s10 = F(M(r0));
  s15 = fmaf(-s7, s20, s15);
  s4 = F(M(r5));
  s12 = fmaf(s10, s19, s12);
  r6 = 0x2000d3f8;
  r7 = 0x20000524;
  s2 = F(M(r6));
  s11 = F(M(r7));
  r7 = 0x20000540;
  s15 = fmaf(-s4, s21, s15);
  M(r3) = U(s10);
  s12 = fmaf(-s2, s19, s12);
  s5 = F(M(r7));
  r7 = 0x200004f4;
  s11 = s11 * s5;
  s3 = F(0x3f28f5c3);
  s14 = F(M(r7));
  r7 = 0x2000d49c;
  s15 = fmaf(s1, s21, s15);
  r3 = 0x2000d3cc;
  s11 = s11 * s3;
  s5 = F(M(r7));
  M(r2) = U(s8);
  M(r3) = U(s12);
  r2 = 0x2000d3e0;
  r3 = 0x2000d414;
  s10 = s12 + s15;
  M(r4) = U(s9);
  M(r3) = U(s15);
  r3 = M(r2 + 0);
  s10 = s10 * s6;
  M(r2) = U(s12);
  r2 = 0x2000d458;
  M(r6 + 0) = r3;
  s14 = s10 * s14;
  r3 = M(r2 + 0);
  M(r2) = U(s7);
  r2 = 0x2000d428;
  s14 = fmaf(s11, s13, s14);
  M(r5 + 0) = r3;
  r3 = M(r2 + 0);
  M(r0) = U(s1);
  M(fp) = U(s10);
  M(r1 + 0) = r3;
  M(r2) = U(s15);
  s14 = s14 * s5;
  s13 = fabsf(s14);
  fc = (s13 > s16) - (s13 < s16);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A26f0;
  }
  s15 = -s14 * s14;
  s11 = F(0x3fc00000);
  s11 = fmaf(s15, s6, s11);
  s11 = s14 * s11;
A23c4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x23c4;
    goto done;
  }
  r2 = M(r9);
  s13 = s11;
  r1 = 0x2000c6e8;
  r3 = 0x20000010;
  r1 = r1 + (r2 << 2);
  r2 = r2 + (1);
  C = (int32_t)r2;
  s14 = F(M(r3));
  s15 = F(M(r1));
  r3 = 0x2000d6f0;
  s15 = fmaf(s14, s11, s15);
  r0 = 0x2000c6e8;
  M(r3) = U(s11);
  r3 = 0x20000000;
  M(r9) = r2;
  r3 = M(r3 + 0);
  s13 = fmaf(-s14, s15, s13);
  L = r2;
  H = r3;
  C = (int32_t)(L - H);
  if (C >= 0) {
    r3 = 0;
  }
  if (C >= 0) {
    M(r9) = r3;
  }
  r3 = 0x20000010;
  M(r1) = U(s13);
  r1 = M(r9 + 4);
  s14 = F(M(r3 + 4));
  r2 = r1 + (200);
  r3 = 0x20000000;
  r1 = r1 + (1);
  C = (int32_t)r1;
  r2 = r0 + (r2 << 2);
  r3 = M(r3 + 4);
  M(r9 + 4) = r1;
  s13 = F(M(r2));
  L = r1;
  H = r3;
  C = (int32_t)(L - H);
  r1 = M(r9 + 8);
  s13 = fmaf(s15, s14, s13);
  if (C >= 0) {
    r3 = 0;
  }
  r0 = 0x2000c6e8;
  if (C >= 0) {
    M(r9 + 4) = r3;
  }
  r3 = 0x20000010;
  s15 = fmaf(-s14, s13, s15);
  s14 = F(M(r3 + 8));
  r3 = 0x20000000;
  r3 = M(r3 + 8);
  M(r2) = U(s15);
  r2 = r1 + (400);
  r1 = r1 + (1);
  C = (int32_t)r1;
  r2 = r0 + (r2 << 2);
  r0 = 0x2000c6e8;
  L = r1;
  H = r3;
  C = (int32_t)(L - H);
  M(r9 + 8) = r1;
  s15 = F(M(r2));
  r1 = M(r9 + 12);
  if (C >= 0) {
    r3 = 0;
  }
  s15 = fmaf(s13, s14, s15);
  if (C >= 0) {
    M(r9 + 8) = r3;
  }
  r3 = 0x20000010;
  s13 = fmaf(-s14, s15, s13);
  s14 = F(M(r3 + 12));
  r3 = 0x20000000;
  r3 = M(r3 + 12);
  M(r2) = U(s13);
  r2 = r1 + (600);
  r1 = r1 + (1);
  C = (int32_t)r1;
  r2 = r0 + (r2 << 2);
  L = r1;
  H = r3;
  C = (int32_t)(L - H);
  M(r9 + 12) = r1;
  s13 = F(M(r2));
  if (C >= 0) {
    r3 = 0;
  }
  s13 = fmaf(s15, s14, s13);
  if (C >= 0) {
    M(r9 + 12) = r3;
  }
  s15 = fmaf(-s14, s13, s15);
  s14 = F(0x3f555326);
  M(sl) = U(s13);
  M(r2) = U(s15);
  s15 = fabsf(s13);
  fc = (s15 > s14) - (s15 < s14);
  C = fc;
  L = C + 1;
  H = 1;
  if (C < 0) {
    goto A24d8;
  }
  fc = (s13 > 0.0) - (s13 < 0.0);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s13 = s14;
  }
  if (C < 0) {
    s13 = F(0xbf555326);
  }
A24d8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x24d8;
    goto done;
  }
  r3 = 0x20000410;
  s14 = F(0x3a831200);
  s12 = F(M(r3));
  r4 = 0x2000d4e8;
  s12 = s12 * s14;
  r3 = 0x2000040c;
  M(r4) = U(s13);
  s9 = F(M(r3));
  s13 = s12;
  s15 = F(0x3f7fbe77);
  r0 = 0x20000408;
  r1 = M(sp + 76);
  s13 = fmaf(s9, s15, s13);
  s14 = F(M(r0));
  goto A25e0;
A25e0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x25e0;
    goto done;
  }
  s10 = F(0x3f99999a);
  r2 = M(sp + 56);
  r2 = r2 + (8);
  C = (int32_t)r2;
  s14 = s13 * s14;
  M(r3) = U(s13);
  M(sp + 56) = r2;
  s14 = s14 * s11;
  M(r1 + -8) = U(s14);
  s15 = F(M(r0));
  s13 = F(M(r4));
  s14 = F(M(r3));
  r3 = r1 + (8);
  s15 = s15 * s13;
  M(sp + 76) = r3;
  r3 = M(sp + 92);
  s15 = s15 * s10;
  L = r2;
  H = r3;
  C = (int32_t)(L - H);
  s15 = s15 * s14;
  M(r1 + -4) = U(s15);
  if (C == 0) {
    goto A38b2;
  }
  r3 = 0x2000d4e0;
  r1 = r2;
  s14 = F(M(r3));
  goto Ad3a;
A2630:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2630;
    goto done;
  }
  r1 = 0x20000110;
  s7 = F(M(r1));
  goto A1c76;
A263a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x263a;
    goto done;
  }
  r1 = 0x2000d554;
  ip = 0x2000d4b8;
  M(r1) = U(s14);
  s14 = F(M(ip));
  r1 = 0x2000d540;
  s14 = s17 - s14;
  ip = 0x2000d4e4;
  r8 = M(ip);
  s15 = s14 / s7;
  ip = 0x2000d504;
  lr = M(ip);
  M(r1) = U(s15);
  r1 = 0x2000d508;
  ip = M(r1);
  M(r1) = r8;
  r1 = 0x2000d510;
  M(r1) = ip;
  r1 = 0x2000d50c;
  ip = M(r1);
  M(r1) = lr;
  r1 = 0x2000d514;
  M(r1) = ip;
  ip = 0;
  r1 = M(sp + 28);
  goto A1d68;
A2690:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2690;
    goto done;
  }
  r1 = 0x2000d4bc;
  r6 = 0;
  C = (int32_t)r6;
  s13 = F(M(r1));
  s13 = s17 - s13;
  s15 = s13 / s22;
  goto A1caa;
A26a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x26a4;
    goto done;
  }
  r3 = 0xf6798;
  r2 = M(sp + 24);
  L = r2;
  H = r3;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto A1b34;
  }
  r3 = 0x2000d684;
  r2 = 1;
  C = (int32_t)r2;
  r1 = M(sp + 20);
  r8 = 0x200004b0;
  BYTE(r3 + 0) = r1;
  r3 = M(sp + 12);
  s13 = F(M(r8));
  r1 = r3;
  M(sp + 64) = r2;
  M(sp + 48) = r2;
  M(sp + 48 + 4) = r2;
  goto A1b40;
A26cc:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x26cc;
    goto done;
  }
  fc = (s18 > 0.0) - (s18 < 0.0);
  s14 = F(0x39887c81);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s18 = s16;
  }
  if (C < 0) {
    s18 = F(0xbf7ff972);
  }
  goto A164c;
A26e6:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x26e6;
    goto done;
  }
  L = r0;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A159e;
  }
  goto A158c;
A26f0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x26f0;
    goto done;
  }
  fc = (s14 > 0.0) - (s14 < 0.0);
  s14 = F(0xbf800000);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s11 = s17;
  }
  if (C < 0) {
    s11 = s14;
  }
  goto A23c4;
A2708:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2708;
    goto done;
  }
  r3 = M(r3 + 0);
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  M(sp + 4) = r3;
  if (C == 0) {
    goto A37fa;
  }
  r3 = 0x2000d6c4;
  r2 = 0x2000d5dc;
  r3 = M(r3 + 0);
  r6 = M(r2 + 0);
  goto A1454;
A276c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x276c;
    goto done;
  }
  r5 = 0x2000d718;
  s15 = F(0x40000000);
  s13 = s17;
  r4 = 0x20000414;
  s12 = F(M(r5));
  r3 = 0x2000d604;
  s13 = fmaf(s12, s15, s13);
  s15 = F(M(r4));
  s0 = F(M(r3));
  s15 = s15 + s15;
  s14 = F(0x40c90fdb);
  s0 = fmaf(s13, s15, s0);
  fc = (s0 > s14) - (s0 < s14);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    s0 = s0 - s14;
  }
  M(r3) = U(s0);
  s0 = osc(s0, 1);
  s13 = F(0x40000000);
  s11 = F(M(r5));
  s12 = s17;
  s15 = F(M(r4));
  s14 = F(0x3f000000);
  r3 = 0x20000420;
  s15 = s15 + s15;
  r4 = 0x20000390;
  s12 = fmaf(s11, s13, s12);
  s13 = F(0x40c90fdb);
  s14 = s0 * s14;
  s0 = F(M(r3));
  M(r4) = U(s14);
  s0 = fmaf(s12, s15, s0);
  fc = (s0 > s13) - (s0 < s13);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    s0 = s0 - s13;
  }
  M(r3) = U(s0);
  s0 = osc(s0, 1);
  s15 = F(0x3f000000);
  r3 = 0x20000418;
  r1 = 0x2000041c;
  r2 = 0x2000d608;
  s0 = s0 * s15;
  s14 = F(M(r1));
  s15 = F(M(r3));
  r3 = 0x20000384;
  s14 = s14 * s15;
  s15 = F(M(r2));
  s12 = F(M(r3));
  s13 = F(0x40c90fdb);
  s15 = fmaf(s14, s12, s15);
  r3 = 0x20000388;
  r0 = 0x2000d600;
  M(r3) = U(s0);
  r3 = M(r0 + 0);
  fc = (s15 > s13) - (s15 < s13);
  M(r2) = U(s15);
  C = fc;
  L = C + 1;
  H = 1;
  if (C <= 0) {
    goto A2850;
  }
  if (r3 != 0)
    goto A2840;
  r5 = 0x41400000;
  M(r1 + 0) = r5;
A2840:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2840;
    goto done;
  }
  s14 = F(0x40c90fdb);
  r3 = r3 + (1);
  C = (int32_t)r3;
  s15 = s15 - s14;
  M(r0 + 0) = r3;
  M(r2) = U(s15);
A2850:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2850;
    goto done;
  }
  L = r3;
  H = 2;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A385e;
  }
  L = r3;
  H = 3;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A3856;
  }
  L = r3;
  H = 4;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A2868;
  }
  r3 = 0x40a00000;
  M(r1 + 0) = r3;
  r3 = 0;
  C = (int32_t)r3;
  M(r0 + 0) = r3;
A2868:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2868;
    goto done;
  }
  r3 = 0x20000378;
  s10 = s17;
  s14 = F(M(r4));
  s7 = F(0x3f000000);
  s11 = F(M(r3));
  s6 = F(0x3fc00000);
  s9 = F(0x3ea2f983);
  s5 = F(0x3e800000);
  s14 = s11 * s14;
  r3 = 0x2000d53c;
  s10 = fmaf(-s15, s9, s10);
  s12 = F(0x3e333333);
  s13 = F(M(r3));
  r3 = 0x2000d690;
  s15 = s14;
  r2 = 0x20000394;
  s9 = F(M(r3));
  r3 = 0x2000d5cc;
  s15 = fmaf(s13, s12, s15);
  s10 = fabsf(s10);
  s8 = F(M(r3));
  r3 = 0x2000d68c;
  s7 = s7 - s10;
  s12 = F(M(r3));
  r3 = 0x2000d5c8;
  s15 = s15 + s17;
  s12 = s9 * s12;
  M(r2) = U(s7);
  s10 = F(M(r3));
  r3 = 0x20000380;
  s10 = s8 * s10;
  r2 = 0x2000038c;
  s12 = s12 * s6;
  s6 = F(M(r3));
  r3 = 0x2000d708;
  s15 = s15 + s10;
  M(r2) = U(s7);
  s6 = s7 * s6;
  r2 = 0x2000d704;
  s10 = s14 + s10;
  s15 = s15 + s12;
  s10 = s10 + s17;
  s15 = fmaf(s6, s5, s15);
  s5 = F(M(r3));
  fc = (s15 > s5) - (s15 < s5);
  s5 = F(0x3e333333);
  M(r2) = U(s15);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    M(r3) = U(s15);
  }
  r3 = 0x2000d538;
  s14 = F(M(r3));
  r3 = 0x20000114;
  s10 = fmaf(s14, s5, s10);
  s7 = F(M(r3));
  r3 = 0x2000011c;
  s15 = s15 * s7;
  s15 = fmax(s15, s17);
  M(r3) = U(s15);
  s5 = s17 / s15;
  r3 = 0x20000110;
  s15 = s12 + s10;
  s12 = F(M(fp));
  s15 = s15 + s6;
  s15 = s15 * s7;
  s15 = fmax(s15, s17);
  s7 = s17 / s15;
  M(r3) = U(s15);
  r3 = 0x20000370;
  M(r3) = U(s5);
  r3 = 0x2000036c;
  M(r3) = U(s7);
  r3 = 0x200003e0;
  r3 = M(r3 + 0);
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  M(sp + 68) = r3;
  r3 = 0x20000118;
  s10 = F(M(r3));
  r3 = 0x20000270;
  s24 = F(M(r3));
  if (C != 0) {
    r3 = 0x2000011c;
  }
  if (C != 0) {
    M(r3) = U(s15);
  }
  if (C != 0) {
    r3 = 0x20000370;
  }
  if (C != 0) {
    M(r3) = U(s7);
  }
  r3 = 0;
  C = (int32_t)r3;
  M(sp + 60) = r3;
  r3 = 0x200001dc;
  r1 = M(r3 + 0);
  L = r1;
  H = 3;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A136e;
  }
A2994:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2994;
    goto done;
  }
  r2 = 0x20000568;
  r3 = M(r2 + 0);
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto A3862;
  }
  r3 = 0x2000d724;
  s15 = F(M(r3));
  r3 = 0x2000d72c;
  s6 = F(M(r3));
  r3 = 0x20000564;
  s7 = s6 - s15;
  s7 = fabsf(s7);
A29b4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x29b4;
    goto done;
  }
  s5 = F(0x42c80000);
  fc = (s7 > s5) - (s7 < s5);
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    goto A29cc;
  }
  r0 = 0x2000047c;
  r0 = M(r0 + 0);
  M(r3 + 0) = r0;
  r0 = 0;
  C = (int32_t)r0;
  M(r2 + 0) = r0;
A29cc:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x29cc;
    goto done;
  }
  r2 = 0x2000d5d8;
  s3 = F(0x3ff33333);
  r0 = M(r2 + 0);
  L = r0;
  H = 1;
  C = (int32_t)(L - H);
  if (C == 0) {
    s7 = F(0x3c23d70a);
  }
  if (C != 0) {
    s7 = F(M(r3));
  }
  if (C == 0) {
    M(r3) = U(s7);
  }
  r3 = 0x20000320;
  if (C != 0) {
    s4 = s17 - s7;
  }
  s15 = s15 * s7;
  if (C == 0) {
    s4 = F(0x3f7d70a4);
  }
  s5 = F(M(r3));
  r3 = 0x2000d724;
  s7 = s3 / s5;
  s15 = fmaf(s6, s4, s15);
  M(r3) = U(s15);
  r3 = 0x2000d728;
  s3 = F(M(r3));
  s4 = s3 - s15;
  s4 = fabsf(s4);
  fc = (s4 > s7) - (s4 < s7);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    goto A3892;
  }
  s7 = s15 - s3;
A2a26:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2a26;
    goto done;
  }
  s0 = F(0x40000000);
  M(r3) = U(s15);
  r3 = 0x2000d730;
  s18 = F(0x3e800000);
  s22 = s17;
  s1 = F(0x3e333333);
  s6 = s0 / s5;
  M(r3) = U(s7);
  r3 = 0x20000114;
  M(r3) = U(s5);
  r3 = 0x20000380;
  s2 = F(0x3fc00000);
  s6 = s6 + s3;
  s6 = s6 - s15;
  s4 = s0 / s6;
  s0 = F(M(r3));
  r3 = 0x20000394;
  s3 = F(M(r3));
  r3 = 0x2000038c;
  s3 = s0 * s3;
  s22 = fmaf(s3, s18, s22);
  s3 = F(M(r3));
  r3 = 0x20000390;
  s22 = fmaf(s13, s1, s22);
  s13 = s17;
  s13 = fmaf(s0, s3, s13);
  s3 = F(M(r3));
  r3 = 0x2000d5c8;
  s22 = fmaf(s3, s11, s22);
  s13 = fmaf(s3, s11, s13);
  s11 = F(M(r3));
  r3 = 0x2000d68c;
  s22 = fmaf(s11, s8, s22);
  s13 = fmaf(s11, s8, s13);
  s11 = F(M(r3));
  r3 = 0x2000011c;
  s11 = s11 * s2;
  s22 = fmaf(s11, s9, s22);
  s13 = fmaf(s14, s1, s13);
  s22 = s4 * s22;
  goto A2b80;
A2b80:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2b80;
    goto done;
  }
  s14 = s13;
  s22 = fmax(s22, s17);
  M(r3) = U(s22);
  s14 = fmaf(s11, s9, s14);
  r3 = 0x20000110;
  s11 = s17 / s22;
  s14 = s5 * s14;
  s14 = fmax(s14, s17);
  s13 = s17 / s14;
  M(r3) = U(s14);
  r3 = 0x20000370;
  M(r3) = U(s11);
  r3 = 0x2000036c;
  M(r3) = U(s13);
  r3 = 0x20000488;
  M(r3) = U(s6);
  r3 = 0x20000560;
  M(r3) = U(s4);
  goto A1384;
A2bc2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2bc2;
    goto done;
  }
  r1 = 0x200003f0;
  r3 = 0;
  C = (int32_t)r3;
  r4 = 0x2000d5f8;
  r2 = 12345;
  r0 = 0x41c64e6d;
  M(r4 + 0) = r3;
  r3 = M(r1 + 0);
  r3 = r0 * r3 + r2;
  r2 = 0x2000d5ec;
  M(r1 + 0) = r3;
  r3 = r3 >> (16);
  C = (int32_t)r3;
  s15 = F(r3);
  r3 = 0x2000d718;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s15 = F(saturated(s15 * 0x1p0f));
  r1 = U(s15);
  r1 = (r1 >> 0) & ((1u << 15) - 1);
  s15 = F(r1);
  M(r2 + 0) = r1;
  s15 = (float)(int32_t)U(s15) * 0x1p-15f;
  M(r3) = U(s15);
  goto A1352;
A2c04:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2c04;
    goto done;
  }
  r1 = 0x200003ec;
  r2 = 12345;
  r0 = 0x41c64e6d;
  s8 = F(0x3f000000);
  r3 = M(r1 + 0);
  s6 = F(0x38000000);
  r3 = r0 * r3 + r2;
  r2 = 0x2000d5f4;
  s7 = F(0x3dcccccd);
  M(r1 + 0) = r3;
  r3 = r3 >> (16);
  C = (int32_t)r3;
  s15 = F(r3);
  r3 = 0;
  C = (int32_t)r3;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  M(r2 + 0) = r3;
  r2 = 0x2000d5e8;
  s15 = F(saturated(s15 * 0x1p0f));
  r3 = U(s15);
  r3 = (r3 >> 0) & ((1u << 15) - 1);
  s15 = F(r3);
  M(r2 + 0) = r3;
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s8 = fmaf(-s15, s6, s8);
  s6 = fabsf(s8);
  fc = (s6 > s7) - (s6 < s7);
  C = fc;
  L = C + 1;
  H = 1;
  if (C < 0) {
    goto A2c6e;
  }
  s6 = F(0x46800000);
  s8 = F(0xbdcccccd);
  fc = (s15 > s6) - (s15 < s6);
  C = fc;
  L = C + 1;
  H = 1;
  s8 = (C > 0) ? s8 : s7;
A2c6e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2c6e;
    goto done;
  }
  r3 = 0x2000d714;
  M(r3) = U(s8);
  goto A12e2;
A2c78:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2c78;
    goto done;
  }
  r1 = 0x200003e8;
  r3 = 0;
  C = (int32_t)r3;
  r4 = 0x2000d5f0;
  r2 = 12345;
  r0 = 0x41c64e6d;
  M(r4 + 0) = r3;
  r3 = M(r1 + 0);
  r3 = r0 * r3 + r2;
  r2 = 0x2000d5e4;
  M(r1 + 0) = r3;
  r3 = r3 >> (16);
  C = (int32_t)r3;
  s15 = F(r3);
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s15 = F(saturated(s15 * 0x1p0f));
  r3 = U(s15);
  r3 = (r3 >> 0) & ((1u << 15) - 1);
  s15 = F(r3);
  M(r2 + 0) = r3;
  r3 = 0x2000d710;
  s15 = (float)(int32_t)U(s15) * 0x1p-15f;
  M(r3) = U(s15);
  goto A1274;
A2cba:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2cba;
    goto done;
  }
  s2 = s1;
  goto Afd4;
A2cc2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2cc2;
    goto done;
  }
  s15 = s14 + s15;
  r3 = 0;
  C = (int32_t)r3;
  s14 = F(0x3f000000);
  M(r2 + 0) = r3;
  s10 = s15 * s14;
A2cd2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2cd2;
    goto done;
  }
  r1 = 0x20000368;
  s6 = F(0x3f000000);
  r0 = 0x2000d734;
  r4 = 75;
  C = (int32_t)r4;
  r2 = M(r1 + 0);
  r5 = 23;
  C = (int32_t)r5;
  r3 = 0x24030700;
  r8 = 5372;
  M(r0 + 0) = r2;
  r0 = r2 + (4);
  C = (int32_t)r0;
  s9 = F(0x3f649ba6);
  L = r0;
  H = r3;
  C = (int32_t)(L - H);
  r3 = r3 - (21504);
  M(r1 + 0) = r0;
  if (L >= H) {
    M(r1 + 0) = r3;
  }
  r2 = r2 - (r3);
  C = (int32_t)r2;
  r1 = 0x20000374;
  s15 = F(0x3ddb22d0);
  r2 = (int32_t)r2 >> (2);
  C = (int32_t)r2;
  s13 = F(M(r1));
  r1 = 0x2000d480;
  s11 = F(0x3e4ed917);
  s8 = s17 - s13;
  s12 = F(M(r1));
  s5 = F(0x3f4c49ba);
  s12 = s12 * s9;
  r0 = 0x200004e4;
  s7 = F(0x3f2b851f);
  s12 = fmaf(s10, s15, s12);
  M(r1) = U(s12);
  s14 = s10 - s12;
  r1 = 0x2000d6e4;
  M(r1) = U(s12);
  r1 = 0x2000d488;
  s15 = F(M(r1));
  s15 = s15 * s11;
  s15 = fmaf(s14, s5, s15);
  s14 = s17;
  s12 = s15 * s15;
  M(r1) = U(s15);
  r1 = 0x200004e8;
  s14 = fmaf(s12, s6, s14);
  s12 = F(0x3dcccccd);
  s15 = s15 * s14;
  s14 = F(M(r0));
  s14 = s13 * s14;
  s13 = F(M(r1));
  r1 = 0x20000518;
  s15 = s15 * s7;
  s14 = fmaf(s8, s13, s14);
  M(r1) = U(s9);
  M(r0) = U(s14);
  r0 = 0x20000494;
  r1 = M(r0 + 0);
  ip = r1 + (4);
  r1 = 0x2000051c;
  M(r1) = U(s11);
  r1 = 0x2000d694;
  M(r1) = U(s15);
  r1 = 0x2000d698;
  M(r1 + 0) = r4;
  r1 = 0x2402b300;
  r4 = 0x2000d6a4;
  L = ip;
  H = r1;
  C = (int32_t)(L - H);
  s13 = F(M(r4));
  if (L >= H) {
    r1 = r1 - (32768);
  }
  if (L < H) {
    r1 = r1 - (32768);
  }
  if (L < H) {
    M(r0) = ip;
  }
  if (L >= H) {
    ip = r1;
  }
  if (L < H) {
    M(sp + 0) = r1;
  }
  if (L >= H) {
    M(sp + 0) = r1;
  }
  if (L >= H) {
    M(r0 + 0) = r1;
  }
  r1 = 0x2000d6bc;
  s11 = F(M(r1));
  r1 = 0x200004e0;
  s13 = fmaf(s11, s12, -s13);
  s15 = fmaf(s14, s13, s15);
  s13 = F(M(r1));
  s12 = -s13;
  goto A2e9e;
A2e84:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2e84;
    goto done;
  }
  s14 = F(M(r7));
  r5 = r5 - (1);
  C = (int32_t)r5;
  s14 = fmaf(s12, s15, s14);
  s15 = fmaf(s13, s14, s15);
  M(r6) = U(s15);
  if (C == 0) {
    goto A2ece;
  }
A2e98:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2e98;
    goto done;
  }
  s15 = s14;
  r2 = r1;
A2e9e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2e9e;
    goto done;
  }
  r1 = r2 - (4);
  C = (int32_t)r1;
  r6 = r3 + (r2 << 2);
  r7 = r3 + (r1 << 2);
  r0 = r1 << 2;
  if (C >= 0) {
    goto A2e84;
  }
  r1 = r2 + (r8);
  r5 = r5 - (1);
  C = (int32_t)r5;
  r2 = r3 + (r1 << 2);
  r0 = r1 << 2;
  s14 = F(M(r2));
  s14 = fmaf(s12, s15, s14);
  s15 = fmaf(s13, s14, s15);
  M(r6) = U(s15);
  if (C != 0) {
    goto A2e98;
  }
A2ece:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x2ece;
    goto done;
  }
  r2 = 0x2000d490;
  r0 = r0 + (r3);
  r5 = M(sp + 0);
  M(r2 + 0) = r1;
  r2 = 0x2000d48c;
  M(sl) = U(s14);
  M(r2 + 0) = r1;
  r2 = ip - (2776);
  M(fp) = U(s14);
  L = r2;
  H = r5;
  C = (int32_t)(L - H);
  r5 = 0x2000d65c;
  r6 = 0x20000464;
  if (L < H) {
    r2 = 29992;
  }
  M(sp + 4) = r5;
  lr = 0x2000d60c;
  if (L < H) {
    r2 = r2 + (ip);
  }
  s7 = F(0x3f7df3b6);
  s11 = F(0x3c03126f);
  M(r5 + 0) = r2;
  r8 = r2 - (2936);
  r5 = 0x200004ec;
  s15 = F(M(r2));
  s12 = F(M(r5));
  r5 = 0x200004e4;
  s15 = fmaf(s12, s14, s15);
  s8 = F(0x3dcccccd);
  s14 = fmaf(-s12, s15, s14);
  M(sl) = U(s15);
  M(ip) = U(s14);
  ip = 5373;
  s9 = F(M(r5));
  r5 = 0x2000d63c;
  s14 = F(M(r6));
  s15 = F(M(r5 + 8));
  r6 = 0x2000d62c;
  s15 = s15 * s14;
  s12 = F(M(sl));
  s14 = F(M(r6 + 8));
  s10 = F(M(lr + 8));
  M(r5 + 8) = U(s14);
  r5 = 0x20000460;
  s13 = F(M(r5));
  r5 = 0x2000d6e4;
  s15 = fmaf(s14, s13, s15);
  s13 = F(M(lr));
  s13 = s13 * s7;
  s13 = fmaf(s12, s11, s13);
  M(r5) = U(s13);
  s14 = s12 - s13;
  r5 = 0x20000458;
  M(lr) = U(s13);
  s13 = F(M(r5));
  r5 = 0x2000d61c;
  s15 = fmaf(-s10, s13, s15);
  M(r6 + 8) = U(s14);
  s11 = F(M(r5 + 8));
  M(r5 + 8) = U(s10);
  r5 = 0x2000045c;
  s10 = F(0x3dcccccd);
  s13 = F(M(r5));
  r5 = 0x20000454;
  s15 = fmaf(-s11, s13, s15);
  s15 = s14 + s15;
  s14 = F(M(r5));
  r5 = 0x2000d6b8;
  M(lr + 8) = U(s15);
  s15 = s15 * s14;
  s14 = F(M(r5));
  r5 = 0x2000d6a0;
  s11 = s15;
  M(r5) = U(s12);
  r5 = 0x2000d6b0;
  s11 = fmaf(s14, s8, s11);
  M(r5) = U(s15);
  r5 = r1 - (4);
  C = (int32_t)r5;
  if (C < 0) {
    r5 = 5372;
  }
  if (C < 0) {
    r5 = r5 + (r1);
  }
  r1 = 0x200004e0;
  s11 = s11 * s9;
  s14 = F(M(r1));
  r1 = r3 + (r5 << 2);
  s12 = F(M(r1));
  r1 = r5 << (2);
  C = (int32_t)r1;
  s12 = fmaf(s11, s14, s12);
  r1 = r1 + (r3);
  s15 = s14 * s12;
  s11 = s15 - s11;
  M(r0) = U(s11);
  r0 = r5 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r5);
  }
  r5 = r3 + (r0 << 2);
  s13 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s13 = s13 - s15;
  s11 = s14 * s13;
  s12 = s12 + s11;
  M(r1) = U(s12);
  r1 = r0 - (4);
  C = (int32_t)r1;
  if (C < 0) {
    r1 = 5372;
  }
  if (C < 0) {
    r1 = r1 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r1 << 2);
  s15 = F(M(r5));
  r5 = r1 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s14 * s15;
  s13 = s13 + s11;
  M(r0) = U(s13);
  r0 = r1 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r1);
  }
  r1 = r3 + (r5);
  C = (int32_t)r1;
  r5 = r3 + (r0 << 2);
  s12 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s14 * s12;
  s15 = s15 + s11;
  M(r1) = U(s15);
  r1 = r0 - (4);
  C = (int32_t)r1;
  if (C < 0) {
    r1 = 5372;
  }
  if (C < 0) {
    r1 = r1 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r1 << 2);
  s13 = F(M(r5));
  r5 = r1 << (2);
  C = (int32_t)r5;
  s13 = s13 - s11;
  s11 = s14 * s13;
  s12 = s12 + s11;
  M(r0) = U(s12);
  r0 = r1 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r1);
  }
  r1 = r3 + (r5);
  C = (int32_t)r1;
  r5 = r3 + (r0 << 2);
  s15 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s14 * s15;
  s13 = s13 + s11;
  M(r1) = U(s13);
  r1 = r0 - (4);
  C = (int32_t)r1;
  if (C < 0) {
    r1 = 5372;
  }
  if (C < 0) {
    r1 = r1 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r1 << 2);
  s12 = F(M(r5));
  r5 = r1 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s14 * s12;
  s15 = s15 + s11;
  M(r0) = U(s15);
  r0 = r1 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r1);
  }
  r1 = r3 + (r5);
  C = (int32_t)r1;
  r5 = r3 + (r0 << 2);
  s13 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s13 = s13 - s11;
  s11 = s14 * s13;
  s12 = s12 + s11;
  M(r1) = U(s12);
  r1 = r0 - (4);
  C = (int32_t)r1;
  if (C < 0) {
    r1 = 5372;
  }
  if (C < 0) {
    r1 = r1 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r1 << 2);
  s15 = F(M(r5));
  r5 = r1 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s14 * s15;
  s13 = s13 + s11;
  M(r0) = U(s13);
  r0 = r1 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r1);
  }
  r1 = r3 + (r5);
  C = (int32_t)r1;
  r5 = r3 + (r0 << 2);
  s12 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s14 * s12;
  s15 = s15 + s11;
  M(r1) = U(s15);
  r1 = r0 - (4);
  C = (int32_t)r1;
  if (C < 0) {
    r1 = 5372;
  }
  if (C < 0) {
    r1 = r1 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r1 << 2);
  s13 = F(M(r5));
  r5 = r1 << (2);
  C = (int32_t)r5;
  s13 = s13 - s11;
  s11 = s14 * s13;
  s12 = s12 + s11;
  M(r0) = U(s12);
  r0 = r1 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r1);
  }
  r1 = r3 + (r5);
  C = (int32_t)r1;
  r5 = r3 + (r0 << 2);
  s15 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s14 * s15;
  s13 = s13 + s11;
  M(r1) = U(s13);
  r1 = r0 - (4);
  C = (int32_t)r1;
  if (C < 0) {
    r1 = 5372;
  }
  if (C < 0) {
    r1 = r1 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r1 << 2);
  s12 = F(M(r5));
  r5 = r1 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s14 * s12;
  s15 = s15 + s11;
  M(r0) = U(s15);
  r0 = r1 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r1);
  }
  r1 = r3 + (r5);
  C = (int32_t)r1;
  r5 = r3 + (r0 << 2);
  s13 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s13 = s13 - s11;
  s11 = s14 * s13;
  s12 = s12 + s11;
  M(r1) = U(s12);
  r1 = r0 - (4);
  C = (int32_t)r1;
  if (C < 0) {
    r1 = 5372;
  }
  if (C < 0) {
    r1 = r1 + (r0);
  }
  r0 = 0x2000d48c;
  M(r0 + 0) = r1;
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = 0x2000d490;
  M(r5 + 0) = r1;
  r5 = r3 + (r1 << 2);
  s15 = F(M(r5));
  s15 = s15 - s11;
  s13 = fmaf(s14, s15, s13);
  M(r0) = U(s13);
  r0 = r1 << (2);
  C = (int32_t)r0;
  r5 = M(sp + 0);
  M(sl) = U(s15);
  L = r8;
  H = r5;
  C = (int32_t)(L - H);
  r5 = M(sp + 4);
  M(fp) = U(s15);
  if (L < H) {
    r8 = 29832;
  }
  if (L < H) {
    r8 = r8 + (r2);
  }
  M(r5) = r8;
  r5 = 0x200004f0;
  s14 = F(M(r8));
  s13 = F(M(r5));
  s14 = fmaf(s13, s15, s14);
  s15 = fmaf(-s13, s14, s15);
  M(sl) = U(s14);
  M(r2) = U(s15);
  r2 = 0x2000d694;
  s14 = F(M(r2));
  r2 = 0x200004e4;
  s11 = F(M(r2));
  r2 = 0x200004e0;
  s13 = F(M(r2));
  r2 = 0x2000d6b4;
  s12 = -s13;
  s9 = F(M(r2));
  goto A32c4;
A32c4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x32c4;
    goto done;
  }
  r2 = 0x2000d6ac;
  s15 = F(M(r2));
  r2 = M(sl);
  s15 = fmaf(s9, s10, -s15);
  M(r4 + 0) = r2;
  r4 = 21;
  C = (int32_t)r4;
  s14 = fmaf(s15, s11, s14);
  goto A32fc;
A32e0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x32e0;
    goto done;
  }
  s15 = F(M(r6));
  r4 = r4 - (1);
  C = (int32_t)r4;
  s15 = fmaf(s12, s14, s15);
  s14 = fmaf(s13, s15, s14);
  M(r5) = U(s14);
  if (C == 0) {
    goto A332c;
  }
A32f4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x32f4;
    goto done;
  }
  s14 = s15;
  r1 = r2;
  r0 = r2 << (2);
  C = (int32_t)r0;
A32fc:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x32fc;
    goto done;
  }
  r2 = r1 - (3);
  C = (int32_t)r2;
  r5 = r3 + (r0);
  r6 = r3 + (r2 << 2);
  r7 = r2 << 2;
  if (C >= 0) {
    goto A32e0;
  }
  r2 = r1 + (ip);
  r4 = r4 - (1);
  C = (int32_t)r4;
  r1 = r3 + (r2 << 2);
  r7 = r2 << 2;
  s15 = F(M(r1));
  s15 = fmaf(s12, s14, s15);
  s14 = fmaf(s13, s15, s14);
  M(r5) = U(s14);
  if (C != 0) {
    goto A32f4;
  }
A332c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x332c;
    goto done;
  }
  r1 = 0x2000d490;
  r7 = r7 + (r3);
  r0 = M(sp + 0);
  M(r1 + 0) = r2;
  r1 = 0x2000d48c;
  M(sl) = U(s15);
  M(r1 + 0) = r2;
  r1 = r8 - (2792);
  M(fp) = U(s15);
  L = r1;
  H = r0;
  C = (int32_t)(L - H);
  r0 = 0x200004ec;
  r4 = 0x2000d62c;
  if (L < H) {
    r1 = 29976;
  }
  s13 = F(M(r0));
  r0 = 0x20000464;
  if (L < H) {
    r1 = r1 + (r8);
  }
  s1 = F(0x3f7df3b6);
  s2 = F(0x3c03126f);
  s14 = F(M(r1));
  s8 = F(0x3dcccccd);
  s14 = fmaf(s15, s13, s14);
  s15 = fmaf(-s13, s14, s15);
  M(sl) = U(s14);
  M(r8) = U(s15);
  s14 = F(M(r0));
  r0 = 0x20000460;
  s10 = F(M(r4 + 12));
  s0 = F(M(r0));
  r0 = 0x20000458;
  s12 = F(M(lr + 4));
  s3 = F(M(r0));
  r0 = 0x2000045c;
  s12 = s12 * s1;
  s11 = F(M(sl));
  s5 = F(M(r0));
  r0 = 0x20000454;
  s12 = fmaf(s11, s2, s12);
  s6 = F(M(r0));
  r0 = 0x2000d6b0;
  s7 = F(M(r0));
  r0 = 0x200004e4;
  M(lr + 4) = U(s12);
  s9 = F(M(r0));
  r0 = 0x200004e0;
  s13 = F(M(r0));
  r0 = 0x2000d63c;
  s15 = F(M(r0 + 12));
  M(r0 + 12) = U(s10);
  s15 = s15 * s14;
  s14 = F(M(lr + 12));
  r0 = 0x2000d61c;
  s15 = fmaf(s10, s0, s15);
  s4 = F(M(r0 + 12));
  M(r0 + 12) = U(s14);
  r0 = 0x2000d6e4;
  M(r0) = U(s12);
  r0 = 0x2000d6b8;
  s15 = fmaf(-s14, s3, s15);
  s14 = s11 - s12;
  M(r4 + 12) = U(s14);
  r4 = 0x2000d6a8;
  s15 = fmaf(-s4, s5, s15);
  M(r4) = U(s11);
  s15 = s14 + s15;
  M(lr + 12) = U(s15);
  s15 = s15 * s6;
  M(r0) = U(s15);
  r0 = r2 - (4);
  C = (int32_t)r0;
  s15 = fmaf(s7, s8, -s15);
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r0 << 2);
  r5 = r0 - (4);
  C = (int32_t)r5;
  s15 = s15 * s9;
  s9 = F(0x3f266666);
  s14 = F(M(r2));
  if (C < 0) {
    r5 = 5372;
  }
  r2 = r0 << 2;
  s14 = fmaf(-s15, s13, s14);
  if (C < 0) {
    r5 = r5 + (r0);
  }
  r2 = r2 + (r3);
  r0 = r3 + (r5 << 2);
  s12 = s13 * s14;
  s15 = s15 + s12;
  M(r7) = U(s15);
  s15 = F(M(r0));
  r0 = r5 << (2);
  C = (int32_t)r0;
  s15 = s15 - s12;
  r0 = r0 + (r3);
  s11 = s13 * s15;
  s14 = s11 + s14;
  M(r2) = U(s14);
  r2 = r5 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r5);
  }
  r5 = r3 + (r2 << 2);
  s12 = F(M(r5));
  r5 = r2 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s12 * s13;
  s15 = s11 + s15;
  M(r0) = U(s15);
  r0 = r2 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r5);
  C = (int32_t)r2;
  r5 = r3 + (r0 << 2);
  s14 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s14 = s14 - s11;
  s11 = s13 * s14;
  s12 = s12 + s11;
  M(r2) = U(s12);
  r2 = r0 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r2 << 2);
  s15 = F(M(r5));
  r5 = r2 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s13 * s15;
  s14 = s14 + s11;
  M(r0) = U(s14);
  r0 = r2 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r5);
  C = (int32_t)r2;
  r5 = r3 + (r0 << 2);
  s12 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s13 * s12;
  s15 = s11 + s15;
  M(r2) = U(s15);
  r2 = r0 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r2 << 2);
  s14 = F(M(r5));
  r5 = r2 << (2);
  C = (int32_t)r5;
  s14 = s14 - s11;
  s11 = s13 * s14;
  s12 = s11 + s12;
  M(r0) = U(s12);
  r0 = r2 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r5);
  C = (int32_t)r2;
  r5 = r3 + (r0 << 2);
  s15 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s13 * s15;
  s14 = s11 + s14;
  M(r2) = U(s14);
  r2 = r0 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r2 << 2);
  s12 = F(M(r5));
  r5 = r2 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s13 * s12;
  s15 = s11 + s15;
  M(r0) = U(s15);
  r0 = r2 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r5);
  C = (int32_t)r2;
  r5 = r3 + (r0 << 2);
  s14 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s14 = s14 - s11;
  s11 = s13 * s14;
  s12 = s11 + s12;
  M(r2) = U(s12);
  r2 = r0 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r2 << 2);
  s15 = F(M(r5));
  r5 = r2 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s13 * s15;
  s14 = s11 + s14;
  M(r0) = U(s14);
  r0 = r2 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r5);
  C = (int32_t)r2;
  r5 = r3 + (r0 << 2);
  s12 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s13 * s12;
  s15 = s11 + s15;
  M(r2) = U(s15);
  r2 = r0 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r2 << 2);
  s14 = F(M(r5));
  r5 = r2 << (2);
  C = (int32_t)r5;
  s14 = s14 - s11;
  s11 = s13 * s14;
  s12 = s11 + s12;
  M(r0) = U(s12);
  r0 = r2 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r5);
  C = (int32_t)r2;
  r5 = r3 + (r0 << 2);
  s15 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s15 = s15 - s11;
  s11 = s13 * s15;
  s14 = s11 + s14;
  M(r2) = U(s14);
  r2 = r0 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r0);
  }
  r0 = r3 + (r5);
  C = (int32_t)r0;
  r5 = r3 + (r2 << 2);
  s12 = F(M(r5));
  r5 = r2 << (2);
  C = (int32_t)r5;
  s12 = s12 - s11;
  s11 = s13 * s12;
  s15 = s11 + s15;
  M(r0) = U(s15);
  r0 = r2 - (4);
  C = (int32_t)r0;
  if (C < 0) {
    r0 = 5372;
  }
  if (C < 0) {
    r0 = r0 + (r2);
  }
  r2 = r3 + (r5);
  C = (int32_t)r2;
  r5 = r3 + (r0 << 2);
  s14 = F(M(r5));
  r5 = r0 << (2);
  C = (int32_t)r5;
  s14 = s14 - s11;
  s11 = s13 * s14;
  s12 = s11 + s12;
  M(r2) = U(s12);
  r2 = r0 - (4);
  C = (int32_t)r2;
  if (C < 0) {
    r2 = 5372;
  }
  if (C < 0) {
    r2 = r2 + (r0);
  }
  r0 = 0x2000d490;
  M(r0 + 0) = r2;
  r0 = 0x2000d48c;
  M(r0 + 0) = r2;
  r2 = r3 + (r2 << 2);
  r3 = r3 + (r5);
  s15 = F(M(r2));
  r2 = M(sp + 0);
  s15 = s15 - s11;
  s14 = fmaf(s13, s15, s14);
  M(sl) = U(s15);
  M(fp) = U(s15);
  M(r3) = U(s14);
  r3 = r1 - (2808);
  L = r3;
  H = r2;
  C = (int32_t)(L - H);
  r2 = M(sp + 4);
  if (L < H) {
    r3 = 29960;
  }
  if (L < H) {
    r3 = r3 + (r1);
  }
  M(r2 + 0) = r3;
  r2 = 0x200004f0;
  s14 = F(M(r3));
  s13 = F(M(r2));
  goto A3724;
A3724:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3724;
    goto done;
  }
  r2 = 0x2000d6a0;
  s14 = fmaf(s13, s15, s14);
  s15 = fmaf(-s13, s14, s15);
  M(sl) = U(s14);
  M(r1) = U(s15);
  s15 = F(M(r2));
  r2 = 0x20000518;
  s11 = F(M(r4));
  s14 = F(M(r2));
  r2 = 0x2000051c;
  s15 = s15 + s11;
  s10 = s17 - s14;
  s12 = F(M(r2));
  r2 = 0x2000d6f0;
  s15 = s15 * s9;
  s11 = s17 - s12;
  s13 = F(M(r2));
  r2 = 0x2000d47c;
  s9 = F(M(r2));
  s14 = s14 * s9;
  s14 = fmaf(s15, s10, s14);
  M(r2) = U(s14);
  s15 = s15 - s14;
  r2 = 0x2000d6e4;
  M(r2) = U(s14);
  r2 = 0x2000d484;
  s14 = F(M(r2));
  s12 = s12 * s14;
  s12 = fmaf(s15, s11, s12);
  M(r2) = U(s12);
  r2 = 0x2000d738;
  M(r2 + 0) = r3;
  r3 = M(sl);
  r2 = 0x2000d6ac;
  M(r2 + 0) = r3;
  r3 = 21;
  C = (int32_t)r3;
  M(sp + 60) = r3;
  goto A2256;
A37a2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x37a2;
    goto done;
  }
  r3 = M(sp + 80);
A37a4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x37a4;
    goto done;
  }
  r5 = r3;
  M(sp + 40) = r3;
  goto A1b62;
A37ac:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x37ac;
    goto done;
  }
  r3 = M(sp + 84);
  goto A37a4;
A37b0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x37b0;
    goto done;
  }
  L = r2;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A1570;
  }
  r2 = 0x20000320;
  s13 = F(0x3f000000);
  s15 = (float)(int32_t)U(s15) * 0x1p-0f;
  s11 = F(M(r2));
  r2 = 0x20000134;
  s14 = s14 * s13;
  s13 = F(M(r2));
  r2 = 0x20000520;
  s13 = s13 * s11;
  s15 = s13 * s15;
  s14 = fminf(s15, s14);
  M(r2) = U(s14);
  goto A1570;
A37e4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x37e4;
    goto done;
  }
  s15 = s12 + s15;
  r3 = 0;
  C = (int32_t)r3;
  r2 = 0x2000d4cc;
  s10 = s15 * s11;
  M(r2 + 0) = r3;
  s9 = s10 * s21;
  goto A2094;
A37fa:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x37fa;
    goto done;
  }
  r2 = 0x2000d6c4;
  r3 = M(r2 + 0);
  r3 = r3 + (1);
  C = (int32_t)r3;
  M(r2 + 0) = r3;
  goto A143e;
A3806:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3806;
    goto done;
  }
  r3 = M(sp + 88);
  goto A37a4;
A380a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x380a;
    goto done;
  }
  r3 = 0xf6798;
  r2 = M(sp + 24);
  L = r2;
  H = r3;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto A38bc;
  }
A3812:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3812;
    goto done;
  }
  r3 = 0x2000d684;
  r2 = 0;
  C = (int32_t)r2;
  BYTE(r3 + 0) = r2;
  r3 = 1;
  C = (int32_t)r3;
  M(sp + 64) = r3;
A381c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x381c;
    goto done;
  }
  r3 = M(sp + 20);
  r2 = 0;
  C = (int32_t)r2;
  r8 = 0x200004b0;
  M(sp + 48) = r3;
  r3 = M(sp + 24);
  s13 = F(0x0);
  r1 = r3;
  M(sp + 12) = r3;
  r3 = 1;
  C = (int32_t)r3;
  M(sp + 24) = r2;
  M(r8) = U(s10);
  M(sp + 16) = r3;
  M(sp + 52) = r2;
  M(sp + 20) = r2;
  goto A1b40;
A3842:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3842;
    goto done;
  }
  r3 = 0x2000056c;
  s13 = F(M(r3));
  goto A15cc;
A384c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x384c;
    goto done;
  }
  r3 = 0x2000d69c;
  s1 = F(M(r3));
  goto A22e4;
A3856:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3856;
    goto done;
  }
  r3 = 0x41500000;
A3858:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3858;
    goto done;
  }
  M(r1 + 0) = r3;
  goto A2868;
A385e:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x385e;
    goto done;
  }
  r3 = 0x41880000;
  goto A3858;
A3862:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3862;
    goto done;
  }
  r3 = 0x2000d724;
  s5 = F(0x459c4000);
  s15 = F(M(r3));
  r3 = 0x2000d72c;
  s6 = F(M(r3));
  r3 = 0x20000564;
  s7 = s6 - s15;
  s7 = fabsf(s7);
  fc = (s7 > s5) - (s7 < s5);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    r0 = 1;
  }
  if (C > 0) {
    M(r3) = U(s16);
  }
  if (C > 0) {
    M(r2 + 0) = r0;
  }
  goto A29b4;
A3892:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x3892;
    goto done;
  }
  fc = (s15 > s6) - (s15 < s6);
  r2 = 0x2000d724;
  C = fc;
  L = C + 1;
  H = 1;
  if (C >= 0) {
    s15 = s3 - s7;
  }
  if (C < 0) {
    s15 = s3 + s7;
  }
  if (C >= 0) {
    s7 = -s7;
  }
  M(r2) = U(s15);
  goto A2a26;
A38b2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x38b2;
    goto done;
  }
  sp = sp + (100);
  goto done;
A38bc:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x38bc;
    goto done;
  }
  r3 = M(sp + 48);
  M(sp + 20) = r3;
  goto A381c;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn728(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                      uint32_t r3, float *ret) {
  uint32_t sp = 0x2001e800, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r3 = 0xe0001000;
  s15 = F(0x3f800000);
  r1 = 0x2000c6c8;
  r2 = M(r3 + 4);
  r3 = 0x24022510;
  r3 = BYTE(r3 + 309);
  sp = sp - (32);
  M(r1 + 0) = r2;
  r5 = r0;
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  r3 = 0x24022a44;
  r2 = 0x2000c588;
  s13 = F(M(r3));
  if (C != 0) {
    s12 = F(0x3f800000);
  }
  r1 = 0x2000c58c;
  s15 = s15 - s13;
  s11 = F(M(r2));
  s14 = F(M(r1));
  if (C != 0) {
    s18 = s12;
  }
  r1 = 0x2000c594;
  s14 = s15 * s14;
  r3 = 0x2000c6d4;
  r4 = 0x2000c590;
  if (C == 0) {
    s12 = F(0x3ea1cac1);
  }
  s14 = fmaf(s11, s13, s14);
  s11 = F(M(r4));
  if (C == 0) {
    s18 = F(0x404a8819);
  }
  M(r2) = U(s14);
  s16 = F(M(r1));
  r1 = 0x2000c6d8;
  s14 = F(M(r3));
  s16 = s15 * s16;
  s10 = F(M(r1));
  s15 = s15 * s10;
  s16 = fmaf(s13, s11, s16);
  s15 = fmaf(s13, s14, s15);
  M(r4) = U(s16);
  M(r3) = U(s15);
  s17 = F(M(r2));
  s15 = F(M(r3));
  r3 = 0x2000d686;
  s17 = s17 * s15;
  r3 = BYTE(r3 + 0);
  s17 = s17 * s12;
  if (r3 != 0)
    goto A7d2;
  r3 = 0x2000c57c;
  s15 = F(M(r3));
  s16 = s16 * s15;
A7d2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x7d2;
    goto done;
  }
  r0 = 0;
  r2 = 0x2000d686;
  r2 = BYTE(r2 + 0);
  if (r2 != 0)
    goto A7ee;
  r1 = 0x24022938;
  r1 = M(r1 + 120);
  r3 = r0 - (r1);
  C = (int32_t)r3;
  r1 = 0x2000c6d0;
  r1 = M(r1 + 0);
  L = r3;
  H = r1;
  C = (int32_t)(L - H);
  if (L > H) {
    r3 = 0x2000c6cc;
  }
  if (L > H) {
    M(r3 + 0) = r2;
  }
A7ee:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x7ee;
    goto done;
  }
  r3 = r5 << (2);
  C = (int32_t)r3;
  r1 = 0x38001060;
  r2 = 0x2000c4fc;
  M(sp + 28) = r3;
  r3 = r3 - (4);
  C = (int32_t)r3;
  r0 = r2 + (128);
  r6 = r1 + (r3);
  C = (int32_t)r6;
  M(sp + 24) = r3;
  r1 = r6;
A802:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x802;
    goto done;
  }
  r3 = M(r1 + 4);
  r1 = r1 + 4;
  r3 = r3 << (8);
  C = (int32_t)r3;
  s15 = F(r3);
  s15 = (float)(int32_t)U(s15) * 0x1p-31f;
  s15 = s17 * s15;
  M(r2) = U(s15);
  r2 += 4;
  L = r0;
  H = r2;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A802;
  }
  r0 = fn6b4(t, r0, r1, r2, r3, &s0);
  s15 = F(0x3c9374bc);
  s14 = F(M(r4));
  fc = (s14 > s15) - (s14 < s15);
  C = fc;
  L = C + 1;
  H = 1;
  if (C > 0) {
    goto Ac56;
  }
A834:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x834;
    goto done;
  }
  r4 = 0x2000c598;
  r5 = r4 + (128);
  r3 = r4;
A83c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x83c;
    goto done;
  }
  s0 = F(M(r3));
  s0 = s0 * s18;
  r0 = fn1b3cc(t, r0, r1, r2, r3, &s0);
  M(r3) = U(s0);
  r3 += 4;
  L = r5;
  H = r3;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A83c;
  }
  r3 = 0x24022510;
  r3 = BYTE(r3 + 332);
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto Ab26;
  }
  M(sp + 16) = r3;
  s9 = F(0x3f800000);
  r3 = 0x24022a4c;
  fp = 0x2000c62c;
  r3 = M(r3 + 0);
  r0 = 0x2000c634;
  M(sp + 20) = r3;
  r3 = 0x2000c6e0;
  r1 = 0x2000c5a0;
  s15 = F(M(r3));
  r3 = 0x2000c4f4;
  s6 = F(0x3a03126f);
  ip = M(r3);
  r3 = 0x2000c618;
  s8 = F(0x0);
  r3 = M(r3 + 0);
  s7 = F(0x3f7fbe77);
  M(sp + 8) = r3;
  r3 = 0x2000c63c;
  s13 = F(M(fp));
  r3 = M(r3 + 0);
  s14 = F(M(r0));
  M(sp + 12) = r3;
  r3 = 0x24022a48;
  r2 = 0x2000c64c;
  r3 = M(r3 + 0);
  sl = 0x2000c620;
  r9 = 0x2000c624;
  s5 = F(0xba03126f);
  M(sp + 4) = r1;
  goto Aa0c;
A8b2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x8b2;
    goto done;
  }
  fc = (s13 > 0.0) - (s13 < 0.0);
  C = fc;
  L = C + 1;
  H = 1;
  if (C != 0) {
    goto Aa1a;
  }
  r1 = 0x2000c6e4;
  lr = 1;
  s12 = s6;
  s11 = s6;
  M(r1) = U(s6);
  ip = lr;
  r1 = 0x2000c630;
  M(r1) = U(s6);
A8d8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x8d8;
    goto done;
  }
  s15 = s15 + s11;
  r1 = 0x2000c6e0;
  s13 = s13 + s12;
  s15 = fminf(s9, s15);
  s15 = fmax(s8, s15);
  fc = (s15 > s7) - (s15 < s7);
  s13 = fminf(s9, s13);
  M(r1) = U(s15);
  s13 = fmax(s8, s13);
  M(fp) = U(s13);
  C = fc;
  L = C + 1;
  H = 1;
  if (C <= 0) {
    goto A924;
  }
  s13 = F(M(sp + 8));
  r8 = 0;
  r1 = 0x2000c630;
  s12 = (float)U(s13);
  s13 = s9 / s12;
  s13 = -s13;
  M(r1) = U(s13);
  r1 = 0x2000c6c4;
  BYTE(r1) = r8;
A924:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x924;
    goto done;
  }
  r1 = M(sp + 8);
  L = r1;
  H = lr;
  C = (int32_t)(L - H);
  if (L < H) {
    goto Aae8;
  }
  r1 = 0x2000c6dc;
  s11 = F(M(sl));
  s13 = F(M(r1));
A936:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x936;
    goto done;
  }
  r1 = M(sp + 4);
  s14 = s15 * s14;
  s15 = s9 - s15;
  lr = r3 + (8);
  s12 = F(M(r1 + -8));
  r2 = r2 + (8);
  C = (int32_t)r2;
  s14 = s14 * s11;
  s10 = F(M(r1 + -4));
  s12 = s13 * s12;
  r1 = 0x2000c6e0;
  s13 = s13 * s10;
  s14 = fmaf(s12, s15, s14);
  M(r3) = U(s14);
  s15 = F(M(r1));
  s14 = F(M(r0 + 4));
  s11 = F(M(sl));
  s12 = s9 - s15;
  s14 = s15 * s14;
  r1 = 0xd01d4c00;
  s14 = s14 * s11;
  s11 = F(M(r9));
  s14 = fmaf(s13, s12, s14);
  M(r3 + 4) = U(s14);
  r3 = 0xd0000000;
  L = lr;
  H = r1;
  C = (int32_t)(L - H);
  if (L < H) {
    r3 = lr;
  }
  r1 = M(sp + 12);
  lr = r3 - (r1 << 3);
  r1 = 0xd0000000;
  L = lr;
  H = r1;
  C = (int32_t)(L - H);
  r1 = 0x24022a54;
  s13 = F(M(r1));
  if (L < H) {
    lr = lr + (1916928);
  }
  r1 = 0x2000c628;
  if (L < H) {
    lr = lr + (3072);
  }
  s4 = s9 - s13;
  s12 = F(M(r1));
  s11 = s13 * s11;
  s14 = F(M(lr));
  s12 = s13 * s12;
  s10 = F(M(lr + 4));
  s11 = fmaf(s14, s4, s11);
  r1 = M(sp + 4);
  s13 = F(M(fp));
  s12 = fmaf(s10, s4, s12);
  r1 = r1 + (8);
  C = (int32_t)r1;
  M(sp + 4) = r1;
  r1 = 0x2000c628;
  s14 = s14 - s11;
  M(r9) = U(s11);
  s11 = s10 - s12;
  M(r1) = U(s12);
  s10 = s14 * s13;
  r1 = 0x2000c6cc;
  M(r0) = U(s14);
  s12 = s11 * s13;
  M(r0 + 4) = U(s11);
  M(r2 + -16) = U(s10);
  M(r2 + -12) = U(s12);
  L = r2;
  H = r1;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto Abf4;
  }
Aa0c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xa0c;
    goto done;
  }
  r1 = 0x2000c6c4;
  lr = BYTE(r1);
  L = lr;
  H = 0;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto A8b2;
  }
Aa1a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xa1a;
    goto done;
  }
  r1 = 0x2000c6e4;
  ip = ip + (1);
  s11 = F(M(r1));
  lr = ip;
  r1 = 0x2000c630;
  s12 = F(M(r1));
  goto A8d8;
Aae8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xae8;
    goto done;
  }
  r1 = 0x24022a58;
  ip = 0x24022a50;
  s12 = F(M(r1));
  r1 = 0x2000c640;
  s12 = F(saturated(s12 * 0x1p0f));
  s11 = F(M(ip));
  s13 = F(M(r1));
  r1 = 0x2000c6e4;
  ip = 0xf4240;
  M(r1) = U(s5);
  r1 = 0x2000c6dc;
  M(fp) = U(s8);
  M(r1) = U(s13);
  r1 = M(sp + 20);
  M(sl) = U(s11);
  M(sp + 8) = r1;
  r1 = 1;
  C = (int32_t)r1;
  M(sp + 12) = U(s12);
  M(sp + 16) = r1;
  goto A936;
Ab26:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xb26;
    goto done;
  }
  r2 = 128;
  C = (int32_t)r2;
  r1 = 0;
  C = (int32_t)r1;
  r0 = 0x2000c644;
  clear_words(t, r0, r2);
  s15 = F(0x0);
  s14 = s15;
Ab38:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xb38;
    goto done;
  }
  r2 = 0x2000c59c;
  r1 = 0x2000c64c;
  r3 = r2 - (4);
  C = (int32_t)r3;
  goto Ab48;
Ab40:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xb40;
    goto done;
  }
  s14 = F(M(r1 + -4));
  s15 = F(M(r1 + -8));
Ab48:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xb48;
    goto done;
  }
  s12 = F(M(r3 + 4));
  r3 = r3 + (8);
  C = (int32_t)r3;
  s13 = F(M(r2 + -4));
  r2 = r2 + (8);
  C = (int32_t)r2;
  s14 = fmaf(s12, s16, s14);
  L = r3;
  H = r5;
  C = (int32_t)(L - H);
  s15 = fmaf(s16, s13, s15);
  r1 = r1 + (8);
  M(r2 + -12) = U(s14);
  M(r3 + -4) = U(s15);
  if (C != 0) {
    goto Ab40;
  }
  r1 = 0x38001160;
  r3 = M(sp + 24);
  r1 = r1 + (r3);
  r2 = r1;
Ab74:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xb74;
    goto done;
  }
  s15 = F(M(r4));
  r4 += 4;
  s15 = F(saturated(s15 * 0x1p31f));
  r3 = U(s15);
  L = r4;
  H = r5;
  C = (int32_t)(L - H);
  r3 = r3 >> 8;
  M(r2 + 4) = r3;
  r2 = r2 + 4;
  if (C != 0) {
    goto Ab74;
  }
  r3 = 0x2000d686;
  r3 = BYTE(r3 + 0);
  if (r3 != 0)
    goto Abb0;
  r3 = 0x240224e0;
  r3 = BYTE(r3 + 0);
  r3 = r3 & (2);
  C = (int32_t)r3;
  if (C != 0) {
    goto Ac46;
  }
  r2 = 0x38001060;
  BYTE(r2 + 522) = r3;
  BYTE(r2 + 522 + 1) = r3 >> 8;
  r3 = 0x24022938;
  r3 = BYTE(r3 + 124);
  r3 = r3 << (7);
  C = (int32_t)r3;
Abaa:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xbaa;
    goto done;
  }
  r2 = 0x38001060;
  BYTE(r2 + 516) = r3;
  BYTE(r2 + 516 + 1) = r3 >> 8;
Abb0:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xbb0;
    goto done;
  }
  r3 = 0x24022510;
  r3 = BYTE(r3 + 311);
  if (r3 == 0)
    goto Abd4;
  r3 = 0x38001060;
  r3 = M(r3 + 264);
  L = r3;
  H = 0;
  C = (int32_t)(L - H);
  if (C == 0) {
    goto Ac42;
  }
Abc2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xbc2;
    goto done;
  }
  r2 = 0x380010dc;
  r3 = M(sp + 28);
  r2 = r2 + (r3);
Abc8:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xbc8;
    goto done;
  }
  r3 = M(r6 + 4);
  r6 = r6 + 4;
  L = r2;
  H = r6;
  C = (int32_t)(L - H);
  M(r1 + 4) = r3;
  r1 = r1 + 4;
  if (C != 0) {
    goto Abc8;
  }
Abd4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xbd4;
    goto done;
  }
  r4 = 0x2000c6c8;
  r3 = 0xe0001000;
  r0 = M(r4 + 0);
  r3 = M(r3 + 4);
  r2 = 0x2000c580;
  r3 = r3 - (r0);
  C = (int32_t)r3;
  r1 = M(r2 + 0);
  M(r4 + 0) = r3;
  L = r3;
  H = r1;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto Abea;
  }
  M(r2 + 0) = r3;
Abea:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xbea;
    goto done;
  }
  sp = sp + (32);
  goto done;
Abf4:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xbf4;
    goto done;
  }
  r2 = 0x2000c4f4;
  M(r2) = ip;
  r2 = 0x24022a48;
  M(r2 + 0) = r3;
  r3 = lr + (4);
  r2 = 0x2000c61c;
  M(r2 + 0) = r3;
  r3 = M(sp + 16);
  if (r3 == 0)
    goto Ac16;
  r3 = 0x2000c618;
  r2 = M(sp + 8);
  M(r3 + 0) = r2;
  r3 = 0x2000c63c;
  r2 = M(sp + 12);
  M(r3 + 0) = r2;
Ac16:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xc16;
    goto done;
  }
  r3 = 0x24022934;
  s15 = F(0x437f0000);
  s13 = F(M(r3));
  r3 = 0x2000c598;
  s14 = s13 / s15;
Ac26:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xc26;
    goto done;
  }
  s15 = F(M(r3));
  s15 = s15 * s14;
  M(r3) = U(s15);
  r3 += 4;
  L = r3;
  H = r5;
  C = (int32_t)(L - H);
  if (C != 0) {
    goto Ac26;
  }
  r3 = 0x2000c644;
  s14 = F(M(r3 + 4));
  s15 = F(M(r3));
  goto Ab38;
Ac42:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xc42;
    goto done;
  }
  goto Abc2;
Ac46:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xc46;
    goto done;
  }
  r3 = 0x24022938;
  r2 = 0x38001060;
  r3 = BYTE(r3 + 124);
  r3 = r3 << (7);
  C = (int32_t)r3;
  BYTE(r2 + 522) = r3;
  BYTE(r2 + 522 + 1) = r3 >> 8;
  goto Abaa;
Ac56:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0xc56;
    goto done;
  }
  r2 = 32;
  C = (int32_t)r2;
  r1 = 0x2000c598;
  r0 = 0x2000c4fc;
  r0 = fncd8(t, r0, r1, r2, r3, &s0);
  goto A834;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn6b4(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                      uint32_t r3, float *ret) {
  uint32_t sp = 0x2001ea00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  r3 = 0x24022938;
  r3 = BYTE(r3 + 88);
  r3 = r3 - (1);
  C = (int32_t)r3;
  L = r3;
  H = 1;
  C = (int32_t)(L - H);
  if (L <= H) {
    goto A6c2;
  }
  goto done;
A6c2:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x6c2;
    goto done;
  }
  r3 = 0x2000c4fc;
  r1 = M(r3 + 8);
  r2 = M(r3 + 24);
  ip = M(r3);
  r0 = M(r3 + 16);
  M(r3 + 12) = r1;
  M(r3 + 28) = r2;
  r1 = M(r3 + 40);
  r2 = M(r3 + 56);
  lr = M(r3 + 32);
  M(r3 + 4) = ip;
  M(r3 + 20) = r0;
  ip = M(r3 + 48);
  r0 = M(r3 + 64);
  M(r3 + 44) = r1;
  M(r3 + 60) = r2;
  r1 = M(r3 + 72);
  r2 = M(r3 + 88);
  M(r3 + 36) = lr;
  M(r3 + 52) = ip;
  lr = M(r3 + 80);
  ip = M(r3 + 96);
  M(r3 + 68) = r0;
  M(r3 + 76) = r1;
  r0 = M(r3 + 104);
  r1 = M(r3 + 112);
  M(r3 + 92) = r2;
  r2 = M(r3 + 120);
  M(r3 + 84) = lr;
  M(r3 + 100) = ip;
  M(r3 + 108) = r0;
  M(r3 + 116) = r1;
  M(r3 + 124) = r2;
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1b3cc(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001ec00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  s14 = fabsf(s0);
  s15 = F(0x3f7ff972);
  fc = (s14 > s15) - (s14 < s15);
  C = fc;
  L = C + 1;
  H = 1;
  if (C < 0) {
    goto A1b3ee;
  }
  fc = (s0 > 0.0) - (s0 < 0.0);
  s0 = F(0xbf7ff972);
  C = fc;
  L = C + 1;
  H = 1;
  s0 = (C >= 0) ? s15 : s0;
A1b3ee:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b3ee;
    goto done;
  }
  goto done;
done:
  *ret = s0;
  return r0;
}
static uint32_t fn1b300(Capistan *t, uint32_t r0, uint32_t r1, uint32_t r2,
                        uint32_t r3, float *ret) {
  uint32_t sp = 0x2001ee00, L = 0, H = 0, lr = 0, ip = 0, sl = 0, fp = 0,
           r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0;
  int C = 0, fc = 0;
  double d0 = 0, d6 = 0, d7 = 0;
  float s0 = *ret, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0,
        s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
        s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0,
        s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
  L = r0;
  H = 39;
  C = (int32_t)(L - H);
  if (C <= 0) {
    goto A1b324;
  }
  L = r0;
  H = 69;
  C = (int32_t)(L - H);
  if (C <= 0) {
    goto A1b32a;
  }
  L = r0;
  H = 109;
  C = (int32_t)(L - H);
  if (C <= 0) {
    goto A1b330;
  }
  L = r0;
  H = 149;
  C = (int32_t)(L - H);
  if (C <= 0) {
    goto A1b336;
  }
  L = r0;
  H = 179;
  C = (int32_t)(L - H);
  if (C <= 0) {
    goto A1b33c;
  }
  s15 = F(0x40800000);
  L = r0;
  H = 220;
  C = (int32_t)(L - H);
  s0 = F(0x40400000);
  s0 = (C >= 0) ? s15 : s0;
  goto done;
A1b324:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b324;
    goto done;
  }
  s0 = F(0x3e800000);
  goto done;
A1b32a:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b32a;
    goto done;
  }
  s0 = F(0x3eaaa64c);
  goto done;
A1b330:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b330;
    goto done;
  }
  s0 = F(0x3f000000);
  goto done;
A1b336:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b336;
    goto done;
  }
  s0 = F(0x3f800000);
  goto done;
A1b33c:
  if (t->fault || !t->budget--) {
    if (!t->fault)
      t->fault = 0x1b33c;
    goto done;
  }
  s0 = F(0x40000000);
  goto done;
done:
  *ret = s0;
  return r0;
}
