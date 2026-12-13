# Hot Kitty Drive

**Hot Kitty Drive** is a boutique British/American high-gain tube amplifier model (inspired by the Bad Cat Hot Cat / Matchless lineage). It pairs two pre-distortion voicing biquads and a `pow2`-tapered input drive with an `8×` polyphase-interpolated (`352.8 kHz`) symmetric rational waveshaper, followed by a 3rd-order `Edge` brilliance filter, a 3rd-order interactive `Bass`/`Treble` tone stack, a 1st-order `Presence` high-cut filter, and eight post-voicing biquad stages.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[20]` *(primary)* | `HotKittyDrive` | 10988 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x000305C1` | `0x00030B41` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Input drive gain applied right before the `8×` oversampled nonlinear stage. |
| `knob[1]` | `Presence` | `inv_p = 1.0f - pow5[knob[1]]` (`1.0..0.0`) | Sweeps a post-Master 1st-order LPF cutoff `f_c = 850 + 8000 * inv_p` (`8850 Hz` down to `850 Hz`). |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Post-tonestack linear volume (`30.0f * m` before Presence and post-EQ). |
| `knob[3]` | `Bass` | `b = pow3[knob[3]]` (`0.0..1.0`, shared `global.c` LUT) | Updates the 3rd-order interactive `Bass`/`Treble` tone stack coefficients when changed. |
| `knob[4]` | `Edge` | `e = pow5[knob[4]]` (`0.0..1.0`, shared `global.c` LUT) | Updates the 3rd-order post-clipping `Edge` brilliance/presence filter. |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Interactive treble control in the 3rd-order tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► Pre-EQ 2 ─► × Gain ─► 8× Polyphase Interp (numInt15K)
                                                        │
                                                        ▼
                                            Symmetric Rational Clipper
                                            53530·u / (u² + 54300|u| + 1731)
                                                        │
                                                        ▼
                                            8× Symmetric FIR Decimator (numDec15K)
                                                        │
                                                        ▼
                                            Edge 3rd-Order IIR (× 0.5)
                                                        │
                                                        ▼
                                            Bass/Treble 3rd-Order Tone Stack
                                                        │
                                                        ▼
                                            Post-EQ 1 ─► Post-EQ 2 ─► Post-EQ 3
                                                        │
                                                        ▼
                                            × 30.0 · Master ─► Presence 1-Pole LPF
                                                        │
                                                        ▼
                                            Post-EQ 4..8 ─► × 15.0 ─┬─► data[i] (L)
                                                                     └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Pre-Voicing & Gain (`s_pre1`, `s_pre2`)**
   - **Pre-EQ 1**: $b = [1.221362,\; -2.402855,\; 1.181667]$, $a = [1,\; -1.663801,\; 0.7239172]$.
   - **Pre-EQ 2**: $b = [2.402855,\; -1.508111,\; 0.75923]$, $a = [1,\; -1.880879,\; 0.8856982]$.
   - Multiplies by per-sample slewed `s_gain_cur` (`pow2[knob[0]]`).

2. **8× Polyphase Oversampled Nonlinearity (`numInt15K`, `numDec15K`)**
   - Shifts the 5-sample delay line `s_aa_x[0..4]` and evaluates 8 polyphase sub-samples using `numInt15K[8][5]` scaled by `8.0f`.
   - Applies the symmetric rational waveshaper to each sub-sample $u$:
     $$f(u) = \frac{53530\,u}{u^2 + 54300|u| + 1731}$$
   - Stores the 8 outputs in reverse order (`s_aa_y[0..7] = ynl[7..0]`) after shifting `s_aa_y` by 8 samples, and evaluates the 40-tap linear-phase FIR decimator using `numDec15K[20]`.

3. **3rd-Order Edge Filter (`s_edge`)**
   - Recomputed lazily whenever `s_edge_cur != s_edge_target` ($e = \text{pow5}[\text{knob}[4]]$):
     $$b_0 = 5.943347\times 10^{-5} + 0.05242032\,e, \quad b_1 = 5.943347\times 10^{-5} - 0.05242032\,e$$
     $$b_2 = -0.05242032\,e - 5.943347\times 10^{-5}, \quad b_3 = 0.05242032\,e - 5.943347\times 10^{-5}$$
     $$a_0 = e + 0.00164861, \quad a_1 = -2.564223\,e - 0.0009312053$$
     $$a_2 = 2.129166\,e - 0.001647793, \quad a_3 = 0.0009320221 - 0.5649431\,e$$
   - Output is scaled by `0.5f`.

4. **3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed whenever `s_bass_cur != s_bass_target` ($b = \text{pow3}[\text{knob}[3]]$) or `s_treble_cur != s_treble_target` ($t = \text{knob}[5] / 255$). Uses full biquadratic cross-terms in $(b, b^2, t, t^2)$ for `b0..b3` and `a0..a3` (Direct Form I normalized by `a0`).

5. **Post-Tonestack Voicing, Master Volume, Presence & Output Stages**
   - **Post-EQ 1**: $b = [0.9523707,\; -1.620109,\; 0.6695179]$, $a = [1,\; -0.8802073,\; 0.0285823]$.
   - **Post-EQ 2**: $b = [0.545322,\; -0.2398533,\; 0.1956516]$, $a = [1,\; -0.2353616,\; 0.488005]$.
   - **Post-EQ 3**: $b = [1.077116,\; -1.620109,\; 0.6376054]$, $a = [1,\; -1.830863,\; 0.8330223]$.
   - **Master Volume**: Multiplies by `30.0f * s_master_cur`.
   - **Presence 1st-Order LPF**: With $s = \sin\big(\pi (850 + 8000\,\text{inv\_p}) / 44100\big)$, sets $b_0 = b_1 = s / (s + 1)$ and $a_1 = (s - 1) / (s + 1)$.
   - **Post-EQ 4..8**: Five cascaded fixed biquads (`s_post4..s_post8`) shaping the power-amp/cabinet voicing curve, followed by `15.0f` output makeup gain.

6. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`352800 Hz` internal 8× oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 824 bytes / 206 floats)**:
  - `+0x000..+0x030`: `s_pres_a1` and knob targets/current/slewed values.
  - `+0x034..+0x280`: Coefficients and Direct Form I delay lines for 10 biquads (`pre1..2`, `post1..8`), 1st-order `Presence` LPF, and two 3rd-order IIR filters (`edge`, `tone`).
  - `+0x284..+0x334`: `s_aa_x[5]` interpolation buffer and `s_aa_y[40]` FIR decimation buffer.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kHotKittyInv255 = 1.0f / 255.0f` (`PLUGIN+0x290C`)
  - Per-sample slew step = `0.0001f` (applied to `Gain`, `Master`, `Treble`)
  - Waveshaper constants: numerator `53530.0f`, denominator linear `54300.0f`, constant `1731.0f`
  - Fixed stage gains: Edge pad `0.5f`, Master scale `30.0f`, output makeup `15.0f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x00031D0C`)
  - `pow3[256]` (`0x0003210C`)
  - `pow5[256]` (`0x0003250C`)
  - `numInt15K[8][5]` (`PLUGIN+0x2910`, `0x00032910`)
  - `numDec15K[20]` (`0x000329B0`)

Source: [Hot_Kitty_Drive.c](../../../Components/Effects/Decompiled/AMP/Hot_Kitty_Drive.c)
