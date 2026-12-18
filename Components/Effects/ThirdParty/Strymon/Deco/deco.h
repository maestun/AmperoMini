#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    uint32_t ram[0x8000], delay[0x20000], config[64], fault, budget, sink;
} Deco;

void deco_tempo(Deco*, unsigned, float);
void deco_init(Deco*);
int deco_control(Deco*, int, int);
int deco_block(Deco*, const float*, float*);
#ifdef __cplusplus
}
#endif
