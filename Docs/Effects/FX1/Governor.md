# Governor

**Governor** is a Marshall Guv'nor-style distortion pedal model with a full 3-band interactive passive tone stack. It drives the mono input through two `Gain`-dependent 2nd-order pre-emphasis/HPF biquads into a `4×` oversampled (`176.4 kHz`) 3-region odd-symmetric piecewise nonlinear waveshaper decimated with a `40`-tap `15 kHz` anti-aliasing FIR (`coeffAntiAliasing4x15k`). Post-clipping shaping uses a 3rd-order bilinear-discretized `Bass` / `Middle` / `Treble` tone-stack IIR followed by a 1st-order post-EQ low-pass filter and an `A25`-tapered `Volume` control.

Decompiled source: [Governor.c](../../../Components/Effects/Decompiled/FX1/Governor.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[30]` *(primary)* | `Governor` | 6796 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023A85` | `0x00023CB1` |
| `FX2_DRV[9]` | `Governor` | 6796 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A0B1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `A25[knob[0]]` (`0.0 .. 1.0` audio-taper LUT), slewed `±0.0001f` / sample | Updates both pre-clip 2nd-order IIR filters (`s_bq1` mid/treble boost and `s_bq2` pre-clip HPF) |
| `knob[1]` | **Volume** | `A25[knob[1]]` (`0.0 .. 1.0` audio-taper LUT), slewed `±0.0001f` / sample | Linear output level scaling (`out = y_post * s_vol_cur`) |
| `knob[2]` | **Bass** | `pow2[knob[2]]` (`0.0 .. 1.0`, `x^2` LUT), slewed `±0.0001f` / sample | Low-band coefficient input to the 3rd-order tone-stack IIR |
| `knob[3]` | **Middle** | `(float)knob[3] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | Mid-band coefficient input to the 3rd-order tone-stack IIR |
| `knob[4]` | **Treble** | `(float)knob[4] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | High-band coefficient input to the 3rd-order tone-stack IIR |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Gain Biquad 1] ─► [Gain Biquad 2] ─► [4× Linear Upsample]
                                                             │
                                                             ▼
                                                  [3-Region Piecewise Clipper]
                                                             │
                                                             ▼
                                                  [40-Tap 15kHz AA FIR Decim]
                                                   (coeffAntiAliasing4x15k)
                                                             │
                                                             ▼
data[i] (L), data[i+1] (R) ◄── [× Volume (A25)] ◄── [1st-Order LPF] ◄── [3rd-Order B/M/T Tone Stack]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing**
   - All five parameters (`s_gain_cur`, `s_vol_cur`, `s_bass_cur`, `s_mid_cur`, `s_treble_cur`) are ramped every sample toward their targets by `±0.0001f` (`10000` samples = `~226.8 ms` for a full `0.0 -> 1.0` sweep at `44.1 kHz`).
   - `update_gain_biquads` runs lazily whenever `s_gain_cur != s_gain_target`.
   - `update_tone_stack` (`sub_00024444`) runs lazily whenever any of `s_bass_cur`, `s_mid_cur`, or `s_treble_cur` differs from its target.

2. **Gain-Dependent Pre-Clip Biquads (Stages 1 & 2)**
   - **Biquad 1** (unnormalized DF1, parameterized by `g = s_gain_cur`):
     - $b_0 = 0.9448224 + 41.84166\,g$, $\quad b_1 = 0.09261148 - 1.90198\,g$, $\quad b_2 = -39.93969\,g - 0.8522109$
     - $a_0 = g + 0.9448224$, $\quad a_1 = 0.09261148 - 1.90198\,g$, $\quad a_2 = 0.90198\,g - 0.8522109$
   - **Biquad 2** (unnormalized DF1 phase-inverting HPF/band-shaping filter):
     - $b = [0.4790514,\; 0.0,\; -0.4790514]$
     - $a_0 = g - 1.101649$, $\quad a_1 = 2.04478 - 1.859102\,g$, $\quad a_2 = 0.8591025\,g - 0.943596$

3. **4× Oversampled 3-Region Piecewise Waveshaper & Anti-Aliasing FIR (Stage 3)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `s_os_x_cur` (`dx = (cur - prev) / 3.0f`).
   - Applies an odd-symmetric 3-region piecewise rational/quadratic diode-clipping curve `clip_governor` ($a = |u|$, $\operatorname{sgn}(u) \in \{\pm 1\}$):
     - **Region 1 ($|u| < 0.5$)**: $t = \frac{a}{1 + 2a}$, $\;|f(u)| = 2.184\,a - 0.75263\,a^2 - 1.2455\,t - 2.301\,t^2$
     - **Region 2 ($0.5 \le |u| < 6.0$)**: $x_1 = 0.0625\,a$, $\;x_2 = \frac{1 + a}{10\,a}$, $\;|f(u)| = 0.60633 + 0.37569\,x_1 - 0.3562\,x_1^2 + 0.91023\,x_2 - 4.9234\,x_2^2$
     - **Region 3 ($|u| \ge 6.0$)**: $x_1 = \frac{a}{100}$, $\;x_2 = \frac{a}{a + 20}$, $\;|f(u)| = 0.68293 + 0.051805\,x_1 - 0.0034161\,x_1^2 + 0.23037\,x_2 - 0.054325\,x_2^2$
   - Shifts `s_aa_buf[40]` by 4 samples (`memmove`), inserts `sub[0..3]` at `s_aa_buf[3..0]`, and decimates via dot product against `coeffAntiAliasing4x15k[40]`.

4. **3rd-Order Bass / Middle / Treble Tone Stack IIR (Stage 4)**
   - Unnormalized Direct Form I 3rd-order IIR (`sub_00024444`) representing a bilinear-transformed passive Marshall tone-stack network:
     - $a_0..a_3$ are bilinear polynomials in $(B, M, T, BM, BT, MT, BT^2, MT^2, M^2T, M^2, T^2, M^2T^2, BMT, BMT^2)$.
     - $b_0..b_3$ are bilinear polynomials in $(B, M, T, BM, BT, MT, M^2)$.
   - Evaluated explicitly with division by $a_0$.

5. **Post-Tone-Stack 1st-Order LPF & Output Stage (Stages 5 & 6)**
   - **Post-EQ LPF**: 1-sample-delayed 1st-order LPF:
     $$b = [0.0,\; 0.8894], \quad a = [1.0,\; -0.1106]$$
   - **Output Stage**: Multiplies `y_post` by `s_vol_cur` (`A25[knob[1]]`) and writes dual-mono to `data[i]` and `data[i + 1]`.

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and outputs identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Parameter smoothers continue to advance every sample, while `data[i]` and `data[i + 1]` are left untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled waveshaper).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 492 bytes `0x000..0x1EB`)**:
  - `+0x000`: `s_post_a1` (`-0.1106f`).
  - `+0x004..+0x008`: 4× oversampler history (`s_os_x_cur`, `s_os_x_prev`).
  - `+0x00C..+0x030`: Smoothed parameter pairs (`s_gain`, `s_vol`, `s_bass`, `s_mid`, `s_treble`).
  - `+0x034..+0x0A8`: Post-EQ LPF (`s_post`) and pre-clip biquads (`s_bq1`, `s_bq2`).
  - `+0x0AC..+0x108`: Unused zero-initialized DTCM gap (92 bytes).
  - `+0x10C..+0x148`: 3rd-order tone-stack IIR coefficients and delay line (`s_tone`).
  - `+0x14C..+0x1EB`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - Parameter slew rate: `0.0001f` per sample
  - Waveshaper breakpoints: `0.5f` and `6.0f`
- **Shared `global.c` Tables**:
  - `A25[256]` (embedded at `0x00024E20`): Audio taper lookup table for `Gain` and `Volume`.
  - `pow2[256]` (embedded at `0x00024970`): Quadratic taper lookup table (`x^2`) for `Bass`.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024D74`): 40-tap `15 kHz` 4× decimation FIR coefficients.
