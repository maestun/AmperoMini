# Satisfaction

4x-oversampled mono-to-dual-mono tape/analog saturation overdrive. Applies pre-emphasis biquad voicing, 4x linear upsampling, a symmetric exponential soft-clipper (`sgn(x) * (1 - (1 - drive * |x| / 1024)^1024)`), 40-tap FIR anti-aliasing decimation, post-emphasis voicing, a variable `2–10 kHz` 2nd-order High Cut low-pass filter, wet/dry mix, and output gain (`+6 dB`).

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `FX3_MOD[24]` | `Satisfaction` | 5744 B | `0x00040400` | `0x2001E000` | `0x80800000` | `0x000409C1` | `0x00040B19` |
| `FX1[16]` | `Satisfaction` | 5744 B | `0x00023800` | `0x20016C00` | `0x80780000` | `0x00023DC1` | `0x00023F19` |
| `FX2_DRV[32]` | `Satisfaction` | 5744 B | `0x00029C00` | `0x20019000` | `0x803E0000` | `0x0002A1C1` | `0x0002A319` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Saturation | `pow3[knob[0]]` (`0.0..1.0`, slewed `0.0001`/sample) | Saturation drive multiplier (`drive = 1.0 + 20.0 * s_sat`, range `1.0..21.0`) |
| `knob[1]` | Mix | `pow3[knob[1]]` (`0.0..1.0`, slewed `0.0001`/sample) | Wet/dry crossfade (`(1 - mix) * dry + mix * wet`) |
| `knob[2]` | Output | `knob[2] * d255` (`0.0..1.0`, slewed `0.0001`/sample) | Output level (followed by `2.0x` / `+6 dB` stage gain) |
| `knob[3]` | High Cut | `1.0f - s_high_cut_table[knob[3]]` (`1.0..0.0`) | 2nd-order Butterworth low-pass cutoff `fc = 2000 + 8000 * s_hicut` (`10 kHz` down to `2 kHz`) |

## DSP Signal Flow & Algorithm

```
inL ──┬─────────────────────────────────────────────────────────────────────┐
      │                                                                     ▼
      └─> [Pre Biquad] ─> [4x Lin.Up] ─> [Exp. Saturator] ─> [40-tap AA FIR] ─> [Post Biquad] ─> [High Cut LPF] ─> [Mix] ─> [* Output * 2.0] ─> outL/R
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Slewing**:
   `s_sat`, `s_mix`, and `s_output` slew linearly toward their targets by `0.0001f` per stereo frame (even while bypassed). `s_hicut` snaps immediately and recomputes the High Cut biquad when changed.
2. **Pre-Shaping Biquad**:
   Filters `inL = data[2*i]` through a fixed Direct Form I biquad (`num = {-1.8996, 2.9419, -1.0316}`, `den = {1.0, -1.0989, 0.1084}`).
3. **4x Oversampled Exponential Saturator & Anti-Aliasing Decimation**:
   - Generates 4 linearly interpolated samples from `s_interp_prev` to `pre_out` (`prev + j * (pre_out - prev) / 3.0f` for `j = 0..3`), updating `s_interp_prev = pre_out`.
   - Applies symmetric exponential saturation using 10 repeated squarings (`x^(2^10) = x^1024`):
     `y = sgn(x) * (1.0f - (1.0f - drive * |x| / 1024.0f)^1024)` (approximating `sgn(x) * (1 - exp(-drive * |x|))`).
   - Shifts the 4 saturated samples into a 40-float delay line (`s_aa_fir_buf[40]`) and decimates via dot product with `coeffAntiAliasing4x15k[40]`.
4. **Post-Shaping & Variable High Cut Biquads**:
   - Post-emphasis Direct Form I biquad: `num = {-0.5146, 0.5765, -0.057}`, `den = {1.0, -1.5246, 0.5301}`.
   - Variable High Cut LPF (`fc = 2000 + s_hicut * 8000 Hz`, `s = sinf(pi * fc / 44100)`):
     - `denom = s + 0.707 * s^2 + 0.707`
     - `b0 = b2 = (0.707 * s^2) / denom`, `b1 = (1.414 * s^2) / denom`
     - `a0 = 1.0`, `a1 = 1.414 * (s^2 - 1.0) / denom`, `a2 = (0.707 * s^2 - s + 0.707) / denom`
5. **Mix, Output Gain & Bypass**:
   - **Active (`*moduleSwitch != 0`)**: `out = ((1.0f - s_mix) * inL + s_mix * hicut_out) * s_output * 2.0f`, written to both `data[2*i]` and `data[2*i+1]` (dual-mono stereo).
   - **Bypassed (`*moduleSwitch == 0`)**: Leaves input samples untouched in-place.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`FX3_MOD_RAM`, base `0x2001E000`, 344 B)**:
  - `+0x00..+0x27`: Interpolator state and smoothed/target parameters (`40 B`)
  - `+0x28..+0xB7`: 3 biquad structs (`pre`, `post`, `hicut`: `num[3], den[3], x[3], y[3]` = `48 B` each = `144 B`)
  - `+0xB8..+0x157`: 40-tap FIR decimation delay line (`160 B`)
- **SDRAM Buffers**: None used.
- **Embedded Tables**: `s_high_cut_table[256]` (`PLUGIN+0x1208`, 1024 B).
- **Shared Lookup Tables (`global.c`)**:
  - `pow3[256]` (`0x00041154`) for Saturation and Mix curves
  - `coeffAntiAliasing4x15k[40]` (`0x00041558`) for 4x decimation FIR
  - `d255` (`1 / 255 = 0.003921569f`)

## Source

Decompiled C99 implementation: [Satisfaction.c](../../../Components/Effects/Decompiled/FX3_MOD/Satisfaction.c)
