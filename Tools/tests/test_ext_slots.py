"""Host C unit tests for Plan 5: Any Effect in Any Block (ext_slots, dynamic arenas, multi-instance NativeFX)."""

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
EFFECTS_DIR = REPO_ROOT / "Components" / "Effects"
NATIVE_DIR = EFFECTS_DIR / "NativeFX"
STONE_DIR = EFFECTS_DIR / "ThirdParty/Zoom/MS-70CDR"

C_HARNESS = r"""
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ext_slots.h"
#include "NativeFX/native_arena.h"
#include "NativeFX/native_fx_registry.h"
#include "ThirdParty/Custom/FDNReverb/FDNReverb.h"
#include "ThirdParty/Custom/DualTapeDelay/DualTapeDelay.h"
#include "ThirdParty/Custom/AsymmetricOverdrive/AsymmetricOverdrive.h"
#include "ThirdParty/Custom/ParametricEQ/ParametricEQ.h"
#include "ThirdParty/Custom/NoiseGate/NoiseGate.h"
#include "ThirdParty/Strymon/BigSky/sky_banks.h"
#include "ThirdParty/Zoom/MS-70CDR/StonePha/stone_pha.h"

static int check_finite_bounded(const float *buf, int n, float limit) {
    for (int i = 0; i < n; i++) {
        if (!isfinite(buf[i]) || fabsf(buf[i]) > limit) {
            fprintf(stderr, "bad sample[%d] = %g (limit %g)\n", i, buf[i], limit);
            return 0;
        }
    }
    return 1;
}

static float rms_range(const float *buf, int start_frame, int num_frames) {
    double acc = 0.0;
    for (int i = 0; i < num_frames; i++) {
        float l = buf[2 * (start_frame + i)];
        float r = buf[2 * (start_frame + i) + 1];
        acc += (double)l * (double)l + (double)r * (double)r;
    }
    return (float)sqrt(acc / (double)(2 * num_frames));
}

static int test_ext_slots_model_and_conflicts(void) {
    PresetExtSlots_t ext;
    uint16_t default_ids[EXT_SLOTS_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0};

    if (sizeof(PresetExtSlots_t) != 64U) {
        fprintf(stderr, "PresetExtSlots_t size %zu != 64\n", sizeof(PresetExtSlots_t));
        return 1;
    }

    ExtSlotsInitDefault(&ext, default_ids);
    if (!ExtSlotsIsValid(&ext)) {
        fprintf(stderr, "default ext slots failed validation\n");
        return 2;
    }
    if (ext.flags & EXT_SLOTS_CONTAINER_CUSTOM) {
        fprintf(stderr, "default ext slots should not set CUSTOM flag\n");
        return 3;
    }

    /* Corrupt 1 bit and verify CRC rejects it */
    ext.slot[3].effect_id ^= 1U;
    if (ExtSlotsIsValid(&ext)) {
        fprintf(stderr, "corrupted ext slots erroneously passed CRC\n");
        return 4;
    }
    ext.slot[3].effect_id ^= 1U;
    if (!ExtSlotsIsValid(&ext)) {
        fprintf(stderr, "restored ext slots failed CRC\n");
        return 5;
    }

    /* Legacy conflict: slot 8 already has legacy REVB 0 (Room), so slot 7 cannot load legacy REVB 1 (Hall) */
    if (!ExtSlotsHasLegacyConflict(&ext, 7U, EXT_CAT_REVB, 1U)) {
        fprintf(stderr, "expected conflict for 2nd legacy REVB\n");
        return 6;
    }

    /* Native multi-instance: slot 7 CAN load FDN Plate (REVB 11) right next to legacy REVB 0 in slot 8! */
    if (ExtSlotsHasLegacyConflict(&ext, 7U, EXT_CAT_REVB, REVB_NATIVE_PLATE_ID)) {
        fprintf(stderr, "native FDN Plate should NOT conflict with legacy REVB\n");
        return 7;
    }

    /* Place 3 Reverbs in slots 6, 7, 8 (2x identical FDN Plate in consecutive blocks + FDN Shimmer) */
    ext.slot[6].category = EXT_CAT_REVB;
    ext.slot[6].effect_id = REVB_NATIVE_PLATE_ID;
    ext.slot[7].category = EXT_CAT_REVB;
    ext.slot[7].effect_id = REVB_NATIVE_PLATE_ID;
    ext.slot[8].category = EXT_CAT_REVB;
    ext.slot[8].effect_id = REVB_NATIVE_SHIMMER_ID;
    ExtSlotsRefreshFlagsAndCrc(&ext);

    if (!ExtSlotsIsValid(&ext) || !(ext.flags & EXT_SLOTS_CONTAINER_CUSTOM)) {
        fprintf(stderr, "3-reverb custom config failed validation\n");
        return 8;
    }
    if (ExtSlotsHasLegacyConflict(&ext, 6U, EXT_CAT_REVB, REVB_NATIVE_PLATE_ID) ||
        ExtSlotsHasLegacyConflict(&ext, 7U, EXT_CAT_REVB, REVB_NATIVE_PLATE_ID) ||
        ExtSlotsHasLegacyConflict(&ext, 8U, EXT_CAT_REVB, REVB_NATIVE_SHIMMER_ID)) {
        fprintf(stderr, "3 native reverbs reported spurious conflict\n");
        return 9;
    }

    /* Check CPU estimate is well below 92% for 3 reverbs + AMP + CAB */
    uint8_t on_mask[EXT_SLOTS_COUNT] = {0, 0, 1, 0, 1, 0, 1, 1, 1};
    uint16_t cpu = ExtSlotsEstimateTotalCpuPct(&ext, on_mask);
    if (cpu == 0U || cpu > EXT_SLOTS_MAX_CPU_PCT) {
        fprintf(stderr, "unexpected CPU estimate %u%%\n", cpu);
        return 10;
    }

    /* Check 2x identical Stone Pha in consecutive blocks (slots 0 and 1) */
    ext.slot[0].category = EXT_CAT_FX3;
    ext.slot[0].effect_id = FX3_NATIVE_STONE_PHA_ID;
    ext.slot[1].category = EXT_CAT_FX3;
    ext.slot[1].effect_id = FX3_NATIVE_STONE_PHA_ID;
    ExtSlotsRefreshFlagsAndCrc(&ext);
    if (ExtSlotsHasLegacyConflict(&ext, 0U, EXT_CAT_FX3, FX3_NATIVE_STONE_PHA_ID) ||
        ExtSlotsHasLegacyConflict(&ext, 1U, EXT_CAT_FX3, FX3_NATIVE_STONE_PHA_ID)) {
        fprintf(stderr, "2x consecutive Stone Pha reported spurious conflict\n");
        return 11;
    }

    /* Legacy clone conflict across FX1 and AMP */
    ExtSlotsInitDefault(&ext, default_ids);
    ext.slot[0].effect_id = 55U; /* FX1 Sound Clone 1 */
    ExtSlotsRefreshFlagsAndCrc(&ext);
    if (!ExtSlotsHasLegacyConflict(&ext, 2U, EXT_CAT_AMP, 56U)) {
        fprintf(stderr, "expected conflict for 2nd legacy Sound Clone\n");
        return 12;
    }
    /* Native OD (61), Poly Whammy (60/31), and Stone Pha (62) must NOT be treated as legacy clones */
    if (ExtSlotsHasLegacyConflict(&ext, 1U, EXT_CAT_FX2, FX2_NATIVE_OD_ID) ||
        ExtSlotsHasLegacyConflict(&ext, 1U, EXT_CAT_FX2, FX2_NATIVE_POLY_WHAMMY_ID) ||
        ExtSlotsHasLegacyConflict(&ext, 1U, EXT_CAT_FX2, FX2_NATIVE_STONE_PHA_ID) ||
        ExtSlotsHasLegacyConflict(&ext, 0U, EXT_CAT_FX1, FX1_NATIVE_STONE_PHA_ID) ||
        ExtSlotsHasLegacyConflict(&ext, 2U, EXT_CAT_FX3, FX3_NATIVE_POLY_WHAMMY_ID)) {
        fprintf(stderr, "Native OD / Poly Whammy / Stone Pha must not conflict with legacy Clone\n");
        return 13;
    }

    return 0;
}

static int test_dynamic_arena_allocator(void) {
    static uint8_t reg0[4096] __attribute__((aligned(8)));
    static uint8_t reg1[8192] __attribute__((aligned(8)));
    NativeArena_t arena;

    NativeArenaReset(&arena);
    if (!NativeArenaAddRegion(&arena, reg0, sizeof(reg0), 0xFFU)) return 20;
    if (!NativeArenaAddRegion(&arena, reg1, sizeof(reg1), EXT_CAT_REVB)) return 21;

    void *p1 = NativeArenaAlloc(&arena, 2000U, 8U);
    void *p2 = NativeArenaAlloc(&arena, 2000U, 8U);
    void *p3 = NativeArenaAlloc(&arena, 4096U, 8U);
    if (!p1 || !p2 || !p3) {
        fprintf(stderr, "arena alloc failed unexpectedly\n");
        return 22;
    }
    if (((uintptr_t)p1 & 7U) || ((uintptr_t)p2 & 7U) || ((uintptr_t)p3 & 7U)) {
        fprintf(stderr, "arena alloc not 8-byte aligned\n");
        return 23;
    }
    /* p3 must have come from reg1 (EXT_CAT_REVB), setting its reclaimed mask bit */
    if (!(arena.reclaimed_cat_mask & (1U << EXT_CAT_REVB))) {
        fprintf(stderr, "reclaimed_cat_mask missing REVB bit\n");
        return 24;
    }
    /* Oversized alloc must return NULL gracefully */
    if (NativeArenaAlloc(&arena, 65536U, 8U) != NULL) {
        fprintf(stderr, "oversized alloc should fail with NULL\n");
        return 25;
    }
    return 0;
}

static int test_two_identical_stone_pha_consecutive(void) {
    static uint8_t dtcm_mem[4096] __attribute__((aligned(8)));
    NativeArena_t dtcm;
    const EffectVTable_t *vt = NativeFxLookup(EXT_CAT_FX3, FX3_NATIVE_STONE_PHA_ID);
    const EffectVTable_t *vt_fx1 = NativeFxLookup(EXT_CAT_FX1, FX1_NATIVE_STONE_PHA_ID);
    const EffectVTable_t *vt_fx2 = NativeFxLookup(EXT_CAT_FX2, FX2_NATIVE_STONE_PHA_ID);
    const EffectVTable_t *vt_bp1 = NativeFxLookup(EXT_CAT_FX1, FX1_NATIVE_BARBER_PHA_ID);
    const EffectVTable_t *vt_bp2 = NativeFxLookup(EXT_CAT_FX2, FX2_NATIVE_BARBER_PHA_ID);
    const EffectVTable_t *vt_bp3 = NativeFxLookup(EXT_CAT_FX3, FX3_NATIVE_BARBER_PHA_ID);
    if (!vt || !vt_fx1 || !vt_fx2 || !vt_bp1 || !vt_bp2 || !vt_bp3) return 30;
    if (vt_fx1->init != vt->init || vt_fx1->process != vt->process ||
        vt_fx2->init != vt->init || vt_fx2->process != vt->process ||
        vt_bp1->init != vt_bp3->init || vt_bp2->process != vt_bp3->process) return 30;

    NativeArenaReset(&dtcm);
    NativeArenaAddRegion(&dtcm, dtcm_mem, sizeof(dtcm_mem), 0xFFU);

    void *st0 = NativeArenaAlloc(&dtcm, vt->dtcm_bytes, 8U);
    void *st1 = NativeArenaAlloc(&dtcm, vt->dtcm_bytes, 8U);
    if (!st0 || !st1 || st0 == st1) return 31;

    volatile uint16_t k0[15] = {80, 0, 255};
    volatile uint16_t k1[15] = {200, 1, 255};
    uint16_t tap = 500;
    uint8_t bypass = 0, sw = 1;

    vt->init(st0, NULL, 0U, k0, &tap);
    vt->init(st1, NULL, 0U, k1, &tap);

    const int N = 4096;
    const int BLK = 64;
    float *buf_chain = (float *)malloc((size_t)(2 * N) * sizeof(float));
    float *buf_single = (float *)malloc((size_t)(2 * N) * sizeof(float));
    if (!buf_chain || !buf_single) return 32;

    for (int i = 0; i < N; i++) {
        float s = 0.25f * sinf(2.0f * 3.14159265f * 660.0f * (float)i / 44100.0f);
        buf_chain[2 * i] = buf_chain[2 * i + 1] = s;
        buf_single[2 * i] = buf_single[2 * i + 1] = s;
    }

    /* Run single instance reference (st0 copy) vs 2x consecutive instances (st0 -> st1) */
    StonePhaState_t st0_ref;
    vt->init(&st0_ref, NULL, 0U, k0, &tap);

    for (int off = 0; off < N; off += BLK) {
        vt->process(&st0_ref, &buf_single[2 * off], (uint16_t)(2 * BLK), k0, &bypass, &sw, &tap, NULL);
        /* Consecutive blocks 0 -> 1 */
        vt->process(st0, &buf_chain[2 * off], (uint16_t)(2 * BLK), k0, &bypass, &sw, &tap, NULL);
        vt->process(st1, &buf_chain[2 * off], (uint16_t)(2 * BLK), k1, &bypass, &sw, &tap, NULL);
    }

    if (!check_finite_bounded(buf_chain, 2 * N, 10.0f)) return 33;

    /* Verify 2nd consecutive Stone Pha measurably processed the output of the 1st */
    double diff_energy = 0.0;
    for (int i = 512; i < N; i++) {
        double d = (double)buf_chain[2 * i] - (double)buf_single[2 * i];
        diff_energy += d * d;
    }
    if (diff_energy < 1.0) {
        fprintf(stderr, "2nd consecutive Stone Pha had negligible effect: %g\n", diff_energy);
        return 34;
    }

    free(buf_chain);
    free(buf_single);
    return 0;
}

static int test_three_simultaneous_reverbs_in_chain(void) {
    static uint8_t dtcm_mem[16384] __attribute__((aligned(8)));
    static uint8_t sdram_mem[512 * 1024] __attribute__((aligned(8)));
    NativeArena_t dtcm, sdram;

    const EffectVTable_t *vt_plate = NativeFxLookup(EXT_CAT_REVB, REVB_NATIVE_PLATE_ID);
    const EffectVTable_t *vt_shim  = NativeFxLookup(EXT_CAT_REVB, REVB_NATIVE_SHIMMER_ID);
    if (!vt_plate || !vt_shim) return 40;

    NativeArenaReset(&dtcm);
    NativeArenaReset(&sdram);
    NativeArenaAddRegion(&dtcm, dtcm_mem, sizeof(dtcm_mem), 0xFFU);
    NativeArenaAddRegion(&sdram, sdram_mem, sizeof(sdram_mem), 0xFFU);

    /* Allocate 3 independent reverb instances: Plate #1 -> Plate #2 (identical!) -> Shimmer #3 */
    void *dt[3], *sd[3];
    const EffectVTable_t *vts[3] = { vt_plate, vt_plate, vt_shim };
    for (int i = 0; i < 3; i++) {
        dt[i] = NativeArenaAlloc(&dtcm, vts[i]->dtcm_bytes, 8U);
        sd[i] = NativeArenaAlloc(&sdram, vts[i]->sdram_bytes, 8U);
        if (!dt[i] || !sd[i]) {
            fprintf(stderr, "failed to allocate reverb %d\n", i);
            return 41;
        }
    }

    volatile uint16_t k_plate1[15] = {120, 160, 100, 1}; /* Mix, Decay, Damp, Trail=On */
    volatile uint16_t k_plate2[15] = {110, 180, 80,  1};
    volatile uint16_t k_shim[15]   = {120, 40,  190, 140, 90, 1};
    volatile uint16_t *knobs[3]    = { k_plate1, k_plate2, k_shim };
    uint16_t tap = 500;
    uint8_t bypass = 0, sw = 1;

    for (int i = 0; i < 3; i++) {
        vts[i]->init(dt[i], sd[i], vts[i]->sdram_bytes, knobs[i], &tap);
    }

    const int N = 22050; /* 0.5 s */
    const int BLK = 64;
    float *buf = (float *)calloc((size_t)(2 * N), sizeof(float));
    if (!buf) return 42;

    /* Feed short 10 ms guitar-like burst at start, then silence */
    for (int i = 0; i < 441; i++) {
        float s = 0.5f * sinf(2.0f * 3.14159265f * 330.0f * (float)i / 44100.0f);
        buf[2 * i] = buf[2 * i + 1] = s;
    }

    for (int off = 0; off < N; off += BLK) {
        int cnt = (N - off < BLK) ? (N - off) : BLK;
        for (int r = 0; r < 3; r++) {
            vts[r]->process(dt[r], &buf[2 * off], (uint16_t)(2 * cnt), knobs[r], &bypass, &sw, &tap, NULL);
        }
    }

    if (!check_finite_bounded(buf, 2 * N, 10.0f)) return 43;

    /* Verify rich stereo reverb tail persists at 250..450 ms */
    float tail_rms = rms_range(buf, 11025, 8820);
    if (tail_rms < 0.005f || tail_rms > 2.0f) {
        fprintf(stderr, "unexpected 3-reverb tail RMS = %g\n", tail_rms);
        return 44;
    }

    /* Verify stereo spread (L != R in reverb tail) */
    double stereo_diff = 0.0;
    for (int i = 4410; i < 15000; i++) {
        double d = (double)buf[2 * i] - (double)buf[2 * i + 1];
        stereo_diff += d * d;
    }
    if (stereo_diff < 1e-4) {
        fprintf(stderr, "3-reverb tail lacks stereo spread: %g\n", stereo_diff);
        return 45;
    }

    /* Verify Trail mode when bypassed continues letting reverb decay cleanly */
    uint8_t sw_off = 0;
    float tail_blk[128];
    memset(tail_blk, 0, sizeof(tail_blk));
    vts[0]->process(dt[0], tail_blk, 128U, knobs[0], &bypass, &sw_off, &tap, NULL);
    if (!check_finite_bounded(tail_blk, 128, 10.0f) || rms_range(tail_blk, 0, 64) < 1e-5f) {
        fprintf(stderr, "reverb trail mode failed to preserve decaying tail\n");
        return 46;
    }

    free(buf);
    return 0;
}

static int test_two_consecutive_delays_and_other_native_fx(void) {
    static uint8_t dtcm_mem[8192] __attribute__((aligned(8)));
    static uint8_t sdram_mem[1024 * 1024] __attribute__((aligned(8)));
    NativeArena_t dtcm, sdram;

    const EffectVTable_t *vt_dly  = NativeFxLookup(EXT_CAT_DLY, DLY_NATIVE_TAPE_ID);
    const EffectVTable_t *vt_od   = NativeFxLookup(EXT_CAT_FX1, FX1_NATIVE_OD_ID);
    const EffectVTable_t *vt_pw1  = NativeFxLookup(EXT_CAT_FX1, FX1_NATIVE_POLY_WHAMMY_ID);
    const EffectVTable_t *vt_pw3  = NativeFxLookup(EXT_CAT_FX3, FX3_NATIVE_POLY_WHAMMY_ID);
    const EffectVTable_t *vt_peq  = NativeFxLookup(EXT_CAT_EQ,  EQ_NATIVE_PEQ_ID);
    const EffectVTable_t *vt_gate = NativeFxLookup(EXT_CAT_NR,  NR_NATIVE_GATE_ID);
    if (!vt_dly || !vt_od || !vt_pw1 || !vt_pw3 || !vt_peq || !vt_gate) return 50;

    NativeArenaReset(&dtcm);
    NativeArenaReset(&sdram);
    NativeArenaAddRegion(&dtcm, dtcm_mem, sizeof(dtcm_mem), 0xFFU);
    NativeArenaAddRegion(&sdram, sdram_mem, sizeof(sdram_mem), 0xFFU);

    /* 2x consecutive Dual Tape Delays + OD + PEQ + Gate */
    void *d0_dt = NativeArenaAlloc(&dtcm, vt_dly->dtcm_bytes, 8U);
    void *d0_sd = NativeArenaAlloc(&sdram, vt_dly->sdram_bytes, 8U);
    void *d1_dt = NativeArenaAlloc(&dtcm, vt_dly->dtcm_bytes, 8U);
    void *d1_sd = NativeArenaAlloc(&sdram, vt_dly->sdram_bytes, 8U);
    void *od_dt = NativeArenaAlloc(&dtcm, vt_od->dtcm_bytes, 8U);
    void *eq_dt = NativeArenaAlloc(&dtcm, vt_peq->dtcm_bytes, 8U);
    void *gt_dt = NativeArenaAlloc(&dtcm, vt_gate->dtcm_bytes, 8U);
    if (!d0_dt || !d0_sd || !d1_dt || !d1_sd || !od_dt || !eq_dt || !gt_dt) return 51;

    uint16_t tap = 500;
    uint8_t bypass = 0, sw = 1;
    volatile uint16_t kd0[15] = {180, 100, 15, 180, 20, 128, 0, 1}; /* ~78 ms */
    volatile uint16_t kd1[15] = {180, 100, 45, 160, 20, 200, 0, 1}; /* ~193 ms */
    volatile uint16_t kod[15] = {160, 150, 180};
    volatile uint16_t keq[15] = {128, 128, 190, 128, 128};
    volatile uint16_t kgt[15] = {200, 80};

    vt_dly->init(d0_dt, d0_sd, vt_dly->sdram_bytes, kd0, &tap);
    vt_dly->init(d1_dt, d1_sd, vt_dly->sdram_bytes, kd1, &tap);
    vt_od->init(od_dt, NULL, 0U, kod, &tap);
    vt_peq->init(eq_dt, NULL, 0U, keq, &tap);
    vt_gate->init(gt_dt, NULL, 0U, kgt, &tap);

    const int N = 22050;
    const int BLK = 64;
    float *buf = (float *)calloc((size_t)(2 * N), sizeof(float));
    if (!buf) return 52;

    /* Short click burst at t = 0 */
    for (int i = 0; i < 128; i++) {
        float s = 0.6f * sinf(2.0f * 3.14159265f * 880.0f * (float)i / 44100.0f);
        buf[2 * i] = buf[2 * i + 1] = s;
    }

    for (int off = 0; off < N; off += BLK) {
        int cnt = (N - off < BLK) ? (N - off) : BLK;
        vt_od->process(od_dt, &buf[2 * off], (uint16_t)(2 * cnt), kod, &bypass, &sw, &tap, NULL);
        vt_peq->process(eq_dt, &buf[2 * off], (uint16_t)(2 * cnt), keq, &bypass, &sw, &tap, NULL);
        vt_dly->process(d0_dt, &buf[2 * off], (uint16_t)(2 * cnt), kd0, &bypass, &sw, &tap, NULL);
        vt_dly->process(d1_dt, &buf[2 * off], (uint16_t)(2 * cnt), kd1, &bypass, &sw, &tap, NULL);
    }

    if (!check_finite_bounded(buf, 2 * N, 10.0f)) return 53;

    /* Verify delayed repeats appear well after the initial burst */
    float echo_rms = rms_range(buf, 3000, 15000);
    if (echo_rms < 0.01f) {
        fprintf(stderr, "2x consecutive tape delays produced too little echo: %g\n", echo_rms);
        return 54;
    }

    /* Verify Noise Gate attenuates tiny floor noise over ~300 ms */
    float noise_blk[128];
    for (int b = 0; b < 220; b++) {
        for (int i = 0; i < 128; i++) noise_blk[i] = 1e-4f * ((i & 1) ? 1.0f : -1.0f);
        vt_gate->process(gt_dt, noise_blk, 128U, kgt, &bypass, &sw, &tap, NULL);
    }
    if (rms_range(noise_blk, 0, 64) > 2e-5f) {
        fprintf(stderr, "noise gate failed to close on quiet floor: %g\n", rms_range(noise_blk, 0, 64));
        return 55;
    }

    free(buf);
    return 0;
}

static int test_sky_cloud(void) {
    const EffectVTable_t *vt = NativeFxLookup(EXT_CAT_REVB, REVB_NATIVE_SKY_CLOUD_ID);
    if (!vt || !ExtEffectIsNative(EXT_CAT_REVB, REVB_NATIVE_SKY_CLOUD_ID)) return 80;
    void *state = malloc(vt->dtcm_bytes);
    void *memory = malloc(vt->sdram_bytes);
    if (!state || !memory) return 81;
    memset(memory, 0xff, vt->sdram_bytes);
    uint16_t k[8] = {255,255,96,127,219,173,122,1};
    uint8_t enabled = 1;
    float buf[128];
    double energy = 0, stereo = 0;
    vt->init(state, memory, vt->sdram_bytes, k, NULL);
    for (unsigned block = 0; block < 5200; block++) {
        memset(buf, 0, sizeof buf);
        if (!block) buf[0] = buf[1] = .25f;
        if (block == 20) enabled = 0; /* Trail must pass the pending 100 ms delay. */
        vt->process(state, buf, 128, k, NULL, &enabled, NULL, NULL);
        for (int j = 0; j < 128; j += 2) {
            if (!isfinite(buf[j]) || !isfinite(buf[j+1])) return 82;
            if (block < 68 && (buf[j] != 0 || buf[j+1] != 0)) return 83;
            if (block > 100) {
                energy += buf[j]*buf[j];
                stereo += fabsf(buf[j]-buf[j+1]);
            }
        }
    }
    if (!(energy > 1e-10 && stereo > 1e-6)) return 84;
    k[7] = 0;
    for (int i = 0; i < 128; i++) buf[i] = i / 256.f;
    vt->process(state, buf, 128, k, NULL, &enabled, NULL, NULL);
    for (int i = 0; i < 128; i++) if (buf[i] != i / 256.f) return 85;
    enabled = 1;
    memset(buf, 0, sizeof buf);
    for (int i = 0; i < 500; i++) {
        k[1] = i & 255;
        k[2] = 255 - k[1];
        vt->process(state, buf, 128, k, NULL, &enabled, NULL, NULL);
        for (int j = 0; j < 128; ++j) if (buf[j] != 0) return 86;
    }
    free(state);
    free(memory);
    return 0;
}

static int test_sky_banks(void) {
    static const uint16_t limits[][8] = {
        {255,255,255,17,17,1}, {255,255,255,6,2,127,1},
        {255,255,255,27,28,18,2,1}, {255,255,1,100,24}, {255,255,255,1}
    };
    for (unsigned id = REVB_NATIVE_SKY_FIRST; id <= REVB_NATIVE_SKY_LAST; ++id) {
        const EffectVTable_t *vt = NativeFxLookup(EXT_CAT_REVB, id);
        if (!vt || !ExtEffectIsNative(EXT_CAT_REVB,id) || vt->sdram_bytes > SKY_MAX_BYTES)
            return 90;
        void *s = malloc(vt->dtcm_bytes);
        void *m = malloc(vt->sdram_bytes);
        if (!s || !m) return 91;
        memset(m, 0xff, vt->sdram_bytes);
        uint16_t k[8];
        memcpy(k, limits[id == MODEL_SKY_BLOOM ? 0 : id == MODEL_SKY_CHORALE ? 1 : id == MODEL_SKY_SHIMMER ? 2 : id == MODEL_SKY_SWELL ? 4 : 3], sizeof k);
        vt->init(s, m, vt->sdram_bytes-1, k, NULL);
        if (sky_banks_ok(s)) return 92;
        vt->init(s, m, vt->sdram_bytes, k, NULL);
        float buf[128];
        double energy = 0;
        uint8_t enabled = 1;
        for (int b = 0; b < 4096; ++b) {
            memset(buf, 0, sizeof buf);
            if (b < 100) buf[0] = .125f;
            if (b == 128) enabled = 0;
            if (b == 768) {
                enabled = 1;
                k[1] = 0;
                if (id == MODEL_SKY_SHIMMER) { k[3] = 14; k[4] = 0; k[6] = 1; }
            }
            vt->process(s, buf, 128, k, NULL, &enabled, NULL, NULL);
            if (!sky_banks_ok(s)) { fprintf(stderr, "REVB %u stopped at %d\n",id,b); return 93; }
            for (int j = 0; j < 128; ++j) {
                if (!isfinite(buf[j])) return 94;
                if (b > 128 && b < 768) energy += buf[j]*buf[j];
            }
        }
        if (!(energy > 1e-14)) { fprintf(stderr, "Silent REVB %u\n", id); return 95; }
        enabled = 0;
        k[id == MODEL_SKY_BLOOM ? 5 : id == MODEL_SKY_CHORALE ? 6 : id == MODEL_SKY_SHIMMER ? 7 : id == MODEL_SKY_SWELL ? 3 : 2] = 0;
        buf[0] = .375f;
        vt->process(s, buf, 128, k, NULL, &enabled, NULL, NULL);
        if (buf[0] != .375f) return 96;
        enabled = 1;
        memset(buf, 0, sizeof buf);
        vt->process(s, buf, 128, k, NULL, &enabled, NULL, NULL);
        for (int j = 0; j < 128; ++j) if (buf[j] != 0.f) return 97;
        free(m);
        free(s);
    }
    return 0;
}

#include "ThirdParty/Strymon/Shared/strymon.h"
#if ASTRA_FX2_COUNT || ASTRA_FX3_COUNT || ASTRA_DLY_COUNT || USE_FLINT_SPRING || USE_FLINT_PLATE || USE_FLINT_HALL
static int test_astra(unsigned block, unsigned id, unsigned code) {
    const EffectVTable_t *vt = NativeFxLookup(block, id);
    if (!vt || !ExtEffectIsNative(block,id)) return 101;
    void *s = malloc(vt->dtcm_bytes);
    void *m = malloc(vt->sdram_bytes);
    if (!s || !m) return 102;
    uint16_t k[15] = {106,114,128,96,1,54,0,124,111,120,128,0,0,1};
    uint16_t tempo = 450;
    vt->init(s,m,vt->sdram_bytes-1,k,&tempo);
    if (astra_ok(s)) return 103;
    for (unsigned mode=0; mode<(block==7?3u:1u); ++mode) {
        memset(m,0xff,vt->sdram_bytes);
        k[6]=mode;
        k[12]=0;
        vt->init(s,m,vt->sdram_bytes,k,&tempo);
        double energy=0, diff=0;
        for(int b=0;b<512;++b) {
            uint8_t on=b<420 || b>=480;
            if (b==180) { k[0]=255-k[0]; k[12]=1; }
            float buf[128], ref[128];
            for(int j=0;j<128;++j) ref[j]=buf[j]=.12f*sinf(.025f*(128*b+j));
            vt->process(s,buf,128,k,NULL,&on,&tempo,NULL);
            if(!astra_ok(s)) { fprintf(stderr,"Astra %x mode %u block %d\n",code,mode,b); return 104; }
            for(int j=0;j<128;++j) {
                if(!isfinite(buf[j])) return 105;
                if(on && b>32) {
                    energy+=buf[j]*buf[j];
                    diff+=(buf[j]-ref[j])*(buf[j]-ref[j]);
                }
            }
        }
        if(!(energy>1e-8 && diff>1e-8)) { fprintf(stderr,"Silent or bypassed %x\n",code); return 106; }
    }
    free(s); free(m);
    return 0;
}
#endif
int main(void) {
#define CHECK_ASTRA(key,b,i,code,bytes,cost) {int err=test_astra(b,i,code);if(err)return err;}
    ASTRA_MODELS(CHECK_ASTRA)
#undef CHECK_ASTRA
    int rc;
    if (USE_SKY_CLOUD && (rc = test_sky_cloud()) != 0) return rc;
    if ((rc = test_sky_banks()) != 0) return rc;
    if ((rc = test_ext_slots_model_and_conflicts()) != 0) return rc;
    if ((rc = test_dynamic_arena_allocator()) != 0) return rc;
    if ((rc = test_two_identical_stone_pha_consecutive()) != 0) return rc;
    if ((rc = test_three_simultaneous_reverbs_in_chain()) != 0) return rc;
    if ((rc = test_two_consecutive_delays_and_other_native_fx()) != 0) return rc;
    printf("EXT_SLOTS_ALL_OK\n");
    return 0;
}
"""


class TestExtSlotsAndNativeFX(unittest.TestCase):
    def test_any_effect_in_any_block_end_to_end(self):
        cc = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        if not cc:
            self.skipTest("No host C compiler found")

        with tempfile.TemporaryDirectory() as tmpdir:
            tmp = Path(tmpdir)
            harness_c = tmp / "test_ext_slots_harness.c"
            binary = tmp / "test_ext_slots_harness"
            harness_c.write_text(C_HARNESS, encoding="utf-8")

            cmd = [
                cc,
                "-O2",
                "-std=c99",
                "-Wall",
                "-Wextra",
                "-DNATIVE_FX_HOST_TEST",
                "-DSTONE_PHA_HOST_TEST",
                "-DPOLY_WHAMMY_HOST_TEST",
                f"-I{EFFECTS_DIR}",
                str(harness_c),
                "-ffp-contract=off",
                *[str(EFFECTS_DIR / "ThirdParty/Strymon" / name) for name in
                  (EFFECTS_DIR / "ThirdParty/Strymon/Shared/generated/sources.mk").read_text().split(":=")[1].split()],
                str(NATIVE_DIR / "native_arena.c"),
                str(EFFECTS_DIR / "ThirdParty/Custom/FDNReverb/FDNReverb.c"),
                str(EFFECTS_DIR / "ThirdParty/Custom/DualTapeDelay/DualTapeDelay.c"),
                str(EFFECTS_DIR / "ThirdParty/Custom/AsymmetricOverdrive/AsymmetricOverdrive.c"),
                str(EFFECTS_DIR / "ThirdParty/Custom/ParametricEQ/ParametricEQ.c"),
                str(EFFECTS_DIR / "ThirdParty/Custom/NoiseGate/NoiseGate.c"),
                str(EFFECTS_DIR / "ThirdParty/Strymon/BigSky" / "sky_cloud.c"),
                str(EFFECTS_DIR / "ThirdParty/Strymon/BigSky" / "sky_banks.c"),
                str(NATIVE_DIR / "native_fx_registry.c"),
                str(STONE_DIR / "StonePha/stone_pha.c"),
                str(STONE_DIR / "RackComp/zoom_rack_comp.c"),
                str(STONE_DIR / "Vibrato/zoom_vibrato.c"),
                str(STONE_DIR / "PitchShft/zoom_pitch_shft.c"),
                str(STONE_DIR / "LoFiDelay/zoom_lofi_delay.c"),
                str(EFFECTS_DIR / "ThirdParty/Custom/PolyWhammy/poly_whammy.c"),
                str(EFFECTS_DIR / "ThirdParty/Custom/DualBarberpolePhaser/barber_pha.c"),
                "-lm",
                "-o",
                str(binary),
            ]
            res = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(res.returncode, 0, f"Compile failed:\n{res.stderr}")

            run = subprocess.run([str(binary)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, f"Harness failed (rc={run.returncode}):\n{run.stderr}\n{run.stdout}")
            self.assertIn("EXT_SLOTS_ALL_OK", run.stdout)


if __name__ == "__main__":
    unittest.main()
