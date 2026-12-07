import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[2]
MIDI_HDR_DIR = REPO_ROOT / "Components" / "MIDI"

C_TEST_SOURCE = r'''
#include <assert.h>
#include <stdio.h>
#include "MidiMapping.h"

int main(void) {
    /* 1. Channel validation & matching: 0 = Omni, 1..16 = 1-based MIDI channels */
    assert(MidiIsValidChannel(0) == 1);
    assert(MidiIsValidChannel(1) == 1);
    assert(MidiIsValidChannel(16) == 1);
    assert(MidiIsValidChannel(17) == 0);
    assert(MidiIsValidChannel(127) == 0);

    for (uint8_t ch = 0; ch < 16; ch++) {
        assert(MidiChannelMatches(0, (uint8_t)(0xC0 | ch)) == 1);
        assert(MidiChannelMatches(0, (uint8_t)(0xB0 | ch)) == 1);
        assert(MidiChannelMatches((uint16_t)(ch + 1), (uint8_t)(0xC0 | ch)) == 1);
        assert(MidiChannelMatches((uint16_t)(ch + 1), (uint8_t)(0xB0 | ch)) == 1);
        /* Neighboring channel must not match */
        uint8_t other = (uint8_t)((ch + 1) & 0x0F);
        assert(MidiChannelMatches((uint16_t)(ch + 1), (uint8_t)(0xC0 | other)) == 0);
    }

    /* 2. Bank Select + Program Change -> Patch index (0..197) */
    assert(MidiCalcPatchIndex(0, 0) == 0);     /* U01 */
    assert(MidiCalcPatchIndex(0, 98) == 98);   /* U99 */
    assert(MidiCalcPatchIndex(0, 99) == 99);   /* Direct P01 */
    assert(MidiCalcPatchIndex(0, 127) == 127); /* Direct P29 */
    assert(MidiCalcPatchIndex(1, 0) == 99);    /* Bank 1 -> P01 */
    assert(MidiCalcPatchIndex(1, 98) == 197);  /* Bank 1 -> P99 */
    assert(MidiCalcPatchIndex(1, 99) == 197);  /* Clamped at P99 */
    assert(MidiCalcPatchIndex(1, 127) == 197); /* Clamped at P99 */

    /* 3. 7-bit CC linear scaling into [min_val .. max_val] */
    assert(MidiScaleCC7ToParam(0, 0, 100) == 0);
    assert(MidiScaleCC7ToParam(64, 0, 100) == 50);
    assert(MidiScaleCC7ToParam(127, 0, 100) == 100);
    assert(MidiScaleCC7ToParam(0, 0, 1) == 0);
    assert(MidiScaleCC7ToParam(63, 0, 1) == 0);
    assert(MidiScaleCC7ToParam(64, 0, 1) == 1);
    assert(MidiScaleCC7ToParam(127, 0, 1) == 1);
    assert(MidiScaleCC7ToParam(0, 20, 2000) == 20);
    assert(MidiScaleCC7ToParam(127, 20, 2000) == 2000);
    assert(MidiScaleCC7ToParam(64, 10, 10) == 10);
    assert(MidiScaleCC7ToParam(64, 50, 10) == 50);

    /* 4. Block effect counts */
    assert(MidiGetBlockEffectCount(0) == 60);  /* FX1 */
    assert(MidiGetBlockEffectCount(1) == 60);  /* FX2 */
    assert(MidiGetBlockEffectCount(2) == 68);  /* AMP (55 built-in + 5 clone + 8 NAM A2 Lite) */
    assert(MidiGetBlockEffectCount(3) == 2);   /* NR */
    assert(MidiGetBlockEffectCount(4) == 70);  /* CAB */
    assert(MidiGetBlockEffectCount(5) == 7);   /* EQ */
    assert(MidiGetBlockEffectCount(6) == 30);  /* FX3 */
    assert(MidiGetBlockEffectCount(7) == 17);  /* DLY */
    assert(MidiGetBlockEffectCount(8) == 11);  /* REVB */
    assert(MidiGetBlockEffectCount(9) == 0);   /* Out of range */
    assert(MidiGetBlockEffectCount(127) == 0); /* Out of range */

    printf("midi_mapping tests passed\n");
    return 0;
}
'''


class TestMidiMapping(unittest.TestCase):
    def test_c_helpers(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if cc is None:
            self.skipTest("No host C compiler available")

        with tempfile.TemporaryDirectory() as tmpdir:
            src = Path(tmpdir) / "test_midi_mapping.c"
            exe = Path(tmpdir) / "test_midi_mapping"
            src.write_text(C_TEST_SOURCE, encoding="utf-8")

            res = subprocess.run(
                [cc, "-std=c99", "-Wall", "-Wextra", "-Werror",
                 f"-I{MIDI_HDR_DIR}", str(src), "-o", str(exe)],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(res.returncode, 0, f"Compile failed:\n{res.stderr}")

            run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
            self.assertEqual(run.returncode, 0, f"Test failed:\n{run.stderr}\n{run.stdout}")


if __name__ == "__main__":
    unittest.main()
