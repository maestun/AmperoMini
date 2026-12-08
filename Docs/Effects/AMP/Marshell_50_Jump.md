# Marshell 50 Jump

**Marshell 50 Jump** models a Marshall 50W JMP-style amplifier with its Normal and High-Treble (Bright) channels jumpered in parallel. Unlike **Marshell 45 Jump** (which shares three input pre-emphasis biquads before splitting), **Marshell 50 Jump** splits immediately from the mono input into separate Normal (two fixed pre-emphasis biquads × `0.15` → `0.5 × Gain` 1st-order HPF → `1.5 kHz` LPF) and Bright (two fixed pre-emphasis biquads × `0.15` → `Gain`-scaled biquad → two unnormalized pre-clip shaping biquads) paths. The summed channels feed a `4×` oversampled (`176.4 kHz`) exponential preamp clipper (`±50.0`), a 3rd-order `Bass`/`Middle`/`Treble` tone stack, a `4×` oversampled power-amp soft clipper (`±2.0`), an `~13.0 kHz` `Presence` peaking EQ, and six fixed post-power-amp shaping biquads.

Decompiled source: [Marshell_50_Jump.c](../../../Components/Effects/Decompiled/AMP/Marshell_50_Jump.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[19]` *(primary)* | `Marshell50Jump` | 12860 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F99` | `0x0003162D` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow3[knob[0]]` (`0.0 .. 1.0`, `x^3` LUT), slewed `±0.0001f` / sample; `0.5 * pow3` for Normal channel | Scales Bright-channel gain biquad numerator and Normal-channel 1st-order HPF gain |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`, `x^2` LUT) | Controls gain (`0 .. +6.29 dB`) of the post-power-amp peaking EQ at `1.852186 rad` (`~13.0 kHz`) |
| `knob[2]` | **Output** | `(float)knob[2] * d255` (`0.0 .. 1.0` linear), snapped to target when active | Post-filter master output level (`out = y_q6 * 0.8f * s_out_cur`) |
| `knob[3]` | **Bass** | `pow2[knob[3]]` (`0.0 .. 1.0`, `x^2` LUT) | Low-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[4]` | **Middle** | `(float)knob[4] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | Mid-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[5]` | **Treble** | `(float)knob[5] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | High-band parameter in the 3rd-order passive tone-stack IIR |

## DSP Signal Flow & Algorithm

```text
                ┌─► [Normal: Pre Bq1..2 × 0.15 ─► 1st-Order (0.5×Gain) ─► 1.5k LPF] ─┐
data[i] (L) ────┤                                                                    ├─► (+)
                └─► [Bright: Pre Bq1..2 × 0.15 ─► Gain Bq ─► Pre Bq4..5 (unnorm)]   ─┘    │
                                                                                          ▼
   ┌──────────────────────────────────────────────────────────────────────────────────────┘
   ▼
[4× OS Exp Clipper 1 (±50) + AA FIR × 0.02] ─► [3rd-Order B/M/T Tone Stack]
                                                               │
                                                               ▼
data[i] (L), data[i+1] (R) ◄── [× 0.8 × Output] ◄── [Post Bq1..6] ◄── [Presence EQ] ◄── [4× OS Soft Clipper 2 (±2.0) + AA FIR]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Lazy Coefficient Updates**
   - `s_gain_half_cur`, `s_gain_cur`, `s_out_cur`, `s_mid_cur`, and `s_treble_cur` are ramped by `±0.0001f` per sample (even when bypassed). When `*moduleSwitch != 0`, `s_out_cur` snaps to `s_out_target` (`0x31856`).
   - `s_norm_1st`, `s_bright_gain`, `s_tone`, and `s_pres_bq` coefficients are recomputed lazily whenever their governing parameter differs from its target.

2. **Jumpered Parallel Channels (Normal + Bright)**
   - **Normal Channel**:
     - **Norm Bq1**: $b = [19.1691,\; -35.66908,\; 16.50056]$, $a = [1,\; -1.866086,\; 0.8661647]$
     - **Norm Bq2** (scaled by `0.15f`): $b = [35.66908,\; 18.47732,\; 0.0007657]$, $a = [1,\; -0.0994939,\; 5\times 10^{-7}]$
     - **1st-Order Gain HPF** ($g_{\text{half}} = s_{\text{gain\_half\_cur}}$): $b = [0.9994849\,g_{\text{half}},\; -0.9994849\,g_{\text{half}}]$, $a = [1,\; -0.9989698]$
     - **1.5 kHz LPF Biquad**: RBJ 2nd-order LPF at $\omega = 0.2137138\text{ rad}$ ($\approx 1500\text{ Hz}$ at `44.1 kHz`, $\alpha = \sin\omega / 1.414$).
   - **Bright Channel**:
     - **Bright Bq1**: $b = [18.51801,\; -36.77213,\; 18.25506]$, $a = [1,\; -1.963613,\; 0.9640702]$
     - **Bright Bq2** (scaled by `0.15f`): $b = [36.77213,\; 19.01352,\; 0.0151183]$, $a = [1,\; -0.1057833,\; 1.92\times 10^{-5}]$
     - **Bright Gain Bq** ($g = s_{\text{gain\_cur}}$): $b = [0.9948728\,g,\; -1.892606\,g,\; 0.8977333\,g]$, $a = [1,\; -1.892106,\; 0.8931068]$
     - **Bright Bq4** (unnormalized): $b = [4.8064,\; 0.5554,\; -2.8064]$, $a = [2.5154,\; 0.5554,\; -0.5154]$
     - **Bright Bq5** (unnormalized): $b = [1.017,\; -1.9992,\; 0.983]$, $a = [1.0239,\; -1.9992,\; 0.9761]$
   - **Jumper Sum**: `s_os1_x_cur = y_norm + y_bright`.

3. **4× Oversampled Preamp Tube Clipper 1**
   - Linearly interpolates 4 sub-samples (`step = (cur - prev) / 3.0f`), applies the odd-symmetric exponential saturator clamped at $\pm 50.0$:
     $$f(u) = \begin{cases} \pm 50.0, & |u| \ge 50.0 \\ \operatorname{sgn}(u)\cdot 50.0\,(1 - e^{-0.3\,|u|}), & |u| < 50.0 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR and scaled by `0.02f`.

4. **3rd-Order Marshall Tone Stack (`sub_000323D8`)**
   - Unnormalized 3rd-order DF1 IIR parameterized by `B = s_bass_cur`, `M = s_mid_cur`, `T = s_treble_cur` (shares the exact 50W JMP tone-stack coefficient set with `Marshell 50+`).

5. **4× Oversampled Power-Amp Soft Clipper 2**
   - Linearly interpolates 4 sub-samples and applies a 1024-power exponential approximation clamped at $\pm 2.0$:
     $$f(u) = \begin{cases} \pm 2.0, & |u| \ge 2.0 \\ \operatorname{sgn}(u)\cdot 2.0\,\left(1 - \left(1 - \frac{25}{1024}|u|\right)^{1024}\right), & |u| < 2.0 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR.

6. **Presence EQ, Post-Power-Amp Biquads & Output**
   - **Presence (`sub_00032624`)**: RBJ peaking EQ at $\omega = 1.852186\text{ rad}$ ($\approx 13.0\text{ kHz}$), $\alpha = \sin\omega / 0.652$, $A = 10^{(6.29 \cdot p)/40}$ where $p = \text{pow2}[\text{knob}[1]]$.
   - **Post Biquads 1..6**: Six fixed normalized DF1 biquads (`s_post_bq1` .. `s_post_bq6`).
   - **Output & Bypass**: Scaled by `0.8f * s_out_cur` and written dual-mono to `data[i]` and `data[i + 1]`. When `*moduleSwitch == 0`, smoothers advance while `data` passes through untouched (`bypassType` ignored).

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base (`176400.0f` Hz inside both 4× oversampled nonlinear stages).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 1160 bytes `0x000..0x487`)**:
  - `+0x000`: `s_norm_a1` (`-0.9989698f`).
  - `+0x004..+0x010`: 4× oversampler histories (`s_os1`, `s_os2`).
  - `+0x014..+0x048`: Parameter targets and current values.
  - `+0x04C..+0x0B8`: Normalized biquad denominator coefficients (`a1`, `a2`) and `s_norm_1st` state.
  - `+0x0BC..+0x344`: Normal/Bright biquads, tone-stack, Presence, and post-shaping biquads.
  - `+0x348..+0x484`: Dual 40-float AA FIR delay lines (`s_aa1_buf[40]`, `s_aa2_buf[40]`).
- **SDRAM (`0x81FC0000`)**: Unused.
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x0003271C`): Presence and Bass curve.
  - `pow3[256]` (`0x00032B1C`): Gain curve.
  - `coeffAntiAliasing4x15k[40]` (`0x00032F20`): 40-tap 15 kHz 4× decimation FIR.
