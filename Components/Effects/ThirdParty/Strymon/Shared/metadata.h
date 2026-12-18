#pragma once
#include <stdint.h>
#include "../BigSky/sky_labels.h"

typedef struct {
    uint8_t block, index;
    uint16_t code;
    uint8_t limit[15];
} AstraMeta;

static const AstraMeta astraMeta[] = {
#include "generated/meta.inc"
    {255, 0, 0, {0}}};

static inline unsigned
AstraLimit(unsigned block, unsigned index, unsigned p) {
    for (const AstraMeta* m = astraMeta; m->block != 255; ++m) {
        if (m->block == block && m->index == index && p < 15) {
            return m->limit[p];
        }
    }
    return 0;
}

static inline const char*
AstraLabel(unsigned b, unsigned i, unsigned p, unsigned v) {
    if (b == 8) {
        const char* s = sky_choice(i, p, v);
        if (s) {
            return s;
        }
    }
    if (b == 7 && p == 6 && v < 3) {
        return v == 0 ? "A" : v == 1 ? "B" : "C";
    }
    return AstraLimit(b, i, p) == 1 ? (v ? "On" : "Off") : 0;
}
