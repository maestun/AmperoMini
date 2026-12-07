import struct
import sys
import tempfile
import unittest
import wave
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parents[1]
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import drum_tool


class TestDrumTool(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tone_blob, cls.style_blob = drum_tool.parse_drum_data_c(drum_tool.DEFAULT_DRUM_DATA)
        cls.tones = drum_tool.decode_tones(cls.tone_blob)
        cls.styles = drum_tool.decode_styles(cls.style_blob, drum_tool.load_style_names())

    def test_tones_roundtrip_bit_identical(self):
        self.assertEqual(len(self.tones), 13)
        rebuilt = drum_tool.encode_tones(self.tones)
        self.assertEqual(rebuilt, self.tone_blob)

    def test_styles_roundtrip_exact(self):
        self.assertEqual(len(self.styles), 100)
        self.assertEqual(self.styles[0]["name"], "8Beat_1")
        self.assertEqual(self.styles[93]["name"], "Metronome 4/4")

        rebuilt_blob = drum_tool.encode_styles(self.styles)
        reparsed = drum_tool.decode_styles(rebuilt_blob, drum_tool.load_style_names())
        self.assertEqual(len(reparsed), 100)
        for orig, got in zip(self.styles, reparsed):
            self.assertEqual(got["total_ticks"], orig["total_ticks"])
            self.assertEqual(
                [(h["tick"], h["tone"], h["velocity"]) for h in got["hits"]],
                [(h["tick"], h["tone"], h["velocity"]) for h in orig["hits"]],
            )

    def test_midi_export_and_import_roundtrip(self):
        orig = self.styles[0]  # 8Beat_1
        with tempfile.TemporaryDirectory() as tmp:
            mid_path = Path(tmp) / "8beat.mid"
            drum_tool.export_style_to_midi(orig, mid_path, bpm=120)
            imported = drum_tool.import_midi_to_style(mid_path, index=0, name=orig["name"])

            self.assertEqual(imported["total_ticks"], orig["total_ticks"])
            self.assertEqual(
                sorted((h["tick"], h["tone"], h["velocity"]) for h in imported["hits"]),
                sorted((h["tick"], h["tone"], h["velocity"]) for h in orig["hits"]),
            )

    def test_sample_replace_resampling_and_safe_duration(self):
        with tempfile.TemporaryDirectory() as tmp:
            wav_path = Path(tmp) / "kick48k.wav"
            with wave.open(str(wav_path), "wb") as wf:
                wf.setnchannels(2)
                wf.setsampwidth(2)
                wf.setframerate(48000)
                frames = struct.pack("<hh", 20000, 20000) * 500
                wf.writeframes(frames)

            samples, sr = drum_tool.read_wav_int16_44k(wav_path, normalize=True)
            self.assertEqual(sr, 48000)
            mod_tones = [dict(t) for t in self.tones]
            mod_tones[1]["samples"] = samples
            mod_tones[1]["duration_ms"] = None
            blob = drum_tool.encode_tones(mod_tones)
            decoded = drum_tool.decode_tones(blob)
            # Verify drum_tone_init playback frame count never exceeds sample count
            frames_played = (decoded[1]["duration_ms"] * 44) // drum_tool.AUDIO_BUFF
            self.assertLessEqual(frames_played * drum_tool.AUDIO_BUFF, len(decoded[1]["samples"]))
            self.assertGreater(frames_played, 0)

    def test_render_preview_wav_and_grid(self):
        pcm = drum_tool.render_pattern_wav(self.tones, self.styles[93], bpm=120, loops=1)
        self.assertGreater(len(pcm), drum_tool.SAMPLE_RATE * 2)
        self.assertGreater(max(abs(s) for s in pcm), 1000)

        grid = drum_tool._render_grid(self.styles[93], step_ticks=60)
        self.assertIn("Metronome 4/4", grid)
        self.assertIn("rimshot", grid)
        self.assertIn("hh_closed", grid)


if __name__ == "__main__":
    unittest.main()
