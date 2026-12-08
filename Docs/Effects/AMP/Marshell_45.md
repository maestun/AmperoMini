# Marshell 45

**Marshell 45** (`internal: Marshell45`) models a classic Marshall JTM45-style British tube amplifier (`AMP[14]`, `11300 B`).

The signal chain passes mono input (`data[i]`) through three fixed pre-shaping biquads, a `Volume`-scaled `1st`-order high-pass filter, and a fixed `1.5 kHz` `2nd`-order Butterworth low-pass biquad before driving two cascaded `4×` oversampled (`176.4 kHz`) exponential tube-saturation stages separated by a `3rd`-order passive `Bass`/`Middle`/`Treble` tone stack and each decimated via a `40`-tap `15 kHz` anti-aliasing FIR (`coeffAntiAliasing4x15k`). Post-power-stage shaping applies a `Presence` peaking EQ biquad (`~18.68 kHz`, `0 .. +22.7 dB`) and four fixed output-transformer/voicing biquads before `0.5 * Output` dual-mono scaling (`data[i]`, `data[i + 1]`).

Decompiled source: [Marshell_45.c](../../../Components/Effects/Decompiled/AMP/Marshell_45.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[14]` | `Marshell45` | 11300 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030F99` | `0x000313D5` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow3[knob[0]]` (`0.0 .. 1.0`) | Scales Stage 4 `1st`-order preamp HPF (`b = [v * 0.9994334, -v * 0.9994334]`) |
| `knob[1]` | **Presence** | `pow2[knob[1]]` (`0.0 .. 1.0`) | Drives Stage 9a Peaking EQ (`0 .. +22.7 dB` @ `~18.68 kHz`, `Q = 0.15`) |
| `knob[2]` | **Output** | `(float)knob[2] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Linear master output level (`* 0.5f * s_out_cur`) |
| `knob[3]` | **Bass** | `pow3[knob[3]]` (`0.0 .. 1.0`) | Controls Stage 7 `3rd`-order tone-stack IIR low-band response |
| `knob[4]` | **Middle** | `(float)knob[4] * 0.003921569f` (`0.0 .. 1.0`) | Controls Stage 7 `3rd`-order tone-stack IIR mid-band response |
| `knob[5]` | **Treble** | `(float)knob[5] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Controls Stage 7 `3rd`-order tone-stack IIR high-band response |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre-EQ BQ1..BQ3] ─► [Volume 1st-Order HPF] ─► [1.5 kHz Butterworth LPF] ─► [× 0.13]
                                                                                                │
                                                                                                ▼
                                                                                   [4× Linear Upsample]
                                                                                                │
                                                                                                ▼
                                                                                   [Exp Clipper 1 (±40)]
                                                                                                │
                                                                                                ▼
                                                                                   [40-Tap 15kHz AA FIR 1]
                                                                                                │
                                                                                                ▼
                                                                [× 0.1] ─► [3rd-Order Tone Stack (B/M/T)]
                                                                                   │
                                                                                   ▼
                                                                          [4× Linear Upsample]
                                                                                   │
                                                                                   ▼
                                                                          [Fast-Exp Clipper 2 (±1.5)]
                                                                                   │
                                                                                   ▼
                                                                          [40-Tap 15kHz AA FIR 2]
                                                                                   │
                                                                                   ▼
data[i] (L), data[i+1] (R) ◄─── [× 0.5 * Output] ◄─── [Post-EQ BQ2..BQ5] ◄─── [Presence Peaking EQ]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Bypass**
   - `Output` (`s_out_cur`) and `Treble` (`s_treb_cur`) slew linearly toward their targets by `±0.0001f` per sample at the top of the sample loop.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.
   - Coefficient blocks for `Volume`, `Tone Stack` (`s_treb_cur != s_treb_target || s_bass_prev != s_bass_target || s_mid_prev != s_mid_target`), and `Presence` are recomputed lazily when their inputs change.

2. **Pre-Volume Fixed Biquad Cascade (Stages 1–3)**
   - Three fixed Direct Form I biquads (`a0 = 1.0`):
     - `Pre-EQ BQ1`: $b = [8.77729,\; -12.00028,\; 4.11549]$, $a = [1.0,\; -1.672773,\; 0.6729386]$
     - `Pre-EQ BQ2`: $b = [6.998212,\; 9.254746,\; 2.73506]$, $a = [1.0,\; -0.9045531,\; 0.1522906]$
     - `Pre-EQ BQ3`: $b = [11.6897,\; -12.00028,\; 0.3121885]$, $a = [1.0,\; 0.878456,\; 0.0216278]$

3. **Volume 1st-Order HPF (Stage 4)**
   - First-order DC-blocking / gain-scaling high-pass filter (`update_vol_coeffs`) driven by `v = pow3[knob[0]]`:
     $$y[n] = 0.9994334\,v\,(x[n] - x[n-1]) + 0.9988669\,y[n-1]$$

4. **Fixed 1.5 kHz Butterworth Low-Pass Biquad (Stage 5)**
   - Computed in `Marshell_45_init` via Audio EQ Cookbook LPF at `w0 = 0.2137138 rad` (`~1500 Hz` at `44.1 kHz`), `2Q = 1.414f` (`alpha = sin(w0) / 1.414f`):
     $$b = \left[\frac{1 - \cos\omega_0}{2},\; 1 - \cos\omega_0,\; \frac{1 - \cos\omega_0}{2}\right], \quad a = [1 + \alpha,\; -2\cos\omega_0,\; 1 - \alpha]$$

5. **First 4× Oversampled Exponential Clipper (Stage 6)**
   - Scales the LPF output by `0.13f`, linearly upsamples `4×` between `s_os1_x_prev` and `s_os1_x_cur`, and evaluates:
     $$f_1(u) = \begin{cases} 40.0, & u \ge 40.0 \\ -40.0, & u \le -40.0 \\ 40.0\,(1 - e^{-0.2|u|}), & 0 < u < 40.0 \\ -40.0\,(1 - e^{-0.2|u|}), & -40.0 < u \le 0 \end{cases}$$
   - Decimates with `coeffAntiAliasing4x15k[40]` (`s_aa1_buf[40]`) and scales by `0.1f`.

6. **3rd-Order Bass/Middle/Treble Tone Stack (Stage 7)**
   - Computes 4 numerator and 4 denominator coefficients (`update_tone_coeffs`, `sub_00031DEC`) from `b = s_bass_prev`, `m = s_mid_prev`, `t = s_treb_cur`, `b*m`, `b*t`, `m*t`, and `m^2`.

7. **Second 4× Oversampled Fast-Exp Clipper (Stage 8)**
   - Linearly upsamples `tone_y` by `4×` and evaluates a fast-exponential clipper (`exp(-7|u|)` approximated via 10 repeated squarings of `1 - 7|u|/1024`):
     $$f_2(u) = \begin{cases} 1.5, & u \ge 1.5 \\ -1.5, & u \le -1.5 \\ 1.5\,\left(1 - \left(1 - \frac{7|u|}{1024}\right)^{1024}\right), & 0 < u < 1.5 \\ -1.5\,\left(1 - \left(1 - \frac{7|u|}{1024}\right)^{1024}\right), & -1.5 < u \le 0 \end{cases}$$
   - Decimates with `coeffAntiAliasing4x15k[40]` (`s_aa2_buf[40]`).

8. **Presence Peaking EQ, Fixed Post-EQ Cascade & Output (Stages 9–10)**
   - **Presence (`p = pow2[knob[1]]`)**: Audio EQ Cookbook Peaking EQ (`sub_00032038`) at `w0 = 2.661164 rad` (`~18.68 kHz` at `44.1 kHz`), `Q = 0.15` (`alpha = sin(w0) / 0.3`), `A = 10^(p * 22.7 / 40)`:
     $$b = [1 + \alpha A,\; -2\cos\omega_0,\; 1 - \alpha A], \quad a = [1 + \alpha/A,\; -2\cos\omega_0,\; 1 - \alpha/A]$$
   - **Fixed Post-EQ Biquads 2–5 (`a0 = 1.0`)**:
     - `Post-EQ BQ2`: $b = [0.7043406,\; -1.177582,\; 0.4734121]$, $a = [1.0,\; -1.33811,\; 0.3537903]$
     - `Post-EQ BQ3`: $b = [1.136553,\; -1.177582,\; 0.0781216]$, $a = [1.0,\; -1.038368,\; 0.0397717]$
     - `Post-EQ BQ4`: $b = [1.177582,\; 0.0307937,\; 0.3011942]$, $a = [1.0,\; 0.7462798,\; 0.4583994]$
     - `Post-EQ BQ5`: $b = [1.177582,\; 0.6003372,\; 0.0830306]$, $a = [1.0,\; -0.2796038,\; 0.0102194]$
   - Multiplies by `0.5f * s_out_cur` and writes dual-mono samples to `data[i]` and `data[i + 1]`.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal `4×` oversampled clippers).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 880 bytes `0x000..0x36F`)**:
  - `+0x000..+0x040`: `s_vol_a1` (`-0.9988669f`), oversampling delay pairs (`s_os1_x_cur/prev`, `s_os2_x_cur/prev`), and parameter state.
  - `+0x044..+0x090`: Fixed denominator pairs `a[1..2]` for `Pre-EQ BQ1..3` and `Post-EQ BQ2..5`, plus `s_vol_b[2]`, `s_vol_x[2]`, `s_vol_y[2]`.
  - `+0x094..+0x0FC`: `Pre-EQ BQ1..3` numerator coefficients and delay lines.
  - `+0x100..+0x12C`: Fixed `1.5 kHz` Butterworth LPF coefficients and delay lines.
  - `+0x130..+0x16C`: `Tone Stack` `3rd`-order IIR coefficients and delay lines.
  - `+0x170..+0x22C`: `Presence` biquad and `Post-EQ BQ2..5` numerator coefficients and delay lines.
  - `+0x230..+0x2CC`: `s_aa1_buf[40]` (`160` bytes) for Stage 6 `40`-tap AA decimation FIR.
  - `+0x2D0..+0x36C`: `s_aa2_buf[40]` (`160` bytes) for Stage 8 `40`-tap AA decimation FIR.
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x00032130`) — Presence knob curve
  - `pow3[256]` (`0x00032530`) — Volume and Bass knob curves
  - `coeffAntiAliasing4x15k[40]` (`0x00032934`) — 40-tap `4×` `15 kHz` anti-aliasing decimation FIR
