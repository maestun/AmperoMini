# Baseman Bright

**Baseman Bright** models the Bright channel of a classic Fender '59 Bassman 4×10 tweed guitar amplifier. It drives the mono input through a `×1.1` gain stage and two cascaded fixed preamp biquads (`+36.7 dB` total gain with gentle upper-treble roll-off), followed by a bright-cap 2nd-order `Volume` network, a 3rd-order passive FMV `Bass` / `Middle` / `Treble` tone stack IIR, and a `4×` oversampled (`176.4 kHz`) envelope-modulated exponential diode/tube soft clipper with power-supply sag compression and `40`-tap `15 kHz` anti-aliasing FIR decimation (`coeffAntiAliasing4x15k`). Post-clipping shaping applies an RBJ peaking EQ `Presence` filter centered at `~18.68 kHz` (`0` to `+22.7 dB`) and a `×160.0` makeup gain stage scaled by `Output`.

Decompiled source: [Baseman_Bright.c](../../../Components/Effects/Decompiled/AMP/Baseman_Bright.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[10]` *(primary)* | `BasemanBright` | 16612 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00031889` | `0x00031BA1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow2[knob[0]]` (`0.0 .. 1.0`, `x^2` LUT), slewed `±0.0001f` / sample | Controls the 2nd-order bright-cap `Volume` biquad (and Normal-channel 1st-order `Volume` HPF path) |
| `knob[1]` | **Presence** | `pow1_5[knob[1]]` (`0.0 .. 1.0`, `x^1.5` LUT), direct update | Sets `dBgain = 22.7 * s_pres_cur` (`0` to `+22.7 dB`) on the post-clipping RBJ peaking EQ (`f0 ≈ 18.68 kHz`, `Q = 0.6`) |
| `knob[2]` | **Output** | `(float)knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Linear master output level (`out = y_pres * 160.0f * s_out_cur`) |
| `knob[3]` | **Bass** | `s_pow3_5[knob[3]]` (`0.0 .. 1.0`, embedded `x^3.5` LUT at `0x00033974`), direct update | Updates the 3rd-order FMV Tone Stack IIR (`s_tone_b` and `s_tone_a`) |
| `knob[4]` | **Middle** | `(float)knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Updates the 3rd-order FMV Tone Stack IIR (`s_tone_b` and `s_tone_a`) |
| `knob[5]` | **Treble** | `(float)knob[5] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Updates the 3rd-order FMV Tone Stack IIR numerator (`s_tone_b`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 1.1] ─► [Preamp BQ1] ─► [Preamp BQ2] ─► [Bright Vol BQ] ─► [3rd-Order FMV Tone Stack]
                                                                                         │
                                                                          ┌──────────────┴──────────────┐
                                                                          ▼                             │
                                                                 [abs + 10ms Env LPF]                   │
                                                                          │                             │
                                                                          ▼                             ▼
                                                            (k = 1.4+2*env, comp_gain) ──► [4× Linear Upsample]
                                                                                                        │
                                                                                                        ▼
                                                                                          [Dynamic Exp Soft Clipper]
                                                                                          ±0.15*(1-e^-k|u|)*comp_gain
                                                                                                        │
                                                                                                        ▼
                                                                                         [40-Tap 15kHz AA FIR Decim]
                                                                                          (coeffAntiAliasing4x15k)
                                                                                                        │
                                                                                                        ▼
data[i] (L), data[i+1] (R) ◄── [× 160.0 · Output] ◄────────────────────────────── [Presence Peaking EQ Biquad]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing**
   - Every sample in the frame loop (including when `*moduleSwitch == 0`), `s_vol_cur`, `s_out_cur`, `s_mid_cur`, and `s_treble_cur` ramp linearly toward their targets by `0.0001f` per sample (`10000` samples = `~226.76 ms` for a full `0.0 -> 1.0` sweep at `44.1 kHz`).
   - `s_bass_cur` and `s_pres_cur` jump directly to `s_bass_target` and `s_pres_target` when changed while active (`*moduleSwitch != 0`).
   - Filter coefficients are recomputed lazily: `update_vol_filters` when `s_vol_cur != s_vol_target`, `update_tone_stack` when any of `Bass` / `Middle` / `Treble` changes, and `update_presence_bq` when `Presence` changes.

2. **Input Gain & Fixed Preamp Biquads (Stages 1–2)**
   - Reads mono left input `data[i]` and scales by `1.1f` (`+0.83 dB`).
   - **Preamp Biquad 1** (`a0 = 1.0`):
     $$b = [6.685557,\; -8.514306,\; 1.830792], \quad a = [1.0,\; -1.304119,\; 0.3044809]$$
     Provides `+16.87 dB` (`50 Hz .. 1 kHz`) tapering gently to `+16.35 dB` (`15 kHz`).
   - **Preamp Biquad 2** (`a0 = 1.0`):
     $$b = [8.514306,\; 3.825159,\; 7.94 \times 10^{-5}], \quad a = [1.0,\; 0.3822168,\; 7.03 \times 10^{-5}]$$
     Provides `+19.01 dB` (`50 Hz .. 2.5 kHz`) tapering to `+18.51 dB` (`15 kHz`).
   - Combined Stage 1–2 gain is `+36.72 dB` across `100..400 Hz`, rolling off slightly to `+35.68 dB` at `15 kHz`.

3. **Channel Volume Filter (Stage 3)**
   - `Baseman_Bright_process` sets `s_bright_switch = 1.0f` (`>= 0.5f`), selecting the **Bright-channel 2nd-order biquad** parameterized by `v = s_vol_cur` (`v2 = v * v`), evaluated unnormalized with division by $a_0$:
     - $b_0 = v^2 - 1.113379\,v$, $\quad b_1 = -2v^2 + 2v$, $\quad b_2 = v^2 - 0.8866213\,v$
     - $a_0 = v^2 - 0.9994331\,v - 0.1140099$
     - $a_1 = -2v^2 + 2v - 0.0001285473$
     - $a_2 = v^2 - 1.000567\,v + 0.1138813$
   - Models the Bassman Bright channel's bright capacitor across the volume potentiometer: at `v = 0.25`, low/mid frequencies sit at `-12.05 dB` (`160 Hz`) while treble boosts to `-4.97 dB` (`5 kHz`) and `-0.43 dB` (`15 kHz`); at `v = 1.0`, the response flattens to `0.0 dB` across the audio band (`-0.11 dB` at `50 Hz`).
   - *(The binary also retains the `s_bright_switch < 0.5f` Normal-channel 1st-order HPF path: $b = [0.9994334\,v,\; -0.9994334\,v]$, $a = [1.0,\; -0.9988669]$, which is inactive in `BasemanBright`.)*

4. **3rd-Order FMV Tone Stack IIR (Stage 4)**
   - Unnormalized Direct Form I 3rd-order IIR evaluated with division by $a_0$, parameterized by `b = s_bass_cur`, `m = s_mid_cur`, and `t = s_treble_cur` (`m2 = m*m`, `bm = b*m`, `mt = m*t`, `bt = b*t`):
     - $b_0 = 0.0004129397 + 0.02613953\,t + 0.01600963\,m - 0.025\,mt - 0.01571064\,m^2 + 0.01651759\,b + bt + 0.6284257\,bm$
     - $b_1 = -0.0003199725 - 0.07612805\,t - 0.04323924\,m + 0.075\,mt + 0.04303207\,m^2 - 0.0127989\,b - 3\,bt - 1.721283\,bm$
     - $b_2 = -0.0004129397 + 0.07386047\,t + 0.03863323\,m - 0.075\,mt - 0.03893222\,m^2 - 0.01651759\,b + 3\,bt + 1.557289\,bm$
     - $b_3 = 0.0003199725 - 0.02387195\,t - 0.01140362\,m + 0.025\,mt + 0.01161079\,m^2 + 0.0127989\,b - bt - 0.4644315\,bm$
     - $a_0 = 0.03129433 - 0.01352552\,m - 0.01571064\,m^2 + 1.197923\,b + 0.6284257\,bm$
     - $a_1 = -0.08077437 + 0.03629591\,m + 0.04303207\,m^2 - 3.194205\,b - 1.721283\,bm$
     - $a_2 = 0.06870983 - 0.03183162\,m - 0.03893222\,m^2 + 2.802077\,b + 1.557289\,bm$
     - $a_3 = -0.01922147 + 0.009061233\,m + 0.01161079\,m^2 - 0.8057952\,b - 0.4644315\,bm$
   - At noon `(0.5, 0.5, 0.5)`, produces the classic Bassman mid scoop: `-1.64 dB` (`50 Hz`), `-11.74 dB` (`1 kHz`), `-4.37 dB` (`15 kHz`).

5. **10 ms Envelope Follower LPF (Stage 5)**
   - Rectifies `y_tone` (`fabsf(y_tone)`) and smooths it through a 2nd-order critically damped LPF with pole $p = e^{-\ln(9)/441} \approx 0.995030023$ (`10 ms` / `441` samples at `44.1 kHz`):
     $$b = [(1 - p)^2,\; 0.0,\; 0.0] \approx [2.470067 \times 10^{-5},\; 0,\; 0], \quad a = [1.0,\; -2p,\; p^2] \approx [1.0,\; -1.990060,\; 0.990085]$$

6. **4× Oversampled Dynamic Saturation & Anti-Aliasing FIR (Stage 6)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `s_os_x_cur = y_tone` with step `dx = (y_tone - s_os_x_prev) / 3.0f`: $u_n = x_{\text{prev}} + n \cdot dx$ for $n \in \{0, 1, 2, 3\}$.
   - Computes envelope-dependent drive hardness and sag compression gain:
     $$k = 1.4 + 2.0 \cdot \text{env}, \qquad \text{comp\_gain} = \max\!\left(0.1,\; \frac{1.0}{1.0 + 3.0\,k}\right)$$
   - Applies the symmetric exponential soft clipper scaled by `comp_gain`:
     $$f(u) = \text{comp\_gain} \cdot \begin{cases} 0.15\,(1 - e^{-k u}), & u > 0 \\ -0.15\,(1 - e^{k u}), & u \le 0 \end{cases}$$
   - Shifts the 40-tap FIR delay line `s_aa_buf[40]` by 4 samples (`memmove`), writes `c0..c3` into `s_aa_buf[3..0]`, and decimates via dot product against `coeffAntiAliasing4x15k[40]`.

7. **Presence Peaking EQ & Output Makeup Gain (Stages 7–8)**
   - **Presence Biquad**: Unnormalized RBJ Peaking EQ centered at $\omega_0 = 2.661164\text{ rad}$ ($f_0 \approx 18.68\text{ kHz}$ at `44.1 kHz`) with $Q = 0.6$ ($\alpha = \sin(\omega_0)/1.2$) and $A = 10^{(22.7 \cdot \text{pres})/40}$:
     $$b = [1 + \alpha A,\; -2\cos(\omega_0),\; 1 - \alpha A], \quad a = [1 + \alpha/A,\; -2\cos(\omega_0),\; 1 - \alpha/A]$$
   - **Output Stage**: Multiplies by `160.0f * s_out_cur` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.

8. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and outputs identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through) while continuing to advance parameter smoothing ramps; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 544 bytes `0x000..0x21F`)**:
  - `+0x000..+0x004`: 4× oversampler sample history (`s_os_x_cur`, `s_os_x_prev`).
  - `+0x008..+0x038`: Smoothed/target knob state (`s_vol_*`, `s_bass_*`, `s_mid_*`, `s_treble_*`, `s_pres_*`, `s_out_*`) and `s_bright_switch` (`1.0f`).
  - `+0x03C..+0x070`: Feedback coefficients for `pre1`, `pre2`, `env`, and 1st-order Normal-channel volume filter state/coefficients (`s_norm_vol_*`).
  - `+0x074..+0x0B8`: Coefficients and Direct Form I delay lines for fixed `pre1` and `pre2` biquads.
  - `+0x0BC..+0x0E8`: Coefficients and delay lines for `s_bright_vol` biquad.
  - `+0x0EC..+0x128`: Coefficients and delay lines for 3rd-order `tone` stack IIR.
  - `+0x12C..+0x158`: Coefficients and delay lines for `s_pres` peaking EQ biquad.
  - `+0x15C..+0x17C`: Coefficients and delay lines for 2nd-order `s_env` follower LPF.
  - `+0x180..+0x21F`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - Parameter slew rate: `0.0001f` per sample
  - Input gain: `1.1f`; output makeup gain: `160.0f`
  - Envelope follower pole: `exp(-log(9.0) / 441.0)` (`~10 ms` at `44.1 kHz`)
  - Dynamic clipper: saturation ceiling `±0.15f`, hardness `k = 1.4f + 2.0f * env`, sag compression `comp_gain = max(0.1f, 1.0f / (1.0f + 3.0f * k))`
  - Presence peaking EQ: `w0 = 2.661164f` rad (`~18.68 kHz`), `2*Q = 1.2f`, max gain `+22.7 dB`
- **Lookup Tables**:
  - `pow1_5[256]` (shared `global.c`, embedded at `0x00033174`): `x^1.5` taper for `Presence`.
  - `pow2[256]` (shared `global.c`, embedded at `0x00033574`): `x^2` taper for `Volume`.
  - `s_pow3_5[256]` (embedded RODATA at `0x00033974`, not in `decompiled_effect_common.h`): `x^3.5` taper rounded to 5 decimals for `Bass`.
  - `coeffAntiAliasing4x15k[40]` (shared `global.c`, embedded at `0x00033D78`): 40-tap `15 kHz` 4× decimation FIR coefficients.
