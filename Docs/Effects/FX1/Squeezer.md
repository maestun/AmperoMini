# Squeezer

Log-domain feed-forward studio/pedal dynamics compressor featuring adjustable **Threshold** (`0` to `-50 dB`), **Ratio** (`1:1` to `20:1`), **Attack** (`3 ms` to `103 ms`), **Release** (`10 ms` to `1010 ms`), parallel **Blend** (dry/wet mix with a fixed `+16.9 dB` / `7.0×` wet makeup gain), slewed **Output** level, and a post-compression **Tone** tilt/shelving biquad filter.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|---|---|---|---|---|---|---|---|
| `FX1[1]` | `Squeezer` | 8820 B | `0x00023800` | `0x20016C00` | `0x80780000` (unused) | `0x000243B9` | `0x00024599` |
| `FX2_DRV[17]` | `Squeezer` | 8820 B | `0x00029C00` | `0x20019000` | `0x803E0000` (unused) | `0x0002A7B9` | `0x0002A999` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|---|---|---|---|
| `knob[0]` | `Threshold` | `t = knob[0] * (1.0f / 255.0f)`; `threshold_dB = -50.0f * t` (`0.0` to `-50.0 dB`) | Hard-knee compression threshold in dB |
| `knob[1]` | `Ratio` | `r = knob[1] * (1.0f / 255.0f)`; `ratio = 1.0f + 19.0f * r` (`1.0:1` to `20.0:1`) | Gain reduction ratio above threshold |
| `knob[2]` | `Output` | `target = knob[2] * (1.0f / 255.0f)`, linear slew `±0.005` / block | Post-blend output level (`0.0×` to `1.0×`) |
| `knob[3]` | `Attack` | `a = pow6[knob[3]]`; `t_atk = (float)((double)a * 0.1 + 0.003)` (`3 ms` to `103 ms`), `alphaA = expf(-2.1972f / (t_atk * 44100.0f))` | Attack 1-pole smoothing coefficient (`10%–90%` time constant via `ln(1/9) ≈ -2.1972`) |
| `knob[4]` | `Release` | `rel = pow3[knob[4]]`; `t_rel = (float)((double)rel + 0.01)` (`10 ms` to `1010 ms`), `alphaR = expf(-2.1972f / (t_rel * 44100.0f))` | Release 1-pole smoothing coefficient |
| `knob[5]` | `Tone` | `tone = knob[5] * (1.0f / 255.0f)` (`0.0` to `1.0`) | Linearly morphs numerator and denominator of the post-blend tilt/shelving biquad (`tone = 0.5` is flat `-1`) |
| `knob[6]` | `Blend` | `target = knob[6] * (1.0f / 255.0f)`, linear slew `±0.005` / block | Parallel dry/wet mix (`0.0` = dry, `1.0` = compressed wet) |

## DSP Signal Flow & Algorithm

```text
                ┌────────────────── Dry: (1 - blend) ────────────────────┐
                │                                                        ▼
data[i] (L) ──┬─┼─► [|x| -> 20*log10] ─► [Hard-Knee Gain Computer]       │
              │ │                                  │                     │
              │ │                                  ▼                     │
              │ │                        [Attack/Release 1-Pole          │
              │ │                         Log-Domain Smoother]           │
              │ │                                  │                     │
              │ │                                  ▼                     │
              │ │                          [10^(yL / 20)]                │
              │ │                                  │                     │
              │ └───────────────────────────► (*) ─┴─► (* 7.0f * blend) ─(+)─► (* output)
                                                                                   │
                                                                                   ▼
                                                                        [Tone Tilt Biquad]
                                                                               │
                                                                               ├──► data[i]   (L)
                                                                               └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Parameter Capture & Slew (`0x000245AC..0x000246BC`)**
   - Reads all 7 knobs once per block. `Threshold`, `Ratio`, `Output`, `Tone`, and `Blend` are linearly normalized by `1/255` (`0.00392156886f`); `Attack` uses `pow6[256]` and `Release` uses `pow3[256]`.
   - `Output` and `Blend` are slewed linearly by `±0.005f` per processing block to prevent zipper noise.
   - `Attack`, `Release`, and `Tone` coefficients are lazily recomputed inside the sample loop only when their current values differ from cached previous values.

2. **Log-Domain Gain Computer & Smooth Branching Peak Detector (`0x0002480C..0x00024886`)**
   - Converts instantaneous absolute sample amplitude to decibels:
     $$x_g = 20 \log_{10}(|x[n]|)$$
   - Hard-knee static transfer curve with `T = -50 * threshold` and `R = 1 + 19 * ratio`:
     $$y_g = \begin{cases} x_g, & x_g < T \\ T + \dfrac{x_g - T}{R}, & x_g \ge T \end{cases}$$
   - Instantaneous gain reduction in dB: $x_L = y_g - x_g \le 0$.
   - Decoupled 1-pole exponential smoother (attack when $x_L \le y_L[n-1]$, release when $x_L > y_L[n-1]$):
     $$y_L[n] = \alpha \, y_L[n-1] + (1 - \alpha) \, x_L, \quad \alpha = \begin{cases} \alpha_A, & x_L \le y_L[n-1] \\ \alpha_R, & x_L > y_L[n-1] \end{cases}$$
   - Note that the `-2.1972f` numerator in $\alpha = \exp(-2.1972 / (t \cdot f_s))$ corresponds to $\ln(1/9)$, defining the 10%–90% step response time.
   - Linear gain factor: $g[n] = 10^{y_L[n] / 20}$.

3. **Makeup Gain, Parallel Blend & Output Scaling (`0x00024886..0x000248B8`)**
   - Applies a fixed `7.0f` (`+16.90 dB`) makeup gain to the compressed path, blends with the dry input, and scales by the slewed `Output` level:
     $$m[n] = \big((1 - \text{blend}) \cdot x[n] + \text{blend} \cdot 7.0 \cdot g[n] \cdot x[n]\big) \cdot \text{output}$$

4. **Post-Compression Tone Biquad (`0x000248B8..0x00024918`)**
   - Unnormalized Direct-Form I biquad whose coefficients are affine functions of $t = \text{tone} \in [0, 1]$:
     $$b_0 = t + 1.558255, \quad b_1 = -2.072145\,t - 2.669473, \quad b_2 = 1.064001\,t + 1.132718$$
     $$a_0 = t - 2.558255, \quad a_1 = 4.741618 - 2.072145\,t, \quad a_2 = 1.064001\,t - 2.196719$$
   - At `tone = 0.5`, $b_k = -a_k$ for all $k$, yielding a flat magnitude response with polarity inversion ($H(z) = -1$); sweeping toward `0` tilts warm/dark, and sweeping toward `1` tilts bright.
   - Processes mono left input `data[i]` and writes dual-mono output to `data[i]` and `data[i + 1]`.

5. **Bypass Behavior**
   - When `*moduleSwitch == 0`, the loop skips sample processing and leaves `data` unmodified (hard bypass; `bypassType` is unused).

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`44100.0f`).
- **DTCM (`FX1_RAM = 0x20016C00`, `124 B` total)**:
  - `+0x00..+0x0F`: `attack_time`, `alpha_a`, `release_time`, `alpha_r`
  - `+0x10`: `yL_prev` (smoothed gain reduction in dB)
  - `+0x14..+0x4B`: 7 `{cur, prev}` parameter pairs (`threshold`, `ratio`, `output`, `attack`, `release`, `tone`, `blend`)
  - `+0x4C..+0x57`: `tone_x[3]`
  - `+0x58..+0x63`: `tone_y[3]`
  - `+0x64..+0x6F`: `tone_b[3]`
  - `+0x70..+0x7B`: `tone_a[3]`
- **SDRAM**: Unused (`0x80780000` assigned to FX1 slot, not accessed).
- **Key Numeric Constants**: `0.00392156886f` (`1/255`), `0.005f` (slew), `0.1` / `0.003` (double, attack ms), `0.01` (double, release ms), `-2.1972f`, `44100.0f`, `-50.0f`, `19.0f`, `20.0f`, `10.0f`, `7.0f`, tone polynomial constants (`1.558255f`, `-2.072145f`, `2.669473f`, `1.064001f`, `1.132718f`, `2.558255f`, `4.741618f`, `2.196719f`).
- **Shared `global.c` Lookup Tables**:
  - `pow3[256]` (`0x00025048`) — Release taper
  - `pow6[256]` (`0x00025448`) — Attack taper

## Decompiled Source

- [Squeezer.c](../../../Components/Effects/Decompiled/FX1/Squeezer.c)
