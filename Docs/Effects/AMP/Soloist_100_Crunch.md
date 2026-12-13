# Soloist 100 Crunch

**Soloist 100 Crunch** models the Crunch channel of a Soldano SLO-100 high-gain tube amplifier. It cascades two fixed pre-gain voicing biquads, a `Gain` stage, a pre-clip shaping biquad, and a `4 kHz` 2nd-order Butterworth low-pass filter into a `4×` (`176.4 kHz`) oversampled symmetric exponential waveshaper with `40`-tap anti-aliasing decimation, followed by a 3rd-order `Bass`/`Middle`/`Treble` tone stack, `Master` scaling (`0.1 × Master`), and a 2nd-order `Presence` filter.

Decompiled source: [Soloist_100_Crunch.c](../../../Components/Effects/Decompiled/AMP/Soloist_100_Crunch.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[24]` *(primary)* | `Soloist100Crunch` | 11580 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x000311B1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow2_5[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Pre-clipping drive gain applied after Stage 2 |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`, clamped to `0.01f` if `0.0f`), stepped on change | Controls post-master 2nd-order Presence filter (`+3.2·P` dB / `-2.2·P` dB shelf factors at `166 Hz`) |
| `knob[2]` | **Master** | `knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Post-tone-stack output level (`× 0.1f * s_master_cur`) |
| `knob[3]` | **Bass** | `pow3[knob[3]]` (`0.0 .. 1.0`), stepped on change | Low-frequency control in the 3rd-order tone stack |
| `knob[4]` | **Middle** | `knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Mid-frequency control in the 3rd-order tone stack |
| `knob[5]` | **Treble** | `knob[5] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | High-frequency control in the 3rd-order tone stack |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre1 Biquad] ─► [Pre2 Biquad] ─► [× Gain] ─► [Pre3 Biquad] ─► [4 kHz LPF]
                                                                                     │
                                                                                     ▼
                                                                      [4× Linear Upsample (176.4 kHz)]
                                                                                     │
                                                                                     ▼
                                                                      [Symmetric Exp Clipper (±10.0)]
                                                                                     │
                                                                                     ▼
data[i] (L), data[i+1] (R) ◄─ [Presence Biquad] ◄─ [× 0.1 · Master] ◄─ [3rd-Order Tone Stack] ◄─ [40-Tap FIR Decim]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Updates**
   - At the start of `process`, `Gain`, `Master`, `Middle`, and `Treble` targets are loaded; inside the sample loop, those four parameters slew by `±0.0001f` per sample (even when bypassed).
   - When `*moduleSwitch != 0`: if `Bass`, `Middle`, or `Treble` differs from its target, `Bass` snaps to target and `update_tone_stack()` recomputes the 3rd-order tone stack coefficients. If `Presence` differs from its target, `update_presence_filter()` recomputes the Presence biquad.

2. **Preamp Voicing & Gain (Stages 1–4)**
   - **Pre1** (normalized DF-I biquad): $b = [11.72553,\; -23.04709,\; 11.32164]$, $a = [1,\; -1.8984,\; 0.9020029]$.
   - **Pre2** (normalized DF-I biquad): $b = [23.04709,\; 12.09514,\; 0.0080842]$, $a = [1,\; -0.1452924,\; 1.47\times 10^{-5}]$.
   - Multiplies by `s_gain_cur`.
   - **Pre3** (unnormalized DF-I biquad): $b = [1.0381,\; -1.9927,\; 0.9619]$, $a = [1.0957,\; -1.9927,\; 0.9043]$.
   - **Pre4 LPF** (2nd-order Butterworth LPF at $\omega_0 = 0.5699035\text{ rad} \approx 4000\text{ Hz}$, $1/Q = 1.414$).

3. **4× Oversampled Waveshaper & Anti-Aliasing Decimator (Stage 5)**
   - Linearly interpolates 4 sub-samples from `s_ws_x_prev` to `x_cur` at `176.4 kHz` ($x_{\text{prev}} + \frac{k}{3}(x_{\text{cur}} - x_{\text{prev}})$ for $k=0..3$).
   - Symmetric exponential soft clipper approximating $\pm 10\,(1 - e^{-3|u|})$ via repeated squaring:
     $$y = \operatorname{sgn}(u) \cdot 10 \left(1 - \left(1 - \frac{3|u|}{1024}\right)^{1024}\right), \quad \text{clamped to } [-10.0,\; +10.0]$$
   - Decimates back to `44.1 kHz` with the 40-tap symmetric FIR `coeffAntiAliasing4x15k[40]`.

4. **3rd-Order Tone Stack, Master & Presence (Stages 6–8)**
   - **Tone Stack**: 3rd-order Direct Form I IIR whose $b[0..3]$ and $a[0..3]$ coefficients are multilinear/quadratic/quartic polynomials of `(Bass, Middle, Treble)`.
   - **Master Gain**: Scales by `0.1f * s_master_cur`.
   - **Presence**: 2nd-order bilinear filter at $k = \tan(0.023650993\text{ rad})$ ($\approx 166\text{ Hz}$) combining gain terms $A_1 = 10^{3.2 P / 20}$ and $A_2 = 10^{-2.2 P / 20}$.

5. **Stereo Handling & Bypass**
   - Processes mono left channel (`data[i]`) and writes identical dual-mono output to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: True dry pass-through (`data[i]` and `data[i + 1]` unmodified; `bypassType` ignored). Parameter smoothing still runs per sample.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`176400.0f` Hz internal 4× waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 508 bytes `0x000..0x1FB`)**:
  - `+0x000..+0x034`: Oversampler input state and 6 knob target/current pairs.
  - `+0x038..+0x158`: Biquad and 3rd-order tone-stack coefficients and histories (`pre1`, `pre2`, `pre3`, `lpf`, `tone`, `pres`).
  - `+0x15C..+0x1F8`: 40-float FIR anti-aliasing history buffer.
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Shared `global.c` Tables**:
  - `pow2[256]`, `pow2_5[256]`, `pow3[256]`, `coeffAntiAliasing4x15k[40]`.
