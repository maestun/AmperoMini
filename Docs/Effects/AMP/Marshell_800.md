# Marshell 800

**Marshell 800** models a Marshall JCM800 2203-style British high-gain amplifier. It passes the mono input through two fixed pre-filters, a dynamic **Gain**-dependent 3rd-order voicing filter (emulating bright-cap/gain-pot interaction), and a pre-clip biquad before feeding a `4×` (`176.4 kHz`) oversampled asymmetric exponential soft clipper (`+2.5` / `-3.0`) with `40`-tap anti-aliasing decimation, `0.65×` makeup scaling, a 3rd-order `Bass`/`Middle`/`Treble` tone stack, `Master` gain, and a `10 kHz` 2nd-order `Presence` peaking EQ.

Decompiled source: [Marshell_800.c](../../../Components/Effects/Decompiled/AMP/Marshell_800.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[25]` *(primary)* | `Marshell800` | 9584 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030DB1` | `0x00030FBD` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow2[knob[0]] * 0.99f` (`0.0 .. 0.99`), slewed `±0.0001f` / sample | Drives the 3rd-order Gain-dependent pre-clip voicing filter (`G`, `G²` polynomials) |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`), stepped on change | Boosts/shapes the post-master 2nd-order peaking EQ at `10 kHz` (`+3·P / 2` dB, `α = sin(ω₀)/0.6`) |
| `knob[2]` | **Master** | `knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Post-tone-stack output level (`* s_master_cur`) |
| `knob[3]` | **Bass** | `pow2[knob[3]]` (`0.0 .. 1.0`), stepped on change | Low-frequency control in the 3rd-order tone stack |
| `knob[4]` | **Middle** | `knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Mid-frequency control in the 3rd-order tone stack |
| `knob[5]` | **Treble** | `knob[5] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | High-frequency control in the 3rd-order tone stack |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre1 Biquad] ─► [Pre2 Biquad] ─► [Gain 3rd-Order Filter] ─► [Pre4 Biquad]
                                                                                   │
                                                                                   ▼
                                                                    [4× Linear Upsample (176.4 kHz)]
                                                                                   │
                                                                                   ▼
                                                                    [Asym Exp Clipper (+2.5 / -3.0)]
                                                                                   │
                                                                                   ▼
data[i] (L), data[i+1] (R) ◄─ [Presence Peak EQ] ◄─ [× Master] ◄─ [3rd-Order Tone Stack] ◄─ [× 0.65] ◄─ [40-Tap FIR Decim]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Updates**
   - `Gain`, `Master`, `Middle`, and `Treble` slew linearly by `±0.0001f` per sample (even when bypassed).
   - When `*moduleSwitch != 0`:
     - If `s_gain_cur != s_gain_target`, `update_gain_filter()` updates the Stage 3 3rd-order pre-filter.
     - If `Bass`, `Middle`, or `Treble` differs from its target, `Bass` snaps to target and `update_tone_stack()` updates the Stage 6 3rd-order tone stack.
     - If `Presence` differs from its target, `update_presence_filter()` updates Stage 8.

2. **Preamp Voicing & Gain-Dependent Filter (Stages 1–4)**
   - **Pre1** (normalized DF-I biquad): $b = [4.277059,\; -8.406497,\; 4.130721]$, $a = [1,\; -1.920043,\; 0.9216857]$.
   - **Pre2** (normalized DF-I biquad): $b = [8.406497,\; 8.386827,\; 1.360231]$, $a = [1,\; 0.9281393,\; 0.1109842]$.
   - **Stage 3 (Gain-Dependent 3rd-Order Filter)**: Direct Form I 3rd-order IIR with quadratic polynomial coefficients in $G = \text{s\_gain\_cur}$.
   - **Pre4** (unnormalized DF-I biquad): $b = [1.009,\; -1.9998,\; 0.991]$, $a = [1.0051,\; -1.9998,\; 0.9949]$.

3. **4× Oversampled Asymmetric Waveshaper & Decimator (Stage 5)**
   - Linearly interpolates 4 sub-samples from `s_ws_x_prev` to `x_cur` at `176.4 kHz`.
   - Asymmetric exponential soft clipper with steep knee (`15.0` slope factor):
     $$y = \begin{cases} 2.5, & u \ge 2.5 \\ -3.0, & u \le -3.0 \\ 2.5\left(1 - \left(1 - \frac{15|u|}{1024}\right)^{1024}\right), & 0 < u < 2.5 \\ -3.0\left(1 - \left(1 - \frac{15|u|}{1024}\right)^{1024}\right), & -3.0 < u \le 0 \end{cases}$$
   - Decimates via the 40-tap FIR `coeffAntiAliasing4x15k[40]` and multiplies by `0.65f`.

4. **3rd-Order Tone Stack, Master & Presence (Stages 6–8)**
   - **Tone Stack**: 3rd-order Direct Form I IIR parameterized by `(Bass, Middle, Treble)`.
   - **Master Gain**: Scales directly by `s_master_cur`.
   - **Presence Peaking EQ**: Unnormalized RBJ-style peaking EQ at $\omega_0 = 1.424759\text{ rad}$ ($f_c \approx 10.0\text{ kHz}$), $A = 10^{3 P / 40}$, $\alpha = \sin(\omega_0) / 0.6$.

5. **Stereo Handling & Bypass**
   - Processes mono left input (`data[i]`) and writes dual-mono output to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through; `bypassType` ignored).

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`176400.0f` Hz internal 4× waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 528 bytes `0x000..0x20F`)**:
  - `+0x000..+0x034`: Oversampler input state and 6 knob target/current pairs.
  - `+0x038..+0x16C`: Filter coefficients and Direct Form I histories (`pre1`, `pre2`, `gain`, `pre4`, `tone`, `pres`).
  - `+0x170..+0x20C`: 40-float FIR anti-aliasing history buffer.
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Shared `global.c` Tables**:
  - `pow2[256]`, `coeffAntiAliasing4x15k[40]`.
