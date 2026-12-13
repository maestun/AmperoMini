# Engle Saga 1

**Engle Saga 1** is an ENGL Savage 120 (Channel 1) high-gain guitar amplifier model. Its topology pairs an input voicing biquad, a `Gain`-dependent 3rd-order quadratic voicing filter (clamped at `g >= 0.3`), and a `2.5 kHz` 2nd-order Butterworth LPF with a `0.5 × Gain` pre-clipper drive feeding a `4×` oversampled (`176.4 kHz`) asymmetric exponential clipper (`-3.0` positive knee / `-2.8` negative knee, `±1.0` hard limits). Post-distortion shaping comprises a 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a `4.0 × Master` gain stage, a 2nd-order `Presence` high-shelf network (`-6..+6 dB` at `2 kHz`), and four fixed post-EQ voicing biquads.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[32]` *(primary)* | `EngleSaga1` | 10692 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031295` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Recomputes the 3rd-order pre-voicing filter (`s_drive`, clamped to `>= 0.3f`) and scales clipper input by `0.5f * g`. |
| `knob[1]` | `Presence` | `p = knob[1] / 255.0f` (`0.0..1.0`, clamped to `0.01f` if `0.0f`), lazy update (not slewed) | Controls the 2nd-order bilinear Presence high-shelf (`-6..+6 dB` at `2 kHz`, `s_pres`). |
| `knob[2]` | `Master` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Scales signal level after the Tone Stack (`tone_y * 4.0f * v`) before Presence and post-EQ. |
| `knob[3]` | `Bass` | `b = pow2[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), lazy update (not slewed) | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► Gain 3rd-Order Filter ─► 2.5 kHz Butterworth LPF ─► × (0.5 * Gain)
                                                                                     │
                                                                                     ▼
                                                4× Linear Upsample ─► Asym Exp Clipper (-3.0/-2.8) ─► 40-Tap FIR
                                                                                                         │
                                                                                                         ▼
                                                × (4.0 * Master) ◄─ 3rd-Order Tone Stack (B/M/T) ◄───────┘
                                                      │
                                                      ▼
                                                Presence High-Shelf ─► Post-EQ 1..4 ─┬─► data[i] (L)
                                                                                     └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning & Gain Voicing (`s_pre1`, `s_drive`, `s_pre2`)**
   - **Pre-EQ 1 (`s_pre1`)**: $b = [3776.153,\; -7508.197,\; 3732.237]$, $a = [1,\; -1.940287,\; 0.9413199]$.
   - **Gain 3rd-Order Filter (`s_drive`, `sub_00032074`)**: Recomputed while `s_gain_cur` is slewing, using $g = \max(\text{s\_gain\_cur},\; 0.3)$:
     - $b_0 = 0.5380433 g^2 - 0.5441436 g$, $b_1 = -0.526879 g^2 + 0.5206522 g$
     - $b_2 = -0.5380433 g^2 + 0.5438904 g$, $b_3 = 0.526879 g^2 - 0.5209054 g$
     - $a_0 = g^2 - 0.9947544 g - 0.01652161$, $a_1 = -1.871518 g^2 + 1.871956 g - 0.001895662$
     - $a_2 = 0.7658116 g^2 - 0.7710572 g + 0.01613695$, $a_3 = 0.1057066 g^2 - 0.1061443 g + 0.001511003$
     Applied in Direct Form I normalized by `a0`.
   - **Pre-EQ 2 (`s_pre2`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.3561896\text{ rad/sample}$ ($f_c \approx 2500\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.

2. **`4×` Oversampled Asymmetric Clipper & FIR Decimation**
   - Scales the LPF output by `0.5f * s_gain_cur` and linearly interpolates 4 sub-samples (`176.4 kHz`).
   - Applies hard-limited asymmetric exponential saturation ($e^{-k|u|} \approx (1 - k|u|/1024)^{1024}$ via 10 squarings):
     $$f(u) = \begin{cases} 1.0, & u \ge 1.0 \\ -1.0, & u \le -1.0 \\ 1.0 - (1 - 3.0|u|/1024)^{1024}, & 0 < u < 1.0 \\ (1 - 2.8|u|/1024)^{1024} - 1.0, & -1.0 < u \le 0 \end{cases}$$
   - Decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa_y[40]`).

3. **3rd-Order Interactive Tone Stack (`s_tone`) & Master Volume**
   - Recomputed via `sub_00031B8C` whenever `s_bass_cur != s_bass_target` or while `s_mid_cur` / `s_treb_cur` are slewing (`±0.0001f` per sample).
   - Evaluates polynomial terms in $(b, m, m^2, t, t^2)$ for `b0..b3` and `a0..a3` in Direct Form I normalized by `a0`.
   - Multiplies output by `4.0f * s_master_cur`.

4. **Presence High-Shelf & Four Post-EQ Biquads**
   - **Presence (`s_pres`, `sub_000321B0`)**: Recomputed when `knob[1]` changes (`p = knob[1] / 255.0f`, clamped to `0.01f` if zero). Computes $g_{\text{hi}} = 10^{(-6 + 12p)/20}$ (`-6..+6 dB` high shelf at `2000 Hz`, $\sin(0.1424759)$) and $g_{\text{lo}} = 10^0 = 1.0$ (`80 Hz`, $\sin(0.005699034)$), yielding a 2nd-order bilinear shelf/allpass biquad.
   - **Post-EQ 1..4**: Four fixed cascaded Direct Form I biquads (`s_post1..s_post4`, normalized $a_0 = 1$), written directly to dual-mono outputs.

5. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample slewing (`Gain`, `Master`, `Middle`, `Treble`) continues to run while audio frames pass through untouched; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clipper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 656 bytes / 164 floats)**:
  - `+0x000..+0x004`: clipper interpolation history (`s_clip_cur`, `s_clip_prev`).
  - `+0x008..+0x034`: 6 knob target/current pairs.
  - `+0x038..+0x1EC`: coefficients and delay lines for `s_drive` (3rd-order), `s_tone` (3rd-order), and 7 biquads (`s_pre1`, `s_pre2`, `s_pres`, `s_post1..s_post4`).
  - `+0x1F0..+0x28C`: 40-tap FIR decimation delay line (`s_aa_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kEngleSaga1Inv255 = 1.0f / 255.0f` (`PLUGIN+0x272C`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Middle`, `Treble`); `s_drive` gain floor = `0.3f`
  - Pre-LPF $\omega_0 = 0.3561896\text{ rad/sample}$ (`2.5 kHz`), $2Q = 1.414$
  - Presence $\omega_{\text{hi}}/2 = 0.1424759\text{ rad}$ (`2 kHz`), $\omega_{\text{lo}}/2 = 0.005699034\text{ rad}$ (`80 Hz`), `-6..+6 dB`
  - Pre-clipper scale = `0.5f * Gain`; clipper limits `+1.0f / -1.0f`, knees `-3.0f / -2.8f`; post-tone gain = `4.0f * Master`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x0003232C`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032730`)

Source: [Engle_Saga_1.c](../../../Components/Effects/Decompiled/AMP/Engle_Saga_1.c)
