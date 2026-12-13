# Dizzle VH+ B

**Dizzle VH+ B** is a Diezel VH4 Channel 3/4 ("Blue+" high-gain boosted) guitar amplifier model. It combines an input pre-voicing biquad, a `Gain`-controlled 1st-order bright/HPF shelving filter, and a `1.5 kHz` 2nd-order Butterworth LPF driving a dual-clipper topology: a `0.6×`-scaled first `4×` oversampled (`176.4 kHz`) asymmetric preamp clipper (`±1.0`, `k = -6 / -7`), a 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a slewed `Master`-driven second `4×` oversampled asymmetric power-amp clipper (`±0.8`, `k = -1 / -0.8`), a 2nd-order bilinear `Presence` shelving network, six fixed post-presence voicing biquads, and a `15.0×` output makeup gain stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[44]` *(primary)* | `DizzleVHBPlus` | 11980 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031371` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), lazy update | Recomputes the 1st-order bright/HPF drive filter (`s_drive`) coefficients whenever `Gain` changes. |
| `knob[1]` | `Presence` | `p = pow2[knob[1]]` (`0.0..1.0`, shared `global.c` LUT; floored to `0.01f` when `0.0f`), lazy update | Recomputes the 2nd-order bilinear Presence shelving biquad (`s_pres`, `sub_00032284`) when changed. |
| `knob[2]` | `Master` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Scales tone-stack output into the Stage 2 `4×` oversampled asymmetric power-amp clipper (`s_clip2`). |
| `knob[3]` | `Bass` | `b = pow2_5[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), lazy update | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`, `sub_00031D9C`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► 1st-Order Gain Filter ─► 1.5 kHz Butterworth LPF ─► × 0.6
                                                                                 │
                                                                                 ▼
                                 4× Linear Upsample ─► Clipper 1 (±1, k=-6/-7) ─► 40-Tap FIR
                                                                                    │
                                                                                    ▼
                                           3rd-Order Tone Stack (Bass/Mid/Treble) ◄─┘
                                                       │
                                                       ▼
                                           × Master ─► 4× Linear Upsample ─► Clipper 2 (±0.8, k=-1/-0.8) ─► 40-Tap FIR
                                                                                                                │
                                                                                                                ▼
                                                       data[i] (L) ◄─┬─ × 15.0 ◄─ Post-EQ 1..6 ◄─ Presence ─────┘
                                                       data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Input Pre-Voicing, 1st-Order Gain Filter & `1.5 kHz` LPF (`s_pre1`, `s_drive`, `s_pre2`)**
   - **Pre-EQ 1 (`s_pre1`)**: Fixed Direct Form I biquad with $b = [1574.018,\; -3129.692,\; 1555.675]$, $a = [1,\; -1.987109,\; 0.9871238]$.
   - **1st-Order Drive Filter (`s_drive`)**: Recomputed lazily whenever `s_gain_cur != s_gain_target` (`g = pow2[knob[0]]`):
     $$H_{\text{drive}}(z) = \frac{0.4874397\,g\,(1 - z^{-1})}{(g + 0.4510531) + (-0.9497588\,g - 0.4068408)\,z^{-1}}$$
   - **Pre-EQ 2 (`s_pre2`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.2137138\text{ rad/sample}$ ($f_c \approx 1500\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0)/1.414$.

2. **Stage 1: `4×` Oversampled Preamp Clipper & FIR Decimation**
   - Scales `s_pre2` output by `0.6f`, linearly interpolates 4 sub-samples ($176.4\text{ kHz}$) between `s_clip1_prev` and `s_clip1_cur` with step `(cur - prev) / 3.0f`.
   - Applies asymmetric exponential-approximation saturation (10 squarings of $1 + k|u|/1024$):
     $$f_1(u) = \begin{cases} 1.0, & u \ge 1.0 \\ -1.0, & u \le -1.0 \\ 1 - (1 - 6|u|/1024)^{1024}, & 0 < u < 1.0 \\ -\big(1 - (1 - 7|u|/1024)^{1024}\big), & -1.0 < u \le 0 \end{cases}$$
   - Decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa1_y`).

3. **3rd-Order Interactive Tone Stack (`s_tone`, `sub_00031D9C`)**
   - Recomputed whenever `s_bass_cur != s_bass_target` or while `s_mid_cur` / `s_treble_cur` are slewing (`±0.0001f` per sample).
   - Evaluates bilinear-transformed passive tone-stack polynomials in $(b, m, t, m^2, t^2, bm, bt, mt, bt^2, mt^2, m^2t, m^2t^2, bmt, bmt^2)$ for `s_tone_b[0..3]` and `s_tone_a[0..3]` (Direct Form I normalized by `a0`).

4. **Stage 2: Master Volume & `4×` Oversampled Asymmetric Power-Amp Clipper**
   - Multiplies tone-stack output by `s_master_cur`, linearly interpolates 4 sub-samples, and applies:
     $$f_2(u) = \begin{cases} 0.8, & u \ge 0.8 \\ -0.8, & u \le -0.8 \\ 0.8 \big(1 - (1 - |u|/1024)^{1024}\big), & 0 < u < 0.8 \\ -0.8 \big(1 - (1 - 0.8|u|/1024)^{1024}\big), & -0.8 < u \le 0 \end{cases}$$
   - Decimates with `coeffAntiAliasing4x15k` (`s_aa2_y`).

5. **Presence, Six Post-EQ Biquads & Output Makeup Gain**
   - **Presence (`s_pres`, `sub_00032284`)**: Recomputed when `knob[1]` changes (`p = pow2[knob[1]]`, substituted with `0.01f` if `0.0f`). Computes $A_{\text{hi}} = 10^{4p/20}$, $A_{\text{lo}} = 10^{-2p/20}$, $\text{sw} = \sin(0.01424759)$ ($\approx 100\text{ Hz}$), forming a 2nd-order dual-shelf bilinear biquad.
   - **Post-EQ 1..6**: Six fixed cascaded Direct Form I biquads (`s_post1..s_post6`), followed by `15.0f` output makeup gain.

6. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Master`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clippers).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 880 bytes / 220 floats)**:
  - `+0x000..+0x00C`: two clipper interpolation histories (`s_clip1_cur/prev`, `s_clip2_cur/prev`).
  - `+0x010..+0x03C`: 6 knob target/current pairs (`Gain`, `Presence`, `Master`, `Bass`, `Middle`, `Treble`).
  - `+0x040..+0x22C`: coefficients and delay lines for `s_drive` (1st-order), `s_tone` (3rd-order), and 9 biquads (`s_pre1`, `s_pre2`, `s_pres`, `s_post1..s_post6`).
  - `+0x230..+0x36C`: two 40-tap FIR decimation delay lines (`s_aa1_y[40]`, `s_aa2_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kDizzleVhbPlusInv255 = 1.0f / 255.0f` (`PLUGIN+0x2BF8`)
  - Per-sample slew step = `0.0001f` (`Master`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.2137138\text{ rad/sample}$ ($\approx 1.5\text{ kHz}$), $2Q = 1.414$
  - Stage 1 drive = `0.6f`, thresholds = `±1.0f`, knees = `-6.0f / -7.0f`
  - Stage 2 drive = `1.0f * Master`, thresholds = `±0.8f`, knees = `-1.0f / -0.8f`
  - Presence $\omega/2 = 0.01424759\text{ rad}$ (zero-floor `0.01f`); output makeup gain = `15.0f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x000323F8`)
  - `pow2_5[256]` (`0x000327F8`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032BFC`)

Source: [Dizzle_VH_Plus_B.c](../../../Components/Effects/Decompiled/AMP/Dizzle_VH_Plus_B.c)
