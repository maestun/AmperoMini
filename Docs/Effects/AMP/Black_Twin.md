# Black Twin

**Black Twin** is a Fender Blackface Twin Reverb-style clean-to-edge-of-breakup tube guitar amplifier model. It applies `1.1×` pre-gain and three fixed pre-emphasis biquads ahead of a `3rd`-order Blackface FMV (`Bass` / `Middle` / `Treble`) tone stack, followed by a `Gain` stage with a switchable `Bright`-cap `1st`-order high-pass/shelf filter (`knob[5]`). Two post-gain shaping biquads feed a `10 ms` `2nd`-order critically damped envelope follower (`|y7|`) and a `4×` oversampled (`176.4 kHz`) envelope-modulated exponential tube waveshaper with `40`-tap `15 kHz` anti-aliasing decimation (`coeffAntiAliasing4x15k`), scaled by `110×` makeup gain and linear `Master` output control.

Decompiled source: [Black_Twin.c](../../../Components/Effects/Decompiled/AMP/Black_Twin.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[2]` *(primary)* | `BlackTwin` | 12096 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030DC9` | `0x0003112D` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow1_5[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Linear gain multiplier (`Bright = 0`) or 1st-order bright-cap filter parameter (`Bright != 0`) |
| `knob[1]` | **Master** | `(float)knob[1] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Linear output level scaling after `110.0f` makeup gain |
| `knob[2]` | **Bass** | `pow2[knob[2]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Bass parameter in Stage 4 3rd-order Blackface FMV tone stack |
| `knob[3]` | **Middle** | `(float)knob[3] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Middle parameter in Stage 4 3rd-order Blackface FMV tone stack |
| `knob[4]` | **Treble** | `(float)knob[4] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Treble parameter in Stage 4 3rd-order Blackface FMV tone stack |
| `knob[5]` | **Bright** | `(float)knob[5]` (`0.0f` Off / `!= 0.0f` On), direct | Switches Stage 5 between flat `Gain` scaling and the 1st-order bright-cap shelf/HPF |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 1.1] ─► [BQ1] ─► [BQ2] ─► [BQ3] ─► [3rd-Order Blackface Tone Stack]
                                                                    │
                                                                    ▼
                                              [Bright == 0 ? × Gain : Bright 1st-Order IIR]
                                                                    │
                                                                    ▼
                                                           [BQ4] ─► [BQ5]
                                                                    │
                                               ┌────► [fabsf] ─► [Env LPF]
                                               │                    │
                                               │                    ▼
                                               └──► [4× Linear Upsample + Exp Waveshaper]
                                                                    │
                                                                    ▼
                                                         [40-Tap 15kHz AA FIR]
                                                                    │
                                                                    ▼
data[i] (L), data[i+1] (R) ◄────── [× Master] ◄───────── [× 110.0] ─┘
```

### Stage-by-Stage Breakdown

1. **Per-Frame & Per-Sample Parameter Smoothing**
   - `Gain`, `Master`, `Bass`, `Middle`, and `Treble` slew toward their targets by `±0.0001f` per sample (advancing even when `*moduleSwitch == 0`), while `Bright` (`knob[5]`) is applied directly.
   - `s_bright_b[2]` / `s_bright_a[2]` update whenever `s_gain_cur` changes; `s_tone_b[4]` / `s_tone_a[4]` update whenever `Bass`, `Middle`, or `Treble` changes.

2. **Fixed Pre-Emphasis Biquads (Stages 1–3)**
   - Input `data[i]` is scaled by `1.1f` and filtered through three normalized Direct Form I biquads:
     - `BQ1`: $b = [2.537265,\; -4.772617,\; 2.235612],\; a = [1.0,\; -1.880719,\; 0.8809138]$
     - `BQ2`: $b = [4.772617,\; 0.947001,\; 0.0023504],\; a = [1.0,\; 0.1058322,\; 0.0003515]$
     - `BQ3`: $b = [4.772617,\; 3.816076,\; 0.0003141],\; a = [1.0,\; 0.7919657,\; 0.0003815]$

3. **3rd-Order Blackface FMV Tone Stack (Stage 4)**
   - Computes 4 numerator (`s_tone_b[0..3]`) and 4 denominator (`s_tone_a[0..3]`) coefficients as bilinear polynomials in `(Bass, Middle, Treble)` (note no `Middle^2` term in the Blackface topology) and runs a Direct Form I 3rd-order IIR filter divided by `s_tone_a[0]`.

4. **Gain / Bright-Cap Stage (Stage 5)**
   - If `s_bright_cur == 0.0f`, scales `y4` linearly by `s_gain_cur`.
   - Otherwise (`Bright != 0`), applies the 1st-order bright-cap IIR filter parameterized by `g = s_gain_cur`:
     $$b = [g^2 - 1.094482\,g,\;\; 0.9055178\,g - g^2], \quad a = [(g^2 - g) - 0.09448224,\;\; (g - g^2) - 0.09448224]$$

5. **Post-Gain Shaping & Envelope Follower (Stages 6–8)**
   - `y5` passes through two fixed normalized biquads:
     - `BQ4`: $b = [0.7428471,\; -1.37555,\; 0.6356393],\; a = [1.0,\; -1.958598,\; 0.9602729]$
     - `BQ5`: $b = [1.37555,\; -1.333977,\; 0.0530951],\; a = [1.0,\; -0.9222489,\; 0.0898777]$
   - `fabsf(y7)` drives a 2nd-order critically damped LPF (`s_env`) with pole $p = \exp(-\ln(9.0)/441.0) \approx 0.99503$:
     $$b = [(1 - p)^2,\; 0,\; 0], \quad a = [1.0,\; -2p,\; p^2]$$

6. **4× Oversampled Envelope-Modulated Waveshaper & AA FIR (Stage 9)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `y7` (`dx = (y7 - s_os_x_prev) / 3.0f`).
   - Evaluates the odd-symmetric exponential saturator:
     $$k = 0.5 + 3.5\,\text{env}, \quad \text{norm} = \max\!\left(\frac{1}{1 + 3k},\; 0.13\right)$$
     $$w(u) = \begin{cases} 0.15\,(1 - e^{-k u})\,\text{norm}, & u > 0 \\ -0.15\,(1 - e^{k u})\,\text{norm}, & u \le 0 \end{cases}$$
   - Pushes the 4 sub-samples into `s_aa_buf[40]` and decimates with `coeffAntiAliasing4x15k[40]`.

7. **Output Gain, Stereo Handling & Bypass (Stage 10)**
   - Multiplies by `110.0f * s_master_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 576 bytes `0x000..0x23F`)**:
  - `+0x000..+0x037`: Oversampling history (`s_os_x_cur/prev`) and parameter targets/currents (`Gain`, `Bright`, `Master`, `Bass`, `Middle`, `Treble`).
  - `+0x038..+0x084`: Fixed denominator arrays (`s_bq1_a`, `s_bq2_a`, `s_bq3_a`, `s_bq4_a`, `s_bq5_a`, `s_env_a`) and Bright-cap 1st-order filter (`s_bright_*`).
  - `+0x088..+0x19C`: Coefficient and delay-line arrays for `BQ1`–`BQ3`, 3rd-order `Tone` stack, `BQ4`–`BQ5`, and `Env` LPF.
  - `+0x1A0..+0x23F`: 40-tap anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used (`0x81FC0000` unreferenced).
- **Key Numeric Constants**:
  - `0.003921569f` (`1/255`), slew step `0.0001f` / sample
  - Pre-gain `1.1f`, post-makeup `110.0f`
  - Envelope time constant: `exp(-log(9.0) / 441.0)`
  - Waveshaper: `k = 0.5f + 3.5f * env`, ceiling `0.15f`, `norm_min = 0.13f`
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (embedded at `0x0003251C`): `Gain` taper curve.
  - `pow2[256]` (embedded at `0x0003291C`): `Bass` taper curve.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00032D20`): 40-tap `15 kHz` 4× decimation FIR coefficients.
