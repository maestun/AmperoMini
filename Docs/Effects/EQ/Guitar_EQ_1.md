# Guitar EQ 1

**Guitar EQ 1** is a 5-band 4th-order guitar graphic equalizer modeled after a classic 5-band guitar EQ pedal (`125 Hz`, `400 Hz`, `800 Hz`, `1.6 kHz`, `4 kHz`) plus a smoothed output Volume control. Each band provides ±12 dB of boost/cut across 63 discrete precomputed steps by cascading two identical Direct Form I 2nd-order biquad sections in series (10 biquads total), giving steep 4th-order shelving on the outer bands (`125 Hz` low shelf, `4 kHz` high shelf) and 1-octave peaking bells on the three midrange bands.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `EQ[0]` | `GuitarEQ1` | 8424 B | `0x0003B800` | `0x2001D800` (`EQ_RAM`) | None | `0x0003B9A5` | `0x0003B9E5` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `125Hz` | `idx = (int32_t)((float)knob[0] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Low Shelf (`±12.0 dB` at DC, +6 dB midpoint ≈ `149 Hz`, ≈ `+7.93 dB` at `125 Hz` when maxed). |
| `knob[1]` | `400Hz` | `idx = (int32_t)((float)knob[1] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Peaking Bell centered at `400 Hz` (`±12.0 dB`, half-gain BW `1.00 oct`, `Q ≈ 1.42`). |
| `knob[2]` | `800Hz` | `idx = (int32_t)((float)knob[2] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Peaking Bell centered at `800 Hz` (`±12.0 dB`, half-gain BW `1.00 oct`, `Q ≈ 1.42`). |
| `knob[3]` | `1.6kHz` | `idx = (int32_t)((float)knob[3] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order Peaking Bell centered at `1600 Hz` (`±12.0 dB`, half-gain BW `0.99 oct`, `Q ≈ 1.43`). |
| `knob[4]` | `4kHz` | `idx = (int32_t)((float)knob[4] * 0.2470588f)` (`0..62`, flat at `31`) | 4th-order High Shelf (`±12.0 dB` at Nyquist, +6 dB midpoint ≈ `3392 Hz`, ≈ `+7.93 dB` at `4 kHz` when maxed). |
| `knob[5]` | `Volume` | `volTarget = knob[5] / 255.0f` (`0.0..1.0`), ramped `±0.005f` per frame;<br>Output gain = `2.0f * volCurrent` (`0.0x..2.0x`, `-∞..+6.02 dB`, unity at `~128`) | Linearly slew-limited master makeup gain applied after the 5-band EQ cascade. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──► [Band 0: 125 Hz Low Shelf]  ──► [Band 1: 400 Hz Peak]   ──► [Band 2: 800 Hz Peak]
                (2× identical biquads)          (2× identical biquads)      (2× identical biquads)
                                                                                     │
                ┌────────────────────────────────────────────────────────────────────┘
                ▼
                [Band 3: 1.6 kHz Peak]      ──► [Band 4: 4 kHz High Shelf] ──► × (2.0 × volCurrent) ──┬──► data[i]   (L)
                (2× identical biquads)          (2× identical biquads)                                └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Knob-to-Table Index Mapping**
   - Each of the 5 EQ knobs (`knob[0..4]`, `0..255`) is multiplied by `0.2470588f` (`0x3E7CFCFB`, chosen just below `63/255` so `255 * 0.2470588f = 62.999992f`) and truncated to `int32_t`, yielding a safe lookup index `0..62`.
   - The 63 table rows span `-12.0 dB` (`idx = 0`) to `+12.0 dB` (`idx = 62`) in uniform `24 / 62 ≈ 0.387 dB` increments, with exact `0.0 dB` unity bypass at `idx = 31` (`num == {1, a1, a2}`, `den == {a1, a2}` pole-zero cancellation).
2. **Per-Frame Volume Slew Limiter**
   - Once per `process` call (before checking `frameSize == 0`), `s_volTarget = knob[5] / 255.0f` is computed and `s_volCurrent` steps linearly toward `s_volTarget` by at most `±0.005f` per audio frame, preventing zipper noise on output level changes.
3. **10-Stage Cascaded Direct Form I Biquad Bank**
   - Each band `b ∈ {0..4}` runs two identical 2nd-order Direct Form I biquad sections back-to-back (`stage = 2*b` and `2*b + 1`), sharing the same looked-up `(b0, b1, b2)` and `(a1, a2)` coefficients from `.rodata` (yielding $H_{\text{band}}(z) = H_{\text{biquad}}(z)^2$, ±6 dB per biquad = ±12 dB total):
     $$y[n] = b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]$$
   - Band filter types and measured characteristics at 44.1 kHz:
     - **Band 0 (`125Hz`)**: 4th-order Low Shelf (`±12.0 dB` at DC, half-gain point at `149 Hz`).
     - **Band 1 (`400Hz`)**: 4th-order Peaking Bell (`400 Hz`, `±12.0 dB`, `1.00 oct` BW, `Q ≈ 1.42`).
     - **Band 2 (`800Hz`)**: 4th-order Peaking Bell (`800 Hz`, `±12.0 dB`, `1.00 oct` BW, `Q ≈ 1.42`).
     - **Band 3 (`1.6kHz`)**: 4th-order Peaking Bell (`1600 Hz`, `±12.0 dB`, `0.99 oct` BW, `Q ≈ 1.43`).
     - **Band 4 (`4kHz`)**: 4th-order High Shelf (`±12.0 dB` at Nyquist, half-gain point at `3392 Hz`).
4. **Mono-to-Stereo Output & Bypass Behavior**
   - Reads only the left input channel `data[i]`, scales the 10th biquad output by `2.0f * s_volCurrent`, and writes the identical mono result to both `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Skips audio processing and passes `data[i]`/`data[i + 1]` through unmodified without clearing the biquad delay lines (`s_x`, `s_y`). `bypassType` is ignored.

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

Decompiled C99 implementation: [Guitar_EQ_1.c](../../../Components/Effects/Decompiled/EQ/Guitar_EQ_1.c)
