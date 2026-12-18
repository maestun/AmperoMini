/* BigSky 1.49 bank adapter. No opcode interpreter, heap or SHARC ROM on target.
 * The bank kernels are generated from the same C as Twelve Study. */
#include "sky_banks.h"
#include <math.h>
#include <stddef.h>
#include <setjmp.h>
#include <string.h>
#include "banks/sharc_math.h"

#if defined(__arm__) && defined(__GNUC__)
#define SKY_CODE __attribute__((section(".sky_kernels"), noinline))
#else
#define SKY_CODE
#endif

typedef uint32_t U;
enum { SP = 0x100100, A = 0x285b58, B = 0x405b78, IN = 0xe009e, OUT = 0xe00be };
typedef struct { U bank; } Bank;
typedef struct Machine {
    const Bank *bank;
    U dm[8192], tiny[8192], table[0x858], pm[256], stack[512], params[128], global;
    U *reg, *other, pc;
    int z, lt, simd;
    jmp_buf error;
    U valid[(262144 + 131072) / 1024];
    unsigned words;
    float pre[4801][2];
    U tank[];
} VM;
typedef VM Machine;
typedef char check_size[sizeof(VM) <= 128U * 1024U ? 1 : -1];

static inline U bits(float f) { U u; memcpy(&u, &f, 4); return u; }
static inline float fl(U u) { float f; memcpy(&f, &u, 4); return f; }
#if defined(__arm__) && defined(__ARM_FP)
/* Hardware flush-to-zero in the scoped callback below. */
static inline float fp(U u) { return fl(u); }
static inline U rounded(float x) { return bits(x); }
static inline U fix_signed(float f) {
    if (isnan(f)) return 0;
    if (f >= 2147483648.f) return 0x7fffffffu;
    if (f <= -2147483648.f) return 0x80000000u;
    return (U)(int32_t)f;
}
#else
#include "banks/bank_float.h"
#endif

/* Mark a cache-friendly page on first touch. No stale SDRAM is read after a
 * patch change. The larger windows are mutually exclusive between algorithms. */
static inline U *tank(VM *v, U i) {
    if (i >= v->words) longjmp(v->error, 1);
    U mask = 1u << ((i >> 5) & 31);
    U *p = &v->valid[i >> 10];
    if (!(*p & mask)) {
        *p |= mask;
        memset(v->tank + (i & ~31u), 0, 32 * sizeof(U));
    }
    return v->tank + i;
}

/* Called from SDRAM kernels, keep calls in Thumb branch range. */
static SKY_CODE U *mapped_word(VM *v, U a) {
    if (a - A < 262144) return tank(v, a - A);
    if (a - 0xe0000 < 8192) return v->dm + (a - 0xe0000);
    if (a - 0xb8000 < 8192) return v->tiny + (a - 0xb8000);
    if (a - (SP - 256) < 512) return v->stack + (a - (SP - 256));
    if (a - 0x9df00 < 256) return v->pm + (a - 0x9df00);
    if (a - 0x210000 < 0x858) return v->table + (a - 0x210000);
    if (a - 0x5378e8 < 128) return v->params + (a - 0x5378e8);
    if (a == 0x536c09) return &v->global;
    U bank = v->bank->bank;
    if (bank == 8 && a - A < v->words) return tank(v, a - A);
    if (bank == 5 && a - 0x4f516a < 4 * 65536) {
        U local = a - 0x4f516a;
        U offset = local & 65535;
        /* Four heads, at most 0x4e00 words per window, spaced by 64K in SHARC DM. */
        if (offset >= 0x4e00) longjmp(v->error, 1);
        return tank(v, 262144 + (local >> 16) * 0x4e00 + offset);
    }
    if (a - B < (bank == 10 ? 131072u : 40960u))
        return tank(v, 262144 + a - B);
    if (a - 0x4e18ea < 80000)
        return tank(v, 262144 + ((bank == 12 || bank == 13) ? 40960 : 0) + a - 0x4e18ea);
    longjmp(v->error, 1);
}
/* Most inner-loop loads target the two 8192-word internal memories.
 * Keep delay page validation and exceptional addresses in mapped_word. */
static inline __attribute__((always_inline)) U *bank_mem(VM *v, U a) {
    if (a - 0xe0000 < 8192) return v->dm + (a - 0xe0000);
    if (a - 0xb8000 < 8192) return v->tiny + (a - 0xb8000);
    return mapped_word(v, a);
}

static inline __attribute__((always_inline)) U *bank_pair(VM *v, U a, U **second) {
    U *p;
    if (a - 0xe0000 < 8191) p = v->dm + (a - 0xe0000);
    else if (a - 0xb8000 < 8191) p = v->tiny + (a - 0xb8000);
    else {
        p = mapped_word(v, a);
        *second = mapped_word(v, a + 1);
        return p;
    }
    *second = p + 1;
    return p;
}

static void bank_call(VM *v, U addr) {
    U *r = v->reg;
    float x = fl(r[4]), y = fl(r[8]);
    switch (addr) {
    case 0xb1c3f: r[0] = bits(expf(x)); break;
    case 0xb2115:
        r[0] = bits(v->bank->bank == 5 && y == .2f && x >= 0 && x <= 2
                    ? window_power(x) : powf(x, y));
        break;
    case 0xb22cc: r[0] = bits(cosf(x)); break;
    case 0xb22fb: r[0] = bits(sqrtf(x)); break;
    case 0xb209b: r[0] = bits(y ? x / y : 0); break;
    case 0xb2092: r[0] = !isfinite(x); break;
    case 0xb20fe:
        if (r[12] > 262144) longjmp(v->error, 1);
        for (U j = 0; j < r[12]; ++j) *bank_mem(v, r[4] + j) = r[8];
        break;
    default: longjmp(v->error, 1);
    }
}
static void bank_fail(VM *v, const char *why, U value) {
    (void)why; (void)value; longjmp(v->error, 1);
}
#include "banks/native.h"
#define mem bank_mem
#include "banks/controls.inc"
#undef mem
#include "../Shared/generated/kernels.inc"
static const U startup[] = {
#include "banks/startup.inc"
};
#include "banks/boot.inc"
static const Bank banks[] = {{6},{3},{5},{8},{10},{4},{12},{13},{11},{14},{7}};
#define ENTRY(name, i, extra) [i]={name##_process, boot_##name, SKY_BYTES(extra)},
static const struct {
    void (*run)(VM *);
    const U (*boot)[2];
    unsigned bytes;
} models[11] = { SKY_MODELS(ENTRY) };
#undef ENTRY
typedef struct {
    VM *v;
    unsigned model, phase, src, dst, slot, cursor, filled, delay, fade, target;
    float input[16], output[16], history[4][32], mix, width, gain, targetWidth, targetGain;
    U reg[128], other[128];
    uint16_t k[8];
    int stopped;
} Sky;
typedef char check_fast_size[sizeof(Sky) <= SKY_STATE_BYTES ? 1 : -1];

static void update(Sky *s, volatile uint16_t *knob, int reset) {
    unsigned id = s->model;
    unsigned trail = id == 0 ? 5 : id == 1 ? 6 : id == 2 ? 7 : id == 10 ? 3 : 2;
    U changes = 0;
    for (U i = 0; i <= (trail == 2 ? 4 : trail); i++) {
        U k = knob[i];
        if (k > 255) k = 255;
        if (k != s->k[i]) changes |= 1u << i;
        s->k[i] = k;
    }
    uint16_t *k = s->k;
    if (!reset && !(changes & ~3u)) return;
    if (trail == 2) {
        s->targetWidth = .01f * (k[3] > 200 ? 200 : k[3]);
        s->targetGain = powf(10.f, ((k[4] > 42 ? 42 : k[4]) - 24.f) * .05f);
        if (reset) {
            s->width = s->targetWidth;
            s->gain = s->targetGain;
        }
        return;
    }
    float t = k[2] / 255.f;
    float seconds = .2f + 18.8f * t * t;
    int ok = 1;
    switch (id) {
    case 0: ok = machine_bloom(s->v, k[3], k[4], seconds); break;
    case 1: ok = machine_chorale(s->v, k[3], k[4], k[5], seconds); break;
    case 2:
        if (reset || (changes & 60u))
            ok = (reset ? machine_shimmer : machine_shimmer_live)(s->v, k[3], k[4], k[5], seconds);
        if (ok) ok = machine_shimmer_mode(s->v, k[6]);
        break;
    case 10: ok = machine_swell_decay(s->v, seconds); break;
    default: break;
    }
    if (!ok) longjmp(s->v->error, 1);
}

static void reset_bank(Sky *s, volatile uint16_t *knob) {
    VM *v = s->v;
    unsigned id = s->model;
    memset(s, 0, sizeof *s);
    s->model = id;
    s->v = v;
    /* Pre-delay and tank are invalidated by counters, not a bulk clear. */
    memset(v, 0, offsetof(VM, pre));
    v->words = (models[id].bytes - 128U * 1024U) / 4;
    v->bank = banks + id;
    v->reg = s->reg;
    v->other = s->other;
    if (setjmp(v->error)) { s->v = NULL; return; }
    for (U i = 0; i < sizeof startup / sizeof *startup;) {
        U address = startup[i++];
        U count = startup[i++];
        U *dest = bank_mem(v, address);
        if (!count || count > sizeof startup / sizeof *startup - i ||
            bank_mem(v, address + count - 1) != dest + count - 1)
            longjmp(v->error, 1);
        memcpy(dest, startup + i, count * sizeof(U));
        i += count;
    }
    /* Only the differences after native setup/clear are stored per bank. */
    for (const U (*p)[2] = models[id].boot; (*p)[0]; ++p) {
        U a = (*p)[0];
        if (a - 0x700000 < 128) v->reg[a - 0x700000] = (*p)[1];
        else if (a - 0x700100 < 128) v->other[a - 0x700100] = (*p)[1];
        else *bank_mem(v, a) = (*p)[1];
    }
    update(s, knob, 1);
    s->mix = s->k[0] / 255.f;
    s->delay = s->target = s->k[1] * 4800u / 255u;
}

static void init(void *state, void *memory, U bytes, volatile uint16_t *knob, U id) {
    Sky *s = state;
    if (!s) return;
    s->v = NULL;
    if (!memory || !knob || bytes < models[id].bytes) return;
    s->model = id;
    s->v = memory;
    reset_bank(s, knob);
}
#define INIT(name, i, extra) \
void sky_##name##_init(void *state, void *mem, U bytes, volatile uint16_t *k, uint16_t *tempo) { \
    (void)tempo; init(state, mem, bytes, k, i); \
}
SKY_MODELS(INIT)
#undef INIT
#define ENTRY(name, i, extra) sky_##name##_init,
const SkyInit sky_inits[11] = { SKY_MODELS(ENTRY) };
#undef ENTRY

int sky_banks_ok(const void *state) { return state && ((const Sky *)state)->v != NULL; }

extern const float sky_up[160][32], sky_down[147][32];
#include "../Shared/stereo_fir.h"
static float read_pre(Sky *s, U n, U ch) {
    if (n >= s->filled) return 0.f;
    U pos = s->cursor + (n > s->cursor ? 4801 : 0) - n;
    return s->v->pre[pos][ch];
}
static void tick(Sky *s) {
    VM *v = s->v;
    if (!s->fade) {
        s->target = s->k[1] * 4800u / 255u;
        if (s->delay != s->target) s->fade = 960;
    }
    if (s->filled < 4801) ++s->filled;
    s->dst = (s->dst + 1) & 31;
    stereo_fir(s->history, s->src, sky_up[s->phase], v->pre[s->cursor]);
    for (U ch = 0; ch < 2; ++ch) {
        float x = read_pre(s, s->delay, ch);
        if (s->fade) x += (read_pre(s, s->target, ch)-x)*(1.f-s->fade/960.f);
        s->input[s->slot+ch] = x;
        s->history[2+ch][s->dst] = s->output[s->slot+ch];
    }
    if (s->fade && !--s->fade) s->delay = s->target;
    if (++s->cursor == 4801) s->cursor = 0;
    s->slot += 2;
    if (s->slot == 16) {
        s->slot = 0;
        memcpy(v->dm + (IN - 0xe0000), s->input, sizeof s->input);
        models[s->model].run(v);
        memcpy(s->output, v->dm + (OUT - 0xe0000), sizeof s->output);
        for (U i = 0; i < 16; ++i)
            if (!isfinite(s->output[i]) || fabsf(s->output[i]) > 32.f) longjmp(v->error, 1);
    }
}

static void render(Sky *s, float *data, U count, volatile uint16_t *knob, int on) {
    if (setjmp(s->v->error)) { s->v = NULL; return; }
    update(s, knob, 0);
    float mix = s->k[0] / 255.f;
    for (U n = 0; n + 1 < count; n += 2) {
        s->src = (s->src + 1) & 31;
        s->history[0][s->src] = on ? data[n] : 0;
        s->history[1][s->src] = on ? data[n+1] : 0;
        s->phase += 160;
        while (s->phase >= 147) {
            s->phase -= 147;
            tick(s);
        }
        s->mix += .002265f * (mix - s->mix);
        float wet[2];
        stereo_fir(s->history + 2, s->dst, sky_down[s->phase], wet);
        if (s->model >= 3 && s->model <= 9) {
            s->width += .002265f * (s->targetWidth - s->width);
            s->gain += .002265f * (s->targetGain - s->gain);
            float mid = .5f * (wet[0] + wet[1]);
            float side = .5f * (wet[0] - wet[1]) * s->width;
            wet[0] = s->gain * (mid + side);
            wet[1] = s->gain * (mid - side);
        }
        for (U ch = 0; ch < 2; ++ch)
            data[n+ch] += s->mix * (wet[ch] - (on ? data[n+ch] : 0.f));
    }
}

void sky_banks_process(void *state, float *data, uint16_t count, volatile uint16_t *knob,
                       uint8_t *bypass, uint8_t *enabled, uint16_t *tempo, uint16_t *ext) {
    (void)bypass; (void)tempo; (void)ext;
    Sky *s = state;
    if (!s || !s->v || !knob || !data) return;
    unsigned id = s->model;
    unsigned trail = id == 0 ? 5 : id == 1 ? 6 : id == 2 ? 7 : id == 10 ? 3 : 2;
    int on = !enabled || *enabled;
    if (!on && !knob[trail]) { s->stopped = 1; return; }
    if (s->stopped) reset_bank(s, knob);
    if (!s->v) return;
#if defined(__arm__) && defined(__ARM_FP)
    U saved;
    __asm volatile ("vmrs %0, fpscr" : "=r"(saved));
    __asm volatile ("vmsr fpscr, %0" :: "r"(saved | (1u << 24)) : "memory");
#endif
    render(s, data, count, knob, on);
#if defined(__arm__) && defined(__ARM_FP)
    __asm volatile ("vmsr fpscr, %0" :: "r"(saved) : "memory");
#endif
}
