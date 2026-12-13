# Engle Saga 2

**Engle Saga 2** models a modern German high-gain lead channel (based on the ENGL Savage 120 Lead channel). It processes the mono input through a high-gain input voicing biquad (`Pre1`), a `Gain`-dependent 3rd-order bright-cap/gain-pot IIR network (`Pre2`), and a `2.5 kHz` 2nd-order Butterworth low-pass filter before scaling by `0.5 · Gain` and driving a `4×` (`176.4 kHz`) oversampled asymmetric exponential soft clipper (`+1.0` / `-1.0`, slopes `3.0` / `2.8`) with `40`-tap anti-aliasing decimation. Post-clip processing cascades a 3rd-order `Bass`/`Middle`/`Treble` passive tone stack, `4.0 · Master` volume scaling, a 2-band shelving `Presence` filter (`80 Hz` fixed / `2 kHz` `-6..+6 dB`), four fixed power-amp voicing biquads, and a `0.65×` output trim.

Decompiled source: [Engle_Saga_2.c](../../../Components/Effects/Decompiled/AMP/Engle_Saga_2.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[33]` *(primary)* | `EngleSaga2` | 10724 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031295` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow2[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Parameterizes the 3rd-order `Pre2` gain-pot/bright-cap IIR (clamped to `g >= 0.3f`) and scales pre-clip drive by `0.5f * Gain` |
| `knob[1]` | **Presence** | `knob[1] * d255` (`0.0 .. 1.0`), stepped on change (`0.0f` clamped to `0.01f`) | Sets high-shelf gain `-6.0 + 12.0 * P` dB at `2000 Hz` in the 2-band shelving Presence EQ |
| `knob[2]` | **Master** | `knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Post-tone-stack linear gain (`4.0f * Master`) before the Presence stage |
| `knob[3]` | **Bass** | `pow2[knob[3]]` (`0.0 .. 1.0`), stepped on change | Low-frequency control in the 3rd-order tone stack |
| `knob[4]` | **Middle** | `knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Mid-frequency control in the 3rd-order tone stack |
| `knob[5]` | **Treble** | `knob[5] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | High-frequency control in the 3rd-order tone stack |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre1 (norm biquad)] ─► [Pre2 (3rd-order Gain IIR)] ─► [2.5 kHz LPF] ─► [× 0.5 · Gain]
                                                                                              │
                                                                                              ▼
                                                                               [4× Linear Upsample (176.4 kHz)]
                                                                                              │
                                                                                              ▼
                                                                               [Asym Exp Clipper (+1.0 / -1.0)]
                                                                                              │
                                                                                              ▼
data[i] (L), data[i+1] (R) ◄─ [× 0.65] ◄─ [Post1..Post4] ◄─ [Presence Shelf] ◄─ [× 4 · Master] ◄─ [Tone Stack] ◄─ [40-Tap FIR Decim]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Updates**
   - `Gain`, `Master`, `Middle`, and `Treble` slew linearly by `±0.0001f` per sample (even while bypassed). `Bass` and `Presence` step directly on change.
   - When `*moduleSwitch != 0`:
     - If `s_gain_cur != s_gain_target`, `update_pre_gain_filter(s_gain_cur)` recomputes `Pre2` using $g = \max(\text{Gain}, 0.3)$.
     - If `Treble`, `Bass`, or `Middle` differs from its target, `s_bass_cur` snaps to `s_bass_target` and `update_tone_stack()` updates the 3rd-order tone stack.
     - If `Presence` differs from its target, `s_pres_cur` snaps to `s_pres_target` and `update_presence_filter()` updates the Presence shelf.

2. **Preamp Voicing & Gain (Stages 1–4)**
   - **Pre1** (normalized DF-I high-gain voicing biquad, ~`+49 dB` at `50 Hz` rising to `+71.7 dB` above `1 kHz`):
     $b = [3776.153,\; -7508.197,\; 3732.237]$, $a = [1,\; -1.940287,\; 0.9413199]$.
   - **Pre2** (unnormalized 3rd-order DF-I IIR modeling a bright-cap/gain-pot network with quadratic $g, g^2$ polynomials for $b_0..b_3$ and $a_0..a_3$, clamped at $g \ge 0.3$).
   - **Pre3 LPF** (unnormalized 2nd-order Butterworth LPF at $\omega_0 = 0.3561896\text{ rad} \approx 2500\text{ Hz}$, $1/Q = 1.414$).
   - Scales signal by `0.5f * s_gain_cur`.

3. **4× Oversampled Asymmetric Waveshaper & Decimator (Stage 5)**
   - Linearly interpolates 4 sub-samples from `s_ws_x_prev` to `x_cur` at `176.4 kHz`.
   - Asymmetric exponential clipper with rails `±1.0`, positive slope `3.0`, and negative slope `2.8`:
     $$y = \begin{cases} 1.0, & u \ge 1.0 \\ -1.0, & u \le -1.0 \\ 1 - \left(1 - \frac{3.0|u|}{1024}\right)^{1024}, & 0 < u < 1.0 \\ \left(1 - \frac{2.8|u|}{1024}\right)^{1024} - 1, & -1.0 < u \le 0 \end{cases}$$
   - Decimates back to `44.1 kHz` with the 40-tap FIR `coeffAntiAliasing4x15k[40]`.

4. **Tone Stack, Master, Presence & 4-Stage Post Voicing (Stages 6–10)**
   - **Tone Stack**: Unnormalized 3rd-order Direct Form I IIR parameterized by `(Bass, Middle, Treble)` (passive FMV-style topology with DC zero $\sum b_k = 0$).
   - **Master Gain**: Multiplies tone-stack output by `4.0f * s_master_cur`.
   - **Presence Shelf**: Normalized 2nd-order 2-band Regalia-Mitra / Baxandall shelving EQ pre-warped via $\tan(\pi f / f_s)$ with low shelf fixed at $f_L = 80\text{ Hz}$ ($g_L = 10^0 = 1.0$) and high shelf at $f_H = 2000\text{ Hz}$ ($g_H = 10^{(12P - 6)/20}$, $-6\text{ dB}$ to $+6\text{ dB}$; $P = 0$ clamped to $0.01$).
   - **Post1–Post4**: Four cascaded normalized DF-I power-amp/impedance voicing biquads:
     - `Post1`: $b = [0.741546,\; -1.459206,\; 0.7183042]$, $a = [1,\; -1.985231,\; 0.9854355]$.
     - `Post2`: $b = [0.933745,\; -1.459206,\; 0.5279854]$, $a = [1,\; 0.0592442,\; 0.1982725]$.
     - `Post3`: $b = [1.459206,\; -0.0183626,\; 0.0001162]$, $a = [1,\; -1.426184,\; 0.4441453]$.
     - `Post4`: $b = [1.370594,\; 1.459206,\; 0.3519017]$, $a = [1,\; 1.187089,\; 0.4799929]$.
   - **Output Trim**: Final scale by `0.65f`.

5. **Stereo Handling & Bypass**
   - Processes mono left channel (`data[i]`) and writes dual-mono output to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through; `bypassType` ignored). Parameter smoothing still runs per sample.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`176400.0f` Hz internal 4× waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 656 bytes `0x000..0x28F`)**:
  - `+0x000..+0x034`: Oversampler input state (`+0x00..+0x04`) and 6 knob target/current pairs (`+0x08..+0x34`).
  - `+0x038..+0x064`: Normalized feedback coefficients for `pre1`, `pres`, and `post1..post4`.
  - `+0x068..+0x1EC`: Coefficients and histories for `pre1`, `pre2`, `lpf`, `tone`, `pres`, and `post1..post4`.
  - `+0x1F0..+0x28C`: 40-float FIR anti-aliasing history buffer.
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Shared `global.c` Tables**:
  - `pow2[256]`, `coeffAntiAliasing4x15k[40]`.
