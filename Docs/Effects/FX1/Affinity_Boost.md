# Affinity Boost

**Affinity Boost** is an Xotic AC/RC-style clean/overdrive boost pedal featuring a `4×` oversampled asymmetric exponential soft-clipper with clean parallel blend (`+0.5×`), an active `5th`-order bivariate-quadratic **Bass** / **Treble** tone stack, and a `5`-biquad post-EQ cabinet/amp-voicing network.

Decompiled source: [Affinity_Boost.c](../../../Components/Effects/Decompiled/FX1/Affinity_Boost.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[2]` *(primary)* | `AffinityBoost` | 7068 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023CD9` | `0x00024055` |
| `FX2_DRV[18]` | `AffinityBoost` | 7068 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A0D9` | `0x0002A455` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `g = pow0_5[knob[0]]` (`0.0 .. 1.0`, shared `global.c` LUT `(i/255)^0.5`) | Updates the pre-clipping bandpass drive biquad and scales positive (`1.35 - 0.22g`) and negative (`0.65 - 0.10g`) clipper ceilings |
| `knob[1]` | **Volume** | `v = knob[1] / 255.0f` (`0.0 .. 1.0`), sample-slewed (`±0.0001f` / sample) | Linear output level scaling (`0.5 * v`) before the 5-stage post-EQ cascade |
| `knob[2]` | **Bass** | `B = 0.2f + (knob[2] / 255.0f) * 0.6f` (`0.2 .. 0.8`) | Sweeps the low-frequency response of the 5th-order tone stack (`-7.0 dB` to `+3.1 dB` @ `100 Hz`) |
| `knob[3]` | **Treble** | `T = 0.2f + (knob[3] / 255.0f) * 0.6f` (`0.2 .. 0.8`) | Sweeps the high-frequency response of the 5th-order tone stack (`-17.4 dB` to `-4.8 dB` @ `5 kHz`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × 1.1 ─► Input EQ Biquad ─┬─► Drive Bandpass Biquad (Gain) ─► 4× Linear Upsample
                                         │                                            │
                                         │                                            ▼
                                         │                               Asymmetric Exp Clipper
                                         │                               (+C=1.35-0.22g, -C=0.65-0.1g, K=1.4)
                                         │                                            │
                                         │                                            ▼
                                         │                               40-Tap 4× Anti-Aliasing FIR
                                         │                                 (coeffAntiAliasing4x15k)
                                         │                                            │
                                         └────────────── × 0.5 ────────────────────► (+)
                                                                                      │
                                                                                      ▼
                                                                           5th-Order Tone Stack IIR
                                                                               (Bass, Treble)
                                                                                      │
                                                                              × 0.5 · Volume
                                                                                      │
                                                                                      ▼
                                                                         5× Cascaded Post-EQ Biquads
                                                                                      │
                                                                            ┌─────────┴─────────┐
                                                                            ▼                   ▼
                                                                       data[i] (L)        data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Gain & Conditioning Biquad (`s_in_eq`)**
   - Scales mono input by `1.1f` and filters through `s_in_eq`:
     - `b = [0.9592764f, -1.786057f, 0.826807f]`, `a = [1.0f, -1.859295f, 0.8596843f]`.
   - Its output `y_in` is tapped for the `0.5×` post-clipping clean blend.

2. **Gain-Dependent Pre-Clipping Drive Biquad (`s_drive`)**
   - Recomputed lazily whenever `s_gain_cur != s_gain_target` (`g = pow0_5[knob[0]]`):
     - `b0 = -2.242152f - 23.85269f * g`, `b1 = 0.0f`, `b2 = 2.242152f + 23.85269f * g`
     - `a0 = g + 0.5764625f`, `a1 = -0.1750748f - 1.977578f * g`, `a2 = 0.9775785f * g - 0.3797526f`
   - Because `b0 = -b2` and `b1 = 0`, this forms a DC- and Nyquist-rejecting bandpass pre-emphasis stage.

3. **4× Oversampled Asymmetric Exponential Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples from `s_clip_in_prev` to `s_clip_in_cur` (`step = (y_drive - x0) / 3.0f`).
   - Applies an asymmetric exponential waveshaper (`K = 1.4f`, positive ceiling `Cp = 1.35f - 0.22f * g`, negative ceiling `Cn = 0.65f - 0.1f * g`) with `2%` linear dry blend:
     $$f(u) = 0.01999998\,u + 0.98 \cdot \begin{cases} C_p\left(1 - e^{-1.4 u}\right), & u > 0 \\ -C_n\left(1 - e^{1.4 u}\right), & u \le 0 \end{cases}$$
   - Decimates via 40-tap FIR (`coeffAntiAliasing4x15k[40]`), then blends with `0.5f * y_in`.

4. **5th-Order Bivariate-Quadratic Bass/Treble Tone Stack (`s_tone`)**
   - Recomputed lazily in `affinity_update_tone_coeffs` (`0x0002479C`) whenever `Bass` or `Treble` changes.
   - Evaluates 6 numerator (`b[0..5]`) and 6 denominator (`a[0..5]`) coefficients as quadratic polynomials in $(B, T) \in [0.2, 0.8]^2$ over basis $[1, T, T^2, B, BT, BT^2, B^2, B^2T, B^2T^2]$.
   - Runs as a Direct Form I 5th-order IIR filter with explicit division by $a_0$.

5. **Output Volume & 5-Stage Post-EQ Voicing Cascade**
   - Multiplies `y_tone` by `0.5f * s_vol_cur` (`s_vol_cur` slews per sample by `±0.0001f`, even when bypassed).
   - Passes through 5 cascaded normalized biquads (`s_post[0..4]`):
     - Stage 1: `b = [0.664709f, -1.313374f, 0.6487541f]`, `a = [1.0f, -1.989312f, 0.9893636f]`
     - Stage 2: `b = [1.122463f, -1.313374f, 0.2227637f]`, `a = [1.0f, -1.575085f, 0.6041212f]`
     - Stage 3: `b = [1.313374f, -0.4222478f, 0.0052877f]`, `a = [1.0f, -0.5213684f, 0.193786f]`
     - Stage 4: `b = [1.313374f, 0.24f, 0.02209f]`, `a = [1.0f, 1.400675f, 0.5891483f]`
     - Stage 5: `b = [0.8562611f, 1.313374f, 0.5853505f]`, `a = [1.0f, 1.353833f, 0.5493119f]`

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified (`s_vol_cur` continues slewing per sample); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` 4× oversampled clipper).
- **DTCM (`FX1_RAM`, base `0x20016C00`, 608 bytes / 152 floats)**:
  - `+0x000..+0x024`: Clipper history, Gain/Treble/Bass/Volume targets and cached/slewed values.
  - `+0x028..+0x0A8`: Input EQ and Drive biquad coefficients and states.
  - `+0x0AC..+0x108`: 5th-order Tone Stack coefficients (`b[6]`, `a[6]`) and delay lines (`x[6]`, `y[6]`).
  - `+0x10C..+0x1BC`: 5 post-EQ biquad numerator coefficients and delay lines (`a1, a2` stored at `+0x30..+0x54`).
  - `+0x1C0..+0x25F`: 40-float 4× decimation FIR delay buffer (`s_aa_buf[40]`).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x00024E40`).
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00025244`).
