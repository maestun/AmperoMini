# Bass Press

**Bass Press** is a bass-voiced wah pedal model (inspired by the Hotone Bass Press / Dunlop 105Q Bass Wah) sharing the exact DSP topology of **Cry Wah**, re-tuned for lower fundamental frequencies. It lowers the input high-pass cutoff to 80 Hz, shifts the resonant band-pass sweep down to 200 Hz–1500 Hz with slightly higher peak gain (`+18 dB`), and applies a steeper heel-to-toe Q decay (`0.83`) with a parallel dry blend to preserve bass low-end weight.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[12]` *(primary)* | `BassPress` | 4656 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023DF9` | `0x00023F69` |
| `FX2_DRV[28]` | `BassPress` | 4656 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A1F9` | `0x0002A369` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Range` | `r = knob[0] / 255.0f` (`0.0..1.0`)<br>Piecewise taper (`double` math):<br>`r < 0.5f ? 0.2 * r : 1.8 * r - 0.8`<br>Slewed at `±0.0001 / sample` | Wah pedal sweep position. Lower half of travel (`0..0.5`) finely sweeps `0.0..0.1` (`200..330 Hz`); upper half (`0.5..1.0`) sweeps `0.1..1.0` (`330..1500 Hz`). |
| `knob[1]` | `Q` | `qNorm = knob[1] / 255.0f` (`0.0..1.0`)<br>Slewed at `±0.0001 / sample`<br>`qMax = 1.0f + 9.0f * qNorm` (`1.0..10.0`) | Peak resonance of the bass wah band-pass filter. Scales the heel-down peak `Q` from `1.0` to `10.0`, while toe-down `Q` decays by fixed factor `0.83`. |
| `knob[2]` | `Volume` | `vol = knob[2] / 255.0f` (`0.0..1.0`)<br>Slewed at `±0.0001 / sample` | Linear output level gain applied after summing the wet BPF output and parallel dry path. |

## DSP Signal Flow & Algorithm

```text
                       ┌──► 80 Hz 2nd-Order Butterworth HPF ──► Dynamic Resonant BPF (+18 dB) ──┐
                       │                                        fc = 200 + 1300 * sweep         │
data[i] (L Input) ─────┤                                        Q(sweep) = qMin..(qMax)         ├──► (+) ──► × Volume ──┬──► data[i]   (L)
                       │                                                                        │                       └──► data[i+1] (R)
                       └──► × 0.5 ──► × 0.72 (Dry Blend = 0.36) ────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Parameter Slew-Rate Limiting**
   - `knob[0..2]` are normalized by `1.0f / 255.0f` per block.
   - Per-sample linear slewing (`±0.0001f` per sample) smooths `Q`, `Volume`, and the piecewise-linear tapered `sweep` position:
     $$\text{taper}(r) = \begin{cases} 0.2\,r & r < 0.5 \\ 1.8\,r - 0.8 & r \ge 0.5 \end{cases}$$
2. **Input High-Pass Filter (`80 Hz` Butterworth)**
   - Precomputed in `Bass_Press_init` as an unnormalized Direct Form I RBJ 2nd-order high-pass filter:
     - $\omega_0 = 0.01139807\text{ rad/sample}$ ($f_c = 80\text{ Hz}$ at $f_s = 44.1\text{ kHz}$), $\alpha = \sin(\omega_0) / 1.414$.
     - $b_0 = b_2 = (1 + \cos\omega_0) / 2$, $b_1 = -1 - \cos\omega_0$, $a_0 = 1 + \alpha$, $a_1 = -2\cos\omega_0$, $a_2 = 1 - \alpha$.
   - Removes sub-80 Hz rumble before the resonant band-pass stage while passing the bass fundamentals (80 Hz+) into the filter.
3. **Dynamic Resonant Band-Pass Filter (`200 Hz – 1500 Hz`)**
   - Center frequency and angular frequency updated every sample:
     $$f_c = 200.0 + 1300.0 \cdot \text{sweep}, \qquad \omega_0 = 2\pi \cdot \frac{f_c}{44100}$$
   - Frequency-dependent Q decay (`qDecay = 0.83`):
     $$Q_{\max} = 1 + 9 \cdot Q_{\text{norm}}, \qquad Q_{\min} = 1 + (Q_{\max} - 1)(1 - 0.83)$$
     $$Q = Q_{\min} + (Q_{\max} - Q_{\min})(1 - \text{sweep})$$
     At heel-down (`sweep = 0`), $Q = Q_{\max}$ (up to `10.0`); at toe-down (`sweep = 1`), $Q$ drops to $Q_{\min}$ (up to `2.53`).
   - RBJ constant-peak band-pass coefficients scaled by $G = 7.9433 \approx 10^{18/20}$ (`+18 dB` peak boost):
     $$\alpha = \frac{\sin\omega_0}{2Q}, \quad b_0 = G\alpha, \quad b_1 = 0, \quad b_2 = -G\alpha, \quad a_0 = 1 + \alpha, \quad a_1 = -2\cos\omega_0, \quad a_2 = 1 - \alpha$$
4. **Parallel Dry Blend, Volume & Stereo Handling**
   - Adds the unfiltered input scaled by `0.5f * 0.72f = 0.36f` directly to the BPF output, preserving deep bass fundamentals below the 80 Hz HPF and outside the BPF peak, then multiplies by slewed `Volume`.
   - Mono-in, dual-mono-out: reads `data[i]` and writes the output to both `data[i]` and `data[i + 1]`.
5. **Bypass Behavior**
   - When `*moduleSwitch == 0`, parameter slew states still advance per sample, while filter execution and output writes are skipped (audio passes through unmodified). `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 140 bytes / 35 floats)**:
  - `+0x00..+0x28`: target & slewed knob parameters (`Range`, `Q`, `Volume`, `qDecay = 0.83f`, `dryMix = 0.72f`, `sweep`).
  - `+0x2C..+0x58`: 80 Hz HPF coefficients (`b[3]`, `a[3]`) and Direct Form I delay lines (`x[3]`, `y[3]`).
  - `+0x5C..+0x88`: dynamic BPF coefficients (`b[3]`, `a[3]`) and Direct Form I delay lines (`x[3]`, `y[3]`).
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`PLUGIN+0x11B4`, `0x3B808081`)
  - HPF $\omega_0 = 0.01139807\text{ rad/sample}$ (`80 Hz`), $2Q = 1.414$
  - BPF range: `200.0f` Hz base + `1300.0f` Hz span (`200..1500 Hz`), peak gain `7.9433f` (`+18 dB`)
  - `qDecay = 0.83f`, `dryMix = 0.72f`, dry pre-scale `0.5f`, slew step `0.0001f`
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [Bass_Press.c](../../../Components/Effects/Decompiled/FX1/Bass_Press.c)
