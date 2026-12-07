#!/usr/bin/env python3
"""Parse a Keil uVision .uvprojx project and emit a GNU Make include fragment.

Generates explicit compile rules per source file so filenames containing spaces
(e.g. GUI font/image assets) work reliably with GNU Make on Linux and macOS.
"""

import argparse
from pathlib import Path
import re
import shlex
import xml.etree.ElementTree as ET


def normalize_rel(project_dir: Path, repo_root: Path, win_path: str) -> str:
    rel = win_path.strip().replace("\\", "/")
    resolved = (project_dir / rel).resolve()
    return resolved.relative_to(repo_root.resolve()).as_posix()


def parse_defines(raw: str):
    if not raw:
        return []
    result = []
    for item in raw.split(","):
        token = item.strip()
        if not token:
            continue
        token = re.sub(r"\s*=\s*", "=", token)
        result.append(token)
    return result


def make_escape(path: str) -> str:
    return path.replace(" ", "\\ ")


def obj_rel_path(src: str) -> str:
    safe = src.replace(" ", "_sp_")
    return safe[:-2] + ".o"


def parse_uvprojx(uvprojx_path: Path, repo_root: Path, target_name: str):
    project_dir = uvprojx_path.parent
    root = ET.parse(uvprojx_path).getroot()

    target = None
    for candidate in root.findall(".//Target"):
        if candidate.findtext("TargetName") == target_name:
            target = candidate
            break
    if target is None:
        raise SystemExit(f"Target '{target_name}' not found in {uvprojx_path}")

    tads = target.find("TargetOption/TargetArmAds")
    c_vc = tads.find("Cads/VariousControls")
    ld_misc = tads.findtext("LDads/Misc") or ""

    defines = parse_defines(c_vc.findtext("Define") or "")
    includes = []
    for inc in (c_vc.findtext("IncludePath") or "").split(";"):
        inc = inc.strip()
        if inc:
            includes.append(normalize_rel(project_dir, repo_root, inc))

    c_sources = []
    libs = []
    for group in target.findall("Groups/Group"):
        for f in group.findall("Files/File"):
            inc_in_build = f.findtext("FileOption/CommonProperty/IncludeInBuild")
            if inc_in_build == "0":
                continue
            ftype = (f.findtext("FileType") or "").strip()
            fpath = f.findtext("FilePath") or ""
            if not fpath:
                continue
            norm = normalize_rel(project_dir, repo_root, fpath)
            if ftype == "1" and norm.lower().endswith(".c"):
                c_sources.append(norm)
            elif ftype == "4" and norm.lower().endswith((".lib", ".a")):
                libs.append(norm)

    for token in ld_misc.split():
        if token.lower().endswith((".lib", ".a")) and not token.startswith("-"):
            norm = normalize_rel(project_dir, repo_root, token)
            if norm not in libs:
                libs.append(norm)

    return defines, includes, c_sources, libs


def emit_mk(prefix: str, obj_dir: str, defines, includes, c_sources, libs) -> str:
    lines = ["# Auto-generated from .uvprojx by Tools/uvprojx_to_mk.py — do not edit manually\n"]

    lines.append(f"{prefix}_DEFINES := \\")
    for d in defines:
        lines.append(f"  -D{d} \\")
    lines.append("")

    lines.append(f"{prefix}_INCLUDES := \\")
    for inc in includes:
        lines.append(f"  -I{inc} \\")
    lines.append("")

    objs = [f"{obj_dir}/{obj_rel_path(src)}" for src in c_sources]
    lines.append(f"{prefix}_C_OBJS := \\")
    for obj in objs:
        lines.append(f"  {obj} \\")
    lines.append("")

    lines.append(f"{prefix}_LIBS := \\")
    for lib in libs:
        lines.append(f"  {lib} \\")
    lines.append("")

    # Explicit compile rules handle filenames containing spaces cleanly
    for src, obj in zip(c_sources, objs):
        dep = make_escape(src)
        quoted_src = shlex.quote(src)
        lines.append(f"{obj}: {dep}")
        lines.append("\t@mkdir -p $(dir $@)")
        lines.append(f"\t$(CC) $(COMMON_CFLAGS) $({prefix}_DEFINES) $({prefix}_INCLUDES) -c {quoted_src} -o $@")
        lines.append("")

    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description="Convert Keil .uvprojx to Make rules.")
    parser.add_argument("uvprojx", type=Path)
    parser.add_argument("--prefix", required=True)
    parser.add_argument("--obj-dir", required=True)
    parser.add_argument("--target", default="Firmware")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    repo_root = Path(__file__).resolve().parents[1]
    defines, includes, c_sources, libs = parse_uvprojx(args.uvprojx, repo_root, args.target)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(emit_mk(args.prefix, args.obj_dir, defines, includes, c_sources, libs), encoding="utf-8")


if __name__ == "__main__":
    main()
