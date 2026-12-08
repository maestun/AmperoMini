# FET Boost

**FET Boost** is a clean/warm JFET booster modeling an active 2-band (Bass/Treble) booster pedal with a selectable low-cut switch. It provides up to **+26.6 dB** of inverting input gain, an optional ~212 Hz high-pass low-cut filter, 4× oversampled symmetric ±4.0 supply-rail hard clipping with a 40-tap anti-aliasing decimation FIR, and a bilinear-transformed 4th-order active Baxandall Bass/Treble tone stack.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[3]` *(primary)* | `FETBooster` | 6792 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023A85` | `0x00023C11` |
| `FX2_DRV[19]` | `FETBooster` | 6792 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A011` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Bass` | `kBassTable[knob[0]]` (`0x00024E20`), linear ramp from `0.0f` (`0..2`) to `0.8f` (`253..255`). Applied immediately without slewing. | Controls low-frequency shelf/tilt in the 4th-order Baxandall tone stack (~`-11.2 dB` to `+6.1 dB` at 80 Hz; near-flat at noon `0.4`). |
| `knob[1]` | `Treble` | `B25[knob[1]]` (`global.c`, `0.0..1.0`). Slewed toward target by `±0.005f` per audio block. | Controls high-frequency shelf/tilt in the 4th-order Baxandall tone stack (`±9.8 dB` at 3 kHz, `±16.0 dB` at 8 kHz; flat at noon `0.5`). |
| `knob[2]` | `Volume` | `kVolumeTable[knob[2]]` (`0x00024A20`), custom audio-taper LUT from `0.000438f` (`0..3`) to `1.0f` (`253..255`). Slewed by `±0.005f` per block. | Sets the inverting input boost/HPF gain (`-31 dB` at min, `+11 dB` at noon, `+26.6 dB` at max) driving into the ±4.0 rail clipper. |
| `knob[3]` | `Low Cut` | Raw `(float)knob[3]` (`0.0f` = Off, nonzero = On). | Switches the input boost filter between the 1st-order ~20.5 Hz DC-blocking HPF (Off) and the 2nd-order ~20.5 Hz + ~212 Hz HPF (On). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Low Cut == 0?] ─┬─ Yes ─► 1st-Order Boost + 20.5 Hz HPF  ─┐
                                └─ No  ─► 2nd-Order Boost + 212 Hz HPF   ─┴─► 4× Linear Upsampler (step = Δ/3)
                                                                                       │
                                                                                       ▼
                                                                             Symmetric Rail Clipper
                                                                             clamp(x, -4.0f, +4.0f)
                                                                                       │
                                                                                       ▼
                                                                             40-Tap Anti-Aliasing FIR
                                                                            (coeffAntiAliasing4x15k[40])
                                                                                       │
                                                                                       ▼
                                                                            4th-Order Baxandall Tone Stack
                                                                               (Bass & Treble IIR)
                                                                                       │
                                                                                       ├──► data[i]   (L)
                                                                                       └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Lazy Coefficient Updates**
   - At the start of each block, `Bass`, `Treble`, `Volume`, and `Low Cut` targets are read from `knob[0..3]`.
   - If `Bass` or `Treble` differs from its cached value, `Bass` updates immediately while `Treble` slews by `±0.005f` per block, then `fet_boost_update_tone_stack()` (`sub_000240F4`) recomputes all 10 coefficients (`s_toneB[5]`, `s_toneA[5]`).
   - If `Volume` differs from `s_volCur`, `s_volCur` slews by `±0.005f` per block and both input filter coefficient sets (`s_in1B/A`, `s_in2B/A`) are recomputed.
2. **Stage 1: Inverting Boost & Selectable Low-Cut HPF**
   - **Low Cut Off (`s_lowCutCur == 0.0f`)**: 1st-order HPF with gain scaling:
     - $b_0 = -31.28759\,v$, $b_1 = +31.28759\,v$, $a_0 = v + 0.47$, $a_1 = -0.9970803\,v - 0.4686277$.
     - Pole is constant at $z = -a_1/a_0 \approx 0.99708$ ($f_c \approx 20.5\text{ Hz}$ at 44.1 kHz).
   - **Low Cut On (`s_lowCutCur != 0.0f`)**: 2nd-order HPF with gain scaling:
     - $b = [-30.83765\,v,\; 61.64051\,v,\; -30.80285\,v]$,
     - $a = [v + 0.47,\; -1.967249\,v - 0.9246068,\; 0.9672518\,v + 0.4546084]$.
     - Real poles at $z_1 \approx 0.99708$ (~20.5 Hz) and $z_2 \approx 0.97017$ (~212 Hz).
3. **Stage 2: 4× Oversampled Rail Clipping & FIR Decimation**
   - Linearly interpolates 4 sub-samples between `s_osPrev` and `stageOut` with step `(stageOut - s_osPrev) / 3.0f`: `[prev, prev + step, prev + 2*step, prev + 3*step]`.
   - Hard-clips each sub-sample to `[-4.0f, +4.0f]` (modeling JFET supply-rail headroom limits).
   - Shifts `s_firBuf[40]` right by 4 samples, inserts the 4 clipped samples (`[0]` newest .. `[3]` oldest), and decimates with the 40-tap linear-phase FIR `coeffAntiAliasing4x15k[40]`.
4. **Stage 3: 4th-Order Active Baxandall Tone Stack (`sub_000240F4`)**
   - Computes 5 numerator (`s_toneB[0..4]`) and 5 denominator (`s_toneA[0..4]`) Direct Form I IIR coefficients as bivariate polynomials in $(b^2 t^2,\; b^2 t,\; b^2,\; b t^2,\; b t,\; b,\; t^2,\; t,\; 1)$ derived from the bilinear transform of an analog 2-band active Baxandall tone network.
   - Evaluates `y[n] = (sum_{k=0..4} b_k x[n-k] - sum_{k=1..4} a_k y[n-k]) / a_0`.
5. **Mono-to-Stereo Output & Bypass Behavior**
   - Processes only the left channel `data[i]` and writes the mono output to both `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched without clearing filter states. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (4× internal oversampling at `176.4 kHz` for the rail clipper).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 400 bytes / 100 floats)**:
  - `+0x00..+0x04`: `s_osCurr`, `s_osPrev` (oversampler history)
  - `+0x08..+0x24`: target and smoothed Bass, Treble, Volume, Low Cut caches
  - `+0x28..+0x44`: 1st-order HPF coeffs (`s_in1B[2]`, `s_in1A[2]`) & state (`s_in1X[2]`, `s_in1Y[2]`)
  - `+0x48..+0x5C`: 6 unused floats zeroed in `init`
  - `+0x60..+0x8C`: 2nd-order HPF coeffs (`s_in2B[3]`, `s_in2A[3]`) & state (`s_in2X[3]`, `s_in2Y[3]`)
  - `+0x90..+0xDC`: 4th-order Baxandall tone stack coeffs (`s_toneB[5]`, `s_toneA[5]`) & state (`s_toneX[5]`, `s_toneY[5]`)
  - `+0xE0..+0x17C`: 40-float anti-aliasing FIR delay line (`s_firBuf[40]`)
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Slew rate: `0.005f` per audio block (Treble & Volume)
  - Rail clip limits: `±4.0f`
  - Plugin-local LUTs: `kVolumeTable[256]` (`PLUGIN+0x1220`, `0x00024A20`), `kBassTable[256]` (`PLUGIN+0x1620`, `0x00024E20`)
- **Shared `global.c` Tables**:
  - `coeffAntiAliasing4x15k[40]` (`0x00024574`)
  - `B25[256]` (`0x00024614`)

## Source Code

Decompiled C99 implementation: [FET_Boost.c](../../../Components/Effects/Decompiled/FX1/FET_Boost.c)
