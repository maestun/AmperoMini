/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void room_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_178, count_1d8, count_20a, count_33b;
    bank_start(v, IN, OUT, 16);
    /* 009 */ r[23] += 0xffffffdeu;
    /* 00a */ {
        U value = r[33];
        r[0] = flags(v, r[4]);
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[34];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00e */ {
        U value = r[35];
        r[2] = value;
    }
    /* 00f */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 010 */ {
        U value = r[16];
        r[2] = value;
    }
    /* 011 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 012 */ {
        U value = r[17];
        r[2] = value;
    }
    /* 013 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 014 */ {
        U value = r[18];
        r[2] = value;
    }
    /* 015 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 016 */ {
        U value = r[19];
        r[2] = value;
    }
    /* 017 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 018 */ {
        U value = r[21];
        r[2] = value;
    }
    /* 019 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 01a */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 01b */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 01c */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 01d */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 01e */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 01f */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 020 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 021 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 022 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[26];
    }
    /* 023 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[25];
    }
    /* 024 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[24];
    }
    /* 025 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[43];
    }
    /* 026 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[42];
    }
    /* 027 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[41];
    }
    /* 028 */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 029 */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 02a */ {
        U addr = r[22] + (0xffffffdeu);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 02b */ {
        U addr = r[22] + (0xffffffddu);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 02c */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 02d */ r[1] = 0x3f7eb852u;
    /* 02e */ r[2] = v->dm[0x168e];
    /* 02f */ {
        U value = r[8];
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        r[20] = value;
    }
    /* 030 */ r[2] = v->dm[0x1559];
    /* 031 */ r[10] = rounded(fp(r[2]) * fp(r[1]));
    /* 032 */ r[4] = 0x3f7fbe77u;
    /* 033 */ r[1] = v->dm[0x1540];
    /* 034 */ r[14] = rounded(fp(r[1]) * fp(r[4]));
    /* 035 */ r[13] = 0x3ba3d700u;
    /* 036 */ r[1] = v->dm[0x168f];
    /* 037 */ r[11] = rounded(fp(r[1]) * fp(r[13]));
    /* 038 */ r[2] = v->dm[0x165f];
    /* 039 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[15] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 03a */ r[2] = v->dm[0x155a];
    /* 03b */ r[2] = rounded(fp(r[2]) * fp(r[13]));
    /* 03c */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 03d */ v->dm[0x168e] = r[1];
    /* 03e */ v->dm[0x1559] = r[2];
    /* 03f */ r[7] = 0x3a831200u;
    /* 040 */ r[1] = v->dm[0x1541];
    /* 041 */ r[2] = v->dm[0x153f];
    /* 042 */ r[11] = rounded(fp(r[1]) * fp(r[7]));
    /* 043 */ {
        U sum = rounded(fp(r[11]) + fp(r[14]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 044 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 045 */ s[4] = r[84] = 0x3f7fbe77u;
    /* 046 */ s[7] = r[87] = 0x3a831200u;
    /* 047 */ r[19] = 0xe14feu;
    /* 048 */ r[21] = 0xe150eu;
    /* 049 */ v->dm[0x1540] = r[1];
    /* 04a */ v->dm[0x165f] = r[2];
    /* 04b */ v->simd = 1;
    /* 04c */
    /* 04d */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 04e */ {
        U value = r[19];
        r[15] = rounded(fp(r[2]) * fp(r[4]));
        s[15] = rounded(fp(s[2]) * fp(s[4]));
        r[18] = value;
    }
    /* 04f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = *p;
        s[2] = *q;
    }
    /* 050 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[11] = rounded(fp(r[2]) * fp(r[7]));
        s[11] = rounded(fp(s[2]) * fp(s[7]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 051 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[11] = rounded(fp(r[2]) * fp(r[7]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[11] = rounded(fp(s[2]) * fp(s[7]));
            s[1] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 052 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[10] = rounded(fp(r[2]) * fp(r[7]));
        s[10] = rounded(fp(s[2]) * fp(s[7]));
    }
    /* 053 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 054 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[4]));
        s[15] = rounded(fp(s[2]) * fp(s[4]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 055 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[11] = rounded(fp(r[2]) * fp(r[7]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[11] = rounded(fp(s[2]) * fp(s[7]));
            s[1] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 056 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[14] = rounded(fp(r[2]) * fp(r[7]));
        s[14] = rounded(fp(s[2]) * fp(s[7]));
    }
    /* 057 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 058 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[4]));
        s[15] = rounded(fp(s[2]) * fp(s[4]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 059 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[10]) + fp(r[15]));
            r[13] = rounded(fp(r[2]) * fp(r[7]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) + fp(s[15]));
            s[13] = rounded(fp(s[2]) * fp(s[7]));
            s[1] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 05a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[10] = rounded(fp(r[2]) * fp(r[7]));
        s[10] = rounded(fp(s[2]) * fp(s[7]));
    }
    /* 05b */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 05c */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[4]));
        s[15] = rounded(fp(s[2]) * fp(s[4]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 05d */ {
        U value = r[19];
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[15] = rounded(fp(r[2]) * fp(r[7]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[15] = rounded(fp(s[2]) * fp(s[7]));
            s[1] = flags(v, sum);
        }
        r[31] = value;
    }
    /* 05e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
    }
    /* 05f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 060 */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    s[2] = rounded(fp(s[2]) * fp(s[4]));
    /* 061 */ r[2] = flags(v, rounded(fp(r[14]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[14]) + fp(s[2])));
    /* 062 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 063 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 064 */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    s[2] = rounded(fp(s[2]) * fp(s[4]));
    /* 065 */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[13]) + fp(s[2])));
    /* 066 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 067 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 068 */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    s[2] = rounded(fp(s[2]) * fp(s[4]));
    /* 069 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[10]) + fp(s[2])));
    /* 06a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 06b */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 06c */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    s[2] = rounded(fp(s[2]) * fp(s[4]));
    /* 06d */ r[2] = flags(v, rounded(fp(r[15]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[15]) + fp(s[2])));
    /* 06e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 06f */ v->simd = 0;
    /* 070 */
    /* 071 */ r[2] = v->dm[0x1560];
    /* 072 */ r[1] = 0x41c64e6du;
    /* 073 */ r[2] = r[2] * r[1];
    /* 074 */ r[1] = 0x3039u;
    /* 075 */ r[2] = flags(v, r[2] + r[1]);
    /* 076 */ v->dm[0x1560] = r[2];
    /* 077 */ r[2] = r[2] >> 16;
    /* 078 */ r[1] = 0x7fffu;
    /* 079 */ r[2] = flags(v, r[2] & r[1]);
    /* 07a */ v->dm[0x14e9] = r[2];
    /* 07b */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 07c */ r[1] = 0xfffffff1u;
    /* 07d */ r[15] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 07e */ r[4] = v->dm[0x168c];
    /* 07f */ r[2] = v->dm[0x1688];
    /* 080 */ r[11] = 0x3f000000u;
    /* 081 */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[11] = rounded(fp(r[2]) * fp(r[4]));
        r[7] = flags(v, sum);
    }
    /* 082 */ r[15] = v->dm[0x168d];
    /* 083 */ r[1] = v->dm[0x1689];
    /* 084 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[11] = rounded(fp(r[1]) * fp(r[7]));
        r[15] = flags(v, sum);
    }
    /* 085 */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[14] = rounded(fp(r[1]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 086 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[14])));
    /* 087 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 088 */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    /* 089 */ v->dm[0x14f5] = r[1];
    /* 08a */ v->dm[0x168c] = r[2];
    /* 08b */ v->dm[0x14f4] = r[2];
    /* 08c */ v->dm[0x168d] = r[15];
    /* 08d */ v->dm[0x14f3] = r[15];
    /* 08e */ r[2] = v->dm[0x168a];
    /* 08f */ r[1] = flags(v, r[12]);
    /* 090 */ take = v->z;
    r[2] = rounded(fp(r[15]) * fp(r[2]));
    v->dm[0x14ea] = r[2];
    if (take)
        goto L466;
    /* 093 */ {
        U value = r[37];
        r[2] = flags(v, r[0] + 1);
        r[41] = value;
    }
    /* 094 */ r[2] = flags(v, r[2] - r[8]);
    /* 095 */ r[1] = 0x2u;
    /* 096 */ {
        U value = r[2];
        r[2] = flags(v, r[0] + r[1]);
        r[36] = value;
    }
    /* 097 */ r[2] = flags(v, r[2] - r[8]);
    /* 098 */ {
        U value = r[2];
        r[2] = flags(v, r[1] - r[2]);
        r[35] = value;
    }
    /* 099 */ {
        U value = r[2];
        r[0] = flags(v, r[12] - 1);
        r[34] = value;
    }
    /* 09a */ {
        U value = r[39];
        r[2] = value;
    }
    /* 09b */ r[20] += r[36];
    r[2] = shift_word(r[0], (int32_t)r[2]);
    /* 09c */ r[2] = flags(v, r[2] + 1);
    /* 09d */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
L9e:;
    /* 09e */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 09f */ r[2] = v->dm[0x1550];
    /* 0a0 */ r[1] = v->dm[0x1552];
    /* 0a1 */ r[0] = rounded(fp(r[0]) * fp(r[2]));
    /* 0a2 */ r[1] = flags(v, r[1] - 1);
    /* 0a3 */ v->dm[0x14da] = r[0];
    /* 0a4 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        r[1] = *p;
    }
    /* 0a5 */ take = !v->z;
    {
        U value = r[20];
        r[1] = rounded(fp(r[1]) * fp(r[2]));
        r[30] = value;
    }
    v->dm[0x14db] = r[1];
    if (take)
        goto Lac;
    /* 0a8 */ r[20] = 0x0u;
    /* 0a9 */ v->dm[0x154f] = r[20];
    goto Lad;
Lac:;
/* 0ac */
Lad:;
    /* 0ad */ r[1] = v->dm[0x1551];
    /* 0ae */ r[0] = 0x3f800000u;
    /* 0af */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 0b0 */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 0b1 */ r[0] = v->dm[0x154f];
    /* 0b2 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 0b3 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 0b4 */ r[15] = 0x38d1b717u;
    /* 0b5 */ v->z = fp(r[2]) == fp(r[15]);
    v->lt = fp(r[2]) < fp(r[15]);
    /* 0b6 */ v->dm[0x1550] = r[2];
    /* 0b7 */ take = v->lt;
    if (take)
        goto L48e;
/* 0b8 */
Lb9:;
    /* 0b9 */ r[2] = v->dm[0x1553];
    /* 0ba */ r[2] = flags(v, r[2] - 1);
    /* 0bb */ take = !v->z;
    if (take)
        goto Lc0;
    /* 0bc */ r[2] = v->dm[0x1554];
    /* 0bd */ r[2] = flags(v, r[2] + 1);
    v->dm[0x1554] = r[2];
    goto Lc1;
Lc0:;
/* 0c0 */
Lc1:;
    /* 0c1 */ r[2] = v->dm[0x1649];
    /* 0c2 */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 0c3 */ r[1] = v->dm[0x154a];
    /* 0c4 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 0c5 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 0c6 */ r[1] = v->dm[0x1554];
    /* 0c7 */ v->z = (int32_t)r[2] == (int32_t)r[1];
    v->lt = (int32_t)r[2] < (int32_t)r[1];
    /* 0c8 */ take = !v->lt;
    if (take)
        goto Ld0;
    /* 0c9 */ v->dm[0x1553] = r[37];
    /* 0ca */ v->dm[0x1554] = r[37];
    /* 0cb */ r[20] = 0x3f800000u;
    /* 0cc */ v->dm[0x154f] = r[20];
    /* 0cd */ r[20] = 0x3f7fbe77u;
    v->dm[0x1551] = r[20];
    goto Ld1;
Ld0:;
/* 0d0 */
Ld1:;
    /* 0d1 */ r[2] = v->dm[0x1557];
    /* 0d2 */ r[1] = v->dm[0x1556];
    /* 0d3 */ r[0] = 0x3f800000u;
    /* 0d4 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 0d5 */ r[2] = flags(v, rounded(fp(r[0]) - fp(r[2])));
    /* 0d6 */ r[0] = v->dm[0x1555];
    /* 0d7 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 0d8 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 0d9 */ v->z = fp(r[2]) == fp(r[15]);
    v->lt = fp(r[2]) < fp(r[15]);
    /* 0da */ v->dm[0x1556] = r[2];
    /* 0db */ take = v->lt;
    if (take)
        goto L485;
/* 0dc */
Ldd:;
    /* 0dd */ r[1] = v->dm[0x14da];
    /* 0de */ r[0] = v->dm[0x14db];
    /* 0df */ r[2] = v->dm[0x14ef];
    /* 0e0 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 0e1 */ r[12] = v->dm[0x153e];
    /* 0e2 */ r[0] = v->dm[0x14f0];
    /* 0e3 */ v->dm[0x14e0] = r[2];
    /* 0e4 */ r[2] = flags(v, r[2] + 1);
    /* 0e5 */ r[0] = flags(v, r[0] + r[12]);
    /* 0e6 */ r[4] = 0x3f000000u;
    /* 0e7 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 0e8 */ v->dm[0x14ef] = r[2];
    /* 0e9 */ r[1] = rounded(fp(r[1]) * fp(r[4]));
    /* 0ea */ r[2] = v->dm[0xc6a];
    /* 0eb */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 0ec */ take = v->lt;
    v->dm[0x14d8] = r[2];
    v->dm[0x14e4] = r[2];
    if (take)
        goto Lf3;
    /* 0ef */ r[20] = v->dm[0x14f0];
    /* 0f0 */ v->dm[0x14ef] = r[20];
    goto Lf4;
Lf3:;
/* 0f3 */
Lf4:;
    /* 0f4 */ r[2] = v->dm[0x1661];
    /* 0f5 */ r[1] = v->dm[0x1547];
    /* 0f6 */ r[0] = v->dm[0x1548];
    /* 0f7 */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 0f8 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 0f9 */ v->dm[0x1548] = r[0];
    /* 0fa */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 0fb */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 0fc */ r[0] = flags(v, r[1] & 0x7fffffffu);
    /* 0fd */ v->z = fp(r[0]) == fp(r[2]);
    v->lt = fp(r[0]) < fp(r[2]);
    /* 0fe */ v->dm[0x1547] = r[1];
    /* 0ff */ take = !v->lt;
    if (take)
        goto L109;
    /* 100 */ r[2] = v->dm[0x1547];
    /* 101 */ r[1] = v->dm[0x1549];
    /* 102 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 103 */ take = !v->lt;
    if (take)
        goto L109;
    /* 104 */ r[20] = 0x3f800000u;
    /* 105 */ v->dm[0x1548] = r[20];
    /* 106 */ r[20] = 0x0u;
    v->dm[0x1547] = r[20];
    goto L10a;
L109:;
/* 109 */
L10a:;
    /* 10a */ r[20] = v->dm[0x14e0];
    /* 10b */ r[2] = v->dm[0x1550];
    /* 10c */ r[36] = v->dm[0x1547];
    /* 10d */ r[1] = v->dm[0x14e4];
    /* 10e */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 10f */ v->dm[0x1549] = r[36];
    /* 110 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 111 */ r[8] = 0x3f800000u;
    /* 112 */ r[2] = v->dm[0x1547];
    /* 113 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 114 */ r[1] = v->dm[0x1540];
    /* 115 */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 116 */ r[2] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 117 */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 118 */ r[0] = flags(v, rounded((float)(int32_t)r[1]));
    /* 119 */ v->dm[0x165e] = r[2];
    /* 11a */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 11b */ r[0] = v->dm[0x14e0];
    /* 11c */ v->dm[0x14e1] = r[2];
    /* 11d */ r[2] = flags(v, r[0] - r[1]);
    /* 11e */ r[12] = v->dm[0x14f0];
    /* 11f */ v->z = r[2] == r[12];
    v->lt = r[2] < r[12];
    /* 120 */ take = !v->lt;
    v->dm[0x14e2] = r[1];
    v->dm[0x14df] = r[2];
    if (take)
        goto L127;
    /* 123 */ r[1] = v->dm[0x153e];
    /* 124 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x14df] = r[2];
    goto L128;
L127:;
/* 127 */
L128:;
    /* 128 */ r[20] = v->dm[0x14df];
    /* 129 */ {
        U value = r[20];
        r[2] = value;
    }
    /* 12a */ r[2] = flags(v, r[2] - 1);
    /* 12b */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[2] == r[12];
        v->lt = r[2] < r[12];
        r[1] = *p;
    }
    /* 12c */ take = !v->lt;
    v->dm[0x14df] = r[2];
    v->dm[0x14e4] = r[1];
    if (take)
        goto L133;
    /* 12f */ r[1] = v->dm[0x153e];
    /* 130 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x14df] = r[2];
    goto L134;
L133:;
/* 133 */
L134:;
    /* 134 */ r[20] = v->dm[0x14df];
    /* 135 */ r[2] = 0xfffffc18u;
    /* 136 */ r[1] = v->dm[0x14e1];
    /* 137 */ r[4] = 0x3f800000u;
    /* 138 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[0] + r[2]);
        r[8] = *p;
    }
    /* 139 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[1])));
    /* 13a */ r[0] = v->dm[0x14e4];
    /* 13b */ r[1] = rounded(fp(r[1]) * fp(r[8]));
    /* 13c */ r[0] = rounded(fp(r[0]) * fp(r[4]));
    /* 13d */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 13e */ v->z = r[2] == r[12];
    v->lt = r[2] < r[12];
    /* 13f */ take = !v->lt;
    v->dm[0x14e0] = r[2];
    v->dm[0x14e4] = r[1];
    if (take)
        goto L146;
    /* 142 */ r[1] = v->dm[0x153e];
    /* 143 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x14e0] = r[2];
    goto L147;
L146:;
/* 146 */
L147:;
    /* 147 */ r[2] = v->dm[0x14f1];
    /* 148 */ v->dm[0x14de] = r[2];
    /* 149 */ r[15] = flags(v, r[2] + 1);
    /* 14a */ v->dm[0x14f1] = r[15];
    /* 14b */ r[2] = v->dm[0x1596];
    /* 14c */ r[1] = v->dm[0x15a9];
    /* 14d */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 14e */ r[0] = v->dm[0x14e4];
    /* 14f */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 150 */ v->dm[0x1596] = r[0];
    /* 151 */ r[0] = v->dm[0x15aa];
    /* 152 */ r[12] = v->dm[0x15a8];
    /* 153 */ r[0] = rounded(fp(r[12]) * fp(r[0]));
    /* 154 */ r[8] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 155 */ v->dm[0x15a8] = r[2];
    /* 156 */ r[2] = 0xa000u;
    /* 157 */ r[1] = v->dm[0x15ab];
    /* 158 */ r[0] = v->dm[0x1572];
    /* 159 */ r[12] = rounded(fp(r[0]) * fp(r[1]));
    /* 15a */ r[1] = v->dm[0x1584];
    /* 15b */ v->dm[0x1584] = r[0];
    /* 15c */ r[4] = v->dm[0x15ac];
    /* 15d */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[0] = rounded(fp(r[1]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 15e */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 15f */ v->dm[0x1572] = r[1];
    /* 160 */ r[0] = v->dm[0x14f2];
    /* 161 */ r[2] = flags(v, r[0] + r[2]);
    /* 162 */ r[0] = v->dm[0x15ad];
    /* 163 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 164 */ v->dm[0x14e4] = r[1];
    /* 165 */ v->dm[0x14e8] = r[1];
    /* 166 */ r[0] = v->dm[0x1550];
    /* 167 */ v->z = r[15] == r[2];
    v->lt = r[15] < r[2];
    /* 168 */ take = v->lt;
    r[2] = rounded(fp(r[1]) * fp(r[0]));
    v->dm[0x14d8] = r[2];
    if (take)
        goto L16f;
    /* 16b */ r[20] = v->dm[0x14f2];
    /* 16c */ v->dm[0x14f1] = r[20];
    goto L170;
L16f:;
/* 16f */
L170:;
    /* 170 */ {
        U value = r[37];
        r[36] = value;
    }
    /* 171 */ v->dm[0x15f6] = r[36];
    /* 172 */ r[2] = v->dm[0x14de];
    /* 173 */ r[1] = v->dm[0x14f2];
    /* 174 */ r[2] = flags(v, r[2] - r[1]);
    /* 175 */ v->dm[0x1543] = r[2];
    /* 176 */ r[20] = 0xe14f8u;
    /* 177 */ r[21] = 0xe164au;
    /* 178 */ count_178 = 4;
L179:;
    /* 179 */ r[2] = v->dm[0x1543];
    /* 17a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[1] = *p;
    }
    /* 17b */ r[2] = flags(v, r[2] - r[1]);
    /* 17c */ r[2] = flags(v, r[2]);
    /* 17d */ v->dm[0x1542] = r[2];
    /* 17e */ take = !v->lt;
    if (take)
        goto L183;
    /* 17f */ r[19] = v->dm[0x1542];
    /* 180 */ r[19] += 0xa000u;
    v->dm[0x1542] = r[19];
    goto L184;
L183:;
/* 183 */
L184:;
    /* 184 */ r[19] = v->dm[0x14f2];
    /* 185 */ r[33] = v->dm[0x1542];
    /* 186 */ r[2] = v->dm[0x14e4];
    /* 187 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[1] = *p;
    }
    /* 188 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[2]) * fp(r[1]));
        r[0] = *p;
    }
    /* 189 */ r[33] = v->dm[0x1543];
    /* 18a */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 18b */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 18c */ v->dm[0x14e8] = r[0];
    /* 18d */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 18e */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 18f */ r[19] = v->dm[0x14e8];
    /* 190 */ v->dm[0x14e4] = r[19];
    /* 191 */ r[19] = v->dm[0x1542];
    /* 192 */ v->dm[0x1543] = r[19];
    if (--count_178)
        goto L179;
    /* 193 */ r[2] = v->dm[0x14ea];
    /* 194 */ r[0] = 0x3f800000u;
    /* 195 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 196 */ r[15] = v->dm[0x1660];
    /* 197 */ r[0] = v->dm[0x1544];
    /* 198 */ r[2] = rounded(fp(r[15]) * fp(r[2]));
    /* 199 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 19a */ r[12] = v->dm[0x1545];
    /* 19b */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 19c */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 19d */ r[8] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 19e */ r[1] = v->dm[0x15f3];
    /* 19f */ r[0] = 0x3f800000u;
    /* 1a0 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 1a1 */ r[4] = v->dm[0x15f5];
    /* 1a2 */ r[2] = v->dm[0x14e4];
    /* 1a3 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 1a4 */ {
        U sum = rounded(fabsf(fp(r[8])));
        r[1] = rounded(fp(r[1]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 1a5 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 1a6 */ v->z = fp(r[0]) == fp(r[15]);
    v->lt = fp(r[0]) < fp(r[15]);
    /* 1a7 */ v->dm[0x14e6] = r[36];
    /* 1a8 */ v->dm[0x14e7] = r[36];
    /* 1a9 */ v->dm[0x1638] = r[36];
    /* 1aa */ v->dm[0x1545] = r[12];
    /* 1ab */ v->dm[0x1544] = r[8];
    /* 1ac */ take = !v->lt;
    v->dm[0x15f5] = r[2];
    v->dm[0x14e4] = r[2];
    if (take)
        goto L1b7;
    /* 1af */ r[2] = v->dm[0x1544];
    /* 1b0 */ r[1] = v->dm[0x1546];
    /* 1b1 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 1b2 */ take = !v->lt;
    if (take)
        goto L1b7;
    /* 1b3 */ r[20] = 0x3f800000u;
    /* 1b4 */ v->dm[0x1544] = r[36];
    v->dm[0x1545] = r[20];
    goto L1b8;
L1b7:;
/* 1b7 */
L1b8:;
    /* 1b8 */ r[20] = v->dm[0x1544];
    /* 1b9 */ v->dm[0x1546] = r[20];
    /* 1ba */ r[1] = v->dm[0x1550];
    /* 1bb */ r[0] = 0x4f516au;
    /* 1bc */ r[20] = v->dm[0x14f6];
    /* 1bd */ r[2] = v->dm[0x14e4];
    /* 1be */ r[12] = v->dm[0x1556];
    /* 1bf */ {
        U value = r[20];
        r[12] = rounded(fp(r[2]) * fp(r[12]));
        r[2] = value;
    }
    /* 1c0 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 1c1 */ r[2] = flags(v, r[2] + 1);
    /* 1c2 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
        v->z = r[2] == r[0];
        v->lt = r[2] < r[0];
    }
    /* 1c3 */ v->dm[0x14f6] = r[2];
    /* 1c4 */ take = v->lt;
    if (take)
        goto L1c9;
    /* 1c5 */ r[20] = 0x4e18eau;
    /* 1c6 */ v->dm[0x14f6] = r[20];
    goto L1ca;
L1c9:;
/* 1c9 */
L1ca:;
    /* 1ca */ r[7] = v->dm[0x154b];
    /* 1cb */ r[9] = v->dm[0x15fc];
    /* 1cc */ r[10] = v->dm[0x14f6];
    /* 1cd */ r[13] = v->dm[0x1556];
    /* 1ce */ r[14] = v->dm[0x1550];
    /* 1cf */ r[1] = v->dm[0x154e];
    /* 1d0 */ r[8] = v->dm[0x160e];
    /* 1d1 */ r[18] = 0xe15fcu;
    /* 1d2 */ r[19] = 0xe1606u;
    /* 1d3 */ r[17] = 0xe1620u;
    /* 1d4 */ r[20] = 0xe1628u;
    /* 1d5 */ r[12] = 0x40000000u;
    /* 1d6 */ r[0] = 0x4e18eau;
    /* 1d7 */ r[21] = 0xe1618u;
    /* 1d8 */ count_1d8 = 8;
L1d9:;
    /* 1d9 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[2] = *p;
    }
    /* 1da */ r[2] = rounded(fp(r[2]) * fp(r[7]));
    /* 1db */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[19] += r[38];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    }
    /* 1dc */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[9])));
    /* 1dd */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 1de */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 1df */ v->dm[0x14eb] = r[2];
    /* 1e0 */ r[2] = flags(v, r[10] - r[2]);
    /* 1e1 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 1e2 */ v->dm[0x14ec] = r[2];
    /* 1e3 */ take = !v->lt;
    if (take)
        goto L1e8;
    /* 1e4 */ r[16] = v->dm[0x14ec];
    /* 1e5 */ r[16] += 0x13880u;
    v->dm[0x14ec] = r[16];
    goto L1e9;
L1e8:;
/* 1e8 */
L1e9:;
    /* 1e9 */ r[15] = v->dm[0x14e6];
    /* 1ea */ r[6] = v->dm[0x14e7];
    /* 1eb */ r[16] = v->dm[0x14ec];
    /* 1ec */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[2] = *p;
    }
    /* 1ed */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[11] = *p;
    }
    /* 1ee */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        r[4] = *p;
    }
    /* 1ef */ r[4] = rounded(fp(r[13]) * fp(r[4]));
    /* 1f0 */ r[4] = rounded(fp(r[14]) * fp(r[4]));
    /* 1f1 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[4];
        r[21] += r[38];
        r[2] = rounded(fp(r[4]) * fp(r[2]));
    }
    /* 1f2 */ r[4] = rounded(fp(r[4]) * fp(r[11]));
    /* 1f3 */ r[11] = rounded(fp(r[1]) * fp(r[2]));
    /* 1f4 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[2] = rounded(fp(r[1]) * fp(r[4]));
        r[4] = flags(v, sum);
    }
    /* 1f5 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[6])));
    /* 1f6 */ v->dm[0x14e6] = r[4];
    /* 1f7 */ v->dm[0x14e7] = r[2];
    if (--count_1d8)
        goto L1d9;
    /* 1f8 */ r[20] = 0xe164eu;
    /* 1f9 */ {
        U value = r[20];
        r[28] = value;
    }
    /* 1fa */ r[20] = 0xe163au;
    /* 1fb */ {
        U value = r[20];
        r[44] = value;
    }
    /* 1fc */ r[20] = 0xe15beu;
    /* 1fd */ {
        U value = r[20];
        r[26] = value;
    }
    /* 1fe */ r[21] = 0xe152eu;
    /* 1ff */ r[20] = 0xe15aeu;
    /* 200 */ r[18] = 0xe1586u;
    /* 201 */ {
        U value = r[21];
        r[29] = value;
    }
    /* 202 */ {
        U value = r[20];
        r[25] = value;
    }
    /* 203 */ r[14] = 0xfffffffeu;
    /* 204 */ r[16] = 0xe1562u;
    /* 205 */ r[17] = 0xe1574u;
    /* 206 */ r[19] = 0xe1598u;
    /* 207 */ {
        U value = r[18];
        r[27] = value;
    }
    /* 208 */ r[21] = 0xe15deu;
    /* 209 */ r[20] = 0xe15ceu;
    /* 20a */ count_20a = 16;
L20b:;
    /* 20b */ {
        U value = r[27];
        r[18] = value;
    }
    /* 20c */ {
        U value = r[36];
        r[1] = value;
    }
    /* 20d */ r[3] = *bank_mem(v, r[16]);
    r[2] = r[1] >> 1;
    /* 20e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        r[13] = *p;
    }
    /* 20f */ {
        U value = r[28];
        r[18] = value;
    }
    /* 210 */ {
        U value = r[2];
        r[2] = shift_word(r[1], (int32_t)r[14]);
        r[36] = value;
    }
    /* 211 */ r[0] = v->dm[0x15a9];
    /* 212 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        r[8] = rounded(fp(r[13]) * fp(r[0]));
        r[12] = *p;
    }
    /* 213 */ r[18] = 0xe1618u;
    /* 214 */ r[15] = 0x3dcccccdu;
    /* 215 */ r[5] = v->dm[0x15aa];
    /* 216 */ {
        U addr = r[18] + (r[36]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 217 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[15] = rounded(fp(r[0]) * fp(r[15]));
        r[0] = *p;
    }
    /* 218 */ {
        U value = r[2];
        r[15] = flags(v, rounded(fp(r[15]) + fp(r[12])));
        r[36] = value;
    }
    /* 219 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        {
            U sum = rounded(fp(r[8]) + fp(r[15]));
            r[8] = rounded(fp(r[0]) * fp(r[5]));
            r[12] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 21a */ r[6] = v->dm[0x15ab];
    /* 21b */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[13];
        r[19] += r[38];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[12] = rounded(fp(r[3]) * fp(r[6]));
            r[8] = flags(v, sum);
        }
    }
    /* 21c */ r[7] = v->dm[0x15ac];
    /* 21d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        {
            U sum = rounded(fp(r[8]) - fp(r[12]));
            r[0] = rounded(fp(r[0]) * fp(r[7]));
            r[12] = flags(v, sum);
        }
        r[13] = *p;
    }
    /* 21e */ {
        U value = r[19];
        r[2] = flags(v, rounded(fp(r[12]) - fp(r[0])));
        r[24] = value;
    }
    /* 21f */ r[0] = v->dm[0x15ad];
    /* 220 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[16] += r[38];
        r[12] = rounded(fp(r[2]) * fp(r[0]));
    }
    /* 221 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[20] += r[38];
    }
    /* 222 */ {
        U value = r[20];
        r[42] = value;
    }
    /* 223 */ {
        U value = r[25];
        r[20] = value;
    }
    /* 224 */ r[8] = v->dm[0x15ee];
    /* 225 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[8] = rounded(fp(r[13]) * fp(r[8]));
        r[2] = *p;
    }
    /* 226 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[0] = flags(v, rounded(fp(r[8]) + fp(r[12])));
        r[8] = *p;
    }
    /* 227 */ {
        U value = r[26];
        r[20] = value;
    }
    /* 228 */ r[4] = v->dm[0x15ef];
    /* 229 */ {
        U value = r[27];
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[18] = value;
    }
    /* 22a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
        r[12] = *p;
    }
    /* 22b */ r[20] = 0xe164au;
    /* 22c */ r[11] = v->dm[0x15f0];
    /* 22d */ {
        U value = r[26];
        r[0] = rounded(fp(r[8]) * fp(r[11]));
        r[19] = value;
    }
    /* 22e */ r[10] = v->dm[0x15f1];
    /* 22f */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
        r[0] = *p;
    }
    /* 230 */ {
        U value = r[25];
        r[12] = rounded(fp(r[12]) * fp(r[10]));
        r[20] = value;
    }
    /* 231 */ r[9] = v->dm[0x1543];
    /* 232 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[3];
        r[17] += r[38];
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    }
    /* 233 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
        r[0] = flags(v, r[9] - r[0]);
    }
    /* 234 */ r[12] = v->dm[0x15f2];
    /* 235 */ {
        U value = r[16];
        r[0] = flags(v, r[0]);
        r[43] = value;
    }
    /* 236 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[13];
        r[21] += r[38];
        r[12] = rounded(fp(r[2]) * fp(r[12]));
    }
    /* 237 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[15];
        r[18] += r[38];
    }
    /* 238 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[19] += r[38];
    }
    /* 239 */ {
        U value = r[20];
        r[25] = value;
    }
    /* 23a */ v->dm[0x1542] = r[0];
    /* 23b */ take = !v->lt;
    v->dm[0x14e8] = r[12];
    v->dm[0x14e4] = r[12];
    if (take)
        goto L242;
    /* 23e */ r[20] = v->dm[0x1542];
    /* 23f */ r[20] += 0xa000u;
    v->dm[0x1542] = r[20];
    goto L243;
L242:;
/* 242 */
L243:;
    /* 243 */ r[16] = 0xe14f8u;
    /* 244 */ r[20] = v->dm[0x14f2];
    /* 245 */ r[33] = v->dm[0x1542];
    /* 246 */ {
        U addr = r[16] + (r[36]);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 247 */ r[0] = v->dm[0x14e4];
    /* 248 */ {
        U addr = r[20] + (r[33]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        r[12] = *p;
    }
    /* 249 */ r[36] = v->dm[0x1543];
    /* 24a */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 24b */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 24c */ v->dm[0x14e8] = r[12];
    /* 24d */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 24e */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 24f */ r[20] = v->dm[0x14e0];
    /* 250 */ r[27] = v->dm[0x14e8];
    /* 251 */ r[36] = v->dm[0x1542];
    /* 252 */ v->dm[0x14e4] = r[27];
    /* 253 */ v->dm[0x1543] = r[36];
    /* 254 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 255 */ {
        U value = r[44];
        r[20] = value;
    }
    /* 256 */ r[0] = v->dm[0x154a];
    /* 257 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[2] = *p;
    }
    /* 258 */ {
        U value = r[20];
        r[2] = flags(v, rounded((float)(int32_t)r[2]));
        r[44] = value;
    }
    /* 259 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 25a */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 25b */ r[0] = v->dm[0x14e0];
    /* 25c */ r[2] = flags(v, r[0] - r[2]);
    /* 25d */ r[0] = v->dm[0x14f0];
    /* 25e */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 25f */ v->dm[0x14df] = r[2];
    /* 260 */ take = !v->lt;
    if (take)
        goto L265;
    /* 261 */ r[0] = v->dm[0x153e];
    /* 262 */ r[2] = flags(v, r[2] + r[0]);
    v->dm[0x14df] = r[2];
    goto L266;
L265:;
/* 265 */
L266:;
    /* 266 */ r[20] = v->dm[0x14df];
    /* 267 */ {
        U value = r[29];
        r[2] = flags(v, r[1] + 1);
        r[16] = value;
    }
    /* 268 */ {
        U value = r[2];
        r[36] = value;
    }
    /* 269 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[2] = *p;
    }
    /* 26a */ v->dm[0x14e0] = r[20];
    /* 26b */ {
        U value = r[28];
        r[20] = value;
    }
    /* 26c */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[16] += r[38];
    }
    /* 26d */ {
        U value = r[19];
        r[26] = value;
    }
    /* 26e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[41];
        r[20] += r[38];
    }
    /* 26f */ {
        U value = r[16];
        r[29] = value;
    }
    /* 270 */ {
        U value = r[20];
        r[28] = value;
    }
    /* 271 */ {
        U value = r[18];
        r[27] = value;
    }
    /* 272 */ {
        U value = r[24];
        r[19] = value;
    }
    /* 273 */ {
        U value = r[43];
        r[16] = value;
    }
    /* 274 */ {
        U value = r[42];
        r[20] = value;
    }
    if (--count_20a)
        goto L20b;
    /* 275 */ r[2] = v->dm[0x152e];
    /* 276 */ r[1] = v->dm[0x152f];
    /* 277 */ r[0] = v->dm[0x1530];
    /* 278 */ {
        U value = r[31];
        {
            U sum = rounded(fp(r[2]) + fp(r[1]));
            r[1] = rounded(fp(r[2]) - fp(r[1]));
            r[2] = flags(v, sum);
        }
        r[20] = value;
    }
    /* 279 */ {
        U sum = rounded(fp(r[2]) + fp(r[0]));
        r[12] = rounded(fp(r[2]) - fp(r[0]));
        r[2] = flags(v, sum);
    }
    /* 27a */ r[8] = v->dm[0x1531];
    /* 27b */ {
        U sum = rounded(fp(r[1]) + fp(r[0]));
        r[0] = rounded(fp(r[1]) - fp(r[0]));
        r[1] = flags(v, sum);
    }
    /* 27c */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    /* 27d */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 27e */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 27f */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[8])));
    /* 280 */ r[8] = v->dm[0x1532];
    /* 281 */ {
        U sum = rounded(fp(r[2]) + fp(r[8]));
        r[2] = rounded(fp(r[2]) - fp(r[8]));
        r[11] = flags(v, sum);
    }
    /* 282 */ {
        U sum = rounded(fp(r[12]) + fp(r[8]));
        r[12] = rounded(fp(r[12]) - fp(r[8]));
        r[13] = flags(v, sum);
    }
    /* 283 */ {
        U sum = rounded(fp(r[0]) + fp(r[8]));
        r[0] = rounded(fp(r[0]) - fp(r[8]));
        r[15] = flags(v, sum);
    }
    /* 284 */ r[10] = v->dm[0x1533];
    /* 285 */ {
        U sum = rounded(fp(r[1]) + fp(r[8]));
        r[8] = rounded(fp(r[1]) - fp(r[8]));
        r[1] = flags(v, sum);
    }
    /* 286 */ r[9] = flags(v, rounded(fp(r[8]) + fp(r[10])));
    /* 287 */ r[8] = flags(v, rounded(fp(r[2]) - fp(r[10])));
    /* 288 */ r[2] = flags(v, rounded(fp(r[11]) + fp(r[10])));
    /* 289 */ r[11] = v->dm[0x1534];
    /* 28a */ r[4] = flags(v, rounded(fp(r[12]) - fp(r[10])));
    /* 28b */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[10])));
    /* 28c */ r[12] = flags(v, rounded(fp(r[13]) + fp(r[10])));
    /* 28d */ r[13] = flags(v, rounded(fp(r[1]) - fp(r[10])));
    /* 28e */ r[15] = flags(v, rounded(fp(r[15]) - fp(r[10])));
    /* 28f */ r[10] = flags(v, rounded(fp(r[4]) + fp(r[11])));
    /* 290 */ r[7] = v->dm[0x1535];
    /* 291 */ r[4] = flags(v, rounded(fp(r[9]) - fp(r[11])));
    /* 292 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[11])));
    /* 293 */ r[9] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 294 */ r[1] = flags(v, rounded(fp(r[15]) - fp(r[11])));
    /* 295 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[11])));
    /* 296 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[11])));
    /* 297 */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[11])));
    /* 298 */ r[6] = flags(v, rounded(fp(r[0]) - fp(r[7])));
    /* 299 */ r[0] = flags(v, rounded(fp(r[10]) + fp(r[7])));
    /* 29a */ r[15] = flags(v, rounded(fp(r[12]) - fp(r[7])));
    /* 29b */ r[13] = flags(v, rounded(fp(r[4]) + fp(r[7])));
    /* 29c */ r[11] = flags(v, rounded(fp(r[2]) - fp(r[7])));
    /* 29d */ r[10] = flags(v, rounded(fp(r[8]) - fp(r[7])));
    /* 29e */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[7])));
    /* 29f */ r[7] = flags(v, rounded(fp(r[9]) + fp(r[7])));
    /* 2a0 */ r[9] = v->dm[0x1536];
    /* 2a1 */ {
        U sum = rounded(fp(r[15]) + fp(r[9]));
        r[15] = rounded(fp(r[15]) - fp(r[9]));
        r[2] = flags(v, sum);
    }
    /* 2a2 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[2];
        {
            U sum = rounded(fp(r[7]) + fp(r[9]));
            r[7] = rounded(fp(r[7]) - fp(r[9]));
            r[2] = flags(v, sum);
        }
    }
    /* 2a3 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        {
            U sum = rounded(fp(r[6]) + fp(r[9]));
            r[8] = rounded(fp(r[6]) - fp(r[9]));
            r[4] = flags(v, sum);
        }
    }
    /* 2a4 */ r[2] = v->dm[0x1537];
    /* 2a5 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[2])));
    /* 2a6 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[8];
        {
            U sum = rounded(fp(r[10]) + fp(r[9]));
            r[10] = rounded(fp(r[10]) - fp(r[9]));
            r[3] = flags(v, sum);
        }
    }
    /* 2a7 */ {
        U sum = rounded(fp(r[1]) + fp(r[9]));
        r[1] = rounded(fp(r[1]) - fp(r[9]));
        r[5] = flags(v, sum);
    }
    /* 2a8 */ r[8] = flags(v, rounded(fp(r[10]) - fp(r[2])));
    /* 2a9 */ r[10] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 2aa */ r[1] = flags(v, rounded(fp(r[5]) - fp(r[2])));
    /* 2ab */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[1];
        {
            U sum = rounded(fp(r[0]) + fp(r[9]));
            r[12] = rounded(fp(r[0]) - fp(r[9]));
            r[6] = flags(v, sum);
        }
    }
    /* 2ac */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[13]) + fp(r[9]));
            r[0] = rounded(fp(r[13]) - fp(r[9]));
            r[13] = flags(v, sum);
        }
        r[1] = *p;
    }
    /* 2ad */ {
        U sum = rounded(fp(r[11]) + fp(r[9]));
        r[11] = rounded(fp(r[11]) - fp(r[9]));
        r[9] = flags(v, sum);
    }
    /* 2ae */ r[5] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 2af */ r[1] = flags(v, rounded(fp(r[9]) - fp(r[2])));
    /* 2b0 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[2])));
    }
    /* 2b1 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[7] = flags(v, rounded(fp(r[7]) - fp(r[2])));
        r[1] = *p;
    }
    /* 2b2 */ r[9] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 2b3 */ r[15] = flags(v, rounded(fp(r[15]) - fp(r[2])));
    /* 2b4 */ r[3] = flags(v, rounded(fp(r[3]) + fp(r[2])));
    /* 2b5 */ r[6] = flags(v, rounded(fp(r[6]) + fp(r[2])));
    /* 2b6 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[2])));
    /* 2b7 */ r[13] = flags(v, rounded(fp(r[13]) - fp(r[2])));
    /* 2b8 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 2b9 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[11] = flags(v, rounded(fp(r[11]) + fp(r[2])));
        r[2] = *p;
    }
    /* 2ba */ r[1] = v->dm[0x1538];
    /* 2bb */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 2bc */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    }
    /* 2bd */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[12] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    }
    /* 2be */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[5] = flags(v, rounded(fp(r[5]) - fp(r[1])));
        r[2] = *p;
    }
    /* 2bf */ r[0] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 2c0 */ r[2] = flags(v, rounded(fp(r[9]) + fp(r[1])));
    /* 2c1 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[3] = flags(v, rounded(fp(r[3]) + fp(r[1])));
    }
    /* 2c2 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[13]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2c3 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2c4 */ r[6] = flags(v, rounded(fp(r[6]) - fp(r[1])));
    /* 2c5 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[1])));
    /* 2c6 */ r[7] = flags(v, rounded(fp(r[7]) - fp(r[1])));
    /* 2c7 */ r[11] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 2c8 */ r[15] = flags(v, rounded(fp(r[15]) + fp(r[1])));
    /* 2c9 */ r[10] = flags(v, rounded(fp(r[10]) + fp(r[1])));
    /* 2ca */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[1])));
    /* 2cb */ r[1] = v->dm[0x1539];
    /* 2cc */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 2cd */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[5] = flags(v, rounded(fp(r[5]) - fp(r[1])));
    }
    /* 2ce */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2cf */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 2d0 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[9]) - fp(r[1])));
    }
    /* 2d1 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[3] = flags(v, rounded(fp(r[3]) + fp(r[1])));
    }
    /* 2d2 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[13]) - fp(r[1])));
        r[2] = *p;
    }
    /* 2d3 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2d4 */ r[6] = flags(v, rounded(fp(r[6]) - fp(r[1])));
    /* 2d5 */ r[4] = flags(v, rounded(fp(r[4]) + fp(r[1])));
    /* 2d6 */ r[7] = flags(v, rounded(fp(r[7]) - fp(r[1])));
    /* 2d7 */ r[11] = flags(v, rounded(fp(r[11]) + fp(r[1])));
    /* 2d8 */ r[15] = flags(v, rounded(fp(r[15]) + fp(r[1])));
    /* 2d9 */ r[10] = flags(v, rounded(fp(r[10]) - fp(r[1])));
    /* 2da */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[1])));
    /* 2db */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 2dc */ r[1] = v->dm[0x153a];
    /* 2dd */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 2de */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[5] = flags(v, rounded(fp(r[5]) + fp(r[1])));
    }
    /* 2df */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2e0 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 2e1 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[9]) + fp(r[1])));
    }
    /* 2e2 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[3] = flags(v, rounded(fp(r[3]) - fp(r[1])));
    }
    /* 2e3 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[13]) - fp(r[1])));
        r[2] = *p;
    }
    /* 2e4 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2e5 */ r[6] = flags(v, rounded(fp(r[6]) - fp(r[1])));
    /* 2e6 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[1])));
    /* 2e7 */ r[7] = flags(v, rounded(fp(r[7]) - fp(r[1])));
    /* 2e8 */ r[11] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 2e9 */ r[15] = flags(v, rounded(fp(r[15]) - fp(r[1])));
    /* 2ea */ r[10] = flags(v, rounded(fp(r[10]) - fp(r[1])));
    /* 2eb */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[1])));
    /* 2ec */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 2ed */ r[1] = v->dm[0x153b];
    /* 2ee */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 2ef */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[9] = flags(v, rounded(fp(r[9]) - fp(r[1])));
    }
    /* 2f0 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[5] = flags(v, rounded(fp(r[5]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2f1 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 2f2 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    }
    /* 2f3 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[8]) + fp(r[1])));
    }
    /* 2f4 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[8] = flags(v, rounded(fp(r[15]) - fp(r[1])));
    }
    /* 2f5 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[11]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2f6 */ r[12] = flags(v, rounded(fp(r[10]) + fp(r[1])));
    /* 2f7 */ r[11] = flags(v, rounded(fp(r[7]) - fp(r[1])));
    /* 2f8 */ r[10] = flags(v, rounded(fp(r[6]) - fp(r[1])));
    /* 2f9 */ r[7] = flags(v, rounded(fp(r[3]) - fp(r[1])));
    /* 2fa */ r[6] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 2fb */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[3] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[2] = *p;
    }
    /* 2fc */ r[0] = v->dm[0x153c];
    /* 2fd */ r[13] = flags(v, rounded(fp(r[13]) + fp(r[1])));
    /* 2fe */ r[4] = flags(v, rounded(fp(r[4]) + fp(r[1])));
    /* 2ff */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[2]) - fp(r[0])));
        r[2] = *p;
    }
    /* 300 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 301 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[3] = flags(v, rounded(fp(r[3]) + fp(r[0])));
    }
    /* 302 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[9]) + fp(r[0])));
        r[2] = *p;
    }
    /* 303 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 304 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[5] = flags(v, rounded(fp(r[5]) - fp(r[0])));
    }
    /* 305 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[6] = flags(v, rounded(fp(r[6]) - fp(r[0])));
        r[2] = *p;
    }
    /* 306 */ r[7] = flags(v, rounded(fp(r[7]) - fp(r[0])));
    /* 307 */ r[10] = flags(v, rounded(fp(r[10]) + fp(r[0])));
    /* 308 */ r[11] = flags(v, rounded(fp(r[11]) - fp(r[0])));
    /* 309 */ r[15] = flags(v, rounded(fp(r[15]) - fp(r[0])));
    /* 30a */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[0])));
    /* 30b */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 30c */ r[13] = flags(v, rounded(fp(r[13]) - fp(r[0])));
    /* 30d */ r[4] = flags(v, rounded(fp(r[4]) + fp(r[0])));
    /* 30e */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 30f */ r[0] = v->dm[0x153d];
    /* 310 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 311 */ v->dm[0x165a] = r[2];
    /* 312 */ {
        U value = r[37];
        r[2] = flags(v, rounded(fp(r[12]) - fp(r[0])));
        r[12] = value;
    }
    /* 313 */ v->dm[0x1659] = r[2];
    /* 314 */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[0])));
    /* 315 */ v->dm[0x1658] = r[2];
    /* 316 */ r[2] = flags(v, rounded(fp(r[15]) + fp(r[0])));
    /* 317 */ v->dm[0x1657] = r[2];
    /* 318 */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[0])));
    /* 319 */ v->dm[0x1656] = r[2];
    /* 31a */ r[2] = flags(v, rounded(fp(r[4]) - fp(r[0])));
    /* 31b */ v->dm[0x1655] = r[2];
    /* 31c */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[0])));
    /* 31d */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 31e */ v->dm[0x1654] = r[2];
    /* 31f */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[0])));
    /* 320 */ v->dm[0x165d] = r[1];
    /* 321 */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 322 */ v->dm[0x1653] = r[2];
    /* 323 */ r[2] = flags(v, rounded(fp(r[7]) - fp(r[0])));
    /* 324 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 325 */ v->dm[0x1652] = r[2];
    /* 326 */ r[2] = flags(v, rounded(fp(r[6]) + fp(r[0])));
    /* 327 */ v->dm[0x165c] = r[1];
    /* 328 */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 329 */ v->dm[0x1651] = r[2];
    /* 32a */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 32b */ r[2] = flags(v, rounded(fp(r[5]) - fp(r[0])));
    /* 32c */ v->dm[0x165b] = r[1];
    /* 32d */ v->dm[0x1650] = r[2];
    /* 32e */ r[1] = flags(v, rounded(fp(r[3]) + fp(r[0])));
    /* 32f */ r[2] = flags(v, rounded(fp(r[9]) - fp(r[0])));
    /* 330 */ v->dm[0x164e] = r[1];
    /* 331 */ v->dm[0x164f] = r[2];
    /* 332 */ r[21] = 0xe151eu;
    /* 333 */ r[19] = 0xe152eu;
    /* 334 */ r[18] = 0xe164eu;
    /* 335 */ r[8] = 0x3fc00000u;
    /* 336 */ r[15] = 0xbf800000u;
    /* 337 */ r[4] = v->dm[0x1550];
    /* 338 */ r[0] = v->dm[0x14e7];
    /* 339 */ r[1] = v->dm[0x14e6];
    /* 33a */ r[2] = 0xbf800000u;
    /* 33b */ count_33b = 16;
L33c:;
    /* 33c */ r[2] = rounded(fp(r[2]) * fp(r[15]));
    /* 33d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[11] = flags(v, r[12] & r[14]);
        r[13] = *p;
    }
    /* 33e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        r[10] = rounded(fp(r[13]) * fp(r[4]));
        r[13] = *p;
    }
    /* 33f */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        v->z = (int32_t)r[12] == (int32_t)r[11];
        v->lt = (int32_t)r[12] < (int32_t)r[11];
        r[11] = *p;
    }
    /* 340 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[13] = rounded(fp(r[10]) * fp(r[13]));
        r[10] = *p;
    }
    /* 341 */ take = v->z;
    {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[13];
        r[18] += r[38];
        r[13] = rounded(fp(r[11]) * fp(r[8]));
    }
    r[13] = rounded(fp(r[13]) * fp(r[10]));
    if (take)
        goto L346;
    /* 344 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[13])));
    /* 345 */ goto L347;
L346:;
    /* 346 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[13])));
L347:;
    /* 347 */ r[12] = flags(v, r[12] + 1);
    /* 348 */ if (--count_33b)
        goto L33c;
    /* 349 */ v->dm[0x1639] = r[2];
    /* 34a */ r[2] = v->dm[0x1544];
    /* 34b */ r[8] = 0x3f800000u;
    /* 34c */ v->dm[0x14e6] = r[1];
    /* 34d */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 34e */ r[1] = v->dm[0x165f];
    /* 34f */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 350 */ r[8] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 351 */ r[2] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 352 */ v->dm[0x14e7] = r[0];
    /* 353 */ r[1] = v->dm[0x153d];
    /* 354 */ r[4] = 0x3f000000u;
    /* 355 */ r[12] = flags(v, rounded((float)(int32_t)r[2]));
    /* 356 */ v->dm[0x14e2] = r[2];
    /* 357 */ r[20] = v->dm[0x14e0];
    /* 358 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[1]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 359 */ r[0] = v->dm[0x14e7];
    /* 35a */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 35b */ v->dm[0x165e] = r[8];
    /* 35c */ v->dm[0x14e7] = r[2];
    /* 35d */ r[28] = v->dm[0x164e];
    /* 35e */ v->dm[0x14e1] = r[1];
    /* 35f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 360 */ r[8] = v->dm[0x14e0];
    /* 361 */ r[2] = v->dm[0x14e2];
    /* 362 */ r[2] = flags(v, r[8] - r[2]);
    /* 363 */ r[2] = flags(v, r[2] - 1);
    /* 364 */ r[4] = v->dm[0x14f0];
    /* 365 */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 366 */ v->dm[0x14df] = r[2];
    /* 367 */ take = !v->lt;
    if (take)
        goto L36c;
    /* 368 */ r[1] = v->dm[0x153e];
    /* 369 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x14df] = r[2];
    goto L36d;
L36c:;
/* 36c */
L36d:;
    /* 36d */ r[1] = v->dm[0x14e1];
    /* 36e */ r[20] = v->dm[0x14df];
    /* 36f */ r[2] = v->dm[0x14f0];
    /* 370 */ r[15] = v->dm[0x153e];
    /* 371 */ {
        U value = r[20];
        r[0] = flags(v, r[2] + r[15]);
        r[2] = value;
    }
    /* 372 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[12] = *p;
    }
    /* 373 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 374 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 375 */ take = v->lt;
    v->dm[0x164e] = r[1];
    v->dm[0x14df] = r[2];
    if (take)
        goto L37c;
    /* 378 */ r[20] = v->dm[0x14f0];
    /* 379 */ v->dm[0x14df] = r[20];
    goto L37d;
L37c:;
/* 37c */
L37d:;
    /* 37d */ r[20] = v->dm[0x14df];
    /* 37e */ r[1] = v->dm[0x14e1];
    /* 37f */ r[11] = 0x3f800000u;
    /* 380 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[11]) - fp(r[1])));
        r[1] = *p;
    }
    /* 381 */ r[2] = v->dm[0x164e];
    /* 382 */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 383 */ r[0] = v->dm[0x155c];
    /* 384 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 385 */ r[1] = flags(v, r[0] + r[0]);
    /* 386 */ r[1] = flags(v, r[8] - r[1]);
    /* 387 */ v->z = r[1] == r[4];
    v->lt = r[1] < r[4];
    /* 388 */ take = !v->lt;
    v->dm[0x164e] = r[2];
    v->dm[0x14e0] = r[1];
    if (take)
        goto L38f;
    /* 38b */ r[2] = v->dm[0x14e0];
    /* 38c */ r[2] = flags(v, r[2] + r[15]);
    v->dm[0x14e0] = r[2];
    goto L390;
L38f:;
/* 38f */
L390:;
    /* 390 */ r[2] = v->dm[0x1545];
    /* 391 */ r[8] = 0x3f800000u;
    /* 392 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 393 */ r[1] = v->dm[0x165f];
    /* 394 */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 395 */ r[2] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 396 */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 397 */ v->dm[0x14e2] = r[1];
    /* 398 */ r[20] = v->dm[0x14e0];
    /* 399 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 39a */ v->dm[0x165e] = r[2];
    /* 39b */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 39c */ v->dm[0x14e1] = r[2];
    /* 39d */ r[28] = v->dm[0x1652];
    /* 39e */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 39f */ r[8] = v->dm[0x14e0];
    /* 3a0 */ r[2] = v->dm[0x14e2];
    /* 3a1 */ r[2] = flags(v, r[8] - r[2]);
    /* 3a2 */ r[2] = flags(v, r[2] - 1);
    /* 3a3 */ r[4] = v->dm[0x14f0];
    /* 3a4 */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 3a5 */ v->dm[0x14df] = r[2];
    /* 3a6 */ take = !v->lt;
    if (take)
        goto L3ab;
    /* 3a7 */ r[1] = v->dm[0x153e];
    /* 3a8 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x14df] = r[2];
    goto L3ac;
L3ab:;
/* 3ab */
L3ac:;
    /* 3ac */ r[1] = v->dm[0x14e1];
    /* 3ad */ r[20] = v->dm[0x14df];
    /* 3ae */ r[2] = v->dm[0x14f0];
    /* 3af */ r[15] = v->dm[0x153e];
    /* 3b0 */ {
        U value = r[20];
        r[0] = flags(v, r[2] + r[15]);
        r[2] = value;
    }
    /* 3b1 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[12] = *p;
    }
    /* 3b2 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 3b3 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 3b4 */ take = v->lt;
    v->dm[0x1652] = r[1];
    v->dm[0x14df] = r[2];
    if (take)
        goto L3bb;
    /* 3b7 */ r[20] = v->dm[0x14f0];
    /* 3b8 */ v->dm[0x14df] = r[20];
    goto L3bc;
L3bb:;
/* 3bb */
L3bc:;
    /* 3bc */ r[20] = v->dm[0x14df];
    /* 3bd */ r[1] = v->dm[0x14e1];
    /* 3be */ r[12] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 3bf */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 3c0 */ r[2] = v->dm[0x1652];
    /* 3c1 */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 3c2 */ r[0] = v->dm[0x155c];
    /* 3c3 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 3c4 */ r[1] = flags(v, r[0] + r[0]);
    /* 3c5 */ r[1] = flags(v, r[8] - r[1]);
    /* 3c6 */ v->z = r[1] == r[4];
    v->lt = r[1] < r[4];
    /* 3c7 */ take = !v->lt;
    v->dm[0x1652] = r[2];
    v->dm[0x14e0] = r[1];
    if (take)
        goto L3ce;
    /* 3ca */ r[2] = v->dm[0x14e0];
    /* 3cb */ r[2] = flags(v, r[2] + r[15]);
    v->dm[0x14e0] = r[2];
    goto L3cf;
L3ce:;
/* 3ce */
L3cf:;
    /* 3cf */ r[2] = v->dm[0x1544];
    /* 3d0 */ r[1] = 0x3f800000u;
    /* 3d1 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 3d2 */ r[1] = v->dm[0x165f];
    /* 3d3 */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 3d4 */ r[2] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 3d5 */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 3d6 */ v->dm[0x14e2] = r[1];
    /* 3d7 */ r[20] = v->dm[0x14e0];
    /* 3d8 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 3d9 */ v->dm[0x165e] = r[2];
    /* 3da */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 3db */ v->dm[0x14e1] = r[2];
    /* 3dc */ r[28] = v->dm[0x1650];
    /* 3dd */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 3de */ r[8] = v->dm[0x14e0];
    /* 3df */ r[2] = v->dm[0x14e2];
    /* 3e0 */ r[2] = flags(v, r[8] - r[2]);
    /* 3e1 */ r[2] = flags(v, r[2] - 1);
    /* 3e2 */ r[4] = v->dm[0x14f0];
    /* 3e3 */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 3e4 */ v->dm[0x14df] = r[2];
    /* 3e5 */ take = !v->lt;
    if (take)
        goto L3ea;
    /* 3e6 */ r[1] = v->dm[0x153e];
    /* 3e7 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x14df] = r[2];
    goto L3eb;
L3ea:;
/* 3ea */
L3eb:;
    /* 3eb */ r[1] = v->dm[0x14e1];
    /* 3ec */ r[20] = v->dm[0x14df];
    /* 3ed */ r[2] = v->dm[0x14f0];
    /* 3ee */ r[15] = v->dm[0x153e];
    /* 3ef */ {
        U value = r[20];
        r[0] = flags(v, r[2] + r[15]);
        r[2] = value;
    }
    /* 3f0 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[12] = *p;
    }
    /* 3f1 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 3f2 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 3f3 */ take = v->lt;
    v->dm[0x1650] = r[1];
    v->dm[0x14df] = r[2];
    if (take)
        goto L3fa;
    /* 3f6 */ r[20] = v->dm[0x14f0];
    /* 3f7 */ v->dm[0x14df] = r[20];
    goto L3fb;
L3fa:;
/* 3fa */
L3fb:;
    /* 3fb */ r[20] = v->dm[0x14df];
    /* 3fc */ r[1] = v->dm[0x14e1];
    /* 3fd */ r[12] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 3fe */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 3ff */ r[2] = v->dm[0x1650];
    /* 400 */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 401 */ r[0] = v->dm[0x155c];
    /* 402 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 403 */ r[1] = flags(v, r[0] + r[0]);
    /* 404 */ r[1] = flags(v, r[8] - r[1]);
    /* 405 */ v->z = r[1] == r[4];
    v->lt = r[1] < r[4];
    /* 406 */ take = !v->lt;
    v->dm[0x1650] = r[2];
    v->dm[0x14e0] = r[1];
    if (take)
        goto L40d;
    /* 409 */ r[2] = v->dm[0x14e0];
    /* 40a */ r[2] = flags(v, r[2] + r[15]);
    v->dm[0x14e0] = r[2];
    goto L40e;
L40d:;
/* 40d */
L40e:;
    /* 40e */ r[2] = v->dm[0x1545];
    /* 40f */ r[1] = 0x3f800000u;
    /* 410 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 411 */ r[1] = v->dm[0x165f];
    /* 412 */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 413 */ r[2] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 414 */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 415 */ v->dm[0x14e2] = r[1];
    /* 416 */ r[20] = v->dm[0x14e0];
    /* 417 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 418 */ v->dm[0x165e] = r[2];
    /* 419 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 41a */ v->dm[0x14e1] = r[2];
    /* 41b */ r[28] = v->dm[0x1654];
    /* 41c */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 41d */ r[1] = v->dm[0x14e0];
    /* 41e */ r[2] = v->dm[0x14e2];
    /* 41f */ r[2] = flags(v, r[1] - r[2]);
    /* 420 */ r[2] = flags(v, r[2] - 1);
    /* 421 */ r[1] = v->dm[0x14f0];
    /* 422 */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 423 */ v->dm[0x14df] = r[2];
    /* 424 */ take = !v->lt;
    if (take)
        goto L429;
    /* 425 */ r[1] = v->dm[0x153e];
    /* 426 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x14df] = r[2];
    goto L42a;
L429:;
/* 429 */
L42a:;
    /* 42a */ r[1] = v->dm[0x14e1];
    /* 42b */ r[20] = v->dm[0x14df];
    /* 42c */ r[2] = v->dm[0x14f0];
    /* 42d */ r[0] = v->dm[0x153e];
    /* 42e */ {
        U value = r[20];
        r[0] = flags(v, r[2] + r[0]);
        r[2] = value;
    }
    /* 42f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[12] = *p;
    }
    /* 430 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 431 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 432 */ take = v->lt;
    v->dm[0x1654] = r[1];
    v->dm[0x14df] = r[2];
    if (take)
        goto L439;
    /* 435 */ r[20] = v->dm[0x14f0];
    /* 436 */ v->dm[0x14df] = r[20];
    goto L43a;
L439:;
/* 439 */
L43a:;
    /* 43a */ r[20] = v->dm[0x14df];
    /* 43b */ r[15] = v->dm[0x14e1];
    /* 43c */ r[8] = 0x3f800000u;
    /* 43d */ r[3] = v->dm[0x15f7];
    /* 43e */ r[2] = 0x3f800000u;
    /* 43f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[8]) - fp(r[15])));
        r[8] = *p;
    }
    /* 440 */ {
        U value = r[30];
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[3])));
        r[20] = value;
    }
    /* 441 */ r[10] = v->dm[0x14e7];
    /* 442 */ r[13] = v->dm[0x14e6];
    /* 443 */ r[1] = v->dm[0x15f9];
    /* 444 */ r[15] = rounded(fp(r[8]) * fp(r[15]));
    /* 445 */ r[8] = rounded(fp(r[2]) * fp(r[10]));
    /* 446 */ r[0] = v->dm[0x1559];
    /* 447 */ r[7] = 0x3f19999au;
    /* 448 */ r[10] = rounded(fp(r[2]) * fp(r[13]));
    /* 449 */ r[13] = rounded(fp(r[3]) * fp(r[1]));
    /* 44a */ r[6] = v->dm[0x15f8];
    /* 44b */ r[4] = v->dm[0x155b];
    /* 44c */ {
        U sum = rounded(fp(r[8]) + fp(r[13]));
        r[0] = rounded(fp(r[0]) * fp(r[7]));
        r[8] = flags(v, sum);
    }
    /* 44d */ r[11] = v->dm[0x1654];
    /* 44e */ r[13] = rounded(fp(r[3]) * fp(r[6]));
    /* 44f */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[4] = rounded(fp(r[0]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 450 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[13])));
    /* 451 */ v->dm[0x1654] = r[0];
    /* 452 */ r[0] = rounded(fp(r[8]) * fp(r[4]));
    /* 453 */ r[1] = rounded(fp(r[2]) * fp(r[4]));
    /* 454 */ r[12] = v->dm[0x168e];
    /* 455 */ v->dm[0x14dd] = r[0];
    /* 456 */ r[14] = v->dm[0x1550];
    /* 457 */ r[0] = rounded(fp(r[1]) * fp(r[12]));
    /* 458 */ v->dm[0x14dc] = r[1];
    /* 459 */ v->dm[0x15f8] = r[2];
    /* 45a */ v->dm[0x14e6] = r[2];
    /* 45b */ v->dm[0x15f9] = r[8];
    /* 45c */ v->dm[0x14e7] = r[8];
    /* 45d */ {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[0]) * fp(r[14]));
        r[2] = *p;
    }
    /* 45e */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[2] = flags(v, r[2] - 1);
    }
    /* 45f */ r[0] = v->dm[0x14dd];
    /* 460 */ r[1] = v->dm[0x168e];
    /* 461 */ {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[1] = rounded(fp(r[0]) * fp(r[1]));
    }
    /* 462 */ r[0] = v->dm[0x1550];
    /* 463 */ take = !v->z;
    r[1] = rounded(fp(r[1]) * fp(r[0]));
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[20] += r[35];
    }
    if (take)
        goto L9e;
L466:;
    /* 466 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[33] = *p;
    }
    /* 467 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 468 */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 469 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[41] = *p;
    }
    /* 46a */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[42] = *p;
    }
    /* 46b */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[43] = *p;
    }
    /* 46c */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 46d */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 46e */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 46f */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 470 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 471 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[24] = *p;
    }
    /* 472 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[25] = *p;
    }
    /* 473 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[26] = *p;
    }
    /* 474 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 475 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 476 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 477 */ {
        U addr = r[22] + (0xffffffddu);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 478 */ {
        U addr = r[22] + (0xffffffdeu);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 479 */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 47a */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 47b */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 47c */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 47d */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 47e */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 47f */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 480 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 481 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 482 */ v->pc = 1156;
    return;
L485:;
    /* 485 */ r[20] = 0x3f800000u;
    /* 486 */ v->dm[0x1555] = r[20];
    /* 487 */ r[20] = 0x3f7fbe77u;
    /* 488 */ v->dm[0x1557] = r[20];
    /* 489 */ r[20] = v->dm[0x1558];
    /* 48a */ v->dm[0x160e] = r[20];
    /* 48b */ r[20] = v->dm[0x154d];
    v->dm[0x154b] = r[20];
    goto Ldd;
L48e:;
    /* 48e */ v->dm[0x1552] = r[37];
    /* 48f */ v->dm[0x1553] = r[38];
    /* 490 */ r[20] = v->dm[0x154c];
    /* 491 */ v->dm[0x154a] = r[20];
    /* 492 */ r[20] = 0x38e6afcdu;
    /* 493 */ v->dm[0x1550] = r[20];
    /* 494 */ r[2] = v->dm[0x14fc];
    /* 495 */ r[1] = 0x447a0000u;
    /* 496 */ {
        U value = r[37];
        r[8] = rounded(fp(r[2]) * fp(r[1]));
        r[12] = value;
    }
    /* 497 */ r[4] = 0x80u;
    /* 498 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0x49a;
    bank_call(v, 0xc092c);
    r[23]++;
    /* 49b */ r[4] = v->dm[0x1686];
    /* 49c */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0x49e;
    bank_call(v, 0xc09ab);
    r[23]++;
    /* 49f */ r[4] = v->dm[0x154c];
    /* 4a0 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0x4a2;
    bank_call(v, 0xb22fb);
    r[23]++;
    /* 4a3 */ v->dm[0x155b] = r[0];
    goto Lb9;
}
