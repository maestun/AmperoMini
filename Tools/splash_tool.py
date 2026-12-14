#!/usr/bin/env python3
"""Inspect, extract, pad, and build Ampero Mini boot splashscreen GIF assets.

Format of MainMCU/GUI/Assets/Images/Power_ON.c and MainMCU/GUI/Screens/power_on_screen.c:
  - Power_ON.c is generated in SEGGER Bin2C format:
      const unsigned char _acPower_ON[<gif_len>UL + 1] = {
        0x47, 0x49, ..., 0x3B, 0x00
      };
      const U32 _acPower_ON_size = sizeof(_acPower_ON);
    containing the raw GIF89a/GIF87a file followed by a single 0x00 NUL byte,
    formatted at 40 uppercase hex bytes per line with CRLF line endings.
  - power_on_screen.c references `extern const unsigned char _acPower_ON[];` and
    `extern const U32 _acPower_ON_size;` so Assets/Power_ON.gif can change size
    freely at compile time without editing power_on_screen.c.
  - Display & playback behavior on Ampero Mini:
      * Native LCD resolution: 800 x 480. With `--pad-black`, any GIF smaller
        than 800 x 480 is expanded in pure Python (no ImageMagick/Pillow needed)
        to an 800 x 480 canvas with solid black (0, 0, 0) pixels centered around
        the original animation.
      * Each frame is played once (0..NumImages-1); NETSCAPE2.0 loop count is ignored.
      * Hardware frame delay is ImageInfo.Delay ? ImageInfo.Delay * 8 : 80 ms
        (i.e. 8 ms per GIF centisecond tick instead of the standard 10 ms).
      * After frame 0, DrawCustomSplashLabel() draws "Custom Firmware <VER>"
        centered at (400, 415) (~y=415..445). Delta frames touching that band
        will paint over the label unless transparent there.
      * emWin V5.38 supports standard LZW up to 12 bits and 256-color palettes.
        Disposal method 3 ("restore to previous") is not reliably supported by
        GUI_GIF_DrawSub; prefer disposal 0, 1 ("do not dispose"), or 2 ("bg").

Zero external dependencies for inspect, extract, black-border padding, timing
adjustment, and build. Optional Pillow (`pip install pillow`) enables `--fit`.
"""

import argparse
from dataclasses import dataclass, field
from pathlib import Path
import re
import struct
import sys
from typing import List, Optional, Tuple


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SOURCE_GIF = PROJECT_ROOT / "Assets" / "Power_ON.gif"
DEFAULT_POWER_ON_C = PROJECT_ROOT / "MainMCU" / "GUI" / "Assets" / "Images" / "Power_ON.c"
DEFAULT_POWER_ON_SCREEN_C = PROJECT_ROOT / "MainMCU" / "GUI" / "Screens" / "power_on_screen.c"
DEFAULT_OUTPUT_GIF = PROJECT_ROOT / "Tools" / "Output" / "Power_ON.gif"

LCD_WIDTH = 800
LCD_HEIGHT = 480
LABEL_Y_START = 415
LABEL_Y_END = 445

# MainMCU flash slot capacity from Tools/pack_usb.py: (128 + 512 + 5*1024) KiB = 5,898,240 B.
# Stock MainMCU (with 608,828 B Power_ON.c) uses ~4.77 MB, leaving ~1.13 MB headroom.
STOCK_POWER_ON_SIZE = 608827
SOFT_MAX_GIF_BYTES = 1_650_000  # ~1.57 MiB conservative flash headroom warning threshold

BIN2C_BYTES_PER_LINE = 40
BIN2C_HEADER = (
    "/*\r\n"
    " * 提供开机界面逐帧播放的 GIF 动画数据。\r\n"
    " * Provides GIF animation data for frame-by-frame playback on the startup screen.\r\n"
    " *\r\n"
    " * Generated with SEGGER Bin2C.\r\n"
    " * Copyright (C) 2014\r\n"
    " * Segger Microcontroller GmbH & Co. KG\r\n"
    " */\r\n"
    "\r\n"
    '#include "GUI.h"\r\n'
    '#include "config.h"\r\n'
    "#ifndef GUI_CONST_STORAGE\r\n"
    "  #define GUI_CONST_STORAGE const\r\n"
    "#endif\r\n"
    "\r\n"
)

_C_ARRAY_RE = re.compile(
    r"const\s+unsigned\s+char\s+(?P<symbol>[A-Za-z_][A-Za-z0-9_]*)\s*"
    r"\[\s*(?P<size_expr>[^\]]+)\s*\]\s*=\s*\{(?P<body>.*?)\}\s*;",
    re.DOTALL,
)
_HEX_BYTE_RE = re.compile(r"0[xX]([0-9A-Fa-f]{1,2})")
_C_COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\r\n]*", re.DOTALL)


@dataclass
class GifFrameInfo:
    index: int
    left: int
    top: int
    width: int
    height: int
    has_lct: bool
    lct_colors: int
    interlaced: bool
    lzw_min_code_size: int
    lzw_data_bytes: int
    disposal: int = 0
    user_input: bool = False
    has_transparency: bool = False
    transparent_index: int = 0
    delay_cs: int = 0  # centiseconds (1/100 s)
    gce_delay_offset: Optional[int] = None  # byte offset of 2-byte LE delay in GIF stream


@dataclass
class GifReport:
    version: str
    size_bytes: int
    width: int
    height: int
    has_gct: bool
    gct_colors: int
    color_resolution: int
    gct_sorted: bool
    bg_color_index: int
    pixel_aspect_ratio: int
    gct_non_black: int
    loop_count: Optional[int]
    frames: List[GifFrameInfo] = field(default_factory=list)
    trailing_bytes: int = 0
    warnings: List[str] = field(default_factory=list)

    @property
    def standard_duration_ms(self) -> int:
        return sum(f.delay_cs * 10 for f in self.frames)

    @property
    def hardware_duration_ms(self) -> int:
        # Mirrors power_on_screen.c: GUI_Delay(ImageInfo.Delay ? ImageInfo.Delay * 8 : 80);
        return sum((f.delay_cs * 8 if f.delay_cs else 80) for f in self.frames)

    @property
    def x_pos(self) -> int:
        return (LCD_WIDTH - self.width) // 2

    @property
    def y_pos(self) -> int:
        return (LCD_HEIGHT - self.height) // 2

    @property
    def delta_bbox(self) -> Optional[Tuple[int, int, int, int]]:
        if len(self.frames) <= 1:
            return None
        min_x = min(f.left for f in self.frames[1:])
        min_y = min(f.top for f in self.frames[1:])
        max_x = max(f.left + f.width for f in self.frames[1:])
        max_y = max(f.top + f.height for f in self.frames[1:])
        return (min_x, min_y, max_x, max_y)

    @property
    def delta_overlaps_label(self) -> bool:
        bbox = self.delta_bbox
        if bbox is None:
            return False
        _, min_y, _, max_y = bbox
        abs_min_y = self.y_pos + min_y
        abs_max_y = self.y_pos + max_y
        return abs_max_y > LABEL_Y_START and abs_min_y < LABEL_Y_END


def lzw_decode(data: bytes, min_code_size: int, expected_pixels: int) -> bytes:
    """Standard GIF variable-width LSB-first LZW decoder (max 12-bit codes)."""
    clear_code = 1 << min_code_size
    eoi_code = clear_code + 1
    code_size = min_code_size + 1
    next_code = eoi_code + 1
    code_mask = (1 << code_size) - 1

    base_table = [bytes([i]) for i in range(clear_code)]
    table = base_table + [b"", b""]

    out = bytearray()
    bit_buf = 0
    bit_cnt = 0
    pos = 0
    data_len = len(data)
    prev_seq = None

    while len(out) < expected_pixels:
        while bit_cnt < code_size:
            if pos >= data_len:
                break
            bit_buf |= data[pos] << bit_cnt
            bit_cnt += 8
            pos += 1
        if bit_cnt < code_size:
            break
        code = bit_buf & code_mask
        bit_buf >>= code_size
        bit_cnt -= code_size

        if code == clear_code:
            code_size = min_code_size + 1
            next_code = eoi_code + 1
            code_mask = (1 << code_size) - 1
            table = base_table + [b"", b""]
            prev_seq = None
            continue
        if code == eoi_code:
            break

        if code < len(table):
            seq = table[code]
        elif code == len(table) and prev_seq is not None:
            seq = prev_seq + prev_seq[:1]
        else:
            raise ValueError(f"invalid GIF LZW code {code} (table size {len(table)})")

        out.extend(seq)

        if prev_seq is not None and next_code < 4096:
            table.append(prev_seq + seq[:1])
            next_code += 1
            if next_code > code_mask and code_size < 12:
                code_size += 1
                code_mask = (1 << code_size) - 1
        prev_seq = seq

    if len(out) < expected_pixels:
        out.extend(b"\x00" * (expected_pixels - len(out)))
    return bytes(out[:expected_pixels])


def lzw_encode(pixels: bytes, min_code_size: int) -> bytes:
    """Standard GIF variable-width LSB-first LZW encoder (max 12-bit codes)."""
    clear_code = 1 << min_code_size
    eoi_code = clear_code + 1
    code_size = min_code_size + 1
    next_code = eoi_code + 1
    max_code = (1 << code_size) - 1

    out = bytearray()
    bit_buf = 0
    bit_cnt = 0

    def emit(code: int) -> None:
        nonlocal bit_buf, bit_cnt
        bit_buf |= code << bit_cnt
        bit_cnt += code_size
        while bit_cnt >= 8:
            out.append(bit_buf & 0xFF)
            bit_buf >>= 8
            bit_cnt -= 8

    table = {}
    emit(clear_code)

    if pixels:
        prefix = pixels[0]
        for px in pixels[1:]:
            key = (prefix << 8) | px
            nxt = table.get(key)
            if nxt is not None:
                prefix = nxt
            else:
                emit(prefix)
                if next_code < 4096:
                    table[key] = next_code
                    if next_code > max_code and code_size < 12:
                        code_size += 1
                        max_code = (1 << code_size) - 1
                    next_code += 1
                else:
                    emit(clear_code)
                    table.clear()
                    code_size = min_code_size + 1
                    next_code = eoi_code + 1
                    max_code = (1 << code_size) - 1
                prefix = px
        emit(prefix)

    emit(eoi_code)
    if bit_cnt > 0:
        out.append(bit_buf & 0xFF)
    return bytes(out)


def _deinterlace(pixels: bytes, width: int, height: int) -> bytes:
    out = bytearray(width * height)
    src_row = 0
    for start, step in ((0, 8), (4, 8), (2, 4), (1, 2)):
        for dst_y in range(start, height, step):
            out[dst_y * width : (dst_y + 1) * width] = pixels[src_row * width : (src_row + 1) * width]
            src_row += 1
    return bytes(out)


def _pack_subblocks(data: bytes) -> bytes:
    out = bytearray()
    for off in range(0, len(data), 255):
        chunk = data[off : off + 255]
        out.append(len(chunk))
        out.extend(chunk)
    out.append(0)
    return bytes(out)


def _palette_size_bits(num_colors: int) -> int:
    # GIF packed size field N encodes 2^(N+1) colors (N in 0..7 -> 2..256 colors)
    n = 0
    while (1 << (n + 1)) < num_colors and n < 7:
        n += 1
    return n


def pad_gif_to_canvas(
    gif_bytes: bytes,
    target_w: int = LCD_WIDTH,
    target_h: int = LCD_HEIGHT,
) -> bytes:
    """Expand a GIF smaller than target_w x target_h by centering it on a black canvas.

    Pure Python (no ImageMagick/Pillow required):
      - If the GIF is already target_w x target_h, returns gif_bytes unchanged.
      - Frame 0 is decoded, composited centered onto a solid black (0, 0, 0)
        target_w x target_h canvas, and LZW-re-encoded. If (0, 0, 0) is not in
        the palette:
          * palettes with < 256 colors are grown to include (0, 0, 0);
          * 256-color palettes get a Frame-0 Local Color Table assigning an
            unused Frame-0 slot to (0, 0, 0) (or merging the two closest RGB
            entries on Frame 0 if all 256 colors are used), leaving the Global
            Color Table untouched for frames 1..N-1.
      - Frames 1..N-1 keep their exact LZW data untouched with (left, top)
        shifted by ((target_w - w) // 2, (target_h - h) // 2).
    """
    report = parse_gif(gif_bytes)
    if report.width == target_w and report.height == target_h:
        return gif_bytes
    if report.width > target_w or report.height > target_h:
        raise ValueError(
            f"cannot pad GIF of size {report.width}x{report.height} into smaller canvas "
            f"{target_w}x{target_h}"
        )

    dx = (target_w - report.width) // 2
    dy = (target_h - report.height) // 2

    sig = gif_bytes[:6]
    _, _, lsd_packed, bg_idx, aspect = struct.unpack_from("<HHBBB", gif_bytes, 6)
    has_gct = bool((lsd_packed >> 7) & 1)
    gct_count = (1 << ((lsd_packed & 7) + 1)) if has_gct else 0
    pos = 13
    gct_bytes = gif_bytes[pos : pos + 3 * gct_count] if has_gct else b""
    pos += 3 * gct_count

    # Parse all top-level blocks in order
    blocks = []  # ("ext", label, raw_bytes) or ("frame", info_dict)
    pending_gce = None

    while pos < len(gif_bytes):
        b = gif_bytes[pos]
        if b == 0x3B:
            break
        elif b == 0x21:
            start = pos
            label = gif_bytes[pos + 1]
            pos += 2
            subblocks = []
            while True:
                blen = gif_bytes[pos]
                pos += 1
                if blen == 0:
                    break
                subblocks.append(gif_bytes[pos : pos + blen])
                pos += blen
            raw_ext = gif_bytes[start:pos]
            if label == 0xF9:
                pending_gce = (raw_ext, b"".join(subblocks))
            else:
                blocks.append(("ext", raw_ext))
        elif b == 0x2C:
            left, top, iw, ih, ipacked = struct.unpack_from("<HHHHB", gif_bytes, pos + 1)
            pos += 10
            has_lct = bool((ipacked >> 7) & 1)
            interlaced = bool((ipacked >> 6) & 1)
            lct_count = (1 << ((ipacked & 7) + 1)) if has_lct else 0
            lct_bytes = gif_bytes[pos : pos + 3 * lct_count] if has_lct else b""
            pos += 3 * lct_count
            lzw_min = gif_bytes[pos]
            pos += 1
            lzw_start = pos
            lzw_chunks = []
            while True:
                blen = gif_bytes[pos]
                pos += 1
                if blen == 0:
                    break
                lzw_chunks.append(gif_bytes[pos : pos + blen])
                pos += blen
            blocks.append(
                (
                    "frame",
                    {
                        "gce": pending_gce,
                        "left": left,
                        "top": top,
                        "w": iw,
                        "h": ih,
                        "packed": ipacked,
                        "has_lct": has_lct,
                        "interlaced": interlaced,
                        "lct_bytes": lct_bytes,
                        "lzw_min": lzw_min,
                        "lzw_raw_subblocks": gif_bytes[lzw_start:pos],
                        "lzw_stream": b"".join(lzw_chunks),
                    },
                )
            )
            pending_gce = None
        else:
            raise ValueError(f"unexpected GIF block 0x{b:02X} at offset {pos}")

    # Locate Frame 0 and prepare its expanded 800x480 canvas
    new_gct_bytes = gct_bytes
    new_lsd_packed = lsd_packed
    new_bg_idx = bg_idx
    new_sig = sig

    frame_num = 0
    emitted_blocks = bytearray()

    for kind, item in blocks:
        if kind == "ext":
            emitted_blocks.extend(item)
            continue

        if frame_num == 0:
            f0 = item
            f0_w, f0_h = f0["w"], f0["h"]
            f0_left, f0_top = f0["left"], f0["top"]
            f0_pixels = lzw_decode(f0["lzw_stream"], f0["lzw_min"], f0_w * f0_h)
            if f0["interlaced"]:
                f0_pixels = _deinterlace(f0_pixels, f0_w, f0_h)

            f0_has_trans = False
            f0_trans_idx = 0
            f0_disposal = 0
            f0_user_input = 0
            f0_delay_cs = 0
            if f0["gce"] is not None:
                g_packed, f0_delay_cs, f0_trans_idx = struct.unpack("<BHB", f0["gce"][1])
                f0_disposal = (g_packed >> 2) & 7
                f0_user_input = (g_packed >> 1) & 1
                f0_has_trans = bool(g_packed & 1)

            # Determine active palette for Frame 0
            if f0["has_lct"]:
                pal_raw = f0["lct_bytes"]
                using_lct = True
            elif has_gct:
                pal_raw = gct_bytes
                using_lct = False
            else:
                pal_raw = b"\x00\x00\x00\xFF\xFF\xFF"
                using_lct = True

            pal = [
                (pal_raw[3 * i], pal_raw[3 * i + 1], pal_raw[3 * i + 2])
                for i in range(len(pal_raw) // 3)
            ]

            new_f0_lct_bytes = f0["lct_bytes"] if f0["has_lct"] else b""
            new_f0_has_lct = f0["has_lct"]

            # Find or allocate a true black (0, 0, 0) index for the border
            black_idx = None
            for i, rgb in enumerate(pal):
                if rgb == (0, 0, 0):
                    black_idx = i
                    break

            if black_idx is not None:
                if not using_lct:
                    # Keep bg_idx pointing to black if Frame 0 uses disposal=2 or bg isn't black
                    if f0_disposal == 2 or (bg_idx < len(pal) and pal[bg_idx] != (0, 0, 0)):
                        new_bg_idx = black_idx
            elif len(pal) < 256:
                black_idx = len(pal)
                new_size = 1 << (_palette_size_bits(len(pal) + 1) + 1)
                pal.extend([(0, 0, 0)] * (new_size - len(pal)))
                packed_pal = b"".join(bytes(rgb) for rgb in pal)
                size_bits = _palette_size_bits(new_size)
                if using_lct:
                    new_f0_lct_bytes = packed_pal
                    new_f0_has_lct = True
                else:
                    new_gct_bytes = packed_pal
                    new_lsd_packed = (lsd_packed & 0xF8) | size_bits
                    new_bg_idx = black_idx
            else:
                # 256-entry palette with no (0, 0, 0): give Frame 0 a 256-entry LCT
                # so the GCT stays 100% untouched for frames 1..N-1.
                used = set(f0_pixels)
                if f0_has_trans:
                    used.discard(f0_trans_idx)
                unused = [i for i in range(256) if i not in used]
                lct_pal = list(pal)
                if unused:
                    black_idx = unused[-1]
                    lct_pal[black_idx] = (0, 0, 0)
                else:
                    # All 256 entries are used on Frame 0: merge the two closest RGB entries
                    best_dist = 1 << 30
                    best_pair = (0, 1)
                    for i in range(256):
                        r1, g1, b1 = lct_pal[i]
                        for j in range(i + 1, 256):
                            r2, g2, b2 = lct_pal[j]
                            d = (r1 - r2) ** 2 + (g1 - g2) ** 2 + (b1 - b2) ** 2
                            if d < best_dist:
                                best_dist = d
                                best_pair = (i, j)
                    keep_idx, drop_idx = best_pair
                    remap = bytes(keep_idx if i == drop_idx else i for i in range(256))
                    f0_pixels = f0_pixels.translate(remap)
                    black_idx = drop_idx
                    lct_pal[black_idx] = (0, 0, 0)

                new_f0_lct_bytes = b"".join(bytes(rgb) for rgb in lct_pal)
                new_f0_has_lct = True
                pal = lct_pal

            # Composite Frame 0 centered onto the solid black target_w x target_h canvas
            canvas = bytearray([black_idx]) * (target_w * target_h)
            for y in range(f0_h):
                dst_y = dy + f0_top + y
                if dst_y < 0 or dst_y >= target_h:
                    continue
                src_off = y * f0_w
                dst_off = dst_y * target_w + dx + f0_left
                if not f0_has_trans:
                    canvas[dst_off : dst_off + f0_w] = f0_pixels[src_off : src_off + f0_w]
                else:
                    row = f0_pixels[src_off : src_off + f0_w]
                    for x, px in enumerate(row):
                        if px != f0_trans_idx:
                            canvas[dst_off + x] = px

            # Emit Frame 0 GCE (opaque full-canvas; preserve delay & disposal)
            if f0["gce"] is not None:
                # If Frame 0 had disposal=2 ("restore to bg") and GCT has no black entry,
                # switch to disposal=1 so standard viewers don't flash a non-black border.
                out_disposal = f0_disposal
                if out_disposal == 2 and new_gct_bytes:
                    bg_rgb = tuple(new_gct_bytes[3 * new_bg_idx : 3 * new_bg_idx + 3])
                    if bg_rgb != (0, 0, 0):
                        out_disposal = 1
                out_g_packed = ((out_disposal & 7) << 2) | ((f0_user_input & 1) << 1)
                emitted_blocks.extend(
                    struct.pack("<BBBBHBB", 0x21, 0xF9, 4, out_g_packed, f0_delay_cs, 0, 0)
                )

            f0_pal_count = len(new_f0_lct_bytes) // 3 if new_f0_has_lct else len(new_gct_bytes) // 3
            f0_lct_bits = _palette_size_bits(f0_pal_count) if new_f0_has_lct else 0
            f0_packed = (0x80 | f0_lct_bits) if new_f0_has_lct else 0x00
            emitted_blocks.extend(
                struct.pack("<BHHHHB", 0x2C, 0, 0, target_w, target_h, f0_packed)
            )
            if new_f0_has_lct:
                emitted_blocks.extend(new_f0_lct_bytes)

            f0_lzw_min = max(2, (f0_pal_count - 1).bit_length())
            emitted_blocks.append(f0_lzw_min)
            emitted_blocks.extend(_pack_subblocks(lzw_encode(bytes(canvas), f0_lzw_min)))
        else:
            # Frames 1..N-1: keep GCE, LCT, and LZW data untouched; shift (left, top)
            if item["gce"] is not None:
                emitted_blocks.extend(item["gce"][0])
            emitted_blocks.extend(
                struct.pack(
                    "<BHHHHB",
                    0x2C,
                    item["left"] + dx,
                    item["top"] + dy,
                    item["w"],
                    item["h"],
                    item["packed"],
                )
            )
            if item["has_lct"]:
                emitted_blocks.extend(item["lct_bytes"])
            emitted_blocks.append(item["lzw_min"])
            emitted_blocks.extend(item["lzw_raw_subblocks"])

        frame_num += 1

    out = bytearray()
    out.extend(new_sig)
    out.extend(struct.pack("<HHBBB", target_w, target_h, new_lsd_packed, new_bg_idx, aspect))
    if has_gct:
        out.extend(new_gct_bytes)
    out.extend(emitted_blocks)
    out.append(0x3B)
    return bytes(out)


def parse_gif(data: bytes) -> GifReport:
    """Parse and validate a GIF87a/GIF89a byte stream using only Python stdlib."""
    if len(data) < 14:
        raise ValueError(f"GIF data too short ({len(data)} bytes)")

    sig = data[:6]
    if sig not in (b"GIF87a", b"GIF89a"):
        raise ValueError(f"invalid GIF signature: {sig!r} (expected b'GIF87a' or b'GIF89a')")

    width, height, packed, bg_idx, aspect = struct.unpack_from("<HHBBB", data, 6)
    has_gct = bool((packed >> 7) & 1)
    color_res = ((packed >> 4) & 7) + 1
    gct_sorted = bool((packed >> 3) & 1)
    gct_colors = (1 << ((packed & 7) + 1)) if has_gct else 0

    pos = 13
    gct_non_black = 0
    if has_gct:
        gct_end = pos + 3 * gct_colors
        if gct_end > len(data):
            raise ValueError("truncated Global Color Table")
        gct = data[pos:gct_end]
        gct_non_black = sum(1 for i in range(gct_colors) if gct[3 * i : 3 * i + 3] != b"\x00\x00\x00")
        pos = gct_end

    frames: List[GifFrameInfo] = []
    loop_count: Optional[int] = None
    pending_gce = None
    trailer_found = False

    while pos < len(data):
        introducer = data[pos]
        if introducer == 0x3B:  # Trailer
            pos += 1
            trailer_found = True
            break
        elif introducer == 0x21:  # Extension
            if pos + 2 > len(data):
                raise ValueError(f"truncated extension at offset {pos}")
            label = data[pos + 1]
            pos += 2
            subblocks = []
            first_subblock_offset = pos + 1
            while True:
                if pos >= len(data):
                    raise ValueError(f"unterminated extension 0x{label:02X}")
                blen = data[pos]
                pos += 1
                if blen == 0:
                    break
                if pos + blen > len(data):
                    raise ValueError(f"truncated extension sub-block at offset {pos}")
                subblocks.append(data[pos : pos + blen])
                pos += blen

            if label == 0xF9:  # Graphic Control Extension
                payload = b"".join(subblocks)
                if len(payload) != 4:
                    raise ValueError(f"invalid GCE length {len(payload)} (expected 4)")
                g_packed, delay_cs, trans_idx = struct.unpack("<BHB", payload)
                delay_offset = (
                    first_subblock_offset + 1
                    if len(subblocks) == 1 and len(subblocks[0]) == 4
                    else None
                )
                pending_gce = (
                    (g_packed >> 2) & 7,
                    bool((g_packed >> 1) & 1),
                    bool(g_packed & 1),
                    delay_cs,
                    trans_idx,
                    delay_offset,
                )
            elif label == 0xFF and len(subblocks) >= 2:  # Application Extension
                if subblocks[0] in (b"NETSCAPE2.0", b"ANIMEXTS1.0") and len(subblocks[1]) >= 3:
                    if subblocks[1][0] == 1:
                        loop_count = struct.unpack_from("<H", subblocks[1], 1)[0]
        elif introducer == 0x2C:  # Image Descriptor
            if pos + 10 > len(data):
                raise ValueError(f"truncated Image Descriptor at offset {pos}")
            left, top, iw, ih, ipacked = struct.unpack_from("<HHHHB", data, pos + 1)
            pos += 10
            has_lct = bool((ipacked >> 7) & 1)
            interlaced = bool((ipacked >> 6) & 1)
            lct_colors = (1 << ((ipacked & 7) + 1)) if has_lct else 0
            if has_lct:
                if pos + 3 * lct_colors > len(data):
                    raise ValueError(f"truncated Local Color Table in frame {len(frames)}")
                pos += 3 * lct_colors
            if pos >= len(data):
                raise ValueError(f"missing LZW minimum code size in frame {len(frames)}")
            lzw_min = data[pos]
            pos += 1
            lzw_bytes = 0
            while True:
                if pos >= len(data):
                    raise ValueError(f"unterminated image data in frame {len(frames)}")
                blen = data[pos]
                pos += 1
                if blen == 0:
                    break
                if pos + blen > len(data):
                    raise ValueError(f"truncated image data sub-block in frame {len(frames)}")
                lzw_bytes += blen
                pos += blen

            if pending_gce is not None:
                disposal, user_input, has_trans, delay_cs, trans_idx, delay_off = pending_gce
                pending_gce = None
            else:
                disposal, user_input, has_trans, delay_cs, trans_idx, delay_off = (0, False, False, 0, 0, None)

            frames.append(
                GifFrameInfo(
                    index=len(frames),
                    left=left,
                    top=top,
                    width=iw,
                    height=ih,
                    has_lct=has_lct,
                    lct_colors=lct_colors,
                    interlaced=interlaced,
                    lzw_min_code_size=lzw_min,
                    lzw_data_bytes=lzw_bytes,
                    disposal=disposal,
                    user_input=user_input,
                    has_transparency=has_trans,
                    transparent_index=trans_idx,
                    delay_cs=delay_cs,
                    gce_delay_offset=delay_off,
                )
            )
        else:
            raise ValueError(f"unexpected GIF block introducer 0x{introducer:02X} at offset {pos}")

    if not trailer_found:
        raise ValueError("missing GIF trailer byte (0x3B)")
    if not frames:
        raise ValueError("GIF contains zero image frames")

    report = GifReport(
        version=sig.decode("ascii"),
        size_bytes=len(data),
        width=width,
        height=height,
        has_gct=has_gct,
        gct_colors=gct_colors,
        color_resolution=color_res,
        gct_sorted=gct_sorted,
        bg_color_index=bg_idx,
        pixel_aspect_ratio=aspect,
        gct_non_black=gct_non_black,
        loop_count=loop_count,
        frames=frames,
        trailing_bytes=len(data) - pos,
    )

    # Compatibility checks for Ampero Mini / emWin V5.38
    if width > LCD_WIDTH or height > LCD_HEIGHT:
        report.warnings.append(
            f"dimensions {width}x{height} exceed Ampero Mini LCD ({LCD_WIDTH}x{LCD_HEIGHT}); "
            "XPos/YPos will be negative and image will clip or misrender"
        )
    if any(f.lzw_min_code_size < 2 or f.lzw_min_code_size > 8 for f in frames):
        report.warnings.append("unusual LZW minimum code size outside [2..8]; emWin may reject it")
    if any(f.disposal == 3 for f in frames):
        report.warnings.append(
            "one or more frames use disposal method 3 ('restore to previous'), which emWin "
            "GUI_GIF_DrawSub does not reliably support"
        )
    if any(f.interlaced for f in frames):
        report.warnings.append("one or more frames are interlaced (slower to decode on MCU)")
    if len(data) > SOFT_MAX_GIF_BYTES:
        report.warnings.append(
            f"GIF size ({len(data):,} B) exceeds conservative MainMCU flash headroom "
            f"({SOFT_MAX_GIF_BYTES:,} B); `make pack` may exceed MCU_APP_CAPACITY"
        )
    if report.trailing_bytes > 0:
        report.warnings.append(f"{report.trailing_bytes} extra trailing byte(s) after 0x3B trailer")

    return report


def extract_gif_from_c(c_path: Path) -> Tuple[str, str, bytes]:
    """Parse a SEGGER Bin2C C file and return (symbol, declared_size_expr, gif_bytes)."""
    text = c_path.read_text(encoding="utf-8", errors="replace")
    match = _C_ARRAY_RE.search(text)
    if not match:
        raise ValueError(f"could not find `const unsigned char <name>[...] = {{ ... }};` in {c_path}")

    symbol = match.group("symbol")
    size_expr = match.group("size_expr").strip()
    body_no_comments = _C_COMMENT_RE.sub("", match.group("body"))
    raw = bytes(int(h, 16) for h in _HEX_BYTE_RE.findall(body_no_comments))
    if not raw:
        raise ValueError(f"array `{symbol}` in {c_path} has no hex byte entries")

    # SEGGER Bin2C appends a single 0x00 terminator byte (declared as [<len>UL + 1]).
    if len(raw) >= 2 and raw[-1] == 0x00 and raw[-2] == 0x3B:
        gif_bytes = raw[:-1]
    elif raw[-1] == 0x3B:
        gif_bytes = raw
    else:
        gif_bytes = raw[:-1] if raw[-1] == 0x00 else raw

    parse_gif(gif_bytes)  # Validate extracted payload is a well-formed GIF
    return symbol, size_expr, gif_bytes


def rewrite_gif_delays(
    gif_bytes: bytes,
    fixed_delay_cs: Optional[int] = None,
    compensate_hw_timing: bool = False,
) -> bytes:
    """Adjust frame delays in-place inside GIF Graphic Control Extensions (no re-encoding).

    - fixed_delay_cs: set every existing GCE delay to this centisecond value (0..65535).
    - compensate_hw_timing: scale each non-zero GCE delay by 10/8 (1.25x) so Ampero Mini's
      `GUI_Delay(Delay * 8)` matches standard GIF 10 ms/tick timing.
    """
    report = parse_gif(gif_bytes)
    buf = bytearray(gif_bytes)
    missing_gce = 0

    for frame in report.frames:
        if frame.gce_delay_offset is None:
            missing_gce += 1
            continue
        if fixed_delay_cs is not None:
            new_delay = max(0, min(65535, int(fixed_delay_cs)))
        elif compensate_hw_timing:
            new_delay = max(1, min(65535, round(frame.delay_cs * 10 / 8))) if frame.delay_cs else 0
        else:
            continue
        struct.pack_into("<H", buf, frame.gce_delay_offset, new_delay)

    if missing_gce and fixed_delay_cs is not None:
        buf = bytearray(_ensure_gce_on_all_frames(bytes(buf), max(0, min(65535, int(fixed_delay_cs)))))

    return bytes(buf)


def _ensure_gce_on_all_frames(gif_bytes: bytes, default_delay_cs: int) -> bytes:
    """Ensure every Image Descriptor has a preceding GCE block (upgrading GIF87a -> GIF89a)."""
    out = bytearray()
    out.extend(b"GIF89a")
    out.extend(gif_bytes[6:13])
    packed = gif_bytes[10]
    pos = 13
    if packed & 0x80:
        gct_len = 3 * (1 << ((packed & 7) + 1))
        out.extend(gif_bytes[pos : pos + gct_len])
        pos += gct_len

    has_pending_gce = False
    while pos < len(gif_bytes):
        b = gif_bytes[pos]
        if b == 0x3B:
            out.append(0x3B)
            break
        elif b == 0x21:
            start = pos
            label = gif_bytes[pos + 1]
            pos += 2
            while True:
                blen = gif_bytes[pos]
                pos += 1
                if blen == 0:
                    break
                pos += blen
            if label == 0xF9:
                has_pending_gce = True
            out.extend(gif_bytes[start:pos])
        elif b == 0x2C:
            if not has_pending_gce:
                out.extend(struct.pack("<BBBBHBB", 0x21, 0xF9, 4, 0x04, default_delay_cs, 0, 0))
            has_pending_gce = False
            start = pos
            ipacked = gif_bytes[pos + 9]
            pos += 10
            if ipacked & 0x80:
                pos += 3 * (1 << ((ipacked & 7) + 1))
            pos += 1  # LZW min code size
            while True:
                blen = gif_bytes[pos]
                pos += 1
                if blen == 0:
                    break
                pos += blen
            out.extend(gif_bytes[start:pos])
        else:
            raise ValueError(f"unexpected GIF byte 0x{b:02X} at offset {pos}")

    return bytes(out)


def preprocess_gif_with_pillow(
    gif_path: Path,
    fit_mode: str,
    target_w: int,
    target_h: int,
    bg_rgb: Tuple[int, int, int],
    max_colors: int,
    max_frames: Optional[int] = None,
) -> bytes:
    """Optional Pillow pipeline to resize/fit/re-quantize any GIF to LCD bounds."""
    try:
        from PIL import Image, ImageSequence
    except ImportError as exc:
        raise RuntimeError(
            "Pillow is required for --fit/--resize/--max-colors. "
            "Install it with `python3 -m pip install pillow`, or pre-resize your GIF "
            f"to <= {LCD_WIDTH}x{LCD_HEIGHT} (smaller GIFs can be centered on black with --pad-black "
            "without Pillow or ImageMagick)."
        ) from exc

    import io

    frames_out = []
    durations_ms = []
    resample = getattr(Image, "Resampling", Image).LANCZOS

    with Image.open(gif_path) as im:
        for idx, frame in enumerate(ImageSequence.Iterator(im)):
            if max_frames is not None and idx >= max_frames:
                break
            dur = int(frame.info.get("duration", 40))
            rgba = frame.convert("RGBA")
            sw, sh = rgba.size

            if fit_mode == "contain":
                scale = min(target_w / sw, target_h / sh)
                nw, nh = max(1, round(sw * scale)), max(1, round(sh * scale))
                resized = rgba.resize((nw, nh), resample)
                canvas = Image.new("RGBA", (target_w, target_h), bg_rgb + (255,))
                canvas.alpha_composite(resized, ((target_w - nw) // 2, (target_h - nh) // 2))
            elif fit_mode == "cover":
                scale = max(target_w / sw, target_h / sh)
                nw, nh = max(1, round(sw * scale)), max(1, round(sh * scale))
                resized = rgba.resize((nw, nh), resample)
                cx = (nw - target_w) // 2
                cy = (nh - target_h) // 2
                cropped = resized.crop((cx, cy, cx + target_w, cy + target_h))
                canvas = Image.new("RGBA", (target_w, target_h), bg_rgb + (255,))
                canvas.alpha_composite(cropped)
            elif fit_mode == "stretch":
                resized = rgba.resize((target_w, target_h), resample)
                canvas = Image.new("RGBA", (target_w, target_h), bg_rgb + (255,))
                canvas.alpha_composite(resized)
            else:
                raise ValueError(f"unknown fit mode: {fit_mode}")

            pal = canvas.convert("RGB").quantize(colors=max(2, min(256, max_colors)))
            frames_out.append(pal)
            durations_ms.append(max(10, dur))

    if not frames_out:
        raise ValueError(f"no frames decoded from {gif_path}")

    buf = io.BytesIO()
    frames_out[0].save(
        buf,
        format="GIF",
        save_all=True,
        append_images=frames_out[1:],
        duration=durations_ms,
        loop=0,
        optimize=True,
        disposal=1,
    )
    return buf.getvalue()


def generate_bin2c_source(
    gif_bytes: bytes,
    symbol: str = "_acPower_ON",
    include_size_symbol: bool = True,
) -> bytes:
    """Generate a SEGGER Bin2C-compatible C source file (CRLF, 40 bytes/line, +1 NUL byte)."""
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", symbol):
        raise ValueError(f"invalid C identifier: {symbol!r}")

    payload = gif_bytes + b"\x00"
    lines = [
        BIN2C_HEADER,
        f"const unsigned char {symbol}[{len(gif_bytes)}UL + 1] = {{\r\n",
    ]
    total = len(payload)
    for off in range(0, total, BIN2C_BYTES_PER_LINE):
        chunk = payload[off : off + BIN2C_BYTES_PER_LINE]
        hex_str = ", ".join(f"0x{b:02X}" for b in chunk)
        trailing = "," if (off + BIN2C_BYTES_PER_LINE) < total else ""
        lines.append(f"  {hex_str}{trailing}\r\n")
    lines.append("};\r\n")
    if include_size_symbol:
        lines.append(f"\r\nconst U32 {symbol}_size = sizeof({symbol});\r\n")
    return "".join(lines).encode("utf-8")


def update_power_on_screen_extern(
    screen_c_path: Path,
    gif_size: int,
    symbol: str = "_acPower_ON",
) -> Tuple[str, str]:
    """Update `extern const unsigned char _acPower_ON[<N>UL + 1];` if present in power_on_screen.c.

    If power_on_screen.c already uses the decoupled unsized `extern const unsigned char _acPower_ON[];`,
    no edit is needed and the existing declaration is returned unchanged.
    """
    raw = screen_c_path.read_bytes()
    text = raw.decode("utf-8")
    unsized_re = re.compile(rf"extern\s+const\s+unsigned\s+char\s+{re.escape(symbol)}\s*\[\s*\]\s*;")
    unsized_match = unsized_re.search(text)
    if unsized_match:
        return unsized_match.group(0), unsized_match.group(0)

    pattern = re.compile(
        rf"(extern\s+const\s+unsigned\s+char\s+{re.escape(symbol)}\s*\[)([^\]]+)(\]\s*;)"
    )
    match = pattern.search(text)
    if not match:
        raise ValueError(f"could not find `extern const unsigned char {symbol}[...];` in {screen_c_path}")

    old_decl = match.group(0)
    new_decl = f"{match.group(1)}{gif_size}UL + 1{match.group(3)}"
    if old_decl != new_decl:
        updated = text[: match.start()] + new_decl + text[match.end() :]
        screen_c_path.write_bytes(updated.encode("utf-8"))
    return old_decl, new_decl


def parse_hex_color(value: str) -> Tuple[int, int, int]:
    cleaned = value.strip().lstrip("#")
    if not re.fullmatch(r"[0-9A-Fa-f]{6}", cleaned):
        raise argparse.ArgumentTypeError(f"expected RRGGBB hex color, got {value!r}")
    return (int(cleaned[0:2], 16), int(cleaned[2:4], 16), int(cleaned[4:6], 16))


def format_report(source_label: str, report: GifReport, symbol: Optional[str] = None) -> str:
    delays = sorted({f.delay_cs for f in report.frames})
    disposals = sorted({f.disposal for f in report.frames})
    lct_count = sum(1 for f in report.frames if f.has_lct)
    interlaced_count = sum(1 for f in report.frames if f.interlaced)
    lzw_mins = sorted({f.lzw_min_code_size for f in report.frames})
    delta = report.delta_bbox
    delta_str = (
        f"x=[{delta[0]}..{delta[2]}], y=[{delta[1]}..{delta[3]}] "
        f"(screen y=[{report.y_pos + delta[1]}..{report.y_pos + delta[3]}])"
        if delta
        else "n/a (single frame)"
    )
    size_delta = report.size_bytes - STOCK_POWER_ON_SIZE
    lines = [
        f"Source:           {source_label}",
    ]
    if symbol:
        lines.append(f"C Symbol:         const unsigned char {symbol}[{report.size_bytes}UL + 1]")
    lines.extend(
        [
            f"GIF Format:       {report.version}",
            f"Payload Size:     {report.size_bytes:,} bytes ({report.size_bytes / 1024:.1f} KiB, "
            f"{size_delta:+,} B vs stock)",
            f"Canvas Size:      {report.width} x {report.height} "
            f"(centered at XPos={report.x_pos}, YPos={report.y_pos} on {LCD_WIDTH}x{LCD_HEIGHT} LCD)",
            f"Global Palette:   {'yes' if report.has_gct else 'no'} "
            f"({report.gct_colors} entries, {report.gct_non_black} non-black, bg_idx={report.bg_color_index})",
            f"Frames:           {len(report.frames)} "
            f"(LCT frames: {lct_count}, interlaced: {interlaced_count}, LZW min codes: {lzw_mins})",
            f"Disposal Methods: {disposals} (0=none, 1=keep, 2=bg, 3=prev)",
            f"Loop Extension:   {'infinite' if report.loop_count == 0 else report.loop_count} "
            "(firmware plays once regardless)",
            f"Frame Delays:     {delays} (1/100 s ticks)",
            f"Duration:         {report.standard_duration_ms / 1000:.2f} s standard GIF | "
            f"{report.hardware_duration_ms / 1000:.2f} s on Ampero Mini (Delay*8 ms)",
            f"Delta Frame BBox: {delta_str}",
            f"Overlaps Label:   {'YES (y=415..445)' if report.delta_overlaps_label else 'no (y=415..445 clear)'}",
        ]
    )
    if report.warnings:
        lines.append("Warnings:")
        for w in report.warnings:
            lines.append(f"  - {w}")
    else:
        lines.append("Compatibility:    OK (emWin V5.38 & 800x480 LCD ready)")
    return "\n".join(lines)


def cmd_inspect(args: argparse.Namespace) -> int:
    path = Path(args.input)
    if not path.is_file():
        print(f"error: file not found: {path}", file=sys.stderr)
        return 1

    if path.suffix.lower() == ".c":
        symbol, _, gif_bytes = extract_gif_from_c(path)
        report = parse_gif(gif_bytes)
        print(format_report(str(path), report, symbol=symbol))
    else:
        gif_bytes = path.read_bytes()
        report = parse_gif(gif_bytes)
        print(format_report(str(path), report))

    if args.frames:
        print("\nFrames:")
        for f in report.frames:
            hw_ms = f.delay_cs * 8 if f.delay_cs else 80
            print(
                f"  #{f.index:03d}: pos=({f.left:3d},{f.top:3d}) size={f.width:3d}x{f.height:<3d} "
                f"delay={f.delay_cs:3d}cs (hw {hw_ms:4d}ms) disp={f.disposal} "
                f"trans={'yes('+str(f.transparent_index)+')' if f.has_transparency else 'no':<8s} "
                f"lct={f.lct_colors:3d} lzw={f.lzw_data_bytes:5d}B"
            )
    return 0


def cmd_extract(args: argparse.Namespace) -> int:
    in_path = Path(args.input)
    out_path = Path(args.output)
    if not in_path.is_file():
        print(f"error: input file not found: {in_path}", file=sys.stderr)
        return 1

    symbol, _, gif_bytes = extract_gif_from_c(in_path)
    report = parse_gif(gif_bytes)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(gif_bytes)
    print(f"Extracted {len(gif_bytes):,} bytes from `{symbol}` ({in_path}) -> {out_path}")
    print(format_report(str(out_path), report))
    return 0


def cmd_build(args: argparse.Namespace) -> int:
    in_path = Path(args.input)
    if not in_path.is_file():
        print(f"error: input GIF not found: {in_path}", file=sys.stderr)
        return 1

    if args.install:
        out_c_path = DEFAULT_POWER_ON_C
        screen_c_path = DEFAULT_POWER_ON_SCREEN_C
    else:
        out_c_path = Path(args.output) if args.output else in_path.with_suffix(".c")
        screen_c_path = Path(args.update_screen) if args.update_screen else None

    if args.if_needed and out_c_path.is_file():
        out_mtime = out_c_path.stat().st_mtime
        newest_dep = max(in_path.stat().st_mtime, Path(__file__).stat().st_mtime)
        if out_mtime >= newest_dep:
            return 0

    if args.fit:
        gif_bytes = preprocess_gif_with_pillow(
            gif_path=in_path,
            fit_mode=args.fit,
            target_w=args.width,
            target_h=args.height,
            bg_rgb=args.bg_color,
            max_colors=args.max_colors,
            max_frames=args.max_frames,
        )
    else:
        gif_bytes = in_path.read_bytes()

    padded_from = None
    if args.pad_black:
        pre_report = parse_gif(gif_bytes)
        if pre_report.width > args.width or pre_report.height > args.height:
            if not args.allow_oversize:
                print(
                    f"error: GIF dimensions {pre_report.width}x{pre_report.height} exceed target "
                    f"canvas ({args.width}x{args.height}); cannot pad. Resize it first (or pass "
                    "--fit contain with Pillow installed).",
                    file=sys.stderr,
                )
                return 1
        elif pre_report.width < args.width or pre_report.height < args.height:
            padded_from = (pre_report.width, pre_report.height)
            gif_bytes = pad_gif_to_canvas(gif_bytes, target_w=args.width, target_h=args.height)

    if args.delay_ms is not None and args.compensate_hw_timing:
        print("error: --delay-ms and --compensate-hw-timing are mutually exclusive", file=sys.stderr)
        return 1

    if args.delay_ms is not None:
        if args.delay_ms < 1:
            print(
                "error: --delay-ms must be >= 1 (Ampero Mini treats Delay=0 as 80 ms; "
                "minimum hardware frame delay is 8 ms)",
                file=sys.stderr,
            )
            return 1
        delay_cs = max(1, min(65535, round(args.delay_ms / 8)))
        gif_bytes = rewrite_gif_delays(gif_bytes, fixed_delay_cs=delay_cs)
    elif args.compensate_hw_timing:
        gif_bytes = rewrite_gif_delays(gif_bytes, compensate_hw_timing=True)

    report = parse_gif(gif_bytes)
    if (report.width > LCD_WIDTH or report.height > LCD_HEIGHT) and not args.allow_oversize:
        print(
            f"error: GIF dimensions {report.width}x{report.height} exceed Ampero Mini LCD "
            f"({LCD_WIDTH}x{LCD_HEIGHT}). Resize it first (or pass --fit contain with Pillow "
            "installed, or --allow-oversize to force).",
            file=sys.stderr,
        )
        return 1

    if args.save_gif:
        save_gif_path = Path(args.save_gif)
        save_gif_path.parent.mkdir(parents=True, exist_ok=True)
        save_gif_path.write_bytes(gif_bytes)

    c_source = generate_bin2c_source(
        gif_bytes,
        symbol=args.symbol,
        include_size_symbol=not args.no_size_symbol,
    )
    out_c_path.parent.mkdir(parents=True, exist_ok=True)
    out_c_path.write_bytes(c_source)

    if padded_from is not None:
        print(
            f"Padded {padded_from[0]}x{padded_from[1]} -> {args.width}x{args.height} "
            f"(centered with black border, dx={(args.width - padded_from[0]) // 2}, "
            f"dy={(args.height - padded_from[1]) // 2})"
        )
    print(f"Wrote {len(c_source):,} bytes -> {out_c_path}")
    print(format_report(str(in_path), report, symbol=args.symbol))

    if screen_c_path is not None:
        old_decl, new_decl = update_power_on_screen_extern(
            screen_c_path, gif_size=len(gif_bytes), symbol=args.symbol
        )
        if old_decl == new_decl:
            print(f"Screen extern already up to date in {screen_c_path}: {new_decl}")
        else:
            print(f"Updated {screen_c_path}:\n  - {old_decl}\n  + {new_decl}")

    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Inspect, extract, pad, and build Ampero Mini boot splashscreen GIF C assets."
    )
    sub = parser.add_subparsers(dest="command", required=True)

    p_ins = sub.add_parser("inspect", help="Inspect a .gif or SEGGER Bin2C .c splashscreen file")
    p_ins.add_argument(
        "input",
        nargs="?",
        default=str(DEFAULT_POWER_ON_C),
        help=f"Path to .c or .gif file (default: {DEFAULT_POWER_ON_C})",
    )
    p_ins.add_argument("--frames", action="store_true", help="List every frame's geometry and timing")
    p_ins.set_defaults(func=cmd_inspect)

    p_ext = sub.add_parser("extract", help="Extract the embedded GIF payload from Power_ON.c")
    p_ext.add_argument(
        "input",
        nargs="?",
        default=str(DEFAULT_POWER_ON_C),
        help=f"Input Bin2C .c file (default: {DEFAULT_POWER_ON_C})",
    )
    p_ext.add_argument(
        "-o",
        "--output",
        default=str(DEFAULT_OUTPUT_GIF),
        help=f"Output .gif path (default: {DEFAULT_OUTPUT_GIF})",
    )
    p_ext.set_defaults(func=cmd_extract)

    p_bld = sub.add_parser("build", help="Convert any GIF into an Ampero Mini Power_ON.c asset")
    p_bld.add_argument(
        "input",
        nargs="?",
        default=str(DEFAULT_SOURCE_GIF),
        help=f"Input .gif file (default: {DEFAULT_SOURCE_GIF})",
    )
    p_bld.add_argument("-o", "--output", help="Output .c file path (default: <input>.c)")
    p_bld.add_argument(
        "--save-gif",
        metavar="PATH",
        help="Optionally write the final processed/padded .gif to PATH for previewing",
    )
    p_bld.add_argument(
        "--symbol",
        default="_acPower_ON",
        help="C array symbol name (default: _acPower_ON)",
    )
    p_bld.add_argument(
        "--no-size-symbol",
        action="store_true",
        help="Omit `const U32 <symbol>_size = sizeof(<symbol>);` for strict SEGGER Bin2C output",
    )
    p_bld.add_argument(
        "--pad-black",
        action="store_true",
        help=(
            f"If GIF is smaller than {LCD_WIDTH}x{LCD_HEIGHT} (or --width/--height), expand it "
            "by adding solid black pixels around the centered animation (pure Python)"
        ),
    )
    p_bld.add_argument(
        "--if-needed",
        action="store_true",
        help="Skip regeneration if output file already exists and is newer than input and tool",
    )
    p_bld.add_argument(
        "--install",
        action="store_true",
        help="Write directly to MainMCU/GUI/Assets/Images/Power_ON.c and sync power_on_screen.c",
    )
    p_bld.add_argument(
        "--update-screen",
        metavar="PATH",
        help="Also update the `extern const unsigned char _acPower_ON[...];` size in PATH if fixed",
    )
    p_bld.add_argument(
        "--delay-ms",
        type=int,
        help="Override every frame's target hardware delay in milliseconds (quantized to 8 ms ticks)",
    )
    p_bld.add_argument(
        "--compensate-hw-timing",
        action="store_true",
        help="Scale GIF frame delays by 10/8 so Ampero Mini's Delay*8 ms matches standard GIF speed",
    )
    p_bld.add_argument(
        "--fit",
        choices=("contain", "cover", "stretch"),
        help="Resize/fit GIF to target LCD dimensions (requires Pillow)",
    )
    p_bld.add_argument("--width", type=int, default=LCD_WIDTH, help=f"Target width (default: {LCD_WIDTH})")
    p_bld.add_argument("--height", type=int, default=LCD_HEIGHT, help=f"Target height (default: {LCD_HEIGHT})")
    p_bld.add_argument(
        "--bg-color",
        type=parse_hex_color,
        default=(0, 0, 0),
        help="Background hex color RRGGBB for --fit contain (default: 000000)",
    )
    p_bld.add_argument(
        "--max-colors",
        type=int,
        default=256,
        help="Max palette colors when using --fit (2..256, default: 256)",
    )
    p_bld.add_argument("--max-frames", type=int, help="Cap frame count when using --fit")
    p_bld.add_argument(
        "--allow-oversize",
        action="store_true",
        help=f"Allow GIFs larger than {LCD_WIDTH}x{LCD_HEIGHT} without error",
    )
    p_bld.set_defaults(func=cmd_build)

    return parser


def main(argv: Optional[List[str]] = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except Exception as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
