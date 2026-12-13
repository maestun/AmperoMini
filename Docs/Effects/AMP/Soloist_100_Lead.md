# Soloist 100 Lead

**Soloist 100 Lead** models the Lead (Overdrive) channel of a Soldano SLO-100 high-gain tube amplifier. It cascades two fixed pre-gain voicing biquads, a 3rd-order `Gain`-dependent drive/bright shelving network, and a `1.5 kHz` 2nd-order Butterworth low-pass filter into a `4×` (`176.4 kHz`) oversampled symmetric exponential waveshaper with `40`-tap anti-aliasing decimation, followed by a 3rd-order `Bass`/`Middle`/`Treble` tone stack, `Master` scaling, a 2nd-order `Presence` filter, five fixed post-presence voicing biquads, and a `1.5×` output gain stage.

Decompiled source: [Soloist_100_Lead.c](../../../Components/Effects/Decompiled/AMP/Soloist_100_Lead.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[37]` *(primary)* | `Soloist100Lead` | 12388 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031335` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow2_5[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Recomputes the 3rd-order pre-clipping drive/bright filter (`s_drive`) before the `4×` clipper |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`, clamped to `0.01f` if `0.0f`), stepped on change | Controls post-master 2nd-order Presence filter (`+3.2·P` dB / `-2.2·P` dB shelf factors at `tan(0.02365099)`) |
| `knob[2]` | **Master** | `knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Post-tone-stack output level (`× s_master_cur`) |
| `knob[3]` | **Bass** | `pow3[knob[3]]` (`0.0 .. 1.0`), stepped on change | Low-frequency control in the 3rd-order tone stack |
| `knob[4]` | **Middle** | `knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Mid-frequency control in the 3rd-order tone stack |
| `knob[5]` | **Treble** | `knob[5] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | High-frequency control in the 3rd-order tone stack |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre1 Biquad] ─► [Pre2 Biquad] ─► [3rd-Order Gain Drive] ─► [1.5 kHz LPF]
                                                                                 │
                                                                                 ▼
                                                                  [4× Linear Upsample (176.4 kHz)]
                                                                                 │
                                                                                 ▼
                                                                  [Symmetric Exp Clipper (±1.5)]
                                                                                 │
                                                                                 ▼
data[i] (L), data[i+1] (R) ◄─ [× 1.5] ◄─ [Post1..Post5] ◄─ [Presence] ◄─ [× Master] ◄─ [Tone Stack] ◄─ [40-Tap FIR Decim]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Updates**
   - At the start of `process`, `Gain`, `Master`, `Middle`, and `Treble` targets are loaded; inside the sample loop, those four parameters slew by `±0.0001f` per sample (even when bypassed).
   - When `*moduleSwitch != 0`: if `s_gain_cur != s_gain_target` after slewing, `update_drive_filter()` recomputes `s_drive_b[0..3]` and `s_drive_a[0..3]`. If `Bass`, `Middle`, or `Treble` differs from its target, `Bass` snaps to target and `update_tone_stack()` recomputes the 3rd-order tone stack coefficients. If `Presence` differs from its target, `update_presence_filter()` recomputes the Presence biquad.

2. **Preamp Voicing & Drive Network (Stages 1–4)**
   - **Pre1** (normalized DF-I biquad): $b = [23.5281,\; -46.66475,\; 23.1382]$, $a = [1,\; -1.931029,\; 0.9325397]$.
   - **Pre2** (normalized DF-I biquad): $b = [46.66475,\; 27.02453,\; 0.961492]$, $a = [1,\; -0.667513,\; 0.1544478]$.
   - **Drive** (unnormalized 3rd-order DF-I IIR `s_drive`): $b[0..3]$ and $a[0..3]$ are quadratic polynomials of `g = s_gain_cur`.
   - **Pre4 LPF** (2nd-order Butterworth LPF at $\omega_0 = 0.2137138\text{ rad} \approx 1500\text{ Hz}$, $1/Q = 1.414$).

3. **4× Oversampled Waveshaper & Anti-Aliasing Decimator (Stage 5)**
   - Linearly interpolates 4 sub-samples from `s_ws_x_prev` to `x_cur` at `176.4 kHz` ($x_{\text{prev}} + \frac{k}{3}(x_{\text{cur}} - x_{\text{prev}})$ for $k=0..3$).
   - Symmetric exponential soft clipper approximating $\pm 1.5\,(1 - e^{-2.5|u|})$ via repeated squaring:
     $$y = \operatorname{sgn}(u) \cdot 1.5 \left(1 - \left(1 - \frac{2.5|u|}{1024}\right)^{1024}\right), \quad \text{clamped to } [-1.5,\; +1.5]$$
   - Decimates back to `44.1 kHz` with the 40-tap symmetric FIR `coeffAntiAliasing4x15k[40]`.

4. **3rd-Order Tone Stack, Master, Presence & Post-EQ (Stages 6–13)**
   - **Tone Stack**: 3rd-order Direct Form I IIR whose numerator $b[0..3]$ is a multilinear/quadratic polynomial of `(Bass, Middle, Treble)` and denominator $a[0..3]$ depends on `(Bass, Middle, Middle^2, Bass·Middle)`.
   - **Master Gain**: Scales by `s_master_cur`.
   - **Presence**: 2nd-order bilinear filter at $k = \tan(0.02365099\text{ rad})$ combining gain terms $A_1 = 10^{3.2 P / 20}$ and $A_2 = 10^{-2.2 P / 20}$.
   - **Post1..Post5**: Five cascaded normalized DF-I biquads (`s_post1..s_post5`), followed by `× 1.5f` output scaling.

5. **Stereo Handling & Bypass**
   - Processes mono left channel (`data[i]`) and writes identical dual-mono output to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: True dry pass-through (`data[i]` and `data[i + 1]` unmodified; `bypassType` ignored). Parameter smoothing still runs per sample.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`176400.0f` Hz internal 4× waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 744 bytes `0x000..+0x2E7`)**:
  - `+0x000..+0x034`: Oversampler input state and 6 knob target/current pairs.
  - `+0x038..+0x074`: Normalized feedback `a[2]` coefficients for `pre1`, `pre2`, `pres`, `post1..post5`.
  - `+0x078..+0x244`: Biquad and 3rd-order IIR coefficients and histories (`pre1`, `pre2`, `drive`, `lpf`, `tone`, `pres`, `post1..post5`).
  - `+0x248..+0x2E4`: 40-float FIR anti-aliasing history buffer.
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x000321B8`), `pow2_5[256]` (`0x000325B8`), `pow3[256]` (`0x000329B8`), `coeffAntiAliasing4x15k[40]` (`0x00032DBC`), `d255` (`PLUGIN+0x2DB8` = `0.003921569f`).
