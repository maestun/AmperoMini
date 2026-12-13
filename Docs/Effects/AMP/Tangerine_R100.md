# Tangerine R100

**Tangerine R100** is a British high-gain guitar amplifier model inspired by the Orange Rockerverb 100. It uses a streamlined single-clipper `8×` oversampled architecture: input gain (`70.0 × 0.7 × Gain`) feeds three fixed pre-clipper voicing biquads, an `8×` polyphase FIR interpolator (`352.8 kHz` internal rate using `numInt18K[8][5]`), a symmetric rational soft-clipper (`sgn(u) · 0.9842|u| / (|u| + 0.06552)`), a 40-tap symmetric linear-phase FIR decimator (`numDec18K[20]`), a 3rd-order interactive `Bass`/`Middle`/`Treble` tone stack, and a `2.5×` post-tone `Master` output stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[41]` *(primary)* | `TangerineR100` | 6072 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030285` | `0x00030419` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = B25[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Scales preamp input drive (`data[i] * 70.0f * g * 0.7f`) into the pre-clipper voicing filters. |
| `knob[1]` | `Master` | `v = B25[knob[1]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Scales post-tone-stack output level (`tone_out * 2.5f * v`). |
| `knob[2]` | `Bass` | `b = kTangerineR100BassCurve[knob[2]]` (`0.0..1.0`, plugin-local steep log LUT @ `PLUGIN+0x1358`), lazy update | Controls the `b` polynomial terms of the 3rd-order tone stack (`s_tone`). |
| `knob[3]` | `Middle` | `m = B25[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), lazy update | Controls the `m` and `m^2` polynomial terms of the 3rd-order tone stack (`s_tone`). |
| `knob[4]` | `Treble` | `t = B25[knob[4]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Controls the `t` polynomial terms of the 3rd-order tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × (70.0 * Gain * 0.7) ─► Pre-EQ 1 ─► Pre-EQ 2 ─► Pre-EQ 3
                                                                   │
                                                                   ▼
                        8× Polyphase Interp (numInt18K, ×8.0) ─► Rational Soft-Clipper
                                                                   │
                                                                   ▼
data[i] (L) ◄─┬─ × (2.5 * Master) ◄─ 3rd-Order Tone Stack ◄─ 40-Tap Sym FIR Decim (numDec18K)
data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Input Gain & Pre-Clipper Voicing (`s_pre1`, `s_pre2`, `s_pre3`)**
   - Scales the left input sample by `70.0f * s_gain_cur * 0.7f` (`49.0f * s_gain_cur`).
   - Cascades three fixed Direct Form I biquads (`y[0] = b0·x[0] + b1·x[1] + b2·x[2] - a1·y[1] - a2·y[2]`):
     - **Pre-EQ 1 (`s_pre1`)**: $b = [0.3892712,\; -0.7768,\; 0.3875307]$, $a = [1,\; -1.981899,\; 0.9820444]$ (high-pass / sub-bass rolloff).
     - **Pre-EQ 2 (`s_pre2`)**: $b = [0.7768,\; -0.5849733,\; 0.0330592]$, $a = [1,\; -0.4771571,\; 0.0186363]$ (mid/high voicing filter).
     - **Pre-EQ 3 (`s_pre3`)**: $b = [0.7768,\; 0.4037588,\; 0.0276846]$, $a = [1,\; -0.9290855,\; 0.1270388]$ (low-pass / pre-clipping bandwidth shaping).

2. **`8×` Polyphase Upsampling, Rational Soft Clipper & `40`-Tap FIR Decimation**
   - Maintains a 5-sample input history `s_int_x[0..4]` and computes 8 interpolated sub-samples (`352.8 kHz`) using the 8-phase, 5-tap polyphase filter `numInt18K[8][5]` scaled by `8.0f`:
     $$u_p = 8.0 \sum_{m=0}^{4} \text{numInt18K}[p][m]\, x[n - m], \quad p \in \{0,\dots,7\}$$
   - Applies a symmetric rational waveshaper to every oversampled point:
     $$f(u) = \operatorname{sgn}(u) \cdot \frac{0.9842\, |u|}{|u| + 0.06552}$$
     where $\operatorname{sgn}(u) = -1$ for $u < 0$ and $+1$ for $u \ge 0$, asymptotically saturating at $\pm 0.9842$ with linear small-signal slope $\approx 15.02$.
   - Shifts the 40-sample decimation delay line `s_dec_y[40]` up by 8 samples (`memmove`), inserts `clipped[p]` at `s_dec_y[7 - p]`, and computes the linear-phase symmetric 40-tap decimation FIR using `numDec18K[20]`:
     $$y_{\text{dec}}[n] = \sum_{k=0}^{19} \big(s_{\text{dec\_y}}[k] + s_{\text{dec\_y}}[39 - k]\big)\, \text{numDec18K}[k]$$

3. **3rd-Order Interactive Tone Stack (`s_tone`, `sub_00030BD8`)**
   - Recomputed whenever `s_bass_cur != s_bass_target`, `s_mid_cur != s_mid_target`, or while `s_treble_cur` is slewing (`s_treble_cur != s_treble_target`).
   - Evaluates bilinear-transformed passive tone-stack polynomials in $(b, m, t, bm, bt, mt, m^2)$ for `s_tone_b[0..3]` and `s_tone_a[0..3]` (notice `s_tone_a` is independent of `t`, consistent with a buffered/output-wiper Treble potentiometer).
   - Processed in Direct Form I normalized by `s_tone_a[0]`:
     $$y[n] = \frac{1}{a_0}\left(\sum_{k=0}^{3} b_k x[n-k] - \sum_{k=1}^{3} a_k y[n-k]\right)$$

4. **Output Makeup Gain, Stereo Handling & Bypass**
   - Multiplies tone-stack output by `2.5f * s_master_cur` and writes dual-mono to `data[i]` and `data[i + 1]` (left input `data[i]` only).
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample slewing for `Gain`, `Master`, and `Treble` continues to run each stereo frame, while audio samples pass through untouched; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`352800 Hz` internal `8×` oversampled clipping stage).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 416 bytes / 104 floats)**:
  - `+0x000..+0x024`: 5 knob target/current pairs (`Gain`, `Master`, `Bass`, `Middle`, `Treble`).
  - `+0x028..+0x0A8`: coefficients and delay lines for `s_pre1`, `s_pre2`, `s_pre3`.
  - `+0x0AC..+0x0E8`: 3rd-order tone stack `s_tone_b[4]`, `s_tone_a[4]`, `s_tone_x[4]`, `s_tone_y[4]`.
  - `+0x0EC..+0x0FC`: 5-tap polyphase interpolator history `s_int_x[5]`.
  - `+0x100..+0x19C`: 40-tap FIR decimation history `s_dec_y[40]`.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`, `Treble`)
  - Pre-clipper drive scale = `70.0f * 0.7f` (`49.0f`)
  - Soft-clipper constants = `0.9842f` (asymptote), `0.06552f` (knee)
  - Post-tone output makeup gain = `2.5f`
  - Plugin-local Bass LUT `kTangerineR100BassCurve[256]` @ `PLUGIN+0x1358` (`0x00031358`)
- **Shared `global.c` Tables**:
  - `B25[256]` (`0x00030E58`)
  - `numInt18K[8][5]` (`0x00031258`)
  - `numDec18K[20]` (`0x000312F8`, indexed via `0x000312F4 + 4`)

Source: [Tangerine_R100.c](../../../Components/Effects/Decompiled/AMP/Tangerine_R100.c)
