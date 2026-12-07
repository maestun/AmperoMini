#!/usr/bin/env python3
"""Normalize ARM Compiler 5 (armcc) .lib ELF archives for GNU ld.

Older ARM Compiler 5 object files (such as arm_cortexM7lfsp_math.lib) sometimes
place STB_LOCAL symbols at or after SHT_SYMTAB.sh_info, which modern GNU ld
(binutils >= 2.36) rejects with:
    .symtab local symbol at index N (>= sh_info of M)

This script extracts the archive into a temporary directory, reorders .symtab
in any non-compliant ELF32 little-endian object so all STB_LOCAL symbols precede
non-local symbols, updates sh_info and all relocation/group symbol indices, and
repacks the archive into the requested output path using `ar`.
"""

import argparse
from pathlib import Path
import struct
import subprocess
import tempfile

SHT_SYMTAB = 2
SHT_RELA = 4
SHT_REL = 9
SHT_GROUP = 17
STB_LOCAL = 0


def fix_elf32_object(raw: bytes) -> bytes:
    if len(raw) < 52 or raw[:4] != b"\x7fELF" or raw[4] != 1 or raw[5] != 1:
        return raw

    e_shoff, = struct.unpack_from("<I", raw, 32)
    e_shentsize, e_shnum = struct.unpack_from("<HH", raw, 46)
    if e_shoff == 0 or e_shnum == 0:
        return raw

    shdrs = [
        list(struct.unpack_from("<10I", raw, e_shoff + i * e_shentsize))
        for i in range(e_shnum)
    ]

    buf = bytearray(raw)
    modified = False

    for sym_idx, sh in enumerate(shdrs):
        sh_type, sh_off, sh_size, sh_info, sh_entsize = sh[1], sh[4], sh[5], sh[7], sh[9]
        if sh_type != SHT_SYMTAB or sh_entsize != 16:
            continue

        nsyms = sh_size // sh_entsize
        needs_fix = any(
            (buf[sh_off + i * 16 + 12] >> 4) == STB_LOCAL
            for i in range(sh_info, nsyms)
        )
        if not needs_fix:
            continue

        entries = [bytes(buf[sh_off + i * 16 : sh_off + (i + 1) * 16]) for i in range(nsyms)]
        locals_idx = [i for i in range(nsyms) if (entries[i][12] >> 4) == STB_LOCAL]
        globals_idx = [i for i in range(nsyms) if (entries[i][12] >> 4) != STB_LOCAL]
        new_order = locals_idx + globals_idx
        new_sh_info = len(locals_idx)

        old_to_new = [0] * nsyms
        for new_i, old_i in enumerate(new_order):
            old_to_new[old_i] = new_i

        # Write reordered .symtab
        new_symtab = b"".join(entries[old_i] for old_i in new_order)
        buf[sh_off : sh_off + sh_size] = new_symtab

        # Update .symtab sh_info
        sh[7] = new_sh_info
        struct.pack_into("<10I", buf, e_shoff + sym_idx * e_shentsize, *sh)

        # Remap symbol indices in all REL/RELA/GROUP sections referencing this symtab
        for r_idx, rsh in enumerate(shdrs):
            r_type, r_off, r_size, r_link, r_info, r_entsize = (
                rsh[1], rsh[4], rsh[5], rsh[6], rsh[7], rsh[9]
            )
            if r_link != sym_idx:
                continue
            if r_type in (SHT_REL, SHT_RELA) and r_entsize in (8, 12):
                count = r_size // r_entsize
                for j in range(count):
                    pos = r_off + j * r_entsize + 4
                    rel_info, = struct.unpack_from("<I", buf, pos)
                    old_sym = rel_info >> 8
                    rel_type = rel_info & 0xFF
                    new_sym = old_to_new[old_sym]
                    struct.pack_into("<I", buf, pos, (new_sym << 8) | rel_type)
            elif r_type == SHT_GROUP and r_info < nsyms:
                rsh[7] = old_to_new[r_info]
                struct.pack_into("<10I", buf, e_shoff + r_idx * e_shentsize, *rsh)

        modified = True

    return bytes(buf) if modified else raw


def main():
    parser = argparse.ArgumentParser(description="Normalize armcc .lib archive for GNU ld.")
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--ar", default="arm-none-eabi-ar")
    args = parser.parse_args()

    src = args.input.resolve()
    dst = args.output.resolve()
    dst.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(dir=dst.parent) as td:
        tmp = Path(td)
        # Preserve member order from `ar t`
        members = subprocess.check_output([args.ar, "t", str(src)], text=True).splitlines()
        subprocess.check_call([args.ar, "x", str(src)], cwd=tmp)

        fixed_paths = []
        for name in members:
            member_path = tmp / name
            if not member_path.is_file():
                continue
            raw = member_path.read_bytes()
            fixed = fix_elf32_object(raw)
            if fixed is not raw:
                member_path.write_bytes(fixed)
            fixed_paths.append(name)

        staged = tmp / "out.a"
        # Pass members via response file or chunks in case there are >1000 members (e.g. emWin)
        chunk_size = 200
        for start in range(0, len(fixed_paths), chunk_size):
            chunk = fixed_paths[start : start + chunk_size]
            flags = "rc" if start + chunk_size < len(fixed_paths) else "rcs"
            subprocess.check_call([args.ar, flags, str(staged), *chunk], cwd=tmp)

        staged.replace(dst)


if __name__ == "__main__":
    main()
