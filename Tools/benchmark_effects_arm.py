"""Count instructions in the linked Thumb DSP callbacks with Unicorn 2.1.4.

Run on a trusted local MainDSP.elf. Requires a C compiler and arm-none-eabi
binutils. This exercises the actual linked CMSIS routines in isolation.
Instruction counts exclude the rest of the chain and all memory wait states.
The stack number is an estimate based on a sentinel, not a hard bound.
"""

import sys, subprocess, struct, ctypes as c, tempfile, math, hashlib
from pathlib import Path
import unicorn as u
from unicorn.arm_const import (
    UC_CPU_ARM_MAX,
    UC_ARM_REG_FPEXC,
    UC_ARM_REG_SP,
    UC_ARM_REG_LR,
    UC_ARM_REG_R0,
    UC_ARM_REG_PC,
)
from unicorn.unicorn_py3.unicorn import uclib

if len(sys.argv) < 2:
    raise SystemExit(
        "usage: benchmark_effects_arm.py MainDSP.elf [symbol substring ...]"
    )
elf = sys.argv[1]


def cmd(*args):
    return subprocess.check_output(args, text=True)


syms = {
    l[2]: int(l[0], 16)
    for l in (x.split() for x in cmd("arm-none-eabi-nm", elf).splitlines())
    if len(l) == 3 and l[1] in "tT"
}
# The per-instruction counter must stay native. Python callbacks distort
# host timings and make a sweep of 28 models prohibitively slow.
tmp = tempfile.TemporaryDirectory()
root = Path(tmp.name)
(root / "count.c").write_text(
    "#include <stdint.h>\nvoid count(void *uc,uint64_t addr,uint32_t size,uint64_t *n){(*n)++;}"
)
cmd(
    "cc", "-O3", "-fPIC", "-shared", str(root / "count.c"), "-o", str(root / "count.so")
)
lib = c.CDLL(str(root / "count.so"))
cpu = u.Uc(u.UC_ARCH_ARM, u.UC_MODE_THUMB)
cpu.ctl_set_cpu_model(UC_CPU_ARM_MAX)
cpu.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
for a, n in [(0, 0x80000), (0x20000000, 0x300000), (0x80000000, 0x2000000)]:
    cpu.mem_map(a, n)
for line in cmd("arm-none-eabi-size", "-A", elf).splitlines():
    if not line.startswith(
        (".text ", ".data ", ".sdram_rodata ", ".ocram_data ", ".ARM.exidx ")
    ):
        continue
    name, size, base = line.split()
    cmd("arm-none-eabi-objcopy", "-O", "binary", "-j", name, elf, str(root / "sec"))
    cpu.mem_write(int(base), (root / "sec").read_bytes())
N = c.c_uint64()
hook = c.c_size_t()
err = uclib.uc_hook_add(
    cpu._uch,
    c.byref(hook),
    u.UC_HOOK_CODE,
    c.cast(lib.count, c.c_void_p),
    c.byref(N),
    c.c_uint64(1),
    c.c_uint64(0),
)
if err:
    raise RuntimeError(f"Unicorn hook failed ({err})")
sp = 0x20080000
end = 0x70000
state = 0x20040000
buf = state + 8192
k = buf + 1024
tempo = k + 128
enabled = tempo + 4
ram = 0x81000000
cpu.mem_write(tempo, struct.pack("<IB", 500, 1))


def call(name, *args):
    cpu.reg_write(UC_ARM_REG_SP, sp)
    cpu.reg_write(UC_ARM_REG_LR, end | 1)
    for i, a in enumerate(args[:4]):
        cpu.reg_write(UC_ARM_REG_R0 + i, a)
    cpu.mem_write(sp, struct.pack("<" + "I" * (len(args) - 4), *args[4:]))
    N.value = 0
    try:
        cpu.emu_start(syms[name] | 1, end, timeout=5000000)
    except u.UcError as e:
        raise Exception(name, hex(cpu.reg_read(UC_ARM_REG_PC)), e)
    assert cpu.reg_read(UC_ARM_REG_PC) == end
    return N.value


print("symbol init min mean peak cold_inclusive_peak stack_estimate audio_sha256")
for name in sorted(syms):
    knobs = [106, 114, 128, 96, 1, 54, 0, 124, 111, 120, 128, 0, 0, 1]
    if name.startswith("sky_") and name.endswith("_init"):
        proc = "sky_banks_process"
        knobs = dict(
            sky_bloom_init=[120, 0, 98, 8, 6, 1],
            sky_chorale_init=[120, 0, 98, 0, 1, 64, 1],
            sky_shimmer_init=[120, 0, 98, 25, 0, 9, 0, 1],
            sky_swell_init=[120, 0, 98, 1],
        ).get(name, [120, 0, 1, 100, 24])
        if name == "sky_cloud_init":
            proc = "sky_cloud_process"
            knobs = [120, 0, 98, 128, 219, 173, 122, 1]
    elif name.startswith("astra_") and name[6:].isupper():
        proc = "astra_process"
    elif name == "poly_whammy_init":
        proc = "poly_whammy_process"
        knobs = [255, 36, 24, 128, 255, 162, 128]
    else:
        continue
    if sys.argv[2:] and not any(x in name for x in sys.argv[2:]):
        continue
    cpu.mem_write(k, struct.pack("<16H", *(knobs + [0] * (16 - len(knobs)))))
    init = call(name, state, ram, 6553600, k, tempo)
    cpu.mem_write(sp - 8192, b"\xcd" * 8192)
    values = []
    digest = hashlib.sha256()
    for i in range(12):
        cpu.mem_write(
            buf,
            struct.pack(
                "<128f", *(0.12 * math.sin(0.043 * (128 * i + j)) for j in range(128))
            ),
        )
        values.append(call(proc, state, buf, 128, k, 0, enabled, tempo, 0))
        audio = bytes(cpu.mem_read(buf, 512))
        assert all(map(math.isfinite, struct.unpack("<128f", audio))), name
        digest.update(audio)
    stack = len(cpu.mem_read(sp - 8192, 8192).lstrip(b"\xcd"))
    # The allocator pointer is the first field for these three adapters.
    # Host-only *_ok helpers get garbage-collected by the firmware linker.
    if proc != "sky_cloud_process":
        assert int.from_bytes(cpu.mem_read(state, 4), "little") == ram, name
    if proc == "astra_process":
        assert not any(cpu.mem_read(state + 36, 4)), name  # State.fault
    print(
        name,
        init,
        min(values[4:]),
        int(sum(values[4:]) / 8),
        max(values[4:]),
        max(values),
        stack,
        digest.hexdigest(),
        flush=True,
    )
