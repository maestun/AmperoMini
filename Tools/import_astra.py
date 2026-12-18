"""Refresh the standalone engines from a local strymon-re checkout."""

from pathlib import Path
import math, re, shutil, sys

src = Path(sys.argv[1])
dest = Path(__file__).resolve().parents[1] / "Components/Effects/Custom/Astra"
for folder, files in {
    "flint/tremolo": "tremolo.h tremolo.c math.inc knobs.inc body.inc",
    "flint/reverb": "tank.h tank.c frame.c controls.c seed.inc powers.inc",
    "flint/routing": "chain.c chain.h chain.inc",
    "deco/dsp": "deco.c deco.h controls.inc core.inc doubletracker.inc flange.inc math.h.inc math.inc seed.inc sine.inc tape.inc transfer.inc",
    "capistan/dsp": "capistan.h core.inc math.h.inc math.inc seed.inc sine.inc",
}.items():
    (dest / folder).mkdir(exist_ok=True, parents=True)
    for file in files.split():
        shutil.copyfile(src / folder / file, dest / folder / file)
header = dest / "capistan/dsp/capistan.h"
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
(dest / "capistan/dsp/capistan.c").write_text(s)
# Causal 44.1/96 kHz converter. Each row is DC normalized.
with (dest / "rate.inc").open("w") as f:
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
    path = dest / "flint" / file
    path.write_text(path.read_text().replace("static unsigned*", "static uint32_t*"))
