/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void spring_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_199, count_1c1, count_208, count_24d, count_34b, count_381, count_3b8;
    bank_start(v, IN, OUT, 16);
    U local_r[16];
    memcpy(local_r, r, sizeof local_r);
    U local_s[16];
    memcpy(local_s, s, sizeof local_s);
    /* 007 */ r[23] += 0xffffffe8u;
    /* 008 */ {
        U value = r[32];
        local_r[2] = value;
    }
    /* 009 */ {
        U *p = &v->stack[241];
        *p = local_r[2];
    }
    /* 00a */ {
        U value = r[33];
        local_r[2] = value;
    }
    /* 00b */ {
        U *p = &v->stack[242];
        *p = local_r[2];
    }
    /* 00c */ {
        U value = r[34];
        local_r[2] = value;
    }
    /* 00d */ {
        U *p = &v->stack[243];
        *p = local_r[2];
    }
    /* 00e */ {
        U value = r[35];
        local_r[2] = value;
    }
    /* 00f */ {
        U *p = &v->stack[244];
        *p = local_r[2];
    }
    /* 010 */ {
        U value = r[16];
        local_r[2] = value;
    }
    /* 011 */ {
        U *p = &v->stack[245];
        *p = local_r[2];
    }
    /* 012 */ {
        U value = r[17];
        local_r[2] = value;
    }
    /* 013 */ {
        U *p = &v->stack[246];
        *p = local_r[2];
    }
    /* 014 */ {
        U value = r[18];
        local_r[2] = value;
    }
    /* 015 */ {
        U *p = &v->stack[247];
        *p = local_r[2];
    }
    /* 016 */ {
        U value = r[19];
        local_r[2] = value;
    }
    /* 017 */ {
        U *p = &v->stack[248];
        *p = local_r[2];
    }
    /* 018 */ {
        U value = r[21];
        local_r[2] = value;
    }
    /* 019 */ {
        U *p = &v->stack[240];
        *p = local_r[15];
    }
    /* 01a */ {
        U *p = &v->stack[237];
        *p = local_r[11];
    }
    /* 01b */ {
        U *p = &v->stack[234];
        *p = local_r[7];
    }
    /* 01c */ {
        U *p = &v->stack[233];
        *p = local_r[6];
    }
    /* 01d */ {
        U *p = &v->stack[253];
        *p = r[31];
    }
    /* 01e */ {
        U *p = &v->stack[252];
        *p = r[30];
    }
    /* 01f */ {
        U *p = &v->stack[251];
        *p = r[27];
    }
    /* 020 */ {
        U *p = &v->stack[250];
        *p = r[26];
    }
    /* 021 */ {
        U *p = &v->stack[239];
        *p = local_r[14];
    }
    /* 022 */ {
        U *p = &v->stack[238];
        *p = local_r[13];
    }
    /* 023 */ {
        U *p = &v->stack[236];
        *p = local_r[10];
    }
    /* 024 */ {
        U *p = &v->stack[235];
        *p = local_r[9];
    }
    /* 025 */ {
        U *p = &v->stack[232];
        *p = local_r[5];
    }
    /* 026 */ {
        U *p = &v->stack[231];
        *p = local_r[3];
    }
    /* 027 */ {
        U *p = &v->stack[249];
        *p = local_r[2];
    }
    /* 028 */ local_r[15] = 0x3ba3d700u;
    /* 029 */ local_r[0] = v->dm[0x1833];
    /* 02a */ {
        U value = local_r[8];
        local_r[11] = rounded(fp(local_r[0]) * fp(local_r[15]));
        r[20] = value;
    }
    /* 02b */ local_r[2] = v->dm[0x1832];
    /* 02c */ local_r[0] = 0x3f7eb852u;
    /* 02d */ local_r[15] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 02e */ local_r[1] = v->dm[0x18d2];
    /* 02f */ local_r[7] = 0x3f7fbe77u;
    /* 030 */ local_r[6] = 0x3a831200u;
    /* 031 */ local_r[2] = v->dm[0x18d1];
    /* 032 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[0] = sum;
    }
    /* 033 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 034 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 035 */ local_s[7] = r[87] = 0x3f7fbe77u;
    /* 036 */ local_s[6] = r[86] = 0x3a831200u;
    /* 037 */ r[19] = 0xe1874u;
    /* 038 */ r[21] = 0xe187cu;
    /* 039 */ v->dm[0x1832] = local_r[0];
    /* 03a */ v->dm[0x18d2] = local_r[2];
    /* 03b */ v->simd = 1;
    /* 03c */
    /* 03d */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 03e */ {
        U value = r[19];
        local_r[11] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_s[11] = rounded(fp(local_s[2]) * fp(local_s[6]));
        r[18] = value;
    }
    /* 03f */ {
        U addr = r[19];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[19] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 040 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[7]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 041 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[11] = rounded(fp(local_r[2]) * fp(local_r[6]));
            local_r[1] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[11] = rounded(fp(local_s[2]) * fp(local_s[6]));
            local_s[1] = flags(v, sum);
        }
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 042 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[18] += 2;
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_s[1] = rounded(fp(local_s[2]) * fp(local_s[6]));
    }
    /* 043 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 044 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += 2;
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_s[15] = rounded(fp(local_s[2]) * fp(local_s[7]));
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 045 */ {
        U value = r[19];
        {
            U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
            local_r[2] = rounded(fp(local_r[2]) * fp(local_r[6]));
            local_r[0] = sum;
        }
        {
            U sum = rounded(fp(local_s[11]) + fp(local_s[15]));
            local_s[2] = rounded(fp(local_s[2]) * fp(local_s[6]));
            local_s[0] = flags(v, sum);
        }
        r[31] = value;
    }
    /* 046 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[0];
        *q = local_s[0];
        r[18] += 2;
    }
    /* 047 */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[0] = *p;
        local_s[0] = *q;
    }
    /* 048 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[7]));
    local_s[0] = rounded(fp(local_s[0]) * fp(local_s[7]));
    /* 049 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    local_s[1] = flags(v, rounded(fp(local_s[1]) + fp(local_s[0])));
    /* 04a */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[1];
        *q = local_s[1];
        r[18] += 2;
    }
    /* 04b */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[18] += r[37];
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 04c */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
    local_s[1] = rounded(fp(local_s[1]) * fp(local_s[7]));
    /* 04d */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    local_s[2] = flags(v, rounded(fp(local_s[2]) + fp(local_s[1])));
    /* 04e */ {
        U addr = r[18];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[18] += 2;
    }
    /* 04f */ v->simd = 0;
    /* 050 */
    /* 051 */ local_r[2] = v->dm[0x18cf];
    /* 052 */ local_r[15] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 053 */ local_r[2] = v->dm[0x1852];
    /* 054 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 055 */ local_r[2] = v->dm[0x18d0];
    /* 056 */ local_r[11] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 057 */ local_r[2] = v->dm[0x1851];
    /* 058 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[0] = sum;
    }
    /* 059 */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 05a */ local_r[1] = flags(v, local_r[12]);
    /* 05b */ take = v->z;
    v->dm[0x1851] = local_r[2];
    v->dm[0x18cf] = local_r[0];
    if (take)
        goto L424;
    /* 05e */ {
        U value = r[39];
        local_r[2] = local_r[4] + 1;
        local_r[1] = value;
    }
    /* 05f */ local_r[2] = local_r[2] - local_r[8];
    /* 060 */ {
        U value = local_r[2];
        local_r[0] = local_r[12] - 1;
        r[36] = value;
    }
    /* 061 */ local_r[2] = 0x2u;
    /* 062 */ local_r[2] = local_r[4] + local_r[2];
    /* 063 */ r[20] += r[36];
    local_r[2] = local_r[2] - local_r[8];
    /* 064 */ local_r[12] = 0x2u;
    /* 065 */ {
        U value = local_r[2];
        local_r[2] = local_r[12] - local_r[2];
        r[35] = value;
    }
    /* 066 */ {
        U value = local_r[2];
        local_r[2] = shift_word(local_r[0], (int32_t)local_r[1]);
        r[34] = value;
    }
    /* 067 */ local_r[2] = flags(v, local_r[2] + 1);
    /* 068 */ r[16] = 0xb8086u;
    /* 069 */ r[26] = 0x0u;
    /* 06a */ {
        U *p = &v->stack[254];
        *p = local_r[2];
    }
L6b:;
    /* 06b */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 06c */ local_r[2] = v->dm[0xc6a];
    /* 06d */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 06e */ v->dm[0x1812] = local_r[12];
    /* 06f */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        local_r[8] = *p;
    }
    /* 070 */ {
        U value = r[20];
        local_r[10] = rounded(fp(local_r[8]) * fp(local_r[2]));
        r[30] = value;
    }
    /* 071 */ local_r[11] = rounded(fp(local_r[12]) + fp(local_r[10]));
    /* 072 */ local_r[3] = v->dm[0x1891];
    /* 073 */ local_r[1] = 0x3f800000u;
    /* 074 */ local_r[0] = v->dm[0x1841];
    /* 075 */ local_r[13] = rounded(fp(local_r[1]) - fp(local_r[3]));
    /* 076 */ local_r[6] = v->dm[0x1892];
    /* 077 */ {
        U sum = rounded(fabsf(fp(local_r[11])));
        local_r[12] = rounded(fp(local_r[3]) * fp(local_r[6]));
        local_r[2] = sum;
    }
    /* 078 */ local_r[4] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 079 */ local_r[1] = v->dm[0x183f];
    /* 07a */ local_r[7] = v->dm[0x1840];
    /* 07b */ local_r[8] = rounded(fp(local_r[13]) * fp(local_r[2]));
    /* 07c */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[8] = sum;
    }
    /* 07d */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[7]));
    /* 07e */ local_r[15] = 0x3c23d70au;
    /* 07f */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 080 */ local_r[0] = flags(v, rounded(fminf(fp(local_r[8]), fp(local_r[15]))));
    /* 081 */ local_r[14] = 0x38d1b717u;
    /* 082 */ v->z = fp(local_r[2]) == fp(local_r[14]);
    v->lt = fp(local_r[2]) < fp(local_r[14]);
    /* 083 */ v->dm[0x1813] = local_r[10];
    /* 084 */ v->dm[0x1814] = local_r[11];
    /* 085 */ take = !v->lt;
    v->dm[0x1840] = local_r[2];
    v->dm[0x1892] = local_r[0];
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
    /* 090 */ local_r[2] = v->dm[0x1814];
    /* 091 */ local_r[4] = 0x3ca3d70au;
    /* 092 */ local_r[1] = v->dm[0x1849];
    /* 093 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 094 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 095 */ local_r[2] = 0x3cc94e10u;
    /* 096 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 097 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 098 */ local_r[2] = 0x3fbc9fb5u;
    /* 099 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 09a */ local_r[1] = 0x400ebae1u;
    /* 09b */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 09c */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 09d */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 09e */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 09f */ local_r[13] = 0x3d2fc7fdu;
    /* 0a0 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[13]));
    /* 0a1 */ local_r[14] = 0x3f75e991u;
    /* 0a2 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0a3 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[14]));
    /* 0a4 */ local_r[15] = 0x3fe9bddbu;
    /* 0a5 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0a6 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[15]));
    /* 0a7 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0a8 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 0a9 */ local_r[7] = 0x3dad1ce6u;
    /* 0aa */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 0ab */ local_r[6] = 0x3f855840u;
    /* 0ac */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0ad */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 0ae */ local_r[5] = 0x3fec40b6u;
    /* 0af */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0b0 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[5]));
    /* 0b1 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0b2 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 0b3 */ local_r[3] = 0x3e025243u;
    /* 0b4 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[3]));
    /* 0b5 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0b6 */ local_r[1] = 0x3f72a7f8u;
    /* 0b7 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0b8 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0b9 */ local_r[1] = 0x3fdf6052u;
    /* 0ba */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0bb */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0bc */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 0bd */ local_r[11] = 0x3e105cfcu;
    /* 0be */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[11]));
    /* 0bf */ local_r[10] = 0x3f2923d3u;
    /* 0c0 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0c1 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[10]));
    /* 0c2 */ local_r[9] = 0x3fc09f6du;
    /* 0c3 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0c4 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[9]));
    /* 0c5 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0c6 */ local_r[4] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 0c7 */ v->dm[0x180e] = local_r[4];
    /* 0c8 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0xca;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb2092);
    local_r[0] = r[0];
    r[23]++;
    /* 0cb */ local_r[2] = flags(v, local_r[0]);
    /* 0cc */ take = v->z;
    if (take)
        goto Ld1;
    /* 0cd */ r[20] = 0x0u;
    /* 0ce */ v->dm[0x180e] = r[20];
    goto Ld2;
Ld1:;
/* 0d1 */
Ld2:;
    /* 0d2 */ local_r[1] = v->dm[0x180e];
    /* 0d3 */ local_r[2] = 0x3f19999au;
    /* 0d4 */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 0d5 */ local_r[2] = 0x3c7190e1u;
    /* 0d6 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 0d7 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 0d8 */ local_r[2] = 0x3f625940u;
    /* 0d9 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 0da */ local_r[0] = 0x3fab46a8u;
    /* 0db */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 0dc */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0dd */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 0de */ local_r[2] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 0df */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[14]));
    /* 0e0 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[13]));
    /* 0e1 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0e2 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0e3 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[15]));
    /* 0e4 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0e5 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 0e6 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 0e7 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 0e8 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0e9 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0ea */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[5]));
    /* 0eb */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0ec */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 0ed */ local_r[1] = 0x3f72a7f8u;
    /* 0ee */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0ef */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[3]));
    /* 0f0 */ local_r[12] = 0x3fdf6052u;
    /* 0f1 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0f2 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0f3 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 0f4 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0f5 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 0f6 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[10]));
    /* 0f7 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[11]));
    /* 0f8 */ local_r[4] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0f9 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0fa */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[9]));
    /* 0fb */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 0fc */ local_r[8] = v->dm[0x184b];
    local_r[4] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    v->pc = 0xfe;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb209b);
    local_r[0] = r[0];
    /* 0ff */ local_r[1] = v->dm[0x18fc];
    /* 100 */ local_r[2] = v->dm[0x18f8];
    /* 101 */ {
        U value = local_r[0];
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
        local_r[4] = value;
    }
    /* 102 */ local_r[12] = v->dm[0x18fd];
    /* 103 */ local_r[3] = v->dm[0x18f9];
    /* 104 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[0] = sum;
    }
    /* 105 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[0]));
    /* 106 */ local_r[8] = rounded(fp(local_r[3]) * fp(local_r[1]));
    /* 107 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 108 */ v->dm[0x182e] = local_r[12];
    /* 109 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 10a */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 10b */ r[20] = v->dm[0x1856];
    /* 10c */ v->dm[0x182d] = local_r[1];
    /* 10d */ v->dm[0x18fc] = local_r[1];
    /* 10e */ local_r[1] = v->dm[0x18fa];
    /* 10f */ {
        U value = r[20];
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
        local_r[2] = value;
    }
    /* 110 */ v->dm[0x182c] = local_r[0];
    /* 111 */ v->dm[0x18fd] = local_r[0];
    /* 112 */ local_r[0] = v->dm[0x1840];
    /* 113 */ local_r[2] = flags(v, local_r[2] + 1);
    /* 114 */ local_r[8] = 0x4f516au;
    /* 115 */ v->dm[0x180e] = local_r[1];
    /* 116 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 117 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        v->z = local_r[2] == local_r[8];
        v->lt = local_r[2] < local_r[8];
    }
    /* 118 */ v->dm[0x1856] = local_r[2];
    /* 119 */ take = v->lt;
    if (take)
        goto L11e;
    /* 11a */ r[20] = 0x4e18eau;
    /* 11b */ v->dm[0x1856] = r[20];
    goto L11f;
L11e:;
/* 11e */
L11f:;
    /* 11f */ local_r[2] = v->dm[0x1890];
    /* 120 */ local_r[1] = v->dm[0x188d];
    /* 121 */ local_r[0] = v->dm[0x188e];
    /* 122 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 123 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[12]));
    /* 124 */ v->dm[0x188e] = local_r[0];
    /* 125 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 126 */ local_r[1] = rounded(fp(local_r[0]) + fp(local_r[1]));
    /* 127 */ local_r[0] = flags(v, local_r[1] & 0x7fffffffu);
    /* 128 */ v->z = fp(local_r[0]) == fp(local_r[2]);
    v->lt = fp(local_r[0]) < fp(local_r[2]);
    /* 129 */ v->dm[0x188d] = local_r[1];
    /* 12a */ take = !v->lt;
    if (take)
        goto L134;
    /* 12b */ local_r[2] = v->dm[0x188d];
    /* 12c */ local_r[1] = v->dm[0x188f];
    /* 12d */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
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
    /* 135 */ local_r[2] = v->dm[0x188d];
    /* 136 */ v->dm[0x188f] = local_r[2];
    /* 137 */ local_r[1] = v->dm[0x1839];
    /* 138 */ local_r[1] = rounded((float)(int32_t)local_r[1]);
    /* 139 */ local_r[11] = 0x3f800000u;
    /* 13a */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[11]));
    /* 13b */ local_r[0] = v->dm[0x18d2];
    /* 13c */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 13d */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 13e */ v->dm[0x183d] = local_r[2];
    /* 13f */ local_r[0] = fix_signed(truncf(fp(local_r[2])));
    /* 140 */ local_r[1] = rounded((float)(int32_t)local_r[0]);
    /* 141 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 142 */ v->dm[0x181a] = local_r[2];
    /* 143 */ local_r[15] = rounded(fp(local_r[2]) * fp(local_r[2]));
    /* 144 */ local_r[4] = 0x3f000000u;
    /* 145 */ local_r[1] = 0x3fc00000u;
    /* 146 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 147 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 148 */ local_r[10] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 149 */ local_r[1] = v->dm[0x1856];
    /* 14a */ local_r[1] = local_r[1] - local_r[0];
    /* 14b */ local_r[14] = local_r[1] - 1;
    /* 14c */ v->dm[0x181e] = local_r[14];
    /* 14d */ local_r[5] = 0x40000000u;
    /* 14e */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[12]));
        local_r[10] = rounded(fp(local_r[2]) * fp(local_r[5]));
        local_r[1] = sum;
    }
    /* 14f */ v->dm[0x1831] = local_r[1];
    /* 150 */ local_r[2] = rounded(fp(local_r[15]) - fp(local_r[2]));
    /* 151 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = flags(v, sum);
    }
    /* 152 */ v->dm[0x182f] = local_r[1];
    /* 153 */ local_r[4] = 0x4e18eau;
    /* 154 */ v->z = local_r[14] == local_r[4];
    v->lt = local_r[14] < local_r[4];
    /* 155 */ take = !v->lt;
    v->dm[0x1830] = local_r[2];
    v->dm[0x1819] = local_r[0];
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
        local_r[2] = value;
    }
    /* 15f */ local_r[2] = flags(v, local_r[2] + 1);
    /* 160 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = local_r[2] == local_r[8];
        v->lt = local_r[2] < local_r[8];
        local_r[1] = *p;
    }
    /* 161 */ local_r[12] = v->dm[0x182f];
    /* 162 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 163 */ take = v->lt;
    v->dm[0x180e] = local_r[1];
    v->dm[0x181e] = local_r[2];
    if (take)
        goto L16a;
    /* 166 */ r[20] = 0x4e18eau;
    /* 167 */ v->dm[0x181e] = r[20];
    goto L16b;
L16a:;
/* 16a */
L16b:;
    /* 16b */ r[20] = v->dm[0x181e];
    /* 16c */ local_r[2] = v->dm[0x1830];
    /* 16d */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 16e */ {
        U value = r[20];
        local_r[12] = rounded(fp(local_r[12]) * fp(local_r[2]));
        local_r[2] = value;
    }
    /* 16f */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 170 */ local_r[2] = flags(v, local_r[2] + 1);
    /* 171 */ v->z = local_r[2] == local_r[8];
    v->lt = local_r[2] < local_r[8];
    /* 172 */ take = v->lt;
    v->dm[0x180e] = local_r[1];
    v->dm[0x181e] = local_r[2];
    if (take)
        goto L179;
    /* 175 */ r[20] = 0x4e18eau;
    /* 176 */ v->dm[0x181e] = r[20];
    goto L17a;
L179:;
/* 179 */
L17a:;
    /* 17a */ local_r[12] = v->dm[0x183e];
    /* 17b */ local_r[8] = v->dm[0x1840];
    /* 17c */ r[20] = v->dm[0x181e];
    /* 17d */ local_r[15] = v->dm[0x1831];
    /* 17e */ {
        U value = r[20];
        local_r[2] = value;
    }
    /* 17f */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[0] = local_r[2] + local_r[0];
        local_r[2] = *p;
    }
    /* 180 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[15]));
    /* 181 */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 182 */ local_r[1] = flags(v, local_r[0] - local_r[12]);
    /* 183 */ v->z = local_r[1] == local_r[4];
    v->lt = local_r[1] < local_r[4];
    /* 184 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[8]));
    /* 185 */ v->dm[0x180e] = local_r[2];
    /* 186 */ take = !v->lt;
    v->dm[0x1814] = local_r[0];
    v->dm[0x181f] = local_r[1];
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
    /* 191 */ local_r[1] = v->dm[0x1835];
    /* 192 */ local_r[2] = flags(v, local_r[1]);
    /* 193 */ take = (v->lt || v->z);
    {
        U value = r[37];
        r[36] = value;
    }
    v->dm[0x1815] = r[36];
    if (take)
        goto L1ac;
    /* 196 */ local_r[0] = v->dm[0x181f];
    /* 197 */ r[20] = 0xe1836u;
    /* 198 */ {
        U value = r[39];
        local_r[2] = value;
    }
    /* 199 */ count_199 = local_r[1];
    if (!count_199 || count_199 > 100000)
        bank_fail(v, "loop", count_199);
L19a:;
    /* 19a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[2] = 0u - local_r[2];
        local_r[1] = *p;
    }
    /* 19b */ local_r[1] = flags(v, local_r[0] - local_r[1]);
    /* 19c */ v->z = local_r[1] == local_r[4];
    v->lt = local_r[1] < local_r[4];
    /* 19d */ v->dm[0x181e] = local_r[1];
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
    /* 1a5 */ local_r[1] = flags(v, rounded((float)(int32_t)local_r[2]));
    /* 1a6 */ local_r[12] = v->dm[0x1815];
    /* 1a7 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 1a8 */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 1a9 */ local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[12])));
    /* 1aa */ v->dm[0x1810] = local_r[8];
    /* 1ab */ v->dm[0x1815] = local_r[1];
    if (--count_199)
        goto L19a;
L1ac:;
    /* 1ac */ local_r[2] = v->dm[0x1855];
    /* 1ad */ v->dm[0x1818] = local_r[2];
    /* 1ae */ local_r[2] = flags(v, local_r[2] + 1);
    /* 1af */ v->dm[0x1855] = local_r[2];
    /* 1b0 */ local_r[1] = 0xb99a6u;
    /* 1b1 */ v->z = local_r[2] == local_r[1];
    v->lt = local_r[2] < local_r[1];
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
    /* 1ba */ local_r[2] = v->dm[0x1818];
    /* 1bb */ local_r[1] = 0xb8086u;
    /* 1bc */ local_r[2] = flags(v, local_r[2] - local_r[1]);
    /* 1bd */ local_r[4] = v->dm[0x18c3];
    /* 1be */ local_r[8] = v->dm[0x184c];
    /* 1bf */ local_r[13] = 0x1920u;
    /* 1c0 */ local_r[1] = v->dm[0x180e];
    /* 1c1 */ count_1c1 = 101;
L1c2:;
    /* 1c2 */ local_r[0] = local_r[2] - local_r[4];
    /* 1c3 */ local_r[0] = flags(v, local_r[0]);
    /* 1c4 */ take = !v->lt;
    if (take)
        goto L1c7;
    /* 1c5 */ local_r[0] = flags(v, local_r[0] + local_r[13]);
    /* 1c6 */ goto L1c8;
L1c7:;
/* 1c7 */
L1c8:;
    /* 1c8 */ {
        U value = local_r[0];
        local_r[12] = rounded(fp(local_r[8]) * fp(local_r[1]));
        r[33] = value;
    }
    /* 1c9 */ {
        U value = local_r[2];
        local_r[2] = flags(v, local_r[0]);
        r[32] = value;
    }
    /* 1ca */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[15] = *p;
    }
    /* 1cb */ local_r[12] = rounded(fp(local_r[15]) - fp(local_r[12]));
    /* 1cc */ local_r[15] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 1cd */ {
        U value = local_r[12];
        local_r[15] = flags(v, rounded(fp(local_r[1]) + fp(local_r[15])));
        local_r[1] = value;
    }
    /* 1ce */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = local_r[15];
    }
    if (--count_1c1)
        goto L1c2;
    /* 1cf */ local_r[4] = v->dm[0x18ea];
    /* 1d0 */ local_r[3] = v->dm[0x18e6];
    /* 1d1 */ v->dm[0x1854] = local_r[0];
    /* 1d2 */ local_r[2] = v->dm[0x18eb];
    /* 1d3 */ local_r[0] = rounded(fp(local_r[3]) * fp(local_r[4]));
    /* 1d4 */ v->dm[0x180e] = local_r[12];
    /* 1d5 */ local_r[12] = rounded(fp(local_r[0]) + fp(local_r[2]));
    /* 1d6 */ local_r[1] = v->dm[0x18e8];
    /* 1d7 */ local_r[6] = v->dm[0x18f0];
    /* 1d8 */ local_r[0] = v->dm[0x18ec];
    /* 1d9 */ local_r[9] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 1da */ local_r[15] = rounded(fp(local_r[0]) * fp(local_r[6]));
    /* 1db */ local_r[1] = v->dm[0x18f1];
    /* 1dc */ local_r[14] = rounded(fp(local_r[15]) + fp(local_r[1]));
    /* 1dd */ local_r[8] = v->dm[0x18ee];
    /* 1de */ local_r[1] = rounded(fp(local_r[14]) * fp(local_r[8]));
    /* 1df */ v->dm[0x1824] = local_r[1];
    /* 1e0 */ local_r[1] = v->dm[0x18e4];
    /* 1e1 */ local_r[10] = v->dm[0x18e0];
    /* 1e2 */ local_r[2] = v->dm[0x18e5];
    /* 1e3 */ local_r[8] = rounded(fp(local_r[10]) * fp(local_r[1]));
    /* 1e4 */ local_r[15] = rounded(fp(local_r[8]) + fp(local_r[2]));
    /* 1e5 */ local_r[7] = v->dm[0x180e];
    /* 1e6 */ local_r[2] = v->dm[0x18e7];
    /* 1e7 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 1e8 */ v->dm[0x18eb] = local_r[12];
    /* 1e9 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 1ea */ local_r[2] = rounded(fp(local_r[12]) - fp(local_r[2]));
    /* 1eb */ local_r[2] = rounded(fp(local_r[3]) * fp(local_r[2]));
    /* 1ec */ local_r[2] = rounded(fp(local_r[4]) + fp(local_r[2]));
    /* 1ed */ v->dm[0x18ea] = local_r[2];
    /* 1ee */ local_r[2] = v->dm[0x18ed];
    /* 1ef */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[9]));
    /* 1f0 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[14]));
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 1f1 */ local_r[2] = v->dm[0x18e1];
    /* 1f2 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[4] = sum;
    }
    /* 1f3 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 1f4 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 1f5 */ local_r[0] = rounded(fp(local_r[6]) + fp(local_r[0]));
    /* 1f6 */ local_r[2] = rounded(fp(local_r[12]) - fp(local_r[2]));
    /* 1f7 */ v->dm[0x18f0] = local_r[0];
    /* 1f8 */ local_r[0] = rounded(fp(local_r[10]) * fp(local_r[2]));
    /* 1f9 */ local_r[0] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 1fa */ local_r[1] = v->dm[0x18e2];
    /* 1fb */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 1fc */ local_r[12] = v->dm[0x1814];
    /* 1fd */ v->dm[0x182e] = local_r[2];
    /* 1fe */ r[20] = 0xe1860u;
    /* 1ff */ v->dm[0x1826] = local_r[9];
    /* 200 */ v->dm[0x18f1] = local_r[14];
    /* 201 */ v->dm[0x182c] = local_r[15];
    /* 202 */ v->dm[0x18e5] = local_r[15];
    /* 203 */ local_r[8] = 0x3f266666u;
    /* 204 */ v->dm[0x182d] = local_r[0];
    /* 205 */ v->dm[0x18e4] = local_r[0];
    /* 206 */ local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[12])));
    /* 207 */ local_r[2] = v->dm[0x1854];
    /* 208 */ count_208 = 4;
L209:;
    /* 209 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        local_r[0] = *p;
    }
    /* 20a */ local_r[0] = local_r[2] - local_r[0];
    /* 20b */ local_r[0] = flags(v, local_r[0]);
    /* 20c */ take = !v->lt;
    if (take)
        goto L20f;
    /* 20d */ local_r[0] = flags(v, local_r[0] + local_r[13]);
    /* 20e */ goto L210;
L20f:;
/* 20f */
L210:;
    /* 210 */ {
        U value = local_r[0];
        local_r[12] = rounded(fp(local_r[1]) * fp(local_r[8]));
        r[33] = value;
    }
    /* 211 */ {
        U value = local_r[2];
        local_r[2] = flags(v, local_r[0]);
        r[32] = value;
    }
    /* 212 */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[4] = *p;
    }
    /* 213 */ local_r[12] = rounded(fp(local_r[4]) - fp(local_r[12]));
    /* 214 */ local_r[4] = rounded(fp(local_r[12]) * fp(local_r[8]));
    /* 215 */ {
        U value = local_r[12];
        local_r[4] = flags(v, rounded(fp(local_r[1]) + fp(local_r[4])));
        local_r[1] = value;
    }
    /* 216 */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = local_r[4];
    }
    if (--count_208)
        goto L209;
    /* 217 */ v->dm[0x180e] = local_r[12];
    /* 218 */ v->dm[0x1853] = local_r[0];
    /* 219 */ v->dm[0x1854] = local_r[0];
    /* 21a */ v->dm[0x1816] = r[36];
    /* 21b */ v->dm[0x1817] = r[36];
    /* 21c */ local_r[2] = v->dm[0x182a];
    /* 21d */ v->dm[0x181c] = local_r[2];
    /* 21e */ local_r[15] = local_r[2] + 1;
    /* 21f */ local_r[0] = v->dm[0x18ba];
    /* 220 */ local_r[2] = v->dm[0x18bb];
    /* 221 */ local_r[1] = v->dm[0x18b0];
    /* 222 */ v->dm[0x18ba] = local_r[1];
    /* 223 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 224 */ local_r[4] = v->dm[0x18bc];
    /* 225 */ local_r[12] = v->dm[0x180e];
    /* 226 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 227 */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 228 */ v->dm[0x18b0] = local_r[12];
    /* 229 */ local_r[1] = v->dm[0x189c];
    /* 22a */ local_r[0] = v->dm[0x18bd];
    /* 22b */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 22c */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 22d */ local_r[0] = v->dm[0x18be];
    /* 22e */ local_r[12] = v->dm[0x188c];
    /* 22f */ local_r[8] = v->dm[0x18a6];
    /* 230 */ local_r[0] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 231 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 232 */ v->dm[0x18a6] = local_r[1];
    /* 233 */ v->dm[0x189c] = local_r[2];
    /* 234 */ local_r[1] = v->dm[0x182b];
    /* 235 */ local_r[1] = flags(v, local_r[1] + local_r[12]);
    /* 236 */ v->z = local_r[15] == local_r[1];
    v->lt = local_r[15] < local_r[1];
    /* 237 */ v->dm[0x182a] = local_r[15];
    /* 238 */ local_r[1] = v->dm[0x18bf];
    /* 239 */ take = v->lt;
    local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    v->dm[0x1845] = local_r[2];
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
    /* 247 */ local_r[15] = 0x3e000000u;
    /* 248 */ r[17] = 0xe1864u;
    /* 249 */ r[18] = 0xe1894u;
    /* 24a */ r[20] = 0xe18a8u;
    /* 24b */ r[19] = 0xe189eu;
    /* 24c */ r[21] = 0xe18b2u;
    /* 24d */ count_24d = 8;
L24e:;
    /* 24e */ local_r[2] = v->dm[0x1845];
    /* 24f */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[15]));
        local_r[12] = *p;
    }
    /* 250 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        local_r[14] = flags(v, rounded(fp(local_r[8]) + fp(local_r[12])));
        local_r[1] = *p;
    }
    /* 251 */ local_r[4] = v->dm[0x18bb];
    /* 252 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[2] = *p;
    }
    /* 253 */ local_r[4] = v->dm[0x18bc];
    /* 254 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[14]));
            local_r[8] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[12] = flags(v, sum);
        }
        local_r[2] = *p;
    }
    /* 255 */ local_r[4] = v->dm[0x18bd];
    /* 256 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        {
            U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[2]) * fp(local_r[4]));
            local_r[8] = flags(v, sum);
        }
        local_r[0] = *p;
    }
    /* 257 */ local_r[4] = v->dm[0x18be];
    /* 258 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[19] += r[38];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
            local_r[2] = flags(v, sum);
        }
    }
    /* 259 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        r[21] += r[38];
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[0])));
    }
    /* 25a */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[18] += r[38];
    }
    /* 25b */ {
        U value = r[18];
        r[27] = value;
    }
    /* 25c */ r[18] = v->dm[0x181c];
    /* 25d */ local_r[1] = v->dm[0x18bf];
    /* 25e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[14];
        r[20] += r[38];
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    }
    /* 25f */ v->dm[0x1810] = local_r[1];
    /* 260 */ v->dm[0x180e] = local_r[1];
    /* 261 */ {
        U addr = r[18] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[1];
    }
    /* 262 */ {
        U value = r[44];
        r[18] = value;
    }
    /* 263 */ local_r[1] = v->dm[0x181c];
    /* 264 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[2] = *p;
    }
    /* 265 */ {
        U value = r[18];
        local_r[2] = flags(v, local_r[1] - local_r[2]);
        r[44] = value;
    }
    /* 266 */ local_r[1] = v->dm[0x182b];
    /* 267 */ v->z = local_r[2] == local_r[1];
    v->lt = local_r[2] < local_r[1];
    /* 268 */ v->dm[0x181b] = local_r[2];
    /* 269 */ take = !v->lt;
    if (take)
        goto L26e;
    /* 26a */ local_r[1] = v->dm[0x188c];
    /* 26b */ local_r[2] = flags(v, local_r[2] + local_r[1]);
    v->dm[0x181b] = local_r[2];
    goto L26f;
L26e:;
/* 26e */
L26f:;
    /* 26f */ r[18] = v->dm[0x181b];
    /* 270 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        local_r[2] = *p;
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
        *p = local_r[2];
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
    /* 277 */ local_r[2] = v->dm[0x186c];
    /* 278 */ local_r[1] = v->dm[0x186d];
    /* 279 */ {
        U sum = rounded(fp(local_r[2]) + fp(local_r[1]));
        local_r[1] = rounded(fp(local_r[2]) - fp(local_r[1]));
        local_r[2] = sum;
    }
    /* 27a */ local_r[0] = v->dm[0x186e];
    /* 27b */ local_r[8] = v->dm[0x186f];
    /* 27c */ {
        U sum = rounded(fp(local_r[1]) + fp(local_r[0]));
        local_r[12] = rounded(fp(local_r[1]) - fp(local_r[0]));
        local_r[1] = sum;
    }
    /* 27d */ {
        U sum = rounded(fp(local_r[2]) + fp(local_r[0]));
        local_r[0] = rounded(fp(local_r[2]) - fp(local_r[0]));
        local_r[2] = sum;
    }
    /* 27e */ local_r[7] = rounded(fp(local_r[1]) - fp(local_r[8]));
    /* 27f */ local_r[1] = v->dm[0x1870];
    /* 280 */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[8]));
    /* 281 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[8]));
    /* 282 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[8]));
    /* 283 */ {
        U sum = rounded(fp(local_r[12]) + fp(local_r[1]));
        local_r[14] = rounded(fp(local_r[12]) - fp(local_r[1]));
        local_r[10] = sum;
    }
    /* 284 */ local_r[12] = v->dm[0x1871];
    /* 285 */ {
        U sum = rounded(fp(local_r[2]) + fp(local_r[1]));
        local_r[15] = rounded(fp(local_r[2]) - fp(local_r[1]));
        local_r[9] = sum;
    }
    /* 286 */ {
        U sum = rounded(fp(local_r[0]) + fp(local_r[1]));
        local_r[0] = rounded(fp(local_r[0]) - fp(local_r[1]));
        local_r[13] = sum;
    }
    /* 287 */ {
        U sum = rounded(fp(local_r[7]) + fp(local_r[1]));
        local_r[2] = rounded(fp(local_r[7]) - fp(local_r[1]));
        local_r[8] = sum;
    }
    /* 288 */ local_r[7] = rounded(fp(local_r[0]) - fp(local_r[12]));
    /* 289 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[12]));
    /* 28a */ local_r[0] = rounded(fp(local_r[2]) + fp(local_r[12]));
    /* 28b */ local_r[15] = rounded(fp(local_r[13]) + fp(local_r[12]));
    /* 28c */ local_r[2] = rounded(fp(local_r[10]) - fp(local_r[12]));
    /* 28d */ local_r[13] = v->dm[0x1872];
    /* 28e */ local_r[10] = rounded(fp(local_r[9]) + fp(local_r[12]));
    /* 28f */ local_r[14] = rounded(fp(local_r[14]) + fp(local_r[12]));
    /* 290 */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 291 */ local_r[9] = rounded(fp(local_r[2]) - fp(local_r[13]));
    /* 292 */ local_r[15] = rounded(fp(local_r[15]) - fp(local_r[13]));
    /* 293 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[13]));
    /* 294 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[13]));
    /* 295 */ local_r[10] = rounded(fp(local_r[10]) + fp(local_r[13]));
    /* 296 */ local_r[14] = rounded(fp(local_r[14]) + fp(local_r[13]));
    /* 297 */ local_r[12] = rounded(fp(local_r[7]) + fp(local_r[13]));
    /* 298 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[13]));
    /* 299 */ local_r[13] = v->dm[0x1873];
    /* 29a */ local_r[2] = rounded(fp(local_r[14]) - fp(local_r[13]));
    /* 29b */ v->dm[0x186b] = local_r[2];
    /* 29c */ local_r[2] = rounded(fp(local_r[12]) + fp(local_r[13]));
    /* 29d */ v->dm[0x186a] = local_r[2];
    /* 29e */ local_r[2] = rounded(fp(local_r[0]) + fp(local_r[13]));
    /* 29f */ v->dm[0x1869] = local_r[2];
    /* 2a0 */ local_r[2] = rounded(fp(local_r[1]) - fp(local_r[13]));
    /* 2a1 */ v->dm[0x1868] = local_r[2];
    /* 2a2 */ local_r[2] = rounded(fp(local_r[9]) + fp(local_r[13]));
    /* 2a3 */ v->dm[0x1867] = local_r[2];
    /* 2a4 */ local_r[2] = rounded(fp(local_r[15]) - fp(local_r[13]));
    /* 2a5 */ v->dm[0x1866] = local_r[2];
    /* 2a6 */ local_r[1] = rounded(fp(local_r[10]) + fp(local_r[13]));
    /* 2a7 */ local_r[2] = flags(v, rounded(fp(local_r[8]) - fp(local_r[13])));
    /* 2a8 */ local_r[4] = v->dm[0x1835];
    /* 2a9 */ local_r[0] = 0x2u;
    /* 2aa */ v->z = local_r[4] == local_r[0];
    v->lt = local_r[4] < local_r[0];
    /* 2ab */ take = v->lt;
    v->dm[0x1864] = local_r[1];
    v->dm[0x1865] = local_r[2];
    if (take)
        goto L45f;
    /* 2ae */ local_r[2] = 0x2u;
    /* 2af */ v->z = (int32_t)local_r[4] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[2];
    /* 2b0 */ take = v->z;
    if (take)
        goto L443;
    /* 2b1 */ local_r[2] = 0x3u;
    /* 2b2 */ v->z = (int32_t)local_r[4] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[2];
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
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 2b9 */ {
        U value = r[31];
        r[20] = value;
    }
    /* 2ba */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 2bb */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 2bc */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 2bd */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 2be */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 2bf */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 2c0 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 2c1 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 2c2 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 2c3 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 2c4 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
    /* 2c5 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 2c6 */ v->simd = 0;
    /* 2c7 */
    /* 2c8 */ local_r[2] = 0x41000000u;
    /* 2c9 */ local_r[1] = v->dm[0x1870];
    /* 2ca */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 2cb */ v->dm[0x1822] = local_r[1];
    /* 2cc */ local_r[1] = v->dm[0x1871];
    /* 2cd */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 2ce */ v->dm[0x1823] = local_r[2];
L2cf:;
    /* 2cf */ local_r[4] = v->dm[0x18d8];
    /* 2d0 */ local_r[7] = v->dm[0x18de];
    /* 2d1 */ local_r[1] = v->dm[0x18d4];
    /* 2d2 */ local_r[0] = v->dm[0x18da];
    /* 2d3 */ local_r[2] = v->dm[0x18d5];
    /* 2d4 */ local_r[14] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 2d5 */ local_r[15] = v->dm[0x18d9];
    /* 2d6 */ local_r[12] = v->dm[0x1822];
    /* 2d7 */ local_r[13] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 2d8 */ local_r[2] = v->dm[0x18db];
    /* 2d9 */ local_r[12] = v->dm[0x18df];
    /* 2da */ local_r[8] = v->dm[0x1823];
    /* 2db */ local_r[10] = rounded(fp(local_r[2]) * fp(local_r[8]));
    /* 2dc */ local_r[8] = rounded(fp(local_r[0]) * fp(local_r[7]));
    /* 2dd */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 2de */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[2] = sum;
    }
    /* 2df */ local_r[8] = rounded(fp(local_r[13]) - fp(local_r[2]));
    /* 2e0 */ local_r[6] = rounded(fp(local_r[8]) - fp(local_r[14]));
    /* 2e1 */ v->dm[0x18d9] = local_r[2];
    /* 2e2 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[1] = sum;
    }
    /* 2e3 */ local_r[8] = rounded(fp(local_r[1]) - fp(local_r[15]));
    /* 2e4 */ local_r[2] = rounded(fp(local_r[4]) + fp(local_r[2]));
    /* 2e5 */ v->dm[0x18d8] = local_r[2];
    /* 2e6 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[8]));
    /* 2e7 */ local_r[2] = flags(v, rounded(fp(local_r[7]) + fp(local_r[2])));
    /* 2e8 */ v->dm[0x18df] = local_r[12];
    /* 2e9 */ v->dm[0x182c] = local_r[12];
    /* 2ea */ v->dm[0x182e] = local_r[8];
    /* 2eb */ v->dm[0x18de] = local_r[2];
    /* 2ec */ v->dm[0x182d] = local_r[2];
    /* 2ed */ local_r[2] = 0xfffffd30u;
    /* 2ee */ r[20] = v->dm[0x181c];
    /* 2ef */ local_r[1] = v->dm[0x18d6];
    /* 2f0 */ local_r[0] = v->dm[0x18dc];
    /* 2f1 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[6]));
    /* 2f2 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[8]));
    /* 2f3 */ v->dm[0x1823] = local_r[0];
    /* 2f4 */ v->dm[0x1810] = local_r[1];
    /* 2f5 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[1];
    }
    /* 2f6 */ local_r[1] = v->dm[0x181c];
    /* 2f7 */ local_r[2] = flags(v, local_r[1] + local_r[2]);
    /* 2f8 */ local_r[10] = v->dm[0x182b];
    /* 2f9 */ v->z = local_r[2] == local_r[10];
    v->lt = local_r[2] < local_r[10];
    /* 2fa */ v->dm[0x181b] = local_r[2];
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
    /* 301 */ local_r[7] = v->dm[0x18f6];
    /* 302 */ local_r[3] = v->dm[0x18f2];
    /* 303 */ local_r[2] = v->dm[0x18f7];
    /* 304 */ local_r[1] = rounded(fp(local_r[3]) * fp(local_r[7]));
    /* 305 */ local_r[13] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 306 */ local_r[1] = v->dm[0x18f4];
    /* 307 */ local_r[0] = rounded(fp(local_r[13]) * fp(local_r[1]));
    /* 308 */ local_r[2] = v->dm[0x1824];
    /* 309 */ local_r[1] = v->dm[0x18f3];
    /* 30a */ r[20] = v->dm[0x181b];
    /* 30b */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 30c */ {
        U value = r[20];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[13]));
            local_r[12] = rounded(fp(local_r[1]) * fp(local_r[7]));
            local_r[8] = flags(v, sum);
        }
        local_r[1] = value;
    }
    /* 30d */ local_r[2] = v->dm[0x18d3];
    /* 30e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[8] = rounded(fp(local_r[2]) * fp(local_r[5]));
            local_r[6] = sum;
        }
        local_r[2] = *p;
    }
    /* 30f */ v->dm[0x1822] = local_r[2];
    /* 310 */ local_r[2] = rounded(fp(local_r[3]) * fp(local_r[6]));
    /* 311 */ local_r[14] = 0x41a00000u;
    /* 312 */ local_r[4] = v->dm[0x185f];
    /* 313 */ local_r[15] = v->dm[0x18c7];
    /* 314 */ local_r[9] = rounded(fp(local_r[7]) + fp(local_r[2]));
    /* 315 */ local_r[1] = local_r[1] - local_r[4];
    /* 316 */ local_r[2] = rounded(fp(local_r[8]) + fp(local_r[14]));
    /* 317 */ local_r[4] = rounded(fp(local_r[11]) - fp(local_r[15]));
    /* 318 */ local_r[8] = v->dm[0x18c8];
    /* 319 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[4]));
    /* 31a */ local_r[8] = rounded(fp(local_r[15]) * fp(local_r[8]));
    /* 31b */ local_r[2] = fix_signed(truncf(fp(local_r[2])));
    /* 31c */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[8]));
    /* 31d */ local_r[2] = local_r[1] - local_r[2];
    /* 31e */ local_r[1] = flags(v, rounded(fp(local_r[0]) - fp(local_r[12])));
    /* 31f */ local_r[0] = v->dm[0x184a];
    /* 320 */ v->z = local_r[2] == local_r[10];
    v->lt = local_r[2] < local_r[10];
    /* 321 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 322 */ v->dm[0x182c] = local_r[13];
    /* 323 */ v->dm[0x18f7] = local_r[13];
    /* 324 */ v->dm[0x181c] = r[20];
    /* 325 */ v->dm[0x182e] = local_r[6];
    /* 326 */ v->dm[0x182d] = local_r[9];
    /* 327 */ v->dm[0x18f6] = local_r[9];
    /* 328 */ v->dm[0x18c8] = local_r[12];
    /* 329 */ take = !v->lt;
    v->dm[0x181d] = local_r[2];
    v->dm[0x1824] = local_r[1];
    if (take)
        goto L330;
    /* 32c */ r[20] = v->dm[0x181d];
    /* 32d */ r[20] += 0x40000u;
    v->dm[0x181d] = r[20];
    goto L331;
L330:;
/* 330 */
L331:;
    /* 331 */ local_r[2] = v->dm[0x1892];
    /* 332 */ local_r[1] = 0x42480000u;
    /* 333 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 334 */ local_r[1] = 0x3ecccccdu;
    /* 335 */ local_r[2] = rounded(fminf(fp(local_r[2]), fp(local_r[1])));
    /* 336 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[11]));
    /* 337 */ local_r[1] = v->dm[0x181d];
    /* 338 */ local_r[0] = v->dm[0x184e];
    /* 339 */ local_r[1] = flags(v, local_r[1] - local_r[0]);
    /* 33a */ v->z = local_r[1] == local_r[10];
    v->lt = local_r[1] < local_r[10];
    /* 33b */ r[20] = v->dm[0x1824];
    /* 33c */ v->dm[0x180e] = r[20];
    /* 33d */ v->dm[0x1820] = local_r[1];
    /* 33e */ local_r[1] = v->dm[0x184d];
    /* 33f */ take = !v->lt;
    local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    v->dm[0x1811] = local_r[2];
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
    /* 348 */ local_r[0] = v->dm[0x1811];
    /* 349 */ r[20] = v->dm[0x1854];
    /* 34a */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = *p;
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
        local_r[1] = value;
    }
    /* 34f */ local_r[1] = flags(v, local_r[1]);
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
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[2]));
        r[33] = value;
    }
    /* 357 */ {
        U value = r[21];
        r[32] = value;
    }
    /* 358 */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 359 */ local_r[1] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 35a */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 35b */ {
        U value = local_r[1];
        local_r[12] = flags(v, rounded(fp(local_r[2]) + fp(local_r[12])));
        local_r[2] = value;
    }
    /* 35c */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = local_r[12];
    }
    if (--count_34b)
        goto L34c;
    /* 35d */ v->dm[0x180e] = local_r[1];
    /* 35e */ v->dm[0x1810] = local_r[1];
    /* 35f */ v->dm[0x1853] = r[20];
    /* 360 */ v->dm[0x1854] = r[20];
    /* 361 */ local_r[2] = v->dm[0x1824];
    /* 362 */ r[20] = v->dm[0x181d];
    /* 363 */ local_r[1] = v->dm[0x1851];
    /* 364 */ local_r[0] = v->dm[0x180e];
    /* 365 */ {
        U value = r[38];
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
        local_r[0] = value;
    }
    /* 366 */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 367 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 368 */ local_r[2] = v->dm[0x1835];
    /* 369 */ v->z = (int32_t)local_r[0] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[0] < (int32_t)local_r[2];
    /* 36a */ r[20] = v->dm[0x180e];
    /* 36b */ v->dm[0x1846] = r[20];
    /* 36c */ take = !v->lt;
    r[20] = v->dm[0x1820];
    v->dm[0x181d] = r[20];
    if (take)
        goto L441;
    /* 36f */ local_r[2] = v->dm[0x181d];
    /* 370 */ local_r[1] = v->dm[0x184f];
    /* 371 */ local_r[2] = flags(v, local_r[2] - local_r[1]);
    /* 372 */ v->dm[0x1820] = local_r[2];
    /* 373 */ local_r[1] = v->dm[0x182b];
    /* 374 */ v->z = local_r[2] == local_r[1];
    v->lt = local_r[2] < local_r[1];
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
    /* 37e */ local_r[0] = v->dm[0x1811];
    /* 37f */ r[20] = v->dm[0x1854];
    /* 380 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = *p;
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
        local_r[1] = value;
    }
    /* 385 */ local_r[1] = flags(v, local_r[1]);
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
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[2]));
        r[33] = value;
    }
    /* 38d */ {
        U value = r[21];
        r[32] = value;
    }
    /* 38e */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 38f */ local_r[1] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 390 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 391 */ {
        U value = local_r[1];
        local_r[12] = flags(v, rounded(fp(local_r[2]) + fp(local_r[12])));
        local_r[2] = value;
    }
    /* 392 */ {
        U addr = r[16] + (r[32]);
        U *p = bank_mem(v, addr);
        *p = local_r[12];
    }
    if (--count_381)
        goto L382;
    /* 393 */ v->dm[0x180e] = local_r[1];
    /* 394 */ v->dm[0x1810] = local_r[1];
    /* 395 */ v->dm[0x1853] = r[20];
    /* 396 */ v->dm[0x1854] = r[20];
    /* 397 */ local_r[2] = v->dm[0x1824];
    /* 398 */ r[20] = v->dm[0x181d];
    /* 399 */ local_r[1] = v->dm[0x1851];
    /* 39a */ local_r[0] = v->dm[0x180e];
    /* 39b */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 39c */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 39d */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 39e */ r[20] = v->dm[0x1820];
    /* 39f */ v->dm[0x181d] = r[20];
    /* 3a0 */ r[20] = v->dm[0x180e];
    /* 3a1 */ v->dm[0x1847] = r[20];
L3a2:;
    /* 3a2 */ local_r[2] = v->dm[0x1835];
    /* 3a3 */ local_r[1] = 0x3u;
    /* 3a4 */ v->z = (int32_t)local_r[2] == (int32_t)local_r[1];
    v->lt = (int32_t)local_r[2] < (int32_t)local_r[1];
    /* 3a5 */ take = !v->z;
    if (take)
        goto L43f;
    /* 3a6 */ local_r[2] = v->dm[0x181d];
    /* 3a7 */ local_r[1] = v->dm[0x1850];
    /* 3a8 */ local_r[2] = flags(v, local_r[2] - local_r[1]);
    /* 3a9 */ v->dm[0x1820] = local_r[2];
    /* 3aa */ local_r[1] = v->dm[0x182b];
    /* 3ab */ v->z = local_r[2] == local_r[1];
    v->lt = local_r[2] < local_r[1];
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
    /* 3b5 */ local_r[0] = v->dm[0x1811];
    /* 3b6 */ r[20] = v->dm[0x1854];
    /* 3b7 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[2] = *p;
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
        local_r[1] = value;
    }
    /* 3bc */ local_r[1] = flags(v, local_r[1]);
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
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[2]));
        r[36] = value;
    }
    /* 3c4 */ {
        U value = r[21];
        r[33] = value;
    }
    /* 3c5 */ {
        U addr = r[16] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 3c6 */ local_r[1] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 3c7 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 3c8 */ {
        U value = local_r[1];
        local_r[12] = flags(v, rounded(fp(local_r[2]) + fp(local_r[12])));
        local_r[2] = value;
    }
    /* 3c9 */ {
        U addr = r[16] + (r[33]);
        U *p = bank_mem(v, addr);
        *p = local_r[12];
    }
    if (--count_3b8)
        goto L3b9;
    /* 3ca */ v->dm[0x180e] = local_r[1];
    /* 3cb */ v->dm[0x1810] = local_r[1];
    /* 3cc */ v->dm[0x1853] = r[20];
    /* 3cd */ v->dm[0x1854] = r[20];
    /* 3ce */ local_r[2] = v->dm[0x1824];
    /* 3cf */ r[20] = v->dm[0x181d];
    /* 3d0 */ local_r[1] = v->dm[0x1851];
    /* 3d1 */ local_r[0] = v->dm[0x180e];
    /* 3d2 */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 3d3 */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 3d4 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 3d5 */ r[20] = v->dm[0x180e];
    /* 3d6 */ v->dm[0x1848] = r[20];
L3d7:;
    /* 3d7 */ local_r[2] = v->dm[0x1846];
    /* 3d8 */ local_r[1] = v->dm[0x1847];
    /* 3d9 */ {
        U value = r[30];
        local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
        r[20] = value;
    }
    /* 3da */ local_r[1] = v->dm[0x1848];
    /* 3db */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 3dc */ local_r[12] = v->dm[0x18c1];
    /* 3dd */ local_r[11] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 3de */ v->dm[0x1825] = local_r[2];
    /* 3df */ local_r[1] = v->dm[0x18c0];
    /* 3e0 */ local_r[2] = v->dm[0x1823];
    /* 3e1 */ local_r[4] = v->dm[0x1822];
    /* 3e2 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 3e3 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[12]));
        local_r[15] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 3e4 */ local_r[12] = v->dm[0x1826];
    /* 3e5 */ local_r[1] = v->dm[0x18c2];
    /* 3e6 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 3e7 */ local_r[4] = rounded(fp(local_r[2]) + fp(local_r[12]));
    /* 3e8 */ local_r[11] = rounded(fp(local_r[11]) - fp(local_r[15]));
    /* 3e9 */ local_r[2] = v->dm[0x1834];
    /* 3ea */ local_r[7] = 0x3ca3d70au;
    /* 3eb */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[1] = sum;
    }
    /* 3ec */ local_r[0] = v->dm[0x18c4];
    /* 3ed */ local_r[12] = 0x3f800000u;
    /* 3ee */ local_r[7] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 3ef */ local_r[4] = rounded(fp(local_r[12]) - fp(local_r[0]));
    /* 3f0 */ local_r[8] = v->dm[0x18ca];
    /* 3f1 */ local_r[12] = v->dm[0x18cc];
    /* 3f2 */ local_r[6] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 3f3 */ local_r[2] = 0x3f800000u;
    /* 3f4 */ local_r[15] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 3f5 */ local_r[12] = v->dm[0x18ce];
    /* 3f6 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[8]));
    /* 3f7 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 3f8 */ local_r[3] = v->dm[0x18c9];
    /* 3f9 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 3fa */ local_r[1] = 0x3f800000u;
    /* 3fb */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 3fc */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[3]));
    /* 3fd */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 3fe */ local_r[2] = rounded(fp(local_r[7]) - fp(local_r[12]));
    /* 3ff */ v->dm[0x18ce] = local_r[12];
    /* 400 */ local_r[7] = v->dm[0x18cb];
    /* 401 */ local_r[12] = v->dm[0x18cd];
    /* 402 */ local_r[15] = rounded(fp(local_r[3]) * fp(local_r[7]));
    /* 403 */ local_r[7] = v->dm[0x18cf];
    /* 404 */ local_r[10] = rounded(fp(local_r[1]) * fp(local_r[6]));
    /* 405 */ local_r[12] = rounded(fp(local_r[3]) * fp(local_r[12]));
    /* 406 */ local_r[1] = rounded(fp(local_r[6]) - fp(local_r[8]));
    /* 407 */ v->dm[0x18cc] = local_r[8];
    /* 408 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 409 */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[15] = sum;
    }
    /* 40a */ local_r[3] = rounded(fp(local_r[12]) + fp(local_r[2]));
    /* 40b */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 40c */ v->dm[0x18cd] = local_r[12];
    /* 40d */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 40e */ local_r[12] = v->dm[0x18c6];
    /* 40f */ local_r[4] = v->dm[0x18c5];
    /* 410 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 411 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 412 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 413 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 414 */ v->dm[0x18c5] = local_r[1];
    /* 415 */ local_r[1] = flags(v, rounded(fp(local_r[3]) - fp(local_r[12])));
    /* 416 */ v->dm[0x1817] = local_r[1];
    /* 417 */ local_r[1] = v->dm[0x1832];
    /* 418 */ v->dm[0x1816] = local_r[2];
    /* 419 */ v->dm[0x18cb] = local_r[15];
    /* 41a */ v->dm[0x18c6] = local_r[12];
    /* 41b */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 41c */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 41d */ {
        U *p = &v->stack[254];
        local_r[2] = *p;
    }
    /* 41e */ local_r[0] = v->dm[0x1817];
    /* 41f */ local_r[1] = v->dm[0x1832];
    /* 420 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 421 */ take = !v->z;
    {
        U *p = &v->stack[254];
        *p = local_r[2];
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    }
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        r[20] += r[35];
    }
    if (take)
        goto L6b;
L424:;
    /* 424 */ {
        U *p = &v->stack[241];
        r[32] = *p;
    }
    /* 425 */ {
        U *p = &v->stack[242];
        r[33] = *p;
    }
    /* 426 */ {
        U *p = &v->stack[243];
        r[34] = *p;
    }
    /* 427 */ {
        U *p = &v->stack[244];
        r[35] = *p;
    }
    /* 428 */ {
        U *p = &v->stack[245];
        r[16] = *p;
    }
    /* 429 */ {
        U *p = &v->stack[246];
        r[17] = *p;
    }
    /* 42a */ {
        U *p = &v->stack[247];
        r[18] = *p;
    }
    /* 42b */ {
        U *p = &v->stack[248];
        r[19] = *p;
    }
    /* 42c */ {
        U *p = &v->stack[249];
        r[21] = *p;
    }
    /* 42d */ {
        U *p = &v->stack[250];
        r[26] = *p;
    }
    /* 42e */ {
        U *p = &v->stack[251];
        r[27] = *p;
    }
    /* 42f */ {
        U *p = &v->stack[252];
        r[30] = *p;
    }
    /* 430 */ {
        U *p = &v->stack[253];
        r[31] = *p;
    }
    /* 431 */ {
        U *p = &v->stack[231];
        local_r[3] = *p;
    }
    /* 432 */ {
        U *p = &v->stack[232];
        local_r[5] = *p;
    }
    /* 433 */ {
        U *p = &v->stack[233];
        local_r[6] = *p;
    }
    /* 434 */ {
        U *p = &v->stack[234];
        local_r[7] = *p;
    }
    /* 435 */ {
        U *p = &v->stack[235];
        local_r[9] = *p;
    }
    /* 436 */ {
        U *p = &v->stack[236];
        local_r[10] = *p;
    }
    /* 437 */ {
        U *p = &v->stack[237];
        local_r[11] = *p;
    }
    /* 438 */ {
        U *p = &v->stack[238];
        local_r[13] = *p;
    }
    /* 439 */ {
        U *p = &v->stack[239];
        local_r[14] = *p;
    }
    /* 43a */ {
        U *p = &v->stack[240];
        local_r[15] = *p;
    }
    /* 43b */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 43c */ v->pc = 1086;
    memcpy(r, local_r, sizeof local_r);
    memcpy(s, local_s, sizeof local_s);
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
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 448 */ {
        U value = r[31];
        r[20] = value;
    }
    /* 449 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 44a */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 44b */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 44c */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 44d */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 44e */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 44f */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 450 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 451 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 452 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 453 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
    /* 454 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 455 */ v->simd = 0;
    /* 456 */
    /* 457 */ local_r[2] = 0x40e00000u;
    /* 458 */ local_r[1] = v->dm[0x186e];
    /* 459 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 45a */ v->dm[0x1822] = local_r[1];
    /* 45b */ local_r[1] = v->dm[0x186f];
    /* 45c */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    v->dm[0x1823] = local_r[2];
    goto L2cf;
L45f:;
    /* 45f */ local_r[2] = flags(v, local_r[4] - 1);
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
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 466 */ {
        U value = r[31];
        r[20] = value;
    }
    /* 467 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 468 */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 469 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 46a */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 46b */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 46c */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 46d */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 46e */ {
        U addr = r[20];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[20] += 2;
        local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
        local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
        local_r[1] = *p;
        local_s[1] = *q;
    }
    /* 46f */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 470 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        r[21] += r[37];
        local_r[2] = *p;
        local_s[2] = *q;
    }
    /* 471 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    local_s[2] = rounded(fp(local_s[1]) * fp(local_s[2]));
    /* 472 */ {
        U addr = r[21];
        U *q;
        U *p = bank_pair(v, addr, &q);
        *p = local_r[2];
        *q = local_s[2];
        r[21] += 2;
    }
    /* 473 */ v->simd = 0;
    /* 474 */
    /* 475 */ local_r[2] = 0x40c00000u;
    /* 476 */ local_r[1] = v->dm[0x186c];
    /* 477 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 478 */ v->dm[0x1822] = local_r[1];
    /* 479 */ local_r[1] = v->dm[0x186d];
    /* 47a */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    v->dm[0x1823] = local_r[2];
    goto L2cf;
}
