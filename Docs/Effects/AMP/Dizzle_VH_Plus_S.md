# Dizzle VH+ S

**Dizzle VH+ S** is a Diezel VH4 Channel 3/4 ("Silver+" high-gain boosted) guitar amplifier model. Unlike the dual-clipper `Dizzle VH+ B`, `Dizzle VH+ S` uses a single high-gain `4×` oversampled (`176.4 kHz`) symmetric saturator (`±0.8`, steep knee `k = -8.5`) preceded by an input voicing biquad, a slewed `Gain`-controlled 1st-order bright/HPF shelving filter, and a `3.0 kHz` 2nd-order Butterworth LPF. The clipper feeds a slewed 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a linear slewed `Master` volume control, a 2nd-order bilinear `Presence` shelving network, seven fixed post-presence voicing biquads, and a `7.0×` output makeup gain stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[45]` *(primary)* | `DizzleVHSPlus` | 11788 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x000313B9` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Recomputes the 1st-order bright/HPF drive filter (`s_drive`) coefficients while `Gain` is slewing. |
| `knob[1]` | `Presence` | `p = pow2[knob[1]]` (`0.0..1.0`, shared `global.c` LUT; floored to `0.01f` when `0.0f`), lazy update | Recomputes the 2nd-order bilinear Presence shelving biquad (`s_pres`, `sub_000321C4`) when changed. |
| `knob[2]` | `Master` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linearly scales tone-stack output before the Presence and post-EQ chain. |
| `knob[3]` | `Bass` | `b = pow2_5[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`, `sub_00031CDC`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► 1st-Order Gain Filter ─► 3.0 kHz Butterworth LPF
                                                              │
                                                              ▼
                         4× Linear Upsample ─► Clipper (±0.8, k=-8.5) ─► 40-Tap FIR
                                                                             │
                                                                             ▼
                                      3rd-Order Tone Stack (Bass/Mid/Treble) ◄┘
                                                      │
                                                      ▼
                     data[i] (L) ◄─┬─ × 7.0 ◄─ Post-EQ 1..7 ◄─ Presence ◄─ × Master
                     data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Input Pre-Voicing, 1st-Order Gain Filter & `3.0 kHz` LPF (`s_pre1`, `s_drive`, `s_pre2`)**
   - **Pre-EQ 1 (`s_pre1`)**: Fixed Direct Form I biquad with $b = [1574.018,\; -3129.692,\; 1555.675]$, $a = [1,\; -1.987109,\; 0.9871238]$.
   - **1st-Order Drive Filter (`s_drive`)**: Recomputed whenever `s_gain_cur != s_gain_target` (`g = pow2[knob[0]]`, slewed by `±0.0001f`):
     $$H_{\text{drive}}(z) = \frac{0.4874397\,g\,(1 - z^{-1})}{(g + 0.4510531) + (-0.9497588\,g - 0.4068408)\,z^{-1}}$$
   - **Pre-EQ 2 (`s_pre2`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.4274276\text{ rad/sample}$ ($f_c \approx 3000\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0)/1.414$.

2. **Single `4×` Oversampled Symmetric Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples ($176.4\text{ kHz}$) between `s_clip_prev` and `s_clip_cur` with step `(cur - prev) / 3.0f`.
   - Applies steep symmetric exponential-approximation saturation ($e^{-8.5|u|} \approx (1 - 8.5|u|/1024)^{1024}$ via 10 squarings):
     $$f(u) = \begin{cases} 0.8, & u \ge 0.8 \\ -0.8, & u \le -0.8 \\ 0.8 \big(1 - (1 - 8.5|u|/1024)^{1024}\big), & 0 < u < 0.8 \\ -0.8 \big(1 - (1 - 8.5|u|/1024)^{1024}\big), & -0.8 < u \le 0 \end{cases}$$
   - Decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa_y`).

3. **3rd-Order Interactive Tone Stack & Master Volume (`s_tone`, `sub_00031CDC`)**
   - Recomputed whenever any of `s_bass_cur`, `s_mid_cur`, or `s_treble_cur` is slewing (`±0.0001f` per sample).
   - Evaluates the same bilinear-transformed passive tone-stack polynomials in $(b, m, t, m^2, t^2, bm, bt, mt, bt^2, mt^2, m^2t, m^2t^2, bmt, bmt^2)$ as `Dizzle VH+ B` (Direct Form I normalized by `a0`).
   - Output is multiplied linearly by slewed `s_master_cur` (no second nonlinear stage).

4. **Presence, Seven Post-EQ Biquads & Output Makeup Gain**
   - **Presence (`s_pres`, `sub_000321C4`)**: Recomputed when `knob[1]` changes (`p = pow2[knob[1]]`, substituted with `0.01f` if `0.0f`). Computes $A_{\text{hi}} = 10^{4p/20}$, $A_{\text{lo}} = 10^{-2p/20}$, $\text{sw} = \sin(0.01424759)$ ($\approx 100\text{ Hz}$), forming a 2nd-order dual-shelf bilinear biquad.
   - **Post-EQ 1..7**: Seven fixed cascaded Direct Form I biquads (`s_post1..s_post7`), followed by `7.0f` output makeup gain.

5. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Bass`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clipper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 756 bytes / 189 floats)**:
  - `+0x000..+0x004`: clipper interpolation history (`s_clip_cur/prev`).
  - `+0x008..+0x034`: 6 knob target/current pairs (`Gain`, `Presence`, `Master`, `Bass`, `Middle`, `Treble`).
  - `+0x038..+0x250`: coefficients and delay lines for `s_drive` (1st-order), `s_tone` (3rd-order), and 10 biquads (`s_pre1`, `s_pre2`, `s_pres`, `s_post1..s_post7`).
  - `+0x254..+0x2F0`: single 40-tap FIR decimation delay line (`s_aa_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kDizzleVhsPlusInv255 = 1.0f / 255.0f` (`PLUGIN+0x2B38`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Bass`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.4274276\text{ rad/sample}$ ($\approx 3.0\text{ kHz}$), $2Q = 1.414$
  - Clipper thresholds = `±0.8f`, knee = `-8.5f` (symmetric)
  - Presence $\omega/2 = 0.01424759\text{ rad}$ (zero-floor `0.01f`); output makeup gain = `7.0f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x00032338`)
  - `pow2_5[256]` (`0x00032738`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032B3C`)

Source: [Dizzle_VH_Plus_S.c](../../../Components/Effects/Decompiled/AMP/Dizzle_VH_Plus_S.c)
