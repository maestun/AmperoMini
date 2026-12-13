# Custom Trem

Multi-waveform mono-to-dual-mono tremolo featuring four selectable LFO shapes (Sine, Trapezoidal Triangle, MA-smoothed Square, MA-smoothed unipolar Sawtooth/Triangle), Bias symmetry clipping, free-running or tap-tempo synced rate, output volume, and a post-tremolo 2nd-order Color tilt EQ.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `FX3_MOD[16]` | `CustomTrem` | 5344 B | `0x00040400` | `0x2001E000` | `0x80800000` | `0x00040D01` | `0x00040E75` |
| `FX1[50]` | `CustomTrem` | 5344 B | `0x00023800` | `0x20016C00` | `0x80780000` | `0x00024101` | `0x00024275` |
| `FX2_DRV[50]` | `CustomTrem` | 5344 B | `0x00029C00` | `0x20019000` | `0x803E0000` | `0x0002A501` | `0x0002A675` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Depth | `knob[0] * d255` (`0.0..1.0`, smoothed) | Tremolo amplitude modulation depth (`0` = dry unity, `1` = full `0..1` modulation) |
| `knob[1]` | Rate | Unsynced (`Sync != 1`): `2.2676e-06 + pow1_5[knob[1]] * 0.0002244924` cycles/sample (`0.1..10.0 Hz`, smoothed); Synced (`Sync == 1`): subdivision `0..10` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25` × `tapTempo * 44.1`) | Tremolo LFO frequency |
| `knob[2]` | Volume | `knob[2] * d255` (`0.0..1.0`, smoothed) | Pre-EQ output level (followed by `+6 dB` (`* 2.0`) stage gain) |
| `knob[3]` | Color | `knob[3] * d255` (`0.0..1.0`, updates biquad on change) | 2nd-order tilt EQ (`0.0` = dark/warm, `0.5` = flat `-1` all-pass, `1.0` = bright) |
| `knob[4]` | Shape | Integer `0..3` (`0`=Sine, `1`=Triangle, `2`=Square, `3`=Sawtooth) | LFO waveform selector |
| `knob[5]` | Bias | `0.25f + (1.0f - knob[5] * d255) * 0.75f` (`1.0..0.25`) | LFO clip threshold before normalization (lower values square-off peaks and flatten duty cycle) |
| `knob[6]` | Sync | `0` = free-running rate, `1` = tap-tempo sync | Enables tap-tempo beat synchronization |

## DSP Signal Flow & Algorithm

```
inL ──┬──> * (1 - depth) ──────────────────────────┐
      │                                            ▼
      └──> [ * unipolar_lfo ] ──> * depth ──────> (+) ──> * volume ──┬──> [Color Biquad L] ──> * 2.0 ──> outL
              ▲                                                      └──> [Color Biquad R] ──> * 2.0 ──> outR
              │
     [LFO (Shape 0..3)] ──> [MA50 (Shape 2,3)] ──> [Clip ±Bias & /Bias] ──> [(x + 1) * 0.5]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing**:
   `s_rate`, `s_depth`, and `s_volume` smooth per active sample toward their targets with step factor `0.00022676f` (`1 / 4410`). `s_shape` and `s_bias` update immediately; `s_color` updates the Color biquad coefficients whenever `s_color != s_color_target`.
2. **Multi-Shape LFO Generator**:
   - **Shape 0 (Sine)**: `sinf(2 * pi * s_rate * s_lfo_counter)` in `[-1, +1]`.
   - **Shape 1 (Triangle)**: `(2 / pi) * asinf(sinf(2 * pi * s_rate * s_lfo_counter))`, clipped to `[-0.5, +0.5]` and multiplied by `2.0f` (trapezoidal wave in `[-1, +1]`).
   - **Shape 2 (Square)**: `sgn(sinf(2 * pi * s_rate * s_lfo_counter))` (`+1` or `-1`), smoothed by a 50-sample moving average (`~1.13 ms` transition).
   - **Shape 3 (Sawtooth / Half-Period Triangle)**: `(2 / pi) * asinf(sinf(pi * s_rate * s_lfo_counter))` over `[0, 1 / s_rate)` (`0 -> +1 -> 0`), smoothed by the 50-sample moving average.
   - `s_lfo_counter` increments by `1.0f` per sample and resets to `0.0f` at `>= 1.0f / s_rate`.
3. **Bias Saturation & Amplitude Modulation**:
   - Clips `lfo` to `[-s_bias, +s_bias]`, normalizes by `1.0f / s_bias` back to `[-1, +1]`, and maps to unipolar `[0, 1]` via `(lfo_norm + 1.0f) * 0.5f`.
   - Modulates `inL = data[2*i]`: `mod_sig = ((1.0f - depth) * inL + depth * unipolar * inL) * volume`.
4. **Color Tilt Biquad & Dual-Mono Output**:
   - Feeds `mod_sig` into two parallel Direct Form I biquad filters (one state bank per output channel) with coefficients parameterized linearly in `color` (`0..1`):
     - `num = { color + 1.558255, -2.072145*color - 2.669473, 1.064001*color + 1.132718 }`
     - `den = { color - 2.558255, 4.741618 - 2.072145*color, 1.064001*color - 2.196719 }`
     - At `color = 0.5`, `num = -den`, yielding flat unity magnitude (`H(z) = -1`).
   - Scales both channel outputs by `2.0f` (`+6 dB`).
5. **Bypass**:
   - When `*moduleSwitch == 0`, leaves `data[2*i]` and `data[2*i+1]` untouched in-place.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`FX3_MOD_RAM`, base `0x2001E000`, 348 B)**:
  - `+0x00..+0x48`: LFO counter, moving-average state, smoothed/target parameters (`19` words = `76 B`)
  - `+0x4C..+0x113`: 50-sample moving-average ring buffer (`200 B`)
  - `+0x114..+0x12B`: Color biquad `num[3]` and `den[3]` (`24 B`)
  - `+0x12C..+0x15B`: Stereo biquad delay states `l_x[3], l_y[3], r_x[3], r_y[3]` (`48 B`)
- **SDRAM Buffers**: None used.
- **Shared Lookup Tables (`global.c`)**:
  - `pow1_5[256]` (`0x00041444`)
  - `d255` (`1 / 255 = 0.003921569f`)

## Source

Decompiled C99 implementation: [Custom_Trem.c](../../../Components/Effects/Decompiled/FX3_MOD/Custom_Trem.c)
