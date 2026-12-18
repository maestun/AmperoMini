/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void plate_process(VM *v) {
    U *r = v->reg;
    int take;
    U count_141;
    bank_start(v, IN, OUT, 16);
    U local_r[16];
    memcpy(local_r, r, sizeof local_r);
    /* 007 */ r[23] += 0xffffffeau;
    /* 008 */ {
        U value = r[33];
        local_r[2] = value;
    }
    /* 009 */ {
        U *p = &v->stack[243];
        *p = local_r[2];
    }
    /* 00a */ {
        U value = r[34];
        local_r[2] = value;
    }
    /* 00b */ {
        U *p = &v->stack[244];
        *p = local_r[2];
    }
    /* 00c */ {
        U value = r[35];
        local_r[2] = value;
    }
    /* 00d */ {
        U *p = &v->stack[245];
        *p = local_r[2];
    }
    /* 00e */ {
        U value = r[17];
        local_r[2] = value;
    }
    /* 00f */ {
        U *p = &v->stack[246];
        *p = local_r[2];
    }
    /* 010 */ {
        U value = r[18];
        local_r[2] = value;
    }
    /* 011 */ {
        U *p = &v->stack[247];
        *p = local_r[2];
    }
    /* 012 */ {
        U value = r[19];
        local_r[2] = value;
    }
    /* 013 */ {
        U *p = &v->stack[248];
        *p = local_r[2];
    }
    /* 014 */ {
        U value = r[21];
        local_r[2] = value;
    }
    /* 015 */ {
        U *p = &v->stack[241];
        *p = local_r[14];
    }
    /* 016 */ {
        U *p = &v->stack[240];
        *p = local_r[13];
    }
    /* 017 */ {
        U *p = &v->stack[239];
        *p = local_r[11];
    }
    /* 018 */ {
        U *p = &v->stack[237];
        *p = local_r[9];
    }
    /* 019 */ {
        U *p = &v->stack[236];
        *p = local_r[7];
    }
    /* 01a */ {
        U *p = &v->stack[234];
        *p = local_r[5];
    }
    /* 01b */ {
        U *p = &v->stack[242];
        *p = local_r[15];
    }
    /* 01c */ {
        U *p = &v->stack[238];
        *p = local_r[10];
    }
    /* 01d */ {
        U *p = &v->stack[235];
        *p = local_r[6];
    }
    /* 01e */ {
        U *p = &v->stack[233];
        *p = local_r[3];
    }
    /* 01f */ {
        U *p = &v->stack[249];
        *p = local_r[2];
    }
    /* 020 */ local_r[2] = v->dm[0xe54];
    /* 021 */ local_r[1] = 0x41c64e6du;
    /* 022 */ {
        U value = local_r[12];
        local_r[2] = local_r[2] * local_r[1];
        local_r[5] = value;
    }
    /* 023 */ local_r[1] = 0x3039u;
    /* 024 */ {
        U *p = &v->stack[250];
        *p = local_r[4];
        local_r[2] = local_r[2] + local_r[1];
    }
    /* 025 */ v->dm[0xe54] = local_r[2];
    /* 026 */ local_r[1] = 0x7fffu;
    /* 027 */ local_r[2] = local_r[2] >> 16;
    /* 028 */ {
        U value = local_r[8];
        local_r[2] = local_r[2] & local_r[1];
        r[21] = value;
    }
    /* 029 */ v->dm[0xdec] = local_r[2];
    /* 02a */ local_r[2] = rounded((float)(int32_t)local_r[2]);
    /* 02b */ local_r[1] = 0xfffffff1u;
    /* 02c */ local_r[12] = rounded(ldexpf(fp(local_r[2]), (int)local_r[1]));
    /* 02d */ local_r[6] = v->dm[0xe5a];
    /* 02e */ local_r[1] = v->dm[0xe56];
    /* 02f */ local_r[0] = v->dm[0xe5b];
    /* 030 */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[6]));
    /* 031 */ local_r[7] = 0x3f7fbe77u;
    /* 032 */ local_r[10] = v->dm[0xe13];
    /* 033 */ local_r[13] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 034 */ local_r[2] = v->dm[0xe58];
    /* 035 */ local_r[10] = rounded(fp(local_r[10]) * fp(local_r[7]));
    /* 036 */ local_r[9] = 0x3f000000u;
    /* 037 */ {
        U *p = &v->stack[252];
        *p = local_r[10];
        local_r[2] = rounded(fp(local_r[13]) * fp(local_r[2]));
    }
    /* 038 */ local_r[10] = v->dm[0xe3c];
    /* 039 */ local_r[11] = rounded(fp(local_r[9]) - fp(local_r[12]));
    /* 03a */ v->dm[0xded] = local_r[2];
    /* 03b */ local_r[2] = v->dm[0xdf3];
    /* 03c */ local_r[12] = 0x3f7eb852u;
    /* 03d */ local_r[10] = rounded(fp(local_r[10]) * fp(local_r[7]));
    /* 03e */ {
        U *p = &v->stack[251];
        *p = local_r[10];
        local_r[12] = rounded(fp(local_r[2]) * fp(local_r[12]));
    }
    /* 03f */ local_r[2] = v->dm[0xe17];
    /* 040 */ local_r[3] = v->dm[0xdf4];
    /* 041 */ local_r[10] = 0x3ba3d700u;
    /* 042 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[7]));
    /* 043 */ {
        U *p = &v->stack[254];
        *p = local_r[2];
        local_r[10] = rounded(fp(local_r[3]) * fp(local_r[10]));
    }
    /* 044 */ local_r[2] = rounded(fp(local_r[10]) + fp(local_r[12]));
    /* 045 */ v->dm[0xdf3] = local_r[2];
    /* 046 */ local_r[4] = 0x3a831200u;
    /* 047 */ local_r[2] = v->dm[0xdf8];
    /* 048 */ local_r[10] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 049 */ local_r[2] = v->dm[0xe57];
    /* 04a */ local_r[0] = v->dm[0xddc];
    /* 04b */ local_r[11] = rounded(fp(local_r[2]) * fp(local_r[11]));
    /* 04c */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[13]));
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[7]));
        local_r[0] = sum;
    }
    /* 04d */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[12]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 04e */ local_r[15] = v->dm[0xe18];
    /* 04f */ local_r[2] = rounded(fp(local_r[0]) - fp(local_r[2]));
    /* 050 */ local_r[15] = rounded(fp(local_r[15]) * fp(local_r[7]));
    /* 051 */ {
        U *p = &v->stack[253];
        *p = local_r[15];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[2]));
    }
    /* 052 */ v->dm[0xdf2] = local_r[2];
    /* 053 */ local_r[2] = v->dm[0xe0f];
    /* 054 */ local_r[15] = v->dm[0xe0e];
    /* 055 */ local_r[11] = rounded(fp(local_r[2]) * fp(local_r[4]));
    /* 056 */ local_r[2] = v->dm[0xe16];
    /* 057 */ local_r[14] = rounded(fp(local_r[15]) * fp(local_r[7]));
    /* 058 */ {
        U sum = rounded(fp(local_r[11]) + fp(local_r[14]));
        local_r[10] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 059 */ local_r[15] = v->dm[0xe14];
    /* 05a */ v->dm[0xe0e] = local_r[2];
    /* 05b */ local_r[2] = v->dm[0xe15];
    /* 05c */ local_r[15] = rounded(fp(local_r[15]) * fp(local_r[7]));
    /* 05d */ {
        U sum = rounded(fp(local_r[10]) + fp(local_r[15]));
        local_r[11] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 05e */ v->dm[0xe14] = local_r[2];
    /* 05f */ local_r[2] = v->dm[0xe3d];
    /* 060 */ local_r[1] = rounded(fp(local_r[6]) + fp(local_r[1]));
    /* 061 */ {
        U *p = &v->stack[252];
        local_r[10] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = *p;
    }
    /* 062 */ v->dm[0xdf1] = local_r[1];
    /* 063 */ v->dm[0xe5a] = local_r[1];
    /* 064 */ local_r[1] = v->dm[0xe1a];
    /* 065 */ local_r[0] = v->dm[0xe19];
    /* 066 */ {
        U *p = &v->stack[251];
        local_r[15] = rounded(fp(local_r[11]) + fp(local_r[2]));
        local_r[2] = *p;
    }
    /* 067 */ local_r[11] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 068 */ {
        U *p = &v->stack[253];
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[0] = *p;
    }
    /* 069 */ v->dm[0xddc] = local_r[12];
    /* 06a */ {
        U *p = &v->stack[254];
        local_r[2] = rounded(fp(local_r[10]) + fp(local_r[2]));
        local_r[12] = *p;
    }
    /* 06b */ local_r[0] = rounded(fp(local_r[11]) + fp(local_r[0]));
    /* 06c */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 06d */ local_r[12] = flags(v, local_r[5]);
    /* 06e */ v->dm[0xdf0] = local_r[13];
    /* 06f */ v->dm[0xe5b] = local_r[13];
    /* 070 */ v->dm[0xe13] = local_r[15];
    /* 071 */ v->dm[0xe3c] = local_r[2];
    /* 072 */ take = v->z;
    v->dm[0xe18] = local_r[0];
    v->dm[0xe17] = local_r[1];
    if (take)
        goto L4d4;
    /* 075 */ {
        U *p = &v->stack[250];
        local_r[12] = local_r[5] - 1;
        local_r[2] = *p;
    }
    /* 076 */ {
        U value = r[39];
        local_r[2] = local_r[2] + 1;
        local_r[0] = value;
    }
    /* 077 */ local_r[2] = local_r[2] - local_r[8];
    /* 078 */ {
        U value = local_r[2];
        r[36] = value;
    }
    /* 079 */ local_r[1] = 0x2u;
    /* 07a */ {
        U *p = &v->stack[250];
        local_r[2] = *p;
    }
    /* 07b */ r[21] += r[36];
    local_r[2] = local_r[2] + local_r[1];
    /* 07c */ local_r[2] = local_r[2] - local_r[8];
    /* 07d */ {
        U value = local_r[2];
        local_r[2] = local_r[1] - local_r[2];
        r[35] = value;
    }
    /* 07e */ {
        U value = local_r[2];
        local_r[2] = shift_word(local_r[12], (int32_t)local_r[0]);
        r[34] = value;
    }
    /* 07f */ local_r[2] = flags(v, local_r[2] + 1);
    /* 080 */ local_r[10] = 0x3f800000u;
    /* 081 */ local_r[6] = 0x3f000000u;
    /* 082 */ local_r[7] = 0x3fc00000u;
    /* 083 */ local_r[5] = 0x40000000u;
    /* 084 */ {
        U *p = &v->stack[254];
        *p = local_r[2];
    }
L85:;
    /* 085 */ local_r[2] = v->dm[0xc6a];
    /* 086 */ local_r[12] = v->dm[0xdff];
    /* 087 */ local_r[1] = v->dm[0xe46];
    /* 088 */ local_r[0] = v->dm[0xe45];
    /* 089 */ local_r[4] = 0x40c90fdbu;
    /* 08a */ {
        U addr = r[21] + (r[39]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 08b */ local_r[8] = rounded(fp(local_r[2]) * fp(local_r[8]));
    /* 08c */ local_r[8] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 08d */ v->dm[0xdd2] = local_r[8];
    /* 08e */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[34];
        local_r[0] = flags(v, rounded(fp(local_r[1]) + fp(local_r[0])));
        local_r[1] = *p;
    }
    /* 08f */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 090 */ v->z = fp(local_r[4]) == fp(local_r[0]);
    v->lt = fp(local_r[4]) < fp(local_r[0]);
    /* 091 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 092 */ take = !v->lt;
    v->dm[0xdd3] = local_r[2];
    v->dm[0xe46] = local_r[0];
    if (take)
        goto L9a;
    /* 095 */ local_r[2] = v->dm[0xe46];
    /* 096 */ local_r[1] = 0x40c90fdbu;
    /* 097 */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    v->dm[0xe46] = local_r[2];
    goto L9b;
L9a:;
/* 09a */
L9b:;
    /* 09b */ local_r[8] = v->dm[0xe46];
    /* 09c */ local_r[0] = 0x3e22f983u;
    /* 09d */ local_r[1] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 09e */ local_r[2] = flags(v, (local_r[1] & 0x807fffffu) | 0x3f800000u);
    /* 09f */ local_r[2] = rounded(fp(local_r[1]) * fp(local_r[4]));
    /* 0a0 */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[8])));
    }
    /* 0a1 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0a2 */ if (0) {
        local_r[1] = rounded(fp(local_r[1]) - fp(local_r[2]));
    }
    /* 0a3 */ local_r[2] = rounded(fp(local_r[9]) - fp(local_r[1]));
    /* 0a4 */ local_r[2] = local_r[2] & 0x7fffffffu;
    /* 0a5 */ local_r[15] = 0x40490fdbu;
    /* 0a6 */ local_r[1] = 0x3f800000u;
    /* 0a7 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
        local_r[2] = rounded(fp(local_r[2]) * fp(local_r[5]));
        local_r[8] = sum;
    }
    /* 0a8 */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    /* 0a9 */ v->z = fp(local_r[4]) == fp(local_r[8]);
    v->lt = fp(local_r[4]) < fp(local_r[8]);
    /* 0aa */ take = !v->lt;
    v->dm[0xe47] = local_r[8];
    v->dm[0xe43] = local_r[2];
    if (take)
        goto Lb2;
    /* 0ad */ local_r[2] = v->dm[0xe47];
    /* 0ae */ local_r[8] = 0x40c90fdbu;
    /* 0af */ local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[8])));
    v->dm[0xe47] = local_r[2];
    goto Lb3;
Lb2:;
/* 0b2 */
Lb3:;
    /* 0b3 */ local_r[15] = v->dm[0xe47];
    /* 0b4 */ local_r[8] = rounded(fp(local_r[15]) * fp(local_r[0]));
    /* 0b5 */ local_r[2] = rounded(fp(local_r[8]) * fp(local_r[4]));
    /* 0b6 */ local_r[4] = flags(v, (local_r[8] & 0x807fffffu) | 0x3f800000u);
    /* 0b7 */ if (0) {
        local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[15])));
    }
    /* 0b8 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0b9 */ if (0) {
        local_r[8] = rounded(fp(local_r[8]) - fp(local_r[2]));
    }
    /* 0ba */ local_r[2] = rounded(fp(local_r[9]) - fp(local_r[8]));
    /* 0bb */ local_r[2] = local_r[2] & 0x7fffffffu;
    /* 0bc */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[5]));
    /* 0bd */ local_r[0] = v->dm[0xe01];
    /* 0be */ local_r[0] = flags(v, local_r[0] - 1);
    /* 0bf */ take = !v->z;
    local_r[2] = flags(v, rounded(fp(local_r[2]) - fp(local_r[1])));
    v->dm[0xe44] = local_r[2];
    if (take)
        goto Lc6;
    /* 0c2 */ r[20] = 0x0u;
    /* 0c3 */ v->dm[0xdfe] = r[20];
    goto Lc7;
Lc6:;
/* 0c6 */
Lc7:;
    /* 0c7 */ local_r[2] = v->dm[0xe00];
    /* 0c8 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[12]));
    /* 0c9 */ local_r[2] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 0ca */ local_r[12] = v->dm[0xdfe];
    /* 0cb */ local_r[2] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 0cc */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[0])));
    /* 0cd */ local_r[12] = 0x38d1b717u;
    /* 0ce */ v->z = fp(local_r[2]) == fp(local_r[12]);
    v->lt = fp(local_r[2]) < fp(local_r[12]);
    /* 0cf */ v->dm[0xdff] = local_r[2];
    /* 0d0 */ take = v->lt;
    if (take)
        goto L4f2;
    /* 0d1 */ local_r[2] = v->dm[0xe02];
    /* 0d2 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 0d3 */ take = !v->z;
    if (take)
        goto Ld8;
    /* 0d4 */ local_r[2] = v->dm[0xe03];
    /* 0d5 */ local_r[2] = flags(v, local_r[2] + 1);
    v->dm[0xe03] = local_r[2];
    goto Ld9;
Ld8:;
/* 0d8 */
Ld9:;
    /* 0d9 */ local_r[2] = v->dm[0xde4];
    /* 0da */ local_r[2] = flags(v, fix_signed(truncf(fp(local_r[2]))));
    /* 0db */ local_r[0] = v->dm[0xe03];
    /* 0dc */ v->z = (int32_t)local_r[2] == (int32_t)local_r[0];
    v->lt = (int32_t)local_r[2] < (int32_t)local_r[0];
    /* 0dd */ take = !v->lt;
    if (take)
        goto Le5;
    /* 0de */ v->dm[0xe02] = r[37];
    /* 0df */ v->dm[0xe03] = r[37];
    /* 0e0 */ r[20] = 0x3f800000u;
    /* 0e1 */ v->dm[0xdfe] = r[20];
    /* 0e2 */ r[20] = 0x3f7fbe77u;
    v->dm[0xe00] = r[20];
    goto Le6;
Le5:;
/* 0e5 */
Le6:;
    /* 0e6 */ local_r[2] = v->dm[0xe06];
    /* 0e7 */ local_r[0] = v->dm[0xe05];
    /* 0e8 */ local_r[0] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 0e9 */ local_r[2] = rounded(fp(local_r[10]) - fp(local_r[2]));
    /* 0ea */ local_r[8] = v->dm[0xe04];
    /* 0eb */ local_r[2] = rounded(fp(local_r[8]) * fp(local_r[2]));
    /* 0ec */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[0])));
    /* 0ed */ v->z = fp(local_r[2]) == fp(local_r[12]);
    v->lt = fp(local_r[2]) < fp(local_r[12]);
    /* 0ee */ v->dm[0xe05] = local_r[2];
    /* 0ef */ take = v->lt;
    if (take)
        goto L4e9;
/* 0f0 */
Lf1:;
    /* 0f1 */ local_r[12] = v->dm[0xdd2];
    /* 0f2 */ local_r[8] = v->dm[0xdd3];
    /* 0f3 */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[8]));
    /* 0f4 */ local_r[8] = v->dm[0xc6a];
    /* 0f5 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[6]));
    /* 0f6 */ local_r[2] = v->dm[0xe3c];
    /* 0f7 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[8]));
    /* 0f8 */ local_r[0] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 0f9 */ local_r[8] = v->dm[0xe3e];
    /* 0fa */ local_r[0] = rounded(fp(local_r[12]) * fp(local_r[0]));
    /* 0fb */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[8]));
    /* 0fc */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 0fd */ r[20] = v->dm[0xdf5];
    /* 0fe */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[2]));
    /* 0ff */ local_r[4] = v->dm[0xdff];
    /* 100 */ v->dm[0xe3e] = local_r[2];
    /* 101 */ {
        U value = r[20];
        local_r[4] = rounded(fp(local_r[12]) * fp(local_r[4]));
        local_r[2] = value;
    }
    /* 102 */ local_r[0] = v->dm[0xe05];
    /* 103 */ local_r[2] = flags(v, local_r[2] + 1);
    /* 104 */ local_r[8] = 0x4f516au;
    /* 105 */ v->dm[0xdea] = local_r[12];
    /* 106 */ v->dm[0xdd7] = local_r[12];
    /* 107 */ v->dm[0xe4e] = local_r[12];
    /* 108 */ local_r[0] = rounded(fp(local_r[4]) * fp(local_r[0]));
    /* 109 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = local_r[0];
        v->z = local_r[2] == local_r[8];
        v->lt = local_r[2] < local_r[8];
    }
    /* 10a */ v->dm[0xdf5] = local_r[2];
    /* 10b */ take = v->lt;
    if (take)
        goto L110;
    /* 10c */ r[20] = 0x4e18eau;
    /* 10d */ v->dm[0xdf5] = r[20];
    goto L111;
L110:;
/* 110 */
L111:;
    /* 111 */ local_r[2] = v->dm[0xdf6];
    /* 112 */ local_r[0] = v->dm[0xdf5];
    /* 113 */ local_r[0] = flags(v, local_r[0] - local_r[2]);
    /* 114 */ local_r[12] = 0x4e18eau;
    /* 115 */ v->z = local_r[0] == local_r[12];
    v->lt = local_r[0] < local_r[12];
    /* 116 */ take = !v->lt;
    v->dm[0xdde] = local_r[0];
    v->dm[0xdda] = local_r[2];
    if (take)
        goto L11d;
    /* 119 */ r[20] = v->dm[0xdde];
    /* 11a */ r[20] += 0x13880u;
    v->dm[0xdde] = r[20];
    goto L11e;
L11d:;
/* 11d */
L11e:;
    /* 11e */ local_r[4] = v->dm[0xdee];
    /* 11f */ local_r[15] = v->dm[0xe05];
    /* 120 */ local_r[2] = v->dm[0xe10];
    /* 121 */ local_r[0] = v->dm[0xdef];
    /* 122 */ local_r[12] = 0x40000u;
    /* 123 */ local_r[14] = local_r[0] + local_r[12];
    /* 124 */ local_r[8] = flags(v, local_r[4] + 1);
    /* 125 */ r[20] = v->dm[0xdde];
    /* 126 */ local_r[0] = v->dm[0xdff];
    /* 127 */ local_r[12] = v->dm[0xe13];
    /* 128 */ local_r[13] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 129 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[2] = *p;
    }
    /* 12a */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 12b */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[15]));
    /* 12c */ v->dm[0xddb] = local_r[4];
    /* 12d */ local_r[0] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 12e */ local_r[0] = flags(v, rounded(fp(local_r[0]) + fp(local_r[13])));
    /* 12f */ v->z = local_r[8] == local_r[14];
    v->lt = local_r[8] < local_r[14];
    /* 130 */ v->dm[0xe4d] = local_r[2];
    /* 131 */ v->dm[0xdee] = local_r[8];
    /* 132 */ take = v->lt;
    v->dm[0xdea] = local_r[0];
    v->dm[0xe10] = local_r[0];
    if (take)
        goto L139;
    /* 135 */ r[20] = v->dm[0xdef];
    /* 136 */ v->dm[0xdee] = r[20];
    goto L13a;
L139:;
/* 139 */
L13a:;
    /* 13a */ local_r[2] = v->dm[0xddb];
    /* 13b */ local_r[0] = v->dm[0xdef];
    /* 13c */ local_r[2] = flags(v, local_r[2] - local_r[0]);
    /* 13d */ v->dm[0xdfc] = local_r[2];
    /* 13e */ r[20] = 0xe0e50u;
    /* 13f */ r[19] = 0xe0e08u;
    /* 140 */ r[18] = 0xe0e30u;
    /* 141 */ count_141 = 4;
L142:;
    /* 142 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        local_r[2] = *p;
    }
    /* 143 */ local_r[2] = rounded((float)(int32_t)local_r[2]);
    /* 144 */ local_r[0] = v->dm[0xdfc];
    /* 145 */ local_r[0] = rounded((float)(int32_t)local_r[0]);
    /* 146 */ local_r[12] = v->dm[0xe40];
    /* 147 */ local_r[2] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 148 */ local_r[2] = rounded(fp(local_r[0]) - fp(local_r[2]));
    /* 149 */ local_r[2] = fix_signed(truncf(fp(local_r[2])));
    /* 14a */ local_r[2] = flags(v, local_r[2]);
    /* 14b */ v->dm[0xdfb] = local_r[2];
    /* 14c */ take = !v->lt;
    if (take)
        goto L151;
    /* 14d */ r[17] = v->dm[0xdfb];
    /* 14e */ r[17] += 0x40000u;
    v->dm[0xdfb] = r[17];
    goto L152;
L151:;
/* 151 */
L152:;
    /* 152 */ r[17] = v->dm[0xdef];
    /* 153 */ r[36] = v->dm[0xdfb];
    /* 154 */ local_r[2] = v->dm[0xdea];
    /* 155 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        local_r[0] = *p;
    }
    /* 156 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = rounded(fp(local_r[2]) * fp(local_r[0]));
        local_r[12] = *p;
    }
    /* 157 */ r[36] = v->dm[0xdfc];
    /* 158 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 159 */ local_r[0] = rounded(fp(local_r[12]) * fp(local_r[0]));
    /* 15a */ v->dm[0xde8] = local_r[12];
    /* 15b */ local_r[2] = flags(v, rounded(fp(local_r[2]) + fp(local_r[0])));
    /* 15c */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 15d */ r[28] = v->dm[0xde8];
    /* 15e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[28];
        r[20] += r[38];
    }
    /* 15f */ r[36] = v->dm[0xdfb];
    /* 160 */ v->dm[0xdfc] = r[36];
    /* 161 */ v->dm[0xdea] = r[28];
    if (--count_141)
        goto L142;
    /* 162 */ local_r[0] = v->dm[0xe34];
    /* 163 */ local_r[4] = rounded((float)(int32_t)local_r[0]);
    /* 164 */ local_r[0] = v->dm[0xdfc];
    /* 165 */ local_r[2] = v->dm[0xe43];
    /* 166 */ local_r[8] = rounded((float)(int32_t)local_r[0]);
    /* 167 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[1]));
    /* 168 */ local_r[0] = v->dm[0xe17];
    /* 169 */ local_r[11] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 16a */ local_r[2] = fix_signed(truncf(fp(local_r[11])));
    /* 16b */ local_r[14] = rounded((float)(int32_t)local_r[2]);
    /* 16c */ v->dm[0xde6] = local_r[2];
    /* 16d */ local_r[2] = v->dm[0xe40];
    /* 16e */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[14]));
        local_r[15] = rounded(fp(local_r[2]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 16f */ local_r[0] = rounded(fp(local_r[10]) - fp(local_r[2]));
    /* 170 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[4] = rounded(fp(local_r[0]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 171 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[14]));
        local_r[15] = rounded(fp(local_r[0]) * fp(local_r[7]));
        local_r[8] = sum;
    }
    /* 172 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[15]));
        local_r[2] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[4] = sum;
    }
    /* 173 */ local_r[14] = fix_signed(truncf(fp(local_r[8])));
    /* 174 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[4]));
    /* 175 */ local_r[8] = rounded(fp(local_r[0]) * fp(local_r[0]));
    /* 176 */ local_r[15] = rounded(fp(local_r[0]) * fp(local_r[5]));
    /* 177 */ v->dm[0xdd6] = local_r[2];
    /* 178 */ local_r[2] = rounded(fp(local_r[15]) - fp(local_r[8]));
    /* 179 */ v->dm[0xdd5] = local_r[2];
    /* 17a */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[0]));
    /* 17b */ v->dm[0xde7] = local_r[0];
    /* 17c */ local_r[8] = v->dm[0xe0e];
    /* 17d */ local_r[0] = v->dm[0xde3];
    /* 17e */ local_r[12] = v->dm[0xdea];
    /* 17f */ local_r[0] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 180 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[6]));
    /* 181 */ local_r[0] = rounded(fp(local_r[12]) + fp(local_r[0]));
    /* 182 */ v->dm[0xdd4] = local_r[2];
    /* 183 */ local_r[2] = v->dm[0xdff];
    /* 184 */ v->dm[0xddf] = local_r[12];
    /* 185 */ local_r[12] = flags(v, local_r[14]);
    /* 186 */ r[20] = 0x0u;
    /* 187 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 188 */ v->dm[0xde5] = local_r[11];
    /* 189 */ v->dm[0xdfb] = local_r[14];
    /* 18a */ v->dm[0xdd8] = r[20];
    /* 18b */ take = !v->lt;
    v->dm[0xdd9] = r[20];
    v->dm[0xde0] = local_r[2];
    if (take)
        goto L192;
    /* 18e */ r[20] = v->dm[0xdfb];
    /* 18f */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L193;
L192:;
/* 192 */
L193:;
    /* 193 */ local_r[2] = 0x40000u;
    /* 194 */ r[36] = v->dm[0xdfb];
    /* 195 */ r[19] = v->dm[0xdef];
    /* 196 */ {
        U value = r[36];
        local_r[0] = value;
    }
    /* 197 */ local_r[0] = flags(v, local_r[0] + 1);
    /* 198 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)local_r[0] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[0] < (int32_t)local_r[2];
        local_r[12] = *p;
    }
    /* 199 */ local_r[8] = v->dm[0xdd4];
    /* 19a */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[8]));
    /* 19b */ take = v->lt;
    v->dm[0xde8] = local_r[12];
    v->dm[0xdfb] = local_r[0];
    if (take)
        goto L1a2;
    /* 19e */ r[20] = v->dm[0xdfb];
    /* 19f */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L1a3;
L1a2:;
/* 1a2 */
L1a3:;
    /* 1a3 */ r[36] = v->dm[0xdfb];
    /* 1a4 */ local_r[0] = v->dm[0xdd5];
    /* 1a5 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 1a6 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[0]));
        local_r[0] = value;
    }
    /* 1a7 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 1a8 */ local_r[0] = flags(v, local_r[0] + 1);
    /* 1a9 */ v->z = (int32_t)local_r[0] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[0] < (int32_t)local_r[2];
    /* 1aa */ take = v->lt;
    v->dm[0xde8] = local_r[12];
    v->dm[0xdfb] = local_r[0];
    if (take)
        goto L1b1;
    /* 1ad */ r[20] = v->dm[0xdfb];
    /* 1ae */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L1b2;
L1b1:;
/* 1b1 */
L1b2:;
    /* 1b2 */ local_r[15] = v->dm[0xe0c];
    /* 1b3 */ local_r[0] = v->dm[0xde8];
    /* 1b4 */ local_r[13] = 0x40000000u;
    /* 1b5 */ r[36] = v->dm[0xdfb];
    /* 1b6 */ local_r[12] = v->dm[0xdd6];
    /* 1b7 */ local_r[4] = v->dm[0xde0];
    /* 1b8 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 1b9 */ local_r[12] = rounded(fp(local_r[8]) * fp(local_r[12]));
    /* 1ba */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[12]));
    /* 1bb */ local_r[12] = rounded(fp(local_r[4]) * fp(local_r[15]));
    /* 1bc */ r[36] = v->dm[0xdfc];
    /* 1bd */ local_r[0] = rounded(fp(local_r[12]) + fp(local_r[0]));
    /* 1be */ local_r[12] = rounded(fp(local_r[15]) * fp(local_r[0]));
    /* 1bf */ v->dm[0xde8] = local_r[0];
    /* 1c0 */ local_r[0] = flags(v, rounded(fp(local_r[4]) - fp(local_r[12])));
    /* 1c1 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = local_r[0];
    }
    /* 1c2 */ local_r[0] = v->dm[0xe34];
    /* 1c3 */ local_r[0] = rounded((float)(int32_t)local_r[0]);
    /* 1c4 */ local_r[12] = v->dm[0xdfc];
    /* 1c5 */ local_r[12] = rounded((float)(int32_t)local_r[12]);
    /* 1c6 */ local_r[8] = v->dm[0xe40];
    /* 1c7 */ local_r[0] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 1c8 */ local_r[0] = rounded(fp(local_r[12]) - fp(local_r[0]));
    /* 1c9 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[13]));
    /* 1ca */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 1cb */ v->dm[0xdfc] = local_r[0];
    /* 1cc */ local_r[0] = flags(v, local_r[0]);
    /* 1cd */ take = !v->lt;
    r[20] = v->dm[0xde8];
    v->dm[0xdea] = r[20];
    if (take)
        goto L1d4;
    /* 1d0 */ r[20] = v->dm[0xdfc];
    /* 1d1 */ r[20] += 0x40000u;
    v->dm[0xdfc] = r[20];
    goto L1d5;
L1d4:;
/* 1d4 */
L1d5:;
    /* 1d5 */ r[20] = v->dm[0xdef];
    /* 1d6 */ r[36] = v->dm[0xdfc];
    /* 1d7 */ r[28] = v->dm[0xdea];
    /* 1d8 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 1d9 */ local_r[0] = v->dm[0xe21];
    /* 1da */ local_r[0] = rounded((float)(int32_t)local_r[0]);
    /* 1db */ local_r[12] = v->dm[0xdfc];
    /* 1dc */ local_r[12] = rounded((float)(int32_t)local_r[12]);
    /* 1dd */ local_r[3] = v->dm[0xe40];
    /* 1de */ local_r[0] = rounded(fp(local_r[3]) * fp(local_r[0]));
    /* 1df */ local_r[0] = rounded(fp(local_r[12]) - fp(local_r[0]));
    /* 1e0 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 1e1 */ local_r[0] = flags(v, local_r[0]);
    /* 1e2 */ v->dm[0xdfb] = local_r[0];
    /* 1e3 */ take = !v->lt;
    if (take)
        goto L1e8;
    /* 1e4 */ r[20] = v->dm[0xdfb];
    /* 1e5 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L1e9;
L1e8:;
/* 1e8 */
L1e9:;
    /* 1e9 */ local_r[0] = v->dm[0xdd8];
    /* 1ea */ r[36] = v->dm[0xdfb];
    /* 1eb */ r[19] = v->dm[0xdef];
    /* 1ec */ local_r[8] = v->dm[0xe25];
    /* 1ed */ local_r[8] = flags(v, rounded((float)(int32_t)local_r[8]));
    /* 1ee */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[8]));
        local_r[4] = *p;
    }
    /* 1ef */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[4]));
    /* 1f0 */ v->dm[0xdd8] = local_r[0];
    /* 1f1 */ local_r[0] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 1f2 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 1f3 */ local_r[0] = flags(v, local_r[0]);
    /* 1f4 */ v->dm[0xdfb] = local_r[0];
    /* 1f5 */ take = !v->lt;
    if (take)
        goto L1fa;
    /* 1f6 */ r[20] = v->dm[0xdfb];
    /* 1f7 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L1fb;
L1fa:;
/* 1fa */
L1fb:;
    /* 1fb */ local_r[0] = v->dm[0xdd9];
    /* 1fc */ r[36] = v->dm[0xdfb];
    /* 1fd */ local_r[8] = v->dm[0xe26];
    /* 1fe */ local_r[8] = flags(v, rounded((float)(int32_t)local_r[8]));
    /* 1ff */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[8]));
        local_r[4] = *p;
    }
    /* 200 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[4]));
    /* 201 */ v->dm[0xdd9] = local_r[0];
    /* 202 */ local_r[0] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 203 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 204 */ local_r[0] = flags(v, local_r[0]);
    /* 205 */ v->dm[0xdfb] = local_r[0];
    /* 206 */ take = !v->lt;
    if (take)
        goto L20b;
    /* 207 */ r[20] = v->dm[0xdfb];
    /* 208 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L20c;
L20b:;
/* 20b */
L20c:;
    /* 20c */ local_r[0] = v->dm[0xdd9];
    /* 20d */ r[36] = v->dm[0xdfb];
    /* 20e */ local_r[8] = v->dm[0xe27];
    /* 20f */ local_r[8] = flags(v, rounded((float)(int32_t)local_r[8]));
    /* 210 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[8]));
        local_r[4] = *p;
    }
    /* 211 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[4]));
    /* 212 */ v->dm[0xdd9] = local_r[0];
    /* 213 */ local_r[0] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 214 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 215 */ local_r[0] = flags(v, local_r[0]);
    /* 216 */ v->dm[0xdfb] = local_r[0];
    /* 217 */ take = !v->lt;
    if (take)
        goto L21c;
    /* 218 */ r[20] = v->dm[0xdfb];
    /* 219 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L21d;
L21c:;
/* 21c */
L21d:;
    /* 21d */ local_r[0] = v->dm[0xdd9];
    /* 21e */ r[36] = v->dm[0xdfb];
    /* 21f */ local_r[8] = v->dm[0xe36];
    /* 220 */ local_r[8] = flags(v, rounded((float)(int32_t)local_r[8]));
    /* 221 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[8]));
        local_r[4] = *p;
    }
    /* 222 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 223 */ local_r[0] = rounded(fp(local_r[0]) + fp(local_r[4]));
    /* 224 */ v->dm[0xdd9] = local_r[0];
    /* 225 */ local_r[0] = fix_signed(truncf(fp(local_r[12])));
    /* 226 */ local_r[0] = flags(v, local_r[0]);
    /* 227 */ v->dm[0xdfb] = local_r[0];
    /* 228 */ take = !v->lt;
    if (take)
        goto L22d;
    /* 229 */ r[20] = v->dm[0xdfb];
    /* 22a */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L22e;
L22d:;
/* 22d */
L22e:;
    /* 22e */ r[36] = v->dm[0xdfb];
    /* 22f */ local_r[0] = v->dm[0xe11];
    /* 230 */ local_r[12] = v->dm[0xe14];
    /* 231 */ local_r[8] = v->dm[0xe22];
    /* 232 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[14] = rounded(fp(local_r[12]) * fp(local_r[0]));
        local_r[0] = *p;
    }
    /* 233 */ local_r[15] = v->dm[0xddf];
    /* 234 */ {
        U value = r[36];
        local_r[4] = rounded((float)(int32_t)local_r[8]);
        local_r[8] = value;
    }
    /* 235 */ local_r[15] = rounded(fp(local_r[15]) + fp(local_r[0]));
    /* 236 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[0] = sum;
    }
    /* 237 */ local_r[8] = rounded((float)(int32_t)local_r[8]);
    /* 238 */ local_r[12] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 239 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[15]));
    /* 23a */ local_r[0] = rounded(fp(local_r[14]) + fp(local_r[0]));
    /* 23b */ local_r[12] = fix_signed(truncf(fp(local_r[12])));
    /* 23c */ local_r[11] = v->dm[0xe0e];
    /* 23d */ local_r[12] = flags(v, local_r[12]);
    /* 23e */ local_r[4] = rounded(fp(local_r[0]) * fp(local_r[11]));
    /* 23f */ v->dm[0xdfc] = r[36];
    /* 240 */ v->dm[0xe11] = local_r[0];
    /* 241 */ take = !v->lt;
    v->dm[0xdfb] = local_r[12];
    v->dm[0xdea] = local_r[4];
    if (take)
        goto L248;
    /* 244 */ r[20] = v->dm[0xdfb];
    /* 245 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L249;
L248:;
/* 248 */
L249:;
    /* 249 */ local_r[0] = v->dm[0xdd8];
    /* 24a */ r[33] = v->dm[0xdfb];
    /* 24b */ local_r[12] = v->dm[0xe23];
    /* 24c */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 24d */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[3]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 24e */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[4]));
    /* 24f */ v->dm[0xdd8] = local_r[0];
    /* 250 */ local_r[0] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 251 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 252 */ local_r[0] = flags(v, local_r[0]);
    /* 253 */ v->dm[0xdfb] = local_r[0];
    /* 254 */ take = !v->lt;
    if (take)
        goto L259;
    /* 255 */ r[20] = v->dm[0xdfb];
    /* 256 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L25a;
L259:;
/* 259 */
L25a:;
    /* 25a */ local_r[0] = v->dm[0xdd8];
    /* 25b */ r[33] = v->dm[0xdfb];
    /* 25c */ local_r[12] = v->dm[0xe28];
    /* 25d */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 25e */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[3]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 25f */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[4]));
    /* 260 */ v->dm[0xdd8] = local_r[0];
    /* 261 */ local_r[0] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 262 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 263 */ local_r[0] = flags(v, local_r[0]);
    /* 264 */ v->dm[0xdfb] = local_r[0];
    /* 265 */ take = !v->lt;
    if (take)
        goto L26a;
    /* 266 */ r[20] = v->dm[0xdfb];
    /* 267 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L26b;
L26a:;
/* 26a */
L26b:;
    /* 26b */ local_r[0] = v->dm[0xe43];
    /* 26c */ local_r[0] = rounded(fp(local_r[10]) - fp(local_r[0]));
    /* 26d */ local_r[12] = v->dm[0xe17];
    /* 26e */ local_r[0] = rounded(fp(local_r[12]) * fp(local_r[0]));
    /* 26f */ local_r[14] = fix_signed(truncf(fp(local_r[0])));
    /* 270 */ local_r[15] = rounded((float)(int32_t)local_r[14]);
    /* 271 */ local_r[4] = v->dm[0xe35];
    /* 272 */ local_r[11] = v->dm[0xdd9];
    /* 273 */ r[33] = v->dm[0xdfb];
    /* 274 */ local_r[12] = rounded(fp(local_r[0]) - fp(local_r[15]));
    /* 275 */ local_r[4] = flags(v, rounded((float)(int32_t)local_r[4]));
    /* 276 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[3]) * fp(local_r[4]));
            local_r[3] = sum;
        }
        local_r[4] = *p;
    }
    /* 277 */ local_r[4] = rounded(fp(local_r[11]) - fp(local_r[4]));
    /* 278 */ v->dm[0xde5] = local_r[0];
    /* 279 */ v->dm[0xde6] = local_r[14];
    /* 27a */ v->dm[0xdd9] = local_r[4];
    /* 27b */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[4] = rounded(fp(local_r[3]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 27c */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
        local_r[12] = rounded(fp(local_r[3]) * fp(local_r[7]));
        local_r[0] = sum;
    }
    /* 27d */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 27e */ local_r[4] = fix_signed(truncf(fp(local_r[0])));
    /* 27f */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[3]) * fp(local_r[5]));
        local_r[0] = sum;
    }
    /* 280 */ v->dm[0xde7] = local_r[3];
    /* 281 */ v->dm[0xdfb] = local_r[4];
    /* 282 */ local_r[8] = rounded(fp(local_r[3]) * fp(local_r[3]));
    /* 283 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 284 */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[3]));
    /* 285 */ local_r[4] = flags(v, local_r[4]);
    /* 286 */ v->dm[0xdd6] = local_r[0];
    /* 287 */ v->dm[0xdd5] = local_r[12];
    /* 288 */ take = !v->lt;
    local_r[0] = rounded(fp(local_r[8]) * fp(local_r[6]));
    v->dm[0xdd4] = local_r[0];
    if (take)
        goto L28f;
    /* 28b */ r[20] = v->dm[0xdfb];
    /* 28c */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L290;
L28f:;
/* 28f */
L290:;
    /* 290 */ r[33] = v->dm[0xdfb];
    /* 291 */ {
        U value = r[33];
        local_r[0] = value;
    }
    /* 292 */ local_r[0] = flags(v, local_r[0] + 1);
    /* 293 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)local_r[0] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[0] < (int32_t)local_r[2];
        local_r[12] = *p;
    }
    /* 294 */ local_r[8] = v->dm[0xdd4];
    /* 295 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[8]));
    /* 296 */ take = v->lt;
    v->dm[0xde8] = local_r[12];
    v->dm[0xdfb] = local_r[0];
    if (take)
        goto L29d;
    /* 299 */ r[20] = v->dm[0xdfb];
    /* 29a */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L29e;
L29d:;
/* 29d */
L29e:;
    /* 29e */ r[33] = v->dm[0xdfb];
    /* 29f */ local_r[0] = v->dm[0xdd5];
    /* 2a0 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[8] = *p;
    }
    /* 2a1 */ {
        U value = r[33];
        local_r[8] = rounded(fp(local_r[8]) * fp(local_r[0]));
        local_r[0] = value;
    }
    /* 2a2 */ local_r[12] = rounded(fp(local_r[8]) + fp(local_r[12]));
    /* 2a3 */ local_r[0] = flags(v, local_r[0] + 1);
    /* 2a4 */ v->z = (int32_t)local_r[0] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[0] < (int32_t)local_r[2];
    /* 2a5 */ take = v->lt;
    v->dm[0xde8] = local_r[12];
    v->dm[0xdfb] = local_r[0];
    if (take)
        goto L2ac;
    /* 2a8 */ r[20] = v->dm[0xdfb];
    /* 2a9 */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L2ad;
L2ac:;
/* 2ac */
L2ad:;
    /* 2ad */ local_r[0] = v->dm[0xe0d];
    /* 2ae */ local_r[8] = v->dm[0xde8];
    /* 2af */ r[33] = v->dm[0xdfb];
    /* 2b0 */ local_r[12] = v->dm[0xdd6];
    /* 2b1 */ local_r[4] = v->dm[0xdea];
    /* 2b2 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[15] = *p;
    }
    /* 2b3 */ local_r[12] = rounded(fp(local_r[15]) * fp(local_r[12]));
    /* 2b4 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 2b5 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[8]));
    /* 2b6 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 2b7 */ v->dm[0xde8] = local_r[12];
    /* 2b8 */ local_r[0] = flags(v, rounded(fp(local_r[4]) + fp(local_r[0])));
    /* 2b9 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = local_r[0];
    }
    /* 2ba */ local_r[0] = v->dm[0xe35];
    /* 2bb */ local_r[0] = rounded((float)(int32_t)local_r[0]);
    /* 2bc */ local_r[12] = v->dm[0xdfc];
    /* 2bd */ local_r[12] = rounded((float)(int32_t)local_r[12]);
    /* 2be */ local_r[8] = v->dm[0xe40];
    /* 2bf */ local_r[0] = rounded(fp(local_r[8]) * fp(local_r[0]));
    /* 2c0 */ local_r[0] = rounded(fp(local_r[12]) - fp(local_r[0]));
    /* 2c1 */ local_r[0] = rounded(fp(local_r[0]) - fp(local_r[13]));
    /* 2c2 */ local_r[0] = fix_signed(truncf(fp(local_r[0])));
    /* 2c3 */ v->dm[0xdfc] = local_r[0];
    /* 2c4 */ local_r[0] = flags(v, local_r[0]);
    /* 2c5 */ take = !v->lt;
    r[20] = v->dm[0xde8];
    v->dm[0xdea] = r[20];
    if (take)
        goto L2cc;
    /* 2c8 */ r[20] = v->dm[0xdfc];
    /* 2c9 */ r[20] += 0x40000u;
    v->dm[0xdfc] = r[20];
    goto L2cd;
L2cc:;
/* 2cc */
L2cd:;
    /* 2cd */ r[20] = v->dm[0xdef];
    /* 2ce */ r[36] = v->dm[0xdfc];
    /* 2cf */ r[28] = v->dm[0xdea];
    /* 2d0 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 2d1 */ local_r[0] = v->dm[0xe24];
    /* 2d2 */ local_r[12] = rounded((float)(int32_t)local_r[0]);
    /* 2d3 */ local_r[0] = v->dm[0xdfc];
    /* 2d4 */ local_r[8] = rounded((float)(int32_t)local_r[0]);
    /* 2d5 */ local_r[0] = v->dm[0xe40];
    /* 2d6 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 2d7 */ local_r[12] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 2d8 */ local_r[12] = fix_signed(truncf(fp(local_r[12])));
    /* 2d9 */ local_r[12] = flags(v, local_r[12]);
    /* 2da */ v->dm[0xdfb] = local_r[12];
    /* 2db */ take = !v->lt;
    if (take)
        goto L2e0;
    /* 2dc */ r[20] = v->dm[0xdfb];
    /* 2dd */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L2e1;
L2e0:;
/* 2e0 */
L2e1:;
    /* 2e1 */ local_r[12] = v->dm[0xdd8];
    /* 2e2 */ r[36] = v->dm[0xdfb];
    /* 2e3 */ r[19] = v->dm[0xdef];
    /* 2e4 */ local_r[4] = v->dm[0xe29];
    /* 2e5 */ local_r[4] = flags(v, rounded((float)(int32_t)local_r[4]));
    /* 2e6 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[4] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[15] = *p;
    }
    /* 2e7 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[15]));
    /* 2e8 */ v->dm[0xdd8] = local_r[12];
    /* 2e9 */ local_r[12] = rounded(fp(local_r[8]) - fp(local_r[4]));
    /* 2ea */ local_r[12] = fix_signed(truncf(fp(local_r[12])));
    /* 2eb */ local_r[12] = flags(v, local_r[12]);
    /* 2ec */ v->dm[0xdfb] = local_r[12];
    /* 2ed */ take = !v->lt;
    if (take)
        goto L2f2;
    /* 2ee */ r[20] = v->dm[0xdfb];
    /* 2ef */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L2f3;
L2f2:;
/* 2f2 */
L2f3:;
    /* 2f3 */ local_r[12] = v->dm[0xdd9];
    /* 2f4 */ r[36] = v->dm[0xdfb];
    /* 2f5 */ local_r[4] = v->dm[0xe2a];
    /* 2f6 */ local_r[4] = flags(v, rounded((float)(int32_t)local_r[4]));
    /* 2f7 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[4] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[15] = *p;
    }
    /* 2f8 */ local_r[12] = rounded(fp(local_r[12]) + fp(local_r[15]));
    /* 2f9 */ v->dm[0xdd9] = local_r[12];
    /* 2fa */ local_r[12] = rounded(fp(local_r[8]) - fp(local_r[4]));
    /* 2fb */ local_r[12] = fix_signed(truncf(fp(local_r[12])));
    /* 2fc */ local_r[12] = flags(v, local_r[12]);
    /* 2fd */ v->dm[0xdfb] = local_r[12];
    /* 2fe */ take = !v->lt;
    if (take)
        goto L303;
    /* 2ff */ r[20] = v->dm[0xdfb];
    /* 300 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L304;
L303:;
/* 303 */
L304:;
    /* 304 */ local_r[4] = v->dm[0xdd9];
    /* 305 */ r[36] = v->dm[0xdfb];
    /* 306 */ local_r[12] = v->dm[0xe37];
    /* 307 */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 308 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
        local_r[3] = *p;
    }
    /* 309 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[3]) * fp(local_r[6]));
        local_r[12] = sum;
    }
    /* 30a */ local_r[8] = rounded(fp(local_r[4]) - fp(local_r[8]));
    /* 30b */ local_r[12] = fix_signed(truncf(fp(local_r[12])));
    /* 30c */ local_r[12] = flags(v, local_r[12]);
    /* 30d */ take = !v->lt;
    v->dm[0xdd9] = local_r[8];
    v->dm[0xdfb] = local_r[12];
    if (take)
        goto L314;
    /* 310 */ r[20] = v->dm[0xdfb];
    /* 311 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L315;
L314:;
/* 314 */
L315:;
    /* 315 */ local_r[12] = v->dm[0xe44];
    /* 316 */ r[36] = v->dm[0xdfb];
    /* 317 */ local_r[1] = rounded(fp(local_r[12]) + fp(local_r[1]));
    /* 318 */ local_r[12] = v->dm[0xe18];
    /* 319 */ {
        U value = r[36];
        local_r[8] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 31a */ local_r[4] = v->dm[0xe38];
    /* 31b */ local_r[15] = flags(v, fix_signed(truncf(fp(local_r[8]))));
    /* 31c */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[11] = rounded((float)(int32_t)local_r[1]);
        local_r[1] = *p;
    }
    /* 31d */ local_r[4] = rounded((float)(int32_t)local_r[4]);
    /* 31e */ local_r[12] = rounded((float)(int32_t)local_r[15]);
    /* 31f */ v->dm[0xde6] = local_r[15];
    /* 320 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[15] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[0] = sum;
    }
    /* 321 */ local_r[0] = rounded(fp(local_r[10]) - fp(local_r[0]));
    /* 322 */ v->dm[0xde5] = local_r[8];
    /* 323 */ {
        U sum = rounded(fp(local_r[11]) - fp(local_r[15]));
        local_r[4] = rounded(fp(local_r[0]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 324 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 325 */ local_r[15] = fix_signed(truncf(fp(local_r[12])));
    /* 326 */ local_r[4] = v->dm[0xe0e];
    /* 327 */ local_r[12] = rounded(fp(local_r[0]) * fp(local_r[7]));
    /* 328 */ v->dm[0xdea] = local_r[1];
    /* 329 */ v->dm[0xde2] = local_r[1];
    /* 32a */ local_r[14] = v->dm[0xddf];
    /* 32b */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 32c */ local_r[4] = rounded(fp(local_r[1]) + fp(local_r[14]));
    /* 32d */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[5]));
        local_r[1] = sum;
    }
    /* 32e */ v->dm[0xdd6] = local_r[1];
    /* 32f */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[0]));
    /* 330 */ local_r[12] = rounded(fp(local_r[12]) - fp(local_r[1]));
    /* 331 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[0]));
    /* 332 */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[6]));
    /* 333 */ v->dm[0xdd4] = local_r[1];
    /* 334 */ local_r[1] = flags(v, local_r[15]);
    /* 335 */ local_r[1] = v->dm[0xdff];
    /* 336 */ local_r[1] = rounded(fp(local_r[4]) * fp(local_r[1]));
    /* 337 */ v->dm[0xdfc] = r[36];
    /* 338 */ v->dm[0xde7] = local_r[0];
    /* 339 */ v->dm[0xdfb] = local_r[15];
    /* 33a */ take = !v->lt;
    v->dm[0xdd5] = local_r[12];
    v->dm[0xde1] = local_r[1];
    if (take)
        goto L341;
    /* 33d */ r[20] = v->dm[0xdfb];
    /* 33e */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L342;
L341:;
/* 341 */
L342:;
    /* 342 */ r[33] = v->dm[0xdfb];
    /* 343 */ {
        U value = r[33];
        local_r[1] = value;
    }
    /* 344 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 345 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[0] = *p;
    }
    /* 346 */ local_r[12] = v->dm[0xdd4];
    /* 347 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 348 */ take = v->lt;
    v->dm[0xde8] = local_r[0];
    v->dm[0xdfb] = local_r[1];
    if (take)
        goto L34f;
    /* 34b */ r[20] = v->dm[0xdfb];
    /* 34c */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L350;
L34f:;
/* 34f */
L350:;
    /* 350 */ r[33] = v->dm[0xdfb];
    /* 351 */ local_r[1] = v->dm[0xdd5];
    /* 352 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 353 */ {
        U value = r[33];
        local_r[12] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 354 */ local_r[0] = rounded(fp(local_r[12]) + fp(local_r[0]));
    /* 355 */ local_r[1] = flags(v, local_r[1] + 1);
    /* 356 */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 357 */ take = v->lt;
    v->dm[0xde8] = local_r[0];
    v->dm[0xdfb] = local_r[1];
    if (take)
        goto L35e;
    /* 35a */ r[20] = v->dm[0xdfb];
    /* 35b */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L35f;
L35e:;
/* 35e */
L35f:;
    /* 35f */ local_r[0] = v->dm[0xe0c];
    /* 360 */ local_r[8] = v->dm[0xde8];
    /* 361 */ r[33] = v->dm[0xdfb];
    /* 362 */ local_r[1] = v->dm[0xdd6];
    /* 363 */ local_r[4] = v->dm[0xde1];
    /* 364 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 365 */ local_r[12] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 366 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 367 */ local_r[1] = rounded(fp(local_r[12]) + fp(local_r[1]));
    /* 368 */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 369 */ v->dm[0xde8] = local_r[1];
    /* 36a */ local_r[1] = flags(v, rounded(fp(local_r[4]) - fp(local_r[0])));
    /* 36b */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = local_r[1];
    }
    /* 36c */ local_r[1] = v->dm[0xe38];
    /* 36d */ local_r[1] = rounded((float)(int32_t)local_r[1]);
    /* 36e */ local_r[0] = v->dm[0xdfc];
    /* 36f */ local_r[0] = rounded((float)(int32_t)local_r[0]);
    /* 370 */ local_r[12] = v->dm[0xe40];
    /* 371 */ local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 372 */ local_r[1] = rounded(fp(local_r[0]) - fp(local_r[1]));
    /* 373 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[13]));
    /* 374 */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 375 */ v->dm[0xdfc] = local_r[1];
    /* 376 */ local_r[1] = flags(v, local_r[1]);
    /* 377 */ take = !v->lt;
    r[20] = v->dm[0xde8];
    v->dm[0xdea] = r[20];
    if (take)
        goto L37e;
    /* 37a */ r[20] = v->dm[0xdfc];
    /* 37b */ r[20] += 0x40000u;
    v->dm[0xdfc] = r[20];
    goto L37f;
L37e:;
/* 37e */
L37f:;
    /* 37f */ r[20] = v->dm[0xdef];
    /* 380 */ r[36] = v->dm[0xdfc];
    /* 381 */ r[28] = v->dm[0xdea];
    /* 382 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 383 */ local_r[1] = v->dm[0xe1b];
    /* 384 */ local_r[1] = rounded((float)(int32_t)local_r[1]);
    /* 385 */ local_r[0] = v->dm[0xdfc];
    /* 386 */ local_r[8] = rounded((float)(int32_t)local_r[0]);
    /* 387 */ local_r[0] = v->dm[0xe40];
    /* 388 */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
    /* 389 */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[1]));
    /* 38a */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 38b */ local_r[1] = flags(v, local_r[1]);
    /* 38c */ v->dm[0xdfb] = local_r[1];
    /* 38d */ take = !v->lt;
    if (take)
        goto L392;
    /* 38e */ r[20] = v->dm[0xdfb];
    /* 38f */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L393;
L392:;
/* 392 */
L393:;
    /* 393 */ local_r[1] = v->dm[0xdd8];
    /* 394 */ r[36] = v->dm[0xdfb];
    /* 395 */ r[19] = v->dm[0xdef];
    /* 396 */ local_r[12] = v->dm[0xe1c];
    /* 397 */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 398 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 399 */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[4]));
    /* 39a */ v->dm[0xdd8] = local_r[1];
    /* 39b */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 39c */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 39d */ local_r[1] = flags(v, local_r[1]);
    /* 39e */ v->dm[0xdfb] = local_r[1];
    /* 39f */ take = !v->lt;
    if (take)
        goto L3a4;
    /* 3a0 */ r[20] = v->dm[0xdfb];
    /* 3a1 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L3a5;
L3a4:;
/* 3a4 */
L3a5:;
    /* 3a5 */ local_r[1] = v->dm[0xdd8];
    /* 3a6 */ r[36] = v->dm[0xdfb];
    /* 3a7 */ local_r[12] = v->dm[0xe1d];
    /* 3a8 */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 3a9 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 3aa */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[4]));
    /* 3ab */ v->dm[0xdd8] = local_r[1];
    /* 3ac */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 3ad */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 3ae */ local_r[1] = flags(v, local_r[1]);
    /* 3af */ v->dm[0xdfb] = local_r[1];
    /* 3b0 */ take = !v->lt;
    if (take)
        goto L3b5;
    /* 3b1 */ r[20] = v->dm[0xdfb];
    /* 3b2 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L3b6;
L3b5:;
/* 3b5 */
L3b6:;
    /* 3b6 */ local_r[1] = v->dm[0xdd8];
    /* 3b7 */ r[36] = v->dm[0xdfb];
    /* 3b8 */ local_r[12] = v->dm[0xe2b];
    /* 3b9 */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 3ba */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 3bb */ local_r[1] = rounded(fp(local_r[1]) + fp(local_r[4]));
    /* 3bc */ v->dm[0xdd8] = local_r[1];
    /* 3bd */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 3be */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 3bf */ local_r[1] = flags(v, local_r[1]);
    /* 3c0 */ v->dm[0xdfb] = local_r[1];
    /* 3c1 */ take = !v->lt;
    if (take)
        goto L3c6;
    /* 3c2 */ r[20] = v->dm[0xdfb];
    /* 3c3 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L3c7;
L3c6:;
/* 3c6 */
L3c7:;
    /* 3c7 */ local_r[1] = v->dm[0xdd9];
    /* 3c8 */ r[36] = v->dm[0xdfb];
    /* 3c9 */ local_r[12] = v->dm[0xe3a];
    /* 3ca */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 3cb */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 3cc */ local_r[12] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 3cd */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[4]));
    /* 3ce */ v->dm[0xdd9] = local_r[1];
    /* 3cf */ local_r[1] = fix_signed(truncf(fp(local_r[12])));
    /* 3d0 */ local_r[1] = flags(v, local_r[1]);
    /* 3d1 */ v->dm[0xdfb] = local_r[1];
    /* 3d2 */ take = !v->lt;
    if (take)
        goto L3d7;
    /* 3d3 */ r[20] = v->dm[0xdfb];
    /* 3d4 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L3d8;
L3d7:;
/* 3d7 */
L3d8:;
    /* 3d8 */ r[36] = v->dm[0xdfb];
    /* 3d9 */ local_r[12] = v->dm[0xe12];
    /* 3da */ local_r[15] = v->dm[0xe14];
    /* 3db */ local_r[8] = v->dm[0xe1e];
    /* 3dc */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[14] = rounded(fp(local_r[15]) * fp(local_r[12]));
        local_r[12] = *p;
    }
    /* 3dd */ local_r[1] = v->dm[0xddf];
    /* 3de */ {
        U value = r[36];
        local_r[4] = rounded((float)(int32_t)local_r[8]);
        local_r[8] = value;
    }
    /* 3df */ local_r[12] = rounded(fp(local_r[1]) + fp(local_r[12]));
    /* 3e0 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[15]));
        local_r[15] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[1] = sum;
    }
    /* 3e1 */ local_r[8] = rounded((float)(int32_t)local_r[8]);
    /* 3e2 */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[12]));
    /* 3e3 */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[15]));
    /* 3e4 */ local_r[12] = rounded(fp(local_r[14]) + fp(local_r[12]));
    /* 3e5 */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 3e6 */ local_r[11] = v->dm[0xe0e];
    /* 3e7 */ local_r[1] = flags(v, local_r[1]);
    /* 3e8 */ local_r[4] = rounded(fp(local_r[12]) * fp(local_r[11]));
    /* 3e9 */ v->dm[0xdfc] = r[36];
    /* 3ea */ v->dm[0xe12] = local_r[12];
    /* 3eb */ take = !v->lt;
    v->dm[0xdfb] = local_r[1];
    v->dm[0xdea] = local_r[4];
    if (take)
        goto L3f2;
    /* 3ee */ r[20] = v->dm[0xdfb];
    /* 3ef */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L3f3;
L3f2:;
/* 3f2 */
L3f3:;
    /* 3f3 */ local_r[1] = v->dm[0xdd8];
    /* 3f4 */ r[33] = v->dm[0xdfb];
    /* 3f5 */ local_r[12] = v->dm[0xe2c];
    /* 3f6 */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 3f7 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 3f8 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[4]));
    /* 3f9 */ v->dm[0xdd8] = local_r[1];
    /* 3fa */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 3fb */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 3fc */ local_r[1] = flags(v, local_r[1]);
    /* 3fd */ v->dm[0xdfb] = local_r[1];
    /* 3fe */ take = !v->lt;
    if (take)
        goto L403;
    /* 3ff */ r[20] = v->dm[0xdfb];
    /* 400 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L404;
L403:;
/* 403 */
L404:;
    /* 404 */ local_r[1] = v->dm[0xdd9];
    /* 405 */ r[33] = v->dm[0xdfb];
    /* 406 */ local_r[12] = v->dm[0xe2d];
    /* 407 */ local_r[12] = flags(v, rounded((float)(int32_t)local_r[12]));
    /* 408 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[12]));
        local_r[4] = *p;
    }
    /* 409 */ local_r[1] = rounded(fp(local_r[1]) - fp(local_r[4]));
    /* 40a */ v->dm[0xdd9] = local_r[1];
    /* 40b */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[12]));
    /* 40c */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 40d */ local_r[1] = flags(v, local_r[1]);
    /* 40e */ v->dm[0xdfb] = local_r[1];
    /* 40f */ take = !v->lt;
    if (take)
        goto L414;
    /* 410 */ r[20] = v->dm[0xdfb];
    /* 411 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L415;
L414:;
/* 414 */
L415:;
    /* 415 */ local_r[1] = v->dm[0xe44];
    /* 416 */ local_r[1] = rounded(fp(local_r[10]) - fp(local_r[1]));
    /* 417 */ local_r[12] = v->dm[0xe18];
    /* 418 */ local_r[14] = rounded(fp(local_r[12]) * fp(local_r[1]));
    /* 419 */ local_r[1] = fix_signed(truncf(fp(local_r[14])));
    /* 41a */ local_r[15] = rounded((float)(int32_t)local_r[1]);
    /* 41b */ local_r[4] = v->dm[0xe39];
    /* 41c */ local_r[11] = v->dm[0xdd9];
    /* 41d */ r[33] = v->dm[0xdfb];
    /* 41e */ local_r[12] = rounded(fp(local_r[14]) - fp(local_r[15]));
    /* 41f */ local_r[4] = flags(v, rounded((float)(int32_t)local_r[4]));
    /* 420 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
            local_r[12] = rounded(fp(local_r[0]) * fp(local_r[4]));
            local_r[0] = sum;
        }
        local_r[4] = *p;
    }
    /* 421 */ local_r[4] = rounded(fp(local_r[11]) - fp(local_r[4]));
    /* 422 */ v->dm[0xde5] = local_r[14];
    /* 423 */ v->dm[0xde6] = local_r[1];
    /* 424 */ v->dm[0xdd9] = local_r[4];
    /* 425 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[12]));
        local_r[4] = rounded(fp(local_r[0]) * fp(local_r[6]));
        local_r[8] = sum;
    }
    /* 426 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[15]));
        local_r[12] = rounded(fp(local_r[0]) * fp(local_r[7]));
        local_r[1] = sum;
    }
    /* 427 */ {
        U sum = rounded(fp(local_r[10]) - fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[12] = sum;
    }
    /* 428 */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[8] = rounded(fp(local_r[0]) * fp(local_r[5]));
        local_r[12] = sum;
    }
    /* 429 */ local_r[1] = fix_signed(truncf(fp(local_r[1])));
    /* 42a */ v->dm[0xde7] = local_r[0];
    /* 42b */ v->dm[0xdfb] = local_r[1];
    /* 42c */ local_r[4] = rounded(fp(local_r[0]) * fp(local_r[0]));
    /* 42d */ local_r[8] = rounded(fp(local_r[8]) - fp(local_r[4]));
    /* 42e */ local_r[0] = rounded(fp(local_r[4]) - fp(local_r[0]));
    /* 42f */ local_r[1] = flags(v, local_r[1]);
    /* 430 */ v->dm[0xdd6] = local_r[12];
    /* 431 */ v->dm[0xdd5] = local_r[8];
    /* 432 */ take = !v->lt;
    local_r[1] = rounded(fp(local_r[0]) * fp(local_r[6]));
    v->dm[0xdd4] = local_r[1];
    if (take)
        goto L439;
    /* 435 */ r[20] = v->dm[0xdfb];
    /* 436 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L43a;
L439:;
/* 439 */
L43a:;
    /* 43a */ r[33] = v->dm[0xdfb];
    /* 43b */ {
        U value = r[33];
        local_r[1] = value;
    }
    /* 43c */ local_r[1] = flags(v, local_r[1] + 1);
    /* 43d */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
        v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
        local_r[0] = *p;
    }
    /* 43e */ local_r[12] = v->dm[0xdd4];
    /* 43f */ local_r[0] = rounded(fp(local_r[0]) * fp(local_r[12]));
    /* 440 */ take = v->lt;
    v->dm[0xde8] = local_r[0];
    v->dm[0xdfb] = local_r[1];
    if (take)
        goto L447;
    /* 443 */ r[20] = v->dm[0xdfb];
    /* 444 */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L448;
L447:;
/* 447 */
L448:;
    /* 448 */ r[33] = v->dm[0xdfb];
    /* 449 */ local_r[1] = v->dm[0xdd5];
    /* 44a */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[12] = *p;
    }
    /* 44b */ {
        U value = r[33];
        local_r[12] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[1] = value;
    }
    /* 44c */ local_r[0] = rounded(fp(local_r[12]) + fp(local_r[0]));
    /* 44d */ local_r[1] = flags(v, local_r[1] + 1);
    /* 44e */ v->z = (int32_t)local_r[1] == (int32_t)local_r[2];
    v->lt = (int32_t)local_r[1] < (int32_t)local_r[2];
    /* 44f */ take = v->lt;
    v->dm[0xde8] = local_r[0];
    v->dm[0xdfb] = local_r[1];
    if (take)
        goto L456;
    /* 452 */ r[20] = v->dm[0xdfb];
    /* 453 */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L457;
L456:;
/* 456 */
L457:;
    /* 457 */ local_r[0] = v->dm[0xe0d];
    /* 458 */ local_r[8] = v->dm[0xde8];
    /* 459 */ r[33] = v->dm[0xdfb];
    /* 45a */ local_r[2] = v->dm[0xdd6];
    /* 45b */ local_r[4] = v->dm[0xdea];
    /* 45c */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        local_r[1] = *p;
    }
    /* 45d */ local_r[12] = rounded(fp(local_r[1]) * fp(local_r[2]));
    /* 45e */ {
        U sum = rounded(fp(local_r[8]) + fp(local_r[12]));
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[4]));
        local_r[2] = sum;
    }
    /* 45f */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[1]));
    /* 460 */ local_r[1] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 461 */ v->dm[0xde8] = local_r[2];
    /* 462 */ local_r[2] = flags(v, rounded(fp(local_r[4]) + fp(local_r[1])));
    /* 463 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 464 */ local_r[2] = v->dm[0xe39];
    /* 465 */ local_r[2] = rounded((float)(int32_t)local_r[2]);
    /* 466 */ local_r[1] = v->dm[0xdfc];
    /* 467 */ local_r[1] = rounded((float)(int32_t)local_r[1]);
    /* 468 */ local_r[0] = v->dm[0xe40];
    /* 469 */ local_r[2] = rounded(fp(local_r[0]) * fp(local_r[2]));
    /* 46a */ local_r[2] = rounded(fp(local_r[1]) - fp(local_r[2]));
    /* 46b */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[13]));
    /* 46c */ local_r[2] = fix_signed(truncf(fp(local_r[2])));
    /* 46d */ v->dm[0xdfc] = local_r[2];
    /* 46e */ local_r[2] = flags(v, local_r[2]);
    /* 46f */ take = !v->lt;
    r[20] = v->dm[0xde8];
    v->dm[0xdea] = r[20];
    if (take)
        goto L476;
    /* 472 */ r[20] = v->dm[0xdfc];
    /* 473 */ r[20] += 0x40000u;
    v->dm[0xdfc] = r[20];
    goto L477;
L476:;
/* 476 */
L477:;
    /* 477 */ r[20] = v->dm[0xdef];
    /* 478 */ r[36] = v->dm[0xdfc];
    /* 479 */ r[28] = v->dm[0xdea];
    /* 47a */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[28];
    }
    /* 47b */ local_r[2] = v->dm[0xe1f];
    /* 47c */ local_r[2] = rounded((float)(int32_t)local_r[2]);
    /* 47d */ local_r[1] = v->dm[0xdfc];
    /* 47e */ local_r[8] = rounded((float)(int32_t)local_r[1]);
    /* 47f */ local_r[12] = v->dm[0xe40];
    /* 480 */ local_r[2] = rounded(fp(local_r[12]) * fp(local_r[2]));
    /* 481 */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[2]));
    /* 482 */ local_r[2] = fix_signed(truncf(fp(local_r[2])));
    /* 483 */ local_r[2] = flags(v, local_r[2]);
    /* 484 */ v->dm[0xdfb] = local_r[2];
    /* 485 */ take = !v->lt;
    if (take)
        goto L48a;
    /* 486 */ r[20] = v->dm[0xdfb];
    /* 487 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L48b;
L48a:;
/* 48a */
L48b:;
    /* 48b */ local_r[2] = v->dm[0xdd8];
    /* 48c */ r[36] = v->dm[0xdfb];
    /* 48d */ r[19] = v->dm[0xdef];
    /* 48e */ local_r[1] = v->dm[0xe20];
    /* 48f */ local_r[1] = flags(v, rounded((float)(int32_t)local_r[1]));
    /* 490 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[0] = *p;
    }
    /* 491 */ local_r[2] = rounded(fp(local_r[2]) + fp(local_r[0]));
    /* 492 */ v->dm[0xdd8] = local_r[2];
    /* 493 */ local_r[2] = rounded(fp(local_r[8]) - fp(local_r[1]));
    /* 494 */ local_r[2] = fix_signed(truncf(fp(local_r[2])));
    /* 495 */ local_r[2] = flags(v, local_r[2]);
    /* 496 */ v->dm[0xdfb] = local_r[2];
    /* 497 */ take = !v->lt;
    if (take)
        goto L49c;
    /* 498 */ r[20] = v->dm[0xdfb];
    /* 499 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L49d;
L49c:;
/* 49c */
L49d:;
    /* 49d */ local_r[2] = v->dm[0xdd8];
    /* 49e */ r[36] = v->dm[0xdfb];
    /* 49f */ local_r[1] = v->dm[0xe2e];
    /* 4a0 */ local_r[1] = flags(v, rounded((float)(int32_t)local_r[1]));
    /* 4a1 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[15] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[1] = *p;
    }
    /* 4a2 */ {
        U sum = rounded(fp(local_r[8]) - fp(local_r[15]));
        local_r[0] = rounded(fp(local_r[1]) * fp(local_r[6]));
        local_r[1] = sum;
    }
    /* 4a3 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 4a4 */ v->dm[0xdd8] = local_r[2];
    /* 4a5 */ local_r[2] = fix_signed(truncf(fp(local_r[1])));
    /* 4a6 */ local_r[2] = flags(v, local_r[2]);
    /* 4a7 */ v->dm[0xdfb] = local_r[2];
    /* 4a8 */ take = !v->lt;
    if (take)
        goto L4ad;
    /* 4a9 */ r[20] = v->dm[0xdfb];
    /* 4aa */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L4ae;
L4ad:;
/* 4ad */
L4ae:;
    /* 4ae */ local_r[2] = v->dm[0xdd9];
    /* 4af */ r[36] = v->dm[0xdfb];
    /* 4b0 */ local_r[1] = v->dm[0xe3b];
    /* 4b1 */ local_r[1] = flags(v, rounded((float)(int32_t)local_r[1]));
    /* 4b2 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[1] = rounded(fp(local_r[12]) * fp(local_r[1]));
        local_r[0] = *p;
    }
    /* 4b3 */ local_r[1] = rounded(fp(local_r[8]) - fp(local_r[1]));
    /* 4b4 */ local_r[2] = rounded(fp(local_r[2]) - fp(local_r[0]));
    /* 4b5 */ v->dm[0xdd9] = local_r[2];
    /* 4b6 */ local_r[2] = fix_signed(truncf(fp(local_r[1])));
    /* 4b7 */ local_r[2] = flags(v, local_r[2]);
    /* 4b8 */ v->dm[0xdfb] = local_r[2];
    /* 4b9 */ take = !v->lt;
    if (take)
        goto L4be;
    /* 4ba */ r[20] = v->dm[0xdfb];
    /* 4bb */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L4bf;
L4be:;
/* 4be */
L4bf:;
    /* 4bf */ r[36] = v->dm[0xdfb];
    /* 4c0 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        local_r[2] = *p;
    }
    /* 4c1 */ v->dm[0xde3] = local_r[2];
    /* 4c2 */ v->dm[0xdea] = local_r[2];
L4c3:;
    /* 4c3 */ local_r[2] = v->dm[0xdd8];
    /* 4c4 */ local_r[1] = 0x3e2c0831u;
    /* 4c5 */ local_r[0] = v->dm[0xdf3];
    /* 4c6 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[1]));
    /* 4c7 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 4c8 */ local_r[0] = v->dm[0xdff];
    /* 4c9 */ local_r[2] = rounded(fp(local_r[2]) * fp(local_r[0]));
    /* 4ca */ {
        U addr = r[21] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = local_r[2];
    }
    /* 4cb */ local_r[0] = v->dm[0xdd9];
    /* 4cc */ {
        U *p = &v->stack[254];
        local_r[1] = rounded(fp(local_r[0]) * fp(local_r[1]));
        local_r[2] = *p;
    }
    /* 4cd */ local_r[0] = v->dm[0xdf3];
    /* 4ce */ local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    /* 4cf */ local_r[0] = v->dm[0xdff];
    /* 4d0 */ local_r[2] = flags(v, local_r[2] - 1);
    /* 4d1 */ take = !v->z;
    {
        U *p = &v->stack[254];
        *p = local_r[2];
        local_r[1] = rounded(fp(local_r[1]) * fp(local_r[0]));
    }
    {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = local_r[1];
        r[21] += r[35];
    }
    if (take)
        goto L85;
L4d4:;
    /* 4d4 */ {
        U *p = &v->stack[243];
        r[33] = *p;
    }
    /* 4d5 */ {
        U *p = &v->stack[244];
        r[34] = *p;
    }
    /* 4d6 */ {
        U *p = &v->stack[245];
        r[35] = *p;
    }
    /* 4d7 */ {
        U *p = &v->stack[246];
        r[17] = *p;
    }
    /* 4d8 */ {
        U *p = &v->stack[247];
        r[18] = *p;
    }
    /* 4d9 */ {
        U *p = &v->stack[248];
        r[19] = *p;
    }
    /* 4da */ {
        U *p = &v->stack[249];
        r[21] = *p;
    }
    /* 4db */ {
        U *p = &v->stack[233];
        local_r[3] = *p;
    }
    /* 4dc */ {
        U *p = &v->stack[234];
        local_r[5] = *p;
    }
    /* 4dd */ {
        U *p = &v->stack[235];
        local_r[6] = *p;
    }
    /* 4de */ {
        U *p = &v->stack[236];
        local_r[7] = *p;
    }
    /* 4df */ {
        U *p = &v->stack[237];
        local_r[9] = *p;
    }
    /* 4e0 */ {
        U *p = &v->stack[238];
        local_r[10] = *p;
    }
    /* 4e1 */ {
        U *p = &v->stack[239];
        local_r[11] = *p;
    }
    /* 4e2 */ {
        U *p = &v->stack[240];
        local_r[13] = *p;
    }
    /* 4e3 */ {
        U *p = &v->stack[241];
        local_r[14] = *p;
    }
    /* 4e4 */ {
        U *p = &v->stack[242];
        local_r[15] = *p;
    }
    /* 4e5 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 4e6 */ v->pc = 1256;
    memcpy(r, local_r, sizeof local_r);
    return;
L4e9:;
    /* 4e9 */ r[20] = 0x38e6afcdu;
    /* 4ea */ v->dm[0xe05] = r[20];
    /* 4eb */ r[20] = 0x3f800000u;
    /* 4ec */ v->dm[0xe04] = r[20];
    /* 4ed */ r[20] = 0x3f7fbe77u;
    /* 4ee */ v->dm[0xe06] = r[20];
    /* 4ef */ r[20] = v->dm[0xdf7];
    v->dm[0xdf6] = r[20];
    goto Lf1;
L4f2:;
    /* 4f2 */ v->dm[0xe01] = r[37];
    /* 4f3 */ v->dm[0xe02] = r[38];
    /* 4f4 */ r[20] = v->dm[0xe3f];
    /* 4f5 */ v->dm[0xe40] = r[20];
    /* 4f6 */ r[20] = v->dm[0xe0f];
    /* 4f7 */ v->dm[0xe0e] = r[20];
    /* 4f8 */ r[20] = 0x38e6afcdu;
    /* 4f9 */ v->dm[0xdff] = r[20];
    /* 4fa */ local_r[4] = v->dm[0xdfa];
    /* 4fb */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0x4fd;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0x937ab);
    local_r[0] = r[0];
    r[23]++;
    /* 4fe */ local_r[4] = v->dm[0xdf9];
    /* 4ff */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = local_r[2];
        r[23] += r[39];
    }
    v->pc = 0x501;
    r[4] = local_r[4]; r[8] = local_r[8]; r[12] = local_r[12];
    bank_call(v, 0x93768);
    local_r[0] = r[0];
    r[23]++;
    /* 502 */ r[20] = v->dm[0xe41];
    v->dm[0xe42] = r[20];
    goto L4c3;
}
