import json
import struct
import sys
import tempfile
import unittest
import wave
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parents[1]
REPO_ROOT = TOOLS_DIR.parent
BIN_DIR = REPO_ROOT / "Tools" / "Bin"

if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import bank_tool
import bin_inspect
import ir_tool
import pack_usb


class TestBinTools(unittest.TestCase):
    def test_ir_roundtrip_bit_identical(self):
        orig = (BIN_DIR / "SysWavIR.bin").read_bytes()
        entries = ir_tool.parse_ir_bank(orig)
        self.assertEqual(len(entries), 60)
        self.assertEqual(entries[0][0], "Super Zep 1x6")

        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            # Write all 60 to 24-bit WAVs and pack back
            manifest = []
            for idx, (name, samples) in enumerate(entries):
                wav_name = f"{idx:02d}.wav"
                ir_tool.write_wav_24bit(tmp_path / wav_name, samples)
                manifest.append({"slot": idx, "name": name, "wav": wav_name})
            (tmp_path / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")

            rebuilt = bytearray()
            for item in manifest:
                q23, sr = ir_tool.wav_to_q23_1024(tmp_path / item["wav"])
                self.assertEqual(sr, 44100)
                rebuilt.extend(ir_tool.encode_ir_entry(item["name"], q23))

            self.assertEqual(bytes(rebuilt), orig)

    def test_ir_wav_formats_and_resampling(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            # 16-bit stereo 48 kHz WAV impulse
            wav_path = tmp_path / "test48k.wav"
            with wave.open(str(wav_path), "wb") as wf:
                wf.setnchannels(2)
                wf.setsampwidth(2)
                wf.setframerate(48000)
                frames = struct.pack("<hh", 16384, 16384) + struct.pack("<hh", 0, 0) * 199
                wf.writeframes(frames)

            q23, sr = ir_tool.wav_to_q23_1024(wav_path, normalize_peak=True)
            self.assertEqual(sr, 48000)
            self.assertEqual(len(q23), 1024)
            self.assertEqual(q23[0], ir_tool.Q23_MAX)
            self.assertEqual(q23[-1], 0)

    def test_bank_roundtrip_and_edit(self):
        orig = (BIN_DIR / "SysBank.bin").read_bytes()
        presets = bank_tool.parse_bank(orig)
        self.assertEqual(len(presets), 99)
        self.assertTrue(all(p["crc_valid"] for p in presets))
        self.assertEqual(presets[0]["preset_name"], "WelcomeToAmpero ")

        rebuilt = bank_tool.build_bank(presets)
        self.assertEqual(len(rebuilt), len(orig))
        # Normalized NUL-padded name tails are valid and re-parse identically
        reparsed_orig = bank_tool.parse_bank(rebuilt)
        self.assertEqual(reparsed_orig, presets)
        self.assertEqual(bank_tool.build_bank(reparsed_orig), rebuilt)

        # Edit a preset and verify new CRC is valid
        presets[0]["preset_name"] = "Custom Clean"
        presets[0]["patch_vol"] = 200
        edited = bank_tool.build_bank(presets)
        reparsed = bank_tool.parse_bank(edited)
        self.assertTrue(all(p["crc_valid"] for p in reparsed))
        self.assertEqual(reparsed[0]["preset_name"], "Custom Clean")
        self.assertEqual(reparsed[0]["patch_vol"], 200)

    def test_app_and_usb_package_inspection(self):
        mcu_path = BIN_DIR / "MainMCU.bin"
        dsp_path = BIN_DIR / "MainDSP.bin"
        if not (mcu_path.exists() and dsp_path.exists()):
            self.skipTest("Built MainMCU.bin/MainDSP.bin not present (run `make pack` first)")
        mcu_bytes = mcu_path.read_bytes()
        dsp_bytes = dsp_path.read_bytes()
        ir_bytes = (BIN_DIR / "SysWavIR.bin").read_bytes()
        bank_bytes = (BIN_DIR / "SysBank.bin").read_bytes()

        mcu_hdr = bin_inspect.parse_app_header(mcu_bytes)
        self.assertIsNotNone(mcu_hdr)
        self.assertEqual(mcu_hdr["trailing_padding"], 0)

        dsp_hdr = bin_inspect.parse_app_header(dsp_bytes)
        self.assertIsNotNone(dsp_hdr)
        dsp_sdram = dsp_bytes[bin_inspect.APP_HEADER.size + dsp_hdr["rom_size"] : dsp_hdr["payload_total"]]
        mp50 = bin_inspect.find_mp50_package(dsp_sdram)
        self.assertIsNotNone(mp50)
        self.assertTrue(mp50["crc_valid"])
        self.assertEqual(sum(c for _, c, _ in mp50["groups"]), 248)

        # Build and unpack a FRMW USB package round-trip
        pkg_bytes = pack_usb.build_package((3, 2, 2, 0), (mcu_bytes, dsp_bytes, ir_bytes, bank_bytes))
        parsed = bin_inspect.parse_usb_package(pkg_bytes)
        self.assertIsNotNone(parsed)
        self.assertTrue(parsed["checksum_valid"])
        self.assertEqual(parsed["version"], "V2.2.0")
        self.assertEqual(parsed["segments"]["MainMCU.bin"][2], mcu_bytes)
        self.assertEqual(parsed["segments"]["SysWavIR.bin"][2], ir_bytes)
        self.assertEqual(parsed["segments"]["SysBank.bin"][2], bank_bytes)
        # MainDSP in FRMW has USB padding; stripping back to payload_total recovers exact MainDSP.bin
        dsp_seg = parsed["segments"]["MainDSP.bin"][2]
        dsp_seg_hdr = bin_inspect.parse_app_header(dsp_seg)
        self.assertEqual(dsp_seg[: dsp_seg_hdr["payload_total"]], dsp_bytes)


if __name__ == "__main__":
    unittest.main()
