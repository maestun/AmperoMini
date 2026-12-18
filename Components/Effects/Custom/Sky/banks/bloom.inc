/* Exported by Twelve Study tools/export_sky.py */

/* C01C4..C01FC and C0202..C023A. Two cascades of eight all-pass stages.
   Bank addresses count words. Keep the final register values for the next block. */
static inline void bloom_diffuse(VM *v, U offsets, U fractions, U lengths, U base_reg) {
    U *d = v->dm, *r = v->reg;
    const U capacity = d[0x1da], base = d[0x1aa], gain = r[7];
    r[base_reg] = base;
    for (unsigned stage = 0; stage < 8; stage++) {
        U cursor = d[0x1e2];
        U tap = cursor - next_word(v, offsets);
        if ((int32_t)tap < 0)
            tap += capacity;
        U adjacent = tap + 1;
        if (adjacent >= capacity)
            adjacent -= capacity;
        U fraction = next_word(v, fractions);
        U left = *bank_mem(v, base + tap), right = *bank_mem(v, base + adjacent);
        U delayed = add32(mul32(left, fraction), mul32(right, sub32(r[11], fraction)));
        U input = d[0x17c], feedback = mul32(input, gain);
        U output = sub32(delayed, feedback);
        *bank_mem(v, base + cursor) = add32(input, mul32(output, gain));
        U next = cursor - d[0x1b4] * next_word(v, lengths) + r[1];
        r[0] = cursor;
        if ((int32_t)next < 0) {
            next += capacity;
            r[0] = capacity;
        }
        d[0x1e1] = adjacent;
        d[0x1e2] = flags(v, next);
        d[0x180] = d[0x17c] = output;
        r[2] = next;
        r[4] = feedback;
        r[8] = right;
        r[12] = input;
        r[36] = output;
    }
}

/* C025B..C0279. Undo the pipeline across eight SIMD pairs. Each delay
   produces one integer offset, a complementary fraction and three weights.
   Keep the separate operations of C026A/C026E (old parallel operands). */
static inline void bloom_interpolate(VM *v) {
    U *r = v->reg;
    const U phases = r[20] + 7, offsets = r[21], fractions = r[44];
    const U first = r[25], middle = r[24], last = r[43];
    for (U lane = 0; lane < 2; ++lane) {
        U *a = lane ? v->other : r;
        U index = a[10], stride = *bank_mem(v, r[22] - 6 + lane);
        for (U j = lane; j < 16; j += 2) {
            U address = phases + lane;
            if (j >= 2) {
                if (!lane)
                    r[36] = index;
                address = r[27] + index;
                index += stride;
            }
            U phase = *bank_mem(v, address);
            U delay = mul32(a[2], add32(phase, a[14]));
            U whole = fix_signed(truncf(fp(delay)));
            U fraction = sub32(delay, rounded((float)(int32_t)whole));
            U x = sub32(a[11], fraction);
            U square = mul32(x, x);
            U half = mul32(x, a[7]);
            U twice = mul32(x, a[6]);
            U remainder = sub32(a[11], mul32(x, a[5]));
            U w0 = mul32(sub32(square, x), a[7]);
            U w1 = sub32(twice, square);
            U w2 = add32(mul32(x, half), remainder);
            *bank_mem(v, offsets + j) = whole;
            *bank_mem(v, fractions + j) = x;
            *bank_mem(v, first + j) = w0;
            *bank_mem(v, middle + j) = w1;
            *bank_mem(v, last + j) = w2;
            if (j >= 14) {
                *bank_mem(v, r[22] - 8 + lane) = index;
                a[0] = flags(v, w1);
                a[2] = w0;
                a[3] = x;
                a[4] = half;
                a[8] = delay;
                a[9] = a[15] = square;
                a[10] = twice;
                a[12] = remainder;
            }
        }
    }
    r[16] = r[27];
    r[17] = fractions + 16;
    r[18] = middle + 16;
    r[19] = first + 16;
    r[20] = last + 16;
    r[21] = offsets + 16;
}

/* C028F..C02E3 and C02F6..C0348. The banks share the eight lengths,
   feedback gains and output weights. Each has its own modulation offsets
   and three coefficient tables. Read distance and ring allocation differ. */
static void bloom_delay_bank(VM *v, unsigned bank) {
    U *d = v->dm, *r = v->reg;
    const U capacity = d[0x1da], base = d[0x1aa];
    const U scale = bank ? r[8] : d[0x1f5];
    const U spacing = bank ? r[13] : 8;
    const U input = d[0x123 + bank];
    const U offsets = bank ? 20 : 18, last_weights = bank ? 18 : 20;
    const U feedback = bank ? 29 : 26;
    U sum = d[0x20e + bank], cursor = d[0x1e2];
    for (U line = 0; line < 8; ++line) {
        U length = next_word(v, 44);
        U distance = fix_signed(truncf(fp(mul32(rounded((float)(int32_t)length), scale))));
        U tap = cursor - distance + next_word(v, offsets);
        if ((int32_t)tap < 0)
            tap += capacity;
        U middle = tap + 1;
        if (middle >= capacity)
            middle -= capacity;
        U last = middle + 1;
        if (last >= capacity)
            last -= capacity;

        U a = mul32(*bank_mem(v, base + tap), next_word(v, 19));
        U b = mul32(*bank_mem(v, base + middle), next_word(v, 21));
        U c = mul32(next_word(v, last_weights), *bank_mem(v, base + last));
        U delayed = add32(c, add32(b, a));
        U returned = mul32(delayed, next_word(v, feedback));
        *bank_mem(v, base + cursor) = add32(returned, input);

        r[bank ? 36 : 33] = cursor;
        cursor = cursor - length * spacing + r[1];
        if ((int32_t)cursor < 0)
            cursor += capacity;
        d[0x1e1] = last;
        d[0x180] = delayed;
        r[12] = returned;
        r[0] = sum;
        sum = add32(mul32(next_word(v, 27), delayed), sum);
    }
    d[0x1e2] = cursor;
    d[0x20e + bank] = r[2] = flags(v, sum);
    r[bank ? 4 : 8] = capacity;
    r[16] = r[27];
    r[17] = r[44];
}
static SKY_CODE void bloom_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_70, count_18f, count_1a3;
    bank_start(v, IN, OUT, 16);
    /* 001 */ r[23] += 0xffffffe0u;
    /* 002 */ {
        U value = r[33];
        r[2] = value;
    }
    /* 003 */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 004 */ {
        U value = r[34];
        r[2] = value;
    }
    /* 005 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 006 */ {
        U value = r[35];
        r[2] = value;
    }
    /* 007 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 008 */ {
        U value = r[16];
        r[2] = value;
    }
    /* 009 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00a */ {
        U value = r[17];
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[18];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00e */ {
        U value = r[19];
        r[2] = value;
    }
    /* 00f */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 010 */ {
        U value = r[21];
        r[2] = value;
    }
    /* 011 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 012 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 013 */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 014 */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 015 */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 016 */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 017 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 018 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 019 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 01a */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[26];
    }
    /* 01b */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[25];
    }
    /* 01c */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[24];
    }
    /* 01d */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[43];
    }
    /* 01e */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 01f */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 020 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 021 */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 022 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 023 */ r[7] = 0x3b449c00u;
    /* 024 */ r[10] = v->dm[0x1f7];
    /* 025 */ r[14] = v->dm[0x4a4];
    /* 026 */ r[11] = 0x3f800000u;
    /* 027 */ {
        U value = r[8];
        r[5] = rounded(fp(r[10]) * fp(r[7]));
        r[20] = value;
    }
    /* 028 */ r[6] = 0x3f7f3b64u;
    /* 029 */ r[15] = v->dm[0x1af];
    /* 02a */ r[2] = v->dm[0x1f6];
    /* 02b */ {
        U sum = rounded(fp(r[11]) - fp(r[14]));
        r[2] = rounded(fp(r[2]) * fp(r[6]));
        r[9] = flags(v, sum);
    }
    /* 02c */ r[10] = v->dm[0x1ae];
    /* 02d */ r[15] = rounded(fp(r[14]) * fp(r[15]));
    /* 02e */ r[10] = rounded(fp(r[10]) * fp(r[9]));
    /* 02f */ r[14] = v->dm[0x1b3];
    /* 030 */ r[15] = flags(v, rounded(fp(r[10]) + fp(r[15])));
    /* 031 */ r[2] = flags(v, rounded(fp(r[5]) + fp(r[2])));
    /* 032 */ r[13] = rounded(fp(r[14]) * fp(r[6]));
    /* 033 */ v->dm[0x1af] = r[15];
    /* 034 */ v->dm[0x1f6] = r[2];
    /* 035 */ r[14] = v->dm[0x1b1];
    /* 036 */ r[15] = v->dm[0x1b0];
    /* 037 */ r[2] = v->dm[0x1b2];
    /* 038 */ r[10] = rounded(fp(r[15]) * fp(r[7]));
    /* 039 */ r[2] = rounded(fp(r[2]) * fp(r[7]));
    /* 03a */ r[14] = rounded(fp(r[14]) * fp(r[6]));
    /* 03b */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[13])));
    /* 03c */ r[15] = flags(v, rounded(fp(r[10]) + fp(r[14])));
    /* 03d */ r[1] = 0x3f7fbe77u;
    /* 03e */ s[1] = r[81] = 0x3f7fbe77u;
    /* 03f */ s[7] = r[87] = 0x3a831200u;
    /* 040 */ r[19] = 0xe01fcu;
    /* 041 */ r[21] = 0xe0204u;
    /* 042 */ r[7] = 0x3a831200u;
    /* 043 */ v->dm[0x1b3] = r[2];
    /* 044 */ v->dm[0x1b1] = r[15];
    /* 045 */ v->simd = 1;
    /* 046 */
    /* 047 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = *p;
        s[2] = *q;
    }
    /* 048 */ {
        U value = r[19];
        r[10] = rounded(fp(r[2]) * fp(r[7]));
        s[10] = rounded(fp(s[2]) * fp(s[7]));
        r[18] = value;
    }
    /* 049 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[19] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 04a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        s[15] = rounded(fp(s[2]) * fp(s[1]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 04b */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[10]) + fp(r[15]));
            r[10] = rounded(fp(r[2]) * fp(r[7]));
            r[0] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) + fp(s[15]));
            s[10] = rounded(fp(s[2]) * fp(s[7]));
            s[0] = flags(v, sum);
        }
        r[2] = *p;
        s[2] = *q;
    }
    /* 04c */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[18] += 2;
        r[0] = rounded(fp(r[2]) * fp(r[7]));
        s[0] = rounded(fp(s[2]) * fp(s[7]));
    }
    /* 04d */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 04e */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        s[15] = rounded(fp(s[2]) * fp(s[1]));
        r[2] = *p;
        s[2] = *q;
    }
    /* 04f */ {
        U value = r[19];
        {
            U sum = rounded(fp(r[10]) + fp(r[15]));
            r[2] = rounded(fp(r[2]) * fp(r[7]));
            r[15] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) + fp(s[15]));
            s[2] = rounded(fp(s[2]) * fp(s[7]));
            s[15] = flags(v, sum);
        }
        r[28] = value;
    }
    /* 050 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[15];
        *q = s[15];
        r[18] += 2;
    }
    /* 051 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[15] = *p;
        s[15] = *q;
    }
    /* 052 */ r[15] = rounded(fp(r[15]) * fp(r[1]));
    s[15] = rounded(fp(s[15]) * fp(s[1]));
    /* 053 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[15])));
    s[0] = flags(v, rounded(fp(s[0]) + fp(s[15])));
    /* 054 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[18] += 2;
    }
    /* 055 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[18] += r[37];
        r[0] = *p;
        s[0] = *q;
    }
    /* 056 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    s[1] = rounded(fp(s[0]) * fp(s[1]));
    /* 057 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    s[2] = flags(v, rounded(fp(s[2]) + fp(s[1])));
    /* 058 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 059 */ v->simd = 0;
    /* 05a */
    /* 05b */ r[2] = v->dm[0x219];
    /* 05c */ r[2] = flags(v, rounded((float)(int32_t)r[2]));
    /* 05d */ r[1] = v->dm[0x218];
    /* 05e */ r[0] = 0x3a031400u;
    /* 05f */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 060 */ r[0] = 0x3f7fdf3bu;
    /* 061 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 062 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 063 */ r[1] = flags(v, r[12]);
    /* 064 */ v->dm[0x218] = r[2];
    /* 065 */ take = v->z;
    if (take)
        goto L39c;
    /* 066 */ {
        U value = r[39];
        r[2] = flags(v, r[4] + 1);
        r[1] = value;
    }
    /* 067 */ r[2] = flags(v, r[2] - r[8]);
    /* 068 */ {
        U value = r[2];
        r[0] = flags(v, r[12] - 1);
        r[36] = value;
    }
    /* 069 */ r[2] = 0x2u;
    /* 06a */ r[2] = flags(v, r[4] + r[2]);
    /* 06b */ r[20] += r[36];
    r[1] = shift_word(r[0], (int32_t)r[1]);
    /* 06c */ r[2] = flags(v, r[2] - r[8]);
    /* 06d */ r[0] = 0x2u;
    /* 06e */ {
        U value = r[2];
        r[2] = flags(v, r[0] - r[2]);
        r[35] = value;
    }
    /* 06f */ {
        U value = r[2];
        r[2] = flags(v, r[1] + 1);
        r[34] = value;
    }
    /* 070 */ count_70 = r[2];
    if (!count_70 || count_70 > 100000)
        bank_fail(v, "loop", count_70);
L71:;
    /* 071 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[12] = *p;
    }
    /* 072 */ r[2] = v->dm[0x1df];
    /* 073 */ r[1] = 0x3f800000u;
    /* 074 */ v->dm[0x182] = r[12];
    /* 075 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        r[4] = flags(v, rounded(fp(r[1]) - fp(r[2])));
        r[8] = *p;
    }
    /* 076 */ r[1] = v->dm[0x1de];
    /* 077 */ {
        U value = r[20];
        r[15] = rounded(fp(r[2]) * fp(r[1]));
        r[30] = value;
    }
    /* 078 */ r[2] = v->dm[0x1dd];
    /* 079 */ r[1] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 07a */ r[7] = 0x3f000000u;
    /* 07b */ v->dm[0x183] = r[8];
    /* 07c */ r[8] = rounded(fp(r[2]) * fp(r[4]));
    /* 07d */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[2] = rounded(fp(r[1]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 07e */ r[0] = v->dm[0xc6a];
    /* 07f */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 080 */ r[0] = 0x38d1b717u;
    /* 081 */ r[12] = v->dm[0x21d];
    /* 082 */ v->z = fp(r[1]) == fp(r[0]);
    v->lt = fp(r[1]) < fp(r[0]);
    /* 083 */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 084 */ take = !v->lt;
    v->dm[0x1de] = r[1];
    v->dm[0x122] = r[2];
    if (take)
        goto L8e;
    /* 087 */ r[20] = 0x3f800000u;
    /* 088 */ v->dm[0x1dd] = r[20];
    /* 089 */ r[20] = 0x3f7fbe77u;
    /* 08a */ v->dm[0x1df] = r[20];
    /* 08b */ r[20] = v->dm[0x1e0];
    v->dm[0x1dc] = r[20];
    goto L8f;
L8e:;
/* 08e */
L8f:;
    /* 08f */ r[3] = v->dm[0x216];
    /* 090 */ r[15] = v->dm[0x1ea];
    /* 091 */ r[9] = v->dm[0x1e9];
    /* 092 */ r[12] = rounded(fp(r[3]) * fp(r[15]));
    /* 093 */ r[4] = v->dm[0x1e5];
    /* 094 */ {
        U sum = rounded(fp(r[9]) - fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[4]));
        r[6] = flags(v, sum);
    }
    /* 095 */ r[14] = v->dm[0x1e3];
    /* 096 */ r[8] = v->dm[0x1e6];
    /* 097 */ r[2] = v->dm[0x1e4];
    /* 098 */ r[1] = rounded(fp(r[3]) * fp(r[14]));
    /* 099 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[6]));
        r[4] = flags(v, sum);
    }
    /* 09a */ r[0] = v->dm[0x1e8];
    /* 09b */ r[5] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 09c */ v->dm[0x1e9] = r[6];
    /* 09d */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[1] = rounded(fp(r[3]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 09e */ r[6] = v->dm[0x1e5];
    /* 09f */ r[10] = v->dm[0x1e7];
    /* 0a0 */ r[12] = rounded(fp(r[3]) * fp(r[0]));
    /* 0a1 */ r[1] = flags(v, rounded(fp(r[6]) + fp(r[1])));
    /* 0a2 */ v->dm[0x1e6] = r[4];
    /* 0a3 */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[5]));
        r[4] = flags(v, sum);
    }
    /* 0a4 */ v->dm[0x1e5] = r[1];
    /* 0a5 */ r[1] = rounded(fp(r[3]) * fp(r[4]));
    /* 0a6 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 0a7 */ v->dm[0x1ea] = r[2];
    /* 0a8 */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[14])));
    /* 0a9 */ v->dm[0x1e8] = r[1];
    /* 0aa */ r[1] = flags(v, r[2] & 0x7fffffffu);
    /* 0ab */ v->z = fp(r[1]) == fp(r[3]);
    v->lt = fp(r[1]) < fp(r[3]);
    /* 0ac */ v->dm[0x1e4] = r[5];
    /* 0ad */ take = !v->lt;
    v->dm[0x1e7] = r[4];
    v->dm[0x1e3] = r[2];
    if (take)
        goto Lb3;
    /* 0b0 */ r[1] = v->dm[0x1f3];
    /* 0b1 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 0b2 */ take = v->lt;
    if (take)
        goto L3c7;
Lb3:;
/* 0b3 */
Lb4:;
    /* 0b4 */ r[2] = v->dm[0x1e3];
    /* 0b5 */ v->dm[0x1f3] = r[2];
    /* 0b6 */ v->dm[0x160] = r[2];
    /* 0b7 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0b8 */ v->dm[0x162] = r[2];
    /* 0b9 */ r[2] = v->dm[0x1e5];
    /* 0ba */ v->dm[0x15c] = r[2];
    /* 0bb */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0bc */ v->dm[0x15e] = r[2];
    /* 0bd */ r[2] = v->dm[0x1e6];
    /* 0be */ v->dm[0x15d] = r[2];
    /* 0bf */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0c0 */ v->dm[0x15f] = r[2];
    /* 0c1 */ r[2] = v->dm[0x1e4];
    /* 0c2 */ v->dm[0x161] = r[2];
    /* 0c3 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0c4 */ v->dm[0x163] = r[2];
    /* 0c5 */ r[2] = v->dm[0x1ea];
    /* 0c6 */ v->dm[0x164] = r[2];
    /* 0c7 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0c8 */ v->dm[0x166] = r[2];
    /* 0c9 */ r[2] = v->dm[0x1e9];
    /* 0ca */ v->dm[0x165] = r[2];
    /* 0cb */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0cc */ v->dm[0x167] = r[2];
    /* 0cd */ r[2] = v->dm[0x1e8];
    /* 0ce */ v->dm[0x168] = r[2];
    /* 0cf */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0d0 */ r[3] = v->dm[0x217];
    /* 0d1 */ r[15] = v->dm[0x1f1];
    /* 0d2 */ v->dm[0x16a] = r[2];
    /* 0d3 */ r[2] = v->dm[0x1e7];
    /* 0d4 */ r[9] = v->dm[0x1f2];
    /* 0d5 */ r[12] = rounded(fp(r[3]) * fp(r[15]));
    /* 0d6 */ r[4] = v->dm[0x1ed];
    /* 0d7 */ v->dm[0x169] = r[2];
    /* 0d8 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0d9 */ {
        U sum = rounded(fp(r[9]) - fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[4]));
        r[6] = flags(v, sum);
    }
    /* 0da */ r[14] = v->dm[0x1eb];
    /* 0db */ r[8] = v->dm[0x1ee];
    /* 0dc */ v->dm[0x16b] = r[2];
    /* 0dd */ r[2] = v->dm[0x1ec];
    /* 0de */ r[1] = rounded(fp(r[3]) * fp(r[14]));
    /* 0df */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[6]));
        r[4] = flags(v, sum);
    }
    /* 0e0 */ r[0] = v->dm[0x1ef];
    /* 0e1 */ r[5] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 0e2 */ v->dm[0x1f2] = r[6];
    /* 0e3 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[1] = rounded(fp(r[3]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 0e4 */ r[6] = v->dm[0x1ed];
    /* 0e5 */ r[10] = v->dm[0x1f0];
    /* 0e6 */ r[12] = rounded(fp(r[3]) * fp(r[0]));
    /* 0e7 */ r[1] = flags(v, rounded(fp(r[6]) + fp(r[1])));
    /* 0e8 */ v->dm[0x1ee] = r[4];
    /* 0e9 */ {
        U sum = rounded(fp(r[10]) - fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[5]));
        r[4] = flags(v, sum);
    }
    /* 0ea */ v->dm[0x1ed] = r[1];
    /* 0eb */ r[1] = rounded(fp(r[3]) * fp(r[4]));
    /* 0ec */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 0ed */ v->dm[0x1f1] = r[2];
    /* 0ee */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[14])));
    /* 0ef */ v->dm[0x1ef] = r[1];
    /* 0f0 */ r[1] = flags(v, r[2] & 0x7fffffffu);
    /* 0f1 */ v->z = fp(r[1]) == fp(r[3]);
    v->lt = fp(r[1]) < fp(r[3]);
    /* 0f2 */ v->dm[0x1ec] = r[5];
    /* 0f3 */ take = !v->lt;
    v->dm[0x1f0] = r[4];
    v->dm[0x1eb] = r[2];
    if (take)
        goto Lf9;
    /* 0f6 */ r[1] = v->dm[0x1f4];
    /* 0f7 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 0f8 */ take = v->lt;
    if (take)
        goto L3b9;
Lf9:;
/* 0f9 */
Lfa:;
    /* 0fa */ r[2] = v->dm[0x1ed];
    /* 0fb */ v->dm[0x16c] = r[2];
    /* 0fc */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 0fd */ v->dm[0x16e] = r[2];
    /* 0fe */ r[2] = v->dm[0x1ee];
    /* 0ff */ v->dm[0x16d] = r[2];
    /* 100 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 101 */ v->dm[0x16f] = r[2];
    /* 102 */ r[2] = v->dm[0x1ec];
    /* 103 */ v->dm[0x171] = r[2];
    /* 104 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 105 */ v->dm[0x173] = r[2];
    /* 106 */ r[2] = v->dm[0x1f1];
    /* 107 */ v->dm[0x174] = r[2];
    /* 108 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 109 */ v->dm[0x176] = r[2];
    /* 10a */ r[2] = v->dm[0x1f2];
    /* 10b */ v->dm[0x175] = r[2];
    /* 10c */ r[1] = flags(v, r[2] ^ 0x80000000u);
    /* 10d */ r[2] = v->dm[0x1ef];
    /* 10e */ v->dm[0x178] = r[2];
    /* 10f */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 110 */ v->dm[0x17a] = r[2];
    /* 111 */ r[2] = v->dm[0x1f0];
    /* 112 */ v->dm[0x179] = r[2];
    /* 113 */ r[2] = flags(v, r[2] ^ 0x80000000u);
    /* 114 */ v->dm[0x17b] = r[2];
    /* 115 */ r[2] = v->dm[0x122];
    /* 116 */ r[0] = v->dm[0x1de];
    /* 117 */ r[0] = rounded(fp(r[2]) * fp(r[0]));
    /* 118 */ r[12] = 0x4f516au;
    /* 119 */ r[20] = v->dm[0x1db];
    /* 11a */ r[2] = v->dm[0x1eb];
    /* 11b */ v->dm[0x170] = r[2];
    /* 11c */ v->dm[0x1f4] = r[2];
    /* 11d */ {
        U value = r[20];
        r[8] = flags(v, r[2] ^ 0x80000000u);
        r[2] = value;
    }
    /* 11e */ v->dm[0x172] = r[8];
    /* 11f */ r[2] = flags(v, r[2] + 1);
    /* 120 */ v->z = r[2] == r[12];
    v->lt = r[2] < r[12];
    /* 121 */ v->dm[0x177] = r[1];
    /* 122 */ take = v->lt;
    {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[0];
    }
    v->dm[0x1db] = r[2];
    if (take)
        goto L129;
    /* 125 */ r[20] = 0x4e18eau;
    /* 126 */ v->dm[0x1db] = r[20];
    goto L12a;
L129:;
/* 129 */
L12a:;
    /* 12a */ r[2] = v->dm[0x1db];
    /* 12b */ r[1] = v->dm[0x1dc];
    /* 12c */ r[2] = flags(v, r[2] - r[1]);
    /* 12d */ r[1] = 0x4e18eau;
    /* 12e */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 12f */ v->dm[0x1a8] = r[2];
    /* 130 */ take = !v->lt;
    if (take)
        goto L135;
    /* 131 */ r[20] = v->dm[0x1a8];
    /* 132 */ r[20] += 0x13880u;
    v->dm[0x1a8] = r[20];
    goto L136;
L135:;
/* 135 */
L136:;
    /* 136 */ r[2] = v->dm[0x1da];
    /* 137 */ r[1] = v->dm[0x1de];
    /* 138 */ r[20] = v->dm[0x1a8];
    /* 139 */ r[0] = v->dm[0x1a9];
    /* 13a */ r[12] = v->dm[0x1aa];
    /* 13b */ r[2] = flags(v, r[12] + r[2]);
    /* 13c */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, r[0] + 1);
        r[8] = *p;
    }
    /* 13d */ v->z = r[12] == r[2];
    v->lt = r[12] < r[2];
    /* 13e */ r[2] = rounded(fp(r[8]) * fp(r[1]));
    /* 13f */ v->dm[0x210] = r[2];
    /* 140 */ take = v->lt;
    v->dm[0x1a9] = r[12];
    v->dm[0x15a] = r[0];
    if (take)
        goto L147;
    /* 143 */ r[20] = v->dm[0x1aa];
    /* 144 */ v->dm[0x1a9] = r[20];
    goto L148;
L147:;
/* 147 */
L148:;
    /* 148 */ r[2] = v->dm[0x1af];
    /* 149 */ {
        U value = r[2];
        r[1] = rounded(fp(r[2]) * fp(r[7]));
        r[82] = value;
        s[2] = value;
    }
    /* 14a */ r[14] = 0x3f800000u;
    /* 14b */ r[0] = v->dm[0x20c];
    /* 14c */ r[4] = v->dm[0x20d];
    /* 14d */ r[12] = v->dm[0x1fa];
    /* 14e */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 14f */ r[4] = v->dm[0x1fb];
    /* 150 */ r[12] = rounded(fp(r[12]) * fp(r[4]));
    /* 151 */ r[4] = v->dm[0x218];
    /* 152 */ r[1] = rounded(fp(r[1]) * fp(r[4]));
    /* 153 */ r[4] = v->dm[0x210];
    /* 154 */ r[8] = flags(v, rounded(fp(r[4]) + fp(r[8])));
    /* 155 */ r[0] = rounded(fp(r[8]) * fp(r[0]));
    /* 156 */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 157 */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[0])));
    /* 158 */ v->dm[0x1fb] = r[0];
    /* 159 */ v->dm[0x122] = r[12];
    /* 15a */ v->dm[0x17c] = r[12];
    /* 15b */ r[0] = v->dm[0x1aa];
    /* 15c */ r[12] = v->dm[0x15a];
    /* 15d */ r[0] = flags(v, r[12] - r[0]);
    /* 15e */ r[21] = 0xe01cau;
    /* 15f */ r[16] = 0xe015cu;
    /* 160 */ r[19] = 0xe0186u;
    /* 161 */ r[18] = 0xe0196u;
    /* 162 */ {
        U value = r[1];
        r[81] = value;
        s[1] = value;
    }
    /* 163 */ s[14] = r[94] = 0x3f800000u;
    /* 164 */ v->dm[0x1e2] = r[0];
    /* 165 */ v->simd = 1;
    /* 166 */ {
        U value = r[16];
        r[17] = value;
    }
    /* 167 */ {
        U value = r[21];
        r[20] = value;
    }
    /* 168 */ {
        U value = r[19];
        r[29] = value;
    }
    /* 169 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[17] += 2;
        r[0] = *p;
        s[0] = *q;
    }
    /* 16a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[4] = flags(v, rounded(fp(r[0]) + fp(r[14])));
        s[4] = flags(v, rounded(fp(s[0]) + fp(s[14])));
        r[0] = *p;
        s[0] = *q;
    }
    /* 16b */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[17] += 2;
        r[15] = flags(v, rounded((float)(int32_t)r[0]));
        s[15] = flags(v, rounded((float)(int32_t)s[0]));
        r[8] = *p;
        s[8] = *q;
    }
    /* 16c */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        {
            U sum = rounded(fp(r[8]) + fp(r[14]));
            r[12] = rounded(fp(r[1]) * fp(r[4]));
            r[4] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[14]));
            s[12] = rounded(fp(s[1]) * fp(s[4]));
            s[4] = flags(v, sum);
        }
        r[0] = *p;
        s[0] = *q;
    }
    /* 16d */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[17] += 2;
        r[8] = rounded(fp(r[2]) * fp(r[15]));
        s[8] = rounded(fp(s[2]) * fp(s[15]));
        r[10] = *p;
        s[10] = *q;
    }
    /* 16e */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[6] = flags(v, rounded((float)(int32_t)r[0]));
        s[6] = flags(v, rounded((float)(int32_t)s[0]));
        r[0] = *p;
        s[0] = *q;
    }
    /* 16f */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[17] += 2;
        {
            U sum = rounded(fp(r[8]) - fp(r[12]));
            r[12] = rounded(fp(r[1]) * fp(r[4]));
            r[9] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) - fp(s[12]));
            s[12] = rounded(fp(s[1]) * fp(s[4]));
            s[9] = flags(v, sum);
        }
        r[8] = *p;
        s[8] = *q;
    }
    /* 170 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[5] = flags(v, rounded((float)(int32_t)r[0]));
        s[5] = flags(v, rounded((float)(int32_t)s[0]));
        r[0] = *p;
        s[0] = *q;
    }
    /* 171 */ {
        U value = r[18];
        {
            U sum = rounded(fp(r[8]) + fp(r[14]));
            r[8] = rounded(fp(r[2]) * fp(r[5]));
            r[4] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) + fp(s[14]));
            s[8] = rounded(fp(s[2]) * fp(s[5]));
            s[4] = flags(v, sum);
        }
        r[44] = value;
    }
    /* 172 */ {
        U value = r[16];
        {
            U sum = rounded(fp(r[10]) + fp(r[14]));
            r[10] = rounded(fp(r[2]) * fp(r[6]));
            r[5] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) + fp(s[14]));
            s[10] = rounded(fp(s[2]) * fp(s[6]));
            s[5] = flags(v, sum);
        }
        r[27] = value;
    }
    /* 173 */ r[6] = flags(v, rounded((float)(int32_t)r[0]));
    s[6] = flags(v, rounded((float)(int32_t)s[0]));
    /* 174 */ r[0] = flags(v, fix_signed(truncf(fp(r[9]))));
    s[0] = flags(v, fix_signed(truncf(fp(s[9]))));
    /* 175 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[19] += 2;
        {
            U sum = rounded(fp(r[10]) - fp(r[12]));
            r[15] = rounded(fp(r[1]) * fp(r[5]));
            r[13] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[10]) - fp(s[12]));
            s[15] = rounded(fp(s[1]) * fp(s[5]));
            s[13] = flags(v, sum);
        }
    }
    /* 176 */ r[12] = flags(v, rounded((float)(int32_t)r[0]));
    s[12] = flags(v, rounded((float)(int32_t)s[0]));
    /* 177 */ {
        U sum = rounded(fp(r[9]) - fp(r[12]));
        r[10] = rounded(fp(r[2]) * fp(r[6]));
        r[2] = flags(v, sum);
    }
    {
        U sum = rounded(fp(s[9]) - fp(s[12]));
        s[10] = rounded(fp(s[2]) * fp(s[6]));
        s[2] = flags(v, sum);
    }
    /* 178 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
        {
            U sum = rounded(fp(r[8]) - fp(r[15]));
            r[0] = rounded(fp(r[1]) * fp(r[4]));
            r[8] = flags(v, sum);
        }
        {
            U sum = rounded(fp(s[8]) - fp(s[15]));
            s[0] = rounded(fp(s[1]) * fp(s[4]));
            s[8] = flags(v, sum);
        }
    }
    /* 179 */ r[9] = flags(v, fix_signed(truncf(fp(r[13]))));
    s[9] = flags(v, fix_signed(truncf(fp(s[13]))));
    /* 17a */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[9];
        *q = s[9];
        r[19] += 2;
        r[2] = flags(v, rounded(fp(r[10]) - fp(r[0])));
        s[2] = flags(v, rounded(fp(s[10]) - fp(s[0])));
    }
    /* 17b */ r[12] = flags(v, fix_signed(truncf(fp(r[8]))));
    s[12] = flags(v, fix_signed(truncf(fp(s[8]))));
    /* 17c */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[12];
        *q = s[12];
        r[19] += 2;
        r[0] = flags(v, rounded((float)(int32_t)r[9]));
        s[0] = flags(v, rounded((float)(int32_t)s[9]));
    }
    /* 17d */ r[4] = flags(v, fix_signed(truncf(fp(r[2]))));
    s[4] = flags(v, fix_signed(truncf(fp(s[2]))));
    /* 17e */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[4];
        *q = s[4];
        r[19] += 2;
        r[0] = flags(v, rounded(fp(r[13]) - fp(r[0])));
        s[0] = flags(v, rounded(fp(s[13]) - fp(s[0])));
    }
    /* 17f */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[18] += 2;
        r[12] = flags(v, rounded((float)(int32_t)r[12]));
        s[12] = flags(v, rounded((float)(int32_t)s[12]));
    }
    /* 180 */ {
        U value = r[19];
        r[4] = flags(v, rounded((float)(int32_t)r[4]));
        s[4] = flags(v, rounded((float)(int32_t)s[4]));
        r[31] = value;
    }
    /* 181 */ r[0] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    s[0] = flags(v, rounded(fp(s[8]) - fp(s[12])));
    /* 182 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[0];
        *q = s[0];
        r[18] += 2;
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
        s[2] = flags(v, rounded(fp(s[2]) - fp(s[4])));
    }
    /* 183 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[18] += 2;
    }
    /* 184 */ v->simd = 0;
    /* 185 */
    /* 186 */ r[2] = 0x8u;
    /* 187 */ r[13] = 0x7u;
    /* 188 */ r[0] = v->dm[0x1af];
    /* 189 */ r[12] = 0x3f8ccccdu;
    /* 18a */ {
        U value = r[18];
        r[8] = flags(v, r[2] + 1);
        r[21] = value;
    }
    /* 18b */ r[2] = flags(v, r[2] & r[13]);
    /* 18c */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[0] = rounded(fp(r[0]) * fp(r[12]));
        r[12] = *p;
    }
    /* 18d */ {
        U value = r[2];
        r[2] = flags(v, rounded(fp(r[12]) + fp(r[14])));
        r[36] = value;
    }
    /* 18e */ {
        U value = r[17];
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        r[26] = value;
    }
    /* 18f */ count_18f = 7;
L190:;
    /* 190 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, r[8] & r[13]);
        r[4] = *p;
    }
    /* 191 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[38];
        r[4] = flags(v, rounded((float)(int32_t)r[4]));
        r[10] = *p;
    }
    /* 192 */ {
        U sum = rounded(fp(r[10]) + fp(r[14]));
        r[15] = rounded(fp(r[0]) * fp(r[4]));
        r[4] = flags(v, sum);
    }
    /* 193 */ r[10] = flags(v, rounded(fp(r[15]) - fp(r[2])));
    /* 194 */ r[2] = flags(v, fix_signed(truncf(fp(r[10]))));
    /* 195 */ {
        U value = r[12];
        r[12] = flags(v, rounded((float)(int32_t)r[2]));
        r[36] = value;
    }
    /* 196 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[19] += r[38];
        {
            U sum = rounded(fp(r[10]) - fp(r[12]));
            r[2] = rounded(fp(r[1]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
    }
    /* 197 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[21] += r[38];
        r[8] = flags(v, r[8] + 1);
    }
    if (--count_18f)
        goto L190;
    /* 198 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 199 */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 19a */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 19b */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 19c */ v->dm[0x256] = r[2];
    /* 19d */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 19e */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[19] += r[38];
        r[1] = flags(v, rounded((float)(int32_t)r[1]));
    }
    /* 19f */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 1a0 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[21] += r[38];
    }
    /* 1a1 */ r[21] = 0xe01b6u;
    /* 1a2 */ r[19] = 0xe0212u;
    /* 1a3 */ count_1a3 = 4;
L1a4:;
    /* 1a4 */ r[2] = v->dm[0x1e2];
    /* 1a5 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[1] = *p;
    }
    /* 1a6 */ r[2] = flags(v, r[2] - r[1]);
    /* 1a7 */ r[2] = flags(v, r[2]);
    /* 1a8 */ v->dm[0x1e1] = r[2];
    /* 1a9 */ take = !v->lt;
    if (take)
        goto L1ae;
    /* 1aa */ r[1] = v->dm[0x1da];
    /* 1ab */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x1e1] = r[2];
    goto L1af;
L1ae:;
/* 1ae */
L1af:;
    /* 1af */ r[17] = v->dm[0x1aa];
    /* 1b0 */ r[36] = v->dm[0x1e1];
    /* 1b1 */ r[2] = v->dm[0x17c];
    /* 1b2 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[1] = *p;
    }
    /* 1b3 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[2]) * fp(r[1]));
        r[0] = *p;
    }
    /* 1b4 */ r[36] = v->dm[0x1e2];
    /* 1b5 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[12])));
    /* 1b6 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 1b7 */ v->dm[0x180] = r[0];
    /* 1b8 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 1b9 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 1ba */ r[36] = v->dm[0x180];
    /* 1bb */ v->dm[0x17c] = r[36];
    /* 1bc */ r[36] = v->dm[0x1e1];
    /* 1bd */ v->dm[0x1e2] = r[36];
    if (--count_1a3)
        goto L1a4;
    /* 1be */ r[36] = v->dm[0x17c];
    /* 1bf */ v->dm[0x184] = r[36];
    /* 1c0 */ r[1] = 0xfffffe70u;
    /* 1c1 */ {
        U value = r[20];
        r[21] = value;
    }
    /* 1c2 */ {
        U value = r[44];
        r[19] = value;
    }
    /* 1c3 */ {
        U value = r[29];
        r[17] = value;
    }
    /* 1c4 */ bloom_diffuse(v, 17, 19, 21, 16);
    /* 1fd */ r[36] = v->dm[0x17c];
    /* 1fe */ v->dm[0x125] = r[36];
    /* 1ff */ r[36] = v->dm[0x184];
    /* 200 */ v->dm[0x17c] = r[36];
    /* 201 */ {
        U value = r[31];
        r[21] = value;
    }
    /* 202 */ bloom_diffuse(v, 21, 18, 20, 19);
    /* 23b */ r[20] = v->dm[0x17c];
    /* 23c */ r[2] = v->dm[0x1b1];
    /* 23d */ r[12] = v->dm[0x1f5];
    /* 23e */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 23f */ v->dm[0x126] = r[20];
    /* 240 */ r[12] = 0x3ca3d70au;
    /* 241 */ r[20] = 0xe0128u;
    /* 242 */ {
        U value = r[20];
        r[2] = rounded(fp(r[2]) * fp(r[12]));
        r[25] = value;
    }
    /* 243 */ r[12] = v->dm[0x218];
    /* 244 */ r[20] = 0xe0138u;
    /* 245 */ {
        U value = r[20];
        r[2] = rounded(fp(r[2]) * fp(r[12]));
        r[24] = value;
    }
    /* 246 */ r[36] = v->dm[0x125];
    /* 247 */ s[1] = r[81] = 0x2u;
    /* 248 */ r[12] = 0x2u;
    /* 249 */ r[20] = 0xe0148u;
    /* 24a */ r[0] = 0x10u;
    /* 24b */ r[5] = 0x3fc00000u;
    /* 24c */ r[6] = 0x40000000u;
    /* 24d */ s[0] = r[80] = 0x11u;
    /* 24e */ s[7] = r[87] = 0x3f000000u;
    /* 24f */ s[5] = r[85] = 0x3fc00000u;
    /* 250 */ s[6] = r[86] = 0x40000000u;
    /* 251 */ s[11] = r[91] = 0x3f800000u;
    /* 252 */ {
        U value = r[2];
        r[82] = value;
        s[2] = value;
    }
    /* 253 */ v->dm[0x20d] = r[36];
    /* 254 */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        *p = r[81];
    }
    /* 255 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    /* 256 */ {
        U value = r[20];
        r[43] = value;
    }
    /* 257 */ v->simd = 1;
    /* 258 */ {
        U value = r[26];
        r[20] = value;
    }
    /* 259 */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[12] = *p;
        s[12] = *q;
    }
    /* 25a */ {
        U value = r[29];
        r[10] = flags(v, r[0] + r[12]);
        s[10] = flags(v, s[0] + s[12]);
        r[21] = value;
    }
    /* 25b */ bloom_interpolate(v);
    /* 27a */ v->simd = 0;
    /* 27b */
    /* 27c */ {
        U value = s[3];
        r[2] = value;
    }
    /* 27d */ v->dm[0x180] = r[2];
    /* 27e */ r[4] = 0x3f99999au;
    /* 27f */ r[2] = v->dm[0x125];
    /* 280 */ {
        U value = r[28];
        r[0] = rounded(fp(r[2]) * fp(r[4]));
        r[20] = value;
    }
    /* 281 */ r[21] = 0xe01c2u;
    /* 282 */ r[19] = 0xe01d2u;
    /* 283 */ {
        U value = r[37];
        r[36] = value;
    }
    /* 284 */ {
        U value = s[8];
        r[2] = value;
    }
    /* 285 */ {
        U value = r[20];
        r[26] = value;
    }
    /* 286 */ {
        U value = r[21];
        r[44] = value;
    }
    /* 287 */ {
        U value = r[19];
        r[27] = value;
    }
    /* 288 */ {
        U value = r[29];
        r[18] = value;
    }
    /* 289 */ v->dm[0x123] = r[0];
    /* 28a */ v->dm[0x20e] = r[36];
    /* 28b */ v->dm[0x256] = r[2];
    /* 28c */ {
        U value = r[43];
        r[20] = value;
    }
    /* 28d */ {
        U value = r[24];
        r[21] = value;
    }
    /* 28e */ {
        U value = r[25];
        r[19] = value;
    }
    /* 28f */ bloom_delay_bank(v, 0);
    /* 2e4 */ {
        U value = r[28];
        r[20] = value;
    }
    /* 2e5 */ r[2] = v->dm[0x125];
    /* 2e6 */ r[0] = v->dm[0x1b3];
    /* 2e7 */ {
        U value = r[20];
        r[12] = rounded(fp(r[2]) * fp(r[0]));
        r[29] = value;
    }
    /* 2e8 */ r[20] = 0xe01c2u;
    /* 2e9 */ r[8] = v->dm[0x20e];
    /* 2ea */ r[2] = v->dm[0x126];
    /* 2eb */ {
        U value = r[20];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[2] = rounded(fp(r[2]) * fp(r[4]));
            r[0] = flags(v, sum);
        }
        r[44] = value;
    }
    /* 2ec */ r[20] = 0xe01d2u;
    /* 2ed */ {
        U value = r[20];
        r[27] = value;
    }
    /* 2ee */ v->dm[0x20f] = r[36];
    /* 2ef */ r[18] = 0xe0150u;
    /* 2f0 */ r[21] = 0xe0140u;
    /* 2f1 */ r[19] = 0xe0130u;
    /* 2f2 */ r[8] = 0x40d33333u;
    /* 2f3 */ v->dm[0x124] = r[2];
    /* 2f4 */ v->dm[0x17e] = r[0];
    /* 2f5 */ {
        U value = r[31];
        r[20] = value;
    }
    /* 2f6 */ bloom_delay_bank(v, 1);
    /* 349 */ r[2] = v->dm[0x126];
    /* 34a */ r[1] = v->dm[0x1b3];
    /* 34b */ {
        U value = r[30];
        r[12] = rounded(fp(r[2]) * fp(r[1]));
        r[20] = value;
    }
    /* 34c */ r[8] = v->dm[0x20f];
    /* 34d */ r[0] = v->dm[0x224];
    /* 34e */ r[7] = v->dm[0x220];
    /* 34f */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[7]));
        r[3] = flags(v, sum);
    }
    /* 350 */ r[12] = v->dm[0x225];
    /* 351 */ r[4] = v->dm[0x221];
    /* 352 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 353 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[2] = rounded(fp(r[0]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 354 */ r[2] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    /* 355 */ r[4] = v->dm[0x222];
    /* 356 */ r[15] = v->dm[0x21c];
    /* 357 */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[8] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 358 */ v->dm[0x225] = r[12];
    /* 359 */ {
        U sum = rounded(fabsf(fp(r[8])));
        r[12] = rounded(fp(r[2]) * fp(r[7]));
        r[2] = flags(v, sum);
    }
    /* 35a */ v->dm[0x181] = r[2];
    /* 35b */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 35c */ r[2] = v->dm[0x21b];
    /* 35d */ r[2] = rounded(fp(r[15]) * fp(r[2]));
    /* 35e */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 35f */ r[1] = 0x3dcccccdu;
    /* 360 */ v->dm[0x21e] = r[8];
    /* 361 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[12])));
    /* 362 */ r[8] = flags(v, rounded(fmaxf(fp(r[2]), fp(r[1]))));
    /* 363 */ r[4] = 0x3dcccccdu;
    /* 364 */ v->dm[0x224] = r[0];
    v->dm[0x21b] = r[8];
    v->pc = 0x366;
    bank_call(v, 0xb209b);
    /* 367 */ r[1] = v->dm[0x17e];
    /* 368 */ r[12] = v->dm[0x227];
    /* 369 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 36a */ r[14] = v->dm[0x230];
    /* 36b */ r[8] = v->dm[0x22c];
    /* 36c */ v->dm[0x21d] = r[0];
    /* 36d */ r[13] = rounded(fp(r[12]) * fp(r[1]));
    /* 36e */ v->dm[0x17e] = r[1];
    /* 36f */ r[0] = rounded(fp(r[3]) * fp(r[0]));
    /* 370 */ r[1] = v->dm[0x22d];
    /* 371 */ r[15] = v->dm[0x231];
    /* 372 */ r[10] = rounded(fp(r[8]) * fp(r[14]));
    /* 373 */ v->dm[0x17f] = r[0];
    /* 374 */ r[4] = v->dm[0x22a];
    /* 375 */ r[15] = flags(v, rounded(fp(r[10]) + fp(r[15])));
    /* 376 */ r[0] = rounded(fp(r[1]) * fp(r[0]));
    /* 377 */ r[2] = v->dm[0x226];
    /* 378 */ r[7] = rounded(fp(r[12]) * fp(r[4]));
    /* 379 */ r[1] = rounded(fp(r[1]) * fp(r[14]));
    /* 37a */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[15])));
    /* 37b */ r[9] = v->dm[0x22b];
    /* 37c */ r[12] = rounded(fp(r[2]) * fp(r[4]));
    /* 37d */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 37e */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[9])));
    /* 37f */ v->dm[0x1ad] = r[1];
    /* 380 */ r[0] = rounded(fp(r[8]) * fp(r[1]));
    /* 381 */ r[1] = flags(v, rounded(fp(r[13]) - fp(r[12])));
    /* 382 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[7])));
    /* 383 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 384 */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    /* 385 */ v->dm[0x22a] = r[2];
    /* 386 */ r[2] = v->dm[0x22e];
    /* 387 */ r[2] = rounded(fp(r[15]) * fp(r[2]));
    /* 388 */ v->dm[0x159] = r[2];
    /* 389 */ r[2] = v->dm[0x228];
    /* 38a */ r[0] = flags(v, rounded(fp(r[14]) + fp(r[0])));
    /* 38b */ r[2] = rounded(fp(r[12]) * fp(r[2]));
    /* 38c */ r[1] = 0x3f6c8b44u;
    /* 38d */ v->dm[0x1ac] = r[0];
    /* 38e */ v->dm[0x230] = r[0];
    /* 38f */ v->dm[0x158] = r[2];
    /* 390 */ r[0] = v->dm[0x1f6];
    /* 391 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 392 */ v->dm[0x1ab] = r[15];
    /* 393 */ v->dm[0x231] = r[15];
    /* 394 */ v->dm[0x22b] = r[12];
    /* 395 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 396 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 397 */ r[2] = v->dm[0x159];
    /* 398 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 399 */ r[1] = v->dm[0x1f6];
    /* 39a */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 39b */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[35];
    }
    if (--count_70)
        goto L71;
L39c:;
    /* 39c */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[33] = *p;
    }
    /* 39d */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 39e */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 39f */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[43] = *p;
    }
    /* 3a0 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 3a1 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 3a2 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 3a3 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 3a4 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 3a5 */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[24] = *p;
    }
    /* 3a6 */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[25] = *p;
    }
    /* 3a7 */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[26] = *p;
    }
    /* 3a8 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 3a9 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 3aa */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 3ab */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 3ac */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 3ad */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 3ae */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 3af */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 3b0 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 3b1 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 3b2 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 3b3 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 3b4 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 3b5 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 3b6 */ v->pc = 952;
    return;
L3b9:;
    /* 3b9 */ r[20] = 0x3f3504f3u;
    /* 3ba */ v->dm[0x1ed] = r[20];
    /* 3bb */ v->dm[0x1ee] = r[20];
    /* 3bc */ r[20] = 0x3f6c835eu;
    /* 3bd */ v->dm[0x1f1] = r[20];
    /* 3be */ v->dm[0x1f0] = r[20];
    /* 3bf */ r[20] = 0x3ec3ef15u;
    /* 3c0 */ v->dm[0x1f2] = r[20];
    /* 3c1 */ v->dm[0x1ef] = r[20];
    /* 3c2 */ r[20] = 0x3f800000u;
    /* 3c3 */ v->dm[0x1ec] = r[20];
    /* 3c4 */ r[20] = 0x0u;
    v->dm[0x1eb] = r[20];
    goto Lfa;
L3c7:;
    /* 3c7 */ r[20] = 0x3f3504f3u;
    /* 3c8 */ v->dm[0x1e5] = r[20];
    /* 3c9 */ v->dm[0x1e6] = r[20];
    /* 3ca */ r[20] = 0x3f6c835eu;
    /* 3cb */ v->dm[0x1ea] = r[20];
    /* 3cc */ v->dm[0x1e7] = r[20];
    /* 3cd */ r[20] = 0x3ec3ef15u;
    /* 3ce */ v->dm[0x1e9] = r[20];
    /* 3cf */ v->dm[0x1e8] = r[20];
    /* 3d0 */ r[20] = 0x3f800000u;
    /* 3d1 */ v->dm[0x1e4] = r[20];
    /* 3d2 */ r[20] = 0x0u;
    v->dm[0x1e3] = r[20];
    goto Lb4;
}
