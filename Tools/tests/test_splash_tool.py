import os
import struct
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parents[1]
REPO_ROOT = TOOLS_DIR.parent

if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import splash_tool


def make_minimal_gif(
    width: int = 16,
    height: int = 8,
    frames: int = 1,
    delay_cs: int = 4,
    disposal: int = 1,
    include_gce: bool = True,
    version: bytes = b"GIF89a",
    palette=None,
    frame0_pixels: bytes = None,
) -> bytes:
    """Build a valid minimal GIF87a/GIF89a stream without external dependencies."""
    if palette is None:
        palette = [(0, 0, 0), (255, 255, 255)]
    pal_count = len(palette)
    size_bits = splash_tool._palette_size_bits(pal_count)
    actual_count = 1 << (size_bits + 1)
    padded_pal = list(palette) + [(0, 0, 0)] * (actual_count - pal_count)
    min_cs = max(2, (actual_count - 1).bit_length())

    out = bytearray()
    out.extend(version)
    out.extend(struct.pack("<HHBBB", width, height, 0x80 | size_bits, 0, 0))
    for r, g, b in padded_pal:
        out.extend(bytes((r, g, b)))
    if frames > 1 and version == b"GIF89a":
        out.extend(b"\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00")
    for idx in range(frames):
        if include_gce and version == b"GIF89a":
            g_packed = (disposal & 7) << 2
            out.extend(struct.pack("<BBBBHBB", 0x21, 0xF9, 4, g_packed, delay_cs, 0, 0))
        if idx == 0 and frame0_pixels is not None:
            out.extend(struct.pack("<BHHHHB", 0x2C, 0, 0, width, height, 0x00))
            out.append(min_cs)
            out.extend(splash_tool._pack_subblocks(splash_tool.lzw_encode(frame0_pixels, min_cs)))
        else:
            out.extend(struct.pack("<BHHHHB", 0x2C, idx % width, 0, 1, 1, 0x00))
            out.append(min_cs)
            out.extend(splash_tool._pack_subblocks(splash_tool.lzw_encode(bytes([0]), min_cs)))
    out.append(0x3B)
    return bytes(out)


def decode_frame0_rgb(gif_bytes: bytes):
    """Decode Frame 0 of a GIF into (width, height, list_of_rgb_tuples)."""
    w, h, lsd_packed, _, _ = struct.unpack_from("<HHBBB", gif_bytes, 6)
    pos = 13
    gct = []
    if lsd_packed & 0x80:
        cnt = 1 << ((lsd_packed & 7) + 1)
        gct = [(gif_bytes[pos + 3 * i], gif_bytes[pos + 3 * i + 1], gif_bytes[pos + 3 * i + 2]) for i in range(cnt)]
        pos += 3 * cnt

    while pos < len(gif_bytes):
        b = gif_bytes[pos]
        if b == 0x21:
            pos += 2
            while True:
                blen = gif_bytes[pos]
                pos += 1
                if blen == 0:
                    break
                pos += blen
        elif b == 0x2C:
            _, _, iw, ih, ipacked = struct.unpack_from("<HHHHB", gif_bytes, pos + 1)
            pos += 10
            pal = gct
            if ipacked & 0x80:
                cnt = 1 << ((ipacked & 7) + 1)
                pal = [
                    (gif_bytes[pos + 3 * i], gif_bytes[pos + 3 * i + 1], gif_bytes[pos + 3 * i + 2])
                    for i in range(cnt)
                ]
                pos += 3 * cnt
            min_cs = gif_bytes[pos]
            pos += 1
            chunks = []
            while True:
                blen = gif_bytes[pos]
                pos += 1
                if blen == 0:
                    break
                chunks.append(gif_bytes[pos : pos + blen])
                pos += blen
            px = splash_tool.lzw_decode(b"".join(chunks), min_cs, iw * ih)
            return iw, ih, [pal[i] for i in px]
        else:
            raise AssertionError(f"unexpected GIF byte 0x{b:02X}")
    raise AssertionError("no frame 0 found")


class TestSplashTool(unittest.TestCase):
    def test_assets_power_on_gif_and_generated_c_sync(self):
        src_gif = splash_tool.DEFAULT_SOURCE_GIF
        self.assertTrue(src_gif.is_file(), f"missing {src_gif}")
        expected_gif = splash_tool.pad_gif_to_canvas(src_gif.read_bytes())
        expected_rep = splash_tool.parse_gif(expected_gif)
        self.assertEqual((expected_rep.width, expected_rep.height), (800, 480))
        self.assertEqual(expected_rep.warnings, [])

        # Verify generated Power_ON.c matches Assets/Power_ON.gif (--pad-black)
        gen_c = splash_tool.DEFAULT_POWER_ON_C
        if gen_c.is_file():
            sym, _, embedded = splash_tool.extract_gif_from_c(gen_c)
            self.assertEqual(sym, "_acPower_ON")
            self.assertEqual(embedded, expected_gif)
            self.assertIn("const U32 _acPower_ON_size = sizeof(_acPower_ON);", gen_c.read_text(encoding="utf-8"))

        # Verify power_on_screen.c uses decoupled unsized extern + _acPower_ON_size
        screen_text = splash_tool.DEFAULT_POWER_ON_SCREEN_C.read_text(encoding="utf-8")
        self.assertIn("extern const unsigned char _acPower_ON[];", screen_text)
        self.assertIn("_acPower_ON_size", screen_text)

    def test_pad_noop_for_800x480_and_strict_bin2c_roundtrip(self):
        orig_gif_path = REPO_ROOT / "Assets" / "Power_ON.orig.gif"
        if not orig_gif_path.is_file():
            self.skipTest("Assets/Power_ON.orig.gif not present")
        orig_bytes = orig_gif_path.read_bytes()
        # Already 800x480: pad_gif_to_canvas must be a strict byte-for-byte no-op
        self.assertEqual(splash_tool.pad_gif_to_canvas(orig_bytes), orig_bytes)

        c_src = splash_tool.generate_bin2c_source(orig_bytes, include_size_symbol=False)
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "Power_ON.c"
            p.write_bytes(c_src)
            sym, expr, extracted = splash_tool.extract_gif_from_c(p)
            self.assertEqual(sym, "_acPower_ON")
            self.assertEqual(expr, f"{len(orig_bytes)}UL + 1")
            self.assertEqual(extracted, orig_bytes)

    def test_pad_small_gif_grows_palette_and_centers_pixels(self):
        # 4x2 GIF with 2 non-black colors -> must grow GCT to include true (0,0,0) black
        pal = [(100, 150, 200), (220, 50, 10)]
        f0 = bytes([0, 1, 1, 0, 1, 0, 0, 1])
        small = make_minimal_gif(width=4, height=2, frames=2, palette=pal, frame0_pixels=f0)

        padded = splash_tool.pad_gif_to_canvas(small, target_w=10, target_h=6)
        rep = splash_tool.parse_gif(padded)
        self.assertEqual((rep.width, rep.height), (10, 6))
        self.assertEqual(len(rep.frames), 2)
        # dx = (10-4)//2 = 3, dy = (6-2)//2 = 2
        self.assertEqual((rep.frames[0].left, rep.frames[0].top, rep.frames[0].width, rep.frames[0].height), (0, 0, 10, 6))
        self.assertEqual((rep.frames[1].left, rep.frames[1].top), (1 + 3, 0 + 2))

        pw, ph, rgb = decode_frame0_rgb(padded)
        self.assertEqual((pw, ph), (10, 6))
        for y in range(6):
            for x in range(10):
                px = rgb[y * 10 + x]
                if 3 <= x < 7 and 2 <= y < 4:
                    self.assertEqual(px, pal[f0[(y - 2) * 4 + (x - 3)]])
                else:
                    self.assertEqual(px, (0, 0, 0))

    def test_pad_256_nonblack_palette_unused_and_all_used(self):
        # 256 non-black colors: test Case A (unused slot) and Case B (all 256 used on Frame 0)
        pal = [(max(1, i), (i * 3) & 0xFF, (255 - i) & 0xFF) for i in range(256)]

        # Case A: 4x4 frame using only indices 0..15 -> unused slot becomes (0,0,0) in Frame 0 LCT
        f0_partial = bytes(range(16))
        gif_a = make_minimal_gif(width=4, height=4, frames=2, palette=pal, frame0_pixels=f0_partial)
        pad_a = splash_tool.pad_gif_to_canvas(gif_a, target_w=10, target_h=8)
        rep_a = splash_tool.parse_gif(pad_a)
        self.assertTrue(rep_a.frames[0].has_lct)
        self.assertFalse(rep_a.frames[1].has_lct)
        _, _, rgb_a = decode_frame0_rgb(pad_a)
        self.assertEqual(rgb_a[0], (0, 0, 0))
        # Centered pixel (dx=3, dy=2) must match pal[0] exactly
        self.assertEqual(rgb_a[2 * 10 + 3], pal[0])

        # Case B: 16x16 frame using ALL 256 non-black indices -> merges 2 closest, border is pure black
        f0_all = bytes(range(256))
        gif_b = make_minimal_gif(width=16, height=16, frames=1, palette=pal, frame0_pixels=f0_all)
        pad_b = splash_tool.pad_gif_to_canvas(gif_b, target_w=20, target_h=20)
        _, _, rgb_b = decode_frame0_rgb(pad_b)
        self.assertEqual(rgb_b[0], (0, 0, 0))
        self.assertEqual(rgb_b[19 * 20 + 19], (0, 0, 0))

    def test_build_if_needed_and_update_screen_extern(self):
        gif_bytes = make_minimal_gif(width=320, height=200, frames=3, delay_cs=4)

        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            gif_path = tmp_path / "custom.gif"
            out_c_path = tmp_path / "Power_ON.c"
            screen_c_path = tmp_path / "power_on_screen.c"

            gif_path.write_bytes(gif_bytes)
            screen_c_path.write_text(
                '#include "power_on_screen.h"\r\n\r\n'
                "extern const unsigned char _acPower_ON[608827UL + 1];\r\n",
                encoding="utf-8",
            )

            rc = splash_tool.main(
                [
                    "build",
                    str(gif_path),
                    "-o",
                    str(out_c_path),
                    "--update-screen",
                    str(screen_c_path),
                ]
            )
            self.assertEqual(rc, 0)

            sym, expr, extracted = splash_tool.extract_gif_from_c(out_c_path)
            self.assertEqual(sym, "_acPower_ON")
            self.assertEqual(expr, f"{len(gif_bytes)}UL + 1")
            self.assertEqual(extracted, gif_bytes)

            updated_screen = screen_c_path.read_text(encoding="utf-8")
            self.assertIn(
                f"extern const unsigned char _acPower_ON[{len(gif_bytes)}UL + 1];",
                updated_screen,
            )

            # Ensure --if-needed skips rewriting when output is newer than input & tool
            future_ts = max(gif_path.stat().st_mtime, Path(splash_tool.__file__).stat().st_mtime) + 60
            os.utime(out_c_path, (future_ts, future_ts))
            rc2 = splash_tool.main(["build", str(gif_path), "--if-needed", "-o", str(out_c_path)])
            self.assertEqual(rc2, 0)
            self.assertAlmostEqual(out_c_path.stat().st_mtime, future_ts, delta=1.0)

    def test_delay_rewriting_and_hw_compensation(self):
        gif_bytes = make_minimal_gif(width=100, height=100, frames=2, delay_cs=4)
        comp = splash_tool.rewrite_gif_delays(gif_bytes, compensate_hw_timing=True)
        rep = splash_tool.parse_gif(comp)
        self.assertEqual([f.delay_cs for f in rep.frames], [5, 5])
        self.assertEqual(rep.hardware_duration_ms, 80)

        gif87 = make_minimal_gif(width=64, height=64, frames=1, include_gce=False, version=b"GIF87a")
        retimed = splash_tool.rewrite_gif_delays(gif87, fixed_delay_cs=10)
        rep87 = splash_tool.parse_gif(retimed)
        self.assertEqual(rep87.version, "GIF89a")
        self.assertEqual(rep87.frames[0].delay_cs, 10)
        self.assertEqual(rep87.hardware_duration_ms, 80)

    def test_oversize_rejected_and_warnings_reported(self):
        oversize_gif = make_minimal_gif(width=1024, height=600, frames=1, disposal=3)
        rep = splash_tool.parse_gif(oversize_gif)
        self.assertTrue(any("exceed Ampero Mini LCD" in w for w in rep.warnings))
        self.assertTrue(any("disposal method 3" in w for w in rep.warnings))

        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            gif_path = tmp_path / "big.gif"
            out_c_path = tmp_path / "big.c"
            gif_path.write_bytes(oversize_gif)

            rc = splash_tool.main(["build", str(gif_path), "-o", str(out_c_path)])
            self.assertNotEqual(rc, 0)
            self.assertFalse(out_c_path.exists())

            rc_force = splash_tool.main(
                ["build", str(gif_path), "-o", str(out_c_path), "--allow-oversize"]
            )
            self.assertEqual(rc_force, 0)
            self.assertTrue(out_c_path.exists())


if __name__ == "__main__":
    unittest.main()
