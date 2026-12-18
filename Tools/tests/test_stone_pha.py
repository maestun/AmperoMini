"""Host C unit tests for the ported Zoom MS-70CDR Small Stone phaser (Stone Pha)."""

import math
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
EFFECTS_DIR = REPO_ROOT / "Components" / "Effects" / "ThirdParty/Zoom/MS-70CDR"

C_HARNESS = r"""
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "StonePha/stone_pha.h"

static int check_finite(const float *buf, int n) {
    for (int i = 0; i < n; i++) {
        if (!isfinite(buf[i]) || fabsf(buf[i]) > 20.0f) {
            fprintf(stderr, "non-finite or runaway sample[%d] = %g\n", i, buf[i]);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    StonePhaState_t st;
    const int N = 44100;
    const int BLK = 64; /* 64 stereo frames = 128 floats */
    float *buf = (float *)malloc((size_t)(2 * N) * sizeof(float));
    if (!buf) return 1;

    /* 1. Bypass test */
    stone_pha_reset(&st, 128, 0, 255);
    for (int i = 0; i < 2 * BLK; i++) buf[i] = (float)i * 0.005f - 0.3f;
    stone_pha_process_block(&st, buf, (uint16_t)(2 * BLK), 128, 0, 255, 0);
    for (int i = 0; i < 2 * BLK; i++) {
        float expected = (float)i * 0.005f - 0.3f;
        if (buf[i] != expected) {
            fprintf(stderr, "bypass mismatch at %d\n", i);
            return 2;
        }
    }

    /* 2. Stability & sweep depth across Color 0 vs Color 1 on 1 kHz test tone */
    float mod_span[2] = {0.0f, 0.0f};
    for (int color = 0; color < 2; color++) {
        stone_pha_reset(&st, 220, (uint16_t)color, 255);
        for (int i = 0; i < N; i++) {
            float s = 0.25f * sinf(2.0f * 3.14159265f * 900.0f * (float)i / 44100.0f);
            buf[2 * i] = s;
            buf[2 * i + 1] = s;
        }
        for (int off = 0; off < N; off += BLK) {
            int cnt = (N - off < BLK) ? (N - off) : BLK;
            stone_pha_process_block(&st, &buf[2 * off], (uint16_t)(2 * cnt), 220, (uint16_t)color, 255, 1);
        }
        if (!check_finite(buf, 2 * N)) return 3 + color;

        /* Measure min/max RMS across 10 ms windows after initial 50 ms settle */
        float rms_min = 1e9f, rms_max = 0.0f;
        const int win = 441;
        for (int w = 2205; w + win <= N; w += win) {
            float acc = 0.0f;
            for (int k = 0; k < win; k++) {
                float v = buf[2 * (w + k)];
                acc += v * v;
                if (fabsf(v - buf[2 * (w + k) + 1]) > 1e-6f) {
                    fprintf(stderr, "L/R mismatch in color %d\n", color);
                    return 5;
                }
            }
            float rms = sqrtf(acc / (float)win);
            if (rms < rms_min) rms_min = rms;
            if (rms > rms_max) rms_max = rms;
        }
        mod_span[color] = rms_max - rms_min;
        if (mod_span[color] < 0.05f) {
            fprintf(stderr, "insufficient phaser notch modulation for color %d: min=%g max=%g\n",
                    color, rms_min, rms_max);
            return 6 + color;
        }
    }

    /* 3. Clickless Color switch toggle mid-stream */
    stone_pha_reset(&st, 128, 0, 255);
    float max_step = 0.0f;
    float prev = 0.0f;
    for (int off = 0; off < 4096; off += BLK) {
        for (int k = 0; k < BLK; k++) {
            float s = 0.2f * sinf(2.0f * 3.14159265f * 440.0f * (float)(off + k) / 44100.0f);
            buf[2 * k] = s;
            buf[2 * k + 1] = s;
        }
        uint16_t col = (off >= 1024) ? 1U : 0U;
        stone_pha_process_block(&st, buf, (uint16_t)(2 * BLK), 128, col, 255, 1);
        if (!check_finite(buf, 2 * BLK)) return 8;
        for (int k = 0; k < BLK; k++) {
            float step = fabsf(buf[2 * k] - prev);
            if (off > 64 && step > max_step) max_step = step;
            prev = buf[2 * k];
        }
    }
    if (max_step > 0.25f) {
        fprintf(stderr, "excessive click step on Color toggle: %g\n", max_step);
        return 9;
    }

    /* 4. Blend control: 0 = bit-exact stereo dry, 128 = ~50% mix, 0->255 sweep is click-free */
    stone_pha_reset(&st, 220, 1, 0);
    for (int k = 0; k < BLK; k++) {
        buf[2 * k]     = 0.30f * sinf(2.0f * 3.14159265f * 440.0f * (float)k / 44100.0f);
        buf[2 * k + 1] = -0.20f * cosf(2.0f * 3.14159265f * 660.0f * (float)k / 44100.0f);
    }
    stone_pha_process_block(&st, buf, (uint16_t)(2 * BLK), 220, 1, 0, 1);
    for (int k = 0; k < BLK; k++) {
        float exp_l = 0.30f * sinf(2.0f * 3.14159265f * 440.0f * (float)k / 44100.0f);
        float exp_r = -0.20f * cosf(2.0f * 3.14159265f * 660.0f * (float)k / 44100.0f);
        if (fabsf(buf[2 * k] - exp_l) > 1e-6f || fabsf(buf[2 * k + 1] - exp_r) > 1e-6f) {
            fprintf(stderr, "blend=0 dry mismatch at %d: L=%g/%g R=%g/%g\n",
                    k, buf[2 * k], exp_l, buf[2 * k + 1], exp_r);
            return 10;
        }
    }

    /* 50% blend should have strictly smaller modulation span than 100% wet, yet > 0.01 */
    stone_pha_reset(&st, 220, 1, 128);
    for (int i = 0; i < N; i++) {
        float s = 0.25f * sinf(2.0f * 3.14159265f * 900.0f * (float)i / 44100.0f);
        buf[2 * i] = s;
        buf[2 * i + 1] = s;
    }
    for (int off = 0; off < N; off += BLK) {
        int cnt = (N - off < BLK) ? (N - off) : BLK;
        stone_pha_process_block(&st, &buf[2 * off], (uint16_t)(2 * cnt), 220, 1, 128, 1);
    }
    if (!check_finite(buf, 2 * N)) return 11;
    float half_min = 1e9f, half_max = 0.0f;
    for (int w = 2205; w + 441 <= N; w += 441) {
        float acc = 0.0f;
        for (int k = 0; k < 441; k++) {
            float v = buf[2 * (w + k)];
            acc += v * v;
        }
        float rms = sqrtf(acc / 441.0f);
        if (rms < half_min) half_min = rms;
        if (rms > half_max) half_max = rms;
    }
    float half_span = half_max - half_min;
    if (!(half_span > 0.01f && half_span < mod_span[1])) {
        fprintf(stderr, "unexpected 50%% blend span=%g (full=%g)\n", half_span, mod_span[1]);
        return 12;
    }

    /* Zipper-free blend jump 0 -> 255 mid-stream */
    stone_pha_reset(&st, 128, 1, 0);
    float blend_max_step = 0.0f;
    prev = 0.0f;
    for (int off = 0; off < 4096; off += BLK) {
        for (int k = 0; k < BLK; k++) {
            float s = 0.2f * sinf(2.0f * 3.14159265f * 440.0f * (float)(off + k) / 44100.0f);
            buf[2 * k] = s;
            buf[2 * k + 1] = s;
        }
        uint16_t bld = (off >= 1024) ? 255U : 0U;
        stone_pha_process_block(&st, buf, (uint16_t)(2 * BLK), 128, 1, bld, 1);
        for (int k = 0; k < BLK; k++) {
            float step = fabsf(buf[2 * k] - prev);
            if (off > 64 && step > blend_max_step) blend_max_step = step;
            prev = buf[2 * k];
        }
    }
    if (blend_max_step > 0.25f) {
        fprintf(stderr, "excessive click step on Blend jump: %g\n", blend_max_step);
        return 13;
    }

    printf("OK color0_span=%.4f color1_span=%.4f half_span=%.4f max_step=%.4f blend_step=%.4f\n",
           mod_span[0], mod_span[1], half_span, max_step, blend_max_step);
    free(buf);
    return 0;
}
"""


class TestStonePha(unittest.TestCase):
    def test_stone_pha_dsp(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if cc is None:
            self.skipTest("No host C compiler available")
        with tempfile.TemporaryDirectory() as tmp:
            harness = Path(tmp) / "harness.c"
            exe = Path(tmp) / "test_stone_pha"
            harness.write_text(C_HARNESS, encoding="utf-8")
            comp = subprocess.run(
                [
                    cc,
                    "-std=c99",
                    "-O2",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-DSTONE_PHA_HOST_TEST",
                    f"-I{EFFECTS_DIR}",
                    str(harness),
                    str(EFFECTS_DIR / "StonePha/stone_pha.c"),
                    "-lm",
                    "-o",
                    str(exe),
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(comp.returncode, 0, f"Compile failed:\n{comp.stderr}")
            run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
            self.assertEqual(run.returncode, 0, f"Harness failed:\n{run.stderr}")
            self.assertIn("OK ", run.stdout)


if __name__ == "__main__":
    unittest.main()
