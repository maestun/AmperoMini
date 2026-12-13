# Messe Bass 400

**Messe Bass 400** models an all-tube bass amplifier head inspired by the Mesa/Boogie Bass 400+. It combines a high-gain input preamp and `Volume`-coupled 1st-order high-pass network, a 4×-oversampled symmetric exponential tube saturation stage with 40-tap FIR anti-aliasing decimation, a 3rd-order passive `Bass`/`Middle`/`Treble` tone stack, a `Master` output control, and a 6-stage post-voicing biquad EQ chain that reproduces the amp's deep low-end resonance and punchy bass cabinet/power-amp voicing.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[51]` *(primary)* | `MesseBass400` | 7216 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x000304D9` | `0x000308C9` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Volume` | `v = pow2_5[knob[0]]`, slewed per sample by `±0.0001f` | Preamp drive / Volume control feeding the 1st-order coupling/HPF IIR network ahead of the 4× waveshaper. |
| `knob[1]` | `Master` | `mas = knob[1] * d255`, slewed per sample by `±0.0001f` | Post-tone-stack output level control (`y_ts * 0.4f * mas`). |
| `knob[2]` | `Bass` | `b = pow2[knob[2]]`, stepped immediately when active | Controls low-frequency boost/cut and `Bass*Middle`/`Bass*Treble` interactions in the 3rd-order passive tone stack. |
| `knob[3]` | `Middle` | `m = knob[3] * d255`, stepped immediately when active | Controls midrange body/scoop in the 3rd-order passive tone stack. |
| `knob[4]` | `Treble` | `t = knob[4] * d255`, slewed per sample by `±0.0001f` | Controls high-frequency boost/cut in the 3rd-order passive tone stack. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre Biquad 1 ─► Volume 1st-Order IIR ─► Pre Biquad 2 ─► × 0.1f ─► 4× Linear Upsample
               (+65.8 dB)      (AC-coupled, Volume)    (+2.9 dB low)              (t = 0, 1/3, 2/3, 1)
                                                                                          │
                                                                                          ▼
                                                                             Symmetric Exp Waveshaper
                                                                             ±40 · (1 - exp(-0.25|u|))
                                                                                          │
                                                                                          ▼
data[i] (L) ◄─┬─ 6-Stage Post-Voicing Biquads ◄─ × 0.4f · Master ◄─ 3rd-Order Tone Stack ◄─ 40-Tap 4× FIR
data[i+1] (R) ┘  (65 Hz peak, mid contour, 4.4 kHz presence)        (Bass, Middle, Treble)   (15 kHz AA)
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Slewing & Updates**
   - `Volume`, `Master`, and `Treble` slew linearly by `±0.0001f` per sample (even while bypassed).
   - `Bass` and `Middle` step immediately to their target values when `*moduleSwitch != 0`.
   - When `s_vol_cur != s_vol_target`, the 1st-order Volume coupling filter coefficients are recomputed.
   - When `Bass`, `Middle`, or `Treble` differs from its target, `messe_bass_update_tonestack()` (`sub_000310D8`) recomputes all 8 tone-stack coefficients.
2. **Preamp & Volume Coupling Stage (`s_pre1`, `s_vol_flt`, `s_pre2`)**
   - **`s_pre1`**: High-gain biquad (`b = {1941.625, -3880.86, 1939.236}`, `a = {1, -1.990117, 0.9901446}`) providing `+65.8 dB` across the audio band while rolling off sub-bass below `30 Hz`.
   - **`s_vol_flt`**: 1st-order AC-coupled Volume pot model with unnormalized `a0`:
     $$b_0 = -0.47 v, \quad b_1 = +0.47 v$$
     $$a_0 = v^2 - 1.000241 v - 1.970475, \quad a_1 = 0.9997588 v - v^2 + 1.969525$$
     Zero at $z = 1$ (DC block) with a Volume-dependent pole near $z \approx 0.9993\text{–}0.9995$.
   - **`s_pre2`**: Unnormalized biquad (`b = {1.0063, -2.0, 0.9937}`, `a = {1.0045, -2.0, 0.9955}`) adding a gentle `+2.9 dB` low-end shelf below `200 Hz`.
3. **4× Oversampled Exponential Tube Saturation & FIR Decimation**
   - Input is scaled by `0.1f` (`s_ws_x_cur = x3 * 0.1f`) and linearly interpolated across 4 sub-samples from `s_ws_x_prev` to `s_ws_x_cur` with step `(s_ws_x_cur - s_ws_x_prev) / 3.0f` ($t = 0, \tfrac{1}{3}, \tfrac{2}{3}, 1$).
   - Each sub-sample passes through a symmetric exponential soft clipper:
     $$f(u) = \begin{cases} +40\,(1 - e^{-0.25 |u|}), & u > 0 \\ -40\,(1 - e^{-0.25 |u|}), & u \le 0 \end{cases}$$
     Small-signal slope is $40 \times 0.25 = 10$ (canceling the `0.1f` pre-scale for unity small-signal gain) with smooth asymptotic saturation at `±40.0`.
   - The 4 shaped sub-samples are shifted into a 40-sample history buffer (`s_fir_buf[40]`) and convolved with `coeffAntiAliasing4x15k[40]` (`15 kHz` anti-aliasing decimation FIR).
4. **3rd-Order Passive Tone Stack (`s_ts`)**
   - Direct Form I 3rd-order IIR (`sub_000310D8`) with unnormalized `a0`:
     - Numerator `b[0..3]` depends on `b`, `m`, `t`, `b*m`, and `b*t`.
     - Denominator `a[0..3]` depends on `b`, `m`, `b*m`, and constant terms.
5. **Master Scaling & 6-Stage Post-Voicing Biquad Chain (`s_post1..s_post6`)**
   - Scales tone-stack output by `0.4f * s_master_cur`, then cascades 6 Direct Form I biquads (`a0 = 1.0f`):
     - **Stage 1**: `+3.7 dB` bass resonance at `65 Hz` (`a = {1, -1.997685, 0.9977683}`).
     - **Stage 2**: High-pass/tilt contour (`-12.7 dB` @ `100 Hz`, `-1.8 dB` @ `10 kHz`).
     - **Stage 3**: Mid-bass dip (`-18.5 dB` @ `208 Hz`, `+9.9 dB` sub-bass rise).
     - **Stage 4**: Strong low-end/warmth boost (`+19.5 dB` below `200 Hz`, falling to `+0.5 dB` @ `10 kHz`).
     - **Stage 5**: Upper-mid presence peak (`+1.3 dB` @ `4.4 kHz`, `-2.2 dB` lows).
     - **Stage 6**: `+4.4 dB` broadband gain with gentle Nyquist smoothing (`-1.2 dB` @ `22 kHz`).
6. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues slewing `Volume`, `Master`, and `Treble` per sample and passes `data[i]`/`data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`176400 Hz` internal rate in the 4× waveshaper stage).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 660 bytes)**:
  - `+0x00..+0x04`: 4× oversampler history (`s_ws_x_cur`, `s_ws_x_prev`).
  - `+0x08..+0x2C`: Target/current floats for Volume, Master, Bass, Middle, Treble.
  - `+0x30..+0x84`: Feedback coefficients for `s_pre1` and `s_post1..s_post6`, plus 1st-order `s_vol_flt` coefficients and state.
  - `+0x88..+0xD8`: `s_pre1` and `s_pre2` coefficients and delay lines.
  - `+0xDC..+0x118`: 3rd-order tone stack coefficients and delay lines.
  - `+0x11C..+0x1F0`: `s_post1..s_post6` feedforward coefficients and delay lines.
  - `+0x1F4..+0x290`: 40-tap FIR decimation delay line (`160` bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Slew step = `0.0001f`/sample
  - Waveshaper pre-scale = `0.1f`, saturation ceiling = `±40.0f`, slope = `0.25f`
  - Post-tone-stack Master scale = `0.4f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (embedded at `0x000312A4`)
  - `pow2_5[256]` (embedded at `0x000316A4`)
  - `d255` (`0.0039215686f`, embedded at `0x00031AA4`)
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00031AA8`)

## Source Code

Decompiled C99 implementation: [Messe_Bass_400.c](../../../Components/Effects/Decompiled/AMP/Messe_Bass_400.c)
