# Crunchist

**Crunchist** is a classic British crunch distortion/overdrive model. It drives the mono input through two cascaded `Gain`-dependent 2nd-order pre-emphasis/band-shaping biquads into a `4×` oversampled (`176.4 kHz`) symmetric rational waveshaper with a `40`-tap `15 kHz` anti-aliasing FIR decimation filter (`coeffAntiAliasing4x15k`). The clipped signal is shaped by three fixed post-clip voicing biquads, a `Tone`-controlled 2nd-order low-pass biquad, and an `A25`-tapered output `Volume` stage.

Decompiled source: [Crunchist.c](../../../Components/Effects/Decompiled/FX1/Crunchist.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[31]` *(primary)* | `Crunchist` | 4616 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023A85` | `0x00023D79` |
| `FX2_DRV[10]` | `Crunchist` | 4616 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A179` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `(float)knob[0] * d255 * 0.8f` (`0.0 .. 0.8` linear, immediate lazy update) | Updates both pre-clip 2nd-order IIR filters (`s_bq1` mid/treble boost and `s_bq2` pre-clip HPF/resonance) |
| `knob[1]` | **Tone** | `1.0f - (float)knob[1] * d255` (`1.0 .. 0.0` inverted linear, immediate lazy update) | Updates the denominator poles of the post-clip 2nd-order `Tone` biquad (`s_tone`) |
| `knob[2]` | **Volume** | `A25[knob[2]]` (`0.0 .. 1.0` audio-taper LUT), slewed `±0.005f` / frame | Output level multiplier applied after the `Tone` stage (`out = y_tone * s_vol_cur`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Gain Biquad 1] ─► [Gain Biquad 2] ─► [4× Linear Upsample]
                                                             │
                                                             ▼
                                                   [Rational Waveshaper]
                                                    sgn(u)·P(|u|) / Q(|u|)
                                                             │
                                                             ▼
                                                  [40-Tap 15kHz AA FIR Decim]
                                                   (coeffAntiAliasing4x15k)
                                                             │
                                                             ▼
data[i] (L), data[i+1] (R) ◄── [× Volume (A25)] ◄── [Tone Biquad] ◄── [Post BQ3] ◄── [Post BQ2] ◄── [Post BQ1]
```

### Stage-by-Stage Breakdown

1. **Parameter Handling**
   - `Gain` (`0.0 .. 0.8`) and `Tone` (`1.0 .. 0.0`) are compared against their cached values inside the sample loop; whenever changed, coefficients are recomputed immediately without per-sample ramping.
   - `Volume` (`A25[knob[2]]`) is ramped linearly once per frame by `±0.005f` toward its target before entering the sample loop.

2. **Gain-Dependent Pre-Clip Biquad 1 (Stage 1)**
   - Unnormalized Direct Form I 2nd-order IIR parameterized linearly by `gain = s_gain_cur` (`0.0 .. 0.8`):
     - $b_0 = 1.133787 + 108.822\,g$, $\quad b_1 = 0.1111338 - 1.90198\,g$, $\quad b_2 = -106.92\,g - 1.022653$
     - $a_0 = g + 1.133787$, $\quad a_1 = 0.1111338 - 1.90198\,g$, $\quad a_2 = 0.90198\,g - 1.022653$
   - At `gain = 0.0`, `b == a` (`0 dB` flat pass-through). As `gain` increases toward `0.8`, it delivers up to ~`+39 dB` pre-clip gain boost across the midrange/presence band.

3. **Gain-Dependent Pre-Clip Biquad 2 (Stage 2)**
   - Unnormalized Direct Form I 2nd-order phase-inverting high-pass / band-shaping filter:
     - $b = [1.01833,\; 0.0,\; -1.01833]$
     - $a_0 = g - 1.101134$, $\quad a_1 = 1.975736 - 1.796334\,g$, $\quad a_2 = 0.796334\,g - 0.8750646$
   - Blocks sub-bass mud before the clipper and shapes the upper-mid clipping threshold with `Gain`.

4. **4× Oversampled Rational Waveshaper & Anti-Aliasing FIR (Stage 3)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `s_os_x_cur` with step `dx = (s_os_x_cur - s_os_x_prev) / 3.0f`: $u_k = x_{\text{prev}} + k \cdot dx$ for $k \in \{0, 1, 2, 3\}$.
   - Applies the odd-symmetric 3rd-order Padé-style rational clipper `clip_rational`:
     $$f(u) = \operatorname{sgn}(u) \cdot \frac{2.084\,|u|^3 + 5.705\,|u|^2 + 5.959\,|u|}{|u|^3 + 4.923\,|u|^2 - 2.031\,|u| + 9.76}$$
     (small-signal slope $5.959 / 9.76 \approx 0.611$, asymptotic saturation ceiling $\pm 2.084$).
   - Shifts the 40-tap FIR delay line `s_aa_buf[40]` by 4 samples (`memmove`), inserts `c0..c3` at `s_aa_buf[3..0]`, and decimates via dot product against `coeffAntiAliasing4x15k[40]`.

5. **Fixed Post-Clip Voicing Biquads (Stages 4–6)**
   - Three cascaded Direct Form I biquads (`a0 = 1.0`):
     - **Post BQ1**: $b = [0.9841,\; -1.9105,\; 0.9296]$, $a = [1.0,\; -1.9105,\; 0.9136]$ (low-frequency tight notch/HPF voicing).
     - **Post BQ2**: $b = [0.9863,\; -1.8543,\; 0.8801]$, $a = [1.0,\; -1.8543,\; 0.8664]$ (mid-low shelf/dip).
     - **Post BQ3**: $b = [1.4277,\; -1.6871,\; 0.6143]$, $a = [1.0,\; -0.999,\; 0.3539]$ (presence/upper-mid contour).

6. **Tone Biquad & Output Stage (Stages 7–8)**
   - Unnormalized Direct Form I `Tone` biquad parameterized by `tone = 1.0f - (float)knob[1] * d255`:
     - $b = [0.009777979,\; 0.00193243,\; -0.007845549]$
     - $a_0 = \text{tone} + 0.03852641$, $\quad a_1 = -1.896031\,\text{tone} - 0.01702788$, $\quad a_2 = 0.8960314\,\text{tone} - 0.01763367$
     - Note: As `knob[1]` (`Tone`) increases (`tone` decreases toward `0.0`), $a_0$ shrinks and the low-pass corner opens up while maintaining unity DC gain ($\sum b / \sum a \approx 1.0$).
   - Multiplies `y_tone` by `s_vol_cur` (`A25[knob[2]]`) and writes dual-mono to `data[i]` and `data[i + 1]`.

7. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and outputs identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled waveshaper).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 468 bytes `0x000..0x1D3`)**:
  - `+0x000..+0x004`: 4× oversampler history (`s_os_x_cur`, `s_os_x_prev`).
  - `+0x008..+0x01C`: Parameter targets and current values (`s_gain_target/cur`, `s_tone_target/cur`, `s_vol_target/cur`).
  - `+0x020..+0x034`: Feedback coefficients for fixed post-clip biquads (`s_post1_a`, `s_post2_a`, `s_post3_a`).
  - `+0x038..+0x130`: Coefficients and Direct Form I delay lines for `s_bq1`, `s_bq2`, `s_post1`, `s_post2`, `s_post3`, and `s_tone`.
  - `+0x134..+0x1D3`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - `Gain` max scale: `0.8f`
  - `Volume` per-frame slew rate: `0.005f`
  - Rational waveshaper coefficients: numerator `[2.084, 5.705, 5.959]`, denominator `[1.0, 4.923, -2.031, 9.76]`
- **Shared `global.c` Tables**:
  - `A25[256]` (embedded at `0x000245A4`): Audio taper lookup table for `Volume`.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024504`): 40-tap `15 kHz` 4× decimation FIR coefficients.
