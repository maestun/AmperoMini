# Superstar Drive

**Superstar Drive** is a high-gain boutique/American-voiced tube amplifier model (`AMP[13]`) featuring dual pre-clipping gain-shaping stages, a 3rd-order passive `Bass`/`Middle`/`Treble` tone stack, and a `4×` oversampled dynamic-sag exponential clipper. An envelope follower (`50 ms` 2nd-order critically-damped LPF) tracks the pre-clipper signal amplitude and modulates both the clipper's drive slope (`5.0 + 17.0 * env`) and sag compression (`max(0.04, 1 / (1 + 3 * k_drive))`) before `40`-tap `15 kHz` anti-aliasing decimation (`coeffAntiAliasing4x15k`) and `130.0×` dual-mono output scaling.

Decompiled source: [Superstar_Drive.c](../../../Components/Effects/Decompiled/AMP/Superstar_Drive.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[13]` *(primary)* | `SuperStarDrive` | 15264 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030D81` | `0x00030FFD` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow1_5[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Controls Stage 4 1st-order gain-shaping IIR (`* 25.0f`) |
| `knob[1]` | **Drive** | `s_drive_table[knob[1]]` (`0.0 .. 1.0`, custom log taper), slewed `±0.0001f` / sample | Controls Stage 2 1st-order pre-tone drive IIR (`* 30.0f`) |
| `knob[2]` | **Master** | `pow2_5[knob[2]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Controls Stage 5a Post-EQ biquad (paired with fixed `0.125f` bias parameter) |
| `knob[3]` | **Bass** | `s_bass_table[knob[3]]` (`0.0 .. 1.0`, custom deep-log taper) | Controls Stage 3 3rd-order tone-stack IIR low-band response |
| `knob[4]` | **Middle** | `(float)knob[4] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Controls Stage 3 3rd-order tone-stack IIR mid-band response |
| `knob[5]` | **Treble** | `pow3[knob[5]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Controls Stage 3 3rd-order tone-stack IIR high-band response |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre-EQ BQ1] ─► [Drive 1st-Order IIR × 30] ─► [3rd-Order Tone Stack (B/M/T)]
                                                                            │
                                                                            ▼
                 ┌────────────────────────────────── [Gain 1st-Order IIR × 25]
                 │
                 ▼
          [Master Post-EQ BQ2] ─┬─► [|x| + 50ms 2nd-Order Env LPF] ─► k_drive, sag_scale
                                │                                           │
                                ▼                                           ▼
                       [4× Linear Upsample] ────────────────► [Exponential Clipper]
                                                                            │
                                                                            ▼
data[i] (L), data[i+1] (R) ◄─── [× 130.0] ◄─── [40-Tap 15kHz AA FIR] ◄──────┘
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Bypass**
   - `Gain`, `Drive`, `Master`, `Middle`, `Treble`, and an internal fixed `0.125f` post-EQ bias parameter slew linearly by `±0.0001f` per sample at the top of the sample loop. (`Bass` updates immediately without slew.)
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.
   - Coefficient blocks for `Drive`, `Tone Stack`, `Gain`, and `Post-EQ` are recomputed whenever their controlling parameters change.

2. **Fixed Pre-EQ Biquad (Stage 1)**
   - Direct Form I biquad (`a0 = 1.0`):
     $$b = [61.19267,\; -114.8034,\; 53.62115], \quad a = [1.0,\; -1.874851,\; 0.8751769]$$

3. **Drive 1st-Order IIR & 3rd-Order Tone Stack (Stages 2 & 3)**
   - **Drive (`d = s_drive_cur`)**: 1st-order high-pass/shelf followed by `× 30.0f` gain:
     $$b = [0.1795869\,d,\; -0.1795869\,d], \quad a = [d + 0.1818451,\; -0.9917814\,d - 0.1773286]$$
   - **Tone Stack (`b = s_bass_prev`, `m = s_mid_cur`, `t = s_treb_cur`)**: 3rd-order IIR (`b[0..3]`, `a[0..3]`) computed by `update_tone_coeffs` (`sub_00031864`) as multilinear polynomials in `b`, `m`, `t`, `b*m`, and `b*t`.

4. **Gain 1st-Order IIR & Master Post-EQ Biquad (Stages 4 & 5a)**
   - **Gain (`g = s_gain_cur`)**: 1st-order IIR followed by `× 25.0f` gain:
     $$b = [g^2 - 1.176482\,g,\; 0.9875178\,g - g^2], \quad a = [g^2 - g - 0.1764822,\; g - g^2 - 0.01248224]$$
   - **Post-EQ (`m = s_master_cur`, `k = 0.125f`)**: Biquad (`update_post_coeffs`, `sub_000319EC`) with quadratic dependence on `m` and linear dependence on `k`.

5. **50 ms Envelope Follower & 4× Oversampled Dynamic-Sag Clipper (Stages 5b & 6)**
   - **Envelope Follower**: `alpha = expf(-log(9.0) / 2205.0)` (`50 ms` 10%–90% step response at `44.1 kHz`) drives a critically-damped 2nd-order LPF on `|post_y|`:
     $$b = [(1 - \alpha)^2,\; 0,\; 0], \quad a = [1.0,\; -2\alpha,\; \alpha^2]$$
   - **Dynamic Sag Parameters**:
     $$k_{\text{drive}} = 5.0 + 17.0\,\text{env}, \qquad \text{sag\_scale} = \max\!\left(0.04,\; \frac{1.0}{1.0 + 3.0\,k_{\text{drive}}}\right)$$
   - **4× Linear Upsampling & Exponential Waveshaper**: Interpolates 4 sub-samples between `s_os_x_prev` and `post_y` (`dx = (post_y - s_os_x_prev) / 3.0f`), applying:
     $$f(u) = \begin{cases} 0.1\,(1 - e^{-k_{\text{drive}} u}) \cdot \text{sag\_scale}, & u > 0 \\ -0.1\,(1 - e^{k_{\text{drive}} u}) \cdot \text{sag\_scale}, & u \le 0 \end{cases}$$
   - **40-Tap AA Decimation & Output**: Shifts the 4 sub-samples into `s_aa_buf[40]`, convolves with `coeffAntiAliasing4x15k[40]`, scales by `130.0f`, and writes dual-mono samples to `data[i]` and `data[i + 1]`.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 488 bytes `0x000..0x1E7`)**:
  - `+0x000..+0x03C`: Oversampling delay pair (`s_os_x_cur/prev`) and parameter targets/slewed state.
  - `+0x040..+0x08C`: `s_pre1_a[2]`, Stage 2 Drive IIR, Stage 4 Gain IIR, and `s_env_a[2]`.
  - `+0x090..+0x0F0`: Stage 1 Pre-EQ biquad (`b, x, y`) and Stage 3 Tone Stack 3rd-order IIR (`b, a, x, y`).
  - `+0x0F4..+0x144`: Stage 5a Post-EQ biquad and Stage 5b envelope follower numerator/state.
  - `+0x148..+0x1E4`: `s_aa_buf[40]` (`160` bytes) for 40-tap 15 kHz AA decimation FIR.
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (`0x00032574`) — Gain knob curve
  - `pow2_5[256]` (`0x00032974`) — Master knob curve
  - `pow3[256]` (`0x00032D74`) — Treble knob curve
  - `coeffAntiAliasing4x15k[40]` (`0x00033978`) — 40-tap 4× 15 kHz anti-aliasing decimation FIR
- **Plugin-Local RODATA Tables**:
  - `s_drive_table[256]` (`PLUGIN+0x3174`), `s_bass_table[256]` (`PLUGIN+0x3574`)
