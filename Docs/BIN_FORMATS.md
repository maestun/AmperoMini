# `Tools/Bin/*.bin` Binary Formats & Hacking Guide

This document explains what each `.bin` file in `Tools/Bin/` (and the packed USB update `.bin` in `Tools/Output/`) is used for, its exact byte-level internal format, how to safely modify it, and how to use the helper scripts in `Tools/`.

---

## 1. Overview of Binary Files

| File | Typical Size | Target Flash Region (8 MiB W25Q64) | Purpose | Helper Tool(s) |
| :--- | ---: | :--- | :--- | :--- |
| `Tools/Bin/MainMCU.bin` | ~4.6 MB | MainMCU `FLASH_APP` (`0x00080000`, cap 6,016 KiB) | Bootloader-loadable MCU firmware (ITCM code + SDRAM GUI fonts/bitmaps/strings) | `Tools/bin_inspect.py`, `make mcu` |
| `Tools/Bin/MainDSP.bin` | ~2.1 MB | MainDSP `FLASH_APP` (`0x00080000`, cap 5,120 KiB) | Bootloader-loadable DSP firmware (ITCM audio runtime + SDRAM `MP50` 248-effect binary package & drum samples) | `Tools/bin_inspect.py`, `Tools/convert_algor.py`, `make dsp` |
| `Tools/Bin/SysWavIR.bin` | 247,680 B | MainMCU `FLASH_SYS_IR_WAV_DATA` (`0x00680000`, cap 376 KiB) | 60 factory cabinet & acoustic impulse responses (1024-sample Q23 @ 44.1 kHz) | `Tools/ir_tool.py` |
| `Tools/Bin/SysBank.bin` | 491,520 B | MainMCU `FLASH_SYS_BANK_DATA` (`0x00700000`, cap 480 KiB) | 99 factory presets (`P01..P99`, packed `PresetPara_t` + `0xFF` padding) | `Tools/bank_tool.py` |
| `Tools/Output/*.bin` | ~7.6 MB | Uploaded via USB PC Editor | `FRMW` container bundling all 4 `.bin` files above for USB firmware upgrade | `Tools/pack_usb.py`, `Tools/bin_inspect.py` |

All multi-byte integer fields across every file are **little-endian**.

---

## 2. `SysWavIR.bin` — Factory Cabinet Impulse Responses

### Purpose
Holds the **60 factory IR slots** (`SYS_IR_NUM_MIN = 0` .. `SYS_IR_NUM_MAX = 59`, comprising 50 guitar/bass cabs and 10 acoustic/instrument body IRs). When a preset selects a factory CAB IR, `MainMCU` reads the slot via `ReadFlashIRData()` (`Drivers/FlexSPI/FlashDataProcess.c`) and streams the 1,024 samples over `LPSPI1` to `MainDSP`, where `LoadIR_File()` (`Components/Effects/cabinet_ir.c`) computes a 16-partition × 64-sample real FFT for zero-latency partitioned convolution.

### Internal Binary Format
- **Total size**: `247,680` bytes (`60 × 4,128` bytes), **no file header**, **no checksum**.
- **Per-entry `IRWav_t` struct** (`MainMCU/Config/config.h:317`, `4,128` bytes):

| Offset | Size | C Type | Description |
| :---: | :---: | :--- | :--- |
| `0x0000` | 32 B | `char[32]` | NUL-padded ASCII display name (e.g. `"Super Zep 1x6\0..."`, max 31 chars) |
| `0x0020` | 4,096 B | `int32_t[1024]` | 1,024 mono impulse samples @ **44,100 Hz** (~23.22 ms), stored as **signed Q23 fixed-point** (`[-8388608, +8388607]` = sign-extended 24-bit PCM). `MainDSP` scales each sample by `2^-23` (`CABINET_IR_Q23_SCALE`). |

> **Size limit**: `pack_usb.py` enforces `IR_CAPACITY_BEFORE_DISPLAY_FLAGS = 376 KiB` (`385,024` B) because the top 8 KiB of the 384 KiB Flash region holds internal language/display flags.

### How to Hack `SysWavIR.bin` (with `Tools/ir_tool.py`)

Because there are 60 factory slots (vs. only 10 user IR slots), replacing factory IRs you never use gives you **up to 60 custom permanent cabinet IRs**:

```bash
# 1. Inspect all 60 factory IRs and their peak levels
python3 Tools/ir_tool.py info Tools/Bin/SysWavIR.bin

# 2. Extract all 60 factory IRs to standard 24-bit / 44.1 kHz WAV files + manifest.json
python3 Tools/ir_tool.py unpack Tools/Bin/SysWavIR.bin --out /tmp/factory_irs

# 3. Replace a single slot (e.g., slot 0) with any 8/16/24/32-bit PCM or 32-bit float WAV
#    (stereo is mixed to mono; non-44.1 kHz WAVs are automatically resampled)
python3 Tools/ir_tool.py replace Tools/Bin/SysWavIR.bin \
    --slot 0 --wav my_mesa_4x12.wav --name "My Mesa 4x12" --normalize \
    --out /tmp/CustomSysWavIR.bin

# 4. Or edit WAVs/names inside /tmp/factory_irs/manifest.json and repack all 60 at once
python3 Tools/ir_tool.py pack /tmp/factory_irs --out /tmp/CustomSysWavIR.bin

# 5. Bundle into a flashable USB firmware package (without modifying Tools/Bin/SysWavIR.bin)
python3 Tools/pack_usb.py --ir /tmp/CustomSysWavIR.bin
```

---

## 3. `SysBank.bin` — Factory Preset Bank (`P01..P99`)

### Purpose
Flashed directly to `FLASH_SYS_BANK_DATA` (`0x00700000`, 480 KiB). Contains the **99 read-only factory presets** (`P01..P99`, internal bank numbers `99..197`) and also serves as the fallback source whenever a user preset slot (`U01..U99`) has an invalid/erased CRC.

### Internal Binary Format
- **Total size**: `491,520` bytes (480 KiB).
- **Bytes `0x00000..0x0D703` (`55,044` B)**: `99` contiguous packed `PresetPara_t` records (`556` bytes each).
- **Bytes `0x0D704..0x77FFF` (`436,476` B)**: `0xFF` erased Flash padding.

#### `PresetPara_t` Byte Layout (`MainMCU/Config/config.h:475`, 556 bytes, `__PACKED_STRUCT`)

| Offset | Size | Field | Type | Notes |
| :---: | :---: | :--- | :--- | :--- |
| `0x000` | 19 B | `PresetName` | `char[19]` | NUL-terminated ASCII preset name (up to 18 chars) |
| `0x013` | 1 B | `volPosition` | `uint8_t` | EXP Volume pedal position (`0` = Pre, `1` = Post) |
| `0x014` | 2 B | `PatchVol` | `uint16_t` | Patch volume (`0..255`, UI shows `0..99`) |
| `0x016` | 24 B | `AlgorProcessSequence[12]` | `uint16_t[12]` | Signal-chain slot positions for `FX1..TUNER` (first 9 permutable `0..8`) |
| `0x02E` | 24 B | `LoadAlgorNum[12]` | `uint16_t[12]` | **Encoded** effect algorithm IDs (mapped by `AlgorNumberToEncode`/`AlgorEncodeToNumber` in `MainMCU/Audio/algorithm_id_map.c` — *not* raw 0-based indices!) |
| `0x046` | 360 B | `AlgorPresetPara[12][15]` | `uint16_t[12][15]` | 15 parameter values per module (MCU units) |
| `0x1AE` | 12 B | `AlgorOFFON[12]` | `uint8_t[12]` | Module bypass states (`0` = OFF, `1` = ON) |
| `0x1BA` | 4 B | `EXPTarget[2]` | `uint16_t[2]` | EXP 1/2 target mode (`0` = Vol, `1` = Parameter) |
| `0x1BE` | 24 B | `EXPTargetAlgor{Mode,Effect,ParaNum}[2][4]` | `3 × uint8_t[2][4]` | Up to 4 controlled effect parameters per EXP pedal |
| `0x1D6` | 6 B | `EXPTargetVol{Min,Max,Curve}[2]` | `3 × uint8_t[2]` | Volume min/max/curve for EXP 1/2 |
| `0x1DC` | 24 B | `EXPTargetAlgor{Min,Max,Curve}[2][4]` | `3 × uint8_t[2][4]` | Parameter min/max/curve for EXP 1/2 |
| `0x1F4` | 6 B | `CTRL_TAP_Flag`, `CTRL_Fun`, `CTRL_LED` | `3 × uint16_t` | CTRL footswitch mode and LED state |
| `0x1FA` | 24 B | `CTRLFunModel[12]` | `uint16_t[12]` | Modules toggled by CTRL (`0`/`1`) |
| `0x212` | 4 B | `TepTempoTime` | `uint32_t` | Tap tempo period in ms (`60000 / BPM`, `0` = default) |
| `0x216` | 18 B | `QuickAccessKnobTarget{Mode,Effect,ParaNum}[3]` | `3 × uint16_t[3]` | Assignments for the 3 Quick-Access Knobs |
| `0x228` | 2 B | `FileNum` | `uint16_t` | Associated IR file index |
| `0x22A` | 2 B | `crc` | `uint16_t` | **16-bit additive byte sum**: `sum(raw[0:554]) & 0xFFFF` |

> **Watch out for `LoadAlgorNum[12]`**: On Flash (`SysBank.bin` and User Bank), `LoadAlgorNum` holds **encoded algorithm IDs** (e.g., `113` in AMP for `P01`) that `ReadParaSet()` decodes via `AlgorEncodeToNumber()`. Look up valid encoded IDs in `MainMCU/Audio/algorithm_id_map.c`.

### How to Hack `SysBank.bin` (with `Tools/bank_tool.py`)

```bash
# 1. List all 99 factory presets and verify all 99 CRCs
python3 Tools/bank_tool.py info Tools/Bin/SysBank.bin

# 2. Unpack all 99 presets to editable JSON
python3 Tools/bank_tool.py unpack Tools/Bin/SysBank.bin --out /tmp/factory_presets.json

# 3. Edit /tmp/factory_presets.json (rename, tweak volumes/params/order, reorder presets...)

# 4. Repack to 480 KiB SysBank.bin with automatically recalculated CRCs
python3 Tools/bank_tool.py pack /tmp/factory_presets.json --out /tmp/CustomSysBank.bin

# 5. Bundle into a flashable USB firmware package
python3 Tools/pack_usb.py --bank /tmp/CustomSysBank.bin
```

---

## 4. `MainMCU.bin` & `MainDSP.bin` — Bootloader Application Images

### Purpose
Generated by `Tools/pack_usb.py` (`build_application()`) from the two linker outputs (`VECTOR_ROM_MP_0x00000000` and `VOIDEO_MEMORY_SDRAM_Name_0x800000000`) of each `MIMXRT1052` core. Flashed to `0x00080000` on each core's dedicated external QSPI Flash. At boot, the stock bootloader at `0x00000000` reads the 28-byte header, validates the 3 magic words, copies the ITCM image to `0x00000000` and the SDRAM image to `0x80000000`, and jumps to `Reset_Handler`.

### Internal Binary Format

| Offset | Size | Field | Description |
| :---: | :---: | :--- | :--- |
| `0x00` | 4 B | `rom_flash_addr` | `0x0008001C` (`0x00080000 + 28`) |
| `0x04` | 4 B | `rom_size` | Byte length of ITCM `VECTOR_ROM` payload |
| `0x08` | 4 B | `sdram_flash_addr` | `rom_flash_addr + rom_size` |
| `0x0C` | 4 B | `sdram_size` | Byte length of SDRAM `VOIDEO_MEMORY_SDRAM` payload |
| `0x10` | 12 B | `magic[3]` | `0x55555555`, `0xAAAAAAAA`, `0xA5A5A5A5` |
| `0x1C` | `rom_size` | ITCM ROM | Cortex-M7 vector table (`Initial_SP`, `Reset_Handler`, ...) + executable `.text` + `.data` LMA |
| `0x1C + rom_size` | `sdram_size` | SDRAM Data | Read-only assets loaded to `0x80000000`: GUI fonts/bitmaps/tuner tables (`MainMCU`), or `ADSP_Algor` + drum PCM samples (`MainDSP`) |

### Embedded `MP50` Effect Algorithm Package inside `MainDSP.bin`
At offset `0x00000000` of `MainDSP.bin`'s SDRAM payload sits `_acADSP_Algor` (~1.97 MB, compiled from `Components/Effects/ADSP_Algor.c`), which contains all **248 precompiled ARM Thumb-2 effect plugins**:
- `0x0000` (4 B): 32-bit additive byte checksum `sum(pkg[4:]) & 0xFFFFFFFF`.
- `0x0004..0x07E7` (2,020 B): 9 group tables in order `NR(2), FX1(60), FX2_DRV(60), AMP(60), IR_CAB(1), EQ(7), FX3_MOD(30), DLY(17), REVB(11)` — each starts with `uint32_t count` followed by `count × {uint32_t offset, uint32_t size}`.
- `0x07E8` (4 B): Format tag `0x3035504D` (`"MP50"`).
- `0x07EC..end`: Raw Thumb-2 plugin blobs. Each blob starts with a 20-byte header containing its Thumb-2 `init` and `process` function entry addresses (linked to fixed per-category ITCM bases `0x23800..0x49000`).

### How to Inspect & Hack `MainMCU.bin` / `MainDSP.bin`
- **Recommended way (from source)**: Edit C source files and rebuild cleanly with `make -j$(nproc) pack` (see [Docs/BUILD.md](BUILD.md)).
- **Binary inspection / extraction** (useful for analyzing official Hotone firmware drops or extracting `ADSP_Algor.bin` for `Tools/convert_algor.py` / disassembly in Ghidra or `arm-none-eabi-objdump`):

```bash
# Inspect header, vector table, and embedded MP50 plugin package
python3 Tools/bin_inspect.py inspect Tools/Bin/MainMCU.bin
python3 Tools/bin_inspect.py inspect Tools/Bin/MainDSP.bin

# Split MainDSP.bin into ITCM ROM, SDRAM, and extracted ADSP_Algor.bin
python3 Tools/bin_inspect.py split-app Tools/Bin/MainDSP.bin --out /tmp/dsp_split --extract-algor
```

---

## 5. `Tools/Output/*.bin` — `FRMW` USB Firmware Update Package

### Purpose
The single `.bin` file uploaded through the Hotone PC Editor's firmware updater.

### Internal Binary Format
1. **48-byte `FRMW` Header** (`struct.Struct("<4sIHBBHH16s16s")`):
   - `0x00`: Magic `"FRMW"` (4 B)
   - `0x04`: `payload_len` (`uint32_t`, byte length after the 48-byte header)
   - `0x08`: `release_type` (`uint16_t`: `3` = Release `V`, `1` = Beta `B`)
   - `0x0A`: `minor` (`uint8_t`), `0x0B`: `major` (`uint8_t`)
   - `0x0C`: `reserved` (`uint16_t`, `0`)
   - `0x0E`: `checksum` (`uint16_t`, `sum(payload) & 0xFF`)
   - `0x10`: `product` (`char[16]`, `"Ampero Mini\0..."`)
   - `0x20`: `extra` (`16 B`, `[0x01, patch, 0, ...]`)
2. **32-byte Segment Table** (`8 × uint32_t` pairs of `(offset_from_payload_start, size)`):
   - Entry 0: `MainMCU.bin`
   - Entry 1: `MainDSP.bin` *(padded with `0xFF` by `dsp_usb_segment()` in `Tools/pack_usb.py` so the bootloader's 90-byte frame / 4,096-byte sector transfer math terminates cleanly!)*
   - Entry 2: `SysWavIR.bin`
   - Entry 3: `SysBank.bin`
3. **Concatenated Segment Data** immediately following the 32-byte segment table.

### Unpacking Any Official or Custom USB Firmware `.bin`

```bash
# Inspect header, version, checksum, and segment offsets
python3 Tools/bin_inspect.py inspect Tools/Output/Ampero_Mini_firmware_V2.2_20261207.bin

# Unpack into MainMCU.bin, MainDSP.bin (USB padding stripped), SysWavIR.bin, SysBank.bin
python3 Tools/bin_inspect.py unpack-usb Official_Ampero_Mini_Firmware.bin --out /tmp/unpacked_fw
```

---

## 6. Drum Machine Samples & Rhythm Patterns (`Components/Drum/drum_data.c`)

### Storage & Binary Format
The drum machine is compiled into `MainMCU.bin`'s SDRAM from `Components/Drum/drum_data.c` (synthesized on `MainMCU` and streamed over SPI audio to `MainDSP`):
- **`_actone`** (603,700 B): `uint32_t count (13)` + `uint32_t offset[13]` + `uint32_t duration_ms[13]` + raw **16-bit signed mono PCM @ 44.1 kHz** for all 13 drum kit pieces (`0=kick2, 1=kick, 2=rimshot, 3=clap, 4=snare2, 5=snare, 6=hh_closed, 7=hh_pedal, 8=hh_open, 9=ride, 10=shaker, 11=tom, 12=perc_high`).
- **`_acstyle`** (20,824 B): `uint32_t count (100)` + `uint32_t offset[100]` + 100 rhythm event streams of `uint16_t` words at **120 PPQN**:
  - `0x0000..0x7FFF`: delta wait in ticks (`60` = 8th note, `30` = 16th note, `480` = 1 bar of 4/4)
  - `0x8000..0xEFFF`: hit — bits `[14:8]` = tone index (`0..12`), bits `[6:0]` = velocity (`1..127`)
  - `0xFFFF`: end of pattern (loops while playing; max `STYLE_BUFFLEN = 400` events per pattern)

### How to Edit Samples & Patterns (`Tools/drum_tool.py`)

```bash
# 1. Inspect all 13 kit samples and (optionally) all 100 rhythm patterns
python3 Tools/drum_tool.py info --all-styles

# 2. Unpack all 13 WAV samples + 100 editable JSON patterns
python3 Tools/drum_tool.py unpack --out /tmp/drum_kit

# 3. Edit any pattern in the interactive terminal step-sequencer
python3 Tools/drum_tool.py edit /tmp/drum_kit/patterns/00_8Beat_1.json

# 4. Preview any built-in or edited pattern as a playable WAV on your computer
python3 Tools/drum_tool.py render --style 0 --bpm 120 --loops 2 --out /tmp/preview.wav
python3 Tools/drum_tool.py render --pattern-json /tmp/drum_kit/patterns/00_8Beat_1.json --bpm 120 --out /tmp/preview.wav

# 5. Or edit patterns in your favorite DAW via Standard MIDI Files (.mid, Ch 10 GM Drums)
python3 Tools/drum_tool.py export-midi --style 0 --bpm 120 --out /tmp/8beat.mid
python3 Tools/drum_tool.py import-midi --style 0 --midi /tmp/custom_groove.mid \
    --out Components/Drum/drum_data.c --update-header Components/Drum/drum.h

# 6. Replace a single drum sample with any PCM/float WAV (auto-resamples to 44.1 kHz)
python3 Tools/drum_tool.py replace-sample --tone 1 --wav my_808_kick.wav --normalize \
    --out Components/Drum/drum_data.c --update-header Components/Drum/drum.h

# 7. Or repack an entire edited folder back into Components/Drum/drum_data.c + drum.h
python3 Tools/drum_tool.py pack /tmp/drum_kit \
    --out Components/Drum/drum_data.c --update-header Components/Drum/drum.h

# 8. Rebuild and pack the USB firmware image
make -j$(nproc) pack
```

---

## 7. Safety Guidelines

1. **Always repack with `Tools/pack_usb.py`**: Never hand-splice `MainDSP.bin` into a `FRMW` file without running `pack_usb.py`, because `dsp_usb_segment()` applies mandatory `0xFF` alignment padding required by the stock bootloader's 90-byte USB updater protocol.
2. **Never overwrite the original `Tools/Bin/SysWavIR.bin` or `Tools/Bin/SysBank.bin` during experiments**: Write hacked files to a temporary path and pass `--ir <file>` / `--bank <file>` to `Tools/pack_usb.py`.
3. **Bootloader safety**: USB firmware updates never touch the bootloaders at `0x00000000`–`0x0001FFFF`. Even if a hacked preset bank or IR image misbehaves, you can always re-enter firmware update mode and flash a known-good package.
