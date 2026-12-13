# Toucher

**Toucher** is an envelope-controlled auto-wah / touch-filter effect (inspired by classic dynamic envelope filters such as the Electro-Harmonix Q-Tron / Mu-Tron). An attack/decay linear-slew envelope follower tracks the input signal amplitude and sweeps a `+17 dB` resonant band-pass filter with a two-segment audio taper and frequency-dependent Q broadening, selectable between Guitar (`250 Hz` base) and Bass (`100 Hz` base) frequency ranges.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[19]` *(primary)* | `Toucher` | 4636 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000409F9` | `0x00040AB1` |
| `FX1[8]` | `Toucher` | 4636 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023DF9` | `0x00023EB1` |
| `FX2_DRV[24]` | `Toucher` | 4636 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A1F9` | `0x0002A2B1` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Sens` | `sens = knob[0] / 255.0f` (`0.0..1.0`)<br>`targetEnv = fabsf(inL) * 80.0f * sens` | Envelope follower input sensitivity (multiplies rectified signal up to `80×`). |
| `knob[1]` | `Range` | `r = knob[1] / 255.0f` (`0.0..1.0`)<br>Guitar (`Mode != 1`): `fMax = 2100 + (r - 0.5) * 1000` (`1600..2600 Hz`)<br>Bass (`Mode == 1`): `fMax = 1000 + (r - 0.5) * 1000` (`500..1500 Hz`) | Upper cutoff ceiling of the envelope-driven filter sweep. |
| `knob[2]` | `Q` | `qNorm = knob[2] / 255.0f` (`0.0..1.0`)<br>`qMax = 1.0f + 9.0f * qNorm` (`1.0..10.0`)<br>`qMin = 1.0 + (qMax - 1.0) * 0.2` (`1.0..2.8`) | Filter resonance peak. Sets maximum `Q` at sweep start (`1..10`), decaying down to `qMin` at sweep peak. |
| `knob[3]` | `Mix` | `mix = knob[3] / 255.0f` (`0.0..1.0`) | Wet/dry balance between the resonant BPF output (`wet * mix`) and attenuated dry signal (`0.5 * inL * (1 - mix)`). |
| `knob[4]` | `Mode` | `(float)knob[4]` (`1.0f` = Bass, else Guitar) | Selects Guitar (`250..fMax Hz`) vs. Bass (`100..fMax Hz`) sweep range. |

## DSP Signal Flow & Algorithm

```text
                       ┌──► |x| × 80 × Sens ──► Slew(±0.00022676/samp) ──► Clamp[0,1] ──► Taper ──► fc, Q
                       │                                                                            │
data[i] (L Input) ─────┼──► Dynamic Resonant BPF (+17 dB) ◄─────────────────────────────────────────┘
                       │         │
                       │         ▼ (× Mix)
                       │        (+) ──► × 0.5 ──┬──► data[i]   (L)
                       │         ▲              └──► data[i+1] (R)
                       └──► × 0.5 × (1 - Mix) ──┘
```

### Stage-by-Stage Breakdown

1. **Linear-Slew Envelope Follower & Taper**
   - Computes instantaneous drive `targetEnv = fabsf(inL) * 80.0f * sens`.
   - Tracks `s_env` with a fixed linear slew rate of `±0.0002267574f` (`1.0f / 4410.0f`, ~100 ms full-scale traversal at `44.1 kHz`).
   - Clamps the active envelope to `[0.0f, 1.0f]`, then applies a continuous two-segment taper:
     $$\text{sweep}(\text{env}) = \begin{cases} 0.2 \cdot \text{env} & \text{env} < 0.5 \\ 1.8 \cdot \text{env} - 0.8 & \text{env} \ge 0.5 \end{cases}$$
2. **Mode-Dependent Frequency & Q Trajectory**
   - `Mode == 1.0f` (Bass): $f_{\min} = 100\text{ Hz}$, $f_{\max} = 1000 + 1000(r - 0.5)\text{ Hz}$ (`500..1500 Hz`).
   - `Mode != 1.0f` (Guitar): $f_{\min} = 250\text{ Hz}$, $f_{\max} = 2100 + 1000(r - 0.5)\text{ Hz}$ (`1600..2600 Hz`).
   - Center frequency and Q at each sample:
     $$f_c = f_{\min} + (f_{\max} - f_{\min}) \cdot \text{sweep}$$
     $$Q_{\max} = 1 + 9 \cdot q_{\text{norm}}, \quad Q_{\min} = 1 + 0.2(Q_{\max} - 1), \quad Q = Q_{\min} + (Q_{\max} - Q_{\min})(1 - \text{sweep})$$
3. **Dynamic Resonant Band-Pass Filter (`+17 dB`)**
   - Unnormalized Direct Form I RBJ band-pass filter computed per sample with $\omega_0 = 2\pi f_c / 44100$, $\alpha = \sin(\omega_0) / (2Q)$, and $G = 7.0795$ (`+17 dB`):
     $$b_0 = G\alpha, \quad b_1 = 0, \quad b_2 = -G\alpha, \quad a_0 = 1 + \alpha, \quad a_1 = -2\cos\omega_0, \quad a_2 = 1 - \alpha$$
4. **Wet/Dry Blend & Stereo Handling**
   - Forms the output sample as:
     $$\text{out} = 0.5 \cdot \left(\text{wet} \cdot \text{mix} + 0.5 \cdot \text{in}_L \cdot (1 - \text{mix})\right)$$
   - Mono-in, dual-mono-out: reads `data[i]` and writes identical `out` to both `data[i]` and `data[i + 1]`.
5. **Bypass Behavior**
   - When `*moduleSwitch == 0`, per-sample DSP is skipped and audio passes through unmodified (`bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 96 bytes / 24 floats)**:
  - `+0x00`: `s_env` envelope follower state.
  - `+0x04..+0x14`: `Sens`, `Range`, `Q`, `Mix`, `Mode`.
  - `+0x18..+0x2F`: 6 unused floats cleared in `init`.
  - `+0x30..+0x5F`: BPF coefficients (`b[3]`, `a[3]`) and Direct Form I delay lines (`x[3]`, `y[3]`).
- **SDRAM Buffers**: None (`0x80800000` unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0x11B8`)
  - Envelope gain `80.0f`, slew step `0.0002267574f` (`1.0f / 4410.0f`)
  - Guitar base `250.0f` Hz, ceiling `2100.0 ± 500.0` Hz; Bass base `100.0f` Hz, ceiling `1000.0 ± 500.0` Hz
  - BPF peak gain `7.0795f` (`+17 dB`), `Q` range `1.0..10.0`, `qMin` decay factor `0.2`
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [Toucher.c](../../../Components/Effects/Decompiled/FX3_MOD/Toucher.c)
