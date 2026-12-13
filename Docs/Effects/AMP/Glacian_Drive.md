# Glacian Drive

**Glacian Drive** is the overdrive channel companion to [Glacian Clean](Glacian_Clean.md), modeling a boutique American high-gain/lead amplifier. It combines a 5-stage pre-clipping EQ and `Gain`-dependent 2nd-order voicing chain (including a `3 kHz` Butterworth LPF) with a `~50 ms` critically-damped 2nd-order envelope follower that dynamically modulates both the knee steepness and sag gain compensation of a `4×` oversampled (`176.4 kHz`) `expf` soft clipper. Post-clipping shaping includes a 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a `45.0 × Master` gain stage, a `9 kHz` RBJ peaking `Presence` EQ (`0..+8 dB`, `Q = 0.23`), three fixed post-EQ voicing biquads, and a `2.0×` output stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[28]` *(primary)* | `GlacianDrive` | 18060 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00031889` | `0x00031CD1` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = kGlacianDrivePow3_5[knob[0]]` (`~ (i / 255)^3.5`, custom 256-entry LUT @ `0x00033F1C`), slewed per sample by `±0.0001f` | Recomputes the 2nd-order pre-clipping voicing filter (`s_drive`) before the `3 kHz` LPF and sagging clipper. |
| `knob[1]` | `Presence` | `p = pow2[knob[1]]` (`0.0..1.0`, shared `global.c` LUT), lazy update (not slewed) | Controls boost (`0..+8 dB`) of the post-tonestack `9 kHz` RBJ peaking EQ (`s_pres`, `2Q = 0.46`). |
| `knob[2]` | `Master` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Scales signal level after the Tone Stack (`tone_y * 45.0f * v`) before Presence and post-EQ. |
| `knob[3]` | `Bass` | `b = pow3[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = pow3[knob[5]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × 1.1 ─► Pre-EQ 1 ─► Pre-EQ 2 ─► Gain 2nd-Order Filter ─► 3 kHz LPF ─► Pre-EQ 4 ─► × 0.25
                                                                                                     │
                                      ┌─► |x| ─► 50 ms Envelope LPF ─► k = 1.5 + 1.7·env ────────────┤
                                      │                                g_comp = max(1/(1+3k), 0.15)  │
                                      │                                       │                      ▼
                                      │                                       ▼         4× Linear Upsample
                                      └───────────────────────────► Dynamic expf Clipper (±0.15·(1-e^-k|u|)·g_comp)
                                                                              │
                                                                              ▼
                                                        40-Tap FIR Decimator (coeffAntiAliasing4x15k)
                                                                              │
                                                                              ▼
                                            3rd-Order Tone Stack (B/M/T) ─► × (45.0 * Master)
                                                                              │
                                                                              ▼
                               data[i] (L) ◄─┬─ × 2.0 ◄─ Post-EQ 1..3 ◄─ 9 kHz Presence EQ ◄──┘
                               data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Input Scaling & 5-Stage Pre-Clipping Conditioning**
   - Multiplies left input by `1.1f`.
   - **Pre-EQ 1 (`s_pre1`)**: $b = [7.673871,\; -8.255765,\; 0.7065004]$, $a = [1,\; -1.130622,\; 0.1543916]$.
   - **Pre-EQ 2 (`s_pre2`)**: $b = [8.255765,\; 4.35471,\; 9.8\times 10^{-6}]$, $a = [1,\; 0.4710495,\; 1.3\times 10^{-5}]$.
   - **Gain 2nd-Order Filter (`s_drive`, `sub_00032AAC`)**: Recomputed while `s_gain_cur` is slewing. A legacy `s_bright_switch` flag (`AMP_RAM+0x38`) is hardcoded to `0.0f`, always selecting the `< 0.5f` branch:
     $$b = [-0.1 g,\; 0.190236 g,\; -0.09023599 g]$$
     $$a_0 = g^2 - 1.028099 g - 0.1028099$$
     $$a_1 = -1.90236 g^2 + 1.901857 g + 0.1901857$$
     $$a_2 = 0.9023599 g^2 - 0.8747641 g - 0.08747641$$
     (The unused `>= 0.5f` branch stores `b = g * [0.972669, -1.850366, 0.8776974]`, `a = [1.0, -1.849877, 0.8508558]`.)
   - **Pre-EQ 3 (`s_pre3`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.4274276\text{ rad/sample}$ ($f_c \approx 3000\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.
   - **Pre-EQ 4 (`s_pre4`)**: $b = [28.66038,\; -50.77085,\; 22.1123]$, $a = [1,\; -1.736691,\; 0.7443767]$, followed by `0.25f` scaling into the clipper.

2. **50 ms Envelope Follower & `4×` Dynamic Sagging `expf` Clipper**
   - **Envelope Detector (`s_env`)**: Critically-damped 2nd-order low-pass filter on `fabsf(clip_in)` with double-precision pole $p = e^{-\ln(9) / 2205} \approx 0.999004$ (`2205 samples = 50 ms` at `44.1 kHz`):
     $$b = [(1 - p)^2,\; 0,\; 0], \quad a = [1,\; -2p,\; p^2]$$
   - **Dynamic Sag Parameters**:
     $$k = 1.5 + 1.7 \cdot \text{env}, \qquad g_{\text{comp}} = \max\!\left(\frac{1}{1 + 3k},\; 0.15\right)$$
     As signal level rises, `k` increases (sharper saturation) while `g_comp` drops (tube power-supply sag/compression).
   - **`4×` Oversampled Clipper & Decimation**: Linearly interpolates 4 sub-samples (`176.4 kHz`), applies exact `expf` saturation per sub-sample:
     $$f(u) = \operatorname{sgn}(u) \cdot 0.15 \big(1 - e^{-k |u|}\big) \cdot g_{\text{comp}}$$
     and decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa_y[40]`).

3. **3rd-Order Interactive Tone Stack (`s_tone`) & Master Volume**
   - Recomputed via `sub_0003273C` while `Bass`, `Middle`, or `Treble` is slewing (`±0.0001f` per sample).
   - Evaluates bilinear-transformed passive tone-stack polynomials in $(b, m, t, bm, bt, mt, b t^2, m t^2, t^2, bmt, bm t^2)$ for `b0..b3` and `a0..a3`, evaluated in Direct Form I normalized by `a0`.
   - Multiplies output by `45.0f * s_master_cur`.

4. **9 kHz Peaking Presence EQ, Three Post-EQ Biquads & Output Gain**
   - **Presence (`s_pres`, `sub_00032BBC`)**: Recomputed when `knob[1]` changes (`p = pow2[knob[1]]`): RBJ peaking EQ at $\omega_0 = 1.282283\text{ rad/sample}$ ($f_0 \approx 9000\text{ Hz}$), $A = 10^{8p/40}$ (`0..+8 dB`), $\alpha = \sin(\omega_0) / 0.46$ ($Q = 0.23$).
   - **Post-EQ 1..3**: Three fixed cascaded Direct Form I biquads (`s_post1..s_post3`, normalized $a_0 = 1$), followed by `2.0f` final output gain.

5. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample slewing (`Gain`, `Master`, `Bass`, `Middle`, `Treble`) continues to advance while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clipper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 736 bytes / 184 floats)**:
  - `+0x000..+0x004`: clipper interpolation history (`s_clip_cur`, `s_clip_prev`).
  - `+0x008..+0x038`: 6 knob target/current pairs plus hardcoded `s_bright_switch = 0.0f`.
  - `+0x03C..+0x23C`: coefficients and delay lines for `s_tone` (3rd-order), `s_env` (50 ms envelope LPF), and 9 audio biquads (`s_pre1`, `s_pre2`, `s_drive`, `s_pre3`, `s_pre4`, `s_pres`, `s_post1..s_post3`).
  - `+0x240..+0x2DC`: 40-tap FIR decimation delay line (`s_aa_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kGlacianDriveInv255 = 1.0f / 255.0f` (`PLUGIN+0x431C`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Bass`, `Middle`, `Treble`)
  - Input gain = `1.1f`; clipper pre-scale = `0.25f`; envelope time constant = `2205 samples` (`50 ms`, `log(9)`)
  - Sag knee `k = 1.5f + 1.7f * env`, compensation floor = `0.15f`, clipper scale = `0.15f`
  - Pre-LPF $\omega_0 = 0.4274276\text{ rad/sample}$ (`3 kHz`), $2Q = 1.414$; Presence $\omega_0 = 1.282283\text{ rad/sample}$ (`9 kHz`), `0..+8 dB`, $2Q = 0.46$
  - Post-tone gain = `45.0f * Master`; final output gain = `2.0f`
- **Plugin-Specific & Shared `global.c` Tables**:
  - `pow2[256]` (`0x0003371C`)
  - `pow3[256]` (`0x00033B1C`)
  - `kGlacianDrivePow3_5[256]` (`0x00033F1C`, plugin-specific power-3.5 Gain taper)
  - `coeffAntiAliasing4x15k[40]` (`0x00034320`)

Source: [Glacian_Drive.c](../../../Components/Effects/Decompiled/AMP/Glacian_Drive.c)
