"""Compare the two Ampero Doubletracker rates with the selected host adapter."""
from array import array
import math
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1] / "Components/Effects/ThirdParty/Strymon"
sources = (root / "Shared/generated/sources.mk").read_text().split(":=", 1)[1].split()
probe = r"""
#include "Shared/strymon.h"
#include <stdio.h>
#include <string.h>

static uint64_t arena[6553600 / 8], state[ASTRA_STATE_BYTES / 8];
typedef void (*Init)(void*, void*, uint32_t, volatile uint16_t*, uint16_t*);

static int run(Init init) {
    uint16_t k[16] = {106,114,128,96,1,54,0,124,111,120,128,0,0,1}, tempo = 450;
    memset(arena, 0xff, sizeof arena);
    init(state, arena, sizeof arena, k, &tempo);
    uint32_t seed = 1;
    for (unsigned i = 0; i < 2048; ++i) {
        float io[128];
        for (unsigned j = 0; j < 128; ++j) {
            seed = seed * 1664525u + 1013904223u;
            io[j] = (int32_t)seed * 0x1p-34f;
        }
        k[0] = k[2] = (i / 256) * 36;
        k[1] = 255 - k[0];
        k[4] = (i / 256) % 2;
        uint8_t on = 1;
        astra_process(state, io, 128, k, NULL, &on, &tempo, NULL);
        if (!astra_ok(state) || fwrite(io, sizeof(float), 128, stdout) != 128) return 1;
    }
    return 0;
}
int main(void) {
    return run(astra_DECO_SUM) || run(astra_DECO_INVERT) ||
           run(astra_DECO_BOUNCE) || run(astra_DECO_FLANGE);
}
"""


def render(folder, fast):
    exe = folder / "test"
    subprocess.run(
        ["cc", "-std=c99", "-O2", "-ffp-contract=off", "-fno-strict-aliasing",
         "-I.", f"-DDECO_TRACKER_96K={fast}", "-o", exe, folder / "probe.c", *sources],
        cwd=root, check=True,
    )
    samples = array("f", subprocess.check_output([exe]))
    if len(samples) != 4 * 2048 * 128:
        raise RuntimeError("Incomplete audio capture")
    return samples


with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    (folder / "probe.c").write_text(probe)
    reference, actual = (render(folder, fast) for fast in (0, 1))

for i, mode in enumerate(("Sum", "Invert", "Bounce", "Flange")):
    for skip, minimum in ((0, 60), (256, 90)):
        span = slice((2048 * i + skip) * 128, 2048 * (i + 1) * 128)
        x, y = reference[span], actual[span]
        energy = sum(a * a for a in x)
        error = sum((a - b) ** 2 for a, b in zip(x, y))
        if not math.isfinite(energy + error) or energy <= 0:
            raise RuntimeError(f"Invalid signal for {mode}")
        ratio = 10 * math.log10(energy / error) if error else math.inf
        print(f"{mode} from block {skip}, signal/error {ratio:.2f} dB")
        if ratio < minimum:
            raise RuntimeError(f"{mode} fell below {minimum} dB")
