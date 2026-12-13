# Fryman B1

**Fryman B1** models the lower-gain **BE** (B1) overdrive channel of a Friedman BE-100 boutique British high-gain amplifier. It shapes the mono input with four fixed pre-clip biquads and a `3.5 kHz` 2nd-order Butterworth low-pass filter before applying `Gain` and a `4×` (`176.4 kHz`) oversampled asymmetric exponential soft clipper (`+3.0` / `-3.0`, slopes `1.5` / `1.2`) with `40`-tap anti-aliasing decimation. Post-clip processing cascades a 3rd-order `Bass`/`Middle`/`Treble`/`Master` tone stack, a `Presence`-modulated peaking EQ whose center frequency tracks `4543 - 1300 · Presence` Hz, and a 6-biquad (12th-order) power-amp voicing network.

Decompiled source: [Fryman_B1.c](../../../Components/Effects/Decompiled/AMP/Fryman_B1.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[26]` *(primary)* | `FrymanB1` | 12908 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030DB1` | `0x000312BD` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow2[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Pre-clipping drive gain applied after the `3.5 kHz` LPF |
| `knob[1]` | **Presence** | `pow1_5[knob[1]]` (`0.0 .. 1.0`), stepped on change | Controls both boost (`6.25·P / 2` dB) and cutoff (`4543 - 1300·P` Hz) of the Presence peaking EQ |
| `knob[2]` | **Master** | `knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Scales the numerator coefficients `b[0..3]` of the 3rd-order tone stack |
| `knob[3]` | **Bass** | `pow3[knob[3]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Low-frequency control in the 3rd-order tone stack |
| `knob[4]` | **Middle** | `knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Mid-frequency control in the 3rd-order tone stack |
| `knob[5]` | **Treble** | `knob[5] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | High-frequency control in the 3rd-order tone stack |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre1..Pre3 (norm)] ─► [Pre4 (unnorm, B1)] ─► [3.5 kHz LPF] ─► [× Gain]
                                                                                   │
                                                                                   ▼
                                                                    [4× Linear Upsample (176.4 kHz)]
                                                                                   │
                                                                                   ▼
                                                                    [Asym Exp Clipper (+3.0 / -3.0)]
                                                                                   │
                                                                                   ▼
data[i] (L), data[i+1] (R) ◄─ [Post1..Post6 Voicing] ◄─ [Presence EQ] ◄─ [Tone Stack (B/M/T/Master)] ◄─ [40-Tap FIR Decim]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Updates**
   - `Gain`, `Master`, `Bass`, `Middle`, and `Treble` all slew linearly by `±0.0001f` per sample (even when bypassed).
   - When `*moduleSwitch != 0`:
     - If any of `Treble`, `Bass`, `Middle`, or `Master` differs from its target, `update_tone_stack()` updates the 3rd-order tone stack.
     - If `Presence` differs from its target, `update_presence_filter()` updates the Presence peaking EQ.

2. **Preamp Voicing & Gain (Stages 1–5)**
   - **Pre1** (normalized DF-I): $b = [8.151379,\; -16.12848,\; 7.978319]$, $a = [1,\; -1.918033,\; 0.9204468]$.
   - **Pre2** (normalized DF-I): $b = [11.98623,\; -16.12848,\; 5.151795]$, $a = [1,\; -1.482054,\; 0.5490513]$.
   - **Pre3** (normalized DF-I): $b = [16.12848,\; 14.57254,\; 3.341721]$, $a = [1,\; 0.6005561,\; 0.0013756]$.
   - **Pre4** (unnormalized DF-I, B1 voicing): $b = [0.9296045,\; -1.805454,\; 0.8758492]$, $a = [0.9999999,\; -1.805339,\; 0.8055683]$.
   - **Pre5 LPF** (2nd-order Butterworth LPF at $\omega_0 = 0.4986655\text{ rad} \approx 3500\text{ Hz}$, $1/Q = 1.414$).
   - Multiplies by `s_gain_cur`.

3. **4× Oversampled Asymmetric Waveshaper & Decimator (Stage 6)**
   - Linearly interpolates 4 sub-samples from `s_ws_x_prev` to `x_cur` at `176.4 kHz`.
   - Asymmetric exponential clipper with positive slope `1.5` and negative slope `1.2`:
     $$y = \begin{cases} 3.0, & u \ge 3.0 \\ -3.0, & u \le -3.0 \\ 3.0\left(1 - \left(1 - \frac{1.5|u|}{1024}\right)^{1024}\right), & 0 < u < 3.0 \\ -3.0\left(1 - \left(1 - \frac{1.2|u|}{1024}\right)^{1024}\right), & -3.0 < u \le 0 \end{cases}$$
   - Decimates back to `44.1 kHz` with the 40-tap FIR `coeffAntiAliasing4x15k[40]`.

4. **Tone Stack, Presence & 6-Stage Post Voicing (Stages 7–9)**
   - **Tone Stack**: 3rd-order Direct Form I IIR (stored in 5-tap arrays with 5th tap `b[4] = a[4] = 0.0f`), where `s_master_cur` scales `b[0..3]` and `(Bass, Middle, Treble)` parameterize the polynomials.
   - **Presence Peaking EQ**: Variable-cutoff peaking EQ with $f_c = 4543.0 - 1300.0 \cdot P\text{ Hz}$ ($4543 \to 3243\text{ Hz}$), $A = 10^{6.25 P / 40}$, $\alpha = \sin(\omega_0) / 0.728$.
   - **Post1–Post6**: Six cascaded normalized DF-I biquads shaping the final power-amp/cabinet impedance curve.

5. **Stereo Handling & Bypass**
   - Processes mono left channel (`data[i]`) and writes dual-mono output to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through; `bypassType` ignored). Parameter smoothing still runs per sample.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`176400.0f` Hz internal 4× waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 836 bytes `0x000..0x343`)**:
  - `+0x000..+0x034`: Oversampler input state and 6 knob target/current pairs.
  - `+0x038..+0x2A0`: Coefficients and histories for `pre1..pre4`, `lpf`, `tone`, `pres`, and `post1..post6`.
  - `+0x2A4..+0x340`: 40-float FIR anti-aliasing history buffer.
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Shared `global.c` Tables**:
  - `pow1_5[256]`, `pow2[256]`, `pow3[256]`, `coeffAntiAliasing4x15k[40]`.
