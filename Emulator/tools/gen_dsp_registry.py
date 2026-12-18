#!/usr/bin/env python3
"""Generate Emulator/src/generated_dsp_registry.{h,c} and Emulator/generated_sources.mk
directly from the real Ampero Mini firmware tables and all 151 decompiled C99 effects."""

import re
import struct
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
EMU_DIR = REPO_ROOT / "Emulator"
SRC_DIR = EMU_DIR / "src"

BLOCK_NAMES = ["FX1", "FX2", "AMP", "NR", "CAB", "EQ", "FX3", "DLY", "REVB"]
# Map README slot prefix -> block index
PREFIX_TO_BLOCK = {
    "FX1": 0,
    "FX2_DRV": 1,
    "AMP": 2,
    "NR": 3,
    "IR_CAB": 4,
    "EQ": 5,
    "FX3_MOD": 6,
    "DLY": 7,
    "REVB": 8,
}


def strip_c_comments(text: str) -> str:
    # The Strymon rows are appended directly from the shared catalog below.
    text = re.sub(r'^#include .*Shared/generated/.*$', '', text, flags=re.M)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//.*", "", text)
    return text


def find_exported_entry_points(c_path: Path):
    """Find the non-static *_init and *_process function names in a decompiled C file."""
    src = strip_c_comments(c_path.read_text(encoding="utf-8", errors="replace"))
    inits = re.findall(r"(?m)^\s*(?!static\b)void\s+([A-Za-z_][A-Za-z0-9_]*_init)\s*\(", src)
    procs = re.findall(r"(?m)^\s*(?!static\b)void\s+([A-Za-z_][A-Za-z0-9_]*_process)\s*\(", src)
    if not inits or not procs:
        raise RuntimeError(f"Could not find init/process in {c_path}: inits={inits} procs={procs}")
    return inits[-1], procs[-1]


def parse_readme_slots():
    """Parse Docs/Effects/README.md -> {(block_idx, slot_idx): (rel_c_path, init_fn, proc_fn)}."""
    readme = (REPO_ROOT / "Docs" / "Effects" / "README.md").read_text(encoding="utf-8")
    slot_map = {}
    c_files = set()
    # Match rows: | **Name** (`Internal`) | `SLOTS` | size | params | doc | [`file.c`](../../Components/Effects/Decompiled/...) |
    row_re = re.compile(
        r"^\|\s*\*\*([^*]+)\*\*\s*\(`[^`]*`\)\s*\|\s*`([^`]+)`\s*\|\s*[\d,]+\s*\|\s*([^|]*)\|\s*[^|]*\|\s*\[`[^`]+`\]\(\.\./\.\./([^)]+\.c)\)\s*\|",
        re.M,
    )
    for m in row_re.finditer(readme):
        slots_str = m.group(2)
        rel_c = m.group(4).strip()
        c_path = REPO_ROOT / rel_c
        init_fn, proc_fn = find_exported_entry_points(c_path)
        c_files.add(rel_c)
        for sm in re.finditer(r"([A-Z0-9_]+)\[(\d+)\]", slots_str):
            pfx, idx = sm.group(1), int(sm.group(2))
            if pfx in PREFIX_TO_BLOCK:
                slot_map[(PREFIX_TO_BLOCK[pfx], idx)] = (rel_c, init_fn, proc_fn)
    return slot_map, sorted(c_files)


def parse_string_array_defs(text: str):
    """Parse `const uint8_t * [const] Name[] = { "a", "b", ... };` -> {Name: [strings]}."""
    text = strip_c_comments(text)
    out = {}
    pat = re.compile(
        r"const\s+uint8_t\s*\*\s*(?:const\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*\[\s*[^\]]*\]\s*=\s*\{(.*?)\};",
        re.S,
    )
    for m in pat.finditer(text):
        name = m.group(1)
        body = m.group(2)
        strs = re.findall(r'"([^"]*)"', body)
        out[name] = strs
    return out


def parse_ptr_array_items(text: str, arr_name: str):
    """Parse `... arr_name[...] = { ident1, ident2, ... };` -> [ident1, ident2, ...]."""
    text = strip_c_comments(text)
    pat = re.compile(
        r"\b" + re.escape(arr_name) + r"\s*\[\s*[^\]]*\]\s*=\s*\{(.*?)\};",
        re.S,
    )
    m = pat.search(text)
    if not m:
        raise RuntimeError(f"Array {arr_name} not found")
    items = [tok.strip() for tok in m.group(1).split(",") if tok.strip()]
    return items


def eval_simple_int_expr(expr: str) -> int:
    expr = expr.strip()
    if not re.fullmatch(r"[0-9+\-*/() \t]+", expr):
        return 0
    return int(eval(expr, {"__builtins__": {}}, {}))


def parse_u16_arrays(text: str):
    """Parse `const uint16_t Name[] = { 50, 1000-80, ... };` -> {Name: [int]}."""
    text = strip_c_comments(text)
    out = {}
    pat = re.compile(
        r"const\s+uint16_t\s+([A-Za-z_][A-Za-z0-9_]*)\s*\[\s*[^\]]*\]\s*=\s*\{(.*?)\};",
        re.S,
    )
    for m in pat.finditer(text):
        name = m.group(1)
        vals = [eval_simple_int_expr(v) for v in m.group(2).split(",") if v.strip()]
        out[name] = vals
    return out


def parse_pc_encodes():
    """Evaluate all *_TYPE_Encode arrays from MainMCU/Audio/algorithm_id_map.{h,c}."""
    hdr = strip_c_comments((REPO_ROOT / "MainMCU" / "Audio" / "algorithm_id_map.h").read_text(encoding="utf-8", errors="replace"))
    src = strip_c_comments((REPO_ROOT / "MainMCU" / "Audio" / "algorithm_id_map.c").read_text(encoding="utf-8", errors="replace"))

    consts = {}
    for m in re.finditer(r"#define\s+([A-Za-z_][A-Za-z0-9_]*)\s+(0x[0-9A-Fa-f]+|\d+)", hdr):
        consts[m.group(1)] = int(m.group(2), 0)

    # Evaluate every enum block in header
    for em in re.finditer(r"enum\s*\{(.*?)\}\s*;", hdr, re.S):
        cur = 0
        for item in em.group(1).split(","):
            item = item.strip()
            if not item:
                continue
            if "=" in item:
                k, v = item.split("=", 1)
                k = k.strip()
                v = v.strip()
                # Replace known constants
                def repl(mm):
                    tok = mm.group(0)
                    return str(consts[tok]) if tok in consts else tok
                v_eval = re.sub(r"[A-Za-z_][A-Za-z0-9_]*", repl, v)
                cur = int(eval(v_eval, {"__builtins__": {}}, {}))
                consts[k] = cur
            else:
                consts[item] = cur
            cur += 1

    enc_tables = {}
    map_names = [
        (0, "FX1_TYPE_Encode"),
        (1, "FX2_TYPE_Encode"),
        (2, "AMP_TYPE_Encode"),
        (3, "NR_TYPE_Encode"),
        (4, "CAB_TYPE_Encode"),
        (5, "EQ_TYPE_Encode"),
        (6, "FX3_TYPE_Encode"),
        (7, "DLY_TYPE_Encode"),
        (8, "REB_TYPE_Encode"),
    ]
    for blk, arr_name in map_names:
        items = parse_ptr_array_items(src, arr_name)
        enc_tables[blk] = [consts.get(it, idx) for idx, it in enumerate(items)]
    return enc_tables


def parse_ir_names():
    """Read the 60 factory IR cabinet names directly from Tools/Bin/SysWavIR.bin."""
    ir_bin = REPO_ROOT / "Tools" / "Bin" / "SysWavIR.bin"
    names = []
    if ir_bin.exists():
        data = ir_bin.read_bytes()
        entry_sz = 32 + 1024 * 4
        for i in range(60):
            off = i * entry_sz
            if off + 32 <= len(data):
                nm = data[off : off + 32].split(b"\x00", 1)[0].decode("ascii", errors="replace").strip()
                names.append(nm or f"Factory IR {i+1}")
    while len(names) < 60:
        names.append(f"Factory IR {len(names)+1}")
    for i in range(10):
        names.append(f"User IR {i+1}")
    return names


def load_block_metadata():
    """Extract names, param names, defaults, and maxes for all 9 blocks from MainMCU/Audio/."""
    import sys
    sys.path.insert(0, str(REPO_ROOT / 'Tools'))
    from strymon import parse, catalog, base
    selected = parse(REPO_ROOT / 'StrymonEffects.conf')
    audio_dir = REPO_ROOT / "MainMCU" / "Audio"
    defaults_txt = (audio_dir / "effect_parameter_defaults.c").read_text(encoding="utf-8", errors="replace")
    synctab_txt = (audio_dir / "SyncTab.c").read_text(encoding="utf-8", errors="replace")

    def_arrays = parse_u16_arrays(defaults_txt)
    max_arrays = parse_u16_arrays(synctab_txt)

    block_specs = [
        (0, "fx1_parameters.c", "FX1_AlgorParaName", "FX1_AlgorName", "FX1_ParaDefaultValue", "FX1_Max"),
        (1, "fx2_parameters.c", "FX2_AlgorParaName", "FX2_AlgorName", "FX2_ParaDefaultValue", "FX2_Max"),
        (2, "amp_parameters.c", "AMP_AlgorParaName", "AMP_AlgorName", "AMP_ParaDefaultValue", None),
        (3, "noise_reduction_parameters.c", "NR_AlgorParaName", "NR_AlgorName", "NR_ParaDefaultValue", None),
        (4, "ir_cab_parameters.c", "IR_CAB_AlgorParaName", None, "CAB_ParaDefaultValue", None),
        (5, "eq_parameters.c", "EQ_AlgorParaName", "EQ_AlgorName", "EQ_ParaDefaultValue", None),
        (6, "fx3_mod_parameters.c", "FX3_MOD_AlgorParaName", "FX3_AlgorName", "FX3_ParaDefaultValue", "FX3_Max"),
        (7, "delay_parameters.c", "DLY_AlgorParaName", "DLY_AlgorName", "DLY_ParaDefaultValue", "Delay_Max"),
        (8, "reverb_parameters.c", "REVB_AlgorParaName", "REVB_AlgorName", "RVB_ParaDefaultValue", None),
    ]

    ir_names = parse_ir_names()
    enc_tables = parse_pc_encodes()
    result = {}

    for blk, fname, para_ptr_arr, name_arr, def_ptr_arr, max_ptr_arr in block_specs:
        txt = (audio_dir / fname).read_text(encoding="utf-8", errors="replace")
        str_defs = parse_string_array_defs(txt)
        para_ptrs = parse_ptr_array_items(txt, para_ptr_arr)
        def_ptrs = parse_ptr_array_items(defaults_txt, def_ptr_arr)
        max_ptrs = parse_ptr_array_items(synctab_txt, max_ptr_arr) if max_ptr_arr else []

        if blk == 4:
            names = ir_names
        else:
            raw_names = str_defs.get(name_arr, [])
            names = list(raw_names)

        count = len(para_ptrs)
        entries = []
        for idx in range(count):
            # Resolve display name
            if blk in (0, 1):
                if idx < len(names) and idx < 55:
                    disp = names[idx]
                elif 55 <= idx < 60:
                    disp = f"Sound Clone {idx - 54}"
                elif idx == 60:
                    disp = "Poly Whammy"
                elif idx == 61:
                    disp = "Native OD"
                elif idx == 62:
                    disp = "Stone Pha"
                elif idx == 63:
                    disp = "Barber Pha"
                elif idx == 64:
                    disp = "Pitch SHFT"
                elif idx == 65:
                    disp = "Z-Vibrato"
                elif idx == 66:
                    disp = "RackComp"
                else:
                    disp = f"{BLOCK_NAMES[blk]} {idx}"
            elif blk == 2:
                if idx < len(names) and idx < 55:
                    disp = names[idx]
                elif 55 <= idx < 60:
                    disp = f"Amp Clone {idx - 54}"
                elif 60 <= idx < 68:
                    disp = f"NAM A2 Lite {idx - 59}"
                else:
                    disp = f"AMP {idx}"
            elif blk == 4:
                disp = names[idx] if idx < len(names) else f"CAB {idx}"
            else:
                disp = names[idx] if idx < len(names) else f"{BLOCK_NAMES[blk]} {idx}"

            pnames = str_defs.get(para_ptrs[idx], [])
            pdefs = def_arrays.get(def_ptrs[idx], []) if idx < len(def_ptrs) else []
            if max_ptrs and idx < len(max_ptrs):
                pmaxs = list(max_arrays.get(max_ptrs[idx], []))
            else:
                pmaxs = [100] * len(pnames)
                # Apply exact firmware GetParaMaxVal overrides for blocks without SyncTab Max
                if blk == 2:  # AMP
                    if idx in (2, 7, 11) and len(pmaxs) > 5:
                        pmaxs[5] = 1
                    elif idx == 3 and len(pmaxs) > 3:
                        pmaxs[3] = 1
                    elif idx in (4, 47) and len(pmaxs) > 1:
                        pmaxs[1] = 1
                    elif idx == 48 and len(pmaxs) > 3:
                        pmaxs[3] = 4
                elif blk == 3:  # NR
                    if idx == 1 and len(pmaxs) > 1:
                        pmaxs[1] = 1
                elif blk == 4:  # CAB
                    # Mic Type (0..10), Vol (0..100), X (0..100), Y (0..100), Z (0..100), LoCut (0..97), HiCut (0..1801)
                    pmaxs = [10, 100, 100, 100, 100, 97, 1801][:len(pnames)]
                elif blk == 5:  # EQ
                    if idx == 4:  # Para EQ
                        pmaxs = [35, 99, 100, 100, 99, 100, 90, 99, 100, 110, 99, 100, 100, 100, 100][:len(pnames)]
                elif blk == 8:  # REVB (Trail switch is last param = 0..1)
                    if idx == 14: pmaxs[3:5] = [17, 17]
                    if idx == 15: pmaxs[3:6] = [6, 2, 127]
                    if idx == 16: pmaxs[3:7] = [27, 28, 18, 2]
                    if len(pmaxs) > 0:
                        pmaxs[-1] = 1
            npar = min(len(pnames), 15)
            pnames = pnames[:npar]
            pdefs = (pdefs + [50] * npar)[:npar]
            pmaxs = (pmaxs + [100] * npar)[:npar]
            pc_enc = enc_tables[blk][idx] if idx < len(enc_tables[blk]) else idx

            entries.append({
                "idx": idx,
                "name": disp,
                "pc_encode": pc_enc,
                "num_params": npar,
                "param_names": pnames,
                "param_defaults": pdefs,
                "param_max": pmaxs,
            })
        category = BLOCK_NAMES[blk]
        if category in base:
            assert len(entries) == base[category], (category, len(entries))
            for key in selected:
                cat, code, label, params, defaults, limits, _ = catalog[key]
                if cat == category:
                    entries.append(dict(idx=len(entries), name=label, pc_encode=code,
                                        num_params=len(params), param_names=params,
                                        param_defaults=defaults, param_max=limits))
        result[blk] = entries
    return result


def c_str(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    SRC_DIR.mkdir(parents=True, exist_ok=True)
    slot_map, decomp_files = parse_readme_slots()
    meta = load_block_metadata()

    # Collect all extern decompiled function declarations
    extern_decls = set()
    for (blk, idx), (rel_c, init_fn, proc_fn) in slot_map.items():
        extern_decls.add((init_fn, proc_fn))

    # Write generated_sources.mk
    mk_lines = ["# Auto-generated by Emulator/tools/gen_dsp_registry.py", "DECOMPILED_SRCS := \\"]
    for i, rf in enumerate(decomp_files):
        cont = " \\" if i + 1 < len(decomp_files) else ""
        mk_lines.append(f"\t../{rf}{cont}")
    (EMU_DIR / "generated_sources.mk").write_text("\n".join(mk_lines) + "\n", encoding="utf-8")

    # Write generated_dsp_registry.h
    hdr = """/* Auto-generated by Emulator/tools/gen_dsp_registry.py — DO NOT EDIT */
#ifndef GENERATED_DSP_REGISTRY_H_
#define GENERATED_DSP_REGISTRY_H_

#include <stdint.h>

#define EMU_NUM_BLOCKS 9
#define EMU_MAX_PARAMS 15

typedef void (*emu_algor_init_t)(uint16_t *knob, uint16_t *tapTempo);
typedef void (*emu_algor_process_t)(float *data, uint16_t frameSize, uint16_t *knob,
                                    uint8_t *bypassType, uint8_t *moduleSwitch,
                                    uint16_t *tapTempo, uint16_t *extParam);

typedef struct {
    const char         *name;
    uint16_t            pc_encode;
    uint8_t             num_params;
    uint8_t             is_custom;
    const char         *param_names[EMU_MAX_PARAMS];
    uint16_t            param_defaults[EMU_MAX_PARAMS];
    uint16_t            param_max[EMU_MAX_PARAMS];
    emu_algor_init_t    fn_init;
    emu_algor_process_t fn_process;
} EmuEffectDesc_t;

extern const char *const g_emu_block_names[EMU_NUM_BLOCKS];
extern const EmuEffectDesc_t *const g_emu_block_effects[EMU_NUM_BLOCKS];
extern const uint16_t g_emu_block_effect_counts[EMU_NUM_BLOCKS];

/* Helper to decode a Flash PC_Encode algorithm ID back to a block slot index */
uint16_t emu_decode_algor_id(uint8_t block, uint16_t pc_encode);

#endif /* GENERATED_DSP_REGISTRY_H_ */
"""
    (SRC_DIR / "generated_dsp_registry.h").write_text(hdr, encoding="utf-8")

    # Write generated_dsp_registry.c
    c_lines = [
        "/* Auto-generated by Emulator/tools/gen_dsp_registry.py — DO NOT EDIT */",
        '#include "generated_dsp_registry.h"',
        "#include <stddef.h>",
        "",
        "/* Native / custom host wrappers implemented in emu_dsp.c & emu_cab_ir.c */",
        "extern void emu_cab_ir_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_cab_ir_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_poly_whammy_fx1_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_poly_whammy_fx1_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_poly_whammy_fx2_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_poly_whammy_fx2_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_poly_whammy_fx3_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_poly_whammy_fx3_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_stone_pha_fx1_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_stone_pha_fx1_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_stone_pha_fx2_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_stone_pha_fx2_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_stone_pha_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_stone_pha_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_barber_pha_fx1_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_barber_pha_fx1_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_barber_pha_fx2_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_barber_pha_fx2_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_barber_pha_fx3_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_barber_pha_fx3_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_pitch_fx1_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_pitch_fx1_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_pitch_fx2_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_pitch_fx2_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_pitch_fx3_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_pitch_fx3_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_vibrato_fx1_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_vibrato_fx1_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_vibrato_fx2_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_vibrato_fx2_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_vibrato_fx3_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_vibrato_fx3_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_rackcomp_fx1_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_rackcomp_fx1_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_rackcomp_fx2_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_rackcomp_fx2_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_z_lofi_dly_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_z_lofi_dly_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_nam_a2_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_nam_a2_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "extern void emu_bypass_init(uint16_t *knob, uint16_t *tapTempo);",
        "extern void emu_bypass_process(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);",
        "",
        "/* 151 Decompiled stock Ampero Mini C99 effect entry points */",
    ]
    for init_fn, proc_fn in sorted(extern_decls):
        c_lines.append(f"extern void {init_fn}(uint16_t *knob, uint16_t *tapTempo);")
        c_lines.append(f"extern void {proc_fn}(float *data, uint16_t frameSize, uint16_t *knob, uint8_t *bypassType, uint8_t *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam);")
    c_lines.append("")

    total_slots = 0
    bound_slots = 0
    for blk in range(9):
        entries = meta[blk]
        c_lines.append(f"static const EmuEffectDesc_t k_block_{blk}_effects[{len(entries)}] = {{")
        for e in entries:
            idx = e["idx"]
            total_slots += 1
            is_custom = 0
            if blk == 4:
                init_sym, proc_sym = "emu_cab_ir_init", "emu_cab_ir_process"
            elif blk == 0 and idx == 60:
                init_sym, proc_sym = "emu_poly_whammy_fx1_init", "emu_poly_whammy_fx1_process"
                is_custom = 1
            elif blk == 0 and idx == 62:
                init_sym, proc_sym = "emu_stone_pha_fx1_init", "emu_stone_pha_fx1_process"
                is_custom = 1
            elif blk == 0 and idx == 63:
                init_sym, proc_sym = "emu_barber_pha_fx1_init", "emu_barber_pha_fx1_process"
                is_custom = 1
            elif blk == 0 and idx == 64:
                init_sym, proc_sym = "emu_z_pitch_fx1_init", "emu_z_pitch_fx1_process"
                is_custom = 1
            elif blk == 0 and idx == 65:
                init_sym, proc_sym = "emu_z_vibrato_fx1_init", "emu_z_vibrato_fx1_process"
                is_custom = 1
            elif blk == 0 and idx == 66:
                init_sym, proc_sym = "emu_z_rackcomp_fx1_init", "emu_z_rackcomp_fx1_process"
                is_custom = 1
            elif blk == 1 and idx == 60:
                init_sym, proc_sym = "emu_poly_whammy_fx2_init", "emu_poly_whammy_fx2_process"
                is_custom = 1
            elif blk == 1 and idx == 62:
                init_sym, proc_sym = "emu_stone_pha_fx2_init", "emu_stone_pha_fx2_process"
                is_custom = 1
            elif blk == 1 and idx == 63:
                init_sym, proc_sym = "emu_barber_pha_fx2_init", "emu_barber_pha_fx2_process"
                is_custom = 1
            elif blk == 1 and idx == 64:
                init_sym, proc_sym = "emu_z_pitch_fx2_init", "emu_z_pitch_fx2_process"
                is_custom = 1
            elif blk == 1 and idx == 65:
                init_sym, proc_sym = "emu_z_vibrato_fx2_init", "emu_z_vibrato_fx2_process"
                is_custom = 1
            elif blk == 1 and idx == 66:
                init_sym, proc_sym = "emu_z_rackcomp_fx2_init", "emu_z_rackcomp_fx2_process"
                is_custom = 1
            elif blk == 6 and idx == 30:
                init_sym, proc_sym = "emu_stone_pha_init", "emu_stone_pha_process"
                is_custom = 1
            elif blk == 6 and idx == 31:
                init_sym, proc_sym = "emu_poly_whammy_fx3_init", "emu_poly_whammy_fx3_process"
                is_custom = 1
            elif blk == 6 and idx == 32:
                init_sym, proc_sym = "emu_barber_pha_fx3_init", "emu_barber_pha_fx3_process"
                is_custom = 1
            elif blk == 6 and idx == 33:
                init_sym, proc_sym = "emu_z_pitch_fx3_init", "emu_z_pitch_fx3_process"
                is_custom = 1
            elif blk == 6 and idx == 34:
                init_sym, proc_sym = "emu_z_vibrato_fx3_init", "emu_z_vibrato_fx3_process"
                is_custom = 1
            elif blk == 7 and idx == 18:
                init_sym, proc_sym = "emu_z_lofi_dly_init", "emu_z_lofi_dly_process"
                is_custom = 1
            elif blk == 2 and idx >= 60:
                init_sym, proc_sym = "emu_nam_a2_init", "emu_nam_a2_process"
                is_custom = 1
            elif blk == 8 and 13 <= idx <= 24:
                # The per-engine adapter is called directly by emu_dsp.c.
                init_sym, proc_sym = "NULL", "NULL"
                is_custom = 1
            elif (blk, idx) in slot_map:
                _, init_sym, proc_sym = slot_map[(blk, idx)]
            else:
                init_sym, proc_sym = "emu_bypass_init", "emu_bypass_process"

            if init_sym != "emu_bypass_init":
                bound_slots += 1

            pnames_c = ", ".join(c_str(p) for p in e["param_names"]) if e["param_names"] else "NULL"
            pdefs_c = ", ".join(str(v) for v in e["param_defaults"]) if e["param_defaults"] else "0"
            pmaxs_c = ", ".join(str(v) for v in e["param_max"]) if e["param_max"] else "100"
            c_lines.append(
                f"    {{ {c_str(e['name'])}, {e['pc_encode']}U, {e['num_params']}U, {is_custom}U, "
                f"{{ {pnames_c} }}, {{ {pdefs_c} }}, {{ {pmaxs_c} }}, {init_sym}, {proc_sym} }},"
            )
        c_lines.append("};")
        c_lines.append("")

    c_lines.append("const char *const g_emu_block_names[EMU_NUM_BLOCKS] = {")
    c_lines.append("    " + ", ".join(c_str(n) for n in BLOCK_NAMES))
    c_lines.append("};")
    c_lines.append("")
    c_lines.append("const EmuEffectDesc_t *const g_emu_block_effects[EMU_NUM_BLOCKS] = {")
    c_lines.append("    " + ", ".join(f"k_block_{b}_effects" for b in range(9)))
    c_lines.append("};")
    c_lines.append("")
    c_lines.append("const uint16_t g_emu_block_effect_counts[EMU_NUM_BLOCKS] = {")
    c_lines.append("    " + ", ".join(f"{len(meta[b])}U" for b in range(9)))
    c_lines.append("};")
    c_lines.append("")
    c_lines.append("""uint16_t emu_decode_algor_id(uint8_t block, uint16_t pc_encode)
{
    if (block >= EMU_NUM_BLOCKS) return 0U;
    uint16_t cnt = g_emu_block_effect_counts[block];
    const EmuEffectDesc_t *list = g_emu_block_effects[block];
    for (uint16_t i = 0U; i < cnt; i++) {
        if (list[i].pc_encode == pc_encode) return i;
    }
    return (pc_encode < cnt) ? pc_encode : 0U;
}
""")

    (SRC_DIR / "generated_dsp_registry.c").write_text("\n".join(c_lines) + "\n", encoding="utf-8")
    print(f"Generated registry: {len(decomp_files)} decompiled C files, {bound_slots}/{total_slots} slots bound across 9 blocks.")
    for b in range(9):
        print(f"  Block {b} ({BLOCK_NAMES[b]}): {len(meta[b])} models")


if __name__ == "__main__":
    main()
