# Black Tail

**Black Tail** is a ProCo RAT-style distortion model built around an LM308 op-amp emulation and hard diode clipping. It passes the mono input through a fixed 3rd-order pre-filter, a `4×` oversampled `±9.0` op-amp supply-rail clipper, a `4×` oversampled LM308 slew-rate limiter (`±1.133787` per oversampled step), a `Gain`-dependent 3rd-order op-amp gain/EQ network, and a `4×` oversampled 3rd-order rational diode waveshaper (each oversampled stage decimated by a `40`-tap `15 kHz` anti-aliasing FIR, `coeffAntiAliasing4x15k`). Post-clipping shaping uses a `20 Hz` 2nd-order Butterworth high-pass filter (`numHpf0`/`denHpf0`), a classic RAT `Filter` 1st-order low-pass control, and a `×0.8` output `Volume` stage.

Decompiled source: [Black_Tail.c](../../../Components/Effects/Decompiled/FX1/Black_Tail.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[28]` *(primary)* | `BlackTail` | 8940 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023A85` | `0x00023C01` |
| `FX2_DRV[7]` | `BlackTail` | 8940 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A001` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `kGainTaper[knob[0]]` (`0.0 .. 1.0` custom log LUT, immediate lazy update) | Updates the 3rd-order op-amp gain/EQ IIR (`s_gain`, clamped at `0.01f` lower bound inside coefficient equations) |
| `knob[1]` | **Filter** | `kLogTaper[knob[1]]` (`0.0 .. 1.0` custom log LUT, immediate lazy update) | Moves the pole of the 1st-order post-clip `Filter` LPF (`s_filter`); higher values darken the tone |
| `knob[2]` | **Volume** | `kLogTaper[knob[2]]` (`0.0 .. 1.0` custom log LUT), slewed `±0.005f` / frame | Output level scaling (`out = y7 * s_vol_cur * 0.8f`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Fixed 3rd-Order Pre-IIR] ─► [4× Rail Clip ±9.0 + AA FIR] ─► [4× Slew Limiter ±1.134 + AA FIR]
                                                                                           │
                                                                                           ▼
                                                                              [3rd-Order Gain Op-Amp IIR]
                                                                                           │
                                                                                           ▼
data[i] (L), data[i+1] (R) ◄── [× 0.8 · Volume] ◄── [Filter 1st-LPF] ◄── [20 Hz HPF] ◄── [4× Diode Clip + AA FIR]
```

### Stage-by-Stage Breakdown

1. **Parameter Handling**
   - `Gain` (`kGainTaper[knob[0]]`) and `Filter` (`kLogTaper[knob[1]]`) are compared against their cached values inside the sample loop; when changed, filter coefficients are recomputed immediately without per-sample ramping.
   - `Volume` (`kLogTaper[knob[2]]`) is ramped linearly once per frame by `±0.005f` before entering the sample loop.

2. **Stage 1: Fixed 3rd-Order Pre-Filter**
   - Unnormalized Direct Form I 3rd-order IIR (`s_pre`):
     - $b = [1.500104,\; -1.464187,\; -1.497839,\; 1.461923]$
     - $a = [2.133787,\; -3.69378,\; 1.457412,\; 0.1064256]$

3. **Stage 2: 4× Oversampled Op-Amp Rail Clipper (`±9.0`)**
   - Linearly interpolates 4 sub-samples (`s_os1_x_prev -> y1`, step `dx = (cur - prev) / 3.0f`), hard-clips each at `±9.0f`, and decimates via `s_aa1_buf[40]` and `coeffAntiAliasing4x15k[40]`.

4. **Stage 3: 4× Oversampled LM308 Slew-Rate Limiter**
   - Linearly interpolates 4 sub-samples (`s_os2_x_prev -> dec1`).
   - Limits the step delta between consecutive sub-samples to `±1.133787f` (`s_slew_ref = 0.0f` for sub-sample 0, then `sl[k-1]` for `k = 1, 2, 3`), and decimates via `s_aa2_buf[40]` and `coeffAntiAliasing4x15k[40]`.

5. **Stage 4: Gain-Dependent 3rd-Order Op-Amp IIR**
   - Unnormalized Direct Form I 3rd-order IIR (`s_gain`), computed from `g_raw = s_gain_cur * 0.9999f`, `g2 = g_raw * g_raw`, and `g = max(g_raw, 0.01f)`:
     - $b_0 = g\,(35.80437\,g + 0.8924363)$ (evaluated in IEEE-754 double precision)
     - $b_1 = g\,(1.010285 - 30.08755\,g)$
     - $b_2 = g\,(-35.80437\,g - 0.6567398)$ (double precision)
     - $b_3 = g\,(30.08755\,g - 0.774588)$ (double precision)
     - $a_0 = g_2 + 0.04869312\,g + 0.0005630513$
     - $a_1 = -3.0\,g_2 - 0.0447584\,g + 0.0006374035$
     - $a_2 = 3.0\,g_2 - 0.04869312\,g - 0.0004143469$
     - $a_3 = 0.0447584\,g - g_2 - 0.0004886991$

6. **Stage 5: 4× Oversampled 3rd-Order Rational Diode Clipper**
   - Linearly interpolates 4 sub-samples (`s_os3_x_prev -> y4`) and applies the odd-symmetric rational clipper `clip_diode_rational` ($a = |u|$):
     $$f(u) = \operatorname{sgn}(u) \cdot \frac{0.9465\,|u|^3 - 0.6001\,|u|^2 + 0.3038\,|u|}{|u|^3 - 0.1612\,|u|^2 - 0.2258\,|u| + 0.2663}$$
   - Decimates via `s_aa3_buf[40]` and `coeffAntiAliasing4x15k[40]`.

7. **Stage 6: Fixed 20 Hz 2nd-Order HPF**
   - Normalized Direct Form I biquad using `numHpf0` / `denHpf0`:
     $$b = [1.0,\; -2.0,\; 1.0], \quad a = [1.0,\; -1.99597013,\; 0.99597830]$$

8. **Stage 7 & 8: Filter 1st-Order LPF & Output Stage**
   - Unnormalized 1st-order LPF parameterized by `f = s_filter_cur` (`kLogTaper[knob[1]]`):
     $$b = [0.03435718,\; 0.03435718], \quad a = [f + 0.05035718,\; 0.01835718 - f]$$
     Turning **Filter** up increases `f`, moving the pole toward `z = +1` and rolling off high frequencies (matching the reverse-wired ProCo RAT filter pot).
   - Multiplies `y7` by `s_vol_cur * 0.8f` and writes dual-mono to `data[i]` and `data[i + 1]`.

9. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and outputs identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled stages).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 716 bytes `0x000..0x2CB`)**:
  - `+0x000..+0x018`: Slew-rate reference (`s_slew_ref`) and 4× oversampler histories (`s_os1`, `s_os2`, `s_os3`).
  - `+0x01C..+0x030`: Parameter targets and current values (`s_gain`, `s_filter`, `s_vol`).
  - `+0x034..+0x0E8`: Filter coefficients and delay lines (`s_filter`, `s_pre`, `s_gain`, `s_hpf`).
  - `+0x0EC..+0x18B`: 40-float AA FIR buffer 3 (`s_aa3_buf[40]`, 160 bytes).
  - `+0x18C..+0x22B`: 40-float AA FIR buffer 2 (`s_aa2_buf[40]`, 160 bytes).
  - `+0x22C..+0x2CB`: 40-float AA FIR buffer 1 (`s_aa1_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `Volume` per-frame slew rate: `0.005f`; output scale: `0.8f`
  - Op-amp rail limit: `±9.0f`; LM308 slew-rate step limit: `±1.133787f`
  - Gain floor: `0.01f` (with `0.9999f` scale)
  - Diode rational clipper numerator `[0.9465, -0.6001, 0.3038]`, denominator `[1.0, -0.1612, -0.2258, 0.2663]`
- **Embedded & Shared Tables**:
  - `kGainTaper[256]` (embedded at `PLUGIN+0x1678`): Custom logarithmic taper for `Gain`.
  - `kLogTaper[256]` (embedded at `PLUGIN+0x1A78` & `PLUGIN+0x1E78`): Custom logarithmic taper for `Filter` and `Volume`.
  - `numHpf0[3]`, `denHpf0[2]` (`MainDSP/Audio/global.c`, embedded at `PLUGIN+0x1658..+0x1664`): 20 Hz 2nd-order Butterworth HPF.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024DB8`): 40-tap `15 kHz` 4× decimation FIR coefficients used by all three oversampled stages.
