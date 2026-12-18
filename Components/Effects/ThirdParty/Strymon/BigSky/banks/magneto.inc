/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void magneto_process(VM *v) {
    U *r = v->reg;
    int take;
    U count_42, count_153;
    bank_start(v, IN, OUT, 16);
    U local_r[16];
    memcpy(local_r, r, sizeof local_r);
    /* 015 */ r[23] += 0xffffffeau;
    /* 016 */ {
        U value = r[16];
        local_r[2] = value;
    }
    /* 017 */ {
        U *p = &v->stack[244];
        *p = local_r[2];
    }
    /* 018 */ {
        U value = r[17];
        local_r[2] = value;
    }
    /* 019 */ {
        U *p = &v->stack[245];
        *p = local_r[2];
    }
    /* 01a */ {
        U value = r[18];
        local_r[2] = value;
    }
    /* 01b */ {
        U *p = &v->stack[246];
        *p = local_r[2];
    }
    /* 01c */ {
        U value = r[19];
        local_r[2] = value;
    }
    /* 01d */ {
        U *p = &v->stack[247];
        *p = local_r[2];
    }
    /* 01e */ {
        U value = r[21];
        local_r[2] = value;
    }
    /* 01f */ {
        U *p = &v->stack[243];
        *p = local_r[15];
    }
    /* 020 */ {
        U *p = &v->stack[249];
        *p = r[31];
    }
    /* 021 */ {
        U *p = &v->stack[242];
        *p = local_r[14];
    }
    /* 022 */ {
        U *p = &v->stack[241];
        *p = local_r[13];
    }
    /* 023 */ {
        U *p = &v->stack[240];
        *p = local_r[11];
    }
    /* 024 */ {
        U *p = &v->stack[239];
        *p = local_r[10];
    }
    /* 025 */ {
        U *p = &v->stack[238];
        *p = local_r[9];
    }
    /* 026 */ {
        U *p = &v->stack[237];
        *p = local_r[7];
    }
    /* 027 */ {
        U *p = &v->stack[236];
        *p = local_r[6];
    }
    /* 028 */ {
        U *p = &v->stack[235];
        *p = local_r[5];
    }
    /* 029 */ {
        U *p = &v->stack[234];
        *p = local_r[3];
    }
    /* 02a */ {
        U *p = &v->stack[248];
        *p = local_r[2];
    }
    /* 02b */ local_r[1] = 0x3f7eb852u;
    /* 02c */ local_r[0] = v->dm[0x1467];
    /* 02d */ local_r[2] = v->dm[0x14d3];
    /* 02e */ {
        U value = local_r[8];
        local_r[15] = rounded(fp(local_r[0]) * fp(local_r[1]));
        r[20] = value;
    }
    /* 02f */ {
        U value = local_r[4];
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
        r[21] = value;
    }
    /* 030 */ local_r[0] = 0x3ba3d700u;
    /* 031 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 032 */ v->dm[0x14d3] = local_r[2];
    /* 033 */ local_r[2] = v->dm[0x1468];
    /* 034 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 035 */ local_r[1] = v->dm[0x1480];
    /* 036 */ local_r[2] = 0x3f7fbe77u;
    /* 037 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 038 */ local_r[4] = 0x3a831200u;
    /* 039 */ local_r[1] = v->dm[0x1481];
    /* 03a */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[0] = sum;
    }
    /* 03b */ local_r[2] = flags(v, rounded(fp(local_r[1]) + fp(local_r[2])));
    /* 03c */ v->dm[0x1480] = local_r[2];
    /* 03d */ r[18] = 0xe1476u;
    /* 03e */ r[19] = 0xe1472u;
    /* 03f */ v->dm[0x1467] = local_r[0];
    /* 040 */ local_r[1] = 0x3f7f3b64u;
    /* 041 */ local_r[2] = 0x3b449c00u;
    /* 042 */ count_42 = 4;
L43:;
    /* 043 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        local_r[0] = *p;
    }
    /* 044 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[1]));
        local_r[0] = *p;
    }
    /* 045 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 046 */ local_r[0] = flags(v, rounded(fp(local_r[0]) + fp(local_r[8])));
    /* 047 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = local_r[0];
        r[19] += r[38];
    }
    if (--count_42)
        goto L43;
    /* 048 */ local_r[2] = flags(v, local_r[12]);
    /* 049 */ take = v->z;
    if (take)
        goto L573;
    /* 04a */ {
        U value = r[20];
        local_r[2] = local_r[12] - 1;
        r[31] = value;
    }
    /* 04b */ local_r[2] = local_r[2] >> 1;
    /* 04c */ local_r[2] = flags(v, local_r[2] + 1);
    /* 04d */ local_r[7] = 0x3f000000u;
    /* 04e */ {
        U *p = &v->stack[254];
        *p = local_r[2];
    }
L4f:;
    /* 04f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[2] = *p;
    }
    /* 050 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        local_r[1] = *p;
    }
    /* 051 */ v->dm[0x145c] = local_r[2];
    /* 052 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 053 */ v->dm[0x145d] = local_r[1];
    /* 054 */ local_r[1] = v->dm[0x145a];
    /* 055 */ local_r[3] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 056 */ local_r[1] = local_r[1] & 0x7fffffffu;
    /* 057 */ local_r[2] = 0x3badab80u;
    /* 058 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 059 */ local_r[0] = v->dm[0x146b];
    /* 05a */ local_r[2] = 0x3f7ea4a9u;
    /* 05b */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 05c */ local_r[4] = v->dm[0xc6a];
    /* 05d */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[4] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 05e */ local_r[1] = 0x44960000u;
    /* 05f */ local_r[13] = 0x3eaaa64cu;
    /* 060 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 061 */ v->dm[0x146b] = local_r[2];
    /* 062 */ local_r[2] = rounded(fp(local_r[13]) * fp(local_r[4]));
    /* 063 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 064 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 065 */ local_r[12] = 0x40a00000u;
    /* 066 */ local_r[1] = rounded(fp(local_r[4]) - fp(local_r[1]));
    /* 067 */ local_r[2] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 068 */ local_r[6] = 0xc0c90fdbu;
    /* 069 */ v->dm[0x1440] = local_r[1];
    /* 06a */ local_r[14] = 0x37aec33eu;
    /* 06b */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 06c */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[14]));
    /* 06d */ local_r[2] = flags(v, (local_r[4] & 0x807fffffu) | 0x3f800000u);
    /* 06e */ local_r[15] = 0x473b8000u;
    /* 06f */ local_r[2] = rounded(fp(local_r[4]) * fp(local_r[15]));
    /* 070 */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    }
    /* 071 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[14]));
    /* 072 */ if (0) {
        local_r[4] = flags(v, rounded(fp(local_r[4]) - fp(local_r[2])));
    }
    /* 073 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0x75;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb1c3f);
    local_r[0] = r[0];
    r[23]++;
    /* 076 */ local_r[2] = v->dm[0x146a];
    /* 077 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 078 */ local_r[2] = v->dm[0x146b];
    /* 079 */ local_r[1] = 0x47c35000u;
    /* 07a */ local_r[10] = 0x3f800000u;
    /* 07b */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 07c */ local_r[1] = rounded(fp(local_r[10]) - fp(local_r[0]));
    /* 07d */ v->dm[0x1469] = local_r[0];
    /* 07e */ local_r[0] = 0x463b8000u;
    /* 07f */ local_r[2] = rounded(fp(local_r[0]) - fp(local_r[2]));
    /* 080 */ local_r[0] = v->dm[0x145a];
    /* 081 */ local_r[8] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 082 */ local_r[1] = 0x44fa0000u;
    /* 083 */ local_r[2] = rounded(fmaxf(fp(local_r[2]), fp(local_r[1])));
    /* 084 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_r[2] = sum;
    }
    /* 085 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[2]));
    /* 086 */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[14]));
    /* 087 */ v->dm[0x146a] = local_r[2];
    /* 088 */ v->dm[0x145a] = local_r[0];
    /* 089 */ local_r[0] = flags(v, (local_r[4] & 0x807fffffu) | 0x3f800000u);
    /* 08a */ local_r[2] = rounded(fp(local_r[4]) * fp(local_r[15]));
    /* 08b */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    }
    /* 08c */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[14]));
    /* 08d */ if (0) {
        local_r[4] = flags(v, rounded(fp(local_r[4]) - fp(local_r[2])));
    }
    /* 08e */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0x90;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0xb1c3f);
    local_r[0] = r[0];
    r[23]++;
    /* 091 */ local_r[1] = rounded(fp(local_r[10]) - fp(local_r[0]));
    /* 092 */ local_r[12] = v->dm[0x145a];
    /* 093 */ local_r[2] = v->dm[0x146d];
    /* 094 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 095 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 096 */ local_r[2] = flags(v, rounded(fp(local_r[1]) + fp(local_r[2])));
    /* 097 */ v->dm[0x146d] = local_r[2];
    /* 098 */ v->dm[0x145a] = local_r[2];
    /* 099 */ local_r[1] = v->dm[0x146b];
    /* 09a */ local_r[2] = 0x3d23d70au;
    /* 09b */ v->z = fp(local_r[2]) == fp(local_r[1]);
    v->lt = fp(local_r[2]) < fp(local_r[1]);
    /* 09c */ take = !v->lt;
    v->dm[0x146c] = local_r[0];
    local_r[2] = v->dm[0x14d0];
    if (take)
        goto La2;
    /* 09f */ local_r[1] = 0x3f666666u;
    /* 0a0 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 0a1 */ goto La3;
La2:;
/* 0a2 */
La3:;
    /* 0a3 */ local_r[1] = v->dm[0x14cf];
    /* 0a4 */ local_r[0] = 0x3f7fbe77u;
    /* 0a5 */ local_r[4] = 0x3a831200u;
    /* 0a6 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0a7 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 0a8 */ local_r[1] = rounded(fp(local_r[0]) + fp(local_r[1]));
    /* 0a9 */ local_r[0] = 0x3f70a3d7u;
    /* 0aa */ v->dm[0x14cf] = local_r[1];
    /* 0ab */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0ac */ local_r[0] = v->dm[0x145a];
    /* 0ad */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0ae */ local_r[0] = v->dm[0x1440];
    /* 0af */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 0b0 */ local_r[0] = 0x3f7ff972u;
    /* 0b1 */ local_r[1] = rounded(fminf(fabsf(fp(local_r[0])), fmaxf(-fabsf(fp(local_r[0])), fp(local_r[1]))));
    /* 0b2 */ local_r[0] = rounded(fp(local_r[13]) * fp(local_r[1]));
    /* 0b3 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 0b4 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 0b5 */ local_r[4] = 0x3eaaa64cu;
    /* 0b6 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0b7 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0b8 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0b9 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0ba */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0bb */ local_r[6] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0bc */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[6]));
    /* 0bd */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0be */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0bf */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0c0 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0c1 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0c2 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0c3 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0c4 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0c5 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0c6 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0c7 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0c8 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0c9 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0ca */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0cb */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0cc */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0cd */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0ce */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0cf */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0d0 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0d1 */ local_r[12] = v->dm[0x1462];
    /* 0d2 */ local_r[14] = v->dm[0x14cb];
    /* 0d3 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0d4 */ local_r[8] = v->dm[0x146f];
    /* 0d5 */ local_r[11] = v->dm[0x1463];
    /* 0d6 */ local_r[15] = rounded(fp(local_r[14]) * fp(local_r[12]));
    /* 0d7 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0d8 */ local_r[15] = rounded(fp(local_r[11]) - fp(local_r[15]));
    /* 0d9 */ local_r[0] = rounded(fp(local_r[10]) - fp(local_r[8]));
    /* 0da */ local_r[4] = v->dm[0x1470];
    /* 0db */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 0dc */ local_r[11] = rounded(fp(local_r[14]) * fp(local_r[15]));
    /* 0dd */ local_r[8] = rounded(fp(local_r[8]) * fp(local_r[4]));
    /* 0de */ local_r[11] = rounded(fp(local_r[11]) + fp(local_r[12]));
    /* 0df */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[8]));
    /* 0e0 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 0e1 */ local_r[12] = flags(v, local_r[11] & 0x7fffffffu);
    /* 0e2 */ v->z = fp(local_r[12]) == fp(local_r[14]);
    v->lt = fp(local_r[12]) < fp(local_r[14]);
    /* 0e3 */ v->dm[0x14d1] = local_r[2];
    /* 0e4 */ v->dm[0x1463] = local_r[15];
    /* 0e5 */ v->dm[0x1462] = local_r[11];
    /* 0e6 */ v->dm[0x1470] = local_r[0];
    /* 0e7 */ take = !v->lt;
    v->dm[0x1448] = local_r[1];
    v->dm[0x1440] = local_r[1];
    if (take)
        goto Lf3;
    /* 0ea */ local_r[2] = v->dm[0x1462];
    /* 0eb */ local_r[1] = v->dm[0x1464];
    /* 0ec */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 0ed */ take = !v->lt;
    if (take)
        goto Lf3;
    /* 0ee */ r[20] = 0x3f800000u;
    /* 0ef */ v->dm[0x1463] = r[20];
    /* 0f0 */ r[20] = 0x0u;
    v->dm[0x1462] = r[20];
    goto Lf4;
Lf3:;
/* 0f3 */
Lf4:;
    /* 0f4 */ local_r[2] = v->dm[0x1465];
    /* 0f5 */ local_r[1] = v->dm[0x14cb];
    /* 0f6 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 0f7 */ v->dm[0x1465] = local_r[2];
    /* 0f8 */ local_r[1] = 0x40c90fdbu;
    /* 0f9 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 0fa */ take = (!v->lt && !v->z);
    r[20] = v->dm[0x1462];
    v->dm[0x1464] = r[20];
    if (take)
        goto L100;
    /* 0fd */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    v->dm[0x1465] = local_r[2];
    goto L101;
L100:;
/* 100 */
L101:;
    /* 101 */ local_r[2] = v->dm[0x1465];
    /* 102 */ local_r[0] = 0x4016c8b4u;
    /* 103 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[0])));
    /* 104 */ v->z = fp(local_r[1]) == fp(local_r[2]);
    v->lt = fp(local_r[1]) < fp(local_r[2]);
    /* 105 */ v->dm[0x1466] = local_r[2];
    /* 106 */ take = (!v->lt && !v->z);
    if (take)
        goto L10a;
    /* 107 */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    v->dm[0x1466] = local_r[2];
    goto L10b;
L10a:;
/* 10a */
L10b:;
    /* 10b */ local_r[12] = v->dm[0x145e];
    /* 10c */ v->dm[0x1444] = local_r[12];
    /* 10d */ local_r[0] = 0x3ea2f983u;
    /* 10e */ local_r[8] = v->dm[0x1465];
    /* 10f */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 110 */ local_r[2] = flags(v, (local_r[1] & 0x807fffffu) | 0x3f800000u);
    /* 111 */ local_r[4] = 0x40490fdbu;
    /* 112 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 113 */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[8])));
    }
    /* 114 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 115 */ if (0) {
        local_r[1] = rounded(fp(local_r[1]) - fp(local_r[2]));
    }
    /* 116 */ local_r[2] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 117 */ local_r[2] = local_r[2] & 0x7fffffffu;
    /* 118 */ local_r[6] = 0x40000000u;
    /* 119 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 11a */ local_r[15] = rounded(fp(local_r[10]) - fp(local_r[2]));
    /* 11b */ v->dm[0x1446] = local_r[15];
    /* 11c */ local_r[8] = v->dm[0x1466];
    /* 11d */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 11e */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 11f */ local_r[4] = flags(v, (local_r[1] & 0x807fffffu) | 0x3f800000u);
    /* 120 */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[8])));
    }
    /* 121 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 122 */ if (0) {
        local_r[1] = rounded(fp(local_r[1]) - fp(local_r[2]));
    }
    /* 123 */ local_r[0] = local_r[12] + 1;
    /* 124 */ local_r[8] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 125 */ v->dm[0x145e] = local_r[0];
    /* 126 */ local_r[2] = v->dm[0x147c];
    /* 127 */ local_r[4] = v->dm[0x1448];
    /* 128 */ local_r[1] = v->dm[0x147a];
    /* 129 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 12a */ local_r[2] = rounded(fp(local_r[10]) - fp(local_r[2]));
    /* 12b */ {
        U sum = rounded(fabsf(fp(local_r[8])));
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 12c */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_r[2] = sum;
    }
    /* 12d */ v->dm[0x1448] = local_r[2];
    /* 12e */ v->dm[0x147a] = local_r[2];
    /* 12f */ local_r[2] = v->dm[0x145f];
    /* 130 */ local_r[12] = 0x40000u;
    /* 131 */ local_r[2] = flags(v, local_r[2] + local_r[12]);
    /* 132 */ v->z = local_r[0] == local_r[2];
    v->lt = local_r[0] < local_r[2];
    /* 133 */ take = v->lt;
    local_r[1] = flags(v, rounded(fp(local_r[10]) - fp(local_r[1])));
    v->dm[0x1447] = local_r[1];
    if (take)
        goto L139;
    /* 136 */ r[20] = v->dm[0x145f];
    /* 137 */ v->dm[0x145e] = r[20];
    /* 138 */ goto L13a;
L139:;
/* 139 */
L13a:;
    /* 13a */ local_r[2] = rounded(fp(local_r[10]) - fp(local_r[15]));
    /* 13b */ local_r[1] = v->dm[0x1480];
    /* 13c */ local_r[9] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 13d */ local_r[11] = fix_signed(truncf(fp(local_r[9])));
    /* 13e */ local_r[2] = rounded((float)(int32_t)local_r[11]);
    /* 13f */ local_r[2] = rounded(fp(local_r[9]) - fp(local_r[2]));
    /* 140 */ local_r[2] = rounded(fp(local_r[10]) - fp(local_r[2]));
    /* 141 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[2]));
    /* 142 */ local_r[1] = rounded(fp(local_r[0]) - fp(local_r[2]));
    /* 143 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 144 */ {
        U *p = &v->stack[251];
        *p = local_r[1];
    }
    /* 145 */ local_r[1] = 0x3fc00000u;
    /* 146 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 147 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[2]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 148 */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 149 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_r[5] = sum;
    }
    /* 14a */ local_r[1] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 14b */ local_r[2] = v->dm[0x1444];
    /* 14c */ local_r[0] = v->dm[0x145f];
    /* 14d */ local_r[13] = flags(v, local_r[2] - local_r[0]);
    /* 14e */ local_r[3] = v->dm[0x1448];
    /* 14f */ r[20] = 0xe14a6u;
    /* 150 */ r[18] = 0xe14a0u;
    /* 151 */ r[19] = 0xe1472u;
    /* 152 */ local_r[2] = 0x40000u;
    /* 153 */ count_153 = 4;
L154:;
    /* 154 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[0] = *p;
    }
    /* 155 */ local_r[0] = local_r[13] - local_r[0];
    /* 156 */ local_r[12] = local_r[0] + local_r[11];
    /* 157 */ local_r[12] = flags(v, local_r[12]);
    /* 158 */ take = !v->lt;
    v->dm[0x1443] = local_r[5];
    v->dm[0x1460] = local_r[12];
    if (take)
        goto L15f;
    /* 15b */ r[17] = v->dm[0x1460];
    /* 15c */ r[17] += 0x40000u;
    v->dm[0x1460] = r[17];
    goto L160;
L15f:;
/* 15f */
L160:;
    /* 160 */ r[36] = v->dm[0x1460];
    /* 161 */ r[17] = v->dm[0x145f];
    /* 162 */ {
        U value = r[36];
        local_r[12] = value;
    }
    /* 163 */ {
        U *p = &v->stack[251];
        local_r[12] = flags(v, local_r[12] + 1);
        local_r[4] = *p;
    }
    /* 164 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[12] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[12] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 165 */ local_r[8] = rounded(fp(local_r[4]) * fp(local_r[8]));
    /* 166 */ take = v->lt;
    v->dm[0x1460] = local_r[12];
    v->dm[0x144a] = local_r[8];
    if (take)
        goto L16d;
    /* 169 */ r[16] = v->dm[0x1460];
    /* 16a */ r[16] += 0xfffc0000u;
    v->dm[0x1460] = r[16];
    goto L16e;
L16d:;
/* 16d */
L16e:;
    /* 16e */ r[36] = v->dm[0x1460];
    /* 16f */ {
        U value = r[36];
        local_r[12] = value;
    }
    /* 170 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[4] = local_r[12] + 1;
        local_r[12] = *p;
    }
    /* 171 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 172 */ local_r[12] = flags(v, rounded(fp(local_r[12]) + fp(local_r[8])));
    /* 173 */ v->z = (int32_t)local_r[4] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[2];
    /* 174 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[4];
    if (take)
        goto L17b;
    /* 177 */ r[16] = v->dm[0x1460];
    /* 178 */ r[16] += 0xfffc0000u;
    v->dm[0x1460] = r[16];
    goto L17c;
L17b:;
/* 17b */
L17c:;
    /* 17c */ r[36] = v->dm[0x1460];
    /* 17d */ local_r[14] = v->dm[0x1443];
    /* 17e */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        local_r[12] = *p;
    }
    /* 17f */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[15] = rounded(fp(local_r[12]) * fp(local_r[3]));
        local_r[4] = *p;
    }
    /* 180 */ {
        U value = local_r[13];
        local_r[4] = rounded(fp(local_r[4]) * fp(local_r[14]));
        r[36] = value;
    }
    /* 181 */ local_r[14] = v->dm[0x144a];
    /* 182 */ local_r[4] = rounded(fp(local_r[14]) + fp(local_r[4]));
    /* 183 */ local_r[4] = rounded(fp(local_r[4]) - fp(local_r[15]));
    /* 184 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 185 */ local_r[8] = 0xfffffffeu;
    /* 186 */ local_r[12] = flags(v, rounded(fp(local_r[3]) + fp(local_r[12])));
    /* 187 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        *p = local_r[12];
        local_r[8] = local_r[0] + local_r[8];
    }
    /* 188 */ local_r[12] = flags(v, local_r[8]);
    /* 189 */ take = !v->lt;
    if (take)
        goto L18d;
    /* 18a */ local_r[12] = 0x3fffeu;
    /* 18b */ local_r[8] = flags(v, local_r[0] + local_r[12]);
    /* 18c */ goto L18e;
L18d:;
/* 18d */
L18e:;
    /* 18e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[4];
        r[20] += r[38];
        local_r[3] = flags(v, local_r[4]);
    }
    /* 18f */ {
        U value = local_r[8];
        local_r[13] = value;
    }
    /* 190 */ if (--count_153)
        goto L154;
    /* 191 */ v->dm[0x1461] = local_r[8];
    /* 192 */ local_r[1] = v->dm[0x147d];
    /* 193 */ local_r[12] = v->dm[0x147b];
    /* 194 */ r[36] = v->dm[0x1461];
    /* 195 */ v->dm[0x1448] = local_r[4];
    /* 196 */ local_r[8] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 197 */ {
        U value = r[36];
        local_r[12] = rounded(fp(local_r[1]) * fp(local_r[12]));
        local_r[1] = value;
    }
    /* 198 */ local_r[0] = v->dm[0x1448];
    /* 199 */ {
        U *p = &v->stack[251];
        *p = local_r[1];
        local_r[1] = rounded(fp(local_r[8]) * fp(local_r[0]));
    }
    /* 19a */ {
        U *p = &v->stack[251];
        local_r[1] = flags(v, rounded(fp(local_r[1]) + fp(local_r[12])));
        local_r[12] = *p;
    }
    /* 19b */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        *p = local_r[1];
    }
    /* 19c */ v->dm[0x147b] = local_r[1];
    /* 19d */ v->dm[0x1448] = local_r[1];
    /* 19e */ local_r[15] = v->dm[0x1482];
    /* 19f */ local_r[1] = v->dm[0x4a3];
    /* 1a0 */ v->dm[0x144b] = local_r[0];
    /* 1a1 */ local_r[0] = rounded(fp(local_r[1]) * fp(local_r[15]));
    /* 1a2 */ local_r[1] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 1a3 */ local_r[4] = v->dm[0x148e];
    /* 1a4 */ {
        U *p = &v->stack[250];
        *p = local_r[1];
        local_r[1] = rounded(fp(local_r[4]) * fp(local_r[1]));
    }
    /* 1a5 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 1a6 */ v->dm[0x1482] = local_r[1];
    /* 1a7 */ local_r[1] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 1a8 */ local_r[0] = fix_signed(truncf(fp(local_r[1])));
    /* 1a9 */ local_r[12] = local_r[12] - local_r[0];
    /* 1aa */ local_r[0] = rounded((float)(int32_t)local_r[0]);
    /* 1ab */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 1ac */ local_r[0] = 0x5bau;
    /* 1ad */ local_r[4] = local_r[12] + local_r[0];
    /* 1ae */ local_r[0] = 0x3fc00000u;
    /* 1af */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 1b0 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[0] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 1b1 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 1b2 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[0] = sum;
    }
    /* 1b3 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 1b4 */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[1]));
    /* 1b5 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 1b6 */ local_r[8] = flags(v, local_r[4]);
    /* 1b7 */ r[20] = 0x0u;
    /* 1b8 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 1b9 */ v->dm[0x1460] = local_r[4];
    /* 1ba */ v->dm[0x1443] = local_r[0];
    /* 1bb */ v->dm[0x1442] = local_r[12];
    /* 1bc */ v->dm[0x143e] = r[20];
    /* 1bd */ take = !v->lt;
    v->dm[0x143f] = r[20];
    v->dm[0x1441] = local_r[1];
    if (take)
        goto L1c4;
    /* 1c0 */ r[20] = v->dm[0x1460];
    /* 1c1 */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L1c5;
L1c4:;
/* 1c4 */
L1c5:;
    /* 1c5 */ local_r[0] = v->dm[0x1441];
    /* 1c6 */ r[36] = v->dm[0x1460];
    /* 1c7 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 1c8 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 1c9 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[12] = *p;
    }
    /* 1ca */ local_r[0] = rounded(fp(local_r[12]) * fp(local_r[0]));
    /* 1cb */ take = v->lt;
    v->dm[0x144a] = local_r[0];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L1d2;
    /* 1ce */ r[20] = v->dm[0x1460];
    /* 1cf */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L1d3;
L1d2:;
/* 1d2 */
L1d3:;
    /* 1d3 */ r[36] = v->dm[0x1460];
    /* 1d4 */ local_r[1] = v->dm[0x1442];
    /* 1d5 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[12] = *p;
    }
    /* 1d6 */ {
        U value = r[36];
        local_r[12] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 1d7 */ local_r[0] = rounded(fp(local_r[12]) + fp(local_r[0]));
    /* 1d8 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 1d9 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 1da */ take = v->lt;
    v->dm[0x144a] = local_r[0];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L1e1;
    /* 1dd */ r[20] = v->dm[0x1460];
    /* 1de */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L1e2;
L1e1:;
/* 1e1 */
L1e2:;
    /* 1e2 */ r[36] = v->dm[0x1460];
    /* 1e3 */ local_r[1] = v->dm[0x4a3];
    /* 1e4 */ local_r[8] = v->dm[0x1494];
    /* 1e5 */ {
        U *p = &v->stack[250];
        local_r[4] = *p;
    }
    /* 1e6 */ {
        U *p = &v->stack[253];
        *p = local_r[1];
        local_r[15] = rounded(fp(local_r[8]) * fp(local_r[4]));
    }
    /* 1e7 */ local_r[1] = v->dm[0x1443];
    /* 1e8 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 1e9 */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 1ea */ local_r[12] = v->dm[0x144a];
    /* 1eb */ {
        U *p = &v->stack[253];
        local_r[4] = rounded(fp(local_r[12]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 1ec */ local_r[14] = v->dm[0x1488];
    /* 1ed */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[14]));
    /* 1ee */ local_r[1] = rounded(fp(local_r[15]) + fp(local_r[1]));
    /* 1ef */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 1f0 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 1f1 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 1f2 */ v->dm[0x1488] = local_r[1];
    /* 1f3 */ {
        U *p = &v->stack[251];
        local_r[1] = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[8] = *p;
    }
    /* 1f4 */ local_r[3] = 0x3f000000u;
    /* 1f5 */ local_r[8] = local_r[8] - local_r[15];
    /* 1f6 */ local_r[15] = 0x5bau;
    /* 1f7 */ local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
    /* 1f8 */ local_r[13] = local_r[8] + local_r[15];
    /* 1f9 */ local_r[8] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 1fa */ local_r[0] = 0x3fc00000u;
    /* 1fb */ local_r[14] = rounded(fp(local_r[8]) * fp(local_r[4]));
    /* 1fc */ local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
    /* 1fd */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[14]));
        local_r[4] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 1fe */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 1ff */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 200 */ v->dm[0x144e] = local_r[8];
    /* 201 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[15]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[15] = sum;
    }
    /* 202 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[4] = sum;
    }
    /* 203 */ local_r[1] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 204 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 205 */ local_r[8] = flags(v, local_r[13]);
    /* 206 */ v->dm[0x1460] = local_r[13];
    /* 207 */ v->dm[0x1443] = local_r[4];
    /* 208 */ take = !v->lt;
    v->dm[0x1441] = local_r[1];
    v->dm[0x1442] = local_r[12];
    if (take)
        goto L20f;
    /* 20b */ r[20] = v->dm[0x1460];
    /* 20c */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L210;
L20f:;
/* 20f */
L210:;
    /* 210 */ local_r[12] = v->dm[0x1441];
    /* 211 */ r[36] = v->dm[0x1460];
    /* 212 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 213 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 214 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 215 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 216 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L21d;
    /* 219 */ r[20] = v->dm[0x1460];
    /* 21a */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L21e;
L21d:;
/* 21d */
L21e:;
    /* 21e */ r[36] = v->dm[0x1460];
    /* 21f */ local_r[1] = v->dm[0x1442];
    /* 220 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 221 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 222 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 223 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 224 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 225 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L22c;
    /* 228 */ r[20] = v->dm[0x1460];
    /* 229 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L22d;
L22c:;
/* 22c */
L22d:;
    /* 22d */ r[36] = v->dm[0x1460];
    /* 22e */ local_r[8] = v->dm[0x1483];
    /* 22f */ {
        U *p = &v->stack[253];
        local_r[1] = flags(v, rounded(fp(local_r[11]) + fp(local_r[15])));
        local_r[4] = *p;
    }
    /* 230 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[14] = rounded(fp(local_r[4]) * fp(local_r[8]));
        local_r[8] = *p;
    }
    /* 231 */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 232 */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[12]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 233 */ local_r[15] = v->dm[0x148f];
    /* 234 */ local_r[1] = rounded(fp(local_r[15]) * fp(local_r[1]));
    /* 235 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[14]));
    /* 236 */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 237 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 238 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 239 */ v->dm[0x1483] = local_r[1];
    /* 23a */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[8] = *p;
    }
    /* 23b */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 23c */ local_r[8] = local_r[8] - local_r[15];
    /* 23d */ local_r[14] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 23e */ local_r[15] = 0x5bau;
    /* 23f */ local_r[5] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 240 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 241 */ local_r[13] = local_r[8] + local_r[15];
    /* 242 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[5]));
        local_r[12] = sum;
    }
    /* 243 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 244 */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 245 */ v->dm[0x1443] = local_r[12];
    /* 246 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 247 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 248 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[14]));
        local_r[4] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[1] = sum;
    }
    /* 249 */ local_r[8] = flags(v, local_r[13]);
    /* 24a */ v->dm[0x1460] = local_r[13];
    /* 24b */ v->dm[0x1442] = local_r[12];
    /* 24c */ take = !v->lt;
    v->dm[0x1454] = local_r[1];
    v->dm[0x1441] = local_r[4];
    if (take)
        goto L253;
    /* 24f */ r[20] = v->dm[0x1460];
    /* 250 */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L254;
L253:;
/* 253 */
L254:;
    /* 254 */ local_r[12] = v->dm[0x1441];
    /* 255 */ r[36] = v->dm[0x1460];
    /* 256 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 257 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 258 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 259 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 25a */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L261;
    /* 25d */ r[20] = v->dm[0x1460];
    /* 25e */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L262;
L261:;
/* 261 */
L262:;
    /* 262 */ r[36] = v->dm[0x1460];
    /* 263 */ local_r[1] = v->dm[0x1442];
    /* 264 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 265 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 266 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 267 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 268 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 269 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L270;
    /* 26c */ r[20] = v->dm[0x1460];
    /* 26d */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L271;
L270:;
/* 270 */
L271:;
    /* 271 */ r[36] = v->dm[0x1460];
    /* 272 */ local_r[12] = v->dm[0x149b];
    /* 273 */ {
        U *p = &v->stack[252];
        *p = local_r[12];
    }
    /* 274 */ local_r[12] = v->dm[0x1489];
    /* 275 */ {
        U *p = &v->stack[253];
        local_r[8] = *p;
    }
    /* 276 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[12]));
        local_r[12] = *p;
    }
    /* 277 */ local_r[1] = v->dm[0x1443];
    /* 278 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 279 */ local_r[4] = v->dm[0x144a];
    /* 27a */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[4]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 27b */ local_r[15] = v->dm[0x1495];
    /* 27c */ local_r[1] = rounded(fp(local_r[15]) * fp(local_r[1]));
    /* 27d */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[8]));
    /* 27e */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 27f */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 280 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 281 */ v->dm[0x1489] = local_r[1];
    /* 282 */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[8] = *p;
    }
    /* 283 */ local_r[8] = local_r[8] - local_r[15];
    /* 284 */ local_r[15] = 0x5bau;
    /* 285 */ local_r[14] = local_r[8] + local_r[15];
    /* 286 */ local_r[15] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 287 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 288 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 289 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 28a */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 28b */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 28c */ local_r[12] = rounded(fp(local_r[15]) * fp(local_r[4]));
    /* 28d */ v->dm[0x1443] = local_r[8];
    /* 28e */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 28f */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 290 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 291 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 292 */ local_r[4] = flags(v, local_r[14]);
    /* 293 */ {
        U *p = &v->stack[252];
        local_r[4] = *p;
    }
    /* 294 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 295 */ v->dm[0x1460] = local_r[14];
    /* 296 */ v->dm[0x1441] = local_r[1];
    /* 297 */ take = !v->lt;
    v->dm[0x1442] = local_r[8];
    v->dm[0x144f] = local_r[12];
    if (take)
        goto L29e;
    /* 29a */ r[20] = v->dm[0x1460];
    /* 29b */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L29f;
L29e:;
/* 29e */
L29f:;
    /* 29f */ local_r[12] = v->dm[0x1441];
    /* 2a0 */ r[36] = v->dm[0x1460];
    /* 2a1 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 2a2 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 2a3 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 2a4 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 2a5 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L2ac;
    /* 2a8 */ r[20] = v->dm[0x1460];
    /* 2a9 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L2ad;
L2ac:;
/* 2ac */
L2ad:;
    /* 2ad */ r[36] = v->dm[0x1460];
    /* 2ae */ local_r[1] = v->dm[0x1442];
    /* 2af */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 2b0 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 2b1 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 2b2 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 2b3 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 2b4 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L2bb;
    /* 2b7 */ r[20] = v->dm[0x1460];
    /* 2b8 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L2bc;
L2bb:;
/* 2bb */
L2bc:;
    /* 2bc */ r[36] = v->dm[0x1460];
    /* 2bd */ local_r[8] = v->dm[0x1484];
    /* 2be */ {
        U *p = &v->stack[253];
        local_r[4] = *p;
    }
    /* 2bf */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[14] = rounded(fp(local_r[4]) * fp(local_r[8]));
        local_r[8] = *p;
    }
    /* 2c0 */ local_r[1] = v->dm[0x1443];
    /* 2c1 */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 2c2 */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[12]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 2c3 */ local_r[15] = v->dm[0x1490];
    /* 2c4 */ local_r[1] = rounded(fp(local_r[15]) * fp(local_r[1]));
    /* 2c5 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[14]));
    /* 2c6 */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 2c7 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 2c8 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 2c9 */ v->dm[0x1484] = local_r[1];
    /* 2ca */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[8] = *p;
    }
    /* 2cb */ local_r[8] = local_r[8] - local_r[15];
    /* 2cc */ local_r[13] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 2cd */ local_r[15] = 0x5bau;
    /* 2ce */ local_r[5] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 2cf */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 2d0 */ local_r[14] = local_r[8] + local_r[15];
    /* 2d1 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[5]));
        local_r[12] = sum;
    }
    /* 2d2 */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 2d3 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 2d4 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 2d5 */ v->dm[0x1443] = local_r[8];
    /* 2d6 */ local_r[12] = rounded(fp(local_r[13]) * fp(local_r[4]));
    /* 2d7 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[4] = sum;
    }
    /* 2d8 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 2d9 */ v->dm[0x1441] = local_r[1];
    /* 2da */ {
        U *p = &v->stack[252];
        local_r[8] = flags(v, local_r[14]);
        local_r[1] = *p;
    }
    /* 2db */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 2dc */ v->dm[0x1460] = local_r[14];
    /* 2dd */ take = !v->lt;
    v->dm[0x1442] = local_r[4];
    v->dm[0x1455] = local_r[1];
    if (take)
        goto L2e4;
    /* 2e0 */ r[20] = v->dm[0x1460];
    /* 2e1 */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L2e5;
L2e4:;
/* 2e4 */
L2e5:;
    /* 2e5 */ local_r[12] = v->dm[0x1441];
    /* 2e6 */ r[36] = v->dm[0x1460];
    /* 2e7 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 2e8 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 2e9 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 2ea */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 2eb */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L2f2;
    /* 2ee */ r[20] = v->dm[0x1460];
    /* 2ef */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L2f3;
L2f2:;
/* 2f2 */
L2f3:;
    /* 2f3 */ r[36] = v->dm[0x1460];
    /* 2f4 */ local_r[1] = v->dm[0x1442];
    /* 2f5 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 2f6 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 2f7 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 2f8 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 2f9 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 2fa */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L301;
    /* 2fd */ r[20] = v->dm[0x1460];
    /* 2fe */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L302;
L301:;
/* 301 */
L302:;
    /* 302 */ r[36] = v->dm[0x1460];
    /* 303 */ local_r[12] = v->dm[0x149c];
    /* 304 */ {
        U *p = &v->stack[252];
        *p = local_r[12];
    }
    /* 305 */ local_r[12] = v->dm[0x148a];
    /* 306 */ {
        U *p = &v->stack[253];
        local_r[8] = *p;
    }
    /* 307 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[12]));
        local_r[12] = *p;
    }
    /* 308 */ local_r[1] = v->dm[0x1443];
    /* 309 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 30a */ local_r[4] = v->dm[0x144a];
    /* 30b */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[4]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 30c */ local_r[15] = v->dm[0x1496];
    /* 30d */ local_r[1] = rounded(fp(local_r[15]) * fp(local_r[1]));
    /* 30e */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[8]));
    /* 30f */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 310 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 311 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 312 */ v->dm[0x148a] = local_r[1];
    /* 313 */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[8] = *p;
    }
    /* 314 */ local_r[8] = local_r[8] - local_r[15];
    /* 315 */ local_r[15] = 0x5bau;
    /* 316 */ local_r[14] = local_r[8] + local_r[15];
    /* 317 */ local_r[15] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 318 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 319 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 31a */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 31b */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 31c */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 31d */ local_r[12] = rounded(fp(local_r[15]) * fp(local_r[4]));
    /* 31e */ v->dm[0x1443] = local_r[8];
    /* 31f */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 320 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 321 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 322 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 323 */ local_r[4] = flags(v, local_r[14]);
    /* 324 */ {
        U *p = &v->stack[252];
        local_r[4] = *p;
    }
    /* 325 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 326 */ v->dm[0x1460] = local_r[14];
    /* 327 */ v->dm[0x1441] = local_r[1];
    /* 328 */ take = !v->lt;
    v->dm[0x1442] = local_r[8];
    v->dm[0x1450] = local_r[12];
    if (take)
        goto L32f;
    /* 32b */ r[20] = v->dm[0x1460];
    /* 32c */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L330;
L32f:;
/* 32f */
L330:;
    /* 330 */ local_r[12] = v->dm[0x1441];
    /* 331 */ r[36] = v->dm[0x1460];
    /* 332 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 333 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 334 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 335 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 336 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L33d;
    /* 339 */ r[20] = v->dm[0x1460];
    /* 33a */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L33e;
L33d:;
/* 33d */
L33e:;
    /* 33e */ r[36] = v->dm[0x1460];
    /* 33f */ local_r[1] = v->dm[0x1442];
    /* 340 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 341 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 342 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 343 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 344 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 345 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L34c;
    /* 348 */ r[20] = v->dm[0x1460];
    /* 349 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L34d;
L34c:;
/* 34c */
L34d:;
    /* 34d */ r[36] = v->dm[0x1460];
    /* 34e */ local_r[8] = v->dm[0x1485];
    /* 34f */ {
        U *p = &v->stack[253];
        local_r[4] = *p;
    }
    /* 350 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[14] = rounded(fp(local_r[4]) * fp(local_r[8]));
        local_r[8] = *p;
    }
    /* 351 */ local_r[1] = v->dm[0x1443];
    /* 352 */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 353 */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[12]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 354 */ local_r[15] = v->dm[0x1491];
    /* 355 */ local_r[1] = rounded(fp(local_r[15]) * fp(local_r[1]));
    /* 356 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[14]));
    /* 357 */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 358 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 359 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 35a */ v->dm[0x1485] = local_r[1];
    /* 35b */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[8] = *p;
    }
    /* 35c */ local_r[8] = local_r[8] - local_r[15];
    /* 35d */ local_r[13] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 35e */ local_r[15] = 0x5bau;
    /* 35f */ local_r[5] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 360 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 361 */ local_r[14] = local_r[8] + local_r[15];
    /* 362 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[5]));
        local_r[12] = sum;
    }
    /* 363 */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 364 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 365 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 366 */ v->dm[0x1443] = local_r[8];
    /* 367 */ local_r[12] = rounded(fp(local_r[13]) * fp(local_r[4]));
    /* 368 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[4] = sum;
    }
    /* 369 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 36a */ v->dm[0x1441] = local_r[1];
    /* 36b */ {
        U *p = &v->stack[252];
        local_r[8] = flags(v, local_r[14]);
        local_r[1] = *p;
    }
    /* 36c */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 36d */ v->dm[0x1460] = local_r[14];
    /* 36e */ take = !v->lt;
    v->dm[0x1442] = local_r[4];
    v->dm[0x1456] = local_r[1];
    if (take)
        goto L375;
    /* 371 */ r[20] = v->dm[0x1460];
    /* 372 */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L376;
L375:;
/* 375 */
L376:;
    /* 376 */ local_r[12] = v->dm[0x1441];
    /* 377 */ r[36] = v->dm[0x1460];
    /* 378 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 379 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 37a */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 37b */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 37c */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L383;
    /* 37f */ r[20] = v->dm[0x1460];
    /* 380 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L384;
L383:;
/* 383 */
L384:;
    /* 384 */ r[36] = v->dm[0x1460];
    /* 385 */ local_r[1] = v->dm[0x1442];
    /* 386 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 387 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 388 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 389 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 38a */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 38b */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L392;
    /* 38e */ r[20] = v->dm[0x1460];
    /* 38f */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L393;
L392:;
/* 392 */
L393:;
    /* 393 */ r[36] = v->dm[0x1460];
    /* 394 */ local_r[12] = v->dm[0x149d];
    /* 395 */ {
        U *p = &v->stack[252];
        *p = local_r[12];
    }
    /* 396 */ local_r[12] = v->dm[0x148b];
    /* 397 */ {
        U *p = &v->stack[253];
        local_r[8] = *p;
    }
    /* 398 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[12]));
        local_r[12] = *p;
    }
    /* 399 */ local_r[1] = v->dm[0x1443];
    /* 39a */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 39b */ local_r[4] = v->dm[0x144a];
    /* 39c */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[4]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 39d */ local_r[15] = v->dm[0x1497];
    /* 39e */ local_r[1] = rounded(fp(local_r[15]) * fp(local_r[1]));
    /* 39f */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[8]));
    /* 3a0 */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 3a1 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 3a2 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 3a3 */ v->dm[0x148b] = local_r[1];
    /* 3a4 */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[8] = *p;
    }
    /* 3a5 */ local_r[8] = local_r[8] - local_r[15];
    /* 3a6 */ local_r[15] = 0x5bau;
    /* 3a7 */ local_r[14] = local_r[8] + local_r[15];
    /* 3a8 */ local_r[15] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 3a9 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 3aa */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 3ab */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 3ac */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 3ad */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 3ae */ local_r[12] = rounded(fp(local_r[15]) * fp(local_r[4]));
    /* 3af */ v->dm[0x1443] = local_r[8];
    /* 3b0 */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 3b1 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 3b2 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 3b3 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 3b4 */ local_r[4] = flags(v, local_r[14]);
    /* 3b5 */ {
        U *p = &v->stack[252];
        local_r[4] = *p;
    }
    /* 3b6 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 3b7 */ v->dm[0x1460] = local_r[14];
    /* 3b8 */ v->dm[0x1441] = local_r[1];
    /* 3b9 */ take = !v->lt;
    v->dm[0x1442] = local_r[8];
    v->dm[0x1451] = local_r[12];
    if (take)
        goto L3c0;
    /* 3bc */ r[20] = v->dm[0x1460];
    /* 3bd */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L3c1;
L3c0:;
/* 3c0 */
L3c1:;
    /* 3c1 */ local_r[12] = v->dm[0x1441];
    /* 3c2 */ r[36] = v->dm[0x1460];
    /* 3c3 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 3c4 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 3c5 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 3c6 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 3c7 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L3ce;
    /* 3ca */ r[20] = v->dm[0x1460];
    /* 3cb */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L3cf;
L3ce:;
/* 3ce */
L3cf:;
    /* 3cf */ r[36] = v->dm[0x1460];
    /* 3d0 */ local_r[1] = v->dm[0x1442];
    /* 3d1 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 3d2 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 3d3 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 3d4 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 3d5 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 3d6 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L3dd;
    /* 3d9 */ r[20] = v->dm[0x1460];
    /* 3da */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L3de;
L3dd:;
/* 3dd */
L3de:;
    /* 3de */ r[36] = v->dm[0x1460];
    /* 3df */ local_r[8] = v->dm[0x1486];
    /* 3e0 */ {
        U *p = &v->stack[253];
        local_r[4] = *p;
    }
    /* 3e1 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[14] = rounded(fp(local_r[4]) * fp(local_r[8]));
        local_r[8] = *p;
    }
    /* 3e2 */ local_r[1] = v->dm[0x1443];
    /* 3e3 */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 3e4 */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[12]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 3e5 */ local_r[15] = v->dm[0x1492];
    /* 3e6 */ local_r[1] = rounded(fp(local_r[15]) * fp(local_r[1]));
    /* 3e7 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[14]));
    /* 3e8 */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 3e9 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 3ea */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 3eb */ v->dm[0x1486] = local_r[1];
    /* 3ec */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[8] = *p;
    }
    /* 3ed */ local_r[8] = local_r[8] - local_r[15];
    /* 3ee */ local_r[13] = rounded(fp(local_r[12]) * fp(local_r[4]));
    /* 3ef */ local_r[15] = 0x5bau;
    /* 3f0 */ local_r[5] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 3f1 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 3f2 */ local_r[14] = local_r[8] + local_r[15];
    /* 3f3 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[5]));
        local_r[12] = sum;
    }
    /* 3f4 */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 3f5 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 3f6 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 3f7 */ v->dm[0x1443] = local_r[8];
    /* 3f8 */ local_r[12] = rounded(fp(local_r[13]) * fp(local_r[4]));
    /* 3f9 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[4] = sum;
    }
    /* 3fa */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 3fb */ v->dm[0x1441] = local_r[1];
    /* 3fc */ {
        U *p = &v->stack[252];
        local_r[8] = flags(v, local_r[14]);
        local_r[1] = *p;
    }
    /* 3fd */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 3fe */ v->dm[0x1460] = local_r[14];
    /* 3ff */ take = !v->lt;
    v->dm[0x1442] = local_r[4];
    v->dm[0x1457] = local_r[1];
    if (take)
        goto L406;
    /* 402 */ r[20] = v->dm[0x1460];
    /* 403 */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L407;
L406:;
/* 406 */
L407:;
    /* 407 */ local_r[12] = v->dm[0x1441];
    /* 408 */ r[36] = v->dm[0x1460];
    /* 409 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 40a */ local_r[1] = flags(v, local_r[1] + 1);
    /* 40b */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 40c */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 40d */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L414;
    /* 410 */ r[20] = v->dm[0x1460];
    /* 411 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L415;
L414:;
/* 414 */
L415:;
    /* 415 */ r[36] = v->dm[0x1460];
    /* 416 */ local_r[1] = v->dm[0x1442];
    /* 417 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 418 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 419 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 41a */ local_r[1] = flags(v, local_r[1] + 1);
    /* 41b */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 41c */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L423;
    /* 41f */ r[20] = v->dm[0x1460];
    /* 420 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L424;
L423:;
/* 423 */
L424:;
    /* 424 */ r[36] = v->dm[0x1460];
    /* 425 */ local_r[12] = v->dm[0x148c];
    /* 426 */ {
        U *p = &v->stack[253];
        local_r[15] = *p;
    }
    /* 427 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[15] = rounded(fp(local_r[15]) * fp(local_r[12]));
        local_r[12] = *p;
    }
    /* 428 */ local_r[1] = v->dm[0x1443];
    /* 429 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 42a */ local_r[4] = v->dm[0x144a];
    /* 42b */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[4]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 42c */ local_r[8] = v->dm[0x1498];
    /* 42d */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 42e */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[15]));
    /* 42f */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 430 */ local_r[15] = fix_signed(truncf(fp(local_r[8])));
    /* 431 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 432 */ v->dm[0x148c] = local_r[1];
    /* 433 */ {
        U *p = &v->stack[251];
        {
            U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
            local_r[11] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[1] = sum;
        }
        local_r[12] = *p;
    }
    /* 434 */ local_r[12] = local_r[12] - local_r[15];
    /* 435 */ local_r[8] = 0x5bau;
    /* 436 */ local_r[14] = local_r[12] + local_r[8];
    /* 437 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 438 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 439 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 43a */ local_r[15] = rounded(fp(local_r[11]) * fp(local_r[4]));
    /* 43b */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[8] = sum;
    }
    /* 43c */ local_r[12] = rounded(fp(local_r[15]) * fp(local_r[4]));
    /* 43d */ v->dm[0x1443] = local_r[8];
    /* 43e */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 43f */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 440 */ local_r[1] = rounded(fp(local_r[15]) - fp(local_r[1]));
    /* 441 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 442 */ local_r[13] = v->dm[0x149e];
    /* 443 */ local_r[4] = flags(v, local_r[14]);
    /* 444 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[13]));
    /* 445 */ v->dm[0x1460] = local_r[14];
    /* 446 */ v->dm[0x1441] = local_r[1];
    /* 447 */ take = !v->lt;
    v->dm[0x1442] = local_r[8];
    v->dm[0x1452] = local_r[12];
    if (take)
        goto L44e;
    /* 44a */ r[20] = v->dm[0x1460];
    /* 44b */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L44f;
L44e:;
/* 44e */
L44f:;
    /* 44f */ local_r[12] = v->dm[0x1441];
    /* 450 */ r[36] = v->dm[0x1460];
    /* 451 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 452 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 453 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 454 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 455 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L45c;
    /* 458 */ r[20] = v->dm[0x1460];
    /* 459 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L45d;
L45c:;
/* 45c */
L45d:;
    /* 45d */ r[36] = v->dm[0x1460];
    /* 45e */ local_r[1] = v->dm[0x1442];
    /* 45f */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 460 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 461 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 462 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 463 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 464 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L46b;
    /* 467 */ r[20] = v->dm[0x1460];
    /* 468 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L46c;
L46b:;
/* 46b */
L46c:;
    /* 46c */ r[36] = v->dm[0x1460];
    /* 46d */ local_r[12] = v->dm[0x1487];
    /* 46e */ {
        U *p = &v->stack[253];
        local_r[15] = *p;
    }
    /* 46f */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[15] = rounded(fp(local_r[15]) * fp(local_r[12]));
        local_r[12] = *p;
    }
    /* 470 */ local_r[1] = v->dm[0x1443];
    /* 471 */ {
        U *p = &v->stack[251];
        local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[12] = *p;
    }
    /* 472 */ local_r[4] = v->dm[0x144a];
    /* 473 */ {
        U *p = &v->stack[250];
        local_r[4] = rounded(fp(local_r[4]) + fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 474 */ local_r[8] = v->dm[0x1493];
    /* 475 */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[1]));
    /* 476 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[15]));
    /* 477 */ local_r[8] = rounded(fp(local_r[9]) + fp(local_r[1]));
    /* 478 */ v->dm[0x1487] = local_r[1];
    /* 479 */ local_r[1] = fix_signed(truncf(fp(local_r[8])));
    /* 47a */ local_r[12] = local_r[12] - local_r[1];
    /* 47b */ local_r[15] = 0x5bau;
    /* 47c */ local_r[12] = local_r[12] + local_r[15];
    /* 47d */ local_r[15] = rounded((float)(int32_t)local_r[1]);
    /* 47e */ v->dm[0x14cc] = local_r[1];
    /* 47f */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[15] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 480 */ local_r[15] = rounded(fp(local_r[15]) * fp(local_r[4]));
    /* 481 */ v->dm[0x256] = local_r[8];
    /* 482 */ local_r[15] = rounded(fp(local_r[15]) * fp(local_r[4]));
    /* 483 */ local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
    /* 484 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[4] = sum;
    }
    /* 485 */ local_r[15] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 486 */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 487 */ local_r[15] = rounded(fp(local_r[10]) - fp(local_r[15]));
    /* 488 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[15]));
    /* 489 */ local_r[4] = rounded(fp(local_r[4]) * fp(local_r[13]));
    /* 48a */ v->dm[0x1443] = local_r[8];
    /* 48b */ v->dm[0x1458] = local_r[4];
    /* 48c */ local_r[8] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 48d */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[6]));
    /* 48e */ v->dm[0x14cd] = local_r[1];
    /* 48f */ local_r[4] = rounded(fp(local_r[4]) - fp(local_r[8]));
    /* 490 */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[1]));
    /* 491 */ v->dm[0x1460] = local_r[12];
    /* 492 */ local_r[12] = flags(v, local_r[12]);
    /* 493 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 494 */ take = !v->lt;
    v->dm[0x1442] = local_r[4];
    v->dm[0x1441] = local_r[1];
    if (take)
        goto L49b;
    /* 497 */ r[20] = v->dm[0x1460];
    /* 498 */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L49c;
L49b:;
/* 49b */
L49c:;
    /* 49c */ local_r[12] = v->dm[0x1441];
    /* 49d */ r[36] = v->dm[0x1460];
    /* 49e */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 49f */ local_r[1] = flags(v, local_r[1] + 1);
    /* 4a0 */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 4a1 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 4a2 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L4a9;
    /* 4a5 */ r[20] = v->dm[0x1460];
    /* 4a6 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L4aa;
L4a9:;
/* 4a9 */
L4aa:;
    /* 4aa */ r[36] = v->dm[0x1460];
    /* 4ab */ local_r[1] = v->dm[0x1442];
    /* 4ac */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[8] = *p;
    }
    /* 4ad */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 4ae */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 4af */ local_r[1] = flags(v, local_r[1] + 1);
    /* 4b0 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 4b1 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L4b8;
    /* 4b4 */ r[20] = v->dm[0x1460];
    /* 4b5 */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L4b9;
L4b8:;
/* 4b8 */
L4b9:;
    /* 4b9 */ r[36] = v->dm[0x1460];
    /* 4ba */ local_r[1] = v->dm[0x148d];
    /* 4bb */ {
        U *p = &v->stack[253];
        local_r[12] = *p;
    }
    /* 4bc */ {
        U addr = r[17] + (r[36]);
        U *p = sky_ring(v, addr);
        local_r[14] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[4] = *p;
    }
    /* 4bd */ local_r[12] = v->dm[0x1443];
    /* 4be */ local_r[8] = v->dm[0x144a];
    /* 4bf */ local_r[12] = rounded(fp(local_r[4]) * fp(local_r[12]));
    /* 4c0 */ local_r[8] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 4c1 */ local_r[12] = rounded(fp(local_r[3]) * fp(local_r[8]));
    /* 4c2 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[8]));
    /* 4c3 */ v->dm[0x144a] = local_r[8];
    /* 4c4 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[8]));
    /* 4c5 */ local_r[8] = rounded(fp(local_r[0]) * fp(local_r[8]));
    /* 4c6 */ {
        U *p = &v->stack[250];
        local_r[12] = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[8] = *p;
    }
    /* 4c7 */ local_r[1] = v->dm[0x1499];
    /* 4c8 */ local_r[15] = v->dm[0x149f];
    /* 4c9 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[8]));
    /* 4ca */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[15]));
    /* 4cb */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[14]));
    /* 4cc */ v->dm[0x148d] = local_r[1];
    /* 4cd */ v->dm[0x1453] = local_r[12];
    /* 4ce */ v->dm[0x146e] = r[37];
    /* 4cf */ local_r[1] = v->dm[0x1446];
    /* 4d0 */ local_r[1] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 4d1 */ local_r[12] = v->dm[0x1480];
    /* 4d2 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 4d3 */ local_r[12] = v->dm[0x148d];
    /* 4d4 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 4d5 */ local_r[15] = fix_signed(truncf(fp(local_r[1])));
    /* 4d6 */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 4d7 */ v->dm[0x256] = local_r[1];
    /* 4d8 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[12]));
    /* 4d9 */ local_r[4] = rounded(fp(local_r[1]) * fp(local_r[7]));
    /* 4da */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 4db */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 4dc */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[11] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 4dd */ v->dm[0x1443] = local_r[12];
    /* 4de */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[1]));
    /* 4df */ v->dm[0x14cd] = local_r[1];
    /* 4e0 */ local_r[1] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 4e1 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        local_r[12] = sum;
    }
    /* 4e2 */ v->dm[0x1441] = local_r[1];
    /* 4e3 */ local_r[1] = v->dm[0x1461];
    /* 4e4 */ v->dm[0x1442] = local_r[12];
    /* 4e5 */ local_r[1] = local_r[1] - local_r[15];
    /* 4e6 */ local_r[12] = 0x5bau;
    /* 4e7 */ local_r[1] = local_r[1] + local_r[12];
    /* 4e8 */ local_r[1] = flags(v, local_r[1]);
    /* 4e9 */ take = !v->lt;
    v->dm[0x14cc] = local_r[15];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L4f0;
    /* 4ec */ r[20] = v->dm[0x1460];
    /* 4ed */ r[20] += 0x40000u;
    v->dm[0x1460] = r[20];
    goto L4f1;
L4f0:;
/* 4f0 */
L4f1:;
    /* 4f1 */ local_r[12] = v->dm[0x1441];
    /* 4f2 */ r[36] = v->dm[0x1460];
    /* 4f3 */ r[19] = v->dm[0x145f];
    /* 4f4 */ {
        U value = r[36];
        local_r[1] = value;
    }
    /* 4f5 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 4f6 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[8] = *p;
    }
    /* 4f7 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 4f8 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L4ff;
    /* 4fb */ r[20] = v->dm[0x1460];
    /* 4fc */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L500;
L4ff:;
/* 4ff */
L500:;
    /* 500 */ r[36] = v->dm[0x1460];
    /* 501 */ local_r[1] = v->dm[0x1442];
    /* 502 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 503 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 504 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 505 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 506 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 507 */ take = v->lt;
    v->dm[0x144a] = local_r[12];
    v->dm[0x1460] = local_r[1];
    if (take)
        goto L50e;
    /* 50a */ r[20] = v->dm[0x1460];
    /* 50b */ r[20] += 0xfffc0000u;
    v->dm[0x1460] = r[20];
    goto L50f;
L50e:;
/* 50e */
L50f:;
    /* 50f */ local_r[14] = v->dm[0x1445];
    /* 510 */ local_r[15] = v->dm[0x149f];
    /* 511 */ local_r[4] = v->dm[0x14a4];
    /* 512 */ local_r[8] = 0x4u;
    /* 513 */ r[36] = v->dm[0x1460];
    /* 514 */ local_r[2] = v->dm[0x1443];
    /* 515 */ local_r[1] = v->dm[0x144a];
    /* 516 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 517 */ local_r[2] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 518 */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 519 */ local_r[1] = rounded(fp(local_r[3]) * fp(local_r[2]));
    /* 51a */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 51b */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 51c */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 51d */ local_r[2] = rounded(fp(local_r[0]) - fp(local_r[2]));
    /* 51e */ local_r[1] = flags(v, local_r[14]);
    /* 51f */ take = !v->z;
    local_r[2] = rounded(fp(local_r[2]) * fp(local_r[15]));
    v->dm[0x1459] = local_r[2];
    if (take)
        goto L5aa;
    /* 522 */ v->z = local_r[4] == local_r[8];
    v->lt = local_r[4] < local_r[8];
    /* 523 */ take = v->lt;
    if (take)
        goto L599;
    /* 524 */ v->z = (int32_t)local_r[4] == (int32_t)local_r[8];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[8];
    /* 525 */ take = v->z;
    if (take)
        goto L587;
    /* 526 */ local_r[2] = 0x6u;
    /* 527 */ v->z = (int32_t)local_r[4] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[2];
    /* 528 */ take = !v->z;
    if (take)
        goto L542;
    /* 529 */ local_r[12] = v->dm[0x1453];
    /* 52a */ v->dm[0x145a] = local_r[12];
    /* 52b */ local_r[2] = v->dm[0x144e];
    /* 52c */ local_r[1] = v->dm[0x144f];
    /* 52d */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 52e */ local_r[1] = v->dm[0x1454];
    /* 52f */ local_r[0] = v->dm[0x1455];
    /* 530 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 531 */ local_r[0] = v->dm[0x1450];
    /* 532 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 533 */ local_r[0] = v->dm[0x1456];
    /* 534 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 535 */ local_r[0] = v->dm[0x1451];
    /* 536 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 537 */ local_r[0] = v->dm[0x1457];
    /* 538 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 539 */ local_r[0] = v->dm[0x1452];
    /* 53a */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 53b */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[12]));
    /* 53c */ v->dm[0x143e] = local_r[2];
    /* 53d */ local_r[2] = v->dm[0x1458];
    /* 53e */ local_r[2] = rounded(fp(local_r[1]) + fp(local_r[2]));
    /* 53f */ local_r[1] = v->dm[0x1459];
    /* 540 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    /* 541 */ v->dm[0x143f] = local_r[2];
L542:;
/* 542 */
L543:;
    /* 543 */ {
        U *p = &v->stack[254];
        local_r[2] = *p;
    }
    /* 544 */ {
        U value = r[31];
        local_r[4] = local_r[2] - 1;
        r[20] = value;
    }
    /* 545 */ local_r[2] = v->dm[0x143e];
    /* 546 */ local_r[1] = 0x3f7ff972u;
    /* 547 */ {
        U *p = &v->stack[254];
        *p = local_r[4];
        local_r[2] = rounded(fminf(fabsf(fp(local_r[1])), fmaxf(-fabsf(fp(local_r[1])), fp(local_r[2]))));
    }
    /* 548 */ local_r[12] = 0x3ea8f5c3u;
    /* 549 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 54a */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 54b */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 54c */ local_r[1] = v->dm[0x143f];
    /* 54d */ local_r[0] = 0x3f7ff972u;
    /* 54e */ local_r[8] = rounded(fp(local_r[2]) - fp(local_r[12]));
    /* 54f */ local_r[1] = rounded(fminf(fabsf(fp(local_r[0])), fmaxf(-fabsf(fp(local_r[0])), fp(local_r[1]))));
    /* 550 */ local_r[2] = 0x3ea8f5c3u;
    /* 551 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 552 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 553 */ local_r[0] = v->dm[0x14c6];
    /* 554 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 555 */ local_r[15] = rounded(fp(local_r[10]) - fp(local_r[0]));
    /* 556 */ local_r[10] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 557 */ local_r[2] = v->dm[0x14c8];
    /* 558 */ local_r[6] = v->dm[0x14c9];
    /* 559 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 55a */ local_r[11] = rounded(fp(local_r[8]) * fp(local_r[15]));
    /* 55b */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[6]));
        local_r[2] = sum;
    }
    /* 55c */ local_r[0] = rounded(fp(local_r[10]) * fp(local_r[15]));
    /* 55d */ local_r[12] = rounded(fp(local_r[0]) + fp(local_r[1]));
    /* 55e */ v->dm[0x14c8] = local_r[2];
    /* 55f */ local_r[6] = v->dm[0x14ca];
    /* 560 */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[2]));
    /* 561 */ local_r[1] = rounded(fp(local_r[10]) - fp(local_r[12]));
    /* 562 */ v->dm[0x14c9] = local_r[12];
    /* 563 */ local_r[12] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 564 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[0] = sum;
    }
    /* 565 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[7]));
    /* 566 */ v->dm[0x143e] = local_r[2];
    /* 567 */ local_r[2] = 0x3ef33333u;
    /* 568 */ v->dm[0x144a] = local_r[1];
    /* 569 */ local_r[1] = flags(v, rounded(fp(local_r[10]) + fp(local_r[12])));
    /* 56a */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 56b */ local_r[12] = v->dm[0x1467];
    /* 56c */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 56d */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 56e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[0];
        r[20] += r[38];
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[12]));
    }
    /* 56f */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[20] += r[38];
        local_r[12] = flags(v, local_r[4]);
    }
    /* 570 */ take = !v->z;
    {
        U value = r[20];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[7]));
        r[31] = value;
    }
    v->dm[0x143f] = local_r[1];
    if (take)
        goto L4f;
L573:;
    /* 573 */ {
        U *p = &v->stack[244];
        r[16] = *p;
    }
    /* 574 */ {
        U *p = &v->stack[245];
        r[17] = *p;
    }
    /* 575 */ {
        U *p = &v->stack[246];
        r[18] = *p;
    }
    /* 576 */ {
        U *p = &v->stack[247];
        r[19] = *p;
    }
    /* 577 */ {
        U *p = &v->stack[248];
        r[21] = *p;
    }
    /* 578 */ {
        U *p = &v->stack[249];
        r[31] = *p;
    }
    /* 579 */ {
        U *p = &v->stack[234];
        local_r[3] = *p;
    }
    /* 57a */ {
        U *p = &v->stack[235];
        local_r[5] = *p;
    }
    /* 57b */ {
        U *p = &v->stack[236];
        local_r[6] = *p;
    }
    /* 57c */ {
        U *p = &v->stack[237];
        local_r[7] = *p;
    }
    /* 57d */ {
        U *p = &v->stack[238];
        local_r[9] = *p;
    }
    /* 57e */ {
        U *p = &v->stack[239];
        local_r[10] = *p;
    }
    /* 57f */ {
        U *p = &v->stack[240];
        local_r[11] = *p;
    }
    /* 580 */ {
        U *p = &v->stack[241];
        local_r[13] = *p;
    }
    /* 581 */ {
        U *p = &v->stack[242];
        local_r[14] = *p;
    }
    /* 582 */ {
        U *p = &v->stack[243];
        local_r[15] = *p;
    }
    /* 583 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 584 */ {
        U *p = &v->stack[256];
        r[22] = *p;
    }
    /* 585 */ r[23] += 0x18u;
    /* 586 */ v->pc = 1414;
    memcpy(r, local_r, sizeof local_r);
    return;
L587:;
    /* 587 */ local_r[2] = v->dm[0x1451];
    /* 588 */ v->dm[0x145a] = local_r[2];
    /* 589 */ local_r[1] = v->dm[0x144e];
    /* 58a */ local_r[0] = v->dm[0x144f];
    /* 58b */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 58c */ local_r[0] = v->dm[0x1454];
    /* 58d */ local_r[12] = v->dm[0x1455];
    /* 58e */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[12]));
    /* 58f */ local_r[12] = v->dm[0x1450];
    /* 590 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 591 */ local_r[2] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 592 */ v->dm[0x143e] = local_r[2];
    /* 593 */ local_r[2] = v->dm[0x1456];
    /* 594 */ local_r[2] = rounded(fp(local_r[0]) + fp(local_r[2]));
    /* 595 */ local_r[1] = v->dm[0x1457];
    /* 596 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    v->dm[0x143f] = local_r[2];
    goto L542;
L599:;
    /* 599 */ local_r[2] = 0x3u;
    /* 59a */ v->z = (int32_t)local_r[4] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[2];
    /* 59b */ take = !v->z;
    if (take)
        goto L542;
    /* 59c */ local_r[2] = v->dm[0x1450];
    /* 59d */ v->dm[0x145a] = local_r[2];
    /* 59e */ local_r[1] = v->dm[0x144e];
    /* 59f */ local_r[0] = v->dm[0x144f];
    /* 5a0 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 5a1 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 5a2 */ v->dm[0x143e] = local_r[2];
    /* 5a3 */ local_r[2] = v->dm[0x1454];
    /* 5a4 */ local_r[1] = v->dm[0x1455];
    /* 5a5 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 5a6 */ local_r[1] = v->dm[0x1456];
    /* 5a7 */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[1])));
    v->dm[0x143f] = local_r[2];
    goto L542;
L5aa:;
    /* 5aa */ v->z = local_r[4] == local_r[8];
    v->lt = local_r[4] < local_r[8];
    /* 5ab */ take = v->lt;
    if (take)
        goto L5e4;
    /* 5ac */ v->z = (int32_t)local_r[4] == (int32_t)local_r[8];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[8];
    /* 5ad */ take = v->z;
    if (take)
        goto L5cf;
    /* 5ae */ local_r[2] = 0x6u;
    /* 5af */ v->z = (int32_t)local_r[4] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[2];
    /* 5b0 */ take = !v->z;
    if (take)
        goto L5ce;
    /* 5b1 */ local_r[2] = v->dm[0x144e];
    /* 5b2 */ local_r[1] = v->dm[0x144f];
    /* 5b3 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 5b4 */ local_r[1] = v->dm[0x1454];
    /* 5b5 */ local_r[0] = v->dm[0x1455];
    /* 5b6 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 5b7 */ local_r[0] = v->dm[0x1450];
    /* 5b8 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 5b9 */ local_r[0] = v->dm[0x1456];
    /* 5ba */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 5bb */ local_r[0] = v->dm[0x1451];
    /* 5bc */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 5bd */ local_r[12] = v->dm[0x1457];
    /* 5be */ local_r[8] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 5bf */ local_r[1] = 0x3f333333u;
    /* 5c0 */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 5c1 */ local_r[4] = 0x3f83d70au;
    /* 5c2 */ local_r[0] = v->dm[0x1452];
    /* 5c3 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 5c4 */ local_r[0] = v->dm[0x1453];
    /* 5c5 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 5c6 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[0]));
    /* 5c7 */ v->dm[0x143e] = local_r[2];
    /* 5c8 */ local_r[12] = v->dm[0x1458];
    /* 5c9 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 5ca */ local_r[0] = v->dm[0x1459];
    /* 5cb */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[0])));
    /* 5cc */ v->dm[0x143f] = local_r[2];
    /* 5cd */ v->dm[0x145a] = local_r[1];
L5ce:;
    /* 5ce */ goto L543;
L5cf:;
    /* 5cf */ local_r[0] = v->dm[0x1450];
    /* 5d0 */ local_r[2] = v->dm[0x144e];
    /* 5d1 */ local_r[1] = v->dm[0x144f];
    /* 5d2 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 5d3 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 5d4 */ local_r[8] = v->dm[0x1454];
    /* 5d5 */ local_r[12] = v->dm[0x1455];
    /* 5d6 */ local_r[4] = 0x3f266666u;
    /* 5d7 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[0] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 5d8 */ local_r[12] = v->dm[0x1456];
    /* 5d9 */ local_r[8] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 5da */ local_r[1] = v->dm[0x1451];
    /* 5db */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 5dc */ local_r[1] = rounded(fp(local_r[0]) + fp(local_r[1]));
    /* 5dd */ v->dm[0x143e] = local_r[2];
    /* 5de */ local_r[4] = 0x3f5eb852u;
    /* 5df */ local_r[12] = v->dm[0x1457];
    /* 5e0 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[2] = flags(v, sum);
    }
    /* 5e1 */ v->dm[0x145a] = local_r[1];
    v->dm[0x143f] = local_r[2];
    goto L5ce;
L5e4:;
    /* 5e4 */ local_r[2] = 0x3u;
    /* 5e5 */ v->z = (int32_t)local_r[4] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[4] < (int32_t)local_r[2];
    /* 5e6 */ take = !v->z;
    if (take)
        goto L5ce;
    /* 5e7 */ local_r[2] = v->dm[0x144f];
    /* 5e8 */ local_r[1] = 0x3f19999au;
    /* 5e9 */ local_r[1] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 5ea */ local_r[0] = v->dm[0x1455];
    /* 5eb */ local_r[12] = v->dm[0x144e];
    /* 5ec */ local_r[2] = rounded(fp(local_r[12]) - fp(local_r[2]));
    /* 5ed */ local_r[12] = v->dm[0x1450];
    /* 5ee */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[12]));
    /* 5ef */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 5f0 */ v->dm[0x143e] = local_r[2];
    /* 5f1 */ local_r[2] = v->dm[0x1454];
    /* 5f2 */ local_r[8] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 5f3 */ local_r[4] = 0x3f451eb8u;
    /* 5f4 */ local_r[12] = v->dm[0x1456];
    /* 5f5 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[2] = flags(v, sum);
    }
    /* 5f6 */ v->dm[0x145a] = local_r[1];
    v->dm[0x143f] = local_r[2];
    goto L5ce;
}
