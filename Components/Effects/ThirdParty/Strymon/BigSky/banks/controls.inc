/* Exported by Twelve Study tools/export_sky.py */
#ifndef BANK_DECAY_H
#define BANK_DECAY_H
#include <math.h>
/* Finite decay branch of 9040F, 905B4 and C0C4C. */
static inline float decay_gain(float samples, float seconds) {
    return powf(10.f, (-3.f * samples) / (seconds * 48000.f));
}
#endif
static void put(VM *v, U addr, float value) { *mem(v, addr) = bits(value); }
/* Shared 16-line decay law in 905B4 and C0C4C. The network has a
   quarter-scale feedback matrix. Delay lengths are stored as floats. */
static void set_line_decay_16(VM *v, U gains, U lengths, float seconds) {
    for (U line = 0; line < 16; ++line) {
        float samples = fl(*mem(v, lengths + line));
        put(v, gains + line, .25f * decay_gain(samples, seconds));
    }
}
typedef struct {
    float decay, offset;
} BloomLine;
static BloomLine bloom_line(float length, float stride, float seconds, float offset) {
    BloomLine line = {decay_gain(length * stride, seconds), offset};
    return line;
}
static void bloom_delay_network(VM *v, float seconds) {
    float stride = fl(*mem(v, 0xe01f5));
    float reference_length = (float)*mem(v, 0xe01c2);
    for (U j = 0; j < 8; j++) {
        float length = (float)*mem(v, 0xe01c2 + j);
        float offset = j ? reference_length * .245f * fl(*mem(v, 0xe01ba + j)) : 0.f;
        BloomLine line = bloom_line(length, stride, seconds, offset);
        put(v, 0xe0204 + j, line.decay);
        put(v, 0xe01d2 + j, line.offset);
    }
}
/* Resident 904B8, 904F2 and 9040F..90447. Raw indices, seconds. */
static int machine_bloom(Machine *v, unsigned length, unsigned feedback, float seconds) {
    if (!v || v->bank->bank != 6 || length > 17 || feedback > 17 ||
        !(seconds >= .2f && seconds <= 19.f))
        return 0;
    float x = (float)length, fb = feedback * (-1.05f / 17.f);
    *mem(v, 0xe01a6) = length;
    *mem(v, 0xe01b4) = 6;
    put(v, 0xe021a, seconds);
    put(v, 0xe020c, fb);
    put(v, 0xe01b2, x * .16f / 17);
    put(v, 0xe01ae, .6f + fb * .476f + x * 3.9f / 17);
    put(v, 0xe01b0, 1 - x / 19);
    bloom_delay_network(v, seconds * SKY_BLOOM_RATIO);
    return 1;
}

static void chorale_modulation(VM *v, unsigned modulation) {
    /* 90582 */
    float x = modulation * (1.f / 127.f);
    *mem(v, 0xe034a) = modulation;
    put(v, 0xe0349, x);
    put(v, 0xe0395, 10 * x);
    put(v, 0xe034d, 3.f + 35.f * x);
}
static void chorale_resonance(VM *v, unsigned resonance) {
    /* 90600 RESO, table E0476 */
    float scale = fl(*mem(v, 0xe0476 + resonance));
    put(v, 0xe03c4, scale);
    float compensation = 1.f / powf(scale, .2f);
    put(v, 0xe03e1, compensation);
    put(v, 0xe03e2, compensation);
    *mem(v, 0xe033a) = 0;
}
/* 9053E switch via E0479. Mode 6 is advanced by the bank itself at C0576. */
static int machine_chorale(Machine *v, unsigned vowel, unsigned resonance, unsigned modulation,
                    float seconds) {
    static const U pair[][2] = {{2, 4}, {2, 2}, {3, 2}, {3, 3}, {4, 3}, {4, 4}, {0, 0}};
    if (!v || v->bank->bank != 3 || vowel >= 7 || resonance > 2 || modulation > 127 ||
        !(seconds >= .2f && seconds <= 19.f))
        return 0;
    *mem(v, 0xe0398) = vowel;
    *mem(v, 0xe0396) = pair[vowel][0];
    *mem(v, 0xe0397) = pair[vowel][1];
    chorale_modulation(v, modulation);
    chorale_resonance(v, resonance);
    put(v, 0xe03f5, seconds);
    set_line_decay_16(v, 0xe0316, 0xe0326, seconds * SKY_CHORALE_RATIO);
    return 1;
}

/* C0CC9 and C0D30. Voice 2 reserves index zero for a duplicate of voice 1. */
static U window_size(float delta) {
    if (delta <= .35f)
        return delta < -.32f ? 0x1a00 : 0xd00;
    if (delta <= .79f)
        return 0x1a00;
    if (delta <= 1.01f)
        return 0x2700;
    if (delta <= 1.51f)
        return 0x3400;
    return 0x4e00;
}
static void shimmer_pitch_windows(VM *v, unsigned first, unsigned second) {
    for (U j = 0; j < 2; j++) {
        float shift = fl(*mem(v, j ? 0x537926 + second : 0x5378ea + first));
        float delta = powf(2.f, shift / 12.f) - 1.f;
        float level = .5f + (24.f - shift) / 24.f;
        float trim = fl(*mem(v, j ? 0x537946 + second : 0x537908 + first));
        put(v, 0xe1725 + j, shift);
        if (j && !second) {
            delta = fl(*mem(v, 0xe172c));
            level = fl(*mem(v, 0xe17b9));
            trim = fl(*mem(v, 0xe17bc));
        }
        put(v, 0xe172c + j, delta);
        put(v, 0xe17b9 + j, level);
        put(v, 0xe17bc + j, trim);
        *mem(v, 0xe1797 + j) = (U)(window_size(delta) * SKY_SHIMMER_RATIO + .5f);
    }
    *mem(v, 0xe172e) = !second;
    *mem(v, 0xe179d) = 0;
}
static void shimmer_crossfade(VM *v, unsigned amount) {
    /* C0DA6 */
    float q = powf(amount / 18.f, .7f), mix = .95f * q * q, dry = 1.f - mix;
    *mem(v, 0xe17a5) = amount;
    put(v, 0xe17a6, mix);
    put(v, 0xe17a1, dry);
    put(v, 0xe17a7, sqrtf(1.f - dry * dry));
    put(v, 0xe17a3, 1.f - q * 18.f / 19.f);
    put(v, 0xe17a4, q * 18.f / 19.f);
}
static int machine_shimmer(Machine *v, unsigned first, unsigned second, unsigned amount, float seconds) {
    if (!v || v->bank->bank != 5 || first > 27 || second > 28 || amount > 18 ||
        !(seconds >= .2f && seconds <= 19.f))
        return 0;
    shimmer_pitch_windows(v, first, second);
    shimmer_crossfade(v, amount);
    /* C0C4C */
    put(v, 0xe17be, seconds);
    set_line_decay_16(v, 0xe1758, 0xe1778, seconds * SKY_SHIMMER_RATIO);
    float n = (float)*mem(v, 0xe1731);
    for (U j = 0; j < 16; j++) {
        put(v, 0xe1768 + j, powf(.9f, (n + SKY_SHIMMER_STEP * (float)j) / n));
    }
    return 1;
}
/* C0BFE..C0C11. The callback copies three words from E180A to its stack
   before indexing them. E1724 suppresses the direct term at C024D in REGEN. */
static int machine_shimmer_mode(Machine *v, unsigned mode) {
    if (!v || v->bank->bank != 5 || mode > 2)
        return 0;
    v->dm[0x17bb] = v->dm[0x17e8] = mode;
    v->dm[0x1724] = v->dm[0x180a + mode];
    return 1;
}

/* Live automation preserves the relative position of both heads when the
   window changes. This policy is specific to the host adapter. */
static int machine_shimmer_live(Machine *v, unsigned first, unsigned second, unsigned amount,
                         float seconds) {
    if (!v || v->bank->bank != 5)
        return 0;
    U before[2] = {v->dm[0x1797], v->dm[0x1798]};
    U phase0 = v->dm[0x179d];
    if (!machine_shimmer(v, first, second, amount, seconds))
        return 0;
    v->dm[0x179d] = phase0;
    for (unsigned j = 0; j < 4; j++) {
        U previous = before[j % 2], next = v->dm[0x1797 + j % 2];
        if (previous && previous != next) {
            U base = 0x4f516a + j * 65536;
            U *cursor = &v->dm[0x1799 + j];
            *cursor = base + (*cursor - base) % next;
            U *phase = &v->dm[0x179d + j];
            *phase = bits(fmodf(fl(*phase) * (float)next / (float)previous, (float)next));
        }
    }
    return 1;
}
/* C1018–C1054, finite decay. The resident callback receives milliseconds. */
static int machine_swell_decay(Machine *v, float seconds) {
    if (!v || v->bank->bank != 7 || !(seconds >= .2f && seconds <= 19.f))
        return 0;
    put(v, 0xe1a4e, seconds);
    set_line_decay_16(v, 0xe19d6, 0xe19f6, seconds * 1.2f);
    float first = fl(*mem(v, 0xe19f6));
    for (U line = 0; line < 16; ++line)
        put(v, 0xe19e6 + line, 1.f - first / fl(*mem(v, 0xe19f6 + line)));
    return 1;
}
