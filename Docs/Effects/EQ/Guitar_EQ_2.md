# Guitar EQ 2

**Guitar EQ 2** is a 5-band 4th-order guitar graphic equalizer sharing the exact same DSP engine and executable code as **Guitar EQ 1**, re-voiced with alternative guitar frequency bands (`100 Hz`, `500 Hz`, `1 kHz`, `3 kHz` UI / `4 kHz` actual center, `6 kHz`) plus a linearly smoothed output Volume stage. Each band cascades two identical Direct Form I biquad sections driven by 63-step precomputed coefficient tables spanning ±12 dB.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `EQ[1]` | `GuitarEQ2` | 8424 B | `0x0003B800` | `0x2001D800` (`EQ_RAM`) | None | `0x0003B9A5` | `0x0003B9E5` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `100Hz` | `idx = (int32_t)((float)knob[0] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Low Shelf (`±12.0 dB` at DC, +6 dB midpoint ≈ `119 Hz`, ≈ `+7.93 dB` at `100 Hz` when maxed). |
| `knob[1]` | `500Hz` | `idx = (int32_t)((float)knob[1] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Peaking Bell centered at `500 Hz` (`±12.0 dB`, half-gain BW `1.00 oct`, `Q ≈ 1.42`). |
| `knob[2]` | `1kHz` | `idx = (int32_t)((float)knob[2] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Peaking Bell centered at `1000 Hz` (`±12.0 dB`, half-gain BW `0.99 oct`, `Q ≈ 1.42`). |
| `knob[3]` | `3kHz` | `idx = (int32_t)((float)knob[3] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Peaking Bell (`±12.0 dB`, half-gain BW `0.94 oct`, `Q ≈ 1.51`). **Note:** Although labeled `3kHz` in the MCU UI, the baked coefficient table actually peaks at `4000 Hz` (`4.0 kHz`). |
| `knob[4]` | `6kHz` | `idx = (int32_t)((float)knob[4] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order High Shelf (`±12.0 dB` at Nyquist, +6 dB midpoint ≈ `6031 Hz`, ≈ `+5.93 dB` at `6 kHz` when maxed). |
| `knob[5]` | `Volume` | `volTarget = knob[5] / 255.0f` (`0.0..1.0`), ramped `±0.005f` per frame;<br>Output gain = `2.0f * volCurrent` (`0.0x..2.0x`, `-∞..+6.02 dB`, unity at `~128`) | Linearly slew-limited master makeup gain applied after the 5-band EQ cascade. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──► [Band 0: 100 Hz Low Shelf]  ──► [Band 1: 500 Hz Peak]   ──► [Band 2: 1 kHz Peak]
                (2× identical biquads)          (2× identical biquads)      (2× identical biquads)
                                                                                     │
                ┌────────────────────────────────────────────────────────────────────┘
                ▼
                [Band 3: 4 kHz Peak ("3kHz")] ──► [Band 4: 6 kHz High Shelf] ──► × (2.0 × volCurrent) ──┬──► data[i]   (L)
                (2× identical biquads)            (2× identical biquads)                                └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Identical DSP Core to Guitar EQ 1**
   - Binary comparison of `00_GuitarEQ1.bin` and `01_GuitarEQ2.bin` confirms the executable code (`0x0000..0x0813`) is byte-for-byte identical; only the plugin name string (`"GuitarEQ2"`) and the 6300-byte `.rodata` coefficient tables differ.
2. **Knob-to-Table Index Mapping & Volume Smoothing**
   - Knobs `knob[0..4]` (`0..255`) are mapped via `(int32_t)((float)knob[b] * 0.2470588f)` to index `0..62` (`-12.0 dB` to `+12.0 dB` in `24/62 ≈ 0.387 dB` steps, flat `0 dB` at `idx = 31`).
   - `knob[5]` sets `s_volTarget = knob[5] / 255.0f`, with `s_volCurrent` linearly slewed by `±0.005f` once per `process` call (even when `frameSize == 0`).
3. **10-Stage Cascaded Direct Form I Biquad Bank**
   - Each band `b ∈ {0..4}` runs two identical 2nd-order Direct Form I biquads in series (`stage = 2*b` and `2*b + 1`), sharing `kBandNum[b][idx]` and `kBandDen[b][idx]`:
     $$y[n] = b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]$$
   - Band filter types and measured characteristics at 44.1 kHz:
     - **Band 0 (`100Hz`)**: 4th-order Low Shelf (`±12.0 dB` at DC, half-gain point at `119 Hz`).
     - **Band 1 (`500Hz`)**: 4th-order Peaking Bell (`500 Hz`, `±12.0 dB`, `1.00 oct` BW, `Q ≈ 1.42`).
     - **Band 2 (`1kHz`)**: 4th-order Peaking Bell (`1000 Hz`, `±12.0 dB`, `0.99 oct` BW, `Q ≈ 1.42`).
     - **Band 3 (`3kHz` label)**: 4th-order Peaking Bell peaking at `4000 Hz` (`±12.0 dB`, `0.94 oct` BW, `Q ≈ 1.51`).
     - **Band 4 (`6kHz`)**: 4th-order High Shelf (`±12.0 dB` at Nyquist, half-gain point at `6031 Hz`).
4. **Mono-to-Stereo Output & Bypass Behavior**
   - Processes `data[i]` (left channel only), multiplies the final stage output by `2.0f * s_volCurrent`, and duplicates it to both `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through untouched without resetting filter states (`s_x`, `s_y`). `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`EQ_RAM` @ `0x2001D800`, 248 bytes)**:
  - `+0x00`: `s_volTarget` (4 B)
  - `+0x04`: `s_volCurrent` (4 B)
  - `+0x08..+0x7F`: `s_x[10][3]` (120 B, zeroed in `init`)
  - `+0x80..+0xF7`: `s_y[10][3]` (120 B, zeroed in `init`)
- **Plugin `.rodata` Coefficient Tables (6300 bytes = 1575 floats)**:
  - Starts at `PLUGIN+0x824` (`0x0003C024`), 5 bands × 1260 bytes each:
    - `num[63][3]` (756 B) at `PLUGIN + 0x824 + band * 1260`
    - `den[63][2]` (504 B) at `PLUGIN + 0x824 + band * 1260 + 756`
- **SDRAM Buffers**: None.
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`PLUGIN+0x814`, `0x3B808081`)
  - `kKnobToIdx = 0.2470588f` (`0x3E7CFCFB`)
  - `kVolRampStep = 0.005f` (`0x3BA3D70A`)
  - Output gain multiplier: `2.0f`
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [Guitar_EQ_2.c](../../../Components/Effects/Decompiled/EQ/Guitar_EQ_2.c)
