/* Exported by Twelve Study tools/export_sky.py */

/* C0309..C0352. Four state-variable sections driven by the same input.
   The last section feeds the mix from its high-pass output. */
static inline void chorale_formants(VM *v) {
    U *d = v->dm, *r = v->reg;
    const U slots[] = {0x42a, 0x430, 0x43a, 0x440};
    U low[4], high[4], band[4], drive[4], old[4];
    U input = d[0x2bc];
    for (int i = 0; i < 4; i++) {
        U *state = d + slots[i];
        U frequency = state[0], damping = state[1];
        old[i] = state[4];
        low[i] = add32(mul32(frequency, old[i]), state[5]);
        drive[i] = sub32(mul32(damping, input), low[i]);
        high[i] = sub32(drive[i], mul32(damping, old[i]));
        band[i] = add32(old[i], mul32(frequency, high[i]));
        state[4] = band[i];
        state[5] = low[i];
    }
    d[0x2cc] = mul32(low[0], *bank_mem(v, r[22] - 10));
    d[0x2cd] = mul32(band[1], d[0x432]);
    d[0x2ce] = mul32(band[2], d[0x43c]);
    d[0x2cf] = mul32(d[0x442], high[3]);
    d[0x2d0] = d[0x2cc] & 0x7fffffffu;
    /* Live outputs and scratch values observed at the next branch. */
    *bank_mem(v, r[22] - 4) = v->table[0x201];
    r[0] = v->table[0x201];
    r[1] = band[2];
    r[2] = d[0x2ce];
    r[3] = d[0x430];
    r[4] = old[3];
    r[6] = input;
    r[8] = d[0x2d0];
    r[10] = mul32(d[0x441], input);
    r[11] = drive[3];
    r[12] = high[3];
    r[13] = low[3];
    r[14] = low[2];
    r[15] = high[2];
    v->lt = fp(r[0]) < fp(r[8]);
    v->z = fp(r[0]) == fp(r[8]);
}

/* C0353..C0368 and C0373..C038D. The first two formants each have a
   separate envelope. Choose attack/release BEFORE flooring the old level.
   Only the history term is floored. The result can fall below 0.1. */
static U chorale_envelope(VM *v, U band, U magnitude) {
    U *history = &v->table[0x201 + band];
    const U floor_level = 0x3dcccccdu;
    U pole = fp(*history) < fp(magnitude) ? 0x3f7ae148u : 0x3f7fbe77u;
    U previous = fp(*history) < fp(floor_level) ? floor_level : *history;
    v->dm[0x480] = pole;
    v->reg[20] = fp(*history) < fp(floor_level) ? floor_level : pole;
    *history = add32(mul32(magnitude, sub32(0x3f800000u, pole)), mul32(pole, previous));
    return *history;
}

/* Normalize the low-pass and the first band-pass with B209B. Keep the
   resident division call and the order of the two products (0.1*x)/env. */
static inline void chorale_normalize(VM *v) {
    U *d = v->dm, *r = v->reg;
    const U unity = 0x3f800000u, target = 0x3dcccccdu;
    for (U band = 0; band < 2; ++band) {
        U sample = d[0x2cc + band];
        U magnitude = d[0x2d0 + band] = sample & 0x7fffffffu;
        U envelope = chorale_envelope(v, band, magnitude);
        r[8] = flags(v, envelope);
        r[4] = unity;
        v->pc = band ? 0x38d : 0x368;
        bank_call(v, 0xb209b);
        d[0x2cc + band] = mul32(mul32(sample, target), r[0]);
    }
    r[2] = d[0x2cd];
    r[3] = d[0x44d];
    r[15] = add32(mul32(d[0x345], target), unity);
}

/* C00E8..C0104. Two 32-bit LCGs with distinct increments. The firmware
   scale 0x39000074 is slightly larger than 4/32768. Retain the rounding
   step before truncation: the two endpoints have smaller selection bins. */
static U chorale_candidate(U *state, U increment) {
    state[0] = state[0] * 0x41c64e6du + increment;
    state[1] = (state[0] >> 16) & 0x7fffu;
    U scaled = mul32(rounded((float)state[1]), 0x39000074u);
    U biased = add32(scaled, 0x3f000000u);
    state[2] = fix_signed(truncf(fp(biased)));
    return biased;
}
static void chorale_candidates(VM *v) {
    U *r = v->reg;
    r[1] = chorale_candidate(v->dm + 0x2d5, 0xd431u);
    chorale_candidate(v->dm + 0x2d2, 0x3039u);
    r[2] = flags(v, v->dm[0x2d7]);
    r[7] = 0x39000074u;
    r[8] = mul32(rounded((float)v->dm[0x2d6]), r[7]);
    r[11] = 0x41c64e6du;
    r[12] = 0x3f000000u;
    r[13] = 0x7fffu;
}

/* C0565..C0581. Enter only after the counter passes 1000. Saturate
   until the instantaneous magnitude exceeds five times the smoothed one.
   RANDOM latches the two current candidates and keeps the continuous phase. */
static void chorale_onset(VM *v) {
    U *d = v->dm, *r = v->reg;
    r[2] = mul32(d[0x3e7], 0x40a00000u);
    r[1] = v->table[0x1fd];
    d[0x3e8] = r[36] = 1000;
    v->lt = fp(r[2]) < fp(r[1]);
    v->z = fp(r[2]) == fp(r[1]);
    if (!v->lt)
        return;

    r[12] = 0x3f000000u;
    U phase = v->table[0x1fe];
    U nearest = fix_signed(truncf(fp(add32(phase, r[12]))));
    v->table[0x200] = rounded((float)(int32_t)nearest);
    d[0x3e8] = r[37];
    r[1] = 6;
    r[2] = d[0x398];
    v->lt = (int32_t)r[2] < 6;
    v->z = r[2] == 6;
    if (v->z) {
        v->table[0x200] = r[20];
        d[0x396] = d[0x2d4];
        d[0x397] = r[20] = d[0x2d7];
    }
}

/* C0149..C0168. Use the magnitude of the sum (opposite channels
   cancel), not a sum of magnitudes. Exactly 1.0 survives the phase wrap. */
static int chorale_track(VM *v) {
    U *d = v->dm, *r = v->reg;
    U phase = add32(v->table[0x1fb], 0x3adc3372u);
    if (fp(phase) > 1.f)
        phase = sub32(phase, 0x3f800000u);
    v->table[0x1fb] = v->table[0x1fe] = r[20] = phase;
    U sum = add32(d[0x2ba], d[0x2bb]);
    *bank_mem(v, r[22] - 4) = sum;
    U magnitude = v->table[0x1fd] = sum & 0x7fffffffu;
    r[12] = 0x3f7faaceu;
    r[0] = mul32(d[0x3e7], r[12]);
    d[0x3e7] = add32(mul32(magnitude, 0x3aaa6400u), r[0]);
    r[1] = 1000;
    r[2] = ++d[0x3e8];
    v->z = r[2] == 1000;
    v->lt = (int32_t)r[2] > 1000;
    return v->lt;
}
static SKY_CODE void chorale_process(VM *v) {
    U *r = v->reg;
    int take;
    U count_85, count_13c, count_257, count_2a2, count_3e2, count_4fe, count_505, count_50a;
    bank_start(v, IN, OUT, 16);
    /* 053 */ r[23] += 0xffffffcau;
    /* 054 */ {
        U value = r[35];
        r[2] = value;
    }
    /* 055 */ {
        U addr = r[22] + (0xffffffd4u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 056 */ {
        U value = r[16];
        r[2] = value;
    }
    /* 057 */ {
        U addr = r[22] + (0xffffffd5u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 058 */ {
        U value = r[17];
        r[2] = value;
    }
    /* 059 */ {
        U addr = r[22] + (0xffffffd6u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 05a */ {
        U value = r[18];
        r[2] = value;
    }
    /* 05b */ {
        U addr = r[22] + (0xffffffd7u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 05c */ {
        U value = r[19];
        r[2] = value;
    }
    /* 05d */ {
        U addr = r[22] + (0xffffffd8u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 05e */ {
        U value = r[21];
        r[2] = value;
    }
    /* 05f */ {
        U addr = r[22] + (0xffffffd3u);
        U *p = bank_mem(v, addr);
        *p = r[15];
    }
    /* 060 */ {
        U addr = r[22] + (0xffffffd2u);
        U *p = bank_mem(v, addr);
        *p = r[14];
    }
    /* 061 */ {
        U addr = r[22] + (0xffffffd1u);
        U *p = bank_mem(v, addr);
        *p = r[13];
    }
    /* 062 */ {
        U addr = r[22] + (0xffffffd0u);
        U *p = bank_mem(v, addr);
        *p = r[11];
    }
    /* 063 */ {
        U addr = r[22] + (0xffffffdcu);
        U *p = bank_mem(v, addr);
        *p = r[31];
    }
    /* 064 */ {
        U addr = r[22] + (0xffffffdbu);
        U *p = bank_mem(v, addr);
        *p = r[30];
    }
    /* 065 */ {
        U addr = r[22] + (0xffffffdau);
        U *p = bank_mem(v, addr);
        *p = r[27];
    }
    /* 066 */ {
        U addr = r[22] + (0xffffffcfu);
        U *p = bank_mem(v, addr);
        *p = r[10];
    }
    /* 067 */ {
        U addr = r[22] + (0xffffffceu);
        U *p = bank_mem(v, addr);
        *p = r[9];
    }
    /* 068 */ {
        U addr = r[22] + (0xffffffcdu);
        U *p = bank_mem(v, addr);
        *p = r[7];
    }
    /* 069 */ {
        U addr = r[22] + (0xffffffccu);
        U *p = bank_mem(v, addr);
        *p = r[6];
    }
    /* 06a */ {
        U addr = r[22] + (0xffffffcbu);
        U *p = bank_mem(v, addr);
        *p = r[5];
    }
    /* 06b */ {
        U addr = r[22] + (0xffffffcau);
        U *p = bank_mem(v, addr);
        *p = r[3];
    }
    /* 06c */ {
        U addr = r[22] + (0xffffffd9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 06d */ r[0] = v->dm[0x34c];
    /* 06e */ r[13] = 0x3f7fbe77u;
    /* 06f */ {
        U value = r[4];
        r[14] = rounded(fp(r[0]) * fp(r[13]));
        r[21] = value;
    }
    /* 070 */ r[0] = v->dm[0x2de];
    /* 071 */ r[4] = 0x3ba3d700u;
    /* 072 */ {
        U value = r[8];
        r[0] = rounded(fp(r[0]) * fp(r[4]));
        r[19] = value;
    }
    /* 073 */ r[1] = v->dm[0x394];
    /* 074 */ r[11] = 0x3a831200u;
    /* 075 */ r[4] = 0x3f7eb852u;
    /* 076 */ r[8] = v->dm[0x34d];
    /* 077 */ {
        U value = r[12];
        r[12] = rounded(fp(r[1]) * fp(r[4]));
        r[15] = value;
    }
    /* 078 */ r[8] = rounded(fp(r[8]) * fp(r[11]));
    /* 079 */ r[1] = v->dm[0x395];
    /* 07a */ r[4] = 0x3ba3d700u;
    /* 07b */ {
        U sum = rounded(fp(r[8]) + fp(r[14]));
        r[8] = rounded(fp(r[1]) * fp(r[4]));
        r[14] = flags(v, sum);
    }
    /* 07c */ r[2] = v->dm[0x2dd];
    /* 07d */ r[4] = 0x3f7eb852u;
    /* 07e */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[1] = rounded(fp(r[2]) * fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 07f */ r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 080 */ r[20] = 0xe0306u;
    /* 081 */ r[18] = 0xe0316u;
    /* 082 */ v->dm[0x34c] = r[14];
    /* 083 */ v->dm[0x394] = r[2];
    /* 084 */ v->dm[0x2dd] = r[1];
    /* 085 */ count_85 = 16;
L86:;
    /* 086 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[2] = *p;
    }
    /* 087 */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[1] = rounded(fp(r[2]) * fp(r[13]));
        r[2] = *p;
    }
    /* 088 */ r[2] = rounded(fp(r[2]) * fp(r[11]));
    /* 089 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 08a */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
    }
    if (--count_85)
        goto L86;
    /* 08b */ r[36] = v->dm[0x396];
    /* 08c */ r[20] = 0xe039au;
    /* 08d */ r[9] = 0x3909418fu;
    /* 08e */ r[14] = v->dm[0x3c4];
    /* 08f */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 090 */ r[20] = 0xe03a6u;
    /* 091 */ r[16] = 0xe03a0u;
    /* 092 */ r[1] = rounded(fp(r[2]) * fp(r[9]));
    /* 093 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[4] = rounded(fp(r[2]) * fp(r[14]));
        r[8] = *p;
    }
    /* 094 */ r[20] = 0xe03acu;
    v->dm[0x3cc] = r[1];
    v->pc = 0x96;
    bank_call(v, 0xb209b);
    /* 097 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 098 */ r[20] = 0xe03b2u;
    /* 099 */ {
        U addr = r[16] + (r[36]);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 09a */ r[4] = rounded(fp(r[6]) * fp(r[14]));
    v->dm[0x3ce] = r[0];
    v->pc = 0x9c;
    bank_call(v, 0xb209b);
    /* 09d */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[6]) * fp(r[9]));
        r[2] = *p;
    }
    /* 09e */ r[10] = 0x3ccccccdu;
    /* 09f */ r[4] = 0x41200000u;
    /* 0a0 */ v->dm[0x3cf] = r[0];
    /* 0a1 */ v->dm[0x3cd] = r[1];
    /* 0a2 */ r[8] = rounded(fp(r[2]) * fp(r[10]));
    /* 0a3 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xa5;
    bank_call(v, 0xb2115);
    r[23]++;
    /* 0a6 */ r[17] = 0xe03b8u;
    /* 0a7 */ r[36] = v->dm[0x396];
    /* 0a8 */ r[2] = v->dm[0x3e1];
    /* 0a9 */ r[14] = 0x3d4ccccdu;
    /* 0aa */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[2] = rounded(fp(r[0]) * fp(r[2]));
        r[1] = *p;
    }
    /* 0ab */ r[8] = rounded(fp(r[1]) * fp(r[14]));
    /* 0ac */ r[4] = 0x41200000u;
    /* 0ad */ v->dm[0x3d0] = r[2];
    /* 0ae */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xb0;
    bank_call(v, 0xb2115);
    r[23]++;
    /* 0b1 */ r[18] = 0xe03beu;
    /* 0b2 */ r[36] = v->dm[0x396];
    /* 0b3 */ r[4] = 0x41200000u;
    /* 0b4 */ v->dm[0x3d1] = r[0];
    /* 0b5 */ {
        U addr = r[18] + (r[36]);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 0b6 */ r[8] = rounded(fp(r[2]) * fp(r[14]));
    /* 0b7 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xb9;
    bank_call(v, 0xb2115);
    r[23]++;
    /* 0ba */ r[36] = v->dm[0x397];
    /* 0bb */ r[20] = 0xe039au;
    /* 0bc */ r[6] = v->dm[0x3c4];
    /* 0bd */ {
        U addr = r[16] + (r[36]);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 0be */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[3] = rounded(fp(r[5]) * fp(r[9]));
        r[2] = *p;
    }
    /* 0bf */ r[20] = 0xe03a6u;
    /* 0c0 */ r[1] = rounded(fp(r[2]) * fp(r[9]));
    /* 0c1 */ r[4] = rounded(fp(r[2]) * fp(r[6]));
    /* 0c2 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    /* 0c3 */ r[20] = 0xe03b2u;
    /* 0c4 */ v->dm[0x3d3] = r[1];
    /* 0c5 */ v->dm[0x3d2] = r[0];
    /* 0c6 */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    r[20] = 0xe03acu;
    v->pc = 0xc8;
    bank_call(v, 0xb209b);
    /* 0c9 */ r[4] = rounded(fp(r[5]) * fp(r[6]));
    /* 0ca */ {
        U addr = r[20] + (r[36]);
        U *p = bank_mem(v, addr);
        r[8] = *p;
    }
    v->dm[0x3d5] = r[0];
    v->pc = 0xcc;
    bank_call(v, 0xb209b);
    /* 0cd */ r[35] = 0x3u;
    /* 0ce */ v->dm[0x3d4] = r[3];
    /* 0cf */ r[4] = 0x41200000u;
    /* 0d0 */ r[8] = rounded(fp(r[9]) * fp(r[10]));
    /* 0d1 */ v->dm[0x3d6] = r[0];
    /* 0d2 */ v->dm[0x3f3] = r[35];
    /* 0d3 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xd5;
    bank_call(v, 0xb2115);
    r[23]++;
    /* 0d6 */ r[36] = v->dm[0x397];
    /* 0d7 */ r[2] = v->dm[0x3e1];
    /* 0d8 */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 0d9 */ {
        U addr = r[17] + (r[36]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 0da */ r[8] = rounded(fp(r[1]) * fp(r[14]));
    /* 0db */ r[4] = 0x41200000u;
    /* 0dc */ v->dm[0x3d7] = r[2];
    /* 0dd */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xdf;
    bank_call(v, 0xb2115);
    r[23]++;
    /* 0e0 */ r[36] = v->dm[0x397];
    /* 0e1 */ r[4] = 0x41200000u;
    /* 0e2 */ v->dm[0x3d8] = r[0];
    /* 0e3 */ {
        U addr = r[18] + (r[36]);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 0e4 */ r[8] = rounded(fp(r[2]) * fp(r[14]));
    /* 0e5 */ {
        U addr = r[23];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[23] += r[39];
    }
    v->pc = 0xe7;
    bank_call(v, 0xb2115);
    r[23]++;
    /* 0e8 */ chorale_candidates(v);
    /* 105 */ r[2] = flags(v, r[15]);
    /* 106 */ take = v->z;
    v->dm[0x3d9] = r[0];
    v->dm[0x3f4] = r[35];
    if (take)
        goto L54e;
    /* 109 */ {
        U value = r[19];
        r[2] = flags(v, r[15] - 1);
        r[28] = value;
    }
    /* 10a */ r[2] = r[2] >> 1;
    /* 10b */ r[12] = flags(v, r[2] + 1);
    /* 10c */ r[2] = 0x3a031400u;
    /* 10d */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 10e */ {
        U addr = r[22] + (0xfffffff1u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 10f */ r[2] = v->dm[0x342];
    /* 110 */ r[1] = 0x41000000u;
    /* 111 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 112 */ r[5] = 0x3a031400u;
    /* 113 */ r[2] = v->dm[0x3ce];
    /* 114 */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 115 */ {
        U addr = r[22] + (0xfffffff0u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 116 */ r[2] = v->dm[0x3cf];
    /* 117 */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 118 */ {
        U addr = r[22] + (0xffffffefu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 119 */ r[2] = v->dm[0x3d0];
    /* 11a */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 11b */ {
        U addr = r[22] + (0xffffffeeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 11c */ r[2] = v->dm[0x3d1];
    /* 11d */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 11e */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 11f */ r[2] = v->dm[0x3d2];
    /* 120 */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 121 */ {
        U addr = r[22] + (0xffffffecu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 122 */ r[2] = v->dm[0x3d5];
    /* 123 */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 124 */ {
        U addr = r[22] + (0xffffffebu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 125 */ r[2] = v->dm[0x3d6];
    /* 126 */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 127 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 128 */ r[2] = v->dm[0x3d7];
    /* 129 */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 12a */ {
        U addr = r[22] + (0xffffffe9u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 12b */ r[2] = v->dm[0x3d8];
    /* 12c */ r[2] = rounded(fp(r[2]) * fp(r[5]));
    /* 12d */ {
        U addr = r[22] + (0xffffffe8u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 12e */ r[2] = v->dm[0x2d9];
    /* 12f */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 130 */ r[2] = 0x40000u;
    /* 131 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 132 */ r[2] = flags(v, r[0] + r[2]);
    /* 133 */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 134 */ r[2] = 0x3f800000u;
    /* 135 */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 136 */ {
        U addr = r[22] + (0xfffffffdu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 137 */ r[2] = v->dm[0x33f];
    /* 138 */ r[8] = 0x3f800000u;
    /* 139 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 13a */ r[27] = 0x0u;
    /* 13b */ {
        U addr = r[22] + (0xffffffdeu);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 13c */ count_13c = r[12];
    if (!count_13c || count_13c > 100000)
        bank_fail(v, "loop", count_13c);
L13d:;
    /* 13d */ r[2] = v->dm[0x3f2];
    /* 13e */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[1] = flags(v, r[2] + 1);
        r[2] = *p;
    }
    /* 13f */ r[0] = 0x3u;
    /* 140 */ v->z = (int32_t)r[0] == (int32_t)r[1];
    v->lt = (int32_t)r[0] < (int32_t)r[1];
    /* 141 */ v->dm[0x3f2] = r[1];
    /* 142 */ r[12] = v->dm[0xc6a];
    /* 143 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[2] = rounded(fp(r[2]) * fp(r[12]));
        r[1] = *p;
    }
    /* 144 */ {
        U value = r[21];
        r[1] = rounded(fp(r[1]) * fp(r[12]));
        r[29] = value;
    }
    /* 145 */ take = v->lt;
    v->dm[0x2ba] = r[2];
    v->dm[0x2bb] = r[1];
    if (take)
        goto L582;
/* 148 */
L149:;
    /* 149 */ if (chorale_track(v))
        goto L565;
L169:;
    /* 169 */ r[2] = v->dm[0x3e6];
    /* 16a */ r[4] = 0x3f7eb852u;
    /* 16b */ r[0] = v->table[0x1ff];
    /* 16c */ r[12] = 0x3e4ccccdu;
    /* 16d */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 16e */ r[1] = v->table[0x200];
    /* 16f */ r[4] = 0x3ba3d700u;
    /* 170 */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 171 */ r[12] = 0x3f800000u;
    /* 172 */ r[1] = rounded(fp(r[1]) * fp(r[4]));
    /* 173 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[12])));
    /* 174 */ r[6] = flags(v, rounded(fp(r[1]) + fp(r[2])));
    /* 175 */ r[12] = 0x3951b717u;
    /* 176 */ v->dm[0x3e6] = r[6];
    /* 177 */ r[8] = v->dm[0x3c7];
    /* 178 */ r[1] = v->dm[0x3c8];
    /* 179 */ r[2] = v->dm[0x3dc];
    /* 17a */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 17b */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        *p = r[0];
    }
    /* 17c */ r[12] = v->dm[0x3cc];
    /* 17d */ {
        U addr = r[22] + (0xfffffffau);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    /* 17e */ r[3] = v->dm[0x3dd];
    /* 17f */ r[0] = v->dm[0x3cd];
    /* 180 */ r[12] = v->dm[0x3d3];
    /* 181 */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    /* 182 */ r[12] = v->dm[0x3d4];
    /* 183 */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    /* 184 */ r[12] = v->dm[0x349];
    /* 185 */ {
        U addr = r[22] + (0xffffffe5u);
        U *p = bank_mem(v, addr);
        *p = r[12];
    }
    /* 186 */ {
        U addr = r[22] + (0xfffffffbu);
        U *p = bank_mem(v, addr);
        *p = r[0];
    }
    /* 187 */ r[10] = v->dm[0x343];
    /* 188 */ r[0] = 0x3dcccccdu;
    /* 189 */ r[0] = rounded(fp(r[0]) * fp(r[10]));
    /* 18a */ r[0] = rounded(fp(r[0]) * fp(r[12]));
    /* 18b */ {
        U addr = r[22] + (0xffffffddu);
        U *p = bank_mem(v, addr);
        *p = r[0];
    }
    /* 18c */ r[0] = 0x3f800000u;
    /* 18d */ r[15] = flags(v, rounded(fp(r[0]) - fp(r[6])));
    /* 18e */ r[0] = v->dm[0x3c5];
    /* 18f */ r[7] = 0x3f7fdf3bu;
    /* 190 */ {
        U addr = r[22] + (-28);
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[12] = rounded(fp(r[8]) * fp(r[7]));
    }
    /* 191 */ {
        U addr = r[22] + (-16);
        U *p = bank_mem(v, addr);
        r[13] = rounded(fp(r[2]) * fp(r[7]));
        r[0] = *p;
    }
    /* 192 */ {
        U addr = r[22] + (-17);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) + fp(r[12])));
        r[2] = *p;
    }
    /* 193 */ r[11] = v->dm[0x3c6];
    /* 194 */ {
        U addr = r[22] + (-29);
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[12] = rounded(fp(r[1]) * fp(r[7]));
    }
    /* 195 */ v->dm[0x3c7] = r[0];
    /* 196 */ {
        U addr = r[22] + (-29);
        U *p = bank_mem(v, addr);
        r[14] = flags(v, rounded(fp(r[2]) + fp(r[12])));
        r[8] = *p;
    }
    r[4] = 0x3f800000u;
    v->pc = 0x198;
    bank_call(v, 0xb209b);
    /* 199 */ {
        U addr = r[22] + (-21);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[3]) * fp(r[7]));
        r[2] = *p;
    }
    /* 19a */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[14];
        r[3] = flags(v, rounded(fp(r[2]) + fp(r[13])));
    }
    /* 19b */ v->dm[0x3fe] = r[14];
    /* 19c */ v->dm[0x3c8] = r[14];
    /* 19d */ v->dm[0x3f7] = r[0];
    /* 19e */ v->dm[0x410] = r[3];
    /* 19f */ v->dm[0x3dc] = r[3];
    /* 1a0 */ r[2] = rounded(fp(r[11]) * fp(r[7]));
    /* 1a1 */ {
        U addr = r[22] + (0xffffffe2u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 1a2 */ {
        U addr = r[22] + (0xffffffeau);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 1a3 */ r[11] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 1a4 */ r[12] = rounded(fp(r[14]) * fp(r[15]));
    /* 1a5 */ r[8] = rounded(fp(r[11]) * fp(r[6]));
    /* 1a6 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[8] = rounded(fp(r[3]) * fp(r[6]));
        r[2] = flags(v, sum);
    }
    /* 1a7 */ v->dm[0x416] = r[11];
    /* 1a8 */ v->dm[0x3dd] = r[11];
    /* 1a9 */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 1aa */ {
        U addr = r[22] + (0xffffffe3u);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 1ab */ r[12] = rounded(fp(r[2]) * fp(r[15]));
    /* 1ac */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 1ad */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = rounded(fp(r[0]) * fp(r[15]));
    }
    /* 1ae */ r[1] = v->dm[0x3ca];
    /* 1af */ {
        U addr = r[22] + (-11);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[12] = rounded(fp(r[1]) * fp(r[7]));
    }
    /* 1b0 */ {
        U addr = r[22] + (0xffffffedu);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 1b1 */ r[2] = v->dm[0x3c9];
    /* 1b2 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 1b3 */ {
        U addr = r[22] + (-18);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[2]) * fp(r[7]));
        r[2] = *p;
    }
    /* 1b4 */ v->dm[0x3ca] = r[1];
    /* 1b5 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 1b6 */ r[0] = rounded(fp(r[1]) * fp(r[15]));
    /* 1b7 */ r[1] = v->dm[0x3da];
    /* 1b8 */ v->dm[0x3c9] = r[2];
    /* 1b9 */ r[14] = rounded(fp(r[2]) * fp(r[15]));
    /* 1ba */ r[2] = v->dm[0x3cb];
    /* 1bb */ r[1] = rounded(fp(r[1]) * fp(r[7]));
    /* 1bc */ {
        U addr = r[22] + (0xffffffe1u);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 1bd */ r[1] = v->dm[0x3db];
    /* 1be */ r[1] = rounded(fp(r[1]) * fp(r[7]));
    /* 1bf */ {
        U addr = r[22] + (0xffffffe0u);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 1c0 */ r[1] = v->dm[0x3de];
    /* 1c1 */ {
        U addr = r[22] + (-23);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[1]) * fp(r[7]));
        r[1] = *p;
    }
    /* 1c2 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 1c3 */ r[8] = rounded(fp(r[1]) * fp(r[6]));
    /* 1c4 */ v->dm[0x3de] = r[1];
    /* 1c5 */ {
        U addr = r[22] + (-20);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[8]) + fp(r[14]));
            r[12] = rounded(fp(r[2]) * fp(r[7]));
            r[1] = flags(v, sum);
        }
        r[2] = *p;
    }
    /* 1c6 */ v->dm[0x3e3] = r[1];
    /* 1c7 */ r[1] = v->dm[0x3e0];
    /* 1c8 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 1c9 */ {
        U addr = r[22] + (-15);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[1]) * fp(r[7]));
        r[1] = *p;
    }
    /* 1ca */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 1cb */ v->dm[0x3cb] = r[2];
    /* 1cc */ r[14] = rounded(fp(r[2]) * fp(r[15]));
    /* 1cd */ r[2] = v->dm[0x3df];
    /* 1ce */ v->dm[0x3e0] = r[1];
    /* 1cf */ {
        U addr = r[22] + (-24);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[2]) * fp(r[7]));
        r[2] = *p;
    }
    /* 1d0 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 1d1 */ r[12] = rounded(fp(r[2]) * fp(r[6]));
    /* 1d2 */ r[8] = rounded(fp(r[1]) * fp(r[6]));
    /* 1d3 */ r[1] = flags(v, rounded(fp(r[8]) + fp(r[14])));
    /* 1d4 */ r[0] = flags(v, rounded(fp(r[12]) + fp(r[0])));
    /* 1d5 */ v->dm[0x3df] = r[2];
    /* 1d6 */ v->dm[0x3e4] = r[0];
    /* 1d7 */ v->dm[0x3e5] = r[1];
    /* 1d8 */ r[14] = v->dm[0x345];
    /* 1d9 */ r[4] = 0x3dcccccdu;
    /* 1da */ {
        U addr = r[22] + (-27);
        U *p = bank_mem(v, addr);
        r[2] = rounded(fp(r[14]) * fp(r[4]));
        r[1] = *p;
    }
    /* 1db */ r[2] = rounded(fp(r[2]) * fp(r[1]));
    /* 1dc */ r[8] = 0x3f800000u;
    /* 1dd */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[8]) - fp(r[2])));
        r[8] = *p;
    }
    r[4] = 0x3f800000u;
    v->pc = 0x1df;
    bank_call(v, 0xb209b);
    /* 1e0 */ {
        U addr = r[22] + (0xffffffddu);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 1e1 */ r[8] = 0x3f800000u;
    /* 1e2 */ {
        U addr = r[22] + (-25);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[8]) + fp(r[1]));
            r[12] = rounded(fp(r[8]) - fp(r[1]));
            r[8] = flags(v, sum);
        }
        r[1] = *p;
    }
    /* 1e3 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[1] = rounded(fp(r[1]) * fp(r[10]));
        r[2] = *p;
    }
    /* 1e4 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[14] = flags(v, rounded(fp(r[14]) - fp(r[1])));
        r[1] = *p;
    }
    /* 1e5 */ {
        U value = r[3];
        r[9] = rounded(fp(r[13]) * fp(r[2]));
        r[2] = value;
    }
    /* 1e6 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[3] = rounded(fp(r[8]) * fp(r[1]));
        r[1] = *p;
    }
    /* 1e7 */ {
        U addr = r[22] + (-27);
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[1] = rounded(fp(r[1]) * fp(r[12]));
    }
    /* 1e8 */ r[4] = 0x3f800000u;
    /* 1e9 */ {
        U value = r[2];
        r[8] = value;
    }
    {
        U addr = r[22] + (0xfffffff8u);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    v->pc = 0x1eb;
    bank_call(v, 0xb209b);
    /* 1ec */ {
        U addr = r[22] + (-30);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[3]) * fp(r[5]));
        r[2] = *p;
    }
    /* 1ed */ {
        U addr = r[22] + (-28);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[8]) + fp(r[2])));
        r[1] = *p;
    }
    /* 1ee */ v->dm[0x3fc] = r[2];
    /* 1ef */ {
        U addr = r[22] + (-25);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[1]) * fp(r[7]));
        r[1] = *p;
    }
    /* 1f0 */ r[1] = rounded(fp(r[1]) * fp(r[14]));
    /* 1f1 */ v->dm[0x345] = r[14];
    /* 1f2 */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        r[8] = flags(v, rounded(fp(r[10]) + fp(r[1])));
        r[1] = *p;
    }
    /* 1f3 */ {
        U value = r[0];
        r[1] = rounded(fp(r[13]) * fp(r[1]));
        r[10] = value;
    }
    /* 1f4 */ v->dm[0x343] = r[8];
    /* 1f5 */ {
        U addr = r[22] + (-31);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fabsf(fp(r[8])));
            r[8] = rounded(fp(r[1]) * fp(r[5]));
            r[7] = flags(v, sum);
        }
        r[1] = *p;
    }
    /* 1f6 */ {
        U addr = r[22] + (-32);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[8]) + fp(r[1])));
        r[0] = *p;
    }
    /* 1f7 */ {
        U addr = r[22] + (-27);
        U *p = bank_mem(v, addr);
        r[8] = rounded(fp(r[9]) * fp(r[5]));
        r[4] = *p;
    }
    /* 1f8 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[3] = flags(v, rounded(fp(r[8]) + fp(r[0])));
        r[0] = *p;
    }
    /* 1f9 */ {
        U value = r[11];
        r[8] = rounded(fp(r[0]) * fp(r[5]));
        r[1] = value;
    }
    /* 1fa */ {
        U value = r[1];
        r[0] = flags(v, rounded(fp(r[8]) + fp(r[12])));
        r[8] = value;
    }
    /* 1fb */ v->dm[0x3fd] = r[4];
    /* 1fc */ v->dm[0x3f6] = r[0];
    /* 1fd */ v->dm[0x3c6] = r[2];
    /* 1fe */ v->dm[0x40e] = r[13];
    /* 1ff */ {
        U addr = r[22] + (-29);
        U *p = bank_mem(v, addr);
        r[14] = rounded(fp(r[2]) * fp(r[15]));
        r[2] = *p;
    }
    /* 200 */ r[11] = rounded(fp(r[4]) * fp(r[15]));
    /* 201 */ r[4] = 0x3f800000u;
    /* 202 */ r[15] = rounded(fp(r[0]) * fp(r[15]));
    /* 203 */ v->dm[0x3f8] = r[2];
    v->dm[0x3c5] = r[0];
    v->pc = 0x205;
    bank_call(v, 0xb209b);
    /* 206 */ {
        U value = r[10];
        r[8] = rounded(fp(r[3]) * fp(r[6]));
        r[2] = value;
    }
    /* 207 */ {
        U sum = rounded(fp(r[8]) + fp(r[14]));
        r[12] = rounded(fp(r[0]) * fp(r[6]));
        r[1] = flags(v, sum);
    }
    /* 208 */ r[8] = rounded(fp(r[13]) * fp(r[6]));
    /* 209 */ v->dm[0x415] = r[0];
    /* 20a */ {
        U addr = r[22] + (-11);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[8]) + fp(r[15]));
            r[2] = rounded(fp(r[2]) * fp(r[6]));
            r[0] = flags(v, sum);
        }
        r[8] = *p;
    }
    /* 20b */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    /* 20c */ r[12] = flags(v, rounded(fp(r[11]) + fp(r[12])));
    /* 20d */ r[8] = 0x3951b717u;
    /* 20e */ v->dm[0x42b] = r[2];
    /* 20f */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        v->z = fp(r[7]) == fp(r[8]);
        v->lt = fp(r[7]) < fp(r[8]);
        r[2] = *p;
    }
    /* 210 */ v->dm[0x432] = r[2];
    /* 211 */ {
        U addr = r[22] + (0xfffffff6u);
        U *p = bank_mem(v, addr);
        r[2] = *p;
    }
    /* 212 */ v->dm[0x40f] = r[10];
    /* 213 */ v->dm[0x3da] = r[13];
    /* 214 */ v->dm[0x3db] = r[3];
    /* 215 */ v->dm[0x414] = r[3];
    /* 216 */ v->dm[0x430] = r[1];
    /* 217 */ v->dm[0x42a] = r[0];
    /* 218 */ take = !v->lt;
    v->dm[0x431] = r[12];
    v->dm[0x42c] = r[2];
    if (take)
        goto L224;
    /* 21b */ r[2] = v->dm[0x343];
    /* 21c */ r[1] = v->dm[0x344];
    /* 21d */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 21e */ take = !v->lt;
    if (take)
        goto L224;
    /* 21f */ r[20] = 0x3f800000u;
    /* 220 */ v->dm[0x345] = r[20];
    /* 221 */ r[20] = 0x0u;
    v->dm[0x343] = r[20];
    goto L225;
L224:;
/* 224 */
L225:;
    /* 225 */ r[2] = v->dm[0x2d8];
    /* 226 */ v->dm[0x2c2] = r[2];
    /* 227 */ r[2] = flags(v, r[2] + 1);
    /* 228 */ v->dm[0x2d8] = r[2];
    /* 229 */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 22a */ v->z = r[2] == r[1];
    v->lt = r[2] < r[1];
    /* 22b */ take = v->lt;
    r[20] = v->dm[0x343];
    v->dm[0x344] = r[20];
    if (take)
        goto L231;
    /* 22e */ r[20] = v->dm[0x2d9];
    /* 22f */ v->dm[0x2d8] = r[20];
    /* 230 */ goto L232;
L231:;
/* 231 */
L232:;
    /* 232 */ r[8] = 0x3f800000u;
    /* 233 */ r[2] = v->dm[0x343];
    /* 234 */ r[9] = v->dm[0x394];
    /* 235 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
        r[1] = *p;
    }
    /* 236 */ r[7] = 0x3f000000u;
    /* 237 */ r[2] = rounded(fp(r[9]) * fp(r[2]));
    /* 238 */ r[12] = rounded(fp(r[1]) * fp(r[7]));
    /* 239 */ r[1] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 23a */ v->dm[0x2ca] = r[1];
    /* 23b */ r[1] = flags(v, rounded((float)(int32_t)r[1]));
    /* 23c */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 23d */ r[14] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 23e */ r[15] = rounded(fp(r[14]) * fp(r[14]));
    /* 23f */ r[2] = flags(v, rounded(fp(r[15]) - fp(r[14])));
    /* 240 */ r[2] = rounded(fp(r[2]) * fp(r[7]));
    /* 241 */ v->dm[0x2be] = r[2];
    /* 242 */ r[2] = rounded(fp(r[14]) * fp(r[7]));
    /* 243 */ r[1] = rounded(fp(r[14]) * fp(r[2]));
    /* 244 */ r[0] = v->dm[0x2d9];
    /* 245 */ r[2] = v->dm[0x2c2];
    /* 246 */ r[2] = flags(v, r[2] - r[0]);
    /* 247 */ r[0] = 0x3fc00000u;
    /* 248 */ r[0] = rounded(fp(r[14]) * fp(r[0]));
    /* 249 */ r[0] = flags(v, rounded(fp(r[8]) - fp(r[0])));
    /* 24a */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[0])));
    /* 24b */ r[4] = 0x40000000u;
    /* 24c */ v->dm[0x2c0] = r[1];
    /* 24d */ {
        U value = r[12];
        r[1] = rounded(fp(r[14]) * fp(r[4]));
        r[4] = value;
    }
    /* 24e */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 24f */ v->dm[0x2bf] = r[1];
    /* 250 */ r[20] = 0xe03eeu;
    /* 251 */ r[21] = 0xe03eau;
    /* 252 */ r[19] = v->dm[0x2d9];
    /* 253 */ r[0] = 0xfffc0001u;
    /* 254 */ r[14] = 0x3fffeu;
    /* 255 */ r[15] = 0x40000u;
    /* 256 */ r[1] = 0xfffffffeu;
    /* 257 */ count_257 = 2;
L258:;
    /* 258 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[12] = *p;
    }
    /* 259 */ r[8] = flags(v, r[2] - r[12]);
    /* 25a */ r[12] = v->dm[0x2ca];
    /* 25b */ r[12] = flags(v, r[8] + r[12]);
    /* 25c */ r[12] = flags(v, r[12]);
    /* 25d */ take = !v->lt;
    if (take)
        goto L260;
    /* 25e */ r[12] = flags(v, r[12] + r[15]);
    /* 25f */ goto L261;
L260:;
/* 260 */
L261:;
    /* 261 */ {
        U value = r[12];
        r[13] = flags(v, r[12] + 1);
        r[36] = value;
    }
    /* 262 */ v->z = (int32_t)r[13] == (int32_t)r[15];
    v->lt = (int32_t)r[13] < (int32_t)r[15];
    /* 263 */ r[11] = v->dm[0x2be];
    /* 264 */ take = v->lt;
    {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    r[11] = rounded(fp(r[10]) * fp(r[11]));
    if (take)
        goto L269;
    /* 267 */ r[13] = flags(v, r[12] + r[0]);
    /* 268 */ goto L26a;
L269:;
/* 269 */
L26a:;
    /* 26a */ {
        U value = r[13];
        r[12] = flags(v, r[13] + 1);
        r[36] = value;
    }
    /* 26b */ r[10] = v->dm[0x2bf];
    /* 26c */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 26d */ v->z = (int32_t)r[12] == (int32_t)r[15];
    v->lt = (int32_t)r[12] < (int32_t)r[15];
    /* 26e */ take = v->lt;
    r[10] = rounded(fp(r[6]) * fp(r[10]));
    r[3] = flags(v, rounded(fp(r[11]) + fp(r[10])));
    if (take)
        goto L273;
    /* 271 */ r[12] = flags(v, r[13] + r[0]);
    /* 272 */ goto L274;
L273:;
/* 273 */
L274:;
    /* 274 */ {
        U value = r[12];
        r[12] = flags(v, r[8] + r[1]);
        r[36] = value;
    }
    /* 275 */ r[6] = v->dm[0x2c0];
    /* 276 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[10] = *p;
    }
    /* 277 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[13] = rounded(fp(r[10]) * fp(r[4]));
        r[11] = *p;
    }
    /* 278 */ {
        U value = r[2];
        r[2] = rounded(fp(r[11]) * fp(r[6]));
        r[36] = value;
    }
    /* 279 */ r[2] = flags(v, rounded(fp(r[3]) + fp(r[2])));
    /* 27a */ r[13] = flags(v, rounded(fp(r[2]) - fp(r[13])));
    /* 27b */ r[2] = rounded(fp(r[10]) * fp(r[13]));
    /* 27c */ r[2] = flags(v, rounded(fp(r[4]) + fp(r[2])));
    /* 27d */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, r[12]);
    }
    /* 27e */ take = !v->lt;
    if (take)
        goto L281;
    /* 27f */ r[2] = flags(v, r[8] + r[14]);
    /* 280 */ goto L282;
L281:;
/* 281 */
L282:;
    /* 282 */ {
        U value = r[13];
        r[4] = value;
    }
    /* 283 */
    /* 284 */ if (--count_257)
        goto L258;
    /* 285 */ v->dm[0x305] = r[2];
    /* 286 */ r[8] = 0x3f800000u;
    /* 287 */ r[2] = v->dm[0x345];
    /* 288 */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 289 */ r[2] = rounded(fp(r[9]) * fp(r[2]));
    /* 28a */ r[12] = flags(v, fix_signed(truncf(fp(r[2]))));
    /* 28b */ v->dm[0x2ca] = r[12];
    /* 28c */ r[12] = flags(v, rounded((float)(int32_t)r[12]));
    /* 28d */ v->dm[0x2cb] = r[2];
    /* 28e */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    /* 28f */ r[2] = flags(v, rounded(fp(r[8]) - fp(r[2])));
    /* 290 */ r[12] = 0x3fc00000u;
    /* 291 */ r[12] = rounded(fp(r[2]) * fp(r[12]));
    /* 292 */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[8] = rounded(fp(r[2]) * fp(r[7]));
        r[12] = flags(v, sum);
    }
    /* 293 */ r[8] = rounded(fp(r[2]) * fp(r[8]));
    /* 294 */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 295 */ r[4] = 0x40000000u;
    /* 296 */ v->dm[0x2c0] = r[12];
    /* 297 */ r[12] = rounded(fp(r[2]) * fp(r[2]));
    /* 298 */ r[8] = rounded(fp(r[2]) * fp(r[4]));
    /* 299 */ r[2] = flags(v, rounded(fp(r[12]) - fp(r[2])));
    /* 29a */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[4] = rounded(fp(r[2]) * fp(r[7]));
        r[2] = flags(v, sum);
    }
    /* 29b */ v->dm[0x2bc] = r[13];
    /* 29c */ r[21] = 0xe03ecu;
    /* 29d */ r[20] = 0xe03f0u;
    /* 29e */ r[6] = v->dm[0x305];
    /* 29f */ v->dm[0x2bf] = r[2];
    /* 2a0 */ v->dm[0x2be] = r[4];
    /* 2a1 */ r[3] = v->dm[0x2bc];
    /* 2a2 */ count_2a2 = 2;
L2a3:;
    /* 2a3 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[2] = *p;
    }
    /* 2a4 */ r[2] = flags(v, r[6] - r[2]);
    /* 2a5 */ r[12] = v->dm[0x2ca];
    /* 2a6 */ r[12] = flags(v, r[2] + r[12]);
    /* 2a7 */ r[12] = flags(v, r[12]);
    /* 2a8 */ take = !v->lt;
    if (take)
        goto L2ab;
    /* 2a9 */ r[12] = flags(v, r[12] + r[15]);
    /* 2aa */ goto L2ac;
L2ab:;
/* 2ab */
L2ac:;
    /* 2ac */ {
        U value = r[12];
        r[8] = flags(v, r[12] + 1);
        r[36] = value;
    }
    /* 2ad */ v->z = (int32_t)r[8] == (int32_t)r[15];
    v->lt = (int32_t)r[8] < (int32_t)r[15];
    /* 2ae */ r[4] = v->dm[0x2be];
    /* 2af */ take = v->lt;
    {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    r[4] = rounded(fp(r[13]) * fp(r[4]));
    if (take)
        goto L2b4;
    /* 2b2 */ r[8] = flags(v, r[12] + r[0]);
    /* 2b3 */ goto L2b5;
L2b4:;
/* 2b4 */
L2b5:;
    /* 2b5 */ {
        U value = r[8];
        r[10] = flags(v, r[8] + 1);
        r[36] = value;
    }
    /* 2b6 */ r[12] = v->dm[0x2bf];
    /* 2b7 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 2b8 */ v->z = (int32_t)r[10] == (int32_t)r[15];
    v->lt = (int32_t)r[10] < (int32_t)r[15];
    /* 2b9 */ take = v->lt;
    r[12] = rounded(fp(r[13]) * fp(r[12]));
    r[9] = flags(v, rounded(fp(r[4]) + fp(r[12])));
    if (take)
        goto L2be;
    /* 2bc */ r[10] = flags(v, r[8] + r[0]);
    /* 2bd */ goto L2bf;
L2be:;
/* 2be */
L2bf:;
    /* 2bf */ {
        U value = r[10];
        r[11] = flags(v, r[2] + r[1]);
        r[36] = value;
    }
    /* 2c0 */ r[13] = v->dm[0x2c0];
    /* 2c1 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[38];
        r[4] = *p;
    }
    /* 2c2 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        r[12] = rounded(fp(r[4]) * fp(r[3]));
        r[8] = *p;
    }
    /* 2c3 */ {
        U value = r[6];
        r[8] = rounded(fp(r[8]) * fp(r[13]));
        r[36] = value;
    }
    /* 2c4 */ r[8] = flags(v, rounded(fp(r[9]) + fp(r[8])));
    /* 2c5 */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 2c6 */ r[8] = rounded(fp(r[4]) * fp(r[12]));
    /* 2c7 */ r[8] = flags(v, rounded(fp(r[3]) + fp(r[8])));
    /* 2c8 */ {
        U addr = r[19] + (r[36]);
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[8] = flags(v, r[11]);
    }
    /* 2c9 */ take = !v->lt;
    if (take)
        goto L2cc;
    /* 2ca */ r[6] = flags(v, r[2] + r[14]);
    /* 2cb */ goto L2cd;
L2cc:;
    /* 2cc */ {
        U value = r[11];
        r[6] = value;
    }
L2cd:;
    /* 2cd */ {
        U value = r[12];
        r[3] = value;
    }
    /* 2ce */ if (--count_2a2)
        goto L2a3;
    /* 2cf */ v->dm[0x305] = r[6];
    /* 2d0 */ {
        U addr = r[22] + (0xfffffffeu);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 2d1 */ r[1] = v->dm[0x305];
    /* 2d2 */ r[1] = flags(v, r[0] + r[1]);
    /* 2d3 */ v->dm[0x2c2] = r[1];
    /* 2d4 */ r[2] = v->dm[0x33d];
    /* 2d5 */ r[1] = v->dm[0x33c];
    /* 2d6 */ r[0] = 0x3f800000u;
    /* 2d7 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 2d8 */ r[2] = flags(v, rounded(fp(r[0]) - fp(r[2])));
    /* 2d9 */ r[0] = v->dm[0x33b];
    /* 2da */ r[2] = rounded(fp(r[0]) * fp(r[2]));
    /* 2db */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 2dc */ r[1] = 0x38d1b717u;
    /* 2dd */ v->z = fp(r[2]) == fp(r[1]);
    v->lt = fp(r[2]) < fp(r[1]);
    /* 2de */ v->dm[0x304] = r[10];
    /* 2df */ take = !v->lt;
    v->dm[0x2bc] = r[12];
    v->dm[0x33c] = r[2];
    if (take)
        goto L2e9;
    /* 2e2 */ r[20] = 0x3f800000u;
    /* 2e3 */ v->dm[0x33b] = r[20];
    /* 2e4 */ r[20] = 0x3f7fbe77u;
    /* 2e5 */ v->dm[0x33d] = r[20];
    /* 2e6 */ r[20] = v->dm[0x338];
    v->dm[0x337] = r[20];
    goto L2ea;
L2e9:;
/* 2e9 */
L2ea:;
    /* 2ea */ r[2] = v->dm[0x2d9];
    /* 2eb */ {
        U addr = r[22] + (0xffffffe6u);
        U *p = bank_mem(v, addr);
        *p = r[2];
    }
    /* 2ec */ r[20] = v->dm[0x2c2];
    /* 2ed */ r[12] = v->dm[0x337];
    /* 2ee */ {
        U value = r[20];
        r[2] = value;
    }
    /* 2ef */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, r[2] - r[12]);
        r[8] = *p;
    }
    /* 2f0 */ r[0] = v->dm[0x33c];
    /* 2f1 */ r[1] = v->dm[0x2bc];
    /* 2f2 */ v->z = r[12] == r[8];
    v->lt = r[12] < r[8];
    /* 2f3 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 2f4 */ take = !v->lt;
    v->dm[0x2c1] = r[12];
    {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    if (take)
        goto L2fb;
    /* 2f7 */ r[20] = v->dm[0x2c1];
    /* 2f8 */ r[20] += 0x40000u;
    v->dm[0x2c1] = r[20];
    goto L2fc;
L2fb:;
/* 2fb */
L2fc:;
    /* 2fc */ r[20] = v->dm[0x2c1];
    /* 2fd */ r[1] = 0xfffedb08u;
    /* 2fe */ r[2] = flags(v, r[2] + r[1]);
    /* 2ff */ {
        U addr = r[20] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[2] == r[8];
        v->lt = r[2] < r[8];
        r[1] = *p;
    }
    /* 300 */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 301 */ take = !v->lt;
    v->dm[0x2c2] = r[2];
    v->dm[0x2bc] = r[1];
    if (take)
        goto L308;
    /* 304 */ r[20] = v->dm[0x2c2];
    /* 305 */ r[20] += 0x40000u;
    v->dm[0x2c2] = r[20];
    goto L309;
L308:;
/* 308 */
L309:;
    /* 309 */ chorale_formants(v);
    chorale_normalize(v);
    /* 390 */ r[11] = rounded(fp(r[3]) * fp(r[6]));
    /* 391 */ r[6] = v->dm[0x450];
    /* 392 */ r[0] = v->dm[0x44c];
    /* 393 */ r[1] = v->dm[0x3e3];
    /* 394 */ r[12] = v->dm[0x451];
    /* 395 */ r[8] = rounded(fp(r[0]) * fp(r[6]));
    /* 396 */ r[13] = rounded(fp(r[2]) * fp(r[1]));
    /* 397 */ v->dm[0x2cd] = r[2];
    /* 398 */ {
        U sum = rounded(fp(r[8]) + fp(r[12]));
        r[12] = rounded(fp(r[3]) * fp(r[6]));
        r[1] = flags(v, sum);
    }
    /* 399 */ r[14] = v->dm[0x348];
    /* 39a */ r[2] = v->dm[0x343];
    /* 39b */ r[4] = 0x3dcccccdu;
    /* 39c */ {
        U addr = r[22] + (-25);
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[2] = rounded(fp(r[2]) * fp(r[4]));
    }
    /* 39d */ r[1] = 0x3f800000u;
    /* 39e */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 39f */ {
        U addr = r[22] + (-25);
        U *p = bank_mem(v, addr);
        r[13] = rounded(fp(r[13]) * fp(r[2]));
        r[2] = *p;
    }
    /* 3a0 */ r[8] = flags(v, rounded(fp(r[11]) - fp(r[2])));
    /* 3a1 */ r[1] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    /* 3a2 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[1] = rounded(fp(r[0]) * fp(r[1]));
    }
    /* 3a3 */ r[1] = flags(v, rounded(fp(r[6]) + fp(r[1])));
    /* 3a4 */ v->dm[0x450] = r[1];
    /* 3a5 */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        *p = r[1];
    }
    /* 3a6 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 3a7 */ v->dm[0x451] = r[1];
    /* 3a8 */ r[4] = v->dm[0x2ce];
    /* 3a9 */ r[2] = v->dm[0x3e4];
    /* 3aa */ r[0] = v->dm[0x2cf];
    /* 3ab */ r[1] = v->dm[0x3e5];
    /* 3ac */ r[2] = rounded(fp(r[2]) * fp(r[4]));
    /* 3ad */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 3ae */ {
        U addr = r[22] + (-3);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
        r[1] = *p;
    }
    /* 3af */ r[1] = rounded(fp(r[1]) * fp(r[2]));
    /* 3b0 */ r[12] = v->dm[0x346];
    /* 3b1 */ r[2] = v->dm[0x34e];
    /* 3b2 */ r[0] = rounded(fp(r[2]) * fp(r[12]));
    /* 3b3 */ r[4] = flags(v, rounded(fp(r[14]) - fp(r[0])));
    /* 3b4 */ r[0] = v->dm[0x2cc];
    /* 3b5 */ r[0] = rounded(fp(r[0]) * fp(r[15]));
    /* 3b6 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[13])));
    /* 3b7 */ {
        U addr = r[22] + (-4);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[0]) + fp(r[1])));
        r[0] = *p;
    }
    /* 3b8 */ r[15] = rounded(fp(r[1]) * fp(r[7]));
    /* 3b9 */ r[1] = v->dm[0x44e];
    /* 3ba */ r[1] = rounded(fp(r[1]) * fp(r[0]));
    /* 3bb */ r[0] = v->dm[0x33a];
    /* 3bc */ r[8] = rounded(fp(r[1]) * fp(r[0]));
    /* 3bd */ r[0] = rounded(fp(r[2]) * fp(r[4]));
    /* 3be */ v->dm[0x336] = r[1];
    /* 3bf */ r[1] = flags(v, rounded(fp(r[8]) + fp(r[15])));
    /* 3c0 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[12])));
    /* 3c1 */ v->dm[0x2bc] = r[1];
    /* 3c2 */ r[1] = flags(v, r[0] & 0x7fffffffu);
    /* 3c3 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 3c4 */ take = !v->lt;
    v->dm[0x348] = r[4];
    v->dm[0x346] = r[0];
    if (take)
        goto L3d0;
    /* 3c7 */ r[2] = v->dm[0x346];
    /* 3c8 */ r[1] = v->dm[0x347];
    /* 3c9 */ v->z = fp(r[1]) == fp(r[2]);
    v->lt = fp(r[1]) < fp(r[2]);
    /* 3ca */ take = !v->lt;
    if (take)
        goto L3d0;
    /* 3cb */ r[20] = 0x3f800000u;
    /* 3cc */ v->dm[0x348] = r[20];
    /* 3cd */ r[20] = 0x0u;
    v->dm[0x346] = r[20];
    goto L3d1;
L3d0:;
/* 3d0 */
L3d1:;
    /* 3d1 */ r[20] = v->dm[0x346];
    /* 3d2 */ v->dm[0x347] = r[20];
    /* 3d3 */ r[20] = v->dm[0x2bc];
    /* 3d4 */ v->dm[0x2c6] = r[20];
    /* 3d5 */ r[16] = 0xe0384u;
    /* 3d6 */ r[19] = 0xe0326u;
    /* 3d7 */ {
        U value = r[37];
        r[15] = value;
    }
    /* 3d8 */ r[18] = 0xe0374u;
    /* 3d9 */ r[30] = 0x9df00u;
    /* 3da */ r[21] = 0xe02f2u;
    /* 3db */ r[31] = 0x9df00u;
    /* 3dc */ r[17] = 0xb8000u;
    /* 3dd */ r[11] = 0x3f800000u;
    /* 3de */ r[20] = 0xe02e0u;
    /* 3df */ {
        U addr = r[22] + (0xffffffdfu);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 3e0 */ {
        U addr = r[22] + (0xffffffdeu);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 3e1 */ {
        U value = r[16];
        r[44] = value;
    }
    /* 3e2 */ count_3e2 = 16;
L3e3:;
    /* 3e3 */ r[2] = flags(v, r[15]);
    /* 3e4 */ take = !v->z;
    if (take)
        goto L3e7;
    /* 3e5 */ r[2] = v->tiny[0x0];
    /* 3e6 */ goto L3ed;
L3e7:;
    /* 3e7 */ r[2] = v->dm[0x2c6];
    /* 3e8 */ r[1] = v->dm[0x326];
    {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[37];
        r[4] = rounded(fp(r[2]) * fp(r[1]));
        r[8] = *p;
    }
    v->pc = 0x3ea;
    bank_call(v, 0xb209b);
    /* 3eb */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        r[17] += r[37];
        r[1] = flags(v, r[0]);
        r[2] = *p;
    }
    /* 3ec */ r[2] = flags(v, rounded(fp(r[1]) + fp(r[2])));
L3ed:;
    /* 3ed */ {
        U value = r[44];
        r[14] = rounded(fp(r[2]) * fp(r[3]));
        r[16] = value;
    }
    /* 3ee */ {
        U addr = r[18];
        U *p = bank_mem(v, addr);
        r[18] += r[38];
        r[2] = *p;
    }
    /* 3ef */ r[1] = v->dm[0x34c];
    /* 3f0 */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 3f1 */ r[4] = v->dm[0x33f];
    /* 3f2 */ r[12] = v->dm[0x33e];
    /* 3f3 */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 3f4 */ {
        U addr = r[19];
        U *p = bank_mem(v, addr);
        r[19] += r[38];
        r[2] = rounded(fp(r[0]) * fp(r[2]));
        r[13] = *p;
    }
    /* 3f5 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[1] = rounded(fp(r[2]) * fp(r[1]));
        r[2] = *p;
    }
    /* 3f6 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[37];
        r[2] = rounded(fp(r[2]) * fp(r[4]));
        r[6] = *p;
    }
    /* 3f7 */ r[8] = 0x3f800000u;
    /* 3f8 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[14])));
    /* 3f9 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
        r[4] = flags(v, rounded(fp(r[8]) - fp(r[12])));
    }
    /* 3fa */ r[10] = flags(v, rounded(fp(r[1]) + fp(r[13])));
    /* 3fb */ r[8] = rounded(fp(r[2]) * fp(r[4]));
    /* 3fc */ r[12] = rounded(fp(r[12]) * fp(r[6]));
    /* 3fd */ r[1] = flags(v, fix_signed(truncf(fp(r[10]))));
    /* 3fe */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 3ff */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        *p = r[12];
        r[21] += r[38];
        r[14] = flags(v, rounded((float)(int32_t)r[1]));
    }
    /* 400 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    /* 401 */ r[0] = flags(v, rounded(fp(r[10]) - fp(r[14])));
    /* 402 */ r[12] = 0x3fc00000u;
    /* 403 */ r[4] = rounded(fp(r[0]) * fp(r[7]));
    /* 404 */ r[12] = rounded(fp(r[0]) * fp(r[12]));
    /* 405 */ {
        U sum = rounded(fp(r[11]) - fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[4]));
        r[12] = flags(v, sum);
    }
    /* 406 */ r[12] = flags(v, rounded(fp(r[8]) + fp(r[12])));
    /* 407 */ r[16] = v->dm[0x2c2];
    /* 408 */ v->dm[0x2c0] = r[12];
    /* 409 */ r[4] = 0x40000000u;
    /* 40a */ {
        U value = r[16];
        r[12] = rounded(fp(r[0]) * fp(r[0]));
        r[14] = value;
    }
    /* 40b */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[8] = rounded(fp(r[0]) * fp(r[4]));
    }
    /* 40c */ v->dm[0x2c9] = r[0];
    /* 40d */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[12]) - fp(r[0])));
        r[4] = *p;
    }
    /* 40e */ {
        U sum = rounded(fp(r[8]) - fp(r[12]));
        r[8] = rounded(fp(r[0]) * fp(r[7]));
        r[12] = flags(v, sum);
    }
    /* 40f */ r[0] = flags(v, r[14] - r[1]);
    /* 410 */ r[0] = flags(v, r[0] - 1);
    /* 411 */ v->z = r[0] == r[4];
    v->lt = r[0] < r[4];
    /* 412 */ take = !v->lt;
    v->dm[0x34b] = r[10];
    v->dm[0x2c1] = r[0];
    if (take)
        goto L419;
    /* 415 */ r[16] = v->dm[0x2c1];
    /* 416 */ r[16] += 0x40000u;
    v->dm[0x2c1] = r[16];
    goto L41a;
L419:;
/* 419 */
L41a:;
    /* 41a */ r[16] = v->dm[0x2c1];
    /* 41b */ {
        U value = r[16];
        r[0] = value;
    }
    /* 41c */ r[0] = flags(v, r[0] + 1);
    /* 41d */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        v->z = r[0] == r[9];
        v->lt = r[0] < r[9];
        r[4] = *p;
    }
    /* 41e */ r[4] = rounded(fp(r[8]) * fp(r[4]));
    /* 41f */ take = v->lt;
    {
        U addr = r[31];
        U *p = bank_mem(v, addr);
        *p = r[4];
        r[31] += r[45];
    }
    v->dm[0x2c1] = r[0];
    if (take)
        goto L425;
    /* 422 */ r[36] = v->dm[0x2d9];
    /* 423 */ v->dm[0x2c1] = r[36];
    /* 424 */ goto L426;
L425:;
/* 425 */
L426:;
    /* 426 */ r[16] = v->dm[0x2c1];
    /* 427 */ {
        U value = r[16];
        r[0] = value;
    }
    /* 428 */ r[10] = flags(v, r[0] + 1);
    /* 429 */ {
        U addr = r[16] + (r[37]);
        U *p = bank_mem(v, addr);
        r[0] = *p;
    }
    /* 42a */ r[0] = rounded(fp(r[12]) * fp(r[0]));
    /* 42b */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[4])));
    /* 42c */ {
        U addr = r[31];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[31] += r[45];
        v->z = r[10] == r[9];
        v->lt = r[10] < r[9];
    }
    /* 42d */ v->dm[0x2c1] = r[10];
    /* 42e */ take = v->lt;
    if (take)
        goto L432;
    /* 42f */ r[36] = v->dm[0x2d9];
    /* 430 */ v->dm[0x2c1] = r[36];
    /* 431 */ goto L433;
L432:;
/* 432 */
L433:;
    /* 433 */ r[0] = 0x40000000u;
    /* 434 */ r[16] = v->dm[0x2c1];
    /* 435 */ {
        U addr = r[31];
        U *p = bank_mem(v, addr);
        r[31] += r[45];
        r[0] = rounded(fp(r[13]) * fp(r[0]));
        r[13] = *p;
    }
    /* 436 */ r[10] = 0x43fa0000u;
    /* 437 */ {
        U addr = r[17];
        U *p = bank_mem(v, addr);
        *p = r[27];
        r[17] += r[38];
        r[0] = flags(v, rounded(fp(r[0]) + fp(r[10])));
    }
    /* 438 */ {
        U addr = r[16];
        U *p = bank_mem(v, addr);
        r[16] += r[38];
        r[10] = flags(v, fix_signed(truncf(fp(r[0]))));
        r[0] = *p;
    }
    /* 439 */ r[4] = v->dm[0x2c0];
    /* 43a */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        r[0] = rounded(fp(r[4]) * fp(r[0]));
        r[4] = *p;
    }
    /* 43b */ r[0] = flags(v, rounded(fp(r[13]) + fp(r[0])));
    /* 43c */ {
        U addr = r[31];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[31] += r[46];
        r[0] = flags(v, r[14] - r[10]);
    }
    /* 43d */ v->z = r[0] == r[4];
    v->lt = r[0] < r[4];
    /* 43e */ take = !v->lt;
    v->dm[0x2c1] = r[16];
    v->dm[0x2c2] = r[0];
    if (take)
        goto L445;
    /* 441 */ r[16] = v->dm[0x2c2];
    /* 442 */ r[16] += 0x40000u;
    v->dm[0x2c2] = r[16];
    goto L446;
L445:;
/* 445 */
L446:;
    /* 446 */ {
        U value = r[44];
        r[15] = flags(v, r[15] + 1);
        r[16] = value;
    }
    /* 447 */ r[16] += r[38];
    /* 448 */ {
        U value = r[16];
        r[44] = value;
    }
    if (--count_3e2)
        goto L3e3;
    /* 449 */ v->dm[0x2ca] = r[1];
    /* 44a */ v->dm[0x2bc] = r[2];
    /* 44b */ {
        U addr = r[30] + (r[46]);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 44c */ {
        U addr = r[30];
        U *p = bank_mem(v, addr);
        r[30] += r[45];
        r[2] = *p;
    }
    /* 44d */ {
        U addr = r[30] + (2);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[2]) + fp(r[1]));
            r[1] = rounded(fp(r[2]) - fp(r[1]));
            r[2] = flags(v, sum);
        }
        r[0] = *p;
    }
    /* 44e */ v->dm[0x2bf] = r[12];
    /* 44f */ v->dm[0x2be] = r[8];
    /* 450 */ {
        U addr = r[30] + (3);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[1]) + fp(r[0]));
            r[12] = rounded(fp(r[1]) - fp(r[0]));
            r[1] = flags(v, sum);
        }
        r[8] = *p;
    }
    /* 451 */ {
        U addr = r[30] + (4);
        U *p = bank_mem(v, addr);
        r[14] = flags(v, rounded(fp(r[1]) - fp(r[8])));
        r[15] = *p;
    }
    /* 452 */ {
        U sum = rounded(fp(r[2]) + fp(r[0]));
        r[1] = rounded(fp(r[2]) - fp(r[0]));
        r[2] = flags(v, sum);
    }
    /* 453 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[8])));
    /* 454 */ {
        U addr = r[30] + (5);
        U *p = bank_mem(v, addr);
        r[4] = flags(v, rounded(fp(r[12]) + fp(r[8])));
        r[12] = *p;
    }
    /* 455 */ r[13] = flags(v, rounded(fp(r[1]) - fp(r[8])));
    /* 456 */ {
        U sum = rounded(fp(r[2]) + fp(r[15]));
        r[1] = rounded(fp(r[2]) - fp(r[15]));
        r[2] = flags(v, sum);
    }
    /* 457 */ r[0] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 458 */ r[8] = flags(v, rounded(fp(r[1]) - fp(r[12])));
    /* 459 */ {
        U sum = rounded(fp(r[14]) + fp(r[15]));
        r[1] = rounded(fp(r[14]) - fp(r[15]));
        r[2] = flags(v, sum);
    }
    /* 45a */ r[11] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    /* 45b */ r[14] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 45c */ {
        U addr = r[30] + (6);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[4]) + fp(r[15]));
            r[1] = rounded(fp(r[4]) - fp(r[15]));
            r[2] = flags(v, sum);
        }
        r[4] = *p;
    }
    /* 45d */ r[9] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    /* 45e */ r[10] = flags(v, rounded(fp(r[1]) + fp(r[12])));
    /* 45f */ {
        U addr = r[30] + (7);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[13]) + fp(r[15]));
            r[1] = rounded(fp(r[13]) - fp(r[15]));
            r[2] = flags(v, sum);
        }
        r[15] = *p;
    }
    /* 460 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[12])));
    /* 461 */ r[13] = flags(v, rounded(fp(r[1]) - fp(r[12])));
    /* 462 */ r[12] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 463 */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    /* 464 */ r[2] = flags(v, rounded(fp(r[11]) + fp(r[4])));
    /* 465 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[4])));
    /* 466 */ r[10] = flags(v, rounded(fp(r[10]) + fp(r[4])));
    /* 467 */ r[1] = flags(v, rounded(fp(r[9]) - fp(r[4])));
    /* 468 */ r[11] = flags(v, rounded(fp(r[13]) + fp(r[4])));
    /* 469 */ {
        U addr = r[30] + (8);
        U *p = bank_mem(v, addr);
        r[14] = flags(v, rounded(fp(r[14]) - fp(r[4])));
        r[4] = *p;
    }
    /* 46a */ r[9] = flags(v, rounded(fp(r[12]) - fp(r[15])));
    /* 46b */ r[12] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 46c */ r[13] = flags(v, rounded(fp(r[0]) + fp(r[15])));
    /* 46d */ r[8] = flags(v, rounded(fp(r[10]) - fp(r[15])));
    /* 46e */ r[0] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 46f */ r[10] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 470 */ r[11] = flags(v, rounded(fp(r[11]) + fp(r[15])));
    /* 471 */ {
        U addr = r[30] + (9);
        U *p = bank_mem(v, addr);
        r[14] = flags(v, rounded(fp(r[14]) + fp(r[15])));
        r[15] = *p;
    }
    /* 472 */ {
        U sum = rounded(fp(r[9]) + fp(r[4]));
        r[1] = rounded(fp(r[9]) - fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 473 */ r[6] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 474 */ r[9] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 475 */ {
        U sum = rounded(fp(r[12]) + fp(r[4]));
        r[1] = rounded(fp(r[12]) - fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 476 */ r[3] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 477 */ r[12] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 478 */ {
        U sum = rounded(fp(r[13]) + fp(r[4]));
        r[1] = rounded(fp(r[13]) - fp(r[4]));
        r[2] = flags(v, sum);
    }
    /* 479 */ r[13] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 47a */ {
        U sum = rounded(fp(r[8]) + fp(r[4]));
        r[2] = rounded(fp(r[8]) - fp(r[4]));
        r[8] = flags(v, sum);
    }
    /* 47b */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 47c */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[8];
        {
            U sum = rounded(fp(r[0]) + fp(r[4]));
            r[0] = rounded(fp(r[0]) - fp(r[4]));
            r[8] = flags(v, sum);
        }
    }
    /* 47d */ r[8] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 47e */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[8];
        {
            U sum = rounded(fp(r[14]) + fp(r[4]));
            r[8] = rounded(fp(r[14]) - fp(r[4]));
            r[14] = flags(v, sum);
        }
    }
    /* 47f */ r[8] = flags(v, rounded(fp(r[8]) + fp(r[15])));
    /* 480 */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        *p = r[8];
        r[8] = flags(v, rounded(fp(r[14]) - fp(r[15])));
    }
    /* 481 */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        *p = r[8];
        {
            U sum = rounded(fp(r[10]) + fp(r[4]));
            r[14] = rounded(fp(r[10]) - fp(r[4]));
            r[8] = flags(v, sum);
        }
    }
    /* 482 */ r[10] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    /* 483 */ {
        U addr = r[30] + (10);
        U *p = bank_mem(v, addr);
        {
            U sum = rounded(fp(r[11]) + fp(r[4]));
            r[11] = rounded(fp(r[11]) - fp(r[4]));
            r[8] = flags(v, sum);
        }
        r[4] = *p;
    }
    /* 484 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 485 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[4])));
    /* 486 */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[11] = flags(v, rounded(fp(r[11]) - fp(r[15])));
    }
    /* 487 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[15])));
        r[2] = *p;
    }
    /* 488 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 489 */ {
        U addr = r[22] + (-12);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[1] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    }
    /* 48a */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[0]) + fp(r[15])));
        r[2] = *p;
    }
    /* 48b */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 48c */ {
        U addr = r[22] + (-13);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[10]) + fp(r[4])));
    }
    /* 48d */ {
        U addr = r[22] + (-14);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[14] = flags(v, rounded(fp(r[14]) + fp(r[15])));
    }
    /* 48e */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        r[8] = flags(v, rounded(fp(r[8]) - fp(r[4])));
        r[2] = *p;
    }
    /* 48f */ {
        U addr = r[30] + (11);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[4])));
        r[15] = *p;
    }
    /* 490 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[9] = flags(v, rounded(fp(r[9]) + fp(r[4])));
    }
    /* 491 */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        r[6] = flags(v, rounded(fp(r[6]) - fp(r[4])));
        r[2] = *p;
    }
    /* 492 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 493 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[11]) + fp(r[4])));
    }
    /* 494 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[8]) - fp(r[15])));
    }
    /* 495 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[9]) + fp(r[15])));
    }
    /* 496 */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[6]) - fp(r[15])));
    }
    /* 497 */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[12] = flags(v, rounded(fp(r[12]) - fp(r[4])));
    }
    /* 498 */ r[2] = flags(v, rounded(fp(r[12]) - fp(r[15])));
    /* 499 */ {
        U addr = r[22] + (-32);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[13] = flags(v, rounded(fp(r[13]) + fp(r[4])));
    }
    /* 49a */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[13]) + fp(r[15])));
        r[2] = *p;
    }
    /* 49b */ {
        U addr = r[22] + (-12);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[2]) - fp(r[15])));
        r[2] = *p;
    }
    /* 49c */ {
        U addr = r[22] + (-13);
        U *p = bank_mem(v, addr);
        r[8] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[2] = *p;
    }
    /* 49d */ {
        U addr = r[22] + (-14);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[2] = *p;
    }
    /* 49e */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[4])));
    /* 49f */ r[6] = flags(v, rounded(fp(r[0]) - fp(r[15])));
    /* 4a0 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[2]) - fp(r[15])));
        r[2] = *p;
    }
    /* 4a1 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4a2 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[3] = flags(v, rounded(fp(r[3]) + fp(r[4])));
    }
    /* 4a3 */ {
        U addr = r[22] + (-6);
        U *p = bank_mem(v, addr);
        r[11] = flags(v, rounded(fp(r[3]) + fp(r[15])));
        r[2] = *p;
    }
    /* 4a4 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[3] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[2] = *p;
    }
    /* 4a5 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[4])));
    /* 4a6 */ {
        U addr = r[30] + (12);
        U *p = bank_mem(v, addr);
        r[14] = flags(v, rounded(fp(r[14]) - fp(r[4])));
        r[4] = *p;
    }
    /* 4a7 */ {
        U addr = r[30] + (13);
        U *p = bank_mem(v, addr);
        r[10] = flags(v, rounded(fp(r[1]) - fp(r[15])));
        r[1] = *p;
    }
    /* 4a8 */ r[14] = flags(v, rounded(fp(r[14]) + fp(r[15])));
    /* 4a9 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[2] = *p;
    }
    /* 4aa */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 4ab */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[3] = flags(v, rounded(fp(r[3]) + fp(r[4])));
    }
    /* 4ac */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[12]) + fp(r[4])));
        r[2] = *p;
    }
    /* 4ad */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 4ae */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[8] = flags(v, rounded(fp(r[8]) - fp(r[4])));
    }
    /* 4af */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[13]) + fp(r[4])));
        r[2] = *p;
    }
    /* 4b0 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[4])));
    /* 4b1 */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[14] = flags(v, rounded(fp(r[14]) - fp(r[4])));
    }
    /* 4b2 */ {
        U addr = r[22] + (-32);
        U *p = bank_mem(v, addr);
        r[15] = flags(v, rounded(fp(r[15]) + fp(r[4])));
        r[2] = *p;
    }
    /* 4b3 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[4])));
    /* 4b4 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[2] = flags(v, rounded(fp(r[11]) - fp(r[4])));
    }
    /* 4b5 */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[11] = flags(v, rounded(fp(r[10]) - fp(r[4])));
    }
    /* 4b6 */ {
        U addr = r[22] + (-5);
        U *p = bank_mem(v, addr);
        r[10] = flags(v, rounded(fp(r[9]) + fp(r[4])));
        r[2] = *p;
    }
    /* 4b7 */ r[9] = flags(v, rounded(fp(r[6]) - fp(r[4])));
    /* 4b8 */ r[6] = flags(v, rounded(fp(r[0]) + fp(r[4])));
    /* 4b9 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[0] = flags(v, rounded(fp(r[2]) - fp(r[4])));
        r[2] = *p;
    }
    /* 4ba */ {
        U addr = r[30] + (14);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
        r[4] = *p;
    }
    /* 4bb */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[3] = flags(v, rounded(fp(r[3]) - fp(r[1])));
    }
    /* 4bc */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        r[12] = flags(v, rounded(fp(r[12]) - fp(r[1])));
        r[2] = *p;
    }
    /* 4bd */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 4be */ {
        U addr = r[22] + (-9);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[8] = flags(v, rounded(fp(r[8]) + fp(r[1])));
    }
    /* 4bf */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        r[13] = flags(v, rounded(fp(r[13]) - fp(r[1])));
        r[2] = *p;
    }
    /* 4c0 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 4c1 */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[14] = flags(v, rounded(fp(r[14]) + fp(r[1])));
    }
    /* 4c2 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        r[11] = flags(v, rounded(fp(r[11]) - fp(r[1])));
        r[2] = *p;
    }
    /* 4c3 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 4c4 */ {
        U addr = r[22] + (-7);
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[10] = flags(v, rounded(fp(r[10]) + fp(r[1])));
    }
    /* 4c5 */ {
        U addr = r[22] + (-26);
        U *p = bank_mem(v, addr);
        r[9] = flags(v, rounded(fp(r[9]) + fp(r[1])));
        r[2] = *p;
    }
    /* 4c6 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    /* 4c7 */ r[6] = flags(v, rounded(fp(r[6]) - fp(r[1])));
    /* 4c8 */ r[0] = flags(v, rounded(fp(r[0]) + fp(r[1])));
    /* 4c9 */ {
        U addr = r[30] + (15);
        U *p = bank_mem(v, addr);
        r[1] = flags(v, rounded(fp(r[15]) + fp(r[1])));
        r[15] = *p;
    }
    /* 4ca */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[4])));
    /* 4cb */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4cc */ v->tiny[0x4] = r[2];
    /* 4cd */ r[2] = flags(v, rounded(fp(r[11]) - fp(r[4])));
    /* 4ce */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4cf */ v->tiny[0x8] = r[2];
    /* 4d0 */ r[2] = flags(v, rounded(fp(r[10]) + fp(r[4])));
    /* 4d1 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[4])));
    /* 4d2 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 4d3 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 4d4 */ v->tiny[0x0] = r[2];
    /* 4d5 */ r[2] = flags(v, rounded(fp(r[13]) - fp(r[4])));
    /* 4d6 */ v->tiny[0xe] = r[1];
    /* 4d7 */ {
        U addr = r[22] + (-8);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[1] = *p;
    }
    /* 4d8 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[4])));
    /* 4d9 */ v->tiny[0xf] = r[2];
    /* 4da */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[4])));
    /* 4db */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 4dc */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4dd */ v->tiny[0x6] = r[1];
    /* 4de */ {
        U addr = r[22] + (0xfffffff7u);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 4df */ v->tiny[0x7] = r[2];
    /* 4e0 */ r[2] = flags(v, rounded(fp(r[9]) + fp(r[4])));
    /* 4e1 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[4])));
    /* 4e2 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4e3 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 4e4 */ v->tiny[0xb] = r[2];
    /* 4e5 */ r[2] = flags(v, rounded(fp(r[12]) - fp(r[4])));
    /* 4e6 */ v->tiny[0xa] = r[1];
    /* 4e7 */ {
        U addr = r[22] + (-10);
        U *p = bank_mem(v, addr);
        r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
        r[1] = *p;
    }
    /* 4e8 */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[4])));
    /* 4e9 */ v->tiny[0x3] = r[2];
    /* 4ea */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[15])));
    /* 4eb */ r[2] = flags(v, rounded(fp(r[14]) - fp(r[4])));
    /* 4ec */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[15])));
    /* 4ed */ v->tiny[0x2] = r[1];
    /* 4ee */ {
        U addr = r[22] + (0xfffffff9u);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 4ef */ v->tiny[0x9] = r[2];
    /* 4f0 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[4])));
    /* 4f1 */ r[2] = flags(v, rounded(fp(r[6]) + fp(r[4])));
    /* 4f2 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 4f3 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4f4 */ v->tiny[0xc] = r[1];
    /* 4f5 */ v->tiny[0x1] = r[2];
    /* 4f6 */ r[1] = flags(v, rounded(fp(r[0]) - fp(r[4])));
    /* 4f7 */ r[2] = flags(v, rounded(fp(r[3]) + fp(r[4])));
    /* 4f8 */ r[1] = flags(v, rounded(fp(r[1]) + fp(r[15])));
    /* 4f9 */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[15])));
    /* 4fa */ r[21] = 0xe0306u;
    /* 4fb */ r[20] = 0xb8000u;
    /* 4fc */ v->tiny[0x5] = r[1];
    /* 4fd */ v->tiny[0xd] = r[2];
    /* 4fe */ count_4fe = 16;
L4ff:;
    /* 4ff */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        r[20] += r[37];
        r[2] = *p;
    }
    /* 500 */ {
        U addr = r[21];
        U *p = bank_mem(v, addr);
        r[21] += r[38];
        r[1] = *p;
    }
    /* 501 */ r[2] = rounded(fp(r[1]) * fp(r[2]));
    /* 502 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[2];
        r[20] += r[38];
    }
    if (--count_4fe)
        goto L4ff;
    /* 503 */ {
        U value = r[37];
        r[1] = value;
    }
    /* 504 */ {
        U value = r[37];
        r[2] = value;
    }
    /* 505 */ count_505 = 8;
L506:;
    /* 506 */ {
        U addr = r[30];
        U *p = bank_mem(v, addr);
        r[30] += 2;
        r[0] = *p;
    }
    /* 507 */ r[2] = flags(v, rounded(fp(r[0]) + fp(r[2])));
    if (--count_505)
        goto L506;
    /* 508 */ v->dm[0x2c4] = r[2];
    /* 509 */ r[31] = 0x9df01u;
    /* 50a */ count_50a = 8;
L50b:;
    /* 50b */ {
        U addr = r[31];
        U *p = bank_mem(v, addr);
        r[31] += 2;
        r[2] = *p;
    }
    /* 50c */ r[1] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    if (--count_50a)
        goto L50b;
    /* 50d */ v->dm[0x2c5] = r[1];
    /* 50e */ r[1] = v->dm[0x2c5];
    /* 50f */ r[4] = 0x3f7cac08u;
    /* 510 */ r[0] = v->dm[0x303];
    /* 511 */ r[2] = 0x3c54fe00u;
    /* 512 */ r[15] = v->dm[0x2c4];
    /* 513 */ r[3] = v->dm[0x302];
    /* 514 */ {
        U value = r[28];
        r[12] = rounded(fp(r[0]) * fp(r[4]));
        r[20] = value;
    }
    /* 515 */ {
        U value = r[29];
        r[8] = rounded(fp(r[1]) * fp(r[2]));
        r[21] = value;
    }
    /* 516 */ {
        U value = r[37];
        {
            U sum = rounded(fp(r[8]) + fp(r[12]));
            r[0] = rounded(fp(r[3]) * fp(r[4]));
            r[12] = flags(v, sum);
        }
        r[4] = value;
    }
    /* 517 */ r[2] = rounded(fp(r[15]) * fp(r[2]));
    /* 518 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[0])));
    /* 519 */ r[0] = flags(v, rounded(fp(r[15]) - fp(r[2])));
    /* 51a */ r[1] = flags(v, rounded(fp(r[1]) - fp(r[12])));
    /* 51b */ r[8] = 0x3edd2f1cu;
    /* 51c */ v->dm[0x302] = r[2];
    /* 51d */ r[6] = 0x3ecccccdu;
    /* 51e */ r[2] = v->dm[0x340];
    /* 51f */ r[11] = rounded(fp(r[1]) * fp(r[8]));
    /* 520 */ r[15] = rounded(fp(r[2]) * fp(r[6]));
    /* 521 */ r[8] = rounded(fp(r[0]) * fp(r[8]));
    /* 522 */ r[2] = v->dm[0x341];
    /* 523 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[15] = rounded(fp(r[2]) * fp(r[6]));
        r[14] = flags(v, sum);
    }
    /* 524 */ r[6] = 0x3f3851ecu;
    /* 525 */ {
        U sum = rounded(fp(r[11]) + fp(r[15]));
        r[8] = rounded(fp(r[0]) * fp(r[6]));
        r[15] = flags(v, sum);
    }
    /* 526 */ {
        U sum = rounded(fp(r[8]) - fp(r[14]));
        r[11] = rounded(fp(r[1]) * fp(r[6]));
        r[2] = flags(v, sum);
    }
    /* 527 */ v->dm[0x2c5] = r[1];
    /* 528 */ r[1] = flags(v, rounded(fp(r[11]) - fp(r[15])));
    /* 529 */ v->dm[0x340] = r[14];
    /* 52a */ v->dm[0x341] = r[15];
    /* 52b */ r[14] = rounded(fp(r[1]) * fp(r[4]));
    /* 52c */ r[15] = rounded(fp(r[2]) * fp(r[4]));
    /* 52d */ v->table[0x1fd] = r[1];
    /* 52e */ r[2] = v->dm[0x33f];
    /* 52f */ r[4] = v->dm[0x2f1];
    /* 530 */ r[1] = v->dm[0x2f0];
    /* 531 */ v->dm[0x2c4] = r[0];
    /* 532 */ {
        U sum = rounded(fp(r[8]) + fp(r[15]));
        r[15] = rounded(fp(r[2]) * fp(r[4]));
        r[0] = flags(v, sum);
    }
    /* 533 */ r[13] = rounded(fp(r[2]) * fp(r[1]));
    /* 534 */ {
        U addr = r[22] + (0xffffffdeu);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 535 */ r[2] = flags(v, rounded(fp(r[11]) + fp(r[14])));
    /* 536 */ r[8] = rounded(fp(r[2]) * fp(r[1]));
    /* 537 */ r[11] = rounded(fp(r[0]) * fp(r[1]));
    /* 538 */ r[2] = flags(v, rounded(fp(r[8]) + fp(r[15])));
    /* 539 */ {
        U sum = rounded(fp(r[11]) + fp(r[13]));
        r[0] = rounded(fp(r[2]) * fp(r[7]));
        r[1] = flags(v, sum);
    }
    /* 53a */ v->dm[0x2f1] = r[2];
    /* 53b */ r[2] = rounded(fp(r[1]) * fp(r[7]));
    /* 53c */ v->dm[0x2f0] = r[1];
    /* 53d */ r[1] = v->dm[0x2dd];
    /* 53e */ v->dm[0x2c8] = r[0];
    /* 53f */ r[0] = rounded(fp(r[0]) * fp(r[1]));
    /* 540 */ r[8] = v->dm[0x3e1];
    /* 541 */ r[1] = rounded(fp(r[2]) * fp(r[1]));
    /* 542 */ r[1] = rounded(fp(r[1]) * fp(r[8]));
    /* 543 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[1];
        r[20] += r[38];
        r[0] = rounded(fp(r[0]) * fp(r[8]));
    }
    /* 544 */ {
        U addr = r[20];
        U *p = bank_mem(v, addr);
        *p = r[0];
        r[20] += r[38];
    }
    /* 545 */ v->dm[0x303] = r[12];
    /* 546 */ {
        U value = r[20];
        r[28] = value;
    }
    if (--count_13c)
        goto L13d;
    /* 547 */ {
        U addr = r[22] + (0xffffffe7u);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 548 */ v->dm[0x2da] = r[1];
    /* 549 */ {
        U addr = r[22] + (0xfffffffcu);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 54a */ v->dm[0x2dc] = r[1];
    /* 54b */ {
        U addr = r[22] + (0xfffffff5u);
        U *p = bank_mem(v, addr);
        r[1] = *p;
    }
    /* 54c */ v->dm[0x2c7] = r[2];
    /* 54d */ v->dm[0x2db] = r[1];
L54e:;
    /* 54e */ {
        U addr = r[22] + (0xffffffd4u);
        U *p = bank_mem(v, addr);
        r[35] = *p;
    }
    /* 54f */ {
        U addr = r[22] + (0xffffffd5u);
        U *p = bank_mem(v, addr);
        r[16] = *p;
    }
    /* 550 */ {
        U addr = r[22] + (0xffffffd6u);
        U *p = bank_mem(v, addr);
        r[17] = *p;
    }
    /* 551 */ {
        U addr = r[22] + (0xffffffd7u);
        U *p = bank_mem(v, addr);
        r[18] = *p;
    }
    /* 552 */ {
        U addr = r[22] + (0xffffffd8u);
        U *p = bank_mem(v, addr);
        r[19] = *p;
    }
    /* 553 */ {
        U addr = r[22] + (0xffffffd9u);
        U *p = bank_mem(v, addr);
        r[21] = *p;
    }
    /* 554 */ {
        U addr = r[22] + (0xffffffdau);
        U *p = bank_mem(v, addr);
        r[27] = *p;
    }
    /* 555 */ {
        U addr = r[22] + (0xffffffdbu);
        U *p = bank_mem(v, addr);
        r[30] = *p;
    }
    /* 556 */ {
        U addr = r[22] + (0xffffffdcu);
        U *p = bank_mem(v, addr);
        r[31] = *p;
    }
    /* 557 */ {
        U addr = r[22] + (0xffffffcau);
        U *p = bank_mem(v, addr);
        r[3] = *p;
    }
    /* 558 */ {
        U addr = r[22] + (0xffffffcbu);
        U *p = bank_mem(v, addr);
        r[5] = *p;
    }
    /* 559 */ {
        U addr = r[22] + (0xffffffccu);
        U *p = bank_mem(v, addr);
        r[6] = *p;
    }
    /* 55a */ {
        U addr = r[22] + (0xffffffcdu);
        U *p = bank_mem(v, addr);
        r[7] = *p;
    }
    /* 55b */ {
        U addr = r[22] + (0xffffffceu);
        U *p = bank_mem(v, addr);
        r[9] = *p;
    }
    /* 55c */ {
        U addr = r[22] + (0xffffffcfu);
        U *p = bank_mem(v, addr);
        r[10] = *p;
    }
    /* 55d */ {
        U addr = r[22] + (0xffffffd0u);
        U *p = bank_mem(v, addr);
        r[11] = *p;
    }
    /* 55e */ {
        U addr = r[22] + (0xffffffd1u);
        U *p = bank_mem(v, addr);
        r[13] = *p;
    }
    /* 55f */ {
        U addr = r[22] + (0xffffffd2u);
        U *p = bank_mem(v, addr);
        r[14] = *p;
    }
    /* 560 */ {
        U addr = r[22] + (0xffffffd3u);
        U *p = bank_mem(v, addr);
        r[15] = *p;
    }
    /* 561 */ {
        U addr = r[22] + (r[39]);
        U *p = bank_mem(v, addr);
        r[28] = *p;
    }
    /* 562 */ {
        U addr = r[22] + (0x0u);
        U *p = bank_mem(v, addr);
        r[22] = *p;
    }
    /* 563 */ r[23] += 0x38u;
    /* 564 */ v->pc = 1380;
    return;
L565:;
    /* 565 */ chorale_onset(v);
    goto L169;
L582:;
    /* 582 */ r[2] = v->table[0x1fc];
    /* 583 */ r[1] = 0x3adc3372u;
    /* 584 */ r[2] = flags(v, rounded(fp(r[2]) + fp(r[1])));
    /* 585 */ r[0] = 0x40c90fdbu;
    /* 586 */ v->z = fp(r[0]) == fp(r[2]);
    v->lt = fp(r[0]) < fp(r[2]);
    /* 587 */ take = !v->lt;
    v->table[0x1fc] = r[2];
    v->dm[0x3f2] = r[37];
    if (take)
        goto L58e;
    /* 58a */ r[1] = 0x40c90fdbu;
    /* 58b */ r[2] = flags(v, rounded(fp(r[2]) - fp(r[1])));
    v->table[0x1fc] = r[2];
    goto L58f;
L58e:;
/* 58e */
L58f:;
    /* 58f */ r[12] = v->table[0x1fc];
    /* 590 */ r[8] = 0x3e22f983u;
    /* 591 */ r[1] = rounded(fp(r[12]) * fp(r[8]));
    /* 592 */ r[2] = flags(v, (r[1] & 0x807fffffu) | 0x3f800000u);
    /* 593 */ r[2] = rounded(fp(r[1]) * fp(r[0]));
    /* 594 */ if (0) {
        r[2] = flags(v, rounded(fp(r[2]) - fp(r[12])));
    }
    /* 595 */ r[2] = rounded(fp(r[2]) * fp(r[8]));
    /* 596 */ if (0) {
        r[1] = flags(v, rounded(fp(r[1]) - fp(r[2])));
    }
    v->table[0x1ff] = r[1];
    goto L149;
}
