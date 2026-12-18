/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void swell_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_192, count_1eb, count_32d;
    bank_start(v, IN, OUT, 16);
    /* 03d */ r[23] += 0xffffffe2u;
    /* 03e */ {
        U value = r[33];
        r[0] = flags(v, r[4]);
        r[2] = value;
    }
    /* 03f */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 040 */ {
        U value = r[34];
        r[2] = value;
    }
    /* 041 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 042 */ {
        U value = r[35];
        r[2] = value;
    }
    /* 043 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 044 */ {
        U value = r[16];
        r[2] = value;
    }
    /* 045 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 046 */ {
        U value = r[17];
        r[2] = value;
    }
    /* 047 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 048 */ {
        U value = r[18];
        r[2] = value;
    }
    /* 049 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 04a */ {
        U value = r[19];
        r[2] = value;
    }
    /* 04b */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 04c */ {
        U value = r[21];
        r[2] = value;
    }
    /* 04d */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 04e */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 04f */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 050 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 051 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 052 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 053 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[26];
    }
    /* 054 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 055 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 056 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 057 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 058 */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 059 */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 05a */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 05b */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 05c */ r[15] = v->dm[0x1a1a];
    /* 05d */ r[1] = 0x3f7fbe77u;
    /* 05e */ {
        U value = r[8];
        r[14] = rounded(fp(r[15]) * fp(r[1]));
        r[20] = value;
    }
    /* 05f */ r[13] = 0x3ba3d700u;
    /* 060 */ r[15] = v->dm[0x199c];
    /* 061 */ r[11] = rounded(fp(r[15]) * fp(r[13]));
    /* 062 */ r[2] = v->dm[0x199b];
    /* 063 */ r[15] = 0x3f7eb852u;
    /* 064 */ r[15] = rounded(fp(r[2]) * fp(r[15]));
    /* 065 */ r[4] = 0x3a831200u;
    /* 066 */ r[2] = v->dm[0x1a1b];
    /* 067 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[15] = flags(v, sum);
    }
    /* 068 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[14])));
    /* 069 */ s[1] = r[81] = 0x3f7fbe77u;
    /* 06a */ s[4] = r[84] = 0x3a831200u;
    /* 06b */ r[19] = 0xe19c6u;
    /* 06c */ r[21] = 0xe19d6u;
    /* 06d */ v->dm[0x199b] = r[15];
    /* 06e */ v->dm[0x1a1a] = r[2];
    /* 06f */ v->simd = 1;
    /* 070 */
    /* 071 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 072 */ {
        U value = r[19];
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        s[15] = rounded(fp(s[2]) * fp(s[1]));
        r[18] = value;
    }
    /* 073 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = *p;
        s[2] = *q;
    }
    /* 074 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[11] = rounded(fp(r[2]) * fp(r[4]));
        s[11] = rounded(fp(s[2]) * fp(s[4]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 075 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[11] = rounded(fp(r[2]) * fp(r[4]));
            r[15] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[11] = rounded(fp(s[2]) * fp(s[4]));
            s[15] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 076 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[15];
        *q = s[15];
        r[18] += 2;
        r[10] = rounded(fp(r[2]) * fp(r[4]));
        s[10] = rounded(fp(s[2]) * fp(s[4]));
    }
    /* 077 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 078 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        s[15] = rounded(fp(s[2]) * fp(s[1]));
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
            r[15] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[11] = rounded(fp(s[2]) * fp(s[4]));
            s[15] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 07a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[15];
        *q = s[15];
        r[18] += 2;
        r[14] = rounded(fp(r[2]) * fp(r[4]));
        s[14] = rounded(fp(s[2]) * fp(s[4]));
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
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        s[15] = rounded(fp(s[2]) * fp(s[1]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 07d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[10]) + fp(r[15]));
            r[13] = rounded(fp(r[2]) * fp(r[4]));
            r[15] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) + fp(s[15]));
            s[13] = rounded(fp(s[2]) * fp(s[4]));
            s[15] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 07e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[15];
        *q = s[15];
        r[18] += 2;
        r[10] = rounded(fp(r[2]) * fp(r[4]));
        s[10] = rounded(fp(s[2]) * fp(s[4]));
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
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        s[15] = rounded(fp(s[2]) * fp(s[1]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 081 */ {
        U value = r[19];
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[4] = rounded(fp(r[2]) * fp(r[4]));
            r[15] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[11]) + fp(s[15]));
            s[4] = rounded(fp(s[2]) * fp(s[4]));
            s[15] = flags(v, sum);
        }
        r[31] = value;
    }
    /* 082 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[15];
        *q = s[15];
        r[18] += 2;
    }
    /* 083 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 084 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    s[2] = rounded(fp(s[2]) * fp(s[1]));
    /* 085 */ r[2] = flags(v, rounded(fp(r[14]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[14]) + fp(s[2])));
    /* 086 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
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
    /* 088 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    s[2] = rounded(fp(s[2]) * fp(s[1]));
    /* 089 */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[13]) + fp(s[2])));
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
    /* 08c */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    s[2] = rounded(fp(s[2]) * fp(s[1]));
    /* 08d */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[10]) + fp(s[2])));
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
    /* 090 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    s[2] = rounded(fp(s[2]) * fp(s[1]));
    /* 091 */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    s[2] = flags(v, rounded(fp(s[4]) + fp(s[2])));
    /* 092 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 093 */ v->simd = 0;
    /* 094 */
    /* 095 */ r[2] = flags(v, r[12]);
    /* 096 */ take = v->z;
    if (take)
        goto L382;
    /* 097 */ {
        U value = r[39];
        r[2] = flags(v, r[0] + 1);
        r[4] = value;
    }
    /* 098 */ r[2] = flags(v, r[2] - r[8]);
    /* 099 */ r[1] = 0x2u;
    /* 09a */ {
        U value = r[2];
        r[2] = flags(v, r[0] + r[1]);
        r[36] = value;
    }
    /* 09b */ r[2] = flags(v, r[2] - r[8]);
    /* 09c */ {
        U value = r[2];
        r[2] = flags(v, r[1] - r[2]);
        r[35] = value;
    }
    /* 09d */ {
        U value = r[2];
        r[0] = flags(v, r[12] - 1);
        r[34] = value;
    }
    /* 09e */ r[20] += r[36];
    r[2] = shift_word(r[0], (int32_t)r[4]);
    /* 09f */ r[2] = flags(v, r[2] + 1);
    /* 0a0 */ r[26] = 0x0u;
    /* 0a1 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
La2:;
    /* 0a2 */ r[2] = v->dm[0x1a13];
    /* 0a3 */ r[1] = v->dm[0x1a12];
    /* 0a4 */ r[0] = 0x3f800000u;
    /* 0a5 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 0a6 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[0]) - fp(r[2])));
        r[0] = *p;
    }
    /* 0a7 */ v->dm[0x197c] = r[0];
    /* 0a8 */ r[0] = v->dm[0x1a11];
    /* 0a9 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 0aa */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 0ab */ r[1] = 0x38d1b717u;
    /* 0ac */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        v->z = fp(r[2]) == fp(r[1]);
        v->lt = fp(r[2]) < fp(r[1]);
        r[1] = *p;
    }
    /* 0ad */ v->dm[0x197d] = r[1];
    /* 0ae */ take = !v->lt;
    {
        U value = r[20];
        r[30] = value;
    }
    v->dm[0x1a12] = r[2];
    if (take)
        goto Lb8;
    /* 0b1 */ r[20] = 0x3f800000u;
    /* 0b2 */ v->dm[0x1a11] = r[20];
    /* 0b3 */ r[20] = 0x3f7fbe77u;
    /* 0b4 */ v->dm[0x1a13] = r[20];
    /* 0b5 */ r[20] = v->dm[0x1a14];
    v->dm[0x1a0f] = r[20];
    goto Lb9;
Lb8:;
/* 0b8 */
Lb9:;
    /* 0b9 */ r[2] = v->dm[0x1a8a];
    /* 0ba */ r[2] = flags(v, r[2] + 1);
    /* 0bb */ v->dm[0x1a8a] = r[2];
    /* 0bc */ r[1] = v->dm[0x1a8b];
    /* 0bd */ v->dm[0x1a89] = r[1];
    /* 0be */ r[20] = 0x3ee5d639u;
    /* 0bf */ v->dm[0x1992] = r[20];
    /* 0c0 */ r[0] = v->dm[0xc6a];
    /* 0c1 */ r[12] = v->dm[0x197c];
    /* 0c2 */ r[12] = rounded(fp(r[12]) * fp(r[0]));
    /* 0c3 */ v->dm[0x197e] = r[12];
    /* 0c4 */ r[8] = v->dm[0x197d];
    /* 0c5 */ r[0] = rounded(fp(r[8]) * fp(r[0]));
    /* 0c6 */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 0c7 */ v->dm[0x197f] = r[0];
    /* 0c8 */ r[7] = 0x3f000000u;
    /* 0c9 */ r[0] = rounded(fp(r[12]) * fp(r[7]));
    /* 0ca */ r[12] = 0x3f7fbe77u;
    /* 0cb */ r[0] = flags(v, rounded(fminf(fabsf(fp(r[12])), fmaxf(-fabsf(fp(r[12])), fp(r[0])))));
    /* 0cc */ v->dm[0x1986] = r[0];
    /* 0cd */ v->z = r[1] == r[2];
    v->lt = r[1] < r[2];
    /* 0ce */ take = v->lt;
    r[20] = v->dm[0x1a77];
    v->dm[0x1a76] = r[20];
    if (take)
        goto L3b3;
/* 0d1 */
Ld2:;
    /* 0d2 */ r[2] = v->dm[0x1a79];
    /* 0d3 */ r[2] = flags(v, r[2] - 1);
    /* 0d4 */ take = !v->z;
    if (take)
        goto Lda;
    /* 0d5 */ r[2] = v->dm[0x1a8c];
    /* 0d6 */ r[1] = v->dm[0x1a3e];
    /* 0d7 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    v->dm[0x1a8c] = r[2];
    goto Ldb;
Lda:;
/* 0da */
Ldb:;
    /* 0db */ r[2] = v->dm[0x1a8c];
    /* 0dc */ {
        U value = r[37];
        r[1] = value;
    }
    /* 0dd */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 0de */ take = (!v->lt && !v->z);
    if (take)
        goto Le4;
    /* 0df */ v->dm[0x1a79] = r[37];
    /* 0e0 */ r[20] = 0x3f800000u;
    /* 0e1 */ v->dm[0x1a8a] = r[37];
    v->dm[0x1a8c] = r[20];
    goto Le5;
Le4:;
/* 0e4 */
Le5:;
    /* 0e5 */ r[2] = v->dm[0x1a4b];
    /* 0e6 */ r[13] = 0xc0c90fdbu;
    /* 0e7 */ r[14] = 0x37aec33eu;
    /* 0e8 */ r[1] = rounded(fp(r[2]) * fp(r[13]));
    /* 0e9 */ r[4] = rounded(fp(r[1]) * fp(r[14]));
    /* 0ea */ r[2] = flags(v, (r[4] & 0x807fffffu) | 0x3f800000u);
    /* 0eb */ r[15] = 0x473b8000u;
    /* 0ec */ r[2] = rounded(fp(r[4]) * fp(r[15]));
    /* 0ed */ if (0) {
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    }
    /* 0ee */ r[2] = rounded(fp(r[2]) * fp(r[14]));
    /* 0ef */ if (0) {
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[2])));
    }
    /* 0f0 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xf2;
    bank_call(v, 0xb1c3f);
    r[23]++;
    /* 0f3 */ r[2] = v->dm[0x1a4c];
    /* 0f4 */ r[1] = rounded(fp(r[2]) * fp(r[13]));
    /* 0f5 */ r[4] = rounded(fp(r[1]) * fp(r[14]));
    /* 0f6 */ v->dm[0x1aad] = r[0];
    /* 0f7 */ r[0] = flags(v, (r[4] & 0x807fffffu) | 0x3f800000u);
    /* 0f8 */ r[2] = rounded(fp(r[4]) * fp(r[15]));
    /* 0f9 */ if (0) {
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    }
    /* 0fa */ r[2] = rounded(fp(r[2]) * fp(r[14]));
    /* 0fb */ if (0) {
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[2])));
    }
    /* 0fc */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xfe;
    bank_call(v, 0xb1c3f);
    r[23]++;
    /* 0ff */ r[8] = v->dm[0x1986];
    /* 100 */ r[4] = v->dm[0x1a48];
    /* 101 */ r[1] = v->dm[0x1aad];
    /* 102 */ {
        U sum = rounded(fabsf(fp(r[8])));
        r[8] = rounded(fp(r[1]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 103 */ r[4] = 0x3f800000u;
    /* 104 */ r[1] = flags(v, rounded(fp(r[4]) - fp(r[1])));
    /* 105 */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 106 */ r[12] = 0x3f800000u;
    /* 107 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[8])));
    /* 108 */ r[2] = v->dm[0x1a49];
    /* 109 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 10a */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 10b */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 10c */ r[2] = flags(v, rounded(fp(r[12]) + fp(r[2])));
    /* 10d */ v->dm[0x1a49] = r[2];
    /* 10e */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 10f */ r[12] = v->dm[0x1a4d];
    /* 110 */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 111 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 112 */ v->dm[0x1aae] = r[0];
    /* 113 */ take = !v->lt;
    v->dm[0x1a48] = r[1];
    v->dm[0x1995] = r[2];
    if (take)
        goto L118;
    /* 116 */ v->dm[0x1a78] = r[38];
    /* 117 */ goto L119;
L118:;
    /* 118 */ v->dm[0x1a78] = r[37];
L119:;
    /* 119 */ r[2] = v->dm[0x1a78];
    /* 11a */ r[2] = flags(v, r[2] - 1);
    /* 11b */ take = v->z;
    if (take)
        goto L11f;
    /* 11c */ r[2] = v->dm[0x1a79];
    /* 11d */ r[2] = flags(v, r[2] - 1);
    /* 11e */ take = !v->z;
    if (take)
        goto L126;
L11f:;
    /* 11f */ r[20] = 0x0u;
    /* 120 */ v->dm[0x1a87] = r[20];
    /* 121 */ r[20] = 0x3c23d70au;
    /* 122 */ v->dm[0x1a80] = r[20];
    /* 123 */ r[2] = v->dm[0x1a84];
    r[1] = v->dm[0x1a7f];
    goto L130;
L126:;
    /* 126 */ r[20] = 0x3f800000u;
    /* 127 */ v->dm[0x1a87] = r[20];
    /* 128 */ r[2] = v->dm[0x1a81];
    /* 129 */ r[1] = 0x473b8000u;
    /* 12a */ r[8] = rounded(fp(r[2]) * fp(r[1]));
    r[4] = 0x3f2147aeu;
    v->pc = 0x12c;
    bank_call(v, 0xb209b);
    /* 12d */ r[2] = v->dm[0x1a83];
    /* 12e */ r[1] = v->dm[0x1a7e];
    /* 12f */ v->dm[0x1a80] = r[0];
L130:;
    /* 130 */ v->dm[0x1a90] = r[1];
    /* 131 */ v->dm[0x1a82] = r[2];
    /* 132 */ r[2] = v->dm[0x1a74];
    /* 133 */ r[4] = v->dm[0x1a94];
    /* 134 */ r[12] = v->dm[0x1a95];
    /* 135 */ r[0] = v->dm[0x1a91];
    /* 136 */ r[6] = v->dm[0x1a87];
    /* 137 */ r[8] = rounded(fp(r[1]) * fp(r[4]));
    /* 138 */ {
        U value = r[2];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[8] = rounded(fp(r[0]) * fp(r[6]));
            r[12] = flags(v, sum);
        }
        r[36] = value;
    }
    /* 139 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 13a */ r[0] = flags(v, rounded(fp(r[8]) - fp(r[0])));
    /* 13b */ r[8] = rounded(fp(r[1]) * fp(r[0]));
    /* 13c */ v->dm[0x199a] = r[0];
    /* 13d */ v->dm[0x1a95] = r[12];
    /* 13e */ v->dm[0x1998] = r[12];
    /* 13f */ r[1] = flags(v, r[2] + 1);
    /* 140 */ r[28] = v->dm[0x197f];
    /* 141 */ r[0] = 0x2u;
    /* 142 */ r[15] = v->dm[0x1a75];
    /* 143 */ r[20] = 0x4e18eau;
    /* 144 */ {
        U value = r[1];
        r[1] = flags(v, rounded(fp(r[4]) + fp(r[8])));
        r[33] = value;
    }
    /* 145 */ r[29] = v->dm[0x197e];
    /* 146 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 147 */ v->dm[0x1993] = r[8];
    /* 148 */ v->dm[0x1a94] = r[1];
    /* 149 */ v->dm[0x1999] = r[1];
    /* 14a */ {
        U addr = r[20] + (r[33]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 14b */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[29];
    }
    /* 14c */ {
        U addr = r[20] + (r[33]);
        U *p = bank_mem(v, addr);
        *p = r[28];
        r[2] = flags(v, r[2] + r[0]);
    }
    /* 14d */ v->dm[0x1994] = r[1];
    /* 14e */ v->z = (int32_t)r[2] == (int32_t)r[15];
    v->lt = (int32_t)r[2] < (int32_t)r[15];
    /* 14f */ r[1] = v->dm[0x1a92];
    /* 150 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 151 */ v->dm[0x1a74] = r[2];
    /* 152 */ take = v->lt;
    v->dm[0x1a85] = r[1];
    v->dm[0x1a86] = r[1];
    if (take)
        goto L159;
    /* 155 */ r[1] = v->dm[0x1a75];
    /* 156 */ r[2] = flags(v, r[2] - r[1]);
    v->dm[0x1a74] = r[2];
    goto L15a;
L159:;
/* 159 */
L15a:;
    /* 15a */ r[2] = v->dm[0x1a06];
    /* 15b */ r[2] = flags(v, r[2] - 1);
    /* 15c */ take = v->z;
    if (take)
        goto L3ab;
/* 15d */
L15e:;
    /* 15e */ r[2] = v->dm[0x1a1c];
    /* 15f */ r[1] = v->dm[0x1a15];
    /* 160 */ r[0] = v->dm[0x1a17];
    /* 161 */ r[12] = rounded(fp(r[2]) * fp(r[1]));
    /* 162 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 163 */ v->dm[0x1a17] = r[0];
    /* 164 */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 165 */ r[11] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 166 */ r[12] = v->dm[0x1994];
    /* 167 */ r[1] = v->dm[0x1a85];
    /* 168 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[1]) * fp(r[7]));
        r[4] = flags(v, sum);
    }
    /* 169 */ {
        U sum = rounded(fabsf(fp(r[11])));
        r[0] = rounded(fp(r[1]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 16a */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 16b */ take = !v->lt;
    v->dm[0x1a15] = r[11];
    v->dm[0x1990] = r[0];
    if (take)
        goto L177;
    /* 16e */ r[2] = v->dm[0x1a15];
    /* 16f */ r[1] = v->dm[0x1a16];
    /* 170 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 171 */ take = !v->lt;
    if (take)
        goto L177;
    /* 172 */ r[20] = 0x3f800000u;
    /* 173 */ v->dm[0x1a17] = r[20];
    /* 174 */ r[20] = 0x0u;
    v->dm[0x1a15] = r[20];
    goto L178;
L177:;
/* 177 */
L178:;
    /* 178 */ r[2] = v->dm[0x1996];
    /* 179 */ v->dm[0x198d] = r[2];
    /* 17a */ r[2] = flags(v, r[2] + 1);
    /* 17b */ v->dm[0x1996] = r[2];
    /* 17c */ r[20] = v->dm[0x1a15];
    /* 17d */ v->dm[0x1a16] = r[20];
    /* 17e */ r[1] = v->dm[0x1997];
    /* 17f */ r[0] = v->dm[0x19c4];
    /* 180 */ r[1] = flags(v, r[1] + r[0]);
    /* 181 */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 182 */ r[20] = 0x0u;
    /* 183 */ take = v->lt;
    v->dm[0x1985] = r[20];
    v->dm[0x1984] = r[20];
    if (take)
        goto L18a;
    /* 186 */ r[20] = v->dm[0x1997];
    /* 187 */ v->dm[0x1996] = r[20];
    goto L18b;
L18a:;
/* 18a */
L18b:;
    /* 18b */ r[2] = v->dm[0x198d];
    /* 18c */ r[1] = v->dm[0x1997];
    /* 18d */ r[2] = flags(v, r[2] - r[1]);
    /* 18e */ v->dm[0x199e] = r[2];
    /* 18f */ r[20] = 0xe1a40u;
    /* 190 */ r[21] = 0xe1a44u;
    /* 191 */ r[8] = 0xfffffffeu;
    /* 192 */ count_192 = 4;
L193:;
    /* 193 */ r[2] = v->dm[0x199e];
    /* 194 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[1] = *p;
    }
    /* 195 */ r[2] = flags(v, r[2] - r[1]);
    /* 196 */ r[2] = flags(v, r[2]);
    /* 197 */ v->dm[0x199d] = r[2];
    /* 198 */ take = !v->lt;
    if (take)
        goto L19d;
    /* 199 */ r[1] = v->dm[0x19c4];
    /* 19a */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x199d] = r[2];
    goto L19e;
L19d:;
/* 19d */
L19e:;
    /* 19e */ r[19] = v->dm[0x1997];
    /* 19f */ r[36] = v->dm[0x199d];
    /* 1a0 */ r[2] = v->dm[0x1990];
    /* 1a1 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[1] = *p;
    }
    /* 1a2 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[2]) * fp(r[1]));
        r[0] = *p;
    }
    /* 1a3 */ r[36] = v->dm[0x199e];
    /* 1a4 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 1a5 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 1a6 */ v->dm[0x1982] = r[0];
    /* 1a7 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 1a8 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 1a9 */ r[2] = v->dm[0x199e];
    /* 1aa */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[1] = *p;
    }
    /* 1ab */ r[2] = flags(v, r[2] - r[1]);
    /* 1ac */ r[2] = flags(v, r[2] + r[8]);
    /* 1ad */ v->dm[0x199e] = r[2];
    /* 1ae */ r[2] = flags(v, r[2]);
    /* 1af */ take = !v->lt;
    r[36] = v->dm[0x1982];
    v->dm[0x1990] = r[36];
    if (take)
        goto L1b6;
    /* 1b2 */ r[1] = v->dm[0x19c4];
    /* 1b3 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x199e] = r[2];
    goto L1b7;
L1b6:;
/* 1b6 */
L1b7:;
    /* 1b7 */ if (--count_192)
        goto L193;
    /* 1b8 */ r[20] = v->dm[0x1997];
    /* 1b9 */ r[36] = v->dm[0x199e];
    /* 1ba */ r[2] = v->dm[0x1990];
    /* 1bb */ r[1] = v->dm[0x1a12];
    /* 1bc */ r[20] += r[36];
    r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 1bd */ v->dm[0x1986] = r[2];
    /* 1be */ v->dm[0x198d] = r[20];
    /* 1bf */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 1c0 */ r[2] = v->dm[0x1a0f];
    /* 1c1 */ r[1] = v->dm[0x198d];
    /* 1c2 */ r[2] = flags(v, r[1] - r[2]);
    /* 1c3 */ r[0] = v->dm[0x1997];
    /* 1c4 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 1c5 */ v->dm[0x198c] = r[2];
    /* 1c6 */ take = !v->lt;
    if (take)
        goto L1cb;
    /* 1c7 */ r[12] = v->dm[0x19c4];
    /* 1c8 */ r[2] = flags(v, r[2] + r[12]);
    v->dm[0x198c] = r[2];
    goto L1cc;
L1cb:;
/* 1cb */
L1cc:;
    /* 1cc */ r[20] = v->dm[0x198c];
    /* 1cd */ r[2] = v->dm[0x1a10];
    /* 1ce */ r[2] = flags(v, r[1] - r[2]);
    /* 1cf */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[2] == r[0];
        v->lt = r[2] < r[0];
        r[1] = *p;
    }
    /* 1d0 */ take = !v->lt;
    v->dm[0x198d] = r[2];
    v->dm[0x1990] = r[1];
    if (take)
        goto L1d7;
    /* 1d3 */ r[1] = v->dm[0x19c4];
    /* 1d4 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x198d] = r[2];
    goto L1d8;
L1d7:;
/* 1d7 */
L1d8:;
    /* 1d8 */ r[2] = v->dm[0x1990];
    /* 1d9 */ r[1] = v->dm[0x1a12];
    /* 1da */ r[18] = 0xb9b7au;
    /* 1db */ r[21] = 0xe1a2eu;
    /* 1dc */ {
        U value = r[18];
        r[2] = rounded(fp(r[2]) * fp(r[1]));
        r[28] = value;
    }
    /* 1dd */ {
        U value = r[37];
        r[15] = value;
    }
    /* 1de */ r[27] = 0x9dfa0u;
    /* 1df */ r[19] = 0xe1a1eu;
    /* 1e0 */ r[20] = 0xe19f6u;
    /* 1e1 */ r[11] = 0x3f800000u;
    /* 1e2 */ r[5] = 0x40000000u;
    /* 1e3 */ r[14] = 0x3fc00000u;
    /* 1e4 */ r[3] = 0x43fa0000u;
    /* 1e5 */ r[17] = 0xe19a0u;
    /* 1e6 */ r[29] = 0x9dfa0u;
    /* 1e7 */ r[16] = 0xb9b7au;
    /* 1e8 */ {
        U value = r[21];
        r[44] = value;
    }
    /* 1e9 */ r[18] = 0xe19b2u;
    /* 1ea */ v->dm[0x1986] = r[2];
    /* 1eb */ count_1eb = 16;
L1ec:;
    /* 1ec */ r[2] = flags(v, r[15]);
    /* 1ed */ take = !v->z;
    if (take)
        goto L1f0;
    /* 1ee */ r[2] = v->tiny[0x1b7a];
    /* 1ef */ goto L1f6;
L1f0:;
    /* 1f0 */ r[2] = v->dm[0x1986];
    /* 1f1 */ r[1] = v->dm[0x19f6];
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[4] = rounded(fp(r[2]) * fp(r[1]));
        r[8] = *p;
    }
    v->pc = 0x1f3;
    bank_call(v, 0xb209b);
    /* 1f4 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[37];
        r[1] = flags(v, r[0]);
        r[2] = *p;
    }
    /* 1f5 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
L1f6:;
    /* 1f6 */ r[1] = v->dm[0x1a09];
    /* 1f7 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[4] = flags(v, rounded(fp(r[11]) - fp(r[1])));
        r[0] = *p;
    }
    /* 1f8 */ v->dm[0x1980] = r[2];
    /* 1f9 */ r[12] = v->dm[0x1a07];
    /* 1fa */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        r[1] = rounded(fp(r[1]) * fp(r[0]));
        r[0] = *p;
    }
    /* 1fb */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 1fc */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 1fd */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[17] += r[38];
        r[1] = rounded(fp(r[12]) * fp(r[0]));
    }
    /* 1fe */ r[0] = rounded(fp(r[2]) * fp(r[8]));
    /* 1ff */ r[21] = v->dm[0x198d];
    /* 200 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 201 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[18] += r[38];
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    }
    /* 202 */ v->dm[0x1982] = r[1];
    /* 203 */ v->dm[0x1980] = r[2];
    /* 204 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 205 */ {
        U value = r[44];
        r[21] = value;
    }
    /* 206 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[1] = *p;
    }
    /* 207 */ r[12] = v->dm[0x1a1a];
    /* 208 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 209 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[0] = *p;
    }
    /* 20a */ r[2] = v->dm[0x198d];
    /* 20b */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 20c */ r[1] = rounded(fp(r[8]) * fp(r[1]));
    /* 20d */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 20e */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 20f */ r[12] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 210 */ r[8] = flags(v, r[2] - r[12]);
    /* 211 */ v->dm[0x198f] = r[12];
    /* 212 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 213 */ v->dm[0x1a19] = r[1];
    /* 214 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[12])));
    /* 215 */ r[4] = rounded(fp(r[1]) * fp(r[7]));
    /* 216 */ r[12] = rounded(fp(r[1]) * fp(r[14]));
    /* 217 */ r[6] = flags(v, r[8] - 1);
    /* 218 */ r[13] = rounded(fp(r[1]) * fp(r[1]));
    /* 219 */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[10] = rounded(fp(r[1]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 21a */ {
        U sum = rounded(fp(r[10]) + fp(r[12]));
        r[8] = rounded(fp(r[1]) * fp(r[5]));
        r[12] = flags(v, sum);
    }
    /* 21b */ v->dm[0x198e] = r[1];
    /* 21c */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[13])));
    /* 21d */ r[1] = flags(v, rounded(fp(r[13]) - fp(r[1])));
    /* 21e */ r[9] = v->dm[0x1997];
    /* 21f */ v->z = r[6] == r[9];
    v->lt = r[6] < r[9];
    /* 220 */ r[1] = rounded(fp(r[1]) * fp(r[7]));
    /* 221 */ v->dm[0x198c] = r[6];
    /* 222 */ v->dm[0x198b] = r[12];
    /* 223 */ take = !v->lt;
    v->dm[0x198a] = r[8];
    v->dm[0x1989] = r[1];
    if (take)
        goto L22b;
    /* 226 */ r[1] = v->dm[0x198c];
    /* 227 */ r[12] = v->dm[0x19c4];
    /* 228 */ r[1] = flags(v, r[1] + r[12]);
    v->dm[0x198c] = r[1];
    goto L22c;
L22b:;
/* 22b */
L22c:;
    /* 22c */ r[12] = v->dm[0x1989];
    /* 22d */ r[21] = v->dm[0x198c];
    /* 22e */ r[1] = v->dm[0x1997];
    /* 22f */ r[4] = v->dm[0x19c4];
    /* 230 */ {
        U value = r[21];
        r[13] = flags(v, r[1] + r[4]);
        r[1] = value;
    }
    /* 231 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, r[1] + 1);
        r[8] = *p;
    }
    /* 232 */ v->z = r[1] == r[13];
    v->lt = r[1] < r[13];
    /* 233 */ r[12] = rounded(fp(r[12]) * fp(r[8]));
    /* 234 */ take = v->lt;
    {
        U addr = r[29];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[29] += r[45];
    }
    v->dm[0x198c] = r[1];
    if (take)
        goto L23b;
    /* 237 */ r[36] = v->dm[0x1997];
    /* 238 */ v->dm[0x198c] = r[36];
    goto L23c;
L23b:;
/* 23b */
L23c:;
    /* 23c */ r[21] = v->dm[0x198c];
    /* 23d */ r[1] = v->dm[0x198a];
    /* 23e */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 23f */ {
        U value = r[21];
        r[8] = rounded(fp(r[1]) * fp(r[8]));
        r[1] = value;
    }
    /* 240 */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    /* 241 */ {
        U addr = r[29];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[29] += r[45];
        r[1] = flags(v, r[1] + 1);
    }
    /* 242 */ v->z = r[1] == r[13];
    v->lt = r[1] < r[13];
    /* 243 */ v->dm[0x198c] = r[1];
    /* 244 */ take = v->lt;
    if (take)
        goto L249;
    /* 245 */ r[36] = v->dm[0x1997];
    /* 246 */ v->dm[0x198c] = r[36];
    goto L24a;
L249:;
/* 249 */
L24a:;
    /* 24a */ r[21] = v->dm[0x198c];
    /* 24b */ {
        U addr = r[29];
        U *p = bank_mem(v, addr);
        r[29] += r[45];
        r[1] = flags(v, rounded(fp(r[3]) + fp(r[0])));
        r[0] = *p;
    }
    /* 24c */ r[12] = v->dm[0x198b];
    /* 24d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[8] = flags(v, fix_signed(truncf(fp(r[1]))));
        r[1] = *p;
    }
    /* 24e */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = r[26];
        r[16] += r[38];
        r[1] = rounded(fp(r[1]) * fp(r[12]));
    }
    /* 24f */ r[2] = flags(v, r[2] - r[8]);
    /* 250 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 251 */ {
        U addr = r[29];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[29] += r[46];
        v->z = r[2] == r[9];
        v->lt = r[2] < r[9];
    }
    /* 252 */ take = !v->lt;
    v->dm[0x198c] = r[21];
    v->dm[0x198d] = r[2];
    if (take)
        goto L258;
    /* 255 */ r[2] = flags(v, r[2] + r[4]);
    v->dm[0x198d] = r[2];
    goto L259;
L258:;
/* 258 */
L259:;
    /* 259 */ {
        U value = r[44];
        r[15] = flags(v, r[15] + 1);
        r[21] = value;
    }
    /* 25a */ r[21] += r[38];
    /* 25b */ {
        U value = r[21];
        r[44] = value;
    }
    if (--count_1eb)
        goto L1ec;
    /* 25c */ {
        U addr = r[27];
        U *p = bank_mem(v, addr);
        r[27] += r[45];
        r[2] = *p;
    }
    /* 25d */ {
        U addr = r[27] + (r[46]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 25e */ {
        U addr = r[27] + (2);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[2]) + fp(r[1]));
            r[1] = rounded(fp(r[2]) - fp(r[1]));
            r[2] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 25f */ {
        U addr = r[27] + (3);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[1]) + fp(r[0]));
            r[12] = rounded(fp(r[1]) - fp(r[0]));
            r[1] = flags(v, sum);
        }
        r[8] = *p;
    }
    /* 260 */ {
        U addr = r[27] + (4);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[2]) + fp(r[0]));
            r[0] = rounded(fp(r[2]) - fp(r[0]));
            r[2] = flags(v, sum);
        }
        r[15] = *p;
    }
    /* 261 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    /* 262 */ {
        U addr = r[27] + (5);
        U *p = bank_mem(v, addr);
        r[4] = flags(v, rounded(fp(r[12]) + fp(r[8])));
        r[12] = *p;
    }
    /* 263 */ r[11] = flags(v, rounded(fp(r[0]) - fp(r[8])));
    /* 264 */ {
        U sum = rounded(fp(r[2]) + fp(r[15]));
        r[0] = rounded(fp(r[2]) - fp(r[15]));
        r[2] = flags(v, sum);
    }
    /* 265 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 266 */ r[8] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 267 */ {
        U sum = rounded(fp(r[1]) + fp(r[15]));
        r[1] = rounded(fp(r[1]) - fp(r[15]));
        r[2] = flags(v, sum);
    }
    /* 268 */ r[13] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 269 */ r[10] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    /* 26a */ r[0] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 26b */ {
        U sum = rounded(fp(r[4]) + fp(r[15]));
        r[1] = rounded(fp(r[4]) - fp(r[15]));
        r[2] = flags(v, sum);
    }
    /* 26c */ r[4] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    /* 26d */ r[9] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 26e */ {
        U addr = r[27] + (6);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[11]) + fp(r[15]));
            r[1] = rounded(fp(r[11]) - fp(r[15]));
            r[2] = flags(v, sum);
        }
        r[15] = *p;
    }
    /* 26f */ {
        U addr = r[27] + (7);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
        r[11] = *p;
    }
    /* 270 */ r[7] = flags(v, rounded(fp(r[1]) - fp(r[12])));
    /* 271 */ r[12] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 272 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[15])));
    /* 273 */ r[1] = flags(v, rounded(fp(r[9]) + fp(r[15])));
    /* 274 */ {
        U addr = r[27] + (8);
        U *p = bank_mem(v, addr);
        r[6] = flags(v, rounded(fp(r[13]) - fp(r[15])));
        r[13] = *p;
    }
    /* 275 */ r[2] = flags(v, rounded(fp(r[4]) - fp(r[15])));
    /* 276 */ r[9] = flags(v, rounded(fp(r[7]) + fp(r[15])));
    /* 277 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[15])));
    /* 278 */ r[10] = flags(v, rounded(fp(r[10]) + fp(r[15])));
    /* 279 */ r[7] = flags(v, rounded(fp(r[12]) - fp(r[11])));
    /* 27a */ r[4] = flags(v, rounded(fp(r[8]) + fp(r[11])));
    /* 27b */ r[15] = flags(v, rounded(fp(r[1]) - fp(r[11])));
    /* 27c */ r[12] = flags(v, rounded(fp(r[6]) - fp(r[11])));
    /* 27d */ r[8] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 27e */ r[9] = flags(v, rounded(fp(r[9]) + fp(r[11])));
    /* 27f */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[11])));
    /* 280 */ {
        U addr = r[27] + (9);
        U *p = bank_mem(v, addr);
        r[10] = flags(v, rounded(fp(r[10]) - fp(r[11])));
        r[11] = *p;
    }
    /* 281 */ {
        U sum = rounded(fp(r[7]) + fp(r[13]));
        r[1] = rounded(fp(r[7]) - fp(r[13]));
        r[2] = flags(v, sum);
    }
    /* 282 */ r[6] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 283 */ r[7] = flags(v, rounded(fp(r[1]) - fp(r[11])));
    /* 284 */ {
        U sum = rounded(fp(r[12]) + fp(r[13]));
        r[1] = rounded(fp(r[12]) - fp(r[13]));
        r[2] = flags(v, sum);
    }
    /* 285 */ r[5] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 286 */ r[12] = flags(v, rounded(fp(r[1]) - fp(r[11])));
    /* 287 */ {
        U sum = rounded(fp(r[4]) + fp(r[13]));
        r[1] = rounded(fp(r[4]) - fp(r[13]));
        r[2] = flags(v, sum);
    }
    /* 288 */ r[3] = flags(v, rounded(fp(r[2]) + fp(r[11])));
    /* 289 */ r[4] = flags(v, rounded(fp(r[1]) - fp(r[11])));
    /* 28a */ {
        U sum = rounded(fp(r[15]) + fp(r[13]));
        r[1] = rounded(fp(r[15]) - fp(r[13]));
        r[2] = flags(v, sum);
    }
    /* 28b */ r[15] = flags(v, rounded(fp(r[2]) - fp(r[11])));
    /* 28c */ {
        U sum = rounded(fp(r[8]) + fp(r[13]));
        r[2] = rounded(fp(r[8]) - fp(r[13]));
        r[8] = flags(v, sum);
    }
    /* 28d */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[11])));
    /* 28e */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[8];
        {
            U sum = rounded(fp(r[0]) + fp(r[13]));
            r[0] = rounded(fp(r[0]) - fp(r[13]));
            r[8] = flags(v, sum);
        }
    }
    /* 28f */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[11])));
    /* 290 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[8];
        {
            U sum = rounded(fp(r[10]) + fp(r[13]));
            r[8] = rounded(fp(r[10]) - fp(r[13]));
            r[10] = flags(v, sum);
        }
    }
    /* 291 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[11])));
    /* 292 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[8] = flags(v, rounded(fp(r[10]) - fp(r[11])));
    }
    /* 293 */ {
        U addr = r[27] + (10);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[11])));
        r[10] = *p;
    }
    /* 294 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[8];
        {
            U sum = rounded(fp(r[9]) + fp(r[13]));
            r[13] = rounded(fp(r[9]) - fp(r[13]));
            r[8] = flags(v, sum);
        }
    }
    /* 295 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 296 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[9] = flags(v, rounded(fp(r[8]) + fp(r[11])));
    }
    /* 297 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[11])));
        r[2] = *p;
    }
    /* 298 */ {
        U addr = r[27] + (11);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) + fp(r[11])));
        r[8] = *p;
    }
    /* 299 */ r[13] = flags(v, rounded(fp(r[13]) - fp(r[11])));
    /* 29a */ r[11] = flags(v, rounded(fp(r[9]) - fp(r[10])));
    /* 29b */ r[9] = flags(v, rounded(fp(r[7]) + fp(r[10])));
    /* 29c */ r[7] = flags(v, rounded(fp(r[6]) - fp(r[10])));
    /* 29d */ r[6] = flags(v, rounded(fp(r[5]) + fp(r[10])));
    /* 29e */ r[5] = flags(v, rounded(fp(r[3]) + fp(r[10])));
    /* 29f */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[3] = flags(v, rounded(fp(r[2]) - fp(r[10])));
        r[2] = *p;
    }
    /* 2a0 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 2a1 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[12] = flags(v, rounded(fp(r[12]) - fp(r[10])));
    }
    /* 2a2 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) - fp(r[10])));
        r[2] = *p;
    }
    /* 2a3 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 2a4 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[10])));
    }
    /* 2a5 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[15]) - fp(r[10])));
        r[2] = *p;
    }
    /* 2a6 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[10])));
    /* 2a7 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[11]) - fp(r[8])));
    }
    /* 2a8 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[9]) + fp(r[8])));
    }
    /* 2a9 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[7]) - fp(r[8])));
    }
    /* 2aa */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[11] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    }
    /* 2ab */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[7] = flags(v, rounded(fp(r[5]) + fp(r[8])));
        r[2] = *p;
    }
    /* 2ac */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[2]) - fp(r[8])));
        r[2] = *p;
    }
    /* 2ad */ r[5] = flags(v, rounded(fp(r[3]) + fp(r[8])));
    /* 2ae */ r[3] = flags(v, rounded(fp(r[0]) + fp(r[8])));
    /* 2af */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[2]) - fp(r[8])));
        r[2] = *p;
    }
    /* 2b0 */ r[9] = flags(v, rounded(fp(r[6]) + fp(r[8])));
    /* 2b1 */ r[6] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 2b2 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[2]) - fp(r[8])));
        r[2] = *p;
    }
    /* 2b3 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    /* 2b4 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[10])));
    }
    /* 2b5 */ {
        U addr = r[27] + (12);
        U *p = bank_mem(v, addr);
        r[10] = flags(v, rounded(fp(r[13]) + fp(r[10])));
        r[13] = *p;
    }
    /* 2b6 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[15]) + fp(r[8])));
        r[2] = *p;
    }
    /* 2b7 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[13])));
    /* 2b8 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[8])));
    }
    /* 2b9 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[10] = flags(v, rounded(fp(r[10]) + fp(r[8])));
        r[2] = *p;
    }
    /* 2ba */ {
        U addr = r[27] + (13);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[13])));
        r[8] = *p;
    }
    /* 2bb */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[0] = flags(v, rounded(fp(r[0]) - fp(r[13])));
    }
    /* 2bc */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[12]) - fp(r[13])));
        r[2] = *p;
    }
    /* 2bd */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[13])));
    /* 2be */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[11]) + fp(r[13])));
    }
    /* 2bf */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[11] = flags(v, rounded(fp(r[9]) - fp(r[13])));
    }
    /* 2c0 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[7]) + fp(r[13])));
        r[2] = *p;
    }
    /* 2c1 */ r[7] = flags(v, rounded(fp(r[6]) + fp(r[13])));
    /* 2c2 */ r[6] = flags(v, rounded(fp(r[5]) + fp(r[13])));
    /* 2c3 */ r[5] = flags(v, rounded(fp(r[3]) + fp(r[13])));
    /* 2c4 */ r[3] = flags(v, rounded(fp(r[1]) + fp(r[13])));
    /* 2c5 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[2]) - fp(r[13])));
        r[2] = *p;
    }
    /* 2c6 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    /* 2c7 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[15] = flags(v, rounded(fp(r[15]) - fp(r[13])));
    }
    /* 2c8 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[13])));
        r[2] = *p;
    }
    /* 2c9 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    /* 2ca */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[10] = flags(v, rounded(fp(r[10]) + fp(r[13])));
    }
    /* 2cb */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) + fp(r[8])));
        r[2] = *p;
    }
    /* 2cc */ {
        U addr = r[27] + (14);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
        r[13] = *p;
    }
    /* 2cd */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[12] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    }
    /* 2ce */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        r[11] = flags(v, rounded(fp(r[11]) - fp(r[8])));
        r[2] = *p;
    }
    /* 2cf */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    /* 2d0 */ r[9] = flags(v, rounded(fp(r[9]) + fp(r[8])));
    /* 2d1 */ r[7] = flags(v, rounded(fp(r[7]) - fp(r[8])));
    /* 2d2 */ r[6] = flags(v, rounded(fp(r[6]) - fp(r[8])));
    /* 2d3 */ r[5] = flags(v, rounded(fp(r[5]) - fp(r[8])));
    /* 2d4 */ r[3] = flags(v, rounded(fp(r[3]) - fp(r[8])));
    /* 2d5 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[8])));
    /* 2d6 */ r[15] = flags(v, rounded(fp(r[15]) + fp(r[8])));
    /* 2d7 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[8])));
    /* 2d8 */ {
        U addr = r[27] + (15);
        U *p = bank_mem(v, addr);
        r[8] = flags(v, rounded(fp(r[10]) + fp(r[8])));
        r[10] = *p;
    }
    /* 2d9 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[13])));
    /* 2da */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 2db */ v->tiny[0x1b86] = r[2];
    /* 2dc */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[13])));
    /* 2dd */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[10])));
    /* 2de */ v->tiny[0x1b7e] = r[2];
    /* 2df */ r[2] = flags(v, rounded(fp(r[4]) - fp(r[13])));
    /* 2e0 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[10])));
    /* 2e1 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[13])));
    /* 2e2 */ v->tiny[0x1b82] = r[2];
    /* 2e3 */ r[2] = flags(v, rounded(fp(r[9]) + fp(r[13])));
    /* 2e4 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[10])));
    /* 2e5 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 2e6 */ v->tiny[0x1b88] = r[8];
    /* 2e7 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) - fp(r[13])));
        r[8] = *p;
    }
    /* 2e8 */ v->tiny[0x1b7a] = r[2];
    /* 2e9 */ r[2] = flags(v, rounded(fp(r[7]) - fp(r[13])));
    /* 2ea */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[13])));
    /* 2eb */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 2ec */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[10])));
    /* 2ed */ v->tiny[0x1b89] = r[2];
    /* 2ee */ r[2] = flags(v, rounded(fp(r[15]) + fp(r[13])));
    /* 2ef */ v->tiny[0x1b80] = r[8];
    /* 2f0 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[10])));
        r[8] = *p;
    }
    /* 2f1 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[13])));
    /* 2f2 */ v->tiny[0x1b81] = r[2];
    /* 2f3 */ r[2] = flags(v, rounded(fp(r[12]) + fp(r[13])));
    /* 2f4 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[10])));
    /* 2f5 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 2f6 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[10])));
    /* 2f7 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[10])));
    /* 2f8 */ v->tiny[0x1b84] = r[8];
    /* 2f9 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[10])));
        r[8] = *p;
    }
    /* 2fa */ v->tiny[0x1b7f] = r[0];
    /* 2fb */ v->tiny[0x1b85] = r[2];
    /* 2fc */ r[12] = flags(v, rounded(fp(r[5]) + fp(r[13])));
    /* 2fd */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[13])));
    /* 2fe */ r[0] = flags(v, rounded(fp(r[3]) + fp(r[13])));
    /* 2ff */ r[2] = flags(v, rounded(fp(r[6]) - fp(r[13])));
    /* 300 */ v->tiny[0x1b83] = r[1];
    /* 301 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[10])));
    /* 302 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[10])));
    /* 303 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[10])));
    /* 304 */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[10])));
    /* 305 */ v->tiny[0x1b87] = r[12];
    /* 306 */ v->tiny[0x1b7c] = r[8];
    /* 307 */ v->tiny[0x1b7d] = r[2];
    /* 308 */ v->tiny[0x1b7b] = r[1];
    /* 309 */ v->simd = 1;
    /* 30a */ {
        U value = r[28];
        r[20] = value;
    }
    /* 30b */ {
        U value = r[28];
        r[21] = value;
    }
    /* 30c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 30d */ {
        U value = r[31];
        r[20] = value;
    }
    /* 30e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = *p;
        s[1] = *q;
    }
    /* 30f */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 310 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 311 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 312 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 313 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 314 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 315 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 316 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 317 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 318 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 319 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 31a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 31b */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 31c */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 31d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 31e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 31f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 320 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 321 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 322 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 323 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 324 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    s[2] = rounded(fp(s[1]) * fp(s[2]));
    /* 325 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 326 */ v->simd = 0;
    /* 327 */
    /* 328 */ r[1] = v->dm[0x1985];
    /* 329 */ r[2] = v->dm[0x1984];
    /* 32a */ r[20] = 0xe19e6u;
    /* 32b */ r[8] = 0xfffffffeu;
    /* 32c */ {
        U value = r[37];
        r[0] = value;
    }
    /* 32d */ count_32d = 16;
L32e:;
    /* 32e */ {
        U dm = *bank_mem(v, r[20]), pm = *bank_mem(v, r[27]);
        r[20] += r[38];
        r[27] += r[46];
        r[12] = flags(v, r[0] & r[8]);
        r[15] = dm;
        r[4] = pm;
    }
    /* 32f */ v->z = (int32_t)r[0] == (int32_t)r[12];
    v->lt = (int32_t)r[0] < (int32_t)r[12];
    /* 330 */ take = v->z;
    r[12] = rounded(fp(r[4]) * fp(r[14]));
    r[12] = rounded(fp(r[12]) * fp(r[15]));
    if (take)
        goto L335;
    /* 333 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 334 */ goto L336;
L335:;
    /* 335 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
L336:;
    /* 336 */ r[0] = flags(v, r[0] + 1);
    /* 337 */ if (--count_32d)
        goto L32e;
    /* 338 */ v->dm[0x1984] = r[2];
    /* 339 */ r[3] = v->dm[0x1a08];
    /* 33a */ r[4] = v->dm[0x19c2];
    /* 33b */ r[2] = 0x3f800000u;
    /* 33c */ v->dm[0x1985] = r[1];
    /* 33d */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[3])));
    /* 33e */ r[12] = v->dm[0x1984];
    /* 33f */ r[15] = rounded(fp(r[3]) * fp(r[4]));
    /* 340 */ r[8] = v->dm[0x1985];
    /* 341 */ r[4] = v->dm[0x19c3];
    /* 342 */ r[11] = rounded(fp(r[12]) * fp(r[2]));
    /* 343 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[4] = rounded(fp(r[3]) * fp(r[4]));
        r[15] = flags(v, sum);
    }
    /* 344 */ r[2] = rounded(fp(r[2]) * fp(r[8]));
    /* 345 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[4])));
    /* 346 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 347 */ v->dm[0x19c3] = r[2];
    /* 348 */ r[0] = v->dm[0x1a0c];
    /* 349 */ r[2] = 0x3f800000u;
    /* 34a */ r[11] = flags(v, rounded(fp(r[12]) - fp(r[15])));
    /* 34b */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 34c */ r[4] = v->dm[0x1a0e];
    /* 34d */ r[1] = v->dm[0x1a09];
    /* 34e */ r[12] = 0x3f800000u;
    /* 34f */ r[14] = rounded(fp(r[8]) * fp(r[2]));
    /* 350 */ r[10] = rounded(fp(r[11]) * fp(r[2]));
    /* 351 */ r[2] = rounded(fp(r[0]) * fp(r[4]));
    /* 352 */ r[3] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 353 */ r[12] = v->dm[0x1a0d];
    /* 354 */ r[2] = flags(v, rounded(fp(r[14]) + fp(r[2])));
    /* 355 */ r[12] = rounded(fp(r[0]) * fp(r[12]));
    /* 356 */ v->dm[0x1a0e] = r[2];
    /* 357 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 358 */ r[4] = v->dm[0x1a0b];
    /* 359 */ {
        U sum = rounded(fp(r[10]) + fp(r[12]));
        r[14] = rounded(fp(r[2]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 35a */ v->dm[0x1982] = r[2];
    /* 35b */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[12])));
    /* 35c */ v->dm[0x1a0d] = r[12];
    /* 35d */ {
        U sum = rounded(fp(r[8]) + fp(r[14]));
        r[12] = rounded(fp(r[2]) * fp(r[4]));
        r[7] = flags(v, sum);
    }
    /* 35e */ r[0] = v->dm[0x19b1];
    /* 35f */ r[2] = flags(v, rounded(fp(r[11]) + fp(r[12])));
    /* 360 */ r[4] = v->dm[0x19b0];
    /* 361 */ r[12] = rounded(fp(r[1]) * fp(r[0]));
    /* 362 */ r[2] = rounded(fp(r[3]) * fp(r[2]));
    /* 363 */ r[1] = rounded(fp(r[1]) * fp(r[4]));
    /* 364 */ v->dm[0x1985] = r[8];
    /* 365 */ v->dm[0x1986] = r[8];
    /* 366 */ r[8] = rounded(fp(r[3]) * fp(r[7]));
    /* 367 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 368 */ r[0] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 369 */ r[1] = v->dm[0x1a06];
    /* 36a */ r[1] = flags(v, r[1] - 1);
    /* 36b */ r[1] = 0x3f19999au;
    /* 36c */ v->dm[0x19b0] = r[2];
    /* 36d */ v->dm[0x1987] = r[2];
    /* 36e */ v->dm[0x19b1] = r[0];
    /* 36f */ v->dm[0x1988] = r[0];
    /* 370 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 371 */ r[0] = v->dm[0x199b];
    /* 372 */ v->dm[0x19c2] = r[15];
    /* 373 */ take = v->z;
    v->dm[0x1984] = r[11];
    r[2] = rounded(fp(r[2]) * fp(r[0]));
    if (take)
        goto L39c;
    /* 376 */ {
        U value = r[30];
        r[20] = value;
    }
    /* 377 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 378 */ r[2] = v->dm[0x1988];
    /* 379 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 37a */ r[1] = v->dm[0x199b];
    /* 37b */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 37c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[35];
    }
L37d:;
    /* 37d */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 37e */ r[2] = flags(v, r[2] - 1);
    /* 37f */ take = !v->z;
    {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    if (take)
        goto La2;
L382:;
    /* 382 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[33] = *p;
    }
    /* 383 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 384 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 385 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 386 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 387 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 388 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 389 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 38a */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[26] = *p;
    }
    /* 38b */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 38c */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 38d */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 38e */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 38f */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 390 */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 391 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 392 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 393 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 394 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 395 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 396 */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 397 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 398 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 399 */ v->pc = 923;
    return;
L39c:;
    /* 39c */ {
        U value = r[30];
        r[20] = value;
    }
    /* 39d */ r[0] = v->dm[0x197c];
    /* 39e */ r[12] = 0x3f400000u;
    /* 39f */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 3a0 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 3a1 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 3a2 */ r[2] = v->dm[0x1988];
    /* 3a3 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 3a4 */ r[0] = v->dm[0x199b];
    /* 3a5 */ r[1] = v->dm[0x197d];
    /* 3a6 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 3a7 */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 3a8 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[35];
    }
    goto L37d;
L3ab:;
    /* 3ab */ r[2] = v->dm[0x1a85];
    /* 3ac */ r[1] = v->dm[0x1993];
    /* 3ad */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 3ae */ v->dm[0x197c] = r[1];
    /* 3af */ r[1] = v->dm[0x1994];
    /* 3b0 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    v->dm[0x197d] = r[2];
    goto L15e;
L3b3:;
    /* 3b3 */ r[2] = flags(v, r[1] + 1);
    /* 3b4 */ v->dm[0x1a8a] = r[2];
    /* 3b5 */ r[2] = v->dm[0x1986];
    /* 3b6 */ r[2] = flags(v, r[2] & 0x7fffffffu);
    /* 3b7 */ r[1] = v->dm[0x1a4a];
    /* 3b8 */ r[0] = 0x3f0d14e4u;
    /* 3b9 */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 3ba */ r[12] = 0x3ee5d639u;
    /* 3bb */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 3bc */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 3bd */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 3be */ r[0] = v->dm[0x1a7b];
    /* 3bf */ v->z = fp(r[0]) == fp(r[2]);
    v->lt = fp(r[0]) < fp(r[2]);
    /* 3c0 */ take = !v->lt;
    v->dm[0x1a8d] = r[2];
    v->dm[0x1a4a] = r[1];
    if (take)
        goto L3c7;
    /* 3c3 */ r[20] = v->dm[0x1a8d];
    /* 3c4 */ v->dm[0x1a7b] = r[20];
    goto L3c8;
L3c7:;
/* 3c7 */
L3c8:;
    /* 3c8 */ r[2] = v->dm[0x1a7d];
    /* 3c9 */ r[2] = flags(v, r[2] + 1);
    /* 3ca */ r[1] = v->dm[0x1a76];
    /* 3cb */ v->z = (int32_t)r[1] == (int32_t)r[2];
    v->lt = (int32_t)r[1] < (int32_t)r[2];
    /* 3cc */ v->dm[0x1a7d] = r[2];
    /* 3cd */ take = !v->lt;
    if (take)
        goto L400;
    /* 3ce */ r[2] = v->dm[0x1a7b];
    /* 3cf */ r[1] = v->dm[0x1a7c];
    /* 3d0 */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 3d1 */ take = !v->lt;
    if (take)
        goto L3d6;
    /* 3d2 */ r[20] = v->dm[0x1a7b];
    /* 3d3 */ v->dm[0x1a7c] = r[20];
    goto L3d7;
L3d6:;
/* 3d6 */
L3d7:;
    /* 3d7 */ v->dm[0x1a7d] = r[37];
    /* 3d8 */ r[20] = 0x0u;
    /* 3d9 */ v->dm[0x1a7b] = r[20];
    /* 3da */ r[20] = v->dm[0x1a7c];
    /* 3db */ v->dm[0x1a7a] = r[20];
L3dc:;
    /* 3dc */ r[2] = v->dm[0x1a7b];
    /* 3dd */ r[1] = v->dm[0x1a88];
    /* 3de */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 3df */ take = !v->lt;
    if (take)
        goto L3ff;
    /* 3e0 */ r[1] = rounded(fp(r[2]) * fp(r[2]));
    /* 3e1 */ r[0] = v->dm[0x1a7a];
    /* 3e2 */ v->z = fp(r[0]) == fp(r[1]);
    v->lt = fp(r[0]) < fp(r[1]);
    /* 3e3 */ take = v->lt;
    if (take)
        goto L3e9;
    /* 3e4 */ r[1] = v->dm[0x1a7a];
    /* 3e5 */ r[0] = 0x40400000u;
    /* 3e6 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 3e7 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 3e8 */ take = !v->lt;
    if (take)
        goto L3ec;
L3e9:;
    /* 3e9 */ r[1] = 0x3c23d70au;
    /* 3ea */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 3eb */ take = v->lt;
    if (take)
        goto L3f7;
L3ec:;
    /* 3ec */ r[1] = v->dm[0x1a7a];
    /* 3ed */ r[0] = 0x40000000u;
    /* 3ee */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 3ef */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 3f0 */ take = !v->lt;
    if (take)
        goto L3f4;
    /* 3f1 */ r[1] = 0x3c23d70au;
    /* 3f2 */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 3f3 */ take = v->lt;
    if (take)
        goto L3f7;
L3f4:;
/* 3f4 */
L3f5:;
/* 3f5 */
L3f6:;
    /* 3f6 */ goto Ld2;
L3f7:;
    /* 3f7 */ v->dm[0x1a79] = r[38];
    /* 3f8 */ v->dm[0x1a8a] = r[37];
    /* 3f9 */ v->dm[0x1a7d] = r[37];
    /* 3fa */ r[20] = 0x3f800000u;
    /* 3fb */ v->dm[0x1a7c] = r[20];
    /* 3fc */ v->dm[0x1a7a] = r[20];
    v->dm[0x1a8c] = r[20];
    goto L3f5;
L3ff:;
    /* 3ff */ goto L3f6;
L400:;
    /* 400 */ goto L3dc;
}
