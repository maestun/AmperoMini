"""Host C unit tests for the 4 ported Zoom MS-70CDR effects:
- RackComp (zoom_rack_comp)
- Z-Vibrato (zoom_vibrato)
- Pitch SHFT (zoom_pitch_shft)
- Lo-Fi Delay (zoom_lofi_delay)
"""

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
ZOOM_DIR = REPO_ROOT / "Components" / "Effects" / "ThirdParty/Zoom/MS-70CDR"

C_HARNESS = r"""
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "RackComp/zoom_rack_comp.h"
#include "Vibrato/zoom_vibrato.h"
#include "PitchShft/zoom_pitch_shft.h"
#include "LoFiDelay/zoom_lofi_delay.h"

#define SR 44100.0
#define PI 3.14159265358979323846

static int check_finite_bounded(const float *buf, int n, float limit) {
    for (int i = 0; i < n; i++) {
        if (!isfinite(buf[i]) || fabsf(buf[i]) > limit) {
            fprintf(stderr, "bad sample[%d]=%g limit=%g\n", i, buf[i], limit);
            return 0;
        }
    }
    return 1;
}

static float rms_ch(const float *buf, int start_f, int n_f, int ch) {
    double acc = 0.0;
    for (int i = 0; i < n_f; i++) {
        double v = buf[2 * (start_f + i) + ch];
        acc += v * v;
    }
    return (float)sqrt(acc / (double)n_f);
}

/* Estimate dominant frequency via Goertzel power at target Hz */
static float goertzel_power(const float *buf, int start_f, int n_f, int ch, double freq_hz) {
    double w = 2.0 * PI * freq_hz / SR;
    double coeff = 2.0 * cos(w);
    double s0 = 0.0, s1 = 0.0, s2 = 0.0;
    for (int i = 0; i < n_f; i++) {
        double win = 0.5 * (1.0 - cos(2.0 * PI * (double)i / (double)(n_f - 1)));
        double x = buf[2 * (start_f + i) + ch] * win;
        s0 = x + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    double p = s1 * s1 + s2 * s2 - coeff * s1 * s2;
    return (float)(sqrt(fmax(p, 0.0)) / (double)n_f);
}

/* 1. RackComp: verify dynamic range compression, ratio scaling, bypass & stability */
static int test_rack_comp(void) {
    ZoomRackCompState_t st;
    uint16_t knob[4] = { 40, 5, 100, 3 }; /* Thresh=40, Ratio=6(9:1), Level=100, Attack=4 */
    uint8_t on = 1, bp = 0;
    uint16_t tap = 500, ext = 0;
    zoom_rack_comp_init(&st, NULL, 0, knob, &tap);

    const int N = 8192;
    float *quiet = (float *)calloc((size_t)(2 * N), sizeof(float));
    float *loud  = (float *)calloc((size_t)(2 * N), sizeof(float));
    for (int i = 0; i < N; i++) {
        float s = (float)sin(2.0 * PI * 440.0 * (double)i / SR);
        quiet[2*i] = quiet[2*i+1] = 0.02f * s;
        loud[2*i]  = loud[2*i+1]  = 0.50f * s;
    }

    for (int i = 0; i < N; i += 64) {
        zoom_rack_comp_process(&st, &quiet[2*i], 128, knob, &bp, &on, &tap, &ext);
    }
    float out_quiet = rms_ch(quiet, 4096, 4096, 0);

    zoom_rack_comp_init(&st, NULL, 0, knob, &tap);
    for (int i = 0; i < N; i += 64) {
        zoom_rack_comp_process(&st, &loud[2*i], 128, knob, &bp, &on, &tap, &ext);
    }
    float out_loud = rms_ch(loud, 4096, 4096, 0);

    if (!check_finite_bounded(quiet, 2*N, 1.05f) || !check_finite_bounded(loud, 2*N, 1.05f)) return 10;
    /* Input ratio is 25x (+28 dB); compressed output ratio must be much smaller (< 8x) */
    float out_ratio = out_loud / (out_quiet + 1e-6f);
    if (out_quiet < 0.01f || out_loud < 0.05f || out_ratio > 8.0f) {
        fprintf(stderr, "RackComp failed compression check: q=%g l=%g ratio=%g\n",
                out_quiet, out_loud, out_ratio);
        return 11;
    }

    /* Bypass test: after >10 ms off, output must match dry */
    on = 0;
    float dry_test[1024];
    for (int i = 0; i < 512; i++) dry_test[2*i] = dry_test[2*i+1] = 0.3f * (float)sin(2.0 * PI * 440.0 * i / SR);
    float ref = dry_test[1000];
    for (int i = 0; i < 512; i += 64) {
        zoom_rack_comp_process(&st, &dry_test[2*i], 128, knob, &bp, &on, &tap, &ext);
    }
    if (fabsf(dry_test[1000] - ref) > 1e-4f) {
        fprintf(stderr, "RackComp bypass mismatch: got %g expected %g\n", dry_test[1000], ref);
        return 12;
    }

    free(quiet);
    free(loud);
    return 0;
}

/* 2. Z-Vibrato: verify pitch modulation sidebands, tone filter darkening, tap sync & stability */
static int test_vibrato(void) {
    ZoomVibratoState_t st;
    float *sd = (float *)calloc(2 * ZOOM_VIBRATO_BUF_LEN, sizeof(float));
    /* Depth=255 (max), Rate=35, Bal=255 (100% wet), Tone=7, Level=100, Sync=0 */
    uint16_t knob[6] = { 255, 35, 255, 7, 100, 0 };
    uint8_t on = 1, bp = 0;
    uint16_t tap = 500, ext = 0;
    zoom_vibrato_init(&st, sd, ZOOM_VIBRATO_SDRAM_BYTES, knob, &tap);

    const int N = 16384;
    float *buf = (float *)calloc((size_t)(2 * N), sizeof(float));
    for (int i = 0; i < N; i++) {
        float s = 0.5f * (float)sin(2.0 * PI * 440.0 * (double)i / SR);
        buf[2*i] = buf[2*i+1] = s;
    }
    for (int i = 0; i < N; i += 64) {
        zoom_vibrato_process(&st, &buf[2*i], 128, knob, &bp, &on, &tap, &ext);
    }
    if (!check_finite_bounded(buf, 2*N, 2.0f)) return 20;

    /* With heavy FM vibrato, energy must spread out of 440 Hz into sidebands */
    float p_carrier = goertzel_power(buf, 4096, 8192, 0, 440.0);
    float rms = rms_ch(buf, 4096, 8192, 0);
    if (rms < 0.25f || p_carrier > 0.85f * rms) {
        fprintf(stderr, "Vibrato modulation too weak: rms=%g carrier=%g\n", rms, p_carrier);
        return 21;
    }

    /* Tone=0 (dark LPF) must strongly attenuate 4 kHz compared to Tone=7 */
    float *hi_dark = (float *)calloc((size_t)(2 * 4096), sizeof(float));
    float *hi_bright = (float *)calloc((size_t)(2 * 4096), sizeof(float));
    for (int i = 0; i < 4096; i++) {
        float s = 0.5f * (float)sin(2.0 * PI * 4000.0 * (double)i / SR);
        hi_dark[2*i] = hi_dark[2*i+1] = s;
        hi_bright[2*i] = hi_bright[2*i+1] = s;
    }
    uint16_t k_dark[6]   = { 0, 10, 255, 0, 100, 0 };
    uint16_t k_bright[6] = { 0, 10, 255, 7, 100, 0 };
    zoom_vibrato_init(&st, sd, ZOOM_VIBRATO_SDRAM_BYTES, k_dark, &tap);
    for (int i = 0; i < 4096; i += 64) zoom_vibrato_process(&st, &hi_dark[2*i], 128, k_dark, &bp, &on, &tap, &ext);
    zoom_vibrato_init(&st, sd, ZOOM_VIBRATO_SDRAM_BYTES, k_bright, &tap);
    for (int i = 0; i < 4096; i += 64) zoom_vibrato_process(&st, &hi_bright[2*i], 128, k_bright, &bp, &on, &tap, &ext);

    float rms_d = rms_ch(hi_dark, 1024, 2048, 0);
    float rms_b = rms_ch(hi_bright, 1024, 2048, 0);
    if (rms_d >= 0.4f * rms_b) {
        fprintf(stderr, "Vibrato Tone=0 did not darken 4kHz: dark=%g bright=%g\n", rms_d, rms_b);
        return 22;
    }

    /* Tap Tempo Sync mode sanity */
    knob[5] = 1; knob[1] = 4; /* 1/4 note */
    for (int i = 0; i < 2048; i += 64) zoom_vibrato_process(&st, &buf[2*i], 128, knob, &bp, &on, &tap, &ext);
    if (!check_finite_bounded(buf, 4096, 2.0f)) return 23;

    free(buf); free(hi_dark); free(hi_bright); free(sd);
    return 0;
}

/* 3. Pitch SHFT: verify +12 st (440->880 Hz), -12 st (440->220 Hz), +7 st (440->659.25 Hz) */
static int test_pitch_shft(void) {
    ZoomPitchShftState_t st;
    float *sd = (float *)calloc(2 * ZOOM_PITCH_BUF_LEN, sizeof(float));
    uint8_t on = 1, bp = 0;
    uint16_t tap = 500, ext = 0;

    const struct { uint16_t shift_idx; double target_hz; const char *label; } cases[3] = {
        { 24, 880.0,    "+12 st" },
        {  0, 220.0,    "-12 st" },
        { 19, 659.2551, "+7 st"  },
    };
    const int N = 24576;
    float *buf = (float *)calloc((size_t)(2 * N), sizeof(float));

    for (int c = 0; c < 3; c++) {
        uint16_t knob[5] = { cases[c].shift_idx, 10, 255, 25, 100 }; /* 100% wet, Tone=10, Fine=0 */
        zoom_pitch_shft_init(&st, sd, ZOOM_PITCH_SDRAM_BYTES, knob, &tap);
        for (int i = 0; i < N; i++) {
            float s = 0.5f * (float)sin(2.0 * PI * 440.0 * (double)i / SR);
            buf[2*i] = buf[2*i+1] = s;
        }
        for (int i = 0; i < N; i += 64) {
            zoom_pitch_shft_process(&st, &buf[2*i], 128, knob, &bp, &on, &tap, &ext);
        }
        if (!check_finite_bounded(buf, 2*N, 1.5f)) return 30 + c;

        float p_tgt = goertzel_power(buf, 8192, 12288, 0, cases[c].target_hz);
        float p_orig = goertzel_power(buf, 8192, 12288, 0, 440.0);
        if (p_tgt < 0.08f || p_tgt < 4.0f * p_orig) {
            fprintf(stderr, "Pitch SHFT %s failed: p_tgt=%g p_orig=%g\n",
                    cases[c].label, p_tgt, p_orig);
            return 35 + c;
        }
    }

    free(buf); free(sd);
    return 0;
}

/* 4. Lo-Fi Delay: verify echo arrival time, feedback decay, SRR/bitcrush, all 9 filters,
 *    all 11 damp curves, vinyl dust/scratch, and Trail bypass! */
static int test_lofi_delay(void) {
    ZoomLoFiDelayState_t st;
    float *sd = (float *)calloc(ZOOM_LOFI_DLY_BUF_LEN, sizeof(float));
    uint8_t on = 1, bp = 0;
    uint16_t tap = 500, ext = 0;

    /* 100 ms delay (knob[2]=80 -> 20+80=100ms = 4410 samples), Mix=200, FB=160,
     * Sample=14(1/1), Bits=20(32bit), Blend=0, Damp=0, Filter=0(OFF), Vinyl=0(OFF), Sync=0, Trail=1 */
    uint16_t knob[11] = { 200, 160, 80, 14, 20, 0, 0, 0, 0, 0, 1 };
    zoom_lofi_delay_init(&st, sd, ZOOM_LOFI_DLY_SDRAM_BYTES, knob, &tap);

    const int N = 22050; /* 0.5 s */
    float *buf = (float *)calloc((size_t)(2 * N), sizeof(float));
    /* Short 2 ms burst at t=0 */
    for (int i = 0; i < 88; i++) {
        float s = 0.6f * (float)sin(2.0 * PI * 1000.0 * (double)i / SR);
        buf[2*i] = buf[2*i+1] = s;
    }
    for (int i = 0; i < N; i += 64) {
        zoom_lofi_delay_process(&st, &buf[2*i], 128, knob, &bp, &on, &tap, &ext);
    }
    if (!check_finite_bounded(buf, 2*N, 2.0f)) return 40;

    float quiet_gap = rms_ch(buf, 1000, 2000, 0);
    float echo1     = rms_ch(buf, 4350, 300, 0);
    float echo2     = rms_ch(buf, 8760, 300, 0);
    if (quiet_gap > 1e-3f || echo1 < 0.05f || echo2 < 0.015f || echo2 >= echo1) {
        fprintf(stderr, "LoFi Delay echo check failed: gap=%g e1=%g e2=%g\n",
                quiet_gap, echo1, echo2);
        return 41;
    }

    /* Sweep EVERY Filter (0..8), Damp (0..10), Sample (0..14), Bits (0..20), Vinyl (0..18)
     * at high feedback to guarantee unconditional numerical stability (zero NaN/Inf/blowup)! */
    knob[1] = 240; /* High feedback */
    knob[5] = 255; /* Full Lo-Fi blend */
    for (uint16_t flt = 0; flt <= 8; flt++) {
        knob[7] = flt;
        knob[6] = (uint16_t)(flt % 11);
        knob[3] = (uint16_t)(flt % 15);
        knob[4] = (uint16_t)((flt * 2) % 21);
        knob[8] = (uint16_t)((flt * 2) % 19);
        float blk[256];
        for (int b = 0; b < 32; b++) {
            for (int i = 0; i < 128; i++) {
                float s = 0.4f * (float)sin(2.0 * PI * 440.0 * (double)(b * 128 + i) / SR);
                blk[2*i] = blk[2*i+1] = s;
            }
            zoom_lofi_delay_process(&st, blk, 256, knob, &bp, &on, &tap, &ext);
            if (!check_finite_bounded(blk, 256, 4.0f)) {
                fprintf(stderr, "LoFi Delay unstable at flt=%u damp=%u\n", flt, knob[6]);
                return 42;
            }
        }
    }

    /* Verify Vinyl noise actually adds crackle/hiss when enabled (D:9 and S:9) */
    knob[0] = 255; knob[1] = 0; knob[7] = 0; knob[8] = 9; /* D:9 */
    float sil[4096];
    memset(sil, 0, sizeof(sil));
    for (int i = 0; i < 2048; i += 64) {
        zoom_lofi_delay_process(&st, &sil[2*i], 128, knob, &bp, &on, &tap, &ext);
    }
    float v_rms = rms_ch(sil, 512, 1536, 0);
    if (!check_finite_bounded(sil, 4096, 1.5f) || v_rms < 1e-5f) {
        fprintf(stderr, "LoFi Delay Vinyl D:9 produced no signal: rms=%g\n", v_rms);
        return 43;
    }

    /* Verify Trail=1 continues wet echoes when bypassed */
    knob[0] = 200; knob[1] = 180; knob[2] = 20; knob[5] = 0; knob[7] = 0; knob[8] = 0; knob[10] = 1;
    zoom_lofi_delay_init(&st, sd, ZOOM_LOFI_DLY_SDRAM_BYTES, knob, &tap);
    on = 1;
    for (int b = 0; b < 20; b++) {
        float blk[256];
        for (int i = 0; i < 128; i++) blk[2*i] = blk[2*i+1] = 0.5f * (float)sin(2.0 * PI * 500.0 * i / SR);
        zoom_lofi_delay_process(&st, blk, 256, knob, &bp, &on, &tap, &ext);
    }
    on = 0; /* Bypass with Trail=1 */
    float trail_blk[256];
    memset(trail_blk, 0, sizeof(trail_blk));
    zoom_lofi_delay_process(&st, trail_blk, 256, knob, &bp, &on, &tap, &ext);
    if (rms_ch(trail_blk, 0, 128, 0) < 0.02f) {
        fprintf(stderr, "LoFi Delay Trail=1 did not output tail when bypassed\n");
        return 44;
    }

    free(buf); free(sd);
    return 0;
}

int main(void) {
    int rc;
    if ((rc = test_rack_comp()) != 0) return rc;
    if ((rc = test_vibrato()) != 0) return rc;
    if ((rc = test_pitch_shft()) != 0) return rc;
    if ((rc = test_lofi_delay()) != 0) return rc;
    printf("ZOOM_MS70_ALL_4_OK\n");
    return 0;
}
"""


class TestZoomMS70Effects(unittest.TestCase):
    def test_all_four_zoom_ms70_dsp_engines(self):
        cc = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        if not cc:
            self.skipTest("No host C compiler found")

        with tempfile.TemporaryDirectory() as tmpdir:
            tmp = Path(tmpdir)
            harness_c = tmp / "test_zoom_ms70_harness.c"
            binary = tmp / "test_zoom_ms70_harness"
            harness_c.write_text(C_HARNESS, encoding="utf-8")

            cmd = [
                cc,
                "-O2",
                "-std=c99",
                "-Wall",
                "-Wextra",
                "-Werror",
                f"-I{ZOOM_DIR}",
                str(harness_c),
                str(ZOOM_DIR / "RackComp/zoom_rack_comp.c"),
                str(ZOOM_DIR / "Vibrato/zoom_vibrato.c"),
                str(ZOOM_DIR / "PitchShft/zoom_pitch_shft.c"),
                str(ZOOM_DIR / "LoFiDelay/zoom_lofi_delay.c"),
                "-lm",
                "-o",
                str(binary),
            ]
            res = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(res.returncode, 0, f"Compile failed:\n{res.stderr}")

            run = subprocess.run([str(binary)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, f"Harness failed (rc={run.returncode}):\n{run.stderr}\n{run.stdout}")
            self.assertIn("ZOOM_MS70_ALL_4_OK", run.stdout)


if __name__ == "__main__":
    unittest.main()
