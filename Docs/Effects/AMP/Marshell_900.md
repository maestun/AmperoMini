# Marshell 900

**Marshell 900** is a Marshall JCM900-style high-gain guitar amplifier model. Unlike the `4×` linearly-interpolated dual-clipper models in the Ampero Mini library, it uses a compact single-stage `8×` polyphase-oversampled (`352.8 kHz`) topology: squared `Gain` input scaling (`26.0 × Gain²`) and a fixed 2nd-order pre-clip voicing biquad drive an `8×` polyphase FIR interpolator (`numInt18K[8][5]`), a symmetric algebraic soft clipper (`0.9403u / (|u| + 0.1677)`), and a 40-tap linear-phase symmetric FIR decimator (`numDec18K[20]`), followed by a fixed 3rd-order post-clip filter, a 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, a 2nd-order `Presence` shelving network, and a `10.0×` output stage scaled by `Master`.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[29]` *(primary)* | `Marshell900` | 7808 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030285` | `0x000304A5` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = A25[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Input drive multiplier (`26.0f * g * g`) before the pre-clip voicing biquad and `8×` oversampled clipper. |
| `knob[1]` | `Presence` | `p = 1.0f - kMarshell900PresLut[knob[1]]` (`0.0..1.0`, custom 256-entry reverse-log LUT @ `0x00031A28`), lazy update (not slewed) | Linearly interpolates the numerator and denominator of the 2nd-order Presence filter (`s_pres`). |
| `knob[2]` | `Master` | `v = A25[knob[2]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Scales final output level (`pres_y * 10.0f * v`). |
| `knob[3]` | `Bass` | `b = A25[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order interactive Tone Stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = 1.0f - B25[knob[4]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order interactive Tone Stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = 1.0f - B25[knob[5]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the 3rd-order interactive Tone Stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × (26.0 * Gain²) ─► Pre-EQ Biquad (s_pre)
                                           │
                                           ▼
                       8× Polyphase FIR Interpolator (numInt18K[8][5], × 8.0)
                                           │
                                           ▼
                     Symmetric Soft Clipper: 0.9403u / (|u| + 0.1677) @ 352.8 kHz
                                           │
                                           ▼
                    40-Tap Linear-Phase Symmetric FIR Decimator (numDec18K[20])
                                           │
                                           ▼
                 Fixed 3rd-Order Post-Filter (s_post) ─► 3rd-Order Tone Stack (B/M/T)
                                                                       │
                                                                       ▼
                 data[i] (L) ◄─┬─ × (10.0 * Master) ◄─ 2nd-Order Presence (s_pres) ◄──┘
                 data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Input Drive & Pre-Clip Biquad (`s_pre`)**
   - Multiplies the left input sample by `26.0f * s_gain_cur * s_gain_cur`.
   - Applies a fixed Direct Form I 2nd-order pre-voicing filter (normalized $a_0 = 1$):
     $$b = [4.933197,\; -1.513663,\; -3.381581], \quad a = [1,\; -1.513663,\; 0.5516155]$$
     This acts as a high-pass / upper-mid pre-emphasis stage that tightens low frequencies and boosts harmonics into the clipper.

2. **`8×` Polyphase FIR Interpolation (`numInt18K[8][5]`)**
   - Shifts the 5-sample input history `s_int_buf[0..4]` and computes 8 upsampled sub-samples (`352.8 kHz` effective rate) via 5-tap polyphase dot products with `numInt18K[phase][0..4]`, each scaled by `8.0f` to preserve passband unity gain.

3. **Symmetric Algebraic Soft Clipper**
   - Processes each of the 8 oversampled sub-samples through a diode/op-amp-style rational sigmoid:
     $$f(u) = \frac{0.9403\,u}{|u| + 0.1677}$$
     Asymptotic saturation limits are $\pm 0.9403$, with a small-signal linear slope of $0.9403 / 0.1677 \approx 5.607$.

4. **40-Tap Symmetric FIR Decimation (`numDec18K[20]`)**
   - Shifts `s_dec_buf[0..31]` up by 8 samples via `memmove`, loads the 8 clipped sub-samples in reverse chronological order (`s_dec_buf[7..0] = ws[0..7]`), and folds the 40-tap linear-phase FIR into 20 multiply-accumulates:
     $$y_{\text{dec}} = \sum_{k=0}^{19} \big(\text{buf}[k] + \text{buf}[39 - k]\big) \cdot \text{numDec18K}[k]$$

5. **Post-Clip Fixed 3rd-Order Filter (`s_post`)**
   - Applies a fixed 3rd-order Direct Form I filter (normalized $a_0 = 1$) for post-distortion DC removal and high-frequency voicing:
     $$b = [0.7074707,\; -2.01385,\; 1.907518,\; -0.6011383]$$
     $$a = [1,\; -2.775885,\; 2.554729,\; -0.7788395]$$

6. **3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed via `sub_00030C9C` whenever `s_bass_cur != s_bass_target`, `s_mid_cur != s_mid_target`, or `s_treb_cur != s_treb_target`.
   - Evaluates bilinear-transformed passive FMV tone-stack polynomials in $(b, m, t, bm, bt, mt, b t^2, m t^2, m^2, m^2 t, t^2, m^2 t^2, bmt, bm t^2)$ for `b0..b3` and `a0..a3`, applied in Direct Form I normalized by `a0`.

7. **2nd-Order Presence Network (`s_pres`) & Master Output**
   - Recomputed lazily when `s_pres_cur != s_pres_target` ($p = 1 - \text{kMarshell900PresLut}[\text{knob}[1]]$):
     $$b_0 = 1.035669 - 0.9993705\,p, \quad b_1 = 1.998741\,p - 2.063216, \quad b_2 = 1.027547 - 0.9993705\,p$$
     $$a_0 = p - 1.01483, \quad a_1 = 2.020228 - 1.998741\,p, \quad a_2 = 0.998741\,p - 1.005408$$
   - Evaluates Direct Form I normalized by `a0` (note polarity inversion across $a_0 < 0$), then multiplies by `10.0f * s_master_cur`.

8. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Gain`, `Master`, `Bass`, `Middle`, `Treble`) continues to run while audio frames pass through untouched; `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`352800 Hz` internal `8×` oversampled clipper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 444 bytes / 111 floats)**:
  - `+0x000..+0x02C`: 6 knob target/current pairs.
  - `+0x030..+0x058`: fixed pre-clip biquad (`s_pre_a[2]`, `s_pre_b[3]`, `s_pre_x[3]`, `s_pre_y[3]`).
  - `+0x05C..+0x094`: fixed post-clip 3rd-order filter (`s_post_b[4]`, `s_post_a[3]`, `s_post_x[4]`, `s_post_y[4]`).
  - `+0x098..+0x0D4`: 3rd-order Tone Stack (`s_tone_b[4]`, `s_tone_a[4]`, `s_tone_x[4]`, `s_tone_y[4]`).
  - `+0x0D8..+0x104`: 2nd-order Presence filter (`s_pres_b[3]`, `s_pres_a[3]`, `s_pres_x[3]`, `s_pres_y[3]`).
  - `+0x108..+0x118`: 5-sample `8×` polyphase interpolator history (`s_int_buf[5]`).
  - `+0x11C..+0x1B8`: 40-tap `8×` decimator FIR history (`s_dec_buf[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Bass`, `Middle`, `Treble`)
  - Pre-drive scalar = `26.0f`; `8×` polyphase gain = `8.0f`; output makeup gain = `10.0f`
  - Rational soft clipper: `num = 0.9403f`, `knee = 0.1677f`
- **Plugin-Specific & Shared `global.c` Tables**:
  - `A25[256]` (`0x0003112C`)
  - `B25[256]` (`0x0003152C`)
  - `numInt18K[8][5]` (`0x0003192C`, matched to `global.c`)
  - `numDec18K[20]` (`0x000319CC`)
  - `kMarshell900PresLut[256]` (`0x00031A28`, plugin-specific reverse-log Presence taper)

Source: [Marshell_900.c](../../../Components/Effects/Decompiled/AMP/Marshell_900.c)
