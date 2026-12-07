# NAM A2 Lite Support for Hotone Ampero Mini

This firmware adds native real-time **Neural Amp Modeler (NAM) WaveNet A1 / A2 / A2 Lite** inference on the Ampero Mini's `MainDSP` (NXP `MIMXRT1052` Cortex-M7 @ 600 MHz, FPv5-SP hardware FPU), exposed as **8 dedicated user effect slots** (`NAM A2 1`..`NAM A2 8`) inside the `AMP` block, plus a companion Python converter & USB-C MIDI SysEx uploader (`Tools/nam_tool.py`).

---

## 1. Signal-Chain & UI Integration

Because `PresetPara_t` (556 bytes) and the 2×5 touchscreen grid have a fixed 9-block layout (`FX1..REVB`), NAM A2 Lite is integrated as **8 new native effect models at the end of the `AMP` module**:

| AMP Index | Default Name | Type | Flash Slot | MIDI Select (`CC 102 = 2`, `CC 103 = idx`) |
| --- | --- | --- | --- | --- |
| `0..54` | Factory Amps | Built-in CDCM amps | `MainDSP` ROM | `0..54` |
| `55..59` | `Sound Clone 1..5` | Legacy Sound Clone | `0x00660000` | `55..59` |
| **`60..67`** | **`NAM A2 1..8`** *(or uploaded capture name)* | **Native NAM A2 Lite** | **`0x00620000` (`8 × 32 KiB`)** | **`60..67`** |

This preserves **100% preset compatibility** with all 99 factory presets in `SysBank.bin`, all 99 user presets, and the existing 2×5 edit grid, while giving NAM A2 Lite exclusive ownership of `MainDSP`'s dedicated `AMP_SDRAM_Memory` (256 KiB) and `AMP_Memory` (6 KiB DTCM).

> **Note:** Unlike legacy Sound Clones (`55..59`), NAM A2 Lite slots (`60..67`) use their own Flash partition and DSP engine, so they can be used freely even when `FX1` or `FX2` uses a Sound Clone.

### Parameters (6 Knobs)

| Param # | MIDI CC (`CC 102 = 2`) | Name | Range | Default | Behavior |
| --- | --- | --- | --- | --- | --- |
| 0 | `CC 105` | **Gain** | `0..100` | `50` | Pre-NAM input trim: `-12 dB` to `+12 dB` (`50` = unity) |
| 1 | `CC 106` | **VOL** | `0..100` | `67` | Post-NAM output level: `-24 dB` to `+12 dB` (`67` = unity) |
| 2 | `CC 107` | **Bass** | `0..100` | `50` | Post-NAM low-shelf @ 120 Hz (`-12 dB` to `+12 dB`) |
| 3 | `CC 108` | **Middle** | `0..100` | `50` | Post-NAM peaking EQ @ 750 Hz, Q = 0.8 (`-12 dB` to `+12 dB`) |
| 4 | `CC 109` | **Treble** | `0..100` | `50` | Post-NAM high-shelf @ 3.2 kHz (`-12 dB` to `+12 dB`) |
| 5 | `CC 110` | **Gate** | `0..100` | `0` | Pre-NAM envelope noise gate (`0` = OFF; `1..100` = `-80..-25 dB` threshold) |

If an empty NAM A2 slot is selected, `MainDSP` outputs a safe clean passthrough (with Gain / VOL / 3-band EQ / Gate still active).

---

## 2. Supported `.nam` Model Architectures & Real-Time Budget

The native C engine (`Components/Effects/nam_a2_engine.c`) supports standard **NAM v0.5 WaveNet** and **NAM v0.6 / A2 / A2 Lite WaveNet** captures:

- **Layer arrays**: up to `4`
- **Layers per array**: up to `12`
- **Channels (`C`)**: up to `16`
- **Bottleneck (`B`)**: up to `16` (`B <= C`, NAM A2 bottleneck projection)
- **Kernel size (`K`)**: `1..5`
- **Dilations**: `1..512` (causal ring-buffer pool: `32,768` floats = `128 KiB` in `AMP_SDRAM_Memory`)
- **Grouped convolutions**: `groups_input >= 1` (`C % G == 0`, `conv_out % G == 0`)
- **Gated activations**: `gated = true / false` (secondary sigmoid gate)
- **Activations**: `Tanh`, `HardTanh`, `FastTanh`, `ReLU`, `LeakyReLU` (with custom slope), `SiLU`, `Sigmoid`, `HardSwish`, `GELU`, `Identity`
- **Projections**: `rechannel`, `input_mixin`, optional `layer1x1`, optional `head1x1`, `head_rechannel` (with optional `head_bias`), `head_scale`
- **Weights**: up to `16,000` weights (`32,000 B` in `fp16` + `264 B` header <= `32 KiB` Flash slot; `fp32` also supported for smaller models <= ~8,100 weights)
- **48 kHz Capture Support (Automatic Cubic SRC)**: Most community `.nam` captures are trained at `48 kHz`, while Ampero Mini runs at `44.1 kHz`. `Tools/nam_tool.py` automatically sets `NAM_A2_FLAG_RESAMPLE_48K` for `48 kHz` models, activating a lightweight exact-rational (`147/160`) 4-point Catmull-Rom cubic-Hermite resampler on `MainDSP` (~45 µs latency, ~1–2% DSP overhead, zero phase drift). Pass `--no-resample` to disable it if desired.
- **Cortex-M7 Real-Time Optimizations**: `nam_a2_engine.c` compiles at `-O3`, splits causal ring-buffer reads into non-wrapping linear spans with 4×-unrolled `VFMA.F32`-friendly MAC loops, caches Gain/VOL/EQ/Gate coefficients so `powf()` is only called when a knob moves, and uses `__DMB()` memory barriers for ISR-safe live slot hot-reloading.

### Recommended Capture Sizes for 44.1 kHz Real-Time DSP

`MainDSP` runs at 600 MHz (`~13,605` cycles/sample at 44.1 kHz) and shares CPU with `FX1`, `FX2`, `NR`, `CAB` (IR), `EQ`, `FX3`, `DLY`, and `REVB`:

| Profile | Typical Config | Weights | Est. MainDSP Load | Recommendation |
| --- | --- | --- | --- | --- |
| **NAM Nano / Feather** | `C=4..8`, 2 arrays (8–10 layers) | ~1,200–3,500 | ~10–25% | Runs comfortably alongside full 9-block chain + IR |
| **NAM A2 Lite** | `C=8..12, B=4..8`, 2 arrays | ~2,500–6,500 | ~20–45% | **Sweet spot** for tone quality & full-chain headroom |
| **NAM Lite (v0.5)** | `C=12..16`, `B=12..16` | ~7,000–14,000 | ~50–80% | Fits Flash & RAM; disable heavy DLY/REVB if needed |
| **NAM Standard (Full)** | `C=16`, 2 arrays × 10 layers (`~20k+` weights) | > 16,000 | > 100% | Exceeds 32 KiB slot & real-time CPU budget |

Run `python3 Tools/nam_tool.py inspect <file.nam>` to check exact weight count, SDRAM ring usage, and estimated Cortex-M7 load before uploading.

---

## 3. Binary Format (`.nama2`) & Flash Layout

### QSPI Flash Partition (`MainMCU`)

256 KiB was carved from the unused upper tail of `FLASH_APP` (actual `MainMCU` firmware is ~4.6 MiB vs. `5,760 KiB` remaining capacity):

- **Start**: `0x00620000` (`FLASH_USER_NAM_A2_DATA`)
- **Size**: `256 KiB` = `8` slots × `32 KiB` (`NAM_A2_SLOT_BYTES = 32768`)
- **Layout per slot**: 8 contiguous 4 KiB sectors storing a single `.nama2` blob (header + `fp16`/`fp32` weights + IEEE CRC-32)

### `.nama2` Header (`264` bytes, little-endian — `Components/Effects/nam_a2_format.h`)

- `0x00`: `magic` (`'NMA2'` = `0x32414D4E`), `format_ver` (`1`), `flags` (`bit 0 = fp16 weights`, `bit 1 = 44.1↔48 kHz cubic SRC`)
- `0x08`: `name[32]` (NUL-terminated ASCII display name shown on Ampero Mini screen)
- `0x28`: `sample_rate`, `input_gain`, `output_gain`, `head_scale`
- `0x38`: `num_arrays` (`1..4`), `reserved[3]`, `num_weights`, `payload_bytes`, `crc32` (IEEE 802.3 CRC-32 over entire blob with `crc32 = 0`)
- `0x48`: `arrays[4]` (`4 × 48 B` `NamA2LayerArrayDesc_t` descriptors)
- `0x108`: weight payload (`num_weights × 2 B` for `fp16` or `num_weights × 4 B` for `fp32`)

---

## 4. `Tools/nam_tool.py` Usage

`Tools/nam_tool.py` uses pure Python 3 stdlib for conversion, inspection, and offline WAV rendering. For USB-C MIDI upload/list/delete, install `mido` + `python-rtmidi` (`pip install mido python-rtmidi`), or use ALSA `amidi` (`alsa-utils`) on Linux.

```bash
# 1. Convert a .nam capture to compact .nama2 (fp16 weights by default; auto-enables 48 kHz SRC if SR=48000)
python3 Tools/nam_tool.py convert my_jcm800_a2_lite.nam -o jcm800.nama2 --name "JCM800 A2" --normalize-loudness

# Optional calibration / resampling flags (supported on both `convert` and `upload`):
#   --input-gain-db <dB>    Pre-model input trim
#   --output-gain-db <dB>   Post-model output trim
#   --normalize-loudness    Auto-trim output to -18 LUFS using .nam metadata.loudness
#   --no-resample           Disable 44.1<->48 kHz cubic resampler for 48 kHz captures

# 2. Inspect any .nam or .nama2 file and estimate MainDSP Cortex-M7 CPU load
python3 Tools/nam_tool.py inspect jcm800.nama2

# 3. Offline preview render (16-bit PCM WAV)
python3 Tools/nam_tool.py render jcm800.nama2 --in dry_guitar.wav --out wet_amp.wav

# 4. Upload directly over USB-C MIDI to NAM A2 slot 0..7 (AMP model index 60..67)
python3 Tools/nam_tool.py upload my_jcm800_a2_lite.nam --slot 0 --name "JCM800 A2"

# 5. List occupied/empty slots on the connected Ampero Mini
python3 Tools/nam_tool.py list

# 6. Erase a slot
python3 Tools/nam_tool.py delete --slot 0
```

> Tip: If your MIDI port is not auto-detected, pass `--port "Ampero"` (for `mido`) or `--port hw:2,0,0` (for Linux `amidi`).

---

## 5. USB-C MIDI SysEx Protocol

All commands use the standard Hotone Ampero Mini SysEx envelope:
```
F0 21 25 7F 4D 50 2D 32 <CMD> <ADDR3> <ADDR2> <ADDR1> <ADDR0> <PAYLOAD...> F7
```
All data bytes inside `F0..F7` are strictly 7-bit (`0x00..0x7F`); binary payload bytes are nibble-packed (`high_nibble, low_nibble`).

| Operation | `CMD` | Address | Request Payload | Reply (`CMD=0x12`, same addr) |
| --- | --- | --- | --- | --- |
| **Query Slot** | `0x11` | `0x00021800` | `[slot]` | `[slot, present(0/1), name[32]]` |
| **Upload Begin** | `0x12` | `0x00021800` | `[slot, len_nib7..len_nib0]` | `[slot, ok(0/1)]` |
| **Upload Chunk** | `0x12` | `0x00021801` | `[slot, idx_nib3..0, len_hi, len_lo, data_nibs...]` (max 24 raw bytes) | `[slot, idx>>7, idx&0x7F, ok(0/1)]` |
| **Upload Commit** | `0x12` | `0x00021802` | `[slot]` | `[slot, ok(0/1)]` (verifies header + CRC-32, flashes slot, hot-reloads DSP if active) |
| **Delete Slot** | `0x12` | `0x00021803` | `[slot]` | `[slot, ok(0/1)]` |

When a NAM A2 slot is selected on the device (or hot-reloaded after commit), `MainMCU` streams the `.nama2` blob from QSPI Flash to `MainDSP` over `LPSPI1` using `ADDR_LOAD_NAM_A2_DATA` (`0x30010050`), where `MainDSP` verifies the CRC-32, unpacks `fp16` weights to `fp32` in `AMP_SDRAM_Memory`, and starts real-time inference immediately.
