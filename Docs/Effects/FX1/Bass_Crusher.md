# Bass Crusher

**Bass Crusher** is a high-headroom bass overdrive/distortion model featuring a dual-path parallel architecture, two cascaded `4×` oversampled (`176.4 kHz`) nonlinear stages (hard clipping to `±4.0` followed by an odd-symmetric 3rd-order rational-polynomial saturator), a `Blend` control mixing the clean Pre-EQ1 path with the saturated wet path, and a 4th-order coupled `Bass`/`Treble` tone stack.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[32]` *(primary)* | `BassCrusher` | 7016 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023A85` | `0x00023D6D` |
| `FX2_DRV[11]` | `BassCrusher` | 7016 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A16D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `A25[knob[0]]` (audio-taper LUT, `0.0..1.0`) | Updates both parallel Pre-EQ biquads (`Pre-EQ1` clean path and `Pre-EQ2` drive path). |
| `knob[1]` | `Blend` | `B25[knob[1]]` (linear/reverse-audio LUT, `0.0..1.0`), slewed `±0.005f` / block | Parallel dry/wet mix between the clean `Pre-EQ1` output (`1 - Blend`) and the distorted wet path (`Blend`). |
| `knob[2]` | `Volume` | `A25[knob[2]]` (audio-taper LUT, `0.0..1.0`), slewed `±0.005f` / block | Output level scaling after the tone stack (`out = y_tone * 1.5f * s_vol_cur`). |
| `knob[3]` | `Bass` | `B25[knob[3]]` (`0.0..1.0`) | Updates the coupled 4th-order `Bass`/`Treble` tone stack (`sub_000245DC`). |
| `knob[4]` | `Treble` | `B25[knob[4]]` (`0.0..1.0`), slewed `±0.0005f` / sample | Updates the coupled 4th-order `Bass`/`Treble` tone stack (`sub_000245DC`). |

## DSP Signal Flow & Algorithm

```text
               ┌──► [Pre-EQ1 Biquad (Gain)] ───────────────────────────────────────────────────────────┐
               │                                                                                       │ × (1 - Blend)
data[i] (L) ───┤                                                                                       ├──► (+) ──► [4th-Order Tone Stack] ──► × 1.5 · Vol ──┬──► data[i]   (L)
               │                                                                                       │ × Blend                                          └──► data[i+1] (R)
               └──► [Pre-EQ2 Biquad (Gain)] ──► [4× Hard Clip ±4.0 + AA FIR] ──► [Post-Clip1 Biquad] ──┤
                                                                                       │               ▲
                                                [3rd-Order Post-AA2 IIR] ◄── [4× Rational Sat + AA FIR]┘
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Lazy Coefficient Updates**
   - `Volume` (`A25[knob[2]]`) and `Blend` (`B25[knob[1]]`) are slewed once per audio block by `±0.005f`.
   - Inside the per-sample loop, `Treble` (`B25[knob[4]]`) is slewed by `±0.0005f` per sample.
   - `Pre-EQ1` and `Pre-EQ2` coefficients are recomputed whenever `s_gain_cur != s_gain_target`.
   - The 4th-order tone stack (`bass_crusher_update_tone_stack`) is recomputed whenever `s_bass_cur != s_bass_target || s_treble_cur != s_treble_target`.

2. **Parallel Gain-Dependent Pre-EQ Biquads (Stages 1 & 2)**
   - Both filters read `data[i]` directly (`x_in`) using unnormalized Direct Form I biquads parameterized by $g = \text{Gain}$:
   - **Pre-EQ1** (clean branch, quadratic in $g$):
     $$b_0 = 17.67056 g^2 - 13.13541 g - 8.70982, \quad b_1 = a_1 = -1.999667 g^2 + 2.001179 g + 0.374141, \quad b_2 = -15.67089 g^2 + 11.13725 g + 8.332086$$
     $$a_0 = g^2 + 3.535147 g - 5.575755, \quad a_2 = 0.9996666 g^2 - 5.533302 g + 5.198021$$
   - **Pre-EQ2** (drive branch, linear in $g$):
     $$b_0 = 0.3476386 + 23.88749 g, \quad b_1 = a_1 = -0.01737911 - 1.998489 g, \quad b_2 = -0.3298443 - 21.889 g$$
     $$a_0 = g + 0.1462287, \quad a_2 = -0.1284344 + 0.9984894 g$$

3. **First 4× Oversampled Stage: Hard Clipper & Anti-Aliasing FIR (Stage 3)**
   - Linearly upsamples `y2` to `176.4 kHz` (`4×`) with step `dx1 = (y2 - s_os1_x_prev) / 3.0f`.
   - Clamps each sub-sample symmetrically to `[-4.0f, +4.0f]`.
   - Decimates via `40`-tap `15 kHz` FIR (`coeffAntiAliasing4x15k[40]`) over `s_aa_buf2[40]`.

4. **Post-Clip1 Shaping Biquad (Stage 4)**
   - Fixed 2nd-order filter ($a_0 = 1.0$):
     $$b = [14.36459,\; -1.370058,\; -12.93392], \qquad a = [1.0,\; -1.370058,\; 0.4306684]$$

5. **Second 4× Oversampled Stage: Rational-Polynomial Saturator (Stage 5)**
   - Linearly upsamples `y3` (`4×`) with step `dx2 = (y3 - s_os2_x_prev) / 3.0f`.
   - Applies an odd-symmetric 3rd-order rational waveshaper to each sub-sample $u$:
     $$f(u) = \operatorname{sgn}(u) \cdot \frac{2.314 |u|^3 - 3.254 |u|^2 + 4.637 |u|}{|u|^3 - 0.2719 |u|^2 - 1.218 |u| + 4.167}$$
   - Decimates via `coeffAntiAliasing4x15k[40]` over `s_aa_buf1[40]`.

6. **Fixed 3rd-Order Post-AA2 IIR & Parallel Blend (Stages 6 & 7)**
   - 3rd-order filter ($a_0 = 1.0$) on the wet path:
     $$b = [0.1293731,\; -0.1234092,\; -0.1289666,\; 0.1238157], \qquad a = [1.0,\; -0.8859221,\; -0.9987336,\; 0.8871885]$$
   - Mixes clean and wet paths:
     $$\text{mixed} = y_1 (1 - \text{Blend}) + y_{\text{wet}} \cdot \text{Blend}$$

7. **4th-Order Coupled Tone Stack & Output Stage (Stages 8 & 9)**
   - Evaluates an unnormalized 4th-order Direct Form I IIR whose 10 coefficients ($b_0..b_4, a_0..a_4$) are bivariate biquadratic polynomials in $t = \text{Treble}$ and $b = \text{Bass}$ (`sub_000245DC`).
   - Scales the tone-stack output by `1.5f * s_vol_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves audio samples untouched (block-level `Volume`/`Blend` slew still executes before the sample loop). `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled stages).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 664 bytes / 166 floats)**:
  - `+0x000..+0x00C`: `4×` oversampler histories (`s_os2_x_cur/prev`, `s_os1_x_cur/prev`).
  - `+0x010..+0x034`: target & active/slewed knob parameters (`Gain`, `Blend`, `Volume`, `Bass`, `Treble`).
  - `+0x038..+0x0C4`: 3×3 coefficient and delay-line arrays for `Pre-EQ1`, `Pre-EQ2`, and `Post-Clip1`.
  - `+0x0C8..+0x104`: fixed 3rd-order `Post-AA2` IIR coefficients and delay lines.
  - `+0x108..+0x154`: 4th-order `Bass`/`Treble` tone stack coefficients (`b[5]`, `a[5]`) and delay lines (`x[5]`, `y[5]`).
  - `+0x158..+0x294`: two `40`-float anti-aliasing FIR delay lines (`s_aa_buf1[40]`, `s_aa_buf2[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Block slew step: `0.005f` (`Volume`, `Blend`); sample slew step: `0.0005f` (`Treble`)
  - Hard clip threshold: `±4.0f`
  - Output makeup gain: `1.5f`
- **Shared `global.c` Tables**:
  - `A25[256]` (`0x00024B04`): taper LUT for `Gain` and `Volume`.
  - `B25[256]` (`0x00024F04`): taper LUT for `Blend`, `Bass`, and `Treble`.
  - `coeffAntiAliasing4x15k[40]` (`0x00024A64`): `40`-tap `15 kHz` `4×` decimation FIR coefficients.

## Source Code

Decompiled C99 implementation: [Bass_Crusher.c](../../../Components/Effects/Decompiled/FX1/Bass_Crusher.c)
