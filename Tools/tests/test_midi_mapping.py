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

    /* 3b. 14-bit MIDI Pitch Bend scaling (for Poly Whammy pedal control) */
    assert(MidiScalePitchBend14ToParam(0x00, 0x00, 0, 100) == 0);
    assert(MidiScalePitchBend14ToParam(0x00, 0x40, 0, 100) == 50);
    assert(MidiScalePitchBend14ToParam(0x7F, 0x7F, 0, 100) == 100);
    assert(MidiScalePitchBend14ToParam(0x00, 0x20, 0, 100) == 25);
    assert(MidiScalePitchBend14ToParam(0x00, 0x60, 0, 100) == 75);
    assert(MidiScalePitchBend14ToParam(0x00, 0x40, 10, 10) == 10);

    /* 4. Block effect counts */
    assert(MidiGetBlockEffectCount(0) == 67);  /* FX1 (+ Poly Whammy, Native OD, Stone Pha, Barber Pha, Z-Pitch, Z-Vibrato, RackComp) */
    assert(MidiGetBlockEffectCount(1) == 67);  /* FX2 (+ Poly Whammy, Native OD, Stone Pha, Barber Pha, Z-Pitch, Z-Vibrato, RackComp) */
    assert(MidiGetBlockEffectCount(2) == 68);  /* AMP (55 built-in + 5 clone + 8 NAM A2 Lite) */
    assert(MidiGetBlockEffectCount(3) == 2);   /* NR */
    assert(MidiGetBlockEffectCount(4) == 70);  /* CAB */
    assert(MidiGetBlockEffectCount(5) == 7);   /* EQ */
    assert(MidiGetBlockEffectCount(6) == 35);  /* FX3 (30 + Stone Pha, Poly Whammy, Barber Pha, Z-Pitch, Z-Vibrato) */
    assert(MidiGetBlockEffectCount(7) == 19);  /* DLY (17 + Dual Tape + Lo-Fi Delay) */
    assert(MidiGetBlockEffectCount(8) == 11);  /* REVB */
    assert(MidiGetBlockEffectCount(9) == 0);   /* Out of range */
    assert(MidiGetBlockEffectCount(127) == 0); /* Out of range */

    /* 5. MIDI 1.0 Stream Parser (Running Status + Interleaved Real-Time + SysEx) */
    {
        MidiStreamParser_t p;
        uint8_t msg[3];
        uint8_t len = 0;

        MidiStreamParserInit(&p);

        /* CC on Ch 1 (B0 66 02) with interleaved MIDI Clock (F8) mid-message */
        assert(MidiStreamParserFeed(&p, 0xB0, msg, &len) == 0);
        assert(MidiStreamParserFeed(&p, 0x66, msg, &len) == 0);
        assert(MidiStreamParserFeed(&p, 0xF8, msg, &len) == 1);
        assert(len == 1 && msg[0] == 0xF8);
        assert(MidiStreamParserFeed(&p, 0x02, msg, &len) == 1);
        assert(len == 3 && msg[0] == 0xB0 && msg[1] == 0x66 && msg[2] == 0x02);

        /* Running Status second CC without repeating 0xB0 */
        assert(MidiStreamParserFeed(&p, 0x67, msg, &len) == 0);
        assert(MidiStreamParserFeed(&p, 0x0A, msg, &len) == 1);
        assert(len == 3 && msg[0] == 0xB0 && msg[1] == 0x67 && msg[2] == 0x0A);

        /* 2-byte Program Change + Running Status */
        assert(MidiStreamParserFeed(&p, 0xC2, msg, &len) == 0);
        assert(MidiStreamParserFeed(&p, 0x05, msg, &len) == 1);
        assert(len == 2 && msg[0] == 0xC2 && msg[1] == 0x05);
        assert(MidiStreamParserFeed(&p, 0x06, msg, &len) == 1);
        assert(len == 2 && msg[0] == 0xC2 && msg[1] == 0x06);

        /* SysEx skipped & cancels Running Status (Real-Time still passes through!) */
        assert(MidiStreamParserFeed(&p, 0xF0, msg, &len) == 0);
        assert(MidiStreamParserFeed(&p, 0x21, msg, &len) == 0);
        assert(MidiStreamParserFeed(&p, 0xFA, msg, &len) == 1);
        assert(len == 1 && msg[0] == 0xFA);
        assert(MidiStreamParserFeed(&p, 0xF7, msg, &len) == 0);
        /* Stray data byte after SysEx ignored because running_status was cleared */
        assert(MidiStreamParserFeed(&p, 0x10, msg, &len) == 0);
    }

    /* 6. MIDI Beat Clock (24 PPQN) BPM Estimator */
    {
        MidiClockTracker_t clk;
        uint8_t bpm = 0;
        uint32_t t = 1000;
        uint8_t i;

        MidiClockInit(&clk);

        /* 120 BPM = 500 ms per 24 ticks (~20.833 ms/tick) */
        assert(MidiClockOnTick(&clk, t, &bpm) == 0);
        for (i = 1; i < 24; i++) {
            assert(MidiClockOnTick(&clk, t + (uint32_t)((i * 500U) / 24U), &bpm) == 0);
        }
        assert(MidiClockOnTick(&clk, t + 500U, &bpm) == 1);
        assert(bpm == 120U);

        /* Next steady 120 BPM quarter should NOT spam redundant updates */
        t += 500U;
        for (i = 1; i < 24; i++) {
            assert(MidiClockOnTick(&clk, t + (uint32_t)((i * 500U) / 24U), &bpm) == 0);
        }
        assert(MidiClockOnTick(&clk, t + 500U, &bpm) == 0);

        /* Fast lock when jumping to 150 BPM (400 ms per quarter) */
        t += 500U;
        for (i = 1; i < 24; i++) {
            assert(MidiClockOnTick(&clk, t + (uint32_t)((i * 400U) / 24U), &bpm) == 0);
        }
        assert(MidiClockOnTick(&clk, t + 400U, &bpm) == 1);
        assert(bpm == 150U);

        /* Stale gap (> 2000 ms) resets cleanly without false low BPM */
        t += 400U + 3000U;
        assert(MidiClockOnTick(&clk, t, &bpm) == 0);
        for (i = 1; i < 24; i++) {
            assert(MidiClockOnTick(&clk, t + (uint32_t)((i * 600U) / 24U), &bpm) == 0);
        }
        assert(MidiClockOnTick(&clk, t + 600U, &bpm) == 1);
        assert(bpm == 100U);
    }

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
