# Dr.Blues

**Dr.Blues** is a Boss BD-2 Blues Driver-style dynamic overdrive model featuring two cascaded `4×` oversampled (`176.4 kHz`) saturation stages (an odd-symmetric 3rd-order rational-polynomial soft saturator followed by a `±4.0` hard clipper), coupled `Gain`-dependent pre- and inter-stage shaping biquads, a fixed 3rd-order pre-clipping IIR, a `Tone` biquad, and a fixed post-tone shaping filter.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[36]` *(primary)* | `DrBlues` | 5844 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023A85` | `0x00023D5D` |
| `FX2_DRV[15]` | `DrBlues` | 5844 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A15D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `A25[knob[0]]` (audio-taper LUT, `0.0..1.0`) | Jointly updates both the `Pre-EQ1` biquad and the inter-stage `Post-Clip1` biquad. |
| `knob[1]` | `Tone` | `B25[knob[1]]` (taper LUT, `0.0..1.0`) | Updates the numerator coefficients of the 2nd-order `Tone` biquad after the 2nd clipper. |
| `knob[2]` | `Volume` | `A25[knob[2]]` (audio-taper LUT, `0.0..1.0`), slewed `±0.005f` / block | Linear output level scaling (`out = y5 * 0.6f * s_vol_cur`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 0.7] ─► [Pre-EQ1 BQ (Gain)] ─► [3rd-Order Pre-EQ2] ─► [4× Rational Sat + AA FIR]
                                                                                   │
                                                                                   ▼
data[i] (L), data[i+1] (R) ◄── [× 0.6 · Vol] ◄── [Fixed Post-Tone BQ] ◄── [Tone BQ] ◄── [4× Hard Clip ±4.0 + AA FIR] ◄── [Post-Clip1 BQ (Gain)]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Lazy Coefficient Updates**
   - `Volume` (`A25[knob[2]]`) is slewed once per audio block by `±0.005f`.
   - Inside the per-sample loop, `Pre-EQ1` and `Post-Clip1` are updated lazily whenever `s_gain_cur != s_gain_target`, and the `Tone` biquad is updated whenever `s_tone_cur != s_tone_target`.

2. **Input Attenuation, Gain Pre-EQ1 & Fixed Pre-EQ2 (Stages 1 & 2)**
   - Reads mono left input `data[i]` and scales by `0.7f`.
   - **Pre-EQ1** (unnormalized biquad parameterized linearly by $g = \text{Gain}$):
     $$b_0 = 14.52623 + 154.1058 g, \quad b_1 = a_1 = -0.07497578 - 1.904054 g, \quad b_2 = -14.26609 - 152.2017 g$$
     $$a_0 = g + 1.052925, \quad a_2 = -0.7927873 + 0.9040537 g$$
   - **Pre-EQ2** (fixed 3rd-order Direct Form I IIR):
     $$b = [0.160845,\; -0.4424081,\; 0.4033955,\; -0.1218323], \qquad a = [1.0,\; -2.732819,\; 2.466916,\; -0.7340967]$$

3. **First 4× Oversampled Stage: Rational-Polynomial Saturator (Stage 3)**
   - Linearly upsamples `y2` (`4×`) with step `dx1 = (y2 - s_os1_x_prev) / 3.0f`.
   - Applies an odd-symmetric 3rd-order rational waveshaper to each sub-sample $u$:
     $$f(u) = \operatorname{sgn}(u) \cdot \frac{1.493 |u|^3 + 38.78 |u|^2 + 13.61 |u|}{|u|^3 + 36.04 |u|^2 + 14.69 |u| + 52.01}$$
   - Decimates via `40`-tap `15 kHz` FIR (`coeffAntiAliasing4x15k[40]`) over `s_aa_buf1[40]`.

4. **Inter-Stage Gain Biquad (Stage 4)**
   - **Post-Clip1** (unnormalized biquad parameterized linearly by $g = \text{Gain}$):
     $$b_0 = 7.353357 + 52.27153 g, \quad b_1 = a_1 = -0.257996 - 1.989746 g, \quad b_2 = -7.08606 - 50.28179 g$$
     $$a_0 = g + 0.5855147, \quad a_2 = -0.3182178 + 0.9897457 g$$

5. **Second 4× Oversampled Stage: Hard Clipper & Anti-Aliasing FIR (Stage 5)**
   - Linearly upsamples `y3` (`4×`) with step `dx2 = (y3 - s_os2_x_prev) / 3.0f`.
   - Clamps each sub-sample symmetrically to `[-4.0f, +4.0f]`.
   - Decimates via `coeffAntiAliasing4x15k[40]` over `s_aa_buf2[40]`.

6. **Tone Biquad, Fixed Post-Tone Biquad & Output Stage (Stages 6–8)**
   - **Tone Biquad** ($t = \text{Tone}$, $a_0 = 1.0$):
     $$b = [0.03199012 + 0.5078752 t,\; 0.01467889 - 0.7827083 t,\; -0.01731123 + 0.2748331 t]$$
     $$a = [1.0,\; -1.397934,\; 0.4566494]$$
   - **Fixed Post-Tone Biquad** ($a_0 = 1.0$):
     $$b = [1.002991,\; -1.997573,\; 0.9948746], \qquad a = [1.0,\; -1.997573,\; 0.9978653]$$
   - Scales output by `0.6f * s_vol_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves audio samples untouched (block-level `Volume` slew still executes before the sample loop). `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled stages).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 632 bytes / 158 floats)**:
  - `+0x000..+0x00C`: `4×` oversampler histories (`s_os1_x_cur/prev`, `s_os2_x_cur/prev`).
  - `+0x010..+0x024`: target & active/slewed knob parameters (`Gain`, `Tone`, `Volume`).
  - `+0x028..+0x0A4`: `Pre-EQ1` (biquad) and `Pre-EQ2` (3rd-order IIR) coefficients and delay lines.
  - `+0x0A8..+0x134`: `Post-Clip1`, `Tone`, and `Fixed Post-Tone` biquad coefficients (`3×3`) and delay lines (`3×3`).
  - `+0x138..+0x274`: two `40`-float anti-aliasing FIR delay lines (`s_aa_buf1[40]`, `s_aa_buf2[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Input attenuation: `0.7f`; Volume block slew step: `0.005f`; hard clip threshold: `±4.0f`; output makeup gain: `0.6f`.
- **Shared `global.c` Tables**:
  - `A25[256]` (`0x00024684`): taper LUT for `Gain` and `Volume`.
  - `B25[256]` (`0x00024A84`): taper LUT for `Tone`.
  - `coeffAntiAliasing4x15k[40]` (`0x000245E4`): `40`-tap `15 kHz` `4×` decimation FIR coefficients.

## Source Code

Decompiled C99 implementation: [Dr.Blues.c](../../../Components/Effects/Decompiled/FX1/Dr.Blues.c)
