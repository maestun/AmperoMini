#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    uint32_t ram[32768], fault, tick;
} Tremolo;

void trem_init(Tremolo*, int, unsigned char, unsigned char, unsigned char);
void trem_set(Tremolo*, int, unsigned char, unsigned char, unsigned char);
int trem_frame(Tremolo*, float, float, float*);
#ifdef __cplusplus
}
#endif
