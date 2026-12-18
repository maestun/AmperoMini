#pragma once
#include <stddef.h>
#include <string.h>

/* The emulated delay region is caller-owned SDRAM. One validity bit per
 * 256-byte page lets head changes discard the tape without clearing 4 MiB
 * in the audio callback. All delay reads and writes go through addr(). */
static inline uint32_t *delay_word(Capistan *t, uint32_t index) {
    unsigned page = index >> 6;
    uint32_t *bits = t->valid + (page >> 5);
    uint32_t mask = 1u << (page & 31);
    if (!(*bits & mask)) {
        memset(t->delay + (index & ~63u), 0, 256);
        *bits |= mask;
    }
    return t->delay + index;
}

static void discard_tape(Capistan *t) {
    /* The tape starts on a page boundary. Preserve the final 64 bytes
     * outside the tape if the trailing partial page was already written. */
    enum { first = 0x1d4c00 / 256, end = (0x1d4c00 + 0x3fffc0) / 256 };
    if (t->valid[end / 32] & (1u << (end % 32)))
        memset(t->delay + end * 64, 0, 0x3fffc0 % 256);
    unsigned startWord = (first + 31) / 32;
    unsigned endWord = end / 32;
    if (first % 32) t->valid[first / 32] &= (1u << (first % 32)) - 1u;
    memset(t->valid + startWord, 0, (endWord - startWord) * sizeof(uint32_t));
    if (end % 32) t->valid[endWord] &= ~((1u << (end % 32)) - 1u);
}

static void reset_memory(Capistan *t) {
    memset(t, 0, offsetof(Capistan, delay));
    memset((unsigned char *)t + offsetof(Capistan, config), 0,
           sizeof(*t) - offsetof(Capistan, config));
}
