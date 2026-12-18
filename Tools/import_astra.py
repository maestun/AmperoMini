"""Refresh the standalone engines from a local strymon-re checkout."""

from pathlib import Path
import math, re, shutil, sys

src = Path(sys.argv[1])
dest = Path(__file__).resolve().parents[1] / "Components/Effects/ThirdParty/Strymon"
for folder, files in {
    "flint/tremolo": "tremolo.h tremolo.c math.inc knobs.inc body.inc",
    "flint/reverb": "tank.h tank.c frame.c controls.c seed.inc powers.inc",
    "flint/routing": "chain.c chain.h chain.inc",
    "deco/dsp": "deco.c deco.h controls.inc core.inc doubletracker.inc flange.inc math.h.inc math.inc seed.inc sine.inc tape.inc transfer.inc",
    "capistan/dsp": "capistan.h core.inc math.h.inc math.inc seed.inc sine.inc",
}.items():
    target = {"deco/dsp": "Deco", "capistan/dsp": "ElCapistan"}.get(
        folder, folder.title()
    )
    (dest / target).mkdir(exist_ok=True, parents=True)
    for file in files.split():
        output = dest / target / file
        shutil.copyfile(src / folder / file, output)
        if target.startswith("Flint/"):
            output.write_text(
                output.read_text()
                .replace("../tremolo/", "../Tremolo/")
                .replace("../reverb/", "../Reverb/")
            )
# The lifted Deco block never takes the address of a stack slot. Keep
# these temporaries local so they cannot alias delay or filter writes.
core = dest / "Deco/core.inc"
body = (src / "deco/dsp/core.inc").read_text()
body = body.replace("sp = 0x2001fe00, ", "").replace("sp = sp - (92);", "uint32_t frame[23] = {0};")
body = body.replace("    sp = sp + (92);\n", "")
body = body.replace("M(sp + 8 + 4)", "M(sp + 12)")
body = re.sub(r"M\(sp \+ (\d+)\)", lambda m: f"frame[{int(m[1]) // 4}]", body)
assert not re.search(r"\bsp\b", body)
core.write_text(body)

tape = dest / "Deco/tape.inc"
body = (src / "deco/dsp/tape.inc").read_text()
start = body.index("    for (unsigned i = 0; i < count; i += stride)")
end = body.index("    for (unsigned i = 0; i < taps - 1;", start)
body = body[:start] + """    // Four independent outputs share each coefficient. Keep ascending
    // tap order in every lane, including the reversed polyphase layout.
    for (unsigned i = 0; i < count; i += 4 * stride) {
        for (unsigned j = 0; j < phases; ++j) {
            float a = 0, b = 0, c = 0, d = 0;
            for (unsigned k = 0; k < taps; ++k) {
                float w = F(weights[k * phases + phases - 1 - j]);
                a += w * F(samples[i + k]);
                b += w * F(samples[i + k + stride]);
                c += w * F(samples[i + k + 2 * stride]);
                d += w * F(samples[i + k + 3 * stride]);
            }
            dst[j] = U(a);
            dst[j + phases] = U(b);
            dst[j + 2 * phases] = U(c);
            dst[j + 3 * phases] = U(d);
        }
        dst += phases * 4;
    }
""" + body[end:]
body = body.replace("static inline void\ntape_fir", "static inline __attribute__((always_inline)) void\ntape_fir")
body = body.replace("tape_transfer(Deco* t)", "tape_transfer(Deco* t, unsigned count)").replace("i < 128;", "i < count;").replace("i == 127", "i + 1 == count").replace("tape_transfer(t);", "tape_transfer(t, 128);")
body = body.replace("// 2660..", '#include "tracker_fir.h"\n\n// 2660..')
body = body.replace("tape_oversample(Deco* t) {", """tape_oversample(Deco* t) {
#if DECO_TRACKER_96K
    if (!BYTE(0x2000c315) && BYTE(0x2000c1f8)) {
        tracker_filter(t);
        return;
    }
#endif""")
tape.write_text(body)

header = dest / "ElCapistan/capistan.h"
header.write_text(
    "".join(
        line
        for line in header.read_text().splitlines(True)
        if not any(
            w in line
            for w in (
                "capistan_create",
                "capistan_destroy",
                "capistan_preset",
                "Firmware records",
            )
        )
    )
)
# The target is C99. Replace only C++ conveniences and omit the host allocator.
s = (src / "capistan/dsp/capistan.cpp").read_text()
s = (
    s.replace("#include <initializer_list>", "#include <stdbool.h>")
    .replace("#include <new>", "")
    .replace("constexpr", "const")
    .replace("Capistan::", "")
)
s = s[: s.index("Capistan *capistan_create")] + s[s.index("// 1cc28") :]
s = s[: s.index("int capistan_preset")] + s[s.index("int capistan_wet") :]
s = s.replace(
    "static const decltype(&fncd8) handlers[]",
    "static uint32_t (*const handlers[])(Capistan*,uint32_t,uint32_t,uint32_t,uint32_t,float*)",
).replace("nullptr", "NULL")
s = s.replace(
    "if (auto f = handlers[e - 75])\n    f(",
    "if (handlers[e - 75])\n    handlers[e - 75](",
)
s = s.replace("auto &phase = BYTE", "unsigned char *phaseRef = &BYTE")
s = re.sub(r"\bphase\b", "(*phaseRef)", s)


def loop(m):
    i, values, body = m.groups()
    return (
        "{ static const int list[] = {"
        + values
        + "}; for (unsigned j=0;j<sizeof(list)/sizeof(*list);j++){int "
        + i
        + "=list[j];"
        + body
        + "}}"
    )


s = re.sub(r"for \(int (\w) : \{([^}]+)\}\)\s*([^;]+;)", loop, s)
s += "\ntypedef char cap_size[sizeof(Capistan)<=6553600?1:-1];\n"
# Keep the desktop address space, invalidate external pages on the pedal.
for old, new in [
    (
        "  uint32_t fault, sink, budget, counter;",
        "  uint32_t valid[0x180000 / (64 * 32)];\n  uint32_t fault, sink, budget, counter;",
    ),
    (
        "static inline uint32_t *addr(",
        '#include "tape_pages.h"\nstatic inline uint32_t *addr(',
    ),
    (
        "return t->delay + ((a - 0xd0000000u) >> 2);",
        "return delay_word(t, (a - 0xd0000000u) >> 2);",
    ),
    ("memset(&M(0xd01d4c00), 0, 0x3fffc0);", "discard_tape(t);"),
    ("memset(t, 0, sizeof *t);", "reset_memory(t);"),
]:
    if s.count(old) != 1:
        raise ValueError(f"El Capistan memory layout changed at {old}")
    s = s.replace(old, new)
(dest / "ElCapistan/capistan.c").write_text(s)
# Causal 44.1/96 kHz converter. Each row is DC normalized.
with (dest / "Shared/rate.inc").open("w") as f:
    for name, n, cut in [("up", 320, 0.93), ("down", 147, 0.93 * 147 / 320)]:
        print("static const float " + name + "[][32]={", file=f)
        for p in range(n):
            row = []
            for j in range(32):
                x = j - 15 - p / n
                sinc = math.sin(math.pi * cut * x) / (math.pi * x) if x else cut
                row.append(
                    sinc
                    * (
                        0.42
                        + 0.5 * math.cos(math.pi * x / 16)
                        + 0.08 * math.cos(math.pi * x / 8)
                    )
                )
            print(
                "{" + ",".join(float(v / sum(row)).hex() + "f" for v in row) + "},",
                file=f,
            )
        print("};", file=f)
# On arm-none-eabi, uint32_t can be unsigned long rather than unsigned int.
for file in ("reverb/frame.c", "reverb/tank.c", "routing/chain.c"):
    path = dest / "Flint" / (file[0].upper() + file[1:])
    path.write_text(path.read_text().replace("static unsigned*", "static uint32_t*"))
