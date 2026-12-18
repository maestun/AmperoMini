import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[2]
DSP_LOAD_HDR_DIR = REPO_ROOT / "MainMCU" / "GUI" / "Notifications"

C_TEST_SOURCE = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "dsp_load_calc.h"
#include "audio_pendsv.h"

int main(void) {
    char buf[16];
    uint8_t misses = 0, good = 0;
    for (int i = 0; i < 100; ++i) {
        misses = DspMissUpdate(misses, &good, 1);
        assert(misses == 1);
        for (int j = 0; j < 64; ++j)
            misses = DspMissUpdate(misses, &good, 0);
        assert(!misses);
    }
    for (int i = 1; i <= 5; ++i) {
        misses = DspMissUpdate(misses, &good, 1);
        assert(misses == i);
        for (int j = 0; j < 63; ++j)
            misses = DspMissUpdate(misses, &good, 0);
        assert(misses == i);
    }
    for (int j = 0; j < 1000; ++j)
        assert(DspMissUpdate(misses, &good, 0) == 5);

    /* Percentage conversion against 1451 us frame budget (64 / 44.1 kHz) */
    assert(DspLoadCalcPercent(0) == 0);
    assert(DspLoadCalcPercent(145) == 10);
    assert(DspLoadCalcPercent(726) == 50);
    assert(DspLoadCalcPercent(1016) == 70);
    assert(DspLoadCalcPercent(1306) == 90);
    assert(DspLoadCalcPercent(1439) == 99);
    assert(DspLoadCalcPercent(1440) == 99);
    /* Anything above DSP_OVERLOAD_THRESHOLD_US (1440 us) reports 100% */
    assert(DspLoadCalcPercent(1441) == 100);
    assert(DspLoadCalcPercent(1500) == 100);
    assert(DspLoadCalcPercent(999999) == 100);

    /* Severity levels */
    assert(DspLoadGetLevel(0, 0) == DSP_LOAD_LEVEL_OK);
    assert(DspLoadGetLevel(69, 0) == DSP_LOAD_LEVEL_OK);
    assert(DspLoadGetLevel(70, 0) == DSP_LOAD_LEVEL_WARN);
    assert(DspLoadGetLevel(89, 0) == DSP_LOAD_LEVEL_WARN);
    assert(DspLoadGetLevel(90, 0) == DSP_LOAD_LEVEL_CRIT);
    assert(DspLoadGetLevel(100, 0) == DSP_LOAD_LEVEL_CRIT);
    assert(DspLoadGetLevel(15, 1) == DSP_LOAD_LEVEL_CRIT);

    /* Label formatting */
    DspLoadFormatText(buf, 0, 0);
    assert(strcmp(buf, "DSP 0%") == 0);
    DspLoadFormatText(buf, 7, 0);
    assert(strcmp(buf, "DSP 7%") == 0);
    DspLoadFormatText(buf, 42, 0);
    assert(strcmp(buf, "DSP 42%") == 0);
    DspLoadFormatText(buf, 99, 0);
    assert(strcmp(buf, "DSP 99%") == 0);
    DspLoadFormatText(buf, 100, 0);
    assert(strcmp(buf, "DSP 100%") == 0);
    DspLoadFormatText(buf, 12, 1);
    assert(strcmp(buf, "DSP 100%") == 0);
    DspLoadFormatText(buf, 255, 0);
    assert(strcmp(buf, "DSP 100%") == 0);

    printf("dsp_load_calc tests passed\n");
    return 0;
}
'''


class TestDspLoadCalc(unittest.TestCase):
    def test_c_helpers(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if cc is None:
            self.skipTest("No host C compiler available")

        with tempfile.TemporaryDirectory() as tmpdir:
            src = Path(tmpdir) / "test_dsp_load.c"
            exe = Path(tmpdir) / "test_dsp_load"
            src.write_text(C_TEST_SOURCE, encoding="utf-8")

            res = subprocess.run(
                [cc, "-std=c99", "-Wall", "-Wextra", "-Werror",
                 f"-I{DSP_LOAD_HDR_DIR}", f"-I{REPO_ROOT / 'MainDSP/Core'}", str(src), "-o", str(exe)],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(res.returncode, 0, f"Compile failed:\n{res.stderr}")

            run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
            self.assertEqual(run.returncode, 0, f"Test failed:\n{run.stderr}\n{run.stdout}")


if __name__ == "__main__":
    unittest.main()
