# Voxy 30HW Norm

**Voxy 30HW Norm** is a Vox AC30 Hand-Wired Normal-channel Class-A tube guitar amplifier model. It processes the mono input signal through `1.1×` pre-gain and two fixed pre-emphasis biquads into a switchable `Volume` / `Bright`-cap filter (`1st`-order HPF when `Bright = 0`, `2nd`-order bright-cap biquad when `Bright != 0`). After `Master` scaling, a `Tone Cut` `2 kHz` shelving biquad shapes the signal ahead of a `10 ms` `2nd`-order critically damped envelope follower (`|y_tc|`) and a `4×` oversampled (`176.4 kHz`) envelope-modulated exponential tube waveshaper decimated with a `40`-tap `15 kHz` anti-aliasing FIR (`coeffAntiAliasing4x15k`). Post-distortion shaping pairs a second `Tone Cut` `10 kHz` RBJ peaking cut with three fixed voicing biquads and `50×` output makeup gain.

Decompiled source: [Voxy_30HW_Norm.c](../../../Components/Effects/Decompiled/AMP/Voxy_30HW_Norm.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[3]` *(primary)* | `Voxy30HWNorm` | 16016 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00031A09` | `0x00031DED` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow2[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Parameterizes Stage 3 `Volume` 1st-order HPF (`Bright = 0`) or 2nd-order bright-cap biquad (`Bright != 0`) |
| `knob[1]` | **Tone Cut** | `pow3[knob[1]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Simultaneously adjusts Stage 4 `2 kHz` shelf (`+15 .. -35 dB`) and Stage 7 `10 kHz` RBJ peaking cut (`0 .. -13 dB`) |
| `knob[2]` | **Master** | `(float)knob[2] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Scales signal level after Stage 3 `Volume` and before Stage 4 `Tone Cut` shelf & waveshaper |
| `knob[3]` | **Bright** | `(float)knob[3]` (`0.0f` Off / `!= 0.0f` On), direct | Selects between the 1st-order `Volume` HPF (`0`) and 2nd-order bright-cap biquad (`!= 0`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 1.1] ─► [BQ1] ─► [BQ2] ─► [Bright == 0 ? 1st-Order Vol : 2nd-Order Bright]
                                                               │
                                                               ▼
                                             [× Master] ─► [Tone Cut 2 kHz Shelf]
                                                               │
                                         ┌────► [fabsf] ─► [Env LPF]
                                         │                     │
                                         │                     ▼
                                         └──► [4× Linear Upsample + Exp Waveshaper]
                                                               │
                                                               ▼
                                                    [40-Tap 15kHz AA FIR]
                                                               │
                                                               ▼
data[i] (L), data[i+1] (R) ◄─ [× 50.0] ◄─ [BQ5] ◄─ [BQ4] ◄─ [BQ3] ◄─ [Tone Cut 10 kHz PEQ]
```

### Stage-by-Stage Breakdown

1. **Per-Frame & Per-Sample Parameter Smoothing**
   - `Volume`, `Tone Cut`, and `Master` slew toward their targets by `±0.0001f` per sample (advancing even when `*moduleSwitch == 0`); `Bright` (`knob[3]`) updates directly.
   - `s_vol_f1_*` and `s_vol_bq_*` update when `s_vol_cur` changes; `s_tonecut_*` (`2 kHz` shelf) and `s_peq_*` (`10 kHz` peaking EQ) update when `s_tonecut_cur` changes.

2. **Fixed Pre-Emphasis Biquads (Stages 1–2)**
   - Input `data[i]` is scaled by `1.1f` and filtered through two fixed normalized Direct Form I biquads:
     - `BQ1`: $b = [6.593889,\; -9.447031,\; 2.856721],\; a = [1.0,\; -1.426531,\; 0.4273275]$
     - `BQ2`: $b = [9.447031,\; 8.167877,\; 0.8710531],\; a = [1.0,\; 0.7421281,\; 0.0126189]$

3. **Volume / Bright-Switch Filter (Stage 3)**
   - When `Bright == 0.0f`, applies the 1st-order HPF:
     $$b = [0.9997588\,v,\; -0.9997588\,v], \quad a = [1.0,\; -0.9995177]$$
   - When `Bright != 0.0f`, applies the 2nd-order bright-cap biquad (`s_vol_bq_b`, `s_vol_bq_a`, divided by `s_vol_bq_a[0]`).

4. **Master Gain & Tone Cut 2 kHz Shelf (Stage 4)**
   - Multiplies `y_vol` by `s_master_cur` (`Master`) and passes through the normalized `2 kHz` shelving biquad (`w = 0.2849517f` rad/sample, gain $g_1 = 10^{(15 - 50\,t_c)/20}$).

5. **Envelope Follower (Stage 5)**
   - `fabsf(y_tc)` drives a 2nd-order critically damped LPF (`s_env`) with pole $p = \exp(-\ln(9.0)/441.0) \approx 0.99503$:
     $$b = [(1 - p)^2,\; 0,\; 0], \quad a = [1.0,\; -2p,\; p^2]$$

6. **4× Oversampled Envelope-Modulated Waveshaper & AA FIR (Stage 6)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `y_tc` (`dx = (y_tc - s_os_x_prev) / 3.0f`).
   - Evaluates the odd-symmetric exponential saturator:
     $$k = 0.3 + 1.5\,\text{env}, \quad \text{norm} = \max\!\left(\frac{1}{1 + 3k},\; 0.17\right)$$
     $$w(u) = \begin{cases} 0.1\,(1 - e^{-k u})\,\text{norm}, & u > 0 \\ -0.1\,(1 - e^{k u})\,\text{norm}, & u \le 0 \end{cases}$$
   - Pushes the 4 sub-samples into `s_aa_buf[40]` and decimates with `coeffAntiAliasing4x15k[40]`.

7. **Tone Cut 10 kHz Peaking EQ & Post-EQ Biquads (Stages 7–10)**
   - Applies a `10 kHz` RBJ peaking EQ ($\omega_0 = 1.424759\text{ rad/sample}$, $Q \approx 0.707$ via `alpha = sin(w0) / 1.414f`, $A = 10^{-13\,t_c / 40}$).
   - Follows with three fixed normalized Direct Form I voicing biquads:
     - `BQ3`: $b = [0.6760959,\; -1.347476,\; 0.6714524],\; a = [1.0,\; -1.996199,\; 0.9963131]$
     - `BQ4`: $b = [1.347476,\; -1.335348,\; 0.0936373],\; a = [1.0,\; -0.9334179,\; 0.02411]$
     - `BQ5`: $b = [1.094736,\; 1.347476,\; 0.630086],\; a = [1.0,\; 1.244402,\; 0.6411806]$
   - Multiplies by `50.0f` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 636 bytes `0x000..0x27B`)**:
  - `+0x000..+0x027`: Oversampling history (`s_os_x_cur/prev`) and parameter targets/currents (`Volume`, `Tone Cut`, `Master`, `Bright`).
  - `+0x028..+0x07C`: Fixed denominator arrays (`s_bq1_a`–`s_bq5_a`, `s_tonecut_a`, `s_env_a`) and Volume 1st-order filter (`s_vol_f1_*`).
  - `+0x080..+0x1D8`: Coefficient and delay-line arrays for `BQ1`–`BQ2`, Bright `Volume` biquad, `Tone Cut` shelf, `Tone Cut` 10 kHz peaking EQ, `BQ3`–`BQ5`, and `Env` LPF.
  - `+0x1DC..+0x27B`: 40-tap anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used (`0x81FC0000` unreferenced).
- **Key Numeric Constants**:
  - `0.003921569f` (`1/255`), slew step `0.0001f` / sample
  - Pre-gain `1.1f`, post-makeup `50.0f`
  - Tone Cut shelf: `w = 0.2849517f`, `15.0f - 50.0f * tc` dB
  - Tone Cut peaking EQ: `w0 = 1.424759f`, `1.414f`, `-13.0f * tc / 40.0f`
  - Envelope time constant: `exp(-log(9.0) / 441.0)`
  - Waveshaper: `k = 0.3f + 1.5f * env`, ceiling `0.1f`, `norm_min = 0.17f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (embedded at `0x00033310`): `Volume` taper curve.
  - `pow3[256]` (embedded at `0x00033710`): `Tone Cut` taper curve.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00033B14`): 40-tap `15 kHz` 4× decimation FIR coefficients.
