#!/usr/bin/env python3
"""Inspect, unpack, replace, and repack Ampero Mini factory IR banks (Tools/Bin/SysWavIR.bin).

Binary format (verified against MainMCU/Config/config.h and Components/Effects/cabinet_ir.c):
  - 60 contiguous IRWav_t entries (247,680 bytes total), no file header.
  - Each IRWav_t is 4,128 bytes:
      offset 0x0000..0x001F (32 B):   char IRName[32], NUL-padded ASCII name
      offset 0x0020..0x101F (4096 B): int32_t IR_WavData[1024], little-endian signed Q23
                                      samples in [-8388608, +8388607] at 44,100 Hz (23.22 ms).
"""

import argparse
import json
import math
import re
import struct
import wave
from pathlib import Path

IR_COUNT = 60
IR_NAME_SIZE = 32
IR_SAMPLES = 1024
IR_SAMPLE_RATE = 44100
IR_ENTRY_SIZE = IR_NAME_SIZE + IR_SAMPLES * 4  # 4128 bytes
IR_FILE_SIZE = IR_COUNT * IR_ENTRY_SIZE        # 247,680 bytes
Q23_SCALE = float(1 << 23)                     # 8388608.0
Q23_MIN = -(1 << 23)                           # -8388608
Q23_MAX = (1 << 23) - 1                        # +8388607
SAMPLE_STRUCT = struct.Struct(f"<{IR_SAMPLES}i")


def parse_ir_bank(data: bytes):
    if len(data) != IR_FILE_SIZE:
        raise ValueError(f"expected {IR_FILE_SIZE} bytes ({IR_COUNT} x {IR_ENTRY_SIZE}), got {len(data)}")
    entries = []
    for idx in range(IR_COUNT):
        off = idx * IR_ENTRY_SIZE
        raw_name = data[off : off + IR_NAME_SIZE]
        name = raw_name.split(b"\x00", 1)[0].decode("ascii", errors="replace")
        samples = SAMPLE_STRUCT.unpack_from(data, off + IR_NAME_SIZE)
        entries.append((name, samples))
    return entries


def encode_ir_entry(name: str, samples) -> bytes:
    if len(samples) != IR_SAMPLES:
        raise ValueError(f"expected {IR_SAMPLES} samples, got {len(samples)}")
    encoded_name = name.encode("ascii", errors="replace")[: IR_NAME_SIZE - 1]
    name_bytes = encoded_name.ljust(IR_NAME_SIZE, b"\x00")
    clamped = [max(Q23_MIN, min(Q23_MAX, int(s))) for s in samples]
    return name_bytes + SAMPLE_STRUCT.pack(*clamped)


def write_wav_24bit(path: Path, samples) -> None:
    """Write 1024 Q23 signed int32 samples to a standard 24-bit 44.1 kHz mono WAV."""
    raw = bytearray(len(samples) * 3)
    for i, s in enumerate(samples):
        val = max(Q23_MIN, min(Q23_MAX, int(s)))
        if val < 0:
            val += 1 << 24
        raw[3 * i] = val & 0xFF
        raw[3 * i + 1] = (val >> 8) & 0xFF
        raw[3 * i + 2] = (val >> 16) & 0xFF
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(3)
        wf.setframerate(IR_SAMPLE_RATE)
        wf.writeframes(bytes(raw))


def _read_wav_floats(path: Path):
    """Read uncompressed PCM (8/16/24/32-bit int) or 32-bit IEEE float WAV into mono floats [-1, 1]."""
    raw = path.read_bytes()
    if len(raw) < 12 or raw[0:4] != b"RIFF" or raw[8:12] != b"WAVE":
        raise ValueError(f"not a RIFF WAVE file: {path}")

    pos = 12
    audio_format = None
    num_channels = None
    sample_rate = None
    bits_per_sample = None
    pcm_data = None

    while pos + 8 <= len(raw):
        chunk_id = raw[pos : pos + 4]
        chunk_size = struct.unpack_from("<I", raw, pos + 4)[0]
        chunk_body = raw[pos + 8 : pos + 8 + chunk_size]
        pos += 8 + chunk_size + (chunk_size & 1)

        if chunk_id == b"fmt " and len(chunk_body) >= 16:
            audio_format, num_channels, sample_rate, _, _, bits_per_sample = struct.unpack_from(
                "<HHIIHH", chunk_body, 0
            )
            if audio_format == 0xFFFE and len(chunk_body) >= 40:
                subformat = struct.unpack_from("<H", chunk_body, 24)[0]
                audio_format = subformat
        elif chunk_id == b"data":
            pcm_data = chunk_body

    if audio_format is None or pcm_data is None:
        raise ValueError(f"missing fmt or data chunk in WAV: {path}")
    if audio_format not in (1, 3):
        raise ValueError(f"unsupported WAV format tag {audio_format} (expected PCM=1 or IEEE float=3)")
    if num_channels < 1:
        raise ValueError(f"invalid channel count: {num_channels}")

    bytes_per_sample = bits_per_sample // 8
    frame_size = bytes_per_sample * num_channels
    if frame_size == 0:
        raise ValueError(f"invalid bits_per_sample: {bits_per_sample}")
    num_frames = len(pcm_data) // frame_size

    mono = []
    for f in range(num_frames):
        acc = 0.0
        base = f * frame_size
        for ch in range(num_channels):
            off = base + ch * bytes_per_sample
            if audio_format == 3 and bits_per_sample == 32:
                val = struct.unpack_from("<f", pcm_data, off)[0]
            elif audio_format == 1 and bits_per_sample == 8:
                val = (pcm_data[off] - 128) / 128.0
            elif audio_format == 1 and bits_per_sample == 16:
                val = struct.unpack_from("<h", pcm_data, off)[0] / 32768.0
            elif audio_format == 1 and bits_per_sample == 24:
                b0, b1, b2 = pcm_data[off], pcm_data[off + 1], pcm_data[off + 2]
                ival = b0 | (b1 << 8) | (b2 << 16)
                if ival & 0x800000:
                    ival -= 1 << 24
                val = ival / Q23_SCALE
            elif audio_format == 1 and bits_per_sample == 32:
                val = struct.unpack_from("<i", pcm_data, off)[0] / 2147483648.0
            else:
                raise ValueError(f"unsupported WAV bit depth: format={audio_format}, bits={bits_per_sample}")
            acc += val
        mono.append(acc / num_channels)
    return sample_rate, mono


def _resample_linear(samples, src_rate: int, dst_rate: int):
    if src_rate == dst_rate or not samples:
        return list(samples)
    ratio = src_rate / float(dst_rate)
    out_len = max(1, int(round(len(samples) / ratio)))
    out = []
    last_idx = len(samples) - 1
    for i in range(out_len):
        src_pos = i * ratio
        idx = int(src_pos)
        frac = src_pos - idx
        if idx >= last_idx:
            out.append(samples[last_idx])
        else:
            out.append(samples[idx] * (1.0 - frac) + samples[idx + 1] * frac)
    return out


def wav_to_q23_1024(path: Path, gain_db: float = 0.0, normalize_peak: bool = False):
    src_rate, samples = _read_wav_floats(path)
    if src_rate != IR_SAMPLE_RATE:
        samples = _resample_linear(samples, src_rate, IR_SAMPLE_RATE)

    if len(samples) < IR_SAMPLES:
        samples = samples + [0.0] * (IR_SAMPLES - len(samples))
    else:
        samples = samples[:IR_SAMPLES]

    if normalize_peak:
        peak = max((abs(x) for x in samples), default=0.0)
        if peak > 0.0:
            samples = [x / peak for x in samples]

    if gain_db != 0.0:
        gain = math.pow(10.0, gain_db / 20.0)
        samples = [x * gain for x in samples]

    q23 = []
    for x in samples:
        v = int(round(x * Q23_SCALE))
        if v < Q23_MIN:
            v = Q23_MIN
        elif v > Q23_MAX:
            v = Q23_MAX
        q23.append(v)
    return q23, src_rate


def _safe_filename(name: str) -> str:
    cleaned = re.sub(r"[^A-Za-z0-9._-]+", "_", name.strip()).strip("_")
    return cleaned or "unnamed"


def cmd_info(args) -> None:
    entries = parse_ir_bank(args.input.read_bytes())
    print(f"{args.input} ({IR_FILE_SIZE:,} bytes, {IR_COUNT} factory IR slots @ {IR_SAMPLE_RATE} Hz)")
    print(f"{'Slot':>4}  {'Name':<24}  {'Peak (dBFS)':>11}  {'Min':>10}  {'Max':>10}")
    print("-" * 68)
    for idx, (name, samples) in enumerate(entries):
        lo = min(samples)
        hi = max(samples)
        peak = max(abs(lo), abs(hi)) / Q23_SCALE
        peak_db = 20.0 * math.log10(peak) if peak > 0.0 else float("-inf")
        print(f"{idx:4d}  {name:<24}  {peak_db:11.2f}  {lo:10d}  {hi:10d}")


def cmd_unpack(args) -> None:
    entries = parse_ir_bank(args.input.read_bytes())
    args.out.mkdir(parents=True, exist_ok=True)
    manifest = []
    for idx, (name, samples) in enumerate(entries):
        wav_name = f"{idx:02d}_{_safe_filename(name)}.wav"
        write_wav_24bit(args.out / wav_name, samples)
        manifest.append({"slot": idx, "name": name, "wav": wav_name})
    (args.out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Extracted {len(entries)} IRs and manifest.json to {args.out}")


def cmd_pack(args) -> None:
    manifest_path = args.input_dir / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if len(manifest) != IR_COUNT:
        raise ValueError(f"manifest.json must contain exactly {IR_COUNT} entries, got {len(manifest)}")
    manifest.sort(key=lambda item: item["slot"])
    chunks = []
    for expected_slot, item in enumerate(manifest):
        if item["slot"] != expected_slot:
            raise ValueError(f"missing or duplicate slot {expected_slot} in manifest.json")
        wav_path = args.input_dir / item["wav"]
        q23, _ = wav_to_q23_1024(wav_path)
        chunks.append(encode_ir_entry(item["name"], q23))
    out_bytes = b"".join(chunks)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(out_bytes)
    print(f"Packed {IR_COUNT} IRs -> {args.out} ({len(out_bytes):,} bytes)")


def cmd_replace(args) -> None:
    if not (0 <= args.slot < IR_COUNT):
        raise ValueError(f"slot must be 0..{IR_COUNT - 1}")
    data = bytearray(args.input.read_bytes())
    if len(data) != IR_FILE_SIZE:
        raise ValueError(f"expected {IR_FILE_SIZE} bytes in {args.input}, got {len(data)}")

    q23, src_rate = wav_to_q23_1024(args.wav, gain_db=args.gain_db, normalize_peak=args.normalize)
    name = args.name if args.name is not None else args.wav.stem[: IR_NAME_SIZE - 1]
    off = args.slot * IR_ENTRY_SIZE
    data[off : off + IR_ENTRY_SIZE] = encode_ir_entry(name, q23)

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(bytes(data))
    note = f" (resampled {src_rate} -> {IR_SAMPLE_RATE} Hz)" if src_rate != IR_SAMPLE_RATE else ""
    print(f"Replaced slot {args.slot:02d} with {args.wav.name} as {name!r}{note} -> {args.out}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Inspect and hack Ampero Mini SysWavIR.bin factory IR banks.")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_info = sub.add_parser("info", help="list all 60 factory IRs and peak levels")
    p_info.add_argument("input", type=Path, help="path to SysWavIR.bin")
    p_info.set_defaults(func=cmd_info)

    p_unpack = sub.add_parser("unpack", help="extract all 60 IRs to 24-bit 44.1 kHz WAV files + manifest.json")
    p_unpack.add_argument("input", type=Path, help="path to SysWavIR.bin")
    p_unpack.add_argument("--out", required=True, type=Path, help="destination directory")
    p_unpack.set_defaults(func=cmd_unpack)

    p_pack = sub.add_parser("pack", help="rebuild SysWavIR.bin from an unpacked directory + manifest.json")
    p_pack.add_argument("input_dir", type=Path, help="directory containing manifest.json and WAVs")
    p_pack.add_argument("--out", required=True, type=Path, help="output SysWavIR.bin path")
    p_pack.set_defaults(func=cmd_pack)

    p_rep = sub.add_parser("replace", help="replace a single factory IR slot (0..59) with a custom WAV file")
    p_rep.add_argument("input", type=Path, help="source SysWavIR.bin")
    p_rep.add_argument("--slot", required=True, type=int, help="factory IR slot index (0..59)")
    p_rep.add_argument("--wav", required=True, type=Path, help="replacement WAV file")
    p_rep.add_argument("--name", help="display name stored in IR header (max 31 ASCII chars)")
    p_rep.add_argument("--gain-db", type=float, default=0.0, help="optional gain adjustment in dB")
    p_rep.add_argument("--normalize", action="store_true", help="normalize WAV peak to 0 dBFS before gain")
    p_rep.add_argument("--out", required=True, type=Path, help="output SysWavIR.bin path")
    p_rep.set_defaults(func=cmd_replace)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
