# Enhancer

**Enhancer** is a clean harmonic enhancer / exciter effect featuring a `Volume`-dependent pre-emphasis IIR network, a `4×` oversampled (`176.4 kHz`) asymmetric cubic rational waveshaper with `40`-tap `15 kHz` anti-aliasing decimation (`coeffAntiAliasing4x15k`), and two switchable post-processing filters (`Bright` 1st-order LPF and `+3dB` output level/HPF switch).

Decompiled source: [Enhancer.c](../../../Components/Effects/Decompiled/FX1/Enhancer.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[4]` *(primary)* | `Enhancer` | 5024 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023A89` | `0x00023C71` |
| `FX2_DRV[20]` | `Enhancer` | 5024 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029E89` | `0x0002A071` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **+3dB** | Discrete `0` / `1` switch (`(float)knob[0]`) | Selects Stage 4 HPF gain: `0.7242` (`-2.80 dB`) when `0` vs `0.9979` (`-0.02 dB`, `+2.78 dB` boost) when `1` |
| `knob[1]` | **Bright** | Discrete `0` / `1` switch (`(float)knob[1]`) | Selects Stage 3 1st-order LPF cutoff: dark (`-6.0 dB` @ `5 kHz`) when `0` vs bright (`-1.7 dB` @ `16.5 kHz`) when `1` |
| `knob[2]` | **Volume** | `0.115f + 0.885f * C25[knob[2]]` (`0.115 .. 1.0`) | Controls Stage 1 pre-clip 1st-order EQ/drive gain (`+17.1 dB` at `vol=0.115` down to `+3.43 dB` at `vol=1.0`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [1st-Order Pre-EQ (vol)] ─► [4× Linear Upsample] ─► [Asymmetric Cubic Rational Clipper]
                                                                                   │
                                                                                   ▼
                                                                    [40-Tap 15kHz AA FIR + Invert]
                                                                     (coeffAntiAliasing4x15k)
                                                                                   │
                                                                                   ▼
data[i] (L), data[i+1] (R) ◄────── [+3dB Switch HPF] ◄────── [Bright Switch LPF] ◄┘
```

### Stage-by-Stage Breakdown

1. **Cached Parameter Updates**
   - `Enhancer_process` converts `knob[0]` and `knob[1]` to float (`0.0f` or `1.0f`) and computes `vol = 0.115f + 0.885f * C25[knob[2]]`.
   - Filter coefficients for `s_eq1`, `s_plus3db`, and `s_bright` are lazily recomputed whenever a parameter value changes from its previous cached value (`s_vol_prev`, `s_plus3db_prev`, `s_bright_prev`).

2. **Volume-Controlled 1st-Order Pre-EQ IIR (Stage 1)**
   - Unnormalized 1st-order IIR (`v = vol`, computed with double-precision bias constants for `b0` and `a0`):
     - $b_0 = \text{float}(0.7421875\,v + 0.7423378)$, $\quad b_1 = -(0.7420372 + 0.7421875\,v)$
     - $a_0 = \text{float}(v + 0.0002024619)$, $\quad a_1 = 0.0002024619 - v$
   - Evaluates `y1 = (b0 * x0 + b1 * x1 - a1 * y1_prev) / a0`, shaping input drive into the oversampled waveshaper (`+17.14 dB` passband at `v = 0.115`, `+6.95 dB` at `v = 0.5`, `+3.43 dB` at `v = 1.0`).

3. **4× Oversampled Asymmetric Cubic Rational Clipper & AA FIR (Stage 2)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `y1` (`dx = (y1 - x0) / 3.0f`).
   - Evaluates the asymmetric cubic rational saturator (`a = |u|`):
     $$f(u) = \begin{cases} \dfrac{5.321 a^3 - 17.02 a^2 + 55.15 a}{a^3 + 0.2738 a^2 - 9.044 a + 51.41}, & u \ge 0 \\[8pt] -\dfrac{4.373 a^3 - 10.7 a^2 + 28.9 a}{a^3 + 0.09519 a^2 - 4.979 a + 26.63}, & u < 0 \end{cases}$$
   - Decimates via 40-tap FIR (`coeffAntiAliasing4x15k[40]`) and negates the result (`y_aa = -acc`).

4. **Bright-Switched 1st-Order LPF (Stage 3)**
   - `Bright = 0`: $b = [0.1767734,\; 0.1767734]$, $a_1 = -0.6464532$ (`-2.46 dB` @ `2.6 kHz`, `-12.35 dB` @ `10 kHz`).
   - `Bright = 1`: $b = [0.7745573,\; 0.7745573]$, $a_1 = 0.5491147$ (`-0.27 dB` @ `10 kHz`, `-1.72 dB` @ `16.5 kHz`).

5. **+3dB-Switched 1st-Order HPF & Output (Stage 4)**
   - `+3dB = 0`: $b = [0.7241784,\; -0.7241784]$, $a_1 = -0.9999651$ (`-2.80 dB` passband).
   - `+3dB = 1`: $b = [0.9978528,\; -0.9978528]$, $a_1 = -0.9999519$ (`-0.02 dB` passband, `+2.78 dB` relative boost).
   - Writes dual-mono output to `data[i]` and `data[i + 1]`.

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 288 bytes `0x000..0x11F`)**:
  - `+0x000..+0x01C`: Oversampler history (`s_os_x_cur/prev`) and cached knob state (`s_vol_cur/prev`, `s_plus3db_cur/prev`, `s_bright_cur/prev`).
  - `+0x020..+0x07C`: Coefficients and 1st-order histories for `s_eq1`, `s_plus3db`, and `s_bright`.
  - `+0x080..+0x11F`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `C25[256]` (embedded at `0x000246F4`): `Volume` taper LUT.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024654`): 40-tap `15 kHz` 4× decimation FIR coefficients.
