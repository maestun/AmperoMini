# Fast Gate

**Fast Gate** is an ultra-fast sidechain-keyed hard-threshold noise gate built on the same 20 Hz Butterworth envelope-detector architecture as **Smart Gate**, but tuned for tighter staccato/djent/high-gain gating with a 1 ms attack time and a selectable two-mode release curve (**Mode I**: 20 ms fast clamp; **Mode II**: 200 ms smoother decay).

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `NR[1]` *(primary)* | `FastGate` | 4660 B | `0x00038000` | `0x2001CC00` (`NR_RAM`) | None | `0x00038C85` | `0x00038DD9` |
| `FX1[6]` | `FastGate` | 3456 B | `0x00023800` | `0x20016C00` | `0x80780000` | `0x0002404D` | `0x00024121` |
| `FX2_DRV[22]` | `FastGate` | 3456 B | `0x00029C00` | `0x20019000` | `0x803E0000` | `0x0002A44D` | `0x0002A521` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Threshold` | `norm = knob[0] / 255.0f` (`0.0..1.0`)<br>`thresholdDb = (1.0f - norm) * (-100.0f)` (`-100 dB..0 dB`)<br>`thresholdLin = powf(10.0f, thresholdDb / 20.0f)` (`1e-5..1.0`) | Gate opening/closing amplitude threshold. Higher values raise the threshold toward `0 dBFS`. Recomputed lazily on change. |
| `knob[1]` | `Mode` | Raw integer `(float)knob[1]` (`0` = UI `"I"`, `1` = UI `"II"`):<br>• `== 0.0f`: `releaseTime = 0.02f` (20 ms), `releaseCoeff = 0.9975f`<br>• `!= 0.0f`: `releaseTime = 0.2f` (200 ms), `releaseCoeff = 0.9998f` | Selects between fast aggressive gate closure (Mode I, 20 ms) and slower natural note-tail decay (Mode II, 200 ms). |

## DSP Signal Flow & Algorithm

```text
data[i+1] (Key / Sidechain) ──► |x| ──► 20 Hz 2nd-Order Butterworth LPF ──► × 2.0 ──► Comparator (< thresholdLin?)
                                                                                              │
                                                                                     targetGain ∈ {0.0, 1.0}
                                                                                              │
                                                                                              ▼
                                                                           Attack / Hold / Release 1-Pole Smoother
                                                                           (Atk: 1 ms, Hold: 0+1 smp,
                                                                            Rel: 20 ms [Mode I] / 200 ms [Mode II])
                                                                                              │
                                                                                           s_gain
                                                                                              │
data[i]   (Audio Signal L) ───────────────────────────────────────────────────────────────► ( × ) ──┬──► data[i]   (L)
                                                                                                    └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Threshold & Mode Parameter Updates**
   - `knob[0]` is normalized by `1.0f / 255.0f` and lazily converted to `thresholdDb = (1.0f - norm) * -100.0f` and `thresholdLin = powf(10.0f, thresholdDb / 20.0f)`.
   - `knob[1]` is cast directly to `float` without division by 255. Whenever it changes, `fast_gate_update_mode` selects:
     - **Mode I (`0`)**: `releaseTime = 0.02f` s (20 ms), `releaseCoeff = 0.9975f` ($\approx e^{-2.2 / (0.02 \cdot 44100)}$).
     - **Mode II (nonzero, `1`)**: `releaseTime = 0.2f` s (200 ms), `releaseCoeff = 0.9998f` ($\approx e^{-2.2 / (0.2 \cdot 44100)}$).
2. **Sidechain Key Envelope Detector**
   - Identical to **Smart Gate**: rectifies `fabsf(data[i + 1])` (populated with the pre-chain dry guitar signal by `MainDSP` in the `NR` slot), filters with a 20 Hz 2nd-order Butterworth LPF ($\omega_0 = 0.002849517\text{ rad/sample}$, $2Q = 1.414$), and scales the filtered envelope by `2.0f`.
3. **Hard-Knee Gate Comparator**
   - `targetGain = (env < thresholdLin) ? 0.0f : 1.0f`.
4. **Attack / Hold / Release Gain Smoother**
   - **Attack** (`targetGain > prevGain`): `gain = 0.9514f * prevGain + (1.0f - 0.9514f) * targetGain` ($\approx e^{-2.2 / (0.001 \cdot 44100)}$, ~1 ms attack—3× faster than Smart Gate); resets `holdCount = 0.0f`.
   - **Hold** (`targetGain <= prevGain && holdCount <= holdSamples`): holds `gain = prevGain` and increments `holdCount += 1.0f` (1-sample hold since `holdSamples = 0.0f`).
   - **Release** (`targetGain <= prevGain && holdCount > holdSamples`): `gain = releaseCoeff * prevGain + (1.0f - releaseCoeff) * targetGain`.
5. **Mono-to-Stereo Output & Bypass Behavior**
   - Multiplies `data[i]` by `s_gain` and duplicates the gated mono sample to both `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through untouched and clears the 6 envelope LPF delay-line floats (`s_envX[0..2]`, `s_envY[0..2]`). `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`NR_RAM` @ `0x2001CC00`, 104 bytes / 26 floats)**:
  - `+0x00..+0x38`: threshold linear/dB, attack/release times & coeffs, hold params/counter, gate gains, current/previous Threshold and Mode caches.
  - `+0x3C..+0x4C`: 20 Hz Butterworth LPF coefficients (`envA[2]`, `envB[3]`).
  - `+0x50..+0x64`: 20 Hz Butterworth LPF delay lines (`envX[3]`, `envY[3]`).
- **SDRAM Buffers**: None (`NR[1]` uses no SDRAM).
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`PLUGIN+0x1060`, `0x3B808081`)
  - `attackTime = 0.001f` s, `attackCoeff = 0.9514f` (`0x3F738EF3`)
  - Mode I: `releaseTime = 0.02f` s (`0x3CA3D70A`), `releaseCoeff = 0.9975f` (`0x3F7F5C29`)
  - Mode II: `releaseTime = 0.2f` s (`0x3E4CCCCD`), `releaseCoeff = 0.9998f` (`0x3F7FF2E5`)
  - `holdSamples = 0.0f`
  - `w0 = 0.002849517f` (`0x3B3ABEF7`), `2*Q = 1.414f` (`0x3FB4FDF4`)
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [Fast_Gate.c](../../../Components/Effects/Decompiled/NR/Fast_Gate.c)
