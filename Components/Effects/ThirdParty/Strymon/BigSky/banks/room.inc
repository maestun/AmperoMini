/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void room_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_178, count_1d8, count_20a, count_33b;
    bank_start(v, IN, OUT, 16);
    U local_r[16];
    memcpy(local_r, r, sizeof local_r);
    U local_s[16];
    memcpy(local_s, s, sizeof local_s);
    /* 009 */ r[23] += 0xffffffdeu;
    /* 00a */ {
        U value = r[33];
        local_r[0] = local_r[4];
        local_r[2] = value;
    }
    /* 00b */ {
        U *p = &v->stack[231];
        *p = local_r[2];
    }
    /* 00c */ {
        U value = r[34];
        local_r[2] = value;
    }
    /* 00d */ {
        U *p = &v->stack[232];
        *p = local_r[2];
    }
    /* 00e */ {
        U value = r[35];
        local_r[2] = value;
    }
    /* 00f */ {
        U *p = &v->stack[233];
        *p = local_r[2];
    }
    /* 010 */ {
        U value = r[16];
        local_r[2] = value;
    }
    /* 011 */ {
        U *p = &v->stack[237];
        *p = local_r[2];
    }
    /* 012 */ {
        U value = r[17];
        local_r[2] = value;
    }
    /* 013 */ {
        U *p = &v->stack[238];
        *p = local_r[2];
    }
    /* 014 */ {
        U value = r[18];
        local_r[2] = value;
    }
    /* 015 */ {
        U *p = &v->stack[239];
        *p = local_r[2];
    }
    /* 016 */ {
        U value = r[19];
        local_r[2] = value;
    }
    /* 017 */ {
        U *p = &v->stack[240];
        *p = local_r[2];
    }
    /* 018 */ {
        U value = r[21];
        local_r[2] = value;
    }
    /* 019 */ {
        U *p = &v->stack[230];
        *p = local_r[15];
    }
    /* 01a */ {
        U *p = &v->stack[229];
        *p = local_r[14];
    }
    /* 01b */ {
        U *p = &v->stack[228];
        *p = local_r[13];
    }
    /* 01c */ {
        U *p = &v->stack[227];
        *p = local_r[11];
    }
    /* 01d */ {
        U *p = &v->stack[226];
        *p = local_r[10];
    }
    /* 01e */ {
        U *p = &v->stack[224];
        *p = local_r[7];
    }
    /* 01f */ {
        U *p = &v->stack[247];
        *p = r[31];
    }
    /* 020 */ {
        U *p = &v->stack[246];
        *p = r[30];
    }
    /* 021 */ {
        U *p = &v->stack[245];
        *p = r[27];
    }
    /* 022 */ {
        U *p = &v->stack[244];
        *p = r[26];
    }
    /* 023 */ {
        U *p = &v->stack[243];
        *p = r[25];
    }
    /* 024 */ {
        U *p = &v->stack[242];
        *p = r[24];
    }
    /* 025 */ {
        U *p = &v->stack[236];
        *p = r[43];
    }
    /* 026 */ {
        U *p = &v->stack[235];
        *p = r[42];
    }
    /* 027 */ {
        U *p = &v->stack[234];
        *p = r[41];
    }
    /* 028 */ {
        U *p = &v->stack[225];
        *p = local_r[9];
    }
    /* 029 */ {
        U *p = &v->stack[223];
        *p = local_r[6];
    }
    /* 02a */ {
        U *p = &v->stack[222];
        *p = local_r[5];
    }
    /* 02b */ {
        U *p = &v->stack[221];
        *p = local_r[3];
    }
    /* 02c */ {
        U *p = &v->stack[241];
        *p = local_r[2];
    }
    /* 02d */ local_r[1] = 0x3f7eb852u;
    /* 02e */ local_r[2] = v->dm[0x168e];
    /* 02f */ {
        U value = local_r[8];
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[1]));
        r[20] = value;
    }
    /* 030 */ local_r[2] = v->dm[0x1559];
    /* 031 */ local_r[10] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 032 */ local_r[4] = 0x3f7fbe77u;
    /* 033 */ local_r[1] = v->dm[0x1540];
    /* 034 */ local_r[14] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 035 */ local_r[13] = 0x3ba3d700u;
    /* 036 */ local_r[1] = v->dm[0x168f];
    /* 037 */ local_r[11] = rounded(fp(local_r[1]) * fp(local_r[13]));
    /* 038 */ local_r[2] = v->dm[0x165f];
    /* 039 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 03a */ local_r[2] = v->dm[0x155a];
    /* 03b */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[13]));
    /* 03c */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 03d */ v->dm[0x168e] = local_r[1];
    /* 03e */ v->dm[0x1559] = local_r[2];
    /* 03f */ local_r[7] = 0x3a831200u;
    /* 040 */ local_r[1] = v->dm[0x1541];
    /* 041 */ local_r[2] = v->dm[0x153f];
    /* 042 */ local_r[11] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 043 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[14]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[1] = sum;
    }
    /* 044 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[15])));
    /* 045 */ local_s[4] = r[84] = 0x3f7fbe77u;
    /* 046 */ local_s[7] = r[87] = 0x3a831200u;
    /* 047 */ r[19] = 0xe14feu;
    /* 048 */ r[21] = 0xe150eu;
    /* 049 */ v->dm[0x1540] = local_r[1];
    /* 04a */ v->dm[0x165f] = local_r[2];
    /* 04b */ v->simd = 1;
    /* 04c */
    /* 04d */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[19] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 04e */ {
        U value = r[19];
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[4]));
        r[18] = value;
    }
    /* 04f */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 050 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[11] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_s[11] = rounded(fp(local_s[2]) * fp(local_s[7]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 051 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[11] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[11] = rounded(fp(local_s[2]) * fp(local_s[7]));
            local_s[1] = flags(v, sum);
        }
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 052 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[18] += 2;
        local_r[10] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_s[10] = rounded(fp(local_s[2]) * fp(local_s[7]));
    }
    /* 053 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 054 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[4]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 055 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[11] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[11] = rounded(fp(local_s[2]) * fp(local_s[7]));
            local_s[1] = flags(v, sum);
        }
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 056 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[18] += 2;
        local_r[14] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_s[14] = rounded(fp(local_s[2]) * fp(local_s[7]));
    }
    /* 057 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 058 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[4]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 059 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[10]) + fp(local_r[15]));
            local_r[13] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[10]) + fp(local_s[15]));
            local_s[13] = rounded(fp(local_s[2]) * fp(local_s[7]));
            local_s[1] = flags(v, sum);
        }
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 05a */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[18] += 2;
        local_r[10] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_s[10] = rounded(fp(local_s[2]) * fp(local_s[7]));
    }
    /* 05b */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 05c */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[4]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 05d */ {
        U value = r[19];
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[15] = rounded(fp(local_r[2]) * fp(local_r[7]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[15] = rounded(fp(local_s[2]) * fp(local_s[7]));
            local_s[1] = flags(v, sum);
        }
        r[31] = value;
    }
    /* 05e */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[18] += 2;
    }
    /* 05f */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 060 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[4]));
    /* 061 */ local_r[2] = rounded(fp(local_r[14]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[14]) + fp(local_s[2])));
    /* 062 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 063 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 064 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[4]));
    /* 065 */ local_r[2] = rounded(fp(local_r[13]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[13]) + fp(local_s[2])));
    /* 066 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 067 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 068 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[4]));
    /* 069 */ local_r[2] = rounded(fp(local_r[10]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[10]) + fp(local_s[2])));
    /* 06a */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 06b */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 06c */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[4]));
    /* 06d */ local_r[2] = rounded(fp(local_r[15]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[15]) + fp(local_s[2])));
    /* 06e */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 06f */ v->simd = 0;
    /* 070 */
    /* 071 */ local_r[2] = v->dm[0x1560];
    /* 072 */ local_r[1] = 0x41c64e6du;
    /* 073 */ local_r[2] = local_r[2] * local_r[1];
    /* 074 */ local_r[1] = 0x3039u;
    /* 075 */ local_r[2] = local_r[2] + local_r[1];
    /* 076 */ v->dm[0x1560] = local_r[2];
    /* 077 */ local_r[2] = local_r[2] >> 16;
    /* 078 */ local_r[1] = 0x7fffu;
    /* 079 */ local_r[2] = local_r[2] & local_r[1];
    /* 07a */ v->dm[0x14e9] = local_r[2];
    /* 07b */ local_r[2] = rounded((float)(int32_t)local_r[2]);
    /* 07c */ local_r[1] = 0xfffffff1u;
    /* 07d */ local_r[15] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 07e */ local_r[4] = v->dm[0x168c];
    /* 07f */ local_r[2] = v->dm[0x1688];
    /* 080 */ local_r[11] = 0x3f000000u;
    /* 081 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[15]));
        local_r[11] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[7] = sum;
    }
    /* 082 */ local_r[15] = v->dm[0x168d];
    /* 083 */ local_r[1] = v->dm[0x1689];
    /* 084 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[15] = sum;
    }
    /* 085 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[15]));
        local_r[14] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 086 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[14]));
    /* 087 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 088 */ local_r[2] = rounded(fp(local_r[4]) + fp(local_r[2]));
    /* 089 */ v->dm[0x14f5] = local_r[1];
    /* 08a */ v->dm[0x168c] = local_r[2];
    /* 08b */ v->dm[0x14f4] = local_r[2];
    /* 08c */ v->dm[0x168d] = local_r[15];
    /* 08d */ v->dm[0x14f3] = local_r[15];
    /* 08e */ local_r[2] = v->dm[0x168a];
    /* 08f */ local_r[1] = flags(v, local_r[12]);
    /* 090 */ take = v->z;
    local_r[2] = rounded(fp(local_r[15]) * fp(local_r[2]));
    v->dm[0x14ea] = local_r[2];
    if (take)
        goto L466;
    /* 093 */ {
        U value = r[37];
        local_r[2] = local_r[0] + 1;
        r[41] = value;
    }
    /* 094 */ local_r[2] = local_r[2] - local_r[8];
    /* 095 */ local_r[1] = 0x2u;
    /* 096 */ {
        U value = local_r[2];
        local_r[2] = local_r[0] + local_r[1];
        r[36] = value;
    }
    /* 097 */ local_r[2] = local_r[2] - local_r[8];
    /* 098 */ {
        U value = local_r[2];
        local_r[2] = local_r[1] - local_r[2];
        r[35] = value;
    }
    /* 099 */ {
        U value = local_r[2];
        local_r[0] = local_r[12] - 1;
        r[34] = value;
    }
    /* 09a */ {
        U value = r[39];
        local_r[2] = value;
    }
    /* 09b */ r[20] += r[36];
    local_r[2] = shift_word(local_r[0], (int32_t)local_r[2]);
    /* 09c */ local_r[2] = flags(v, local_r[2] + 1);
    /* 09d */ {
        U *p = &v->stack[254];
        *p = local_r[2];
    }
L9e:;
    /* 09e */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        local_r[0] = *p;
    }
    /* 09f */ local_r[2] = v->dm[0x1550];
    /* 0a0 */ local_r[1] = v->dm[0x1552];
    /* 0a1 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 0a2 */ local_r[1] = flags(v, local_r[1] - 1);
    /* 0a3 */ v->dm[0x14da] = local_r[0];
    /* 0a4 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        local_r[1] = *p;
    }
    /* 0a5 */ take = !v->z;
    {
        U value = r[20];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[2]));
        r[30] = value;
    }
    v->dm[0x14db] = local_r[1];
    if (take)
        goto Lac;
    /* 0a8 */ r[20] = 0x0u;
    /* 0a9 */ v->dm[0x154f] = r[20];
    goto Lad;
Lac:;
/* 0ac */
Lad:;
    /* 0ad */ local_r[1] = v->dm[0x1551];
    /* 0ae */ local_r[0] = 0x3f800000u;
    /* 0af */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 0b0 */ local_r[1] = rounded(fp(local_r[0]) - fp(local_r[1]));
    /* 0b1 */ local_r[0] = v->dm[0x154f];
    /* 0b2 */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 0b3 */ local_r[2] = flags(v, rounded(fp(local_r[1]) + fp(local_r[2])));
    /* 0b4 */ local_r[15] = 0x38d1b717u;
    /* 0b5 */ v->z = fp(local_r[2]) == fp(local_r[15]);
    v->lt = fp(local_r[2]) < fp(local_r[15]);
    /* 0b6 */ v->dm[0x1550] = local_r[2];
    /* 0b7 */ take = v->lt;
    if (take)
        goto L48e;
/* 0b8 */
Lb9:;
    /* 0b9 */ local_r[2] = v->dm[0x1553];
    /* 0ba */ local_r[2] = flags(v, local_r[2] - 1);
    /* 0bb */ take = !v->z;
    if (take)
        goto Lc0;
    /* 0bc */ local_r[2] = v->dm[0x1554];
    /* 0bd */ local_r[2] = flags(v, local_r[2] + 1);
    v->dm[0x1554] = local_r[2];
    goto Lc1;
Lc0:;
/* 0c0 */
Lc1:;
    /* 0c1 */ local_r[2] = v->dm[0x1649];
    /* 0c2 */ local_r[2] = rounded((float)(int32_t)local_r[2]);
    /* 0c3 */ local_r[1] = v->dm[0x154a];
    /* 0c4 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 0c5 */ local_r[2] = flags(v, fix_signed(truncf(fp(local_r[2]))));
    /* 0c6 */ local_r[1] = v->dm[0x1554];
    /* 0c7 */ v->z = (int32_t)local_r[2] == (int32_t)local_r[1];
    v->lt = (int32_t)local_r[2] < (int32_t)local_r[1];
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
    /* 0d1 */ local_r[2] = v->dm[0x1557];
    /* 0d2 */ local_r[1] = v->dm[0x1556];
    /* 0d3 */ local_r[0] = 0x3f800000u;
    /* 0d4 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0d5 */ local_r[2] = rounded(fp(local_r[0]) - fp(local_r[2]));
    /* 0d6 */ local_r[0] = v->dm[0x1555];
    /* 0d7 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 0d8 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 0d9 */ v->z = fp(local_r[2]) == fp(local_r[15]);
    v->lt = fp(local_r[2]) < fp(local_r[15]);
    /* 0da */ v->dm[0x1556] = local_r[2];
    /* 0db */ take = v->lt;
    if (take)
        goto L485;
/* 0dc */
Ldd:;
    /* 0dd */ local_r[1] = v->dm[0x14da];
    /* 0de */ local_r[0] = v->dm[0x14db];
    /* 0df */ local_r[2] = v->dm[0x14ef];
    /* 0e0 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 0e1 */ local_r[12] = v->dm[0x153e];
    /* 0e2 */ local_r[0] = v->dm[0x14f0];
    /* 0e3 */ v->dm[0x14e0] = local_r[2];
    /* 0e4 */ local_r[2] = local_r[2] + 1;
    /* 0e5 */ local_r[0] = flags(v, local_r[0] + local_r[12]);
    /* 0e6 */ local_r[4] = 0x3f000000u;
    /* 0e7 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 0e8 */ v->dm[0x14ef] = local_r[2];
    /* 0e9 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0ea */ local_r[2] = v->dm[0xc6a];
    /* 0eb */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 0ec */ take = v->lt;
    v->dm[0x14d8] = local_r[2];
    v->dm[0x14e4] = local_r[2];
    if (take)
        goto Lf3;
    /* 0ef */ r[20] = v->dm[0x14f0];
    /* 0f0 */ v->dm[0x14ef] = r[20];
    goto Lf4;
Lf3:;
/* 0f3 */
Lf4:;
    /* 0f4 */ local_r[2] = v->dm[0x1661];
    /* 0f5 */ local_r[1] = v->dm[0x1547];
    /* 0f6 */ local_r[0] = v->dm[0x1548];
    /* 0f7 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0f8 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[12]));
    /* 0f9 */ v->dm[0x1548] = local_r[0];
    /* 0fa */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0fb */ local_r[1] = rounded(fp(local_r[0]) + fp(local_r[1]));
    /* 0fc */ local_r[0] = flags(v, local_r[1] & 0x7fffffffu);
    /* 0fd */ v->z = fp(local_r[0]) == fp(local_r[2]);
    v->lt = fp(local_r[0]) < fp(local_r[2]);
    /* 0fe */ v->dm[0x1547] = local_r[1];
    /* 0ff */ take = !v->lt;
    if (take)
        goto L109;
    /* 100 */ local_r[2] = v->dm[0x1547];
    /* 101 */ local_r[1] = v->dm[0x1549];
    /* 102 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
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
    /* 10b */ local_r[2] = v->dm[0x1550];
    /* 10c */ r[36] = v->dm[0x1547];
    /* 10d */ local_r[1] = v->dm[0x14e4];
    /* 10e */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 10f */ v->dm[0x1549] = r[36];
    /* 110 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 111 */ local_r[8] = 0x3f800000u;
    /* 112 */ local_r[2] = v->dm[0x1547];
    /* 113 */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[2]));
    /* 114 */ local_r[1] = v->dm[0x1540];
    /* 115 */ {
        U value = r[39];
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_r[1] = value;
    }
    /* 116 */ local_r[2] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 117 */ local_r[1] = fix_signed(truncf(fp(local_r[2])));
    /* 118 */ local_r[0] = rounded((float)(int32_t)local_r[1]);
    /* 119 */ v->dm[0x165e] = local_r[2];
    /* 11a */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 11b */ local_r[0] = v->dm[0x14e0];
    /* 11c */ v->dm[0x14e1] = local_r[2];
    /* 11d */ local_r[2] = flags(v, local_r[0] - local_r[1]);
    /* 11e */ local_r[12] = v->dm[0x14f0];
    /* 11f */ v->z = local_r[2] == local_r[12];
    v->lt = local_r[2] < local_r[12];
    /* 120 */ take = !v->lt;
    v->dm[0x14e2] = local_r[1];
    v->dm[0x14df] = local_r[2];
    if (take)
        goto L127;
    /* 123 */ local_r[1] = v->dm[0x153e];
    /* 124 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x14df] = local_r[2];
    goto L128;
L127:;
/* 127 */
L128:;
    /* 128 */ r[20] = v->dm[0x14df];
    /* 129 */ {
        U value = r[20];
        local_r[2] = value;
    }
    /* 12a */ local_r[2] = flags(v, local_r[2] - 1);
    /* 12b */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = local_r[2] == local_r[12];
        v->lt = local_r[2] < local_r[12];
        local_r[1] = *p;
    }
    /* 12c */ take = !v->lt;
    v->dm[0x14df] = local_r[2];
    v->dm[0x14e4] = local_r[1];
    if (take)
        goto L133;
    /* 12f */ local_r[1] = v->dm[0x153e];
    /* 130 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x14df] = local_r[2];
    goto L134;
L133:;
/* 133 */
L134:;
    /* 134 */ r[20] = v->dm[0x14df];
    /* 135 */ local_r[2] = 0xfffffc18u;
    /* 136 */ local_r[1] = v->dm[0x14e1];
    /* 137 */ local_r[4] = 0x3f800000u;
    /* 138 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = local_r[0] + local_r[2];
        local_r[8] = *p;
    }
    /* 139 */ local_r[4] = rounded(fp(local_r[4]) - fp(local_r[1]));
    /* 13a */ local_r[0] = v->dm[0x14e4];
    /* 13b */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 13c */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
    /* 13d */ local_r[1] = flags(v, rounded(fp(local_r[0]) + fp(local_r[1])));
    /* 13e */ v->z = local_r[2] == local_r[12];
    v->lt = local_r[2] < local_r[12];
    /* 13f */ take = !v->lt;
    v->dm[0x14e0] = local_r[2];
    v->dm[0x14e4] = local_r[1];
    if (take)
        goto L146;
    /* 142 */ local_r[1] = v->dm[0x153e];
    /* 143 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x14e0] = local_r[2];
    goto L147;
L146:;
/* 146 */
L147:;
    /* 147 */ local_r[2] = v->dm[0x14f1];
    /* 148 */ v->dm[0x14de] = local_r[2];
    /* 149 */ local_r[15] = local_r[2] + 1;
    /* 14a */ v->dm[0x14f1] = local_r[15];
    /* 14b */ local_r[2] = v->dm[0x1596];
    /* 14c */ local_r[1] = v->dm[0x15a9];
    /* 14d */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 14e */ local_r[0] = v->dm[0x14e4];
    /* 14f */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 150 */ v->dm[0x1596] = local_r[0];
    /* 151 */ local_r[0] = v->dm[0x15aa];
    /* 152 */ local_r[12] = v->dm[0x15a8];
    /* 153 */ local_r[0] = rounded(fp(local_r[12]) * fp(local_r[0]));
    /* 154 */ local_r[8] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 155 */ v->dm[0x15a8] = local_r[2];
    /* 156 */ local_r[2] = 0xa000u;
    /* 157 */ local_r[1] = v->dm[0x15ab];
    /* 158 */ local_r[0] = v->dm[0x1572];
    /* 159 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 15a */ local_r[1] = v->dm[0x1584];
    /* 15b */ v->dm[0x1584] = local_r[0];
    /* 15c */ local_r[4] = v->dm[0x15ac];
    /* 15d */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 15e */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 15f */ v->dm[0x1572] = local_r[1];
    /* 160 */ local_r[0] = v->dm[0x14f2];
    /* 161 */ local_r[2] = flags(v, local_r[0] + local_r[2]);
    /* 162 */ local_r[0] = v->dm[0x15ad];
    /* 163 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 164 */ v->dm[0x14e4] = local_r[1];
    /* 165 */ v->dm[0x14e8] = local_r[1];
    /* 166 */ local_r[0] = v->dm[0x1550];
    /* 167 */ v->z = local_r[15] == local_r[2];
    v->lt = local_r[15] < local_r[2];
    /* 168 */ take = v->lt;
    local_r[2] = rounded(fp(local_r[1]) * fp(local_r[0]));
    v->dm[0x14d8] = local_r[2];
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
    /* 172 */ local_r[2] = v->dm[0x14de];
    /* 173 */ local_r[1] = v->dm[0x14f2];
    /* 174 */ local_r[2] = flags(v, local_r[2] - local_r[1]);
    /* 175 */ v->dm[0x1543] = local_r[2];
    /* 176 */ r[20] = 0xe14f8u;
    /* 177 */ r[21] = 0xe164au;
    /* 178 */ count_178 = 4;
L179:;
    /* 179 */ local_r[2] = v->dm[0x1543];
    /* 17a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[1] = *p;
    }
    /* 17b */ local_r[2] = local_r[2] - local_r[1];
    /* 17c */ local_r[2] = flags(v, local_r[2]);
    /* 17d */ v->dm[0x1542] = local_r[2];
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
    /* 186 */ local_r[2] = v->dm[0x14e4];
    /* 187 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[1] = *p;
    }
    /* 188 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_r[0] = *p;
    }
    /* 189 */ r[33] = v->dm[0x1543];
    /* 18a */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[12]));
    /* 18b */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 18c */ v->dm[0x14e8] = local_r[0];
    /* 18d */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 18e */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 18f */ r[19] = v->dm[0x14e8];
    /* 190 */ v->dm[0x14e4] = r[19];
    /* 191 */ r[19] = v->dm[0x1542];
    /* 192 */ v->dm[0x1543] = r[19];
    if (--count_178)
        goto L179;
    /* 193 */ local_r[2] = v->dm[0x14ea];
    /* 194 */ local_r[0] = 0x3f800000u;
    /* 195 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 196 */ local_r[15] = v->dm[0x1660];
    /* 197 */ local_r[0] = v->dm[0x1544];
    /* 198 */ local_r[2] = rounded(fp(local_r[15]) * fp(local_r[2]));
    /* 199 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 19a */ local_r[12] = v->dm[0x1545];
    /* 19b */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 19c */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 19d */ local_r[8] = rounded(fp(local_r[0]) + fp(local_r[2]));
    /* 19e */ local_r[1] = v->dm[0x15f3];
    /* 19f */ local_r[0] = 0x3f800000u;
    /* 1a0 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[1]));
    /* 1a1 */ local_r[4] = v->dm[0x15f5];
    /* 1a2 */ local_r[2] = v->dm[0x14e4];
    /* 1a3 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 1a4 */ {
        U sum = rounded(fabsf(fp(local_r[8])));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[0] = sum;
    }
    /* 1a5 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 1a6 */ v->z = fp(local_r[0]) == fp(local_r[15]);
    v->lt = fp(local_r[0]) < fp(local_r[15]);
    /* 1a7 */ v->dm[0x14e6] = r[36];
    /* 1a8 */ v->dm[0x14e7] = r[36];
    /* 1a9 */ v->dm[0x1638] = r[36];
    /* 1aa */ v->dm[0x1545] = local_r[12];
    /* 1ab */ v->dm[0x1544] = local_r[8];
    /* 1ac */ take = !v->lt;
    v->dm[0x15f5] = local_r[2];
    v->dm[0x14e4] = local_r[2];
    if (take)
        goto L1b7;
    /* 1af */ local_r[2] = v->dm[0x1544];
    /* 1b0 */ local_r[1] = v->dm[0x1546];
    /* 1b1 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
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
    /* 1ba */ local_r[1] = v->dm[0x1550];
    /* 1bb */ local_r[0] = 0x4f516au;
    /* 1bc */ r[20] = v->dm[0x14f6];
    /* 1bd */ local_r[2] = v->dm[0x14e4];
    /* 1be */ local_r[12] = v->dm[0x1556];
    /* 1bf */ {
        U value = r[20];
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[12]));
        local_r[2] = value;
    }
    /* 1c0 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 1c1 */ local_r[2] = flags(v, local_r[2] + 1);
    /* 1c2 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        v->z = local_r[2] == local_r[0];
        v->lt = local_r[2] < local_r[0];
    }
    /* 1c3 */ v->dm[0x14f6] = local_r[2];
    /* 1c4 */ take = v->lt;
    if (take)
        goto L1c9;
    /* 1c5 */ r[20] = 0x4e18eau;
    /* 1c6 */ v->dm[0x14f6] = r[20];
    goto L1ca;
L1c9:;
/* 1c9 */
L1ca:;
    /* 1ca */ local_r[7] = v->dm[0x154b];
    /* 1cb */ local_r[9] = v->dm[0x15fc];
    /* 1cc */ local_r[10] = v->dm[0x14f6];
    /* 1cd */ local_r[13] = v->dm[0x1556];
    /* 1ce */ local_r[14] = v->dm[0x1550];
    /* 1cf */ local_r[1] = v->dm[0x154e];
    /* 1d0 */ local_r[8] = v->dm[0x160e];
    /* 1d1 */ r[18] = 0xe15fcu;
    /* 1d2 */ r[19] = 0xe1606u;
    /* 1d3 */ r[17] = 0xe1620u;
    /* 1d4 */ r[20] = 0xe1628u;
    /* 1d5 */ local_r[12] = 0x40000000u;
    /* 1d6 */ local_r[0] = 0x4e18eau;
    /* 1d7 */ r[21] = 0xe1618u;
    /* 1d8 */ count_1d8 = 8;
L1d9:;
    /* 1d9 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[2] = *p;
    }
    /* 1da */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 1db */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[19] += r[38];
        local_r[2] = rounded(fp(local_r[2]) + fp(local_r[8]));
    }
    /* 1dc */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[9]));
    /* 1dd */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[12]));
    /* 1de */ local_r[2] = fix_signed(truncf(fp(local_r[2])));
    /* 1df */ v->dm[0x14eb] = local_r[2];
    /* 1e0 */ local_r[2] = flags(v, local_r[10] - local_r[2]);
    /* 1e1 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 1e2 */ v->dm[0x14ec] = local_r[2];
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
    /* 1e9 */ local_r[15] = v->dm[0x14e6];
    /* 1ea */ local_r[6] = v->dm[0x14e7];
    /* 1eb */ r[16] = v->dm[0x14ec];
    /* 1ec */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        local_r[2] = *p;
    }
    /* 1ed */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[11] = *p;
    }
    /* 1ee */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[4] = *p;
    }
    /* 1ef */ local_r[4] = rounded(fp(local_r[13]) * fp(local_r[4]));
    /* 1f0 */ local_r[4] = rounded(fp(local_r[14]) * fp(local_r[4]));
    /* 1f1 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[4];
        r[21] += r[38];
        local_r[2] = rounded(fp(local_r[4]) * fp(local_r[2]));
    }
    /* 1f2 */ local_r[4] = rounded(fp(local_r[4]) * fp(local_r[11]));
    /* 1f3 */ local_r[11] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 1f4 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[4] = sum;
    }
    /* 1f5 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[6])));
    /* 1f6 */ v->dm[0x14e6] = local_r[4];
    /* 1f7 */ v->dm[0x14e7] = local_r[2];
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
    /* 203 */ local_r[14] = 0xfffffffeu;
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
        local_r[1] = value;
    }
    /* 20d */ local_r[3] = *bank_mem(v, r[16]);
    local_r[2] = local_r[1] >> 1;
    /* 20e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        local_r[13] = *p;
    }
    /* 20f */ {
        U value = r[28];
        r[18] = value;
    }
    /* 210 */ {
        U value = local_r[2];
        local_r[2] = shift_word(local_r[1], (int32_t)local_r[14]);
        r[36] = value;
    }
    /* 211 */ local_r[0] = v->dm[0x15a9];
    /* 212 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        local_r[8] = rounded(fp(local_r[13]) * fp(local_r[0]));
        local_r[12] = *p;
    }
    /* 213 */ r[18] = 0xe1618u;
    /* 214 */ local_r[15] = 0x3dcccccdu;
    /* 215 */ local_r[5] = v->dm[0x15aa];
    /* 216 */ {
        U addr = r[18] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[0] = *p;
    }
    /* 217 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        local_r[15] = rounded(fp(local_r[0]) * fp(local_r[15]));
        local_r[0] = *p;
    }
    /* 218 */ {
        U value = local_r[2];
        local_r[15] = flags(v, rounded(fp(local_r[15]) + fp(local_r[12])));
        r[36] = value;
    }
    /* 219 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
            local_r[8] = rounded(fp(local_r[0]) * fp(local_r[5]));
            local_r[12] = flags(v, sum);
        }
        local_r[0] = *p;
    }
    /* 21a */ local_r[6] = v->dm[0x15ab];
    /* 21b */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[13];
        r[19] += r[38];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[6]));
            local_r[8] = flags(v, sum);
        }
    }
    /* 21c */ local_r[7] = v->dm[0x15ac];
    /* 21d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[0] = rounded(fp(local_r[0]) * fp(local_r[7]));
            local_r[12] = sum;
        }
        local_r[13] = *p;
    }
    /* 21e */ {
        U value = r[19];
        local_r[2] = flags(v, rounded(fp(local_r[12]) - fp(local_r[0])));
        r[24] = value;
    }
    /* 21f */ local_r[0] = v->dm[0x15ad];
    /* 220 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[16] += r[38];
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[0]));
    }
    /* 221 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[12];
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
    /* 224 */ local_r[8] = v->dm[0x15ee];
    /* 225 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        local_r[8] = rounded(fp(local_r[13]) * fp(local_r[8]));
        local_r[2] = *p;
    }
    /* 226 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        local_r[0] = flags(v, rounded(fp(local_r[8]) + fp(local_r[12])));
        local_r[8] = *p;
    }
    /* 227 */ {
        U value = r[26];
        r[20] = value;
    }
    /* 228 */ local_r[4] = v->dm[0x15ef];
    /* 229 */ {
        U value = r[27];
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
        r[18] = value;
    }
    /* 22a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[0])));
        local_r[12] = *p;
    }
    /* 22b */ r[20] = 0xe164au;
    /* 22c */ local_r[11] = v->dm[0x15f0];
    /* 22d */ {
        U value = r[26];
        local_r[0] = rounded(fp(local_r[8]) * fp(local_r[11]));
        r[19] = value;
    }
    /* 22e */ local_r[10] = v->dm[0x15f1];
    /* 22f */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[0])));
        local_r[0] = *p;
    }
    /* 230 */ {
        U value = r[25];
        local_r[12] = rounded(fp(local_r[12]) * fp(local_r[10]));
        r[20] = value;
    }
    /* 231 */ local_r[9] = v->dm[0x1543];
    /* 232 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = local_r[3];
        r[17] += r[38];
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[12])));
    }
    /* 233 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[20] += r[38];
        local_r[0] = local_r[9] - local_r[0];
    }
    /* 234 */ local_r[12] = v->dm[0x15f2];
    /* 235 */ {
        U value = r[16];
        local_r[0] = flags(v, local_r[0]);
        r[43] = value;
    }
    /* 236 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[13];
        r[21] += r[38];
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[12]));
    }
    /* 237 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = local_r[15];
        r[18] += r[38];
    }
    /* 238 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[8];
        r[19] += r[38];
    }
    /* 239 */ {
        U value = r[20];
        r[25] = value;
    }
    /* 23a */ v->dm[0x1542] = local_r[0];
    /* 23b */ take = !v->lt;
    v->dm[0x14e8] = local_r[12];
    v->dm[0x14e4] = local_r[12];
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
        local_r[2] = *p;
    }
    /* 247 */ local_r[0] = v->dm[0x14e4];
    /* 248 */ {
        U addr = r[20] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[2]));
        local_r[12] = *p;
    }
    /* 249 */ r[36] = v->dm[0x1543];
    /* 24a */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 24b */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 24c */ v->dm[0x14e8] = local_r[12];
    /* 24d */ local_r[2] = flags(v, rounded(fp(local_r[0]) + fp(local_r[2])));
    /* 24e */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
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
    /* 256 */ local_r[0] = v->dm[0x154a];
    /* 257 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[2] = *p;
    }
    /* 258 */ {
        U value = r[20];
        local_r[2] = rounded((float)(int32_t)local_r[2]);
        r[44] = value;
    }
    /* 259 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 25a */ local_r[2] = fix_signed(truncf(fp(local_r[2])));
    /* 25b */ local_r[0] = v->dm[0x14e0];
    /* 25c */ local_r[2] = flags(v, local_r[0] - local_r[2]);
    /* 25d */ local_r[0] = v->dm[0x14f0];
    /* 25e */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 25f */ v->dm[0x14df] = local_r[2];
    /* 260 */ take = !v->lt;
    if (take)
        goto L265;
    /* 261 */ local_r[0] = v->dm[0x153e];
    /* 262 */ local_r[2] = flags(v, local_r[2] + local_r[0]);
    v->dm[0x14df] = local_r[2];
    goto L266;
L265:;
/* 265 */
L266:;
    /* 266 */ r[20] = v->dm[0x14df];
    /* 267 */ {
        U value = r[29];
        local_r[2] = flags(v, local_r[1] + 1);
        r[16] = value;
    }
    /* 268 */ {
        U value = local_r[2];
        r[36] = value;
    }
    /* 269 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        local_r[2] = *p;
    }
    /* 26a */ v->dm[0x14e0] = r[20];
    /* 26b */ {
        U value = r[28];
        r[20] = value;
    }
    /* 26c */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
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
    /* 275 */ local_r[2] = v->dm[0x152e];
    /* 276 */ local_r[1] = v->dm[0x152f];
    /* 277 */ local_r[0] = v->dm[0x1530];
    /* 278 */ {
        U value = r[31];
        {
            U sum = rounded(fp(local_r[2]) + fp(local_r[1]));
            local_r[1] = rounded(fp(local_r[2]) - fp(local_r[1]));
            local_r[2] = sum;
        }
        r[20] = value;
    }
    /* 279 */ {
        U sum = rounded(fp(local_r[2]) + fp(local_r[0]));
        local_r[12] = rounded(fp(local_r[2]) - fp(local_r[0]));
        local_r[2] = sum;
    }
    /* 27a */ local_r[8] = v->dm[0x1531];
    /* 27b */ {
        U sum = rounded(fp(local_r[1]) + fp(local_r[0]));
        local_r[0] = rounded(fp(local_r[1]) - fp(local_r[0]));
        local_r[1] = sum;
    }
    /* 27c */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[8]));
    /* 27d */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 27e */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[8]));
    /* 27f */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[8]));
    /* 280 */ local_r[8] = v->dm[0x1532];
    /* 281 */ {
        U sum = rounded(fp(local_r[2]) + fp(local_r[8]));
        local_r[2] = rounded(fp(local_r[2]) - fp(local_r[8]));
        local_r[11] = sum;
    }
    /* 282 */ {
        U sum = rounded(fp(local_r[12]) + fp(local_r[8]));
        local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
        local_r[13] = sum;
    }
    /* 283 */ {
        U sum = rounded(fp(local_r[0]) + fp(local_r[8]));
        local_r[0] = rounded(fp(local_r[0]) - fp(local_r[8]));
        local_r[15] = sum;
    }
    /* 284 */ local_r[10] = v->dm[0x1533];
    /* 285 */ {
        U sum = rounded(fp(local_r[1]) + fp(local_r[8]));
        local_r[8] = rounded(fp(local_r[1]) - fp(local_r[8]));
        local_r[1] = sum;
    }
    /* 286 */ local_r[9] = rounded(fp(local_r[8]) + fp(local_r[10]));
    /* 287 */ local_r[8] = rounded(fp(local_r[2]) - fp(local_r[10]));
    /* 288 */ local_r[2] = rounded(fp(local_r[11]) + fp(local_r[10]));
    /* 289 */ local_r[11] = v->dm[0x1534];
    /* 28a */ local_r[4] = rounded(fp(local_r[12]) - fp(local_r[10]));
    /* 28b */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[10]));
    /* 28c */ local_r[12] = rounded(fp(local_r[13]) + fp(local_r[10]));
    /* 28d */ local_r[13] = rounded(fp(local_r[1]) - fp(local_r[10]));
    /* 28e */ local_r[15] = rounded(fp(local_r[15]) - fp(local_r[10]));
    /* 28f */ local_r[10] = rounded(fp(local_r[4]) + fp(local_r[11]));
    /* 290 */ local_r[7] = v->dm[0x1535];
    /* 291 */ local_r[4] = rounded(fp(local_r[9]) - fp(local_r[11]));
    /* 292 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[11]));
    /* 293 */ local_r[9] = rounded(fp(local_r[2]) + fp(local_r[11]));
    /* 294 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[11]));
    /* 295 */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[11]));
    /* 296 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[11]));
    /* 297 */ local_r[2] = rounded(fp(local_r[13]) + fp(local_r[11]));
    /* 298 */ local_r[6] = rounded(fp(local_r[0]) - fp(local_r[7]));
    /* 299 */ local_r[0] = rounded(fp(local_r[10]) + fp(local_r[7]));
    /* 29a */ local_r[15] = rounded(fp(local_r[12]) - fp(local_r[7]));
    /* 29b */ local_r[13] = rounded(fp(local_r[4]) + fp(local_r[7]));
    /* 29c */ local_r[11] = rounded(fp(local_r[2]) - fp(local_r[7]));
    /* 29d */ local_r[10] = rounded(fp(local_r[8]) - fp(local_r[7]));
    /* 29e */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[7]));
    /* 29f */ local_r[7] = rounded(fp(local_r[9]) + fp(local_r[7]));
    /* 2a0 */ local_r[9] = v->dm[0x1536];
    /* 2a1 */ {
        U sum = rounded(fp(local_r[15]) + fp(local_r[9]));
        local_r[15] = rounded(fp(local_r[15]) - fp(local_r[9]));
        local_r[2] = sum;
    }
    /* 2a2 */ {
        U *p = &v->stack[253];
        *p = local_r[2];
        {
            U sum = rounded(fp(local_r[7]) + fp(local_r[9]));
            local_r[7] = rounded(fp(local_r[7]) - fp(local_r[9]));
            local_r[2] = sum;
        }
    }
    /* 2a3 */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        {
            U sum = rounded(fp(local_r[6]) + fp(local_r[9]));
            local_r[8] = rounded(fp(local_r[6]) - fp(local_r[9]));
            local_r[4] = sum;
        }
    }
    /* 2a4 */ local_r[2] = v->dm[0x1537];
    /* 2a5 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[2]));
    /* 2a6 */ {
        U *p = &v->stack[251];
        *p = local_r[8];
        {
            U sum = rounded(fp(local_r[10]) + fp(local_r[9]));
            local_r[10] = rounded(fp(local_r[10]) - fp(local_r[9]));
            local_r[3] = sum;
        }
    }
    /* 2a7 */ {
        U sum = rounded(fp(local_r[1]) + fp(local_r[9]));
        local_r[1] = rounded(fp(local_r[1]) - fp(local_r[9]));
        local_r[5] = sum;
    }
    /* 2a8 */ local_r[8] = rounded(fp(local_r[10]) - fp(local_r[2]));
    /* 2a9 */ local_r[10] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 2aa */ local_r[1] = rounded(fp(local_r[5]) - fp(local_r[2]));
    /* 2ab */ {
        U *p = &v->stack[249];
        *p = local_r[1];
        {
            U sum = rounded(fp(local_r[0]) + fp(local_r[9]));
            local_r[12] = rounded(fp(local_r[0]) - fp(local_r[9]));
            local_r[6] = sum;
        }
    }
    /* 2ac */ {
        U *p = &v->stack[253];
        {
            U sum = rounded(fp(local_r[13]) + fp(local_r[9]));
            local_r[0] = rounded(fp(local_r[13]) - fp(local_r[9]));
            local_r[13] = sum;
        }
        local_r[1] = *p;
    }
    /* 2ad */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[9]));
        local_r[11] = rounded(fp(local_r[11]) - fp(local_r[9]));
        local_r[9] = sum;
    }
    /* 2ae */ local_r[5] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 2af */ local_r[1] = rounded(fp(local_r[9]) - fp(local_r[2]));
    /* 2b0 */ {
        U *p = &v->stack[253];
        *p = local_r[1];
        local_r[4] = rounded(fp(local_r[4]) - fp(local_r[2]));
    }
    /* 2b1 */ {
        U *p = &v->stack[252];
        local_r[7] = rounded(fp(local_r[7]) - fp(local_r[2]));
        local_r[1] = *p;
    }
    /* 2b2 */ local_r[9] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 2b3 */ local_r[15] = rounded(fp(local_r[15]) - fp(local_r[2]));
    /* 2b4 */ local_r[3] = rounded(fp(local_r[3]) + fp(local_r[2]));
    /* 2b5 */ local_r[6] = rounded(fp(local_r[6]) + fp(local_r[2]));
    /* 2b6 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[2]));
    /* 2b7 */ local_r[13] = rounded(fp(local_r[13]) - fp(local_r[2]));
    /* 2b8 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[2]));
    /* 2b9 */ {
        U *p = &v->stack[251];
        local_r[11] = rounded(fp(local_r[11]) + fp(local_r[2]));
        local_r[2] = *p;
    }
    /* 2ba */ local_r[1] = v->dm[0x1538];
    /* 2bb */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 2bc */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[12]) + fp(local_r[1]));
    }
    /* 2bd */ {
        U *p = &v->stack[248];
        *p = local_r[2];
        local_r[12] = rounded(fp(local_r[0]) - fp(local_r[1]));
    }
    /* 2be */ {
        U *p = &v->stack[249];
        local_r[5] = rounded(fp(local_r[5]) - fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2bf */ local_r[0] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 2c0 */ local_r[2] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 2c1 */ {
        U *p = &v->stack[251];
        *p = local_r[2];
        local_r[3] = rounded(fp(local_r[3]) + fp(local_r[1]));
    }
    /* 2c2 */ {
        U *p = &v->stack[253];
        local_r[13] = rounded(fp(local_r[13]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2c3 */ {
        U *p = &v->stack[252];
        local_r[9] = rounded(fp(local_r[2]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2c4 */ local_r[6] = rounded(fp(local_r[6]) - fp(local_r[1]));
    /* 2c5 */ local_r[4] = rounded(fp(local_r[4]) - fp(local_r[1]));
    /* 2c6 */ local_r[7] = rounded(fp(local_r[7]) - fp(local_r[1]));
    /* 2c7 */ local_r[11] = rounded(fp(local_r[11]) - fp(local_r[1]));
    /* 2c8 */ local_r[15] = rounded(fp(local_r[15]) + fp(local_r[1]));
    /* 2c9 */ local_r[10] = rounded(fp(local_r[10]) + fp(local_r[1]));
    /* 2ca */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[1]));
    /* 2cb */ local_r[1] = v->dm[0x1539];
    /* 2cc */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 2cd */ {
        U *p = &v->stack[253];
        *p = local_r[2];
        local_r[5] = rounded(fp(local_r[5]) - fp(local_r[1]));
    }
    /* 2ce */ {
        U *p = &v->stack[248];
        local_r[0] = rounded(fp(local_r[0]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2cf */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 2d0 */ {
        U *p = &v->stack[249];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[9]) - fp(local_r[1]));
    }
    /* 2d1 */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        local_r[3] = rounded(fp(local_r[3]) + fp(local_r[1]));
    }
    /* 2d2 */ {
        U *p = &v->stack[251];
        local_r[13] = rounded(fp(local_r[13]) - fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2d3 */ {
        U *p = &v->stack[253];
        local_r[9] = rounded(fp(local_r[2]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2d4 */ local_r[6] = rounded(fp(local_r[6]) - fp(local_r[1]));
    /* 2d5 */ local_r[4] = rounded(fp(local_r[4]) + fp(local_r[1]));
    /* 2d6 */ local_r[7] = rounded(fp(local_r[7]) - fp(local_r[1]));
    /* 2d7 */ local_r[11] = rounded(fp(local_r[11]) + fp(local_r[1]));
    /* 2d8 */ local_r[15] = rounded(fp(local_r[15]) + fp(local_r[1]));
    /* 2d9 */ local_r[10] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 2da */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[1]));
    /* 2db */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[1]));
    /* 2dc */ local_r[1] = v->dm[0x153a];
    /* 2dd */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 2de */ {
        U *p = &v->stack[253];
        *p = local_r[2];
        local_r[5] = rounded(fp(local_r[5]) + fp(local_r[1]));
    }
    /* 2df */ {
        U *p = &v->stack[249];
        local_r[0] = rounded(fp(local_r[0]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2e0 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 2e1 */ {
        U *p = &v->stack[249];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[9]) + fp(local_r[1]));
    }
    /* 2e2 */ {
        U *p = &v->stack[251];
        *p = local_r[2];
        local_r[3] = rounded(fp(local_r[3]) - fp(local_r[1]));
    }
    /* 2e3 */ {
        U *p = &v->stack[252];
        local_r[13] = rounded(fp(local_r[13]) - fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2e4 */ {
        U *p = &v->stack[253];
        local_r[9] = rounded(fp(local_r[2]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2e5 */ local_r[6] = rounded(fp(local_r[6]) - fp(local_r[1]));
    /* 2e6 */ local_r[4] = rounded(fp(local_r[4]) - fp(local_r[1]));
    /* 2e7 */ local_r[7] = rounded(fp(local_r[7]) - fp(local_r[1]));
    /* 2e8 */ local_r[11] = rounded(fp(local_r[11]) - fp(local_r[1]));
    /* 2e9 */ local_r[15] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 2ea */ local_r[10] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 2eb */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[1]));
    /* 2ec */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[1]));
    /* 2ed */ local_r[1] = v->dm[0x153b];
    /* 2ee */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 2ef */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        local_r[9] = rounded(fp(local_r[9]) - fp(local_r[1]));
    }
    /* 2f0 */ {
        U *p = &v->stack[249];
        local_r[5] = rounded(fp(local_r[5]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2f1 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 2f2 */ {
        U *p = &v->stack[250];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[12]) - fp(local_r[1]));
    }
    /* 2f3 */ {
        U *p = &v->stack[253];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[8]) + fp(local_r[1]));
    }
    /* 2f4 */ {
        U *p = &v->stack[249];
        *p = local_r[2];
        local_r[8] = rounded(fp(local_r[15]) - fp(local_r[1]));
    }
    /* 2f5 */ {
        U *p = &v->stack[251];
        local_r[15] = rounded(fp(local_r[11]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2f6 */ local_r[12] = rounded(fp(local_r[10]) + fp(local_r[1]));
    /* 2f7 */ local_r[11] = rounded(fp(local_r[7]) - fp(local_r[1]));
    /* 2f8 */ local_r[10] = rounded(fp(local_r[6]) - fp(local_r[1]));
    /* 2f9 */ local_r[7] = rounded(fp(local_r[3]) - fp(local_r[1]));
    /* 2fa */ local_r[6] = rounded(fp(local_r[0]) - fp(local_r[1]));
    /* 2fb */ {
        U *p = &v->stack[252];
        local_r[3] = rounded(fp(local_r[2]) + fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 2fc */ local_r[0] = v->dm[0x153c];
    /* 2fd */ local_r[13] = rounded(fp(local_r[13]) + fp(local_r[1]));
    /* 2fe */ local_r[4] = rounded(fp(local_r[4]) + fp(local_r[1]));
    /* 2ff */ {
        U *p = &v->stack[250];
        local_r[1] = rounded(fp(local_r[2]) - fp(local_r[0]));
        local_r[2] = *p;
    }
    /* 300 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 301 */ {
        U *p = &v->stack[251];
        *p = local_r[2];
        local_r[3] = rounded(fp(local_r[3]) + fp(local_r[0]));
    }
    /* 302 */ {
        U *p = &v->stack[253];
        local_r[9] = rounded(fp(local_r[9]) + fp(local_r[0]));
        local_r[2] = *p;
    }
    /* 303 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 304 */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        local_r[5] = rounded(fp(local_r[5]) - fp(local_r[0]));
    }
    /* 305 */ {
        U *p = &v->stack[249];
        local_r[6] = rounded(fp(local_r[6]) - fp(local_r[0]));
        local_r[2] = *p;
    }
    /* 306 */ local_r[7] = rounded(fp(local_r[7]) - fp(local_r[0]));
    /* 307 */ local_r[10] = rounded(fp(local_r[10]) + fp(local_r[0]));
    /* 308 */ local_r[11] = rounded(fp(local_r[11]) - fp(local_r[0]));
    /* 309 */ local_r[15] = rounded(fp(local_r[15]) - fp(local_r[0]));
    /* 30a */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[0]));
    /* 30b */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[0]));
    /* 30c */ local_r[13] = rounded(fp(local_r[13]) - fp(local_r[0]));
    /* 30d */ local_r[4] = rounded(fp(local_r[4]) + fp(local_r[0]));
    /* 30e */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 30f */ local_r[0] = v->dm[0x153d];
    /* 310 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 311 */ v->dm[0x165a] = local_r[2];
    /* 312 */ {
        U value = r[37];
        local_r[2] = rounded(fp(local_r[12]) - fp(local_r[0]));
        local_r[12] = value;
    }
    /* 313 */ v->dm[0x1659] = local_r[2];
    /* 314 */ local_r[2] = rounded(fp(local_r[8]) + fp(local_r[0]));
    /* 315 */ v->dm[0x1658] = local_r[2];
    /* 316 */ local_r[2] = rounded(fp(local_r[15]) + fp(local_r[0]));
    /* 317 */ v->dm[0x1657] = local_r[2];
    /* 318 */ local_r[2] = rounded(fp(local_r[11]) - fp(local_r[0]));
    /* 319 */ v->dm[0x1656] = local_r[2];
    /* 31a */ local_r[2] = rounded(fp(local_r[4]) - fp(local_r[0]));
    /* 31b */ v->dm[0x1655] = local_r[2];
    /* 31c */ local_r[2] = rounded(fp(local_r[10]) + fp(local_r[0]));
    /* 31d */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 31e */ v->dm[0x1654] = local_r[2];
    /* 31f */ local_r[2] = rounded(fp(local_r[13]) + fp(local_r[0]));
    /* 320 */ v->dm[0x165d] = local_r[1];
    /* 321 */ {
        U *p = &v->stack[251];
        local_r[1] = *p;
    }
    /* 322 */ v->dm[0x1653] = local_r[2];
    /* 323 */ local_r[2] = rounded(fp(local_r[7]) - fp(local_r[0]));
    /* 324 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 325 */ v->dm[0x1652] = local_r[2];
    /* 326 */ local_r[2] = rounded(fp(local_r[6]) + fp(local_r[0]));
    /* 327 */ v->dm[0x165c] = local_r[1];
    /* 328 */ {
        U *p = &v->stack[252];
        local_r[1] = *p;
    }
    /* 329 */ v->dm[0x1651] = local_r[2];
    /* 32a */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 32b */ local_r[2] = rounded(fp(local_r[5]) - fp(local_r[0]));
    /* 32c */ v->dm[0x165b] = local_r[1];
    /* 32d */ v->dm[0x1650] = local_r[2];
    /* 32e */ local_r[1] = rounded(fp(local_r[3]) + fp(local_r[0]));
    /* 32f */ local_r[2] = flags(v, rounded(fp(local_r[9]) - fp(local_r[0])));
    /* 330 */ v->dm[0x164e] = local_r[1];
    /* 331 */ v->dm[0x164f] = local_r[2];
    /* 332 */ r[21] = 0xe151eu;
    /* 333 */ r[19] = 0xe152eu;
    /* 334 */ r[18] = 0xe164eu;
    /* 335 */ local_r[8] = 0x3fc00000u;
    /* 336 */ local_r[15] = 0xbf800000u;
    /* 337 */ local_r[4] = v->dm[0x1550];
    /* 338 */ local_r[0] = v->dm[0x14e7];
    /* 339 */ local_r[1] = v->dm[0x14e6];
    /* 33a */ local_r[2] = 0xbf800000u;
    /* 33b */ count_33b = 16;
L33c:;
    /* 33c */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[15]));
    /* 33d */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[11] = flags(v, local_r[12] & local_r[14]);
        local_r[13] = *p;
    }
    /* 33e */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        local_r[10] = rounded(fp(local_r[13]) * fp(local_r[4]));
        local_r[13] = *p;
    }
    /* 33f */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        v->z = (int32_t)local_r[12] == (int32_t)local_r[11];
        v->lt = (int32_t)local_r[12] < (int32_t)local_r[11];
        local_r[11] = *p;
    }
    /* 340 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[13] = rounded(fp(local_r[10]) * fp(local_r[13]));
        local_r[10] = *p;
    }
    /* 341 */ take = v->z;
    {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = local_r[13];
        r[18] += r[38];
        local_r[13] = rounded(fp(local_r[11]) * fp(local_r[8]));
    }
    local_r[13] = rounded(fp(local_r[13]) * fp(local_r[10]));
    if (take)
        goto L346;
    /* 344 */ local_r[0] = flags(v, rounded(fp(local_r[0]) + fp(local_r[13])));
    /* 345 */ goto L347;
L346:;
    /* 346 */ local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[13])));
L347:;
    /* 347 */ local_r[12] = flags(v, local_r[12] + 1);
    /* 348 */ if (--count_33b)
        goto L33c;
    /* 349 */ v->dm[0x1639] = local_r[2];
    /* 34a */ local_r[2] = v->dm[0x1544];
    /* 34b */ local_r[8] = 0x3f800000u;
    /* 34c */ v->dm[0x14e6] = local_r[1];
    /* 34d */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[2]));
    /* 34e */ local_r[1] = v->dm[0x165f];
    /* 34f */ {
        U value = r[39];
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_r[1] = value;
    }
    /* 350 */ local_r[8] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 351 */ local_r[2] = fix_signed(truncf(fp(local_r[8])));
    /* 352 */ v->dm[0x14e7] = local_r[0];
    /* 353 */ local_r[1] = v->dm[0x153d];
    /* 354 */ local_r[4] = 0x3f000000u;
    /* 355 */ local_r[12] = rounded((float)(int32_t)local_r[2]);
    /* 356 */ v->dm[0x14e2] = local_r[2];
    /* 357 */ r[20] = v->dm[0x14e0];
    /* 358 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 359 */ local_r[0] = v->dm[0x14e7];
    /* 35a */ local_r[2] = flags(v, rounded(fp(local_r[0]) + fp(local_r[2])));
    /* 35b */ v->dm[0x165e] = local_r[8];
    /* 35c */ v->dm[0x14e7] = local_r[2];
    /* 35d */ r[28] = v->dm[0x164e];
    /* 35e */ v->dm[0x14e1] = local_r[1];
    /* 35f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 360 */ local_r[8] = v->dm[0x14e0];
    /* 361 */ local_r[2] = v->dm[0x14e2];
    /* 362 */ local_r[2] = local_r[8] - local_r[2];
    /* 363 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 364 */ local_r[4] = v->dm[0x14f0];
    /* 365 */ v->z = local_r[2] == local_r[4];
    v->lt = local_r[2] < local_r[4];
    /* 366 */ v->dm[0x14df] = local_r[2];
    /* 367 */ take = !v->lt;
    if (take)
        goto L36c;
    /* 368 */ local_r[1] = v->dm[0x153e];
    /* 369 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x14df] = local_r[2];
    goto L36d;
L36c:;
/* 36c */
L36d:;
    /* 36d */ local_r[1] = v->dm[0x14e1];
    /* 36e */ r[20] = v->dm[0x14df];
    /* 36f */ local_r[2] = v->dm[0x14f0];
    /* 370 */ local_r[15] = v->dm[0x153e];
    /* 371 */ {
        U value = r[20];
        local_r[0] = flags(v, local_r[2] + local_r[15]);
        local_r[2] = value;
    }
    /* 372 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = flags(v, local_r[2] + 1);
        local_r[12] = *p;
    }
    /* 373 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 374 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 375 */ take = v->lt;
    v->dm[0x164e] = local_r[1];
    v->dm[0x14df] = local_r[2];
    if (take)
        goto L37c;
    /* 378 */ r[20] = v->dm[0x14f0];
    /* 379 */ v->dm[0x14df] = r[20];
    goto L37d;
L37c:;
/* 37c */
L37d:;
    /* 37d */ r[20] = v->dm[0x14df];
    /* 37e */ local_r[1] = v->dm[0x14e1];
    /* 37f */ local_r[11] = 0x3f800000u;
    /* 380 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[11]) - fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 381 */ local_r[2] = v->dm[0x164e];
    /* 382 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 383 */ local_r[0] = v->dm[0x155c];
    /* 384 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 385 */ local_r[1] = local_r[0] + local_r[0];
    /* 386 */ local_r[1] = flags(v, local_r[8] - local_r[1]);
    /* 387 */ v->z = local_r[1] == local_r[4];
    v->lt = local_r[1] < local_r[4];
    /* 388 */ take = !v->lt;
    v->dm[0x164e] = local_r[2];
    v->dm[0x14e0] = local_r[1];
    if (take)
        goto L38f;
    /* 38b */ local_r[2] = v->dm[0x14e0];
    /* 38c */ local_r[2] = flags(v, local_r[2] + local_r[15]);
    v->dm[0x14e0] = local_r[2];
    goto L390;
L38f:;
/* 38f */
L390:;
    /* 390 */ local_r[2] = v->dm[0x1545];
    /* 391 */ local_r[8] = 0x3f800000u;
    /* 392 */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[2]));
    /* 393 */ local_r[1] = v->dm[0x165f];
    /* 394 */ {
        U value = r[39];
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_r[1] = value;
    }
    /* 395 */ local_r[2] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 396 */ local_r[1] = fix_signed(truncf(fp(local_r[2])));
    /* 397 */ v->dm[0x14e2] = local_r[1];
    /* 398 */ r[20] = v->dm[0x14e0];
    /* 399 */ local_r[1] = rounded((float)(int32_t)local_r[1]);
    /* 39a */ v->dm[0x165e] = local_r[2];
    /* 39b */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 39c */ v->dm[0x14e1] = local_r[2];
    /* 39d */ r[28] = v->dm[0x1652];
    /* 39e */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 39f */ local_r[8] = v->dm[0x14e0];
    /* 3a0 */ local_r[2] = v->dm[0x14e2];
    /* 3a1 */ local_r[2] = local_r[8] - local_r[2];
    /* 3a2 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 3a3 */ local_r[4] = v->dm[0x14f0];
    /* 3a4 */ v->z = local_r[2] == local_r[4];
    v->lt = local_r[2] < local_r[4];
    /* 3a5 */ v->dm[0x14df] = local_r[2];
    /* 3a6 */ take = !v->lt;
    if (take)
        goto L3ab;
    /* 3a7 */ local_r[1] = v->dm[0x153e];
    /* 3a8 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x14df] = local_r[2];
    goto L3ac;
L3ab:;
/* 3ab */
L3ac:;
    /* 3ac */ local_r[1] = v->dm[0x14e1];
    /* 3ad */ r[20] = v->dm[0x14df];
    /* 3ae */ local_r[2] = v->dm[0x14f0];
    /* 3af */ local_r[15] = v->dm[0x153e];
    /* 3b0 */ {
        U value = r[20];
        local_r[0] = flags(v, local_r[2] + local_r[15]);
        local_r[2] = value;
    }
    /* 3b1 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = flags(v, local_r[2] + 1);
        local_r[12] = *p;
    }
    /* 3b2 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 3b3 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 3b4 */ take = v->lt;
    v->dm[0x1652] = local_r[1];
    v->dm[0x14df] = local_r[2];
    if (take)
        goto L3bb;
    /* 3b7 */ r[20] = v->dm[0x14f0];
    /* 3b8 */ v->dm[0x14df] = r[20];
    goto L3bc;
L3bb:;
/* 3bb */
L3bc:;
    /* 3bc */ r[20] = v->dm[0x14df];
    /* 3bd */ local_r[1] = v->dm[0x14e1];
    /* 3be */ local_r[12] = flags(v, rounded(fp(local_r[11]) - fp(local_r[1])));
    /* 3bf */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[1] = *p;
    }
    /* 3c0 */ local_r[2] = v->dm[0x1652];
    /* 3c1 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 3c2 */ local_r[0] = v->dm[0x155c];
    /* 3c3 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 3c4 */ local_r[1] = local_r[0] + local_r[0];
    /* 3c5 */ local_r[1] = flags(v, local_r[8] - local_r[1]);
    /* 3c6 */ v->z = local_r[1] == local_r[4];
    v->lt = local_r[1] < local_r[4];
    /* 3c7 */ take = !v->lt;
    v->dm[0x1652] = local_r[2];
    v->dm[0x14e0] = local_r[1];
    if (take)
        goto L3ce;
    /* 3ca */ local_r[2] = v->dm[0x14e0];
    /* 3cb */ local_r[2] = flags(v, local_r[2] + local_r[15]);
    v->dm[0x14e0] = local_r[2];
    goto L3cf;
L3ce:;
/* 3ce */
L3cf:;
    /* 3cf */ local_r[2] = v->dm[0x1544];
    /* 3d0 */ local_r[1] = 0x3f800000u;
    /* 3d1 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 3d2 */ local_r[1] = v->dm[0x165f];
    /* 3d3 */ {
        U value = r[39];
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_r[1] = value;
    }
    /* 3d4 */ local_r[2] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 3d5 */ local_r[1] = fix_signed(truncf(fp(local_r[2])));
    /* 3d6 */ v->dm[0x14e2] = local_r[1];
    /* 3d7 */ r[20] = v->dm[0x14e0];
    /* 3d8 */ local_r[1] = rounded((float)(int32_t)local_r[1]);
    /* 3d9 */ v->dm[0x165e] = local_r[2];
    /* 3da */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 3db */ v->dm[0x14e1] = local_r[2];
    /* 3dc */ r[28] = v->dm[0x1650];
    /* 3dd */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 3de */ local_r[8] = v->dm[0x14e0];
    /* 3df */ local_r[2] = v->dm[0x14e2];
    /* 3e0 */ local_r[2] = local_r[8] - local_r[2];
    /* 3e1 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 3e2 */ local_r[4] = v->dm[0x14f0];
    /* 3e3 */ v->z = local_r[2] == local_r[4];
    v->lt = local_r[2] < local_r[4];
    /* 3e4 */ v->dm[0x14df] = local_r[2];
    /* 3e5 */ take = !v->lt;
    if (take)
        goto L3ea;
    /* 3e6 */ local_r[1] = v->dm[0x153e];
    /* 3e7 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x14df] = local_r[2];
    goto L3eb;
L3ea:;
/* 3ea */
L3eb:;
    /* 3eb */ local_r[1] = v->dm[0x14e1];
    /* 3ec */ r[20] = v->dm[0x14df];
    /* 3ed */ local_r[2] = v->dm[0x14f0];
    /* 3ee */ local_r[15] = v->dm[0x153e];
    /* 3ef */ {
        U value = r[20];
        local_r[0] = flags(v, local_r[2] + local_r[15]);
        local_r[2] = value;
    }
    /* 3f0 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = flags(v, local_r[2] + 1);
        local_r[12] = *p;
    }
    /* 3f1 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 3f2 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 3f3 */ take = v->lt;
    v->dm[0x1650] = local_r[1];
    v->dm[0x14df] = local_r[2];
    if (take)
        goto L3fa;
    /* 3f6 */ r[20] = v->dm[0x14f0];
    /* 3f7 */ v->dm[0x14df] = r[20];
    goto L3fb;
L3fa:;
/* 3fa */
L3fb:;
    /* 3fb */ r[20] = v->dm[0x14df];
    /* 3fc */ local_r[1] = v->dm[0x14e1];
    /* 3fd */ local_r[12] = flags(v, rounded(fp(local_r[11]) - fp(local_r[1])));
    /* 3fe */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[1] = *p;
    }
    /* 3ff */ local_r[2] = v->dm[0x1650];
    /* 400 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 401 */ local_r[0] = v->dm[0x155c];
    /* 402 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 403 */ local_r[1] = local_r[0] + local_r[0];
    /* 404 */ local_r[1] = flags(v, local_r[8] - local_r[1]);
    /* 405 */ v->z = local_r[1] == local_r[4];
    v->lt = local_r[1] < local_r[4];
    /* 406 */ take = !v->lt;
    v->dm[0x1650] = local_r[2];
    v->dm[0x14e0] = local_r[1];
    if (take)
        goto L40d;
    /* 409 */ local_r[2] = v->dm[0x14e0];
    /* 40a */ local_r[2] = flags(v, local_r[2] + local_r[15]);
    v->dm[0x14e0] = local_r[2];
    goto L40e;
L40d:;
/* 40d */
L40e:;
    /* 40e */ local_r[2] = v->dm[0x1545];
    /* 40f */ local_r[1] = 0x3f800000u;
    /* 410 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 411 */ local_r[1] = v->dm[0x165f];
    /* 412 */ {
        U value = r[39];
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_r[1] = value;
    }
    /* 413 */ local_r[2] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 414 */ local_r[1] = fix_signed(truncf(fp(local_r[2])));
    /* 415 */ v->dm[0x14e2] = local_r[1];
    /* 416 */ r[20] = v->dm[0x14e0];
    /* 417 */ local_r[1] = rounded((float)(int32_t)local_r[1]);
    /* 418 */ v->dm[0x165e] = local_r[2];
    /* 419 */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 41a */ v->dm[0x14e1] = local_r[2];
    /* 41b */ r[28] = v->dm[0x1654];
    /* 41c */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 41d */ local_r[1] = v->dm[0x14e0];
    /* 41e */ local_r[2] = v->dm[0x14e2];
    /* 41f */ local_r[2] = local_r[1] - local_r[2];
    /* 420 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 421 */ local_r[1] = v->dm[0x14f0];
    /* 422 */ v->z = local_r[2] == local_r[1];
    v->lt = local_r[2] < local_r[1];
    /* 423 */ v->dm[0x14df] = local_r[2];
    /* 424 */ take = !v->lt;
    if (take)
        goto L429;
    /* 425 */ local_r[1] = v->dm[0x153e];
    /* 426 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x14df] = local_r[2];
    goto L42a;
L429:;
/* 429 */
L42a:;
    /* 42a */ local_r[1] = v->dm[0x14e1];
    /* 42b */ r[20] = v->dm[0x14df];
    /* 42c */ local_r[2] = v->dm[0x14f0];
    /* 42d */ local_r[0] = v->dm[0x153e];
    /* 42e */ {
        U value = r[20];
        local_r[0] = flags(v, local_r[2] + local_r[0]);
        local_r[2] = value;
    }
    /* 42f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = flags(v, local_r[2] + 1);
        local_r[12] = *p;
    }
    /* 430 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 431 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 432 */ take = v->lt;
    v->dm[0x1654] = local_r[1];
    v->dm[0x14df] = local_r[2];
    if (take)
        goto L439;
    /* 435 */ r[20] = v->dm[0x14f0];
    /* 436 */ v->dm[0x14df] = r[20];
    goto L43a;
L439:;
/* 439 */
L43a:;
    /* 43a */ r[20] = v->dm[0x14df];
    /* 43b */ local_r[15] = v->dm[0x14e1];
    /* 43c */ local_r[8] = 0x3f800000u;
    /* 43d */ local_r[3] = v->dm[0x15f7];
    /* 43e */ local_r[2] = 0x3f800000u;
    /* 43f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[15] = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[8] = *p;
    }
    /* 440 */ {
        U value = r[30];
        local_r[2] = rounded(fp(local_r[2]) - fp(local_r[3]));
        r[20] = value;
    }
    /* 441 */ local_r[10] = v->dm[0x14e7];
    /* 442 */ local_r[13] = v->dm[0x14e6];
    /* 443 */ local_r[1] = v->dm[0x15f9];
    /* 444 */ local_r[15] = rounded(fp(local_r[8]) * fp(local_r[15]));
    /* 445 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[10]));
    /* 446 */ local_r[0] = v->dm[0x1559];
    /* 447 */ local_r[7] = 0x3f19999au;
    /* 448 */ local_r[10] = rounded(fp(local_r[2]) * fp(local_r[13]));
    /* 449 */ local_r[13] = rounded(fp(local_r[3]) * fp(local_r[1]));
    /* 44a */ local_r[6] = v->dm[0x15f8];
    /* 44b */ local_r[4] = v->dm[0x155b];
    /* 44c */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[13]));
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 44d */ local_r[11] = v->dm[0x1654];
    /* 44e */ local_r[13] = rounded(fp(local_r[3]) * fp(local_r[6]));
    /* 44f */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[4] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[0] = sum;
    }
    /* 450 */ local_r[2] = flags(v, rounded(fp(local_r[10]) + fp(local_r[13])));
    /* 451 */ v->dm[0x1654] = local_r[0];
    /* 452 */ local_r[0] = rounded(fp(local_r[8]) * fp(local_r[4]));
    /* 453 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 454 */ local_r[12] = v->dm[0x168e];
    /* 455 */ v->dm[0x14dd] = local_r[0];
    /* 456 */ local_r[14] = v->dm[0x1550];
    /* 457 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 458 */ v->dm[0x14dc] = local_r[1];
    /* 459 */ v->dm[0x15f8] = local_r[2];
    /* 45a */ v->dm[0x14e6] = local_r[2];
    /* 45b */ v->dm[0x15f9] = local_r[8];
    /* 45c */ v->dm[0x14e7] = local_r[8];
    /* 45d */ {
        U *p = &v->stack[254];
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[14]));
        local_r[2] = *p;
    }
    /* 45e */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        local_r[2] = flags(v, local_r[2] - 1);
    }
    /* 45f */ local_r[0] = v->dm[0x14dd];
    /* 460 */ local_r[1] = v->dm[0x168e];
    /* 461 */ {
        U *p = &v->stack[254];
        *p = local_r[2];
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    }
    /* 462 */ local_r[0] = v->dm[0x1550];
    /* 463 */ take = !v->z;
    local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        r[20] += r[35];
    }
    if (take)
        goto L9e;
L466:;
    /* 466 */ {
        U *p = &v->stack[231];
        r[33] = *p;
    }
    /* 467 */ {
        U *p = &v->stack[232];
        r[34] = *p;
    }
    /* 468 */ {
        U *p = &v->stack[233];
        r[35] = *p;
    }
    /* 469 */ {
        U *p = &v->stack[234];
        r[41] = *p;
    }
    /* 46a */ {
        U *p = &v->stack[235];
        r[42] = *p;
    }
    /* 46b */ {
        U *p = &v->stack[236];
        r[43] = *p;
    }
    /* 46c */ {
        U *p = &v->stack[237];
        r[16] = *p;
    }
    /* 46d */ {
        U *p = &v->stack[238];
        r[17] = *p;
    }
    /* 46e */ {
        U *p = &v->stack[239];
        r[18] = *p;
    }
    /* 46f */ {
        U *p = &v->stack[240];
        r[19] = *p;
    }
    /* 470 */ {
        U *p = &v->stack[241];
        r[21] = *p;
    }
    /* 471 */ {
        U *p = &v->stack[242];
        r[24] = *p;
    }
    /* 472 */ {
        U *p = &v->stack[243];
        r[25] = *p;
    }
    /* 473 */ {
        U *p = &v->stack[244];
        r[26] = *p;
    }
    /* 474 */ {
        U *p = &v->stack[245];
        r[27] = *p;
    }
    /* 475 */ {
        U *p = &v->stack[246];
        r[30] = *p;
    }
    /* 476 */ {
        U *p = &v->stack[247];
        r[31] = *p;
    }
    /* 477 */ {
        U *p = &v->stack[221];
        local_r[3] = *p;
    }
    /* 478 */ {
        U *p = &v->stack[222];
        local_r[5] = *p;
    }
    /* 479 */ {
        U *p = &v->stack[223];
        local_r[6] = *p;
    }
    /* 47a */ {
        U *p = &v->stack[224];
        local_r[7] = *p;
    }
    /* 47b */ {
        U *p = &v->stack[225];
        local_r[9] = *p;
    }
    /* 47c */ {
        U *p = &v->stack[226];
        local_r[10] = *p;
    }
    /* 47d */ {
        U *p = &v->stack[227];
        local_r[11] = *p;
    }
    /* 47e */ {
        U *p = &v->stack[228];
        local_r[13] = *p;
    }
    /* 47f */ {
        U *p = &v->stack[229];
        local_r[14] = *p;
    }
    /* 480 */ {
        U *p = &v->stack[230];
        local_r[15] = *p;
    }
    /* 481 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 482 */ v->pc = 1156;
    memcpy(r, local_r, sizeof local_r);
    memcpy(s, local_s, sizeof local_s);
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
    /* 494 */ local_r[2] = v->dm[0x14fc];
    /* 495 */ local_r[1] = 0x447a0000u;
    /* 496 */ {
        U value = r[37];
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_r[12] = value;
    }
    /* 497 */ local_r[4] = 0x80u;
    /* 498 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0x49a;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xc092c);
    local_r[0] = r[0];
    r[23]++;
    /* 49b */ local_r[4] = v->dm[0x1686];
    /* 49c */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0x49e;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xc09ab);
    local_r[0] = r[0];
    r[23]++;
    /* 49f */ local_r[4] = v->dm[0x154c];
    /* 4a0 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0x4a2;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb22fb);
    local_r[0] = r[0];
    r[23]++;
    /* 4a3 */ v->dm[0x155b] = local_r[0];
    goto Lb9;
}
