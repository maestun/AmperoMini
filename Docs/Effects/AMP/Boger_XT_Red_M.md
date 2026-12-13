# Boger XT Red M

**Boger XT Red M** is a Bogner Ecstasy 101B (Red Channel, Modern mode) high-gain guitar amplifier model. It features an extensive six-filter pre-shaping chain—two fixed input voicing biquads, a slewed `Gain`-controlled 2nd-order quadratic drive filter, a fixed 1st-order filter, a fixed 2nd-order peaking/voicing biquad, and a `1.2 kHz` 2nd-order Butterworth LPF—feeding a single steep `4×` oversampled (`176.4 kHz`) asymmetric clipper (`±0.6`, knees `k = -20 / -24`). Post-clipper shaping comprises a slewed 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a linear slewed `Master` volume control, a dual-frequency 2nd-order bilinear `Presence` shelving network, seven fixed post-presence voicing biquads, and a `3.0×` output makeup gain stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[46]` *(primary)* | `BogerXTRedM` | 12272 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031519` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Recomputes the 2nd-order quadratic-in-`g` drive biquad (`s_drive`) coefficients while `Gain` is slewing. |
| `knob[1]` | `Presence` | `p = pow2[knob[1]]` (`0.0..1.0`, shared `global.c` LUT; floored to `0.01f` when `0.0f`), lazy update | Recomputes the 2nd-order dual-frequency bilinear Presence shelving network (`s_pres`, `sub_000323A8`) when changed. |
| `knob[2]` | `Master` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linearly scales tone-stack output before the Presence and post-EQ chain. |
| `knob[3]` | `Bass` | `b = pow3[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`, `sub_00032034`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = pow3[knob[5]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► Pre-EQ 2 ─► 2nd-Order Gain Filter ─► 1st-Order Pre-4 ─► Pre-EQ 5 ─► 1.2 kHz LPF
                                                                                                    │
                                                                                                    ▼
                                     4× Linear Upsample ─► Clipper (±0.6, k=-20/-24) ─► 40-Tap FIR ─┘
                                                                        │
                                                                        ▼
                                                 3rd-Order Tone Stack (Bass/Mid/Treble)
                                                                        │
                                                                        ▼
                                    data[i] (L) ◄─┬─ × 3.0 ◄─ Post-EQ 1..7 ◄─ Presence ◄─ × Master
                                    data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Six-Stage Input Pre-Voicing & Drive Chain (`s_pre1`, `s_pre2`, `s_drive`, `s_pre4`, `s_pre5`, `s_pre6`)**
   - **Pre-EQ 1 (`s_pre1`)**: Fixed Direct Form I biquad with $b = [18.12819,\; -35.05553,\; 16.94723]$, $a = [1,\; -1.766971,\; 0.7805444]$.
   - **Pre-EQ 2 (`s_pre2`)**: Fixed Direct Form I biquad with $b = [35.05553,\; 18.16395,\; 0.0063918]$, $a = [1,\; -0.1057839,\; 0.0000083]$.
   - **2nd-Order Drive Filter (`s_drive`)**: Recomputed whenever `s_gain_cur != s_gain_target` (`g = pow2[knob[0]]`, slewed by `±0.0001f`), normalized by $a_0$:
     - $b_0 = g^2 - 1.151172\,g$, $b_1 = -2g^2 + 2g$, $b_2 = g^2 - 0.8488284\,g$
     - $a_0 = g^2 - 0.9951754\,g - 0.1567256$, $a_1 = -2g^2 + 2g - 0.001458692$, $a_2 = g^2 - 1.004825\,g + 0.1552669$.
   - **Pre-Filter 4 (`s_pre4`)**: Fixed 1st-order IIR: $y[n] = 0.9559995\,x[n] - 0.8679984\,x[n-1] + 0.8239979\,y[n-1]$ ($a_1 = -0.8239979$).
   - **Pre-EQ 5 (`s_pre5`)**: Fixed normalized Direct Form I biquad with $b = [1.0426,\; -1.987,\; 0.9574]$, $a = [1.0758,\; -1.987,\; 0.9242]$.
   - **Pre-EQ 6 (`s_pre6`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.170971\text{ rad/sample}$ ($f_c \approx 1200\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0)/1.414$.

2. **Single `4×` Oversampled Asymmetric Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples ($176.4\text{ kHz}$) between `s_clip_prev` and `s_clip_cur` with step `(cur - prev) / 3.0f`.
   - Applies steep asymmetric exponential-approximation saturation (10 squarings of $1 + k|u|/1024$):
     $$f(u) = \begin{cases} 0.6, & u \ge 0.6 \\ -0.6, & u \le -0.6 \\ 0.6 \big(1 - (1 - 20|u|/1024)^{1024}\big), & 0 < u < 0.6 \\ -0.6 \big(1 - (1 - 24|u|/1024)^{1024}\big), & -0.6 < u \le 0 \end{cases}$$
   - Decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa_y`).

3. **3rd-Order Interactive Tone Stack & Master Volume (`s_tone`, `sub_00032034`)**
   - Recomputed whenever any of `s_bass_cur`, `s_mid_cur`, or `s_treble_cur` is slewing (`±0.0001f` per sample).
   - Evaluates Bogner-voiced bilinear passive tone-stack polynomials in $(b, m, t, t^2, bm, bt, mt, bt^2, mt^2, bmt, bmt^2)$ for `s_tone_b[0..3]` and `s_tone_a[0..3]` (Direct Form I normalized by `a0`).
   - Output is multiplied linearly by slewed `s_master_cur` (no second nonlinear stage).

4. **Presence, Seven Post-EQ Biquads & Output Makeup Gain**
   - **Presence (`s_pres`, `sub_000323A8`)**: Recomputed when `knob[1]` changes (`p = pow2[knob[1]]`, substituted with `0.01f` if `0.0f`). Computes $A_{\text{hi}} = 10^{5p/20}$, $A_{\text{lo}} = 10^{-3p/20}$, $\text{sw}_1 = \sin(0.06411414)$ ($\approx 450\text{ Hz}$), $\text{sw}_2 = \sin(0.009260931)$ ($\approx 65\text{ Hz}$), forming a 2nd-order dual-shelf bilinear biquad.
   - **Post-EQ 1..7**: Seven fixed cascaded Direct Form I biquads (`s_post1..s_post7`), followed by `3.0f` output makeup gain.

5. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Bass`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clipper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 892 bytes / 223 floats)**:
  - `+0x000`: fixed 1st-order pre-filter denominator `s_pre4_a1`.
  - `+0x004..+0x008`: clipper interpolation history (`s_clip_cur/prev`).
  - `+0x00C..+0x038`: 6 knob target/current pairs (`Gain`, `Presence`, `Master`, `Bass`, `Middle`, `Treble`).
  - `+0x03C..+0x2D8`: coefficients and delay lines for `s_pre4` (1st-order), `s_tone` (3rd-order), and 13 biquads (`s_pre1`, `s_pre2`, `s_drive`, `s_pre5`, `s_pre6`, `s_pres`, `s_post1..s_post7`).
  - `+0x2DC..+0x378`: single 40-tap FIR decimation delay line (`s_aa_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kBogerXtRedMInv255 = 1.0f / 255.0f` (`PLUGIN+0x2D1C`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Bass`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.170971\text{ rad/sample}$ ($\approx 1.2\text{ kHz}$), $2Q = 1.414$
  - Clipper thresholds = `±0.6f`, knees = `-20.0f / -24.0f` (asymmetric)
  - Presence $\omega_1/2 = 0.06411414\text{ rad}$, $\omega_2/2 = 0.009260931\text{ rad}$ (zero-floor `0.01f`); output makeup gain = `3.0f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x0003251C`)
  - `pow3[256]` (`0x0003291C`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032D20`)

Source: [Boger_XT_Red_M.c](../../../Components/Effects/Decompiled/AMP/Boger_XT_Red_M.c)
