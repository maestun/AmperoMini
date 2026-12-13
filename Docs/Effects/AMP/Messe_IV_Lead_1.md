# Messe IV Lead 1

**Messe IV Lead 1** is Voicing 1 of the Lead channel of a Mesa/Boogie Mark IV guitar amplifier model. It processes mono left input through a high-gain high-pass input voicing biquad and a `1.5 kHz` 2nd-order Butterworth LPF into a **pre-clipper** 3rd-order Fender/Mesa-style `Bass`/`Middle`/`Treble` tone stack. The tone-shaped signal is multiplied by the slewed `Gain` curve (`pow2[knob[0]]`) and fed into a `4×` linearly-interpolated (`176.4 kHz`) asymmetric tube soft-clipper (`±1.5` ceiling, `+8.0`/`-6.5` knees) with `40`-tap FIR decimation (`coeffAntiAliasing4x15k`), followed by `5.0×` makeup gain, `Master` volume, a 2nd-order `8 kHz` `Presence` high-shelf network, nine fixed post-presence voicing biquads, and a `1.5×` output gain written dual-mono.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[38]` *(primary)* | `MesseIVLead1` | 11640 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x0003140D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Scalar drive multiplier between the 3rd-order tone stack and the `4×` tube clipper. |
| `knob[1]` | `Presence` | `p = knob[1] / 255.0f` (`0.0..1.0`, not slewed) | Recomputes the 2nd-order bilinear `8 kHz` Presence high-shelf network (`s_pres`) when changed. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linear output volume (with `5.0×` makeup gain) immediately after the `4×` FIR decimator. |
| `knob[3]` | `Bass` | `b = pow3[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the pre-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = pow3[knob[4]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the pre-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = 0.05f + 0.95f * pow3[knob[5]]` (`0.05..1.0`), slewed per sample by `±0.0001f` | Updates the pre-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► 1.5 kHz Butterworth LPF ─► 3rd-Order Tone Stack (Bass/Mid/Treble)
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
   - **Pre-EQ 1**: $b = [2465.7332,\; -4912.2251,\; 2446.5518]$, $a = [1,\; -1.9563688,\; 0.95691371]$ (high-gain input high-pass pre-emphasis).
   - **Pre-EQ 2**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.21371379\text{ rad/sample}$ ($f_c \approx 1500\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.

2. **Pre-Clipper 3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed per sample while `s_treble_cur`, `s_bass_cur`, or `s_mid_cur` are slewing toward their targets (`±0.0001f` per sample).
   - Uses Mark IIC+/Mark IV Lead 1 cross-product polynomials in $(b, m, t, t^2)$ for `b0..b3` and `a0..a3` (`sub_00031DC4`), evaluated in Direct Form I normalized by `a[0]`.

3. **Gain Drive, 4× Oversampled Asymmetric Tube Clipper & FIR Decimation**
   - Multiplies the tone stack output by `s_gain_cur` (`pow2[knob[0]]`).
   - Linearly interpolates 4 sub-samples $u_k = x[n-1] + k (x[n] - x[n-1]) / 3$ for $k \in \{0..3\}$.
   - Applies hard-clamped asymmetric exponential saturation (approximating $e^{-k|u|}$ via $(1 - k|u|/1024)^{1024}$ with 10 squarings):
     $$f(u) = \begin{cases} 1.5, & u \ge 1.5 \\ -1.5, & u \le -1.5 \\ 1.5 \big(1 - (1 - 8|u|/1024)^{1024}\big), & 0 < u < 1.5 \\ -1.5 \big(1 - (1 - 6.5|u|/1024)^{1024}\big), & -1.5 < u \le 0 \end{cases}$$
   - Shifts the 40-float buffer `s_aa_y` by 4 samples and computes the FIR dot product with `coeffAntiAliasing4x15k[40]`.

4. **Master Volume, Presence & Nine Post-EQ Biquads**
   - Scales the decimated sample by `5.0f * s_master_cur`.
   - **Presence (`s_pres`, `sub_00032154`)**: Recomputed when `knob[1]` changes (`p = knob[1] / 255.0f`, no zero clamp). Computes $A_{\text{hi}} = 10^{10p/20} = 10^{p/2}$ (up to `+10 dB` boost), $A_{\text{lo}} = 10^0 = 1.0$, and $t = \tan(0.5699034)$ ($f_c \approx 8000\text{ Hz}$) to form a 2nd-order bilinear high-shelf filter (unity magnitude at `p = 0`).
   - **Post-EQ 1..9**: Nine fixed cascaded Direct Form I biquads (`s_post1..s_post9`) capturing the Mark IV power-section and Lead 1 midrange voicing.
   - Multiplies by a final `1.5f` output gain.

5. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Bass`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 812 bytes / 203 floats)**:
  - `+0x000..+0x034`: clipper interpolation history (`cur`, `prev`) and 6 knob targets/current/slewed values.
  - `+0x038..+0x288`: coefficients and delay lines for `s_pre1`, `s_pre2`, `s_tone` (3rd-order), `s_pres`, and `s_post1..s_post9`.
  - `+0x28C..+0x328`: `s_aa_y[40]` 4× decimation FIR delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kMesseIv1Inv255 = 1.0f / 255.0f` (`PLUGIN+0x2AB4`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Bass`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.21371379\text{ rad/sample}$ ($1500\text{ Hz}$), $2Q = 1.414$; Presence $\omega_0/2 = 0.5699034\text{ rad}$ ($8000\text{ Hz}$)
  - Clipper thresholds `±1.5f`, positive knee `8.0f`, negative knee `6.5f`, scale `1/1024 = 0.0009765625f`
  - Post-decimation makeup gain `5.0f`, final output gain `1.5f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x000322B4`)
  - `pow3[256]` (`0x000326B4`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032AB8`)

Source: [Messe_IV_Lead_1.c](../../../Components/Effects/Decompiled/AMP/Messe_IV_Lead_1.c)
