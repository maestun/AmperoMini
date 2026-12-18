#ifndef SKY_BANKS_H
#define SKY_BANKS_H
#include <stdint.h>
/* Index relative to Sky Bloom, not the original pedal's MIDI number. */
#include "../Shared/generated/selection.h"
#define SKY_STATE_BYTES 2048U
#define SKY_BYTES(extra) (128U * 1024U + (262144U + (extra)) * 4U)
#define SKY_MAX_BYTES SKY_BYTES(131072U)

typedef void (*SkyInit)(void *, void *, uint32_t, volatile uint16_t *, uint16_t *);
#define SKY_INIT(name, i, extra) \
    void sky_##name##_init(void *, void *, uint32_t, volatile uint16_t *, uint16_t *);
SKY_MODELS(SKY_INIT)
#undef SKY_INIT
extern const SkyInit sky_inits[11];
void sky_banks_process(void *, float *, uint16_t, volatile uint16_t *,
                       uint8_t *, uint8_t *, uint16_t *, uint16_t *);
int sky_banks_ok(const void *);
#endif
