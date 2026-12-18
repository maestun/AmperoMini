#pragma once
#include <stdint.h>
#include "generated/selection.h"
#define ASTRA_STATE_BYTES 1024
#define ASTRA_DECLARE(key, b, i, code, bytes, cost)                                                                    \
    void astra_##key(void*, void*, uint32_t, volatile uint16_t*, uint16_t*);
ASTRA_MODELS(ASTRA_DECLARE)
#undef ASTRA_DECLARE
void astra_process(void*, float*, uint16_t, volatile uint16_t*, uint8_t*, uint8_t*, uint16_t*, uint16_t*);
int astra_ok(const void*);
