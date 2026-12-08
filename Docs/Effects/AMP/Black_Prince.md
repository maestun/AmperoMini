# Black Prince

**Black Prince** is a Fender Blackface Princeton-style guitar amplifier model (`AMP[9]`). It boosts the mono input signal through three cascaded fixed pre-gain biquads (`+47.97 dB`), shapes the tone through a 3rd-order `Bass`/`Treble` Fender-style tone-stack IIR, scales drive level by `Volume * 0.08`, and feeds a `4×` linear-interpolated oversampled (`176.4 kHz`) symmetric exponential clipper (`±10.0 * (1 - exp(-2|u|))`) with a `40`-tap `15 kHz` anti-aliasing FIR decimation filter (`coeffAntiAliasing4x15k`). Post-clipper amp voicing uses a 13-stage fixed biquad cascade followed by `Output * 10.56` scaling written dual-mono to `L`/`R`.

Decompiled source: [Black_Prince.c](../../../Components/Effects/Decompiled/AMP/Black_Prince.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[9]` *(primary)* | `BlackPrince` | 8424 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x000304D9` | `0x00030B15` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow3[knob[0]]` (`0.0 .. 1.0`, `x^3` LUT), slewed `±0.0005f` / sample | Pre-clipper channel volume / drive gain (`y_ts * s_vol_cur * 0.4f * 0.2f`) |
| `knob[1]` | **Output** | `(float)knob[1] * d255` (`0.0 .. 1.0`), slewed `±0.0005f` / sample | Master output level (`y * s_out_cur * 20.0f * 0.66f * 0.8f`) |
| `knob[2]` | **Bass** | `pow3[knob[2]]` (`0.0 .. 1.0`, `x^3` LUT), slewed `±0.004f` / block | Updates 3rd-order tone-stack IIR low-frequency shelf/poles (`sub_000315BC`) |
| `knob[3]` | **Treble** | `kTreblePow4Table[knob[3]]` (`(i / 255)^4` LUT @ `0x00031B3C`), slewed `±0.004f` / block | Updates 3rd-order tone-stack IIR high-frequency numerator zeros (`sub_000315BC`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre-BQ 1..3 (+48 dB)] ─► [3rd-Order Bass/Treble Tone Stack] ─► [× Volume · 0.4 · 0.2]
                                                                                         │
                                                                                         ▼
                                                                              [4× Linear Upsample]
                                                                                         │
                                                                                         ▼
                                                                             [Symmetric Exp Clipper]
                                                                              ±10.0*(1 - exp(-2|u|))
                                                                                         │
                                                                                         ▼
                                                                             [40-Tap 15kHz AA FIR Decim]
                                                                              (coeffAntiAliasing4x15k)
                                                                                         │
                                                                                         ▼
data[i] (L), data[i+1] (R) ◄── [× Output · 20.0 · 0.66 · 0.8] ◄── [Post-Voicing Biquads 1..13]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing**
   - **Block-rate (`Bass`, `Treble`)**: Once per `Black_Prince_process` call, if `s_bass_cur != s_bass_target || s_treble_cur != s_treble_target`, both are slewed toward their targets by `0.004f` (`0x3B83126F`) and `update_tonestack_filters()` (`sub_000315BC`) recomputes the 3rd-order tone-stack IIR coefficients.
   - **Sample-rate (`Volume`, `Output`)**: Inside the active sample loop (`*moduleSwitch != 0`), `s_vol_cur` and `s_out_cur` are linearly slewed toward their targets by `0.0005f` (`0x3A03126F`) per sample (`2000` samples = `~45.35 ms` for a `0.0 -> 1.0` sweep at `44.1 kHz`).

2. **Fixed Pre-Gain Biquad Cascade (Stages 1–3)**
   - Reads mono left input `data[i]` and processes three cascaded normalized Direct Form I biquads (`a0 = 1.0`):
     - **Pre-BQ 1**: `b = [4.3914132, -8.2119694, 3.8206766]`, `a = [1.0, -1.8696696, 0.8697023]`
     - **Pre-BQ 2**: `b = [6.3976851, 8.2119694, 2.2686555]`, `a = [1.0, 1.2321051, 0.3106444]`
     - **Pre-BQ 3**: `b = [8.2119694, 0.3651200, 0.0289091]`, `a = [1.0, 7.0e-7, 1.55e-5]`
   - Combined passband gain is `+47.97 dB` (`~250×`), gently rolling off to `+46.96 dB` at `15 kHz`.

3. **Bass/Treble 3rd-Order Tone Stack IIR (Stage 4)**
   - Normalized 3rd-order Direct Form I IIR parameterized by `b = s_bass_cur` and `t = s_treble_cur` (`inv_a0 = 1.0f / a0`):
     - $a_0 = 0.001829608 + 1.293242\,b$
     - $a_1 = (-3.482764\,b - 0.001276945) \cdot a_0^{-1}$
     - $a_2 = (3.087558\,b - 0.001828814) \cdot a_0^{-1}$
     - $a_3 = (0.001277739 - 0.8980356\,b) \cdot a_0^{-1}$
     - $b_0 = (0.1118359\,b + 0.001419534\,t + b\,t + 0.0001525625) \cdot a_0^{-1}$
     - $b_1 = (-0.3013585\,b - 0.001417346\,t - 3\,b\,t - 0.0001175084) \cdot a_0^{-1}$
     - $b_2 = (0.2689641\,b - 0.001419534\,t + 3\,b\,t - 0.0001525625) \cdot a_0^{-1}$
     - $b_3 = (0.001417346\,t - 0.07944151\,b - b\,t + 0.0001175084) \cdot a_0^{-1}$
   - Produces the characteristic Fender mid-scoop (`-7.67 dB` @ `50 Hz`, `-20.23 dB` @ `500 Hz`, `-5.48 dB` @ `10 kHz` at `b = 0.5, t = 0.5`; `-6.52 dB` @ `50 Hz`, `-20.52 dB` @ `250 Hz`, `-0.18 dB` @ `10 kHz` at `b = 1.0, t = 1.0`).
   - Output is scaled by `s_vol_cur * 0.4f * 0.2f` (`0.08 * s_vol_cur`) into `s_os_x_cur`.

4. **4× Oversampled Exponential Saturation & Anti-Aliasing FIR (Stage 5)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `s_os_x_cur` with step `dx = (s_os_x_cur - s_os_x_prev) / 3.0f`: $u_k = x_{\text{prev}} + k \cdot dx$ for $k \in \{0, 1, 2, 3\}$.
   - Applies the symmetric exponential saturation clipper `clip_exp_sat`:
     $$f(u) = \begin{cases} 10.0\,(1 - e^{-2u}), & u > 0 \\ -10.0\,(1 - e^{2u}), & u \le 0 \end{cases}$$
   - Shifts the 40-tap FIR delay line `s_aa_buf[40]` by 4 samples (`memmove`), writes `c0..c3` to `s_aa_buf[3..0]`, and decimates via dot product against `coeffAntiAliasing4x15k[40]`.

5. **13-Stage Fixed Post-Clipper Voicing Cascade (Stages 6–18)**
   - Evaluates 13 cascaded normalized Direct Form I biquads (`a0 = 1.0`):
     1. `b = [0.7080820, -1.3102046, 0.6024779]`, `a = [1.0, -1.4930007, 0.4957983]`
     2. `b = [0.6559096, -1.3102046, 0.6543815]`, `a = [1.0, -1.8642243, 0.8679915]`
     3. `b = [0.8161348, -1.3102046, 0.4998594]`, `a = [1.0, -1.9956490, 0.9957039]`
     4. `b = [0.6563511, -1.3102046, 0.6538801]`, `a = [1.0, -1.2362769, 0.4788985]`
     5. `b = [0.7650232, -1.3102046, 0.5801449]`, `a = [1.0, -1.1578434, 0.3087386]`
     6. `b = [1.3102046, -1.1232027, 0.2857145]`, `a = [1.0, -1.9973999, 0.9975335]`
     7. `b = [1.0939791, -1.3102046, 0.2318962]`, `a = [1.0, -0.1628899, 0.0092086]`
     8. `b = [0.9376495, -1.3102046, 0.4862345]`, `a = [1.0, -1.7304004, 0.7883510]`
     9. `b = [1.3102046, -0.4143445, 0.0282004]`, `a = [1.0, -1.0935109, 0.1002011]`
     10. `b = [1.3102046, -0.1997918, 0.0094511]`, `a = [1.0, -0.7152329, 0.4525652]`
     11. `b = [1.3102046, -0.8804083, 0.5944874]`, `a = [1.0, -0.0450257, 0.0703109]`
     12. `b = [0.5662548,  0.1872265, 0.0559824]`, `a = [1.0,  0.5453114, 0.0412387]`
     13. `b = [1.3102046,  1.2427256, 0.2541926]`, `a = [1.0,  1.0818936, 0.3568591]`
   - Combined response shapes the post-clipper voicing (`-14.99 dB` @ `50 Hz`, `-14.09 dB` @ `500–1000 Hz`, rising to `-8.93 dB` @ `10 kHz` and `-4.78 dB` @ `15 kHz`).

6. **Output Stage, Stereo Handling & Bypass**
   - Scales the post-voicing output by `s_out_cur * 20.0f * 0.66f * 0.8f` (`10.56f * s_out_cur`).
   - Processes mono left input `data[i]` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 968 bytes `0x000..0x3C7`)**:
  - `+0x000..+0x01F`: Smoothed parameter pairs (`s_vol_target/cur`, `s_bass_target/cur`, `s_treble_target/cur`, `s_out_target/cur`).
  - `+0x020..+0x028`: `s_init_one` (`1.0f`, unused) and 4× oversampler history (`s_os_x_prev`, `s_os_x_cur`).
  - `+0x02C..+0x043`: Feedback coefficients `a[1..2]` for pre-gain biquads `1..3` (`3 × 2` floats).
  - `+0x044..+0x0AB`: Feedback coefficients `a[1..2]` for post-clipper biquads `1..13` (`13 × 2` floats).
  - `+0x0AC..+0x117`: Pre-gain biquads `1..3` `{ b[3], x[3], y[3] }` (`3 × 9` floats).
  - `+0x118..+0x153`: 3rd-order `Bass`/`Treble` tone-stack IIR (`b[4]`, `a[3]`, `x[4]`, `y[4]`, 15 floats).
  - `+0x154..+0x327`: Post-clipper biquads `1..13` `{ b[3], x[3], y[3] }` (`13 × 9` floats).
  - `+0x328..+0x3C7`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used (`0x81FC0000` unreferenced).
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - Parameter slew rates: `0.004f` per block (`Bass`, `Treble`); `0.0005f` per sample (`Volume`, `Output`)
  - Pre-clipper drive scaling: `0.4f * 0.2f` (`0.08f`); output makeup gain: `20.0f * 0.66f * 0.8f` (`10.56f`)
  - Exponential clipper saturation ceiling: `±10.0f`, hardness `2.0f`
- **Lookup Tables**:
  - `pow3[256]` (`global.c`, embedded at `0x0003173C`): `x^3` taper for `Volume` and `Bass`.
  - `kTreblePow4Table[256]` (embedded at `0x00031B3C` / `PLUGIN+0x1B3C`): full-range `(i / 255)^4` taper for `Treble` (differs from `global.c`'s `pow4[256]` which has `0..2`/`253..255` deadzones).
  - `coeffAntiAliasing4x15k[40]` (`global.c`, embedded at `0x00031F40`): 40-tap `15 kHz` 4× decimation FIR coefficients.
