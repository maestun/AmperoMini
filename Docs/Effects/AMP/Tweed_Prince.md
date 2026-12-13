# Tweed Prince

**Tweed Prince** is a Fender Tweed Princeton-style single-channel vintage combo amp model. It processes the mono left input through an input attenuation stage (`×0.25`) and two fixed pre-EQ biquads (`bq0`, `bq1`), followed by a coupled `Volume`/`Tone` 2nd-order pre-emphasis IIR (`bq2`) and a fixed high-shelf/sub-bass-cut biquad (`bq3`). The signal is then scaled by `3.0 * Volume^2` into a `4×` oversampled (`176.4 kHz`) symmetric exponential tube clipper (`±0.05 * (1 - exp(-50|x|))`) with a `40`-tap `15 kHz` anti-aliasing FIR decimation filter (`coeffAntiAliasing4x15k`). Post-clipping shaping passes through five cascaded fixed voicing biquads (`bq4`–`bq8`) modeling the power-stage/output-transformer frequency contour, before applying `×448.0 * 0.88 * 0.8 * Output` makeup gain and dual-mono output.

Decompiled source: [Tweed_Prince.c](../../../Components/Effects/Decompiled/AMP/Tweed_Prince.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[8]` *(primary)* | `TweedPrince` | 4688 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x000304D9` | `0x00030835` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `(float)knob[0] * d255` (`0.0 .. 1.0`), slewed `±0.0005f` / sample | Controls both the coupled `Volume`/`Tone` pre-EQ (`bq2`) and quadratic pre-clipping drive (`× 5.0 * vol^2 * 0.6`) |
| `knob[1]` | **Tone** | `(float)knob[1] * d255` (`0.0 .. 1.0`), slewed `±0.0005f` / sample | Adjusts treble brightness and mid-band tilt in the coupled `Volume`/`Tone` pre-clipping biquad (`bq2`) |
| `knob[2]` | **Output** | `(float)knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0005f` / sample | Linear output level scaling (`out = y8 * s_out_cur * 448.0f * 0.88f * 0.8f`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 0.25] ─► [Pre BQ0] ─► [Pre BQ1] ─► [Vol/Tone BQ2] ─► [Pre BQ3] ─► [× 3.0 · Vol²]
                                                                                          │
                                                                                          ▼
                                                                               [4× Linear Upsample]
                                                                                          │
                                                                                          ▼
                                                                             [Exp Tube Soft Clipper]
                                                                              ±0.05*(1 - exp(-50|u|))
                                                                                          │
                                                                                          ▼
                                                                            [40-Tap 15kHz AA FIR Decim]
                                                                             (coeffAntiAliasing4x15k)
                                                                                          │
                                                                                          ▼
data[i] (L), data[i+1] (R) ◄── [× 448·0.88·0.8·Out] ◄── [Post BQ8] ◄── ... ◄── [Post BQ5] ◄── [Post BQ4]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing**
   - Every active sample, `s_tone_cur` and `s_out_cur` are linearly ramped toward their targets by `0.0005f` per sample (`2000` samples = `~45.35 ms` for a `0.0 -> 1.0` sweep at `44.1 kHz`).
   - Whenever `s_vol_cur != s_vol_target` or the updated `s_tone_cur != s_tone_target`, `s_vol_cur` is ramped by `0.0005f` per sample and `update_vol_tone_bq(s_vol_cur, s_tone_cur)` recomputes `bq2`.

2. **Input Attenuation & Fixed Pre-EQ Biquads (Stages 1–2)**
   - Reads mono left input `data[i]` and scales by `0.25f`.
   - **Pre BQ0** (`a0 = 1.0`):
     $$b = [0.756456,\; -1.384684,\; 0.6282426], \quad a = [1.0,\; -1.829371,\; 0.8293945]$$
     Subtle DC/low-end conditioning (`-2.48 dB` @ `20 Hz` to `-2.42 dB` @ `10 kHz`).
   - **Pre BQ1** (`a0 = 1.0`):
     $$b = [1.384684,\; 1.039844,\; 0.068553], \quad a = [1.0,\; 0.6648962,\; 0.0033078]$$
     Gentle preamp high-frequency roll-off (`+3.49 dB` passband tapering to `+2.55 dB` @ `15 kHz`).

3. **Coupled Volume / Tone 2nd-Order Filter (`bq2`, Stage 3)**
   - Unnormalized Direct Form I 2nd-order filter parameterized by `vol = s_vol_cur` and `tone = s_tone_cur`, evaluated with division by $a_0$:
     - $b_0 = 0.002267574\,\text{vol} + \text{tone}\cdot\text{vol}$
     - $b_1 = -2\,\text{tone}\cdot\text{vol}$
     - $b_2 = \text{tone}\cdot\text{vol} - 0.002267574\,\text{vol}$
     - $a_0 = 1.020408\,\text{tone} + 0.002834467\,\text{vol} + \text{tone}\cdot\text{vol} - \text{tone}^2 + 0.002900026$
     - $a_1 = 2\,\text{tone}^2 - 2\,\text{tone}\cdot\text{vol} - 2\,\text{tone} + 0.0001311182$
     - $a_2 = 0.9795918\,\text{tone} - 0.002834467\,\text{vol} + \text{tone}\cdot\text{vol} - \text{tone}^2 - 0.002768908$
   - At `vol = 0.5`, raising `tone` from `0.0` to `1.0` boosts `1 kHz` from `-11.68 dB` to `-1.54 dB` and `10 kHz` from `-11.48 dB` to `-0.01 dB`.

4. **Pre-Clipping Biquad (`bq3`) & Quadratic Drive Gain (Stage 4)**
   - **Pre BQ3** (`a0 = 1.0`):
     $$b = [2.276608,\; -4.152267,\; 1.875738], \quad a = [1.0,\; -1.818082,\; 0.8191247]$$
     Low-end tightener / high-shelf boost (`-0.09 dB` @ `20 Hz`, `+4.88 dB` @ `50 Hz`, `+7.17 dB` above `2.5 kHz`).
   - Drive scaling into the oversampler: `s_os_x_cur = y3 * 5.0f * s_vol_cur * s_vol_cur * 0.6f` (equivalent to `3.0f * Volume^2`).

5. **4× Oversampled Exponential Tube Clipper & Anti-Aliasing FIR (Stage 5)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `s_os_x_cur` with step `dx = (s_os_x_cur - s_os_x_prev) / 3.0f`: $u_k = x_{\text{prev}} + k \cdot dx$ for $k \in \{0, 1, 2, 3\}$.
   - Applies the symmetric exponential tube clipper `clip_tube_exp`:
     $$f(u) = \begin{cases} 0.05\,(1 - e^{-50u}), & u > 0 \\ -0.05\,(1 - e^{50u}), & u \le 0 \end{cases}$$
   - Shifts the 40-tap FIR delay line `s_aa_buf[40]` by 4 samples (`memmove`), inserts `c0..c3` at indices `3..0`, and decimates via dot product against `coeffAntiAliasing4x15k[40]`.

6. **Cascaded Post-Clipping Voicing Biquads (`bq4`–`bq8`, Stages 6–10)**
   - Five fixed `a0 = 1.0` biquads shape the power-amp / speaker-load resonance:
     - **Post BQ4**: $b = [0.5913554,\; -1.176791,\; 0.5855628]$, $a = [1.0,\; -1.995813,\; 0.9960305]$ — narrow `~100 Hz` combo resonance peak (`+3.03 dB` @ `100 Hz`, `-4.59 dB` passband).
     - **Post BQ5**: $b = [0.605462,\; -1.176791,\; 0.5733056]$, $a = [1.0,\; -1.741111,\; 0.7482538]$ — `~500 Hz` notch (`-17.19 dB` @ `500 Hz`, `-11.21 dB` @ `20 Hz`, `-3.44 dB` @ `15 kHz`).
     - **Post BQ6**: $b = [0.6943142,\; -1.176791,\; 0.4837825]$, $a = [1.0,\; -1.89332,\; 0.8968846]$ — `~500 Hz` midrange peak (`+6.13 dB` @ `500 Hz`, `-7.93 dB` @ `20 Hz`, `-4.10 dB` @ `15 kHz`).
     - **Post BQ7**: $b = [1.176791,\; 0.7960842,\; 0.0410053]$, $a = [1.0,\; 0.6752984,\; 0.0551797]$ — gentle presence tilt (`+1.32 dB` below `1 kHz` to `+1.61 dB` @ `15 kHz`).
     - **Post BQ8**: $b = [1.176791,\; 0.8878797,\; 0.233522]$, $a = [1.0,\; 1.266886,\; 0.5781204]$ — upper-treble presence lift (`-1.85 dB` below `2.5 kHz` rising to `+3.32 dB` @ `15 kHz`).

7. **Output Stage, Stereo Handling & Bypass**
   - Scales `y8` by `s_out_cur * 448.0f * 0.88f * 0.8f` (`315.392 * Output`) and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 596 bytes `0x000..0x253`)**:
  - `+0x000..+0x020`: Smoothed parameter pairs (`s_vol_target/cur`, `s_tone_target/cur`, `s_out_target/cur`), `s_unused_one` (`1.0f`), and oversampler history (`s_os_x_prev`, `s_os_x_cur`).
  - `+0x024..+0x060`: Normalized feedback coefficients `a[2]` for fixed biquads `bq0`, `bq1`, `bq3`–`bq8`.
  - `+0x064..+0x1B0`: Feedforward coefficients `b[3]` and Direct Form I `x[3]`/`y[3]` delay lines for `bq0`–`bq8` (including `s_bq2_a[3]` at `+0x0B8`).
  - `+0x1B4..+0x253`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.003921569f` at `PLUGIN+0x10EC`)
  - Parameter slew rate: `0.0005f` per sample
  - Input attenuation: `0.25f`; pre-clip drive multipliers: `5.0f * Volume^2 * 0.6f`; output makeup multipliers: `448.0f * 0.88f * 0.8f`
  - Tube clipper saturation ceiling: `±0.05f`, exponential hardness `50.0f`
- **Shared `global.c` Tables**:
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x000310F0`): 40-tap `15 kHz` 4× decimation FIR coefficients.
