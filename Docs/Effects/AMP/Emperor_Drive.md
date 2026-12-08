# Emperor Drive

**Emperor Drive** is a high-gain British/boutique tube amplifier model (`AMP[12]`). It scales the incoming mono guitar signal quadratically by `Gain` (`200.0 * gain^2`), shapes the pre-clipping response with a fixed 1st-order pre-filter and cascaded `Bass` and `Middle` Direct Form I biquads, and drives an `8×` polyphase-interpolated (`352.8 kHz`) rational soft-clipper (`0.1677 * x / (|x| + 0.08215)`) decimated by a `40`-tap symmetric `18 kHz` FIR (`numDec18K`). Post-distortion shaping uses a `3rd`-order `Treble` + `Master` bright-cap IIR filter followed by a `Presence` biquad before `15.0 * Master` dual-mono output scaling.

Decompiled source: [Emperor_Drive.c](../../../Components/Effects/Decompiled/AMP/Emperor_Drive.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[12]` *(primary)* | `EmperorDrive` | 9652 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030285` | `0x00030561` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `0.3f + 0.7f * s_gain_table[knob[0]]` (`0.3 .. 0.5671`), slewed `±0.0001f` / sample | Quadratic input drive scaling (`200.0f * gain * gain`) |
| `knob[1]` | **Presence** | `1.0f - s_pres_table[knob[1]]` (`0.0 .. 1.0`, reverse-log taper) | Updates Stage 6 Presence biquad coefficients |
| `knob[2]` | **Master** | `(float)knob[2] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Interacts with Treble in Stage 5 bright-cap 3rd-order IIR and sets final output level (`* 15.0f`) |
| `knob[3]` | **Bass** | `C25[knob[3]]` (`0.0 .. 1.0`) | Updates Stage 2 Bass biquad coefficients |
| `knob[4]` | **Middle** | `A25[knob[4]]` (`0.0 .. 1.0`) | Updates Stage 3 Middle biquad coefficients |
| `knob[5]` | **Treble** | `s_treb_table[knob[5]]` (`0.0 .. 1.0`, custom log taper) | Updates Stage 5 3rd-order Treble/Master IIR coefficients |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 200.0 * Gain^2] ─► [1st-Order Pre-IIR] ─► [Bass Biquad] ─► [Middle Biquad]
                                                                                     │
                                                                                     ▼
                                                                    [8× FIR Interp (numInt18K)]
                                                                                     │
                                                                                     ▼
                                                                    [Rational Clipper (|x|)]
                                                                                     │
                                                                                     ▼
                                                                    [40-Tap Sym FIR (numDec18K)]
                                                                                     │
                                                                                     ▼
data[i] (L), data[i+1] (R) ◄─── [× 15.0 * Master] ◄─── [Presence Biquad] ◄─── [Treble/Master 3rd-Order IIR]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Bypass**
   - `Gain` (`s_gain_cur`) and `Master` (`s_master_cur`) slew linearly toward their targets by `±0.0001f` per stereo sample at the top of the sample loop (even when bypassed).
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.
   - Coefficient blocks for `Bass`, `Middle`, `Treble/Master` (`s_treb_prev != s_treb_target || s_master_cur != s_master_target`), and `Presence` are recomputed lazily whenever the corresponding parameter changes.

2. **Pre-Gain & 1st-Order Pre-IIR (Stage 1)**
   - Scales mono left input `data[i]` by `200.0f * s_gain_cur * s_gain_cur`.
   - Applies fixed 1st-order IIR high-pass/shelf pre-emphasis:
     $$y[n] = 1.048771\,x[n] - 0.8439329\,x[n-1] + 0.8927039\,y[n-1]$$

3. **Bass & Middle Biquads (Stages 2 & 3)**
   - **Bass (`b = C25[knob[3]]`)**: Direct Form I biquad (`a0 = b + 0.01308201`):
     $$b_0 = 0.01278746 + 0.9282434\,b,\quad b_1 = -1.856487\,b - 0.01687715,\quad b_2 = 0.004089691 + 0.9282434\,b$$
     $$a_0 = b + 0.01308201,\quad a_1 = -1.856487\,b - 0.01680992,\quad a_2 = 0.003862377 + 0.8564868\,b$$
   - **Middle (`m = A25[knob[4]]`)**: Direct Form I biquad:
     $$b_0 = m + 0.2855689,\quad b_1 = a_1 = -1.873559\,m - 0.5614941,\quad b_2 = 0.2770721 + 0.8735586\,m$$
     $$a_0 = m + 0.3235013,\quad a_2 = 0.2391396 + 0.8735586\,m$$

4. **8× Oversampled Rational Soft-Clipper (Stage 4)**
   - Shifts `mid_y` into a 5-sample history buffer `s_int_buf[5]` and evaluates 8 polyphase sub-samples using `numInt18K[8][5]` scaled by `8.0f` (`352.8 kHz` effective rate).
   - Applies symmetric soft saturation to each sub-sample $u$:
     $$f(u) = \frac{0.1677\,u}{|u| + 0.08215}$$
   - Shifts the 8 clipped sub-samples (reversed order `ws[7..0]`) into a 40-tap delay line `s_dec_buf[40]` and decimates via the symmetric 20-pair dot product with `numDec18K[20]`.

5. **3rd-Order Treble/Master Tone Stack & Presence Biquad (Stages 5 & 6)**
   - **Treble/Master 3rd-Order IIR (`update_treble_master_coeffs`)**: Computes 4 numerator (`b[0..3]`) and 4 denominator (`a[0..3]`) coefficients as bivariate polynomials in `t = s_treb_prev`, `m = s_master_cur`, `tm`, `t * m^2`, and `m^2`, modeling a tone stack with a Master-volume bright capacitor.
   - **Presence (`p = s_pres_prev`)**: Direct Form I biquad:
     $$b_0 = 1.035669 - 0.9993705\,p,\quad b_1 = 1.998741\,p - 2.063216,\quad b_2 = 1.027547 - 0.9993705\,p$$
     $$a_0 = p - 1.01483,\quad a_1 = 2.020228 - 1.998741\,p,\quad a_2 = 0.998741\,p - 1.005408$$

6. **Output Scaling & Stereo Handling (Stage 7)**
   - Multiplies `pres_y` by `s_master_cur * 15.0f` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`352800.0f` Hz internal 8× oversampled waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 468 bytes `0x000..0x1D3`)**:
  - `+0x000..+0x02C`: Parameter targets, previous values, and slewed `s_gain_cur` / `s_master_cur`.
  - `+0x030..+0x04C`: Stage 1 1st-order Pre-IIR coefficients and state.
  - `+0x050..+0x07C`: Stage 2 Bass biquad coefficients and state.
  - `+0x080..+0x0AC`: Stage 3 Middle biquad coefficients and state.
  - `+0x0B0..+0x0EC`: Stage 5 Treble/Master 3rd-order IIR coefficients and state.
  - `+0x0F0..+0x11C`: Stage 6 Presence biquad coefficients and state.
  - `+0x120..+0x130`: `s_int_buf[5]` (`20` bytes) for 8× polyphase interpolation.
  - `+0x134..+0x1D0`: `s_dec_buf[40]` (`160` bytes) for 40-tap symmetric decimation FIR.
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `A25[256]` (`0x00031044`) — Middle knob taper
  - `C25[256]` (`0x00031444`) — Bass knob taper
  - `numInt18K[8][5]` (`0x00031844`, `PLUGIN+0x1844`) — 8× polyphase interpolation FIR
  - `numDec18K[20]` (`0x000318E4`, accessed via pre-decremented base `0x000318E0`) — 40-tap symmetric 18 kHz decimation FIR
- **Plugin-Local RODATA Tables**:
  - `s_gain_table[256]` (`PLUGIN+0x1944`), `s_pres_table[256]` (`PLUGIN+0x1D44`), `s_treb_table[256]` (`PLUGIN+0x2144`)
