# Marshell 50 / Marshell 50+

**Marshell 50** / **Marshell 50+** models a Marshall 50W JMP-style amplifier (single-channel Plexi / modded 50W Lead voicing). The mono input passes through two fixed pre-emphasis biquads (scaled by `0.15`), a `Volume`-scaled high-shelf/coupling biquad, and two unnormalized pre-clip shaping biquads before entering a `4×` oversampled (`176.4 kHz`) exponential preamp clipper (`±50.0`), a 3rd-order `Bass`/`Middle`/`Treble` passive Marshall tone stack, a `4×` oversampled power-amp soft clipper (`±2.0`), an `12.99 kHz` `Presence` peaking EQ, and six fixed post-power-amp shaping biquads.

> [!NOTE]
> Both `AMP[17]` (`Marshell50`, 11560 B) and `AMP[18]` (`Marshell50Plus`, 11776 B) map to ID `Marshell_50` in the annotated dataset. The decompiled source and DTCM/ITCM addresses documented below correspond directly to `AMP_Marshell_50.annotated.asm` (`AMP[18]` `Marshell50Plus`).

Decompiled source: [Marshell_50_Plus.c](../../../Components/Effects/Decompiled/AMP/Marshell_50_Plus.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[17]` | `Marshell50` | 11560 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F99` | `0x00031425` |
| `AMP[18]` *(annotated)* | `Marshell50Plus` | 11776 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F99` | `0x00031485` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow3[knob[0]]` (`0.0 .. 1.0`, `x^3` LUT), slewed `±0.0001f` / sample | Scales numerator coefficients of the preamp gain biquad (`s_pre_gain`) |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`, `x^2` LUT) | Controls gain (`0 .. +6.29 dB`) of the post-power-amp peaking EQ at `1.852186 rad` (`~13.0 kHz`) |
| `knob[2]` | **Output** | `(float)knob[2] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | Post-filter master output level (`out = y_q6 * 0.8f * s_out_cur`) |
| `knob[3]` | **Bass** | `pow2[knob[3]]` (`0.0 .. 1.0`, `x^2` LUT) | Low-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[4]` | **Middle** | `(float)knob[4] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | Mid-band parameter in the 3rd-order passive tone-stack IIR |
| `knob[5]` | **Treble** | `(float)knob[5] * d255` (`0.0 .. 1.0` linear), slewed `±0.0001f` / sample | High-band parameter in the 3rd-order passive tone-stack IIR |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre Bq1] ─► [Pre Bq2 × 0.15] ─► [Volume Bq] ─► [Pre Bq4..5 (unnorm)]
                                                                       │
                                                                       ▼
[3rd-Order B/M/T Tone Stack] ◄── [4× OS Exp Clipper 1 (±50) + AA FIR × 0.02]
            │
            ▼
[4× OS Soft Clipper 2 (±2.0) + AA FIR] ─► [Presence EQ] ─► [Post Bq1..6] ─► [× 0.8 × Output] ─► L/R
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Lazy Coefficient Updates**
   - `Volume` (`s_vol_cur`), `Output` (`s_out_cur`), `Middle` (`s_mid_cur`), and `Treble` (`s_treble_cur`) are slewed every sample (including when bypassed) by `±0.0001f` per sample.
   - `s_pre_gain`, `s_tone`, and `s_pres_bq` coefficients are recomputed lazily whenever their governing parameter differs from its target.

2. **Preamp Shaping & Gain Stage**
   - **Pre Bq1** (normalized DF1): $b = [18.51801,\; -36.77213,\; 18.25506]$, $a = [1,\; -1.963613,\; 0.9640702]$
   - **Pre Bq2** (normalized DF1, scaled by `0.15f`): $b = [36.77213,\; 19.01352,\; 0.0151183]$, $a = [1,\; -0.1057833,\; 1.92\times 10^{-5}]$
   - **Volume Gain Bq** (`v = s_vol_cur`): $b = [0.9948728\,v,\; -1.892606\,v,\; 0.8977333\,v]$, $a = [1,\; -1.892106,\; 0.8931068]$
   - **Pre Bq4** (unnormalized DF1): $b = [4.8064,\; 0.5554,\; -2.8064]$, $a = [2.5154,\; 0.5554,\; -0.5154]$
   - **Pre Bq5** (unnormalized DF1): $b = [1.017,\; -1.9992,\; 0.983]$, $a = [1.0239,\; -1.9992,\; 0.9761]$

3. **4× Oversampled Preamp Tube Clipper 1**
   - Linearly interpolates 4 sub-samples (`step = (cur - prev) / 3.0f`).
   - Odd-symmetric exponential saturator clamped at $\pm 50.0$:
     $$f(u) = \begin{cases} \pm 50.0, & |u| \ge 50.0 \\ \operatorname{sgn}(u)\cdot 50.0\,(1 - e^{-0.3\,|u|}), & |u| < 50.0 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR and scaled by `0.02f`.

4. **3rd-Order Marshall Tone Stack (`sub_00031FD0`)**
   - Unnormalized 3rd-order DF1 IIR parameterized by `B = s_bass_cur`, `M = s_mid_cur`, `T = s_treble_cur` (`B`, `M`, `T`, `BM`, `BT`, `MT`, `M^2` terms in numerator; `B`, `M`, `BM`, `M^2` terms in denominator).

5. **4× Oversampled Power-Amp Soft Clipper 2**
   - Linearly interpolates 4 sub-samples and applies a 1024-power exponential approximation clamped at $\pm 2.0$:
     $$f(u) = \begin{cases} \pm 2.0, & |u| \ge 2.0 \\ \operatorname{sgn}(u)\cdot 2.0\,\left(1 - \left(1 - \frac{25}{1024}|u|\right)^{1024}\right), & |u| < 2.0 \end{cases}$$
   - Decimated with the 40-tap `coeffAntiAliasing4x15k` FIR.

6. **Presence EQ, Post-Power-Amp Biquads & Output**
   - **Presence (`sub_0003221C`)**: RBJ peaking EQ at $\omega = 1.852186\text{ rad}$ ($\approx 13.0\text{ kHz}$), $\alpha = \sin\omega / 0.652$, $A = 10^{(6.29 \cdot p)/40}$ where $p = \text{pow2}[\text{knob}[1]]$.
   - **Post Biquads 1..6**: Six fixed normalized DF1 biquads (`s_post_bq1` .. `s_post_bq6`).
   - **Output & Bypass**: Scaled by `0.8f * s_out_cur` and written dual-mono to `data[i]` and `data[i + 1]`. When `*moduleSwitch == 0`, smoothers continue to run while `data` passes through untouched (`bypassType` ignored).

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base (`176400.0f` Hz inside both 4× oversampled nonlinear stages).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 988 bytes `0x000..0x3DB` for `AMP[18]`)**:
  - `+0x000..+0x00C`: 4× oversampler histories (`s_os1`, `s_os2`).
  - `+0x010..+0x03C`: Parameter targets and current values.
  - `+0x040..+0x084`: Normalized biquad denominator coefficients (`a1`, `a2`).
  - `+0x088..+0x298`: Biquad, tone-stack, and Presence coefficients and histories.
  - `+0x29C..+0x3D8`: Dual 40-float AA FIR delay lines (`s_aa1_buf[40]`, `s_aa2_buf[40]`).
- **SDRAM (`0x81FC0000`)**: Unused.
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x00032314` in `AMP[18]` / `0x0003222C` in `AMP[17]`): Presence and Bass curve.
  - `pow3[256]` (`0x00032714` in `AMP[18]` / `0x0003262C` in `AMP[17]`): Volume curve.
  - `coeffAntiAliasing4x15k[40]` (`0x00032B18` in `AMP[18]` / `0x00032A30` in `AMP[17]`): 40-tap 15 kHz 4× decimation FIR.
