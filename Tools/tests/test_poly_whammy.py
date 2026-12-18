"""Host C DSP accuracy & stress tests for Poly Whammy polyphonic pitch shifter."""

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
CUSTOM_DIR = REPO_ROOT / "Components" / "Effects" / "ThirdParty/Custom/PolyWhammy"

C_TEST_HARNESS = r'''
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "poly_whammy.h"

#define SR 44100.0
#define BLK 64U
#define PI 3.14159265358979323846

static PolyWhammyState_t g_st1, g_st2;
static PolyWhammySdram_t g_sd1, g_sd2;

static void fill_knobs(uint16_t k[7], uint16_t pos, uint16_t shift, uint16_t heel,
                       uint16_t detune, uint16_t mix, uint16_t tone, uint16_t level)
{
    k[0] = pos;
    k[1] = shift;
    k[2] = heel;
    k[3] = detune;
    k[4] = mix;
    k[5] = tone;
    k[6] = level;
}

/* Goertzel / DFT magnitude at exact frequency f_hz on Hann-windowed signal */
static double dft_mag_at(const float *x, int n, double f_hz)
{
    double re = 0.0, im = 0.0;
    double w_sum = 0.0;
    double w0 = 2.0 * PI * f_hz / SR;
    for (int i = 0; i < n; i++)
    {
        double win = 0.5 * (1.0 - cos(2.0 * PI * (double)i / (double)n));
        double v = (double)x[i] * win;
        re += v * cos(w0 * (double)i);
        im -= v * sin(w0 * (double)i);
        w_sum += win;
    }
    return 2.0 * hypot(re, im) / w_sum;
}

/* Coarse-to-fine peak frequency finder in [f_min, f_max] */
static double find_peak_freq(const float *x, int n, double f_min, double f_max, double *out_mag)
{
    double best_f = f_min;
    double best_m = -1.0;
    double step = SR / (double)n; /* ~2.7 Hz for N=16384 */
    for (double f = f_min; f <= f_max; f += step * 0.5)
    {
        double m = dft_mag_at(x, n, f);
        if (m > best_m)
        {
            best_m = m;
            best_f = f;
        }
    }
    /* Fine parabolic / golden refinement around best_f */
    double lo = best_f - step, hi = best_f + step;
    for (double f = lo; f <= hi; f += 0.25)
    {
        double m = dft_mag_at(x, n, f);
        if (m > best_m)
        {
            best_m = m;
            best_f = f;
        }
    }
    if (out_mag) *out_mag = best_m;
    return best_f;
}

static double calc_rms(const float *x, int n)
{
    double s = 0.0;
    for (int i = 0; i < n; i++)
    {
        assert(isfinite(x[i]));
        s += (double)x[i] * (double)x[i];
    }
    return sqrt(s / (double)n);
}

static void run_sine_test(double f_in, int shift_st, double expected_f)
{
    uint16_t k[7];
    uint8_t sw = 1U;
    uint16_t tap = 120U;
    fill_knobs(k, 255U, (uint16_t)(POLY_WHAMMY_SHIFT_ZERO + shift_st), POLY_WHAMMY_SHIFT_ZERO,
               128U, 255U, 255U, 128U);
    poly_whammy_init(&g_st1, &g_sd1, sizeof(g_sd1), k, &tap);

    const int total = 24576; /* ~0.55 s */
    const int skip  = 8192;  /* discard initial transient/warmup */
    const int eval  = total - skip; /* 16384 samples */
    float *out = (float *)calloc((size_t)total, sizeof(float));
    assert(out != NULL);

    float blk[2 * BLK];
    for (int off = 0; off < total; off += (int)BLK)
    {
        for (uint16_t i = 0; i < BLK; i++)
        {
            float s = 0.5f * sinf((float)(2.0 * PI * f_in * (double)(off + (int)i) / SR));
            blk[2U * i]      = s;
            blk[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, blk, (uint16_t)(2U * BLK), k, NULL, &sw, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++)
        {
            assert(isfinite(blk[2U * i]));
            out[off + (int)i] = blk[2U * i];
        }
    }

    double rms = calc_rms(out + skip, eval);
    double peak_mag = 0.0;
    double peak_f = find_peak_freq(out + skip, eval, 60.0, 3500.0, &peak_mag);
    double err_pct = fabs(peak_f - expected_f) / expected_f * 100.0;
    double purity = (peak_mag * 0.70710678) / (rms + 1e-12);

    printf("  sine %6.1f Hz shift %+3d st -> peak=%7.2f Hz (exp %7.2f Hz, err=%.3f%%), rms=%.3f, purity=%.3f\n",
           f_in, shift_st, peak_f, expected_f, err_pct, rms, purity);

    assert(rms > 0.20 && rms < 0.50);
    assert(err_pct < 0.6);
    assert(purity > 0.85);
    free(out);
}

static void run_chord_test(int shift_st)
{
    /* E major triad on guitar: E3 (164.81), G#3 (207.65), B3 (246.94) */
    const double freqs[3] = { 164.8138, 207.6523, 246.9417 };
    double ratio = pow(2.0, (double)shift_st / 12.0);
    uint16_t k[7];
    uint8_t sw = 1U;
    uint16_t tap = 120U;
    fill_knobs(k, 255U, (uint16_t)(POLY_WHAMMY_SHIFT_ZERO + shift_st), POLY_WHAMMY_SHIFT_ZERO,
               128U, 255U, 255U, 128U);
    poly_whammy_init(&g_st1, &g_sd1, sizeof(g_sd1), k, &tap);

    const int total = 24576;
    const int skip  = 8192;
    const int eval  = total - skip;
    float *out = (float *)calloc((size_t)total, sizeof(float));
    assert(out != NULL);

    float blk[2 * BLK];
    for (int off = 0; off < total; off += (int)BLK)
    {
        for (uint16_t i = 0; i < BLK; i++)
        {
            double t = (double)(off + (int)i) / SR;
            float s = 0.25f * (float)(sin(2.0 * PI * freqs[0] * t) +
                                      sin(2.0 * PI * freqs[1] * t) +
                                      sin(2.0 * PI * freqs[2] * t));
            blk[2U * i]      = s;
            blk[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, blk, (uint16_t)(2U * BLK), k, NULL, &sw, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++)
        {
            assert(isfinite(blk[2U * i]));
            out[off + (int)i] = blk[2U * i];
        }
    }

    double rms = calc_rms(out + skip, eval);
    printf("  chord E-maj shift %+3d st (rms=%.3f):", shift_st, rms);
    assert(rms > 0.15 && rms < 0.50);

    for (int v = 0; v < 3; v++)
    {
        double target = freqs[v] * ratio;
        double mag = 0.0;
        double found = find_peak_freq(out + skip, eval, target * 0.92, target * 1.08, &mag);
        double err_pct = fabs(found - target) / target * 100.0;
        printf(" v%d=%.1fHz(exp %.1f,mag=%.3f)", v, found, target, mag);
        assert(err_pct < 0.8);
        assert(mag > 0.12);
    }
    /* Check off-chord midpoint noise floor is much lower than chord voices */
    double floor_f = (freqs[0] + freqs[1]) * 0.5 * ratio;
    double floor_mag = dft_mag_at(out + skip, eval, floor_f);
    printf(" floor=%.4f\n", floor_mag);
    assert(floor_mag < 0.04);
    free(out);
}

static void run_latency_test(void)
{
    uint16_t k[7];
    uint8_t sw = 1U;
    uint16_t tap = 120U;
    fill_knobs(k, 255U, POLY_WHAMMY_SHIFT_ZERO, POLY_WHAMMY_SHIFT_ZERO,
               128U, 255U, 255U, 128U);
    poly_whammy_init(&g_st1, &g_sd1, sizeof(g_sd1), k, &tap);

    const int total = 8192;
    const int pulse_pos = 4096;
    float *out = (float *)calloc((size_t)total, sizeof(float));
    assert(out != NULL);

    float blk[2 * BLK];
    for (int off = 0; off < total; off += (int)BLK)
    {
        for (uint16_t i = 0; i < BLK; i++)
        {
            int idx = off + (int)i;
            /* Short 16-sample raised-cosine burst centered at pulse_pos */
            float s = 0.0f;
            int d = idx - pulse_pos;
            if (d >= -8 && d <= 8)
            {
                s = 0.8f * 0.5f * (1.0f + cosf((float)(PI * (double)d / 8.0)));
            }
            blk[2U * i]      = s;
            blk[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, blk, (uint16_t)(2U * BLK), k, NULL, &sw, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++)
        {
            out[off + (int)i] = blk[2U * i];
        }
    }

    int peak_idx = pulse_pos;
    float peak_val = 0.0f;
    for (int i = pulse_pos; i < pulse_pos + 2048; i++)
    {
        if (fabsf(out[i]) > peak_val)
        {
            peak_val = fabsf(out[i]);
            peak_idx = i;
        }
    }
    double latency_ms = (double)(peak_idx - pulse_pos) * 1000.0 / SR;
    printf("  unison impulse latency: %d samples (%.2f ms), peak=%.3f\n",
           peak_idx - pulse_pos, latency_ms, peak_val);
    assert(peak_val > 0.35f);
    assert(latency_ms > 2.0 && latency_ms < 16.0);
    free(out);
}

static void run_whammy_sweep_and_dive_test(void)
{
    uint16_t k[7];
    uint8_t sw = 1U;
    uint16_t tap = 120U;

    /* 1. Continuous Whammy sweep 0 -> +12 st */
    fill_knobs(k, 0U, (uint16_t)(POLY_WHAMMY_SHIFT_ZERO + 12U), POLY_WHAMMY_SHIFT_ZERO,
               128U, 255U, 255U, 128U);
    poly_whammy_init(&g_st1, &g_sd1, sizeof(g_sd1), k, &tap);

    const int sweep_blocks = 350; /* ~0.5 s */
    const int hold_blocks  = 256;
    const int total = (sweep_blocks + hold_blocks) * (int)BLK;
    float *out = (float *)calloc((size_t)total, sizeof(float));
    assert(out != NULL);

    float blk[2 * BLK];
    float prev_s = 0.0f;
    float max_step = 0.0f;
    int max_b = -1, max_i = -1;
    for (int b = 0; b < sweep_blocks + hold_blocks; b++)
    {
        if (b < sweep_blocks)
        {
            k[0] = (uint16_t)((b * 255) / sweep_blocks);
        }
        else
        {
            k[0] = 255U;
        }
        for (uint16_t i = 0; i < BLK; i++)
        {
            int idx = b * (int)BLK + (int)i;
            float s = 0.4f * sinf((float)(2.0 * PI * 330.0 * (double)idx / SR));
            blk[2U * i]      = s;
            blk[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, blk, (uint16_t)(2U * BLK), k, NULL, &sw, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++)
        {
            float y = blk[2U * i];
            assert(isfinite(y));
            float diff = fabsf(y - prev_s);
            if (b > 10 && diff > max_step) { max_step = diff; max_b = b; max_i = (int)i; }
            prev_s = y;
            out[b * (int)BLK + (int)i] = y;
        }
    }
    double hold_mag = 0.0;
    double hold_f = find_peak_freq(out + sweep_blocks * (int)BLK + 2048, 12288, 500.0, 800.0, &hold_mag);
    printf("  whammy sweep 330->660 Hz: final=%.2f Hz (mag=%.3f), max_step=%.4f at b=%d i=%d (y=%.4f prev=%.4f)\n",
           hold_f, hold_mag, max_step, max_b, max_i,
           max_b >= 0 ? out[max_b * (int)BLK + max_i] : 0.0f,
           max_b >= 0 ? out[max_b * (int)BLK + max_i - 1] : 0.0f);
    assert(fabs(hold_f - 660.0) < 4.0);
    assert(max_step < 0.25f);
    free(out);

    /* 2. Dive Bomb: Position 0% (unison) -> 50% (-24 st) -> 100% (smooth mute) */
    fill_knobs(k, 0U, POLY_WHAMMY_SHIFT_DIVE, POLY_WHAMMY_SHIFT_ZERO,
               128U, 255U, 255U, 128U);
    poly_whammy_init(&g_st1, &g_sd1, sizeof(g_sd1), k, &tap);

    const int seg = 16384;
    float *seg_buf = (float *)calloc((size_t)seg, sizeof(float));
    assert(seg_buf != NULL);

    /* Phase A: Heel (pos=0) -> ~440 Hz */
    for (int off = 0; off < seg; off += (int)BLK)
    {
        for (uint16_t i = 0; i < BLK; i++)
        {
            float s = 0.5f * sinf((float)(2.0 * PI * 440.0 * (double)(off + (int)i) / SR));
            blk[2U * i] = s; blk[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, blk, (uint16_t)(2U * BLK), k, NULL, &sw, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++) seg_buf[off + (int)i] = blk[2U * i];
    }
    double f_heel = find_peak_freq(seg_buf + 4096, 12288, 300.0, 600.0, NULL);

    /* Phase B: Mid-dive (pos=128) -> ~-24 st (~110 Hz) */
    k[0] = 128U;
    for (int off = 0; off < seg; off += (int)BLK)
    {
        for (uint16_t i = 0; i < BLK; i++)
        {
            float s = 0.5f * sinf((float)(2.0 * PI * 440.0 * (double)(seg + off + (int)i) / SR));
            blk[2U * i] = s; blk[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, blk, (uint16_t)(2U * BLK), k, NULL, &sw, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++) seg_buf[off + (int)i] = blk[2U * i];
    }
    double f_mid = find_peak_freq(seg_buf + 4096, 12288, 70.0, 180.0, NULL);
    double rms_mid = calc_rms(seg_buf + 4096, 12288);

    /* Phase C: Toe down (pos=255) -> smooth fade to silence */
    k[0] = 255U;
    for (int off = 0; off < seg; off += (int)BLK)
    {
        for (uint16_t i = 0; i < BLK; i++)
        {
            float s = 0.5f * sinf((float)(2.0 * PI * 440.0 * (double)(2 * seg + off + (int)i) / SR));
            blk[2U * i] = s; blk[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, blk, (uint16_t)(2U * BLK), k, NULL, &sw, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++) seg_buf[off + (int)i] = blk[2U * i];
    }
    double rms_toe = calc_rms(seg_buf + 8192, 8192);
    printf("  dive bomb: heel=%.1f Hz, mid=%.1f Hz (rms=%.3f), toe_rms=%.6f\n",
           f_heel, f_mid, rms_mid, rms_toe);
    assert(fabs(f_heel - 440.0) < 3.0);
    assert(f_mid > 95.0 && f_mid < 125.0 && rms_mid > 0.15);
    assert(rms_toe < 1.0e-3);
    free(seg_buf);
}

static void run_bypass_and_dual_instance_test(void)
{
    uint16_t k1[7], k2[7];
    uint8_t sw_off = 0U, sw_on = 1U;
    uint16_t tap = 120U;
    fill_knobs(k1, 255U, (uint16_t)(POLY_WHAMMY_SHIFT_ZERO + 12U), POLY_WHAMMY_SHIFT_ZERO,
               128U, 255U, 255U, 128U);
    fill_knobs(k2, 255U, (uint16_t)(POLY_WHAMMY_SHIFT_ZERO - 12U), POLY_WHAMMY_SHIFT_ZERO,
               128U, 255U, 255U, 128U);
    poly_whammy_init(&g_st1, &g_sd1, sizeof(g_sd1), k1, &tap);
    poly_whammy_init(&g_st2, &g_sd2, sizeof(g_sd2), k2, &tap);

    /* Bit-exact bypass */
    float b1[2 * BLK], b2[2 * BLK], ref[2 * BLK];
    for (uint16_t i = 0; i < 2U * BLK; i++)
    {
        b1[i] = ref[i] = 0.25f * sinf(0.1f * (float)i);
    }
    poly_whammy_process(&g_st1, b1, (uint16_t)(2U * BLK), k1, NULL, &sw_off, &tap, NULL);
    for (uint16_t i = 0; i < 2U * BLK; i++)
    {
        assert(b1[i] == ref[i]);
    }

    /* Concurrent dual-instance isolation (+12 st & -12 st in parallel) */
    const int total = 20480;
    const int skip = 8192;
    float *o1 = (float *)calloc((size_t)total, sizeof(float));
    float *o2 = (float *)calloc((size_t)total, sizeof(float));
    for (int off = 0; off < total; off += (int)BLK)
    {
        for (uint16_t i = 0; i < BLK; i++)
        {
            float s = 0.5f * sinf((float)(2.0 * PI * 440.0 * (double)(off + (int)i) / SR));
            b1[2U * i] = b1[2U * i + 1U] = s;
            b2[2U * i] = b2[2U * i + 1U] = s;
        }
        poly_whammy_process(&g_st1, b1, (uint16_t)(2U * BLK), k1, NULL, &sw_on, &tap, NULL);
        poly_whammy_process(&g_st2, b2, (uint16_t)(2U * BLK), k2, NULL, &sw_on, &tap, NULL);
        for (uint16_t i = 0; i < BLK; i++)
        {
            o1[off + (int)i] = b1[2U * i];
            o2[off + (int)i] = b2[2U * i];
        }
    }
    double f1 = find_peak_freq(o1 + skip, total - skip, 700.0, 1050.0, NULL);
    double f2 = find_peak_freq(o2 + skip, total - skip, 150.0, 300.0, NULL);
    printf("  dual-instance isolation: inst1=%.1f Hz (exp 880), inst2=%.1f Hz (exp 220)\n", f1, f2);
    assert(fabs(f1 - 880.0) < 4.0);
    assert(fabs(f2 - 220.0) < 2.0);
    free(o1);
    free(o2);
}

int main(void)
{
    printf("Running Poly Whammy DSP verification...\n");
    run_latency_test();
    run_sine_test(440.0,   0,  440.0);
    run_sine_test(440.0,  -6,  440.0 * pow(2.0, -6.0 / 12.0));
    run_sine_test(440.0,  +6,  440.0 * pow(2.0, +6.0 / 12.0));
    run_sine_test(440.0, +12,  880.0);
    run_sine_test(440.0, +24, 1760.0);
    run_sine_test(440.0, -12,  220.0);
    run_sine_test(440.0, -24,  110.0);
    run_chord_test(-6);
    run_chord_test(+6);
    run_chord_test(+12);
    run_chord_test(-12);
    run_chord_test(+24);
    run_whammy_sweep_and_dive_test();
    run_bypass_and_dual_instance_test();
    printf("ALL Poly Whammy DSP tests PASSED!\n");
    return 0;
}
'''


class TestPolyWhammyDSP(unittest.TestCase):
    def test_poly_whammy_dsp(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if cc is None:
            self.skipTest("No host C compiler available")

        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "test_poly_whammy.c"
            exe = Path(tmp) / "test_poly_whammy"
            src.write_text(C_TEST_HARNESS, encoding="utf-8")

            cmd = [
                cc,
                "-std=c99",
                "-O2",
                "-Wall",
                "-Wextra",
                "-DPOLY_WHAMMY_HOST_TEST",
                f"-I{CUSTOM_DIR}",
                str(CUSTOM_DIR / "poly_whammy.c"),
                str(src),
                "-lm",
                "-o",
                str(exe),
            ]
            res = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(
                res.returncode,
                0,
                f"Compile failed:\nSTDOUT:\n{res.stdout}\nSTDERR:\n{res.stderr}",
            )

            run = subprocess.run([str(exe)], capture_output=True, text=True)
            print(run.stdout)
            self.assertEqual(
                run.returncode,
                0,
                f"Test execution failed:\nSTDOUT:\n{run.stdout}\nSTDERR:\n{run.stderr}",
            )


if __name__ == "__main__":
    unittest.main()
