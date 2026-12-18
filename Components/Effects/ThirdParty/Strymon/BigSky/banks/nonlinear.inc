/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void nonlinear_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_49, count_b8, count_cd, count_111, count_13d, count_166, count_1b3, count_25e;
    bank_start(v, IN, OUT, 16);
    U local_r[16];
    memcpy(local_r, r, sizeof local_r);
    U local_s[16];
    memcpy(local_s, s, sizeof local_s);
    /* 001 */ r[23] += 0xffffffe8u;
    /* 002 */ {
        U value = r[32];
        local_r[2] = value;
    }
    /* 003 */ {
        U *p = &v->stack[242];
        *p = local_r[2];
    }
    /* 004 */ {
        U value = r[33];
        local_r[2] = value;
    }
    /* 005 */ {
        U *p = &v->stack[243];
        *p = local_r[2];
    }
    /* 006 */ {
        U value = r[34];
        local_r[2] = value;
    }
    /* 007 */ {
        U *p = &v->stack[244];
        *p = local_r[2];
    }
    /* 008 */ {
        U value = r[35];
        local_r[2] = value;
    }
    /* 009 */ {
        U *p = &v->stack[245];
        *p = local_r[2];
    }
    /* 00a */ {
        U value = r[16];
        local_r[2] = value;
    }
    /* 00b */ {
        U *p = &v->stack[246];
        *p = local_r[2];
    }
    /* 00c */ {
        U value = r[17];
        local_r[2] = value;
    }
    /* 00d */ {
        U *p = &v->stack[247];
        *p = local_r[2];
    }
    /* 00e */ {
        U value = r[18];
        local_r[2] = value;
    }
    /* 00f */ {
        U *p = &v->stack[248];
        *p = local_r[2];
    }
    /* 010 */ {
        U value = r[19];
        local_r[2] = value;
    }
    /* 011 */ {
        U *p = &v->stack[249];
        *p = local_r[2];
    }
    /* 012 */ {
        U value = r[21];
        local_r[2] = value;
    }
    /* 013 */ {
        U *p = &v->stack[254];
        *p = r[31];
    }
    /* 014 */ {
        U *p = &v->stack[253];
        *p = r[30];
    }
    /* 015 */ {
        U *p = &v->stack[252];
        *p = r[27];
    }
    /* 016 */ {
        U *p = &v->stack[251];
        *p = r[26];
    }
    /* 017 */ {
        U *p = &v->stack[241];
        *p = local_r[15];
    }
    /* 018 */ {
        U *p = &v->stack[240];
        *p = local_r[14];
    }
    /* 019 */ {
        U *p = &v->stack[239];
        *p = local_r[13];
    }
    /* 01a */ {
        U *p = &v->stack[238];
        *p = local_r[11];
    }
    /* 01b */ {
        U *p = &v->stack[237];
        *p = local_r[10];
    }
    /* 01c */ {
        U *p = &v->stack[236];
        *p = local_r[9];
    }
    /* 01d */ {
        U *p = &v->stack[235];
        *p = local_r[7];
    }
    /* 01e */ {
        U *p = &v->stack[234];
        *p = local_r[6];
    }
    /* 01f */ {
        U *p = &v->stack[233];
        *p = local_r[5];
    }
    /* 020 */ {
        U *p = &v->stack[232];
        *p = local_r[3];
    }
    /* 021 */ {
        U *p = &v->stack[250];
        *p = local_r[2];
    }
    /* 022 */ local_r[2] = v->tiny[0x1b58];
    /* 023 */ local_r[1] = v->dm[0xd3f];
    /* 024 */ local_r[0] = 0x3f7fbe77u;
    /* 025 */ {
        U value = local_r[8];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
        r[20] = value;
    }
    /* 026 */ local_r[14] = 0x3ba3d700u;
    /* 027 */ local_r[15] = 0x3d75c1c0u;
    /* 028 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[15]));
    /* 029 */ v->dm[0xd3f] = local_r[1];
    /* 02a */ local_r[1] = v->dm[0xcf0];
    /* 02b */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 02c */ local_r[0] = v->dm[0xd22];
    /* 02d */ local_r[1] = v->tiny[0x1b59];
    /* 02e */ local_r[10] = rounded(fp(local_r[1]) * fp(local_r[14]));
    /* 02f */ local_r[1] = v->dm[0xcf1];
    /* 030 */ local_r[14] = v->dm[0xd23];
    /* 031 */ local_r[7] = 0x3f7eb852u;
    /* 032 */ local_r[6] = 0x3a831200u;
    /* 033 */ local_r[13] = 0x38d1c000u;
    /* 034 */ local_r[11] = rounded(fp(local_r[14]) * fp(local_r[13]));
    /* 035 */ local_r[14] = 0x3f7ff972u;
    /* 036 */ local_r[14] = rounded(fp(local_r[0]) * fp(local_r[14]));
    /* 037 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[14]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[1] = sum;
    }
    /* 038 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[0] = sum;
    }
    /* 039 */ local_r[2] = rounded(fp(local_r[10]) + fp(local_r[2]));
    /* 03a */ local_r[12] = flags(v, local_r[12]);
    /* 03b */ v->tiny[0x1b58] = local_r[2];
    /* 03c */ take = v->z;
    v->dm[0xcf0] = local_r[0];
    v->dm[0xd22] = local_r[1];
    if (take)
        goto L27f;
    /* 03f */ local_r[2] = local_r[4] + 1;
    /* 040 */ local_r[2] = local_r[2] - local_r[8];
    /* 041 */ local_r[1] = 0x2u;
    /* 042 */ {
        U value = local_r[2];
        local_r[2] = local_r[4] + local_r[1];
        r[36] = value;
    }
    /* 043 */ local_r[2] = local_r[2] - local_r[8];
    /* 044 */ {
        U value = local_r[2];
        local_r[1] = local_r[1] - local_r[2];
        r[35] = value;
    }
    /* 045 */ {
        U value = r[39];
        local_r[0] = local_r[12] - 1;
        local_r[2] = value;
    }
    /* 046 */ {
        U value = local_r[1];
        local_r[2] = shift_word(local_r[0], (int32_t)local_r[2]);
        r[34] = value;
    }
    /* 047 */ r[20] += r[36];
    local_r[2] = flags(v, local_r[2] + 1);
    /* 048 */ r[26] = 0x0u;
    /* 049 */ count_49 = local_r[2];
    if (!count_49 || count_49 > 100000)
        bank_fail(v, "loop", count_49);
L4a:;
    /* 04a */ local_r[2] = v->tiny[0x1b63];
    /* 04b */ local_r[1] = 0x41c64e6du;
    /* 04c */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        local_r[2] = local_r[2] * local_r[1];
        local_r[0] = *p;
    }
    /* 04d */ local_r[1] = 0x3039u;
    /* 04e */ local_r[8] = v->dm[0xcf8];
    /* 04f */ local_r[9] = v->dm[0xcf4];
    /* 050 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        local_r[2] = local_r[2] + local_r[1];
        local_r[7] = *p;
    }
    /* 051 */ {
        U value = r[20];
        local_r[12] = rounded(fp(local_r[9]) * fp(local_r[8]));
        r[31] = value;
    }
    /* 052 */ local_r[1] = v->dm[0xcf9];
    /* 053 */ local_r[6] = rounded(fp(local_r[12]) + fp(local_r[1]));
    /* 054 */ v->tiny[0x1b63] = local_r[2];
    /* 055 */ local_r[1] = 0x7fffu;
    /* 056 */ local_r[2] = local_r[2] >> 16;
    /* 057 */ local_r[2] = local_r[2] & local_r[1];
    /* 058 */ v->tiny[0x1b64] = local_r[2];
    /* 059 */ local_r[2] = rounded((float)(int32_t)local_r[2]);
    /* 05a */ local_r[1] = 0xfffffff1u;
    /* 05b */ local_r[2] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 05c */ local_r[1] = 0x3f000000u;
    /* 05d */ local_r[4] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 05e */ local_r[12] = v->tiny[0x1b61];
    /* 05f */ local_r[2] = v->tiny[0x1b62];
    /* 060 */ local_r[11] = 0x3f800000u;
    /* 061 */ local_r[1] = v->dm[0xcf5];
    /* 062 */ local_r[14] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 063 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 064 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 065 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[6]));
    /* 066 */ local_r[1] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 067 */ local_r[12] = rounded(fp(local_r[9]) * fp(local_r[1]));
    /* 068 */ v->dm[0xcef] = local_r[1];
    /* 069 */ local_r[1] = v->dm[0xcf6];
    /* 06a */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 06b */ local_r[8] = rounded(fp(local_r[6]) * fp(local_r[1]));
    /* 06c */ local_r[15] = 0x3f800000u;
    /* 06d */ local_r[1] = v->dm[0xc6a];
    /* 06e */ local_r[4] = rounded(fp(local_r[8]) + fp(local_r[15]));
    /* 06f */ v->dm[0xcee] = local_r[12];
    /* 070 */ v->dm[0xcf8] = local_r[12];
    /* 071 */ v->tiny[0x1b65] = local_r[8];
    /* 072 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 073 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 074 */ local_r[13] = v->dm[0xd40];
    /* 075 */ local_r[3] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 076 */ local_r[0] = rounded(fp(local_r[13]) * fp(local_r[4]));
    /* 077 */ local_r[7] = 0x3f000000u;
    /* 078 */ local_r[4] = v->tiny[0x1b53];
    /* 079 */ v->tiny[0x1a5a] = local_r[8];
    /* 07a */ local_r[8] = rounded(fp(local_r[3]) * fp(local_r[7]));
    /* 07b */ v->tiny[0x1a5b] = local_r[12];
    /* 07c */ local_r[10] = v->tiny[0x1b54];
    /* 07d */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[4]));
    /* 07e */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 07f */ local_r[12] = rounded(fp(local_r[10]) - fp(local_r[12]));
    /* 080 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 081 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 082 */ local_r[2] = rounded(fp(local_r[14]) + fp(local_r[2]));
    /* 083 */ local_r[0] = rounded(fp(local_r[4]) + fp(local_r[0]));
    /* 084 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 085 */ v->tiny[0x1b62] = local_r[2];
    /* 086 */ local_r[2] = flags(v, local_r[0] & 0x7fffffffu);
    /* 087 */ v->z = fp(local_r[2]) == fp(local_r[13]);
    v->lt = fp(local_r[2]) < fp(local_r[13]);
    /* 088 */ v->dm[0xced] = local_r[6];
    /* 089 */ v->dm[0xcf9] = local_r[6];
    /* 08a */ v->tiny[0x1b54] = local_r[12];
    /* 08b */ v->tiny[0x1b53] = local_r[0];
    /* 08c */ take = !v->lt;
    v->tiny[0x1b5c] = local_r[1];
    v->tiny[0x1a66] = local_r[1];
    if (take)
        goto L98;
    /* 08f */ local_r[2] = v->tiny[0x1b53];
    /* 090 */ local_r[1] = v->tiny[0x1b55];
    /* 091 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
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
    /* 099 */ local_r[2] = v->dm[0xd46];
    /* 09a */ v->tiny[0x1b4a] = local_r[2];
    /* 09b */ local_r[2] = local_r[2] + 1;
    /* 09c */ v->dm[0xd46] = local_r[2];
    /* 09d */ local_r[1] = v->tiny[0x1b53];
    /* 09e */ v->tiny[0x1b55] = local_r[1];
    /* 09f */ local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[15])));
    /* 0a0 */ {
        U value = r[37];
        r[36] = value;
    }
    /* 0a1 */ v->dm[0xd29] = r[36];
    /* 0a2 */ local_r[0] = 0xb99a6u;
    /* 0a3 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 0a4 */ local_r[2] = v->dm[0xd41];
    /* 0a5 */ take = v->lt;
    local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    v->dm[0xce7] = local_r[2];
    if (take)
        goto Lac;
    /* 0a8 */ r[20] = 0xb8086u;
    /* 0a9 */ v->dm[0xd46] = r[20];
    goto Lad;
Lac:;
/* 0ac */
Lad:;
    /* 0ad */ local_r[2] = v->tiny[0x1b4a];
    /* 0ae */ local_r[1] = 0xb8086u;
    /* 0af */ local_r[2] = flags(v, local_r[2] - local_r[1]);
    /* 0b0 */ local_r[1] = v->tiny[0x1b5c];
    /* 0b1 */ r[18] = 0xe0d48u;
    /* 0b2 */ r[16] = 0xb9a5eu;
    /* 0b3 */ local_r[12] = 0x1920u;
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
        local_r[0] = *p;
    }
    /* 0ba */ local_r[0] = local_r[2] - local_r[0];
    /* 0bb */ local_r[0] = flags(v, local_r[0]);
    /* 0bc */ take = !v->lt;
    if (take)
        goto Lbf;
    /* 0bd */ local_r[0] = flags(v, local_r[0] + local_r[12]);
    /* 0be */ goto Lc0;
Lbf:;
/* 0bf */
Lc0:;
    /* 0c0 */ {
        U value = local_r[0];
        r[33] = value;
    }
    /* 0c1 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        local_r[4] = *p;
    }
    /* 0c2 */ {
        U value = local_r[2];
        local_r[8] = rounded(fp(local_r[4]) * fp(local_r[1]));
        r[32] = value;
    }
    /* 0c3 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[2] = local_r[0];
        local_r[14] = *p;
    }
    /* 0c4 */ local_r[8] = flags(v, rounded(fp(local_r[14]) - fp(local_r[8])));
    /* 0c5 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[8];
        r[20] += r[38];
        local_r[4] = rounded(fp(local_r[4]) * fp(local_r[8]));
    }
    /* 0c6 */ {
        U value = local_r[8];
        local_r[4] = flags(v, rounded(fp(local_r[1]) + fp(local_r[4])));
        local_r[1] = value;
    }
    /* 0c7 */ {
        U addr = r[19] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = local_r[4];
    }
    if (--count_b8)
        goto Lb9;
    /* 0c8 */ v->tiny[0x1b50] = local_r[0];
    /* 0c9 */ v->tiny[0x1b5c] = local_r[8];
    /* 0ca */ r[20] = 0xe0ce2u;
    /* 0cb */ local_r[1] = v->tiny[0x1b50];
    /* 0cc */ local_r[2] = v->tiny[0x1b5c];
    /* 0cd */ count_cd = 4;
Lce:;
    /* 0ce */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[0] = *p;
    }
    /* 0cf */ local_r[0] = local_r[1] - local_r[0];
    /* 0d0 */ local_r[0] = flags(v, local_r[0]);
    /* 0d1 */ take = !v->lt;
    if (take)
        goto Ld4;
    /* 0d2 */ local_r[0] = flags(v, local_r[0] + local_r[12]);
    /* 0d3 */ goto Ld5;
Ld4:;
/* 0d4 */
Ld5:;
    /* 0d5 */ {
        U value = local_r[0];
        r[33] = value;
    }
    /* 0d6 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        local_r[4] = *p;
    }
    /* 0d7 */ {
        U value = local_r[1];
        local_r[8] = rounded(fp(local_r[4]) * fp(local_r[2]));
        r[32] = value;
    }
    /* 0d8 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[1] = local_r[0];
        local_r[14] = *p;
    }
    /* 0d9 */ local_r[8] = flags(v, rounded(fp(local_r[14]) - fp(local_r[8])));
    /* 0da */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[8];
        r[20] += r[38];
        local_r[4] = rounded(fp(local_r[4]) * fp(local_r[8]));
    }
    /* 0db */ {
        U value = local_r[8];
        local_r[4] = flags(v, rounded(fp(local_r[2]) + fp(local_r[4])));
        local_r[2] = value;
    }
    /* 0dc */ {
        U addr = r[19] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = local_r[4];
    }
    if (--count_cd)
        goto Lce;
    /* 0dd */ v->tiny[0x1b5e] = local_r[8];
    /* 0de */ v->tiny[0x1b4f] = local_r[0];
    /* 0df */ v->dm[0xd27] = r[36];
    /* 0e0 */ v->dm[0xd28] = r[36];
    /* 0e1 */ local_r[2] = v->dm[0xceb];
    /* 0e2 */ local_r[2] = local_r[2] + 1;
    /* 0e3 */ local_r[1] = v->dm[0xce5];
    /* 0e4 */ local_r[12] = v->dm[0xcf2];
    /* 0e5 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 0e6 */ v->tiny[0x1b5c] = local_r[1];
    /* 0e7 */ local_r[1] = v->dm[0xcec];
    /* 0e8 */ local_r[12] = 0x20000u;
    /* 0e9 */ local_r[1] = flags(v, local_r[1] + local_r[12]);
    /* 0ea */ v->z = local_r[2] == local_r[1];
    v->lt = local_r[2] < local_r[1];
    /* 0eb */ take = v->lt;
    v->dm[0xceb] = local_r[2];
    v->tiny[0x1b50] = local_r[0];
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
    /* 0f8 */ local_r[2] = v->dm[0xd44];
    /* 0f9 */ local_r[0] = v->dm[0xcec];
    /* 0fa */ {
        U value = r[20];
        local_r[4] = rounded(fp(local_r[11]) - fp(local_r[2]));
        local_r[1] = value;
    }
    /* 0fb */ r[44] = v->tiny[0x1b5c];
    /* 0fc */ local_r[12] = v->tiny[0x1a78];
    /* 0fd */ {
        U value = local_r[2];
        local_r[1] = flags(v, local_r[1] - local_r[0]);
        r[82] = value;
        local_s[2] = value;
    }
    /* 0fe */ r[16] = 0xb9a78u;
    /* 0ff */ r[17] = 0xb9b0eu;
    /* 100 */ local_s[15] = r[95] = 0x3f800000u;
    /* 101 */ v->tiny[0x1b4a] = r[20];
    /* 102 */ {
        U value = local_r[4];
        r[84] = value;
        local_s[4] = value;
    }
    /* 103 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[44];
    }
    /* 104 */ {
        U value = local_r[12];
        r[92] = value;
        local_s[12] = value;
    }
    /* 105 */ v->tiny[0x1b52] = local_r[1];
    /* 106 */ v->simd = 1;
    /* 107 */ {
        U value = r[16];
        r[20] = value;
    }
    /* 108 */ {
        U addr = r[17];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[17] += r[37];
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 109 */ {
        U value = r[28];
        local_r[0] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_s[0] = rounded(fp(local_s[2]) * fp(local_s[1]));
        r[18] = value;
    }
    /* 10a */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 10b */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[1] = rounded(fp(local_r[1]) - fp(local_r[12]));
        local_s[1] = rounded(fp(local_s[1]) - fp(local_s[12]));
        local_r[8] = *p;
        local_s[8] = *q;
    }
    /* 10c */ {
        U value = r[17];
        local_r[1] = rounded(fp(local_r[1]) + fp(local_r[15]));
        local_s[1] = rounded(fp(local_s[1]) + fp(local_s[15]));
        r[19] = value;
    }
    /* 10d */ {
        U value = r[29];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[14] = rounded(fp(local_r[1]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[8]) - fp(local_s[12]));
            local_s[14] = rounded(fp(local_s[1]) * fp(local_s[4]));
            local_s[1] = sum;
        }
        r[21] = value;
    }
    /* 10e */ local_r[8] = rounded(fp(local_r[0]) + fp(local_r[14]));
    local_s[8] = flags(v, rounded(fp(local_s[0]) + fp(local_s[14])));
    /* 10f */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[8];
        *q = local_s[8];
        r[19] += 2;
        local_r[0] = fix_signed(truncf(fp(local_r[8])));
        local_s[0] = flags(v, fix_signed(truncf(fp(local_s[8]))));
    }
    /* 110 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[0];
        *q = local_s[0];
        r[18] += 2;
        local_r[14] = rounded((float)(int32_t)local_r[0]);
        local_s[14] = flags(v, rounded((float)(int32_t)local_s[0]));
    }
    /* 111 */ count_111 = 23;
L112:;
    /* 112 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[1] = rounded(fp(local_r[1]) + fp(local_r[15]));
        local_s[1] = flags(v, rounded(fp(local_s[1]) + fp(local_s[15])));
        local_r[10] = *p;
        local_s[10] = *q;
    }
    /* 113 */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[19] += r[37];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[14]));
            local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[8]) - fp(local_s[14]));
            local_s[0] = rounded(fp(local_s[1]) * fp(local_s[4]));
            local_s[1] = flags(v, sum);
        }
        local_r[7] = *p;
        local_s[7] = *q;
    }
    /* 114 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
            local_r[8] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[10]) - fp(local_s[12]));
            local_s[8] = rounded(fp(local_s[2]) * fp(local_s[7]));
            local_s[1] = sum;
        }
    }
    /* 115 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[0]));
    local_s[8] = flags(v, rounded(fp(local_s[8]) + fp(local_s[0])));
    /* 116 */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[8];
        *q = local_s[8];
        r[19] += 2;
        local_r[0] = fix_signed(truncf(fp(local_r[8])));
        local_s[0] = flags(v, fix_signed(truncf(fp(local_s[8]))));
    }
    /* 117 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[0];
        *q = local_s[0];
        r[18] += 2;
        local_r[14] = rounded((float)(int32_t)local_r[0]);
        local_s[14] = flags(v, rounded((float)(int32_t)local_s[0]));
    }
    if (--count_111)
        goto L112;
    /* 118 */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[19] += r[37];
        local_r[0] = rounded(fp(local_r[1]) + fp(local_r[15]));
        local_s[0] = rounded(fp(local_s[1]) + fp(local_s[15]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 119 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[14]));
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    {
        U sum = rounded(fp(local_s[8]) - fp(local_s[14]));
        local_s[0] = rounded(fp(local_s[0]) * fp(local_s[4]));
        local_s[12] = flags(v, sum);
    }
    /* 11a */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[12];
        *q = local_s[12];
        r[21] += 2;
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_s[2] = rounded(fp(local_s[2]) * fp(local_s[1]));
    }
    /* 11b */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    local_s[2] = flags(v, rounded(fp(local_s[2]) + fp(local_s[0])));
    /* 11c */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[19] += 2;
        local_r[1] = fix_signed(truncf(fp(local_r[2])));
        local_s[1] = flags(v, fix_signed(truncf(fp(local_s[2]))));
    }
    /* 11d */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[18] += 2;
        local_r[1] = rounded((float)(int32_t)local_r[1]);
        local_s[1] = rounded((float)(int32_t)local_s[1]);
    }
    /* 11e */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    local_s[2] = flags(v, rounded(fp(local_s[2]) - fp(local_s[1])));
    /* 11f */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 120 */ v->simd = 0;
    /* 121 */
    /* 122 */ r[36] = v->tiny[0x1b5f];
    /* 123 */ local_r[1] = v->tiny[0x1b60];
    /* 124 */ {
        U value = r[36];
        local_r[2] = value;
    }
    /* 125 */ v->z = (int32_t)local_r[2] == (int32_t)local_r[1];
    v->lt = (int32_t)local_r[2] < (int32_t)local_r[1];
    /* 126 */ take = !v->lt;
    if (take)
        goto L14d;
    /* 127 */ r[16] += r[36];
    /* 128 */ local_r[14] = v->dm[0xce7];
    /* 129 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        local_r[2] = *p;
    }
    /* 12a */ r[17] += r[36];
    local_r[2] = rounded(fp(local_r[2]) + fp(local_r[14]));
    /* 12b */ local_r[0] = v->tiny[0x1a78];
    /* 12c */ {
        U value = r[28];
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[0])));
        r[21] = value;
    }
    /* 12d */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        local_r[1] = rounded(fp(local_r[2]) + fp(local_r[15]));
        local_r[12] = *p;
    }
    /* 12e */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[2] = value;
    }
    /* 12f */ local_r[1] = v->dm[0xd44];
    /* 130 */ r[21] += r[36];
    local_r[12] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 131 */ {
        U value = r[29];
        local_r[8] = flags(v, rounded(fp(local_r[8]) + fp(local_r[12])));
        r[20] = value;
    }
    /* 132 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = local_r[8];
        r[17] += r[38];
        local_r[12] = flags(v, fix_signed(truncf(fp(local_r[8]))));
    }
    /* 133 */ local_r[13] = v->tiny[0x1b60];
    /* 134 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[12];
        r[21] += r[38];
        local_r[2] = local_r[13] - local_r[2];
    }
    /* 135 */ r[20] += r[36];
    local_r[12] = rounded((float)(int32_t)local_r[12]);
    /* 136 */ local_r[13] = flags(v, local_r[2] - 1);
    /* 137 */ take = v->z;
    if (take)
        goto L14b;
    /* 138 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        local_r[2] = *p;
    }
    /* 139 */ local_r[13] = flags(v, local_r[13] - 1);
    /* 13a */ take = v->z;
    local_r[2] = rounded(fp(local_r[2]) + fp(local_r[14]));
    local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[0])));
    if (take)
        goto L145;
    /* 13d */ count_13d = local_r[13];
    if (!count_13d || count_13d > 100000)
        bank_fail(v, "loop", count_13d);
L13e:;
    /* 13e */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[15])));
        local_r[10] = *p;
    }
    /* 13f */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[2] = flags(v, sum);
        }
        local_r[7] = *p;
    }
    /* 140 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[20] += r[38];
        {
            U sum = rounded(fp(local_r[10]) + fp(local_r[14]));
            local_r[2] = rounded(fp(local_r[1]) * fp(local_r[7]));
            local_r[13] = sum;
        }
    }
    /* 141 */ local_r[8] = flags(v, rounded(fp(local_r[12]) + fp(local_r[2])));
    /* 142 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = local_r[8];
        r[17] += r[38];
        local_r[2] = flags(v, fix_signed(truncf(fp(local_r[8]))));
    }
    /* 143 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[21] += r[38];
        local_r[12] = rounded((float)(int32_t)local_r[2]);
    }
    /* 144 */ local_r[2] = flags(v, rounded(fp(local_r[13]) - fp(local_r[0])));
    if (--count_13d)
        goto L13e;
L145:;
    /* 145 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        local_r[2] = rounded(fp(local_r[2]) + fp(local_r[15]));
        local_r[7] = *p;
    }
    /* 146 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[0] = flags(v, sum);
    }
    /* 147 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[0];
        r[20] += r[38];
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    }
    /* 148 */ local_r[8] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 149 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = local_r[8];
        r[17] += r[38];
        local_r[2] = flags(v, fix_signed(truncf(fp(local_r[8]))));
    }
    /* 14a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[21] += r[38];
        local_r[12] = flags(v, rounded((float)(int32_t)local_r[2]));
    }
L14b:;
    /* 14b */ local_r[2] = flags(v, rounded(fp(local_r[8]) - fp(local_r[12])));
    /* 14c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[20] += r[38];
    }
L14d:;
    /* 14d */ {
        U value = r[28];
        r[19] = value;
    }
    /* 14e */ v->dm[0xd45] = r[37];
    /* 14f */ local_r[10] = v->tiny[0x1b52];
    /* 150 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        local_r[1] = *p;
    }
    /* 151 */ local_r[14] = 0x1ffffu;
    /* 152 */ {
        U value = r[29];
        local_r[1] = flags(v, local_r[10] - local_r[1]);
        r[18] = value;
    }
    /* 153 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        local_r[12] = local_r[1] & local_r[14];
        local_r[1] = *p;
    }
    /* 154 */ {
        U value = local_r[12];
        local_r[12] = flags(v, local_r[12] + 1);
        r[36] = value;
    }
    /* 155 */ r[17] = v->dm[0xcec];
    /* 156 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[8] = local_r[12] & local_r[14];
        local_r[13] = *p;
    }
    /* 157 */ {
        U value = local_r[8];
        local_r[8] = flags(v, rounded(fp(local_r[11]) - fp(local_r[13])));
        r[33] = value;
    }
    /* 158 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[1] = flags(v, local_r[10] - local_r[1]);
        local_r[9] = *p;
    }
    /* 159 */ r[20] = 0xe0d4cu;
    /* 15a */ {
        U addr = r[17] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[9] = rounded(fp(local_r[9]) * fp(local_r[13]));
        local_r[13] = *p;
    }
    /* 15b */ r[21] = 0xe0d7eu;
    /* 15c */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[8] = rounded(fp(local_r[13]) * fp(local_r[8]));
        local_r[12] = *p;
    }
    /* 15d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[8] = flags(v, rounded(fp(local_r[9]) + fp(local_r[8])));
        local_r[9] = *p;
    }
    /* 15e */ local_r[2] = v->dm[0xd28];
    /* 15f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[1] = local_r[1] & local_r[14];
        local_r[13] = *p;
    }
    /* 160 */ local_r[8] = rounded(fp(local_r[8]) * fp(local_r[9]));
    /* 161 */ local_r[15] = v->dm[0xd27];
    /* 162 */ local_r[4] = rounded(fp(local_r[11]) - fp(local_r[12]));
    /* 163 */ local_r[2] = local_r[2] ^ 0x80000000u;
    /* 164 */ local_r[0] = flags(v, local_r[1] + 1);
    /* 165 */ local_r[8] = rounded(fp(local_r[8]) * fp(local_r[13]));
    /* 166 */ count_166 = 48;
L167:;
    /* 167 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        local_r[13] = rounded(fp(local_r[8]) + fp(local_r[2]));
        local_r[9] = *p;
    }
    /* 168 */ {
        U value = local_r[1];
        local_r[2] = local_r[0] & local_r[14];
        r[36] = value;
    }
    /* 169 */ {
        U value = local_r[2];
        local_r[2] = local_r[10] - local_r[9];
        r[33] = value;
    }
    /* 16a */ local_r[1] = flags(v, local_r[2] & local_r[14]);
    /* 16b */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[0] = flags(v, local_r[1] + 1);
        local_r[2] = *p;
    }
    /* 16c */ {
        U addr = r[17] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[12]));
        local_r[2] = *p;
    }
    /* 16d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
            local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[15] = flags(v, sum);
        }
        local_r[4] = *p;
    }
    /* 16e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[2] = flags(v, rounded(fp(local_r[12]) + fp(local_r[2])));
        local_r[12] = *p;
    }
    /* 16f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[12]));
        local_r[12] = *p;
    }
    /* 170 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[4] = sum;
    }
    /* 171 */ local_r[2] = flags(v, local_r[13] ^ 0x80000000u);
    if (--count_166)
        goto L167;
    /* 172 */ {
        U value = local_r[1];
        local_r[1] = local_r[0] & local_r[14];
        r[36] = value;
    }
    /* 173 */ v->tiny[0x1b51] = local_r[1];
    /* 174 */ {
        U value = local_r[1];
        local_r[2] = flags(v, rounded(fp(local_r[8]) + fp(local_r[2])));
        r[33] = value;
    }
    /* 175 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[13] = flags(v, local_r[2] ^ 0x80000000u);
        local_r[2] = *p;
    }
    /* 176 */ local_r[14] = v->dm[0xd22];
    /* 177 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[12]));
        local_r[1] = *p;
    }
    /* 178 */ {
        U addr = r[17] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[10] = flags(v, rounded(fp(local_r[11]) - fp(local_r[14])));
        local_r[0] = *p;
    }
    /* 179 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
            local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
            local_r[8] = sum;
        }
        local_r[12] = *p;
    }
    /* 17a */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 17b */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 17c */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 17d */ v->tiny[0x1b5e] = local_r[2];
    /* 17e */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[13]));
    /* 17f */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[8]));
    /* 180 */ v->dm[0xd28] = local_r[2];
    /* 181 */ v->dm[0xd27] = local_r[1];
    /* 182 */ local_r[2] = v->tiny[0x1b5e];
    /* 183 */ v->dm[0xce6] = local_r[2];
    /* 184 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[10]));
    /* 185 */ local_r[0] = v->dm[0xce9];
    /* 186 */ v->tiny[0x1b4c] = local_r[0];
    /* 187 */ local_r[0] = local_r[0] + 1;
    /* 188 */ v->dm[0xce9] = local_r[0];
    /* 189 */ r[20] = v->dm[0xd28];
    /* 18a */ v->dm[0xce1] = r[20];
    /* 18b */ local_r[12] = v->dm[0xd21];
    /* 18c */ local_r[12] = rounded(fp(local_r[14]) * fp(local_r[12]));
    /* 18d */ local_r[1] = rounded(fp(local_r[12]) + fp(local_r[1]));
    /* 18e */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 18f */ v->dm[0xd21] = local_r[1];
    /* 190 */ local_r[1] = v->dm[0xcea];
    /* 191 */ local_r[12] = 0x40000u;
    /* 192 */ local_r[1] = flags(v, local_r[1] + local_r[12]);
    /* 193 */ v->z = local_r[0] == local_r[1];
    v->lt = local_r[0] < local_r[1];
    /* 194 */ r[20] = v->dm[0xd27];
    /* 195 */ v->tiny[0x1b57] = r[20];
    /* 196 */ v->dm[0xce0] = r[20];
    /* 197 */ local_r[1] = v->dm[0xcf0];
    /* 198 */ take = v->lt;
    local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    v->dm[0xcf2] = local_r[2];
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
    /* 1a2 */ local_r[3] = v->tiny[0x1b57];
    /* 1a3 */ local_r[2] = 0x3e4ccccdu;
    /* 1a4 */ r[16] = 0xe0d2eu;
    /* 1a5 */ {
        U value = r[18];
        local_r[9] = rounded(fp(local_r[3]) * fp(local_r[2]));
        r[28] = value;
    }
    /* 1a6 */ {
        U value = r[19];
        r[29] = value;
    }
    /* 1a7 */ local_r[5] = v->dm[0xd1a];
    /* 1a8 */ local_r[6] = v->dm[0xd1b];
    /* 1a9 */ local_r[7] = v->dm[0xd1c];
    /* 1aa */ local_r[0] = v->dm[0xd1d];
    /* 1ab */ local_r[10] = v->dm[0xd1e];
    /* 1ac */ local_r[14] = v->dm[0xcea];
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
        local_r[2] = *p;
    }
    /* 1b6 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[5]));
        local_r[13] = *p;
    }
    /* 1b7 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[37];
        local_r[1] = *p;
    }
    /* 1b8 */ {
        U value = r[44];
        local_r[15] = flags(v, rounded(fp(local_r[9]) + fp(local_r[1])));
        r[16] = value;
    }
    /* 1b9 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        local_r[12] = flags(v, rounded(fp(local_r[8]) + fp(local_r[15])));
        local_r[1] = *p;
    }
    /* 1ba */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[20] += r[38];
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[6]));
    }
    /* 1bb */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        local_r[8] = flags(v, rounded(fp(local_r[8]) + fp(local_r[12])));
        local_r[1] = *p;
    }
    /* 1bc */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = local_r[15];
        r[17] += r[38];
        local_r[1] = flags(v, rounded((float)(int32_t)local_r[1]));
    }
    /* 1bd */ local_r[4] = 0x40000000u;
    /* 1be */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[4] = *p;
    }
    /* 1bf */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[13];
        r[19] += r[38];
        local_r[12] = rounded(fp(local_r[13]) * fp(local_r[7]));
    }
    /* 1c0 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 1c1 */ {
        U value = r[18];
        local_r[2] = fix_signed(truncf(fp(local_r[1])));
        local_r[1] = value;
    }
    /* 1c2 */ local_r[12] = flags(v, rounded(fp(local_r[12]) - fp(local_r[8])));
    /* 1c3 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[12];
        r[21] += r[38];
        local_r[2] = flags(v, local_r[1] - local_r[2]);
    }
    /* 1c4 */ {
        U value = r[21];
        v->z = local_r[2] == local_r[14];
        v->lt = local_r[2] < local_r[14];
        r[27] = value;
    }
    /* 1c5 */ take = !v->lt;
    {
        U value = local_r[2];
        local_r[2] = rounded(fp(local_r[12]) * fp(local_r[10]));
        r[21] = value;
    }
    {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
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
        local_r[2] = *p;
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
        *p = local_r[2];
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
    /* 1d8 */ local_r[2] = v->dm[0xd19];
    /* 1d9 */ local_r[12] = v->tiny[0x1b53];
    /* 1da */ local_r[4] = 0x3dcccccdu;
    /* 1db */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_r[0] = sum;
    }
    /* 1dc */ local_r[2] = v->dm[0xd11];
    /* 1dd */ local_r[8] = rounded(fp(local_r[3]) * fp(local_r[4]));
    /* 1de */ local_r[12] = v->dm[0xd3d];
    /* 1df */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[5]));
    /* 1e0 */ v->dm[0xd19] = local_r[2];
    /* 1e1 */ local_r[2] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 1e2 */ local_r[8] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 1e3 */ v->dm[0xd11] = local_r[2];
    /* 1e4 */ local_r[2] = v->dm[0xd01];
    /* 1e5 */ {
        U value = r[39];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
            local_r[12] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[1] = sum;
        }
        local_r[8] = value;
    }
    /* 1e6 */ local_r[15] = rounded(fp(local_r[1]) - fp(local_r[12]));
    /* 1e7 */ local_r[1] = v->dm[0xd09];
    /* 1e8 */ v->dm[0xd09] = local_r[2];
    /* 1e9 */ local_r[2] = v->dm[0xd41];
    /* 1ea */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 1eb */ local_r[12] = v->dm[0xd35];
    /* 1ec */ local_r[8] = rounded(ldexpf(fp(local_r[0]), (int)local_r[8]));
    /* 1ed */ v->tiny[0x1b4c] = r[30];
    /* 1ee */ local_r[0] = rounded((float)(int32_t)local_r[12]);
    /* 1ef */ local_r[7] = 0x40000000u;
    /* 1f0 */ r[20] = v->tiny[0x1b4c];
    /* 1f1 */ {
        U value = r[20];
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[7]));
        local_r[2] = value;
    }
    /* 1f2 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 1f3 */ local_r[2] = local_r[2] - local_r[0];
    /* 1f4 */ local_r[0] = fix_signed(truncf(fp(local_r[8])));
    /* 1f5 */ local_r[4] = v->dm[0xd1d];
    /* 1f6 */ local_r[12] = rounded((float)(int32_t)local_r[0]);
    /* 1f7 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 1f8 */ local_r[2] = local_r[2] - local_r[0];
    /* 1f9 */ v->tiny[0x1b4e] = local_r[0];
    /* 1fa */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 1fb */ local_r[0] = flags(v, rounded(fp(local_r[8]) - fp(local_r[12])));
    /* 1fc */ v->z = local_r[2] == local_r[14];
    v->lt = local_r[2] < local_r[14];
    /* 1fd */ v->tiny[0x1b4d] = local_r[0];
    /* 1fe */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[10]));
    /* 1ff */ v->dm[0xd01] = local_r[1];
    /* 200 */ v->dm[0xd3e] = local_r[8];
    /* 201 */ v->tiny[0x1b4b] = local_r[2];
    /* 202 */ v->tiny[0x1b5e] = local_r[0];
    /* 203 */ take = !v->lt;
    v->tiny[0x1b5c] = local_r[0];
    {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[0];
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
        local_r[2] = value;
    }
    /* 20d */ local_r[2] = flags(v, local_r[2] - 1);
    /* 20e */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = local_r[2] == local_r[14];
        v->lt = local_r[2] < local_r[14];
        local_r[1] = *p;
    }
    /* 20f */ take = !v->lt;
    v->tiny[0x1b4b] = local_r[2];
    v->tiny[0x1b49] = local_r[1];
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
    /* 218 */ local_r[1] = v->tiny[0x1b42];
    /* 219 */ local_r[0] = v->tiny[0x1b43];
    /* 21a */ local_r[14] = v->tiny[0x1b4d];
    /* 21b */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(local_r[1]) + fp(local_r[0]));
            local_r[0] = rounded(fp(local_r[1]) - fp(local_r[0]));
            local_r[10] = sum;
        }
        local_r[3] = *p;
    }
    /* 21c */ local_r[1] = v->tiny[0x1b44];
    /* 21d */ local_r[12] = v->tiny[0x1b49];
    /* 21e */ local_r[2] = rounded(fp(local_r[11]) - fp(local_r[14]));
    /* 21f */ local_r[15] = v->tiny[0x1b45];
    /* 220 */ {
        U sum = rounded(fp(local_r[0]) + fp(local_r[1]));
        local_r[0] = rounded(fp(local_r[0]) - fp(local_r[1]));
        local_r[7] = sum;
    }
    /* 221 */ local_r[13] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 222 */ local_r[14] = rounded(fp(local_r[14]) * fp(local_r[3]));
    /* 223 */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[1]));
        local_r[10] = rounded(fp(local_r[10]) - fp(local_r[1]));
        local_r[1] = sum;
    }
    /* 224 */ local_r[5] = v->tiny[0x1b46];
    /* 225 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[15]));
    /* 226 */ local_r[13] = rounded(fp(local_r[13]) + fp(local_r[14]));
    /* 227 */ local_r[14] = rounded(fp(local_r[7]) - fp(local_r[15]));
    /* 228 */ local_r[7] = rounded(fp(local_r[1]) + fp(local_r[15]));
    /* 229 */ local_r[6] = v->tiny[0x1b47];
    /* 22a */ {
        U sum = rounded(fp(local_r[0]) + fp(local_r[5]));
        local_r[1] = rounded(fp(local_r[0]) - fp(local_r[5]));
        local_r[0] = sum;
    }
    /* 22b */ local_r[9] = v->tiny[0x1b48];
    /* 22c */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[6]));
    /* 22d */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[9]));
    /* 22e */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[13]));
    /* 22f */ v->dm[0xd3d] = local_r[1];
    /* 230 */ local_r[1] = rounded(fp(local_r[0]) - fp(local_r[6]));
    /* 231 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[9]));
    /* 232 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[13]));
    /* 233 */ v->dm[0xd39] = local_r[1];
    /* 234 */ {
        U sum = rounded(fp(local_r[7]) + fp(local_r[5]));
        local_r[1] = rounded(fp(local_r[7]) - fp(local_r[5]));
        local_r[0] = sum;
    }
    /* 235 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[6]));
    /* 236 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[9]));
    /* 237 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[13]));
    /* 238 */ v->dm[0xd3a] = local_r[1];
    /* 239 */ local_r[1] = rounded(fp(local_r[0]) + fp(local_r[6]));
    /* 23a */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[9]));
    /* 23b */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[13]));
    /* 23c */ v->dm[0xd36] = local_r[1];
    /* 23d */ {
        U sum = rounded(fp(local_r[14]) + fp(local_r[5]));
        local_r[0] = rounded(fp(local_r[14]) - fp(local_r[5]));
        local_r[1] = sum;
    }
    /* 23e */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[6]));
    /* 23f */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[9]));
    /* 240 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[6]));
    /* 241 */ r[20] = 0xb9b42u;
    /* 242 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[13]));
    /* 243 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[9]));
    /* 244 */ v->dm[0xd37] = local_r[1];
    /* 245 */ local_r[0] = flags(v, rounded(fp(local_r[0]) + fp(local_r[13])));
    /* 246 */ v->tiny[0x1b49] = local_r[13];
    /* 247 */ local_r[4] = 0xbf800000u;
    /* 248 */ local_r[1] = 0xbf800000u;
    /* 249 */ v->dm[0xd3b] = local_r[0];
    /* 24a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        {
            U sum = rounded(fp(local_r[10]) - fp(local_r[15]));
            local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
            local_r[10] = sum;
        }
        local_r[0] = *p;
    }
    /* 24b */ local_r[2] = v->tiny[0x1b5a];
    /* 24c */ local_r[7] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 24d */ local_r[15] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 24e */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[5]));
        local_r[7] = rounded(fp(local_r[10]) - fp(local_r[5]));
        local_r[10] = sum;
    }
    /* 24f */ local_r[7] = rounded(fp(local_r[7]) - fp(local_r[6]));
    /* 250 */ local_r[10] = rounded(fp(local_r[10]) + fp(local_r[6]));
    /* 251 */ local_r[7] = rounded(fp(local_r[7]) + fp(local_r[9]));
    /* 252 */ r[19] = 0xe0d36u;
    /* 253 */ r[21] = 0xb9a68u;
    /* 254 */ local_r[10] = rounded(fp(local_r[10]) - fp(local_r[9]));
    /* 255 */ {
        U value = local_r[0];
        local_r[9] = flags(v, rounded(fp(local_r[7]) + fp(local_r[13])));
        local_r[7] = value;
    }
    /* 256 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[13] = flags(v, rounded(fp(local_r[10]) - fp(local_r[13])));
        local_r[14] = *p;
    }
    /* 257 */ v->dm[0xd3c] = local_r[9];
    /* 258 */ v->dm[0xd38] = local_r[13];
    /* 259 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        local_r[13] = *p;
    }
    /* 25a */ local_r[14] = rounded(fp(local_r[14]) * fp(local_r[13]));
    /* 25b */ local_r[8] = v->dm[0xce0];
    /* 25c */ local_r[12] = v->dm[0xce1];
    /* 25d */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[14];
        r[19] += r[38];
    }
    /* 25e */ count_25e = 7;
L25f:;
    /* 25f */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
            local_r[10] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[8] = flags(v, sum);
        }
        local_r[7] = *p;
    }
    /* 260 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        {
            U sum = rounded(fp(local_r[10]) + fp(local_r[12]));
            local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
            local_r[12] = flags(v, sum);
        }
        local_r[0] = *p;
    }
    /* 261 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        local_r[14] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[15] = *p;
    }
    /* 262 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[15]));
    /* 263 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[0];
        r[19] += r[38];
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[14]));
    }
    if (--count_25e)
        goto L25f;
    /* 264 */ {
        U value = r[31];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
            local_r[0] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[2] = sum;
        }
        r[20] = value;
    }
    /* 265 */ v->dm[0xce0] = local_r[2];
    /* 266 */ local_r[2] = rounded(fp(local_r[0]) + fp(local_r[12]));
    /* 267 */ v->dm[0xce1] = local_r[2];
    /* 268 */ local_r[2] = v->dm[0xd1f];
    /* 269 */ local_r[0] = v->dm[0xd25];
    /* 26a */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 26b */ local_r[3] = rounded(fp(local_r[11]) - fp(local_r[2]));
    /* 26c */ local_r[0] = v->dm[0xce0];
    /* 26d */ local_r[8] = rounded(fp(local_r[3]) * fp(local_r[0]));
    /* 26e */ local_r[0] = v->dm[0xd26];
    /* 26f */ local_r[4] = v->dm[0xce1];
    /* 270 */ local_r[15] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 271 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 272 */ local_r[0] = v->tiny[0x1b58];
    /* 273 */ local_r[4] = 0x3f000000u;
    /* 274 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = flags(v, sum);
    }
    /* 275 */ v->dm[0xd25] = local_r[2];
    /* 276 */ v->dm[0xce0] = local_r[2];
    /* 277 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 278 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        local_r[0] = rounded(fp(local_r[12]) * fp(local_r[0]));
    }
    /* 279 */ v->dm[0xd2d] = local_r[1];
    /* 27a */ v->dm[0xd26] = local_r[12];
    /* 27b */ v->dm[0xce1] = local_r[12];
    /* 27c */ v->tiny[0x1b40] = local_r[2];
    /* 27d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[0];
        r[20] += r[35];
    }
    /* 27e */ v->tiny[0x1b41] = local_r[0];
    if (--count_49)
        goto L4a;
L27f:;
    /* 27f */ {
        U *p = &v->stack[242];
        r[32] = *p;
    }
    /* 280 */ {
        U *p = &v->stack[243];
        r[33] = *p;
    }
    /* 281 */ {
        U *p = &v->stack[244];
        r[34] = *p;
    }
    /* 282 */ {
        U *p = &v->stack[245];
        r[35] = *p;
    }
    /* 283 */ {
        U *p = &v->stack[246];
        r[16] = *p;
    }
    /* 284 */ {
        U *p = &v->stack[247];
        r[17] = *p;
    }
    /* 285 */ {
        U *p = &v->stack[248];
        r[18] = *p;
    }
    /* 286 */ {
        U *p = &v->stack[249];
        r[19] = *p;
    }
    /* 287 */ {
        U *p = &v->stack[250];
        r[21] = *p;
    }
    /* 288 */ {
        U *p = &v->stack[251];
        r[26] = *p;
    }
    /* 289 */ {
        U *p = &v->stack[252];
        r[27] = *p;
    }
    /* 28a */ {
        U *p = &v->stack[253];
        r[30] = *p;
    }
    /* 28b */ {
        U *p = &v->stack[254];
        r[31] = *p;
    }
    /* 28c */ {
        U *p = &v->stack[232];
        local_r[3] = *p;
    }
    /* 28d */ {
        U *p = &v->stack[233];
        local_r[5] = *p;
    }
    /* 28e */ {
        U *p = &v->stack[234];
        local_r[6] = *p;
    }
    /* 28f */ {
        U *p = &v->stack[235];
        local_r[7] = *p;
    }
    /* 290 */ {
        U *p = &v->stack[236];
        local_r[9] = *p;
    }
    /* 291 */ {
        U *p = &v->stack[237];
        local_r[10] = *p;
    }
    /* 292 */ {
        U *p = &v->stack[238];
        local_r[11] = *p;
    }
    /* 293 */ {
        U *p = &v->stack[239];
        local_r[13] = *p;
    }
    /* 294 */ {
        U *p = &v->stack[240];
        local_r[14] = *p;
    }
    /* 295 */ {
        U *p = &v->stack[241];
        local_r[15] = *p;
    }
    /* 296 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 297 */ v->pc = 665;
    memcpy(r, local_r, sizeof local_r);
    memcpy(s, local_s, sizeof local_s);
    return;
}
