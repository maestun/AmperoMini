# Rector Dual M

**Rector Dual M** is a Mesa/Boogie Dual Rectifier (Modern mode) high-gain guitar amplifier model. It pairs an input pre-voicing biquad, a slewed `Gain`-scaled 3rd-order gain-dependent drive filter, and a `2.5 kHz` 2nd-order Butterworth LPF with a dual-clipper topology: a first `4×` oversampled (`176.4 kHz`) symmetric preamp clipper (`±20.0`, `k = -1.5`, followed by `0.1×` attenuation), a 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a `0.8 × Master`-driven second `4×` oversampled symmetric power-amp clipper (`±3.0`, `k = -4.0`), a dual-frequency 2nd-order `Presence` shelving network, five fixed post-presence voicing biquads, and a `0.21×` output gain stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[43]` *(primary)* | `RectorDualM` | 11624 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x000312ED` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2_5[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Multiplies pre-EQ 1 output into the 3rd-order drive filter (`s_drive`) and updates its quadratic-in-`g` coefficients (with filter parameter clamped `g >= 0.3f`). |
| `knob[1]` | `Presence` | `p = knob[1] / 255.0f` (`0.0..1.0`), lazy update | Recomputes the 2nd-order dual-frequency bilinear Presence shelving network (`s_pres`, `sub_00032164`) when changed. |
| `knob[2]` | `Master` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Scales tone-stack output (`0.8f * v`) into the Stage 2 `4×` oversampled power-amp clipper (`s_clip2`). |
| `knob[3]` | `Bass` | `b = pow3[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), lazy update | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`, `sub_00031DDC`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► × Gain ─► 3rd-Order Drive Filter ─► 2.5 kHz Butterworth LPF
                                                                        │
                                                                        ▼
                                    4× Linear Upsample ─► Clipper 1 (±20, k=-1.5) ─► 40-Tap FIR ─► × 0.1
                                                                                                     │
                                                                                                     ▼
                                               3rd-Order Tone Stack (Bass/Mid/Treble) ◄──────────────┘
                                                           │
                                                           ▼
                                       × (0.8 * Master) ─► 4× Linear Upsample ─► Clipper 2 (±3, k=-4) ─► 40-Tap FIR
                                                                                                              │
                                                                                                              ▼
                                                           data[i] (L) ◄─┬─ × 0.21 ◄─ Post-EQ 1..5 ◄─ Presence ┘
                                                           data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Input Pre-Voicing, Gain-Dependent Drive Filter & `2.5 kHz` LPF (`s_pre1`, `s_drive`, `s_pre2`)**
   - **Pre-EQ 1 (`s_pre1`)**: Fixed Direct Form I biquad with $b = [3776.153,\; -7508.197,\; 3732.237]$, $a = [1,\; -1.940287,\; 0.9413199]$.
   - **Drive Filter (`s_drive`, `sub_00032028`)**: Multiplies `s_pre1` output by `s_gain_cur` and passes through a 3rd-order Direct Form I IIR whose coefficients are quadratic functions of $g_{\text{eff}} = \max(\text{s\_gain\_cur},\; 0.3)$ (recomputed whenever `s_gain_cur != s_gain_target` and during `init`):
     - $b_0 = 0.5380433\,g^2 - 0.5441436\,g$, $b_1 = -0.526879\,g^2 + 0.5206522\,g$, $b_2 = -0.5380433\,g^2 + 0.5438904\,g$, $b_3 = 0.526879\,g^2 - 0.5209054\,g$
     - $a_0 = g^2 - 0.9947544\,g - 0.01652161$, $a_1 = -1.871518\,g^2 + 1.871956\,g - 0.001895662$, $a_2 = 0.7658116\,g^2 - 0.7710572\,g + 0.01613695$, $a_3 = 0.1057066\,g^2 - 0.1061443\,g + 0.001511003$.
   - **Pre-EQ 2 (`s_pre2`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.3561896\text{ rad/sample}$ ($f_c \approx 2500\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0)/1.414$.

2. **Stage 1: `4×` Oversampled Preamp Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples ($176.4\text{ kHz}$) between `s_clip1_prev` and `s_clip1_cur` with step `(cur - prev) / 3.0f`.
   - Applies symmetric exponential-approximation saturation ($e^{-1.5|u|} \approx (1 - 1.5|u|/1024)^{1024}$ via 10 squarings):
     $$f_1(u) = \begin{cases} 20.0, & u \ge 20.0 \\ -20.0, & u \le -20.0 \\ 20.0 \big(1 - (1 - 1.5|u|/1024)^{1024}\big), & 0 < u < 20.0 \\ -20.0 \big(1 - (1 - 1.5|u|/1024)^{1024}\big), & -20.0 < u \le 0 \end{cases}$$
   - Decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa1_y`), then scales by `0.1f`.

3. **3rd-Order Interactive Tone Stack (`s_tone`, `sub_00031DDC`)**
   - Recomputed whenever `s_bass_cur != s_bass_target` or while `s_mid_cur` / `s_treble_cur` are slewing (`±0.0001f` per sample).
   - Evaluates bilinear-transformed passive tone-stack polynomials in $(b, m, t, bm, bt, mt, m^2)$ for `s_tone_b[0..3]` and `s_tone_a[0..3]` (Direct Form I normalized by `a0`).

4. **Stage 2: Master Volume & `4×` Oversampled Symmetric Power-Amp Clipper**
   - Scales tone-stack output by `0.8f * s_master_cur`, linearly interpolates 4 sub-samples, and applies harder symmetric saturation ($k = -4.0$ on both polarities):
     $$f_2(u) = \begin{cases} 3.0, & u \ge 3.0 \\ -3.0, & u \le -3.0 \\ 3.0 \big(1 - (1 - 4|u|/1024)^{1024}\big), & 0 < u < 3.0 \\ -3.0 \big(1 - (1 - 4|u|/1024)^{1024}\big), & -3.0 < u \le 0 \end{cases}$$
   - Decimates with `coeffAntiAliasing4x15k` (`s_aa2_y`).

5. **Presence, Five Post-EQ Biquads & Output Gain**
   - **Presence (`s_pres`, `sub_00032164`)**: Recomputed when `knob[1]` changes (`p = knob[1] / 255.0f`). Computes $A_{\text{hi}} = 10^{8p/20}$, $A_{\text{lo}} = 10^{-p/20}$, $\text{sw}_1 = \sin(0.07123793)$ ($\approx 500\text{ Hz}$), $\text{sw}_2 = \sin(0.007123793)$ ($\approx 50\text{ Hz}$), forming a 2nd-order dual-shelf bilinear biquad.
   - **Post-EQ 1..5**: Five fixed cascaded Direct Form I biquads (`s_post1..s_post5`), followed by `0.21f` output scaling.

6. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clippers).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 868 bytes / 217 floats)**:
  - `+0x000..+0x00C`: two clipper interpolation histories (`s_clip1_cur/prev`, `s_clip2_cur/prev`).
  - `+0x010..+0x03C`: 6 knob target/current pairs (`Gain`, `Presence`, `Master`, `Bass`, `Middle`, `Treble`).
  - `+0x040..+0x220`: coefficients and delay lines for `s_drive` (3rd-order), `s_tone` (3rd-order), and 8 biquads (`s_pre1`, `s_pre2`, `s_pres`, `s_post1..s_post5`).
  - `+0x224..+0x360`: two 40-tap FIR decimation delay lines (`s_aa1_y[40]`, `s_aa2_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kRectorDualMInv255 = 1.0f / 255.0f` (`PLUGIN+0x2AC0`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Middle`, `Treble`)
  - Drive filter `g` floor = `0.3f`; Pre-LPF $\omega_0 = 0.3561896\text{ rad/sample}$, $2Q = 1.414$
  - Stage 1 thresholds = `±20.0f`, knees = `-1.5f / -1.5f`, post-scale = `0.1f`
  - Stage 2 drive = `0.8f * Master`, thresholds = `±3.0f`, knees = `-4.0f / -4.0f`
  - Presence $\omega_1/2 = 0.07123793\text{ rad}$, $\omega_2/2 = 0.007123793\text{ rad}$; output gain = `0.21f`
- **Shared `global.c` Tables**:
  - `pow2_5[256]` (`0x000322C0`)
  - `pow3[256]` (`0x000326C0`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032AC4`)

Source: [Rector_Dual_M.c](../../../Components/Effects/Decompiled/AMP/Rector_Dual_M.c)
