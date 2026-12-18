#pragma once
#include <stdint.h>

typedef struct {
    uint32_t low[32768], ram[32768], ax[131072], fault, dummy;
} Tank;
#ifdef __cplusplus
extern "C" {
#endif
int tank_step(Tank*, int, float, float*);
void tank_init(Tank*);
void tank_levels(Tank*, unsigned char, unsigned char);
void tank_block(Tank*, int, float*, float*);
void tank_envelope(Tank*, float);
void tank_controls(Tank*, int, unsigned char, unsigned char, unsigned char);
int tank_frame(Tank*, int, float, float*);

#ifdef __cplusplus
}
#endif
