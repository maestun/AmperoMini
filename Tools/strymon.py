"""Generate matching Ampero DSP, MCU and emulator tables from StrymonEffects.conf."""

from pathlib import Path
import re, sys

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Components/Effects/ThirdParty/Strymon/Shared/generated"
# Local indices are dense. PC preset codes and the internal kernel numbers are stable.
base = {"REVB": 13, "FX2": 67, "FX3": 35, "DLY": 19}
catalog = {}


def add(key, cat, code, label, params, defaults, limits={}, memory=0):
    names = params.split("|")
    maximum = [limits.get(i, 1 if n == "Trail" else 100) for i, n in enumerate(names)]
    assert len(names) == len(defaults) <= 15 and all(
        0 <= v <= m for v, m in zip(defaults, maximum)
    )
    catalog[key] = (cat, code, label, names, defaults, maximum, memory)


add(
    "SKY_CLOUD",
    "REVB",
    0x202,
    "Sky Cloud",
    "Mix|Pre Delay|Decay|Low End|Diffusion|Tone|Mod|Trail",
    [35, 35, 38, 50, 86, 68, 48, 1],
    {},
    0,
)
add(
    "SKY_BLOOM",
    "REVB",
    0x203,
    "Sky Bloom",
    "Mix|Pre Delay|Decay|Length|Feedback|Trail",
    [35, 0, 39, 8, 6, 1],
    {3: 17, 4: 17},
    80000,
)
add(
    "SKY_CHORALE",
    "REVB",
    0x204,
    "Sky Chorale",
    "Mix|Pre Delay|Decay|Vowel|Reso|Mod|Trail",
    [35, 0, 39, 0, 1, 64, 1],
    {3: 6, 4: 2, 5: 127},
    0,
)
add(
    "SKY_SHIMMER",
    "REVB",
    0x205,
    "Sky Shimmer",
    "Mix|Pre Delay|Decay|Shift 1|Shift 2|Amount|Mode|Trail",
    [35, 0, 39, 25, 0, 9, 0, 1],
    {3: 27, 4: 28, 5: 18, 6: 2},
    79872,
)
add(
    "SKY_MAGNETO",
    "REVB",
    0x206,
    "Sky Magneto",
    "Mix|Pre Delay|Trail|Width|Wet dB",
    [35, 0, 1, 100, 24],
    {3: 200, 4: 42},
    16384,
)
add(
    "SKY_NONLINEAR",
    "REVB",
    0x207,
    "Sky Nonlinear",
    "Mix|Pre Delay|Trail|Width|Wet dB",
    [35, 0, 1, 100, 24],
    {3: 200, 4: 42},
    131072,
)
add(
    "SKY_REFLECTIONS",
    "REVB",
    0x208,
    "Sky Reflections",
    "Mix|Pre Delay|Trail|Width|Wet dB",
    [35, 0, 1, 100, 24],
    {3: 200, 4: 42},
    80000,
)
add(
    "SKY_ROOM",
    "REVB",
    0x209,
    "Sky Room",
    "Mix|Pre Delay|Trail|Width|Wet dB",
    [35, 0, 1, 100, 24],
    {3: 200, 4: 42},
    120960,
)
add(
    "SKY_HALL",
    "REVB",
    0x20A,
    "Sky Hall",
    "Mix|Pre Delay|Trail|Width|Wet dB",
    [35, 0, 1, 100, 24],
    {3: 200, 4: 42},
    120960,
)
add(
    "SKY_PLATE",
    "REVB",
    0x20B,
    "Sky Plate",
    "Mix|Pre Delay|Trail|Width|Wet dB",
    [35, 0, 1, 100, 24],
    {3: 200, 4: 42},
    80000,
)
add(
    "SKY_SPRING",
    "REVB",
    0x20C,
    "Sky Spring",
    "Mix|Pre Delay|Trail|Width|Wet dB",
    [35, 0, 1, 100, 24],
    {3: 200, 4: 42},
    80000,
)
add(
    "SKY_SWELL",
    "REVB",
    0x20D,
    "Sky Swell",
    "Mix|Pre Delay|Decay|Trail",
    [35, 0, 39, 1],
    {},
    80000,
)
for i, n in enumerate(("Harm", "Tube", "Photo")):
    add(
        "FLINT_" + n.upper(),
        "FX3",
        0x310 + i,
        "Flint " + n,
        "Speed|Intensity|Boost",
        [48, 60, 50],
        memory=132096,
    )
for i, n in enumerate(("Spring", "Plate", "Hall")):
    add(
        "FLINT_" + n.upper(),
        "REVB",
        0x320 + i,
        "Flint " + n,
        "Mix|Decay|Color|Boost|Trail",
        [35, 48, 50, 50, 1],
        memory=787456,
    )
for i, n in enumerate(("Classic", "Cassette")):
    add(
        "DECO_" + n.upper(),
        "FX2",
        0x330 + i,
        "Deco " + n,
        "Saturation|Volume|Tone|Low Trim",
        [43, 56, 50, 0],
        memory=656384,
    )
for i, n in enumerate(("Sum", "Invert", "Bounce", "Flange")):
    add(
        "DECO_" + n.upper(),
        "FX3",
        0x340 + i,
        "Deco " + n,
        "Lag|Wobble|Blend|Boost|Wide",
        [44, 31, 50, 50, 0],
        {4: 1},
        656384,
    )
for i, n in enumerate(("Fixed", "Multi", "Single")):
    add(
        "CAP_" + n.upper(),
        "DLY",
        0x350 + i,
        "Cap " + n,
        "Time|Mix|Repeats|Age|Wow|Spring|Mode|Crinkle|Bias|Contour|Boost|Hold|Tap|Trail",
        [50, 40, 45, 38, 28, 25, 0, 50, 50, 50, 50, 0, 0, 1],
        {6: 2, 11: 1, 12: 1},
        6553600,
    )


PROFILE_TAPS = {"Reference": 32, "High": 24, "Eco": 16}
PROFILE_BANKS = {"SKY_BLOOM": 0, "SKY_CHORALE": 1, "SKY_SHIMMER": 2, "SKY_MAGNETO": 3}


def parse(path, profiles=None):
    selected = set()
    seen = set()
    for i, line in enumerate(path.read_text().splitlines(), 1):
        line = line.partition("#")[0].strip()
        if not line:
            continue
        match = re.fullmatch(r"\[([ xX])\]\s+([A-Z0-9_]+)(?:\s*=\s*(\w+))?", line)
        if not match or match[2] not in catalog or match[2] in seen:
            raise SystemExit(
                f"{path}:{i}: unknown, malformed or duplicate effect: {line}"
            )
        key, profile = match[2], match[3]
        live = profile == "Live" and key in PROFILE_BANKS and PROFILE_BANKS[key] < 3
        if profile and not live and (key not in PROFILE_BANKS or profile not in PROFILE_TAPS):
            raise SystemExit(f"{path}:{i}: unsupported quality for {key}: {profile}")
        if profiles is not None and key in PROFILE_BANKS:
            profiles[key] = profile or "Reference"
        seen.add(key)
        if match[1] != " ":
            selected.add(match[2])
    if len(seen) != len(catalog):
        raise SystemExit("Missing effects: " + ", ".join(sorted(set(catalog) - seen)))
    return [k for k in catalog if k in selected]


def emit(file, lines):
    text = (
        "/* Generated by Tools/strymon.py. Edit StrymonEffects.conf instead. */\n"
        + "\n".join(line.rstrip() for line in lines)
        + "\n"
    )
    if file.endswith(".mk"):
        text = (
            "# Generated from StrymonEffects.conf\n"
            + "\n".join(line.rstrip() for line in lines)
            + "\n"
        )
    path = OUT / file
    if not path.exists() or path.read_text() != text:
        temp = path.with_suffix(path.suffix + ".tmp" + str(__import__("os").getpid()))
        temp.write_text(text)
        temp.replace(path)


def adapter_tables(taps):
    """Shorter Blackman FIRs for the optional 160/147 wet adapters."""
    import math
    half = taps // 2
    for name, count, cut in (("up", 160, .94), ("down", 147, 147 / 160 * .94)):
        yield f"static const float sky_{name}_{taps}[{count}][{taps}] = {{"
        for i in range(count):
            delay = i / count if name == "up" else 1 - i / count
            phase = round(delay * 512) / 512
            row = []
            for j in range(taps):
                t = math.pi * (j - half + 1 - phase)
                w = .42 + .5 * math.cos(t / half) + .08 * math.cos(2 * t / half)
                row.append((math.sin(t * cut) / t if t else cut) * w)
            gain = sum(row)
            yield "    {" + ", ".join(f"{c / gain:.9e}f" for c in row) + "},"
        yield "};"


def generate(keys, profiles=None):
    OUT.mkdir(exist_ok=True, parents=True)
    import hashlib

    digest = hashlib.sha256(repr([(k, catalog[k]) for k in keys]).encode()).hexdigest()
    config = ["#pragma once", f"/* Selected parameters {digest} */"]
    for k in catalog:
        config.append(f"#define USE_{k} {int(k in keys)}")
    for key, bank in PROFILE_BANKS.items():
        if bank < 3:
            live = key in keys and (profiles or {}).get(key) == "Live"
            config.append(f"#define SKY_LIVE_{key[4:]} {int(live)}")
    sizes = {bank: PROFILE_TAPS.get((profiles or {}).get(key, "Reference"), 32)
             for key, bank in PROFILE_BANKS.items() if key in keys}
    filters = []
    for taps in (16, 24):
        ids = [str(i) for i, size in sizes.items() if size == taps]
        config.append(f"#define SKY_USE_{taps} {int(bool(ids))}")
        if ids:
            condition = " || ".join(f"(model) == {i}" for i in ids)
            config.append(f"#define SKY_IS_{taps}(model) ({condition})")
            filters.extend(adapter_tables(taps))
    emit("sky_filters.inc", filters)
    banks = [k for k in keys if k.startswith("SKY_") and k != "SKY_CLOUD"]
    first = 13 + int("SKY_CLOUD" in keys)
    config += [
        "#define REVB_NATIVE_SKY_CLOUD_ID " + ("13U" if first == 14 else "65535U"),
        f"#define REVB_NATIVE_SKY_FIRST {first}U",
        f"#define REVB_NATIVE_SKY_LAST {first+len(banks)-1}U",
        "#define SKY_MODELS(X) "
        + " ".join(
            f"X({k[4:].lower()}, {list(catalog).index(k)-1}, {catalog[k][-1]})"
            for k in banks
        ),
    ]
    emit(
        "kernels.inc",
        [f'#include "../../BigSky/banks/{k[4:].lower()}.inc"' for k in banks],
    )
    pool = max(
        [512 * 1024]
        + [
            1067776 if k == "SKY_CLOUD" else 1179648 + 4 * catalog[k][-1]
            for k in keys
            if k.startswith("SKY_")
        ]
    )
    registry = []
    dispatch = []
    metadata = []
    cpu = []
    for cat, start in base.items():
        models = [k for k in keys if catalog[k][0] == cat]
        config.append(f"#define ASTRA_{cat}_COUNT {len(models)}")
        rows = {
            k: []
            for k in (
                "definitions",
                "params",
                "counts",
                "names",
                "defaults",
                "values",
                "codes",
                "sync",
                "max",
            )
        }
        for idx, key in enumerate(models, start):
            _, code, label, params, default, maximum, memory = catalog[key]
            config.append(f"#define MODEL_{key} {idx}")
            fmt = lambda v: ",".join(map(str, v))
            rows["definitions"].append(
                f"static const uint8_t *{key}_params[]={{"
                + ",".join(f'(uint8_t*)"{p}"' for p in params)
                + "};"
            )
            rows["params"].append(f"{key}_params,")
            rows["counts"].append(f"{len(params)},")
            rows["names"].append(f'[{idx}]=(uint8_t*)"{label}",')
            rows["defaults"].append(
                f"static const uint16_t {key}_def[]={{" + fmt(default) + "};"
            )
            rows["values"].append(f"{key}_def,")
            rows["codes"].append(f"0x{code:04x},")
            rows["sync"].append("(const uint8_t[15]){0},")
            rows["max"].append("(const uint16_t[15]){" + fmt(maximum) + "},")
            block = {"FX2": 1, "FX3": 6, "DLY": 7, "REVB": 8}[cat]
            metadata.append(f"{{{block},{idx},{code},{{" + fmt(maximum) + "}},")
            if key.startswith("SKY_"):
                config.append(f"#define ASTRA_SKY_ID_{key[4:].lower()} {idx}")
            if not key.startswith("SKY_"):
                pool = max(pool, memory)
                cost = 30 if key in ("FLINT_HARM", "FLINT_TUBE", "FLINT_PHOTO") else 60
                cpu.append(f"if(category=={block} && effect_id=={idx})return {cost};")
                dispatch.append(f"X({key},{block},{idx},{code},{memory},{cost})")
        for field, data in rows.items():
            emit(cat + "_" + field + ".inc", data)
    for k in catalog:
        if k not in keys:
            config.append(f"#define MODEL_{k} 65535")
    config += [
        "#define ASTRA_MODELS(X) " + " ".join(dispatch),
        f"#define ASTRA_POOL_BYTES {pool}U",
    ]
    sources = []
    if dispatch:
        sources.append("Shared/strymon.c")
    if any(k.startswith("FLINT_") and catalog[k][0] == "FX3" for k in keys):
        sources.append("Flint/Tremolo/tremolo.c")
    if any(k.startswith("FLINT_") and catalog[k][0] == "REVB" for k in keys):
        sources += [
            "Flint/Reverb/tank.c",
            "Flint/Reverb/controls.c",
            "Flint/Reverb/frame.c",
            "Flint/Routing/chain.c",
        ]
    if any(k.startswith("DECO_") for k in keys):
        sources.append("Deco/deco.c")
    if any(k.startswith("CAP_") for k in keys):
        sources.append("ElCapistan/capistan.c")
    emit("sources.mk", ["ASTRA_FILES := " + " ".join(sources)])
    emit("selection.h", config)
    emit("cpu.inc", cpu)
    emit("meta.inc", metadata)


if __name__ == "__main__":
    profiles = {}
    selected = parse(ROOT / "StrymonEffects.conf", profiles)
    generate(selected, profiles)
