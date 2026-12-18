/* Stereo, 44.1 kHz interleaved. The firmware kernels run at their original
 * 96 kHz. No allocation, globals shared by instances, or host library calls. */
#include "astra.h"
#include <math.h>
#include <string.h>
#include "capistan/dsp/capistan.h"
#include "deco/dsp/deco.h"
#include "flint/routing/chain.h"
#include "flint/tremolo/tremolo.h"
#include "rate.inc"

#define TREM (USE_FLINT_HARM || USE_FLINT_TUBE || USE_FLINT_PHOTO)
#define VERB (USE_FLINT_SPRING || USE_FLINT_PLATE || USE_FLINT_HALL)
#define DECO                                                                                                           \
    (USE_DECO_CLASSIC || USE_DECO_CASSETTE || USE_DECO_SUM || USE_DECO_INVERT || USE_DECO_BOUNCE || USE_DECO_FLANGE)
#define CAP (USE_CAP_FIXED || USE_CAP_MULTI || USE_CAP_SINGLE)

typedef struct {
    void* core;
    unsigned code, phase, src, dst, pos, size, count;
    unsigned stopped, fault;
    uint16_t k[15], tempo;
    float history[4][32], in[32], out[32];
} State;

typedef char fits_state[sizeof(State) <= ASTRA_STATE_BYTES ? 1 : -1];
typedef char fits_flint[sizeof(Tremolo) <= 132096 && sizeof(Tank) <= 787456 ? 1 : -1];
typedef char fits_deco[sizeof(Deco) <= 656384 ? 1 : -1];

static void
controls(State* s, volatile uint16_t* knobs, uint16_t tempo, int initial) {
    unsigned code = s->code, changed = 0;
    uint16_t* k = s->k;
    for (unsigned i = 0; i < s->count; i++) {
        uint16_t x = knobs[i] > 255 ? 255 : knobs[i];
        if (initial || k[i] != x) {
            changed |= 1u << i;
        }
        k[i] = x;
    }
    if (!changed && tempo == s->tempo) {
        return;
    }
#if TREM
    if (code >= 0x310 && code <= 0x312) {
        if (initial) {
            trem_init(s->core, code - 0x310, k[1], k[0], k[2]);
        } else if (changed) {
            trem_set(s->core, code - 0x310, k[1], k[0], k[2]);
        }
    }
#endif
#if VERB
    if (code >= 0x320 && code <= 0x322) {
        float p[14] = {1, 0, .6f, 115, 3, 128, 0, code - 0x320, k[0] / 255.f, k[2] / 255.f, k[1], 64, k[3], 1};
        if (initial) {
            route_init(s->core, p);
        } else if (changed) {
            route_set(s->core, p, 0);
        }
        route_spill(s->core, k[4] != 0, initial);
    }
#endif
#if DECO
    if (code >= 0x330 && code <= 0x343 && changed) {
        Deco* d = s->core;
        int tape = code < 0x340, flange = code == 0x343;
        int values[] = {!tape,
                        code == 0x331,
                        tape ? k[0] : 0,
                        tape ? k[1] : 144,
                        tape ? k[2] : 128,
                        tape ? k[3] : 0,
                        tape,
                        tape || flange ? 0 : (int)code - 0x340,
                        tape ? 112 : k[0],
                        tape ? 80 : k[1],
                        tape ? 128 : k[2],
                        tape ? 128 : k[3],
                        flange ? k[0] : 128,
                        tape ? 0 : !!k[4]};
        if (initial) {
            deco_init(d);
        }
        static const uint8_t order[] = {0, 6, 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13};
        for (unsigned j = 0; j < sizeof order; j++) {
            int i = order[j];
            if (deco_control(d, 10 + i, values[i])) {
                s->fault = 1;
            }
        }
        if (deco_control(d, 97, flange)) {
            s->fault = 1;
        }
    }
#endif
#if CAP
    if (code >= 0x350 && code <= 0x352) {
        Capistan* c = s->core;
        if (initial) {
            capistan_reset(c);
        }
        static const uint8_t ids[] = {78, 77, 80, 79, 76, 75, 81, 84, 88, 87, 85, 93};
        for (unsigned i = 0; i < sizeof ids; i++) {
            if (changed & (1u << i)) {
                if (initial && i == 11 && !k[i]) {
                    continue;
                }
                if (capistan_control(c, ids[i], k[i])) {
                    s->fault = 1;
                }
            }
        }
        if (initial && capistan_control(c, 82, code - 0x350)) {
            s->fault = 1;
        }
        if (code == 0x352 && k[6] == 2) {
            if (!initial && (changed & (1u << 12)) && k[12]) {
                s->fault |= capistan_tap(c, 0);
            }
        } else if (k[12] && tempo && (changed || tempo != s->tempo)) {
            s->fault |= capistan_tap(c, tempo);
        }
    }
#endif
    s->tempo = tempo;
}

static void
start(State* s, void* mem, unsigned code, volatile uint16_t* k, uint16_t* tempo) {
    memset(s, 0, sizeof *s);
    if (!mem || !k) {
        return;
    }
    s->core = mem;
    s->code = code;
    s->size = code < 0x320 ? 2 : code < 0x330 ? 16 : 32;
    s->count = code < 0x320 ? 3 : code < 0x330 ? 5 : code < 0x340 ? 4 : code < 0x350 ? 5 : 14;
    controls(s, k, tempo ? *tempo : 0, 1);
}

#define INIT(key, b, i, code, bytes, cost)                                                                             \
    void astra_##key(void* state, void* mem, uint32_t n, volatile uint16_t* k, uint16_t* tempo) {                      \
        if (state)                                                                                                     \
            start(state, n >= bytes ? mem : NULL, code, k, tempo);                                                     \
    }
ASTRA_MODELS(INIT)
#undef INIT

static int
block(State* s) {
#if TREM
    if (s->code < 0x320) {
        return trem_frame(s->core, s->in[0], s->in[1], s->out);
    }
#endif
#if VERB
    if (s->code < 0x330) {
        Tank* t = s->core;
        float aux[16];
        if (route_block(t, s->in, s->out, aux)) {
            return 1;
        }
        float dry = route_dry_code(t) / 255.f;
        for (int i = 0; i < 16; ++i) {
            s->out[i] = fmaf(dry, s->in[i], s->out[i]);
        }
        return 0;
    }
#endif
#if DECO
    if (s->code < 0x350) {
        return deco_block(s->core, s->in, s->out);
    }
#endif
#if CAP
    return capistan_process(s->core, s->in, s->out, 1);
#else
    return 1;
#endif
}

static float
fir(const float* x, unsigned pos, const float* coeff) {
    float sum = 0;
    for (unsigned i = 0; i < 32; i++) {
        sum += x[(pos - i) & 31] * coeff[i];
    }
    return sum;
}

int
astra_ok(const void* state) {
    const State* s = state;
    return s && s->core && !s->fault;
}

void
astra_process(void* state, float* data, uint16_t count, volatile uint16_t* k, uint8_t* bypass, uint8_t* enabled,
              uint16_t* tempo, uint16_t* ext) {
    (void)bypass;
    (void)ext;
    State* s = state;
    if (!astra_ok(s) || !data || !k) {
        return;
    }
    int on = !enabled || *enabled;
    int trails = (s->code >= 0x320 && s->code <= 0x322) || s->code >= 0x350;
    if (!on && (!trails || !k[s->count - 1])) {
        s->stopped = trails;
        return;
    }
    if (s->stopped) {
        start(s, s->core, s->code, k, tempo);
    }
    controls(s, k, tempo ? *tempo : 0, 0);
    if (!astra_ok(s)) {
        return;
    }
    for (unsigned j = 0; j + 1 < count; j += 2) {
        s->src = (s->src + 1) & 31;
        for (unsigned c = 0; c < 2; c++) {
            s->history[c][s->src] = on ? data[j + c] : 0;
        }
        s->phase += 320;
        while (s->phase >= 147) {
            s->phase -= 147;
            for (unsigned c = 0; c < 2; c++) {
                s->in[s->pos + c] = fir(s->history[c], s->src, up[s->phase]);
            }
            s->pos += 2;
            if (s->pos == s->size) {
                s->pos = 0;
                if (block(s)) {
                    s->fault = 1;
                    return;
                }
            }
            s->dst = (s->dst + 1) & 31;
            for (unsigned c = 0; c < 2; c++) {
                s->history[2 + c][s->dst] = s->out[s->pos + c];
            }
        }
        for (unsigned c = 0; c < 2; c++) {
            float x = fir(s->history[2 + c], s->dst, down[s->phase]);
            if (!isfinite(x)) {
                s->fault = 1;
                return;
            }
            data[j + c] = on ? x : data[j + c] + x;
        }
    }
}
