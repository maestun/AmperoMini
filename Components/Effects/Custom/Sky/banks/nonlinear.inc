/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void nonlinear_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_49, count_b8, count_cd, count_111, count_13d, count_166, count_1b3, count_25e;
    bank_start(v, IN, OUT, 16);
    /* 001 */ r[23] += 0xffffffe8u;
    /* 002 */ {
        U value = r[32];
        r[2] = value;
    }
    /* 003 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 004 */ {
        U value = r[33];
        r[2] = value;
    }
    /* 005 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 006 */ {
        U value = r[34];
        r[2] = value;
    }
    /* 007 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 008 */ {
        U value = r[35];
        r[2] = value;
    }
    /* 009 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00a */ {
        U value = r[16];
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[17];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00e */ {
        U value = r[18];
        r[2] = value;
    }
    /* 00f */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 010 */ {
        U value = r[19];
        r[2] = value;
    }
    /* 011 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 012 */ {
        U value = r[21];
        r[2] = value;
    }
    /* 013 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 014 */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 015 */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 016 */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        *p = r[26];
    }
    /* 017 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 018 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 019 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 01a */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 01b */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 01c */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 01d */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 01e */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 01f */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 020 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 021 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 022 */ r[2] = v->tiny[0x1b58];
    /* 023 */ r[1] = v->dm[0xd3f];
    /* 024 */ r[0] = 0x3f7fbe77u;
    /* 025 */ {
        U value = r[8];
        r[1] = rounded(fp(r[1]) * fp(r[0]));
        r[20] = value;
    }
    /* 026 */ r[14] = 0x3ba3d700u;
    /* 027 */ r[15] = 0x3d75c1c0u;
    /* 028 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 029 */ v->dm[0xd3f] = r[1];
    /* 02a */ r[1] = v->dm[0xcf0];
    /* 02b */ r[15] = rounded(fp(r[1]) * fp(r[0]));
    /* 02c */ r[0] = v->dm[0xd22];
    /* 02d */ r[1] = v->tiny[0x1b59];
    /* 02e */ r[10] = rounded(fp(r[1]) * fp(r[14]));
    /* 02f */ r[1] = v->dm[0xcf1];
    /* 030 */ r[14] = v->dm[0xd23];
    /* 031 */ r[7] = 0x3f7eb852u;
    /* 032 */ r[6] = 0x3a831200u;
    /* 033 */ r[13] = 0x38d1c000u;
    /* 034 */ r[11] = rounded(fp(r[14]) * fp(r[13]));
    /* 035 */ r[14] = 0x3f7ff972u;
    /* 036 */ r[14] = rounded(fp(r[0]) * fp(r[14]));
    /* 037 */ {
        U sum = rounded(fp(r[11]) + fp(r[14]));
        r[11] = rounded(fp(r[1]) * fp(r[6]));
        r[1] = flags(v, sum);
    }
    /* 038 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[2] = rounded(fp(r[2]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    /* 039 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[2])));
    /* 03a */ r[12] = flags(v, r[12]);
    /* 03b */ v->tiny[0x1b58] = r[2];
    /* 03c */ take = v->z;
    v->dm[0xcf0] = r[0];
    v->dm[0xd22] = r[1];
    if (take)
        goto L27f;
    /* 03f */ r[2] = flags(v, r[4] + 1);
    /* 040 */ r[2] = flags(v, r[2] - r[8]);
    /* 041 */ r[1] = 0x2u;
    /* 042 */ {
        U value = r[2];
        r[2] = flags(v, r[4] + r[1]);
        r[36] = value;
    }
    /* 043 */ r[2] = flags(v, r[2] - r[8]);
    /* 044 */ {
        U value = r[2];
        r[1] = flags(v, r[1] - r[2]);
        r[35] = value;
    }
    /* 045 */ {
        U value = r[39];
        r[0] = flags(v, r[12] - 1);
        r[2] = value;
    }
    /* 046 */ {
        U value = r[1];
        r[2] = shift_word(r[0], (int32_t)r[2]);
        r[34] = value;
    }
    /* 047 */ r[20] += r[36];
    r[2] = flags(v, r[2] + 1);
    /* 048 */ r[26] = 0x0u;
    /* 049 */ count_49 = r[2];
    if (!count_49 || count_49 > 100000)
        bank_fail(v, "loop", count_49);
L4a:;
    /* 04a */ r[2] = v->tiny[0x1b63];
    /* 04b */ r[1] = 0x41c64e6du;
    /* 04c */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[2] = r[2] * r[1];
        r[0] = *p;
    }
    /* 04d */ r[1] = 0x3039u;
    /* 04e */ r[8] = v->dm[0xcf8];
    /* 04f */ r[9] = v->dm[0xcf4];
    /* 050 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        r[2] = flags(v, r[2] + r[1]);
        r[7] = *p;
    }
    /* 051 */ {
        U value = r[20];
        r[12] = rounded(fp(r[9]) * fp(r[8]));
        r[31] = value;
    }
    /* 052 */ r[1] = v->dm[0xcf9];
    /* 053 */ r[6] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 054 */ v->tiny[0x1b63] = r[2];
    /* 055 */ r[1] = 0x7fffu;
    /* 056 */ r[2] = r[2] >> 16;
    /* 057 */ r[2] = flags(v, r[2] & r[1]);
    /* 058 */ v->tiny[0x1b64] = r[2];
    /* 059 */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 05a */ r[1] = 0xfffffff1u;
    /* 05b */ r[2] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 05c */ r[1] = 0x3f000000u;
    /* 05d */ r[4] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 05e */ r[12] = v->tiny[0x1b61];
    /* 05f */ r[2] = v->tiny[0x1b62];
    /* 060 */ r[11] = 0x3f800000u;
    /* 061 */ r[1] = v->dm[0xcf5];
    /* 062 */ r[14] = rounded(fp(r[12]) * fp(r[2]));
    /* 063 */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 064 */ r[1] = rounded(fp(r[1]) * fp(r[8]));
    /* 065 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[6])));
    /* 066 */ r[1] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 067 */ r[12] = rounded(fp(r[9]) * fp(r[1]));
    /* 068 */ v->dm[0xcef] = r[1];
    /* 069 */ r[1] = v->dm[0xcf6];
    /* 06a */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 06b */ r[8] = rounded(fp(r[6]) * fp(r[1]));
    /* 06c */ r[15] = 0x3f800000u;
    /* 06d */ r[1] = v->dm[0xc6a];
    /* 06e */ r[4] = flags(v, rounded(fp(r[8]) + fp(r[15])));
    /* 06f */ v->dm[0xcee] = r[12];
    /* 070 */ v->dm[0xcf8] = r[12];
    /* 071 */ v->tiny[0x1b65] = r[8];
    /* 072 */ r[12] = rounded(fp(r[1]) * fp(r[7]));
    /* 073 */ r[8] = rounded(fp(r[1]) * fp(r[0]));
    /* 074 */ r[13] = v->dm[0xd40];
    /* 075 */ r[3] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 076 */ r[0] = rounded(fp(r[13]) * fp(r[4]));
    /* 077 */ r[7] = 0x3f000000u;
    /* 078 */ r[4] = v->tiny[0x1b53];
    /* 079 */ v->tiny[0x1a5a] = r[8];
    /* 07a */ r[8] = rounded(fp(r[3]) * fp(r[7]));
    /* 07b */ v->tiny[0x1a5b] = r[12];
    /* 07c */ r[10] = v->tiny[0x1b54];
    /* 07d */ r[12] = rounded(fp(r[0]) * fp(r[4]));
    /* 07e */ r[1] = rounded(fp(r[1]) * fp(r[8]));
    /* 07f */ r[12] = flags(v, rounded(fp(r[10]) - fp(r[12])));
    /* 080 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 081 */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 082 */ r[2] = flags(v, rounded(fp(r[14]) + fp(r[2])));
    /* 083 */ r[0] = flags(v, rounded(fp(r[4]) + fp(r[0])));
    /* 084 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 085 */ v->tiny[0x1b62] = r[2];
    /* 086 */ r[2] = flags(v, r[0] & 0x7fffffffu);
    /* 087 */ v->z = fp(r[2]) == fp(r[13]);
    v->lt = fp(r[2]) < fp(r[13]);
    /* 088 */ v->dm[0xced] = r[6];
    /* 089 */ v->dm[0xcf9] = r[6];
    /* 08a */ v->tiny[0x1b54] = r[12];
    /* 08b */ v->tiny[0x1b53] = r[0];
    /* 08c */ take = !v->lt;
    v->tiny[0x1b5c] = r[1];
    v->tiny[0x1a66] = r[1];
    if (take)
        goto L98;
    /* 08f */ r[2] = v->tiny[0x1b53];
    /* 090 */ r[1] = v->tiny[0x1b55];
    /* 091 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 092 */ take = !v->lt;
    if (take)
        goto L98;
    /* 093 */ r[20] = 0x3f800000u;
    /* 094 */ v->tiny[0x1b54] = r[20];
    /* 095 */ r[20] = 0x0u;
    v->tiny[0x1b53] = r[20];
    goto L99;
L98:;
/* 098 */
L99:;
    /* 099 */ r[2] = v->dm[0xd46];
    /* 09a */ v->tiny[0x1b4a] = r[2];
    /* 09b */ r[2] = flags(v, r[2] + 1);
    /* 09c */ v->dm[0xd46] = r[2];
    /* 09d */ r[1] = v->tiny[0x1b53];
    /* 09e */ v->tiny[0x1b55] = r[1];
    /* 09f */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 0a0 */ {
        U value = r[37];
        r[36] = value;
    }
    /* 0a1 */ v->dm[0xd29] = r[36];
    /* 0a2 */ r[0] = 0xb99a6u;
    /* 0a3 */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 0a4 */ r[2] = v->dm[0xd41];
    /* 0a5 */ take = v->lt;
    r[2] = rounded(fp(r[1]) * fp(r[2]));
    v->dm[0xce7] = r[2];
    if (take)
        goto Lac;
    /* 0a8 */ r[20] = 0xb8086u;
    /* 0a9 */ v->dm[0xd46] = r[20];
    goto Lad;
Lac:;
/* 0ac */
Lad:;
    /* 0ad */ r[2] = v->tiny[0x1b4a];
    /* 0ae */ r[1] = 0xb8086u;
    /* 0af */ r[2] = flags(v, r[2] - r[1]);
    /* 0b0 */ r[1] = v->tiny[0x1b5c];
    /* 0b1 */ r[18] = 0xe0d48u;
    /* 0b2 */ r[16] = 0xb9a5eu;
    /* 0b3 */ r[12] = 0x1920u;
    /* 0b4 */ r[19] = 0xb8086u;
    /* 0b5 */ r[20] = 0xe0ce2u;
    /* 0b6 */ r[17] = 0xb9a5eu;
    /* 0b7 */ r[21] = 0xe0d48u;
    /* 0b8 */ count_b8 = 4;
Lb9:;
    /* 0b9 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[0] = *p;
    }
    /* 0ba */ r[0] = flags(v, r[2] - r[0]);
    /* 0bb */ r[0] = flags(v, r[0]);
    /* 0bc */ take = !v->lt;
    if (take)
        goto Lbf;
    /* 0bd */ r[0] = flags(v, r[0] + r[12]);
    /* 0be */ goto Lc0;
Lbf:;
/* 0bf */
Lc0:;
    /* 0c0 */ {
        U value = r[0];
        r[33] = value;
    }
    /* 0c1 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[4] = *p;
    }
    /* 0c2 */ {
        U value = r[2];
        r[8] = rounded(fp(r[4]) * fp(r[1]));
        r[32] = value;
    }
    /* 0c3 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, r[0]);
        r[14] = *p;
    }
    /* 0c4 */ r[8] = flags(v, rounded(fp(r[14]) - fp(r[8])));
    /* 0c5 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[20] += r[38];
        r[4] = rounded(fp(r[4]) * fp(r[8]));
    }
    /* 0c6 */ {
        U value = r[8];
        r[4] = flags(v, rounded(fp(r[1]) + fp(r[4])));
        r[1] = value;
    }
    /* 0c7 */ {
        U addr = r[19] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = r[4];
    }
    if (--count_b8)
        goto Lb9;
    /* 0c8 */ v->tiny[0x1b50] = r[0];
    /* 0c9 */ v->tiny[0x1b5c] = r[8];
    /* 0ca */ r[20] = 0xe0ce2u;
    /* 0cb */ r[1] = v->tiny[0x1b50];
    /* 0cc */ r[2] = v->tiny[0x1b5c];
    /* 0cd */ count_cd = 4;
Lce:;
    /* 0ce */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[0] = *p;
    }
    /* 0cf */ r[0] = flags(v, r[1] - r[0]);
    /* 0d0 */ r[0] = flags(v, r[0]);
    /* 0d1 */ take = !v->lt;
    if (take)
        goto Ld4;
    /* 0d2 */ r[0] = flags(v, r[0] + r[12]);
    /* 0d3 */ goto Ld5;
Ld4:;
/* 0d4 */
Ld5:;
    /* 0d5 */ {
        U value = r[0];
        r[33] = value;
    }
    /* 0d6 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[4] = *p;
    }
    /* 0d7 */ {
        U value = r[1];
        r[8] = rounded(fp(r[4]) * fp(r[2]));
        r[32] = value;
    }
    /* 0d8 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, r[0]);
        r[14] = *p;
    }
    /* 0d9 */ r[8] = flags(v, rounded(fp(r[14]) - fp(r[8])));
    /* 0da */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[20] += r[38];
        r[4] = rounded(fp(r[4]) * fp(r[8]));
    }
    /* 0db */ {
        U value = r[8];
        r[4] = flags(v, rounded(fp(r[2]) + fp(r[4])));
        r[2] = value;
    }
    /* 0dc */ {
        U addr = r[19] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = r[4];
    }
    if (--count_cd)
        goto Lce;
    /* 0dd */ v->tiny[0x1b5e] = r[8];
    /* 0de */ v->tiny[0x1b4f] = r[0];
    /* 0df */ v->dm[0xd27] = r[36];
    /* 0e0 */ v->dm[0xd28] = r[36];
    /* 0e1 */ r[2] = v->dm[0xceb];
    /* 0e2 */ r[2] = flags(v, r[2] + 1);
    /* 0e3 */ r[1] = v->dm[0xce5];
    /* 0e4 */ r[12] = v->dm[0xcf2];
    /* 0e5 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 0e6 */ v->tiny[0x1b5c] = r[1];
    /* 0e7 */ r[1] = v->dm[0xcec];
    /* 0e8 */ r[12] = 0x20000u;
    /* 0e9 */ r[1] = flags(v, r[1] + r[12]);
    /* 0ea */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 0eb */ take = v->lt;
    v->dm[0xceb] = r[2];
    v->tiny[0x1b50] = r[0];
    if (take)
        goto Lf2;
    /* 0ee */ r[20] = v->dm[0xcec];
    /* 0ef */ v->dm[0xceb] = r[20];
    goto Lf3;
Lf2:;
/* 0f2 */
Lf3:;
    /* 0f3 */ r[20] = 0xb9aaau;
    /* 0f4 */ {
        U value = r[20];
        r[28] = value;
    }
    /* 0f5 */ r[20] = 0xb9adcu;
    /* 0f6 */ {
        U value = r[20];
        r[29] = value;
    }
    /* 0f7 */ r[20] = v->dm[0xceb];
    /* 0f8 */ r[2] = v->dm[0xd44];
    /* 0f9 */ r[0] = v->dm[0xcec];
    /* 0fa */ {
        U value = r[20];
        r[4] = flags(v, rounded(fp(r[11]) - fp(r[2])));
        r[1] = value;
    }
    /* 0fb */ r[44] = v->tiny[0x1b5c];
    /* 0fc */ r[12] = v->tiny[0x1a78];
    /* 0fd */ {
        U value = r[2];
        r[1] = flags(v, r[1] - r[0]);
        r[82] = value;
        s[2] = value;
    }
    /* 0fe */ r[16] = 0xb9a78u;
    /* 0ff */ r[17] = 0xb9b0eu;
    /* 100 */ s[15] = r[95] = 0x3f800000u;
    /* 101 */ v->tiny[0x1b4a] = r[20];
    /* 102 */ {
        U value = r[4];
        r[84] = value;
        s[4] = value;
    }
    /* 103 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[44];
    }
    /* 104 */ {
        U value = r[12];
        r[92] = value;
        s[12] = value;
    }
    /* 105 */ v->tiny[0x1b52] = r[1];
    /* 106 */ v->simd = 1;
    /* 107 */ {
        U value = r[16];
        r[20] = value;
    }
    /* 108 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[17] += r[37];
        r[1] = *p;
        s[1] = *q;
    }
    /* 109 */ {
        U value = r[28];
        r[0] = rounded(fp(r[2]) * fp(r[1]));
        s[0] = rounded(fp(s[2]) * fp(s[1]));
        r[18] = value;
    }
    /* 10a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = *p;
        s[1] = *q;
    }
    /* 10b */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = flags(v, rounded(fp(r[1]) - fp(r[12])));
        s[1] = flags(v, rounded(fp(s[1]) - fp(s[12])));
        r[8] = *p;
        s[8] = *q;
    }
    /* 10c */ {
        U value = r[17];
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
        s[1] = flags(v, rounded(fp(s[1]) + fp(s[15])));
        r[19] = value;
    }
    /* 10d */ {
        U value = r[29];
        {
            U sum = rounded(fp(r[8]) - fp(r[12]));
            r[14] = rounded(fp(r[1]) * fp(r[4]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) - fp(s[12]));
            s[14] = rounded(fp(s[1]) * fp(s[4]));
            s[1] = flags(v, sum);
        }
        r[21] = value;
    }
    /* 10e */ r[8] = flags(v, rounded(fp(r[0]) + fp(r[14])));
    s[8] = flags(v, rounded(fp(s[0]) + fp(s[14])));
    /* 10f */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[8];
        *q = s[8];
        r[19] += 2;
        r[0] = flags(v, fix_signed(truncf(fp(r[8]))));
        s[0] = flags(v, fix_signed(truncf(fp(s[8]))));
    }
    /* 110 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[18] += 2;
        r[14] = flags(v, rounded((float)(int32_t)r[0]));
        s[14] = flags(v, rounded((float)(int32_t)s[0]));
    }
    /* 111 */ count_111 = 23;
L112:;
    /* 112 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += 2;
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
        s[1] = flags(v, rounded(fp(s[1]) + fp(s[15])));
        r[10] = *p;
        s[10] = *q;
    }
    /* 113 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += r[37];
        {
            U sum = rounded(fp(r[8]) - fp(r[14]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) - fp(s[14]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[1] = flags(v, sum);
        }
        r[7] = *p;
        s[7] = *q;
    }
    /* 114 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[21] += 2;
        {
            U sum = rounded(fp(r[10]) - fp(r[12]));
            r[8] = rounded(fp(r[2]) * fp(r[7]));
            r[1] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) - fp(s[12]));
            s[8] = rounded(fp(s[2]) * fp(s[7]));
            s[1] = flags(v, sum);
        }
    }
    /* 115 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[0])));
    s[8] = flags(v, rounded(fp(s[8]) + fp(s[0])));
    /* 116 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[8];
        *q = s[8];
        r[19] += 2;
        r[0] = flags(v, fix_signed(truncf(fp(r[8]))));
        s[0] = flags(v, fix_signed(truncf(fp(s[8]))));
    }
    /* 117 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[18] += 2;
        r[14] = flags(v, rounded((float)(int32_t)r[0]));
        s[14] = flags(v, rounded((float)(int32_t)s[0]));
    }
    if (--count_111)
        goto L112;
    /* 118 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += r[37];
        r[0] = flags(v, rounded(fp(r[1]) + fp(r[15])));
        s[0] = flags(v, rounded(fp(s[1]) + fp(s[15])));
        r[1] = *p;
        s[1] = *q;
    }
    /* 119 */ {
        U sum = rounded(fp(r[8]) - fp(r[14]));
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    {
        U sum = rounded(fp(s[8]) - fp(s[14]));
        s[0] = rounded(fp(s[0]) * fp(s[4]));
        s[12] = flags(v, sum);
    }
    /* 11a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[12];
        *q = s[12];
        r[21] += 2;
        r[2] = rounded(fp(r[2]) * fp(r[1]));
        s[2] = rounded(fp(s[2]) * fp(s[1]));
    }
    /* 11b */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    s[2] = flags(v, rounded(fp(s[2]) + fp(s[0])));
    /* 11c */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[19] += 2;
        r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
        s[1] = flags(v, fix_signed(truncf(fp(s[2]))));
    }
    /* 11d */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[1];
        *q = s[1];
        r[18] += 2;
        r[1] = flags(v, rounded((float)(int32_t)r[1]));
        s[1] = flags(v, rounded((float)(int32_t)s[1]));
    }
    /* 11e */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    s[2] = flags(v, rounded(fp(s[2]) - fp(s[1])));
    /* 11f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[21] += 2;
    }
    /* 120 */ v->simd = 0;
    /* 121 */
    /* 122 */ r[36] = v->tiny[0x1b5f];
    /* 123 */ r[1] = v->tiny[0x1b60];
    /* 124 */ {
        U value = r[36];
        r[2] = value;
    }
    /* 125 */ v->z = (int32_t)r[2] == (int32_t)r[1];
    v->lt = (int32_t)r[2] < (int32_t)r[1];
    /* 126 */ take = !v->lt;
    if (take)
        goto L14d;
    /* 127 */ r[16] += r[36];
    /* 128 */ r[14] = v->dm[0xce7];
    /* 129 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[2] = *p;
    }
    /* 12a */ r[17] += r[36];
    r[2] = flags(v, rounded(fp(r[2]) + fp(r[14])));
    /* 12b */ r[0] = v->tiny[0x1a78];
    /* 12c */ {
        U value = r[28];
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
        r[21] = value;
    }
    /* 12d */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[1] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[12] = *p;
    }
    /* 12e */ {
        U value = r[36];
        r[8] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = value;
    }
    /* 12f */ r[1] = v->dm[0xd44];
    /* 130 */ r[21] += r[36];
    r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 131 */ {
        U value = r[29];
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[12])));
        r[20] = value;
    }
    /* 132 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[17] += r[38];
        r[12] = flags(v, fix_signed(truncf(fp(r[8]))));
    }
    /* 133 */ r[13] = v->tiny[0x1b60];
    /* 134 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[21] += r[38];
        r[2] = flags(v, r[13] - r[2]);
    }
    /* 135 */ r[20] += r[36];
    r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 136 */ r[13] = flags(v, r[2] - 1);
    /* 137 */ take = v->z;
    if (take)
        goto L14b;
    /* 138 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[2] = *p;
    }
    /* 139 */ r[13] = flags(v, r[13] - 1);
    /* 13a */ take = v->z;
    r[2] = flags(v, rounded(fp(r[2]) + fp(r[14])));
    r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    if (take)
        goto L145;
    /* 13d */ count_13d = r[13];
    if (!count_13d || count_13d > 100000)
        bank_fail(v, "loop", count_13d);
L13e:;
    /* 13e */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[10] = *p;
    }
    /* 13f */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        {
            U sum = rounded(fp(r[8]) - fp(r[12]));
            r[12] = rounded(fp(r[2]) * fp(r[4]));
            r[2] = flags(v, sum);
        }
        r[7] = *p;
    }
    /* 140 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
        {
            U sum = rounded(fp(r[10]) + fp(r[14]));
            r[2] = rounded(fp(r[1]) * fp(r[7]));
            r[13] = flags(v, sum);
        }
    }
    /* 141 */ r[8] = flags(v, rounded(fp(r[12]) + fp(r[2])));
    /* 142 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[17] += r[38];
        r[2] = flags(v, fix_signed(truncf(fp(r[8]))));
    }
    /* 143 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[21] += r[38];
        r[12] = flags(v, rounded((float)(int32_t)r[2]));
    }
    /* 144 */ r[2] = flags(v, rounded(fp(r[13]) - fp(r[0])));
    if (--count_13d)
        goto L13e;
L145:;
    /* 145 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[7] = *p;
    }
    /* 146 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[1] = rounded(fp(r[1]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    /* 147 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[20] += r[38];
        r[2] = rounded(fp(r[2]) * fp(r[4]));
    }
    /* 148 */ r[8] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 149 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[17] += r[38];
        r[2] = flags(v, fix_signed(truncf(fp(r[8]))));
    }
    /* 14a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[21] += r[38];
        r[12] = flags(v, rounded((float)(int32_t)r[2]));
    }
L14b:;
    /* 14b */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 14c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
    }
L14d:;
    /* 14d */ {
        U value = r[28];
        r[19] = value;
    }
    /* 14e */ v->dm[0xd45] = r[37];
    /* 14f */ r[10] = v->tiny[0x1b52];
    /* 150 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[1] = *p;
    }
    /* 151 */ r[14] = 0x1ffffu;
    /* 152 */ {
        U value = r[29];
        r[1] = flags(v, r[10] - r[1]);
        r[18] = value;
    }
    /* 153 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[12] = flags(v, r[1] & r[14]);
        r[1] = *p;
    }
    /* 154 */ {
        U value = r[12];
        r[12] = flags(v, r[12] + 1);
        r[36] = value;
    }
    /* 155 */ r[17] = v->dm[0xcec];
    /* 156 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[8] = flags(v, r[12] & r[14]);
        r[13] = *p;
    }
    /* 157 */ {
        U value = r[8];
        r[8] = flags(v, rounded(fp(r[11]) - fp(r[13])));
        r[33] = value;
    }
    /* 158 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, r[10] - r[1]);
        r[9] = *p;
    }
    /* 159 */ r[20] = 0xe0d4cu;
    /* 15a */ {
        U addr = r[17] + (r[33]);
        U *p = bank_mem(v, addr);
        r[9] = rounded(fp(r[9]) * fp(r[13]));
        r[13] = *p;
    }
    /* 15b */ r[21] = 0xe0d7eu;
    /* 15c */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[8] = rounded(fp(r[13]) * fp(r[8]));
        r[12] = *p;
    }
    /* 15d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[8] = flags(v, rounded(fp(r[9]) + fp(r[8])));
        r[9] = *p;
    }
    /* 15e */ r[2] = v->dm[0xd28];
    /* 15f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[1] = flags(v, r[1] & r[14]);
        r[13] = *p;
    }
    /* 160 */ r[8] = rounded(fp(r[8]) * fp(r[9]));
    /* 161 */ r[15] = v->dm[0xd27];
    /* 162 */ r[4] = flags(v, rounded(fp(r[11]) - fp(r[12])));
    /* 163 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 164 */ r[0] = flags(v, r[1] + 1);
    /* 165 */ r[8] = rounded(fp(r[8]) * fp(r[13]));
    /* 166 */ count_166 = 48;
L167:;
    /* 167 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[13] = flags(v, rounded(fp(r[8]) + fp(r[2])));
        r[9] = *p;
    }
    /* 168 */ {
        U value = r[1];
        r[2] = flags(v, r[0] & r[14]);
        r[36] = value;
    }
    /* 169 */ {
        U value = r[2];
        r[2] = flags(v, r[10] - r[9]);
        r[33] = value;
    }
    /* 16a */ r[1] = flags(v, r[2] & r[14]);
    /* 16b */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, r[1] + 1);
        r[2] = *p;
    }
    /* 16c */ {
        U addr = r[17] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[2]) * fp(r[12]));
        r[2] = *p;
    }
    /* 16d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(r[8]) + fp(r[15]));
            r[2] = rounded(fp(r[2]) * fp(r[4]));
            r[15] = flags(v, sum);
        }
        r[4] = *p;
    }
    /* 16e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[2] = flags(v, rounded(fp(r[12]) + fp(r[2])));
        r[12] = *p;
    }
    /* 16f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[2] = rounded(fp(r[2]) * fp(r[12]));
        r[12] = *p;
    }
    /* 170 */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[8] = rounded(fp(r[2]) * fp(r[4]));
        r[4] = flags(v, sum);
    }
    /* 171 */ r[2] = flags(v, r[13] ^ 0x80000000u);
    if (--count_166)
        goto L167;
    /* 172 */ {
        U value = r[1];
        r[1] = flags(v, r[0] & r[14]);
        r[36] = value;
    }
    /* 173 */ v->tiny[0x1b51] = r[1];
    /* 174 */ {
        U value = r[1];
        r[2] = flags(v, rounded(fp(r[8]) + fp(r[2])));
        r[33] = value;
    }
    /* 175 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, r[2] ^ 0x80000000u);
        r[2] = *p;
    }
    /* 176 */ r[14] = v->dm[0xd22];
    /* 177 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[2] = rounded(fp(r[2]) * fp(r[12]));
        r[1] = *p;
    }
    /* 178 */ {
        U addr = r[17] + (r[33]);
        U *p = bank_mem(v, addr);
        r[10] = flags(v, rounded(fp(r[11]) - fp(r[14])));
        r[0] = *p;
    }
    /* 179 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(r[8]) + fp(r[15]));
            r[0] = rounded(fp(r[0]) * fp(r[4]));
            r[8] = flags(v, sum);
        }
        r[12] = *p;
    }
    /* 17a */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 17b */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 17c */ r[1] = rounded(fp(r[1]) * fp(r[12]));
    /* 17d */ v->tiny[0x1b5e] = r[2];
    /* 17e */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[13])));
    /* 17f */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[8])));
    /* 180 */ v->dm[0xd28] = r[2];
    /* 181 */ v->dm[0xd27] = r[1];
    /* 182 */ r[2] = v->tiny[0x1b5e];
    /* 183 */ v->dm[0xce6] = r[2];
    /* 184 */ r[1] = rounded(fp(r[2]) * fp(r[10]));
    /* 185 */ r[0] = v->dm[0xce9];
    /* 186 */ v->tiny[0x1b4c] = r[0];
    /* 187 */ r[0] = flags(v, r[0] + 1);
    /* 188 */ v->dm[0xce9] = r[0];
    /* 189 */ r[20] = v->dm[0xd28];
    /* 18a */ v->dm[0xce1] = r[20];
    /* 18b */ r[12] = v->dm[0xd21];
    /* 18c */ r[12] = rounded(fp(r[14]) * fp(r[12]));
    /* 18d */ r[1] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 18e */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 18f */ v->dm[0xd21] = r[1];
    /* 190 */ r[1] = v->dm[0xcea];
    /* 191 */ r[12] = 0x40000u;
    /* 192 */ r[1] = flags(v, r[1] + r[12]);
    /* 193 */ v->z = r[0] == r[1];
    v->lt = r[0] < r[1];
    /* 194 */ r[20] = v->dm[0xd27];
    /* 195 */ v->tiny[0x1b57] = r[20];
    /* 196 */ v->dm[0xce0] = r[20];
    /* 197 */ r[1] = v->dm[0xcf0];
    /* 198 */ take = v->lt;
    r[2] = rounded(fp(r[2]) * fp(r[1]));
    v->dm[0xcf2] = r[2];
    if (take)
        goto L19f;
    /* 19b */ r[20] = v->dm[0xcea];
    /* 19c */ v->dm[0xce9] = r[20];
    goto L1a0;
L19f:;
/* 19f */
L1a0:;
    /* 1a0 */ r[18] = 0xe0d36u;
    /* 1a1 */ r[19] = 0xb9b42u;
    /* 1a2 */ r[3] = v->tiny[0x1b57];
    /* 1a3 */ r[2] = 0x3e4ccccdu;
    /* 1a4 */ r[16] = 0xe0d2eu;
    /* 1a5 */ {
        U value = r[18];
        r[9] = rounded(fp(r[3]) * fp(r[2]));
        r[28] = value;
    }
    /* 1a6 */ {
        U value = r[19];
        r[29] = value;
    }
    /* 1a7 */ r[5] = v->dm[0xd1a];
    /* 1a8 */ r[6] = v->dm[0xd1b];
    /* 1a9 */ r[7] = v->dm[0xd1c];
    /* 1aa */ r[0] = v->dm[0xd1d];
    /* 1ab */ r[10] = v->dm[0xd1e];
    /* 1ac */ r[14] = v->dm[0xcea];
    /* 1ad */ r[21] = 0xe0cfau;
    /* 1ae */ r[17] = 0xe0d0au;
    /* 1af */ r[20] = 0xe0d12u;
    /* 1b0 */ {
        U value = r[16];
        r[44] = value;
    }
    /* 1b1 */ r[18] = v->tiny[0x1b4c];
    /* 1b2 */ r[19] = 0xe0d02u;
    /* 1b3 */ count_1b3 = 7;
L1b4:;
    /* 1b4 */ {
        U value = r[28];
        r[16] = value;
    }
    /* 1b5 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[2] = *p;
    }
    /* 1b6 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[8] = rounded(fp(r[2]) * fp(r[5]));
        r[13] = *p;
    }
    /* 1b7 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[37];
        r[1] = *p;
    }
    /* 1b8 */ {
        U value = r[44];
        r[15] = flags(v, rounded(fp(r[9]) + fp(r[1])));
        r[16] = value;
    }
    /* 1b9 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[12] = flags(v, rounded(fp(r[8]) + fp(r[15])));
        r[1] = *p;
    }
    /* 1ba */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
        r[8] = rounded(fp(r[1]) * fp(r[6]));
    }
    /* 1bb */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[12])));
        r[1] = *p;
    }
    /* 1bc */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[15];
        r[17] += r[38];
        r[1] = flags(v, rounded((float)(int32_t)r[1]));
    }
    /* 1bd */ r[4] = 0x40000000u;
    /* 1be */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[1] = rounded(fp(r[1]) * fp(r[4]));
        r[4] = *p;
    }
    /* 1bf */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[13];
        r[19] += r[38];
        r[12] = rounded(fp(r[13]) * fp(r[7]));
    }
    /* 1c0 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 1c1 */ {
        U value = r[18];
        r[2] = flags(v, fix_signed(truncf(fp(r[1]))));
        r[1] = value;
    }
    /* 1c2 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 1c3 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[21] += r[38];
        r[2] = flags(v, r[1] - r[2]);
    }
    /* 1c4 */ {
        U value = r[21];
        v->z = r[2] == r[14];
        v->lt = r[2] < r[14];
        r[27] = value;
    }
    /* 1c5 */ take = !v->lt;
    {
        U value = r[2];
        r[2] = rounded(fp(r[12]) * fp(r[10]));
        r[21] = value;
    }
    {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[18] += r[37];
    }
    if (take)
        goto L1cc;
    /* 1c8 */ r[21] += 0x40000u;
    /* 1c9 */ {
        U value = r[21];
        r[30] = value;
    }
    goto L1cd;
L1cc:;
    /* 1cc */ {
        U value = r[21];
        r[30] = value;
    }
L1cd:;
    /* 1cd */ {
        U value = r[30];
        r[21] = value;
    }
    /* 1ce */ {
        U value = r[28];
        r[18] = value;
    }
    /* 1cf */ {
        U value = r[16];
        r[44] = value;
    }
    /* 1d0 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[2] = *p;
    }
    /* 1d1 */ {
        U value = r[29];
        r[21] = value;
    }
    /* 1d2 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[26];
        r[18] += r[38];
    }
    /* 1d3 */ {
        U value = r[18];
        r[28] = value;
    }
    /* 1d4 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[21] += r[38];
    }
    /* 1d5 */ {
        U value = r[21];
        r[29] = value;
    }
    /* 1d6 */ {
        U value = r[30];
        r[18] = value;
    }
    /* 1d7 */ {
        U value = r[27];
        r[21] = value;
    }
    if (--count_1b3)
        goto L1b4;
    /* 1d8 */ r[2] = v->dm[0xd19];
    /* 1d9 */ r[12] = v->tiny[0x1b53];
    /* 1da */ r[4] = 0x3dcccccdu;
    /* 1db */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[15] = rounded(fp(r[2]) * fp(r[6]));
        r[0] = flags(v, sum);
    }
    /* 1dc */ r[2] = v->dm[0xd11];
    /* 1dd */ r[8] = rounded(fp(r[3]) * fp(r[4]));
    /* 1de */ r[12] = v->dm[0xd3d];
    /* 1df */ r[1] = rounded(fp(r[2]) * fp(r[5]));
    /* 1e0 */ v->dm[0xd19] = r[2];
    /* 1e1 */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 1e2 */ r[8] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 1e3 */ v->dm[0xd11] = r[2];
    /* 1e4 */ r[2] = v->dm[0xd01];
    /* 1e5 */ {
        U value = r[39];
        {
            U sum = rounded(fp(r[8]) + fp(r[15]));
            r[12] = rounded(fp(r[2]) * fp(r[7]));
            r[1] = flags(v, sum);
        }
        r[8] = value;
    }
    /* 1e6 */ r[15] = flags(v, rounded(fp(r[1]) - fp(r[12])));
    /* 1e7 */ r[1] = v->dm[0xd09];
    /* 1e8 */ v->dm[0xd09] = r[2];
    /* 1e9 */ r[2] = v->dm[0xd41];
    /* 1ea */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 1eb */ r[12] = v->dm[0xd35];
    /* 1ec */ r[8] = flags(v, rounded(ldexpf(fp(r[0]), (int)r[8])));
    /* 1ed */ v->tiny[0x1b4c] = r[30];
    /* 1ee */ r[0] = flags(v, rounded((float)(int32_t)r[12]));
    /* 1ef */ r[7] = 0x40000000u;
    /* 1f0 */ r[20] = v->tiny[0x1b4c];
    /* 1f1 */ {
        U value = r[20];
        r[0] = rounded(fp(r[0]) * fp(r[7]));
        r[2] = value;
    }
    /* 1f2 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 1f3 */ r[2] = flags(v, r[2] - r[0]);
    /* 1f4 */ r[0] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 1f5 */ r[4] = v->dm[0xd1d];
    /* 1f6 */ r[12] = flags(v, rounded((float)(int32_t)r[0]));
    /* 1f7 */ r[1] = rounded(fp(r[1]) * fp(r[4]));
    /* 1f8 */ r[2] = flags(v, r[2] - r[0]);
    /* 1f9 */ v->tiny[0x1b4e] = r[0];
    /* 1fa */ r[1] = flags(v, rounded(fp(r[15]) - fp(r[1])));
    /* 1fb */ r[0] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 1fc */ v->z = r[2] == r[14];
    v->lt = r[2] < r[14];
    /* 1fd */ v->tiny[0x1b4d] = r[0];
    /* 1fe */ r[0] = rounded(fp(r[1]) * fp(r[10]));
    /* 1ff */ v->dm[0xd01] = r[1];
    /* 200 */ v->dm[0xd3e] = r[8];
    /* 201 */ v->tiny[0x1b4b] = r[2];
    /* 202 */ v->tiny[0x1b5e] = r[0];
    /* 203 */ take = !v->lt;
    v->tiny[0x1b5c] = r[0];
    {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[0];
    }
    if (take)
        goto L20a;
    /* 206 */ r[20] = v->tiny[0x1b4b];
    /* 207 */ r[20] += 0x40000u;
    v->tiny[0x1b4b] = r[20];
    goto L20b;
L20a:;
/* 20a */
L20b:;
    /* 20b */ r[20] = v->tiny[0x1b4b];
    /* 20c */ {
        U value = r[20];
        r[2] = value;
    }
    /* 20d */ r[2] = flags(v, r[2] - 1);
    /* 20e */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[2] == r[14];
        v->lt = r[2] < r[14];
        r[1] = *p;
    }
    /* 20f */ take = !v->lt;
    v->tiny[0x1b4b] = r[2];
    v->tiny[0x1b49] = r[1];
    if (take)
        goto L216;
    /* 212 */ r[20] = v->tiny[0x1b4b];
    /* 213 */ r[20] += 0x40000u;
    v->tiny[0x1b4b] = r[20];
    goto L217;
L216:;
/* 216 */
L217:;
    /* 217 */ r[20] = v->tiny[0x1b4b];
    /* 218 */ r[1] = v->tiny[0x1b42];
    /* 219 */ r[0] = v->tiny[0x1b43];
    /* 21a */ r[14] = v->tiny[0x1b4d];
    /* 21b */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[1]) + fp(r[0]));
            r[0] = rounded(fp(r[1]) - fp(r[0]));
            r[10] = flags(v, sum);
        }
        r[3] = *p;
    }
    /* 21c */ r[1] = v->tiny[0x1b44];
    /* 21d */ r[12] = v->tiny[0x1b49];
    /* 21e */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[14])));
    /* 21f */ r[15] = v->tiny[0x1b45];
    /* 220 */ {
        U sum = rounded(fp(r[0]) + fp(r[1]));
        r[0] = rounded(fp(r[0]) - fp(r[1]));
        r[7] = flags(v, sum);
    }
    /* 221 */ r[13] = rounded(fp(r[2]) * fp(r[12]));
    /* 222 */ r[14] = rounded(fp(r[14]) * fp(r[3]));
    /* 223 */ {
        U sum = rounded(fp(r[10]) + fp(r[1]));
        r[10] = rounded(fp(r[10]) - fp(r[1]));
        r[1] = flags(v, sum);
    }
    /* 224 */ r[5] = v->tiny[0x1b46];
    /* 225 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[15])));
    /* 226 */ r[13] = flags(v, rounded(fp(r[13]) + fp(r[14])));
    /* 227 */ r[14] = flags(v, rounded(fp(r[7]) - fp(r[15])));
    /* 228 */ r[7] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 229 */ r[6] = v->tiny[0x1b47];
    /* 22a */ {
        U sum = rounded(fp(r[0]) + fp(r[5]));
        r[1] = rounded(fp(r[0]) - fp(r[5]));
        r[0] = flags(v, sum);
    }
    /* 22b */ r[9] = v->tiny[0x1b48];
    /* 22c */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[6])));
    /* 22d */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[9])));
    /* 22e */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 22f */ v->dm[0xd3d] = r[1];
    /* 230 */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[6])));
    /* 231 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[9])));
    /* 232 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[13])));
    /* 233 */ v->dm[0xd39] = r[1];
    /* 234 */ {
        U sum = rounded(fp(r[7]) + fp(r[5]));
        r[1] = rounded(fp(r[7]) - fp(r[5]));
        r[0] = flags(v, sum);
    }
    /* 235 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[6])));
    /* 236 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[9])));
    /* 237 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 238 */ v->dm[0xd3a] = r[1];
    /* 239 */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[6])));
    /* 23a */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[9])));
    /* 23b */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[13])));
    /* 23c */ v->dm[0xd36] = r[1];
    /* 23d */ {
        U sum = rounded(fp(r[14]) + fp(r[5]));
        r[0] = rounded(fp(r[14]) - fp(r[5]));
        r[1] = flags(v, sum);
    }
    /* 23e */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[6])));
    /* 23f */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[9])));
    /* 240 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[6])));
    /* 241 */ r[20] = 0xb9b42u;
    /* 242 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 243 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[9])));
    /* 244 */ v->dm[0xd37] = r[1];
    /* 245 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[13])));
    /* 246 */ v->tiny[0x1b49] = r[13];
    /* 247 */ r[4] = 0xbf800000u;
    /* 248 */ r[1] = 0xbf800000u;
    /* 249 */ v->dm[0xd3b] = r[0];
    /* 24a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        {
            U sum = rounded(fp(r[10]) - fp(r[15]));
            r[1] = rounded(fp(r[1]) * fp(r[4]));
            r[10] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 24b */ r[2] = v->tiny[0x1b5a];
    /* 24c */ r[7] = rounded(fp(r[1]) * fp(r[0]));
    /* 24d */ r[15] = rounded(fp(r[2]) * fp(r[7]));
    /* 24e */ {
        U sum = rounded(fp(r[10]) + fp(r[5]));
        r[7] = rounded(fp(r[10]) - fp(r[5]));
        r[10] = flags(v, sum);
    }
    /* 24f */ r[7] = flags(v, rounded(fp(r[7]) - fp(r[6])));
    /* 250 */ r[10] = flags(v, rounded(fp(r[10]) + fp(r[6])));
    /* 251 */ r[7] = flags(v, rounded(fp(r[7]) + fp(r[9])));
    /* 252 */ r[19] = 0xe0d36u;
    /* 253 */ r[21] = 0xb9a68u;
    /* 254 */ r[10] = flags(v, rounded(fp(r[10]) - fp(r[9])));
    /* 255 */ {
        U value = r[0];
        r[9] = flags(v, rounded(fp(r[7]) + fp(r[13])));
        r[7] = value;
    }
    /* 256 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[13] = flags(v, rounded(fp(r[10]) - fp(r[13])));
        r[14] = *p;
    }
    /* 257 */ v->dm[0xd3c] = r[9];
    /* 258 */ v->dm[0xd38] = r[13];
    /* 259 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[13] = *p;
    }
    /* 25a */ r[14] = rounded(fp(r[14]) * fp(r[13]));
    /* 25b */ r[8] = v->dm[0xce0];
    /* 25c */ r[12] = v->dm[0xce1];
    /* 25d */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[14];
        r[19] += r[38];
    }
    /* 25e */ count_25e = 7;
L25f:;
    /* 25f */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        {
            U sum = rounded(fp(r[8]) - fp(r[15]));
            r[10] = rounded(fp(r[2]) * fp(r[7]));
            r[8] = flags(v, sum);
        }
        r[7] = *p;
    }
    /* 260 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(r[10]) + fp(r[12]));
            r[1] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 261 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[14] = rounded(fp(r[1]) * fp(r[7]));
        r[15] = *p;
    }
    /* 262 */ r[0] = rounded(fp(r[0]) * fp(r[15]));
    /* 263 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[19] += r[38];
        r[15] = rounded(fp(r[2]) * fp(r[14]));
    }
    if (--count_25e)
        goto L25f;
    /* 264 */ {
        U value = r[31];
        {
            U sum = rounded(fp(r[8]) - fp(r[15]));
            r[0] = rounded(fp(r[2]) * fp(r[7]));
            r[2] = flags(v, sum);
        }
        r[20] = value;
    }
    /* 265 */ v->dm[0xce0] = r[2];
    /* 266 */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[12])));
    /* 267 */ v->dm[0xce1] = r[2];
    /* 268 */ r[2] = v->dm[0xd1f];
    /* 269 */ r[0] = v->dm[0xd25];
    /* 26a */ r[12] = rounded(fp(r[2]) * fp(r[0]));
    /* 26b */ r[3] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 26c */ r[0] = v->dm[0xce0];
    /* 26d */ r[8] = rounded(fp(r[3]) * fp(r[0]));
    /* 26e */ r[0] = v->dm[0xd26];
    /* 26f */ r[4] = v->dm[0xce1];
    /* 270 */ r[15] = rounded(fp(r[2]) * fp(r[0]));
    /* 271 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 272 */ r[0] = v->tiny[0x1b58];
    /* 273 */ r[4] = 0x3f000000u;
    /* 274 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 275 */ v->dm[0xd25] = r[2];
    /* 276 */ v->dm[0xce0] = r[2];
    /* 277 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 278 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[0] = rounded(fp(r[12]) * fp(r[0]));
    }
    /* 279 */ v->dm[0xd2d] = r[1];
    /* 27a */ v->dm[0xd26] = r[12];
    /* 27b */ v->dm[0xce1] = r[12];
    /* 27c */ v->tiny[0x1b40] = r[2];
    /* 27d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[20] += r[35];
    }
    /* 27e */ v->tiny[0x1b41] = r[0];
    if (--count_49)
        goto L4a;
L27f:;
    /* 27f */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[32] = *p;
    }
    /* 280 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[33] = *p;
    }
    /* 281 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 282 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 283 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 284 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 285 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 286 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 287 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 288 */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        r[26] = *p;
    }
    /* 289 */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 28a */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 28b */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 28c */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 28d */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 28e */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 28f */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 290 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 291 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 292 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 293 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 294 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 295 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 296 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 297 */ v->pc = 665;
    return;
}
