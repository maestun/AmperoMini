/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void reflections_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_73, count_15a, count_19a, count_1d9, count_22e;
    bank_start(v, IN, OUT, 16);
    /* 001 */ r[23] += 0xfffffff0u;
    /* 002 */ {
        U value = r[35];
        r[2] = value;
    }
    /* 003 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 004 */ {
        U value = r[16];
        r[2] = value;
    }
    /* 005 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 006 */ {
        U value = r[17];
        r[2] = value;
    }
    /* 007 */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 008 */ {
        U value = r[18];
        r[2] = value;
    }
    /* 009 */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00a */ {
        U value = r[19];
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[21];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 00e */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 00f */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 010 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 011 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 012 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 013 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 014 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 015 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 016 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 017 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 018 */ r[2] = v->dm[0x1428];
    /* 019 */ r[1] = 0x41c64e6du;
    /* 01a */ {
        U value = r[8];
        r[2] = r[2] * r[1];
        r[20] = value;
    }
    /* 01b */ r[1] = 0x3039u;
    /* 01c */ r[2] = flags(v, r[2] + r[1]);
    /* 01d */ v->dm[0x1428] = r[2];
    /* 01e */ r[1] = 0x7fffu;
    /* 01f */ r[2] = r[2] >> 16;
    /* 020 */ r[2] = flags(v, r[2] & r[1]);
    /* 021 */ v->dm[0x11aa] = r[2];
    /* 022 */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 023 */ r[1] = 0xfffffff1u;
    /* 024 */ r[15] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 025 */ r[11] = 0x3f000000u;
    /* 026 */ r[7] = v->dm[0x1426];
    /* 027 */ r[2] = v->dm[0x1422];
    /* 028 */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[11] = rounded(fp(r[2]) * fp(r[7]));
        r[6] = flags(v, sum);
    }
    /* 029 */ r[15] = v->dm[0x1427];
    /* 02a */ r[1] = v->dm[0x1423];
    /* 02b */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[11] = rounded(fp(r[1]) * fp(r[6]));
        r[15] = flags(v, sum);
    }
    /* 02c */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[0] = rounded(fp(r[1]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 02d */ r[6] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 02e */ r[2] = rounded(fp(r[2]) * fp(r[6]));
    /* 02f */ r[2] = flags(v, rounded(fp(r[7]) + fp(r[2])));
    /* 030 */ r[1] = v->dm[0x1424];
    /* 031 */ v->dm[0x13b4] = r[15];
    /* 032 */ v->dm[0x1427] = r[15];
    /* 033 */ v->dm[0x13b5] = r[2];
    /* 034 */ v->dm[0x1426] = r[2];
    /* 035 */ r[11] = rounded(fp(r[15]) * fp(r[1]));
    /* 036 */ r[2] = v->dm[0x143b];
    /* 037 */ r[1] = 0x3f7eb852u;
    /* 038 */ r[15] = v->dm[0x141b];
    /* 039 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 03a */ r[15] = rounded(fp(r[15]) * fp(r[1]));
    /* 03b */ r[1] = 0x3ba3d700u;
    /* 03c */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 03d */ v->dm[0x143b] = r[2];
    /* 03e */ r[0] = v->dm[0x141c];
    /* 03f */ r[2] = 0x3ba3d700u;
    /* 040 */ r[14] = flags(v, r[11] & 0x7fffffffu);
    /* 041 */ r[11] = rounded(fp(r[0]) * fp(r[2]));
    /* 042 */ r[10] = v->dm[0x1419];
    /* 043 */ r[7] = 0x3f7fbe77u;
    /* 044 */ r[2] = v->dm[0x1436];
    /* 045 */ r[0] = 0x3a831200u;
    /* 046 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 047 */ r[0] = rounded(fp(r[10]) * fp(r[0]));
    /* 048 */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 049 */ r[13] = v->dm[0x13c1];
    /* 04a */ v->dm[0x1436] = r[2];
    /* 04b */ v->dm[0x141b] = r[1];
    /* 04c */ r[2] = r[13] << 5;
    /* 04d */ r[1] = v->dm[0x13ba];
    /* 04e */ v->dm[0xe87] = r[2];
    /* 04f */ r[1] = rounded(fp(r[1]) * fp(r[7]));
    /* 050 */ r[2] = 0x3a831200u;
    /* 051 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 052 */ v->dm[0x13ba] = r[2];
    /* 053 */ r[2] = 0x40000000u;
    /* 054 */ r[2] = rounded(fp(r[14]) * fp(r[2]));
    /* 055 */ v->dm[0x13b6] = r[6];
    /* 056 */ v->dm[0x11ab] = r[2];
    /* 057 */ r[15] = v->dm[0x13f0];
    /* 058 */ r[1] = v->dm[0x13ee];
    /* 059 */ r[2] = v->dm[0x13ef];
    /* 05a */ r[7] = v->dm[0x13f0];
    /* 05b */ r[11] = 0x3f800000u;
    /* 05c */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[0] = rounded(fp(r[2]) * fp(r[7]));
        r[2] = flags(v, sum);
    }
    /* 05d */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 05e */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 05f */ v->dm[0x13ef] = r[2];
    /* 060 */ r[36] = v->dm[0x13ef];
    /* 061 */ v->dm[0x8b] = r[36];
    /* 062 */ r[1] = 0x38d1b717u;
    /* 063 */ r[2] = v->dm[0x13ef];
    /* 064 */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 065 */ take = v->lt;
    if (take)
        goto L310;
    /* 066 */ r[2] = flags(v, r[12]);
    /* 067 */ take = v->z;
    if (take)
        goto L2f2;
    /* 068 */ {
        U value = r[39];
        r[2] = flags(v, r[4] + 1);
        r[1] = value;
    }
    /* 069 */ {
        U value = r[37];
        r[2] = flags(v, r[2] - r[8]);
        r[11] = value;
    }
    /* 06a */ {
        U value = r[2];
        r[0] = flags(v, r[12] - 1);
        r[36] = value;
    }
    /* 06b */ r[2] = 0x2u;
    /* 06c */ {
        U value = r[37];
        r[2] = flags(v, r[4] + r[2]);
        r[44] = value;
    }
    /* 06d */ r[20] += r[36];
    r[1] = shift_word(r[0], (int32_t)r[1]);
    /* 06e */ r[2] = flags(v, r[2] - r[8]);
    /* 06f */ r[0] = 0x2u;
    /* 070 */ {
        U value = r[2];
        r[2] = flags(v, r[0] - r[2]);
        r[35] = value;
    }
    /* 071 */ {
        U value = r[2];
        r[2] = flags(v, r[1] + 1);
        r[36] = value;
    }
    /* 072 */ r[6] = 0x3f6d7732u;
    /* 073 */ count_73 = r[2];
    if (!count_73 || count_73 > 100000)
        bank_fail(v, "loop", count_73);
L74:;
    /* 074 */ r[2] = v->dm[0x141f];
    /* 075 */ r[1] = v->dm[0x141e];
    /* 076 */ r[8] = 0x3f800000u;
    /* 077 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[2]) * fp(r[1]));
        r[12] = *p;
    }
    /* 078 */ r[0] = v->dm[0x141d];
    /* 079 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 07a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[36];
        r[2] = rounded(fp(r[0]) * fp(r[2]));
        r[0] = *p;
    }
    /* 07b */ {
        U value = r[20];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[29] = value;
    }
    /* 07c */ v->dm[0x141e] = r[2];
    /* 07d */ r[2] = v->dm[0xc6a];
    /* 07e */ r[1] = rounded(fp(r[12]) * fp(r[2]));
    /* 07f */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 080 */ r[19] = 0xe1408u;
    /* 081 */ r[21] = 0xe1404u;
    /* 082 */ r[18] = 0xe1410u;
    /* 083 */ s[4] = r[84] = 0x3f7fbe77u;
    /* 084 */ r[4] = 0x3f7fbe77u;
    /* 085 */ s[7] = r[87] = 0x3a831200u;
    /* 086 */ r[7] = 0x3a831200u;
    /* 087 */ r[20] = 0xe140cu;
    /* 088 */ v->dm[0x13b0] = r[1];
    /* 089 */ v->dm[0x13b1] = r[2];
    /* 08a */ v->simd = 1;
    /* 08b */
    /* 08c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = *p;
        s[2] = *q;
    }
    /* 08d */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[8] = rounded(fp(r[2]) * fp(r[7]));
        s[8] = rounded(fp(s[2]) * fp(s[7]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 08e */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += 2;
        r[12] = rounded(fp(r[2]) * fp(r[4]));
        s[12] = rounded(fp(s[2]) * fp(s[4]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 08f */ {
        U value = r[18];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[1] = rounded(fp(r[2]) * fp(r[7]));
            r[0] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[12]));
            s[1] = rounded(fp(s[2]) * fp(s[7]));
            s[0] = flags(v, sum);
        }
        r[17] = value;
    }
    /* 090 */ {
        U value = r[18];
        r[28] = value;
    }
    /* 091 */ {
        U value = r[21];
        r[18] = value;
    }
    /* 092 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 093 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[17] += 2;
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        s[2] = rounded(fp(s[2]) * fp(s[4]));
    }
    /* 094 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[17] += r[37];
        r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
        s[2] = flags(v, rounded(fp(s[1]) + fp(s[2])));
        r[1] = *p;
        s[1] = *q;
    }
    /* 095 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        s[12] = rounded(fp(s[1]) * fp(s[4]));
    }
    /* 096 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 097 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        s[1] = rounded(fp(s[2]) * fp(s[4]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 098 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += 2;
        r[8] = rounded(fp(r[2]) * fp(r[7]));
        s[8] = rounded(fp(s[2]) * fp(s[7]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 099 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    {
        U sum = rounded(fp(s[8]) + fp(s[12]));
        s[2] = rounded(fp(s[2]) * fp(s[7]));
        s[0] = flags(v, sum);
    }
    /* 09a */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[17] += 2;
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        s[2] = flags(v, rounded(fp(s[2]) + fp(s[1])));
    }
    /* 09b */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 09c */ v->simd = 0;
    /* 09d */
    /* 09e */ r[2] = v->dm[0x141e];
    /* 09f */ r[1] = 0x38d1b717u;
    /* 0a0 */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 0a1 */ take = v->lt;
    if (take)
        goto L307;
/* 0a2 */
La3:;
    /* 0a3 */ r[2] = v->dm[0x13b0];
    /* 0a4 */ r[1] = v->dm[0x13b1];
    /* 0a5 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 0a6 */ r[1] = 0x3f000000u;
    /* 0a7 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 0a8 */ r[1] = v->dm[0xc6a];
    /* 0a9 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 0aa */ r[1] = v->dm[0x51d];
    /* 0ab */ r[1] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0ac */ r[12] = 0x3dcbfb16u;
    /* 0ad */ r[0] = v->dm[0x526];
    /* 0ae */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 0af */ r[1] = v->dm[0x527];
    /* 0b0 */ r[8] = v->dm[0x52a];
    /* 0b1 */ v->dm[0xe86] = r[2];
    /* 0b2 */ v->dm[0x119c] = r[2];
    /* 0b3 */ v->dm[0x526] = r[2];
    /* 0b4 */ r[2] = v->dm[0x52c];
    /* 0b5 */ r[19] = v->dm[0x52d];
    /* 0b6 */ v->dm[0x527] = r[0];
    /* 0b7 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[8])));
    /* 0b8 */ r[8] = v->dm[0x51c];
    /* 0b9 */ v->dm[0x52d] = r[2];
    /* 0ba */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 0bb */ r[7] = 0x3ee0c49cu;
    /* 0bc */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[15] = rounded(fp(r[0]) * fp(r[7]));
        r[12] = flags(v, sum);
    }
    /* 0bd */ r[8] = v->dm[0x528];
    /* 0be */ r[2] = rounded(fp(r[2]) * fp(r[6]));
    /* 0bf */ v->dm[0x528] = r[1];
    /* 0c0 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 0c1 */ r[1] = flags(v, rounded(fp(r[8]) + fp(r[15])));
    /* 0c2 */ r[11] = flags(v, r[11] + 1);
    /* 0c3 */ r[0] = 0x2u;
    /* 0c4 */ v->z = (int32_t)r[11] == (int32_t)r[0];
    v->lt = (int32_t)r[11] < (int32_t)r[0];
    /* 0c5 */ r[20] = v->dm[0x529];
    /* 0c6 */ r[18] = v->dm[0x52b];
    /* 0c7 */ v->dm[0x51d] = r[19];
    /* 0c8 */ v->dm[0x51c] = r[8];
    /* 0c9 */ v->dm[0x51e] = r[2];
    /* 0ca */ v->dm[0x52e] = r[1];
    /* 0cb */ v->dm[0x52a] = r[20];
    /* 0cc */ v->dm[0x529] = r[1];
    /* 0cd */ take = !v->z;
    v->dm[0x52c] = r[18];
    v->dm[0x52b] = r[2];
    if (take)
        goto Ld7;
    /* 0d0 */ {
        U value = r[37];
        r[2] = flags(v, rounded(fp(r[8]) + fp(r[15])));
        r[11] = value;
    }
    /* 0d1 */ r[1] = v->dm[0x51e];
    /* 0d2 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 0d3 */ r[1] = 0x3f000000u;
    /* 0d4 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    v->dm[0x119c] = r[2];
    goto Ld8;
Ld7:;
/* 0d7 */
Ld8:;
    /* 0d8 */ r[2] = flags(v, r[11] - 1);
    /* 0d9 */ take = v->z;
    if (take)
        goto L306;
    /* 0da */ r[20] = 0x0u;
    /* 0db */ v->dm[0x11a3] = r[20];
    /* 0dc */ v->dm[0x11a2] = r[20];
    /* 0dd */ v->dm[0x11a1] = r[20];
    /* 0de */ v->dm[0x11a0] = r[20];
    /* 0df */ v->dm[0x119f] = r[20];
    /* 0e0 */ v->dm[0x119e] = r[20];
    /* 0e1 */ v->dm[0x142c] = r[20];
    /* 0e2 */ r[2] = v->dm[0x1418];
    /* 0e3 */ v->dm[0x13ae] = r[2];
    /* 0e4 */ r[8] = flags(v, r[2] + 1);
    /* 0e5 */ v->dm[0x1418] = r[8];
    /* 0e6 */ r[2] = v->dm[0x13bb];
    /* 0e7 */ r[1] = 0x40800000u;
    /* 0e8 */ r[0] = v->dm[0x119c];
    /* 0e9 */ v->dm[0x13bb] = r[0];
    /* 0ea */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 0eb */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 0ec */ r[12] = v->dm[0x13bc];
    /* 0ed */ v->dm[0x13bc] = r[2];
    /* 0ee */ r[2] = 0x40c00000u;
    /* 0ef */ r[2] = rounded(fp(r[12]) * fp(r[2]));
    /* 0f0 */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 0f1 */ r[0] = v->dm[0x13bd];
    /* 0f2 */ v->dm[0x13bd] = r[12];
    /* 0f3 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 0f4 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 0f5 */ r[1] = v->dm[0x13be];
    /* 0f6 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 0f7 */ v->dm[0x13be] = r[0];
    /* 0f8 */ r[1] = 0x3d800000u;
    /* 0f9 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 0fa */ r[0] = 0x4f516au;
    /* 0fb */ v->z = r[8] == r[0];
    v->lt = r[8] < r[0];
    /* 0fc */ r[4] = v->dm[0x141e];
    /* 0fd */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 0fe */ take = v->lt;
    v->dm[0x119c] = r[2];
    v->dm[0x11a4] = r[2];
    if (take)
        goto L105;
    /* 101 */ r[20] = 0x4e18eau;
    /* 102 */ v->dm[0x1418] = r[20];
    goto L106;
L105:;
/* 105 */
L106:;
    /* 106 */ r[1] = v->dm[0x13ef];
    /* 107 */ r[12] = v->dm[0x11ab];
    /* 108 */ r[8] = v->dm[0x1436];
    /* 109 */ r[12] = rounded(fp(r[8]) * fp(r[12]));
    /* 10a */ r[8] = v->dm[0x142b];
    /* 10b */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[4] = rounded(fp(r[2]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 10c */ v->dm[0x142a] = r[8];
    /* 10d */ r[14] = 0x4e18eau;
    /* 10e */ r[20] = v->dm[0x13ae];
    /* 10f */ {
        U value = r[20];
        r[15] = flags(v, fix_signed(truncf(fp(r[8]))));
        r[2] = value;
    }
    /* 110 */ r[12] = flags(v, rounded((float)(int32_t)r[15]));
    /* 111 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 112 */ v->dm[0x11ad] = r[1];
    /* 113 */ r[1] = flags(v, r[2] - r[15]);
    /* 114 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[12];
        v->z = r[1] == r[14];
        v->lt = r[1] < r[14];
    }
    /* 115 */ take = !v->lt;
    v->dm[0x11ac] = r[15];
    v->dm[0x119a] = r[1];
    if (take)
        goto L11c;
    /* 118 */ r[20] = v->dm[0x119a];
    /* 119 */ r[20] += 0x13880u;
    v->dm[0x119a] = r[20];
    goto L11d;
L11c:;
/* 11c */
L11d:;
    /* 11d */ r[12] = v->dm[0x11ad];
    /* 11e */ r[20] = v->dm[0x119a];
    /* 11f */ {
        U value = r[20];
        r[1] = value;
    }
    /* 120 */ r[1] = flags(v, r[1] + 1);
    /* 121 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[1] == r[0];
        v->lt = r[1] < r[0];
        r[0] = *p;
    }
    /* 122 */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 123 */ take = v->lt;
    v->dm[0x119c] = r[0];
    v->dm[0x119a] = r[1];
    if (take)
        goto L12a;
    /* 126 */ r[20] = 0x4e18eau;
    /* 127 */ v->dm[0x119a] = r[20];
    goto L12b;
L12a:;
/* 12a */
L12b:;
    /* 12b */ r[20] = v->dm[0x119a];
    /* 12c */ r[0] = v->dm[0x11ad];
    /* 12d */ r[8] = 0x3f800000u;
    /* 12e */ r[1] = 0xffff63c0u;
    /* 12f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[8]) - fp(r[0])));
        r[12] = *p;
    }
    /* 130 */ r[2] = flags(v, r[2] + r[1]);
    /* 131 */ r[1] = v->dm[0x119c];
    /* 132 */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 133 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 134 */ v->z = r[2] == r[14];
    v->lt = r[2] < r[14];
    /* 135 */ take = !v->lt;
    v->dm[0x13ae] = r[2];
    v->dm[0x119c] = r[1];
    if (take)
        goto L13c;
    /* 138 */ r[20] = v->dm[0x13ae];
    /* 139 */ r[20] += 0x13880u;
    v->dm[0x13ae] = r[20];
    goto L13d;
L13c:;
/* 13c */
L13d:;
    /* 13d */ r[2] = v->dm[0x119c];
    /* 13e */ r[1] = v->dm[0x141e];
    /* 13f */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 140 */ r[1] = v->dm[0x13ef];
    /* 141 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 142 */ v->dm[0x119c] = r[2];
    /* 143 */ r[1] = v->dm[0x13ef];
    /* 144 */ r[20] = v->dm[0x13b7];
    /* 145 */ {
        U value = r[20];
        r[1] = rounded(fp(r[2]) * fp(r[1]));
        r[2] = value;
    }
    /* 146 */ r[2] = flags(v, r[2] + 1);
    /* 147 */ r[0] = 0xb99a6u;
    /* 148 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
        v->z = r[2] == r[0];
        v->lt = r[2] < r[0];
    }
    /* 149 */ v->dm[0x13b7] = r[2];
    /* 14a */ take = v->lt;
    if (take)
        goto L14f;
    /* 14b */ r[20] = 0xb8086u;
    /* 14c */ v->dm[0x13b7] = r[20];
    goto L150;
L14f:;
/* 14f */
L150:;
    /* 150 */ r[10] = v->dm[0x11ae];
    /* 151 */ r[13] = v->dm[0x13b7];
    /* 152 */ r[12] = v->dm[0x119f];
    /* 153 */ r[2] = v->dm[0x119e];
    /* 154 */ r[18] = 0xe11afu;
    /* 155 */ r[19] = 0xe12afu;
    /* 156 */ r[17] = 0xe0e95u;
    /* 157 */ r[20] = 0xe0f95u;
    /* 158 */ r[15] = 0xb8086u;
    /* 159 */ r[0] = 0x1920u;
    /* 15a */ count_15a = 99;
L15b:;
    /* 15b */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[1] = *p;
    }
    /* 15c */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[10])));
    /* 15d */ r[9] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 15e */ r[5] = flags(v, r[13] - r[9]);
    /* 15f */ v->z = r[5] == r[15];
    v->lt = r[5] < r[15];
    /* 160 */ take = !v->lt;
    if (take)
        goto L163;
    /* 161 */ r[5] = flags(v, r[5] + r[0]);
    /* 162 */ goto L164;
L163:;
/* 163 */
L164:;
    /* 164 */ {
        U value = r[5];
        r[16] = value;
    }
    /* 165 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[4] = *p;
    }
    /* 166 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[8] = *p;
    }
    /* 167 */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 168 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[19] += r[38];
        r[8] = rounded(fp(r[1]) * fp(r[8]));
    }
    /* 169 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[1]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 16a */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    if (--count_15a)
        goto L15b;
    /* 16b */ v->dm[0x119e] = r[2];
    /* 16c */ v->dm[0x119f] = r[12];
    /* 16d */ v->dm[0x119a] = r[5];
    /* 16e */ v->dm[0x11ac] = r[9];
    /* 16f */ r[2] = v->dm[0x13f2];
    /* 170 */ r[13] = 0x3f800000u;
    /* 171 */ r[1] = v->dm[0x13f3];
    /* 172 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 173 */ r[0] = v->dm[0x13f4];
    /* 174 */ r[12] = rounded(fp(r[2]) * fp(r[0]));
    /* 175 */ r[2] = flags(v, rounded(fp(r[13]) - fp(r[2])));
    /* 176 */ r[4] = v->dm[0x119e];
    /* 177 */ r[0] = v->dm[0x119f];
    /* 178 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 179 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[15] = flags(v, sum);
    }
    /* 17a */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 17b */ v->dm[0x13f3] = r[2];
    /* 17c */ v->dm[0x13f4] = r[15];
    /* 17d */ r[1] = v->dm[0x13f5];
    /* 17e */ r[4] = flags(v, rounded(fp(r[13]) - fp(r[1])));
    /* 17f */ r[0] = v->dm[0x13f6];
    /* 180 */ r[0] = rounded(fp(r[1]) * fp(r[0]));
    /* 181 */ r[12] = v->dm[0x13f7];
    /* 182 */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 183 */ r[8] = rounded(fp(r[15]) * fp(r[4]));
    /* 184 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 185 */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 186 */ r[12] = flags(v, rounded(fp(r[15]) - fp(r[1])));
    /* 187 */ v->dm[0x119f] = r[12];
    /* 188 */ v->dm[0x13f7] = r[1];
    /* 189 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 18a */ v->dm[0x119e] = r[2];
    /* 18b */ v->dm[0x13f6] = r[0];
    /* 18c */ r[2] = v->dm[0x119c];
    /* 18d */ r[8] = v->dm[0x13ef];
    /* 18e */ r[18] = 0xe1312u;
    /* 18f */ r[19] = 0xe0ef8u;
    /* 190 */ r[16] = 0xe0ff8u;
    /* 191 */ r[15] = 0x13880u;
    /* 192 */ r[10] = v->dm[0x11a0];
    /* 193 */ r[12] = v->dm[0x11a1];
    /* 194 */ r[0] = v->dm[0x141e];
    /* 195 */ r[1] = v->dm[0x11ae];
    /* 196 */ r[20] = v->dm[0x13ae];
    /* 197 */ {
        U value = r[20];
        r[8] = rounded(fp(r[8]) * fp(r[2]));
        r[2] = value;
    }
    /* 198 */ r[17] = 0xe1212u;
    /* 199 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[8];
    }
    /* 19a */ count_19a = 78;
L19b:;
    /* 19b */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[8] = *p;
    }
    /* 19c */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[1])));
    /* 19d */ r[9] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 19e */ r[5] = flags(v, r[2] - r[9]);
    /* 19f */ v->z = r[5] == r[14];
    v->lt = r[5] < r[14];
    /* 1a0 */ take = !v->lt;
    if (take)
        goto L1a3;
    /* 1a1 */ r[5] = flags(v, r[5] + r[15]);
    /* 1a2 */ goto L1a4;
L1a3:;
/* 1a3 */
L1a4:;
    /* 1a4 */ {
        U value = r[5];
        r[20] = value;
    }
    /* 1a5 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[4] = *p;
    }
    /* 1a6 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[8] = *p;
    }
    /* 1a7 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 1a8 */ r[3] = rounded(fp(r[3]) * fp(r[0]));
    /* 1a9 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[3];
        r[18] += r[38];
        r[8] = rounded(fp(r[3]) * fp(r[8]));
    }
    /* 1aa */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 1ab */ r[10] = flags(v, rounded(fp(r[8]) + fp(r[10])));
    if (--count_19a)
        goto L19b;
    /* 1ac */ v->dm[0x11a0] = r[10];
    /* 1ad */ v->dm[0x11a1] = r[12];
    /* 1ae */ v->dm[0x11ac] = r[9];
    /* 1af */ v->dm[0x119a] = r[5];
    /* 1b0 */ r[3] = v->dm[0x13f8];
    /* 1b1 */ r[10] = v->dm[0x13fb];
    /* 1b2 */ r[9] = flags(v, rounded(fp(r[13]) - fp(r[3])));
    /* 1b3 */ r[4] = v->dm[0x13f9];
    /* 1b4 */ r[12] = v->dm[0x13fa];
    /* 1b5 */ r[12] = rounded(fp(r[3]) * fp(r[12]));
    /* 1b6 */ r[8] = v->dm[0x11a0];
    /* 1b7 */ r[5] = rounded(fp(r[9]) * fp(r[8]));
    /* 1b8 */ r[8] = v->dm[0x11a1];
    /* 1b9 */ r[8] = rounded(fp(r[9]) * fp(r[8]));
    /* 1ba */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[4]));
        r[9] = flags(v, sum);
    }
    /* 1bb */ r[3] = flags(v, rounded(fp(r[5]) + fp(r[12])));
    /* 1bc */ v->dm[0x13f9] = r[3];
    /* 1bd */ r[4] = flags(v, rounded(fp(r[13]) - fp(r[10])));
    /* 1be */ r[12] = v->dm[0x13fc];
    /* 1bf */ r[5] = rounded(fp(r[10]) * fp(r[12]));
    /* 1c0 */ r[12] = v->dm[0x13fd];
    /* 1c1 */ r[12] = rounded(fp(r[10]) * fp(r[12]));
    /* 1c2 */ r[8] = rounded(fp(r[9]) * fp(r[4]));
    /* 1c3 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 1c4 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[5])));
    /* 1c5 */ r[4] = flags(v, rounded(fp(r[9]) - fp(r[12])));
    /* 1c6 */ v->dm[0x11a1] = r[4];
    /* 1c7 */ v->dm[0x13fd] = r[12];
    /* 1c8 */ r[12] = flags(v, rounded(fp(r[3]) - fp(r[8])));
    /* 1c9 */ v->dm[0x13fc] = r[8];
    /* 1ca */ r[8] = v->dm[0xe87];
    /* 1cb */ r[4] = 0xb2u;
    /* 1cc */ v->z = (int32_t)r[4] == (int32_t)r[8];
    v->lt = (int32_t)r[4] < (int32_t)r[8];
    /* 1cd */ take = !v->lt;
    v->dm[0x13fa] = r[9];
    v->dm[0x11a0] = r[12];
    if (take)
        goto L1ef;
    /* 1d0 */ r[12] = v->dm[0xe87];
    /* 1d1 */ r[8] = 0xffffff4eu;
    /* 1d2 */ r[8] = flags(v, r[12] + r[8]);
    /* 1d3 */ r[12] = v->dm[0x11a3];
    /* 1d4 */ r[10] = v->dm[0x11a2];
    /* 1d5 */ r[18] = 0xe1260u;
    /* 1d6 */ r[19] = 0xe1360u;
    /* 1d7 */ r[17] = 0xe0f46u;
    /* 1d8 */ r[20] = 0xe1046u;
    /* 1d9 */ count_1d9 = r[8];
    if (!count_1d9 || count_1d9 > 100000)
        bank_fail(v, "loop", count_1d9);
L1da:;
    /* 1da */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[8] = *p;
    }
    /* 1db */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[1])));
    /* 1dc */ r[9] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 1dd */ r[5] = flags(v, r[2] - r[9]);
    /* 1de */ v->z = r[5] == r[14];
    v->lt = r[5] < r[14];
    /* 1df */ take = !v->lt;
    if (take)
        goto L1e2;
    /* 1e0 */ r[5] = flags(v, r[5] + r[15]);
    /* 1e1 */ goto L1e3;
L1e2:;
/* 1e2 */
L1e3:;
    /* 1e3 */ {
        U value = r[5];
        r[16] = value;
    }
    /* 1e4 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[4] = *p;
    }
    /* 1e5 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[8] = *p;
    }
    /* 1e6 */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 1e7 */ r[3] = rounded(fp(r[3]) * fp(r[0]));
    /* 1e8 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[3];
        r[19] += r[38];
        r[8] = rounded(fp(r[3]) * fp(r[8]));
    }
    /* 1e9 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 1ea */ r[10] = flags(v, rounded(fp(r[8]) + fp(r[10])));
    if (--count_1d9)
        goto L1da;
    /* 1eb */ v->dm[0x119a] = r[5];
    /* 1ec */ v->dm[0x11ac] = r[9];
    /* 1ed */ v->dm[0x11a2] = r[10];
    /* 1ee */ v->dm[0x11a3] = r[12];
L1ef:;
    /* 1ef */ r[2] = v->dm[0x13b2];
    /* 1f0 */ v->dm[0x1199] = r[2];
    /* 1f1 */ r[15] = flags(v, r[2] + 1);
    /* 1f2 */ v->dm[0x13b2] = r[15];
    /* 1f3 */ r[14] = v->dm[0x13fe];
    /* 1f4 */ r[1] = v->dm[0x1401];
    /* 1f5 */ r[2] = flags(v, rounded(fp(r[13]) - fp(r[14])));
    /* 1f6 */ r[5] = flags(v, rounded(fp(r[13]) - fp(r[1])));
    /* 1f7 */ r[0] = v->dm[0x11a2];
    /* 1f8 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 1f9 */ r[0] = v->dm[0x13ff];
    /* 1fa */ r[12] = rounded(fp(r[14]) * fp(r[0]));
    /* 1fb */ r[4] = v->dm[0x11a3];
    /* 1fc */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 1fd */ v->dm[0x13ff] = r[0];
    /* 1fe */ r[12] = v->dm[0x1400];
    /* 1ff */ r[12] = rounded(fp(r[14]) * fp(r[12]));
    /* 200 */ r[14] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 201 */ v->dm[0x1400] = r[14];
    /* 202 */ r[12] = v->dm[0x11a0];
    /* 203 */ r[2] = v->dm[0x1402];
    /* 204 */ r[13] = rounded(fp(r[1]) * fp(r[2]));
    /* 205 */ r[8] = v->dm[0x119e];
    /* 206 */ r[4] = v->dm[0x1403];
    /* 207 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 208 */ r[8] = rounded(fp(r[14]) * fp(r[5]));
    /* 209 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[0]) * fp(r[5]));
        r[1] = flags(v, sum);
    }
    /* 20a */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[13])));
    /* 20b */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 20c */ v->dm[0x1402] = r[12];
    /* 20d */ r[12] = flags(v, rounded(fp(r[14]) - fp(r[1])));
    /* 20e */ v->dm[0x1403] = r[1];
    /* 20f */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 210 */ v->dm[0x11a2] = r[0];
    /* 211 */ r[1] = v->dm[0x119f];
    /* 212 */ r[0] = v->dm[0x11a1];
    /* 213 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 214 */ r[1] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 215 */ v->dm[0x119f] = r[1];
    /* 216 */ r[1] = v->dm[0x13b3];
    /* 217 */ r[0] = 0x40000u;
    /* 218 */ r[1] = flags(v, r[1] + r[0]);
    /* 219 */ v->z = r[15] == r[1];
    v->lt = r[15] < r[1];
    /* 21a */ take = v->lt;
    v->dm[0x11a3] = r[12];
    v->dm[0x119e] = r[2];
    if (take)
        goto L221;
    /* 21d */ r[20] = v->dm[0x13b3];
    /* 21e */ v->dm[0x13b2] = r[20];
    goto L222;
L221:;
/* 221 */
L222:;
    /* 222 */ r[8] = v->dm[0x119e];
    /* 223 */ r[2] = v->dm[0x119f];
    /* 224 */ r[1] = 0x3cf5c28fu;
    /* 225 */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[2])));
    /* 226 */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 227 */ r[0] = v->dm[0x13b3];
    /* 228 */ r[16] = v->dm[0x1199];
    /* 229 */ r[17] = 0xe1432u;
    /* 22a */ r[18] = 0xe142eu;
    /* 22b */ r[20] = 0xe1432u;
    /* 22c */ r[19] = 0xe1414u;
    /* 22d */ r[1] = v->dm[0x141a];
    /* 22e */ count_22e = 4;
L22f:;
    /* 22f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[2] = *p;
    }
    /* 230 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[4] = flags(v, rounded((float)(int32_t)r[2]));
        r[10] = *p;
    }
    /* 231 */ {
        U value = r[16];
        {
            U sum = rounded(fp(r[10]) + fp(r[12]));
            r[4] = rounded(fp(r[1]) * fp(r[4]));
            r[15] = flags(v, sum);
        }
        r[2] = value;
    }
    /* 232 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = r[15];
        r[16] += r[37];
        r[4] = flags(v, fix_signed(truncf(fp(r[4]))));
    }
    /* 233 */ r[2] = flags(v, r[2] - r[4]);
    /* 234 */ {
        U value = r[2];
        v->z = r[2] == r[0];
        v->lt = r[2] < r[0];
        r[16] = value;
    }
    /* 235 */ take = !v->lt;
    if (take)
        goto L238;
    /* 236 */ r[16] += 0x40000u;
    /* 237 */ goto L239;
L238:;
/* 238 */
L239:;
    /* 239 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[44];
        r[20] += r[38];
    }
    /* 23a */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[37];
        r[2] = *p;
    }
    /* 23b */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[19] += r[38];
    }
    if (--count_22e)
        goto L22f;
    /* 23c */ r[2] = v->dm[0x1414];
    /* 23d */ r[1] = v->dm[0x1415];
    /* 23e */ r[4] = v->dm[0x1416];
    /* 23f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(r[2]) + fp(r[1]));
            r[2] = rounded(fp(r[2]) - fp(r[1]));
            r[1] = flags(v, sum);
        }
        r[13] = *p;
    }
    /* 240 */ v->dm[0x119c] = r[15];
    /* 241 */ r[9] = v->dm[0x1417];
    /* 242 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(r[2]) + fp(r[4]));
            r[2] = rounded(fp(r[2]) - fp(r[4]));
            r[15] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 243 */ {
        U value = r[28];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[9])));
        r[20] = value;
    }
    /* 244 */ v->dm[0x1435] = r[2];
    /* 245 */ r[5] = flags(v, rounded(fp(r[15]) - fp(r[9])));
    /* 246 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        {
            U sum = rounded(fp(r[1]) + fp(r[4]));
            r[4] = rounded(fp(r[1]) - fp(r[4]));
            r[2] = flags(v, sum);
        }
        r[14] = *p;
    }
    /* 247 */ v->dm[0x1433] = r[5];
    /* 248 */ r[5] = flags(v, rounded(fp(r[4]) - fp(r[9])));
    /* 249 */ r[9] = flags(v, rounded(fp(r[2]) + fp(r[9])));
    /* 24a */ v->dm[0x1434] = r[5];
    /* 24b */ v->dm[0x1432] = r[9];
    /* 24c */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[9] = *p;
    }
    /* 24d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[9] = rounded(fp(r[13]) * fp(r[9]));
        r[13] = *p;
    }
    /* 24e */ r[19] = 0xe1414u;
    /* 24f */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[9];
        r[17] += r[38];
    }
    /* 250 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[9] = *p;
    }
    /* 251 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[0] = rounded(fp(r[0]) * fp(r[9]));
        r[1] = *p;
    }
    /* 252 */ r[12] = 0xbf800000u;
    /* 253 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[17] += r[38];
        r[0] = rounded(fp(r[12]) * fp(r[12]));
    }
    /* 254 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[3] = rounded(fp(r[0]) * fp(r[1]));
        r[15] = *p;
    }
    /* 255 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[9] = *p;
    }
    /* 256 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[1] = *p;
    }
    /* 257 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[1] = rounded(fp(r[9]) * fp(r[1]));
        r[4] = *p;
    }
    /* 258 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[2] = *p;
    }
    /* 259 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[17] += r[38];
        r[1] = rounded(fp(r[12]) * fp(r[2]));
    }
    /* 25a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[2] = rounded(fp(r[12]) * fp(r[15]));
        r[5] = *p;
    }
    /* 25b */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[13] = rounded(fp(r[2]) * fp(r[13]));
        r[2] = *p;
    }
    /* 25c */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[1] = rounded(fp(r[1]) * fp(r[2]));
        r[2] = *p;
    }
    /* 25d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[15] = *p;
    }
    /* 25e */ r[2] = rounded(fp(r[15]) * fp(r[2]));
    /* 25f */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[17] += r[38];
        r[2] = rounded(fp(r[0]) * fp(r[4]));
    }
    /* 260 */ v->dm[0x142d] = r[12];
    /* 261 */ r[12] = rounded(fp(r[3]) * fp(r[14]));
    /* 262 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[4] = rounded(fp(r[2]) * fp(r[5]));
        r[2] = flags(v, sum);
    }
    /* 263 */ r[10] = v->dm[0x119f];
    /* 264 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[13])));
    /* 265 */ r[0] = flags(v, rounded(fp(r[10]) - fp(r[12])));
    /* 266 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 267 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[13])));
    /* 268 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 269 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[4])));
    /* 26a */ v->dm[0x119e] = r[2];
    /* 26b */ r[2] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 26c */ v->dm[0x1198] = r[16];
    /* 26d */ v->dm[0x1199] = r[16];
    /* 26e */ v->dm[0x119f] = r[2];
L26f:;
    /* 26f */ r[2] = v->dm[0x141b];
    /* 270 */ r[1] = 0x40400000u;
    /* 271 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 272 */ r[1] = v->dm[0x119e];
    /* 273 */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 274 */ r[1] = v->dm[0x119f];
    /* 275 */ r[4] = rounded(fp(r[2]) * fp(r[1]));
    /* 276 */ r[2] = v->dm[0x520];
    /* 277 */ r[2] = flags(v, rounded(fp(r[12]) - fp(r[2])));
    /* 278 */ r[1] = 0x3dcbfb16u;
    /* 279 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 27a */ r[1] = v->dm[0x523];
    /* 27b */ r[1] = flags(v, rounded(fp(r[4]) - fp(r[1])));
    /* 27c */ r[0] = 0x3dcbfb16u;
    /* 27d */ r[10] = v->dm[0x52f];
    /* 27e */ r[8] = rounded(fp(r[1]) * fp(r[0]));
    /* 27f */ r[0] = v->dm[0x51f];
    /* 280 */ v->dm[0x1196] = r[12];
    /* 281 */ v->dm[0x52f] = r[12];
    /* 282 */ r[1] = v->dm[0x533];
    /* 283 */ r[12] = v->dm[0x522];
    /* 284 */ r[13] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 285 */ r[2] = flags(v, rounded(fp(r[10]) - fp(r[1])));
    /* 286 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[9] = rounded(fp(r[2]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    /* 287 */ r[1] = v->dm[0x530];
    /* 288 */ r[8] = v->dm[0x535];
    /* 289 */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 28a */ r[2] = rounded(fp(r[2]) * fp(r[6]));
    /* 28b */ r[13] = flags(v, rounded(fp(r[2]) + fp(r[13])));
    /* 28c */ r[2] = v->dm[0x531];
    /* 28d */ v->dm[0x530] = r[10];
    /* 28e */ r[10] = flags(v, rounded(fp(r[9]) + fp(r[2])));
    /* 28f */ v->dm[0x51f] = r[2];
    /* 290 */ v->dm[0x531] = r[1];
    /* 291 */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[10])));
    /* 292 */ r[1] = 0x40000000u;
    /* 293 */ r[20] = v->dm[0x532];
    /* 294 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 295 */ v->dm[0x533] = r[20];
    /* 296 */ v->dm[0x11a8] = r[1];
    /* 297 */ r[20] = v->dm[0x536];
    /* 298 */ r[1] = 0x3f000000u;
    /* 299 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 29a */ v->dm[0x536] = r[8];
    /* 29b */ r[1] = v->dm[0x538];
    /* 29c */ r[8] = v->dm[0x539];
    /* 29d */ r[14] = v->dm[0x53c];
    /* 29e */ r[12] = v->dm[0x53e];
    /* 29f */ v->dm[0x11a6] = r[2];
    /* 2a0 */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[14])));
    /* 2a1 */ v->dm[0x539] = r[1];
    /* 2a2 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 2a3 */ r[1] = rounded(fp(r[1]) * fp(r[6]));
    /* 2a4 */ v->dm[0x520] = r[20];
    /* 2a5 */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 2a6 */ r[20] = v->dm[0x534];
    /* 2a7 */ r[0] = v->dm[0x53a];
    /* 2a8 */ v->dm[0x535] = r[20];
    /* 2a9 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 2aa */ r[20] = v->dm[0x53b];
    /* 2ab */ v->dm[0x522] = r[0];
    /* 2ac */ r[0] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 2ad */ v->dm[0x540] = r[2];
    /* 2ae */ v->dm[0x53b] = r[2];
    /* 2af */ r[2] = 0x3f000000u;
    /* 2b0 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 2b1 */ r[15] = *bank_mem(v, 0x536c09u);
    /* 2b2 */ v->dm[0x53c] = r[20];
    /* 2b3 */ r[20] = v->dm[0x53f];
    /* 2b4 */ v->dm[0x11a7] = r[2];
    /* 2b5 */ r[2] = 0x40000000u;
    /* 2b6 */ v->dm[0x53a] = r[8];
    /* 2b7 */ r[8] = flags(v, r[15]);
    /* 2b8 */ v->dm[0x523] = r[20];
    /* 2b9 */ r[20] = v->dm[0x53d];
    /* 2ba */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 2bb */ v->dm[0x1197] = r[4];
    /* 2bc */ v->dm[0x521] = r[13];
    /* 2bd */ v->dm[0x537] = r[10];
    /* 2be */ v->dm[0x532] = r[10];
    /* 2bf */ v->dm[0x538] = r[4];
    /* 2c0 */ v->dm[0x524] = r[1];
    /* 2c1 */ v->dm[0x534] = r[13];
    /* 2c2 */ v->dm[0x53f] = r[12];
    /* 2c3 */ v->dm[0x53e] = r[20];
    /* 2c4 */ take = !v->z;
    v->dm[0x53d] = r[1];
    v->dm[0x11a9] = r[2];
    if (take)
        goto L2cd;
    /* 2c7 */ r[2] = v->dm[0x11a8];
    /* 2c8 */ r[1] = v->dm[0x11a9];
    /* 2c9 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 2ca */ v->dm[0x11a8] = r[2];
    v->dm[0x11a9] = r[2];
    goto L2ce;
L2cd:;
/* 2cd */
L2ce:;
    /* 2ce */ r[2] = v->dm[0x13bf];
    /* 2cf */ r[2] = flags(v, r[2] - 1);
    /* 2d0 */ take = !v->z;
    if (take)
        goto L2d6;
    /* 2d1 */ r[2] = v->dm[0x13ec];
    /* 2d2 */ r[2] = flags(v, r[2]);
    /* 2d3 */ take = !v->z;
    if (take)
        goto L2d6;
    /* 2d4 */ r[20] = v->dm[0x13ea];
    /* 2d5 */ goto L2d7;
L2d6:;
    /* 2d6 */ r[20] = 0x3f800000u;
L2d7:;
    /* 2d7 */ v->dm[0x13e9] = r[20];
    /* 2d8 */ r[2] = v->dm[0x13ef];
    /* 2d9 */ r[0] = v->dm[0x11a9];
    /* 2da */ r[1] = v->dm[0x143b];
    /* 2db */ r[12] = v->dm[0x13e8];
    /* 2dc */ {
        U value = r[37];
        r[1] = rounded(fp(r[0]) * fp(r[1]));
        r[0] = value;
    }
    /* 2dd */ {
        U value = r[29];
        r[1] = rounded(fp(r[1]) * fp(r[12]));
        r[20] = value;
    }
    /* 2de */ r[12] = v->dm[0x13e9];
    /* 2df */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 2e0 */ r[12] = v->dm[0x13b0];
    /* 2e1 */ r[12] = rounded(fp(r[12]) * fp(r[0]));
    /* 2e2 */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 2e3 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 2e4 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 2e5 */ r[2] = v->dm[0x13ef];
    /* 2e6 */ r[1] = v->dm[0x13b1];
    /* 2e7 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 2e8 */ r[12] = v->dm[0x143b];
    /* 2e9 */ r[0] = v->dm[0x11a8];
    /* 2ea */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 2eb */ r[12] = v->dm[0x13e8];
    /* 2ec */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 2ed */ r[12] = v->dm[0x13e9];
    /* 2ee */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 2ef */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 2f0 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 2f1 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[35];
    }
    if (--count_73)
        goto L74;
L2f2:;
    /* 2f2 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 2f3 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 2f4 */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 2f5 */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 2f6 */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 2f7 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 2f8 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 2f9 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 2fa */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 2fb */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 2fc */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 2fd */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 2fe */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 2ff */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 300 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 301 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 302 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 303 */ v->pc = 773;
    return;
L306:;
    /* 306 */ goto L26f;
L307:;
    /* 307 */ r[20] = 0x38e6afcdu;
    /* 308 */ v->dm[0x141e] = r[20];
    /* 309 */ r[20] = 0x3f800000u;
    /* 30a */ v->dm[0x141d] = r[20];
    /* 30b */ r[20] = 0x3f7fbe77u;
    /* 30c */ v->dm[0x141f] = r[20];
    /* 30d */ r[20] = v->dm[0x1420];
    v->dm[0x142b] = r[20];
    goto La3;
L310:;
    /* 310 */ v->dm[0x143d] = r[38];
    /* 311 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 312 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 313 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 314 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 315 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 316 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 317 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 318 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 319 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 31a */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 31b */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 31c */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 31d */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 31e */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 31f */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 320 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 321 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 322 */ v->pc = 804;
    return;
}
