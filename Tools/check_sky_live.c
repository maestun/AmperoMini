/* Host regression for the selected Sky banks. Build instructions in astra.md. */
#include "sky_banks.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint64_t arena[SKY_MAX_BYTES / 8], state[SKY_STATE_BYTES / 8];

static int run(unsigned id, int automate) {
    uint16_t params[][8] = {
        {255, 0, 98, 8, 6, 1},
        {255, 0, 98, 0, 1, 64, 1},
        {255, 0, 98, 25, 0, 9, 0, 1}
    };
    uint16_t *k = params[id], tempo = 450;
    uint32_t seed = 1;
    double tail = 0, peak = 0;
    memset(arena, 0xff, sizeof arena);
    sky_inits[id](state, arena, sizeof arena, k, &tempo);
    for (unsigned block = 0; block < 4096; ++block) {
        float io[128] = {0};
        if (automate || (block >= 350 && block < 700)) {
            for (unsigned j = 0; j < 128; ++j) {
                seed = seed * 1664525u + 1013904223u;
                io[j] = (int32_t)seed * 0x1p-34f;
            }
        }
        if (automate && block % 71 == 0) {
            unsigned j = block / 71;
            k[1] = (j * 31) % 256;
            k[2] = (j * 37) % 256;
            if (id == 0) {
                k[3] = j % 18;
                k[4] = 17 - j % 18;
            } else if (id == 1) {
                k[3] = j % 7;
                k[4] = j % 3;
                k[5] = (j * 31) % 128;
            } else {
                k[3] = j % 28;
                k[4] = j % 29;
                k[5] = j % 19;
                k[6] = j % 3;
            }
        }
        uint8_t on = !automate || block % 300 < 280;
        sky_banks_process(state, io, 128, k, NULL, &on, &tempo, NULL);
        if (!sky_banks_ok(state)) {
            fprintf(stderr, "Bank %u fault at block %u\n", id, block);
            return 1;
        }
        for (unsigned n = 0; n < 128; ++n) {
            if (!isfinite(io[n])) return 1;
            peak = fmax(peak, fabs(io[n]));
            if (block >= 700 && block < 1400) tail += io[n] * io[n];
        }
    }
    printf("bank %u sweep %d peak %.6g energy %.6g\n", id, automate, peak, tail);
    return !(tail > 1e-8 && peak < 32);
}

int main(void) {
    for (unsigned i = 0; i < 3; ++i)
        if (sky_inits[i] && (run(i, 0) || run(i, 1))) return 1;
    return 0;
}
