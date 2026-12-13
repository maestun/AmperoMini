# Marshell 50

**Marshell 50** (`Marshell50`) models a Marshall 50W JMP-style amplifier. The mono input passes through two fixed pre-emphasis biquads (scaled by `0.15`), a `Volume`-scaled 1st-order coupling high-pass filter, and an unnormalized pre-clip biquad before entering a `4×` oversampled (`176.4 kHz`) exponential preamp clipper (`±50.0`), a 3rd-order `Bass`/`Middle`/`Treble` passive Marshall tone stack, a `4×` oversampled power-amp soft clipper (`±2.0`), a `~13.0 kHz` `Presence` peaking EQ, and six fixed post-power-amp shaping biquads.

Decompiled source: [Marshell_50.c](../../../Components/Effects/Decompiled/AMP/Marshell_50.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[17]` | `Marshell50` | 11560 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F99` | `0x00031425` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow3[knob[0]]` (`0.0 .. 1.0`, `x^3` LUT), slewed `±0.0001f` / sample | Scales numerator coefficients of the 1st-order preamp coupling HPF (`s_vol_b[0..1]`) |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`, `x^2` LUT) | Controls gain (`0 .. +6.29 dB`) of the post-power-amp peaking EQ at `1.852186 rad` (`~13.0 kHz`) |
| `knob[2]` | **Output** | `(float)knob[2] * 0.003921569f` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | Post-filter master output level (`out = y_q6 * 0.8f * s_out_cur`) |
| `knob[3]` | **Bass** | `pow2[knob[3]]` (`0.0 .. 1.0`, `x^2` LUT) | Low-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[4]` | **Middle** | `(float)knob[4] * 0.003921569f` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | Mid-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[5]` | **Treble** | `(float)knob[5] * 0.003921569f` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | High-band parameter in the 3rd-order passive tone-stack IIR |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre Bq1] ─► [Pre Bq2 × 0.15] ─► [1st-Order Volume HPF] ─► [Pre LPF Bq*]
                                                                                │
                                                                                ▼
[3rd-Order B/M/T Tone Stack] ◄── [4× OS Exp Clipper 1 (±50) + AA FIR × 0.02] ───┘
            │
            ▼
[4× OS Soft Clipper 2 (±2.0) + AA FIR] ─► [Presence EQ] ─► [Post Bq1..6] ─► [× 0.8 × Output] ─► L/R
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Lazy Coefficient Updates**
   - `Volume` (`s_vol_cur`), `Output` (`s_out_cur`), `Middle` (`s_mid_cur`), and `Treble` (`s_treble_cur`) are slewed every frame (including when bypassed) by `±0.0001f` per sample.
   - `s_vol_b` / `s_vol_a`, `s_tone_b` / `s_tone_a`, and `s_pres_bq_b` / `s_pres_bq_a` are recomputed lazily whenever their governing parameter differs from its target.

2. **Preamp Shaping, Volume HPF & Pre-Clip Biquad**
   - **Pre Bq1** (normalized DF1): $b = [19.1691,\; -35.66908,\; 16.50056]$, $a = [1,\; -1.866086,\; 0.8661647]$
   - **Pre Bq2** (normalized DF1, scaled by `0.15f`): $b = [35.66908,\; 18.47732,\; 0.0007657]$, $a = [1,\; -0.0994939,\; 5\times 10^{-7}]$
   - **1st-Order Volume Coupling HPF** (`v = s_vol_cur`):
     $$y[n] = 0.9994849\,v \cdot x[n] - 0.9994849\,v \cdot x[n-1] + 0.9989698 \cdot y[n-1]$$
   - **Pre LPF Biquad** (unnormalized DF1): `init` computes a `1.5 kHz` (`0.2137138 rad`, $Q = 1 / 1.414$) RBJ 2nd-order low-pass filter into `s_pre_lpf_b` and `s_pre_lpf_a`, but `process` passes `s_pre_lpf_a = [1 + \alpha,\; -2\cos\omega,\; 1 - \alpha]$ for both numerator and denominator coefficients (`H(z) = 1` up to floating-point rounding).

3. **4× Oversampled Preamp Tube Clipper 1**
   - Linearly interpolates 4 sub-samples (`dx1 = (cur - prev) / 3.0f`).
   - Odd-symmetric exponential saturator clamped at $\pm 50.0$:
     $$f(u) = \begin{cases} \pm 50.0, & |u| \ge 50.0 \\ \operatorname{sgn}(u)\cdot 50.0\,(1 - e^{-0.3\,|u|}), & |u| < 50.0 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR and scaled by `0.02f`.

4. **3rd-Order Marshall Tone Stack (`sub_00031EE8`)**
   - Unnormalized 3rd-order DF1 IIR parameterized by `B = s_bass_cur`, `M = s_mid_cur`, `T = s_treble_cur` (`B`, `M`, `T`, `BM`, `BT`, `MT`, `M^2` terms in numerator; `B`, `M`, `BM`, `M^2` terms in denominator).

5. **4× Oversampled Power-Amp Soft Clipper 2**
   - Linearly interpolates 4 sub-samples (`dx2 = (cur - prev) / 3.0f`) and applies a 1024-power exponential approximation clamped at $\pm 2.0$:
     $$f(u) = \begin{cases} \pm 2.0, & |u| \ge 2.0 \\ \operatorname{sgn}(u)\cdot 2.0\,\left(1 - \left(1 - \frac{25}{1024}|u|\right)^{1024}\right), & |u| < 2.0 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR (unity gain).

6. **Presence EQ, Post-Power-Amp Biquads & Output**
   - **Presence (`sub_00032134`)**: RBJ peaking EQ at $\omega = 1.852186\text{ rad}$ ($\approx 13.0\text{ kHz}$), $\alpha = \sin\omega / 0.652$, $A = 10^{(6.29 \cdot p)/40}$ where $p = \text{pow2}[\text{knob}[1]]$.
   - **Post Biquads 1..6**: Six fixed normalized DF1 biquads:
     - **Post Bq1**: $b = [0.7842386,\; -1.228469,\; 0.4442597]$, $a = [1,\; -1.995556,\; 0.9958516]$
     - **Post Bq2**: $b = [0.6165967,\; -1.228469,\; 0.6120484]$, $a = [1,\; -1.443405,\; 0.4481079]$
     - **Post Bq3**: $b = [0.9167726,\; -1.228469,\; 0.3243508]$, $a = [1,\; -1.355995,\; 0.3614594]$
     - **Post Bq4**: $b = [1.228469,\; -0.1838129,\; 1.016758]$, $a = [1,\; -0.127902,\; 0.8375524]$
     - **Post Bq5**: $b = [0.8708184,\; -1.228469,\; 0.4889923]$, $a = [1,\; 1.068089,\; 0.4243044]$
     - **Post Bq6**: $b = [1.228469,\; 0.9576381,\; 0.0671688]$, $a = [1,\; -1.490216,\; 0.656683]$
   - **Output & Bypass**: Scaled by `0.8f * s_out_cur` and written dual-mono to `data[i]` and `data[i + 1]`. When `*moduleSwitch == 0`, smoothers continue to run while `data` passes through untouched (`bypassType` ignored).

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base (`176400.0f` Hz inside both 4× oversampled nonlinear stages).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 924 bytes `0x000..0x39B`)**:
  - `+0x000`: Volume 1st-order feedback coefficient (`s_vol_a`).
  - `+0x004..+0x010`: 4× oversampler histories (`s_os1_x_cur/prev`, `s_os2_x_cur/prev`).
  - `+0x014..+0x040`: Parameter targets and current values.
  - `+0x044..+0x098`: Normalized biquad denominator coefficients (`a1`, `a2`) and 1st-order Volume filter state.
  - `+0x09C..+0x258`: Preamp biquads, pre-clip LPF, 3rd-order tone stack, Presence EQ, and 6 post-power-amp biquads.
  - `+0x25C..+0x39B`: Dual 40-float AA FIR delay lines (`s_aa1_buf[40]`, `s_aa2_buf[40]`).
- **SDRAM (`0x81FC0000`)**: Unused.
- **Literal Constants**: `PLUGIN+0x2A2C` (`0.003921569f`, `1/255`), slew step `0.0001f`, pre-emphasis scale `0.15f`, clipper 1 decimation scale `0.02f`, output scale `0.8f`.
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x0003222C`): Presence and Bass curve.
  - `pow3[256]` (`0x0003262C`): Volume curve.
  - `coeffAntiAliasing4x15k[40]` (`0x00032A30`): 40-tap 15 kHz 4× decimation FIR.
