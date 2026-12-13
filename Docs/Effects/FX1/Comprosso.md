# Comprosso

**Comprosso** is a classic two-knob Ross-style guitar compressor/sustainer modeled for pedalboard dynamics control. It applies a feedforward peak detector driven by a Sustain-controlled pre-gain into a hard-knee `100:1` limiter at `-10 dBFS`, smooths gain reduction in the dB domain with a fast `3 ms` attack and musical `240 ms` release, colors the compressed signal through two fixed analog-voicing biquad filters, and adds Sustain-coupled makeup gain scaled by the Output control.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[0]` *(primary)* | `Comprosso` | 5632 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x000243B9` | `0x000244FD` |
| `FX2_DRV[16]` | `Comprosso` | 5632 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A7B9` | `0x0002A8FD` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Sustain` | `s = kComprossoSustainTable[knob[0]]` (`0.0..1.0`, embedded 256-entry `≈ (i/255)^4` LUT at `PLUGIN+0xFEC`), slewed at `±0.0001 / sample` | Controls both detector drive (`sidechainGain = 3.0 + 97.0 * s`, `+9.54 dB .. +40 dB`) and automatic makeup gain (`1.0 + 10.0 * s`, `0 dB .. +20.8 dB`). |
| `knob[1]` | `Output` | `o = knob[1] / 255.0f` (`0.0..1.0`), slewed at `±0.0001 / sample` | Linear output level trim, scaled by `5.0 * o` (`-∞ .. +14.0 dB` before Sustain makeup). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──┬──► × (3 + 97·Sustain) ──► |·| ──► 20·log10(·) ──► Hard-Knee Limiter (T=-10 dB, 100:1)
              │                                                              │
              │                                                      gr_db = out_db - in_db
              │                                                              │
              │                                                              ▼
              │                                               dB 1-Pole Attack/Release Smoother
              │                                                (Atk = 3 ms, Rel = 240 ms)
              │                                                              │
              │                                                     10^(env_db / 20)
              │                                                              │
              └──────────────────────────────────────────────────────────► ( × )
                                                                             │
                                                                             ▼
                                                                    Voicing Biquad 1
                                                                  (gentle low-end HPF)
                                                                             │
                                                                             ▼
                                                                    Voicing Biquad 2
                                                                 (warm top-end roll-off)
                                                                             │
                                                                             ▼
                                                          × 5.0 · Output · (1 + 10·Sustain)
                                                                             │
                                                                   ┌─────────┴─────────┐
                                                                   ▼                   ▼
                                                              data[i] (L)        data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Slewing**
   - At the start of `Comprosso_process`, `knob[0]` is mapped through the embedded 256-entry 4th-power lookup table (`PLUGIN+0xFEC`) to `s_sustain_target`, and `knob[1]` is linearly scaled by `1/255` to `s_output_target`.
   - Inside the sample loop (even when bypassed), `s_sustain_cur` and `s_output_cur` ramp linearly toward their targets at `0.0001f` per sample (max full-scale traversal `10000` samples ≈ `226.8 ms`).
2. **Feedforward Level Detector & Static Gain Computer**
   - Reads mono left input `x = data[i]` and computes sidechain level in dBFS:
     $$L_{\text{in}} = 20 \log_{10}\!\left(\left|(3.0 + 97.0 \cdot s_{\text{cur}}) \cdot x\right|\right)$$
   - Applies a hard-knee `100:1` limiter curve above threshold $T = -10.0\text{ dB}$:
     $$L_{\text{out}} = \begin{cases} L_{\text{in}}, & L_{\text{in}} < -10\text{ dB} \\ -10 + \dfrac{L_{\text{in}} + 10}{100}, & L_{\text{in}} \ge -10\text{ dB} \end{cases}$$
   - Instantaneous gain reduction: $G_{\text{raw}} = L_{\text{out}} - L_{\text{in}} \le 0\text{ dB}$.
3. **dB-Domain Attack / Release Envelope Smoother**
   - Time constants computed in `Comprosso_init` using $\ln(9) \approx 2.1972$ (10%–90% step response):
     - Attack ($3\text{ ms}$): $\alpha_A = e^{-2.1972 / (0.003 \cdot 44100)} = e^{-0.01660771} \approx 0.98353$
     - Release ($240\text{ ms}$): $\alpha_R = e^{-2.1972 / (0.24 \cdot 44100)} \approx 0.999792$
   - Because gain reduction is non-positive, $G_{\text{raw}} \le G_{\text{env}}$ corresponds to increasing compression (attack) and $G_{\text{raw}} > G_{\text{env}}$ corresponds to decreasing compression (release):
     $$G_{\text{env}}[n] = \begin{cases} \alpha_A G_{\text{env}}[n-1] + (1 - \alpha_A) G_{\text{raw}}, & G_{\text{raw}} \le G_{\text{env}}[n-1] \\ \alpha_R G_{\text{env}}[n-1] + (1 - \alpha_R) G_{\text{raw}}, & G_{\text{raw}} > G_{\text{env}}[n-1] \end{cases}$$
   - Linear gain is recovered via $g = 10^{G_{\text{env}} / 20}$ and multiplied with `data[i]`.
4. **Cascaded Analog-Voicing Biquads (Direct Form I)**
   - **Biquad 1** (subtle sub-bass attenuation, `-6.1 dB` at 20 Hz, flattening to `-4.15 dB` above 1 kHz):
     - $b = [0.6179965,\; -1.143829,\; 0.52585]$, $a = [1.0,\; -1.844324,\; 0.8446215]$
   - **Biquad 2** (warm high-frequency roll-off, `+3.58 dB` passband, `-1.83 dB` at 20 kHz):
     - $b = [1.143829,\; 0.3692979,\; 0.0087792]$, $a = [1.0,\; 0.0083182,\; 9.8 \times 10^{-6}]$
   - Combined cascade sits near `-0.75 dB` across guitar fundamentals (`100 Hz–5 kHz`) with gentle sub-bass and ultra-high roll-off.
5. **Makeup Gain, Stereo Handling & Bypass**
   - Multiplies the filtered signal by $5.0 \cdot o_{\text{cur}} \cdot (1.0 + 10.0 \cdot s_{\text{cur}})$ and writes the mono result to both `data[i]` (L) and `data[i + 1]` (R).
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` unmodified without resetting filter or envelope state; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 124 bytes / 31 floats)**:
  - `+0x00..+0x20`: `attack_time`, `attack_coeff`, `release_time`, `release_coeff`, `env_db`, `sustain_target`, `sustain_cur`, `output_target`, `output_cur`.
  - `+0x24..+0x30`: Feedback coefficients `flt1_a[2]`, `flt2_a[2]`.
  - `+0x34..+0x78`: Feedforward coefficients and Direct Form I delay lines for Biquad 1 (`b[3], x[3], y[3]`) and Biquad 2 (`b[3], x[3], y[3]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kComprossoInv255 = 1.0f / 255.0f` (`PLUGIN+0x13EC`)
  - Slew step = `0.0001f`, threshold = `-10.0f` dB, ratio = `100.0f`
  - Attack = `0.003f` s, release = `0.24f` s, time-constant factor = `-2.1972f`
  - Makeup scaling: `5.0f * Output * (1.0f + 10.0f * Sustain)`
- **Shared `global.c` Tables**: None matched (`{}`); embeds its own 256-float 4th-power Sustain curve table at `PLUGIN+0xFEC` (differs from `global.c`'s `pow4[256]` by `1e-5` truncation on most entries).

## Source Code

Decompiled C99 implementation: [Comprosso.c](../../../Components/Effects/Decompiled/FX1/Comprosso.c)
