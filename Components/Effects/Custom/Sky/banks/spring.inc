/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void spring_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_199, count_1c1, count_208, count_24d, count_34b, count_381, count_3b8;
    bank_start(v, IN, OUT, 16);
    /* 007 */ r[23] += 0xffffffe8u;
    /* 008 */ {
        U value = r[32];
        r[2] = value;
    }
    /* 009 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00a */ {
        U value = r[33];
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[34];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00e */ {
        U value = r[35];
        r[2] = value;
    }
    /* 00f */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 010 */ {
        U value = r[16];
        r[2] = value;
    }
    /* 011 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 012 */ {
        U value = r[17];
        r[2] = value;
    }
    /* 013 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 014 */ {
        U value = r[18];
        r[2] = value;
    }
    /* 015 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 016 */ {
        U value = r[19];
        r[2] = value;
    }
    /* 017 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 018 */ {
        U value = r[21];
        r[2] = value;
    }
    /* 019 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 01a */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 01b */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 01c */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 01d */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 01e */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 01f */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 020 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        *p = r[26];
    }
    /* 021 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 022 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 023 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 024 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 025 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 026 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 027 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 028 */ r[15] = 0x3ba3d700u;
    /* 029 */ r[0] = v->dm[0x1833];
    /* 02a */ {
        U value = r[8];
        r[11] = rounded(fp(r[0]) * fp(r[15]));
        r[20] = value;
    }
    /* 02b */ r[2] = v->dm[0x1832];
    /* 02c */ r[0] = 0x3f7eb852u;
    /* 02d */ r[15] = rounded(fp(r[2]) * fp(r[0]));
    /* 02e */ r[1] = v->dm[0x18d2];
    /* 02f */ r[7] = 0x3f7fbe77u;
    /* 030 */ r[6] = 0x3a831200u;
    /* 031 */ r[2] = v->dm[0x18d1];
    /* 032 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[1] = rounded(fp(r[1]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    /* 033 */ r[2] = rounded(fp(r[2]) * fp(r[6]));
    /* 034 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 035 */ s[7] = r[87] = 0x3f7fbe77u;
    /* 036 */ s[6] = r[86] = 0x3a831200u;
    /* 037 */ r[19] = 0xe1874u;
    /* 038 */ r[21] = 0xe187cu;
    /* 039 */ v->dm[0x1832] = r[0];
    /* 03a */ v->dm[0x18d2] = r[2];
    /* 03b */ v->simd = 1;
    /* 03c */
    /* 03d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = *p;
        s[2] = *q;
    }
    /* 03e */ {
        U value = r[19];
        r[11] = rounded(fp(r[2]) * fp(r[6]));
        s[11] = rounded(fp(s[2]) * fp(s[6]));
        r[18] = value;
    }
    /* 03f */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 040 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[7]));
        s[15] = rounded(fp(s[2]) * fp(s[7]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 041 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[11] = rounded(fp(r[2]) * fp(r[6]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[11] = rounded(fp(s[2]) * fp(s[6]));
            s[1] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 042 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[1] = rounded(fp(r[2]) * fp(r[6]));
        s[1] = rounded(fp(s[2]) * fp(s[6]));
    }
    /* 043 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 044 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[7]));
        s[15] = rounded(fp(s[2]) * fp(s[7]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 045 */ {
        U value = r[19];
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[2] = rounded(fp(r[2]) * fp(r[6]));
            r[0] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[2] = rounded(fp(s[2]) * fp(s[6]));
            s[0] = flags(v, sum);
        }
        r[31] = value;
    }
    /* 046 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[18] += 2;
    }
    /* 047 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[0] = *p;
        s[0] = *q;
    }
    /* 048 */ r[0] = rounded(fp(r[0]) * fp(r[7]));
    s[0] = rounded(fp(s[0]) * fp(s[7]));
    /* 049 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    s[1] = flags(v, rounded(fp(s[1]) + fp(s[0])));
    /* 04a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
    }
    /* 04b */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[1] = *p;
        s[1] = *q;
    }
    /* 04c */ r[1] = rounded(fp(r[1]) * fp(r[7]));
    s[1] = rounded(fp(s[1]) * fp(s[7]));
    /* 04d */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    s[2] = flags(v, rounded(fp(s[2]) + fp(s[1])));
    /* 04e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 04f */ v->simd = 0;
    /* 050 */
    /* 051 */ r[2] = v->dm[0x18cf];
    /* 052 */ r[15] = rounded(fp(r[2]) * fp(r[7]));
    /* 053 */ r[2] = v->dm[0x1852];
    /* 054 */ r[1] = rounded(fp(r[2]) * fp(r[6]));
    /* 055 */ r[2] = v->dm[0x18d0];
    /* 056 */ r[11] = rounded(fp(r[2]) * fp(r[6]));
    /* 057 */ r[2] = v->dm[0x1851];
    /* 058 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    /* 059 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 05a */ r[1] = flags(v, r[12]);
    /* 05b */ take = v->z;
    v->dm[0x1851] = r[2];
    v->dm[0x18cf] = r[0];
    if (take)
        goto L424;
    /* 05e */ {
        U value = r[39];
        r[2] = flags(v, r[4] + 1);
        r[1] = value;
    }
    /* 05f */ r[2] = flags(v, r[2] - r[8]);
    /* 060 */ {
        U value = r[2];
        r[0] = flags(v, r[12] - 1);
        r[36] = value;
    }
    /* 061 */ r[2] = 0x2u;
    /* 062 */ r[2] = flags(v, r[4] + r[2]);
    /* 063 */ r[20] += r[36];
    r[2] = flags(v, r[2] - r[8]);
    /* 064 */ r[12] = 0x2u;
    /* 065 */ {
        U value = r[2];
        r[2] = flags(v, r[12] - r[2]);
        r[35] = value;
    }
    /* 066 */ {
        U value = r[2];
        r[2] = shift_word(r[0], (int32_t)r[1]);
        r[34] = value;
    }
    /* 067 */ r[2] = flags(v, r[2] + 1);
    /* 068 */ r[16] = 0xb8086u;
    /* 069 */ r[26] = 0x0u;
    /* 06a */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
L6b:;
    /* 06b */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 06c */ r[2] = v->dm[0xc6a];
    /* 06d */ r[12] = rounded(fp(r[12]) * fp(r[2]));
    /* 06e */ v->dm[0x1812] = r[12];
    /* 06f */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        r[8] = *p;
    }
    /* 070 */ {
        U value = r[20];
        r[10] = rounded(fp(r[8]) * fp(r[2]));
        r[30] = value;
    }
    /* 071 */ r[11] = flags(v, rounded(fp(r[12]) + fp(r[10])));
    /* 072 */ r[3] = v->dm[0x1891];
    /* 073 */ r[1] = 0x3f800000u;
    /* 074 */ r[0] = v->dm[0x1841];
    /* 075 */ r[13] = flags(v, rounded(fp(r[1]) - fp(r[3])));
    /* 076 */ r[6] = v->dm[0x1892];
    /* 077 */ {
        U sum = rounded(fabsf(fp(r[11])));
        r[12] = rounded(fp(r[3]) * fp(r[6]));
        r[2] = flags(v, sum);
    }
    /* 078 */ r[4] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 079 */ r[1] = v->dm[0x183f];
    /* 07a */ r[7] = v->dm[0x1840];
    /* 07b */ r[8] = rounded(fp(r[13]) * fp(r[2]));
    /* 07c */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[2] = rounded(fp(r[1]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 07d */ r[1] = rounded(fp(r[0]) * fp(r[7]));
    /* 07e */ r[15] = 0x3c23d70au;
    /* 07f */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 080 */ r[0] = flags(v, rounded(fminf(fp(r[8]), fp(r[15]))));
    /* 081 */ r[14] = 0x38d1b717u;
    /* 082 */ v->z = fp(r[2]) == fp(r[14]);
    v->lt = fp(r[2]) < fp(r[14]);
    /* 083 */ v->dm[0x1813] = r[10];
    /* 084 */ v->dm[0x1814] = r[11];
    /* 085 */ take = !v->lt;
    v->dm[0x1840] = r[2];
    v->dm[0x1892] = r[0];
    if (take)
        goto L8f;
    /* 088 */ r[20] = 0x3f800000u;
    /* 089 */ v->dm[0x183f] = r[20];
    /* 08a */ r[20] = 0x3f7fbe77u;
    /* 08b */ v->dm[0x1841] = r[20];
    /* 08c */ r[20] = v->dm[0x1842];
    v->dm[0x1839] = r[20];
    goto L90;
L8f:;
/* 08f */
L90:;
    /* 090 */ r[2] = v->dm[0x1814];
    /* 091 */ r[4] = 0x3ca3d70au;
    /* 092 */ r[1] = v->dm[0x1849];
    /* 093 */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 094 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 095 */ r[2] = 0x3cc94e10u;
    /* 096 */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 097 */ r[8] = rounded(fp(r[2]) * fp(r[4]));
    /* 098 */ r[2] = 0x3fbc9fb5u;
    /* 099 */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 09a */ r[1] = 0x400ebae1u;
    /* 09b */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 09c */ r[12] = rounded(fp(r[1]) * fp(r[4]));
    /* 09d */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 09e */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 09f */ r[13] = 0x3d2fc7fdu;
    /* 0a0 */ r[1] = rounded(fp(r[2]) * fp(r[13]));
    /* 0a1 */ r[14] = 0x3f75e991u;
    /* 0a2 */ r[8] = rounded(fp(r[2]) * fp(r[1]));
    /* 0a3 */ r[1] = rounded(fp(r[2]) * fp(r[14]));
    /* 0a4 */ r[15] = 0x3fe9bddbu;
    /* 0a5 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0a6 */ r[12] = rounded(fp(r[2]) * fp(r[15]));
    /* 0a7 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0a8 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0a9 */ r[7] = 0x3dad1ce6u;
    /* 0aa */ r[1] = rounded(fp(r[2]) * fp(r[7]));
    /* 0ab */ r[6] = 0x3f855840u;
    /* 0ac */ r[8] = rounded(fp(r[2]) * fp(r[1]));
    /* 0ad */ r[1] = rounded(fp(r[2]) * fp(r[6]));
    /* 0ae */ r[5] = 0x3fec40b6u;
    /* 0af */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0b0 */ r[12] = rounded(fp(r[2]) * fp(r[5]));
    /* 0b1 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0b2 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0b3 */ r[3] = 0x3e025243u;
    /* 0b4 */ r[1] = rounded(fp(r[2]) * fp(r[3]));
    /* 0b5 */ r[8] = rounded(fp(r[2]) * fp(r[1]));
    /* 0b6 */ r[1] = 0x3f72a7f8u;
    /* 0b7 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 0b8 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0b9 */ r[1] = 0x3fdf6052u;
    /* 0ba */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 0bb */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0bc */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0bd */ r[11] = 0x3e105cfcu;
    /* 0be */ r[1] = rounded(fp(r[2]) * fp(r[11]));
    /* 0bf */ r[10] = 0x3f2923d3u;
    /* 0c0 */ r[8] = rounded(fp(r[2]) * fp(r[1]));
    /* 0c1 */ r[1] = rounded(fp(r[2]) * fp(r[10]));
    /* 0c2 */ r[9] = 0x3fc09f6du;
    /* 0c3 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0c4 */ r[12] = rounded(fp(r[2]) * fp(r[9]));
    /* 0c5 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0c6 */ r[4] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0c7 */ v->dm[0x180e] = r[4];
    /* 0c8 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xca;
    bank_call(v, 0xb2092);
    r[23]++;
    /* 0cb */ r[2] = flags(v, r[0]);
    /* 0cc */ take = v->z;
    if (take)
        goto Ld1;
    /* 0cd */ r[20] = 0x0u;
    /* 0ce */ v->dm[0x180e] = r[20];
    goto Ld2;
Ld1:;
/* 0d1 */
Ld2:;
    /* 0d2 */ r[1] = v->dm[0x180e];
    /* 0d3 */ r[2] = 0x3f19999au;
    /* 0d4 */ r[4] = rounded(fp(r[1]) * fp(r[2]));
    /* 0d5 */ r[2] = 0x3c7190e1u;
    /* 0d6 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 0d7 */ r[8] = rounded(fp(r[2]) * fp(r[4]));
    /* 0d8 */ r[2] = 0x3f625940u;
    /* 0d9 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 0da */ r[0] = 0x3fab46a8u;
    /* 0db */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 0dc */ r[12] = rounded(fp(r[1]) * fp(r[0]));
    /* 0dd */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 0de */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 0df */ r[1] = rounded(fp(r[2]) * fp(r[14]));
    /* 0e0 */ r[0] = rounded(fp(r[2]) * fp(r[13]));
    /* 0e1 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0e2 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 0e3 */ r[12] = rounded(fp(r[2]) * fp(r[15]));
    /* 0e4 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0e5 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0e6 */ r[1] = rounded(fp(r[2]) * fp(r[6]));
    /* 0e7 */ r[0] = rounded(fp(r[2]) * fp(r[7]));
    /* 0e8 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0e9 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 0ea */ r[12] = rounded(fp(r[2]) * fp(r[5]));
    /* 0eb */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0ec */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0ed */ r[1] = 0x3f72a7f8u;
    /* 0ee */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 0ef */ r[0] = rounded(fp(r[2]) * fp(r[3]));
    /* 0f0 */ r[12] = 0x3fdf6052u;
    /* 0f1 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0f2 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 0f3 */ r[12] = rounded(fp(r[2]) * fp(r[12]));
    /* 0f4 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0f5 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0f6 */ r[1] = rounded(fp(r[2]) * fp(r[10]));
    /* 0f7 */ r[0] = rounded(fp(r[2]) * fp(r[11]));
    /* 0f8 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 0f9 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 0fa */ r[12] = rounded(fp(r[2]) * fp(r[9]));
    /* 0fb */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0fc */ r[8] = v->dm[0x184b];
    r[4] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    v->pc = 0xfe;
    bank_call(v, 0xb209b);
    /* 0ff */ r[1] = v->dm[0x18fc];
    /* 100 */ r[2] = v->dm[0x18f8];
    /* 101 */ {
        U value = r[0];
        r[8] = rounded(fp(r[2]) * fp(r[1]));
        r[4] = value;
    }
    /* 102 */ r[12] = v->dm[0x18fd];
    /* 103 */ r[3] = v->dm[0x18f9];
    /* 104 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 105 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 106 */ r[8] = rounded(fp(r[3]) * fp(r[1]));
    /* 107 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 108 */ v->dm[0x182e] = r[12];
    /* 109 */ r[12] = rounded(fp(r[2]) * fp(r[12]));
    /* 10a */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 10b */ r[20] = v->dm[0x1856];
    /* 10c */ v->dm[0x182d] = r[1];
    /* 10d */ v->dm[0x18fc] = r[1];
    /* 10e */ r[1] = v->dm[0x18fa];
    /* 10f */ {
        U value = r[20];
        r[1] = rounded(fp(r[0]) * fp(r[1]));
        r[2] = value;
    }
    /* 110 */ v->dm[0x182c] = r[0];
    /* 111 */ v->dm[0x18fd] = r[0];
    /* 112 */ r[0] = v->dm[0x1840];
    /* 113 */ r[2] = flags(v, r[2] + 1);
    /* 114 */ r[8] = 0x4f516au;
    /* 115 */ v->dm[0x180e] = r[1];
    /* 116 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 117 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
        v->z = r[2] == r[8];
        v->lt = r[2] < r[8];
    }
    /* 118 */ v->dm[0x1856] = r[2];
    /* 119 */ take = v->lt;
    if (take)
        goto L11e;
    /* 11a */ r[20] = 0x4e18eau;
    /* 11b */ v->dm[0x1856] = r[20];
    goto L11f;
L11e:;
/* 11e */
L11f:;
    /* 11f */ r[2] = v->dm[0x1890];
    /* 120 */ r[1] = v->dm[0x188d];
    /* 121 */ r[0] = v->dm[0x188e];
    /* 122 */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 123 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 124 */ v->dm[0x188e] = r[0];
    /* 125 */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 126 */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 127 */ r[0] = flags(v, r[1] & 0x7fffffffu);
    /* 128 */ v->z = fp(r[0]) == fp(r[2]);
    v->lt = fp(r[0]) < fp(r[2]);
    /* 129 */ v->dm[0x188d] = r[1];
    /* 12a */ take = !v->lt;
    if (take)
        goto L134;
    /* 12b */ r[2] = v->dm[0x188d];
    /* 12c */ r[1] = v->dm[0x188f];
    /* 12d */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 12e */ take = !v->lt;
    if (take)
        goto L134;
    /* 12f */ r[20] = 0x3f800000u;
    /* 130 */ v->dm[0x188e] = r[20];
    /* 131 */ r[20] = 0x0u;
    v->dm[0x188d] = r[20];
    goto L135;
L134:;
/* 134 */
L135:;
    /* 135 */ r[2] = v->dm[0x188d];
    /* 136 */ v->dm[0x188f] = r[2];
    /* 137 */ r[1] = v->dm[0x1839];
    /* 138 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 139 */ r[11] = 0x3f800000u;
    /* 13a */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 13b */ r[0] = v->dm[0x18d2];
    /* 13c */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 13d */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 13e */ v->dm[0x183d] = r[2];
    /* 13f */ r[0] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 140 */ r[1] = flags(v, rounded((float)(int32_t)r[0]));
    /* 141 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 142 */ v->dm[0x181a] = r[2];
    /* 143 */ r[15] = rounded(fp(r[2]) * fp(r[2]));
    /* 144 */ r[4] = 0x3f000000u;
    /* 145 */ r[1] = 0x3fc00000u;
    /* 146 */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 147 */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 148 */ r[10] = rounded(fp(r[2]) * fp(r[1]));
    /* 149 */ r[1] = v->dm[0x1856];
    /* 14a */ r[1] = flags(v, r[1] - r[0]);
    /* 14b */ r[14] = flags(v, r[1] - 1);
    /* 14c */ v->dm[0x181e] = r[14];
    /* 14d */ r[5] = 0x40000000u;
    /* 14e */ {
        U sum = rounded(fp(r[10]) + fp(r[12]));
        r[10] = rounded(fp(r[2]) * fp(r[5]));
        r[1] = flags(v, sum);
    }
    /* 14f */ v->dm[0x1831] = r[1];
    /* 150 */ r[2] = flags(v, rounded(fp(r[15]) - fp(r[2])));
    /* 151 */ {
        U sum = rounded(fp(r[10]) - fp(r[15]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 152 */ v->dm[0x182f] = r[1];
    /* 153 */ r[4] = 0x4e18eau;
    /* 154 */ v->z = r[14] == r[4];
    v->lt = r[14] < r[4];
    /* 155 */ take = !v->lt;
    v->dm[0x1830] = r[2];
    v->dm[0x1819] = r[0];
    if (take)
        goto L15c;
    /* 158 */ r[20] = v->dm[0x181e];
    /* 159 */ r[20] += 0x13880u;
    v->dm[0x181e] = r[20];
    goto L15d;
L15c:;
/* 15c */
L15d:;
    /* 15d */ r[20] = v->dm[0x181e];
    /* 15e */ {
        U value = r[20];
        r[2] = value;
    }
    /* 15f */ r[2] = flags(v, r[2] + 1);
    /* 160 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[2] == r[8];
        v->lt = r[2] < r[8];
        r[1] = *p;
    }
    /* 161 */ r[12] = v->dm[0x182f];
    /* 162 */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 163 */ take = v->lt;
    v->dm[0x180e] = r[1];
    v->dm[0x181e] = r[2];
    if (take)
        goto L16a;
    /* 166 */ r[20] = 0x4e18eau;
    /* 167 */ v->dm[0x181e] = r[20];
    goto L16b;
L16a:;
/* 16a */
L16b:;
    /* 16b */ r[20] = v->dm[0x181e];
    /* 16c */ r[2] = v->dm[0x1830];
    /* 16d */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 16e */ {
        U value = r[20];
        r[12] = rounded(fp(r[12]) * fp(r[2]));
        r[2] = value;
    }
    /* 16f */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 170 */ r[2] = flags(v, r[2] + 1);
    /* 171 */ v->z = r[2] == r[8];
    v->lt = r[2] < r[8];
    /* 172 */ take = v->lt;
    v->dm[0x180e] = r[1];
    v->dm[0x181e] = r[2];
    if (take)
        goto L179;
    /* 175 */ r[20] = 0x4e18eau;
    /* 176 */ v->dm[0x181e] = r[20];
    goto L17a;
L179:;
/* 179 */
L17a:;
    /* 17a */ r[12] = v->dm[0x183e];
    /* 17b */ r[8] = v->dm[0x1840];
    /* 17c */ r[20] = v->dm[0x181e];
    /* 17d */ r[15] = v->dm[0x1831];
    /* 17e */ {
        U value = r[20];
        r[2] = value;
    }
    /* 17f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, r[2] + r[0]);
        r[2] = *p;
    }
    /* 180 */ r[2] = rounded(fp(r[2]) * fp(r[15]));
    /* 181 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 182 */ r[1] = flags(v, r[0] - r[12]);
    /* 183 */ v->z = r[1] == r[4];
    v->lt = r[1] < r[4];
    /* 184 */ r[0] = rounded(fp(r[2]) * fp(r[8]));
    /* 185 */ v->dm[0x180e] = r[2];
    /* 186 */ take = !v->lt;
    v->dm[0x1814] = r[0];
    v->dm[0x181f] = r[1];
    if (take)
        goto L18d;
    /* 189 */ r[20] = v->dm[0x181f];
    /* 18a */ r[20] += 0x13880u;
    v->dm[0x181f] = r[20];
    goto L18e;
L18d:;
/* 18d */
L18e:;
    /* 18e */ r[20] = v->dm[0x181f];
    /* 18f */ r[28] = v->dm[0x1814];
    /* 190 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 191 */ r[1] = v->dm[0x1835];
    /* 192 */ r[2] = flags(v, r[1]);
    /* 193 */ take = (v->lt || v->z);
    {
        U value = r[37];
        r[36] = value;
    }
    v->dm[0x1815] = r[36];
    if (take)
        goto L1ac;
    /* 196 */ r[0] = v->dm[0x181f];
    /* 197 */ r[20] = 0xe1836u;
    /* 198 */ {
        U value = r[39];
        r[2] = value;
    }
    /* 199 */ count_199 = r[1];
    if (!count_199 || count_199 > 100000)
        bank_fail(v, "loop", count_199);
L19a:;
    /* 19a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[2] = flags(v, 0u - r[2]);
        r[1] = *p;
    }
    /* 19b */ r[1] = flags(v, r[0] - r[1]);
    /* 19c */ v->z = r[1] == r[4];
    v->lt = r[1] < r[4];
    /* 19d */ v->dm[0x181e] = r[1];
    /* 19e */ take = !v->lt;
    if (take)
        goto L1a3;
    /* 19f */ r[21] = v->dm[0x181e];
    /* 1a0 */ r[21] += 0x13880u;
    v->dm[0x181e] = r[21];
    goto L1a4;
L1a3:;
/* 1a3 */
L1a4:;
    /* 1a4 */ r[21] = v->dm[0x181e];
    /* 1a5 */ r[1] = flags(v, rounded((float)(int32_t)r[2]));
    /* 1a6 */ r[12] = v->dm[0x1815];
    /* 1a7 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 1a8 */ r[1] = rounded(fp(r[8]) * fp(r[1]));
    /* 1a9 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 1aa */ v->dm[0x1810] = r[8];
    /* 1ab */ v->dm[0x1815] = r[1];
    if (--count_199)
        goto L19a;
L1ac:;
    /* 1ac */ r[2] = v->dm[0x1855];
    /* 1ad */ v->dm[0x1818] = r[2];
    /* 1ae */ r[2] = flags(v, r[2] + 1);
    /* 1af */ v->dm[0x1855] = r[2];
    /* 1b0 */ r[1] = 0xb99a6u;
    /* 1b1 */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 1b2 */ take = v->lt;
    r[20] = v->dm[0x1815];
    v->dm[0x180e] = r[20];
    if (take)
        goto L1b9;
    /* 1b5 */ r[20] = 0xb8086u;
    /* 1b6 */ v->dm[0x1855] = r[20];
    goto L1ba;
L1b9:;
/* 1b9 */
L1ba:;
    /* 1ba */ r[2] = v->dm[0x1818];
    /* 1bb */ r[1] = 0xb8086u;
    /* 1bc */ r[2] = flags(v, r[2] - r[1]);
    /* 1bd */ r[4] = v->dm[0x18c3];
    /* 1be */ r[8] = v->dm[0x184c];
    /* 1bf */ r[13] = 0x1920u;
    /* 1c0 */ r[1] = v->dm[0x180e];
    /* 1c1 */ count_1c1 = 101;
L1c2:;
    /* 1c2 */ r[0] = flags(v, r[2] - r[4]);
    /* 1c3 */ r[0] = flags(v, r[0]);
    /* 1c4 */ take = !v->lt;
    if (take)
        goto L1c7;
    /* 1c5 */ r[0] = flags(v, r[0] + r[13]);
    /* 1c6 */ goto L1c8;
L1c7:;
/* 1c7 */
L1c8:;
    /* 1c8 */ {
        U value = r[0];
        r[12] = rounded(fp(r[8]) * fp(r[1]));
        r[33] = value;
    }
    /* 1c9 */ {
        U value = r[2];
        r[2] = flags(v, r[0]);
        r[32] = value;
    }
    /* 1ca */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 1cb */ r[12] = flags(v, rounded(fp(r[15]) - fp(r[12])));
    /* 1cc */ r[15] = rounded(fp(r[8]) * fp(r[12]));
    /* 1cd */ {
        U value = r[12];
        r[15] = flags(v, rounded(fp(r[1]) + fp(r[15])));
        r[1] = value;
    }
    /* 1ce */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    if (--count_1c1)
        goto L1c2;
    /* 1cf */ r[4] = v->dm[0x18ea];
    /* 1d0 */ r[3] = v->dm[0x18e6];
    /* 1d1 */ v->dm[0x1854] = r[0];
    /* 1d2 */ r[2] = v->dm[0x18eb];
    /* 1d3 */ r[0] = rounded(fp(r[3]) * fp(r[4]));
    /* 1d4 */ v->dm[0x180e] = r[12];
    /* 1d5 */ r[12] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 1d6 */ r[1] = v->dm[0x18e8];
    /* 1d7 */ r[6] = v->dm[0x18f0];
    /* 1d8 */ r[0] = v->dm[0x18ec];
    /* 1d9 */ r[9] = rounded(fp(r[12]) * fp(r[1]));
    /* 1da */ r[15] = rounded(fp(r[0]) * fp(r[6]));
    /* 1db */ r[1] = v->dm[0x18f1];
    /* 1dc */ r[14] = flags(v, rounded(fp(r[15]) + fp(r[1])));
    /* 1dd */ r[8] = v->dm[0x18ee];
    /* 1de */ r[1] = rounded(fp(r[14]) * fp(r[8]));
    /* 1df */ v->dm[0x1824] = r[1];
    /* 1e0 */ r[1] = v->dm[0x18e4];
    /* 1e1 */ r[10] = v->dm[0x18e0];
    /* 1e2 */ r[2] = v->dm[0x18e5];
    /* 1e3 */ r[8] = rounded(fp(r[10]) * fp(r[1]));
    /* 1e4 */ r[15] = flags(v, rounded(fp(r[8]) + fp(r[2])));
    /* 1e5 */ r[7] = v->dm[0x180e];
    /* 1e6 */ r[2] = v->dm[0x18e7];
    /* 1e7 */ r[8] = rounded(fp(r[2]) * fp(r[7]));
    /* 1e8 */ v->dm[0x18eb] = r[12];
    /* 1e9 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 1ea */ r[2] = flags(v, rounded(fp(r[12]) - fp(r[2])));
    /* 1eb */ r[2] = rounded(fp(r[3]) * fp(r[2]));
    /* 1ec */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    /* 1ed */ v->dm[0x18ea] = r[2];
    /* 1ee */ r[2] = v->dm[0x18ed];
    /* 1ef */ r[8] = rounded(fp(r[2]) * fp(r[9]));
    /* 1f0 */ {
        U sum = rounded(fp(r[8]) - fp(r[14]));
        r[12] = rounded(fp(r[2]) * fp(r[6]));
        r[8] = flags(v, sum);
    }
    /* 1f1 */ r[2] = v->dm[0x18e1];
    /* 1f2 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[8] = rounded(fp(r[2]) * fp(r[7]));
        r[4] = flags(v, sum);
    }
    /* 1f3 */ {
        U sum = rounded(fp(r[8]) - fp(r[15]));
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 1f4 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 1f5 */ r[0] = flags(v, rounded(fp(r[6]) + fp(r[0])));
    /* 1f6 */ r[2] = flags(v, rounded(fp(r[12]) - fp(r[2])));
    /* 1f7 */ v->dm[0x18f0] = r[0];
    /* 1f8 */ r[0] = rounded(fp(r[10]) * fp(r[2]));
    /* 1f9 */ r[0] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 1fa */ r[1] = v->dm[0x18e2];
    /* 1fb */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 1fc */ r[12] = v->dm[0x1814];
    /* 1fd */ v->dm[0x182e] = r[2];
    /* 1fe */ r[20] = 0xe1860u;
    /* 1ff */ v->dm[0x1826] = r[9];
    /* 200 */ v->dm[0x18f1] = r[14];
    /* 201 */ v->dm[0x182c] = r[15];
    /* 202 */ v->dm[0x18e5] = r[15];
    /* 203 */ r[8] = 0x3f266666u;
    /* 204 */ v->dm[0x182d] = r[0];
    /* 205 */ v->dm[0x18e4] = r[0];
    /* 206 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 207 */ r[2] = v->dm[0x1854];
    /* 208 */ count_208 = 4;
L209:;
    /* 209 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[0] = *p;
    }
    /* 20a */ r[0] = flags(v, r[2] - r[0]);
    /* 20b */ r[0] = flags(v, r[0]);
    /* 20c */ take = !v->lt;
    if (take)
        goto L20f;
    /* 20d */ r[0] = flags(v, r[0] + r[13]);
    /* 20e */ goto L210;
L20f:;
/* 20f */
L210:;
    /* 210 */ {
        U value = r[0];
        r[12] = rounded(fp(r[1]) * fp(r[8]));
        r[33] = value;
    }
    /* 211 */ {
        U value = r[2];
        r[2] = flags(v, r[0]);
        r[32] = value;
    }
    /* 212 */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        r[4] = *p;
    }
    /* 213 */ r[12] = flags(v, rounded(fp(r[4]) - fp(r[12])));
    /* 214 */ r[4] = rounded(fp(r[12]) * fp(r[8]));
    /* 215 */ {
        U value = r[12];
        r[4] = flags(v, rounded(fp(r[1]) + fp(r[4])));
        r[1] = value;
    }
    /* 216 */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = r[4];
    }
    if (--count_208)
        goto L209;
    /* 217 */ v->dm[0x180e] = r[12];
    /* 218 */ v->dm[0x1853] = r[0];
    /* 219 */ v->dm[0x1854] = r[0];
    /* 21a */ v->dm[0x1816] = r[36];
    /* 21b */ v->dm[0x1817] = r[36];
    /* 21c */ r[2] = v->dm[0x182a];
    /* 21d */ v->dm[0x181c] = r[2];
    /* 21e */ r[15] = flags(v, r[2] + 1);
    /* 21f */ r[0] = v->dm[0x18ba];
    /* 220 */ r[2] = v->dm[0x18bb];
    /* 221 */ r[1] = v->dm[0x18b0];
    /* 222 */ v->dm[0x18ba] = r[1];
    /* 223 */ r[8] = rounded(fp(r[1]) * fp(r[2]));
    /* 224 */ r[4] = v->dm[0x18bc];
    /* 225 */ r[12] = v->dm[0x180e];
    /* 226 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[2] = rounded(fp(r[0]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 227 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 228 */ v->dm[0x18b0] = r[12];
    /* 229 */ r[1] = v->dm[0x189c];
    /* 22a */ r[0] = v->dm[0x18bd];
    /* 22b */ r[0] = rounded(fp(r[1]) * fp(r[0]));
    /* 22c */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 22d */ r[0] = v->dm[0x18be];
    /* 22e */ r[12] = v->dm[0x188c];
    /* 22f */ r[8] = v->dm[0x18a6];
    /* 230 */ r[0] = rounded(fp(r[8]) * fp(r[0]));
    /* 231 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 232 */ v->dm[0x18a6] = r[1];
    /* 233 */ v->dm[0x189c] = r[2];
    /* 234 */ r[1] = v->dm[0x182b];
    /* 235 */ r[1] = flags(v, r[1] + r[12]);
    /* 236 */ v->z = r[15] == r[1];
    v->lt = r[15] < r[1];
    /* 237 */ v->dm[0x182a] = r[15];
    /* 238 */ r[1] = v->dm[0x18bf];
    /* 239 */ take = v->lt;
    r[2] = rounded(fp(r[2]) * fp(r[1]));
    v->dm[0x1845] = r[2];
    if (take)
        goto L240;
    /* 23c */ r[20] = v->dm[0x182b];
    /* 23d */ v->dm[0x182a] = r[20];
    goto L241;
L240:;
/* 240 */
L241:;
    /* 241 */ r[20] = 0xe1864u;
    /* 242 */ r[19] = 0xe186cu;
    /* 243 */ r[21] = 0xe1858u;
    /* 244 */ {
        U value = r[20];
        r[28] = value;
    }
    /* 245 */ {
        U value = r[19];
        r[29] = value;
    }
    /* 246 */ {
        U value = r[21];
        r[44] = value;
    }
    /* 247 */ r[15] = 0x3e000000u;
    /* 248 */ r[17] = 0xe1864u;
    /* 249 */ r[18] = 0xe1894u;
    /* 24a */ r[20] = 0xe18a8u;
    /* 24b */ r[19] = 0xe189eu;
    /* 24c */ r[21] = 0xe18b2u;
    /* 24d */ count_24d = 8;
L24e:;
    /* 24e */ r[2] = v->dm[0x1845];
    /* 24f */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[8] = rounded(fp(r[2]) * fp(r[15]));
        r[12] = *p;
    }
    /* 250 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[14] = flags(v, rounded(fp(r[8]) + fp(r[12])));
        r[1] = *p;
    }
    /* 251 */ r[4] = v->dm[0x18bb];
    /* 252 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[8] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = *p;
    }
    /* 253 */ r[4] = v->dm[0x18bc];
    /* 254 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        {
            U sum = rounded(fp(r[8]) + fp(r[14]));
            r[8] = rounded(fp(r[2]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        r[2] = *p;
    }
    /* 255 */ r[4] = v->dm[0x18bd];
    /* 256 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[12] = rounded(fp(r[2]) * fp(r[4]));
            r[8] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 257 */ r[4] = v->dm[0x18be];
    /* 258 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[19] += r[38];
        {
            U sum = rounded(fp(r[8]) - fp(r[12]));
            r[0] = rounded(fp(r[0]) * fp(r[4]));
            r[2] = flags(v, sum);
        }
    }
    /* 259 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[21] += r[38];
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    }
    /* 25a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[18] += r[38];
    }
    /* 25b */ {
        U value = r[18];
        r[27] = value;
    }
    /* 25c */ r[18] = v->dm[0x181c];
    /* 25d */ r[1] = v->dm[0x18bf];
    /* 25e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[14];
        r[20] += r[38];
        r[1] = rounded(fp(r[2]) * fp(r[1]));
    }
    /* 25f */ v->dm[0x1810] = r[1];
    /* 260 */ v->dm[0x180e] = r[1];
    /* 261 */ {
        U addr = r[18] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 262 */ {
        U value = r[44];
        r[18] = value;
    }
    /* 263 */ r[1] = v->dm[0x181c];
    /* 264 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[2] = *p;
    }
    /* 265 */ {
        U value = r[18];
        r[2] = flags(v, r[1] - r[2]);
        r[44] = value;
    }
    /* 266 */ r[1] = v->dm[0x182b];
    /* 267 */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 268 */ v->dm[0x181b] = r[2];
    /* 269 */ take = !v->lt;
    if (take)
        goto L26e;
    /* 26a */ r[1] = v->dm[0x188c];
    /* 26b */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x181b] = r[2];
    goto L26f;
L26e:;
/* 26e */
L26f:;
    /* 26f */ r[18] = v->dm[0x181b];
    /* 270 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        r[2] = *p;
    }
    /* 271 */ v->dm[0x181c] = r[18];
    /* 272 */ {
        U value = r[29];
        r[18] = value;
    }
    /* 273 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[26];
        r[17] += r[38];
    }
    /* 274 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[18] += r[38];
    }
    /* 275 */ {
        U value = r[18];
        r[29] = value;
    }
    /* 276 */ {
        U value = r[27];
        r[18] = value;
    }
    if (--count_24d)
        goto L24e;
    /* 277 */ r[2] = v->dm[0x186c];
    /* 278 */ r[1] = v->dm[0x186d];
    /* 279 */ {
        U sum = rounded(fp(r[2]) + fp(r[1]));
        r[1] = rounded(fp(r[2]) - fp(r[1]));
        r[2] = flags(v, sum);
    }
    /* 27a */ r[0] = v->dm[0x186e];
    /* 27b */ r[8] = v->dm[0x186f];
    /* 27c */ {
        U sum = rounded(fp(r[1]) + fp(r[0]));
        r[12] = rounded(fp(r[1]) - fp(r[0]));
        r[1] = flags(v, sum);
    }
    /* 27d */ {
        U sum = rounded(fp(r[2]) + fp(r[0]));
        r[0] = rounded(fp(r[2]) - fp(r[0]));
        r[2] = flags(v, sum);
    }
    /* 27e */ r[7] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 27f */ r[1] = v->dm[0x1870];
    /* 280 */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    /* 281 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    /* 282 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[8])));
    /* 283 */ {
        U sum = rounded(fp(r[12]) + fp(r[1]));
        r[14] = rounded(fp(r[12]) - fp(r[1]));
        r[10] = flags(v, sum);
    }
    /* 284 */ r[12] = v->dm[0x1871];
    /* 285 */ {
        U sum = rounded(fp(r[2]) + fp(r[1]));
        r[15] = rounded(fp(r[2]) - fp(r[1]));
        r[9] = flags(v, sum);
    }
    /* 286 */ {
        U sum = rounded(fp(r[0]) + fp(r[1]));
        r[0] = rounded(fp(r[0]) - fp(r[1]));
        r[13] = flags(v, sum);
    }
    /* 287 */ {
        U sum = rounded(fp(r[7]) + fp(r[1]));
        r[2] = rounded(fp(r[7]) - fp(r[1]));
        r[8] = flags(v, sum);
    }
    /* 288 */ r[7] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 289 */ r[1] = flags(v, rounded(fp(r[15]) - fp(r[12])));
    /* 28a */ r[0] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 28b */ r[15] = flags(v, rounded(fp(r[13]) + fp(r[12])));
    /* 28c */ r[2] = flags(v, rounded(fp(r[10]) - fp(r[12])));
    /* 28d */ r[13] = v->dm[0x1872];
    /* 28e */ r[10] = flags(v, rounded(fp(r[9]) + fp(r[12])));
    /* 28f */ r[14] = flags(v, rounded(fp(r[14]) + fp(r[12])));
    /* 290 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 291 */ r[9] = flags(v, rounded(fp(r[2]) - fp(r[13])));
    /* 292 */ r[15] = flags(v, rounded(fp(r[15]) - fp(r[13])));
    /* 293 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 294 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[13])));
    /* 295 */ r[10] = flags(v, rounded(fp(r[10]) + fp(r[13])));
    /* 296 */ r[14] = flags(v, rounded(fp(r[14]) + fp(r[13])));
    /* 297 */ r[12] = flags(v, rounded(fp(r[7]) + fp(r[13])));
    /* 298 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[13])));
    /* 299 */ r[13] = v->dm[0x1873];
    /* 29a */ r[2] = flags(v, rounded(fp(r[14]) - fp(r[13])));
    /* 29b */ v->dm[0x186b] = r[2];
    /* 29c */ r[2] = flags(v, rounded(fp(r[12]) + fp(r[13])));
    /* 29d */ v->dm[0x186a] = r[2];
    /* 29e */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[13])));
    /* 29f */ v->dm[0x1869] = r[2];
    /* 2a0 */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 2a1 */ v->dm[0x1868] = r[2];
    /* 2a2 */ r[2] = flags(v, rounded(fp(r[9]) + fp(r[13])));
    /* 2a3 */ v->dm[0x1867] = r[2];
    /* 2a4 */ r[2] = flags(v, rounded(fp(r[15]) - fp(r[13])));
    /* 2a5 */ v->dm[0x1866] = r[2];
    /* 2a6 */ r[1] = flags(v, rounded(fp(r[10]) + fp(r[13])));
    /* 2a7 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[13])));
    /* 2a8 */ r[4] = v->dm[0x1835];
    /* 2a9 */ r[0] = 0x2u;
    /* 2aa */ v->z = r[4] == r[0];
    v->lt = r[4] < r[0];
    /* 2ab */ take = v->lt;
    v->dm[0x1864] = r[1];
    v->dm[0x1865] = r[2];
    if (take)
        goto L45f;
    /* 2ae */ r[2] = 0x2u;
    /* 2af */ v->z = (int32_t)r[4] == (int32_t)r[2];
    v->lt = (int32_t)r[4] < (int32_t)r[2];
    /* 2b0 */ take = v->z;
    if (take)
        goto L443;
    /* 2b1 */ r[2] = 0x3u;
    /* 2b2 */ v->z = (int32_t)r[4] == (int32_t)r[2];
    v->lt = (int32_t)r[4] < (int32_t)r[2];
    /* 2b3 */ take = !v->z;
    if (take)
        goto L2cf;
    /* 2b4 */
    /* 2b5 */ v->simd = 1;
    /* 2b6 */ {
        U value = r[28];
        r[20] = value;
    }
    /* 2b7 */ {
        U value = r[28];
        r[21] = value;
    }
    /* 2b8 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 2b9 */ {
        U value = r[31];
        r[20] = value;
    }
    /* 2ba */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = *p;
        s[1] = *q;
    }
    /* 2bb */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 2bc */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 2bd */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 2be */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 2bf */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 2c0 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 2c1 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 2c2 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 2c3 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 2c4 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    s[2] = rounded(fp(s[1]) * fp(s[2]));
    /* 2c5 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 2c6 */ v->simd = 0;
    /* 2c7 */
    /* 2c8 */ r[2] = 0x41000000u;
    /* 2c9 */ r[1] = v->dm[0x1870];
    /* 2ca */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 2cb */ v->dm[0x1822] = r[1];
    /* 2cc */ r[1] = v->dm[0x1871];
    /* 2cd */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 2ce */ v->dm[0x1823] = r[2];
L2cf:;
    /* 2cf */ r[4] = v->dm[0x18d8];
    /* 2d0 */ r[7] = v->dm[0x18de];
    /* 2d1 */ r[1] = v->dm[0x18d4];
    /* 2d2 */ r[0] = v->dm[0x18da];
    /* 2d3 */ r[2] = v->dm[0x18d5];
    /* 2d4 */ r[14] = rounded(fp(r[2]) * fp(r[4]));
    /* 2d5 */ r[15] = v->dm[0x18d9];
    /* 2d6 */ r[12] = v->dm[0x1822];
    /* 2d7 */ r[13] = rounded(fp(r[2]) * fp(r[12]));
    /* 2d8 */ r[2] = v->dm[0x18db];
    /* 2d9 */ r[12] = v->dm[0x18df];
    /* 2da */ r[8] = v->dm[0x1823];
    /* 2db */ r[10] = rounded(fp(r[2]) * fp(r[8]));
    /* 2dc */ r[8] = rounded(fp(r[0]) * fp(r[7]));
    /* 2dd */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[1]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 2de */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[15] = rounded(fp(r[2]) * fp(r[7]));
        r[2] = flags(v, sum);
    }
    /* 2df */ r[8] = flags(v, rounded(fp(r[13]) - fp(r[2])));
    /* 2e0 */ r[6] = flags(v, rounded(fp(r[8]) - fp(r[14])));
    /* 2e1 */ v->dm[0x18d9] = r[2];
    /* 2e2 */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[2] = rounded(fp(r[1]) * fp(r[6]));
        r[1] = flags(v, sum);
    }
    /* 2e3 */ r[8] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 2e4 */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    /* 2e5 */ v->dm[0x18d8] = r[2];
    /* 2e6 */ r[2] = rounded(fp(r[0]) * fp(r[8]));
    /* 2e7 */ r[2] = flags(v, rounded(fp(r[7]) + fp(r[2])));
    /* 2e8 */ v->dm[0x18df] = r[12];
    /* 2e9 */ v->dm[0x182c] = r[12];
    /* 2ea */ v->dm[0x182e] = r[8];
    /* 2eb */ v->dm[0x18de] = r[2];
    /* 2ec */ v->dm[0x182d] = r[2];
    /* 2ed */ r[2] = 0xfffffd30u;
    /* 2ee */ r[20] = v->dm[0x181c];
    /* 2ef */ r[1] = v->dm[0x18d6];
    /* 2f0 */ r[0] = v->dm[0x18dc];
    /* 2f1 */ r[1] = rounded(fp(r[1]) * fp(r[6]));
    /* 2f2 */ r[0] = rounded(fp(r[0]) * fp(r[8]));
    /* 2f3 */ v->dm[0x1823] = r[0];
    /* 2f4 */ v->dm[0x1810] = r[1];
    /* 2f5 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 2f6 */ r[1] = v->dm[0x181c];
    /* 2f7 */ r[2] = flags(v, r[1] + r[2]);
    /* 2f8 */ r[10] = v->dm[0x182b];
    /* 2f9 */ v->z = r[2] == r[10];
    v->lt = r[2] < r[10];
    /* 2fa */ v->dm[0x181b] = r[2];
    /* 2fb */ take = !v->lt;
    if (take)
        goto L300;
    /* 2fc */ r[20] = v->dm[0x181b];
    /* 2fd */ r[20] += 0x40000u;
    v->dm[0x181b] = r[20];
    goto L301;
L300:;
/* 300 */
L301:;
    /* 301 */ r[7] = v->dm[0x18f6];
    /* 302 */ r[3] = v->dm[0x18f2];
    /* 303 */ r[2] = v->dm[0x18f7];
    /* 304 */ r[1] = rounded(fp(r[3]) * fp(r[7]));
    /* 305 */ r[13] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 306 */ r[1] = v->dm[0x18f4];
    /* 307 */ r[0] = rounded(fp(r[13]) * fp(r[1]));
    /* 308 */ r[2] = v->dm[0x1824];
    /* 309 */ r[1] = v->dm[0x18f3];
    /* 30a */ r[20] = v->dm[0x181b];
    /* 30b */ r[8] = rounded(fp(r[1]) * fp(r[2]));
    /* 30c */ {
        U value = r[20];
        {
            U sum = rounded(fp(r[8]) - fp(r[13]));
            r[12] = rounded(fp(r[1]) * fp(r[7]));
            r[8] = flags(v, sum);
        }
        r[1] = value;
    }
    /* 30d */ r[2] = v->dm[0x18d3];
    /* 30e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        {
            U sum = rounded(fp(r[8]) - fp(r[12]));
            r[8] = rounded(fp(r[2]) * fp(r[5]));
            r[6] = flags(v, sum);
        }
        r[2] = *p;
    }
    /* 30f */ v->dm[0x1822] = r[2];
    /* 310 */ r[2] = rounded(fp(r[3]) * fp(r[6]));
    /* 311 */ r[14] = 0x41a00000u;
    /* 312 */ r[4] = v->dm[0x185f];
    /* 313 */ r[15] = v->dm[0x18c7];
    /* 314 */ r[9] = flags(v, rounded(fp(r[7]) + fp(r[2])));
    /* 315 */ r[1] = flags(v, r[1] - r[4]);
    /* 316 */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[14])));
    /* 317 */ r[4] = flags(v, rounded(fp(r[11]) - fp(r[15])));
    /* 318 */ r[8] = v->dm[0x18c8];
    /* 319 */ r[12] = rounded(fp(r[0]) * fp(r[4]));
    /* 31a */ r[8] = rounded(fp(r[15]) * fp(r[8]));
    /* 31b */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 31c */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    /* 31d */ r[2] = flags(v, r[1] - r[2]);
    /* 31e */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 31f */ r[0] = v->dm[0x184a];
    /* 320 */ v->z = r[2] == r[10];
    v->lt = r[2] < r[10];
    /* 321 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 322 */ v->dm[0x182c] = r[13];
    /* 323 */ v->dm[0x18f7] = r[13];
    /* 324 */ v->dm[0x181c] = r[20];
    /* 325 */ v->dm[0x182e] = r[6];
    /* 326 */ v->dm[0x182d] = r[9];
    /* 327 */ v->dm[0x18f6] = r[9];
    /* 328 */ v->dm[0x18c8] = r[12];
    /* 329 */ take = !v->lt;
    v->dm[0x181d] = r[2];
    v->dm[0x1824] = r[1];
    if (take)
        goto L330;
    /* 32c */ r[20] = v->dm[0x181d];
    /* 32d */ r[20] += 0x40000u;
    v->dm[0x181d] = r[20];
    goto L331;
L330:;
/* 330 */
L331:;
    /* 331 */ r[2] = v->dm[0x1892];
    /* 332 */ r[1] = 0x42480000u;
    /* 333 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 334 */ r[1] = 0x3ecccccdu;
    /* 335 */ r[2] = flags(v, rounded(fminf(fp(r[2]), fp(r[1]))));
    /* 336 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 337 */ r[1] = v->dm[0x181d];
    /* 338 */ r[0] = v->dm[0x184e];
    /* 339 */ r[1] = flags(v, r[1] - r[0]);
    /* 33a */ v->z = r[1] == r[10];
    v->lt = r[1] < r[10];
    /* 33b */ r[20] = v->dm[0x1824];
    /* 33c */ v->dm[0x180e] = r[20];
    /* 33d */ v->dm[0x1820] = r[1];
    /* 33e */ r[1] = v->dm[0x184d];
    /* 33f */ take = !v->lt;
    r[2] = rounded(fp(r[1]) * fp(r[2]));
    v->dm[0x1811] = r[2];
    if (take)
        goto L346;
    /* 342 */ r[20] = v->dm[0x1820];
    /* 343 */ r[20] += 0x40000u;
    v->dm[0x1820] = r[20];
    goto L347;
L346:;
/* 346 */
L347:;
    /* 347 */ r[21] = v->dm[0x1820];
    /* 348 */ r[0] = v->dm[0x1811];
    /* 349 */ r[20] = v->dm[0x1854];
    /* 34a */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 34b */ count_34b = 20;
L34c:;
    /* 34c */ {
        U value = r[20];
        r[21] = value;
    }
    /* 34d */ r[20] += 0xfffffffbu;
    /* 34e */ {
        U value = r[20];
        r[1] = value;
    }
    /* 34f */ r[1] = flags(v, r[1]);
    /* 350 */ take = !v->lt;
    if (take)
        goto L355;
    /* 351 */ {
        U value = r[21];
        r[20] = value;
    }
    /* 352 */ r[20] += 0x191bu;
    goto L356;
L355:;
/* 355 */
L356:;
    /* 356 */ {
        U value = r[20];
        r[1] = rounded(fp(r[0]) * fp(r[2]));
        r[33] = value;
    }
    /* 357 */ {
        U value = r[21];
        r[32] = value;
    }
    /* 358 */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 359 */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 35a */ r[12] = rounded(fp(r[0]) * fp(r[1]));
    /* 35b */ {
        U value = r[1];
        r[12] = flags(v, rounded(fp(r[2]) + fp(r[12])));
        r[2] = value;
    }
    /* 35c */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    if (--count_34b)
        goto L34c;
    /* 35d */ v->dm[0x180e] = r[1];
    /* 35e */ v->dm[0x1810] = r[1];
    /* 35f */ v->dm[0x1853] = r[20];
    /* 360 */ v->dm[0x1854] = r[20];
    /* 361 */ r[2] = v->dm[0x1824];
    /* 362 */ r[20] = v->dm[0x181d];
    /* 363 */ r[1] = v->dm[0x1851];
    /* 364 */ r[0] = v->dm[0x180e];
    /* 365 */ {
        U value = r[38];
        r[1] = rounded(fp(r[0]) * fp(r[1]));
        r[0] = value;
    }
    /* 366 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 367 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 368 */ r[2] = v->dm[0x1835];
    /* 369 */ v->z = (int32_t)r[0] == (int32_t)r[2];
    v->lt = (int32_t)r[0] < (int32_t)r[2];
    /* 36a */ r[20] = v->dm[0x180e];
    /* 36b */ v->dm[0x1846] = r[20];
    /* 36c */ take = !v->lt;
    r[20] = v->dm[0x1820];
    v->dm[0x181d] = r[20];
    if (take)
        goto L441;
    /* 36f */ r[2] = v->dm[0x181d];
    /* 370 */ r[1] = v->dm[0x184f];
    /* 371 */ r[2] = flags(v, r[2] - r[1]);
    /* 372 */ v->dm[0x1820] = r[2];
    /* 373 */ r[1] = v->dm[0x182b];
    /* 374 */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 375 */ take = !v->lt;
    r[20] = v->dm[0x1824];
    v->dm[0x180e] = r[20];
    if (take)
        goto L37c;
    /* 378 */ r[20] = v->dm[0x1820];
    /* 379 */ r[20] += 0x40000u;
    v->dm[0x1820] = r[20];
    goto L37d;
L37c:;
/* 37c */
L37d:;
    /* 37d */ r[21] = v->dm[0x1820];
    /* 37e */ r[0] = v->dm[0x1811];
    /* 37f */ r[20] = v->dm[0x1854];
    /* 380 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 381 */ count_381 = 20;
L382:;
    /* 382 */ {
        U value = r[20];
        r[21] = value;
    }
    /* 383 */ r[20] += 0xfffffffbu;
    /* 384 */ {
        U value = r[20];
        r[1] = value;
    }
    /* 385 */ r[1] = flags(v, r[1]);
    /* 386 */ take = !v->lt;
    if (take)
        goto L38b;
    /* 387 */ {
        U value = r[21];
        r[20] = value;
    }
    /* 388 */ r[20] += 0x191bu;
    goto L38c;
L38b:;
/* 38b */
L38c:;
    /* 38c */ {
        U value = r[20];
        r[1] = rounded(fp(r[0]) * fp(r[2]));
        r[33] = value;
    }
    /* 38d */ {
        U value = r[21];
        r[32] = value;
    }
    /* 38e */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 38f */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 390 */ r[12] = rounded(fp(r[0]) * fp(r[1]));
    /* 391 */ {
        U value = r[1];
        r[12] = flags(v, rounded(fp(r[2]) + fp(r[12])));
        r[2] = value;
    }
    /* 392 */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    if (--count_381)
        goto L382;
    /* 393 */ v->dm[0x180e] = r[1];
    /* 394 */ v->dm[0x1810] = r[1];
    /* 395 */ v->dm[0x1853] = r[20];
    /* 396 */ v->dm[0x1854] = r[20];
    /* 397 */ r[2] = v->dm[0x1824];
    /* 398 */ r[20] = v->dm[0x181d];
    /* 399 */ r[1] = v->dm[0x1851];
    /* 39a */ r[0] = v->dm[0x180e];
    /* 39b */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 39c */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 39d */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 39e */ r[20] = v->dm[0x1820];
    /* 39f */ v->dm[0x181d] = r[20];
    /* 3a0 */ r[20] = v->dm[0x180e];
    /* 3a1 */ v->dm[0x1847] = r[20];
L3a2:;
    /* 3a2 */ r[2] = v->dm[0x1835];
    /* 3a3 */ r[1] = 0x3u;
    /* 3a4 */ v->z = (int32_t)r[2] == (int32_t)r[1];
    v->lt = (int32_t)r[2] < (int32_t)r[1];
    /* 3a5 */ take = !v->z;
    if (take)
        goto L43f;
    /* 3a6 */ r[2] = v->dm[0x181d];
    /* 3a7 */ r[1] = v->dm[0x1850];
    /* 3a8 */ r[2] = flags(v, r[2] - r[1]);
    /* 3a9 */ v->dm[0x1820] = r[2];
    /* 3aa */ r[1] = v->dm[0x182b];
    /* 3ab */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 3ac */ take = !v->lt;
    r[20] = v->dm[0x1824];
    v->dm[0x180e] = r[20];
    if (take)
        goto L3b3;
    /* 3af */ r[20] = v->dm[0x1820];
    /* 3b0 */ r[20] += 0x40000u;
    v->dm[0x1820] = r[20];
    goto L3b4;
L3b3:;
/* 3b3 */
L3b4:;
    /* 3b4 */ r[21] = v->dm[0x1820];
    /* 3b5 */ r[0] = v->dm[0x1811];
    /* 3b6 */ r[20] = v->dm[0x1854];
    /* 3b7 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 3b8 */ count_3b8 = 20;
L3b9:;
    /* 3b9 */ {
        U value = r[20];
        r[21] = value;
    }
    /* 3ba */ r[20] += 0xfffffffbu;
    /* 3bb */ {
        U value = r[20];
        r[1] = value;
    }
    /* 3bc */ r[1] = flags(v, r[1]);
    /* 3bd */ take = !v->lt;
    if (take)
        goto L3c2;
    /* 3be */ {
        U value = r[21];
        r[20] = value;
    }
    /* 3bf */ r[20] += 0x191bu;
    goto L3c3;
L3c2:;
/* 3c2 */
L3c3:;
    /* 3c3 */ {
        U value = r[20];
        r[1] = rounded(fp(r[0]) * fp(r[2]));
        r[36] = value;
    }
    /* 3c4 */ {
        U value = r[21];
        r[33] = value;
    }
    /* 3c5 */ {
        U addr = r[16] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 3c6 */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 3c7 */ r[12] = rounded(fp(r[0]) * fp(r[1]));
    /* 3c8 */ {
        U value = r[1];
        r[12] = flags(v, rounded(fp(r[2]) + fp(r[12])));
        r[2] = value;
    }
    /* 3c9 */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    if (--count_3b8)
        goto L3b9;
    /* 3ca */ v->dm[0x180e] = r[1];
    /* 3cb */ v->dm[0x1810] = r[1];
    /* 3cc */ v->dm[0x1853] = r[20];
    /* 3cd */ v->dm[0x1854] = r[20];
    /* 3ce */ r[2] = v->dm[0x1824];
    /* 3cf */ r[20] = v->dm[0x181d];
    /* 3d0 */ r[1] = v->dm[0x1851];
    /* 3d1 */ r[0] = v->dm[0x180e];
    /* 3d2 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 3d3 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 3d4 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 3d5 */ r[20] = v->dm[0x180e];
    /* 3d6 */ v->dm[0x1848] = r[20];
L3d7:;
    /* 3d7 */ r[2] = v->dm[0x1846];
    /* 3d8 */ r[1] = v->dm[0x1847];
    /* 3d9 */ {
        U value = r[30];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[20] = value;
    }
    /* 3da */ r[1] = v->dm[0x1848];
    /* 3db */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 3dc */ r[12] = v->dm[0x18c1];
    /* 3dd */ r[11] = rounded(fp(r[2]) * fp(r[12]));
    /* 3de */ v->dm[0x1825] = r[2];
    /* 3df */ r[1] = v->dm[0x18c0];
    /* 3e0 */ r[2] = v->dm[0x1823];
    /* 3e1 */ r[4] = v->dm[0x1822];
    /* 3e2 */ r[12] = rounded(fp(r[1]) * fp(r[2]));
    /* 3e3 */ {
        U sum = rounded(fp(r[11]) + fp(r[12]));
        r[15] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 3e4 */ r[12] = v->dm[0x1826];
    /* 3e5 */ r[1] = v->dm[0x18c2];
    /* 3e6 */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 3e7 */ r[4] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 3e8 */ r[11] = flags(v, rounded(fp(r[11]) - fp(r[15])));
    /* 3e9 */ r[2] = v->dm[0x1834];
    /* 3ea */ r[7] = 0x3ca3d70au;
    /* 3eb */ {
        U sum = rounded(fp(r[11]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 3ec */ r[0] = v->dm[0x18c4];
    /* 3ed */ r[12] = 0x3f800000u;
    /* 3ee */ r[7] = rounded(fp(r[2]) * fp(r[4]));
    /* 3ef */ r[4] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 3f0 */ r[8] = v->dm[0x18ca];
    /* 3f1 */ r[12] = v->dm[0x18cc];
    /* 3f2 */ r[6] = rounded(fp(r[2]) * fp(r[1]));
    /* 3f3 */ r[2] = 0x3f800000u;
    /* 3f4 */ r[15] = rounded(fp(r[8]) * fp(r[12]));
    /* 3f5 */ r[12] = v->dm[0x18ce];
    /* 3f6 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    /* 3f7 */ r[12] = rounded(fp(r[8]) * fp(r[12]));
    /* 3f8 */ r[3] = v->dm[0x18c9];
    /* 3f9 */ r[8] = rounded(fp(r[2]) * fp(r[7]));
    /* 3fa */ r[1] = 0x3f800000u;
    /* 3fb */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[11] = rounded(fp(r[2]) * fp(r[6]));
        r[12] = flags(v, sum);
    }
    /* 3fc */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[3])));
    /* 3fd */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[11] = rounded(fp(r[1]) * fp(r[7]));
        r[8] = flags(v, sum);
    }
    /* 3fe */ r[2] = flags(v, rounded(fp(r[7]) - fp(r[12])));
    /* 3ff */ v->dm[0x18ce] = r[12];
    /* 400 */ r[7] = v->dm[0x18cb];
    /* 401 */ r[12] = v->dm[0x18cd];
    /* 402 */ r[15] = rounded(fp(r[3]) * fp(r[7]));
    /* 403 */ r[7] = v->dm[0x18cf];
    /* 404 */ r[10] = rounded(fp(r[1]) * fp(r[6]));
    /* 405 */ r[12] = rounded(fp(r[3]) * fp(r[12]));
    /* 406 */ r[1] = flags(v, rounded(fp(r[6]) - fp(r[8])));
    /* 407 */ v->dm[0x18cc] = r[8];
    /* 408 */ {
        U sum = rounded(fp(r[11]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[12] = flags(v, sum);
    }
    /* 409 */ {
        U sum = rounded(fp(r[10]) + fp(r[15]));
        r[8] = rounded(fp(r[1]) * fp(r[7]));
        r[15] = flags(v, sum);
    }
    /* 40a */ r[3] = flags(v, rounded(fp(r[12]) + fp(r[2])));
    /* 40b */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[8] = rounded(fp(r[3]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 40c */ v->dm[0x18cd] = r[12];
    /* 40d */ r[1] = rounded(fp(r[2]) * fp(r[4]));
    /* 40e */ r[12] = v->dm[0x18c6];
    /* 40f */ r[4] = v->dm[0x18c5];
    /* 410 */ r[12] = rounded(fp(r[0]) * fp(r[12]));
    /* 411 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 412 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 413 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 414 */ v->dm[0x18c5] = r[1];
    /* 415 */ r[1] = flags(v, rounded(fp(r[3]) - fp(r[12])));
    /* 416 */ v->dm[0x1817] = r[1];
    /* 417 */ r[1] = v->dm[0x1832];
    /* 418 */ v->dm[0x1816] = r[2];
    /* 419 */ v->dm[0x18cb] = r[15];
    /* 41a */ v->dm[0x18c6] = r[12];
    /* 41b */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 41c */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 41d */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 41e */ r[0] = v->dm[0x1817];
    /* 41f */ r[1] = v->dm[0x1832];
    /* 420 */ r[2] = flags(v, r[2] - 1);
    /* 421 */ take = !v->z;
    {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[1] = rounded(fp(r[0]) * fp(r[1]));
    }
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[20] += r[35];
    }
    if (take)
        goto L6b;
L424:;
    /* 424 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[32] = *p;
    }
    /* 425 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[33] = *p;
    }
    /* 426 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 427 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 428 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 429 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 42a */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 42b */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 42c */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 42d */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        r[26] = *p;
    }
    /* 42e */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 42f */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 430 */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 431 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 432 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 433 */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 434 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 435 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 436 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 437 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 438 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 439 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 43a */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 43b */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 43c */ v->pc = 1086;
    return;
L43f:;
    /* 43f */ v->dm[0x1848] = r[36];
    /* 440 */ goto L3d7;
L441:;
    /* 441 */ v->dm[0x1847] = r[36];
    /* 442 */ goto L3a2;
L443:;
    /* 443 */
    /* 444 */ v->simd = 1;
    /* 445 */ {
        U value = r[28];
        r[20] = value;
    }
    /* 446 */ {
        U value = r[28];
        r[21] = value;
    }
    /* 447 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 448 */ {
        U value = r[31];
        r[20] = value;
    }
    /* 449 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = *p;
        s[1] = *q;
    }
    /* 44a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 44b */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 44c */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 44d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 44e */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 44f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 450 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 451 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 452 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 453 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    s[2] = rounded(fp(s[1]) * fp(s[2]));
    /* 454 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 455 */ v->simd = 0;
    /* 456 */
    /* 457 */ r[2] = 0x40e00000u;
    /* 458 */ r[1] = v->dm[0x186e];
    /* 459 */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 45a */ v->dm[0x1822] = r[1];
    /* 45b */ r[1] = v->dm[0x186f];
    /* 45c */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    v->dm[0x1823] = r[2];
    goto L2cf;
L45f:;
    /* 45f */ r[2] = flags(v, r[4] - 1);
    /* 460 */ take = !v->z;
    if (take)
        goto L2cf;
    /* 461 */
    /* 462 */ v->simd = 1;
    /* 463 */ {
        U value = r[28];
        r[20] = value;
    }
    /* 464 */ {
        U value = r[28];
        r[21] = value;
    }
    /* 465 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 466 */ {
        U value = r[31];
        r[20] = value;
    }
    /* 467 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = *p;
        s[1] = *q;
    }
    /* 468 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 469 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 46a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 46b */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 46c */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 46d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 46e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 46f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 470 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 471 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    s[2] = rounded(fp(s[1]) * fp(s[2]));
    /* 472 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 473 */ v->simd = 0;
    /* 474 */
    /* 475 */ r[2] = 0x40c00000u;
    /* 476 */ r[1] = v->dm[0x186c];
    /* 477 */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 478 */ v->dm[0x1822] = r[1];
    /* 479 */ r[1] = v->dm[0x186d];
    /* 47a */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    v->dm[0x1823] = r[2];
    goto L2cf;
}
