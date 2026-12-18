#pragma once
#include "../Reverb/tank.h"
#ifdef __cplusplus
extern "C" {
#endif
unsigned route_dry_code(Tank*);
void route_kill(Tank*);
void route_spill(Tank*, int, int);
void route_init(Tank*, const float*);
void route_set(Tank*, const float*, int);
float route_speed(unsigned);
void route_tempo(Tank*, unsigned, unsigned);
int route_block(Tank*, const float*, float*, float*);
#ifdef __cplusplus
}
#endif
