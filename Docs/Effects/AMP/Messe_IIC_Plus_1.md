# Messe IIC+ 1

**Messe IIC+ 1** is Channel 1 (Clean/Rhythm voicing) of a Mesa/Boogie Mark IIC+ guitar amplifier model. It routes mono input through a high-pass input voicing biquad and a `2 kHz` 2nd-order Butterworth LPF into a 3rd-order passive Fender/Mesa-style `Bass`/`Middle`/`Treble` tone stack, followed by a `Gain`-dependent 1st-order bright/volume shelving stage, a `4×` linearly-interpolated (`176.4 kHz`) asymmetric soft-clipping tube waveshaper with `40`-tap FIR decimation (`coeffAntiAliasing4x15k`), a `Master` volume control, a 2nd-order `1.5 kHz` `Presence` shelving network, and six post-presence voicing biquads.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[21]` *(primary)* | `MesseIICPlus1` | 12436 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031385` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Controls the 1st-order bright/volume shelving stage (`s_drive`) immediately before the `4×` clipper. |
| `knob[1]` | `Presence` | `p = knob[1] / 255.0f` (`0.0..1.0`, clamped to `0.01f` if `0.0f`) | Recomputes the 2nd-order bilinear `1.5 kHz` Presence shelving network (`s_pres`) when changed. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linear output volume right after the `4×` FIR decimator and before the Presence/post-EQ stages. |
| `knob[3]` | `Bass` | `b = pow4[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = 0.01f + 0.99f * pow3[knob[5]]` (`0.01..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► 2 kHz Butterworth LPF ─► 3rd-Order Tone Stack (Bass/Mid/Treble)
                                                            │
                                                            ▼
                                                 Gain 1st-Order Bright/Vol
                                                            │
                                                            ▼
                                                 4× Linear Upsample (176.4 kHz)
                                                            │
                                                            ▼
                                                 Asymmetric Tube Clipper (±1.3)
                                                            │
                                                            ▼
                                                 40-Tap FIR Decimator (coeffAntiAliasing4x15k)
                                                            │
                                                            ▼
                                                 × Master ─► Presence 2nd-Order Shelf
                                                            │
                                                            ▼
                                                 Post-EQ 1..6 ─┬─► data[i] (L)
                                                               └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning (`s_pre1`, `s_pre2`)**
   - **Pre-EQ 1**: $b = [2465.733,\; -4912.225,\; 2446.552]$, $a = [1,\; -1.956369,\; 0.9569137]$.
   - **Pre-EQ 2**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.2849517\text{ rad/sample}$ ($f_c \approx 2000\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.

2. **3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed per sample while `s_bass_cur`, `s_mid_cur`, or `s_treble_cur` are slewing toward their targets (`±0.0001f` per sample). Uses cross-product terms in $(b, m, t, t^2)$ for `b0..b3` and `a0..a3` (`sub_00031CC8`), evaluated in Direct Form I normalized by `a0`.

3. **Gain-Dependent Bright/Volume Shelving Filter (`s_drive`)**
   - Recomputed while `s_gain_cur != s_gain_target` ($g = \text{pow2}[\text{knob}[0]]$):
     $$b_0 = g^2 - 1.094482 g, \quad b_1 = 0.9055178 g - g^2$$
     $$a_0 = g^2 - g - 0.09448224, \quad a_1 = g - g^2 - 0.09448224$$
   - Evaluates $y[n] = (b_0 x[n] + b_1 x[n-1] - a_1 y[n-1]) / a_0$, yielding DC gain $g$ and high-frequency bright-cap bypass approaching unity.

4. **4× Oversampled Asymmetric Tube Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples $u_k = x[n-1] + k (x[n] - x[n-1]) / 3$ for $k \in \{0..3\}$.
   - Applies hard-limited asymmetric exponential saturation (approximating $e^{-k|u|}$ via $(1 - k|u|/1024)^{1024}$ with 10 squarings):
     $$f(u) = \begin{cases} 1.3, & u \ge 1.3 \\ -1.3, & u \le -1.3 \\ 1.3 \big(1 - (1 - 5|u|/1024)^{1024}\big), & 0 < u < 1.3 \\ -1.3 \big(1 - (1 - 4|u|/1024)^{1024}\big), & -1.3 < u \le 0 \end{cases}$$
   - Shifts the 40-float buffer `s_aa_y` by 4 samples and computes the dot product with `coeffAntiAliasing4x15k[40]`.

5. **Master Volume, Presence & Six Post-EQ Biquads**
   - Scales by `s_master_cur`.
   - **Presence (`s_pres`)**: Recomputed when `knob[1]` changes (`p = knob[1] / 255.0f`, clamped to `0.01f` at zero). Computes $A_{\text{hi}} = 10^{p/2}$, $A_{\text{lo}} = 10^{p/20}$, $t = \tan(0.1068569)$ ($1500\text{ Hz}$), and forms a 2nd-order bilinear shelving/phase network.
   - **Post-EQ 1..6**: Six fixed cascaded Direct Form I biquads (`s_post1..s_post6`) modeling the power-section and combo/cab voicing.

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Bass`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 712 bytes / 178 floats)**:
  - `+0x000..+0x034`: clipper interpolation history (`cur`, `prev`) and 6 knob targets/current/slewed values.
  - `+0x038..+0x224`: coefficients and delay lines for `s_drive` (1st-order), `s_tone` (3rd-order), and 9 biquads (`s_pre1`, `s_pre2`, `s_pres`, `s_post1..s_post6`).
  - `+0x228..+0x2C4`: `s_aa_y[40]` 4× decimation FIR delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kMesseIic1Inv255 = 1.0f / 255.0f` (`PLUGIN+0x2DC8`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Bass`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.2849517\text{ rad/sample}$, $2Q = 1.414$; Presence $\omega_0/2 = 0.1068569\text{ rad}$
  - Clipper thresholds `±1.3f`, positive knee `5.0f`, negative knee `4.0f`, scale `1/1024 = 0.0009765625f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x000321C8`)
  - `pow3[256]` (`0x000325C8`)
  - `pow4[256]` (`PLUGIN+0x29C8`, `0x000329C8`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032DCC`)

Source: [Messe_IIC_Plus_1.c](../../../Components/Effects/Decompiled/AMP/Messe_IIC_Plus_1.c)
