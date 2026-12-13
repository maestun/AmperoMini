# Match 30 Clean

**Match 30 Clean** models the clean channel of a Matchless DC-30 guitar amplifier (`Match30Clean`). It processes mono input through a `×0.03` input scaling stage, four cascaded fixed pre-voicing Direct Form I biquads, a `Volume`-dependent quadratic preamp biquad, a fixed inter-stage biquad, and a normalized 3rd-order interactive `Bass`/`Treble` tone stack. The signal then passes into a `4×` linearly interpolated (`176.4 kHz`) symmetric exponential soft clipper (`±(1 - exp(-4|u|))`) decimated via a 40-tap `15 kHz` anti-aliasing FIR (`coeffAntiAliasing4x15k`), followed by a 1st-order `Tone Cut` low-pass filter (`20 kHz` down to `1.115 kHz`), 17 cascaded fixed post-voicing Direct Form II biquads (high-order cabinet/power-stage frequency response voicing), and a `10.0 × Master` output gain stage written as dual-mono.

Decompiled source: [Match_30_Clean.c](../../../Components/Effects/Decompiled/AMP/Match_30_Clean.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[54]` *(primary)* | `Match30Clean` | 10292 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x000307B9` | `0x00031181` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `(float)knob[0] * d255 * 0.99f` (`0.0 .. 0.99`), slewed `±0.004f` / block | Updates the quadratic-coefficient 2nd-order preamp biquad (`s_vol_b`, `s_vol_a`), shaping preamp gain and high-frequency bright-cap interaction. |
| `knob[1]` | **Tone Cut** | `pow3[knob[1]]` (`0.0 .. 1.0`), slewed `±0.004f` / block | Sweeps the 1st-order post-clip Tone Cut LPF cutoff from `20000 Hz` (`0.0`) down to `1115 Hz` (`1.0`). |
| `knob[2]` | **Master** | `(float)knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.004f` / block | Linear post-voicing output level (`10.0f * s_master_cur`). |
| `knob[3]` | **Bass** | `pow3[knob[3]] * 0.99f` (`0.0 .. 0.99`), slewed `±0.0005f` / sample | Low-frequency control in the 3rd-order interactive Bass/Treble tone stack (`update_tonestack_iir`). |
| `knob[4]` | **Treble** | `(float)knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0005f` / sample | High-frequency control in the 3rd-order interactive Bass/Treble tone stack (`update_tonestack_iir`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 0.03] ─► [Pre-EQ BQ1..BQ4 (DF-I)] ─► [Volume BQ (DF-I)] ─► [Pre-EQ BQ6 (DF-I)]
                                                                                     │
                                                                                     ▼
                                                                   [3rd-Order Interactive Tone Stack]
                                                                          (Bass, Treble; DF-I)
                                                                                     │
                                                                                     ▼
                                                                         [4× Linear Upsample]
                                                                                     │
                                                                                     ▼
                                                                     [Symmetric Exp Soft Clipper]
                                                                         ±(1 - exp(-4·|u|))
                                                                                     │
                                                                                     ▼
                                                                      [40-Tap 15kHz AA FIR Decim]
                                                                       (coeffAntiAliasing4x15k)
                                                                                     │
                                                                                     ▼
                                                                     [1st-Order Tone Cut LPF]
                                                                     fc = 20000 - 18885·tc Hz
                                                                                     │
                                                                                     ▼
data[i] (L), data[i+1] (R) ◄── [× 10.0 · Master] ◄── [17× Post-Voicing Biquads (DF-II)]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing (Block-Rate & Sample-Rate)**
   - At the start of `Match_30_Clean_process` (regardless of `*moduleSwitch`), targets are computed from `knob[0..4]`.
   - `s_master_cur`, `s_vol_cur`, and `s_tonecut_cur` are slewed once per audio block by `±0.004f`. Whenever `s_vol_cur` or `s_tonecut_cur` changes, `update_vol_biquad()` or `update_tonecut_lpf()` recomputes the corresponding filter coefficients.
   - Inside the sample loop (only when `*moduleSwitch != 0`), if `s_bass_cur != s_bass_target` or `s_treble_cur != s_treble_target`, both parameters slew by `±0.0005f` per sample (`~45.4 ms` for a full `0.0 -> 1.0` sweep at `44.1 kHz`) and `update_tonestack_iir()` (`sub_00031EA4`) refreshes the 3rd-order tone stack coefficients.

2. **Input Scaling & Fixed Pre-EQ Biquads (Stages 1–4)**
   - Reads mono left sample `data[i]` and multiplies by `0.03f`.
   - Cascades four normalized (`a0 = 1.0f`) Direct Form I biquads:
     - **Pre-EQ BQ1**: $b = [3.092129,\; -4.425789,\; 1.334062]$, $\quad a = [1.0,\; -1.446236,\; 0.4463755]$
     - **Pre-EQ BQ2**: $b = [4.425789,\; 0.0973499,\; 0.0062698]$, $\quad a = [1.0,\; -0.2933623,\; 0.039037]$
     - **Pre-EQ BQ3**: $b = [4.425789,\; 2.394738,\; 0.1932545]$, $\quad a = [1.0,\; 0.4502887,\; 0.0381063]$
     - **Pre-EQ BQ4**: $b = [4.425789,\; 4.268816,\; 0.2994261]$, $\quad a = [1.0,\; 1.052426,\; 0.1500117]$

3. **Volume-Dependent Preamp Biquad & Inter-Stage Biquad (Stages 5–6)**
   - **Volume Biquad (`s_vol`)**: Normalized Direct Form I biquad parameterized quadratically by $v = \text{s\_vol\_cur}$ with $a_0 = v^2 - 0.9595076\,v - 0.1715698$:
     - $b_0 = (v^2 - 1.125976\,v) / a_0$, $\quad b_1 = (-2v^2 + 2v) / a_0$, $\quad b_2 = (v^2 - 0.8740237\,v) / a_0$
     - $a_1 = (-2v^2 + 2v - 0.01020216) / a_0$, $\quad a_2 = (v^2 - 1.040492\,v + 0.1613676) / a_0$
   - **Inter-Stage Biquad (`s_pre6`)**: Fixed normalized Direct Form I biquad:
     - $b = [10.56898,\; -11.35857,\; 0.7917173]$, $\quad a = [1.0,\; -1.074695,\; 0.074936]$

4. **3rd-Order Interactive Bass/Treble Tone Stack (Stage 7)**
   - Normalized (`a0 = 1.0f`) 3rd-order Direct Form I IIR whose coefficients are bilinear-transformed polynomials in $B = \text{s\_bass\_cur}$ and $T = \text{s\_treble\_cur}$ (reconstructed from `sub_00031EA4`):
     - $a_0 = 7.671082 B^2 T^2 - 8.4531231 B^2 T - 4.1256509 B^2 - 6.907928 B T^2 + 7.5354581 B T + 3.8319981 B - 0.77185428 T^2 + 0.9273327 T + 0.29820701$
     - Numerator $b_{0..3}$ (linear in $T$, quadratic in $B$) and denominator $a_{1..3}$ (biquadratic in $B, T$) are each divided by $a_0$.

5. **4× Oversampled Symmetric Exponential Clipper & Anti-Aliasing FIR (Stage 8)**
   - Generates 4 linearly interpolated sub-samples between `s_os_x_prev` and `s_os_x_cur` with step $\Delta x = (x_{\text{cur}} - x_{\text{prev}}) / 3$: $u_k = x_{\text{prev}} + k\Delta x$ for $k = 0, 1, 2, 3$.
   - Applies a fixed-hardness (`k = 4.0f`) symmetric exponential soft clipper:
     $$f(u) = \begin{cases} 1 - e^{-4u}, & u > 0 \\ e^{4u} - 1, & u \le 0 \end{cases}$$
   - Shifts the 40-float FIR delay buffer `s_aa_buf[40]` up by 4 samples (`memmove`), inserts $[f(u_3), f(u_2), f(u_1), f(u_0)]$ at `s_aa_buf[0..3]`, and decimates by dot product with `coeffAntiAliasing4x15k[40]`.

6. **1st-Order Tone Cut LPF (Stage 9)**
   - Cutoff frequency: $f_c = 20000.0 - 18885.0 \cdot \text{tonecut}\text{ Hz}$ (`20 kHz` wide open at `0.0`, `1115 Hz` at `1.0`).
   - Approximated bilinear warp parameter $w = \sin(\pi f_c / 44100)$:
     $$b_0 = b_1 = \frac{w}{w + 1}, \qquad a_1 = \frac{w - 1}{w + 1}$$
   - Evaluates $y[n] = b_0 x[n] + b_1 x[n-1] - a_1 y[n-1]$.

7. **17-Stage Fixed Post-Voicing Biquad Cascade & Master Output (Stages 10–11)**
   - Cascades 17 normalized Direct Form II second-order sections (`s_post[0..16]`):
     $$w[n] = x[n] - a_1 w[n-1] - a_2 w[n-2], \qquad y[n] = b_0 w[n] + b_1 w[n-1] + b_2 w[n-2]$$
     modeling the Matchless DC-30 power-stage / transformer / voicing response (with gain distributed via `±1.2760018f` across sections).
   - Scales the final output by `s_master_cur * 10.0f` and writes identical dual-mono values to `data[i]` and `data[i + 1]`.

8. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Still executes per-block slewing for `Master`, `Volume`, and `Tone Cut` at the top of `process`, then skips the entire DSP sample body (leaving `data[i]` and `data[i + 1]` unmodified). `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 1308 bytes `0x000..0x51B`)**:
  - `+0x000..+0x024`: Target/current knob states (`Volume`, `Tone Cut`, `Bass`, `Treble`, `Master`).
  - `+0x028`: Tone Cut 1st-order feedback coefficient `s_tonecut_a1`.
  - `+0x02C..+0x030`: 4× oversampler history (`s_os_x_prev`, `s_os_x_cur`).
  - `+0x034..+0x063`: Feedback coefficients `a[1..2]` for `s_pre1..s_pre4`, `s_vol`, and `s_pre6`.
  - `+0x064..+0x07B`: Tone Cut LPF coefficients `b[0..1]` and delay state `x[0..1]`, `y[0..1]`.
  - `+0x07C..+0x103`: Feedback coefficients `a[1..2]` for the 17 post-voicing DF-II biquads.
  - `+0x104..+0x1DB`: Coefficients and DF-I delay lines for `s_pre1..s_pre4`, `s_vol`, `s_pre6`.
  - `+0x1DC..+0x217`: Coefficients (`b[4]`, `a[3]`) and DF-I delay lines (`x[4]`, `y[4]`) for the 3rd-order tone stack.
  - `+0x218..+0x47B`: 17 post-voicing DF-II biquads (36 bytes each: `b[3]`, `w[3]`, 12 bytes unused/zeroed).
  - `+0x47C..+0x51B`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers (`0x81FC0000`)**: None used.
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`, embedded at `0x0003260C`)
  - Input gain: `0.03f`; Master output multiplier: `10.0f`
  - Parameter slew steps: `0.004f`/block (`Volume`, `Tone Cut`, `Master`); `0.0005f`/sample (`Bass`, `Treble`)
  - Clipper hardness: `k = 4.0f`, symmetric ceiling `±1.0f`
  - Tone Cut cutoff sweep: `20000.0f - 18885.0f * tonecut` Hz (`1115 .. 20000 Hz`)
- **Shared `global.c` Tables**:
  - `pow3[256]` (embedded at `0x0003220C`): `x^3` taper for `Tone Cut` and `Bass` (`* 0.99f`).
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00032610`): 40-tap `15 kHz` 4× decimation FIR coefficients.
