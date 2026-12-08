# Tweed Lux

**Tweed Lux** is a Fender Tweed Deluxe (5E3)-style vacuum-tube guitar amplifier model. It shapes the mono input signal through two cascaded fixed pre-emphasis biquads, a continuous polynomial `Tone` biquad, a pre-gain `Volume` stage driving a mid/presence shaping biquad pair, and a `2nd`-order critically damped envelope detector (`|y5|` smoothed over ~`2205` samples / `50 ms` to `-19 dB`). The resulting signal feeds a `4×` oversampled (`176.4 kHz`) envelope-modulated odd-symmetric exponential tube waveshaper with `40`-tap `15 kHz` anti-aliasing decimation (`coeffAntiAliasing4x15k`), followed by fixed `220×` makeup gain and linear `Output` scaling.

Decompiled source: [Tweed_Lux.c](../../../Components/Effects/Decompiled/AMP/Tweed_Lux.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[0]` *(primary)* | `TweedLux` | 13408 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00031729` | `0x00031A91` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow2_5[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Scales preamp drive after Tone biquad 3 and reduces waveshaper gain via `0.25f - 0.1f * vol` |
| `knob[1]` | **Tone** | `pow2_5[knob[1]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Recomputes quadratic polynomial coefficients for Stage 3 Tone biquad (`s_bq3_b`, `s_bq3_a`) |
| `knob[2]` | **Output** | `(float)knob[2] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Linear output level scaling after `220.0f` makeup gain |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 1.1] ─► [Pre-EQ BQ1] ─► [Pre-Tone BQ2] ─► [Tone BQ3 (knob[1])]
                                                                     │
                                                                     ▼
                                                           [× Volume (knob[0])]
                                                                     │
                                                                     ▼
                                             [Shaping BQ4] ─► [× 0.5] ─► [2 kHz Shelf BQ5]
                                                                               │
                                              ┌───────► [fabsf] ─► [Env LPF BQ6]│
                                              │                                │
                                              │                                ▼
                                              └──► [4× Linear Upsample + Exp Waveshaper]
                                                               │
                                                               ▼
                                                    [40-Tap 15kHz AA FIR]
                                                               │
                                                               ▼
data[i] (L), data[i+1] (R) ◄────── [× Output (knob[2])] ◄──── [× 220.0]
```

### Stage-by-Stage Breakdown

1. **Per-Frame & Per-Sample Parameter Smoothing**
   - At frame entry, `knob[0]` (`Volume`) and `knob[1]` (`Tone`) look up `pow2_5[256]`, and `knob[2]` (`Output`) scales linearly by `0.003921569f` (`1/255`).
   - Inside the stereo sample loop, `s_vol_cur`, `s_tone_cur`, and `s_out_cur` each ramp toward their targets by `±0.0001f` per sample (even when `*moduleSwitch == 0`).
   - Whenever `s_tone_cur` changes, Stage 3 Tone biquad (`s_bq3_b[3]`, `s_bq3_a[3]`) coefficients are recomputed from 2nd-order polynomials in `t = s_tone_cur` (with the secondary axis fixed at `p = 0.0f`).

2. **Pre-Emphasis & Tone Stack (Stages 1–3)**
   - Input `data[i]` is scaled by `1.1f` and filtered through two fixed normalized Direct Form I biquads (`s_bq1`, `s_bq2`) followed by the unnormalized Tone biquad `s_bq3` (divided by `s_bq3_a[0]`):
     - `BQ1`: $b = [7.446925,\; -7.592361,\; 0.1570642],\; a = [1.0,\; -1.079929,\; 0.0821246]$
     - `BQ2`: $b = [7.592361,\; 4.413637,\; 0.0030392],\; a = [1.0,\; 0.5455667,\; 0.0002494]$

3. **Preamp Volume, Shaping & Fixed Shelf (Stages 4–5)**
   - The Tone output is multiplied by `s_vol_cur` (`Volume`) and passed through fixed normalized biquad `BQ4`:
     - `BQ4`: $b = [0.9334035,\; -1.702086,\; 0.7691049],\; a = [1.0,\; -1.820797,\; 0.8228177]$
   - `y4 * 0.5f` passes through fixed `BQ5`, computed in `init` from bilinear shelf factors with $g_1 = 10^{0.65}$, $g_2 = 1.0$, and $\omega_0 = 0.2849517\text{ rad/sample}$ ($\approx 2\text{ kHz}$ at `44.1 kHz`).

4. **Envelope Follower (Stage 6)**
   - `fabsf(y5)` drives a 2nd-order critically damped LPF (`BQ6`) with pole $p = \exp(-\ln(9.0)/2205.0) \approx 0.999004$:
     $$b = [(1 - p)^2,\; 0,\; 0], \quad a = [1.0,\; -2p,\; p^2]$$

5. **4× Oversampled Envelope-Modulated Waveshaper & AA FIR (Stage 7)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `y5` (`dx = (y5 - s_os_x_prev) / 3.0f`).
   - Evaluates an odd-symmetric exponential saturator whose saturation slope increases with `env` and whose ceiling gently compresses with `Volume`:
     $$\text{gain} = 0.25 - 0.1\,\text{vol}, \quad k = 5.0 + 6.0\,\text{env}, \quad \text{norm} = \max\!\left(\frac{1}{1 + 3k},\; 0.04\right)$$
     $$w(u) = \begin{cases} \text{gain}\,(1 - e^{-k u})\,\text{norm}, & u > 0 \\ -\text{gain}\,(1 - e^{k u})\,\text{norm}, & u \le 0 \end{cases}$$
   - Pushes the 4 sub-samples into `s_aa_buf[40]` and decimates with `coeffAntiAliasing4x15k[40]`.

6. **Output Gain, Stereo Handling & Bypass (Stage 8)**
   - Multiplies decimated output by `220.0f * s_out_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Skips audio processing and leaves `data[i]` and `data[i + 1]` unmodified (while still advancing parameter slew); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 460 bytes `0x000..0x1CB`)**:
  - `+0x000..+0x01F`: Oversampling history (`s_os_x_cur/prev`) and slewed parameter targets/currents (`Volume`, `Tone`, `Output`).
  - `+0x020..+0x047`: Denominator coefficients (`s_bq1_a`, `s_bq2_a`, `s_bq4_a`, `s_bq5_a`, `s_bq6_a`).
  - `+0x048..+0x128`: Biquad coefficient and delay-line arrays for `BQ1`–`BQ6`.
  - `+0x12C..+0x1CB`: 40-tap anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used (`0x81FC0000` unreferenced).
- **Key Numeric Constants**:
  - `0.003921569f` (`1/255`), slew step `0.0001f` / sample
  - Pre-gain `1.1f`, inter-stage `0.5f`, post-makeup `220.0f`
  - Shelf parameters: `0.65f`, `0.2849517f` rad/sample
  - Envelope time constant: `exp(-log(9.0) / 2205.0)`
  - Waveshaper: `gain = 0.25f - 0.1f * vol`, `k = 5.0f + 6.0f * env`, `norm_min = 0.04f`
- **Shared `global.c` Tables**:
  - `pow2_5[256]` (embedded at `0x00032D20`): `Volume` and `Tone` taper curves.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00033124`): 40-tap `15 kHz` 4× decimation FIR coefficients.
