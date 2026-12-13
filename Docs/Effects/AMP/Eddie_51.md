# Eddie 51

**Eddie 51** is a high-gain guitar amplifier model inspired by the Peavey 5150 / EVH 5150 Lead channel. It routes mono left input through two high-gain input voicing biquads, a `Gain`-dependent 2nd-order drive/bright-cap shelving filter, and a `1.3 kHz` 2nd-order Butterworth LPF into a `4×` linearly-interpolated (`176.4 kHz`) asymmetric soft-clipping tube waveshaper with `40`-tap FIR anti-aliasing decimation (`coeffAntiAliasing4x15k`). Following the classic British/5150 topology, the 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack sits **post-clipper**, followed by `3.0×` makeup gain, `Master` volume, a 2nd-order `500 Hz` `Presence` tilt/high-shelf network, four fixed post-presence voicing biquads, and a `0.8×` output trim written dual-mono.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[36]` *(primary)* | `Eddie51` | 12056 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x000313A5` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2_5[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Recomputes the 2nd-order `Gain`-dependent bright/drive filter (`s_drive`) before the `1.3 kHz` LPF and `4×` clipper. |
| `knob[1]` | `Presence` | `p = pow4[knob[1]]` (`0.0..1.0`, clamped to `0.01f` if `0.0f`, not slewed) | Recomputes the 2nd-order bilinear `500 Hz` Presence shelving network (`s_pres`) when changed. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linear output level scaling (with `3.0×` makeup gain) between the tone stack and Presence stage. |
| `knob[3]` | `Bass` | `b = pow2_5[knob[3]]` (`0.0..1.0`, shared `global.c` LUT, not slewed) | Updates the post-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = pow2_5[knob[4]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the post-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the post-clipper 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► Pre-EQ 2 ─► Gain 2nd-Order Drive/Bright Filter
                                                      │
                                                      ▼
                                            1.3 kHz Butterworth LPF
                                                      │
                                                      ▼
                                         4× Linear Upsample (176.4 kHz)
                                                      │
                                                      ▼
                                        Asymmetric Tube Clipper (±0.5)
                                                      │
                                                      ▼
                                  40-Tap FIR Decimator (coeffAntiAliasing4x15k)
                                                      │
                                                      ▼
                                   3rd-Order Tone Stack (Bass / Mid / Treble)
                                                      │
                                                      ▼
                                  × 3.0 × Master ─► 500 Hz Presence Shelf
                                                      │
                                                      ▼
                                    Post-EQ 1..4 ─► × 0.8 ─┬─► data[i] (L)
                                                           └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Pre-Voicing (`s_pre1`, `s_pre2`)**
   - **Pre-EQ 1**: $b = [13.271703,\; -25.718733,\; 12.448835]$, $a = [1,\; -1.9052027,\; 0.90868437]$ (high-pass + high-gain pre-emphasis).
   - **Pre-EQ 2**: $b = [25.718733,\; 17.032679,\; 4.2849555]$, $a = [1,\; -0.69835621,\; 0.046728998]$ (high-gain broadband boost and low-pass shaping).

2. **Gain-Dependent 2nd-Order Drive/Bright Filter (`s_drive`)**
   - Recomputed per sample while `s_gain_cur != s_gain_target` ($g = \text{pow2\_5}[\text{knob}[0]]$):
     $$b_0 = 0.976197779 g^2 - 0.983493805 g, \quad b_1 = -1.93050802 g^2 + 1.93050802 g, \quad b_2 = 0.95431 g^2 - 0.947014093 g$$
     $$a_0 = g^2 - 0.984131873 g - 0.0234605409, \quad a_1 = -1.92997396 g^2 + 1.93033004 g - 0.000948765606$$
     $$a_2 = 0.931041479 g^2 - 0.946553826 g + 0.0225117803$$
   - Evaluated in Direct Form I normalized by $a_0$.

3. **Pre-Clipper Low-Pass Filter (`s_lpf`)**
   - 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.18521862\text{ rad/sample}$ ($f_c \approx 1300\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$:
     $$b = \left[\frac{1 - \cos\omega_0}{2},\; 1 - \cos\omega_0,\; \frac{1 - \cos\omega_0}{2}\right], \quad a = [1 + \alpha,\; -2\cos\omega_0,\; 1 - \alpha]$$

4. **4× Oversampled Asymmetric Tube Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples $u_k = x[n-1] + k (x[n] - x[n-1]) / 3$ for $k \in \{0..3\}$.
   - Applies hard-clamped asymmetric exponential saturation (approximating $e^{-k|u|}$ via $(1 - k|u|/1024)^{1024}$ with 10 squarings):
     $$f(u) = \begin{cases} 0.5, & u \ge 0.5 \\ -0.5, & u \le -0.5 \\ 0.5 \big(1 - (1 - 7|u|/1024)^{1024}\big), & 0 < u < 0.5 \\ -0.5 \big(1 - (1 - 5|u|/1024)^{1024}\big), & -0.5 < u \le 0 \end{cases}$$
   - Shifts the 40-float buffer `s_aa_y` by 4 samples and computes the FIR dot product with `coeffAntiAliasing4x15k[40]`.

5. **Post-Clipper 3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed lazily whenever `s_bass_cur != s_bass_target || s_mid_cur != s_mid_target || s_treble_cur != s_treble_target` (`sub_00031CAC`). Snaps `s_bass_cur = s_bass_target` on update while `Middle` and `Treble` slew by `±0.0001f` per sample.
   - Polynomials in $(b, m, m^2, t, t^2)$ model a passive 3-band Marshall/5150 TMB tone stack, evaluated in Direct Form I normalized by `a[0]`.

6. **Makeup Gain, Master, Presence & Four Post-EQ Biquads**
   - Scales tone stack output by `3.0f * s_master_cur`.
   - **Presence (`s_pres`, `sub_00032308`)**: Recomputed when `knob[1]` changes (`p = pow4[knob[1]]`, clamped to `0.01f` at zero). Computes $A_{\text{hi}} = 10^{5p/20}$ (up to `+5 dB` high boost), $A_{\text{lo}} = 10^{-p/20}$ (up to `-1 dB` low cut), and $t = \tan(0.03561896)$ ($f_c \approx 500\text{ Hz}$) to synthesize a 2nd-order bilinear shelving network.
   - **Post-EQ 1..4**: Four fixed cascaded Direct Form I biquads (`s_post1..s_post4`) modeling power-amp and cabinet presence resonances.
   - Applies a final `0.8f` output trim.

7. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 684 bytes / 171 floats)**:
  - `+0x000..+0x034`: clipper interpolation history (`cur`, `prev`) and 6 knob targets/current/slewed values.
  - `+0x038..+0x208`: coefficients and delay lines for `s_pre1`, `s_pre2`, `s_drive`, `s_lpf`, `s_tone` (3rd-order), `s_pres`, and `s_post1..s_post4`.
  - `+0x20C..+0x2A8`: `s_aa_y[40]` 4× decimation FIR delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kEddie51Inv255 = 1.0f / 255.0f` (`PLUGIN+0x2C7C`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.18521862\text{ rad/sample}$ ($1300\text{ Hz}$), $2Q = 1.414$; Presence $\omega_0/2 = 0.03561896\text{ rad}$ ($500\text{ Hz}$)
  - Clipper thresholds `±0.5f`, positive knee `7.0f`, negative knee `5.0f`, scale `1/1024 = 0.0009765625f`
  - Post-tonestack makeup gain `3.0f`, output trim `0.8f`
- **Shared `global.c` Tables**:
  - `pow2_5[256]` (`0x0003247C`)
  - `pow4[256]` (`PLUGIN+0x287C`, `0x0003287C`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032C80`)

Source: [Eddie_51.c](../../../Components/Effects/Decompiled/AMP/Eddie_51.c)
