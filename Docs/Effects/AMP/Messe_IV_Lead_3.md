# Messe IV Lead 3

**Messe IV Lead 3** is Voicing 3 of the Lead channel of a Mesa/Boogie Mark IV guitar amplifier model. Compared to **Messe IV Lead 2**, it shares the same input pre-EQ biquad, pre-clipper 3rd-order tone stack polynomial and knob scalings, and `8 kHz` Presence high-shelf, while raising the pre-clipper Butterworth LPF cutoff from `1.5 kHz` to `2.0 kHz`, tightening the negative-half waveshaper knee from `6.5` to `7.0` (`±1.5` ceiling, `+8.0`/`-7.0` knees), and replacing all nine post-presence voicing biquads with a brighter, higher-gain Lead 3 voicing curve.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[40]` *(primary)* | `MesseIVLead3` | 11632 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031455` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Scalar drive multiplier between the 3rd-order tone stack and the `4×` tube clipper. |
| `knob[1]` | `Presence` | `p = knob[1] / 255.0f` (`0.0..1.0`, not slewed) | Recomputes the 2nd-order bilinear `8 kHz` Presence high-shelf network (`s_pres`) when changed. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linear output volume (with `5.0×` makeup gain) immediately after the `4×` FIR decimator. |
| `knob[3]` | `Bass` | `b = 0.9f * pow3[knob[3]]` (`0.0..0.9`, shared `global.c` LUT, not slewed) | Updates the pre-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = 0.1f + 0.9f * pow3[knob[4]]` (`0.1..1.0`, shared `global.c` LUT, not slewed) | Updates the pre-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = 0.05f + 0.95f * pow3[knob[5]]` (`0.05..1.0`), slewed per sample by `±0.0001f` | Updates the pre-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► 2.0 kHz Butterworth LPF ─► 3rd-Order Tone Stack (Bass/Mid/Treble)
                                                               │
                                                               ▼
                                                           × Gain
                                                               │
                                                               ▼
                                                  4× Linear Upsample (176.4 kHz)
                                                               │
                                                               ▼
                                                 Asymmetric Tube Clipper (±1.5)
                                                               │
                                                               ▼
                                           40-Tap FIR Decimator (coeffAntiAliasing4x15k)
                                                               │
                                                               ▼
                                          × 5.0 × Master ─► 8 kHz Presence High-Shelf
                                                               │
                                                               ▼
                                             Post-EQ 1..9 ─► × 1.5 ─┬─► data[i] (L)
                                                                    └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning (`s_pre1`, `s_pre2`)**
   - **Pre-EQ 1**: $b = [2465.7332,\; -4912.2251,\; 2446.5518]$, $a = [1,\; -1.9563688,\; 0.95691371]$.
   - **Pre-EQ 2**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.28495175\text{ rad/sample}$ ($f_c \approx 2000\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.

2. **Pre-Clipper 3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed lazily whenever `s_treble_cur != s_treble_target || s_bass_cur != s_bass_target || s_mid_cur != s_mid_target` (`sub_00031DBC`). `Treble` slews by `±0.0001f` per sample, whereas `Bass` and `Middle` snap directly to their targets when an update triggers.
   - Uses the same Mark IV Lead 2/3 component-scaled polynomials in $(b, m, t, t^2)$ for `b0..b3` and `a0..a3`, evaluated in Direct Form I normalized by `a[0]`.

3. **Gain Drive, 4× Oversampled Asymmetric Tube Clipper & FIR Decimation**
   - Multiplies the tone stack output by `s_gain_cur` (`pow2[knob[0]]`).
   - Linearly interpolates 4 sub-samples $u_k = x[n-1] + k (x[n] - x[n-1]) / 3$ for $k \in \{0..3\}$.
   - Applies hard-clamped asymmetric exponential saturation (approximating $e^{-k|u|}$ via $(1 - k|u|/1024)^{1024}$ with 10 squarings):
     $$f(u) = \begin{cases} 1.5, & u \ge 1.5 \\ -1.5, & u \le -1.5 \\ 1.5 \big(1 - (1 - 8|u|/1024)^{1024}\big), & 0 < u < 1.5 \\ -1.5 \big(1 - (1 - 7|u|/1024)^{1024}\big), & -1.5 < u \le 0 \end{cases}$$
   - Shifts the 40-float buffer `s_aa_y` by 4 samples and computes the FIR dot product with `coeffAntiAliasing4x15k[40]`.

4. **Master Volume, Presence & Nine Post-EQ Biquads**
   - Scales the decimated sample by `5.0f * s_master_cur`.
   - **Presence (`s_pres`, `sub_0003214C`)**: Recomputed when `knob[1]` changes (`p = knob[1] / 255.0f`). Computes $A_{\text{hi}} = 10^{p/2}$ (up to `+10 dB` boost), $A_{\text{lo}} = 1.0$, and $t = \tan(0.5699034)$ ($f_c \approx 8000\text{ Hz}$) to form a 2nd-order bilinear high-shelf filter.
   - **Post-EQ 1..9**: Nine fixed cascaded Direct Form I biquads (`s_post1..s_post9`) with Lead 3-specific voicing coefficients, followed by a `1.5f` output gain.

5. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 812 bytes / 203 floats)**:
  - `+0x000..+0x034`: clipper interpolation history (`cur`, `prev`) and 6 knob targets/current/slewed values.
  - `+0x038..+0x288`: coefficients and delay lines for `s_pre1`, `s_pre2`, `s_tone` (3rd-order), `s_pres`, and `s_post1..s_post9`.
  - `+0x28C..+0x328`: `s_aa_y[40]` 4× decimation FIR delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kMesseIv3Inv255 = 1.0f / 255.0f` (`PLUGIN+0x2AAC`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Treble`)
  - Pre-LPF $\omega_0 = 0.28495175\text{ rad/sample}$ ($2000\text{ Hz}$), $2Q = 1.414$; Presence $\omega_0/2 = 0.5699034\text{ rad}$ ($8000\text{ Hz}$)
  - Clipper thresholds `±1.5f`, positive knee `8.0f`, negative knee `7.0f`, scale `1/1024 = 0.0009765625f`
  - Post-decimation makeup gain `5.0f`, final output gain `1.5f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x000322AC`)
  - `pow3[256]` (`0x000326AC`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032AB0`)

Source: [Messe_IV_Lead_3.c](../../../Components/Effects/Decompiled/AMP/Messe_IV_Lead_3.c)
