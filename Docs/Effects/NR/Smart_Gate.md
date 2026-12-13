# Smart Gate

**Smart Gate** is a sidechain-keyed hard-threshold noise gate designed to clamp down hum, hiss, and high-gain amp noise between notes without choking playing dynamics. In the `NR` module slot, `MainDSP` feeds the pre-chain dry guitar input into the right channel (`data[i+1]`) as an external key/detector signal while applying the resulting gain envelope to the post-FX/post-amp audio on the left channel (`data[i]`), producing a 4-cable-style noise gate response with a fixed 3 ms attack and 100 ms release.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `NR[0]` *(primary)* | `SmartGate` | 4516 B | `0x00038000` | `0x2001CC00` (`NR_RAM`) | None | `0x00038C85` | `0x00038DAD` |
| `FX1[5]` | `SmartGate` | 3260 B | `0x00023800` | `0x20016C00` | `0x80780000` | `0x0002404D` | `0x000240F5` |
| `FX2_DRV[21]` | `SmartGate` | 3260 B | `0x00029C00` | `0x20019000` | `0x803E0000` | `0x0002A44D` | `0x0002A4F5` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Threshold` | `norm = knob[0] / 255.0f` (`0.0..1.0`)<br>`thresholdDb = (1.0f - norm) * (-100.0f)` (`-100 dB..0 dB`)<br>`thresholdLin = powf(10.0f, thresholdDb / 20.0f)` (`1e-5..1.0`) | Gate opening/closing amplitude threshold. Higher knob values raise the threshold toward `0 dBFS` (more aggressive gating). Recomputed lazily whenever `knob[0]` changes. |

## DSP Signal Flow & Algorithm

```text
data[i+1] (Key / Sidechain) ──► |x| ──► 20 Hz 2nd-Order Butterworth LPF ──► × 2.0 ──► Comparator (< thresholdLin?)
                                                                                              │
                                                                                     targetGain ∈ {0.0, 1.0}
                                                                                              │
                                                                                              ▼
                                                                           Attack / Hold / Release 1-Pole Smoother
                                                                           (Atk: 3 ms, Hold: 0+1 smp, Rel: 100 ms)
                                                                                              │
                                                                                           s_gain
                                                                                              │
data[i]   (Audio Signal L) ───────────────────────────────────────────────────────────────► ( × ) ──┬──► data[i]   (L)
                                                                                                    └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Threshold Mapping (`smart_gate_update_threshold`)**
   - `knob[0]` (uint16, `0..255`) is normalized via `kInv255 = 1.0f / 255.0f` and cached in `s_knobThresh`.
   - When `s_knobThresh != s_prevKnobThresh`, the threshold in dB is mapped linearly from `-100 dB` (knob = 0) to `0 dB` (knob = 255), then converted to linear amplitude via `powf(10.0f, thresholdDb / 20.0f)`.
2. **Sidechain Key Envelope Detector**
   - Reads the right channel `data[i + 1]` as the detector input. When running in the `NR` slot, `MainDSP/Audio/app_algorithm.c` populates `data[i + 1]` with the pre-FX dry instrument input (`NR_audio_buff`) right before calling `Smart_Gate_process`, enabling clean tracking even after high-gain distortion/amp stages.
   - Full-wave rectifies `fabsf(data[i + 1])` and filters it with a 2nd-order Butterworth low-pass filter (Direct Form I) designed in `init`:
     - Cutoff frequency: $f_c = 20\text{ Hz}$ at $f_s = 44.1\text{ kHz}$ ($\omega_0 = 2\pi \cdot 20 / 44100 \approx 0.002849517\text{ rad/sample}$).
     - Q factor: $2Q = 1.414 \implies Q \approx 1/\sqrt{2}$, $\alpha = \sin(\omega_0) / 1.414$.
     - Normalized RBJ low-pass coefficients:
       $$b_0 = b_2 = \frac{1 - \cos\omega_0}{2(1 + \alpha)}, \quad b_1 = \frac{1 - \cos\omega_0}{1 + \alpha}, \quad a_1 = \frac{-2\cos\omega_0}{1 + \alpha}, \quad a_2 = \frac{1 - \alpha}{1 + \alpha}$$
   - The filtered envelope is multiplied by `2.0f` (`env = y[n] * 2.0f`), compensating for the half-amplitude average of a full-wave rectified sine wave (~$2/\pi \approx 0.637$, approximated as $0.5 \times 2$).
3. **Hard-Knee Gate Comparator**
   - `targetGain = (env < thresholdLin) ? 0.0f : 1.0f`.
4. **Attack / Hold / Release Gain Smoother**
   - **Attack** (`targetGain > prevGain`): 1-pole exponential rise toward `1.0f` with `attackCoeff = 0.9835f` ($\approx e^{-2.2 / (0.003 \cdot 44100)}$, 10%–90% rise time $\approx 3\text{ ms}$); resets `holdCount = 0.0f`.
   - **Hold** (`targetGain <= prevGain && holdCount <= holdSamples`): holds `gain = prevGain` and increments `holdCount += 1.0f`. Because `holdSamples = 0.0f`, this holds for exactly 1 sample after an attack transition before entering release.
   - **Release** (`targetGain <= prevGain && holdCount > holdSamples`): 1-pole exponential decay toward `0.0f` with `releaseCoeff = 0.9995f` ($\approx e^{-2.2 / (0.1 \cdot 44100)}$, 90%–10% fall time $\approx 100\text{ ms}$).
5. **Mono-to-Stereo Output & Bypass Behavior**
   - Multiplies `data[i]` by `gain` and writes the gated mono output to both `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified and zeroes the 6 envelope LPF delay-line floats (`s_envX[0..2]`, `s_envY[0..2]`). `bypassType` is ignored (no trail behavior).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`NR_RAM` @ `0x2001CC00`, 96 bytes / 24 floats)**:
  - `+0x00..+0x30`: threshold linear/dB, attack/release times & coeffs, hold params/counter, gate gains (`targetGain`, `gain`, `prevGain`), current/previous knob cache.
  - `+0x34..+0x44`: 20 Hz Butterworth LPF coefficients (`envA[2]`, `envB[3]`).
  - `+0x48..+0x5C`: 20 Hz Butterworth LPF delay lines (`envX[3]`, `envY[3]`).
- **SDRAM Buffers**: None (`NR[0]` uses no SDRAM).
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`PLUGIN+0xFD8`, `0x3B808081`)
  - `attackTime = 0.003f` s, `attackCoeff = 0.9835f` (`0x3F7BC6A8`)
  - `releaseTime = 0.1f` s, `releaseCoeff = 0.9995f` (`0x3F7FDF3B`)
  - `holdSamples = 0.0f`
  - `w0 = 0.002849517f` (`0x3B3ABEF7`), `2*Q = 1.414f` (`0x3FB4FDF4`)
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [Smart_Gate.c](../../../Components/Effects/Decompiled/NR/Smart_Gate.c)
