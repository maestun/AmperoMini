# Dizzle VH S

**Dizzle VH S** is a Diezel VH4 (Silver-panel) high-gain guitar amplifier model. Compared to the dual-clipper [Dizzle VH B](Dizzle_VH_B.md) model, **Dizzle VH S** uses a single-stage `4×` oversampled (`176.4 kHz`) symmetric exponential clipper preceded by a higher-cutoff `2.5 kHz` 2nd-order Butterworth LPF (vs. `1 kHz` on VH B), followed by a 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a `Master` volume stage, a 2nd-order `Presence` tilt/shelving network, seven fixed post-EQ voicing biquads, and a `7.0×` output makeup gain.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[31]` *(primary)* | `DizzleVHS` | 11760 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x000313B9` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Controls the 1st-order bright/HPF gain stage (`s_drive`) before the `2.5 kHz` LPF and clipper. |
| `knob[1]` | `Presence` | `p = pow2[knob[1]]` (`0.0..1.0`, clamped to `0.01f` if `0.0f`), lazy update (not slewed) | Recomputes the 2nd-order bilinear Presence tilt/shelving network (`s_pres`) when changed. |
| `knob[2]` | `Master` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linearly scales signal level after the Tone Stack and before the Presence network. |
| `knob[3]` | `Bass` | `b = pow2_5[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► Gain 1st-Order HPF ─► 2.5 kHz Butterworth LPF
                                                         │
                                                         ▼
                                    4× Linear Upsample ─► Symmetric Exp Clipper (±1.0) ─► 40-Tap FIR
                                                                                              │
                                                                                              ▼
                                    × Master ◄─ 3rd-Order Tone Stack (Bass/Mid/Treble) ◄──────┘
                                       │
                                       ▼
                                    Presence Tilt Shelf ─► Post-EQ 1..7 ─► × 7.0 ─┬─► data[i] (L)
                                                                                  └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning & Gain Stage (`s_pre1`, `s_drive`, `s_pre2`)**
   - **Pre-EQ 1 (`s_pre1`)**: $b = [1574.018,\; -3129.692,\; 1555.675]$, $a = [1,\; -1.987109,\; 0.9871238]$.
   - **Drive Filter (`s_drive`)**: Updated while `s_gain_cur` is slewing ($g = \text{s\_gain\_cur}$):
     $$b_0 = 0.9222159\,g, \quad b_1 = -0.9222159\,g$$
     $$a_0 = g + 0.8655279, \quad a_1 = -0.9936631\,g - 0.7806889$$
     Evaluated as $y[n] = (b_0 x[n] + b_1 x[n-1] - a_1 y[n-1]) / a_0$.
   - **Pre-EQ 2 (`s_pre2`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.3561896\text{ rad/sample}$ ($f_c \approx 2500\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.

2. **`4×` Oversampled Symmetric Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples (`176.4 kHz`) between `s_clip_prev` and `pre2_y` with step `(pre2_y - s_clip_prev) / 3.0f`.
   - Applies hard-limited symmetric exponential saturation ($e^{-4|u|} \approx (1 - 4|u|/1024)^{1024}$ via 10 squarings):
     $$f(u) = \begin{cases} 1.0, & u \ge 1.0 \\ -1.0, & u \le -1.0 \\ 1.0 - (1 - 4|u|/1024)^{1024}, & 0 < u < 1.0 \\ (1 - 4|u|/1024)^{1024} - 1.0, & -1.0 < u \le 0 \end{cases}$$
   - Decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa_y[40]`).

3. **3rd-Order Interactive Tone Stack (`s_tone`) & Master Volume**
   - Recomputed via `sub_00031CC4` while any of `Bass`, `Middle`, or `Treble` is slewing (`±0.0001f` per sample).
   - Evaluates polynomial terms in $(b, m, m^2, t, t^2)$ for `b0..b3` and `a0..a3` in Direct Form I normalized by `a0`.
   - Output is multiplied by `s_master_cur` before entering the Presence and post-EQ chain.

4. **Presence Network, Seven Post-EQ Biquads & Output Gain**
   - **Presence (`s_pres`, `sub_000321AC`)**: Recomputed when `knob[1]` changes (`p = pow2[knob[1]]`, clamped to `0.01f` if zero). Computes $g_{\text{hi}} = 10^{4p/20}$ (`0..+4 dB` high shelf), $g_{\text{lo}} = 10^{-2p/20}$ (`0..-2 dB` low shelf), and forms a 2nd-order bilinear tilt/shelving network using $\sin(0.01424759)$ ($200\text{ Hz}$).
   - **Post-EQ 1..7**: Seven fixed cascaded Direct Form I biquads (`s_post1..s_post7`, normalized $a_0 = 1$), followed by `7.0f` output makeup gain.

5. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample slewing for `Gain`, `Master`, `Bass`, `Middle`, and `Treble` continues to advance while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clipper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 756 bytes / 189 floats)**:
  - `+0x000..+0x004`: clipper interpolation history (`s_clip_cur`, `s_clip_prev`).
  - `+0x008..+0x034`: 6 knob target/current pairs.
  - `+0x038..+0x250`: coefficients and delay lines for `s_drive` (1st-order), `s_tone` (3rd-order), and 10 biquads (`s_pre1`, `s_pre2`, `s_pres`, `s_post1..s_post7`).
  - `+0x254..+0x2F0`: 40-tap FIR decimation delay line (`s_aa_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kDizzleVhsInv255 = 1.0f / 255.0f` (`PLUGIN+0x2B20`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Bass`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.3561896\text{ rad/sample}$ (`2.5 kHz`), $2Q = 1.414$; Presence $\omega_0/2 = 0.01424759\text{ rad}$ (`200 Hz`)
  - Clipper thresholds `+1.0f / -1.0f`, knee factor `-4.0f`; output gain = `7.0f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x00032320`)
  - `pow2_5[256]` (`0x00032720`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032B24`)

Source: [Dizzle_VH_S.c](../../../Components/Effects/Decompiled/AMP/Dizzle_VH_S.c)
