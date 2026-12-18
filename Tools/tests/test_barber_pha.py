"""Host C DSP verification tests for Dual Barberpole Phaser (Meris Polymoon-inspired)."""

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
CUSTOM_DIR = REPO_ROOT / "Components" / "Effects" / "ThirdParty/Custom/DualBarberpolePhaser"

C_HARNESS = r'''
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "barber_pha.h"

#define SR  44100.0f
#define BLK 64U

static float run_block_sine(BarberPhaState_t *st, uint16_t k[5], uint16_t tap_ms,
                            float freq_hz, uint32_t sample_off, float *out_l, float *out_r)
{
    float buf[2 * BLK];
    uint8_t sw = 1U;
    for (uint16_t i = 0; i < BLK; i++)
    {
        float s = 0.5f * sinf(6.2831853f * freq_hz * (float)(sample_off + i) / SR);
        buf[2U * i]      = s;
        buf[2U * i + 1U] = s;
    }
    barber_pha_process(st, buf, (uint16_t)(2U * BLK), k, NULL, &sw, &tap_ms, NULL);
    float max_step = 0.0f;
    for (uint16_t i = 0; i < BLK; i++)
    {
        assert(isfinite(buf[2U * i]));
        assert(isfinite(buf[2U * i + 1U]));
        assert(fabsf(buf[2U * i]) < 2.5f);
        assert(fabsf(buf[2U * i + 1U]) < 2.5f);
        if (i > 0)
        {
            float dl = fabsf(buf[2U * i] - buf[2U * (i - 1U)]);
            float dr = fabsf(buf[2U * i + 1U] - buf[2U * (i - 1U) + 1U]);
            if (dl > max_step) max_step = dl;
            if (dr > max_step) max_step = dr;
        }
        out_l[i] = buf[2U * i];
        out_r[i] = buf[2U * i + 1U];
    }
    return max_step;
}

int main(void)
{
    BarberPhaState_t st1, st2;
    uint16_t k[5];
    uint16_t tap_ms = 500U; /* 120 BPM -> 1/4 note = 2.00 Hz, 1/1 note = 0.50 Hz */
    uint8_t sw = 1U;

    /* 1. Verify exact Rate Hz mapping & string formatting (0.10 Hz .. 2.00 Hz) */
    {
        float hz0   = barber_pha_rate_hz_from_norm(0.0f);
        float hz50  = barber_pha_rate_hz_from_norm(0.5f);
        float hz100 = barber_pha_rate_hz_from_norm(1.0f);
        uint8_t s0[10], s100[10];
        assert(fabsf(hz0 - 0.10f) < 0.002f);
        assert(fabsf(hz50 - 0.4472f) < 0.01f);
        assert(fabsf(hz100 - 2.00f) < 0.01f);
        barber_pha_format_rate_hz(0U, s0);
        barber_pha_format_rate_hz(100U, s100);
        assert(strcmp((const char *)s0, "0.10Hz") == 0);
        assert(strcmp((const char *)s100, "2.00Hz") == 0);
    }

    /* 2. Blend = 0 -> exact dry pass-through (after smoothing settles) */
    {
        k[0] = 128U; k[1] = 180U; k[2] = BARBER_PHA_MODE_DUAL; k[3] = 0U; k[4] = 0U;
        barber_pha_init(&st1, NULL, 0U, k, &tap_ms);
        float buf[2 * BLK];
        for (uint16_t i = 0; i < BLK; i++)
        {
            buf[2U * i]      = 0.4f * sinf(6.2831853f * 440.0f * (float)i / SR);
            buf[2U * i + 1U] = -0.3f * cosf(6.2831853f * 660.0f * (float)i / SR);
        }
        float ref[2 * BLK];
        memcpy(ref, buf, sizeof(buf));
        barber_pha_process(&st1, buf, (uint16_t)(2U * BLK), k, NULL, &sw, &tap_ms, NULL);
        for (uint16_t i = 0; i < 2U * BLK; i++)
        {
            assert(fabsf(buf[i] - ref[i]) < 1.0e-5f);
        }
    }

    /* 3. Dual mode (Polymoon opposing stereo): Left & Right differ significantly,
     *    strong notch modulation on broadband/sine, and click-free across full LFO cycles */
    {
        k[0] = 255U; /* 2.00 Hz */
        k[1] = 160U; /* ~63% Regen */
        k[2] = BARBER_PHA_MODE_DUAL;
        k[3] = 255U; /* 100% Blend */
        k[4] = 0U;   /* Free Hz */
        barber_pha_init(&st1, NULL, 0U, k, &tap_ms);

        float min_env_l = 1e9f, max_env_l = 0.0f;
        float min_env_r = 1e9f, max_env_r = 0.0f;
        float lr_diff_sum = 0.0f;
        float max_step = 0.0f;

        /* Run 1.5 seconds (3 full cycles at 2.00 Hz -> 9 voice wraps per channel!) */
        const uint32_t total_blks = (uint32_t)(1.5f * SR / (float)BLK);
        for (uint32_t b = 0; b < total_blks; b++)
        {
            float ol[BLK], or_[BLK];
            float ms = run_block_sine(&st1, k, tap_ms, 550.0f, b * BLK, ol, or_);
            if (b > 2 && ms > max_step) max_step = ms;
            float el = 0.0f, er = 0.0f;
            for (uint16_t i = 0; i < BLK; i++)
            {
                el += ol[i] * ol[i];
                er += or_[i] * or_[i];
                lr_diff_sum += fabsf(ol[i] - or_[i]);
            }
            el = sqrtf(el / (float)BLK);
            er = sqrtf(er / (float)BLK);
            if (b > 4)
            {
                if (el < min_env_l) min_env_l = el;
                if (el > max_env_l) max_env_l = el;
                if (er < min_env_r) min_env_r = er;
                if (er > max_env_r) max_env_r = er;
            }
        }
        float avg_lr_diff = lr_diff_sum / (float)(total_blks * BLK);
        printf("  Dual 2.0Hz @550Hz: envL=[%.3f..%.3f] envR=[%.3f..%.3f] avgLRdiff=%.4f maxStep=%.4f\n",
               min_env_l, max_env_l, min_env_r, max_env_r, avg_lr_diff, max_step);
        /* Verify deep phaser modulation, strong stereo opposing difference, and zero clicks */
        assert(max_env_l - min_env_l > 0.10f);
        assert(max_env_r - min_env_r > 0.10f);
        assert(avg_lr_diff > 0.04f);
        assert(max_step < 0.18f);
    }

    /* 4. Tap Tempo Sync: 1/4 note @ 500 ms (120 BPM) = 2.00 Hz exact LFO advance;
     *    1/1 whole note @ 500 ms = 0.50 Hz exact LFO advance */
    {
        /* 1/4 note (index 4), Sync = 1 */
        k[0] = 4U; k[1] = 140U; k[2] = BARBER_PHA_MODE_DUAL; k[3] = 255U; k[4] = 1U;
        barber_pha_init(&st1, NULL, 0U, k, &tap_ms);
        assert(fabsf(st1.rate_hz_sm - 2.00f) < 0.01f);

        /* 1/1 whole note (index 0), Sync = 1 */
        k[0] = 0U;
        barber_pha_init(&st2, NULL, 0U, k, &tap_ms);
        assert(fabsf(st2.rate_hz_sm - 0.50f) < 0.01f);

        /* After 0.5 s (half a second = 1 quarter note @ 120 BPM):
         * st1 (2.0 Hz) advances 1.0 cycle (wraps back near 0), st2 (0.5 Hz) advances 0.25 cycle! */
        const uint32_t blks = (uint32_t)(0.5f * SR / (float)BLK);
        for (uint32_t b = 0; b < blks; b++)
        {
            float ol[BLK], or_[BLK];
            k[0] = 4U; run_block_sine(&st1, k, tap_ms, 440.0f, b * BLK, ol, or_);
            k[0] = 0U; run_block_sine(&st2, k, tap_ms, 440.0f, b * BLK, ol, or_);
        }
        /* st1 should be near 0.0 (or 1.0) after 1 full cycle, st2 near 0.25 */
        float d1 = fabsf(st1.lfo_phase);
        if (d1 > 0.5f) d1 = 1.0f - d1;
        assert(d1 < 0.02f);
        assert(fabsf(st2.lfo_phase - 0.25f) < 0.02f);
        printf("  Tap Sync 120BPM: 1/4 phase_err=%.4f, 1/1 phase=%.4f (exp 0.2500)\n",
               d1, st2.lfo_phase);
    }

    /* 5. Max Regen stability stress test (Regen=255, Up & Down modes) */
    {
        for (uint16_t mode = 0U; mode <= 2U; mode++)
        {
            k[0] = 200U; k[1] = 255U; k[2] = mode; k[3] = 255U; k[4] = 0U;
            barber_pha_init(&st1, NULL, 0U, k, &tap_ms);
            for (uint32_t b = 0; b < 400U; b++)
            {
                float ol[BLK], or_[BLK];
                run_block_sine(&st1, k, tap_ms, 330.0f, b * BLK, ol, or_);
            }
        }
    }

    printf("ALL Dual Barberpole Phaser DSP tests PASSED!\n");
    return 0;
}
'''


class TestBarberPhaDSP(unittest.TestCase):
    def test_barber_pha_dsp(self):
        cc = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        if not cc:
            self.skipTest("No host C compiler found")

        with tempfile.TemporaryDirectory() as tmpdir:
            tmp = Path(tmpdir)
            src = tmp / "test_barber_pha.c"
            exe = tmp / "test_barber_pha"
            src.write_text(C_HARNESS, encoding="utf-8")

            res = subprocess.run(
                [
                    cc, "-O2", "-std=c99", "-Wall", "-Wextra", "-Werror",
                    f"-I{CUSTOM_DIR}",
                    str(src),
                    str(CUSTOM_DIR / "barber_pha.c"),
                    "-lm", "-o", str(exe),
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(res.returncode, 0, f"Compile failed:\n{res.stderr}")

            run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
            self.assertEqual(run.returncode, 0, f"Test failed:\n{run.stdout}\n{run.stderr}")
            self.assertIn("ALL Dual Barberpole Phaser DSP tests PASSED!", run.stdout)


if __name__ == "__main__":
    unittest.main()
