#!/usr/bin/env python3
"""Inspect, unpack to JSON, and repack Ampero Mini factory preset banks (Tools/Bin/SysBank.bin).

Binary format (verified against MainMCU/Config/config.h and Drivers/FlexSPI/FlashDataProcess.c):
  - 491,520 bytes (480 KiB) total Flash partition image (FLASH_SYS_BANK_DATA @ 0x00700000).
  - First 55,044 bytes: 99 packed PresetPara_t records (556 bytes each, Factory P01..P99).
  - Remaining 436,476 bytes: 0xFF erased Flash padding.
  - Each PresetPara_t ends with a 16-bit little-endian additive checksum of bytes [0..553].
  - Note: LoadAlgorNum[0..11] in Flash uses encoded algorithm IDs (AlgorNumberToEncode / AlgorEncodeToNumber).
"""

import argparse
import json
import struct
from pathlib import Path

BANK_FILE_SIZE = 480 * 1024  # 491,520 bytes
PRESET_COUNT = 99
NAME_SIZE = 19
ALGOR_TYPE_NUM = 12
ALGOR_PARA_NUM = 15
EXP_NUM = 2
EXP_PARA_NUM = 4
QAK_NUM = 3

MODULE_NAMES = ("FX1", "FX2", "AMP", "NR", "CAB", "EQ", "FX3", "DLY", "REVB", "DRUM", "LOOP", "TUNER")

PRESET_STRUCT = struct.Struct("<19sBH12H12H180H12B2H8B8B8B2B2B2B8B8B8BHHH12HI3H3H3HHH")
PRESET_SIZE = PRESET_STRUCT.size  # 556 bytes
assert PRESET_SIZE == 556


def preset_crc16(raw_554: bytes) -> int:
    return sum(raw_554) & 0xFFFF


def unpack_preset(raw: bytes, index: int) -> dict:
    if len(raw) != PRESET_SIZE:
        raise ValueError(f"expected {PRESET_SIZE} bytes, got {len(raw)}")
    fields = PRESET_STRUCT.unpack(raw)
    pos = 0

    raw_name = fields[pos]; pos += 1
    name = raw_name.split(b"\x00", 1)[0].decode("ascii", errors="replace")
    vol_position = fields[pos]; pos += 1
    patch_vol = fields[pos]; pos += 1

    seq = list(fields[pos : pos + ALGOR_TYPE_NUM]); pos += ALGOR_TYPE_NUM
    load_algor = list(fields[pos : pos + ALGOR_TYPE_NUM]); pos += ALGOR_TYPE_NUM

    paras = []
    for _ in range(ALGOR_TYPE_NUM):
        paras.append(list(fields[pos : pos + ALGOR_PARA_NUM]))
        pos += ALGOR_PARA_NUM

    off_on = list(fields[pos : pos + ALGOR_TYPE_NUM]); pos += ALGOR_TYPE_NUM

    exp_target = list(fields[pos : pos + EXP_NUM]); pos += EXP_NUM
    exp_mode = [list(fields[pos : pos + 4]), list(fields[pos + 4 : pos + 8])]; pos += 8
    exp_effect = [list(fields[pos : pos + 4]), list(fields[pos + 4 : pos + 8])]; pos += 8
    exp_para = [list(fields[pos : pos + 4]), list(fields[pos + 4 : pos + 8])]; pos += 8

    exp_vol_min = list(fields[pos : pos + EXP_NUM]); pos += EXP_NUM
    exp_vol_max = list(fields[pos : pos + EXP_NUM]); pos += EXP_NUM
    exp_vol_curve = list(fields[pos : pos + EXP_NUM]); pos += EXP_NUM

    exp_alg_min = [list(fields[pos : pos + 4]), list(fields[pos + 4 : pos + 8])]; pos += 8
    exp_alg_max = [list(fields[pos : pos + 4]), list(fields[pos + 4 : pos + 8])]; pos += 8
    exp_alg_curve = [list(fields[pos : pos + 4]), list(fields[pos + 4 : pos + 8])]; pos += 8

    ctrl_tap_flag = fields[pos]; pos += 1
    ctrl_fun = fields[pos]; pos += 1
    ctrl_led = fields[pos]; pos += 1
    ctrl_fun_model = list(fields[pos : pos + ALGOR_TYPE_NUM]); pos += ALGOR_TYPE_NUM
    tap_tempo_ms = fields[pos]; pos += 1

    qak_mode = list(fields[pos : pos + QAK_NUM]); pos += QAK_NUM
    qak_effect = list(fields[pos : pos + QAK_NUM]); pos += QAK_NUM
    qak_para = list(fields[pos : pos + QAK_NUM]); pos += QAK_NUM

    file_num = fields[pos]; pos += 1
    stored_crc = fields[pos]; pos += 1
    calc_crc = preset_crc16(raw[:-2])

    return {
        "index": index,
        "patch_label": f"P{index + 1:02d}",
        "preset_name": name,
        "vol_position": vol_position,
        "patch_vol": patch_vol,
        "algor_process_sequence": seq,
        "load_algor_encode": load_algor,
        "algor_preset_para": paras,
        "algor_off_on": off_on,
        "exp_target": exp_target,
        "exp_target_algor_mode": exp_mode,
        "exp_target_algor_effect": exp_effect,
        "exp_target_algor_para_num": exp_para,
        "exp_target_vol_min": exp_vol_min,
        "exp_target_vol_max": exp_vol_max,
        "exp_target_vol_curve": exp_vol_curve,
        "exp_target_algor_min": exp_alg_min,
        "exp_target_algor_max": exp_alg_max,
        "exp_target_algor_curve": exp_alg_curve,
        "ctrl_tap_flag": ctrl_tap_flag,
        "ctrl_fun": ctrl_fun,
        "ctrl_led": ctrl_led,
        "ctrl_fun_model": ctrl_fun_model,
        "tap_tempo_ms": tap_tempo_ms,
        "qak_target_mode": qak_mode,
        "qak_target_effect": qak_effect,
        "qak_target_para_num": qak_para,
        "file_num": file_num,
        "crc_valid": stored_crc == calc_crc,
    }


def pack_preset(obj: dict) -> bytes:
    name_raw = obj["preset_name"].encode("ascii", errors="replace")[: NAME_SIZE - 1]
    name_bytes = name_raw.ljust(NAME_SIZE, b"\x00")

    flat_paras = []
    for row in obj["algor_preset_para"]:
        if len(row) != ALGOR_PARA_NUM:
            raise ValueError(f"each algor_preset_para row must have {ALGOR_PARA_NUM} values")
        flat_paras.extend(int(v) for v in row)
    if len(flat_paras) != ALGOR_TYPE_NUM * ALGOR_PARA_NUM:
        raise ValueError(f"algor_preset_para must have {ALGOR_TYPE_NUM} rows")

    def flat2x4(mat):
        if len(mat) != 2 or len(mat[0]) != 4 or len(mat[1]) != 4:
            raise ValueError("expected 2x4 matrix")
        return [int(v) for v in mat[0]] + [int(v) for v in mat[1]]

    values = [
        name_bytes,
        int(obj["vol_position"]),
        int(obj["patch_vol"]),
        *[int(v) for v in obj["algor_process_sequence"]],
        *[int(v) for v in obj["load_algor_encode"]],
        *flat_paras,
        *[int(v) for v in obj["algor_off_on"]],
        *[int(v) for v in obj["exp_target"]],
        *flat2x4(obj["exp_target_algor_mode"]),
        *flat2x4(obj["exp_target_algor_effect"]),
        *flat2x4(obj["exp_target_algor_para_num"]),
        *[int(v) for v in obj["exp_target_vol_min"]],
        *[int(v) for v in obj["exp_target_vol_max"]],
        *[int(v) for v in obj["exp_target_vol_curve"]],
        *flat2x4(obj["exp_target_algor_min"]),
        *flat2x4(obj["exp_target_algor_max"]),
        *flat2x4(obj["exp_target_algor_curve"]),
        int(obj["ctrl_tap_flag"]),
        int(obj["ctrl_fun"]),
        int(obj["ctrl_led"]),
        *[int(v) for v in obj["ctrl_fun_model"]],
        int(obj["tap_tempo_ms"]),
        *[int(v) for v in obj["qak_target_mode"]],
        *[int(v) for v in obj["qak_target_effect"]],
        *[int(v) for v in obj["qak_target_para_num"]],
        int(obj["file_num"]),
        0,
    ]
    raw = bytearray(PRESET_STRUCT.pack(*values))
    crc = preset_crc16(raw[:-2])
    struct.pack_into("<H", raw, PRESET_SIZE - 2, crc)
    return bytes(raw)


def parse_bank(data: bytes):
    if len(data) < PRESET_COUNT * PRESET_SIZE:
        raise ValueError(f"SysBank file too small: {len(data)} bytes")
    return [unpack_preset(data[i * PRESET_SIZE : (i + 1) * PRESET_SIZE], i) for i in range(PRESET_COUNT)]


def build_bank(presets) -> bytes:
    if len(presets) != PRESET_COUNT:
        raise ValueError(f"expected {PRESET_COUNT} presets, got {len(presets)}")
    body = b"".join(pack_preset(p) for p in presets)
    if len(body) > BANK_FILE_SIZE:
        raise ValueError("packed presets exceed 480 KiB bank capacity")
    return body + b"\xff" * (BANK_FILE_SIZE - len(body))


def cmd_info(args) -> None:
    presets = parse_bank(args.input.read_bytes())
    valid = sum(1 for p in presets if p["crc_valid"])
    print(f"{args.input} ({args.input.stat().st_size:,} bytes, {len(presets)} presets, CRCs valid: {valid}/{len(presets)})")
    print(f"{'Patch':<5}  {'Name':<20}  {'Vol':>3}  {'Active Blocks':<36}  {'CRC'}")
    print("-" * 76)
    for p in presets:
        active = " ".join(MODULE_NAMES[i] for i in range(9) if p["algor_off_on"][i])
        status = "OK" if p["crc_valid"] else "BAD"
        print(f"{p['patch_label']:<5}  {p['preset_name']:<20}  {p['patch_vol']:3d}  {active:<36}  {status}")


def cmd_unpack(args) -> None:
    presets = parse_bank(args.input.read_bytes())
    payload = {
        "format": "ampero-mini-sysbank-v1",
        "module_order_legend": list(MODULE_NAMES),
        "presets": presets,
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    print(f"Unpacked {len(presets)} presets -> {args.out}")


def cmd_pack(args) -> None:
    payload = json.loads(args.input.read_text(encoding="utf-8"))
    presets = payload["presets"] if isinstance(payload, dict) else payload
    bank_bytes = build_bank(presets)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes(bank_bytes)
    print(f"Packed {len(presets)} presets -> {args.out} ({len(bank_bytes):,} bytes, CRCs recalculated)")


def main() -> None:
    parser = argparse.ArgumentParser(description="Inspect, unpack, and repack Ampero Mini SysBank.bin preset banks.")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_info = sub.add_parser("info", help="list all 99 factory presets and verify CRCs")
    p_info.add_argument("input", type=Path, help="path to SysBank.bin")
    p_info.set_defaults(func=cmd_info)

    p_unpack = sub.add_parser("unpack", help="decode all 99 presets to editable JSON")
    p_unpack.add_argument("input", type=Path, help="path to SysBank.bin")
    p_unpack.add_argument("--out", required=True, type=Path, help="destination JSON file")
    p_unpack.set_defaults(func=cmd_unpack)

    p_pack = sub.add_parser("pack", help="rebuild 480 KiB SysBank.bin from JSON with fresh CRCs")
    p_pack.add_argument("input", type=Path, help="source JSON file")
    p_pack.add_argument("--out", required=True, type=Path, help="destination SysBank.bin path")
    p_pack.set_defaults(func=cmd_pack)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
