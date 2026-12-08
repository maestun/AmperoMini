# Green Drive

**Green Drive** is an Ibanez TS-9 Tube Screamer overdrive model capturing the signature `720 Hz` midrange hump, symmetrical soft-clipping diode stage with clean blend, and active tone network. To suppress harmonic aliasing during heavy overdrive, the nonlinear waveshaper runs at `4×` oversampling (`176.4 kHz`) using linear upsampling and a `40`-tap `15 kHz` FIR decimation filter (`coeffAntiAliasing4x15k`), followed by the active tone biquad, post-clipping presence voicing, and a `13 kHz` 2nd-order Butterworth smoothing LPF.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[21]` *(primary)* | `GreenDrive` | 6472 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x0002411D` | `0x000244DD` |
| `FX2_DRV[0]` | `GreenDrive` | 6472 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A51D` | `0x0002A8DD` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2_5[knob[0]]` (`0.0..1.0`, shared `global.c` LUT `(i/255)^2.5`) | Updates the pre-clipping mid-hump biquad (`+18.5 dB .. +39.5 dB` around `720 Hz–1 kHz`) and modulates clipper ceiling (`0.42 - 0.13g`) and hardness (`2.5 + 0.5g`). |
| `knob[1]` | `Tone` | `t = knob[1] / 255.0f` (`0.0..1.0`) | Quadratic-parameterized active tone biquad sweeping from warm dark roll-off (`-23 dB` @ `8 kHz`) to bright upper-mid presence (`+0.5 dB` @ `1 kHz`). |
| `knob[2]` | `Volume` | `v = knob[2] / 255.0f` (`0.0..1.0`), slewed once per block by `±0.005f` | Linear output level after the Tone stage (`1.65 * v`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Input Biquad ─► 16 Hz 1-Pole HPF ─┬─► Drive Mid-Boost Biquad (Gain) ─► 4× Linear Upsample
                                                 │                                            │
                                                 │                                            ▼
                                                 │                               Symmetric Exp Diode Clipper
                                                 │                               (ceiling=0.42-0.13g, k=2.5+0.5g)
                                                 │                                            │
                                                 │                                            ▼
                                                 │                               40-Tap 4× Anti-Aliasing FIR
                                                 │                                 (coeffAntiAliasing4x15k)
                                                 │                                            │
                                                 └────────────── × 0.5 ───────────────────► ( + )
                                                                                              │
                                                                                              ▼
                                                                                     Active Tone Biquad
                                                                                              │
                                                                                     × 1.65 · Volume
                                                                                              │
                                                                                              ▼
                                                                                     Post-EQ Biquad 1
                                                                                              │
                                                                                              ▼
                                                                                     Post-EQ Biquad 2
                                                                                              │
                                                                                              ▼
                                                                                  13 kHz Butterworth LPF
                                                                                              │
                                                                                    ┌─────────┴─────────┐
                                                                                    ▼                   ▼
                                                                               data[i] (L)        data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning (`s_pre_biquad` + `s_hpf1`)**
   - **Input buffer biquad**: $b = [0.9845619,\; -1.755202,\; 0.7709872]$, $a = [1,\; -1.780913,\; 0.7818087]$ (subtle low-end shaping, `-1.15 dB` at `50 Hz`, flat `-0.11 dB` above `200 Hz`).
   - **1st-order DC-blocking HPF**: $b = [0.9988675,\; -0.9988675]$, $a = [1,\; -0.997735]$ ($f_c \approx 16\text{ Hz}$). Its output `y_hpf` is tapped for the post-clipping clean blend.
2. **Gain-Dependent TS-9 Pre-Clipping Filter (`s_drive_flt`)**
   - Recomputed lazily whenever `s_gain_cur != s_gain_target`:
     $$b_0 = 5.135709 + 45.99104 g, \quad b_1 = a_1 = -1.90236 g - 0.1506277, \quad b_2 = -44.08868 g - 4.898255$$
     $$a_0 = g + 0.5466223, \quad a_2 = 0.9023599 g - 0.3091686$$
   - Evaluates Direct Form I with explicit division by $a_0$. Maintains exact `0 dB` (unity) gain at DC while boosting midrange/highs above `~720 Hz` by `+18.5 dB` ($g = 0$) to `+39.5 dB` ($g = 1$).
3. **4× Oversampled Exponential Soft-Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples between `s_clip_in_prev` and `s_clip_in_cur` with step $\Delta x = (x[n] - x[n-1]) / 3$: $u_k = x[n-1] + k \Delta x$ for $k \in \{0, 1, 2, 3\}$.
   - Applies a symmetric exponential saturator with Gain-dependent ceiling $C = 0.42 - 0.13g$ and hardness $K = 2.5 + 0.5g$, blended with `1.2%` linear dry feedthrough:
     $$f(u) = 0.01200002\,u + 0.988 \cdot \operatorname{sgn}(u)\,C\left(1 - e^{-K|u|}\right)$$
   - Shifts the 40-float delay line `s_aa_buf` by 4 samples (`memmove`), inserts `c0..c3` at indices `3..0`, and computes the 40-tap dot product against `coeffAntiAliasing4x15k[40]`.
4. **TS-9 Clean Blend & Active Tone Stage**
   - Adds `0.5 * y_hpf` back into the decimated clipped output (`y_blend = y_clip + 0.5 * y_hpf`), modeling the non-inverting Tube Screamer op-amp topology ($V_{\text{out}} = V_{\text{in}} + V_{\text{diodes}}$).
   - Filters `y_blend` through the Tone biquad (recomputed lazily when `t` changes, evaluated with division by $a_0$):
     $$b_0 = 0.04877097 t^2 - 0.05120952 t - 0.0006621532, \quad b_1 = -0.0002513449$$
     $$b_2 = -0.04877097 t^2 + 0.05120952 t + 0.0004108082$$
     $$a_0 = t^2 - 0.9975615 t - 0.01601534, \quad a_1 = -1.892704 t^2 + 1.892704 t + 0.02054326$$
     $$a_2 = 0.8927039 t^2 - 0.8951424 t - 0.005080885$$
5. **Volume, Post-Voicing EQ & 13 kHz Output LPF**
   - Multiplies by `1.65f * s_vol_cur` (`s_vol_cur` slews by `±0.005f` once per `process` block).
   - **Post-EQ Biquad 1**: $b = [0.5413983,\; 0.2268203,\; 0.0463385]$, $a = [1,\; 0.8085755,\; 0.3888423]$ (`-8.62 dB` low/mid, rising to `-6.14 dB` @ `10 kHz`).
   - **Post-EQ Biquad 2**: $b = [3.634734,\; 1.874981,\; 0.2124392]$, $a = [1,\; 0.9645239,\; 0.1237716]$ (`+8.76 dB` low/mid, `+9.34 dB` @ `10 kHz`). Combined cascade is nearly flat (`+0.14 dB`) up to `3 kHz` with a `+3.2 dB` upper-presence lift at `10 kHz`.
   - **Output LPF**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 1.852186\text{ rad/sample}$ ($f_c \approx 13.0\text{ kHz}$ at `44.1 kHz`) and $2Q = 1.414$, evaluated with division by $a_0 = 1 + \alpha$.
6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes the result dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampled waveshaper).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 496 bytes / 124 floats)**:
  - `+0x000..+0x020`: `hpf1_a`, clipper interpolation history (`cur`, `prev`), Gain/Tone/Volume targets and active/slewed values.
  - `+0x024..+0x14C`: Coefficients and Direct Form I delay lines for 7 filters (`pre_biquad`, `hpf1`, `drive_flt`, `tone_flt`, `post_eq1`, `post_eq2`, `out_lpf`).
  - `+0x150..+0x1EF`: 40-float FIR decimation buffer (`s_aa_buf[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kGreenDriveInv255 = 1.0f / 255.0f` (`PLUGIN+0x17D4`)
  - Volume per-block slew step = `0.005f`, output gain factor = `1.65f`
  - Clipper blend = `0.988f` wet / `0.01200002f` dry; clean op-amp blend = `0.5f`
  - Output LPF $\omega_0 = 1.852186\text{ rad/sample}$, $2Q = 1.414$
- **Shared `global.c` Tables**:
  - `pow2_5[256]` (embedded at `0x00024BD4`)
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024FD8`)

## Source Code

Decompiled C99 implementation: [Green_Drive.c](../../../Components/Effects/Decompiled/FX1/Green_Drive.c)
