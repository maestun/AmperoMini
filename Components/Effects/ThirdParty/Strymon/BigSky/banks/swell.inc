/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void swell_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_192, count_1eb, count_32d;
    bank_start(v, IN, OUT, 16);
    U local_r[16];
    memcpy(local_r, r, sizeof local_r);
    U local_s[16];
    memcpy(local_s, s, sizeof local_s);
    /* 03d */ r[23] += 0xffffffe2u;
    /* 03e */ {
        U value = r[33];
        local_r[0] = local_r[4];
        local_r[2] = value;
    }
    /* 03f */ {
        U *p = &v->stack[235];
        *p = local_r[2];
    }
    /* 040 */ {
        U value = r[34];
        local_r[2] = value;
    }
    /* 041 */ {
        U *p = &v->stack[236];
        *p = local_r[2];
    }
    /* 042 */ {
        U value = r[35];
        local_r[2] = value;
    }
    /* 043 */ {
        U *p = &v->stack[237];
        *p = local_r[2];
    }
    /* 044 */ {
        U value = r[16];
        local_r[2] = value;
    }
    /* 045 */ {
        U *p = &v->stack[238];
        *p = local_r[2];
    }
    /* 046 */ {
        U value = r[17];
        local_r[2] = value;
    }
    /* 047 */ {
        U *p = &v->stack[239];
        *p = local_r[2];
    }
    /* 048 */ {
        U value = r[18];
        local_r[2] = value;
    }
    /* 049 */ {
        U *p = &v->stack[240];
        *p = local_r[2];
    }
    /* 04a */ {
        U value = r[19];
        local_r[2] = value;
    }
    /* 04b */ {
        U *p = &v->stack[241];
        *p = local_r[2];
    }
    /* 04c */ {
        U value = r[21];
        local_r[2] = value;
    }
    /* 04d */ {
        U *p = &v->stack[233];
        *p = local_r[14];
    }
    /* 04e */ {
        U *p = &v->stack[232];
        *p = local_r[13];
    }
    /* 04f */ {
        U *p = &v->stack[231];
        *p = local_r[11];
    }
    /* 050 */ {
        U *p = &v->stack[246];
        *p = r[31];
    }
    /* 051 */ {
        U *p = &v->stack[245];
        *p = r[30];
    }
    /* 052 */ {
        U *p = &v->stack[244];
        *p = r[27];
    }
    /* 053 */ {
        U *p = &v->stack[243];
        *p = r[26];
    }
    /* 054 */ {
        U *p = &v->stack[234];
        *p = local_r[15];
    }
    /* 055 */ {
        U *p = &v->stack[230];
        *p = local_r[10];
    }
    /* 056 */ {
        U *p = &v->stack[229];
        *p = local_r[9];
    }
    /* 057 */ {
        U *p = &v->stack[228];
        *p = local_r[7];
    }
    /* 058 */ {
        U *p = &v->stack[227];
        *p = local_r[6];
    }
    /* 059 */ {
        U *p = &v->stack[226];
        *p = local_r[5];
    }
    /* 05a */ {
        U *p = &v->stack[225];
        *p = local_r[3];
    }
    /* 05b */ {
        U *p = &v->stack[242];
        *p = local_r[2];
    }
    /* 05c */ local_r[15] = v->dm[0x1a1a];
    /* 05d */ local_r[1] = 0x3f7fbe77u;
    /* 05e */ {
        U value = local_r[8];
        local_r[14] = rounded(fp(local_r[15]) * fp(local_r[1]));
        r[20] = value;
    }
    /* 05f */ local_r[13] = 0x3ba3d700u;
    /* 060 */ local_r[15] = v->dm[0x199c];
    /* 061 */ local_r[11] = rounded(fp(local_r[15]) * fp(local_r[13]));
    /* 062 */ local_r[2] = v->dm[0x199b];
    /* 063 */ local_r[15] = 0x3f7eb852u;
    /* 064 */ local_r[15] = rounded(fp(local_r[2]) * fp(local_r[15]));
    /* 065 */ local_r[4] = 0x3a831200u;
    /* 066 */ local_r[2] = v->dm[0x1a1b];
    /* 067 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[15] = sum;
    }
    /* 068 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[14])));
    /* 069 */ local_s[1] = r[81] = 0x3f7fbe77u;
    /* 06a */ local_s[4] = r[84] = 0x3a831200u;
    /* 06b */ r[19] = 0xe19c6u;
    /* 06c */ r[21] = 0xe19d6u;
    /* 06d */ v->dm[0x199b] = local_r[15];
    /* 06e */ v->dm[0x1a1a] = local_r[2];
    /* 06f */ v->simd = 1;
    /* 070 */
    /* 071 */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[19] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 072 */ {
        U value = r[19];
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[1]));
        r[18] = value;
    }
    /* 073 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 074 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[11] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[11] = rounded(fp(local_s[2]) * fp(local_s[4]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 075 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[11] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[15] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[11] = rounded(fp(local_s[2]) * fp(local_s[4]));
            local_s[15] = flags(v, sum);
        }
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 076 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[15];
        *q = local_s[15];
        r[18] += 2;
        local_r[10] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[10] = rounded(fp(local_s[2]) * fp(local_s[4]));
    }
    /* 077 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 078 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[1]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 079 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[11] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[15] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[11] = rounded(fp(local_s[2]) * fp(local_s[4]));
            local_s[15] = flags(v, sum);
        }
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 07a */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[15];
        *q = local_s[15];
        r[18] += 2;
        local_r[14] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[14] = rounded(fp(local_s[2]) * fp(local_s[4]));
    }
    /* 07b */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 07c */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[1]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 07d */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[10]) + fp(local_r[15]));
            local_r[13] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[15] = sum;
        }
        {
            U sum = rounded(fp(local_s[10]) + fp(local_s[15]));
            local_s[13] = rounded(fp(local_s[2]) * fp(local_s[4]));
            local_s[15] = flags(v, sum);
        }
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 07e */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[15];
        *q = local_s[15];
        r[18] += 2;
        local_r[10] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_s[10] = rounded(fp(local_s[2]) * fp(local_s[4]));
    }
    /* 07f */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 080 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[1]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 081 */ {
        U value = r[19];
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[4] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[15] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[4] = rounded(fp(local_s[2]) * fp(local_s[4]));
            local_s[15] = flags(v, sum);
        }
        r[31] = value;
    }
    /* 082 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[15];
        *q = local_s[15];
        r[18] += 2;
    }
    /* 083 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 084 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[1]));
    /* 085 */ local_r[2] = rounded(fp(local_r[14]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[14]) + fp(local_s[2])));
    /* 086 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 087 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 088 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[1]));
    /* 089 */ local_r[2] = rounded(fp(local_r[13]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[13]) + fp(local_s[2])));
    /* 08a */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 08b */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 08c */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[1]));
    /* 08d */ local_r[2] = rounded(fp(local_r[10]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[10]) + fp(local_s[2])));
    /* 08e */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 08f */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 090 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    local_s[2] = rounded(fp(local_s[2]) * fp(local_s[1]));
    /* 091 */ local_r[2] = rounded(fp(local_r[4]) + fp(local_r[2]));
    local_s[2] = flags(v, rounded(fp(local_s[4]) + fp(local_s[2])));
    /* 092 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 093 */ v->simd = 0;
    /* 094 */
    /* 095 */ local_r[2] = flags(v, local_r[12]);
    /* 096 */ take = v->z;
    if (take)
        goto L382;
    /* 097 */ {
        U value = r[39];
        local_r[2] = local_r[0] + 1;
        local_r[4] = value;
    }
    /* 098 */ local_r[2] = local_r[2] - local_r[8];
    /* 099 */ local_r[1] = 0x2u;
    /* 09a */ {
        U value = local_r[2];
        local_r[2] = local_r[0] + local_r[1];
        r[36] = value;
    }
    /* 09b */ local_r[2] = local_r[2] - local_r[8];
    /* 09c */ {
        U value = local_r[2];
        local_r[2] = local_r[1] - local_r[2];
        r[35] = value;
    }
    /* 09d */ {
        U value = local_r[2];
        local_r[0] = local_r[12] - 1;
        r[34] = value;
    }
    /* 09e */ r[20] += r[36];
    local_r[2] = shift_word(local_r[0], (int32_t)local_r[4]);
    /* 09f */ local_r[2] = flags(v, local_r[2] + 1);
    /* 0a0 */ r[26] = 0x0u;
    /* 0a1 */ {
        U *p = &v->stack[254];
        *p = local_r[2];
    }
La2:;
    /* 0a2 */ local_r[2] = v->dm[0x1a13];
    /* 0a3 */ local_r[1] = v->dm[0x1a12];
    /* 0a4 */ local_r[0] = 0x3f800000u;
    /* 0a5 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0a6 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        local_r[2] = rounded(fp(local_r[0]) - fp(local_r[2]));
        local_r[0] = *p;
    }
    /* 0a7 */ v->dm[0x197c] = local_r[0];
    /* 0a8 */ local_r[0] = v->dm[0x1a11];
    /* 0a9 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 0aa */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 0ab */ local_r[1] = 0x38d1b717u;
    /* 0ac */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        v->z = fp(local_r[2]) == fp(local_r[1]);
        v->lt = fp(local_r[2]) < fp(local_r[1]);
        local_r[1] = *p;
    }
    /* 0ad */ v->dm[0x197d] = local_r[1];
    /* 0ae */ take = !v->lt;
    {
        U value = r[20];
        r[30] = value;
    }
    v->dm[0x1a12] = local_r[2];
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
    /* 0b9 */ local_r[2] = v->dm[0x1a8a];
    /* 0ba */ local_r[2] = local_r[2] + 1;
    /* 0bb */ v->dm[0x1a8a] = local_r[2];
    /* 0bc */ local_r[1] = v->dm[0x1a8b];
    /* 0bd */ v->dm[0x1a89] = local_r[1];
    /* 0be */ r[20] = 0x3ee5d639u;
    /* 0bf */ v->dm[0x1992] = r[20];
    /* 0c0 */ local_r[0] = v->dm[0xc6a];
    /* 0c1 */ local_r[12] = v->dm[0x197c];
    /* 0c2 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[0]));
    /* 0c3 */ v->dm[0x197e] = local_r[12];
    /* 0c4 */ local_r[8] = v->dm[0x197d];
    /* 0c5 */ local_r[0] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 0c6 */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[0]));
    /* 0c7 */ v->dm[0x197f] = local_r[0];
    /* 0c8 */ local_r[7] = 0x3f000000u;
    /* 0c9 */ local_r[0] = rounded(fp(local_r[12]) * fp(local_r[7]));
    /* 0ca */ local_r[12] = 0x3f7fbe77u;
    /* 0cb */ local_r[0] = flags(v, rounded(fminf(fabsf(fp(local_r[12])), fmaxf(-fabsf(fp(local_r[12])), fp(local_r[0])))));
    /* 0cc */ v->dm[0x1986] = local_r[0];
    /* 0cd */ v->z = local_r[1] == local_r[2];
    v->lt = local_r[1] < local_r[2];
    /* 0ce */ take = v->lt;
    r[20] = v->dm[0x1a77];
    v->dm[0x1a76] = r[20];
    if (take)
        goto L3b3;
/* 0d1 */
Ld2:;
    /* 0d2 */ local_r[2] = v->dm[0x1a79];
    /* 0d3 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 0d4 */ take = !v->z;
    if (take)
        goto Lda;
    /* 0d5 */ local_r[2] = v->dm[0x1a8c];
    /* 0d6 */ local_r[1] = v->dm[0x1a3e];
    /* 0d7 */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    v->dm[0x1a8c] = local_r[2];
    goto Ldb;
Lda:;
/* 0da */
Ldb:;
    /* 0db */ local_r[2] = v->dm[0x1a8c];
    /* 0dc */ {
        U value = r[37];
        local_r[1] = value;
    }
    /* 0dd */ v->z = fp(local_r[2]) == fp(local_r[1]);
    v->lt = fp(local_r[2]) < fp(local_r[1]);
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
    /* 0e5 */ local_r[2] = v->dm[0x1a4b];
    /* 0e6 */ local_r[13] = 0xc0c90fdbu;
    /* 0e7 */ local_r[14] = 0x37aec33eu;
    /* 0e8 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[13]));
    /* 0e9 */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[14]));
    /* 0ea */ local_r[2] = flags(v, (local_r[4] & 0x807fffffu) | 0x3f800000u);
    /* 0eb */ local_r[15] = 0x473b8000u;
    /* 0ec */ local_r[2] = rounded(fp(local_r[4]) * fp(local_r[15]));
    /* 0ed */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    }
    /* 0ee */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[14]));
    /* 0ef */ if (0) {
        local_r[4] = flags(v, rounded(fp(local_r[4]) - fp(local_r[2])));
    }
    /* 0f0 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0xf2;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb1c3f);
    local_r[0] = r[0];
    r[23]++;
    /* 0f3 */ local_r[2] = v->dm[0x1a4c];
    /* 0f4 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[13]));
    /* 0f5 */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[14]));
    /* 0f6 */ v->dm[0x1aad] = local_r[0];
    /* 0f7 */ local_r[0] = flags(v, (local_r[4] & 0x807fffffu) | 0x3f800000u);
    /* 0f8 */ local_r[2] = rounded(fp(local_r[4]) * fp(local_r[15]));
    /* 0f9 */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    }
    /* 0fa */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[14]));
    /* 0fb */ if (0) {
        local_r[4] = flags(v, rounded(fp(local_r[4]) - fp(local_r[2])));
    }
    /* 0fc */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0xfe;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb1c3f);
    local_r[0] = r[0];
    r[23]++;
    /* 0ff */ local_r[8] = v->dm[0x1986];
    /* 100 */ local_r[4] = v->dm[0x1a48];
    /* 101 */ local_r[1] = v->dm[0x1aad];
    /* 102 */ {
        U sum = rounded(fabsf(fp(local_r[8])));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 103 */ local_r[4] = 0x3f800000u;
    /* 104 */ local_r[1] = rounded(fp(local_r[4]) - fp(local_r[1]));
    /* 105 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 106 */ local_r[12] = 0x3f800000u;
    /* 107 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[8]));
    /* 108 */ local_r[2] = v->dm[0x1a49];
    /* 109 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[0]));
    /* 10a */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 10b */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 10c */ local_r[2] = rounded(fp(local_r[12]) + fp(local_r[2]));
    /* 10d */ v->dm[0x1a49] = local_r[2];
    /* 10e */ local_r[2] = flags(v, rounded(fp(local_r[1]) - fp(local_r[2])));
    /* 10f */ local_r[12] = v->dm[0x1a4d];
    /* 110 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 111 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 112 */ v->dm[0x1aae] = local_r[0];
    /* 113 */ take = !v->lt;
    v->dm[0x1a48] = local_r[1];
    v->dm[0x1995] = local_r[2];
    if (take)
        goto L118;
    /* 116 */ v->dm[0x1a78] = r[38];
    /* 117 */ goto L119;
L118:;
    /* 118 */ v->dm[0x1a78] = r[37];
L119:;
    /* 119 */ local_r[2] = v->dm[0x1a78];
    /* 11a */ local_r[2] = flags(v, local_r[2] - 1);
    /* 11b */ take = v->z;
    if (take)
        goto L11f;
    /* 11c */ local_r[2] = v->dm[0x1a79];
    /* 11d */ local_r[2] = flags(v, local_r[2] - 1);
    /* 11e */ take = !v->z;
    if (take)
        goto L126;
L11f:;
    /* 11f */ r[20] = 0x0u;
    /* 120 */ v->dm[0x1a87] = r[20];
    /* 121 */ r[20] = 0x3c23d70au;
    /* 122 */ v->dm[0x1a80] = r[20];
    /* 123 */ local_r[2] = v->dm[0x1a84];
    local_r[1] = v->dm[0x1a7f];
    goto L130;
L126:;
    /* 126 */ r[20] = 0x3f800000u;
    /* 127 */ v->dm[0x1a87] = r[20];
    /* 128 */ local_r[2] = v->dm[0x1a81];
    /* 129 */ local_r[1] = 0x473b8000u;
    /* 12a */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
    local_r[4] = 0x3f2147aeu;
    v->pc = 0x12c;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb209b);
    local_r[0] = r[0];
    /* 12d */ local_r[2] = v->dm[0x1a83];
    /* 12e */ local_r[1] = v->dm[0x1a7e];
    /* 12f */ v->dm[0x1a80] = local_r[0];
L130:;
    /* 130 */ v->dm[0x1a90] = local_r[1];
    /* 131 */ v->dm[0x1a82] = local_r[2];
    /* 132 */ local_r[2] = v->dm[0x1a74];
    /* 133 */ local_r[4] = v->dm[0x1a94];
    /* 134 */ local_r[12] = v->dm[0x1a95];
    /* 135 */ local_r[0] = v->dm[0x1a91];
    /* 136 */ local_r[6] = v->dm[0x1a87];
    /* 137 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 138 */ {
        U value = local_r[2];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
            local_r[8] = rounded(fp(local_r[0]) * fp(local_r[6]));
            local_r[12] = sum;
        }
        r[36] = value;
    }
    /* 139 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[8] = sum;
    }
    /* 13a */ local_r[0] = rounded(fp(local_r[8]) - fp(local_r[0]));
    /* 13b */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 13c */ v->dm[0x199a] = local_r[0];
    /* 13d */ v->dm[0x1a95] = local_r[12];
    /* 13e */ v->dm[0x1998] = local_r[12];
    /* 13f */ local_r[1] = local_r[2] + 1;
    /* 140 */ r[28] = v->dm[0x197f];
    /* 141 */ local_r[0] = 0x2u;
    /* 142 */ local_r[15] = v->dm[0x1a75];
    /* 143 */ r[20] = 0x4e18eau;
    /* 144 */ {
        U value = local_r[1];
        local_r[1] = flags(v, rounded(fp(local_r[4]) + fp(local_r[8])));
        r[33] = value;
    }
    /* 145 */ r[29] = v->dm[0x197e];
    /* 146 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 147 */ v->dm[0x1993] = local_r[8];
    /* 148 */ v->dm[0x1a94] = local_r[1];
    /* 149 */ v->dm[0x1999] = local_r[1];
    /* 14a */ {
        U addr = r[20] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[1] = *p;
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
        local_r[2] = flags(v, local_r[2] + local_r[0]);
    }
    /* 14d */ v->dm[0x1994] = local_r[1];
    /* 14e */ v->z = (int32_t)local_r[2] == (int32_t)local_r[15];
    v->lt = (int32_t)local_r[2] < (int32_t)local_r[15];
    /* 14f */ local_r[1] = v->dm[0x1a92];
    /* 150 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 151 */ v->dm[0x1a74] = local_r[2];
    /* 152 */ take = v->lt;
    v->dm[0x1a85] = local_r[1];
    v->dm[0x1a86] = local_r[1];
    if (take)
        goto L159;
    /* 155 */ local_r[1] = v->dm[0x1a75];
    /* 156 */ local_r[2] = flags(v, local_r[2] - local_r[1]);
    v->dm[0x1a74] = local_r[2];
    goto L15a;
L159:;
/* 159 */
L15a:;
    /* 15a */ local_r[2] = v->dm[0x1a06];
    /* 15b */ local_r[2] = flags(v, local_r[2] - 1);
    /* 15c */ take = v->z;
    if (take)
        goto L3ab;
/* 15d */
L15e:;
    /* 15e */ local_r[2] = v->dm[0x1a1c];
    /* 15f */ local_r[1] = v->dm[0x1a15];
    /* 160 */ local_r[0] = v->dm[0x1a17];
    /* 161 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 162 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[12]));
    /* 163 */ v->dm[0x1a17] = local_r[0];
    /* 164 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 165 */ local_r[11] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 166 */ local_r[12] = v->dm[0x1994];
    /* 167 */ local_r[1] = v->dm[0x1a85];
    /* 168 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[4] = sum;
    }
    /* 169 */ {
        U sum = rounded(fabsf(fp(local_r[11])));
        local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[1] = flags(v, sum);
    }
    /* 16a */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 16b */ take = !v->lt;
    v->dm[0x1a15] = local_r[11];
    v->dm[0x1990] = local_r[0];
    if (take)
        goto L177;
    /* 16e */ local_r[2] = v->dm[0x1a15];
    /* 16f */ local_r[1] = v->dm[0x1a16];
    /* 170 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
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
    /* 178 */ local_r[2] = v->dm[0x1996];
    /* 179 */ v->dm[0x198d] = local_r[2];
    /* 17a */ local_r[2] = local_r[2] + 1;
    /* 17b */ v->dm[0x1996] = local_r[2];
    /* 17c */ r[20] = v->dm[0x1a15];
    /* 17d */ v->dm[0x1a16] = r[20];
    /* 17e */ local_r[1] = v->dm[0x1997];
    /* 17f */ local_r[0] = v->dm[0x19c4];
    /* 180 */ local_r[1] = flags(v, local_r[1] + local_r[0]);
    /* 181 */ v->z = local_r[2] == local_r[1];
    v->lt = local_r[2] < local_r[1];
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
    /* 18b */ local_r[2] = v->dm[0x198d];
    /* 18c */ local_r[1] = v->dm[0x1997];
    /* 18d */ local_r[2] = flags(v, local_r[2] - local_r[1]);
    /* 18e */ v->dm[0x199e] = local_r[2];
    /* 18f */ r[20] = 0xe1a40u;
    /* 190 */ r[21] = 0xe1a44u;
    /* 191 */ local_r[8] = 0xfffffffeu;
    /* 192 */ count_192 = 4;
L193:;
    /* 193 */ local_r[2] = v->dm[0x199e];
    /* 194 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        local_r[1] = *p;
    }
    /* 195 */ local_r[2] = local_r[2] - local_r[1];
    /* 196 */ local_r[2] = flags(v, local_r[2]);
    /* 197 */ v->dm[0x199d] = local_r[2];
    /* 198 */ take = !v->lt;
    if (take)
        goto L19d;
    /* 199 */ local_r[1] = v->dm[0x19c4];
    /* 19a */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x199d] = local_r[2];
    goto L19e;
L19d:;
/* 19d */
L19e:;
    /* 19e */ r[19] = v->dm[0x1997];
    /* 19f */ r[36] = v->dm[0x199d];
    /* 1a0 */ local_r[2] = v->dm[0x1990];
    /* 1a1 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[1] = *p;
    }
    /* 1a2 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_r[0] = *p;
    }
    /* 1a3 */ r[36] = v->dm[0x199e];
    /* 1a4 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[12]));
    /* 1a5 */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 1a6 */ v->dm[0x1982] = local_r[0];
    /* 1a7 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 1a8 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 1a9 */ local_r[2] = v->dm[0x199e];
    /* 1aa */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[1] = *p;
    }
    /* 1ab */ local_r[2] = local_r[2] - local_r[1];
    /* 1ac */ local_r[2] = local_r[2] + local_r[8];
    /* 1ad */ v->dm[0x199e] = local_r[2];
    /* 1ae */ local_r[2] = flags(v, local_r[2]);
    /* 1af */ take = !v->lt;
    r[36] = v->dm[0x1982];
    v->dm[0x1990] = r[36];
    if (take)
        goto L1b6;
    /* 1b2 */ local_r[1] = v->dm[0x19c4];
    /* 1b3 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x199e] = local_r[2];
    goto L1b7;
L1b6:;
/* 1b6 */
L1b7:;
    /* 1b7 */ if (--count_192)
        goto L193;
    /* 1b8 */ r[20] = v->dm[0x1997];
    /* 1b9 */ r[36] = v->dm[0x199e];
    /* 1ba */ local_r[2] = v->dm[0x1990];
    /* 1bb */ local_r[1] = v->dm[0x1a12];
    /* 1bc */ r[20] += r[36];
    local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 1bd */ v->dm[0x1986] = local_r[2];
    /* 1be */ v->dm[0x198d] = r[20];
    /* 1bf */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[1];
    }
    /* 1c0 */ local_r[2] = v->dm[0x1a0f];
    /* 1c1 */ local_r[1] = v->dm[0x198d];
    /* 1c2 */ local_r[2] = flags(v, local_r[1] - local_r[2]);
    /* 1c3 */ local_r[0] = v->dm[0x1997];
    /* 1c4 */ v->z = local_r[2] == local_r[0];
    v->lt = local_r[2] < local_r[0];
    /* 1c5 */ v->dm[0x198c] = local_r[2];
    /* 1c6 */ take = !v->lt;
    if (take)
        goto L1cb;
    /* 1c7 */ local_r[12] = v->dm[0x19c4];
    /* 1c8 */ local_r[2] = flags(v, local_r[2] + local_r[12]);
    v->dm[0x198c] = local_r[2];
    goto L1cc;
L1cb:;
/* 1cb */
L1cc:;
    /* 1cc */ r[20] = v->dm[0x198c];
    /* 1cd */ local_r[2] = v->dm[0x1a10];
    /* 1ce */ local_r[2] = flags(v, local_r[1] - local_r[2]);
    /* 1cf */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = local_r[2] == local_r[0];
        v->lt = local_r[2] < local_r[0];
        local_r[1] = *p;
    }
    /* 1d0 */ take = !v->lt;
    v->dm[0x198d] = local_r[2];
    v->dm[0x1990] = local_r[1];
    if (take)
        goto L1d7;
    /* 1d3 */ local_r[1] = v->dm[0x19c4];
    /* 1d4 */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x198d] = local_r[2];
    goto L1d8;
L1d7:;
/* 1d7 */
L1d8:;
    /* 1d8 */ local_r[2] = v->dm[0x1990];
    /* 1d9 */ local_r[1] = v->dm[0x1a12];
    /* 1da */ r[18] = 0xb9b7au;
    /* 1db */ r[21] = 0xe1a2eu;
    /* 1dc */ {
        U value = r[18];
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
        r[28] = value;
    }
    /* 1dd */ {
        U value = r[37];
        local_r[15] = value;
    }
    /* 1de */ r[27] = 0x9dfa0u;
    /* 1df */ r[19] = 0xe1a1eu;
    /* 1e0 */ r[20] = 0xe19f6u;
    /* 1e1 */ local_r[11] = 0x3f800000u;
    /* 1e2 */ local_r[5] = 0x40000000u;
    /* 1e3 */ local_r[14] = 0x3fc00000u;
    /* 1e4 */ local_r[3] = 0x43fa0000u;
    /* 1e5 */ r[17] = 0xe19a0u;
    /* 1e6 */ r[29] = 0x9dfa0u;
    /* 1e7 */ r[16] = 0xb9b7au;
    /* 1e8 */ {
        U value = r[21];
        r[44] = value;
    }
    /* 1e9 */ r[18] = 0xe19b2u;
    /* 1ea */ v->dm[0x1986] = local_r[2];
    /* 1eb */ count_1eb = 16;
L1ec:;
    /* 1ec */ local_r[2] = flags(v, local_r[15]);
    /* 1ed */ take = !v->z;
    if (take)
        goto L1f0;
    /* 1ee */ local_r[2] = v->tiny[0x1b7a];
    /* 1ef */ goto L1f6;
L1f0:;
    /* 1f0 */ local_r[2] = v->dm[0x1986];
    /* 1f1 */ local_r[1] = v->dm[0x19f6];
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_r[8] = *p;
    }
    v->pc = 0x1f3;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb209b);
    local_r[0] = r[0];
    /* 1f4 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[37];
        local_r[1] = local_r[0];
        local_r[2] = *p;
    }
    /* 1f5 */ local_r[2] = flags(v, rounded(fp(local_r[1]) + fp(local_r[2])));
L1f6:;
    /* 1f6 */ local_r[1] = v->dm[0x1a09];
    /* 1f7 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        local_r[4] = flags(v, rounded(fp(local_r[11]) - fp(local_r[1])));
        local_r[0] = *p;
    }
    /* 1f8 */ v->dm[0x1980] = local_r[2];
    /* 1f9 */ local_r[12] = v->dm[0x1a07];
    /* 1fa */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
        local_r[0] = *p;
    }
    /* 1fb */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[8] = sum;
    }
    /* 1fc */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 1fd */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[17] += r[38];
        local_r[1] = rounded(fp(local_r[12]) * fp(local_r[0]));
    }
    /* 1fe */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[8]));
    /* 1ff */ r[21] = v->dm[0x198d];
    /* 200 */ local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[0])));
    /* 201 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        r[18] += r[38];
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    }
    /* 202 */ v->dm[0x1982] = local_r[1];
    /* 203 */ v->dm[0x1980] = local_r[2];
    /* 204 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 205 */ {
        U value = r[44];
        r[21] = value;
    }
    /* 206 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        local_r[1] = *p;
    }
    /* 207 */ local_r[12] = v->dm[0x1a1a];
    /* 208 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 209 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[0] = *p;
    }
    /* 20a */ local_r[2] = v->dm[0x198d];
    /* 20b */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 20c */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 20d */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 20e */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 20f */ local_r[12] = fix_signed(truncf(fp(local_r[1])));
    /* 210 */ local_r[8] = local_r[2] - local_r[12];
    /* 211 */ v->dm[0x198f] = local_r[12];
    /* 212 */ local_r[12] = rounded((float)(int32_t)local_r[12]);
    /* 213 */ v->dm[0x1a19] = local_r[1];
    /* 214 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[12]));
    /* 215 */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 216 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[14]));
    /* 217 */ local_r[6] = local_r[8] - 1;
    /* 218 */ local_r[13] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 219 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[10] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 21a */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[5]));
        local_r[12] = sum;
    }
    /* 21b */ v->dm[0x198e] = local_r[1];
    /* 21c */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[13]));
    /* 21d */ local_r[1] = flags(v, rounded(fp(local_r[13]) - fp(local_r[1])));
    /* 21e */ local_r[9] = v->dm[0x1997];
    /* 21f */ v->z = local_r[6] == local_r[9];
    v->lt = local_r[6] < local_r[9];
    /* 220 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 221 */ v->dm[0x198c] = local_r[6];
    /* 222 */ v->dm[0x198b] = local_r[12];
    /* 223 */ take = !v->lt;
    v->dm[0x198a] = local_r[8];
    v->dm[0x1989] = local_r[1];
    if (take)
        goto L22b;
    /* 226 */ local_r[1] = v->dm[0x198c];
    /* 227 */ local_r[12] = v->dm[0x19c4];
    /* 228 */ local_r[1] = flags(v, local_r[1] + local_r[12]);
    v->dm[0x198c] = local_r[1];
    goto L22c;
L22b:;
/* 22b */
L22c:;
    /* 22c */ local_r[12] = v->dm[0x1989];
    /* 22d */ r[21] = v->dm[0x198c];
    /* 22e */ local_r[1] = v->dm[0x1997];
    /* 22f */ local_r[4] = v->dm[0x19c4];
    /* 230 */ {
        U value = r[21];
        local_r[13] = flags(v, local_r[1] + local_r[4]);
        local_r[1] = value;
    }
    /* 231 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[1] = flags(v, local_r[1] + 1);
        local_r[8] = *p;
    }
    /* 232 */ v->z = local_r[1] == local_r[13];
    v->lt = local_r[1] < local_r[13];
    /* 233 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[8]));
    /* 234 */ take = v->lt;
    {
        U addr = r[29];
        U *p = bank_mem(v, addr);
        *p = local_r[12];
        r[29] += r[45];
    }
    v->dm[0x198c] = local_r[1];
    if (take)
        goto L23b;
    /* 237 */ r[36] = v->dm[0x1997];
    /* 238 */ v->dm[0x198c] = r[36];
    goto L23c;
L23b:;
/* 23b */
L23c:;
    /* 23c */ r[21] = v->dm[0x198c];
    /* 23d */ local_r[1] = v->dm[0x198a];
    /* 23e */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 23f */ {
        U value = r[21];
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[8]));
        local_r[1] = value;
    }
    /* 240 */ local_r[12] = flags(v, rounded(fp(local_r[12]) + fp(local_r[8])));
    /* 241 */ {
        U addr = r[29];
        U *p = bank_mem(v, addr);
        *p = local_r[12];
        r[29] += r[45];
        local_r[1] = flags(v, local_r[1] + 1);
    }
    /* 242 */ v->z = local_r[1] == local_r[13];
    v->lt = local_r[1] < local_r[13];
    /* 243 */ v->dm[0x198c] = local_r[1];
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
        local_r[1] = flags(v, rounded(fp(local_r[3]) + fp(local_r[0])));
        local_r[0] = *p;
    }
    /* 24c */ local_r[12] = v->dm[0x198b];
    /* 24d */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[8] = flags(v, fix_signed(truncf(fp(local_r[1]))));
        local_r[1] = *p;
    }
    /* 24e */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        *p = r[26];
        r[16] += r[38];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    }
    /* 24f */ local_r[2] = local_r[2] - local_r[8];
    /* 250 */ local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[0])));
    /* 251 */ {
        U addr = r[29];
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        r[29] += r[46];
        v->z = local_r[2] == local_r[9];
        v->lt = local_r[2] < local_r[9];
    }
    /* 252 */ take = !v->lt;
    v->dm[0x198c] = r[21];
    v->dm[0x198d] = local_r[2];
    if (take)
        goto L258;
    /* 255 */ local_r[2] = flags(v, local_r[2] + local_r[4]);
    v->dm[0x198d] = local_r[2];
    goto L259;
L258:;
/* 258 */
L259:;
    /* 259 */ {
        U value = r[44];
        local_r[15] = flags(v, local_r[15] + 1);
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
        local_r[2] = *p;
    }
    /* 25d */ {
        U addr = r[27] + (r[46]);
        U *p = bank_mem(v, addr);
        local_r[1] = *p;
    }
    /* 25e */ {
        U addr = r[27] + (2);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(local_r[2]) + fp(local_r[1]));
            local_r[1] = rounded(fp(local_r[2]) - fp(local_r[1]));
            local_r[2] = flags(v, sum);
        }
        local_r[0] = *p;
    }
    /* 25f */ {
        U addr = r[27] + (3);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(local_r[1]) + fp(local_r[0]));
            local_r[12] = rounded(fp(local_r[1]) - fp(local_r[0]));
            local_r[1] = flags(v, sum);
        }
        local_r[8] = *p;
    }
    /* 260 */ {
        U addr = r[27] + (4);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(local_r[2]) + fp(local_r[0]));
            local_r[0] = rounded(fp(local_r[2]) - fp(local_r[0]));
            local_r[2] = sum;
        }
        local_r[15] = *p;
    }
    /* 261 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[8])));
    /* 262 */ {
        U addr = r[27] + (5);
        U *p = bank_mem(v, addr);
        local_r[4] = rounded(fp(local_r[12]) + fp(local_r[8]));
        local_r[12] = *p;
    }
    /* 263 */ local_r[11] = rounded(fp(local_r[0]) - fp(local_r[8]));
    /* 264 */ {
        U sum = rounded(fp(local_r[2]) + fp(local_r[15]));
        local_r[0] = rounded(fp(local_r[2]) - fp(local_r[15]));
        local_r[2] = sum;
    }
    /* 265 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[8]));
    /* 266 */ local_r[8] = rounded(fp(local_r[2]) + fp(local_r[12]));
    /* 267 */ {
        U sum = rounded(fp(local_r[1]) + fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[1]) - fp(local_r[15]));
        local_r[2] = sum;
    }
    /* 268 */ local_r[13] = rounded(fp(local_r[0]) - fp(local_r[12]));
    /* 269 */ local_r[10] = rounded(fp(local_r[2]) - fp(local_r[12]));
    /* 26a */ local_r[0] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 26b */ {
        U sum = rounded(fp(local_r[4]) + fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[4]) - fp(local_r[15]));
        local_r[2] = sum;
    }
    /* 26c */ local_r[4] = rounded(fp(local_r[2]) - fp(local_r[12]));
    /* 26d */ local_r[9] = flags(v, rounded(fp(local_r[1]) + fp(local_r[12])));
    /* 26e */ {
        U addr = r[27] + (6);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[1] = rounded(fp(local_r[11]) - fp(local_r[15]));
            local_r[2] = flags(v, sum);
        }
        local_r[15] = *p;
    }
    /* 26f */ {
        U addr = r[27] + (7);
        U *p = bank_mem(v, addr);
        local_r[2] = rounded(fp(local_r[2]) + fp(local_r[12]));
        local_r[11] = *p;
    }
    /* 270 */ local_r[7] = rounded(fp(local_r[1]) - fp(local_r[12]));
    /* 271 */ local_r[12] = rounded(fp(local_r[2]) - fp(local_r[15]));
    /* 272 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[15]));
    /* 273 */ local_r[1] = flags(v, rounded(fp(local_r[9]) + fp(local_r[15])));
    /* 274 */ {
        U addr = r[27] + (8);
        U *p = bank_mem(v, addr);
        local_r[6] = rounded(fp(local_r[13]) - fp(local_r[15]));
        local_r[13] = *p;
    }
    /* 275 */ local_r[2] = rounded(fp(local_r[4]) - fp(local_r[15]));
    /* 276 */ local_r[9] = rounded(fp(local_r[7]) + fp(local_r[15]));
    /* 277 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[15]));
    /* 278 */ local_r[10] = rounded(fp(local_r[10]) + fp(local_r[15]));
    /* 279 */ local_r[7] = rounded(fp(local_r[12]) - fp(local_r[11]));
    /* 27a */ local_r[4] = rounded(fp(local_r[8]) + fp(local_r[11]));
    /* 27b */ local_r[15] = rounded(fp(local_r[1]) - fp(local_r[11]));
    /* 27c */ local_r[12] = rounded(fp(local_r[6]) - fp(local_r[11]));
    /* 27d */ local_r[8] = rounded(fp(local_r[2]) + fp(local_r[11]));
    /* 27e */ local_r[9] = rounded(fp(local_r[9]) + fp(local_r[11]));
    /* 27f */ local_r[0] = flags(v, rounded(fp(local_r[0]) + fp(local_r[11])));
    /* 280 */ {
        U addr = r[27] + (9);
        U *p = bank_mem(v, addr);
        local_r[10] = rounded(fp(local_r[10]) - fp(local_r[11]));
        local_r[11] = *p;
    }
    /* 281 */ {
        U sum = rounded(fp(local_r[7]) + fp(local_r[13]));
        local_r[1] = rounded(fp(local_r[7]) - fp(local_r[13]));
        local_r[2] = sum;
    }
    /* 282 */ local_r[6] = rounded(fp(local_r[2]) + fp(local_r[11]));
    /* 283 */ local_r[7] = rounded(fp(local_r[1]) - fp(local_r[11]));
    /* 284 */ {
        U sum = rounded(fp(local_r[12]) + fp(local_r[13]));
        local_r[1] = rounded(fp(local_r[12]) - fp(local_r[13]));
        local_r[2] = sum;
    }
    /* 285 */ local_r[5] = rounded(fp(local_r[2]) + fp(local_r[11]));
    /* 286 */ local_r[12] = rounded(fp(local_r[1]) - fp(local_r[11]));
    /* 287 */ {
        U sum = rounded(fp(local_r[4]) + fp(local_r[13]));
        local_r[1] = rounded(fp(local_r[4]) - fp(local_r[13]));
        local_r[2] = sum;
    }
    /* 288 */ local_r[3] = rounded(fp(local_r[2]) + fp(local_r[11]));
    /* 289 */ local_r[4] = rounded(fp(local_r[1]) - fp(local_r[11]));
    /* 28a */ {
        U sum = rounded(fp(local_r[15]) + fp(local_r[13]));
        local_r[1] = rounded(fp(local_r[15]) - fp(local_r[13]));
        local_r[2] = sum;
    }
    /* 28b */ local_r[15] = rounded(fp(local_r[2]) - fp(local_r[11]));
    /* 28c */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[13]));
        local_r[2] = rounded(fp(local_r[8]) - fp(local_r[13]));
        local_r[8] = sum;
    }
    /* 28d */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[11]));
    /* 28e */ {
        U *p = &v->stack[253];
        *p = local_r[8];
        {
            U sum = rounded(fp(local_r[0]) + fp(local_r[13]));
            local_r[0] = rounded(fp(local_r[0]) - fp(local_r[13]));
            local_r[8] = sum;
        }
    }
    /* 28f */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[11]));
    /* 290 */ {
        U *p = &v->stack[252];
        *p = local_r[8];
        {
            U sum = rounded(fp(local_r[10]) + fp(local_r[13]));
            local_r[8] = rounded(fp(local_r[10]) - fp(local_r[13]));
            local_r[10] = sum;
        }
    }
    /* 291 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[11]));
    /* 292 */ {
        U *p = &v->stack[251];
        *p = local_r[8];
        local_r[8] = flags(v, rounded(fp(local_r[10]) - fp(local_r[11])));
    }
    /* 293 */ {
        U addr = r[27] + (10);
        U *p = bank_mem(v, addr);
        local_r[2] = rounded(fp(local_r[2]) + fp(local_r[11]));
        local_r[10] = *p;
    }
    /* 294 */ {
        U *p = &v->stack[250];
        *p = local_r[8];
        {
            U sum = rounded(fp(local_r[9]) + fp(local_r[13]));
            local_r[13] = rounded(fp(local_r[9]) - fp(local_r[13]));
            local_r[8] = sum;
        }
    }
    /* 295 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 296 */ {
        U *p = &v->stack[248];
        *p = local_r[2];
        local_r[9] = rounded(fp(local_r[8]) + fp(local_r[11]));
    }
    /* 297 */ {
        U *p = &v->stack[253];
        local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[11])));
        local_r[2] = *p;
    }
    /* 298 */ {
        U addr = r[27] + (11);
        U *p = bank_mem(v, addr);
        local_r[0] = rounded(fp(local_r[0]) + fp(local_r[11]));
        local_r[8] = *p;
    }
    /* 299 */ local_r[13] = rounded(fp(local_r[13]) - fp(local_r[11]));
    /* 29a */ local_r[11] = rounded(fp(local_r[9]) - fp(local_r[10]));
    /* 29b */ local_r[9] = rounded(fp(local_r[7]) + fp(local_r[10]));
    /* 29c */ local_r[7] = rounded(fp(local_r[6]) - fp(local_r[10]));
    /* 29d */ local_r[6] = rounded(fp(local_r[5]) + fp(local_r[10]));
    /* 29e */ local_r[5] = rounded(fp(local_r[3]) + fp(local_r[10]));
    /* 29f */ {
        U *p = &v->stack[252];
        local_r[3] = rounded(fp(local_r[2]) - fp(local_r[10]));
        local_r[2] = *p;
    }
    /* 2a0 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 2a1 */ {
        U *p = &v->stack[249];
        *p = local_r[2];
        local_r[12] = rounded(fp(local_r[12]) - fp(local_r[10]));
    }
    /* 2a2 */ {
        U *p = &v->stack[250];
        local_r[0] = rounded(fp(local_r[0]) - fp(local_r[10]));
        local_r[2] = *p;
    }
    /* 2a3 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 2a4 */ {
        U *p = &v->stack[253];
        *p = local_r[2];
        local_r[1] = rounded(fp(local_r[1]) + fp(local_r[10]));
    }
    /* 2a5 */ {
        U *p = &v->stack[251];
        local_r[15] = rounded(fp(local_r[15]) - fp(local_r[10]));
        local_r[2] = *p;
    }
    /* 2a6 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[10]));
    /* 2a7 */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[11]) - fp(local_r[8]));
    }
    /* 2a8 */ {
        U *p = &v->stack[250];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[9]) + fp(local_r[8]));
    }
    /* 2a9 */ {
        U *p = &v->stack[251];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[7]) - fp(local_r[8]));
    }
    /* 2aa */ {
        U *p = &v->stack[247];
        *p = local_r[2];
        local_r[11] = rounded(fp(local_r[12]) - fp(local_r[8]));
    }
    /* 2ab */ {
        U *p = &v->stack[248];
        local_r[7] = rounded(fp(local_r[5]) + fp(local_r[8]));
        local_r[2] = *p;
    }
    /* 2ac */ {
        U *p = &v->stack[249];
        local_r[12] = rounded(fp(local_r[2]) - fp(local_r[8]));
        local_r[2] = *p;
    }
    /* 2ad */ local_r[5] = rounded(fp(local_r[3]) + fp(local_r[8]));
    /* 2ae */ local_r[3] = rounded(fp(local_r[0]) + fp(local_r[8]));
    /* 2af */ {
        U *p = &v->stack[253];
        local_r[0] = rounded(fp(local_r[2]) - fp(local_r[8]));
        local_r[2] = *p;
    }
    /* 2b0 */ local_r[9] = rounded(fp(local_r[6]) + fp(local_r[8]));
    /* 2b1 */ local_r[6] = rounded(fp(local_r[1]) - fp(local_r[8]));
    /* 2b2 */ {
        U *p = &v->stack[252];
        local_r[1] = rounded(fp(local_r[2]) - fp(local_r[8]));
        local_r[2] = *p;
    }
    /* 2b3 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[8]));
    /* 2b4 */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        local_r[4] = flags(v, rounded(fp(local_r[4]) - fp(local_r[10])));
    }
    /* 2b5 */ {
        U addr = r[27] + (12);
        U *p = bank_mem(v, addr);
        local_r[10] = rounded(fp(local_r[13]) + fp(local_r[10]));
        local_r[13] = *p;
    }
    /* 2b6 */ {
        U *p = &v->stack[250];
        local_r[15] = rounded(fp(local_r[15]) + fp(local_r[8]));
        local_r[2] = *p;
    }
    /* 2b7 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[13]));
    /* 2b8 */ {
        U *p = &v->stack[250];
        *p = local_r[2];
        local_r[4] = rounded(fp(local_r[4]) - fp(local_r[8]));
    }
    /* 2b9 */ {
        U *p = &v->stack[251];
        local_r[10] = flags(v, rounded(fp(local_r[10]) + fp(local_r[8])));
        local_r[2] = *p;
    }
    /* 2ba */ {
        U addr = r[27] + (13);
        U *p = bank_mem(v, addr);
        local_r[2] = rounded(fp(local_r[2]) - fp(local_r[13]));
        local_r[8] = *p;
    }
    /* 2bb */ {
        U *p = &v->stack[253];
        *p = local_r[2];
        local_r[0] = rounded(fp(local_r[0]) - fp(local_r[13]));
    }
    /* 2bc */ {
        U *p = &v->stack[247];
        local_r[12] = rounded(fp(local_r[12]) - fp(local_r[13]));
        local_r[2] = *p;
    }
    /* 2bd */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[13]));
    /* 2be */ {
        U *p = &v->stack[251];
        *p = local_r[2];
        local_r[2] = rounded(fp(local_r[11]) + fp(local_r[13]));
    }
    /* 2bf */ {
        U *p = &v->stack[247];
        *p = local_r[2];
        local_r[11] = rounded(fp(local_r[9]) - fp(local_r[13]));
    }
    /* 2c0 */ {
        U *p = &v->stack[252];
        local_r[9] = rounded(fp(local_r[7]) + fp(local_r[13]));
        local_r[2] = *p;
    }
    /* 2c1 */ local_r[7] = rounded(fp(local_r[6]) + fp(local_r[13]));
    /* 2c2 */ local_r[6] = rounded(fp(local_r[5]) + fp(local_r[13]));
    /* 2c3 */ local_r[5] = rounded(fp(local_r[3]) + fp(local_r[13]));
    /* 2c4 */ local_r[3] = rounded(fp(local_r[1]) + fp(local_r[13]));
    /* 2c5 */ {
        U *p = &v->stack[250];
        local_r[1] = rounded(fp(local_r[2]) - fp(local_r[13]));
        local_r[2] = *p;
    }
    /* 2c6 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[8]));
    /* 2c7 */ {
        U *p = &v->stack[250];
        *p = local_r[2];
        local_r[15] = rounded(fp(local_r[15]) - fp(local_r[13]));
    }
    /* 2c8 */ {
        U *p = &v->stack[253];
        local_r[4] = rounded(fp(local_r[4]) - fp(local_r[13]));
        local_r[2] = *p;
    }
    /* 2c9 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[8]));
    /* 2ca */ {
        U *p = &v->stack[252];
        *p = local_r[2];
        local_r[10] = rounded(fp(local_r[10]) + fp(local_r[13]));
    }
    /* 2cb */ {
        U *p = &v->stack[251];
        local_r[0] = flags(v, rounded(fp(local_r[0]) + fp(local_r[8])));
        local_r[2] = *p;
    }
    /* 2cc */ {
        U addr = r[27] + (14);
        U *p = bank_mem(v, addr);
        local_r[2] = rounded(fp(local_r[2]) + fp(local_r[8]));
        local_r[13] = *p;
    }
    /* 2cd */ {
        U *p = &v->stack[251];
        *p = local_r[2];
        local_r[12] = rounded(fp(local_r[12]) + fp(local_r[8]));
    }
    /* 2ce */ {
        U *p = &v->stack[247];
        local_r[11] = rounded(fp(local_r[11]) - fp(local_r[8]));
        local_r[2] = *p;
    }
    /* 2cf */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[8]));
    /* 2d0 */ local_r[9] = rounded(fp(local_r[9]) + fp(local_r[8]));
    /* 2d1 */ local_r[7] = rounded(fp(local_r[7]) - fp(local_r[8]));
    /* 2d2 */ local_r[6] = rounded(fp(local_r[6]) - fp(local_r[8]));
    /* 2d3 */ local_r[5] = rounded(fp(local_r[5]) - fp(local_r[8]));
    /* 2d4 */ local_r[3] = rounded(fp(local_r[3]) - fp(local_r[8]));
    /* 2d5 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[8]));
    /* 2d6 */ local_r[15] = rounded(fp(local_r[15]) + fp(local_r[8]));
    /* 2d7 */ local_r[4] = flags(v, rounded(fp(local_r[4]) - fp(local_r[8])));
    /* 2d8 */ {
        U addr = r[27] + (15);
        U *p = bank_mem(v, addr);
        local_r[8] = rounded(fp(local_r[10]) + fp(local_r[8]));
        local_r[10] = *p;
    }
    /* 2d9 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[13]));
    /* 2da */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 2db */ v->tiny[0x1b86] = local_r[2];
    /* 2dc */ local_r[2] = rounded(fp(local_r[11]) - fp(local_r[13]));
    /* 2dd */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[10]));
    /* 2de */ v->tiny[0x1b7e] = local_r[2];
    /* 2df */ local_r[2] = rounded(fp(local_r[4]) - fp(local_r[13]));
    /* 2e0 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[10]));
    /* 2e1 */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[13]));
    /* 2e2 */ v->tiny[0x1b82] = local_r[2];
    /* 2e3 */ local_r[2] = rounded(fp(local_r[9]) + fp(local_r[13]));
    /* 2e4 */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[10]));
    /* 2e5 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 2e6 */ v->tiny[0x1b88] = local_r[8];
    /* 2e7 */ {
        U *p = &v->stack[250];
        local_r[0] = rounded(fp(local_r[0]) - fp(local_r[13]));
        local_r[8] = *p;
    }
    /* 2e8 */ v->tiny[0x1b7a] = local_r[2];
    /* 2e9 */ local_r[2] = rounded(fp(local_r[7]) - fp(local_r[13]));
    /* 2ea */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[13]));
    /* 2eb */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 2ec */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[10]));
    /* 2ed */ v->tiny[0x1b89] = local_r[2];
    /* 2ee */ local_r[2] = rounded(fp(local_r[15]) + fp(local_r[13]));
    /* 2ef */ v->tiny[0x1b80] = local_r[8];
    /* 2f0 */ {
        U *p = &v->stack[252];
        local_r[2] = rounded(fp(local_r[2]) - fp(local_r[10]));
        local_r[8] = *p;
    }
    /* 2f1 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[13]));
    /* 2f2 */ v->tiny[0x1b81] = local_r[2];
    /* 2f3 */ local_r[2] = rounded(fp(local_r[12]) + fp(local_r[13]));
    /* 2f4 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[10]));
    /* 2f5 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[13]));
    /* 2f6 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[10]));
    /* 2f7 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[10]));
    /* 2f8 */ v->tiny[0x1b84] = local_r[8];
    /* 2f9 */ {
        U *p = &v->stack[251];
        local_r[1] = rounded(fp(local_r[1]) + fp(local_r[10]));
        local_r[8] = *p;
    }
    /* 2fa */ v->tiny[0x1b7f] = local_r[0];
    /* 2fb */ v->tiny[0x1b85] = local_r[2];
    /* 2fc */ local_r[12] = rounded(fp(local_r[5]) + fp(local_r[13]));
    /* 2fd */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[13]));
    /* 2fe */ local_r[0] = rounded(fp(local_r[3]) + fp(local_r[13]));
    /* 2ff */ local_r[2] = rounded(fp(local_r[6]) - fp(local_r[13]));
    /* 300 */ v->tiny[0x1b83] = local_r[1];
    /* 301 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[10]));
    /* 302 */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[10]));
    /* 303 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[10]));
    /* 304 */ local_r[1] = flags(v, rounded(fp(local_r[0]) - fp(local_r[10])));
    /* 305 */ v->tiny[0x1b87] = local_r[12];
    /* 306 */ v->tiny[0x1b7c] = local_r[8];
    /* 307 */ v->tiny[0x1b7d] = local_r[2];
    /* 308 */ v->tiny[0x1b7b] = local_r[1];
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
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 30d */ {
        U value = r[31];
        r[20] = value;
    }
    /* 30e */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 30f */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 310 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 311 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 312 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 313 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 314 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 315 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 316 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 317 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 318 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 319 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 31a */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 31b */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 31c */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 31d */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 31e */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 31f */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 320 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 321 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 322 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 323 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 324 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
    /* 325 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 326 */ v->simd = 0;
    /* 327 */
    /* 328 */ local_r[1] = v->dm[0x1985];
    /* 329 */ local_r[2] = v->dm[0x1984];
    /* 32a */ r[20] = 0xe19e6u;
    /* 32b */ local_r[8] = 0xfffffffeu;
    /* 32c */ {
        U value = r[37];
        local_r[0] = value;
    }
    /* 32d */ count_32d = 16;
L32e:;
    /* 32e */ {
        U dm = *bank_mem(v, r[20]), pm = *bank_mem(v, r[27]);
        r[20] += r[38];
        r[27] += r[46];
        local_r[12] = flags(v, local_r[0] & local_r[8]);
        local_r[15] = dm;
        local_r[4] = pm;
    }
    /* 32f */ v->z = (int32_t)local_r[0] == (int32_t)local_r[12];
    v->lt = (int32_t)local_r[0] < (int32_t)local_r[12];
    /* 330 */ take = v->z;
    local_r[12] = rounded(fp(local_r[4]) * fp(local_r[14]));
    local_r[12] = rounded(fp(local_r[12]) * fp(local_r[15]));
    if (take)
        goto L335;
    /* 333 */ local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[12])));
    /* 334 */ goto L336;
L335:;
    /* 335 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[12])));
L336:;
    /* 336 */ local_r[0] = flags(v, local_r[0] + 1);
    /* 337 */ if (--count_32d)
        goto L32e;
    /* 338 */ v->dm[0x1984] = local_r[2];
    /* 339 */ local_r[3] = v->dm[0x1a08];
    /* 33a */ local_r[4] = v->dm[0x19c2];
    /* 33b */ local_r[2] = 0x3f800000u;
    /* 33c */ v->dm[0x1985] = local_r[1];
    /* 33d */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[3]));
    /* 33e */ local_r[12] = v->dm[0x1984];
    /* 33f */ local_r[15] = rounded(fp(local_r[3]) * fp(local_r[4]));
    /* 340 */ local_r[8] = v->dm[0x1985];
    /* 341 */ local_r[4] = v->dm[0x19c3];
    /* 342 */ local_r[11] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 343 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[4] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[15] = sum;
    }
    /* 344 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[8]));
    /* 345 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[4]));
    /* 346 */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[2]));
    /* 347 */ v->dm[0x19c3] = local_r[2];
    /* 348 */ local_r[0] = v->dm[0x1a0c];
    /* 349 */ local_r[2] = 0x3f800000u;
    /* 34a */ local_r[11] = rounded(fp(local_r[12]) - fp(local_r[15]));
    /* 34b */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 34c */ local_r[4] = v->dm[0x1a0e];
    /* 34d */ local_r[1] = v->dm[0x1a09];
    /* 34e */ local_r[12] = 0x3f800000u;
    /* 34f */ local_r[14] = rounded(fp(local_r[8]) * fp(local_r[2]));
    /* 350 */ local_r[10] = rounded(fp(local_r[11]) * fp(local_r[2]));
    /* 351 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[4]));
    /* 352 */ local_r[3] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 353 */ local_r[12] = v->dm[0x1a0d];
    /* 354 */ local_r[2] = rounded(fp(local_r[14]) + fp(local_r[2]));
    /* 355 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 356 */ v->dm[0x1a0e] = local_r[2];
    /* 357 */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[2]));
    /* 358 */ local_r[4] = v->dm[0x1a0b];
    /* 359 */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[12]));
        local_r[14] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 35a */ v->dm[0x1982] = local_r[2];
    /* 35b */ local_r[2] = rounded(fp(local_r[11]) - fp(local_r[12]));
    /* 35c */ v->dm[0x1a0d] = local_r[12];
    /* 35d */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[14]));
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[7] = sum;
    }
    /* 35e */ local_r[0] = v->dm[0x19b1];
    /* 35f */ local_r[2] = rounded(fp(local_r[11]) + fp(local_r[12]));
    /* 360 */ local_r[4] = v->dm[0x19b0];
    /* 361 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 362 */ local_r[2] = rounded(fp(local_r[3]) * fp(local_r[2]));
    /* 363 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 364 */ v->dm[0x1985] = local_r[8];
    /* 365 */ v->dm[0x1986] = local_r[8];
    /* 366 */ local_r[8] = rounded(fp(local_r[3]) * fp(local_r[7]));
    /* 367 */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 368 */ local_r[0] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 369 */ local_r[1] = v->dm[0x1a06];
    /* 36a */ local_r[1] = flags(v, local_r[1] - 1);
    /* 36b */ local_r[1] = 0x3f19999au;
    /* 36c */ v->dm[0x19b0] = local_r[2];
    /* 36d */ v->dm[0x1987] = local_r[2];
    /* 36e */ v->dm[0x19b1] = local_r[0];
    /* 36f */ v->dm[0x1988] = local_r[0];
    /* 370 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 371 */ local_r[0] = v->dm[0x199b];
    /* 372 */ v->dm[0x19c2] = local_r[15];
    /* 373 */ take = v->z;
    v->dm[0x1984] = local_r[11];
    local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    if (take)
        goto L39c;
    /* 376 */ {
        U value = r[30];
        r[20] = value;
    }
    /* 377 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 378 */ local_r[2] = v->dm[0x1988];
    /* 379 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 37a */ local_r[1] = v->dm[0x199b];
    /* 37b */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 37c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[20] += r[35];
    }
L37d:;
    /* 37d */ {
        U *p = &v->stack[254];
        local_r[2] = *p;
    }
    /* 37e */ local_r[2] = flags(v, local_r[2] - 1);
    /* 37f */ take = !v->z;
    {
        U *p = &v->stack[254];
        *p = local_r[2];
    }
    if (take)
        goto La2;
L382:;
    /* 382 */ {
        U *p = &v->stack[235];
        r[33] = *p;
    }
    /* 383 */ {
        U *p = &v->stack[236];
        r[34] = *p;
    }
    /* 384 */ {
        U *p = &v->stack[237];
        r[35] = *p;
    }
    /* 385 */ {
        U *p = &v->stack[238];
        r[16] = *p;
    }
    /* 386 */ {
        U *p = &v->stack[239];
        r[17] = *p;
    }
    /* 387 */ {
        U *p = &v->stack[240];
        r[18] = *p;
    }
    /* 388 */ {
        U *p = &v->stack[241];
        r[19] = *p;
    }
    /* 389 */ {
        U *p = &v->stack[242];
        r[21] = *p;
    }
    /* 38a */ {
        U *p = &v->stack[243];
        r[26] = *p;
    }
    /* 38b */ {
        U *p = &v->stack[244];
        r[27] = *p;
    }
    /* 38c */ {
        U *p = &v->stack[245];
        r[30] = *p;
    }
    /* 38d */ {
        U *p = &v->stack[246];
        r[31] = *p;
    }
    /* 38e */ {
        U *p = &v->stack[225];
        local_r[3] = *p;
    }
    /* 38f */ {
        U *p = &v->stack[226];
        local_r[5] = *p;
    }
    /* 390 */ {
        U *p = &v->stack[227];
        local_r[6] = *p;
    }
    /* 391 */ {
        U *p = &v->stack[228];
        local_r[7] = *p;
    }
    /* 392 */ {
        U *p = &v->stack[229];
        local_r[9] = *p;
    }
    /* 393 */ {
        U *p = &v->stack[230];
        local_r[10] = *p;
    }
    /* 394 */ {
        U *p = &v->stack[231];
        local_r[11] = *p;
    }
    /* 395 */ {
        U *p = &v->stack[232];
        local_r[13] = *p;
    }
    /* 396 */ {
        U *p = &v->stack[233];
        local_r[14] = *p;
    }
    /* 397 */ {
        U *p = &v->stack[234];
        local_r[15] = *p;
    }
    /* 398 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 399 */ v->pc = 923;
    memcpy(r, local_r, sizeof local_r);
    memcpy(s, local_s, sizeof local_s);
    return;
L39c:;
    /* 39c */ {
        U value = r[30];
        r[20] = value;
    }
    /* 39d */ local_r[0] = v->dm[0x197c];
    /* 39e */ local_r[12] = 0x3f400000u;
    /* 39f */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 3a0 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[0])));
    /* 3a1 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 3a2 */ local_r[2] = v->dm[0x1988];
    /* 3a3 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 3a4 */ local_r[0] = v->dm[0x199b];
    /* 3a5 */ local_r[1] = v->dm[0x197d];
    /* 3a6 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 3a7 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 3a8 */ local_r[2] = flags(v, rounded(fp(local_r[1]) + fp(local_r[2])));
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[20] += r[35];
    }
    goto L37d;
L3ab:;
    /* 3ab */ local_r[2] = v->dm[0x1a85];
    /* 3ac */ local_r[1] = v->dm[0x1993];
    /* 3ad */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 3ae */ v->dm[0x197c] = local_r[1];
    /* 3af */ local_r[1] = v->dm[0x1994];
    /* 3b0 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    v->dm[0x197d] = local_r[2];
    goto L15e;
L3b3:;
    /* 3b3 */ local_r[2] = local_r[1] + 1;
    /* 3b4 */ v->dm[0x1a8a] = local_r[2];
    /* 3b5 */ local_r[2] = v->dm[0x1986];
    /* 3b6 */ local_r[2] = local_r[2] & 0x7fffffffu;
    /* 3b7 */ local_r[1] = v->dm[0x1a4a];
    /* 3b8 */ local_r[0] = 0x3f0d14e4u;
    /* 3b9 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 3ba */ local_r[12] = 0x3ee5d639u;
    /* 3bb */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 3bc */ local_r[1] = rounded(fp(local_r[0]) + fp(local_r[1]));
    /* 3bd */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 3be */ local_r[0] = v->dm[0x1a7b];
    /* 3bf */ v->z = fp(local_r[0]) == fp(local_r[2]);
    v->lt = fp(local_r[0]) < fp(local_r[2]);
    /* 3c0 */ take = !v->lt;
    v->dm[0x1a8d] = local_r[2];
    v->dm[0x1a4a] = local_r[1];
    if (take)
        goto L3c7;
    /* 3c3 */ r[20] = v->dm[0x1a8d];
    /* 3c4 */ v->dm[0x1a7b] = r[20];
    goto L3c8;
L3c7:;
/* 3c7 */
L3c8:;
    /* 3c8 */ local_r[2] = v->dm[0x1a7d];
    /* 3c9 */ local_r[2] = flags(v, local_r[2] + 1);
    /* 3ca */ local_r[1] = v->dm[0x1a76];
    /* 3cb */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 3cc */ v->dm[0x1a7d] = local_r[2];
    /* 3cd */ take = !v->lt;
    if (take)
        goto L400;
    /* 3ce */ local_r[2] = v->dm[0x1a7b];
    /* 3cf */ local_r[1] = v->dm[0x1a7c];
    /* 3d0 */ v->z = fp(local_r[2]) == fp(local_r[1]);
    v->lt = fp(local_r[2]) < fp(local_r[1]);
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
    /* 3dc */ local_r[2] = v->dm[0x1a7b];
    /* 3dd */ local_r[1] = v->dm[0x1a88];
    /* 3de */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 3df */ take = !v->lt;
    if (take)
        goto L3ff;
    /* 3e0 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[2]));
    /* 3e1 */ local_r[0] = v->dm[0x1a7a];
    /* 3e2 */ v->z = fp(local_r[0]) == fp(local_r[1]);
    v->lt = fp(local_r[0]) < fp(local_r[1]);
    /* 3e3 */ take = v->lt;
    if (take)
        goto L3e9;
    /* 3e4 */ local_r[1] = v->dm[0x1a7a];
    /* 3e5 */ local_r[0] = 0x40400000u;
    /* 3e6 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 3e7 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 3e8 */ take = !v->lt;
    if (take)
        goto L3ec;
L3e9:;
    /* 3e9 */ local_r[1] = 0x3c23d70au;
    /* 3ea */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 3eb */ take = v->lt;
    if (take)
        goto L3f7;
L3ec:;
    /* 3ec */ local_r[1] = v->dm[0x1a7a];
    /* 3ed */ local_r[0] = 0x40000000u;
    /* 3ee */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 3ef */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 3f0 */ take = !v->lt;
    if (take)
        goto L3f4;
    /* 3f1 */ local_r[1] = 0x3c23d70au;
    /* 3f2 */ v->z = fp(local_r[2]) == fp(local_r[1]);
    v->lt = fp(local_r[2]) < fp(local_r[1]);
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
