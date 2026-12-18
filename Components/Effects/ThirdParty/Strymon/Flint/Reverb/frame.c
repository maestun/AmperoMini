#include <math.h>
#include <string.h>
#include "tank.h"
#pragma STDC FP_CONTRACT OFF

static float
F(unsigned x) {
    float y;
    memcpy(&y, &x, 4);
    return y;
}

static unsigned
U(float x) {
    unsigned y;
    memcpy(&y, &x, 4);
    return y;
}

static uint32_t*
ptr(Tank* t, unsigned a) {
    if (!(a & 3)) {
        if (a < 0x20000) {
            return &t->low[a / 4];
        }
        if (a >= 0x20000000 && a < 0x20020000) {
            return &t->ram[(a - 0x20000000) / 4];
        }
        if (a >= 0x24000000 && a < 0x24080000) {
            return &t->ax[(a - 0x24000000) / 4];
        }
    }
    t->fault = a ? a : 1;
    return &t->dummy;
}

#define M(a) (*ptr(t, a))

int
tank_frame(Tank* t, int mode, float input, float* out) {

    unsigned sp = 0x2001fe00, lr = 0, L = 0, H = 0, budget = 4096;
    int C = 0;

    unsigned r0 = 0, r1 = 0, r2 = 0, r3 = 0, r4 = 0, r5 = 0, r6 = 0, r7 = 0, r8 = 0, r9 = 0, r10 = 0, r11 = 0, r12 = 0;
    float s0 = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0, s8 = 0, s9 = 0, s10 = 0, s11 = 0, s12 = 0,
          s13 = 0, s14 = 0, s15 = 0, s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0, s23 = 0, s24 = 0,
          s25 = 0, s26 = 0, s27 = 0, s28 = 0, s29 = 0, s30 = 0, s31 = 0;
    s11 = input;
    if (mode == 0) {
        for (int n = 0; n < 3; n++) {
            s11 *= fmaf(-s11 * s11, .5f, 1.5f);
        }
        s11 *= .3f;
    }
    goto A1016;
A1016:
    if (!budget-- || t->fault) {
        return 0x1016;
    }
    /* 1016 */ r2 = 0x2000d18c;
    /* 1018 */ r4 = 0x2000cf44;
    /* 101a */ s9 = F(M(r2));
    /* 101e */ s10 = F(M(r4));
    /* 1022 */ r3 = 0x2000d1cc;
    /* 1024 */ s13 = s9 - (s10);
    /* 1028 */ r0 = 0x2000d16c;
    /* 102a */ s14 = F(M(r3));
    /* 102e */ s15 = F(0x3f6d7732);
    /* 1032 */ r12 = 0x2000ceec;
    /* 1036 */ r6 = 0x2000cf84;
    /* 1038 */ s14 = fmaf(s13, s15, s14);
    /* 103c */ s13 = F(M(r0));
    /* 1040 */ s12 = F(M(r12));
    /* 1044 */ goto A1134;
A1134:
    if (!budget-- || t->fault) {
        return 0x1134;
    }
    /* 1134 */ s15 = F(M(r6));
    /* 1138 */ M(r2) = U(s13);
    /* 113c */ s12 = s13 - (s12);
    /* 1140 */ r2 = 0x2000d1ac;
    /* 1142 */ s15 = s11 - (s15);
    /* 1146 */ s8 = F(0x3ee0c49c);
    /* 114a */ s13 = F(M(r2));
    /* 114e */ s7 = F(0x3dcbfb16);
    /* 1152 */ M(r3) = U(s13);
    /* 1156 */ s13 = fmaf(s12, s8, s13);
    /* 115a */ s14 = fmaf(s15, s7, s14);
    /* 115e */ M(r2) = U(s9);
    /* 1162 */ r2 = 0x2000d054;
    /* 1164 */ M(r0) = U(s11);
    /* 1168 */ r7 = 0x2000cecc;
    /* 116a */ r5 = 0x2000cf64;
    /* 116c */ r0 = 0x2000cf24;
    /* 116e */ r3 = M(r2);
    /* 1170 */ lr = M(r7);
    /* 1174 */ r3 = r3 + (0x1);
    C = (int32_t)r3;
    /* 1176 */ M(r7) = U(s13);
    /* 117a */ r7 = M(r5);
    /* 117c */ M(r5) = U(s10);
    /* 1180 */ L = r3;
    H = 0x2;
    C = (int32_t)L > (int32_t)H ? 1 : (L == H ? 0 : -1);
    /* 1182 */ r5 = M(r0);
    /* 1184 */ M(r0) = U(s14);
    /* 1188 */ r0 = 0x2000ceb4;
    /* 118a */ M(r2) = r3;
    /* 118c */ M(r0) = U(s13);
    /* 1190 */ r0 = 0x2000cf0c;
    /* 1192 */ M(r12) = lr;
    /* 1196 */ M(r6) = r7;
    /* 1198 */ M(r4) = r5;
    /* 119a */ M(r0) = U(s14);
    /* 119e */ if (C == 0) { goto A2d56; }
    /* 11a2 */ L = r3;
    H = 0x1;
    C = (int32_t)L > (int32_t)H ? 1 : (L == H ? 0 : -1);
    /* 11a4 */ if (C == 0) { goto A1c98; }
A11a8:
    if (!budget-- || t->fault) {
        return 0x11a8;
    }
    /* 11a8 */ r2 = 0x2000d190;
    /* 11aa */ r4 = 0x2000cf48;
    /* 11ac */ s10 = F(M(r2));
    /* 11b0 */ s12 = F(M(r4));
    /* 11b4 */ r3 = 0x2000d1d0;
    /* 11b6 */ s13 = s10 - (s12);
    /* 11ba */ r0 = 0x2000d170;
    /* 11bc */ s14 = F(M(r3));
    /* 11c0 */ s15 = F(0x3f6d7732);
    /* 11c4 */ r12 = 0x2000cef0;
    /* 11c8 */ s14 = fmaf(s13, s15, s14);
    /* 11cc */ r6 = 0x2000cf88;
    /* 11ce */ s15 = F(M(r0));
    /* 11d2 */ s13 = F(M(r12));
    /* 11d6 */ M(r2) = U(s15);
    /* 11da */ s15 = s15 - (s13);
    /* 11de */ s13 = F(M(r6));
    /* 11e2 */ r2 = 0x2000d1b0;
    /* 11e4 */ s13 = s11 - (s13);
    /* 11e8 */ s8 = F(0x3dcbfb16);
    /* 11ec */ s9 = F(0x3ee0c49c);
    /* 11f0 */ M(r0) = U(s11);
    /* 11f4 */ s14 = fmaf(s13, s8, s14);
    /* 11f8 */ s13 = F(M(r2));
    /* 11fc */ M(r2) = U(s10);
    /* 1200 */ M(r3) = U(s13);
    /* 1204 */ s13 = fmaf(s15, s9, s13);
    /* 1208 */ r2 = 0x2000d058;
    /* 120a */ r7 = 0x2000ced0;
    /* 120c */ r5 = 0x2000cf68;
    /* 120e */ r0 = 0x2000cf28;
    /* 1210 */ r3 = M(r2);
    /* 1212 */ lr = M(r7);
    /* 1216 */ r3 = r3 + (0x1);
    C = (int32_t)r3;
    /* 1218 */ M(r7) = U(s13);
    /* 121c */ r7 = M(r5);
    /* 121e */ M(r5) = U(s12);
    /* 1222 */ L = r3;
    H = 0x2;
    C = (int32_t)L > (int32_t)H ? 1 : (L == H ? 0 : -1);
    /* 1224 */ r5 = M(r0);
    /* 1226 */ M(r0) = U(s14);
    /* 122a */ r0 = 0x2000ceb8;
    /* 122c */ M(r2) = r3;
    /* 122e */ M(r0) = U(s13);
    /* 1232 */ r0 = 0x2000cf10;
    /* 1234 */ M(r12) = lr;
    /* 1238 */ M(r6) = r7;
    /* 123a */ M(r4) = r5;
    /* 123c */ M(r0) = U(s14);
    /* 1240 */ if (C == 0) { goto A2d6a; }
    /* 1244 */ L = r3;
    H = 0x1;
    C = (int32_t)L > (int32_t)H ? 1 : (L == H ? 0 : -1);
    /* 1246 */ if (C == 0) { goto A2ed6; }
A124a:
    if (tank_step(t, mode, s11, out)) {
        return -1;
    }
    s12 = out[0];
    s15 = out[1];
    M(sp + 12) = 0x2001b2c0;
A1a34:
    if (!budget-- || t->fault) {
        return 0x1a34;
    }
    /* 1a34 */ r2 = 0x200003a4;
    /* 1a36 */ s11 = 1.000000e+00;
    /* 1a3a */ r3 = 0x2000d164;
    /* 1a3c */ s10 = 5.000000e-01;
    /* 1a40 */ s14 = F(M(r2));
    /* 1a44 */ r2 = 0x2000d15c;
    /* 1a46 */ s13 = F(M(r3));
    /* 1a4a */ s11 = s11 - (s14);
    /* 1a4e */ s6 = F(M(r2));
    /* 1a52 */ r2 = 0x2000d168;
    /* 1a54 */ s13 = s14 * (s13);
    /* 1a58 */ r4 = 0x2000cf4c;
    /* 1a5a */ s4 = F(M(r2));
    /* 1a5e */ s13 = fmaf(s11, s12, s13);
    /* 1a62 */ s5 = F(M(r4));
    /* 1a66 */ s14 = s14 * (s4);
    /* 1a6a */ r0 = 0x2000d1d4;
    /* 1a6c */ s8 = F(0x3f6d7732);
    /* 1a70 */ r12 = 0x2000cef4;
    /* 1a74 */ s14 = fmaf(s11, s15, s14);
    /* 1a78 */ r6 = 0x2000cf8c;
    /* 1a7a */ s11 = F(M(r12));
    /* 1a7e */ M(r3) = U(s13);
    /* 1a82 */ s13 = s12 - (s13);
    /* 1a86 */ r3 = 0x2000d194;
    /* 1a88 */ r5 = 0x2000d1b4;
    /* 1a8a */ s7 = F(M(r3));
    /* 1a8e */ s12 = fmaf(s13, s6, s12);
    /* 1a92 */ M(r2) = U(s14);
    /* 1a96 */ s14 = s15 - (s14);
    /* 1a9a */ r2 = M(sp + 0xc);
    /* 1a9c */ s13 = s7 - (s5);
    /* 1aa0 */ s4 = F(0x3ee0c49c);
    /* 1aa4 */ M(r2) = U(s14);
    /* 1aa8 */ s15 = fmaf(s6, s14, s15);
    /* 1aac */ r2 = 0x2000d174;
    /* 1aae */ s14 = F(M(r0));
    /* 1ab2 */ s9 = F(0x3dcbfb16);
    /* 1ab6 */ s14 = fmaf(s13, s8, s14);
    /* 1aba */ s13 = F(M(r2));
    /* 1abe */ M(r2) = U(s12);
    /* 1ac2 */ M(r3) = U(s13);
    /* 1ac6 */ s11 = s13 - (s11);
    /* 1aca */ s13 = F(M(r6));
    /* 1ace */ r7 = 0x2000ced4;
    /* 1ad0 */ s12 = s12 - (s13);
    /* 1ad4 */ s13 = F(M(r5));
    /* 1ad8 */ M(r5) = U(s7);
    /* 1adc */ M(r0) = U(s13);
    /* 1ae0 */ s13 = fmaf(s11, s4, s13);
    /* 1ae4 */ r5 = 0x2000cf6c;
    /* 1ae6 */ s14 = fmaf(s12, s9, s14);
    /* 1aea */ r0 = 0x2000cf2c;
    /* 1aec */ r1 = 0x2000d184;
    /* 1aee */ r3 = 0x2000cf04;
    /* 1af0 */ r2 = 0x2000d1c4;
    /* 1af2 */ lr = M(r7);
    /* 1af6 */ M(r7) = U(s13);
    /* 1afa */ r7 = M(r5);
    /* 1afc */ M(r5) = U(s5);
    /* 1b00 */ r5 = M(r0);
    /* 1b02 */ s6 = F(M(r1));
    /* 1b06 */ s7 = F(M(r2));
    /* 1b0a */ s12 = F(M(r3));
    /* 1b0e */ M(r4) = r5;
    /* 1b10 */ s3 = s7;
    /* 1b14 */ r5 = 0x2000cebc;
    /* 1b16 */ s12 = s6 - (s12);
    /* 1b1a */ r4 = 0x2000d1a4;
    /* 1b1c */ M(r5) = U(s13);
    /* 1b20 */ r5 = 0x2000cf14;
    /* 1b22 */ s3 = fmaf(s12, s4, s3);
    /* 1b26 */ M(r0) = U(s14);
    /* 1b2a */ s12 = s13 + (s14);
    /* 1b2e */ r0 = 0x2000cf5c;
    /* 1b30 */ M(r6) = r7;
    /* 1b32 */ M(r12) = lr;
    /* 1b36 */ s12 = s12 * (s10);
    /* 1b3a */ M(r5) = U(s14);
    /* 1b3e */ s13 = F(M(r4));
    /* 1b42 */ goto A1c18;
A1c18:
    if (!budget-- || t->fault) {
        return 0x1c18;
    }
    /* 1c18 */ s11 = F(M(r0));
    /* 1c1c */ M(r2) = U(s13);
    /* 1c20 */ r2 = 0x2000d1e4;
    /* 1c22 */ s13 = s13 - (s11);
    /* 1c26 */ M(r4) = U(s6);
    /* 1c2a */ s14 = F(M(r2));
    /* 1c2e */ r4 = 0x2000cf9c;
    /* 1c30 */ s14 = fmaf(s13, s8, s14);
    /* 1c34 */ M(r1) = U(s15);
    /* 1c38 */ s13 = F(M(r4));
    /* 1c3c */ r5 = 0x2000cec4;
    /* 1c3e */ s15 = s15 - (s13);
    /* 1c42 */ r1 = 0x2000cf7c;
    /* 1c44 */ M(r5) = U(s3);
    /* 1c48 */ r5 = 0x2000cee4;
    /* 1c4a */ s14 = fmaf(s15, s9, s14);
    /* 1c4e */ M(r2) = U(s7);
    /* 1c52 */ r6 = M(r5);
    /* 1c54 */ r2 = 0x2000cf3c;
    /* 1c56 */ M(r3) = r6;
    /* 1c58 */ r3 = M(r1);
    /* 1c5a */ M(r5) = U(s3);
    /* 1c5e */ M(r4) = r3;
    /* 1c60 */ s15 = s3 + (s14);
    /* 1c64 */ r3 = M(r2);
    /* 1c66 */ M(r1) = U(s11);
    /* 1c6a */ M(r0) = r3;
    /* 1c6c */ s10 = s15 * (s10);
    /* 1c70 */ r3 = 0x2000cf1c;
    /* 1c72 */ M(r2) = U(s14);
    /* 1c76 */ M(r3) = U(s14);
    /* 1c7a */ goto A1ca4;
A1c98:
    if (!budget-- || t->fault) {
        return 0x1c98;
    }
    /* 1c98 */ r3 = 0x2001b354;
    /* 1c9a */ s12 = F(M(r3));
    /* 1c9e */ r3 = 0x2001b358;
    /* 1ca0 */ s10 = F(M(r3));
A1ca4:
    if (!budget-- || t->fault) {
        return 0x1ca4;
    }
    /* 1ca4 */ r2 = 0x2000d1a0;
    /* 1ca6 */ s9 = 5.000000e-01;
    /* 1caa */ r12 = 0x2000cf58;
    /* 1cae */ s8 = F(M(r2));
    /* 1cb2 */ s4 = F(M(r12));
    /* 1cb6 */ r4 = 0x2000d1a8;
    /* 1cb8 */ r3 = 0x2000cf60;
    /* 1cba */ s15 = s8 - (s4);
    /* 1cbe */ r5 = 0x2000d1e0;
    /* 1cc0 */ s7 = F(M(r3));
    /* 1cc4 */ s5 = F(M(r4));
    /* 1cc8 */ s11 = F(M(r5));
    /* 1ccc */ s14 = F(0x3f6d7732);
    /* 1cd0 */ s13 = s5 - (s7);
    /* 1cd4 */ r6 = 0x2000d1e8;
    /* 1cd6 */ s11 = fmaf(s15, s14, s11);
    /* 1cda */ r1 = 0x2000d180;
    /* 1cdc */ r10 = 0x2000cf00;
    /* 1ce0 */ s15 = F(M(r6));
    /* 1ce4 */ lr = 0x2000cf98;
    /* 1ce8 */ s15 = fmaf(s13, s14, s15);
    /* 1cec */ s14 = F(M(r1));
    /* 1cf0 */ s13 = F(M(r10));
    /* 1cf4 */ M(r2) = U(s14);
    /* 1cf8 */ s13 = s14 - (s13);
    /* 1cfc */ s14 = F(M(lr));
    /* 1d00 */ r2 = 0x2000cfa0;
    /* 1d02 */ s14 = s12 - (s14);
    /* 1d06 */ s2 = F(0x3dcbfb16);
    /* 1d0a */ r7 = 0x2000d1c0;
    /* 1d0c */ r0 = 0x2000d188;
    /* 1d0e */ s11 = fmaf(s14, s2, s11);
    /* 1d12 */ s14 = F(M(r2));
    /* 1d16 */ M(r1) = U(s12);
    /* 1d1a */ s14 = s10 - (s14);
    /* 1d1e */ r1 = 0x2000cf08;
    /* 1d20 */ s3 = F(0x3ee0c49c);
    /* 1d24 */ s6 = F(M(r0));
    /* 1d28 */ s15 = fmaf(s14, s2, s15);
    /* 1d2c */ s14 = F(M(r7));
    /* 1d30 */ s12 = F(M(r1));
    /* 1d34 */ M(r5) = U(s14);
    /* 1d38 */ s14 = fmaf(s13, s3, s14);
    /* 1d3c */ r5 = 0x2000d1c8;
    /* 1d3e */ s12 = s6 - (s12);
    /* 1d42 */ M(r7) = U(s8);
    /* 1d46 */ s8 = F(M(r5));
    /* 1d4a */ r9 = 0x2000cee0;
    /* 1d4e */ s13 = s8;
    /* 1d52 */ r8 = 0x2000cf78;
    /* 1d56 */ r11 = M(r9);
    /* 1d5a */ M(r9) = U(s14);
    /* 1d5e */ s13 = fmaf(s12, s3, s13);
    /* 1d62 */ r9 = M(r8);
    /* 1d66 */ s12 = s14 + (s11);
    /* 1d6a */ M(r8) = U(s4);
    /* 1d6e */ r8 = 0x2000cec0;
    /* 1d72 */ r7 = 0x2000cf38;
    /* 1d74 */ M(r8) = U(s14);
    /* 1d78 */ s12 = s12 * (s9);
    /* 1d7c */ r8 = 0x2000cf18;
    /* 1d80 */ r3 = 0x2001b2b8;
    /* 1d82 */ s3 = s13 + (s15);
    /* 1d86 */ M(r8) = U(s11);
    /* 1d8a */ M(lr) = r9;
    /* 1d8e */ r8 = 0x2000cec8;
    /* 1d92 */ s9 = s3 * (s9);
    /* 1d96 */ lr = M(r7);
    /* 1d9a */ M(r3) = U(s12);
    /* 1d9e */ M(r12) = lr;
    /* 1da2 */ r3 = 0x2001b354;
    /* 1da4 */ lr = 0x2000cee8;
    /* 1da8 */ M(r8) = U(s13);
    /* 1dac */ r8 = 0x2000cf20;
    /* 1db0 */ r12 = 0x2000cf80;
    /* 1db4 */ M(r3) = U(s12);
    /* 1db8 */ M(r7) = U(s11);
    /* 1dbc */ r3 = 0x2001b2b8;
    /* 1dbe */ M(r10) = r11;
    /* 1dc2 */ M(r8) = U(s15);
    /* 1dc6 */ M(r0) = U(s10);
    /* 1dca */ r0 = M(lr);
    /* 1dce */ r7 = 0x2000cf40;
    /* 1dd0 */ M(r3 + 4) = U(s9);
    /* 1dd4 */ M(r1) = r0;
    /* 1dd6 */ r3 = 0x2001b358;
    /* 1dd8 */ r1 = M(r12);
    /* 1ddc */ M(r3) = U(s9);
    /* 1de0 */ M(r2) = r1;
    /* 1de2 */ r3 = 0x2000cf60;
    /* 1de4 */ r2 = M(r7);
    /* 1de6 */ M(r6) = U(s8);
    /* 1dea */ M(r3) = r2;
    /* 1dec */ r3 = M(sp + 0x40);
    /* 1dee */ M(r5) = U(s5);
    /* 1df2 */ L = r3;
    H = 0x1;
    C = (int32_t)L > (int32_t)H ? 1 : (L == H ? 0 : -1);
    /* 1df4 */ M(r4) = U(s6);
    /* 1df8 */ M(lr) = U(s13);
    /* 1dfc */ M(r12) = U(s7);
    /* 1e00 */ M(r7) = U(s15);
    out[0] = s12;
    out[1] = s9;
    return t->fault ? -3 : 0;
A2d56:
    if (!budget-- || t->fault) {
        return 0x2d56;
    }
    /* 2d56 */ s14 = s13 + (s14);
    /* 2d5a */ r3 = 0x0;
    /* 2d5c */ s15 = 5.000000e-01;
    /* 2d60 */ M(r2) = r3;
    /* 2d62 */ s11 = s14 * (s15);
    /* 2d66 */ goto A11a8;
A2d6a:
    if (!budget-- || t->fault) {
        return 0x2d6a;
    }
    /* 2d6a */ s14 = s13 + (s14);
    /* 2d6e */ r3 = 0x0;
    /* 2d70 */ s15 = 5.000000e-01;
    /* 2d74 */ M(r2) = r3;
    /* 2d76 */ s11 = s14 * (s15);
    /* 2d7a */ goto A124a;
A2ed6:
    if (!budget-- || t->fault) {
        return 0x2ed6;
    }
    /* 2ed6 */ r3 = 0x2001b354;
    /* 2ed8 */ s12 = F(M(r3));
    /* 2edc */ r3 = 0x2001b358;
    /* 2ede */ s15 = F(M(r3));
    /* 2ee2 */ r3 = 0x2001b2c0;
    /* 2ee4 */ M(sp + 0xc) = r3;
    /* 2ee6 */ goto A1a34;
}
