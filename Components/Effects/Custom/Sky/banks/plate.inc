/* Exported by Twelve Study tools/export_sky.py */
static SKY_CODE void plate_process(VM *v) {
    U *r = v->reg;
    int take;
    U count_141;
    bank_start(v, IN, OUT, 16);
    /* 007 */ r[23] += 0xffffffeau;
    /* 008 */ {
        U value = r[33];
        r[2] = value;
    }
    /* 009 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00a */ {
        U value = r[34];
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[35];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00e */ {
        U value = r[17];
        r[2] = value;
    }
    /* 00f */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 010 */ {
        U value = r[18];
        r[2] = value;
    }
    /* 011 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 012 */ {
        U value = r[19];
        r[2] = value;
    }
    /* 013 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 014 */ {
        U value = r[21];
        r[2] = value;
    }
    /* 015 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 016 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 017 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 018 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 019 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 01a */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 01b */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 01c */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 01d */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 01e */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 01f */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 020 */ r[2] = v->dm[0xe54];
    /* 021 */ r[1] = 0x41c64e6du;
    /* 022 */ {
        U value = r[12];
        r[2] = r[2] * r[1];
        r[5] = value;
    }
    /* 023 */ r[1] = 0x3039u;
    /* 024 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[4];
        r[2] = flags(v, r[2] + r[1]);
    }
    /* 025 */ v->dm[0xe54] = r[2];
    /* 026 */ r[1] = 0x7fffu;
    /* 027 */ r[2] = r[2] >> 16;
    /* 028 */ {
        U value = r[8];
        r[2] = flags(v, r[2] & r[1]);
        r[21] = value;
    }
    /* 029 */ v->dm[0xdec] = r[2];
    /* 02a */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 02b */ r[1] = 0xfffffff1u;
    /* 02c */ r[12] = flags(v, rounded(ldexpf(fp(r[2]), (int)r[1])));
    /* 02d */ r[6] = v->dm[0xe5a];
    /* 02e */ r[1] = v->dm[0xe56];
    /* 02f */ r[0] = v->dm[0xe5b];
    /* 030 */ r[2] = rounded(fp(r[1]) * fp(r[6]));
    /* 031 */ r[7] = 0x3f7fbe77u;
    /* 032 */ r[10] = v->dm[0xe13];
    /* 033 */ r[13] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 034 */ r[2] = v->dm[0xe58];
    /* 035 */ r[10] = rounded(fp(r[10]) * fp(r[7]));
    /* 036 */ r[9] = 0x3f000000u;
    /* 037 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[10];
        r[2] = rounded(fp(r[13]) * fp(r[2]));
    }
    /* 038 */ r[10] = v->dm[0xe3c];
    /* 039 */ r[11] = flags(v, rounded(fp(r[9]) - fp(r[12])));
    /* 03a */ v->dm[0xded] = r[2];
    /* 03b */ r[2] = v->dm[0xdf3];
    /* 03c */ r[12] = 0x3f7eb852u;
    /* 03d */ r[10] = rounded(fp(r[10]) * fp(r[7]));
    /* 03e */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[10];
        r[12] = rounded(fp(r[2]) * fp(r[12]));
    }
    /* 03f */ r[2] = v->dm[0xe17];
    /* 040 */ r[3] = v->dm[0xdf4];
    /* 041 */ r[10] = 0x3ba3d700u;
    /* 042 */ r[2] = rounded(fp(r[2]) * fp(r[7]));
    /* 043 */ {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[10] = rounded(fp(r[3]) * fp(r[10]));
    }
    /* 044 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[12])));
    /* 045 */ v->dm[0xdf3] = r[2];
    /* 046 */ r[4] = 0x3a831200u;
    /* 047 */ r[2] = v->dm[0xdf8];
    /* 048 */ r[10] = rounded(fp(r[2]) * fp(r[4]));
    /* 049 */ r[2] = v->dm[0xe57];
    /* 04a */ r[0] = v->dm[0xddc];
    /* 04b */ r[11] = rounded(fp(r[2]) * fp(r[11]));
    /* 04c */ {
        U sum = rounded(fp(r[11]) - fp(r[13]));
        r[12] = rounded(fp(r[0]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    /* 04d */ {
        U sum = rounded(fp(r[10]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[6]));
        r[12] = flags(v, sum);
    }
    /* 04e */ r[15] = v->dm[0xe18];
    /* 04f */ r[2] = flags(v, rounded(fp(r[0]) - fp(r[2])));
    /* 050 */ r[15] = rounded(fp(r[15]) * fp(r[7]));
    /* 051 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        *p = r[15];
        r[1] = rounded(fp(r[1]) * fp(r[2]));
    }
    /* 052 */ v->dm[0xdf2] = r[2];
    /* 053 */ r[2] = v->dm[0xe0f];
    /* 054 */ r[15] = v->dm[0xe0e];
    /* 055 */ r[11] = rounded(fp(r[2]) * fp(r[4]));
    /* 056 */ r[2] = v->dm[0xe16];
    /* 057 */ r[14] = rounded(fp(r[15]) * fp(r[7]));
    /* 058 */ {
        U sum = rounded(fp(r[11]) + fp(r[14]));
        r[10] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 059 */ r[15] = v->dm[0xe14];
    /* 05a */ v->dm[0xe0e] = r[2];
    /* 05b */ r[2] = v->dm[0xe15];
    /* 05c */ r[15] = rounded(fp(r[15]) * fp(r[7]));
    /* 05d */ {
        U sum = rounded(fp(r[10]) + fp(r[15]));
        r[11] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 05e */ v->dm[0xe14] = r[2];
    /* 05f */ r[2] = v->dm[0xe3d];
    /* 060 */ r[1] = flags(v, rounded(fp(r[6]) + fp(r[1])));
    /* 061 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[10] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = *p;
    }
    /* 062 */ v->dm[0xdf1] = r[1];
    /* 063 */ v->dm[0xe5a] = r[1];
    /* 064 */ r[1] = v->dm[0xe1a];
    /* 065 */ r[0] = v->dm[0xe19];
    /* 066 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[11]) + fp(r[2])));
        r[2] = *p;
    }
    /* 067 */ r[11] = rounded(fp(r[1]) * fp(r[4]));
    /* 068 */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[0]) * fp(r[4]));
        r[0] = *p;
    }
    /* 069 */ v->dm[0xddc] = r[12];
    /* 06a */ {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[10]) + fp(r[2])));
        r[12] = *p;
    }
    /* 06b */ r[0] = flags(v, rounded(fp(r[11]) + fp(r[0])));
    /* 06c */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 06d */ r[12] = flags(v, r[5]);
    /* 06e */ v->dm[0xdf0] = r[13];
    /* 06f */ v->dm[0xe5b] = r[13];
    /* 070 */ v->dm[0xe13] = r[15];
    /* 071 */ v->dm[0xe3c] = r[2];
    /* 072 */ take = v->z;
    v->dm[0xe18] = r[0];
    v->dm[0xe17] = r[1];
    if (take)
        goto L4d4;
    /* 075 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, r[5] - 1);
        r[2] = *p;
    }
    /* 076 */ {
        U value = r[39];
        r[2] = flags(v, r[2] + 1);
        r[0] = value;
    }
    /* 077 */ r[2] = flags(v, r[2] - r[8]);
    /* 078 */ {
        U value = r[2];
        r[36] = value;
    }
    /* 079 */ r[1] = 0x2u;
    /* 07a */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 07b */ r[21] += r[36];
    r[2] = flags(v, r[2] + r[1]);
    /* 07c */ r[2] = flags(v, r[2] - r[8]);
    /* 07d */ {
        U value = r[2];
        r[2] = flags(v, r[1] - r[2]);
        r[35] = value;
    }
    /* 07e */ {
        U value = r[2];
        r[2] = shift_word(r[12], (int32_t)r[0]);
        r[34] = value;
    }
    /* 07f */ r[2] = flags(v, r[2] + 1);
    /* 080 */ r[10] = 0x3f800000u;
    /* 081 */ r[6] = 0x3f000000u;
    /* 082 */ r[7] = 0x3fc00000u;
    /* 083 */ r[5] = 0x40000000u;
    /* 084 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
L85:;
    /* 085 */ r[2] = v->dm[0xc6a];
    /* 086 */ r[12] = v->dm[0xdff];
    /* 087 */ r[1] = v->dm[0xe46];
    /* 088 */ r[0] = v->dm[0xe45];
    /* 089 */ r[4] = 0x40c90fdbu;
    /* 08a */ {
        U addr = r[21] + (r[39]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 08b */ r[8] = rounded(fp(r[2]) * fp(r[8]));
    /* 08c */ r[8] = rounded(fp(r[8]) * fp(r[12]));
    /* 08d */ v->dm[0xdd2] = r[8];
    /* 08e */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[34];
        r[0] = flags(v, rounded(fp(r[1]) + fp(r[0])));
        r[1] = *p;
    }
    /* 08f */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 090 */ v->z = fp(r[4]) == fp(r[0]);
    v->lt = fp(r[4]) < fp(r[0]);
    /* 091 */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 092 */ take = !v->lt;
    v->dm[0xdd3] = r[2];
    v->dm[0xe46] = r[0];
    if (take)
        goto L9a;
    /* 095 */ r[2] = v->dm[0xe46];
    /* 096 */ r[1] = 0x40c90fdbu;
    /* 097 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    v->dm[0xe46] = r[2];
    goto L9b;
L9a:;
/* 09a */
L9b:;
    /* 09b */ r[8] = v->dm[0xe46];
    /* 09c */ r[0] = 0x3e22f983u;
    /* 09d */ r[1] = rounded(fp(r[8]) * fp(r[0]));
    /* 09e */ r[2] = flags(v, (r[1] & 0x807fffffu) | 0x3f800000u);
    /* 09f */ r[2] = rounded(fp(r[1]) * fp(r[4]));
    /* 0a0 */ if (0) {
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    }
    /* 0a1 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 0a2 */ if (0) {
        r[1] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    }
    /* 0a3 */ r[2] = flags(v, rounded(fp(r[9]) - fp(r[1])));
    /* 0a4 */ r[2] = flags(v, r[2] & 0x7fffffffu);
    /* 0a5 */ r[15] = 0x40490fdbu;
    /* 0a6 */ r[1] = 0x3f800000u;
    /* 0a7 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[2] = rounded(fp(r[2]) * fp(r[5]));
        r[8] = flags(v, sum);
    }
    /* 0a8 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0a9 */ v->z = fp(r[4]) == fp(r[8]);
    v->lt = fp(r[4]) < fp(r[8]);
    /* 0aa */ take = !v->lt;
    v->dm[0xe47] = r[8];
    v->dm[0xe43] = r[2];
    if (take)
        goto Lb2;
    /* 0ad */ r[2] = v->dm[0xe47];
    /* 0ae */ r[8] = 0x40c90fdbu;
    /* 0af */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    v->dm[0xe47] = r[2];
    goto Lb3;
Lb2:;
/* 0b2 */
Lb3:;
    /* 0b3 */ r[15] = v->dm[0xe47];
    /* 0b4 */ r[8] = rounded(fp(r[15]) * fp(r[0]));
    /* 0b5 */ r[2] = rounded(fp(r[8]) * fp(r[4]));
    /* 0b6 */ r[4] = flags(v, (r[8] & 0x807fffffu) | 0x3f800000u);
    /* 0b7 */ if (0) {
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    }
    /* 0b8 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 0b9 */ if (0) {
        r[8] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    }
    /* 0ba */ r[2] = flags(v, rounded(fp(r[9]) - fp(r[8])));
    /* 0bb */ r[2] = flags(v, r[2] & 0x7fffffffu);
    /* 0bc */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 0bd */ r[0] = v->dm[0xe01];
    /* 0be */ r[0] = flags(v, r[0] - 1);
    /* 0bf */ take = !v->z;
    r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    v->dm[0xe44] = r[2];
    if (take)
        goto Lc6;
    /* 0c2 */ r[20] = 0x0u;
    /* 0c3 */ v->dm[0xdfe] = r[20];
    goto Lc7;
Lc6:;
/* 0c6 */
Lc7:;
    /* 0c7 */ r[2] = v->dm[0xe00];
    /* 0c8 */ r[0] = rounded(fp(r[2]) * fp(r[12]));
    /* 0c9 */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 0ca */ r[12] = v->dm[0xdfe];
    /* 0cb */ r[2] = rounded(fp(r[12]) * fp(r[2]));
    /* 0cc */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 0cd */ r[12] = 0x38d1b717u;
    /* 0ce */ v->z = fp(r[2]) == fp(r[12]);
    v->lt = fp(r[2]) < fp(r[12]);
    /* 0cf */ v->dm[0xdff] = r[2];
    /* 0d0 */ take = v->lt;
    if (take)
        goto L4f2;
    /* 0d1 */ r[2] = v->dm[0xe02];
    /* 0d2 */ r[2] = flags(v, r[2] - 1);
    /* 0d3 */ take = !v->z;
    if (take)
        goto Ld8;
    /* 0d4 */ r[2] = v->dm[0xe03];
    /* 0d5 */ r[2] = flags(v, r[2] + 1);
    v->dm[0xe03] = r[2];
    goto Ld9;
Ld8:;
/* 0d8 */
Ld9:;
    /* 0d9 */ r[2] = v->dm[0xde4];
    /* 0da */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 0db */ r[0] = v->dm[0xe03];
    /* 0dc */ v->z = (int32_t)r[2] == (int32_t)r[0];
    v->lt = (int32_t)r[2] < (int32_t)r[0];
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
    /* 0e6 */ r[2] = v->dm[0xe06];
    /* 0e7 */ r[0] = v->dm[0xe05];
    /* 0e8 */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 0e9 */ r[2] = flags(v, rounded(fp(r[10]) - fp(r[2])));
    /* 0ea */ r[8] = v->dm[0xe04];
    /* 0eb */ r[2] = rounded(fp(r[8]) * fp(r[2]));
    /* 0ec */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 0ed */ v->z = fp(r[2]) == fp(r[12]);
    v->lt = fp(r[2]) < fp(r[12]);
    /* 0ee */ v->dm[0xe05] = r[2];
    /* 0ef */ take = v->lt;
    if (take)
        goto L4e9;
/* 0f0 */
Lf1:;
    /* 0f1 */ r[12] = v->dm[0xdd2];
    /* 0f2 */ r[8] = v->dm[0xdd3];
    /* 0f3 */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    /* 0f4 */ r[8] = v->dm[0xc6a];
    /* 0f5 */ r[12] = rounded(fp(r[12]) * fp(r[6]));
    /* 0f6 */ r[2] = v->dm[0xe3c];
    /* 0f7 */ r[12] = rounded(fp(r[12]) * fp(r[8]));
    /* 0f8 */ r[0] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 0f9 */ r[8] = v->dm[0xe3e];
    /* 0fa */ r[0] = rounded(fp(r[12]) * fp(r[0]));
    /* 0fb */ r[2] = rounded(fp(r[2]) * fp(r[8]));
    /* 0fc */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 0fd */ r[20] = v->dm[0xdf5];
    /* 0fe */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[2])));
    /* 0ff */ r[4] = v->dm[0xdff];
    /* 100 */ v->dm[0xe3e] = r[2];
    /* 101 */ {
        U value = r[20];
        r[4] = rounded(fp(r[12]) * fp(r[4]));
        r[2] = value;
    }
    /* 102 */ r[0] = v->dm[0xe05];
    /* 103 */ r[2] = flags(v, r[2] + 1);
    /* 104 */ r[8] = 0x4f516au;
    /* 105 */ v->dm[0xdea] = r[12];
    /* 106 */ v->dm[0xdd7] = r[12];
    /* 107 */ v->dm[0xe4e] = r[12];
    /* 108 */ r[0] = rounded(fp(r[4]) * fp(r[0]));
    /* 109 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[0];
        v->z = r[2] == r[8];
        v->lt = r[2] < r[8];
    }
    /* 10a */ v->dm[0xdf5] = r[2];
    /* 10b */ take = v->lt;
    if (take)
        goto L110;
    /* 10c */ r[20] = 0x4e18eau;
    /* 10d */ v->dm[0xdf5] = r[20];
    goto L111;
L110:;
/* 110 */
L111:;
    /* 111 */ r[2] = v->dm[0xdf6];
    /* 112 */ r[0] = v->dm[0xdf5];
    /* 113 */ r[0] = flags(v, r[0] - r[2]);
    /* 114 */ r[12] = 0x4e18eau;
    /* 115 */ v->z = r[0] == r[12];
    v->lt = r[0] < r[12];
    /* 116 */ take = !v->lt;
    v->dm[0xdde] = r[0];
    v->dm[0xdda] = r[2];
    if (take)
        goto L11d;
    /* 119 */ r[20] = v->dm[0xdde];
    /* 11a */ r[20] += 0x13880u;
    v->dm[0xdde] = r[20];
    goto L11e;
L11d:;
/* 11d */
L11e:;
    /* 11e */ r[4] = v->dm[0xdee];
    /* 11f */ r[15] = v->dm[0xe05];
    /* 120 */ r[2] = v->dm[0xe10];
    /* 121 */ r[0] = v->dm[0xdef];
    /* 122 */ r[12] = 0x40000u;
    /* 123 */ r[14] = flags(v, r[0] + r[12]);
    /* 124 */ r[8] = flags(v, r[4] + 1);
    /* 125 */ r[20] = v->dm[0xdde];
    /* 126 */ r[0] = v->dm[0xdff];
    /* 127 */ r[12] = v->dm[0xe13];
    /* 128 */ r[13] = rounded(fp(r[12]) * fp(r[2]));
    /* 129 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[10]) - fp(r[12])));
        r[2] = *p;
    }
    /* 12a */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 12b */ r[2] = rounded(fp(r[2]) * fp(r[15]));
    /* 12c */ v->dm[0xddb] = r[4];
    /* 12d */ r[0] = rounded(fp(r[12]) * fp(r[2]));
    /* 12e */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[13])));
    /* 12f */ v->z = r[8] == r[14];
    v->lt = r[8] < r[14];
    /* 130 */ v->dm[0xe4d] = r[2];
    /* 131 */ v->dm[0xdee] = r[8];
    /* 132 */ take = v->lt;
    v->dm[0xdea] = r[0];
    v->dm[0xe10] = r[0];
    if (take)
        goto L139;
    /* 135 */ r[20] = v->dm[0xdef];
    /* 136 */ v->dm[0xdee] = r[20];
    goto L13a;
L139:;
/* 139 */
L13a:;
    /* 13a */ r[2] = v->dm[0xddb];
    /* 13b */ r[0] = v->dm[0xdef];
    /* 13c */ r[2] = flags(v, r[2] - r[0]);
    /* 13d */ v->dm[0xdfc] = r[2];
    /* 13e */ r[20] = 0xe0e50u;
    /* 13f */ r[19] = 0xe0e08u;
    /* 140 */ r[18] = 0xe0e30u;
    /* 141 */ count_141 = 4;
L142:;
    /* 142 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[2] = *p;
    }
    /* 143 */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 144 */ r[0] = v->dm[0xdfc];
    /* 145 */ r[0] = flags(v, rounded((float)(int32_t)r[0]));
    /* 146 */ r[12] = v->dm[0xe40];
    /* 147 */ r[2] = rounded(fp(r[12]) * fp(r[2]));
    /* 148 */ r[2] = flags(v, rounded(fp(r[0]) - fp(r[2])));
    /* 149 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 14a */ r[2] = flags(v, r[2]);
    /* 14b */ v->dm[0xdfb] = r[2];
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
    /* 154 */ r[2] = v->dm[0xdea];
    /* 155 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[0] = *p;
    }
    /* 156 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[2]) * fp(r[0]));
        r[12] = *p;
    }
    /* 157 */ r[36] = v->dm[0xdfc];
    /* 158 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 159 */ r[0] = rounded(fp(r[12]) * fp(r[0]));
    /* 15a */ v->dm[0xde8] = r[12];
    /* 15b */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 15c */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[2];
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
    /* 162 */ r[0] = v->dm[0xe34];
    /* 163 */ r[4] = flags(v, rounded((float)(int32_t)r[0]));
    /* 164 */ r[0] = v->dm[0xdfc];
    /* 165 */ r[2] = v->dm[0xe43];
    /* 166 */ r[8] = flags(v, rounded((float)(int32_t)r[0]));
    /* 167 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 168 */ r[0] = v->dm[0xe17];
    /* 169 */ r[11] = rounded(fp(r[0]) * fp(r[2]));
    /* 16a */ r[2] = flags(v, fix_signed(truncf(fp(r[11]))));
    /* 16b */ r[14] = flags(v, rounded((float)(int32_t)r[2]));
    /* 16c */ v->dm[0xde6] = r[2];
    /* 16d */ r[2] = v->dm[0xe40];
    /* 16e */ {
        U sum = rounded(fp(r[11]) - fp(r[14]));
        r[15] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 16f */ r[0] = flags(v, rounded(fp(r[10]) - fp(r[2])));
    /* 170 */ {
        U sum = rounded(fp(r[8]) - fp(r[15]));
        r[4] = rounded(fp(r[0]) * fp(r[6]));
        r[8] = flags(v, sum);
    }
    /* 171 */ {
        U sum = rounded(fp(r[8]) + fp(r[14]));
        r[15] = rounded(fp(r[0]) * fp(r[7]));
        r[8] = flags(v, sum);
    }
    /* 172 */ {
        U sum = rounded(fp(r[10]) - fp(r[15]));
        r[2] = rounded(fp(r[0]) * fp(r[4]));
        r[4] = flags(v, sum);
    }
    /* 173 */ r[14] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 174 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[4])));
    /* 175 */ r[8] = rounded(fp(r[0]) * fp(r[0]));
    /* 176 */ r[15] = rounded(fp(r[0]) * fp(r[5]));
    /* 177 */ v->dm[0xdd6] = r[2];
    /* 178 */ r[2] = flags(v, rounded(fp(r[15]) - fp(r[8])));
    /* 179 */ v->dm[0xdd5] = r[2];
    /* 17a */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[0])));
    /* 17b */ v->dm[0xde7] = r[0];
    /* 17c */ r[8] = v->dm[0xe0e];
    /* 17d */ r[0] = v->dm[0xde3];
    /* 17e */ r[12] = v->dm[0xdea];
    /* 17f */ r[0] = rounded(fp(r[8]) * fp(r[0]));
    /* 180 */ r[2] = rounded(fp(r[2]) * fp(r[6]));
    /* 181 */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 182 */ v->dm[0xdd4] = r[2];
    /* 183 */ r[2] = v->dm[0xdff];
    /* 184 */ v->dm[0xddf] = r[12];
    /* 185 */ r[12] = flags(v, r[14]);
    /* 186 */ r[20] = 0x0u;
    /* 187 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 188 */ v->dm[0xde5] = r[11];
    /* 189 */ v->dm[0xdfb] = r[14];
    /* 18a */ v->dm[0xdd8] = r[20];
    /* 18b */ take = !v->lt;
    v->dm[0xdd9] = r[20];
    v->dm[0xde0] = r[2];
    if (take)
        goto L192;
    /* 18e */ r[20] = v->dm[0xdfb];
    /* 18f */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L193;
L192:;
/* 192 */
L193:;
    /* 193 */ r[2] = 0x40000u;
    /* 194 */ r[36] = v->dm[0xdfb];
    /* 195 */ r[19] = v->dm[0xdef];
    /* 196 */ {
        U value = r[36];
        r[0] = value;
    }
    /* 197 */ r[0] = flags(v, r[0] + 1);
    /* 198 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)r[0] == (int32_t)r[2];
        v->lt = (int32_t)r[0] < (int32_t)r[2];
        r[12] = *p;
    }
    /* 199 */ r[8] = v->dm[0xdd4];
    /* 19a */ r[12] = rounded(fp(r[12]) * fp(r[8]));
    /* 19b */ take = v->lt;
    v->dm[0xde8] = r[12];
    v->dm[0xdfb] = r[0];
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
    /* 1a4 */ r[0] = v->dm[0xdd5];
    /* 1a5 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 1a6 */ {
        U value = r[36];
        r[8] = rounded(fp(r[8]) * fp(r[0]));
        r[0] = value;
    }
    /* 1a7 */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 1a8 */ r[0] = flags(v, r[0] + 1);
    /* 1a9 */ v->z = (int32_t)r[0] == (int32_t)r[2];
    v->lt = (int32_t)r[0] < (int32_t)r[2];
    /* 1aa */ take = v->lt;
    v->dm[0xde8] = r[12];
    v->dm[0xdfb] = r[0];
    if (take)
        goto L1b1;
    /* 1ad */ r[20] = v->dm[0xdfb];
    /* 1ae */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L1b2;
L1b1:;
/* 1b1 */
L1b2:;
    /* 1b2 */ r[15] = v->dm[0xe0c];
    /* 1b3 */ r[0] = v->dm[0xde8];
    /* 1b4 */ r[13] = 0x40000000u;
    /* 1b5 */ r[36] = v->dm[0xdfb];
    /* 1b6 */ r[12] = v->dm[0xdd6];
    /* 1b7 */ r[4] = v->dm[0xde0];
    /* 1b8 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 1b9 */ r[12] = rounded(fp(r[8]) * fp(r[12]));
    /* 1ba */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[12])));
    /* 1bb */ r[12] = rounded(fp(r[4]) * fp(r[15]));
    /* 1bc */ r[36] = v->dm[0xdfc];
    /* 1bd */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 1be */ r[12] = rounded(fp(r[15]) * fp(r[0]));
    /* 1bf */ v->dm[0xde8] = r[0];
    /* 1c0 */ r[0] = flags(v, rounded(fp(r[4]) - fp(r[12])));
    /* 1c1 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[0];
    }
    /* 1c2 */ r[0] = v->dm[0xe34];
    /* 1c3 */ r[0] = flags(v, rounded((float)(int32_t)r[0]));
    /* 1c4 */ r[12] = v->dm[0xdfc];
    /* 1c5 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 1c6 */ r[8] = v->dm[0xe40];
    /* 1c7 */ r[0] = rounded(fp(r[8]) * fp(r[0]));
    /* 1c8 */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 1c9 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[13])));
    /* 1ca */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 1cb */ v->dm[0xdfc] = r[0];
    /* 1cc */ r[0] = flags(v, r[0]);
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
    /* 1d9 */ r[0] = v->dm[0xe21];
    /* 1da */ r[0] = flags(v, rounded((float)(int32_t)r[0]));
    /* 1db */ r[12] = v->dm[0xdfc];
    /* 1dc */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 1dd */ r[3] = v->dm[0xe40];
    /* 1de */ r[0] = rounded(fp(r[3]) * fp(r[0]));
    /* 1df */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 1e0 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 1e1 */ r[0] = flags(v, r[0]);
    /* 1e2 */ v->dm[0xdfb] = r[0];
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
    /* 1e9 */ r[0] = v->dm[0xdd8];
    /* 1ea */ r[36] = v->dm[0xdfb];
    /* 1eb */ r[19] = v->dm[0xdef];
    /* 1ec */ r[8] = v->dm[0xe25];
    /* 1ed */ r[8] = flags(v, rounded((float)(int32_t)r[8]));
    /* 1ee */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[3]) * fp(r[8]));
        r[4] = *p;
    }
    /* 1ef */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[4])));
    /* 1f0 */ v->dm[0xdd8] = r[0];
    /* 1f1 */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 1f2 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 1f3 */ r[0] = flags(v, r[0]);
    /* 1f4 */ v->dm[0xdfb] = r[0];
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
    /* 1fb */ r[0] = v->dm[0xdd9];
    /* 1fc */ r[36] = v->dm[0xdfb];
    /* 1fd */ r[8] = v->dm[0xe26];
    /* 1fe */ r[8] = flags(v, rounded((float)(int32_t)r[8]));
    /* 1ff */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[3]) * fp(r[8]));
        r[4] = *p;
    }
    /* 200 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[4])));
    /* 201 */ v->dm[0xdd9] = r[0];
    /* 202 */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 203 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 204 */ r[0] = flags(v, r[0]);
    /* 205 */ v->dm[0xdfb] = r[0];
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
    /* 20c */ r[0] = v->dm[0xdd9];
    /* 20d */ r[36] = v->dm[0xdfb];
    /* 20e */ r[8] = v->dm[0xe27];
    /* 20f */ r[8] = flags(v, rounded((float)(int32_t)r[8]));
    /* 210 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[3]) * fp(r[8]));
        r[4] = *p;
    }
    /* 211 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[4])));
    /* 212 */ v->dm[0xdd9] = r[0];
    /* 213 */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 214 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 215 */ r[0] = flags(v, r[0]);
    /* 216 */ v->dm[0xdfb] = r[0];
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
    /* 21d */ r[0] = v->dm[0xdd9];
    /* 21e */ r[36] = v->dm[0xdfb];
    /* 21f */ r[8] = v->dm[0xe36];
    /* 220 */ r[8] = flags(v, rounded((float)(int32_t)r[8]));
    /* 221 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[3]) * fp(r[8]));
        r[4] = *p;
    }
    /* 222 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 223 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[4])));
    /* 224 */ v->dm[0xdd9] = r[0];
    /* 225 */ r[0] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 226 */ r[0] = flags(v, r[0]);
    /* 227 */ v->dm[0xdfb] = r[0];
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
    /* 22f */ r[0] = v->dm[0xe11];
    /* 230 */ r[12] = v->dm[0xe14];
    /* 231 */ r[8] = v->dm[0xe22];
    /* 232 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[14] = rounded(fp(r[12]) * fp(r[0]));
        r[0] = *p;
    }
    /* 233 */ r[15] = v->dm[0xddf];
    /* 234 */ {
        U value = r[36];
        r[4] = flags(v, rounded((float)(int32_t)r[8]));
        r[8] = value;
    }
    /* 235 */ r[15] = flags(v, rounded(fp(r[15]) + fp(r[0])));
    /* 236 */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 237 */ r[8] = flags(v, rounded((float)(int32_t)r[8]));
    /* 238 */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 239 */ r[0] = rounded(fp(r[0]) * fp(r[15]));
    /* 23a */ r[0] = flags(v, rounded(fp(r[14]) + fp(r[0])));
    /* 23b */ r[12] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 23c */ r[11] = v->dm[0xe0e];
    /* 23d */ r[12] = flags(v, r[12]);
    /* 23e */ r[4] = rounded(fp(r[0]) * fp(r[11]));
    /* 23f */ v->dm[0xdfc] = r[36];
    /* 240 */ v->dm[0xe11] = r[0];
    /* 241 */ take = !v->lt;
    v->dm[0xdfb] = r[12];
    v->dm[0xdea] = r[4];
    if (take)
        goto L248;
    /* 244 */ r[20] = v->dm[0xdfb];
    /* 245 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L249;
L248:;
/* 248 */
L249:;
    /* 249 */ r[0] = v->dm[0xdd8];
    /* 24a */ r[33] = v->dm[0xdfb];
    /* 24b */ r[12] = v->dm[0xe23];
    /* 24c */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 24d */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[3]) * fp(r[12]));
        r[4] = *p;
    }
    /* 24e */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[4])));
    /* 24f */ v->dm[0xdd8] = r[0];
    /* 250 */ r[0] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 251 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 252 */ r[0] = flags(v, r[0]);
    /* 253 */ v->dm[0xdfb] = r[0];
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
    /* 25a */ r[0] = v->dm[0xdd8];
    /* 25b */ r[33] = v->dm[0xdfb];
    /* 25c */ r[12] = v->dm[0xe28];
    /* 25d */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 25e */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[3]) * fp(r[12]));
        r[4] = *p;
    }
    /* 25f */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[4])));
    /* 260 */ v->dm[0xdd8] = r[0];
    /* 261 */ r[0] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 262 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 263 */ r[0] = flags(v, r[0]);
    /* 264 */ v->dm[0xdfb] = r[0];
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
    /* 26b */ r[0] = v->dm[0xe43];
    /* 26c */ r[0] = flags(v, rounded(fp(r[10]) - fp(r[0])));
    /* 26d */ r[12] = v->dm[0xe17];
    /* 26e */ r[0] = rounded(fp(r[12]) * fp(r[0]));
    /* 26f */ r[14] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 270 */ r[15] = flags(v, rounded((float)(int32_t)r[14]));
    /* 271 */ r[4] = v->dm[0xe35];
    /* 272 */ r[11] = v->dm[0xdd9];
    /* 273 */ r[33] = v->dm[0xdfb];
    /* 274 */ r[12] = flags(v, rounded(fp(r[0]) - fp(r[15])));
    /* 275 */ r[4] = flags(v, rounded((float)(int32_t)r[4]));
    /* 276 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[10]) - fp(r[12]));
            r[12] = rounded(fp(r[3]) * fp(r[4]));
            r[3] = flags(v, sum);
        }
        r[4] = *p;
    }
    /* 277 */ r[4] = flags(v, rounded(fp(r[11]) - fp(r[4])));
    /* 278 */ v->dm[0xde5] = r[0];
    /* 279 */ v->dm[0xde6] = r[14];
    /* 27a */ v->dm[0xdd9] = r[4];
    /* 27b */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[4] = rounded(fp(r[3]) * fp(r[6]));
        r[8] = flags(v, sum);
    }
    /* 27c */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[12] = rounded(fp(r[3]) * fp(r[7]));
        r[0] = flags(v, sum);
    }
    /* 27d */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 27e */ r[4] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 27f */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[5]));
        r[0] = flags(v, sum);
    }
    /* 280 */ v->dm[0xde7] = r[3];
    /* 281 */ v->dm[0xdfb] = r[4];
    /* 282 */ r[8] = rounded(fp(r[3]) * fp(r[3]));
    /* 283 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 284 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[3])));
    /* 285 */ r[4] = flags(v, r[4]);
    /* 286 */ v->dm[0xdd6] = r[0];
    /* 287 */ v->dm[0xdd5] = r[12];
    /* 288 */ take = !v->lt;
    r[0] = rounded(fp(r[8]) * fp(r[6]));
    v->dm[0xdd4] = r[0];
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
        r[0] = value;
    }
    /* 292 */ r[0] = flags(v, r[0] + 1);
    /* 293 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)r[0] == (int32_t)r[2];
        v->lt = (int32_t)r[0] < (int32_t)r[2];
        r[12] = *p;
    }
    /* 294 */ r[8] = v->dm[0xdd4];
    /* 295 */ r[12] = rounded(fp(r[12]) * fp(r[8]));
    /* 296 */ take = v->lt;
    v->dm[0xde8] = r[12];
    v->dm[0xdfb] = r[0];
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
    /* 29f */ r[0] = v->dm[0xdd5];
    /* 2a0 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 2a1 */ {
        U value = r[33];
        r[8] = rounded(fp(r[8]) * fp(r[0]));
        r[0] = value;
    }
    /* 2a2 */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 2a3 */ r[0] = flags(v, r[0] + 1);
    /* 2a4 */ v->z = (int32_t)r[0] == (int32_t)r[2];
    v->lt = (int32_t)r[0] < (int32_t)r[2];
    /* 2a5 */ take = v->lt;
    v->dm[0xde8] = r[12];
    v->dm[0xdfb] = r[0];
    if (take)
        goto L2ac;
    /* 2a8 */ r[20] = v->dm[0xdfb];
    /* 2a9 */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L2ad;
L2ac:;
/* 2ac */
L2ad:;
    /* 2ad */ r[0] = v->dm[0xe0d];
    /* 2ae */ r[8] = v->dm[0xde8];
    /* 2af */ r[33] = v->dm[0xdfb];
    /* 2b0 */ r[12] = v->dm[0xdd6];
    /* 2b1 */ r[4] = v->dm[0xdea];
    /* 2b2 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 2b3 */ r[12] = rounded(fp(r[15]) * fp(r[12]));
    /* 2b4 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 2b5 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[8])));
    /* 2b6 */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 2b7 */ v->dm[0xde8] = r[12];
    /* 2b8 */ r[0] = flags(v, rounded(fp(r[4]) + fp(r[0])));
    /* 2b9 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[0];
    }
    /* 2ba */ r[0] = v->dm[0xe35];
    /* 2bb */ r[0] = flags(v, rounded((float)(int32_t)r[0]));
    /* 2bc */ r[12] = v->dm[0xdfc];
    /* 2bd */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 2be */ r[8] = v->dm[0xe40];
    /* 2bf */ r[0] = rounded(fp(r[8]) * fp(r[0]));
    /* 2c0 */ r[0] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 2c1 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[13])));
    /* 2c2 */ r[0] = flags(v, fix_signed(truncf(fp(r[0]))));
    /* 2c3 */ v->dm[0xdfc] = r[0];
    /* 2c4 */ r[0] = flags(v, r[0]);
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
    /* 2d1 */ r[0] = v->dm[0xe24];
    /* 2d2 */ r[12] = flags(v, rounded((float)(int32_t)r[0]));
    /* 2d3 */ r[0] = v->dm[0xdfc];
    /* 2d4 */ r[8] = flags(v, rounded((float)(int32_t)r[0]));
    /* 2d5 */ r[0] = v->dm[0xe40];
    /* 2d6 */ r[12] = rounded(fp(r[0]) * fp(r[12]));
    /* 2d7 */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 2d8 */ r[12] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 2d9 */ r[12] = flags(v, r[12]);
    /* 2da */ v->dm[0xdfb] = r[12];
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
    /* 2e1 */ r[12] = v->dm[0xdd8];
    /* 2e2 */ r[36] = v->dm[0xdfb];
    /* 2e3 */ r[19] = v->dm[0xdef];
    /* 2e4 */ r[4] = v->dm[0xe29];
    /* 2e5 */ r[4] = flags(v, rounded((float)(int32_t)r[4]));
    /* 2e6 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[4] = rounded(fp(r[0]) * fp(r[4]));
        r[15] = *p;
    }
    /* 2e7 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[15])));
    /* 2e8 */ v->dm[0xdd8] = r[12];
    /* 2e9 */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    /* 2ea */ r[12] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 2eb */ r[12] = flags(v, r[12]);
    /* 2ec */ v->dm[0xdfb] = r[12];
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
    /* 2f3 */ r[12] = v->dm[0xdd9];
    /* 2f4 */ r[36] = v->dm[0xdfb];
    /* 2f5 */ r[4] = v->dm[0xe2a];
    /* 2f6 */ r[4] = flags(v, rounded((float)(int32_t)r[4]));
    /* 2f7 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[4] = rounded(fp(r[0]) * fp(r[4]));
        r[15] = *p;
    }
    /* 2f8 */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[15])));
    /* 2f9 */ v->dm[0xdd9] = r[12];
    /* 2fa */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    /* 2fb */ r[12] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 2fc */ r[12] = flags(v, r[12]);
    /* 2fd */ v->dm[0xdfb] = r[12];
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
    /* 304 */ r[4] = v->dm[0xdd9];
    /* 305 */ r[36] = v->dm[0xdfb];
    /* 306 */ r[12] = v->dm[0xe37];
    /* 307 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 308 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[3] = *p;
    }
    /* 309 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[6]));
        r[12] = flags(v, sum);
    }
    /* 30a */ r[8] = flags(v, rounded(fp(r[4]) - fp(r[8])));
    /* 30b */ r[12] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 30c */ r[12] = flags(v, r[12]);
    /* 30d */ take = !v->lt;
    v->dm[0xdd9] = r[8];
    v->dm[0xdfb] = r[12];
    if (take)
        goto L314;
    /* 310 */ r[20] = v->dm[0xdfb];
    /* 311 */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L315;
L314:;
/* 314 */
L315:;
    /* 315 */ r[12] = v->dm[0xe44];
    /* 316 */ r[36] = v->dm[0xdfb];
    /* 317 */ r[1] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 318 */ r[12] = v->dm[0xe18];
    /* 319 */ {
        U value = r[36];
        r[8] = rounded(fp(r[12]) * fp(r[1]));
        r[1] = value;
    }
    /* 31a */ r[4] = v->dm[0xe38];
    /* 31b */ r[15] = flags(v, fix_signed(truncf(fp(r[8]))));
    /* 31c */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[11] = flags(v, rounded((float)(int32_t)r[1]));
        r[1] = *p;
    }
    /* 31d */ r[4] = flags(v, rounded((float)(int32_t)r[4]));
    /* 31e */ r[12] = flags(v, rounded((float)(int32_t)r[15]));
    /* 31f */ v->dm[0xde6] = r[15];
    /* 320 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[15] = rounded(fp(r[0]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 321 */ r[0] = flags(v, rounded(fp(r[10]) - fp(r[0])));
    /* 322 */ v->dm[0xde5] = r[8];
    /* 323 */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[4] = rounded(fp(r[0]) * fp(r[6]));
        r[8] = flags(v, sum);
    }
    /* 324 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 325 */ r[15] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 326 */ r[4] = v->dm[0xe0e];
    /* 327 */ r[12] = rounded(fp(r[0]) * fp(r[7]));
    /* 328 */ v->dm[0xdea] = r[1];
    /* 329 */ v->dm[0xde2] = r[1];
    /* 32a */ r[14] = v->dm[0xddf];
    /* 32b */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[1] = rounded(fp(r[1]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 32c */ r[4] = flags(v, rounded(fp(r[1]) + fp(r[14])));
    /* 32d */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[0]) * fp(r[5]));
        r[1] = flags(v, sum);
    }
    /* 32e */ v->dm[0xdd6] = r[1];
    /* 32f */ r[1] = rounded(fp(r[0]) * fp(r[0]));
    /* 330 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[1])));
    /* 331 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 332 */ r[1] = rounded(fp(r[1]) * fp(r[6]));
    /* 333 */ v->dm[0xdd4] = r[1];
    /* 334 */ r[1] = flags(v, r[15]);
    /* 335 */ r[1] = v->dm[0xdff];
    /* 336 */ r[1] = rounded(fp(r[4]) * fp(r[1]));
    /* 337 */ v->dm[0xdfc] = r[36];
    /* 338 */ v->dm[0xde7] = r[0];
    /* 339 */ v->dm[0xdfb] = r[15];
    /* 33a */ take = !v->lt;
    v->dm[0xdd5] = r[12];
    v->dm[0xde1] = r[1];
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
        r[1] = value;
    }
    /* 344 */ r[1] = flags(v, r[1] + 1);
    /* 345 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)r[1] == (int32_t)r[2];
        v->lt = (int32_t)r[1] < (int32_t)r[2];
        r[0] = *p;
    }
    /* 346 */ r[12] = v->dm[0xdd4];
    /* 347 */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 348 */ take = v->lt;
    v->dm[0xde8] = r[0];
    v->dm[0xdfb] = r[1];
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
    /* 351 */ r[1] = v->dm[0xdd5];
    /* 352 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 353 */ {
        U value = r[33];
        r[12] = rounded(fp(r[12]) * fp(r[1]));
        r[1] = value;
    }
    /* 354 */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 355 */ r[1] = flags(v, r[1] + 1);
    /* 356 */ v->z = (int32_t)r[1] == (int32_t)r[2];
    v->lt = (int32_t)r[1] < (int32_t)r[2];
    /* 357 */ take = v->lt;
    v->dm[0xde8] = r[0];
    v->dm[0xdfb] = r[1];
    if (take)
        goto L35e;
    /* 35a */ r[20] = v->dm[0xdfb];
    /* 35b */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L35f;
L35e:;
/* 35e */
L35f:;
    /* 35f */ r[0] = v->dm[0xe0c];
    /* 360 */ r[8] = v->dm[0xde8];
    /* 361 */ r[33] = v->dm[0xdfb];
    /* 362 */ r[1] = v->dm[0xdd6];
    /* 363 */ r[4] = v->dm[0xde1];
    /* 364 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 365 */ r[12] = rounded(fp(r[12]) * fp(r[1]));
    /* 366 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[0]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 367 */ r[1] = flags(v, rounded(fp(r[12]) + fp(r[1])));
    /* 368 */ r[0] = rounded(fp(r[0]) * fp(r[1]));
    /* 369 */ v->dm[0xde8] = r[1];
    /* 36a */ r[1] = flags(v, rounded(fp(r[4]) - fp(r[0])));
    /* 36b */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 36c */ r[1] = v->dm[0xe38];
    /* 36d */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 36e */ r[0] = v->dm[0xdfc];
    /* 36f */ r[0] = flags(v, rounded((float)(int32_t)r[0]));
    /* 370 */ r[12] = v->dm[0xe40];
    /* 371 */ r[1] = rounded(fp(r[12]) * fp(r[1]));
    /* 372 */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 373 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[13])));
    /* 374 */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 375 */ v->dm[0xdfc] = r[1];
    /* 376 */ r[1] = flags(v, r[1]);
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
    /* 383 */ r[1] = v->dm[0xe1b];
    /* 384 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 385 */ r[0] = v->dm[0xdfc];
    /* 386 */ r[8] = flags(v, rounded((float)(int32_t)r[0]));
    /* 387 */ r[0] = v->dm[0xe40];
    /* 388 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 389 */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[1])));
    /* 38a */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 38b */ r[1] = flags(v, r[1]);
    /* 38c */ v->dm[0xdfb] = r[1];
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
    /* 393 */ r[1] = v->dm[0xdd8];
    /* 394 */ r[36] = v->dm[0xdfb];
    /* 395 */ r[19] = v->dm[0xdef];
    /* 396 */ r[12] = v->dm[0xe1c];
    /* 397 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 398 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[4] = *p;
    }
    /* 399 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[4])));
    /* 39a */ v->dm[0xdd8] = r[1];
    /* 39b */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 39c */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 39d */ r[1] = flags(v, r[1]);
    /* 39e */ v->dm[0xdfb] = r[1];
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
    /* 3a5 */ r[1] = v->dm[0xdd8];
    /* 3a6 */ r[36] = v->dm[0xdfb];
    /* 3a7 */ r[12] = v->dm[0xe1d];
    /* 3a8 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 3a9 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[4] = *p;
    }
    /* 3aa */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[4])));
    /* 3ab */ v->dm[0xdd8] = r[1];
    /* 3ac */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 3ad */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 3ae */ r[1] = flags(v, r[1]);
    /* 3af */ v->dm[0xdfb] = r[1];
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
    /* 3b6 */ r[1] = v->dm[0xdd8];
    /* 3b7 */ r[36] = v->dm[0xdfb];
    /* 3b8 */ r[12] = v->dm[0xe2b];
    /* 3b9 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 3ba */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[4] = *p;
    }
    /* 3bb */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[4])));
    /* 3bc */ v->dm[0xdd8] = r[1];
    /* 3bd */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 3be */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 3bf */ r[1] = flags(v, r[1]);
    /* 3c0 */ v->dm[0xdfb] = r[1];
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
    /* 3c7 */ r[1] = v->dm[0xdd9];
    /* 3c8 */ r[36] = v->dm[0xdfb];
    /* 3c9 */ r[12] = v->dm[0xe3a];
    /* 3ca */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 3cb */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[4] = *p;
    }
    /* 3cc */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 3cd */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[4])));
    /* 3ce */ v->dm[0xdd9] = r[1];
    /* 3cf */ r[1] = flags(v, fix_signed(truncf(fp(r[12]))));
    /* 3d0 */ r[1] = flags(v, r[1]);
    /* 3d1 */ v->dm[0xdfb] = r[1];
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
    /* 3d9 */ r[12] = v->dm[0xe12];
    /* 3da */ r[15] = v->dm[0xe14];
    /* 3db */ r[8] = v->dm[0xe1e];
    /* 3dc */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[14] = rounded(fp(r[15]) * fp(r[12]));
        r[12] = *p;
    }
    /* 3dd */ r[1] = v->dm[0xddf];
    /* 3de */ {
        U value = r[36];
        r[4] = flags(v, rounded((float)(int32_t)r[8]));
        r[8] = value;
    }
    /* 3df */ r[12] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 3e0 */ {
        U sum = rounded(fp(r[10]) - fp(r[15]));
        r[15] = rounded(fp(r[0]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 3e1 */ r[8] = flags(v, rounded((float)(int32_t)r[8]));
    /* 3e2 */ r[12] = rounded(fp(r[1]) * fp(r[12]));
    /* 3e3 */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 3e4 */ r[12] = flags(v, rounded(fp(r[14]) + fp(r[12])));
    /* 3e5 */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 3e6 */ r[11] = v->dm[0xe0e];
    /* 3e7 */ r[1] = flags(v, r[1]);
    /* 3e8 */ r[4] = rounded(fp(r[12]) * fp(r[11]));
    /* 3e9 */ v->dm[0xdfc] = r[36];
    /* 3ea */ v->dm[0xe12] = r[12];
    /* 3eb */ take = !v->lt;
    v->dm[0xdfb] = r[1];
    v->dm[0xdea] = r[4];
    if (take)
        goto L3f2;
    /* 3ee */ r[20] = v->dm[0xdfb];
    /* 3ef */ r[20] += 0x40000u;
    v->dm[0xdfb] = r[20];
    goto L3f3;
L3f2:;
/* 3f2 */
L3f3:;
    /* 3f3 */ r[1] = v->dm[0xdd8];
    /* 3f4 */ r[33] = v->dm[0xdfb];
    /* 3f5 */ r[12] = v->dm[0xe2c];
    /* 3f6 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 3f7 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[4] = *p;
    }
    /* 3f8 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[4])));
    /* 3f9 */ v->dm[0xdd8] = r[1];
    /* 3fa */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 3fb */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 3fc */ r[1] = flags(v, r[1]);
    /* 3fd */ v->dm[0xdfb] = r[1];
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
    /* 404 */ r[1] = v->dm[0xdd9];
    /* 405 */ r[33] = v->dm[0xdfb];
    /* 406 */ r[12] = v->dm[0xe2d];
    /* 407 */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 408 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[0]) * fp(r[12]));
        r[4] = *p;
    }
    /* 409 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[4])));
    /* 40a */ v->dm[0xdd9] = r[1];
    /* 40b */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 40c */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 40d */ r[1] = flags(v, r[1]);
    /* 40e */ v->dm[0xdfb] = r[1];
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
    /* 415 */ r[1] = v->dm[0xe44];
    /* 416 */ r[1] = flags(v, rounded(fp(r[10]) - fp(r[1])));
    /* 417 */ r[12] = v->dm[0xe18];
    /* 418 */ r[14] = rounded(fp(r[12]) * fp(r[1]));
    /* 419 */ r[1] = flags(v, fix_signed(truncf(fp(r[14]))));
    /* 41a */ r[15] = flags(v, rounded((float)(int32_t)r[1]));
    /* 41b */ r[4] = v->dm[0xe39];
    /* 41c */ r[11] = v->dm[0xdd9];
    /* 41d */ r[33] = v->dm[0xdfb];
    /* 41e */ r[12] = flags(v, rounded(fp(r[14]) - fp(r[15])));
    /* 41f */ r[4] = flags(v, rounded((float)(int32_t)r[4]));
    /* 420 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[10]) - fp(r[12]));
            r[12] = rounded(fp(r[0]) * fp(r[4]));
            r[0] = flags(v, sum);
        }
        r[4] = *p;
    }
    /* 421 */ r[4] = flags(v, rounded(fp(r[11]) - fp(r[4])));
    /* 422 */ v->dm[0xde5] = r[14];
    /* 423 */ v->dm[0xde6] = r[1];
    /* 424 */ v->dm[0xdd9] = r[4];
    /* 425 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[4] = rounded(fp(r[0]) * fp(r[6]));
        r[8] = flags(v, sum);
    }
    /* 426 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[12] = rounded(fp(r[0]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 427 */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 428 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[5]));
        r[12] = flags(v, sum);
    }
    /* 429 */ r[1] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 42a */ v->dm[0xde7] = r[0];
    /* 42b */ v->dm[0xdfb] = r[1];
    /* 42c */ r[4] = rounded(fp(r[0]) * fp(r[0]));
    /* 42d */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    /* 42e */ r[0] = flags(v, rounded(fp(r[4]) - fp(r[0])));
    /* 42f */ r[1] = flags(v, r[1]);
    /* 430 */ v->dm[0xdd6] = r[12];
    /* 431 */ v->dm[0xdd5] = r[8];
    /* 432 */ take = !v->lt;
    r[1] = rounded(fp(r[0]) * fp(r[6]));
    v->dm[0xdd4] = r[1];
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
        r[1] = value;
    }
    /* 43c */ r[1] = flags(v, r[1] + 1);
    /* 43d */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        v->z = (int32_t)r[1] == (int32_t)r[2];
        v->lt = (int32_t)r[1] < (int32_t)r[2];
        r[0] = *p;
    }
    /* 43e */ r[12] = v->dm[0xdd4];
    /* 43f */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 440 */ take = v->lt;
    v->dm[0xde8] = r[0];
    v->dm[0xdfb] = r[1];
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
    /* 449 */ r[1] = v->dm[0xdd5];
    /* 44a */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 44b */ {
        U value = r[33];
        r[12] = rounded(fp(r[12]) * fp(r[1]));
        r[1] = value;
    }
    /* 44c */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 44d */ r[1] = flags(v, r[1] + 1);
    /* 44e */ v->z = (int32_t)r[1] == (int32_t)r[2];
    v->lt = (int32_t)r[1] < (int32_t)r[2];
    /* 44f */ take = v->lt;
    v->dm[0xde8] = r[0];
    v->dm[0xdfb] = r[1];
    if (take)
        goto L456;
    /* 452 */ r[20] = v->dm[0xdfb];
    /* 453 */ r[20] += 0xfffc0000u;
    v->dm[0xdfb] = r[20];
    goto L457;
L456:;
/* 456 */
L457:;
    /* 457 */ r[0] = v->dm[0xe0d];
    /* 458 */ r[8] = v->dm[0xde8];
    /* 459 */ r[33] = v->dm[0xdfb];
    /* 45a */ r[2] = v->dm[0xdd6];
    /* 45b */ r[4] = v->dm[0xdea];
    /* 45c */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 45d */ r[12] = rounded(fp(r[1]) * fp(r[2]));
    /* 45e */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[0]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 45f */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 460 */ r[1] = rounded(fp(r[0]) * fp(r[2]));
    /* 461 */ v->dm[0xde8] = r[2];
    /* 462 */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[1])));
    /* 463 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 464 */ r[2] = v->dm[0xe39];
    /* 465 */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 466 */ r[1] = v->dm[0xdfc];
    /* 467 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 468 */ r[0] = v->dm[0xe40];
    /* 469 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 46a */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 46b */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[13])));
    /* 46c */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 46d */ v->dm[0xdfc] = r[2];
    /* 46e */ r[2] = flags(v, r[2]);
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
    /* 47b */ r[2] = v->dm[0xe1f];
    /* 47c */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 47d */ r[1] = v->dm[0xdfc];
    /* 47e */ r[8] = flags(v, rounded((float)(int32_t)r[1]));
    /* 47f */ r[12] = v->dm[0xe40];
    /* 480 */ r[2] = rounded(fp(r[12]) * fp(r[2]));
    /* 481 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 482 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 483 */ r[2] = flags(v, r[2]);
    /* 484 */ v->dm[0xdfb] = r[2];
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
    /* 48b */ r[2] = v->dm[0xdd8];
    /* 48c */ r[36] = v->dm[0xdfb];
    /* 48d */ r[19] = v->dm[0xdef];
    /* 48e */ r[1] = v->dm[0xe20];
    /* 48f */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 490 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[12]) * fp(r[1]));
        r[0] = *p;
    }
    /* 491 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 492 */ v->dm[0xdd8] = r[2];
    /* 493 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[1])));
    /* 494 */ r[2] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 495 */ r[2] = flags(v, r[2]);
    /* 496 */ v->dm[0xdfb] = r[2];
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
    /* 49d */ r[2] = v->dm[0xdd8];
    /* 49e */ r[36] = v->dm[0xdfb];
    /* 49f */ r[1] = v->dm[0xe2e];
    /* 4a0 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 4a1 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[15] = rounded(fp(r[12]) * fp(r[1]));
        r[1] = *p;
    }
    /* 4a2 */ {
        U sum = rounded(fp(r[8]) - fp(r[15]));
        r[0] = rounded(fp(r[1]) * fp(r[6]));
        r[1] = flags(v, sum);
    }
    /* 4a3 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 4a4 */ v->dm[0xdd8] = r[2];
    /* 4a5 */ r[2] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 4a6 */ r[2] = flags(v, r[2]);
    /* 4a7 */ v->dm[0xdfb] = r[2];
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
    /* 4ae */ r[2] = v->dm[0xdd9];
    /* 4af */ r[36] = v->dm[0xdfb];
    /* 4b0 */ r[1] = v->dm[0xe3b];
    /* 4b1 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 4b2 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[12]) * fp(r[1]));
        r[0] = *p;
    }
    /* 4b3 */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[1])));
    /* 4b4 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 4b5 */ v->dm[0xdd9] = r[2];
    /* 4b6 */ r[2] = flags(v, fix_signed(truncf(fp(r[1]))));
    /* 4b7 */ r[2] = flags(v, r[2]);
    /* 4b8 */ v->dm[0xdfb] = r[2];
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
        r[2] = *p;
    }
    /* 4c1 */ v->dm[0xde3] = r[2];
    /* 4c2 */ v->dm[0xdea] = r[2];
L4c3:;
    /* 4c3 */ r[2] = v->dm[0xdd8];
    /* 4c4 */ r[1] = 0x3e2c0831u;
    /* 4c5 */ r[0] = v->dm[0xdf3];
    /* 4c6 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 4c7 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 4c8 */ r[0] = v->dm[0xdff];
    /* 4c9 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 4ca */ {
        U addr = r[21] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 4cb */ r[0] = v->dm[0xdd9];
    /* 4cc */ {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[0]) * fp(r[1]));
        r[2] = *p;
    }
    /* 4cd */ r[0] = v->dm[0xdf3];
    /* 4ce */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 4cf */ r[0] = v->dm[0xdff];
    /* 4d0 */ r[2] = flags(v, r[2] - 1);
    /* 4d1 */ take = !v->z;
    {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[1] = rounded(fp(r[1]) * fp(r[0]));
    }
    {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[21] += r[35];
    }
    if (take)
        goto L85;
L4d4:;
    /* 4d4 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[33] = *p;
    }
    /* 4d5 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 4d6 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 4d7 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 4d8 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 4d9 */ {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 4da */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 4db */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 4dc */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 4dd */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 4de */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 4df */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 4e0 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 4e1 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 4e2 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 4e3 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 4e4 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 4e5 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 4e6 */ v->pc = 1256;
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
    /* 4fa */ r[4] = v->dm[0xdfa];
    /* 4fb */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0x4fd;
    bank_call(v, 0x937ab);
    r[23]++;
    /* 4fe */ r[4] = v->dm[0xdf9];
    /* 4ff */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0x501;
    bank_call(v, 0x93768);
    r[23]++;
    /* 502 */ r[20] = v->dm[0xe41];
    v->dm[0xe42] = r[20];
    goto L4c3;
}
