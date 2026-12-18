/* Sky Cloud. Twelve Study, reconstruction of bank 09, firmware 1.49.
 * wet() runs at 48 kHz. Only the wet path is resampled. Keep FMA contraction off. */
#include "sky_cloud.h"
#include <math.h>
#include <string.h>
#include "fir.inc"

#define FS 48000.f
enum { RING = 262144, PRE = 4800 };
typedef struct { float decay_s, predelay_s, low_end, diffusion, tone, modulation; } CloudParams;
typedef struct {
    float fade, level, target, slow[2], slow_target[2];
    float low, pole, phase, increment, sine, cosine;
} BS9;

typedef struct {
    BS9 mod;
    float *ram, *pre;
    /* Lazy 32-word pages. Unwritten external memory may contain a previous effect. */
    uint32_t valid[RING / 1024];
    unsigned pre_written;
    float decay_gain;
    unsigned w, pw, block;
    float ap[2][4], goals[2][4];
    float treble, input_pole, bass_pole, bass_gain;
    unsigned delay, next_delay;
    float gate, gate_target, gate_pole;
    float input_z, damp[2], bass[2], feedback;

    float history[3][32], pending[2][8], mix;
    unsigned src_pos, dst_pos, phase, slot;
    uint16_t last[7];
    int stopped;
} Cloud;
typedef char check_state_size[sizeof(Cloud) <= SKY_CLOUD_STATE_BYTES ? 1 : -1];

static inline float product(float a, float b) { return a * b; }
static inline float sum32(float a, float b) { return a + b; }

static const float lut_bass[] = {
0x1.f400000000000p+9f, 0x1.2c00000000000p+10f, 0x1.7700000000000p+10f, 0x1.c200000000000p+10f,
0x1.f400000000000p+10f, 0x1.f400000000000p+10f, 0x1.f400000000000p+10f, 0x1.f400000000000p+10f,
0x1.f400000000000p+10f, 0x1.f400000000000p+10f, 0x1.f400000000000p+10f,
};
static const float lut_gain[] = {
-0x1.0000000000000p+0f, -0x1.cccccc0000000p-1f, -0x1.99999a0000000p-1f, -0x1.6666660000000p-1f,
-0x1.3333340000000p-1f, -0x1.0000000000000p-1f, -0x1.99999a0000000p-2f, -0x1.3333340000000p-2f,
-0x1.99999a0000000p-3f, -0x1.99999a0000000p-4f, 0x0.0p+0f,
};
/* 916C2, 91700 and 91732. Preserve the two weighted products. */
static float curve(const float *v, int segments, float x) {
    float f = x * segments;
    int i = (int)f;
    if (i >= segments)
        return v[segments];
    float t = f - i;
    return (1 - t) * v[i] + t * v[i + 1];
}

/* Host adaptation: libm only when controls change, no SHARC 40-bit emulation. */
static float pole(float hz) { return expf(-6.28318530718f * hz / FS); }
static void controls(Cloud *c, volatile uint16_t *knob) {
    unsigned changed = 0;
    for (unsigned j = 0; j < 7; ++j) {
        uint16_t k = knob[j];
        if (k > 255) k = 255;
        if (k != c->last[j] && j) changed = 1;
        c->last[j] = k;
    }
    if (!changed) return;
    const uint16_t *k = c->last;
    const float q = 1.f / 255.f;
    float decay = k[2] * q;
    CloudParams p = {1.f + 49.f * decay * decay, .1f * k[1] * q,
                     k[3]*q, k[4]*q, k[5]*q, k[6]*q};
    float diffusion = .85f * p.diffusion;
    float t = p.decay_s;
    c->decay_gain = sqrtf(powf(10.f, -209844.f / ((t * (t/20.f + .5f)) * FS)));
    unsigned next = (unsigned)(FS * p.predelay_s);
    if (!next)
        next = 1;
    /* 9087F. Avoid retriggering on unchanged host automation. */
    if (next != c->next_delay) {
        c->next_delay = next;
        c->gate_target = 0;
        c->gate_pole = .99f;
    }
    c->mod.target = 1.f;
    c->mod.pole = .93f + .06f * p.low_end;
    float m = p.modulation;
    c->mod.increment = fmaxf(.00012f, m * (m * (m * (m * .001f))));
    c->mod.slow_target[1] = m < .5f ? 20 * m : 6 + 10 * (1 - m);
    for (int i = 0; i < 4; i++) {
        c->goals[0][i] = i < 2 ? diffusion : diffusion * .85f;
        c->goals[1][i] = diffusion;
    }
    c->input_pole = pole(1000 + 9000 * p.tone);
    c->bass_pole = pole(curve(lut_bass, 10, p.tone));
    c->bass_gain = curve(lut_gain, 10, p.tone);

    c->mod.slow_target[0] = c->decay_gain;
    c->treble = c->input_pole;
}

static void bs9_init(BS9 *s) { *s = (BS9){.pole = 0.96f, .increment = 0.0004f}; }
/* Bank 9 C0024..C0043. Preserve the rounded complements in the executable. */
static void bs9_smooth(BS9 *s) {
    const float k = 0x1.fd70a4p-1f, w = 0x1.47aep-8f;
    s->fade = sum32(product(k, s->fade), w);                       /* E04BD */
    s->level = sum32(product(s->level, k), product(s->target, w)); /* E04BE, E04BF */
    for (int i = 0; i < 2; ++i)
        s->slow[i] =
            sum32(product(s->slow[i], 0x1.ff7ceep-1f), product(s->slow_target[i], 0x1.0624p-10f));
}
/* Bank 9 C007E..C009F. Input is F1 at C007E. */
static float bs9_highpass_and_lfo(BS9 *s, float x) {
    s->low = sum32(product(s->pole, s->low), product(x, 1 - s->pole));
    const float high = sum32(x, -s->low);
    s->phase += s->increment;
    if (s->phase >= 0x1.921fb6p+2f)
        s->phase -= 0x1.921fb6p+2f;

    s->sine = sinf(s->phase);
    s->cosine = cosf(s->phase);
    return high;
}
static float lp(float x, float k, float *z) {
    return *z = sum32(product(k, *z), product(1 - k, x));
}

static inline float tap(const Cloud *c, unsigned pos, int d) {
    unsigned i = (pos - (unsigned)d) & (RING - 1);
    return (c->valid[i >> 10] & (1u << ((i >> 5) & 31))) ? c->ram[i] : 0.f;
}
static inline void store(Cloud *c, unsigned i, float sample) {
    uint32_t mask = 1u << ((i >> 5) & 31);
    if (!(c->valid[i >> 10] & mask)) {
        memset(c->ram + (i & ~31u), 0, 32 * sizeof(float));
        c->valid[i >> 10] |= mask;
    }
    c->ram[i] = sample;
}
/* C00D6..C00EF, C0128..C013E. Quadratic fractional delay.
   C00F9, C0149, C018D, C01CE, C0208, C024C each iterate four times. */
static float diffuse(Cloud *c, unsigned *pos, float x, int group, float shift) {
    static const int length[] = {229, 179, 611, 447};
    static const float scale[] = {6, 2.8f, 4, 2, 4, 4};
    int whole = (int)shift;
    float t = 1 - (shift - whole);
    float w0 = .5f * (t * t - t), w1 = 2 * t - t * t, w2 = .5f * t * t + (1 - 1.5f * t);
    for (int i = 0; i < 4; i++) {
        int n = (int)(length[i] * scale[group]);
        int d = n - whole;
        /* C014B..C014E read at 2.8 L. C0167..C0170 reserve 4 L. */
        if (group == 1)
            n = length[i] * 4;
        float y = sum32(sum32(product(w0, tap(c, *pos, d)), product(w1, tap(c, *pos, d - 1))),
                        product(w2, tap(c, *pos, d - 2)));
        float g = c->ap[group >= 2][i];
        y = sum32(y, -product(g, x));
        store(c, *pos, sum32(x, product(g, y)));
        *pos = (*pos - n - 2) & (RING - 1);
        x = y;
    }
    return x;
}
/* Long fixed allpass. Read before the next write, using the same circular
   address layout as the moving E04C1/E04C2 pointers. */
static float allpass(Cloud *c, unsigned *pos, float x, float g, int n) {
    float y = sum32(tap(c, *pos, n), -product(g, x));
    store(c, *pos, sum32(x, product(g, y)));
    *pos = (*pos - n - 2) & (RING - 1);
    return y;
}
/* C0064..C00CD. E04ED is the active delay, E04F1 the requested one.
   Fade both the write and read paths. Repeated requests during the fade
   leave the old delay active until the envelope crosses the threshold. */
static float cloud_predelay(Cloud *c, float input) {
    float gate = lp(c->gate_target, c->gate_pole, &c->gate);
    if (gate < .0001f) {
        c->gate_target = 1;
        c->gate_pole = .999f;
        c->delay = c->next_delay;
    }
    float high = bs9_highpass_and_lfo(&c->mod, input);
    c->pre[c->pw] = product(high, gate);
    /* C00A5..C00BC advances E04C0 before subtracting E04ED.
       A delay of one word therefore reads the just-written sample. */
    if (++c->pw == PRE)
        c->pw = 0;
    unsigned read = c->pw + (c->pw < c->delay ? PRE : 0) - c->delay;
    if (c->pre_written < PRE) ++c->pre_written;
    float delayed = c->delay <= c->pre_written ? c->pre[read] : 0.f;
    return lp(product(delayed, gate), c->input_pole, &c->input_z);
}
static void wet(Cloud *c, float input, float *l, float *r) {
    BS9 *m = &c->mod;
    if (c->block == 0) {
        bs9_smooth(m);
        for (int k = 0; k < 2; k++)
            for (int j = 0; j < 4; j++)
                c->ap[k][j] = .995f * c->ap[k][j] + 0x1.47aep-8f * c->goals[k][j];
    }
    c->block = (c->block + 1) & 7;
    float x = cloud_predelay(c, input);
    unsigned pos = c->w;
    c->w = (c->w + 1) & (RING - 1);
    float a = m->slow[1] * (1 - m->cosine), b = m->slow[1] * (1 - m->sine);
    float y[6];
    for (int i = 0; i < 6; i++)
        y[i] = x = diffuse(c, &pos, x, i, (i & 1) ? b : a);
    /* C0140..C028F. Stereo sum/difference taps feeding two tank arms. */
    float first = product(1.4f, y[0]), p4 = product(.8f, y[4]), p5 = product(.7f, y[5]);
    float L = sum32(sum32(sum32(sum32(sum32(first, y[1]), -y[2]), y[3]), p4), p5);
    float R = sum32(sum32(sum32(sum32(sum32(first, -y[1]), y[2]), -y[3]), -p4), p5);
    float send = sum32(sum32(sum32(sum32(sum32(y[0], y[1]), y[2]), y[3]), p4), p5);
    float fb = m->slow[0];
    /* C0284..C036A. Offsets are relative to each local write cursor. */
    float u = allpass(c, &pos, sum32(send, product(fb, c->feedback)), -.75f, 7935);
    store(c, pos, u);
    L = sum32(L, -tap(c, pos, 19255));
    R = sum32(R, +tap(c, pos, 3415));
    R = sum32(R, +tap(c, pos, 35105));
    pos = (pos - 43095) & (RING - 1);
    u = product(fb, lp(tap(c, pos, 0), c->treble, &c->damp[0]));
    L = sum32(L, -tap(c, pos, 1805));
    R = sum32(R, -tap(c, pos, 11885));
    u = allpass(c, &pos, u, .5f, 17415);
    store(c, pos, sum32(u, send));
    L = sum32(L, -tap(c, pos, 10315));
    R = sum32(R, +tap(c, pos, 25865));
    R = sum32(R, -tap(c, pos, 3573));
    pos = (pos - 35985) & (RING - 1);
    float v = sum32(send, product(fb, tap(c, pos, 0)));
    /* C036B..C042A. */
    v = allpass(c, &pos, v, -.75f, 10445);
    store(c, pos, v);
    L = sum32(L, +tap(c, pos, 2575));
    L = sum32(L, +tap(c, pos, 28795));
    R = sum32(R, -tap(c, pos, 20425));
    pos = (pos - 40805) & (RING - 1);
    v = product(fb, lp(tap(c, pos, 0), c->treble, &c->damp[1]));
    L = sum32(L, -tap(c, pos, 18505));
    R = sum32(R, -tap(c, pos, 3245));
    v = allpass(c, &pos, v, .5f, 25705);
    store(c, pos, sum32(v, send));
    L = sum32(L, +tap(c, pos, 19315));
    L = sum32(L, -tap(c, pos, 2373));
    R = sum32(R, -tap(c, pos, 1175));
    c->feedback = tap(c, pos, 36605);
    /* C042B..C044E. */
    L = sum32(L, product(c->bass_gain, sum32(L, -lp(L, c->bass_pole, &c->bass[0]))));
    R = sum32(R, product(c->bass_gain, sum32(R, -lp(R, c->bass_pole, &c->bass[1]))));
    *l = product(product(.18f, L), m->level);
    *r = product(product(.18f, R), m->level);
}

void sky_cloud_init(void *state, void *memory, uint32_t bytes,
                    volatile uint16_t *knob, uint16_t *tempo) {
    (void)tempo;
    Cloud *c = state;
    if (!c) return;
    memset(c, 0, sizeof *c);
    if (!memory || bytes < SKY_CLOUD_BYTES || !knob) return;
    c->ram = memory;
    c->pre = c->ram + RING;
    bs9_init(&c->mod);
    c->last[2] = UINT16_MAX;
    controls(c, knob);
    c->delay = c->next_delay;
    c->gate = c->gate_target = 1.f;
    c->gate_pole = .999f;
    c->mod.level = c->mod.target;
    memcpy(c->ap, c->goals, sizeof c->ap);
    memcpy(c->mod.slow, c->mod.slow_target, sizeof c->mod.slow);
    c->mix = c->last[0] / 255.f;
}

static float sample(const float *history, unsigned newest, const float *coeff) {
    float y = 0.f;
    for (unsigned j = 0; j < 32; ++j)
        y += history[(newest - j) & 31] * coeff[j];
    return y;
}

void sky_cloud_process(void *state, float *data, uint16_t count, volatile uint16_t *knob,
                       uint8_t *bypass, uint8_t *enabled, uint16_t *tempo, uint16_t *ext) {
    (void)bypass;
    (void)ext;
    Cloud *c = state;
    if (!c || !c->ram || !knob || !data) return;
    int on = !enabled || *enabled;
    if (!on && !knob[7]) {
        c->stopped = 1;
        return;
    }
    if (c->stopped)
        sky_cloud_init(c, c->ram, SKY_CLOUD_BYTES, knob, tempo);
    controls(c, knob);
    const float mix = c->last[0] / 255.f;
    for (unsigned n = 0; n + 1 < count; n += 2) {
        float l = data[n], r = data[n+1];
        c->src_pos = (c->src_pos + 1) & 31;
        c->history[0][c->src_pos] = on ? .5f * (l + r) : 0.f;
        /* Rational phase accumulator, preserving the study's eight-frame wet latency. */
        c->phase += 160;
        while (c->phase >= 147) {
            c->phase -= 147;
            float input = sample(c->history[0], c->src_pos, sky_up[c->phase]);
            c->dst_pos = (c->dst_pos + 1) & 31;
            c->history[1][c->dst_pos] = c->pending[0][c->slot];
            c->history[2][c->dst_pos] = c->pending[1][c->slot];
            wet(c, input, &c->pending[0][c->slot], &c->pending[1][c->slot]);
            c->slot = (c->slot + 1) & 7;
        }
        float wl = sample(c->history[1], c->dst_pos, sky_down[c->phase]);
        float wr = sample(c->history[2], c->dst_pos, sky_down[c->phase]);
        c->mix += .002265f * (mix - c->mix);
        float dry = on ? 1.f - c->mix : 1.f;
        data[n] = dry * l + c->mix * wl;
        data[n+1] = dry * r + c->mix * wr;
    }
}
