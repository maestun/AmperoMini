# Building Ampero Mini Firmware on Linux & macOS

This guide explains how to compile both **MainDSP** and **MainMCU** firmware images and package a flashable USB upgrade `.bin` file on **Linux** and **macOS** using only open-source tools (no Windows, Keil µVision, or Arm Compiler required).

---

## 1. Prerequisites

Only three open-source tools are required:

1. **GNU Arm Embedded Toolchain** (`arm-none-eabi-gcc`, `arm-none-eabi-ar`, `arm-none-eabi-objcopy`, `arm-none-eabi-size`)
2. **GNU Make** (`make`)
3. **Python 3.8+** (`python3`, standard library only — no `pip` packages needed)

### Linux

**Ubuntu / Debian:**
```bash
sudo apt update
sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-arm-none-eabi make python3
```

**Arch Linux:**
```bash
sudo pacman -S arm-none-eabi-gcc arm-none-eabi-binutils arm-none-eabi-newlib make python
```

**Fedora / RHEL:**
```bash
sudo dnf install arm-none-eabi-gcc-cs arm-none-eabi-binutils-cs arm-none-eabi-newlib make python3
```

### macOS

Using [Homebrew](https://brew.sh/):

```bash
# Official Arm GNU Toolchain cask (recommended)
brew install --cask gcc-arm-embedded

# Alternatively, the Homebrew formula:
# brew install arm-none-eabi-gcc
```

macOS ships with GNU Make (via Xcode Command Line Tools: `xcode-select --install`) and Python 3 (or `brew install python`).

### Verify Toolchain Installation

From the repository root:

```bash
make check-tools
```

Expected output prints the `arm-none-eabi-gcc` version string (e.g., `arm-none-eabi-gcc (15:13.2.rel1-2) 13.2.1 20231009`).

---

## 2. Quick Start

### Build both firmware images (`MainDSP` + `MainMCU`)

```bash
# Linux
make -j$(nproc)

# macOS
make -j$(sysctl -n hw.ncpu)
```

This compiles and links both cores and extracts the bootloader load-region binaries into the gitignored `Build/` folders:

- `MainDSP/Project/Build/Objects/MainDSP.bin/VECTOR_ROM_MP_0x00000000` (ITCM image)
- `MainDSP/Project/Build/Objects/MainDSP.bin/VOIDEO_MEMORY_SDRAM_Name_0x800000000` (SDRAM image)
- `MainMCU/Project/Build/Objects/MainMCU.bin/VECTOR_ROM_MP_0x00000000` (ITCM image)
- `MainMCU/Project/Build/Objects/MainMCU.bin/VOIDEO_MEMORY_SDRAM_Name_0x800000000` (SDRAM image)

### Build and package the USB firmware `.bin`

```bash
# Linux
make -j$(nproc) pack

# macOS
make -j$(sysctl -n hw.ncpu) pack
```

This builds both cores and runs `Tools/pack_usb.py`, which:
1. Wraps the `MainMCU` and `MainDSP` ITCM+SDRAM images with their 28-byte application headers and writes `Tools/Bin/MainMCU.bin` and `Tools/Bin/MainDSP.bin`.
2. Combines `MainMCU.bin`, `MainDSP.bin` (with USB-transfer sector alignment padding), `Tools/Bin/SysWavIR.bin`, and `Tools/Bin/SysBank.bin` into a `FRMW` USB upgrade package under `Tools/Output/Ampero_Mini_firmware_V2.2_YYYYMMDD.bin`.

To write the USB package to a custom path or override version/resources:

```bash
make pack PACK_ARGS="--version V2.2 --output /tmp/ampero_custom.bin"
```

---

## 3. Make Targets & Configuration Variables

| Target | Description |
| --- | --- |
| `make` / `make all` | Build both `MainDSP` and `MainMCU` ELF + raw load-region binaries |
| `make dsp` | Build `MainDSP` only |
| `make mcu` | Build `MainMCU` only |
| `make pack` | Build `dsp` + `mcu`, refresh `Tools/Bin/Main{MCU,DSP}.bin`, and create the USB `.bin` in `Tools/Output/` |
| `make test` | Run unit tests in `Tools/tests/` (`test_pack_usb.py`) |
| `make check-tools` | Verify `arm-none-eabi-gcc` and `python3` are available in `PATH` |
| `make clean` | Delete `MainDSP/Project/Build/` and `MainMCU/Project/Build/` |

| Variable | Default | Description |
| --- | --- | --- |
| `CROSS_COMPILE` | `arm-none-eabi-` | Toolchain prefix (e.g., `/opt/arm-gnu-toolchain/bin/arm-none-eabi-`) |
| `OPT` | `-Os` | Optimization flag (`-Os`, `-O2`, `-Og`, etc.) |
| `PYTHON` | `python3` | Python 3 interpreter |
| `PACK_ARGS` | *(empty)* | Extra CLI flags forwarded to `Tools/pack_usb.py` |

Example using a custom toolchain path and `-O2` optimization:

```bash
make -j$(nproc) CROSS_COMPILE=/opt/arm-gnu/bin/arm-none-eabi- OPT=-O2
```

> **Memory note:** `MainMCU` ITCM (`FIRMWARE_ROM`) is 325,888 bytes (`~318.25 KB`). `-Os` uses ~292 KB (89.5%), leaving ~34 KB headroom. Using `-O0` or `-O3` may overflow `FIRMWARE_ROM`.

---

## 4. How the Open-Source Build Pipeline Works

1. **Single source of truth with Keil projects (`Tools/uvprojx_to_mk.py`)**  
   Every build parses `MainDSP/Project/MainDSP.uvprojx` and `MainMCU/Project/MainMCU.uvprojx` to generate `Build/gcc/manifest.mk` containing all active `.c` files, `-I` include paths, `-D` macros, and `.lib` archives. It emits explicit per-file rules so GUI asset filenames containing spaces (e.g. `MP-100 Preset Font124.c`, `delete click.c`) build reliably under GNU Make.

2. **Prebuilt ARMCC5 `.lib` archive compatibility (`Tools/fix_armcc_lib.py` & `armcc_compat.c`)**  
   - `SDK/CMSIS/Lib/ARM/arm_cortexM7lfsp_math.lib` was compiled with Arm Compiler 5 and contains `STB_LOCAL` symbols after `SHT_SYMTAB.sh_info`, which modern GNU `ld` rejects. `Tools/fix_armcc_lib.py` creates normalized `.a` copies inside `Build/gcc/libs/` (leaving committed `.lib` files untouched).
   - `SDK/devices/MIMXRT1052/gcc/armcc_compat.c` supplies the AEABI memory helpers (`__aeabi_memcpy*`, `__aeabi_memmove*`, `__aeabi_memset*`, `__aeabi_memclr*`) and hard-FP math entry points (`__hardfp_ceil`, `__hardfp_floor`, `__hardfp_sqrt`) referenced by `emWin_M4F.lib`, `tunerlib3.lib`, and `arm_cortexM7lfsp_math.lib`.
   - Compiler flags `-mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard -fshort-enums` match the exact ARM EABI v5 attributes of the three `.lib` archives.

3. **Preprocessed GNU LD linker scripts**  
   `MainDSP/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.ld.S` and `MainMCU/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.ld.S` `#include "memory_layout.h"` and are preprocessed with `arm-none-eabi-gcc -E -P -x c` into `Build/gcc/Main{DSP,MCU}.ld`. All fixed ITCM/DTCM/SDRAM addresses remain synchronized with `memory_layout.h`.

4. **GNU startup (`SDK/devices/MIMXRT1052/gcc/startup_MIMXRT1052.S`)**  
   Replaces ARMASM `startup_MIMXRT1052.s`. Initializes `VTOR` and `MSP`, invokes `SystemInit()`, executes the linker-generated copy and zero tables (replicating Keil `__scatterload`), runs `__libc_init_array`, and enters `main()`.

---

## 5. Inspecting Build Outputs

Linker map files and ELF binaries are retained in `Build/gcc/` for analysis:

- `MainDSP/Project/Build/gcc/MainDSP.elf` & `MainDSP.map`
- `MainMCU/Project/Build/gcc/MainMCU.elf` & `MainMCU.map`

Useful inspection commands:

```bash
# Section VMA/LMA layout
arm-none-eabi-readelf -S -l MainMCU/Project/Build/gcc/MainMCU.elf

# Symbol sizes sorted largest-first
arm-none-eabi-nm --size-sort --radix=d MainDSP/Project/Build/gcc/MainDSP.elf | tail -n 30

# Disassemble a specific function
arm-none-eabi-objdump -d --disassemble=Reset_Handler MainMCU/Project/Build/gcc/MainMCU.elf
```

---

## 6. Flashing the Built Firmware

1. Connect the Ampero Mini to a computer via USB.
2. Open the official **Ampero Mini Editor** software (available for Windows and macOS from [Hotone](https://www.hotone.com/) under **Software**).
3. Start the firmware update wizard and select the `.bin` package generated in `Tools/Output/`.

> **Safety note:** The bootloader (`0x00000000`–`0x0007FFFF` in external Flash) is not overwritten by USB application packages, so recovery via the editor remains available if a custom build misbehaves. Still, back up your user presets and IRs before flashing modified firmware.

---

## 7. Troubleshooting

- **`arm-none-eabi-gcc: not found` on macOS after `brew install --cask gcc-arm-embedded`**  
  Add the toolchain `bin` directory to your `PATH` (typically `/Applications/ArmGNUToolchain/<version>/arm-none-eabi/bin`) or pass `CROSS_COMPILE=/path/to/arm-none-eabi-`.
- **`region 'FIRMWARE_ROM' overflowed` when adding new code**  
  Ensure `OPT=-Os` is set, or inspect `MainMCU.map` / `MainDSP.map` to see which functions grew.
- **`Tools/pack_usb.py: another USB packaging run is in progress`**  
  Only one `pack_usb.py` invocation can hold `Tools/Output/.pack_usb.lock` at a time. Wait for any concurrent packaging job to finish.
- **Dirty `Tools/Bin/` after running `make pack`**  
  `Tools/pack_usb.py` intentionally refreshes `Tools/Bin/MainMCU.bin` and `Tools/Bin/MainDSP.bin` so they match the packaged output. Run `git checkout -- Tools/Bin/` if you want to restore the upstream Keil reference binaries.
