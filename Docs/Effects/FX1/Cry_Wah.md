# Cry Wah

**Cry Wah** is a classic guitar wah-wah pedal model inspired by vintage inductor-based wah circuits (such as the Dunlop Cry Baby). It combines a fixed 190 Hz high-pass input stage with a sweepable resonant band-pass filter covering 420 Hz to 2100 Hz, whose Q factor naturally broadens as the pedal rocks from heel to toe, blended in parallel with an attenuated dry signal.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[11]` *(primary)* | `CryWah` | 4644 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023DF9` | `0x00023F69` |
| `FX2_DRV[27]` | `CryWah` | 4644 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A1F9` | `0x0002A369` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Range` | `r = knob[0] / 255.0f` (`0.0..1.0`)<br>Piecewise taper (`double` math):<br>`r < 0.5f ? 0.2 * r : 1.8 * r - 0.8`<br>Slewed at `±0.0001 / sample` | Wah pedal sweep position. Lower half of travel (`0..0.5`) finely sweeps `0.0..0.1` (`420..588 Hz`); upper half (`0.5..1.0`) sweeps `0.1..1.0` (`588..2100 Hz`). |
| `knob[1]` | `Q` | `qNorm = knob[1] / 255.0f` (`0.0..1.0`)<br>Slewed at `±0.0001 / sample`<br>`qMax = 1.0f + 9.0f * qNorm` (`1.0..10.0`) | Peak resonance of the wah band-pass filter. Scales the heel-down peak `Q` from `1.0` to `10.0`, while toe-down `Q` decays by fixed factor `0.79`. |
| `knob[2]` | `Volume` | `vol = knob[2] / 255.0f` (`0.0..1.0`)<br>Slewed at `±0.0001 / sample` | Linear output level gain applied after summing the wet BPF output and parallel dry path. |

## DSP Signal Flow & Algorithm

```text
                       ┌──► 190 Hz 2nd-Order Butterworth HPF ──► Dynamic Resonant BPF (+17 dB) ──┐
                       │                                         fc = 420 + 1680 * sweep         │
data[i] (L Input) ─────┤                                         Q(sweep) = qMin..(qMax)         ├──► (+) ──► × Volume ──┬──► data[i]   (L)
                       │                                                                         │                       └──► data[i+1] (R)
                       └──► × 0.5 ──► × 0.75 (Dry Blend = 0.375) ────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Parameter Slew-Rate Limiting**
   - At the start of each block, `knob[0..2]` are normalized by `1.0f / 255.0f`.
   - Inside the per-sample loop, `Q`, `Volume`, and the tapered `sweep` position are linearly slewed toward their targets by `±0.0001f` per sample (~227 ms full-scale traversal at 44.1 kHz) to suppress zipper noise during expression-pedal sweeps.
   - `sweep` uses a continuous two-segment audio-like taper:
     $$\text{taper}(r) = \begin{cases} 0.2\,r & r < 0.5 \\ 1.8\,r - 0.8 & r \ge 0.5 \end{cases}$$
2. **Input High-Pass Filter (`190 Hz` Butterworth)**
   - Precomputed once in `Cry_Wah_init` as an unnormalized Direct Form I RBJ 2nd-order high-pass filter:
     - $\omega_0 = 0.02707041\text{ rad/sample}$ ($f_c = 190\text{ Hz}$ at $f_s = 44.1\text{ kHz}$), $\alpha = \sin(\omega_0) / 1.414$.
     - $b_0 = b_2 = (1 + \cos\omega_0) / 2$, $b_1 = -1 - \cos\omega_0$, $a_0 = 1 + \alpha$, $a_1 = -2\cos\omega_0$, $a_2 = 1 - \alpha$.
   - Tightens sub-bass before the resonant peak so low strings stay clear without muddying the wah sweep.
3. **Dynamic Resonant Band-Pass Filter (`420 Hz – 2100 Hz`)**
   - Center frequency and angular frequency updated every sample:
     $$f_c = 420.0 + 1680.0 \cdot \text{sweep}, \qquad \omega_0 = 2\pi \cdot \frac{f_c}{44100}$$
   - Inductor-style frequency-dependent Q decay (`qDecay = 0.79`):
     $$Q_{\max} = 1 + 9 \cdot Q_{\text{norm}}, \qquad Q_{\min} = 1 + (Q_{\max} - 1)(1 - 0.79)$$
     $$Q = Q_{\min} + (Q_{\max} - Q_{\min})(1 - \text{sweep})$$
     At heel-down (`sweep = 0`), $Q = Q_{\max}$ (up to `10.0`); at toe-down (`sweep = 1`), $Q$ drops to $Q_{\min}$ (up to `2.89`), emulating the wider bandwidth of analog wah circuits at higher frequencies.
   - RBJ constant-peak band-pass coefficients scaled by $G = 7.0795 \approx 10^{17/20}$ (`+17 dB` peak boost):
     $$\alpha = \frac{\sin\omega_0}{2Q}, \quad b_0 = G\alpha, \quad b_1 = 0, \quad b_2 = -G\alpha, \quad a_0 = 1 + \alpha, \quad a_1 = -2\cos\omega_0, \quad a_2 = 1 - \alpha$$
4. **Parallel Dry Blend, Volume & Stereo Handling**
   - Adds the unfiltered input scaled by `0.5f * 0.75f = 0.375f` directly to the BPF output, then multiplies by the slewed `Volume` gain.
   - Mono-in, dual-mono-out: reads `data[i]` (left channel) and writes the identical processed sample to both `data[i]` and `data[i + 1]`.
5. **Bypass Behavior**
   - When `*moduleSwitch == 0`, parameter slew states still advance per sample, while filter execution and buffer writes are skipped (audio passes through unmodified). `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 140 bytes / 35 floats)**:
  - `+0x00..+0x28`: target & slewed knob parameters (`Range`, `Q`, `Volume`, `qDecay = 0.79f`, `dryMix = 0.75f`, `sweep`).
  - `+0x2C..+0x58`: 190 Hz HPF coefficients (`b[3]`, `a[3]`) and Direct Form I delay lines (`x[3]`, `y[3]`).
  - `+0x5C..+0x88`: dynamic BPF coefficients (`b[3]`, `a[3]`) and Direct Form I delay lines (`x[3]`, `y[3]`).
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`PLUGIN+0x11AC`, `0x3B808081`)
  - HPF $\omega_0 = 0.02707041\text{ rad/sample}$ (`190 Hz`), $2Q = 1.414$
  - BPF range: `420.0f` Hz base + `1680.0f` Hz span (`420..2100 Hz`), peak gain `7.0795f` (`+17 dB`)
  - `qDecay = 0.79f`, `dryMix = 0.75f`, dry pre-scale `0.5f`, slew step `0.0001f`
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [Cry_Wah.c](../../../Components/Effects/Decompiled/FX1/Cry_Wah.c)
