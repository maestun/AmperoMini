# Blues Butter

**Blues Butter** is a Marshall Bluesbreaker-style transparent low-to-medium-gain overdrive model. It shapes the incoming guitar signal through a `16 Hz` DC-blocking high-pass filter, a 3rd-order `Gain`-dependent pre-emphasis IIR network, and a phase-inverting `159 Hz` high-pass filter before driving a `4×` oversampled (`176.4 kHz`) symmetric exponential diode soft clipper (`±0.08 * (1 - exp(-8|x|))`) with a `40`-tap `15 kHz` anti-aliasing FIR decimation filter (`coeffAntiAliasing4x15k`). Post-clipping shaping uses a quadratic-coefficient `Tone` biquad followed by two fixed presence/voicing biquads and a `×50.0` makeup gain stage.

Decompiled source: [Blues_Butter.c](../../../Components/Effects/Decompiled/FX1/Blues_Butter.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[35]` *(primary)* | `BluesButter` | 5216 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023CD9` | `0x00023FED` |
| `FX2_DRV[14]` | `BluesButter` | 5216 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x0002A0D9` | `0x0002A3ED` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `(float)knob[0] * d255` (`0.0 .. 1.0`), slewed `±0.0005f` / sample | Updates the 3rd-order pre-clipping IIR filter (`0 dB` flat at `0.0` up to `+31.7 dB` HF boost at `1.0`) |
| `knob[1]` | **Tone** | `pow1_5[knob[1]]` (`0.0 .. 1.0`, `x^1.5` LUT), slewed `±0.0005f` / sample | Updates the quadratic-coefficient 2nd-order post-clipping low-pass `Tone` biquad (`-11.7 dB` to `-1.7 dB` at `1 kHz`) |
| `knob[2]` | **Volume** | `(float)knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0005f` / sample | Linear output level scaling (`out = y_p2 * 50.0f * s_vol_cur`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 0.5] ─► [HPF1 ~16 Hz] ─► [3rd-Order Gain IIR] ─► [Inv HPF2 ~159 Hz] ─► [× 6.0]
                                                                                              │
                                                                                              ▼
                                                                                   [4× Linear Upsample]
                                                                                              │
                                                                                              ▼
                                                                                  [Exp Diode Soft Clipper]
                                                                                   ±0.08*(1 - exp(-8|u|))
                                                                                              │
                                                                                              ▼
                                                                                 [40-Tap 15kHz AA FIR Decim]
                                                                                  (coeffAntiAliasing4x15k)
                                                                                              │
                                                                                              ▼
data[i] (L), data[i+1] (R) ◄── [× 50.0 · Volume] ◄── [Post-EQ BQ2] ◄── [Post-EQ BQ1] ◄── [Tone Biquad]
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing**
   - Every active sample, `s_gain_cur`, `s_tone_cur`, and `s_vol_cur` are linearly ramped toward their targets by `0.0005f` per sample (`2000` samples = `~45.35 ms` for a full `0.0 -> 1.0` sweep at `44.1 kHz`).
   - `update_gain_iir` and `update_tone_bq` are recomputed lazily whenever `s_gain_cur != s_gain_target` or `s_tone_cur != s_tone_target`.

2. **Input Attenuation & 16 Hz DC-Blocking HPF (Stage 1)**
   - Reads mono left input `data[i]` and attenuates by `0.5f`.
   - 1st-order HPF ($f_c \approx 15.9\text{ Hz}$ at `44.1 kHz`):
     $$b = [0.9988675,\; -0.9988675], \quad a = [1.0,\; -0.997735]$$
     (`-2.13 dB` at `20 Hz`, `0.0 dB` above `200 Hz`).

3. **Gain-Dependent 3rd-Order Pre-EQ IIR (Stage 2)**
   - Unnormalized Direct Form I 3rd-order IIR evaluated with explicit division by $a_0$, parameterized linearly by `gain = s_gain_cur`:
     - $b_0 = 2.412312 + 71.63265\,g$
     - $b_1 = 0.2123136 - 55.00922\,g$
     - $b_2 = -69.64384\,g - 2.014684$
     - $b_3 = 0.1853149 + 53.02041\,g$
     - $a_0 = g + 2.412312$
     - $a_1 = 0.2123136 - 1.911988\,g$
     - $a_2 = 0.9888079\,g - 2.014684$
     - $a_3 = 0.1853149 - 0.07682042\,g$
   - At `gain = 0.0`, numerator equals denominator (`0.0 dB` flat across all frequencies). At `gain = 0.5`, gain rises from `+1.14 dB` (`160 Hz`) to `+10.25 dB` (`1 kHz`) and `+27.23 dB` (`15 kHz`). At `gain = 1.0`, gain rises from `+3.24 dB` (`160 Hz`) to `+15.64 dB` (`1 kHz`) and `+31.71 dB` (`15 kHz`).

4. **Pre-Clipping Phase-Inverting HPF & Drive Gain (Stage 3)**
   - 1st-order phase-inverting HPF ($f_c \approx 159.2\text{ Hz}$):
     $$b = [-0.6522172,\; 0.6522172], \quad a = [1.0,\; -0.9775785]$$
     (`-14.08 dB` at `50 Hz`, `-6.60 dB` at `160 Hz`, `-3.61 dB` passband).
   - Scaled by `6.0f` before entering the oversampled waveshaper (`s_os_x_cur = y3 * 6.0f`).

5. **4× Oversampled Diode Clipper & Anti-Aliasing FIR (Stage 4)**
   - Linearly interpolates 4 sub-samples between `s_os_x_prev` and `s_os_x_cur` with step `dx = (s_os_x_cur - s_os_x_prev) / 3.0f`: $u_k = x_{\text{prev}} + k \cdot dx$ for $k \in \{0, 1, 2, 3\}$.
   - Applies the symmetric exponential diode clipper `clip_diode_exp`:
     $$f(u) = \begin{cases} 0.08\,(1 - e^{-8u}), & u > 0 \\ -0.08\,(1 - e^{8u}), & u \le 0 \end{cases}$$
   - Shifts the 40-tap FIR delay line `s_aa_buf[40]` by 4 samples (`memmove`), writes `c0..c3` to `s_aa_buf[3..0]`, and decimates via dot product against `coeffAntiAliasing4x15k[40]`.

6. **Quadratic-Coeff Tone Biquad (Stage 5)**
   - Unnormalized 2nd-order Tone filter parameterized by `tone = s_tone_cur` (`t2 = tone * tone`), evaluated with division by $a_0$:
     - $b_0 = -0.04484305\,t - 0.002033698$, $\quad b_1 = -0.004067397$, $\quad b_2 = 0.04484305\,t - 0.002033698$
     - $a_0 = t^2 - 0.9946485\,t - 0.3910516$
     - $a_1 = -1.977578\,t^2 + 2.057698\,t + 0.5540159$
     - $a_2 = 0.9775785\,t^2 - 1.061016\,t - 0.1737673$
   - Sweeps the high-frequency roll-off from dark (`-11.74 dB` @ `1 kHz`, `-40.93 dB` @ `10 kHz` at `tone = 0.0`) to bright (`-1.72 dB` @ `1 kHz`, `-15.92 dB` @ `10 kHz` at `tone = 1.0`).

7. **Fixed Post-Tone Voicing Biquads & Output Makeup Gain (Stages 6–8)**
   - **Post-Tone Biquad 1** (`a0 = 1.0`):
     $$b = [0.5993964,\; -0.9820907,\; 0.4022256], \quad a = [1.0,\; -1.483156,\; 0.5697117]$$
     High-shelf presence lift (`-12.9 dB` below `160 Hz` rising to `-3.75 dB` above `5 kHz`).
   - **Post-Tone Biquad 2** (`a0 = 1.0`):
     $$b = [0.9820907,\; 0.165545,\; 0.0007267], \quad a = [1.0,\; 0.6276672,\; 0.1787059]$$
     Upper-treble lift (`-3.93 dB` below `1 kHz` rising to `-0.97 dB` @ `10 kHz` and `+2.30 dB` @ `15 kHz`).
   - **Output Stage**: Multiplies by `50.0f * s_vol_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.

8. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and outputs identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 448 bytes `0x000..0x1BF`)**:
  - `+0x000..+0x014`: Smoothed parameter pairs (`s_tone_target/cur`, `s_gain_target/cur`, `s_vol_target/cur`).
  - `+0x018..+0x024`: `s_hpf1_a1`, `s_hpf2_a1`, and 4× oversampler history (`s_os_x_prev`, `s_os_x_cur`).
  - `+0x028..+0x064`: Coefficients and histories for `hpf1`, `hpf2`, and feedback coefficients for `post1`, `post2`.
  - `+0x068..+0x11C`: Coefficients and Direct Form I delay lines for `gain_iir` (3rd-order), `tone_bq`, `post1`, and `post2`.
  - `+0x120..+0x1BF`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - Parameter slew rate: `0.0005f` per sample
  - Input attenuation: `0.5f`; pre-clip drive gain: `6.0f`; output makeup gain: `50.0f`
  - Diode clipper saturation ceiling: `±0.08f`, exponential hardness `8.0f`
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (embedded at `0x000246F8`): `x^1.5` taper for `Tone`.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024AFC`): 40-tap `15 kHz` 4× decimation FIR coefficients.
