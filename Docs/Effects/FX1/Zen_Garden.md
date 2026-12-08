# Zen Garden

**Zen Garden** is a Hermida Zendrive overdrive model combining a dual-knob (`Gain` + `Voice`) pre-clipping mid/treble shaping biquad, a `4×` oversampled asymmetric exponential diode/MOSFET clipper (`+1.0` positive ceiling, `-1.6` negative ceiling), a `40`-tap `15 kHz` FIR decimation filter (`coeffAntiAliasing4x15k`), a `1.5×` parallel clean blend, and a 1st-order `Tone` low-pass filter (`~800 Hz .. 5.0 kHz`).

Decompiled source: [Zen_Garden.c](../../../Components/Effects/Decompiled/FX1/Zen_Garden.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[24]` *(primary)* | `ZenGarden` | 4488 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023CD9` | `0x00023DB1` |
| `FX2_DRV[3]` | `ZenGarden` | 4488 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A0D9` | `0x0002A1B1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `g = knob[0] / 255.0f` (`0.0 .. 1.0`) | Jointly parameterizes the pre-clipping drive biquad with `Voice` |
| `knob[1]` | **Tone** | `t = knob[1] / 255.0f` (`0.0 .. 1.0`) | Shifts the 1st-order output low-pass pole from `~800 Hz` (`t = 0`) to `~5027 Hz` (`t = 1`) |
| `knob[2]` | **Volume** | `v_out = knob[2] / 255.0f` (`0.0 .. 1.0`), block-slewed (`±0.005f` / block) | Linear output level scaling (`0.75 * Volume`) |
| `knob[3]` | **Voice** | `v = pow0_5[knob[3]]` (`0.0 .. 1.0`, shared `global.c` LUT `(i/255)^0.5`) | Jointly parameterizes the pre-clipping drive biquad (upper-mid/treble pre-emphasis before clipping) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬─► Drive Biquad (Gain, Voice) ─► 4× Linear Upsample ─► Asymmetric Exp Clipper
             │                                                       (+1.0 pos / -1.6 neg)
             │                                                                │
             │                                                                ▼
             │                                                  40-Tap 4× Anti-Aliasing FIR
             │                                                   (coeffAntiAliasing4x15k)
             │                                                                │
             └───────────────────────── × 1.5 ─────────────────────────────► (+)
                                                                              │
                                                                              ▼
                                                                  1st-Order Tone LPF
                                                                   (800 .. 5027 Hz)
                                                                              │
                                                                    × 0.75 · Volume
                                                                              │
                                                                    ┌─────────┴─────────┐
                                                                    ▼                   ▼
                                                               data[i] (L)        data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Gain & Voice Pre-Clipping Drive Biquad (`s_drive`)**
   - Recomputed lazily whenever `s_gain_cur != s_gain_target` or `s_voice_cur != s_voice_target` using bilinear/quadratic polynomials in $g$ (`Gain`), $v$ (`Voice`), $g^2$, $gv$, and $g^2v$:
     - $b_0 = g^2 - 0.9797574 g + 0.01841169 v + 0.0621118 g v - 0.08032641 g^2 v - 0.02228306$
     - $b_1 = a_1 = -0.1767181 g^2 + 0.1771311 g - 0.0003213056 v - 0.1606528 g v + 0.1606528 g^2 v - 6.041945 \times 10^{-5}$
     - $b_2 = -0.8232819 g^2 + 0.8034524 g - 0.01809038 v + 0.09854101 g v - 0.08032641 g^2 v + 0.02151577$
     - $a_0 = 0.08926978 g^2 - 0.0690272 g + 0.01841169 v + 0.0621118 g v - 0.08032641 g^2 v - 0.0204616$
     - $a_2 = 0.08744832 g^2 - 0.1072779 g - 0.01809038 v + 0.09854101 g v - 0.08032641 g^2 v + 0.01969431$
   - Evaluates Direct Form I with explicit division by $a_0$, preserving exact `0 dB` unity DC gain across all `(Gain, Voice)` settings.

2. **4× Oversampled Asymmetric Exponential Clipper & FIR Decimation**
   - Linearly interpolates 4 sub-samples from `s_clip_in_prev` ($x[n-1]$) to `s_clip_in_cur` ($x[n]$) with step $\Delta x = (x[n] - x[n-1]) / 3$.
   - Applies the asymmetric diode/MOSFET clipping transfer function:
     $$f(u) = \begin{cases} 1 - e^{-u}, & u > 0 \\ -1.6\left(1 - e^{0.8 u}\right), & u \le 0 \end{cases}$$
   - Shifts the 40-float buffer `s_aa_buf` by 4 samples (`memmove`), inserts `c0..c3` at indices `3..0`, and decimates via dot product against `coeffAntiAliasing4x15k[40]`.

3. **Clean Blend, 1st-Order Tone LPF & Output Volume**
   - Sums `1.5f * in_sample` directly with the decimated clipper output (`y_blend = y_clip + 1.5f * data[i]`), modeling the non-inverting Zendrive clean path.
   - Filters `y_blend` through a 1st-order low-pass filter (`b0 = b1 = -0.06871435f`, `a0 = t - 1.268714f`, `a1 = 1.131286f - t`), maintaining unity DC gain (`H(1) = 1.0`) while sweeping the corner frequency from `~800 Hz` to `~5027 Hz`.
   - Scales by `0.75f * s_vol_cur` (`s_vol_cur` slews by `±0.005f` once per `process` block).

4. **Stereo Handling & Bypass**
   - Reads mono left input `data[i]` and writes the processed result dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` 4× oversampled clipper).
- **DTCM (`FX1_RAM`, base `0x20016C00`, 280 bytes / 70 floats)**:
  - `+0x000..+0x024`: Clipper interpolation history (`cur`, `prev`), Gain/Voice/Tone/Volume targets and active/slewed values.
  - `+0x028..+0x044`: 1st-order Tone LPF coefficients and state (`b[2]`, `a[2]`, `x[2]`, `y[2]`).
  - `+0x048..+0x074`: Drive biquad coefficients and state (`b[3]`, `a[3]`, `x[3]`, `y[3]`).
  - `+0x078..+0x117`: 40-float 4× decimation FIR delay buffer (`s_aa_buf[40]`).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x00024440`).
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024844`).
