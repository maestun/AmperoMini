# Marshell 45 Jump

**Marshell 45 Jump** models a classic Marshall JTM45 amplifier with its Normal and High-Treble (Bright) input channels jumpered in parallel. The mono input passes through three fixed pre-emphasis biquads before splitting into parallel Bright (3rd-order `Gain`-dependent shelving + two biquads) and Normal (`0.5 × Gain` 1st-order HPF + `1.5 kHz` LPF) paths, which sum into a `4×` oversampled (`176.4 kHz`) exponential preamp clipper, a 3rd-order `Bass`/`Middle`/`Treble` passive Marshall tone stack, a `4×` oversampled power-amp soft clipper, an `18.68 kHz` `Presence` peaking EQ, and four post-power-amp shaping biquads.

Decompiled source: [Marshell_45_Jump.c](../../../Components/Effects/Decompiled/AMP/Marshell_45_Jump.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[16]` *(primary)* | `Marshell45Jump` | 12396 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F99` | `0x000314A9` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow3[knob[0]]` (`0.0 .. 1.0`, `x^3` LUT); `0.5 * pow3[knob[0]]` for Normal channel | Drives Bright-channel 3rd-order gain network and Normal-channel 1st-order HPF gain |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`, `x^2` LUT) | Controls gain (`0 .. +22.7 dB`) of the post-power-amp peaking EQ at `2.661164 rad` (`~18.68 kHz`) |
| `knob[2]` | **Output** | `(float)knob[2] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | Post-filter master output level (`out = y_q4 * 0.5f * s_out_cur`) |
| `knob[3]` | **Bass** | `pow3[knob[3]]` (`0.0 .. 1.0`, `x^3` LUT) | Low-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[4]` | **Middle** | `(float)knob[4] * d255` (`0.0 .. 1.0` linear) | Mid-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[5]` | **Treble** | `(float)knob[5] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | High-band parameter in the 3rd-order passive tone-stack IIR |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre Biquad 1..3] ─┬─► [Bright: 3rd-Order Gain IIR ─► Bq1 ─► Bq2] ─┐
                                  │                                               ├─► (+) ─► [× 0.13]
                                  └─► [Normal: 1st-Order (0.5×Gain) ─► 1.5k LPF] ─┘           │
                                                                                              ▼
   ┌──────────────────────────────────────────────────────────────────────────────────────────┘
   ▼
[4× OS Exp Clipper 1 (±40) + 40-Tap AA FIR × 0.1] ─► [3rd-Order B/M/T Tone Stack]
                                                               │
                                                               ▼
data[i] (L), data[i+1] (R) ◄── [× 0.5 × Output] ◄── [Post Biquads 1..4] ◄── [Presence EQ] ◄── [4× OS Soft Clipper 2 (±1.5) + 40-Tap AA FIR]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Lazy Coefficient Updates**
   - `Output` (`s_out_cur`) and `Treble` (`s_treble_cur`) are slewed every sample (including when bypassed) by `±0.0001f` per sample (`~226.8 ms` full sweep at `44.1 kHz`).
   - `Gain`, `Bass`/`Middle`/`Treble`, and `Presence` recompute their filter coefficients lazily whenever current values differ from targets.

2. **Input Pre-Emphasis Cascade (`s_pre_bq1` .. `s_pre_bq3`)**
   - Three fixed normalized Direct Form I biquads:
     - **Bq1**: $b = [8.77729,\; -12.00028,\; 4.11549]$, $a = [1,\; -1.672773,\; 0.6729386]$
     - **Bq2**: $b = [6.998212,\; 9.254746,\; 2.73506]$, $a = [1,\; -0.9045531,\; 0.1522906]$
     - **Bq3**: $b = [11.6897,\; -12.00028,\; 0.3121885]$, $a = [1,\; 0.878456,\; 0.0216278]$

3. **Jumpered Parallel Channels (Bright + Normal)**
   - **Bright Channel**:
     - Unnormalized 3rd-order `Gain` (`g = s_gain_cur`) network (`sub_00032110`) with $g^2$ and $g$ polynomial coefficients ($a_0 = g^2 - 0.9994331\,g - 0.1140099$), followed by two fixed biquads (`s_bright_bq1`, `s_bright_bq2`).
   - **Normal Channel**:
     - 1st-order DC-blocking/bright-less gain stage (`b = [0.9994334 * g_half, -0.9994334 * g_half]`, `a = [1, -0.9988669]` where $g_{\text{half}} = 0.5\,g$), followed by an RBJ 2nd-order LPF at $\omega = 0.2137138\text{ rad}$ ($\approx 1500\text{ Hz}$ at `44.1 kHz`, $\alpha = \sin\omega / 1.414$).
   - **Jumper Sum**: `s_os1_x_cur = (y_bright + y_norm) * 0.13f`.

4. **4× Oversampled Preamp Tube Clipper 1**
   - Linearly interpolates 4 sub-samples (`step = (cur - prev) / 3.0f`).
   - Odd-symmetric exponential saturator clamped at $\pm 40.0$:
     $$f(u) = \begin{cases} \pm 40.0, & |u| \ge 40.0 \\ \operatorname{sgn}(u)\cdot 40.0\,(1 - e^{-0.2\,|u|}), & |u| < 40.0 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR and scaled by `0.1f`.

5. **3rd-Order Marshall Tone Stack (`sub_00032218`)**
   - Unnormalized 3rd-order DF1 IIR parameterized by `B = s_bass_cur`, `M = s_mid_cur`, `T = s_treble_cur` (`B`, `M`, `T`, `BM`, `BT`, `MT`, `M^2` terms in numerator; `B`, `M`, `BM`, `M^2` terms in denominator).

6. **4× Oversampled Power-Amp Soft Clipper 2**
   - Linearly interpolates 4 sub-samples and applies a power-of-1024 approximation to $1 - e^{-7|u|}$ (via 10 successive squarings of $1 - \frac{7}{1024}|u|$), clamped at $\pm 1.5$:
     $$f(u) = \begin{cases} \pm 1.5, & |u| \ge 1.5 \\ \operatorname{sgn}(u)\cdot 1.5\,\left(1 - \left(1 - \frac{7}{1024}|u|\right)^{1024}\right), & |u| < 1.5 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR.

7. **Presence EQ, Post-Shaping Biquads & Output**
   - **Presence (`sub_00032464`)**: RBJ peaking EQ at $\omega = 2.661164\text{ rad}$ ($\approx 18.68\text{ kHz}$), $\alpha = \sin\omega / 0.3$, $A = 10^{(22.7 \cdot p)/40}$ where $p = \text{pow2}[\text{knob}[1]]$.
   - **Post Biquads 1..4**: Four fixed normalized DF1 biquads (`s_post_bq1` .. `s_post_bq4`).
   - **Output & Bypass**: Scaled by `0.5f * s_out_cur` and written dual-mono to `data[i]` and `data[i + 1]`. When `*moduleSwitch == 0`, smoothers continue to run while `data` is passed through untouched (`bypassType` ignored).

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base (`176400.0f` Hz inside both 4× oversampled nonlinear stages).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 1040 bytes `0x000..0x40F`)**:
  - `+0x000`: `s_norm_a1` (`-0.9988669f`).
  - `+0x004..+0x010`: 4× oversampler histories (`s_os1`, `s_os2`).
  - `+0x014..+0x048`: Parameter targets and current values.
  - `+0x04C..+0x0A8`: Normalized biquad denominator coefficients (`a1`, `a2`) and `s_norm_1st` state.
  - `+0x0AC..+0x2CC`: Biquad, 3rd-order Gain/Tone-stack, and Presence coefficients and histories.
  - `+0x2D0..+0x40C`: Dual 40-float AA FIR delay lines (`s_aa1_buf[40]`, `s_aa2_buf[40]`).
- **SDRAM (`0x81FC0000`)**: Unused.
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x0003255C`): Presence curve.
  - `pow3[256]` (`0x0003295C`): Gain and Bass curve.
  - `coeffAntiAliasing4x15k[40]` (`0x00032D60`): 40-tap 15 kHz 4× decimation FIR.
