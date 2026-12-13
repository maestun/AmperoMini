# Pitch Shift

**Pitch Shift** is a dual-grain time-domain pitch shifter / expression Whammy effect covering a **±24 semitone** range (`-2 octaves` to `+2 octaves`). It writes mono input audio into a `4096`-sample (`~92.9 ms`) SDRAM ring buffer, reads two `180°`-offset grains with Q24.8 fixed-point fractional delay interpolation and a half-sine crossfade window, applies a `~12 kHz` 1st-order post-filter to tame resampling aliasing, and mixes the wet signal with dry pass-through under a master volume control.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[53]` *(primary)* | `PitchShift` | 3884 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000239A5` | `0x00023AB1` |
| `FX2_DRV[53]` | `PitchShift` | 3884 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x00029DA5` | `0x00029EB1` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Pitch` | Integer index `0..48` (`-24..+24` semitones, `24 = 0 st`) indexing `kPitchTable[49]` where `kPitchTable[k] = 1 - 2^((k - 24) / 12)`. | Sets target read-head drift speed relative to the write pointer (`+0.75` samples/sample at `-24 st` down to `-3.0` samples/sample at `+24 st`). |
| `knob[1]` | `Volume` | `v = knob[1] / 255.0f` (`0.0..1.0`), multiplied by `2.0f`. | Master output gain (`0.0x` to `2.0x`, `1.0x` unity at noon) applied to the wet + dry sum. |
| `knob[2]` | `Position` | `p = knob[2] / 255.0f` (`0.0..1.0`). | Expression pedal sweep blending the pitch shift speed linearly between `0.0` (unshifted, `kPitchTable[24]`) and `kPitchTable[Pitch]`. |
| `knob[3]` | `Dry` | `d = knob[3] / 255.0f` (`0.0..1.0`). | Linear dry signal mix added to the `0.7x`-scaled pitch-shifted signal prior to `Volume`. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬─► SDRAM Ring Buffer (4096 samples) ─► Dual-Grain Read (180° offset, Q24.8 interp)
             │                                                       │
             │                                                       ▼
             │                                           Half-Sine Window Blend (kWindowTable)
             │                                                       │
             │                                                       ▼
             │                                           Scale (1.5 / 32768) ─► 1st-Order 12 kHz LPF
             │                                                                           │
             │                                                                           ▼ (× 0.7)
             └──────────────────────────────────► (× Dry) ─────────────────────────────►(+)─► (× 2*Volume)
                                                                                                   │
                                                                                       ┌───────────┴───────────┐
                                                                                       ▼                       ▼
                                                                                  data[i] (L)             data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Parameter Handling**
   - `knob[0]` is read directly as an integer semitone table index (`0..48`).
   - `Volume`, `Position`, and `Dry` are normalized by `1/255` (`0.003921569f`) and applied directly without slewing.
2. **Stage 1: SDRAM Ring Buffer Write**
   - Each left-channel sample `data[i]` is written to `s_delayBuf[s_writeIdx]` (`4096` floats = `~92.88 ms` at `44.1 kHz`), then `s_writeIdx` increments modulo `4096`.
3. **Stage 2: Dual-Grain Q24.8 Delay & Half-Sine Windowing**
   - Effective delay drift speed (in Q8 sub-samples per sample) is interpolated by `Position`:
     $$\text{speed} = \text{Position} \cdot \left(1 - 2^{\text{semitones}/12}\right) \cdot 256$$
   - Two grains (`g = 0, 1`), initialized `180°` apart at phases `0` and `524288` (`4096 * 256 / 2`), each update:
     - `phase = (int32_t)((float)phase + speed)`, wrapped into `[0, 1048576]` (`0x100000`).
     - Integer delay `phase >> 8` (`0..4096` samples behind `s_writeIdx`) and 8-bit fractional offset `frac = phase & 0xFF` are used to linearly interpolate `s_delayBuf[idx0]` and `s_delayBuf[idx1]`.
     - Window lookup uses `winIdx = phase >> 12` (`0..256`) and 7-bit fractional offset `winFrac = (phase >> 5) & 0x7F` over `kWindowTable[513]` (`32767 * sin(pi * idx / 256)` across `0..256`), computed in fixed-point as `(((128 - winFrac) * w0) >> 7) + ((winFrac * w1) >> 7)`.
   - The summed grain output is scaled by `1.5f / 32768.0f`.
4. **Stage 3: 1st-Order 12 kHz Anti-Aliasing LPF & Wet/Dry Mix**
   - Filters the windowed wet signal with a bilinear 1st-order LPF (`fc ≈ 12 kHz` at `44.1 kHz`):
     $$y[n] = 0.5347844\,x[n] + 0.5347844\,x[n-1] - 0.06956889\,y[n-1]$$
   - Forms the output `out = (lpfOut * 0.7f + in * s_dryCur) * (s_volCur * 2.0f)`.
5. **Mono-to-Stereo Output & Bypass Behavior**
   - Processes only `data[i]` (L) and writes the identical mono output to `data[i]` (L) and `data[i + 1]` (R).
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched without clearing the delay line or filter state. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 116 bytes / 29 words)**:
  - `+0x00..+0x1C`: tap/window constants (`3`, `32768`, `1048576`, `16777216`), scratch read index, `s_writeIdx`, `s_delayLen` (`4096`), `s_lpfA1` (`0.06956889f`)
  - `+0x20..+0x3C`: Pitch, Dry, Volume, Position target & current caches
  - `+0x40..+0x4C`: `s_grainPhase[2]` (`{0, 524288}`), `s_speedBase`, `s_speedCur`
  - `+0x50..+0x64`: 1st-order LPF coefficients (`s_lpfB[2]`) and delay state (`s_lpfX[2]`, `s_lpfY[2]`)
  - `+0x68..+0x70`: `s_unusedTapPhases[3]` (3-tap phase initialization leftover in `init`, unread in `process`)
- **SDRAM Buffers (`FX1_SDRAM` @ `0x80780000`, 16384 bytes)**:
  - `s_delayBuf[4096]`: `4096`-float mono circular delay buffer (`~92.88 ms` at `44.1 kHz`), zeroed in `init`.
- **Key Numeric Constants**:
  - `1/255`: `0.003921569f` (`PLUGIN+0x5BC`)
  - Window normalization: `32768`, grain sum multiplier `1.5f`, wet mix scale `0.7f`, master gain multiplier `2.0f`
  - 1st-order 12 kHz LPF: `b0 = b1 = 0.5347844f`, `a1 = 0.06956889f`
  - Plugin-local LUTs: `kWindowTable[513]` (`PLUGIN+0x5CC`, `0x00023DCC`), `kPitchTable[49]` (`PLUGIN+0xDD0`, `0x000245D0`)
- **Shared `global.c` Tables**: None.

## Source Code

Decompiled C99 implementation: [Pitch_Shift.c](../../../Components/Effects/Decompiled/FX1/Pitch_Shift.c)
