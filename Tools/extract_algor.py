#!/usr/bin/env python3
"""Extract ADSP_Algor.bin and all 248 individual DSP effect plugins from
Components/Effects/ADSP_Algor.c, cross-reference MCU UI/parameter metadata,
disassemble each plugin with arm-none-eabi-objdump, and build deduplicated
annotated analysis bundles for decompilation and documentation.

Usage:
    python3 Tools/extract_algor.py
    python3 Tools/extract_algor.py --out bin/hotone-mini
    python3 Tools/extract_algor.py --no-disasm
"""

import argparse
import hashlib
import json
import math
import re
import shutil
import struct
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

# Reuse Bin2C & MP50 layout constants from Tools/convert_algor.py
SCRIPT_DIR = Path(__file__).resolve().parent
REPO_ROOT = SCRIPT_DIR.parent
sys.path.insert(0, str(SCRIPT_DIR))
import convert_algor  # noqa: E402

# Memory map from MainDSP/Project/Memory/memory_layout.h (and MainDSP.ld)
MEMORY_REGIONS = {
    # ITCM code slots
    "FX1_ROM":     (0x00023800, 25 * 1024),
    "FX2_DRV_ROM": (0x00029C00, 25 * 1024),
    "AMP_ROM":     (0x00030000, 32 * 1024),
    "NR_ROM":      (0x00038000, 13 * 1024),
    "IR_CAB_ROM":  (0x0003B400,  1 * 1024),
    "EQ_ROM":      (0x0003B800, 19 * 1024),
    "FX3_MOD_ROM": (0x00040400, 20 * 1024),
    "DLY_ROM":     (0x00045400, 15 * 1024),
    "REVB_ROM":    (0x00049000, 25 * 1024),
    # DTCM per-slot RAM
    "FX1_RAM":     (0x20016C00,  9 * 1024),
    "FX2_DRV_RAM": (0x20019000,  9 * 1024),
    "AMP_RAM":     (0x2001B400,  6 * 1024),
    "NR_RAM":      (0x2001CC00,  2 * 1024),
    "IR_CAB_RAM":  (0x2001D400,  1 * 1024),
    "EQ_RAM":      (0x2001D800,  2 * 1024),
    "FX3_MOD_RAM": (0x2001E000, 10 * 1024),
    "DLY_RAM":     (0x20020800,  4 * 1024),
    "REVB_RAM":    (0x20021800, 10 * 1024),
    # SDRAM per-slot buffers
    "ALGOR_SDRAM":   (0x803D0000,   64 * 1024),
    "FX2_DRV_SDRAM": (0x803E0000,  256 * 1024),
    "DLY_SDRAM":     (0x80420000, 3072 * 1024),
    "REVB_SDRAM":    (0x80720000,  384 * 1024),
    "FX1_SDRAM":     (0x80780000,  512 * 1024),
    "FX3_MOD_SDRAM": (0x80800000,  128 * 1024),
    "LOOP_SDRAM":    (0x80820000, 24192 * 1024),
    "AMP_SDRAM":     (0x81FC0000,  256 * 1024),
}

SLOT_MEMORY = {
    "NR":      ("NR_ROM",      "NR_RAM",      None),
    "FX1":     ("FX1_ROM",     "FX1_RAM",     "FX1_SDRAM"),
    "FX2_DRV": ("FX2_DRV_ROM", "FX2_DRV_RAM", "FX2_DRV_SDRAM"),
    "AMP":     ("AMP_ROM",     "AMP_RAM",     "AMP_SDRAM"),
    "IR_CAB":  ("IR_CAB_ROM",  "IR_CAB_RAM",  None),
    "EQ":      ("EQ_ROM",      "EQ_RAM",      None),
    "FX3_MOD": ("FX3_MOD_ROM", "FX3_MOD_RAM", "FX3_MOD_SDRAM"),
    "DLY":     ("DLY_ROM",     "DLY_RAM",     "DLY_SDRAM"),
    "REVB":    ("REVB_ROM",    "REVB_RAM",    "REVB_SDRAM"),
}

MCU_PARAM_FILES = {
    "NR":      ("MainMCU/Audio/noise_reduction_parameters.c", "NR_AlgorName",      "NR_AlgorParaName"),
    "FX1":     ("MainMCU/Audio/fx1_parameters.c",             "FX1_AlgorName",     "FX1_AlgorParaName"),
    "FX2_DRV": ("MainMCU/Audio/fx2_parameters.c",             "FX2_AlgorName",     "FX2_AlgorParaName"),
    "AMP":     ("MainMCU/Audio/amp_parameters.c",             "AMP_AlgorName",     "AMP_AlgorParaName"),
    "IR_CAB":  ("MainMCU/Audio/ir_cab_parameters.c",          None,                "IR_CAB_AlgorParaName"),
    "EQ":      ("MainMCU/Audio/eq_parameters.c",              "EQ_AlgorName",      "EQ_AlgorParaName"),
    "FX3_MOD": ("MainMCU/Audio/fx3_mod_parameters.c",         "FX3_AlgorName",     "FX3_MOD_AlgorParaName"),
    "DLY":     ("MainMCU/Audio/delay_parameters.c",           "DLY_AlgorName",     "DLY_AlgorParaName"),
    "REVB":    ("MainMCU/Audio/reverb_parameters.c",          "REVB_AlgorName",    "REVB_AlgorParaName"),
}

# Preferred canonical category order when an algorithm exists in multiple slots
CATEGORY_PRIORITY = {
    "NR": 0,
    "IR_CAB": 1,
    "EQ": 2,
    "DLY": 3,
    "REVB": 4,
    "AMP": 5,
    "FX3_MOD": 6,
    "FX1": 7,
    "FX2_DRV": 8,
}

# ARMCC5 standard C / math library prologue fingerprints (first 8 or 12 bytes)
ARMCC_LIB_SIGS = {
    "00b510ee101a2ded028b81b0": "sinf",
    "10ee101a08b5444a6846b2eb": "cosf",
    "10ee101a08b5434a6846b2eb": "cosf",
    "10b510ee100a2ded068bb7ee": "powf",
    "10b510ee104a4ff019406849": "expf",
    "10ee100a10b5a0f500014ff0": "log10f",
    "10b52ded028bb1eec08a18ee": "sqrtf",
    "10b54ff00e402ded028bb0ee": "asinf",
    "10b54ff00e412ded028bb0ee": "asinf",
    "10b52f499fed2c1b2ded020b": "sin",
    "10b51d499fed1a1b2ded020b": "cos",
    "70b52ded020b2ded0a8b82b0": "exp",
    "70b5d94b00242ded020b2ded": "log",
    "2de9f04d2ded040b2ded0e8b": "pow",
    "4ff0000200b5134694469646": "__aeabi_memclr4",
    "10b5203ac0f00b80b1e81850": "__aeabi_memcpy4",
    "431a28bf9a4240f2": "__aeabi_memmove",
}


def identify_armcc_lib(blob: bytes, base: int, pc: int) -> str:
    """Return known ARMCC library function name if bytes at pc match a fingerprint."""
    off = pc - base
    if off < 0 or off + 12 > len(blob):
        return ""
    h12 = blob[off:off + 12].hex()
    if h12 in ARMCC_LIB_SIGS:
        return ARMCC_LIB_SIGS[h12]
    h8 = h12[:16]
    if h8 in ARMCC_LIB_SIGS:
        return ARMCC_LIB_SIGS[h8]
    return ""


def strip_c_comments(text: str) -> str:
    return re.sub(r"/\*.*?\*/|//[^\r\n]*", " ", text, flags=re.DOTALL)


def parse_mcu_metadata(repo_root: Path) -> dict:
    """Parse MainMCU/Audio/*_parameters.c to get UI names and knob names per slot."""
    meta = {}
    for cat, (rel_path, name_arr, para_arr) in MCU_PARAM_FILES.items():
        path = repo_root / rel_path
        if not path.exists():
            meta[cat] = {}
            continue
        src = strip_c_comments(path.read_text(encoding="utf-8", errors="replace"))

        # Parse all string arrays: const uint8_t * Foo[] = { (uint8_t *)"...", ... };
        str_arrays = {}
        for m in re.finditer(
            r"const\s+uint8_t\s*\*\s*(?:const\s+)?([A-Za-z_]\w*)\s*\[\s*[^\]]*\]\s*=\s*\{(.*?)\}\s*;",
            src,
            flags=re.DOTALL,
        ):
            arr_name = m.group(1)
            body = m.group(2)
            strings = re.findall(r'"([^"]*)"', body)
            str_arrays[arr_name] = strings

        # Parse pointer-to-array tables: const uint8_t **Foo[...] = { Bar, Baz, ... };
        ptr_arrays = {}
        for m in re.finditer(
            r"const\s+uint8_t\s*\*\s*(?:const\s+)?\*\s*(?:const\s+)?([A-Za-z_]\w*)\s*\[\s*[^\]]*\]\s*=\s*\{(.*?)\}\s*;",
            src,
            flags=re.DOTALL,
        ):
            arr_name = m.group(1)
            body = m.group(2)
            idents = [tok.strip() for tok in body.split(",") if tok.strip()]
            ptr_arrays[arr_name] = idents

        ui_names = str_arrays.get(name_arr, []) if name_arr else []
        para_refs = ptr_arrays.get(para_arr, []) if para_arr else []

        cat_meta = {}
        count = convert_algor.LEGACY_SLOTS[cat][0]
        for idx in range(count):
            ui_name = ui_names[idx] if idx < len(ui_names) else None
            p_ident = para_refs[idx] if idx < len(para_refs) else None
            params = str_arrays.get(p_ident, []) if p_ident else []
            cat_meta[idx] = {
                "ui_name": ui_name,
                "params": params,
            }
        meta[cat] = cat_meta
    return meta


def parse_global_lookup_tables(repo_root: Path) -> dict:
    """Extract known float lookup tables from MainDSP/Audio/global.c for byte-matching."""
    tables = {}
    global_c = repo_root / "MainDSP/Audio/global.c"
    if not global_c.exists():
        return tables
    src = strip_c_comments(global_c.read_text(encoding="utf-8", errors="replace"))
    for m in re.finditer(
        r"(?:const\s+)+float\s+([A-Za-z_]\w*)\s*\[\s*(\d+)\s*\]\s*=\s*\{(.*?)\}\s*;",
        src,
        flags=re.DOTALL,
    ):
        tname = m.group(1)
        tlen = int(m.group(2))
        nums = re.findall(r"[-+]?(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?", m.group(3))
        if len(nums) == tlen and tlen >= 16:
            raw = b"".join(struct.pack("<f", float(x)) for x in nums)
            # Store first 64 bytes as fast fingerprint + full bytes
            tables[tname] = (tlen, raw)
    return tables


def format_address_symbol(addr: int, plugin_base: int, plugin_size: int, rodata_tables: dict) -> str:
    """Resolve an absolute 32-bit ARM address into a human-readable region/table symbol."""
    if plugin_base <= addr < plugin_base + plugin_size:
        if addr in rodata_tables:
            return f"RODATA:{rodata_tables[addr]}"
        return f"PLUGIN+0x{addr - plugin_base:X}"
    for rname, (rbase, rsize) in MEMORY_REGIONS.items():
        if rbase <= addr < rbase + rsize:
            return f"{rname}+0x{addr - rbase:X}"
    return ""


def decode_literal_comment(blob: bytes, base: int, pool_addr: int, is_double: bool, rodata_tables: dict) -> str:
    """Decode a PC-relative literal pool slot as symbol/address/float/double."""
    off = pool_addr - base
    if off < 0:
        return ""
    if is_double:
        if off + 8 > len(blob):
            return ""
        dval = struct.unpack_from("<d", blob, off)[0]
        u64 = struct.unpack_from("<Q", blob, off)[0]
        return f"f64={dval:.10g} (0x{u64:016X})"
    if off + 4 > len(blob):
        return ""
    u32 = struct.unpack_from("<I", blob, off)[0]
    f32 = struct.unpack_from("<f", blob, off)[0]
    sym = format_address_symbol(u32, base, len(blob), rodata_tables)
    parts = [f"u32=0x{u32:08X}"]
    if sym:
        parts.append(sym)
        # If pointer points inside plugin .rodata (not a named global table), preview its float/string value
        if sym.startswith("PLUGIN+"):
            target_off = u32 - base
            if 0 <= target_off <= len(blob) - 4:
                tv_f = struct.unpack_from("<f", blob, target_off)[0]
                tv_u = struct.unpack_from("<I", blob, target_off)[0]
                if tv_u == 0 or (math.isfinite(tv_f) and 1e-9 <= abs(tv_f) <= 1e9):
                    parts.append(f"(*f32={tv_f:.7g}f)")
    elif u32 == 0:
        parts.append("f32=0.0f")
    elif u32 == 0x80000000:
        parts.append("f32=-0.0f")
    elif math.isfinite(f32) and (1e-9 <= abs(f32) <= 1e9):
        parts.append(f"f32={f32:.7g}f")
    return " ".join(parts)


def find_embedded_tables(blob: bytes, base: int, known_tables: dict) -> dict:
    """Locate copies of known MainDSP/Audio/global.c float lookup tables in a plugin."""
    found = {}
    for tname, (tlen, raw) in known_tables.items():
        idx = blob.find(raw)
        if idx != -1:
            found[base + idx] = f"{tname}[{tlen}]"
    return found


def disassemble_plugin(
    objdump: str,
    bin_path: Path,
    asm_path: Path,
    base: int,
    init_addr: int,
    proc_addr: int,
    known_tables: dict,
) -> dict:
    """Disassemble a single plugin to .asm and return extracted code/data summary."""
    blob = bin_path.read_bytes()
    rodata_tables = find_embedded_tables(blob, base, known_tables)

    raw_asm = subprocess.check_output(
        [
            objdump,
            "-D",
            "-b",
            "binary",
            "-m",
            "arm",
            "-M",
            "force-thumb",
            f"--adjust-vma=0x{base:x}",
            str(bin_path),
        ],
        text=True,
    )
    asm_path.write_text(raw_asm, encoding="utf-8")

    # Parse disassembly lines for reachable function analysis & literal annotation
    init_pc = init_addr & ~1
    proc_pc = proc_addr & ~1
    name_ptr, _, _, crc, nxt = struct.unpack_from("<5I", blob, 0)

    # Identify all internal `bl` targets across the plugin
    line_re = re.compile(r"^\s*([0-9a-f]+):\s+([0-9a-f ]+?)\t(.*)$")
    pc_ldr_re = re.compile(r"\b(v?ldr(?:\.\w+)?)\s+([a-z0-9]+),\s*\[pc,\s*#(-?\d+)\](?:\s*@\s*\(?0x([0-9a-f]+)\)?)?")
    bl_re = re.compile(r"\bbl\s+0x([0-9a-f]+)")

    insns = []
    addr_to_idx = {}
    for line in raw_asm.splitlines():
        m = line_re.match(line)
        if m:
            pc = int(m.group(1), 16)
            addr_to_idx[pc] = len(insns)
            insns.append((pc, m.group(2).strip(), m.group(3).strip()))

    # Walk user code starting from init_pc and proc_pc; stop recursion into recognized ARMCC library helpers.
    user_start = min(init_pc, proc_pc)
    lib_calls = {}
    called_funcs = {init_pc, proc_pc}
    queue = [init_pc, proc_pc]
    visited_funcs = set()
    func_raw_ends = {}
    float_consts = set()
    mem_refs = set()

    while queue:
        fstart = queue.pop(0)
        if fstart in visited_funcs or fstart not in addr_to_idx:
            continue
        if not (base + 20 <= fstart < base + len(blob)):
            continue
        lib_name = identify_armcc_lib(blob, base, fstart)
        if lib_name and fstart < user_start:
            lib_calls[fstart] = lib_name
            visited_funcs.add(fstart)
            continue
        visited_funcs.add(fstart)

        idx = addr_to_idx[fstart]
        fend = fstart
        max_branch_target = fstart
        for step in range(4096):
            if idx + step >= len(insns):
                break
            pc, raw_bytes, dis = insns[idx + step]
            fend = pc + (4 if " " in raw_bytes else 2)

            # Track local forward branches so we don't stop at early returns
            bm = re.search(r"\b(?:b|beq|bne|bgt|bge|blt|ble|bhi|bhs|blo|bls|bcs|bcc|bmi|bpl|cbz|cbnz)(?:\.[nw])?\s+.*0x([0-9a-f]+)", dis)
            if bm:
                bt = int(bm.group(1), 16)
                if fstart <= bt < base + len(blob) and bt - fstart < 12288:
                    if bt > max_branch_target:
                        max_branch_target = bt

            # Record `bl` call targets
            cm = bl_re.search(dis)
            if cm:
                target = int(cm.group(1), 16)
                if base + 20 <= target < base + len(blob):
                    lname = identify_armcc_lib(blob, base, target)
                    if lname:
                        lib_calls[target] = lname
                    elif target < user_start:
                        # Unrecognized ARMCC internal helper before init/process
                        lib_calls[target] = f"lib_{target:08X}"
                    else:
                        called_funcs.add(target)
                        if target not in visited_funcs:
                            queue.append(target)

            # Record PC-relative literal pool loads
            lm = pc_ldr_re.search(dis)
            if lm:
                op, reg, imm_s, comment_addr = lm.groups()
                pool_addr = int(comment_addr, 16) if comment_addr else ((pc + 4) & ~3) + int(imm_s)
                is_double = op.startswith("vldr") and reg.startswith("d")
                off = pool_addr - base
                if 0 <= off <= len(blob) - (8 if is_double else 4):
                    if is_double:
                        dval = struct.unpack_from("<d", blob, off)[0]
                        if math.isfinite(dval):
                            float_consts.add(round(dval, 8))
                    else:
                        u32 = struct.unpack_from("<I", blob, off)[0]
                        sym = format_address_symbol(u32, base, len(blob), rodata_tables)
                        if sym:
                            mem_refs.add(sym)
                        else:
                            f32 = struct.unpack_from("<f", blob, off)[0]
                            if math.isfinite(f32) and (f32 == 0.0 or 1e-9 <= abs(f32) <= 1e9):
                                float_consts.add(round(f32, 7))

            if pc >= max_branch_target:
                if (
                    re.match(r"^(?:pop(?:\.w)?|ldmia(?:\.w)?)\s+.*\bpc\b", dis)
                    or dis.startswith("bx\tlr")
                    or dis.startswith("bx lr")
                ):
                    break
        func_raw_ends[fstart] = fend

    # Clip overlapping function ranges at the next function start
    sorted_starts = sorted(func_raw_ends.keys())
    func_ranges = {}
    for i, s in enumerate(sorted_starts):
        e = func_raw_ends[s]
        if i + 1 < len(sorted_starts) and e > sorted_starts[i + 1]:
            e = sorted_starts[i + 1]
        func_ranges[s] = e

    return {
        "rodata_tables": {f"0x{k:08X}": v for k, v in sorted(rodata_tables.items())},
        "lib_calls": {f"0x{k:08X}": v for k, v in sorted(lib_calls.items())},
        "reachable_functions": [
            {"start": f"0x{s:08X}", "end": f"0x{e:08X}", "bytes": e - s}
            for s, e in sorted(func_ranges.items())
        ],
        "mem_refs": sorted(mem_refs)[:40],
        "sample_consts": sorted(float_consts)[:30],
    }


def write_annotated_asm(
    raw_asm_path: Path,
    bin_path: Path,
    out_path: Path,
    entry: dict,
    known_tables: dict,
) -> None:
    """Write an annotated disassembly focusing on all reachable functions + decoded literal pools."""
    blob = bin_path.read_bytes()
    base = int(entry["itcm_base"], 16)
    init_pc = int(entry["init_addr"], 16) & ~1
    proc_pc = int(entry["process_addr"], 16) & ~1
    rodata_tables = find_embedded_tables(blob, base, known_tables)

    raw_lines = raw_asm_path.read_text(encoding="utf-8").splitlines()
    line_re = re.compile(r"^\s*([0-9a-f]+):\s+([0-9a-f ]+?)\t(.*)$")
    pc_ldr_re = re.compile(r"\b(v?ldr(?:\.\w+)?)\s+([a-z0-9]+),\s*\[pc,\s*#(-?\d+)\](?:\s*@\s*\(?0x([0-9a-f]+)\)?)?")

    # Build label map for reachable functions + recognized library calls
    labels = {}
    for addr_hex, lname in entry.get("lib_calls", {}).items():
        labels[int(addr_hex, 16)] = lname
    ranges = []
    for f in entry.get("reachable_functions", []):
        s = int(f["start"], 16)
        e = int(f["end"], 16)
        ranges.append((s, e))
        if s == init_pc:
            labels[s] = f"{entry['safe_name']}_init"
        elif s == proc_pc:
            labels[s] = f"{entry['safe_name']}_process"
        else:
            labels[s] = f"sub_{s:08X}"

    def in_any_range(pc: int) -> bool:
        # Include literal pool words immediately after function epilogues (+64B)
        return any(s <= pc < e for s, e in ranges)

    # Also detect literal pool addresses referenced by reachable instructions
    pool_addrs = {}
    for line in raw_lines:
        m = line_re.match(line)
        if not m:
            continue
        pc = int(m.group(1), 16)
        if not in_any_range(pc):
            continue
        dis = m.group(3).strip()
        lm = pc_ldr_re.search(dis)
        if lm:
            op, reg, imm_s, comment_addr = lm.groups()
            paddr = int(comment_addr, 16) if comment_addr else ((pc + 4) & ~3) + int(imm_s)
            is_double = op.startswith("vldr") and reg.startswith("d")
            pool_addrs[paddr] = is_double

    out_lines = [
        f"; Plugin: {entry['ui_name']} (internal: {entry['name']})",
        f"; Primary slot: {entry['category']}[{entry['index']}]  Size: {entry['size']} bytes",
        f"; All slots: {', '.join(s['slot'] for s in entry.get('slots', []))}",
        f"; ITCM base: {entry['itcm_base']}  init: {entry['init_addr']}  process: {entry['process_addr']}",
        f"; Knobs ({len(entry['params'])}): {', '.join(f'[{i}] {p}' for i, p in enumerate(entry['params']))}",
        f"; Matched global.c tables: {entry.get('rodata_tables', {})}",
        f"; Memory references: {', '.join(entry.get('mem_refs', []))}",
        "",
    ]

    for s, e in sorted(ranges):
        out_lines.append(f"; === {labels[s]} (0x{s:08X} .. 0x{e:08X}, {e - s} bytes) ===")
        for line in raw_lines:
            m = line_re.match(line)
            if not m:
                continue
            pc = int(m.group(1), 16)
            if not (s <= pc < e):
                continue
            raw_bytes, dis = m.group(2).strip(), m.group(3).strip()
            # Annotate literal pool loads
            extra = ""
            lm = pc_ldr_re.search(dis)
            if lm:
                op, reg, imm_s, comment_addr = lm.groups()
                paddr = int(comment_addr, 16) if comment_addr else ((pc + 4) & ~3) + int(imm_s)
                is_double = op.startswith("vldr") and reg.startswith("d")
                note = decode_literal_comment(blob, base, paddr, is_double, rodata_tables)
                if note:
                    extra = f"  ; {note}"
            # Annotate bl target labels
            bm = re.search(r"\bbl\s+0x([0-9a-f]+)", dis)
            if bm:
                bt = int(bm.group(1), 16)
                if bt in labels:
                    extra += f"  ; -> {labels[bt]}"
            out_lines.append(f"  {pc:08x}: {raw_bytes:<10s} {dis}{extra}")
        out_lines.append("")

    # Append decoded literal pool summary
    if pool_addrs:
        out_lines.append("; === Decoded Literal Pools ===")
        for paddr in sorted(pool_addrs):
            note = decode_literal_comment(blob, base, paddr, pool_addrs[paddr], rodata_tables)
            if note:
                out_lines.append(f";   0x{paddr:08X}: {note}")
        out_lines.append("")

    out_path.write_text("\n".join(out_lines), encoding="utf-8")


def canonical_key(cat: str, ui_name: str, internal_name: str) -> str:
    """Group duplicate plugins across slots while keeping genuinely distinct effects separate."""
    if internal_name.startswith("SoundClone_"):
        return "SoundClone"
    # Normalize minor spacing differences between FX1/FX2/FX3/NR UI names
    base_name = (ui_name or internal_name).strip()
    return base_name


def sanitize_filename(name: str) -> str:
    cleaned = name.replace("+", "_Plus")
    cleaned = re.sub(r"[^A-Za-z0-9._-]+", "_", cleaned).strip("_")
    cleaned = re.sub(r"_+", "_", cleaned)
    return cleaned or "unnamed"


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Extract ADSP_Algor.bin and all 248 individual DSP effect binaries + disassembly."
    )
    parser.add_argument(
        "--input",
        type=Path,
        default=REPO_ROOT / "Components/Effects/ADSP_Algor.c",
        help="Input Bin2C .c file or MP50 .bin archive (default: Components/Effects/ADSP_Algor.c)",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=REPO_ROOT / "bin/hotone-mini",
        help="Output directory (default: bin/hotone-mini)",
    )
    parser.add_argument(
        "--objdump",
        default="arm-none-eabi-objdump",
        help="ARM objdump executable (default: arm-none-eabi-objdump)",
    )
    parser.add_argument(
        "--no-disasm",
        action="store_true",
        help="Skip disassembly and annotated .asm generation",
    )
    parser.add_argument(
        "--jobs",
        type=int,
        default=8,
        help="Parallel worker threads for disassembly (default: 8)",
    )
    args = parser.parse_args()

    out_root: Path = args.out
    out_root.mkdir(parents=True, exist_ok=True)
    effects_root = out_root / "extracted_effects"
    effects_root.mkdir(parents=True, exist_ok=True)

    # 1. Extract ADSP_Algor.bin
    src_path: Path = args.input
    if src_path.suffix.lower() == ".c":
        data = convert_algor.read_bin2c(src_path)
    else:
        data = src_path.read_bytes()

    if len(data) < convert_algor.PAYLOAD_START:
        parser.exit(1, "error: truncated ADSP_Algor archive\n")
    tag = data[convert_algor.TAG_OFFSET:convert_algor.PAYLOAD_START]
    if tag != convert_algor.TAG:
        parser.exit(1, f"error: unexpected archive tag {tag!r} (expected b'MP50')\n")
    hdr_csum = convert_algor.WORD.unpack_from(data, 0)[0]
    calc_csum = sum(memoryview(data)[4:]) & 0xFFFFFFFF
    if hdr_csum != calc_csum:
        parser.exit(1, f"error: checksum mismatch (header 0x{hdr_csum:08X} != computed 0x{calc_csum:08X})\n")

    algor_bin = out_root / "ADSP_Algor.bin"
    algor_bin.write_bytes(data)
    print(f"Wrote {algor_bin} ({len(data):,} bytes, checksum 0x{hdr_csum:08X})")

    # 2. Load MCU parameter metadata & known global lookup tables
    mcu_meta = parse_mcu_metadata(REPO_ROOT)
    known_tables = parse_global_lookup_tables(REPO_ROOT)
    print(f"Loaded {len(known_tables)} global.c lookup table signatures")

    # 3. Extract all 248 individual effect .bin files
    manifest = []
    cursor = convert_algor.WORD.size
    for cat in convert_algor.TARGET_GROUP_ORDER:
        expected_count, base, slot_cap = convert_algor.LEGACY_SLOTS[cat]
        count = convert_algor.WORD.unpack_from(data, cursor)[0]
        cursor += convert_algor.WORD.size
        if count != expected_count:
            parser.exit(1, f"error: {cat} expected {expected_count} entries, got {count}\n")

        cat_dir = effects_root / cat
        cat_dir.mkdir(exist_ok=True)
        rom_reg, ram_reg, sdram_reg = SLOT_MEMORY[cat]

        for idx in range(count):
            off, sz = convert_algor.ENTRY.unpack_from(data, cursor)
            cursor += convert_algor.ENTRY.size
            addr = convert_algor.WORD.size + off
            blob = data[addr:addr + sz]
            name_ptr, init_fn, proc_fn, crc, nxt = struct.unpack_from("<5I", blob, 0)
            rel = name_ptr - base
            if 0 <= rel < sz:
                end = blob.find(b"\x00", rel)
                raw_name = blob[rel:end].decode("ascii", errors="replace") if end != -1 else f"algor_{idx:02d}"
            else:
                raw_name = f"algor_{idx:02d}"

            m_info = mcu_meta.get(cat, {}).get(idx, {})
            ui_name = m_info.get("ui_name") or raw_name
            params = m_info.get("params", [])

            # Use UI name when internal name collides within same category (e.g. REVB[10] Cloud)
            file_label = ui_name if (cat == "REVB" and idx == 10) else raw_name
            safe_name = sanitize_filename(file_label)
            bin_file = cat_dir / f"{idx:02d}_{safe_name}.bin"
            bin_file.write_bytes(blob)

            manifest.append({
                "category": cat,
                "index": idx,
                "slot": f"{cat}[{idx}]",
                "name": raw_name,
                "ui_name": ui_name,
                "safe_name": sanitize_filename(ui_name),
                "params": params,
                "file": str(bin_file),
                "asm_file": str(bin_file.with_suffix(".asm")),
                "archive_offset": f"0x{addr:06X}",
                "size": sz,
                "sha256": hashlib.sha256(blob).hexdigest()[:16],
                "itcm_base": f"0x{base:08X}",
                "itcm_region": rom_reg,
                "dtcm_region": ram_reg,
                "dtcm_base": f"0x{MEMORY_REGIONS[ram_reg][0]:08X}",
                "sdram_region": sdram_reg,
                "sdram_base": f"0x{MEMORY_REGIONS[sdram_reg][0]:08X}" if sdram_reg else None,
                "name_ptr": f"0x{name_ptr:08X}",
                "init_addr": f"0x{init_fn:08X}",
                "process_addr": f"0x{proc_fn:08X}",
                "crc": f"0x{crc:08X}",
            })

    # 4. Disassemble all 248 plugins
    objdump_bin = shutil.which(args.objdump)
    if not args.no_disasm:
        if not objdump_bin:
            parser.exit(1, f"error: {args.objdump} not found in PATH (use --no-disasm to skip)\n")

        def _worker(item: dict) -> tuple:
            info = disassemble_plugin(
                objdump_bin,
                Path(item["file"]),
                Path(item["asm_file"]),
                int(item["itcm_base"], 16),
                int(item["init_addr"], 16),
                int(item["process_addr"], 16),
                known_tables,
            )
            return item["slot"], info

        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            results = dict(pool.map(_worker, manifest))

        for item in manifest:
            item.update(results[item["slot"]])
        print(f"Disassembled {len(manifest)} plugins with {args.objdump}")

    # 5. Deduplicate across slots into canonical unique effects
    groups = defaultdict(list)
    for item in manifest:
        key = canonical_key(item["category"], item["ui_name"], item["name"])
        groups[key].append(item)

    annotated_dir = out_root / "annotated_unique"
    annotated_dir.mkdir(exist_ok=True)

    unique_effects = []
    for key, items in sorted(
        groups.items(),
        key=lambda kv: (
            min(CATEGORY_PRIORITY[i["category"]] for i in kv[1]),
            min(i["index"] for i in kv[1]),
            kv[0],
        ),
    ):
        # Pick primary canonical slot (prefer dedicated category over FX1/FX2/FX3 duplicates)
        items_sorted = sorted(items, key=lambda i: (CATEGORY_PRIORITY[i["category"]], i["index"]))
        primary = items_sorted[0]
        uid = sanitize_filename(key)
        ann_path = annotated_dir / f"{primary['category']}_{uid}.annotated.asm"

        entry = {
            "id": uid,
            "canonical_name": key,
            "ui_name": primary["ui_name"],
            "name": primary["name"],
            "safe_name": uid,
            "category": primary["category"],
            "index": primary["index"],
            "params": primary["params"],
            "size": primary["size"],
            "itcm_base": primary["itcm_base"],
            "dtcm_region": primary["dtcm_region"],
            "dtcm_base": primary["dtcm_base"],
            "sdram_region": primary["sdram_region"],
            "sdram_base": primary["sdram_base"],
            "init_addr": primary["init_addr"],
            "process_addr": primary["process_addr"],
            "file": primary["file"],
            "asm_file": primary["asm_file"],
            "annotated_asm": str(ann_path),
            "rodata_tables": primary.get("rodata_tables", {}),
            "lib_calls": primary.get("lib_calls", {}),
            "reachable_functions": primary.get("reachable_functions", []),
            "mem_refs": primary.get("mem_refs", []),
            "slots": [
                {
                    "slot": it["slot"],
                    "category": it["category"],
                    "index": it["index"],
                    "internal_name": it["name"],
                    "ui_name": it["ui_name"],
                    "size": it["size"],
                    "itcm_base": it["itcm_base"],
                    "dtcm_base": it["dtcm_base"],
                    "sdram_base": it["sdram_base"],
                    "init_addr": it["init_addr"],
                    "process_addr": it["process_addr"],
                    "file": it["file"],
                }
                for it in items_sorted
            ],
        }

        if not args.no_disasm:
            write_annotated_asm(
                Path(primary["asm_file"]),
                Path(primary["file"]),
                ann_path,
                entry,
                known_tables,
            )

        unique_effects.append(entry)

    manifest_path = effects_root / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    unique_path = effects_root / "unique_effects.json"
    unique_path.write_text(json.dumps(unique_effects, indent=2) + "\n", encoding="utf-8")

    print(f"Wrote {manifest_path} ({len(manifest)} slot entries)")
    print(f"Wrote {unique_path} ({len(unique_effects)} unique effects)")
    if not args.no_disasm:
        print(f"Wrote {len(unique_effects)} annotated disassemblies to {annotated_dir}/")


if __name__ == "__main__":
    main()
