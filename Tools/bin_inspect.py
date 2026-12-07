#!/usr/bin/env python3
"""Inspect and unpack Ampero Mini binary artifacts:
  - USB firmware packages (FRMW header, Tools/Output/*.bin or official Hotone .bin)
  - Bootloader application images (Tools/Bin/MainMCU.bin, Tools/Bin/MainDSP.bin)
  - Embedded MP50 248-effect ADSP_Algor binary package inside MainDSP.bin
"""

import argparse
import json
import struct
from pathlib import Path

APP_HEADER = struct.Struct("<7I")
APP_MAGIC = (0x55555555, 0xAAAAAAAA, 0xA5A5A5A5)
USB_HEADER = struct.Struct("<4sIHBBHH16s16s")
SEGMENT_TABLE = struct.Struct("<8I")
MP50_TAG = b"MP50"
MP50_GROUPS = ("NR", "FX1", "FX2_DRV", "AMP", "IR_CAB", "EQ", "FX3_MOD", "DLY", "REVB")
MP50_TAG_OFFSET = 2024  # 4 (crc) + sum(4 + count * 8 for 248 total effects across 9 groups)


def parse_app_header(data: bytes):
    if len(data) < APP_HEADER.size:
        return None
    rom_addr, rom_size, sdram_addr, sdram_size, m1, m2, m3 = APP_HEADER.unpack_from(data, 0)
    if (m1, m2, m3) != APP_MAGIC:
        return None
    total = APP_HEADER.size + rom_size + sdram_size
    if total > len(data):
        return None
    return {
        "rom_flash_addr": rom_addr,
        "rom_size": rom_size,
        "sdram_flash_addr": sdram_addr,
        "sdram_size": sdram_size,
        "payload_total": total,
        "trailing_padding": len(data) - total,
    }


def parse_usb_package(data: bytes):
    if len(data) < USB_HEADER.size + SEGMENT_TABLE.size or data[:4] != b"FRMW":
        return None
    magic, payload_len, rel_type, minor, major, reserved, stored_chk, product, extra = USB_HEADER.unpack_from(data, 0)
    payload = data[USB_HEADER.size : USB_HEADER.size + payload_len]
    calc_chk = sum(payload) & 0xFF
    entries = SEGMENT_TABLE.unpack_from(payload, 0)
    names = ("MainMCU.bin", "MainDSP.bin", "SysWavIR.bin", "SysBank.bin")
    segments = {}
    for i, name in enumerate(names):
        off = entries[2 * i]
        size = entries[2 * i + 1]
        segments[name] = (off, size, payload[off : off + size])
    return {
        "magic": magic.decode("ascii"),
        "product": product.split(b"\x00", 1)[0].decode("ascii", errors="replace"),
        "release_type": "V" if rel_type == 3 else ("B" if rel_type == 1 else f"?({rel_type})"),
        "version": f"{'V' if rel_type == 3 else 'B'}{major}.{minor}.{extra[1]}",
        "payload_size": payload_len,
        "checksum_stored": stored_chk,
        "checksum_calc": calc_chk,
        "checksum_valid": stored_chk == calc_chk,
        "segments": segments,
    }


def find_mp50_package(sdram: bytes):
    pos = sdram.find(MP50_TAG)
    if pos < MP50_TAG_OFFSET:
        return None
    start = pos - MP50_TAG_OFFSET
    stored_crc = struct.unpack_from("<I", sdram, start)[0]
    cur = start + 4
    groups = []
    max_end = 0
    for name in MP50_GROUPS:
        count = struct.unpack_from("<I", sdram, cur)[0]
        cur += 4
        if count > 256:
            return None
        entries = []
        for _ in range(count):
            off, sz = struct.unpack_from("<II", sdram, cur)
            cur += 8
            end = 4 + off + sz
            if end > max_end:
                max_end = end
            entries.append((off, sz))
        groups.append((name, count, entries))
    if start + max_end > len(sdram):
        return None
    calc_crc = sum(memoryview(sdram)[start + 4 : start + max_end]) & 0xFFFFFFFF
    return {
        "sdram_offset": start,
        "size": max_end,
        "stored_crc": stored_crc,
        "calc_crc": calc_crc,
        "crc_valid": stored_crc == calc_crc,
        "groups": groups,
    }


def cmd_inspect(args) -> None:
    data = args.input.read_bytes()
    pkg = parse_usb_package(data)
    if pkg:
        print(f"Type: USB Firmware Package (FRMW)")
        print(f"  Product:  {pkg['product']}")
        print(f"  Version:  {pkg['version']} (release_type={pkg['release_type']})")
        print(f"  Payload:  {pkg['payload_size']:,} bytes (file {len(data):,} bytes)")
        print(f"  Checksum: 0x{pkg['checksum_stored']:02X} (calc 0x{pkg['checksum_calc']:02X}, {'OK' if pkg['checksum_valid'] else 'BAD'})")
        print("  Segments:")
        for name, (off, size, _) in pkg["segments"].items():
            print(f"    {name:<14} offset=0x{off:08X}  size={size:,} bytes")
        return

    app = parse_app_header(data)
    if app:
        rom = data[APP_HEADER.size : APP_HEADER.size + app["rom_size"]]
        sdram = data[APP_HEADER.size + app["rom_size"] : app["payload_total"]]
        init_sp, reset_vec = struct.unpack_from("<2I", rom, 0) if len(rom) >= 8 else (0, 0)
        print(f"Type: Bootloader Application Image ({args.input.name})")
        print(f"  ITCM ROM:  flash=0x{app['rom_flash_addr']:08X}  size={app['rom_size']:,} bytes")
        print(f"  SDRAM:     flash=0x{app['sdram_flash_addr']:08X}  size={app['sdram_size']:,} bytes")
        if app["trailing_padding"]:
            print(f"  Trailing:  {app['trailing_padding']:,} bytes (USB transfer padding)")
        print(f"  Vectors:   Initial_SP=0x{init_sp:08X}  Reset_Handler=0x{reset_vec:08X}")
        mp50 = find_mp50_package(sdram)
        if mp50:
            total_fx = sum(c for _, c, _ in mp50["groups"])
            print(f"  Embedded ADSP_Algor (MP50):")
            print(f"    SDRAM offset=0x{mp50['sdram_offset']:08X}, size={mp50['size']:,} bytes, {total_fx} plugins")
            print(f"    CRC32=0x{mp50['stored_crc']:08X} ({'OK' if mp50['crc_valid'] else 'BAD'})")
            print("    Groups: " + ", ".join(f"{n}={c}" for n, c, _ in mp50["groups"]))
        return

    if len(data) == 60 * 4128:
        print(f"Type: SysWavIR.bin (60 factory IRs, {len(data):,} bytes) — use Tools/ir_tool.py")
    elif len(data) == 480 * 1024:
        print(f"Type: SysBank.bin (99 factory presets, {len(data):,} bytes) — use Tools/bank_tool.py")
    else:
        raise ValueError(f"unrecognized binary format ({len(data):,} bytes): {args.input}")


def cmd_unpack_usb(args) -> None:
    data = args.input.read_bytes()
    pkg = parse_usb_package(data)
    if not pkg:
        raise ValueError(f"not a FRMW USB firmware package: {args.input}")
    if not pkg["checksum_valid"]:
        raise ValueError("USB firmware package checksum mismatch")
    args.out.mkdir(parents=True, exist_ok=True)
    for name, (_, _, seg_bytes) in pkg["segments"].items():
        if name == "MainDSP.bin" and not args.keep_dsp_padding:
            app = parse_app_header(seg_bytes)
            if app and app["trailing_padding"] > 0:
                seg_bytes = seg_bytes[: app["payload_total"]]
        (args.out / name).write_bytes(seg_bytes)
        print(f"  wrote {args.out / name} ({len(seg_bytes):,} bytes)")
    meta = {k: v for k, v in pkg.items() if k != "segments"}
    (args.out / "package_info.json").write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")


def cmd_split_app(args) -> None:
    data = args.input.read_bytes()
    app = parse_app_header(data)
    if not app:
        raise ValueError(f"not a valid MainMCU.bin / MainDSP.bin application image: {args.input}")
    rom = data[APP_HEADER.size : APP_HEADER.size + app["rom_size"]]
    sdram = data[APP_HEADER.size + app["rom_size"] : app["payload_total"]]
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "VECTOR_ROM_MP_0x00000000").write_bytes(rom)
    (args.out / "VOIDEO_MEMORY_SDRAM_Name_0x800000000").write_bytes(sdram)
    (args.out / "app_header.json").write_text(json.dumps(app, indent=2) + "\n", encoding="utf-8")
    print(f"Split {args.input.name} -> {args.out} (ROM {len(rom):,} B, SDRAM {len(sdram):,} B)")
    if args.extract_algor:
        mp50 = find_mp50_package(sdram)
        if not mp50:
            raise ValueError("no embedded MP50 ADSP_Algor package found in SDRAM section")
        alg_bytes = sdram[mp50["sdram_offset"] : mp50["sdram_offset"] + mp50["size"]]
        (args.out / "ADSP_Algor.bin").write_bytes(alg_bytes)
        print(f"  extracted ADSP_Algor.bin ({len(alg_bytes):,} bytes, CRC {'OK' if mp50['crc_valid'] else 'BAD'})")


def main() -> None:
    parser = argparse.ArgumentParser(description="Inspect and unpack Ampero Mini .bin firmware images.")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_ins = sub.add_parser("inspect", help="inspect any FRMW package or Tools/Bin/*.bin file")
    p_ins.add_argument("input", type=Path)
    p_ins.set_defaults(func=cmd_inspect)

    p_unp = sub.add_parser("unpack-usb", help="unpack a FRMW USB firmware package into its 4 .bin segments")
    p_unp.add_argument("input", type=Path, help="path to FRMW USB firmware .bin")
    p_unp.add_argument("--out", required=True, type=Path, help="destination directory")
    p_unp.add_argument("--keep-dsp-padding", action="store_true", help="keep trailing 0xFF USB padding on MainDSP.bin")
    p_unp.set_defaults(func=cmd_unpack_usb)

    p_spl = sub.add_parser("split-app", help="split MainMCU.bin or MainDSP.bin into ITCM ROM and SDRAM images")
    p_spl.add_argument("input", type=Path, help="path to MainMCU.bin or MainDSP.bin")
    p_spl.add_argument("--out", required=True, type=Path, help="destination directory")
    p_spl.add_argument("--extract-algor", action="store_true", help="also extract embedded MP50 ADSP_Algor.bin (MainDSP)")
    p_spl.set_defaults(func=cmd_split_app)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
