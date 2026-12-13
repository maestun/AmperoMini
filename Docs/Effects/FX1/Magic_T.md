# Magic T

**Magic T** is a Paul Cochrane Timmy-style transparent overdrive model featuring a `3`-way clipping `Mode` selector (symmetric soft, symmetric low-headroom, and asymmetric diode clipping), interactive `Gain`/`Bass` pre-EQ shaping via a 3rd-order bivariate polynomial IIR, a `4×` oversampled (`176.4 kHz`) exponential diode clipper with `15 kHz` anti-aliasing decimation, a 1st-order `Treble` cut filter, and three cascaded fixed post-EQ biquads.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[34]` *(primary)* | `MagicT` | 7756 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023CD9` | `0x00023F41` |
| `FX2_DRV[13]` | `MagicT` | 7756 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A0D9` | `0x0002A341` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `pow2_5[knob[0]] * 0.95f` (`0.0..0.95`, $x^{2.5}$ LUT) | Controls drive/pre-emphasis via the 3rd-order `Gain`/`Bass` pre-EQ IIR (`sub_00024564`). |
| `knob[1]` | `Volume` | `(float)knob[1] * kInv255` (`0.0..1.0`), slewed `±0.0005f` / sample | Scales the feedforward gain (`±1.997735f * vol`) of the 1st-order output HPF stage. |
| `knob[2]` | `Bass` | `pow0_3[knob[2]] * 0.98f` (`0.0..0.98`, $x^{0.3}$ LUT) | Pre-clipping bass cut/emphasis coupled into the 3rd-order `Gain`/`Bass` pre-EQ IIR. |
| `knob[3]` | `Treble` | `pow0_5[knob[3]]` (`0.0..1.0`, $x^{0.5}$ LUT) | Post-clipping 1st-order `Treble` low-pass filter (`magic_t_update_treble`). |
| `knob[4]` | `Mode` | `(float)knob[4]` (`0.0`, `1.0`, `2.0`) | Selects diode clipping symmetry and headroom (`0`: symmetric `±0.4`, `1`: compressed `±0.3 × 1.2`, `2`: asymmetric `+0.4/-0.2 × 1.2`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 0.7] ─► [HPF ~6.6 Hz] ─► [3rd-Order Gain/Bass Pre-EQ] ─► [4× Linear Upsample]
                                                                                   │
                                                                                   ▼
                                                                    [Mode Exp Diode Clipper]
                                                                     Mode 0 / 1 / 2
                                                                                   │
                                                                                   ▼
                                                                    [40-Tap 15kHz AA FIR Decim]
                                                                     (coeffAntiAliasing4x15k)
                                                                                   │
                                                                                   ▼
data[i] (L), data[i+1] (R) ◄── [Post-EQ BQ3] ◄── [Post-EQ BQ2] ◄── [Post-EQ BQ1] ◄── [Vol HPF] ◄── [Treble LPF]
```

### Stage-by-Stage Breakdown

1. **Lazy Coefficient Updates & Volume Smoothing**
   - `Gain` and `Bass` trigger `magic_t_update_pre_iir()` whenever either target changes.
   - `Treble` triggers `magic_t_update_treble()` whenever `s_treble_cur != s_treble_target`.
   - `Volume` slews per sample by `±0.0005f` and updates the output HPF feedforward coefficients `s_vol_b[0..1]`.

2. **Input Attenuation & DC-Blocking HPF (Stage 1)**
   - Reads mono left input `data[i]` and scales by `0.7f`.
   - 1st-order HPF ($f_c \approx 6.6\text{ Hz}$ at `44.1 kHz`):
     $$b = [0.9995272,\; -0.9995272], \qquad a = [1.0,\; -0.9990544]$$

3. **3rd-Order Coupled Gain/Bass Pre-EQ IIR (Stage 2)**
   - Normalized 3rd-order Direct Form I IIR (`a0 = 1.0`) computed by `sub_00024564` as rational bivariate polynomials of degree $(1, 2)$ in $(b = \text{Bass}, g = \text{Gain})$, dividing $b_0..b_3$ and $a_1..a_3$ by the common polynomial denominator `den`.

4. **4× Oversampled Mode-Selectable Diode Clipper & Anti-Aliasing FIR (Stage 3)**
   - Linearly interpolates `y_pre` to `176.4 kHz` (`4×`) with step `dx = (y_pre - s_os_x_prev) / 3.0f`.
   - Applies piecewise exponential diode saturation parameterized by `s_mode`:
     $$f(u) = \text{scale} \cdot \begin{cases} \text{sat}_+ (1 - e^{-r_+ u}), & u > 0 \\ -\text{sat}_- (1 - e^{r_- u}), & u \le 0 \end{cases}$$
     - **Mode `0`**: $\text{sat}_+ = 0.4,\; r_+ = 4.0,\; \text{sat}_- = 0.4,\; r_- = 4.0,\; \text{scale} = 1.0$ (symmetric).
     - **Mode `1`**: $\text{sat}_+ = 0.3,\; r_+ = 2.0,\; \text{sat}_- = 0.3,\; r_- = 2.0,\; \text{scale} = 1.2$ (lower-threshold symmetric).
     - **Mode `2`** (default else): $\text{sat}_+ = 0.4,\; r_+ = 2.0,\; \text{sat}_- = 0.2,\; r_- = 4.0,\; \text{scale} = 1.2$ (asymmetric even-harmonic saturation).
   - Decimates via `40`-tap `15 kHz` FIR (`coeffAntiAliasing4x15k[40]`).

5. **1st-Order Treble LPF & Volume Output HPF (Stages 4 & 5)**
   - **Treble LPF** (`t = s_treble_cur`):
     $$b_0 = b_1 = \frac{-0.02267574}{t - 1.052676}, \qquad a_1 = \frac{1.007324 - t}{t - 1.052676}$$
   - **Volume / 15.9 Hz HPF**:
     $$b = [1.997735 \cdot \text{vol},\; -1.997735 \cdot \text{vol}], \qquad a = [1.0,\; -0.997735]$$

6. **Fixed Post-EQ Biquads & Bypass (Stages 6–8)**
   - **Post-EQ1** ($a_0 = 1.0$): $b = [0.6436691,\; -1.23933,\; 0.5992312]$, $a = [1.0,\; -1.934525,\; 0.9390834]$.
   - **Post-EQ2** ($a_0 = 1.0$): $b = [1.23933,\; -0.8204747,\; 0.1884849]$, $a = [1.0,\; -0.4857058,\; 0.0838441]$.
   - **Post-EQ3** ($a_0 = 1.0$): $b = [1.23933,\; 0.9662429,\; 0.6943763]$, $a = [1.0,\; 0.8884889,\; 0.5887839]$.
   - Writes identical dual-mono output to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves audio samples untouched; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clipper).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 480 bytes / 120 floats)**:
  - `+0x000..+0x028`: target/active knob parameters and `4×` oversampler history.
  - `+0x02C..+0x07C`: 1st-order `hpf`, `treble`, and `vol` filter coefficients and histories.
  - `+0x080..+0x13C`: `post1..3` feedback coefficients, 3rd-order `pre` IIR coeffs/histories, and `post1..3` feedforward coeffs/histories.
  - `+0x140..+0x1DF`: `40`-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`PLUGIN+0x1CB8`, `0x3B808081`)
  - Input attenuation: `0.7f`; Volume slew step: `0.0005f` per sample
  - Gain pre-scale: `0.95f`; Bass pre-scale: `0.98f`
- **Shared `global.c` Tables**:
  - `pow2_5[256]` (`0x000250B8`): $x^{2.5}$ LUT for `Gain`.
  - `pow0_3[256]` (`0x000248B8`): $x^{0.3}$ LUT for `Bass`.
  - `pow0_5[256]` (`0x00024CB8`): $x^{0.5}$ LUT for `Treble`.
  - `coeffAntiAliasing4x15k[40]` (`0x000254BC`): `40`-tap `15 kHz` `4×` decimation FIR coefficients.

## Source Code

Decompiled C99 implementation: [Magic_T.c](../../../Components/Effects/Decompiled/FX1/Magic_T.c)
