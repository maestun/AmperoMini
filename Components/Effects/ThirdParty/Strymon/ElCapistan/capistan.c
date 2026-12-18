#include "capistan.h"
#include <stdbool.h>

struct Capistan {
  uint32_t ram[0x8000], delay[0x180000], config[0x3c00], io[0x4000];
  uint32_t valid[0x180000 / (64 * 32)];
  uint32_t fault, sink, budget, counter;
  bool running;
  enum { steady, fadeDown, fadeUp } fade;
  int nextHead;
  float pendingTempo;
};
#include <math.h>
#include <string.h>

static float F(uint32_t v) {
  float f;
  memcpy(&f, &v, 4);
  return f;
}

static uint32_t U(float f) {
  uint32_t v;
  memcpy(&v, &f, 4);
  return v;
}

#include "tape_pages.h"
static inline uint32_t *addr(Capistan *t, uint32_t a) {
  if (a - 0x20000000u < 0x20000) {
    return t->ram + ((a - 0x20000000u) >> 2);
  }
  if (a - 0xd0000000u < 0x600000) {
    return delay_word(t, (a - 0xd0000000u) >> 2);
  }
  if (a - 0x24022000u < 0xf000) {
    return t->config + ((a - 0x24022000u) >> 2);
  }
  if (a - 0x38000000u < 0x10000)
    return t->io + ((a - 0x38000000u) >> 2);
  if (a == 0xe0001004u)
    return &t->counter;
  t->fault = a ? a : 1;
  return &t->sink;
}

#define M(a) (*addr(t, (a)))
#define BYTE(a) (((unsigned char *)addr(t, (a)))[(a) & 3])

static float osc(float a, int cosine) {
  static const uint32_t table[] = {
#include "sine.inc"
  };
  float x = a * F(0x3e22f983) + (cosine ? .25f : 0);
  x = (x - ((int)x - (x < 0))) * 512;
  unsigned j = (unsigned)x & 511;
  float f = x - floorf(x);
  return (1 - f) * F(table[j]) + f * F(table[j + 1]);
}

#include "math.h.inc"

static float curve(Capistan *t, uint32_t p, uint32_t n) {
  M(p) = n;
  float lo = F(M(p + 4)), hi = F(M(p + 8)), x = n * F(0x3b808081),
        y = (255 - n) * F(0x3b808081);
  unsigned mode = M(p + 12);
  if (!mode) {
    return fmaf(hi - lo, x, lo);
  }
  if (mode == 1) {
    return tape_pow(lo / hi, y) * hi;
  }
  if (mode == 2) {
    return fmaf(-tape_pow(hi / lo, y), lo, hi + lo);
  }
  float pos = fmaf(hi - lo, x, lo) * (10 * (mode - 2));
  uint32_t a = M(p + 16) + 4 * (int)floorf(pos);
  float frac = pos - truncf(pos);
  return fmaf(1 - frac, F(M(a)), frac * F(M(a + 4)));
}

static uint32_t saturated(float x) {
  return x >= 2147483648.f    ? 0x7fffffffu
         : x <= -2147483648.f ? 0x80000000u
         : isnan(x)           ? 0u
                              : (uint32_t)(int32_t)x;
}
static void clear_words(Capistan *t, uint32_t a, uint32_t n) {
  if (n > 0x600000) {
    t->fault = 1;
    return;
  }
  for (uint32_t i = 0; i < n; i += 4)
    M(a + i) = 0;
}
#include "core.inc"
static const uint32_t configBase = 0x24022938;
static void clearTape(Capistan *t, bool all) {
  discard_tape(t);
  M(0x2000d5d8) = M(0x2000d5dc) = 1;
  M(0x2000d6c4) = 0;
  if (all) {
    memset(&M(0x24023300), 0, 0xd400);
    memset(&M(0x2000c6e8), 0, 3200);
  }
}
static void resetLoop(Capistan *t) {
  { static const int list[] = {0xd683, 0xd682, 0xd680, 0xd684, 0xd5c5}; for (unsigned j=0;j<sizeof(list)/sizeof(*list);j++){int i=list[j];BYTE(0x20000000 + i) = 0;}}
  M(0x2000c6cc) = 1;
  clearTape(t, false);
}
static void active(Capistan *t) {
  BYTE(0x240224e0) = 1;
  BYTE(configBase + 125) = 0;
  { static const int list[] = {0xc58c, 0xc594, 0xc590, 0xc57c, 0xc6d8}; for (unsigned j=0;j<sizeof(list)/sizeof(*list);j++){int i=list[j];M(0x20000000 + i) = U(1);}}
  M(0x20000374) = 0x3f7f7cee;
}
void capistan_reset(Capistan *t) {
  reset_memory(t);
#include "seed.inc"
  t->budget = 100000;
  float s = 0;
  fn1d960(t, 0, 0, 0, 0, &s);
  resetLoop(t);
  { static const int list[] = {83, 84, 85, 86, 87, 88, 76, 79, 80, 75, 77, 78}; for (unsigned j=0;j<sizeof(list)/sizeof(*list);j++){int e=list[j];capistan_control(t, e, 128);}}
  BYTE(configBase + 88) = 0;
  active(t);
  BYTE(configBase + 98) = saturated(F(M(0x2000c4f0)));
  BYTE(configBase + 99) = 255;
}
// 1cc28 / 1cca4 run on the control task. Advance their waits at PCM
// block boundaries so the audio thread never waits for its own callback.
static void fadeOut(Capistan *t, int head) {
  t->fade = fadeDown;
  t->nextHead = head;
  M(0x2000c594) = M(0x2000c58c) = 0;
}
static void finishFade(Capistan *t) {
  float level = F(M(0x2000c590));
  if (t->fade == fadeDown && level <= .02f) {
    M(0x20000374) = 0;
    if (t->nextHead < 0)
      resetLoop(t);
    else {
      M(0x2000047c) = M(0x2000031c) = 0;
      clearTape(t, true);
      float s = 0;
      fn1dcf4(t, t->nextHead, 0, 0, 0, &s);
      M(0x2000010c) = 0;
      // A tempo entered during a head change belongs to the new head.
      if (t->pendingTempo && !BYTE(0x2000d686)) {
        float ms = t->pendingTempo;
        fn1d3d0(t, 0, 0, 0, 0, &ms);
      }
      t->pendingTempo = 0;
    }
    M(0x2000c594) = U(1);
    t->fade = fadeUp;
  } else if (t->fade == fadeUp && level >= .2f) {
    M(0x2000c58c) = U(1);
    M(0x20000374) = 0x3f7f7cee;
    if (t->nextHead >= 0) {
      M(0x2000047c) = 0x3f7ffe09;
      M(0x2000031c) = 0x3f7ffcb9;
    }
    t->fade = steady;
  }
}
int capistan_control(Capistan *t, int e, int v) {
  static uint32_t (*const handlers[])(Capistan*,uint32_t,uint32_t,uint32_t,uint32_t,float*) = {
      fn1d800, fn1d018, fn1d6a4, fn1d338, fn1d54c, fn1d834, fn1db10,
      fn1dcf4, NULL, fn1ce04, fn1d7d4, NULL, fn1cf04, fn1ce68};
  if (v < 0 || v > 255 || ((e == 81 || e == 82) && v > 2))
    return -1;
  t->budget = 100000;
  float s = 0;
  if (e == 40) {
    if (v > 2)
      return -1;
    BYTE(configBase + 88) = v;
    return t->fault;
  }
  if (e == 95) {
    if (!BYTE(0x2000d686) && M(0x200001dc) != 1) {
      fn1b300(t, v, 0, 0, 0, &s);
      M(0x2000010c) = U(s);
    }
    return t->fault;
  }
  if (e == 93) {
    if (v > 1)
      return -1;
    BYTE(0x2000c4f8) = v;
    fn1da0c(t, v, 0, 0, 0, &s);
    return t->fault;
  }
  if (e < 75 || e > 88)
    return -1;
  if (e <= 82)
    BYTE(configBase + 90 + e - 75) = v;
  if (e == 78 || e == 82)
    t->pendingTempo = 0;
  if (e == 82 && t->running) {
    fadeOut(t, v);
    return t->fault;
  }
  if (e == 78 || e == 81 || e == 82)
    M(0x2000010c) = 0;
  if (e == 82)
    clearTape(t, true);
  if (handlers[e - 75])
    handlers[e - 75](t, v, 0, 0, 0, &s);
  if (e == 75 || e == 77 || e == 85) {
    BYTE(configBase + 98) = saturated(F(M(0x2000c4f0)));
    BYTE(configBase + 99) = 255;
  }
  return t->fault;
}
int capistan_tap(Capistan *t, float ms) {
  t->budget = 100000;
  if (t->fade == fadeDown && t->nextHead >= 0 && ms > 0 && ms <= 60000) {
    t->pendingTempo = ms;
    return t->fault;
  }
  if (BYTE(0x2000d686)) {
    unsigned char *phaseRef = &BYTE(0x2000d684);
    if ((*phaseRef) == 0) {
      BYTE(0x2000d682) = 1;
      (*phaseRef)++;
      M(0x2000c6cc) = 3;
    } else if ((*phaseRef) == 1) {
      BYTE(0x2000d683) = BYTE(0x2000d680) = 1;
      (*phaseRef)++;
      M(0x2000c6cc) = 2;
    } else if (t->running) {
      BYTE(0x2000d5c5) = 1;
      fadeOut(t, -1);
    } else
      resetLoop(t);
  } else {
    if (!(ms > 0 && ms <= 60000))
      return -1;
    fn1d3d0(t, 0, 0, 0, 0, &ms);
  }
  return t->fault;
}
int capistan_wet(Capistan *t, const float *in, float *out) {
  t->budget = 100000;
  float s = 0;
  memcpy(&M(0x2000c4fc), in, 128);
  fncd8(t, 0x2000c4fc, 0x2000c598, 32, 0, &s);
  memcpy(out, &M(0x2000c598), 128);
  return t->fault;
}
int capistan_pcm(Capistan *t, const uint32_t *rx, uint32_t *tx) {
  t->budget = 100000;
  float s = 0;
  memcpy(&M(0x38001060), rx, 128);
  t->running = true;
  fn728(t, 0, 0, 0, 0, &s);
  finishFade(t);
  memcpy(tx, &M(0x38001160), 128);
  return t->fault;
}
int capistan_process(Capistan *t, const float *in, float *out, int dry) {
  uint32_t rx[32], tx[32];
  for (int i = 0; i < 32; i++)
    rx[i] = (saturated(in[i] * 0x1p31f) >> 8);
  int status = capistan_pcm(t, rx, tx);
  // External dry attenuator. Assume linear gain and unity at neutral Boost.
  float gain = dry ? F(M(0x2000c4f0)) / 208.65f : 0;
  for (int i = 31; i >= 0; --i)
    out[i] = gain * in[BYTE(configBase + 88) ? (i & ~1) : i] +
             (int32_t)(tx[i ^ 1] << 8) * 0x1p-31f;
  return status;
}

typedef char cap_size[sizeof(Capistan)<=6553600?1:-1];
