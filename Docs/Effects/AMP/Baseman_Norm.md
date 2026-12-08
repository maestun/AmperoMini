# Baseman Norm

**Baseman Norm** is a Fender '59 Bassman (5F6-A) Normal-channel vacuum-tube guitar amplifier model. It conditions the mono input signal with `1.1×` pre-gain and two fixed pre-emphasis biquads, applies a `Volume`-controlled `1st`-order high-pass/shelf filter (the Normal-channel branch; the `2nd`-order Bright-channel filter path is compiled in but fixed off via `s_bright_flag = 0.0f`), and feeds a full `3rd`-order Fender-Marshall-Vox (FMV) `Bass` / `Middle` / `Treble` passive tone stack. A `10 ms` `2nd`-order critically damped envelope follower tracks `fabsf(y3)` to modulate the saturation slope of a `4×` oversampled (`176.4 kHz`) exponential tube waveshaper decimated by a `40`-tap `15 kHz` anti-aliasing FIR (`coeffAntiAliasing4x15k`), followed by a `Presence` peaking EQ in the post-waveshaper power-amp stage and `160×` makeup gain before linear `Output` scaling.

Decompiled source: [Baseman_Norm.c](../../../Components/Effects/Decompiled/AMP/Baseman_Norm.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[1]` *(primary)* | `BasemanNorm` | 16620 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00031889` | `0x00031BA1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow2[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Scales Stage 3 `Volume` 1st-order HPF gain (`b = { 0.9994334*v, -0.9994334*v }`) |
| `knob[1]` | **Presence** | `pow1_5[knob[1]]` (`0.0 .. 1.0`), direct update | Controls Stage 7 RBJ peaking EQ gain (`0 .. +22.7 dB` at `w0 = 2.661164 rad/sample`, `Q = 0.6`) |
| `knob[2]` | **Output** | `(float)knob[2] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Linear output level scaling after `160.0f` makeup gain |
| `knob[3]` | **Bass** | `s_pow3_5_table[knob[3]]` (`PLUGIN+0x397C`, `~(i/255)^3.5`, `0.0 .. 1.0`), direct update | Bass parameter in Stage 4 3rd-order FMV tone stack |
| `knob[4]` | **Middle** | `(float)knob[4] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Middle parameter in Stage 4 3rd-order FMV tone stack |
| `knob[5]` | **Treble** | `(float)knob[5] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Treble parameter in Stage 4 3rd-order FMV tone stack |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 1.1] ─► [Pre-EQ BQ1] ─► [Pre-EQ BQ2] ─► [Vol 1st-Order HPF (Norm)]
                                                                   │
                                                                   ▼
                                                     [3rd-Order FMV Tone Stack]
                                                                   │
                                              ┌───► [fabsf] ─► [Env LPF]
                                              │                    │
                                              │                    ▼
                                              └──► [4× Linear Upsample + Exp Waveshaper]
                                                                   │
                                                                   ▼
                                                        [40-Tap 15kHz AA FIR]
                                                                   │
                                                                   ▼
data[i] (L), data[i+1] (R) ◄─ [× Output] ◄─ [× 160.0] ◄─ [Presence Peaking EQ]
```

### Stage-by-Stage Breakdown

1. **Parameter Mapping & Smoothing**
   - `Volume`, `Output`, `Middle`, and `Treble` slew toward their targets by `±0.0001f` per sample (advancing even when `*moduleSwitch == 0`).
   - `Bass` (`s_pow3_5_table[knob[3]]`) and `Presence` (`pow1_5[knob[1]]`) update immediately when changed.

2. **Pre-Emphasis Biquads (Stages 1–2)**
   - Input `data[i]` is scaled by `1.1f` and filtered through two fixed normalized Direct Form I biquads:
     - `BQ1`: $b = [6.685557,\; -8.514306,\; 1.830792],\; a = [1.0,\; -1.304119,\; 0.3044809]$
     - `BQ2`: $b = [8.514306,\; 3.825159,\; 7.94\times 10^{-5}],\; a = [1.0,\; 0.3822168,\; 7.03\times 10^{-5}]$

3. **Volume Filter (Stage 3)**
   - `Baseman_Norm_process` forces `s_bright_flag = 0.0f`, selecting the 1st-order Normal-channel HPF:
     $$b = [0.9994334\,v,\; -0.9994334\,v], \quad a = [1.0,\; -0.9988669]$$
   - (The unused Bright-channel 2nd-order biquad coefficients at `AMP_RAM+0xBC..+0xD0` are still updated on `Volume` change.)

4. **3rd-Order FMV Tone Stack (Stage 4)**
   - Computes 4 numerator (`s_tone_b[0..3]`) and 4 denominator (`s_tone_a[0..3]`) coefficients as bilinear polynomials in `(Bass, Middle, Middle^2, Treble)` and applies a Direct Form I 3rd-order IIR filter (divided by `s_tone_a[0]`).

5. **Envelope Follower (Stage 5)**
   - `fabsf(y3)` drives a 2nd-order critically damped LPF (`s_env`) with pole $p = \exp(-\ln(9.0)/441.0) \approx 0.99503$:
     $$b = [(1 - p)^2,\; 0,\; 0], \quad a = [1.0,\; -2p,\; p^2]$$

6. **4× Oversampled Envelope-Modulated Waveshaper & AA FIR (Stage 6)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `y3` (`dx = (y3 - s_os_x_prev) / 3.0f`).
   - Evaluates the odd-symmetric exponential saturator:
     $$k = 1.4 + 2.0\,\text{env}, \quad \text{norm} = \max\!\left(\frac{1}{1 + 3k},\; 0.1\right)$$
     $$w(u) = \begin{cases} 0.15\,(1 - e^{-k u})\,\text{norm}, & u > 0 \\ -0.15\,(1 - e^{k u})\,\text{norm}, & u \le 0 \end{cases}$$
   - Pushes the 4 sub-samples into `s_aa_buf[40]` and decimates with `coeffAntiAliasing4x15k[40]`.

7. **Presence Peaking EQ, Output Gain & Bypass (Stages 7–8)**
   - Applies an RBJ peaking EQ at $\omega_0 = 2.661164\text{ rad/sample}$ ($\approx 18.68\text{ kHz}$ at `44.1 kHz`), $Q = 0.6$ (`alpha = sin(w0) / 1.2f`), $A = 10^{22.7 p / 40}$.
   - Multiplies by `160.0f * s_out_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 544 bytes `0x000..0x21F`)**:
  - `+0x000..+0x03B`: Oversampling history, slewed/direct parameter state, and `s_bright_flag`.
  - `+0x03C..+0x070`: Fixed denominator arrays (`s_bq1_a`, `s_bq2_a`, `s_env_a`) and Volume 1st-order filter (`s_vol_f1_*`).
  - `+0x074..+0x17F`: Coefficient and delay-line arrays for `BQ1`, `BQ2`, unused Bright `Volume` biquad, 3rd-order `Tone` stack, `Presence` biquad, and `Env` LPF.
  - `+0x180..+0x21F`: 40-tap anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used (`0x81FC0000` unreferenced).
- **Key Numeric Constants & Plugin-Local Tables**:
  - `0.003921569f` (`1/255`), slew step `0.0001f` / sample
  - Pre-gain `1.1f`, post-makeup `160.0f`
  - Envelope time constant: `exp(-log(9.0) / 441.0)`
  - Waveshaper: `k = 1.4f + 2.0f * env`, ceiling `0.15f`, `norm_min = 0.1f`
  - Presence EQ: `w0 = 2.661164f`, `2*Q = 1.2f`, `22.7f / 40.0f`
  - `s_pow3_5_table[256]` (`PLUGIN+0x397C`): 256-entry Bass taper LUT (`~(i/255)^3.5`)
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (embedded at `0x0003317C`): `Presence` taper curve.
  - `pow2[256]` (embedded at `0x0003357C`): `Volume` taper curve.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00033D80`): 40-tap `15 kHz` 4× decimation FIR coefficients.
