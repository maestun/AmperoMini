/* Exported by Twelve Study tools/export_sky.py */

/* C021F..C0246. Even and odd delay taps feed separate channels.
   Weight each tap by its length relative to line 0.
   Subtract a one-pole low-pass before pitching the feedback. */
static inline void shimmer_feedback_mix(VM *v) {
    U *d = v->dm, *r = v->reg;
    U sum[2] = {d[0x1718], d[0x1719]};
    r[9] = d[0x1778];
    r[6] = r[37];
    r[10] = ~1u;
    r[7] = 0x3fc00000u;
    r[28] = 0x9df90u;
    r[20] = 0xe1778u;
    for (U line = 0; line < 16; ++line) {
        r[8] = *bank_mem(v, r[20]);
        r[3] = *bank_mem(v, r[28]);
        r[20] += r[38];
        r[28] += r[46];
        r[4] = r[9];
        v->pc = 0x22a;
        bank_call(v, 0xb209b);
        U weight = sub32(r[11], r[0]);
        U tap = mul32(mul32(r[3], r[7]), weight);
        sum[line & 1] = add32(sum[line & 1], tap);
    }
    r[13] = 16;
    r[0] = sum[0];
    r[14] = r[15] = sum[1];
    U pole = d[0x178a], feed = sub32(r[11], pole);
    r[8] = mul32(pole, d[0x1754]);
    r[4] = d[0x1755];
    r[12] = add32(r[8], mul32(sum[0], feed));
    r[2] = add32(mul32(feed, sum[1]), mul32(pole, r[4]));
    d[0x1718] = sub32(sum[0], r[12]);
    r[1] = flags(v, sub32(sum[1], r[2]));
    d[0x1755] = d[0x1716] = r[2];
}

/* Two read heads per voice. Heads 0/1 start at C038C/C03FD and 2/3 at
   C02AD/C0319. Input: E1720 is the write address before cursor increment. */
static U shimmer_phase(VM *v, U head, U window) {
    U *d = v->dm, *r = v->reg;
    U voice = head & 1;
    U modulation = mul32(d[0x17b8], d[0x17b0 + 2 * voice]);
    U step = mul32(d[0x172c + voice], add32(modulation, r[14]));
    U phase = add32(d[0x179d + head], step);
    if (fp(phase) >= fp(window))
        phase = sub32(phase, window);
    if (fp(phase) < fp(r[head < 2 ? 15 : 6]))
        phase = add32(phase, window);
    d[0x179d + head] = phase;
    return phase;
}

/* E17AC..AF: linear interpolation. The first and second addresses wrap
   independently. Preserve the two products before summing, even at frac=0. */
static U shimmer_interpolate(VM *v, U head, U base, U length, U phase) {
    U *d = v->dm, *r = v->reg;
    U offset = fix_signed(truncf(fp(phase)));
    U fraction = sub32(phase, rounded((float)(int32_t)offset));
    U end = base + length, tap = d[0x1720] + offset;
    if (tap >= end)
        tap -= length;
    U next = tap + 1 < end ? tap + 1 : base;
    U left = *bank_mem(v, tap + r[37]), right = *bank_mem(v, next + r[37]);
    U first = mul32(left, sub32(r[head < 2 ? 14 : 11], fraction));
    U second = mul32(right, fraction);
    U sample = add32(first, second);
    d[0x1721] = r[20] = next;
    d[0x1722] = fraction;
    d[0x1723] = offset;
    d[0x17ac + head] = sample;

    /* Parallel transfers surviving the interpolation. */
    if (head & 1) {
        r[1] = right;
        r[14] = second;
        r[15] = first;
        if (head == 3)
            r[12] = end;
    } else {
        r[1] = head == 0 ? fraction : phase;
        r[12] = second;
        r[13] = sample;
        if (head == 0)
            r[10] = first;
    }
    return sample;
}

/* Window = (1 - cos(2*pi*phase/length))^0.2. B22CC uses the resident polynomial.
   B2115 uses the positive window branch. Division still uses host math. Do not normalize the window to unity. */
static U shimmer_read_head(VM *v, U head, U base) {
    static const U division_pc[] = {0x3cd, 0x43c, 0x2ee, 0x358};
    U *r = v->reg;
    U length = v->dm[0x1797 + (head & 1)];
    U window = rounded((float)(int32_t)length);
    if (head == 0)
        r[15] = r[37];
    U phase = shimmer_phase(v, head, window);
    U sample = shimmer_interpolate(v, head, base, length, phase);
    if (head == 1)
        r[12] = window;
    if (!(head & 1))
        r[7] = 0x40c90fdbu;
    r[2] = head == 0 ? phase : head == 2 ? window : sample;
    r[4] = mul32(phase, r[7]);
    r[8] = window;
    v->pc = division_pc[head];
    bank_call(v, 0xb209b);
    /* Both library calls save the same R2 at the same stack address. */
    *bank_mem(v, r[23]) = r[2];
    r[4] = r[0];
    v->pc += 5;
    bank_call(v, 0xb22cc);
    r[4] = flags(v, sub32(r[11], r[0]));
    r[8] = 0x3e4ccccdu;
    v->pc += 6;
    bank_call(v, 0xb2115);
    /* Head 2 stores the powered gain later, at C0305. */
    v->dm[0x17a8 + head] = head == 2 ? r[4] : r[0];
    return sample;
}

/* E1799..9C advance independently. Store at the old cursor before reading,
   so that offset zero can see the new sample. Each ring reserves 65536 words. */
static U shimmer_push(VM *v, U head, U input) {
    U *d = v->dm, *r = v->reg;
    U base = 0x4f516au + head * 65536;
    U cursor = d[0x1799 + head], end = base + d[0x1797 + (head & 1)];
    d[0x1720] = cursor;
    d[0x1799 + head] = cursor + 1 < end ? cursor + 1 : base;
    *bank_mem(v, cursor + r[37]) = r[28] = input;
    if (!(head & 1))
        r[14] = 0x3f800000u;
    return shimmer_read_head(v, head, base);
}

/* C037A..C0450. Mix the shifted voices into the mono excitation.
   SHIFT2 Off skips the second ring entirely on this path. */
static void shimmer_input(VM *v) {
    U *d = v->dm, *r = v->reg;
    U dry = d[0x171a];
    U first = shimmer_push(v, 0, dry);
    U shifted = mul32(mul32(r[0], first), d[0x17b9]);
    if (!d[0x172e]) {
        U second = shimmer_push(v, 1, dry);
        shifted = add32(shifted, mul32(mul32(r[0], second), d[0x17ba]));
    }
    d[0x1714] = shifted;
    r[1] = mul32(d[0x17a6], shifted);
    r[0] = d[0x17a1];
    d[0x171a] = r[2] = flags(v, add32(r[1], mul32(r[0], dry)));
}

/* C029B..C0372. The other path processes one sample per voice. Both
   rings run even with SHIFT2 Off. Apply trim only here, after level. */
static void shimmer_pair(VM *v) {
    U *d = v->dm, *r = v->reg;
    for (U voice = 0; voice < 2; ++voice) {
        U dry = v->tiny[0x1b68 + voice];
        U delayed = shimmer_push(v, voice + 2, dry);
        U gain = r[0];
        U shifted = mul32(gain, mul32(d[0x17a4], delayed));
        d[0x17aa + voice] = gain;
        shifted = mul32(shifted, d[0x17b9 + voice]);
        shifted = mul32(shifted, d[0x17bc + voice]);
        r[0] = d[0x17a3];
        r[1] = mul32(r[0], dry);
        v->tiny[0x1b68 + voice] = r[2] = flags(v, add32(r[1], shifted));
    }
}
static SKY_CODE void shimmer_process(VM *v) {
    U *r = v->reg;
    U *s = v->other;
    int take;
    U count_d5;
    bank_start(v, IN, OUT, 16);
    /* 007 */ r[23] += 0xffffffdeu;
    /* 008 */ {
        U value = r[33];
        r[2] = value;
    }
    /* 009 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00a */ {
        U value = r[34];
        r[2] = value;
    }
    /* 00b */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00c */ {
        U value = r[35];
        r[2] = value;
    }
    /* 00d */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 00e */ {
        U value = r[16];
        r[2] = value;
    }
    /* 00f */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 010 */ {
        U value = r[17];
        r[2] = value;
    }
    /* 011 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 012 */ {
        U value = r[18];
        r[2] = value;
    }
    /* 013 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 014 */ {
        U value = r[19];
        r[2] = value;
    }
    /* 015 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 016 */ {
        U value = r[21];
        r[2] = value;
    }
    /* 017 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 018 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 019 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 01a */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 01b */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 01c */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 01d */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 01e */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[26];
    }
    /* 01f */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[25];
    }
    /* 020 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 021 */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 022 */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 023 */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 024 */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 025 */ {
        U addr = r[22] + (0xffffffdeu);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 026 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 027 */ r[1] = v->dm[0x17e4];
    /* 028 */ r[15] = 0x3f7eb852u;
    /* 029 */ {
        U value = r[8];
        r[1] = rounded(fp(r[1]) * fp(r[15]));
        r[20] = value;
    }
    /* 02a */ r[14] = 0x3a831200u;
    /* 02b */ r[15] = v->dm[0x17b6];
    /* 02c */ r[11] = rounded(fp(r[15]) * fp(r[14]));
    /* 02d */ r[0] = v->dm[0x17b5];
    /* 02e */ r[7] = 0x3ba3d700u;
    /* 02f */ r[2] = v->dm[0x17e5];
    /* 030 */ r[15] = 0x3f7fbe77u;
    /* 031 */ r[2] = rounded(fp(r[2]) * fp(r[7]));
    /* 032 */ r[15] = rounded(fp(r[0]) * fp(r[15]));
    /* 033 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 034 */ r[0] = flags(v, rounded(fp(r[11]) + fp(r[15])));
    /* 035 */ r[1] = flags(v, r[12]);
    /* 036 */ take = v->z;
    v->dm[0x17e4] = r[2];
    v->dm[0x17b5] = r[0];
    if (take)
        goto L280;
    /* 039 */ {
        U value = r[39];
        r[2] = flags(v, r[4] + 1);
        r[0] = value;
    }
    /* 03a */ r[2] = flags(v, r[2] - r[8]);
    /* 03b */ r[1] = 0x2u;
    /* 03c */ {
        U value = r[2];
        r[2] = flags(v, r[4] + r[1]);
        r[36] = value;
    }
    /* 03d */ r[2] = flags(v, r[2] - r[8]);
    /* 03e */ {
        U value = r[2];
        r[2] = flags(v, r[1] - r[2]);
        r[35] = value;
    }
    /* 03f */ {
        U value = r[2];
        r[12] = flags(v, r[12] - 1);
        r[34] = value;
    }
    /* 040 */ r[20] += r[36];
    r[2] = shift_word(r[12], (int32_t)r[0]);
    /* 041 */ r[2] = flags(v, r[2] + 1);
    /* 042 */ r[30] = 0x9df90u;
    /* 043 */ r[25] = 0x0u;
    /* 044 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
L45:;
    /* 045 */ r[2] = v->dm[0x1795];
    /* 046 */ r[0] = v->dm[0x1794];
    /* 047 */ r[11] = 0x3f800000u;
    /* 048 */ r[4] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 049 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        r[0] = rounded(fp(r[2]) * fp(r[0]));
        r[2] = *p;
    }
    /* 04a */ r[1] = v->dm[0xc6a];
    /* 04b */ r[12] = v->dm[0x1793];
    /* 04c */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 04d */ r[12] = rounded(fp(r[12]) * fp(r[4]));
    /* 04e */ v->dm[0x1728] = r[2];
    /* 04f */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[34];
        r[2] = flags(v, rounded(fp(r[12]) + fp(r[0])));
        r[0] = *p;
    }
    /* 050 */ r[8] = 0x38d1b717u;
    /* 051 */ {
        U value = r[20];
        v->z = fp(r[2]) == fp(r[8]);
        v->lt = fp(r[2]) < fp(r[8]);
        r[31] = value;
    }
    /* 052 */ r[1] = rounded(fp(r[0]) * fp(r[1]));
    /* 053 */ take = !v->lt;
    v->dm[0x1794] = r[2];
    v->dm[0x1729] = r[1];
    if (take)
        goto L5d;
    /* 056 */ r[20] = 0x3f800000u;
    /* 057 */ v->dm[0x1793] = r[20];
    /* 058 */ r[20] = 0x3f7fbe77u;
    /* 059 */ v->dm[0x1795] = r[20];
    /* 05a */ r[20] = v->dm[0x1796];
    v->dm[0x1791] = r[20];
    goto L5e;
L5d:;
/* 05d */
L5e:;
    /* 05e */ r[0] = v->dm[0x17b7];
    /* 05f */ r[12] = v->dm[0x17b0];
    /* 060 */ r[2] = v->dm[0x17b2];
    /* 061 */ r[1] = rounded(fp(r[0]) * fp(r[12]));
    /* 062 */ r[4] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 063 */ v->dm[0x17b2] = r[4];
    /* 064 */ r[8] = v->dm[0x1728];
    /* 065 */ r[15] = v->dm[0x1729];
    /* 066 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[8] = rounded(fp(r[0]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 067 */ r[4] = 0x3f000000u;
    /* 068 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 069 */ r[12] = 0x3f7fbe77u;
    /* 06a */ r[1] = flags(v, rounded(fminf(fabsf(fp(r[12])), fmaxf(-fabsf(fp(r[12])), fp(r[1])))));
    /* 06b */ v->dm[0x1714] = r[1];
    /* 06c */ r[1] = flags(v, r[2] & 0x7fffffffu);
    /* 06d */ v->z = fp(r[1]) == fp(r[0]);
    v->lt = fp(r[1]) < fp(r[0]);
    /* 06e */ v->dm[0x17b0] = r[2];
    /* 06f */ take = !v->lt;
    if (take)
        goto L78;
    /* 070 */ r[1] = v->dm[0x17b1];
    /* 071 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 072 */ take = !v->lt;
    if (take)
        goto L78;
    /* 073 */ r[20] = 0x3f800000u;
    /* 074 */ v->dm[0x17b2] = r[20];
    /* 075 */ r[20] = 0x0u;
    v->dm[0x17b0] = r[20];
    goto L79;
L78:;
/* 078 */
L79:;
    /* 079 */ r[2] = v->dm[0x172a];
    /* 07a */ v->dm[0x171f] = r[2];
    /* 07b */ r[2] = flags(v, r[2] + 1);
    /* 07c */ v->dm[0x172a] = r[2];
    /* 07d */ r[1] = v->dm[0x172b];
    /* 07e */ r[0] = v->dm[0x1756];
    /* 07f */ r[1] = flags(v, r[1] + r[0]);
    /* 080 */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 081 */ take = v->lt;
    r[20] = v->dm[0x17b0];
    v->dm[0x17b1] = r[20];
    if (take)
        goto L88;
    /* 084 */ r[20] = v->dm[0x172b];
    /* 085 */ v->dm[0x172a] = r[20];
    goto L89;
L88:;
/* 088 */
L89:;
    /* 089 */ r[2] = v->dm[0x1757];
    /* 08a */ v->dm[0x171d] = r[2];
    /* 08b */ r[2] = flags(v, r[2] + 1);
    /* 08c */ r[1] = 0xb99a6u;
    /* 08d */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 08e */ v->dm[0x1757] = r[2];
    /* 08f */ take = v->lt;
    if (take)
        goto L94;
    /* 090 */ r[20] = 0xb8086u;
    /* 091 */ v->dm[0x1757] = r[20];
    goto L95;
L94:;
/* 094 */
L95:;
    /* 095 */ r[20] = v->dm[0x1714];
    /* 096 */ v->dm[0x171a] = r[20];
    /* 097 */ r[2] = v->dm[0x171f];
    /* 098 */ r[1] = v->dm[0x172b];
    /* 099 */ r[2] = flags(v, r[2] - r[1]);
    /* 09a */ v->dm[0x1730] = r[2];
    /* 09b */ r[2] = v->dm[0x17bb];
    /* 09c */ r[2] = flags(v, r[2] - 1);
    /* 09d */ r[20] = 0x0u;
    /* 09e */ take = !v->z;
    v->dm[0x1719] = r[20];
    v->dm[0x1718] = r[20];
    if (take)
        goto L37a;
/* 0a1 */
La2:;
    /* 0a2 */ r[20] = v->dm[0x171f];
    /* 0a3 */ r[2] = v->dm[0x171a];
    /* 0a4 */ r[1] = v->dm[0x1794];
    /* 0a5 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 0a6 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 0a7 */ r[2] = v->dm[0x1791];
    /* 0a8 */ r[1] = v->dm[0x171f];
    /* 0a9 */ r[2] = flags(v, r[1] - r[2]);
    /* 0aa */ r[0] = v->dm[0x172b];
    /* 0ab */ v->z = r[2] == r[0];
    v->lt = r[2] < r[0];
    /* 0ac */ v->dm[0x171e] = r[2];
    /* 0ad */ take = !v->lt;
    if (take)
        goto Lb2;
    /* 0ae */ r[12] = v->dm[0x1756];
    /* 0af */ r[2] = flags(v, r[2] + r[12]);
    v->dm[0x171e] = r[2];
    goto Lb3;
Lb2:;
/* 0b2 */
Lb3:;
    /* 0b3 */ r[20] = v->dm[0x171e];
    /* 0b4 */ r[2] = v->dm[0x1792];
    /* 0b5 */ r[2] = flags(v, r[1] - r[2]);
    /* 0b6 */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[2] == r[0];
        v->lt = r[2] < r[0];
        r[1] = *p;
    }
    /* 0b7 */ r[0] = v->dm[0x1794];
    /* 0b8 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 0b9 */ take = !v->lt;
    v->dm[0x1788] = r[1];
    v->dm[0x171f] = r[2];
    if (take)
        goto Lc0;
    /* 0bc */ r[1] = v->dm[0x1756];
    /* 0bd */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x171f] = r[2];
    goto Lc1;
Lc0:;
/* 0c0 */
Lc1:;
    /* 0c1 */ r[2] = v->dm[0x171d];
    /* 0c2 */ r[1] = 0xb8086u;
    /* 0c3 */ r[20] = 0xb9b68u;
    /* 0c4 */ r[21] = 0xe1768u;
    /* 0c5 */ r[19] = 0xe17fau;
    /* 0c6 */ {
        U value = r[20];
        r[2] = flags(v, r[2] - r[1]);
        r[29] = value;
    }
    /* 0c7 */ {
        U value = r[20];
        r[28] = value;
    }
    /* 0c8 */ {
        U value = r[37];
        r[36] = value;
    }
    /* 0c9 */ {
        U value = r[37];
        r[15] = value;
    }
    /* 0ca */ r[13] = 0x40000000u;
    /* 0cb */ r[14] = 0x43fa0000u;
    /* 0cc */ r[9] = 0x11u;
    /* 0cd */ r[18] = 0xe1744u;
    /* 0ce */ r[17] = 0xe1732u;
    /* 0cf */ r[16] = 0xe1778u;
    /* 0d0 */ r[27] = 0x9df90u;
    /* 0d1 */ {
        U value = r[21];
        r[44] = value;
    }
    /* 0d2 */ {
        U value = r[19];
        r[26] = value;
    }
    /* 0d3 */ v->dm[0x1730] = r[2];
    /* 0d4 */ r[20] = 0xe17eau;
    /* 0d5 */ count_d5 = 16;
Ld6:;
    /* 0d6 */ {
        U value = r[36];
        r[10] = value;
    }
    /* 0d7 */ r[2] = flags(v, r[10]);
    /* 0d8 */ take = !v->z;
    if (take)
        goto Ldb;
    /* 0d9 */ r[2] = v->tiny[0x1b68];
    /* 0da */ goto Le2;
Ldb:;
    /* 0db */ {
        U value = r[29];
        r[21] = value;
    }
    /* 0dc */ r[2] = v->dm[0x1788];
    /* 0dd */ r[1] = v->dm[0x1778];
    {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[37];
        r[4] = rounded(fp(r[2]) * fp(r[1]));
        r[8] = *p;
    }
    v->pc = 0xdf;
    bank_call(v, 0xb209b);
    /* 0e0 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[1] = flags(v, r[0]);
        r[2] = *p;
    }
    /* 0e1 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
Le2:;
    /* 0e2 */ r[1] = v->dm[0x178b];
    /* 0e3 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[4] = flags(v, rounded(fp(r[11]) - fp(r[1])));
        r[0] = *p;
    }
    /* 0e4 */ v->dm[0x1714] = r[2];
    /* 0e5 */ r[12] = v->dm[0x1789];
    /* 0e6 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[37];
        r[1] = rounded(fp(r[1]) * fp(r[0]));
        r[0] = *p;
    }
    /* 0e7 */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 0e8 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 0e9 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[17] += r[38];
        r[1] = rounded(fp(r[12]) * fp(r[0]));
    }
    /* 0ea */ r[0] = rounded(fp(r[2]) * fp(r[8]));
    /* 0eb */ r[21] = v->dm[0x171f];
    /* 0ec */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 0ed */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[18] += r[38];
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    }
    /* 0ee */ v->dm[0x1716] = r[1];
    /* 0ef */ v->dm[0x1714] = r[2];
    /* 0f0 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 0f1 */ {
        U value = r[26];
        r[21] = value;
    }
    /* 0f2 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[2] = *p;
    }
    /* 0f3 */ r[1] = v->dm[0x17b5];
    /* 0f4 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 0f5 */ r[7] = v->dm[0x171f];
    /* 0f6 */ r[12] = v->dm[0x172b];
    /* 0f7 */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 0f8 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[2] = rounded(fp(r[0]) * fp(r[2]));
        r[0] = *p;
    }
    /* 0f9 */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 0fa */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 0fb */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 0fc */ r[8] = flags(v, rounded((float)(int32_t)r[1]));
    /* 0fd */ v->dm[0x1723] = r[1];
    /* 0fe */ r[1] = flags(v, r[7] - r[1]);
    /* 0ff */ r[8] = flags(v, rounded(fp(r[2]) - fp(r[8])));
    /* 100 */ r[1] = flags(v, r[1] - 1);
    /* 101 */ v->z = r[1] == r[12];
    v->lt = r[1] < r[12];
    /* 102 */ v->dm[0x17b4] = r[2];
    /* 103 */ take = !v->lt;
    v->dm[0x1722] = r[8];
    v->dm[0x171e] = r[1];
    if (take)
        goto L10b;
    /* 106 */ r[2] = v->dm[0x171e];
    /* 107 */ r[1] = v->dm[0x1756];
    /* 108 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x171e] = r[2];
    goto L10c;
L10b:;
/* 10b */
L10c:;
    /* 10c */ r[21] = v->dm[0x171e];
    /* 10d */ {
        U value = r[21];
        r[2] = value;
    }
    /* 10e */ r[2] = flags(v, r[2] - 1);
    /* 10f */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[2] == r[12];
        v->lt = r[2] < r[12];
        r[8] = *p;
    }
    /* 110 */ v->dm[0x171e] = r[2];
    /* 111 */ take = !v->lt;
    if (take)
        goto L116;
    /* 112 */ r[1] = v->dm[0x1756];
    /* 113 */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x171e] = r[2];
    goto L117;
L116:;
/* 116 */
L117:;
    /* 117 */ r[2] = v->dm[0x1730];
    /* 118 */ r[1] = v->dm[0x1731];
    /* 119 */ r[2] = flags(v, r[2] - r[1]);
    /* 11a */ r[4] = flags(v, r[2] - r[15]);
    /* 11b */ r[21] = v->dm[0x171e];
    /* 11c */ r[2] = v->dm[0x1722];
    /* 11d */ r[1] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 11e */ {
        U addr = r[21] + (r[37]);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[1]) * fp(r[8]));
        r[1] = *p;
    }
    /* 11f */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 120 */ r[1] = flags(v, r[4]);
    /* 121 */ take = !v->lt;
    r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    v->dm[0x172f] = r[4];
    if (take)
        goto L128;
    /* 124 */ r[21] = v->dm[0x172f];
    /* 125 */ r[21] += 0x1920u;
    v->dm[0x172f] = r[21];
    goto L129;
L128:;
/* 128 */
L129:;
    /* 129 */ {
        U value = r[29];
        r[8] = rounded(fp(r[0]) * fp(r[13]));
        r[19] = value;
    }
    /* 12a */ {
        U value = r[44];
        r[0] = flags(v, rounded(fp(r[8]) + fp(r[14])));
        r[21] = value;
    }
    /* 12b */ r[36] = v->dm[0x172f];
    /* 12c */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        *p = r[25];
        r[19] += r[38];
        r[8] = flags(v, fix_signed(truncf(fp(r[0]))));
    }
    /* 12d */ {
        U value = r[19];
        r[29] = value;
    }
    /* 12e */ r[19] = 0xb8086u;
    /* 12f */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[4] = *p;
    }
    /* 130 */ r[1] = rounded(fp(r[2]) * fp(r[4]));
    /* 131 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 132 */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[1])));
    /* 133 */ {
        U addr = r[27];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[27] += r[46];
        r[1] = rounded(fp(r[1]) * fp(r[4]));
    }
    /* 134 */ r[33] = v->dm[0x1730];
    /* 135 */ r[0] = flags(v, r[7] - r[8]);
    /* 136 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 137 */ {
        U addr = r[19] + (r[33]);
        U *p = bank_mem(v, addr);
        *p = r[2];
        v->z = r[0] == r[12];
        v->lt = r[0] < r[12];
    }
    /* 138 */ take = !v->lt;
    v->dm[0x1730] = r[36];
    v->dm[0x171f] = r[0];
    if (take)
        goto L140;
    /* 13b */ r[2] = v->dm[0x171f];
    /* 13c */ r[1] = v->dm[0x1756];
    /* 13d */ r[2] = flags(v, r[2] + r[1]);
    v->dm[0x171f] = r[2];
    goto L141;
L140:;
/* 140 */
L141:;
    /* 141 */ {
        U value = r[26];
        r[2] = flags(v, r[10] + 1);
        r[19] = value;
    }
    /* 142 */ {
        U value = r[21];
        r[15] = flags(v, r[9] + r[15]);
        r[44] = value;
    }
    /* 143 */ {
        U value = r[2];
        r[36] = value;
    }
    /* 144 */ r[19] += r[38];
    /* 145 */ {
        U value = r[19];
        r[26] = value;
    }
    if (--count_d5)
        goto Ld6;
    /* 146 */ {
        U addr = r[30];
        U *p = bank_mem(v, addr);
        r[30] += r[45];
        r[2] = *p;
    }
    /* 147 */ {
        U addr = r[30] + (r[46]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 148 */ {
        U addr = r[30] + (2);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[2]) + fp(r[1]));
            r[1] = rounded(fp(r[2]) - fp(r[1]));
            r[2] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 149 */ {
        U addr = r[30] + (3);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[1]) + fp(r[0]));
            r[12] = rounded(fp(r[1]) - fp(r[0]));
            r[1] = flags(v, sum);
        }
        r[8] = *p;
    }
    /* 14a */ {
        U addr = r[30] + (4);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[1]) - fp(r[8])));
        r[4] = *p;
    }
    /* 14b */ {
        U addr = r[30] + (5);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[2]) + fp(r[0]));
            r[1] = rounded(fp(r[2]) - fp(r[0]));
            r[2] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 14c */ {
        U addr = r[30] + (8);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
        r[3] = *p;
    }
    /* 14d */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[8])));
    /* 14e */ r[8] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 14f */ {
        U sum = rounded(fp(r[2]) + fp(r[4]));
        r[1] = rounded(fp(r[2]) - fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 150 */ r[10] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 151 */ {
        U sum = rounded(fp(r[15]) + fp(r[4]));
        r[15] = rounded(fp(r[15]) - fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 152 */ r[14] = flags(v, rounded(fp(r[2]) - fp(r[0])));
    /* 153 */ {
        U sum = rounded(fp(r[12]) + fp(r[4]));
        r[2] = rounded(fp(r[12]) - fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 154 */ {
        U sum = rounded(fp(r[8]) + fp(r[4]));
        r[4] = rounded(fp(r[8]) - fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 155 */ {
        U addr = r[30] + (6);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[15]) + fp(r[0])));
        r[15] = *p;
    }
    /* 156 */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[0])));
    /* 157 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[0])));
    /* 158 */ r[12] = flags(v, rounded(fp(r[12]) - fp(r[0])));
    /* 159 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 15a */ {
        U addr = r[30] + (7);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[4]) - fp(r[0])));
        r[4] = *p;
    }
    /* 15b */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 15c */ r[9] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 15d */ r[1] = flags(v, rounded(fp(r[10]) + fp(r[15])));
    /* 15e */ r[10] = flags(v, rounded(fp(r[12]) - fp(r[15])));
    /* 15f */ r[14] = flags(v, rounded(fp(r[14]) + fp(r[15])));
    /* 160 */ r[13] = flags(v, rounded(fp(r[13]) - fp(r[15])));
    /* 161 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 162 */ r[15] = flags(v, rounded(fp(r[0]) + fp(r[15])));
    /* 163 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    /* 164 */ r[0] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 165 */ {
        U addr = r[30] + (9);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[9]) - fp(r[4])));
        r[9] = *p;
    }
    /* 166 */ r[6] = flags(v, rounded(fp(r[14]) - fp(r[4])));
    /* 167 */ r[5] = flags(v, rounded(fp(r[13]) + fp(r[4])));
    /* 168 */ r[7] = flags(v, rounded(fp(r[15]) + fp(r[4])));
    /* 169 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[4])));
    /* 16a */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[4])));
    /* 16b */ {
        U sum = rounded(fp(r[8]) + fp(r[3]));
        r[4] = rounded(fp(r[8]) - fp(r[3]));
        r[8] = flags(v, sum);
    }
    /* 16c */ r[13] = flags(v, rounded(fp(r[8]) + fp(r[9])));
    /* 16d */ {
        U sum = rounded(fp(r[12]) + fp(r[3]));
        r[8] = rounded(fp(r[12]) - fp(r[3]));
        r[12] = flags(v, sum);
    }
    /* 16e */ r[15] = flags(v, rounded(fp(r[12]) + fp(r[9])));
    /* 16f */ {
        U sum = rounded(fp(r[1]) + fp(r[3]));
        r[12] = rounded(fp(r[1]) - fp(r[3]));
        r[1] = flags(v, sum);
    }
    /* 170 */ r[14] = flags(v, rounded(fp(r[8]) - fp(r[9])));
    /* 171 */ r[8] = flags(v, rounded(fp(r[1]) + fp(r[9])));
    /* 172 */ {
        U sum = rounded(fp(r[0]) + fp(r[3]));
        r[0] = rounded(fp(r[0]) - fp(r[3]));
        r[1] = flags(v, sum);
    }
    /* 173 */ r[10] = flags(v, rounded(fp(r[4]) - fp(r[9])));
    /* 174 */ r[4] = flags(v, rounded(fp(r[12]) - fp(r[9])));
    /* 175 */ r[12] = flags(v, rounded(fp(r[0]) + fp(r[9])));
    /* 176 */ r[0] = flags(v, rounded(fp(r[1]) - fp(r[9])));
    /* 177 */ {
        U sum = rounded(fp(r[2]) + fp(r[3]));
        r[2] = rounded(fp(r[2]) - fp(r[3]));
        r[1] = flags(v, sum);
    }
    /* 178 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[9])));
    /* 179 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[1];
        {
            U sum = rounded(fp(r[5]) + fp(r[3]));
            r[1] = rounded(fp(r[5]) - fp(r[3]));
            r[5] = flags(v, sum);
        }
    }
    /* 17a */ r[5] = flags(v, rounded(fp(r[5]) - fp(r[9])));
    /* 17b */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[5];
        {
            U sum = rounded(fp(r[6]) + fp(r[3]));
            r[6] = rounded(fp(r[6]) - fp(r[3]));
            r[5] = flags(v, sum);
        }
    }
    /* 17c */ r[6] = flags(v, rounded(fp(r[6]) + fp(r[9])));
    /* 17d */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[6];
        r[6] = flags(v, rounded(fp(r[5]) - fp(r[9])));
    }
    /* 17e */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[6];
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[9])));
    }
    /* 17f */ {
        U addr = r[30] + (10);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[7]) + fp(r[3]));
            r[5] = rounded(fp(r[7]) - fp(r[3]));
            r[7] = flags(v, sum);
        }
        r[6] = *p;
    }
    /* 180 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[6])));
    /* 181 */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[7] = flags(v, rounded(fp(r[7]) + fp(r[9])));
    }
    /* 182 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[9])));
        r[2] = *p;
    }
    /* 183 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[3] = flags(v, rounded(fp(r[2]) - fp(r[6])));
        r[2] = *p;
    }
    /* 184 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[6])));
    /* 185 */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[5] = flags(v, rounded(fp(r[5]) - fp(r[9])));
    }
    /* 186 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[7] = flags(v, rounded(fp(r[7]) - fp(r[6])));
        r[2] = *p;
    }
    /* 187 */ {
        U addr = r[30] + (11);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[6])));
        r[9] = *p;
    }
    /* 188 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[10] = flags(v, rounded(fp(r[10]) + fp(r[6])));
    }
    /* 189 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[13]) - fp(r[6])));
        r[2] = *p;
    }
    /* 18a */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[6])));
    /* 18b */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[7]) - fp(r[9])));
    }
    /* 18c */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[10]) + fp(r[9])));
    }
    /* 18d */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[13]) - fp(r[9])));
    }
    /* 18e */ {
        U addr = r[22] + (-11);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[12] = flags(v, rounded(fp(r[12]) + fp(r[6])));
    }
    /* 18f */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[12]) - fp(r[9])));
        r[2] = *p;
    }
    /* 190 */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[2]) - fp(r[9])));
        r[2] = *p;
    }
    /* 191 */ r[0] = flags(v, rounded(fp(r[0]) - fp(r[6])));
    /* 192 */ r[10] = flags(v, rounded(fp(r[0]) + fp(r[9])));
    /* 193 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[2]) - fp(r[9])));
        r[2] = *p;
    }
    /* 194 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[6])));
    /* 195 */ r[7] = flags(v, rounded(fp(r[3]) + fp(r[9])));
    /* 196 */ r[3] = flags(v, rounded(fp(r[1]) + fp(r[9])));
    /* 197 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[2]) - fp(r[9])));
        r[2] = *p;
    }
    /* 198 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[9])));
    /* 199 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[6])));
    }
    /* 19a */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[6])));
        r[2] = *p;
    }
    /* 19b */ r[15] = flags(v, rounded(fp(r[15]) + fp(r[6])));
    /* 19c */ r[14] = flags(v, rounded(fp(r[14]) - fp(r[6])));
    /* 19d */ {
        U addr = r[30] + (12);
        U *p = bank_mem(v, addr);
        r[5] = flags(v, rounded(fp(r[5]) + fp(r[6])));
        r[6] = *p;
    }
    /* 19e */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[6])));
    /* 19f */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[14] = flags(v, rounded(fp(r[14]) - fp(r[9])));
    }
    /* 1a0 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[9])));
        r[2] = *p;
    }
    /* 1a1 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[6])));
    /* 1a2 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[9])));
    }
    /* 1a3 */ {
        U addr = r[22] + (-11);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[15]) + fp(r[9])));
        r[2] = *p;
    }
    /* 1a4 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[6])));
    /* 1a5 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[14]) + fp(r[6])));
    }
    /* 1a6 */ {
        U addr = r[22] + (-11);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[14] = flags(v, rounded(fp(r[13]) + fp(r[6])));
    }
    /* 1a7 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[10]) - fp(r[6])));
        r[2] = *p;
    }
    /* 1a8 */ r[10] = flags(v, rounded(fp(r[7]) + fp(r[6])));
    /* 1a9 */ r[7] = flags(v, rounded(fp(r[3]) + fp(r[6])));
    /* 1aa */ r[3] = flags(v, rounded(fp(r[1]) + fp(r[6])));
    /* 1ab */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[2]) - fp(r[6])));
        r[2] = *p;
    }
    /* 1ac */ {
        U addr = r[30] + (13);
        U *p = bank_mem(v, addr);
        r[5] = flags(v, rounded(fp(r[5]) + fp(r[9])));
        r[9] = *p;
    }
    /* 1ad */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[9])));
    /* 1ae */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[0] = flags(v, rounded(fp(r[0]) - fp(r[6])));
    }
    /* 1af */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[12]) - fp(r[6])));
        r[2] = *p;
    }
    /* 1b0 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[9])));
    /* 1b1 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[6])));
    }
    /* 1b2 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[4] = flags(v, rounded(fp(r[4]) - fp(r[6])));
        r[2] = *p;
    }
    /* 1b3 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[9])));
    /* 1b4 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[15] = flags(v, rounded(fp(r[15]) - fp(r[6])));
    }
    /* 1b5 */ {
        U addr = r[22] + (-11);
        U *p = bank_mem(v, addr);
        r[5] = flags(v, rounded(fp(r[5]) + fp(r[6])));
        r[2] = *p;
    }
    /* 1b6 */ {
        U addr = r[30] + (14);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[9])));
        r[6] = *p;
    }
    /* 1b7 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[9])));
    /* 1b8 */ r[3] = flags(v, rounded(fp(r[3]) - fp(r[9])));
    /* 1b9 */ r[7] = flags(v, rounded(fp(r[7]) - fp(r[9])));
    /* 1ba */ r[10] = flags(v, rounded(fp(r[10]) - fp(r[9])));
    /* 1bb */ r[13] = flags(v, rounded(fp(r[13]) + fp(r[9])));
    /* 1bc */ r[14] = flags(v, rounded(fp(r[14]) - fp(r[9])));
    /* 1bd */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[9])));
    /* 1be */ r[12] = flags(v, rounded(fp(r[12]) + fp(r[9])));
    /* 1bf */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[9])));
    /* 1c0 */ r[4] = flags(v, rounded(fp(r[4]) - fp(r[9])));
    /* 1c1 */ r[15] = flags(v, rounded(fp(r[15]) - fp(r[9])));
    /* 1c2 */ {
        U addr = r[30] + (15);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[5]) + fp(r[9])));
        r[5] = *p;
    }
    /* 1c3 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[6])));
    /* 1c4 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[5])));
    /* 1c5 */ v->tiny[0x1b74] = r[2];
    /* 1c6 */ r[2] = flags(v, rounded(fp(r[15]) - fp(r[6])));
    /* 1c7 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[5])));
    /* 1c8 */ v->tiny[0x1b6c] = r[2];
    /* 1c9 */ r[2] = flags(v, rounded(fp(r[4]) - fp(r[6])));
    /* 1ca */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[5])));
    /* 1cb */ v->tiny[0x1b70] = r[2];
    /* 1cc */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[6])));
    /* 1cd */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[5])));
    /* 1ce */ r[9] = flags(v, rounded(fp(r[9]) - fp(r[6])));
    /* 1cf */ v->tiny[0x1b68] = r[2];
    /* 1d0 */ r[2] = flags(v, rounded(fp(r[14]) - fp(r[6])));
    /* 1d1 */ r[9] = flags(v, rounded(fp(r[9]) - fp(r[5])));
    /* 1d2 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[5])));
    /* 1d3 */ v->tiny[0x1b76] = r[9];
    /* 1d4 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) - fp(r[6])));
        r[9] = *p;
    }
    /* 1d5 */ v->tiny[0x1b77] = r[2];
    /* 1d6 */ r[2] = flags(v, rounded(fp(r[13]) + fp(r[6])));
    /* 1d7 */ r[9] = flags(v, rounded(fp(r[9]) + fp(r[6])));
    /* 1d8 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[5])));
    /* 1d9 */ r[9] = flags(v, rounded(fp(r[9]) + fp(r[5])));
    /* 1da */ v->tiny[0x1b6f] = r[2];
    /* 1db */ r[2] = flags(v, rounded(fp(r[12]) + fp(r[6])));
    /* 1dc */ v->tiny[0x1b6e] = r[9];
    /* 1dd */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[5])));
        r[9] = *p;
    }
    /* 1de */ r[9] = flags(v, rounded(fp(r[9]) + fp(r[6])));
    /* 1df */ v->tiny[0x1b73] = r[2];
    /* 1e0 */ r[9] = flags(v, rounded(fp(r[9]) + fp(r[5])));
    /* 1e1 */ r[2] = flags(v, rounded(fp(r[10]) - fp(r[6])));
    /* 1e2 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[6])));
    /* 1e3 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[5])));
    /* 1e4 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[5])));
    /* 1e5 */ v->tiny[0x1b72] = r[9];
    /* 1e6 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[1]) + fp(r[5])));
        r[9] = *p;
    }
    /* 1e7 */ v->tiny[0x1b6d] = r[0];
    /* 1e8 */ v->tiny[0x1b6b] = r[2];
    /* 1e9 */ r[9] = flags(v, rounded(fp(r[9]) - fp(r[6])));
    /* 1ea */ r[0] = flags(v, rounded(fp(r[3]) + fp(r[6])));
    /* 1eb */ r[2] = flags(v, rounded(fp(r[7]) + fp(r[6])));
    /* 1ec */ v->tiny[0x1b71] = r[1];
    /* 1ed */ r[9] = flags(v, rounded(fp(r[9]) - fp(r[5])));
    /* 1ee */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[5])));
    /* 1ef */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[5])));
    /* 1f0 */ r[21] = 0xe1758u;
    /* 1f1 */ v->tiny[0x1b6a] = r[9];
    /* 1f2 */ v->tiny[0x1b75] = r[2];
    /* 1f3 */ v->tiny[0x1b69] = r[1];
    /* 1f4 */ v->simd = 1;
    /* 1f5 */ {
        U value = r[28];
        r[20] = value;
    }
    /* 1f6 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[1] = *p;
        s[1] = *q;
    }
    /* 1f7 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 1f8 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 1f9 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 1fa */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 1fb */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 1fc */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 1fd */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 1fe */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 1ff */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 200 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 201 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 202 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 203 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 204 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 205 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 206 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 207 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 208 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 209 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 20a */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[21] += 2;
        r[2] = rounded(fp(r[1]) * fp(r[2]));
        s[2] = rounded(fp(s[1]) * fp(s[2]));
        r[1] = *p;
        s[1] = *q;
    }
    /* 20b */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 20c */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        r[20] += r[37];
        r[2] = *p;
        s[2] = *q;
    }
    /* 20d */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    s[2] = rounded(fp(s[1]) * fp(s[2]));
    /* 20e */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        U *q = bank_mem(v, addr + 1);
        *p = r[2];
        *q = s[2];
        r[20] += 2;
    }
    /* 20f */ v->simd = 0;
    /* 210 */
    /* 211 */ r[2] = v->dm[0x172e];
    /* 212 */ r[2] = flags(v, r[2] - 1);
    /* 213 */ take = !v->z;
    if (take)
        goto L219;
    /* 214 */ r[20] = v->dm[0x172c];
    /* 215 */ v->dm[0x172d] = r[20];
    /* 216 */ r[20] = v->dm[0x17b9];
    v->dm[0x17ba] = r[20];
    goto L21a;
L219:;
/* 219 */
L21a:;
    /* 21a */ r[2] = v->dm[0x1725];
    /* 21b */ r[1] = 0x41400000u;
    /* 21c */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 21d */ take = v->z;
    if (take)
        goto L373;
L21e:;
/* 21e */
L21f:;
    /* 21f */ shimmer_feedback_mix(v);
    /* 247 */ r[2] = v->dm[0x17bb];
    /* 248 */ r[2] = flags(v, r[2]);
    /* 249 */ take = (!v->lt && !v->z);
    v->dm[0x1719] = r[1];
    v->dm[0x1754] = r[12];
    if (take)
        goto L29b;
/* 24c */
L24d:;
    /* 24d */ r[2] = v->dm[0x1724];
    /* 24e */ {
        U addr = r[30] + (r[45]);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[11]) - fp(r[2])));
        r[1] = *p;
    }
    /* 24f */ r[12] = 0x3e4ccccdu;
    /* 250 */ {
        U value = r[31];
        r[2] = rounded(fp(r[2]) * fp(r[12]));
        r[20] = value;
    }
    /* 251 */ r[12] = v->dm[0x17a7];
    /* 252 */ r[2] = rounded(fp(r[2]) * fp(r[12]));
    /* 253 */ r[12] = v->dm[0x1788];
    /* 254 */ r[12] = rounded(fp(r[2]) * fp(r[12]));
    /* 255 */ r[2] = v->dm[0x1719];
    /* 256 */ r[0] = v->dm[0x178e];
    /* 257 */ v->dm[0x178c] = r[1];
    /* 258 */ r[1] = v->dm[0x178b];
    /* 259 */ r[8] = v->dm[0x1718];
    /* 25a */ r[4] = v->dm[0x178f];
    /* 25b */ r[10] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 25c */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[0])));
    /* 25d */ r[3] = flags(v, rounded(fp(r[11]) - fp(r[1])));
    /* 25e */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[0]) * fp(r[4]));
        r[11] = flags(v, sum);
    }
    /* 25f */ r[4] = v->dm[0x1790];
    /* 260 */ r[8] = rounded(fp(r[10]) * fp(r[2]));
    /* 261 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 262 */ r[2] = rounded(fp(r[11]) * fp(r[2]));
    /* 263 */ r[15] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 264 */ r[4] = v->dm[0x178d];
    /* 265 */ r[2] = flags(v, rounded(fp(r[10]) - fp(r[12])));
    /* 266 */ v->dm[0x178f] = r[12];
    /* 267 */ {
        U sum = rounded(fp(r[11]) - fp(r[15]));
        r[12] = rounded(fp(r[2]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 268 */ {
        U sum = rounded(fp(r[10]) + fp(r[12]));
        r[12] = rounded(fp(r[0]) * fp(r[4]));
        r[7] = flags(v, sum);
    }
    /* 269 */ {
        U sum = rounded(fp(r[11]) + fp(r[12]));
        r[10] = rounded(fp(r[3]) * fp(r[7]));
        r[2] = flags(v, sum);
    }
    /* 26a */ r[8] = rounded(fp(r[3]) * fp(r[2]));
    /* 26b */ r[2] = v->dm[0x1742];
    /* 26c */ r[12] = rounded(fp(r[1]) * fp(r[2]));
    /* 26d */ r[4] = v->dm[0x1743];
    /* 26e */ {
        U sum = rounded(fp(r[10]) + fp(r[12]));
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 26f */ r[4] = 0x3e99999au;
    /* 270 */ v->dm[0x1716] = r[0];
    /* 271 */ v->dm[0x1742] = r[2];
    /* 272 */ v->dm[0x171b] = r[2];
    /* 273 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[1] = flags(v, sum);
    }
    /* 274 */ r[0] = v->dm[0x17e4];
    /* 275 */ v->dm[0x1743] = r[1];
    /* 276 */ v->dm[0x171c] = r[1];
    /* 277 */ v->dm[0x1790] = r[15];
    /* 278 */ r[2] = rounded(fp(r[2]) * fp(r[0]));
    /* 279 */ {
        U addr = r[20] + (r[39]);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[1] = rounded(fp(r[1]) * fp(r[4]));
    }
    /* 27a */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 27b */ r[0] = v->dm[0x17e4];
    /* 27c */ r[2] = flags(v, r[2] - 1);
    /* 27d */ take = !v->z;
    {
        U addr = r[22] + (-2);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[1] = rounded(fp(r[1]) * fp(r[0]));
    }
    {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[20] += r[35];
    }
    if (take)
        goto L45;
L280:;
    /* 280 */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        r[33] = *p;
    }
    /* 281 */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        r[34] = *p;
    }
    /* 282 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 283 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 284 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 285 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 286 */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 287 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 288 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        r[25] = *p;
    }
    /* 289 */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        r[26] = *p;
    }
    /* 28a */ {
        U addr = r[22] + (0xfffffff2u);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 28b */ {
        U addr = r[22] + (0xfffffff3u);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 28c */ {
        U addr = r[22] + (0xfffffff4u);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 28d */ {
        U addr = r[22] + (0xffffffdeu);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 28e */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 28f */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 290 */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 291 */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 292 */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 293 */ {
        U addr = r[22] + (0xffffffe4u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 294 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 295 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 296 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 297 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 298 */ v->pc = 666;
    return;
L29b:;
    /* 29b */ shimmer_pair(v);
    goto L24d;
L373:;
    /* 373 */ r[2] = v->dm[0x1726];
    /* 374 */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 375 */ take = !v->z;
    if (take)
        goto L21e;
    /* 376 */ r[20] = 0x3f800000u;
    /* 377 */ v->dm[0x17bd] = r[20];
    goto L21f;
L37a:;
    /* 37a */ shimmer_input(v);
    goto La2;
}
