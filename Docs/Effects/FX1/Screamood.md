# Screamood

**Screamood** is a modded Tube Screamer overdrive built on the same `4×` oversampled diode-clipping engine as [Green Drive](Green_Drive.md), adding two voicing switches (**Fat** and **Air**): **Fat** re-voices the pre-clipping mid-hump biquad for fuller low-mid saturation, while **Air** engages an upper-mid/treble presence biquad after the active `Tone` control.

Decompiled source: [Screamood.c](../../../Components/Effects/Decompiled/FX1/Screamood.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[23]` *(primary)* | `Screamood` | 6696 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x0002411D` | `0x00024441` |
| `FX2_DRV[2]` | `Screamood` | 6696 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A51D` | `0x0002A841` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `g = pow2_5[knob[0]]` (`0.0 .. 1.0`, shared `global.c` LUT `(i/255)^2.5`) | Updates the pre-clipping mid-hump biquad and modulates clipper ceiling (`0.42 - 0.13g`) and hardness (`2.5 + 0.5g`) |
| `knob[1]` | **Tone** | `t = knob[1] / 255.0f` (`0.0 .. 1.0`) | Quadratic-parameterized active tone biquad after the clean blend |
| `knob[2]` | **Volume** | `v = knob[2] / 255.0f` (`0.0 .. 1.0`), block-slewed (`±0.005f` / block) | Linear output level after the Tone/Air stages (`1.65 * v`) |
| `knob[3]` | **Fat** | `(float)knob[3]` (`0.0` = OFF, `!= 0.0` = ON) | Switches the pre-clipping drive biquad between stock TS-9 voicing (`Fat = 0`) and a fuller low-mid voicing (`Fat != 0`) |
| `knob[4]` | **Air** | `(float)knob[4]` (`0.0` = OFF, `!= 0.0` = ON) | Engages the post-Tone Air presence/treble biquad (`b = [1.1197, -1.0746, 0.3003]`, `a = [1, -1.0746, 0.4199]`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬─► Drive Mid-Boost Biquad (Gain, Fat) ─► 4× Linear Upsample ─► Symmetric Exp Clipper
             │                                                                (C=0.42-0.13g, K=2.5+0.5g)
             │                                                                         │
             │                                                                         ▼
             │                                                           40-Tap 4× Anti-Aliasing FIR
             │                                                             (coeffAntiAliasing4x15k)
             │                                                                         │
             └────────────────────────── × 0.5 ─────────────────────────────────────► (+)
                                                                                       │
                                                                                       ▼
                                                                              Active Tone Biquad
                                                                                       │
                                                                                       ▼
                                                                             [Air Biquad if Air != 0]
                                                                                       │
                                                                               × 1.65 · Volume
                                                                                       │
                                                                                       ▼
                                                                             Post-EQ Biquad 1 ─► Post-EQ Biquad 2
                                                                                       │
                                                                                       ▼
                                                                            13 kHz Butterworth LPF
                                                                                       │
                                                                             ┌─────────┴─────────┐
                                                                             ▼                   ▼
                                                                        data[i] (L)        data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Gain & Fat Pre-Clipping Drive Biquad (`s_drive`)**
   - Recomputed lazily whenever `s_gain_cur != s_gain_target` or `s_fat_cur != s_fat_target`, using `a0 = g + 0.5466223f` and unity DC gain (`0 dB`):
     - **Fat OFF (`fat == 0.0f`)**:
       - `b0 = 5.135709f + 45.99104f * g`, `b1 = a1 = 0.1506277f - 1.90236f * g`, `b2 = -4.898255f - 44.08868f * g`, `a2 = 0.9023599f * g - 0.3091686f`
     - **Fat ON (`fat != 0.0f`)**:
       - `b0 = 5.257604f + 47.18609f * g`, `b1 = a1 = 0.1782487f - 1.95289f * g`, `b2 = -5.037463f - 45.2332f * g`, `a2 = 0.9528902f * g - 0.3264814f`

2. **4× Oversampled Exponential Diode Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples between `s_clip_in_prev` and `s_clip_in_cur` (`step = (y_drive - x0) / 3.0f`).
   - Applies the symmetric exponential saturator with `ceiling = 0.42f - 0.13f * g` and `hardness = 2.5f + 0.5f * g`, blended with `1.2%` linear feedthrough:
     $$f(u) = 0.01200002\,u + 0.988 \cdot \operatorname{sgn}(u)\,C\left(1 - e^{-K|u|}\right)$$
   - Decimates with `coeffAntiAliasing4x15k[40]` over the 40-float buffer `s_aa_buf`.

3. **Clean Blend, Active Tone & Switchable Air Biquad**
   - Sums `0.5f * in_sample` with `y_clip` (`y_blend = y_clip + 0.5f * data[i]`).
   - Applies the quadratic-parameterized Active Tone biquad (identical to [Green Drive](Green_Drive.md)).
   - If `knob[4] != 0` (**Air** ON), applies `s_air`:
     - `b = [1.1197f, -1.0746f, 0.3003f]`, `a = [1.0f, -1.0746f, 0.4199f]` (unity DC gain, high-mid/treble presence lift).

4. **Volume, Post-Voicing EQ & 13 kHz Output LPF**
   - Scales by `1.65f * s_vol_cur` (`s_vol_cur` slews by `±0.005f` once per block).
   - Cascades **Post-EQ 1** (`b = [0.5413983f, 0.2268203f, 0.0463385f]`, `a = [1.0f, 0.8085755f, 0.3888423f]`), **Post-EQ 2** (`b = [3.634734f, 1.874981f, 0.2124392f]`, `a = [1.0f, 0.9645239f, 0.1237716f]`), and a `13 kHz` 2nd-order RBJ Butterworth LPF (`w0 = 1.852186f`, `alpha = sin(w0) / 1.414f`).

5. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` 4× oversampled clipper).
- **DTCM (`FX1_RAM`, base `0x20016C00`, 484 bytes / 121 floats)**:
  - `+0x000..+0x02C`: Clipper interpolation history, Gain/Tone/Volume/Fat/Air targets and cached/slewed values.
  - `+0x030..+0x140`: Coefficients and Direct Form I delay lines for 6 filters (`drive`, `tone`, `air`, `post_eq1`, `post_eq2`, `out_lpf`).
  - `+0x144..+0x1E3`: 40-float 4× decimation FIR delay buffer (`s_aa_buf[40]`).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `pow2_5[256]` (embedded at `0x00024CC0`).
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x000250C4`).
