#ifndef SKY_CLOUD_H
#define SKY_CLOUD_H
#include <stdint.h>

/* NXP and desktop share an allocation-free, per-instance 44.1 kHz adapter.
 * The native arena aligns both allocations to eight bytes. */
#define SKY_CLOUD_WORDS (262144U + 4800U)
#define SKY_CLOUD_BYTES (SKY_CLOUD_WORDS * sizeof(float))
#define SKY_CLOUD_STATE_BYTES 2048U

void sky_cloud_init(void *, void *, uint32_t, volatile uint16_t *, uint16_t *);
void sky_cloud_process(void *, float *, uint16_t, volatile uint16_t *,
                       uint8_t *, uint8_t *, uint16_t *, uint16_t *);
#endif
