/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void hall_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_213, count_25a, count_476, count_516;
    bank_start(v, IN, OUT, 16);
    /* 009 */ r[23] += 0xffffffe0u;
    /* 00a */ {
        U value = r[34];
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[35];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00e */ {
        U value = r[16];
        r[2] = value;
    }
    /* 00f */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 010 */ {
        U value = r[17];
        r[2] = value;
    }
    /* 011 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 012 */ {
        U value = r[18];
        r[2] = value;
    }
    /* 013 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 014 */ {
        U value = r[19];
        r[2] = value;
    }
    /* 015 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 016 */ {
        U value = r[21];
        r[2] = value;
    }
    /* 017 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 018 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 019 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 01a */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 01b */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 01c */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 01d */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 01e */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 01f */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 020 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 021 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 022 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 023 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[26];
    }
    /* 024 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[25];
    }
    /* 025 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[24];
    }
    /* 026 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[43];
    }
    /* 027 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[42];
    }
    /* 028 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[41];
    }
    /* 029 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[40];
    }
    /* 02a */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 02b */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 02c */ r[0] = 0x3f7fbe77u;
    /* 02d */ r[11] = v->dm[0x5e3];
    /* 02e */ r[1] = v->dm[0x761];
    /* 02f */ {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        *p = r[4];
        r[11] = rounded(fp(r[11]) * fp(r[0]));
    }
    /* 030 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[11];
        r[13] = rounded(fp(r[1]) * fp(r[0]));
    }
    /* 031 */ r[2] = 0x3ba3d700u;
    /* 032 */ r[1] = v->dm[0x5c8];
    /* 033 */ r[11] = v->dm[0x796];
    /* 034 */ {
        U value = r[8];
        r[9] = rounded(fp(r[11]) * fp(r[2]));
        r[20] = value;
    }
    /* 035 */ r[15] = rounded(fp(r[1]) * fp(r[0]));
    /* 036 */ r[7] = 0x3f7eb852u;
    /* 037 */ r[1] = v->dm[0x7ad];
    /* 038 */ r[11] = v->dm[0x5dd];
    /* 039 */ r[10] = rounded(fp(r[11]) * fp(r[2]));
    /* 03a */ r[6] = rounded(fp(r[1]) * fp(r[7]));
    /* 03b */ r[4] = 0x3a831200u;
    /* 03c */ r[1] = v->dm[0x7a1];
    /* 03d */ r[11] = v->dm[0x5c7];
    /* 03e */ r[5] = rounded(fp(r[1]) * fp(r[7]));
    /* 03f */ r[11] = rounded(fp(r[11]) * fp(r[4]));
    /* 040 */ r[1] = v->dm[0x7a2];
    /* 041 */ {
        U sum = rounded(fp(r[11]) + fp(r[13]));
        r[13] = rounded(fp(r[1]) * fp(r[7]));
        r[11] = flags(v, sum);
    }
    /* 042 */ r[1] = v->dm[0x5c9];
    /* 043 */ v->dm[0x761] = r[11];
    /* 044 */ r[11] = rounded(fp(r[1]) * fp(r[4]));
    /* 045 */ r[1] = v->dm[0x5dc];
    /* 046 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[15] = rounded(fp(r[1]) * fp(r[7]));
        r[11] = flags(v, sum);
    }
    /* 047 */ r[1] = v->dm[0x795];
    /* 048 */ {
        U sum = rounded(fp(r[10]) + fp(r[15]));
        r[1] = rounded(fp(r[1]) * fp(r[7]));
        r[15] = flags(v, sum);
    }
    /* 049 */ r[1] = flags(v, rounded(fp(r[9]) + fp(r[1])));
    /* 04a */ v->dm[0x795] = r[1];
    /* 04b */ r[1] = v->dm[0x7ae];
    /* 04c */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 04d */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[6])));
    /* 04e */ v->dm[0x7ad] = r[1];
    /* 04f */ r[1] = v->dm[0x7af];
    /* 050 */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 051 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[5])));
    /* 052 */ v->dm[0x7a1] = r[1];
    /* 053 */ r[1] = v->dm[0x7b0];
    /* 054 */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 055 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[13])));
    /* 056 */ v->dm[0x7a2] = r[1];
    /* 057 */ r[14] = v->dm[0x7a3];
    /* 058 */ r[1] = v->dm[0x7b1];
    /* 059 */ r[3] = rounded(fp(r[14]) * fp(r[7]));
    /* 05a */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 05b */ r[14] = v->dm[0x7a4];
    /* 05c */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[3])));
    /* 05d */ r[14] = rounded(fp(r[14]) * fp(r[7]));
    /* 05e */ v->dm[0x7a3] = r[1];
    /* 05f */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 060 */ r[1] = v->dm[0x7b2];
    /* 061 */ v->dm[0x5dc] = r[15];
    /* 062 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[1]) * fp(r[2]));
        r[15] = *p;
    }
    /* 063 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
        r[15] = *p;
    }
    /* 064 */ v->dm[0x7a4] = r[1];
    /* 065 */ r[1] = v->dm[0x7b3];
    /* 066 */ v->dm[0x5c8] = r[11];
    /* 067 */ r[11] = rounded(fp(r[1]) * fp(r[2]));
    /* 068 */ r[14] = v->dm[0x7a5];
    /* 069 */ r[2] = v->dm[0x5e2];
    /* 06a */ r[14] = rounded(fp(r[14]) * fp(r[7]));
    /* 06b */ {
        U sum = rounded(fp(r[11]) + fp(r[14]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 06c */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 06d */ s[0] = r[80] = 0x3f7fbe77u;
    /* 06e */ s[4] = r[84] = 0x3a831200u;
    /* 06f */ r[19] = 0xe0572u;
    /* 070 */ r[21] = 0xe0582u;
    /* 071 */ v->dm[0x7a5] = r[1];
    /* 072 */ v->dm[0x5e3] = r[2];
    /* 073 */ v->simd = 1;
    /* 074 */
    /* 075 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 076 */ {
        U value = r[19];
        r[15] = rounded(fp(r[2]) * fp(r[0]));
        s[15] = rounded(fp(s[2]) * fp(s[0]));
        r[18] = value;
    }
    /* 077 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = *p;
        s[2] = *q;
    }
    /* 078 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[11] = rounded(fp(r[2]) * fp(r[4]));
        s[11] = rounded(fp(s[2]) * fp(s[4]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 079 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[11] = rounded(fp(r[2]) * fp(r[4]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[11] = rounded(fp(s[2]) * fp(s[4]));
            s[1] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 07a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[10] = rounded(fp(r[2]) * fp(r[4]));
        s[10] = rounded(fp(s[2]) * fp(s[4]));
    }
    /* 07b */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 07c */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[0]));
        s[15] = rounded(fp(s[2]) * fp(s[0]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 07d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[11] = rounded(fp(r[2]) * fp(r[4]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[11] = rounded(fp(s[2]) * fp(s[4]));
            s[1] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 07e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[14] = rounded(fp(r[2]) * fp(r[4]));
        s[14] = rounded(fp(s[2]) * fp(s[4]));
    }
    /* 07f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 080 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[0]));
        s[15] = rounded(fp(s[2]) * fp(s[0]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 081 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[10]) + fp(r[15]));
            r[13] = rounded(fp(r[2]) * fp(r[4]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) + fp(s[15]));
            s[13] = rounded(fp(s[2]) * fp(s[4]));
            s[1] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 082 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[10] = rounded(fp(r[2]) * fp(r[4]));
        s[10] = rounded(fp(s[2]) * fp(s[4]));
    }
    /* 083 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 084 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[0]));
        s[15] = rounded(fp(s[2]) * fp(s[0]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 085 */ {
        U value = r[19];
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[4] = rounded(fp(r[2]) * fp(r[4]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[4] = rounded(fp(s[2]) * fp(s[4]));
            s[1] = flags(v, sum);
        }
        r[28] = value;
    }
    /* 086 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
    }
    /* 087 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 088 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    s[2] = rounded(fp(s[2]) * fp(s[0]));
    /* 089 */ r[2] = flags(v, rounded(fp(r[14]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[14]) + fp(s[2])));
    /* 08a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 08b */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 08c */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    s[2] = rounded(fp(s[2]) * fp(s[0]));
    /* 08d */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[13]) + fp(s[2])));
    /* 08e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 08f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 090 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    s[2] = rounded(fp(s[2]) * fp(s[0]));
    /* 091 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[10]) + fp(s[2])));
    /* 092 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 093 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 094 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    s[2] = rounded(fp(s[2]) * fp(s[0]));
    /* 095 */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[4]) + fp(s[2])));
    /* 096 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 097 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 098 */ v->simd = 0;
    /* 099 */
    /* 09a */ r[2] = v->dm[0x5eb];
    /* 09b */ r[1] = 0x41c64e6du;
    /* 09c */ r[2] = r[2] * r[1];
    /* 09d */ r[1] = 0x3039u;
    /* 09e */ r[2] = flags(v, r[2] + r[1]);
    /* 09f */ v->dm[0x5eb] = r[2];
    /* 0a0 */ r[2] = r[2] >> 16;
    /* 0a1 */ r[1] = 0x7fffu;
    /* 0a2 */ r[2] = flags(v, r[2] & r[1]);
    /* 0a3 */ v->dm[0x55d] = r[2];
    /* 0a4 */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 0a5 */ r[1] = 0xfffffff1u;
    /* 0a6 */ r[15] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 0a7 */ r[4] = v->dm[0x79c];
    /* 0a8 */ r[2] = v->dm[0x798];
    /* 0a9 */ r[11] = 0x3f000000u;
    /* 0aa */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[11] = rounded(fp(r[2]) * fp(r[4]));
        r[7] = flags(v, sum);
    }
    /* 0ab */ r[15] = v->dm[0x79d];
    /* 0ac */ r[1] = v->dm[0x799];
    /* 0ad */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[11] = rounded(fp(r[1]) * fp(r[7]));
        r[15] = flags(v, sum);
    }
    /* 0ae */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[0] = rounded(fp(r[1]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 0af */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 0b0 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 0b1 */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    /* 0b2 */ v->dm[0x56a] = r[1];
    /* 0b3 */ v->dm[0x79c] = r[2];
    /* 0b4 */ v->dm[0x569] = r[2];
    /* 0b5 */ v->dm[0x79d] = r[15];
    /* 0b6 */ v->dm[0x568] = r[15];
    /* 0b7 */ r[2] = v->dm[0x79a];
    /* 0b8 */ r[1] = flags(v, r[12]);
    /* 0b9 */ take = v->z;
    r[2] = rounded(fp(r[15]) * fp(r[2]));
    v->dm[0x55e] = r[2];
    if (take)
        goto L56a;
    /* 0bc */ {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, r[12] - 1);
        r[2] = *p;
    }
    /* 0bd */ {
        U value = r[37];
        r[2] = flags(v, r[2] + 1);
        r[40] = value;
    }
    /* 0be */ r[2] = flags(v, r[2] - r[8]);
    /* 0bf */ {
        U value = r[2];
        r[36] = value;
    }
    /* 0c0 */ r[1] = 0x2u;
    /* 0c1 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 0c2 */ r[20] += r[36];
    r[2] = flags(v, r[2] + r[1]);
    /* 0c3 */ r[2] = flags(v, r[2] - r[8]);
    /* 0c4 */ {
        U value = r[2];
        r[2] = flags(v, r[1] - r[2]);
        r[35] = value;
    }
    /* 0c5 */ {
        U value = r[2];
        r[34] = value;
    }
    /* 0c6 */ {
        U value = r[39];
        r[2] = value;
    }
    /* 0c7 */ r[2] = shift_word(r[0], (int32_t)r[2]);
    /* 0c8 */ r[2] = flags(v, r[2] + 1);
    /* 0c9 */ r[5] = 0x3f000000u;
    /* 0ca */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
Lcb:;
    /* 0cb */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 0cc */ r[2] = v->dm[0x765];
    /* 0cd */ r[1] = v->dm[0x767];
    /* 0ce */ r[0] = rounded(fp(r[0]) * fp(r[2]));
    /* 0cf */ r[1] = flags(v, r[1] - 1);
    /* 0d0 */ v->dm[0x562] = r[0];
    /* 0d1 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        r[1] = *p;
    }
    /* 0d2 */ take = !v->z;
    {
        U value = r[20];
        r[1] = rounded(fp(r[1]) * fp(r[2]));
        r[31] = value;
    }
    v->dm[0x563] = r[1];
    if (take)
        goto Ld9;
    /* 0d5 */ r[20] = 0x0u;
    /* 0d6 */ v->dm[0x764] = r[20];
    goto Lda;
Ld9:;
/* 0d9 */
Lda:;
    /* 0da */ r[1] = v->dm[0x766];
    /* 0db */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 0dc */ r[11] = 0x3f800000u;
    /* 0dd */ r[1] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 0de */ r[0] = v->dm[0x764];
    /* 0df */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 0e0 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 0e1 */ r[15] = 0x38d1b717u;
    /* 0e2 */ v->z = fp(r[2]) == fp(r[15]);
    v->lt = fp(r[2]) < fp(r[15]);
    /* 0e3 */ v->dm[0x765] = r[2];
    /* 0e4 */ take = v->lt;
    if (take)
        goto L596;
/* 0e5 */
Le6:;
    /* 0e6 */ r[2] = v->dm[0x768];
    /* 0e7 */ r[2] = flags(v, r[2] - 1);
    /* 0e8 */ take = !v->z;
    if (take)
        goto Led;
    /* 0e9 */ r[2] = v->dm[0x769];
    /* 0ea */ r[2] = flags(v, r[2] + 1);
    v->dm[0x769] = r[2];
    goto Lee;
Led:;
/* 0ed */
Lee:;
    /* 0ee */ r[2] = v->dm[0x5d2];
    /* 0ef */ r[1] = v->dm[0x6cf];
    /* 0f0 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 0f1 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 0f2 */ r[1] = v->dm[0x769];
    /* 0f3 */ v->z = (int32_t)r[2] == (int32_t)r[1];
    v->lt = (int32_t)r[2] < (int32_t)r[1];
    /* 0f4 */ take = !v->lt;
    if (take)
        goto Lfc;
    /* 0f5 */ v->dm[0x768] = r[37];
    /* 0f6 */ v->dm[0x769] = r[37];
    /* 0f7 */ r[20] = 0x3f800000u;
    /* 0f8 */ v->dm[0x764] = r[20];
    /* 0f9 */ r[20] = 0x3f7fbe77u;
    v->dm[0x766] = r[20];
    goto Lfd;
Lfc:;
/* 0fc */
Lfd:;
    /* 0fd */ r[2] = v->dm[0x5e0];
    /* 0fe */ r[1] = v->dm[0x5df];
    /* 0ff */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 100 */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 101 */ r[0] = v->dm[0x5de];
    /* 102 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 103 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 104 */ v->z = fp(r[2]) == fp(r[15]);
    v->lt = fp(r[2]) < fp(r[15]);
    /* 105 */ v->dm[0x5df] = r[2];
    /* 106 */ take = v->lt;
    if (take)
        goto L589;
/* 107 */
L108:;
    /* 108 */ r[2] = v->dm[0x763];
    /* 109 */ r[1] = v->dm[0x5cf];
    /* 10a */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 10b */ r[0] = v->dm[0x5d0];
    /* 10c */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 10d */ v->dm[0x5d0] = r[0];
    /* 10e */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 10f */ r[8] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 110 */ r[1] = v->dm[0x562];
    /* 111 */ r[0] = v->dm[0x563];
    /* 112 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 113 */ {
        U sum = rounded(fabsf(fp(r[8])));
        r[0] = rounded(fp(r[1]) * fp(r[5]));
        r[1] = flags(v, sum);
    }
    /* 114 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 115 */ r[2] = v->dm[0xc6a];
    /* 116 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 117 */ v->dm[0x5cf] = r[8];
    /* 118 */ take = !v->lt;
    v->dm[0x54c] = r[2];
    v->dm[0x558] = r[2];
    if (take)
        goto L124;
    /* 11b */ r[2] = v->dm[0x5cf];
    /* 11c */ r[1] = v->dm[0x5d1];
    /* 11d */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 11e */ take = !v->lt;
    if (take)
        goto L124;
    /* 11f */ r[20] = 0x3f800000u;
    /* 120 */ v->dm[0x5d0] = r[20];
    /* 121 */ r[20] = 0x0u;
    v->dm[0x5cf] = r[20];
    goto L125;
L124:;
/* 124 */
L125:;
    /* 125 */ r[2] = v->dm[0x564];
    /* 126 */ v->dm[0x554] = r[2];
    /* 127 */ r[2] = flags(v, r[2] + 1);
    /* 128 */ v->dm[0x564] = r[2];
    /* 129 */ r[1] = v->dm[0x565];
    /* 12a */ r[0] = v->dm[0x5c6];
    /* 12b */ r[1] = flags(v, r[1] + r[0]);
    /* 12c */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 12d */ take = v->lt;
    r[20] = v->dm[0x5cf];
    v->dm[0x5d1] = r[20];
    if (take)
        goto L134;
    /* 130 */ r[20] = v->dm[0x565];
    /* 131 */ v->dm[0x564] = r[20];
    goto L135;
L134:;
/* 134 */
L135:;
    /* 135 */ r[2] = v->dm[0x622];
    /* 136 */ r[1] = v->dm[0x635];
    /* 137 */ r[12] = v->dm[0x558];
    /* 138 */ r[8] = rounded(fp(r[2]) * fp(r[1]));
    /* 139 */ r[4] = v->dm[0x636];
    /* 13a */ r[1] = v->dm[0x634];
    /* 13b */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 13c */ v->dm[0x622] = r[12];
    /* 13d */ r[12] = rounded(fp(r[1]) * fp(r[4]));
    /* 13e */ v->dm[0x634] = r[2];
    /* 13f */ r[2] = v->dm[0x5fe];
    /* 140 */ r[1] = v->dm[0x637];
    /* 141 */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 142 */ r[0] = v->dm[0x610];
    /* 143 */ r[4] = v->dm[0x638];
    /* 144 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 145 */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 146 */ r[0] = rounded(fp(r[0]) * fp(r[4]));
    /* 147 */ v->dm[0x610] = r[2];
    /* 148 */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 149 */ r[20] = v->dm[0x554];
    /* 14a */ r[1] = v->dm[0x639];
    /* 14b */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 14c */ v->dm[0x5fe] = r[2];
    /* 14d */ v->dm[0x55c] = r[1];
    /* 14e */ v->dm[0x558] = r[1];
    /* 14f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 150 */ r[2] = v->dm[0x5cf];
    /* 151 */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 152 */ r[1] = v->dm[0x5c8];
    /* 153 */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 154 */ r[2] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 155 */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 156 */ r[14] = v->dm[0x554];
    /* 157 */ r[0] = flags(v, rounded((float)(int32_t)r[1]));
    /* 158 */ r[13] = flags(v, r[14] - r[1]);
    /* 159 */ v->dm[0x556] = r[1];
    /* 15a */ r[0] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 15b */ r[1] = 0x3fc00000u;
    /* 15c */ v->dm[0x760] = r[2];
    /* 15d */ r[15] = rounded(fp(r[0]) * fp(r[1]));
    /* 15e */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[2] = rounded(fp(r[0]) * fp(r[5]));
        r[1] = flags(v, sum);
    }
    /* 15f */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 160 */ r[4] = 0x40000000u;
    /* 161 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 162 */ r[12] = rounded(fp(r[0]) * fp(r[0]));
    /* 163 */ r[8] = rounded(fp(r[0]) * fp(r[4]));
    /* 164 */ v->dm[0x54f] = r[2];
    /* 165 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 166 */ v->dm[0x54e] = r[2];
    /* 167 */ r[2] = 0xfffffffeu;
    /* 168 */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 169 */ v->dm[0x555] = r[0];
    /* 16a */ r[2] = flags(v, r[13] + r[2]);
    /* 16b */ r[0] = v->dm[0x565];
    /* 16c */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 16d */ v->dm[0x553] = r[2];
    /* 16e */ take = !v->lt;
    r[2] = rounded(fp(r[1]) * fp(r[5]));
    v->dm[0x54d] = r[2];
    if (take)
        goto L176;
    /* 171 */ r[2] = v->dm[0x553];
    /* 172 */ r[1] = v->dm[0x5c6];
    /* 173 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x553] = r[2];
    goto L177;
L176:;
/* 176 */
L177:;
    /* 177 */ r[1] = v->dm[0x54d];
    /* 178 */ r[20] = v->dm[0x553];
    /* 179 */ r[2] = v->dm[0x565];
    /* 17a */ r[8] = v->dm[0x5c6];
    /* 17b */ {
        U value = r[20];
        r[4] = flags(v, r[2] + r[8]);
        r[2] = value;
    }
    /* 17c */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[12] = *p;
    }
    /* 17d */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 17e */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 17f */ take = v->lt;
    v->dm[0x558] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L186;
    /* 182 */ r[20] = v->dm[0x565];
    /* 183 */ v->dm[0x553] = r[20];
    goto L187;
L186:;
/* 186 */
L187:;
    /* 187 */ r[20] = v->dm[0x553];
    /* 188 */ r[2] = v->dm[0x54e];
    /* 189 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 18a */ {
        U value = r[20];
        r[12] = rounded(fp(r[12]) * fp(r[2]));
        r[2] = value;
    }
    /* 18b */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 18c */ r[2] = flags(v, r[2] + 1);
    /* 18d */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 18e */ take = v->lt;
    v->dm[0x558] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L195;
    /* 191 */ r[20] = v->dm[0x565];
    /* 192 */ v->dm[0x553] = r[20];
    goto L196;
L195:;
/* 195 */
L196:;
    /* 196 */ r[2] = v->dm[0x5d9];
    /* 197 */ r[2] = flags(v, r[14] - r[2]);
    /* 198 */ r[20] = v->dm[0x553];
    /* 199 */ r[1] = v->dm[0x54f];
    /* 19a */ r[12] = v->dm[0x558];
    /* 19b */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[4] = *p;
    }
    /* 19c */ r[1] = rounded(fp(r[4]) * fp(r[1]));
    /* 19d */ r[1] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 19e */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 19f */ take = !v->lt;
    v->dm[0x558] = r[1];
    v->dm[0x554] = r[2];
    if (take)
        goto L1a5;
    /* 1a2 */ r[2] = flags(v, r[2] + r[8]);
    v->dm[0x554] = r[2];
    goto L1a6;
L1a5:;
/* 1a5 */
L1a6:;
    /* 1a6 */ r[2] = v->dm[0x566];
    /* 1a7 */ v->dm[0x552] = r[2];
    /* 1a8 */ r[2] = flags(v, r[2] + 1);
    /* 1a9 */ r[1] = v->dm[0x5e3];
    /* 1aa */ r[0] = v->dm[0x558];
    /* 1ab */ r[12] = v->dm[0x5e5];
    /* 1ac */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 1ad */ r[1] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 1ae */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 1af */ r[1] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 1b0 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 1b1 */ v->dm[0x54c] = r[0];
    /* 1b2 */ v->dm[0x558] = r[0];
    /* 1b3 */ r[0] = v->dm[0x567];
    /* 1b4 */ r[12] = 0xa000u;
    /* 1b5 */ r[0] = flags(v, r[0] + r[12]);
    /* 1b6 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 1b7 */ take = v->lt;
    v->dm[0x566] = r[2];
    v->dm[0x5e5] = r[1];
    if (take)
        goto L1be;
    /* 1ba */ r[20] = v->dm[0x567];
    /* 1bb */ v->dm[0x566] = r[20];
    goto L1bf;
L1be:;
/* 1be */
L1bf:;
    /* 1bf */ r[2] = v->dm[0x552];
    /* 1c0 */ r[1] = v->dm[0x567];
    /* 1c1 */ r[2] = flags(v, r[2] - r[1]);
    /* 1c2 */ v->dm[0x5cb] = r[2];
    /* 1c3 */ r[2] = v->dm[0x5da];
    /* 1c4 */ r[2] = flags(v, r[2]);
    /* 1c5 */ take = (v->lt || v->z);
    r[18] = 0x0u;
    v->dm[0x686] = r[18];
    if (take)
        goto L1ed;
    /* 1c8 */ r[20] = 0xe0680u;
    /* 1c9 */ r[21] = 0xe056cu;
    /* 1ca */ r[19] = 0xe05b2u;
    /* 1cb */ {
        U value = r[37];
        r[2] = value;
    }
L1cc:;
    /* 1cc */ r[1] = v->dm[0x5d3];
    /* 1cd */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[0] = rounded(fp(r[1]) * fp(r[5]));
        r[1] = *p;
    }
    /* 1ce */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 1cf */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 1d0 */ r[0] = v->dm[0x5cb];
    /* 1d1 */ r[1] = flags(v, r[0] - r[1]);
    /* 1d2 */ r[1] = flags(v, r[1]);
    /* 1d3 */ v->dm[0x5ca] = r[1];
    /* 1d4 */ take = !v->lt;
    if (take)
        goto L1d9;
    /* 1d5 */ r[17] = v->dm[0x5ca];
    /* 1d6 */ r[17] += 0xa000u;
    v->dm[0x5ca] = r[17];
    goto L1da;
L1d9:;
/* 1d9 */
L1da:;
    /* 1da */ r[17] = v->dm[0x567];
    /* 1db */ r[36] = v->dm[0x5ca];
    /* 1dc */ r[1] = v->dm[0x558];
    /* 1dd */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[2] = flags(v, r[2] + 1);
        r[0] = *p;
    }
    /* 1de */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[1]) * fp(r[0]));
        r[12] = *p;
    }
    /* 1df */ r[36] = v->dm[0x5cb];
    /* 1e0 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 1e1 */ r[0] = rounded(fp(r[12]) * fp(r[0]));
    /* 1e2 */ v->dm[0x55c] = r[12];
    /* 1e3 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 1e4 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 1e5 */ r[1] = v->dm[0x5da];
    /* 1e6 */ v->z = (int32_t)r[2] == (int32_t)r[1];
    v->lt = (int32_t)r[2] < (int32_t)r[1];
    /* 1e7 */ r[28] = v->dm[0x55c];
    /* 1e8 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[28];
        r[20] += r[38];
    }
    /* 1e9 */ v->dm[0x558] = r[28];
    /* 1ea */ take = v->lt;
    r[36] = v->dm[0x5ca];
    v->dm[0x5cb] = r[36];
    if (take)
        goto L1cc;
L1ed:;
    /* 1ed */ v->dm[0x55a] = r[18];
    /* 1ee */ v->dm[0x55b] = r[18];
    /* 1ef */ v->dm[0x6be] = r[18];
    /* 1f0 */ r[2] = v->dm[0x5da];
    /* 1f1 */ r[2] = flags(v, r[2] - 1);
    /* 1f2 */ r[1] = v->dm[0x5df];
    /* 1f3 */ r[0] = 0x4f516au;
    /* 1f4 */ r[21] = 0xe0680u;
    /* 1f5 */ {
        U value = r[2];
        r[36] = value;
    }
    /* 1f6 */ r[20] = v->dm[0x56b];
    /* 1f7 */ r[2] = v->dm[0x765];
    /* 1f8 */ {
        U addr = r[21] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 1f9 */ v->dm[0x558] = r[12];
    /* 1fa */ v->dm[0x686] = r[12];
    /* 1fb */ {
        U value = r[20];
        r[12] = rounded(fp(r[12]) * fp(r[2]));
        r[2] = value;
    }
    /* 1fc */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 1fd */ r[2] = flags(v, r[2] + 1);
    /* 1fe */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
        v->z = r[2] == r[0];
        v->lt = r[2] < r[0];
    }
    /* 1ff */ v->dm[0x56b] = r[2];
    /* 200 */ take = v->lt;
    if (take)
        goto L205;
    /* 201 */ r[20] = 0x4e18eau;
    /* 202 */ v->dm[0x56b] = r[20];
    goto L206;
L205:;
/* 205 */
L206:;
    /* 206 */ r[2] = v->dm[0x5d4];
    /* 207 */ r[4] = 0x40000000u;
    /* 208 */ r[13] = rounded(fp(r[2]) * fp(r[4]));
    /* 209 */ r[14] = v->dm[0x68a];
    /* 20a */ r[15] = v->dm[0x56b];
    /* 20b */ r[8] = v->dm[0x765];
    /* 20c */ r[12] = v->dm[0x69c];
    /* 20d */ r[19] = 0xe068au;
    /* 20e */ r[21] = 0xe0694u;
    /* 20f */ r[0] = 0x40000000u;
    /* 210 */ r[1] = 0x4e18eau;
    /* 211 */ r[20] = 0xe06a6u;
    /* 212 */ r[4] = v->dm[0x5df];
    /* 213 */ count_213 = 8;
L214:;
    /* 214 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[2] = *p;
    }
    /* 215 */ r[2] = rounded(fp(r[2]) * fp(r[13]));
    /* 216 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[21] += r[38];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    }
    /* 217 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[14])));
    /* 218 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 219 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 21a */ v->dm[0x55f] = r[2];
    /* 21b */ r[2] = flags(v, r[15] - r[2]);
    /* 21c */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 21d */ v->dm[0x560] = r[2];
    /* 21e */ take = !v->lt;
    if (take)
        goto L223;
    /* 21f */ r[17] = v->dm[0x560];
    /* 220 */ r[17] += 0x13880u;
    v->dm[0x560] = r[17];
    goto L224;
L223:;
/* 223 */
L224:;
    /* 224 */ r[17] = v->dm[0x560];
    /* 225 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[2] = *p;
    }
    /* 226 */ v->dm[0x560] = r[17];
    /* 227 */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 228 */ r[2] = rounded(fp(r[2]) * fp(r[8]));
    /* 229 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
    }
    if (--count_213)
        goto L214;
    /* 22a */ r[2] = v->dm[0x55e];
    /* 22b */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 22c */ r[1] = v->dm[0x762];
    /* 22d */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 22e */ r[0] = v->dm[0x5cc];
    /* 22f */ r[12] = v->dm[0x5cd];
    /* 230 */ r[8] = rounded(fp(r[2]) * fp(r[0]));
    /* 231 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 232 */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 233 */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 234 */ r[0] = flags(v, r[2] & 0x7fffffffu);
    /* 235 */ v->z = fp(r[0]) == fp(r[1]);
    v->lt = fp(r[0]) < fp(r[1]);
    /* 236 */ take = !v->lt;
    v->dm[0x5cd] = r[12];
    v->dm[0x5cc] = r[2];
    if (take)
        goto L240;
    /* 239 */ r[1] = v->dm[0x5ce];
    /* 23a */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 23b */ take = !v->lt;
    if (take)
        goto L240;
    /* 23c */ r[20] = 0x3f800000u;
    /* 23d */ v->dm[0x5cc] = r[18];
    v->dm[0x5cd] = r[20];
    goto L241;
L240:;
/* 240 */
L241:;
    /* 241 */ r[20] = v->dm[0x5cc];
    /* 242 */ v->dm[0x5ce] = r[20];
    /* 243 */ r[20] = 0xe05b6u;
    /* 244 */ {
        U value = r[20];
        r[28] = value;
    }
    /* 245 */ r[20] = 0xe06d0u;
    /* 246 */ {
        U value = r[20];
        r[29] = value;
    }
    /* 247 */ r[20] = 0xe06c0u;
    /* 248 */ {
        U value = r[20];
        r[30] = value;
    }
    /* 249 */ r[20] = 0xe064au;
    /* 24a */ {
        U value = r[20];
        r[26] = value;
    }
    /* 24b */ r[21] = 0xe05b6u;
    /* 24c */ r[19] = 0xe0592u;
    /* 24d */ r[20] = 0xe063au;
    /* 24e */ r[17] = 0xe0612u;
    /* 24f */ {
        U value = r[21];
        r[44] = value;
    }
    /* 250 */ {
        U value = r[19];
        r[24] = value;
    }
    /* 251 */ {
        U value = r[20];
        r[25] = value;
    }
    /* 252 */ {
        U value = r[37];
        r[36] = value;
    }
    /* 253 */ {
        U value = r[37];
        r[2] = value;
    }
    /* 254 */ r[16] = 0xe0600u;
    /* 255 */ r[18] = 0xe0624u;
    /* 256 */ {
        U value = r[17];
        r[27] = value;
    }
    /* 257 */ r[21] = 0xe066au;
    /* 258 */ r[19] = 0xe05eeu;
    /* 259 */ r[20] = 0xe065au;
    /* 25a */ count_25a = 12;
L25b:;
    /* 25b */ {
        U value = r[24];
        r[17] = value;
    }
    /* 25c */ {
        U value = r[36];
        r[13] = value;
    }
    /* 25d */ r[1] = r[13] >> 1;
    /* 25e */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[0] = *p;
    }
    /* 25f */ {
        U value = r[17];
        r[24] = value;
    }
    /* 260 */ {
        U value = r[27];
        r[17] = value;
    }
    /* 261 */ {
        U value = r[1];
        r[36] = value;
    }
    /* 262 */ r[6] = v->dm[0x635];
    /* 263 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[3] = *p;
    }
    /* 264 */ {
        U value = r[29];
        r[17] = value;
    }
    /* 265 */ r[7] = v->dm[0x636];
    /* 266 */ r[4] = v->dm[0x637];
    /* 267 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[12] = *p;
    }
    /* 268 */ r[17] = 0xe06a6u;
    /* 269 */ r[10] = v->dm[0x639];
    /* 26a */ r[14] = v->dm[0x67a];
    /* 26b */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 26c */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        r[8] = rounded(fp(r[0]) * fp(r[1]));
        r[1] = *p;
    }
    /* 26d */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[8] = rounded(fp(r[3]) * fp(r[6]));
            r[12] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 26e */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[37];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[8] = rounded(fp(r[1]) * fp(r[7]));
            r[15] = flags(v, sum);
        }
        r[1] = *p;
    }
    /* 26f */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[16] += r[38];
        {
            U sum = rounded(fp(r[8]) + fp(r[15]));
            r[15] = rounded(fp(r[0]) * fp(r[4]));
            r[8] = flags(v, sum);
        }
    }
    /* 270 */ r[4] = v->dm[0x638];
    /* 271 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        {
            U sum = rounded(fp(r[8]) - fp(r[15]));
            r[4] = rounded(fp(r[1]) * fp(r[4]));
            r[8] = flags(v, sum);
        }
        r[1] = *p;
    }
    /* 272 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[3];
        r[18] += r[38];
        r[0] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    }
    /* 273 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[19] += r[38];
        r[15] = rounded(fp(r[0]) * fp(r[10]));
    }
    /* 274 */ {
        U value = r[19];
        r[8] = rounded(fp(r[1]) * fp(r[14]));
        r[41] = value;
    }
    /* 275 */ {
        U value = r[25];
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[15])));
        r[19] = value;
    }
    /* 276 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[0] = *p;
    }
    /* 277 */ r[9] = v->dm[0x5ec];
    /* 278 */ r[4] = v->dm[0x5cb];
    /* 279 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[21] += r[38];
        r[10] = flags(v, r[4] - r[9]);
    }
    /* 27a */ r[1] = v->dm[0x67b];
    /* 27b */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[9] = rounded(fp(r[0]) * fp(r[1]));
        r[1] = *p;
    }
    /* 27c */ {
        U value = r[26];
        r[8] = flags(v, rounded(fp(r[9]) + fp(r[8])));
        r[19] = value;
    }
    /* 27d */ {
        U value = r[18];
        r[43] = value;
    }
    /* 27e */ {
        U value = r[26];
        r[18] = value;
    }
    /* 27f */ r[4] = v->dm[0x67c];
    /* 280 */ {
        U value = r[27];
        r[14] = rounded(fp(r[1]) * fp(r[4]));
        r[17] = value;
    }
    /* 281 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[0] = *p;
    }
    /* 282 */ r[4] = v->dm[0x67d];
    /* 283 */ {
        U value = r[25];
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[19] = value;
    }
    /* 284 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[18] += r[38];
        r[1] = flags(v, rounded(fp(r[8]) - fp(r[14])));
    }
    /* 285 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[17] += r[38];
        r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    }
    /* 286 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[19] += r[38];
        r[0] = flags(v, r[10] - r[2]);
    }
    /* 287 */ r[12] = v->dm[0x67e];
    /* 288 */ {
        U value = r[16];
        r[0] = flags(v, r[0]);
        r[42] = value;
    }
    /* 289 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[15];
        r[20] += r[38];
        r[1] = rounded(fp(r[1]) * fp(r[12]));
    }
    /* 28a */ {
        U value = r[19];
        r[25] = value;
    }
    /* 28b */ v->dm[0x5ca] = r[0];
    /* 28c */ take = !v->lt;
    v->dm[0x55c] = r[1];
    v->dm[0x558] = r[1];
    if (take)
        goto L293;
    /* 28f */ r[19] = v->dm[0x5ca];
    /* 290 */ r[19] += 0xa000u;
    v->dm[0x5ca] = r[19];
    goto L294;
L293:;
/* 293 */
L294:;
    /* 294 */ r[19] = v->dm[0x567];
    /* 295 */ r[36] = v->dm[0x5ca];
    /* 296 */ r[1] = v->dm[0x76a];
    /* 297 */ r[0] = v->dm[0x558];
    /* 298 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[0]) * fp(r[1]));
        r[12] = *p;
    }
    /* 299 */ r[36] = v->dm[0x5cb];
    /* 29a */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 29b */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 29c */ v->dm[0x55c] = r[12];
    /* 29d */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 29e */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 29f */ r[19] = v->dm[0x554];
    /* 2a0 */ r[1] = v->dm[0x55c];
    /* 2a1 */ r[0] = v->dm[0x765];
    /* 2a2 */ r[36] = v->dm[0x5ca];
    /* 2a3 */ v->dm[0x558] = r[1];
    /* 2a4 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 2a5 */ v->dm[0x5cb] = r[36];
    /* 2a6 */ {
        U addr = r[19] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 2a7 */ {
        U value = r[30];
        r[19] = value;
    }
    /* 2a8 */ r[1] = v->dm[0x5d2];
    /* 2a9 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[0] = *p;
    }
    /* 2aa */ {
        U value = r[19];
        r[1] = rounded(fp(r[0]) * fp(r[1]));
        r[30] = value;
    }
    /* 2ab */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 2ac */ r[0] = v->dm[0x554];
    /* 2ad */ r[1] = flags(v, r[0] - r[1]);
    /* 2ae */ r[0] = v->dm[0x565];
    /* 2af */ v->z = r[1] == r[0];
    v->lt = r[1] < r[0];
    /* 2b0 */ v->dm[0x553] = r[1];
    /* 2b1 */ take = !v->lt;
    if (take)
        goto L2b6;
    /* 2b2 */ r[0] = v->dm[0x5c6];
    /* 2b3 */ r[1] = flags(v, r[1] + r[0]);
    v->dm[0x553] = r[1];
    goto L2b7;
L2b6:;
/* 2b6 */
L2b7:;
    /* 2b7 */ r[19] = v->dm[0x553];
    /* 2b8 */ {
        U value = r[44];
        r[1] = flags(v, r[13] + 1);
        r[16] = value;
    }
    /* 2b9 */ {
        U value = r[1];
        r[36] = value;
    }
    /* 2ba */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[1] = *p;
    }
    /* 2bb */ v->dm[0x554] = r[19];
    /* 2bc */ {
        U value = r[29];
        r[19] = value;
    }
    /* 2bd */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[16] += r[38];
    }
    /* 2be */ r[0] = 0x2u;
    /* 2bf */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[19] += r[38];
        r[2] = flags(v, r[0] + r[2]);
    }
    /* 2c0 */ {
        U value = r[18];
        r[26] = value;
    }
    /* 2c1 */ {
        U value = r[16];
        r[44] = value;
    }
    /* 2c2 */ {
        U value = r[19];
        r[29] = value;
    }
    /* 2c3 */ {
        U value = r[17];
        r[27] = value;
    }
    /* 2c4 */ {
        U value = r[43];
        r[18] = value;
    }
    /* 2c5 */ {
        U value = r[42];
        r[16] = value;
    }
    /* 2c6 */ {
        U value = r[41];
        r[19] = value;
    }
    if (--count_25a)
        goto L25b;
    /* 2c7 */ r[2] = v->dm[0x59e];
    /* 2c8 */ r[1] = v->dm[0x6ac];
    /* 2c9 */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 2ca */ r[8] = rounded(fp(r[1]) * fp(r[2]));
    /* 2cb */ r[12] = v->dm[0x6dc];
    /* 2cc */ r[2] = v->dm[0x61e];
    /* 2cd */ r[4] = v->dm[0x635];
    /* 2ce */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[2]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 2cf */ r[1] = v->dm[0x630];
    /* 2d0 */ r[4] = v->dm[0x636];
    /* 2d1 */ v->dm[0x61e] = r[8];
    /* 2d2 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 2d3 */ v->dm[0x630] = r[2];
    /* 2d4 */ r[2] = v->dm[0x5fa];
    /* 2d5 */ r[1] = v->dm[0x637];
    /* 2d6 */ r[0] = rounded(fp(r[2]) * fp(r[1]));
    /* 2d7 */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 2d8 */ r[4] = v->dm[0x638];
    /* 2d9 */ r[1] = v->dm[0x60c];
    /* 2da */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 2db */ r[1] = rounded(fp(r[1]) * fp(r[4]));
    /* 2dc */ v->dm[0x60c] = r[2];
    /* 2dd */ r[2] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 2de */ r[1] = v->dm[0x639];
    /* 2df */ r[20] = v->dm[0x554];
    /* 2e0 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 2e1 */ v->dm[0x5fa] = r[2];
    /* 2e2 */ r[2] = v->dm[0x765];
    /* 2e3 */ v->dm[0x55c] = r[1];
    /* 2e4 */ v->dm[0x558] = r[1];
    /* 2e5 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 2e6 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 2e7 */ r[2] = v->dm[0x5cc];
    /* 2e8 */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 2e9 */ r[1] = v->dm[0x761];
    /* 2ea */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 2eb */ r[8] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 2ec */ r[0] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 2ed */ r[4] = v->dm[0x5d2];
    /* 2ee */ r[2] = v->dm[0x6cc];
    /* 2ef */ r[12] = flags(v, rounded((float)(int32_t)r[0]));
    /* 2f0 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 2f1 */ v->dm[0x760] = r[8];
    /* 2f2 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 2f3 */ r[8] = v->dm[0x554];
    /* 2f4 */ r[12] = 0x3fc00000u;
    /* 2f5 */ r[2] = flags(v, r[8] - r[2]);
    /* 2f6 */ r[4] = rounded(fp(r[1]) * fp(r[5]));
    /* 2f7 */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 2f8 */ r[7] = 0x40000000u;
    /* 2f9 */ r[14] = flags(v, r[2] - r[0]);
    /* 2fa */ v->dm[0x556] = r[0];
    /* 2fb */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[0] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 2fc */ r[15] = rounded(fp(r[1]) * fp(r[1]));
    /* 2fd */ r[8] = rounded(fp(r[1]) * fp(r[7]));
    /* 2fe */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 2ff */ v->dm[0x555] = r[1];
    /* 300 */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 301 */ r[1] = flags(v, rounded(fp(r[15]) - fp(r[1])));
    /* 302 */ r[0] = v->dm[0x565];
    /* 303 */ v->z = r[14] == r[0];
    v->lt = r[14] < r[0];
    /* 304 */ v->dm[0x54f] = r[2];
    /* 305 */ r[2] = rounded(fp(r[1]) * fp(r[5]));
    /* 306 */ v->dm[0x553] = r[14];
    /* 307 */ take = !v->lt;
    v->dm[0x54e] = r[12];
    v->dm[0x54d] = r[2];
    if (take)
        goto L30f;
    /* 30a */ r[2] = v->dm[0x553];
    /* 30b */ r[1] = v->dm[0x5c6];
    /* 30c */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x553] = r[2];
    goto L310;
L30f:;
/* 30f */
L310:;
    /* 310 */ r[1] = v->dm[0x54d];
    /* 311 */ r[20] = v->dm[0x553];
    /* 312 */ r[2] = v->dm[0x565];
    /* 313 */ r[8] = v->dm[0x5c6];
    /* 314 */ {
        U value = r[20];
        r[4] = flags(v, r[2] + r[8]);
        r[2] = value;
    }
    /* 315 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[12] = *p;
    }
    /* 316 */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 317 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 318 */ take = v->lt;
    v->dm[0x5c2] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L31e;
    /* 31b */ r[2] = flags(v, r[2] - r[8]);
    v->dm[0x553] = r[2];
    goto L31f;
L31e:;
/* 31e */
L31f:;
    /* 31f */ r[20] = v->dm[0x553];
    /* 320 */ r[2] = v->dm[0x54e];
    /* 321 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 322 */ {
        U value = r[20];
        r[12] = rounded(fp(r[12]) * fp(r[2]));
        r[2] = value;
    }
    /* 323 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 324 */ r[2] = flags(v, r[2] + 1);
    /* 325 */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 326 */ take = v->lt;
    v->dm[0x5c2] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L32c;
    /* 329 */ r[2] = flags(v, r[2] - r[8]);
    v->dm[0x553] = r[2];
    goto L32d;
L32c:;
/* 32c */
L32d:;
    /* 32d */ r[2] = v->dm[0x5c2];
    /* 32e */ r[20] = v->dm[0x553];
    /* 32f */ r[36] = v->dm[0x556];
    /* 330 */ r[1] = v->dm[0x54f];
    /* 331 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[36];
        r[12] = *p;
    }
    /* 332 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 333 */ r[20] += 0xfffffed5u;
    /* 334 */ {
        U value = r[20];
        r[1] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[2] = value;
    }
    /* 335 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 336 */ take = !v->lt;
    v->dm[0x554] = r[20];
    v->dm[0x5c2] = r[1];
    if (take)
        goto L33c;
    /* 339 */ r[2] = flags(v, r[2] + r[8]);
    v->dm[0x554] = r[2];
    goto L33d;
L33c:;
/* 33c */
L33d:;
    /* 33d */ r[2] = v->dm[0x59f];
    /* 33e */ r[1] = v->dm[0x6ac];
    /* 33f */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 340 */ r[8] = rounded(fp(r[1]) * fp(r[2]));
    /* 341 */ r[12] = v->dm[0x6dd];
    /* 342 */ r[2] = v->dm[0x667];
    /* 343 */ r[4] = v->dm[0x67a];
    /* 344 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[2]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 345 */ r[1] = v->dm[0x677];
    /* 346 */ r[4] = v->dm[0x67b];
    /* 347 */ v->dm[0x667] = r[8];
    /* 348 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 349 */ v->dm[0x677] = r[2];
    /* 34a */ r[2] = v->dm[0x647];
    /* 34b */ r[1] = v->dm[0x67c];
    /* 34c */ r[0] = rounded(fp(r[2]) * fp(r[1]));
    /* 34d */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 34e */ r[4] = v->dm[0x67d];
    /* 34f */ r[1] = v->dm[0x657];
    /* 350 */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 351 */ r[1] = rounded(fp(r[1]) * fp(r[4]));
    /* 352 */ v->dm[0x657] = r[2];
    /* 353 */ r[2] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 354 */ r[1] = v->dm[0x67e];
    /* 355 */ r[20] = v->dm[0x554];
    /* 356 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 357 */ v->dm[0x647] = r[2];
    /* 358 */ r[2] = v->dm[0x765];
    /* 359 */ v->dm[0x55c] = r[1];
    /* 35a */ v->dm[0x558] = r[1];
    /* 35b */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 35c */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 35d */ r[2] = v->dm[0x5cd];
    /* 35e */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 35f */ r[1] = v->dm[0x761];
    /* 360 */ {
        U value = r[39];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[1] = value;
    }
    /* 361 */ r[8] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 362 */ r[0] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 363 */ r[4] = v->dm[0x5d2];
    /* 364 */ r[2] = v->dm[0x6cd];
    /* 365 */ r[12] = flags(v, rounded((float)(int32_t)r[0]));
    /* 366 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 367 */ v->dm[0x760] = r[8];
    /* 368 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 369 */ r[8] = v->dm[0x554];
    /* 36a */ r[12] = 0x3fc00000u;
    /* 36b */ r[2] = flags(v, r[8] - r[2]);
    /* 36c */ r[4] = rounded(fp(r[1]) * fp(r[5]));
    /* 36d */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 36e */ r[14] = flags(v, r[2] - r[0]);
    /* 36f */ v->dm[0x556] = r[0];
    /* 370 */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[0] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 371 */ r[15] = rounded(fp(r[1]) * fp(r[1]));
    /* 372 */ r[8] = rounded(fp(r[1]) * fp(r[7]));
    /* 373 */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    /* 374 */ v->dm[0x555] = r[1];
    /* 375 */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 376 */ r[1] = flags(v, rounded(fp(r[15]) - fp(r[1])));
    /* 377 */ r[0] = v->dm[0x565];
    /* 378 */ v->z = r[14] == r[0];
    v->lt = r[14] < r[0];
    /* 379 */ v->dm[0x54f] = r[2];
    /* 37a */ r[2] = rounded(fp(r[1]) * fp(r[5]));
    /* 37b */ v->dm[0x553] = r[14];
    /* 37c */ take = !v->lt;
    v->dm[0x54e] = r[12];
    v->dm[0x54d] = r[2];
    if (take)
        goto L384;
    /* 37f */ r[2] = v->dm[0x553];
    /* 380 */ r[1] = v->dm[0x5c6];
    /* 381 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x553] = r[2];
    goto L385;
L384:;
/* 384 */
L385:;
    /* 385 */ r[1] = v->dm[0x54d];
    /* 386 */ r[20] = v->dm[0x553];
    /* 387 */ r[2] = v->dm[0x565];
    /* 388 */ r[8] = v->dm[0x5c6];
    /* 389 */ {
        U value = r[20];
        r[4] = flags(v, r[2] + r[8]);
        r[2] = value;
    }
    /* 38a */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[12] = *p;
    }
    /* 38b */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 38c */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 38d */ take = v->lt;
    v->dm[0x5c3] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L393;
    /* 390 */ r[2] = flags(v, r[2] - r[8]);
    v->dm[0x553] = r[2];
    goto L394;
L393:;
/* 393 */
L394:;
    /* 394 */ r[20] = v->dm[0x553];
    /* 395 */ r[2] = v->dm[0x54e];
    /* 396 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 397 */ {
        U value = r[20];
        r[12] = rounded(fp(r[12]) * fp(r[2]));
        r[2] = value;
    }
    /* 398 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 399 */ r[2] = flags(v, r[2] + 1);
    /* 39a */ v->z = r[2] == r[4];
    v->lt = r[2] < r[4];
    /* 39b */ take = v->lt;
    v->dm[0x5c3] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L3a1;
    /* 39e */ r[2] = flags(v, r[2] - r[8]);
    v->dm[0x553] = r[2];
    goto L3a2;
L3a1:;
/* 3a1 */
L3a2:;
    /* 3a2 */ r[2] = v->dm[0x5c3];
    /* 3a3 */ r[20] = v->dm[0x553];
    /* 3a4 */ r[36] = v->dm[0x556];
    /* 3a5 */ r[1] = v->dm[0x54f];
    /* 3a6 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[36];
        r[12] = *p;
    }
    /* 3a7 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 3a8 */ r[20] += 0xfffffed5u;
    /* 3a9 */ {
        U value = r[20];
        r[1] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[2] = value;
    }
    /* 3aa */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 3ab */ take = !v->lt;
    v->dm[0x554] = r[20];
    v->dm[0x5c3] = r[1];
    if (take)
        goto L3b1;
    /* 3ae */ r[2] = flags(v, r[2] + r[8]);
    v->dm[0x554] = r[2];
    goto L3b2;
L3b1:;
/* 3b1 */
L3b2:;
    /* 3b2 */ r[2] = v->dm[0x5a0];
    /* 3b3 */ r[1] = v->dm[0x6ad];
    /* 3b4 */ {
        U value = r[37];
        r[1] = rounded(fp(r[1]) * fp(r[2]));
        r[0] = value;
    }
    /* 3b5 */ r[12] = v->dm[0x6de];
    /* 3b6 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 3b7 */ r[20] = v->dm[0x554];
    /* 3b8 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 3b9 */ r[1] = v->dm[0x765];
    /* 3ba */ v->dm[0x558] = r[2];
    /* 3bb */ {
        U value = r[39];
        r[2] = rounded(fp(r[2]) * fp(r[1]));
        r[1] = value;
    }
    /* 3bc */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 3bd */ r[2] = v->dm[0x5cc];
    /* 3be */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 3bf */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 3c0 */ r[8] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 3c1 */ r[14] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 3c2 */ r[4] = v->dm[0x5d2];
    /* 3c3 */ r[2] = v->dm[0x6ce];
    /* 3c4 */ r[12] = flags(v, rounded((float)(int32_t)r[14]));
    /* 3c5 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 3c6 */ v->dm[0x760] = r[8];
    /* 3c7 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 3c8 */ r[8] = v->dm[0x554];
    /* 3c9 */ r[12] = 0x3fc00000u;
    /* 3ca */ r[2] = flags(v, r[8] - r[2]);
    /* 3cb */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 3cc */ r[4] = rounded(fp(r[1]) * fp(r[5]));
    /* 3cd */ v->dm[0x556] = r[14];
    /* 3ce */ r[14] = flags(v, r[2] - r[14]);
    /* 3cf */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 3d0 */ r[15] = rounded(fp(r[1]) * fp(r[1]));
    /* 3d1 */ r[8] = rounded(fp(r[1]) * fp(r[7]));
    /* 3d2 */ r[2] = flags(v, rounded(fp(r[12]) + fp(r[2])));
    /* 3d3 */ v->dm[0x555] = r[1];
    /* 3d4 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 3d5 */ r[1] = flags(v, rounded(fp(r[15]) - fp(r[1])));
    /* 3d6 */ r[12] = v->dm[0x565];
    /* 3d7 */ v->z = r[14] == r[12];
    v->lt = r[14] < r[12];
    /* 3d8 */ v->dm[0x54f] = r[2];
    /* 3d9 */ r[2] = rounded(fp(r[1]) * fp(r[5]));
    /* 3da */ v->dm[0x553] = r[14];
    /* 3db */ take = !v->lt;
    v->dm[0x54e] = r[8];
    v->dm[0x54d] = r[2];
    if (take)
        goto L3e3;
    /* 3de */ r[2] = v->dm[0x553];
    /* 3df */ r[1] = v->dm[0x5c6];
    /* 3e0 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x553] = r[2];
    goto L3e4;
L3e3:;
/* 3e3 */
L3e4:;
    /* 3e4 */ r[1] = v->dm[0x54d];
    /* 3e5 */ r[20] = v->dm[0x553];
    /* 3e6 */ r[2] = v->dm[0x565];
    /* 3e7 */ r[4] = v->dm[0x5c6];
    /* 3e8 */ {
        U value = r[20];
        r[15] = flags(v, r[2] + r[4]);
        r[2] = value;
    }
    /* 3e9 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[8] = *p;
    }
    /* 3ea */ v->z = r[2] == r[15];
    v->lt = r[2] < r[15];
    /* 3eb */ r[1] = rounded(fp(r[8]) * fp(r[1]));
    /* 3ec */ take = v->lt;
    v->dm[0x5c4] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L3f2;
    /* 3ef */ r[2] = flags(v, r[2] - r[4]);
    v->dm[0x553] = r[2];
    goto L3f3;
L3f2:;
/* 3f2 */
L3f3:;
    /* 3f3 */ r[20] = v->dm[0x553];
    /* 3f4 */ r[2] = v->dm[0x54e];
    /* 3f5 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 3f6 */ {
        U value = r[20];
        r[8] = rounded(fp(r[8]) * fp(r[2]));
        r[2] = value;
    }
    /* 3f7 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[8])));
    /* 3f8 */ r[2] = flags(v, r[2] + 1);
    /* 3f9 */ v->z = r[2] == r[15];
    v->lt = r[2] < r[15];
    /* 3fa */ take = v->lt;
    v->dm[0x5c4] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L400;
    /* 3fd */ r[2] = flags(v, r[2] - r[4]);
    v->dm[0x553] = r[2];
    goto L401;
L400:;
/* 400 */
L401:;
    /* 401 */ r[2] = v->dm[0x5c4];
    /* 402 */ r[20] = v->dm[0x553];
    /* 403 */ r[36] = v->dm[0x556];
    /* 404 */ r[1] = v->dm[0x54f];
    /* 405 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[36];
        r[8] = *p;
    }
    /* 406 */ r[1] = rounded(fp(r[8]) * fp(r[1]));
    /* 407 */ r[20] += 0xfffffed5u;
    /* 408 */ {
        U value = r[20];
        r[1] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[2] = value;
    }
    /* 409 */ v->z = r[2] == r[12];
    v->lt = r[2] < r[12];
    /* 40a */ take = !v->lt;
    v->dm[0x554] = r[20];
    v->dm[0x5c4] = r[1];
    if (take)
        goto L410;
    /* 40d */ r[2] = flags(v, r[2] + r[4]);
    v->dm[0x554] = r[2];
    goto L411;
L410:;
/* 410 */
L411:;
    /* 411 */ r[2] = v->dm[0x5a1];
    /* 412 */ r[1] = v->dm[0x6ad];
    /* 413 */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 414 */ r[12] = v->dm[0x6df];
    /* 415 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 416 */ r[20] = v->dm[0x554];
    /* 417 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 418 */ r[1] = v->dm[0x765];
    /* 419 */ v->dm[0x558] = r[2];
    /* 41a */ {
        U value = r[39];
        r[2] = rounded(fp(r[2]) * fp(r[1]));
        r[1] = value;
    }
    /* 41b */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 41c */ r[2] = v->dm[0x5cd];
    /* 41d */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 41e */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 41f */ r[8] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 420 */ r[0] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 421 */ r[4] = v->dm[0x5d2];
    /* 422 */ r[2] = v->dm[0x6cf];
    /* 423 */ r[12] = flags(v, rounded((float)(int32_t)r[0]));
    /* 424 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 425 */ r[4] = 0x40000000u;
    /* 426 */ r[12] = 0x3fc00000u;
    /* 427 */ v->dm[0x760] = r[8];
    /* 428 */ r[8] = rounded(fp(r[1]) * fp(r[4]));
    /* 429 */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 42a */ r[4] = rounded(fp(r[1]) * fp(r[5]));
    /* 42b */ r[15] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 42c */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[4] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 42d */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    /* 42e */ v->dm[0x54f] = r[2];
    /* 42f */ r[2] = v->dm[0x554];
    /* 430 */ r[2] = flags(v, r[2] - r[15]);
    /* 431 */ r[12] = rounded(fp(r[1]) * fp(r[1]));
    /* 432 */ r[2] = flags(v, r[2] - r[0]);
    /* 433 */ v->dm[0x556] = r[0];
    /* 434 */ v->dm[0x555] = r[1];
    /* 435 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 436 */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 437 */ r[0] = v->dm[0x565];
    /* 438 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 439 */ v->dm[0x553] = r[2];
    /* 43a */ r[2] = rounded(fp(r[1]) * fp(r[5]));
    /* 43b */ take = !v->lt;
    v->dm[0x54e] = r[8];
    v->dm[0x54d] = r[2];
    if (take)
        goto L443;
    /* 43e */ r[2] = v->dm[0x553];
    /* 43f */ r[1] = v->dm[0x5c6];
    /* 440 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x553] = r[2];
    goto L444;
L443:;
/* 443 */
L444:;
    /* 444 */ r[1] = v->dm[0x54d];
    /* 445 */ r[20] = v->dm[0x553];
    /* 446 */ r[2] = v->dm[0x565];
    /* 447 */ r[12] = v->dm[0x5c6];
    /* 448 */ {
        U value = r[20];
        r[8] = flags(v, r[2] + r[12]);
        r[2] = value;
    }
    /* 449 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[2] + 1);
        r[0] = *p;
    }
    /* 44a */ v->z = r[2] == r[8];
    v->lt = r[2] < r[8];
    /* 44b */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 44c */ take = v->lt;
    v->dm[0x5c5] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L452;
    /* 44f */ r[2] = flags(v, r[2] - r[12]);
    v->dm[0x553] = r[2];
    goto L453;
L452:;
/* 452 */
L453:;
    /* 453 */ r[20] = v->dm[0x553];
    /* 454 */ r[2] = v->dm[0x54e];
    /* 455 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 456 */ {
        U value = r[20];
        r[0] = rounded(fp(r[0]) * fp(r[2]));
        r[2] = value;
    }
    /* 457 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 458 */ r[2] = flags(v, r[2] + 1);
    /* 459 */ v->z = r[2] == r[8];
    v->lt = r[2] < r[8];
    /* 45a */ take = v->lt;
    v->dm[0x5c5] = r[1];
    v->dm[0x553] = r[2];
    if (take)
        goto L460;
    /* 45d */ r[2] = flags(v, r[2] - r[12]);
    v->dm[0x553] = r[2];
    goto L461;
L460:;
/* 460 */
L461:;
    /* 461 */ r[20] = v->dm[0x553];
    /* 462 */ r[1] = v->dm[0x54f];
    /* 463 */ r[0] = v->dm[0x5c5];
    /* 464 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 465 */ r[20] = 0xe06d0u;
    /* 466 */ r[2] = v->dm[0x765];
    /* 467 */ {
        U value = r[2];
        r[1] = rounded(fp(r[12]) * fp(r[1]));
        r[84] = value;
        s[4] = value;
    }
    /* 468 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
        r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    }
    /* 469 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
    }
    /* 46a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
    }
    /* 46b */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
    }
    /* 46c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
    }
    /* 46d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
    }
    /* 46e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
    }
    /* 46f */ r[18] = 0xe06e0u;
    /* 470 */ {
        U value = r[37];
        r[95] = value;
        s[15] = value;
    }
    /* 471 */ r[19] = 0xe06d0u;
    /* 472 */ r[21] = 0xe06d0u;
    /* 473 */ {
        U value = s[4];
        r[82] = value;
        s[2] = value;
    }
    /* 474 */ v->dm[0x5c5] = r[1];
    /* 475 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[40];
        r[20] += r[38];
    }
    /* 476 */ count_476 = 8;
L477:;
    /* 477 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[15] = *p;
    }
    /* 478 */ v->simd = 1;
    /* 479 */ {
        U value = r[28];
        r[20] = value;
    }
    /* 47a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        r[1] = *p;
        s[1] = *q;
    }
    /* 47b */ {
        U value = r[28];
        r[17] = value;
    }
    /* 47c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[0] = *p;
        s[0] = *q;
    }
    /* 47d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[0] = rounded(fp(r[1]) * fp(r[0]));
        s[0] = rounded(fp(s[1]) * fp(s[0]));
        r[4] = *p;
        s[4] = *q;
    }
    /* 47e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        s[8] = rounded(fp(s[0]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 47f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        {
            U sum = rounded(fp(r[8]) + fp(r[15]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[15]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[12] = flags(v, sum);
        }
        r[1] = *p;
        s[1] = *q;
    }
    /* 480 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        s[8] = rounded(fp(s[0]) * fp(s[2]));
        r[4] = *p;
        s[4] = *q;
    }
    /* 481 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[12]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[12] = flags(v, sum);
        }
        r[1] = *p;
        s[1] = *q;
    }
    /* 482 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        s[8] = rounded(fp(s[0]) * fp(s[2]));
        r[4] = *p;
        s[4] = *q;
    }
    /* 483 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[12]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[12] = flags(v, sum);
        }
        r[1] = *p;
        s[1] = *q;
    }
    /* 484 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        s[8] = rounded(fp(s[0]) * fp(s[2]));
        r[4] = *p;
        s[4] = *q;
    }
    /* 485 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[12]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[12] = flags(v, sum);
        }
        r[1] = *p;
        s[1] = *q;
    }
    /* 486 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        s[8] = rounded(fp(s[0]) * fp(s[2]));
        r[4] = *p;
        s[4] = *q;
    }
    /* 487 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[12]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[12] = flags(v, sum);
        }
        r[1] = *p;
        s[1] = *q;
    }
    /* 488 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        s[8] = rounded(fp(s[0]) * fp(s[2]));
        r[4] = *p;
        s[4] = *q;
    }
    /* 489 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += 2;
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[12]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[12] = flags(v, sum);
        }
        r[1] = *p;
        s[1] = *q;
    }
    /* 48a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[8] = rounded(fp(r[0]) * fp(r[2]));
        s[8] = rounded(fp(s[0]) * fp(s[2]));
        r[4] = *p;
        s[4] = *q;
    }
    /* 48b */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[1]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    {
        U sum = rounded(fp(s[8]) + fp(s[12]));
        s[1] = rounded(fp(s[1]) * fp(s[4]));
        s[0] = flags(v, sum);
    }
    /* 48c */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    s[1] = rounded(fp(s[1]) * fp(s[2]));
    /* 48d */ r[12] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    s[12] = flags(v, rounded(fp(s[1]) + fp(s[0])));
    /* 48e */ v->simd = 0;
    /* 48f */
    /* 490 */ {
        U value = s[12];
        r[1] = value;
    }
    /* 491 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 492 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[19] += r[38];
    }
    if (--count_476)
        goto L477;
    /* 493 */ r[2] = v->dm[0x5b6];
    /* 494 */ r[1] = v->dm[0x5b7];
    /* 495 */ r[12] = v->dm[0x5b8];
    /* 496 */ {
        U value = r[37];
        {
            U sum = rounded(fp(r[2]) + fp(r[1]));
            r[1] = rounded(fp(r[2]) - fp(r[1]));
            r[2] = flags(v, sum);
        }
        r[0] = value;
    }
    /* 497 */ {
        U sum = rounded(fp(r[2]) + fp(r[12]));
        r[8] = rounded(fp(r[2]) - fp(r[12]));
        r[2] = flags(v, sum);
    }
    /* 498 */ r[4] = v->dm[0x5b9];
    /* 499 */ {
        U sum = rounded(fp(r[1]) + fp(r[12]));
        r[12] = rounded(fp(r[1]) - fp(r[12]));
        r[1] = flags(v, sum);
    }
    /* 49a */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[4])));
    /* 49b */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    /* 49c */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[4])));
    /* 49d */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[4])));
    /* 49e */ r[4] = v->dm[0x5ba];
    /* 49f */ r[9] = v->dm[0x5bb];
    /* 4a0 */ {
        U sum = rounded(fp(r[12]) + fp(r[4]));
        r[12] = rounded(fp(r[12]) - fp(r[4]));
        r[13] = flags(v, sum);
    }
    /* 4a1 */ {
        U sum = rounded(fp(r[2]) + fp(r[4]));
        r[7] = rounded(fp(r[2]) - fp(r[4]));
        r[14] = flags(v, sum);
    }
    /* 4a2 */ {
        U sum = rounded(fp(r[8]) + fp(r[4]));
        r[8] = rounded(fp(r[8]) - fp(r[4]));
        r[15] = flags(v, sum);
    }
    /* 4a3 */ {
        U sum = rounded(fp(r[1]) + fp(r[4]));
        r[2] = rounded(fp(r[1]) - fp(r[4]));
        r[10] = flags(v, sum);
    }
    /* 4a4 */ r[1] = flags(v, rounded(fp(r[12]) + fp(r[9])));
    /* 4a5 */ r[12] = flags(v, rounded(fp(r[13]) - fp(r[9])));
    /* 4a6 */ r[13] = flags(v, rounded(fp(r[15]) + fp(r[9])));
    /* 4a7 */ r[15] = flags(v, rounded(fp(r[10]) - fp(r[9])));
    /* 4a8 */ r[10] = flags(v, rounded(fp(r[14]) + fp(r[9])));
    /* 4a9 */ r[14] = v->dm[0x5bc];
    /* 4aa */ r[4] = flags(v, rounded(fp(r[8]) - fp(r[9])));
    /* 4ab */ r[8] = flags(v, rounded(fp(r[7]) - fp(r[9])));
    /* 4ac */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[9])));
    /* 4ad */ r[9] = flags(v, rounded(fp(r[4]) + fp(r[14])));
    /* 4ae */ r[7] = flags(v, rounded(fp(r[12]) - fp(r[14])));
    /* 4af */ r[4] = flags(v, rounded(fp(r[8]) - fp(r[14])));
    /* 4b0 */ r[12] = flags(v, rounded(fp(r[10]) + fp(r[14])));
    /* 4b1 */ r[8] = flags(v, rounded(fp(r[13]) - fp(r[14])));
    /* 4b2 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[14])));
    /* 4b3 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[14])));
    /* 4b4 */ r[14] = flags(v, rounded(fp(r[15]) + fp(r[14])));
    /* 4b5 */ r[15] = v->dm[0x5bd];
    /* 4b6 */ r[13] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 4b7 */ r[10] = flags(v, rounded(fp(r[4]) - fp(r[15])));
    /* 4b8 */ r[1] = flags(v, rounded(fp(r[9]) + fp(r[15])));
    /* 4b9 */ r[9] = flags(v, rounded(fp(r[12]) + fp(r[15])));
    /* 4ba */ r[14] = flags(v, rounded(fp(r[14]) - fp(r[15])));
    /* 4bb */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 4bc */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 4bd */ r[4] = flags(v, rounded(fp(r[7]) + fp(r[15])));
    /* 4be */ r[15] = v->dm[0x5be];
    /* 4bf */ r[12] = flags(v, rounded(fp(r[13]) - fp(r[15])));
    /* 4c0 */ r[13] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4c1 */ r[2] = flags(v, rounded(fp(r[10]) - fp(r[15])));
    /* 4c2 */ r[10] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 4c3 */ r[8] = v->dm[0x5bf];
    /* 4c4 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 4c5 */ r[9] = flags(v, rounded(fp(r[9]) - fp(r[15])));
    /* 4c6 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[15])));
    /* 4c7 */ r[15] = flags(v, rounded(fp(r[14]) - fp(r[15])));
    /* 4c8 */ r[14] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 4c9 */ r[1] = flags(v, rounded(fp(r[13]) + fp(r[8])));
    /* 4ca */ r[13] = flags(v, rounded(fp(r[4]) + fp(r[8])));
    /* 4cb */ r[4] = flags(v, rounded(fp(r[9]) - fp(r[8])));
    /* 4cc */ r[10] = flags(v, rounded(fp(r[10]) - fp(r[8])));
    /* 4cd */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    /* 4ce */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    /* 4cf */ r[15] = flags(v, rounded(fp(r[15]) + fp(r[8])));
    /* 4d0 */ r[8] = v->dm[0x5c0];
    /* 4d1 */ r[9] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    /* 4d2 */ r[12] = flags(v, rounded(fp(r[14]) + fp(r[8])));
    /* 4d3 */ r[14] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    /* 4d4 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[8])));
    /* 4d5 */ r[10] = v->dm[0x5c1];
    /* 4d6 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 4d7 */ r[13] = flags(v, rounded(fp(r[13]) + fp(r[8])));
    /* 4d8 */ r[15] = flags(v, rounded(fp(r[15]) - fp(r[8])));
    /* 4d9 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[8])));
    /* 4da */ r[8] = flags(v, rounded(fp(r[9]) - fp(r[10])));
    /* 4db */ r[9] = flags(v, rounded(fp(r[1]) + fp(r[10])));
    /* 4dc */ r[1] = flags(v, rounded(fp(r[13]) - fp(r[10])));
    /* 4dd */ r[13] = v->dm[0x5c2];
    /* 4de */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[10])));
    /* 4df */ r[14] = flags(v, rounded(fp(r[14]) - fp(r[10])));
    /* 4e0 */ r[15] = flags(v, rounded(fp(r[15]) + fp(r[10])));
    /* 4e1 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 4e2 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[10])));
    /* 4e3 */ r[10] = flags(v, rounded(fp(r[12]) + fp(r[13])));
    /* 4e4 */ r[12] = flags(v, rounded(fp(r[14]) + fp(r[13])));
    /* 4e5 */ r[14] = flags(v, rounded(fp(r[15]) - fp(r[13])));
    /* 4e6 */ r[15] = v->dm[0x5c3];
    /* 4e7 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[13])));
    /* 4e8 */ r[9] = flags(v, rounded(fp(r[9]) + fp(r[13])));
    /* 4e9 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 4ea */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[13])));
    /* 4eb */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[13])));
    /* 4ec */ r[13] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 4ed */ r[8] = flags(v, rounded(fp(r[9]) - fp(r[15])));
    /* 4ee */ r[9] = flags(v, rounded(fp(r[4]) - fp(r[15])));
    /* 4ef */ r[14] = flags(v, rounded(fp(r[14]) + fp(r[15])));
    /* 4f0 */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[15])));
    /* 4f1 */ r[10] = flags(v, rounded(fp(r[10]) + fp(r[15])));
    /* 4f2 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 4f3 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4f4 */ r[15] = v->dm[0x5c4];
    /* 4f5 */ r[4] = flags(v, rounded(fp(r[10]) - fp(r[15])));
    /* 4f6 */ r[10] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 4f7 */ r[14] = flags(v, rounded(fp(r[14]) - fp(r[15])));
    /* 4f8 */ r[9] = flags(v, rounded(fp(r[9]) - fp(r[15])));
    /* 4f9 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 4fa */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[15])));
    /* 4fb */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[15])));
    /* 4fc */ r[13] = flags(v, rounded(fp(r[13]) - fp(r[15])));
    /* 4fd */ r[15] = v->dm[0x5c5];
    /* 4fe */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[15])));
    /* 4ff */ v->dm[0x6df] = r[2];
    /* 500 */ r[2] = flags(v, rounded(fp(r[4]) - fp(r[15])));
    /* 501 */ v->dm[0x6de] = r[2];
    /* 502 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 503 */ v->dm[0x6dd] = r[2];
    /* 504 */ r[2] = flags(v, rounded(fp(r[12]) + fp(r[15])));
    /* 505 */ v->dm[0x6dc] = r[2];
    /* 506 */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 507 */ v->dm[0x6db] = r[2];
    /* 508 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[15])));
    /* 509 */ v->dm[0x6da] = r[2];
    /* 50a */ r[1] = flags(v, rounded(fp(r[14]) + fp(r[15])));
    /* 50b */ r[2] = flags(v, rounded(fp(r[9]) - fp(r[15])));
    /* 50c */ v->dm[0x6d9] = r[1];
    /* 50d */ v->dm[0x6d8] = r[2];
    /* 50e */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 50f */ r[20] = 0xe0592u;
    /* 510 */ r[4] = v->dm[0x5aa];
    /* 511 */ r[8] = 0xfffffffeu;
    /* 512 */ r[12] = 0x3e99999au;
    /* 513 */ r[14] = v->dm[0x765];
    /* 514 */ r[1] = v->dm[0x55b];
    /* 515 */ r[2] = v->dm[0x55a];
    /* 516 */ count_516 = 16;
L517:;
    /* 517 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[9] = flags(v, r[0] & r[8]);
        r[15] = *p;
    }
    /* 518 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[7] = flags(v, rounded(fp(r[11]) - fp(r[15])));
        r[15] = *p;
    }
    /* 519 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[13] = rounded(fp(r[15]) * fp(r[14]));
        r[15] = *p;
    }
    /* 51a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[15] = rounded(fp(r[15]) * fp(r[12]));
        r[10] = *p;
    }
    /* 51b */ v->z = (int32_t)r[0] == (int32_t)r[9];
    v->lt = (int32_t)r[0] < (int32_t)r[9];
    /* 51c */ r[13] = rounded(fp(r[13]) * fp(r[10]));
    /* 51d */ take = v->z;
    {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[13];
        r[21] += r[38];
        r[15] = rounded(fp(r[15]) * fp(r[7]));
    }
    r[15] = rounded(fp(r[4]) * fp(r[15]));
    if (take)
        goto L522;
    /* 520 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 521 */ goto L523;
L522:;
    /* 522 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
L523:;
    /* 523 */ r[0] = flags(v, r[0] + 1);
    /* 524 */ if (--count_516)
        goto L517;
    /* 525 */ v->dm[0x55a] = r[2];
    /* 526 */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 527 */ v->dm[0x55b] = r[1];
    /* 528 */ {
        U value = r[31];
        r[9] = flags(v, r[2] - 1);
        r[20] = value;
    }
    /* 529 */ r[1] = v->dm[0x5e6];
    /* 52a */ r[2] = v->dm[0x5e8];
    /* 52b */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[9];
        r[12] = rounded(fp(r[1]) * fp(r[2]));
    }
    /* 52c */ r[0] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 52d */ r[2] = v->dm[0x55a];
    /* 52e */ r[8] = rounded(fp(r[0]) * fp(r[2]));
    /* 52f */ r[4] = v->dm[0x5e9];
    /* 530 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 531 */ r[1] = v->dm[0x55b];
    /* 532 */ r[8] = rounded(fp(r[0]) * fp(r[1]));
    /* 533 */ r[4] = v->dm[0x7a5];
    /* 534 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 535 */ r[15] = v->dm[0x7a7];
    /* 536 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[8] = rounded(fp(r[1]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 537 */ r[12] = v->dm[0x5dc];
    /* 538 */ r[4] = 0x3f99999au;
    /* 539 */ r[7] = rounded(fp(r[12]) * fp(r[4]));
    /* 53a */ r[12] = v->dm[0x7ab];
    /* 53b */ r[4] = v->dm[0x7ad];
    /* 53c */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[0]) * fp(r[4]));
        r[3] = flags(v, sum);
    }
    /* 53d */ r[13] = rounded(fp(r[3]) * fp(r[4]));
    /* 53e */ r[8] = rounded(fp(r[12]) * fp(r[7]));
    /* 53f */ r[4] = v->dm[0x5d8];
    /* 540 */ r[6] = rounded(fp(r[8]) * fp(r[4]));
    /* 541 */ r[4] = v->dm[0x7a4];
    /* 542 */ v->dm[0x550] = r[8];
    /* 543 */ r[8] = rounded(fp(r[1]) * fp(r[4]));
    /* 544 */ r[15] = v->dm[0x7ac];
    /* 545 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[8] = rounded(fp(r[2]) * fp(r[4]));
        r[11] = flags(v, sum);
    }
    /* 546 */ v->dm[0x55a] = r[12];
    /* 547 */ r[12] = v->dm[0x7a8];
    /* 548 */ r[4] = v->dm[0x7a2];
    /* 549 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[4]));
        r[10] = flags(v, sum);
    }
    /* 54a */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[12] = rounded(fp(r[0]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 54b */ r[4] = v->dm[0x7a3];
    /* 54c */ v->dm[0x7ab] = r[8];
    /* 54d */ r[11] = rounded(fp(r[2]) * fp(r[4]));
    /* 54e */ r[8] = rounded(fp(r[1]) * fp(r[4]));
    /* 54f */ r[4] = v->dm[0x7a1];
    /* 550 */ v->dm[0x5e9] = r[1];
    /* 551 */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 552 */ v->dm[0x5e8] = r[2];
    /* 553 */ r[2] = v->dm[0x795];
    /* 554 */ r[15] = rounded(fp(r[0]) * fp(r[4]));
    /* 555 */ v->dm[0x7a7] = r[1];
    /* 556 */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 557 */ r[0] = flags(v, rounded(fp(r[11]) - fp(r[15])));
    /* 558 */ r[2] = rounded(fp(r[6]) * fp(r[2]));
    /* 559 */ r[12] = rounded(fp(r[13]) * fp(r[7]));
    /* 55a */ v->dm[0x7ac] = r[1];
    /* 55b */ v->dm[0x551] = r[12];
    /* 55c */ v->dm[0x55c] = r[3];
    /* 55d */ v->dm[0x55b] = r[13];
    /* 55e */ v->dm[0x7a8] = r[0];
    /* 55f */ r[2] = rounded(fp(r[2]) * fp(r[14]));
    /* 560 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, r[9]);
    }
    /* 561 */ r[1] = v->dm[0x551];
    /* 562 */ r[2] = v->dm[0x5d8];
    /* 563 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 564 */ r[1] = v->dm[0x795];
    /* 565 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 566 */ r[1] = v->dm[0x765];
    /* 567 */ take = !v->z;
    r[2] = rounded(fp(r[2]) * fp(r[1]));
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[35];
    }
    if (take)
        goto Lcb;
L56a:;
    /* 56a */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 56b */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 56c */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[40] = *p;
    }
    /* 56d */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[41] = *p;
    }
    /* 56e */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[42] = *p;
    }
    /* 56f */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[43] = *p;
    }
    /* 570 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 571 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 572 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 573 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 574 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 575 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[24] = *p;
    }
    /* 576 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[25] = *p;
    }
    /* 577 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[26] = *p;
    }
    /* 578 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 579 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 57a */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 57b */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 57c */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 57d */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 57e */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 57f */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 580 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 581 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 582 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 583 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 584 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 585 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 586 */ v->pc = 1416;
    return;
L589:;
    /* 589 */ r[20] = 0x3f800000u;
    /* 58a */ v->dm[0x5de] = r[20];
    /* 58b */ r[20] = 0x3f7fbe77u;
    /* 58c */ v->dm[0x5e0] = r[20];
    /* 58d */ r[20] = v->dm[0x5e1];
    /* 58e */ v->dm[0x69c] = r[20];
    /* 58f */ r[20] = v->dm[0x688];
    /* 590 */ v->dm[0x68a] = r[20];
    /* 591 */ r[20] = v->dm[0x689];
    /* 592 */ v->dm[0x68b] = r[20];
    /* 593 */ r[20] = v->dm[0x5d7];
    v->dm[0x5d4] = r[20];
    goto L108;
L596:;
    /* 596 */ v->dm[0x767] = r[37];
    /* 597 */ v->dm[0x768] = r[38];
    /* 598 */ r[20] = v->dm[0x571];
    /* 599 */ v->dm[0x570] = r[20];
    /* 59a */ r[20] = v->dm[0x5d5];
    /* 59b */ v->dm[0x5d2] = r[20];
    /* 59c */ r[20] = v->dm[0x5d6];
    /* 59d */ v->dm[0x5d3] = r[20];
    /* 59e */ r[20] = v->dm[0x5d7];
    /* 59f */ v->dm[0x5d4] = r[20];
    /* 5a0 */ r[20] = v->dm[0x76b];
    /* 5a1 */ v->dm[0x76a] = r[20];
    /* 5a2 */ r[20] = v->dm[0x5db];
    /* 5a3 */ v->dm[0x5da] = r[20];
    /* 5a4 */ r[20] = v->dm[0x5ed];
    /* 5a5 */ v->dm[0x5ec] = r[20];
    /* 5a6 */ r[20] = 0x38e6afcdu;
    /* 5a7 */ v->dm[0x765] = r[20];
    /* 5a8 */ r[4] = v->dm[0x792];
    /* 5a9 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0x5ab;
    bank_call(v, 0x90f8c);
    r[23]++;
    /* 5ac */ r[4] = v->dm[0x5d5];
    /* 5ad */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0x5af;
    bank_call(v, 0xb22fb);
    r[23]++;
    /* 5b0 */ v->dm[0x5d8] = r[0];
    goto Le6;
}
