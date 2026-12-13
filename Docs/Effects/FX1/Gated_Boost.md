# Gated Boost

**Gated Boost** is a clean-to-high-headroom boost pedal combined with a fast hard-threshold noise gate, a continuously variable low-cut high-pass filter (`100 Hz–300 Hz`), and a `2 kHz` high-shelf treble contour (`0..+4 dB`) paired with `0..+20 dB` of broadband output gain.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[52]` *(primary)* | `GatedBoost` | 5416 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x000244C1` | `0x00024655` |
| `FX2_DRV[52]` | `GatedBoost` | 5416 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A8C1` | `0x0002AA55` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Boost` | `b = knob[0] / 255.0f` (`0.0..1.0`). Slewed toward target by `±0.003f` per block. | Drives both the broadband output gain `10^b` (`0 dB` to `+20 dB`) and the `2 kHz` high-shelf filter gain `4 * b` dB (`0 dB` to `+4 dB`), for up to `+24 dB` total HF boost. |
| `knob[1]` | `Gate` | `g = knob[1] / 255.0f` (`0.0..1.0`). Updated immediately inside the sample loop on change. | Sets noise-gate threshold in dB: `T_dB = (1 - g) * (-100.0) - 5.231248` (`-105.23 dB` at min to `-5.23 dB` at max), converted via `10^(T_dB * 0.05)`. |
| `knob[2]` | `Low Cut` | `c = knob[2] / 255.0f` (`0.0..1.0`). Slewed toward target by `±0.003f` per block. | Sweeps the 2nd-order Butterworth HPF cutoff linearly from `100 Hz` (`c = 0`) to `300 Hz` (`c = 1`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬─► |x| >= thresh ─► Attack/Hold/Release Env ─► (×) ──► 2nd-Order HPF (100–300 Hz)
             │                                                ▲                   │
             └────────────────────────────────────────────────┘                   ▼
                                                                      2 kHz High Shelf (0..+4 dB)
                                                                                  │
                                                                                  ▼
                                                                      Broadband Gain (10^boost)
                                                                                  │
                                                                      ┌───────────┴───────────┐
                                                                      ▼                       ▼
                                                                 data[i] (L)             data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Block-Level Parameter Smoothing & Coefficient Updates**
   - `Boost` and `Low Cut` targets are slewed toward their knob targets by `±0.003f` per audio block.
   - When `s_lowCutCur` changes, the 2nd-order HPF coefficients are recomputed.
   - When `s_boostCur != s_boostTarget`, the broadband gain `powf(10.0f, s_boostCur)` and the `2 kHz` high-shelf biquad coefficients (`sub_00024A00`) are recomputed.
2. **Stage 1: Noise Gate**
   - If `s_gateCur != s_gateTarget`, updates `s_gateThreshDb = (1.0f - s_gateCur) * (-100.0f) - 5.231248f` and `s_gateThreshLin = powf(10.0f, s_gateThreshDb * 0.05f)`.
   - Compares instantaneous magnitude `|data[i]|` against `s_gateThreshLin` to set `targetGain = 0.0f` (closed) or `1.0f` (open).
   - Smooths `s_gateEnvCurr` with an asymmetric attack/hold/release envelope:
     - **Attack** (`targetGain > envPrev`): `env = 0.995 * envPrev + 0.005 * targetGain`, resets hold counter (`~4.5 ms` time constant at `44.1 kHz`).
     - **Hold** (`holdCounter <= 0.0f`): holds `envPrev` for 1 sample (`s_gateHoldSamples = 0.0f`), incrementing `holdCounter` to `1.0f`.
     - **Release** (`holdCounter > 0.0f && targetGain <= envPrev`): `env = 0.999 * envPrev + 0.001 * targetGain` (`~22.7 ms` time constant at `44.1 kHz`).
   - Multiplies input sample `data[i]` by `s_gateEnvCurr`.
3. **Stage 2: 2nd-Order Butterworth Low-Cut HPF**
   - Audio EQ Cookbook 2nd-order HPF with `fc = 100.0f + lowCut * 200.0f` (`100..300 Hz`), `omega = fc * 2.267574e-05f * 6.283185f`, and `alpha = sin(omega) / 1.414f` (`Q ≈ 0.707`).
   - Evaluated in Direct Form I (`s_hpfB[3]`, `s_hpfA[2]`, `s_hpfX[3]`, `s_hpfY[3]`).
4. **Stage 3: 2 kHz High-Shelf Contour & Broadband Gain (`sub_00024A00`)**
   - Audio EQ Cookbook 2nd-order high-shelf filter at fixed `omega = 0.2849517f` (`~2000 Hz` at `44.1 kHz`), `S = 1` (`alphaBase = sin(omega) / 1.414f`, `beta = 2 * sqrt(A) * alphaBase`), with `A = 10^((boost * 4.0f) * 0.025f)` (`0..+4 dB`).
   - Multiplies the shelf output by `s_boostOutGain = powf(10.0f, s_boostCur)` (`1.0x..10.0x`, `0..+20 dB`).
5. **Mono-to-Stereo Output & Bypass Behavior**
   - Processes only `data[i]` (L) and duplicates the result to both `data[i]` (L) and `data[i + 1]` (R).
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched without resetting filter/gate states. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`1 / FS` literal `2.267574e-05f`).
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 152 bytes / 38 floats)**:
  - `+0x00..+0x20`: noise gate threshold, coefficients (`0.995f`, `0.999f`), hold counter (`0.0f`), and envelope state
  - `+0x24`: `s_boostOutGain` (`10^boost`)
  - `+0x28..+0x3C`: target and current normalized `Boost`, `Low Cut`, `Gate` parameters
  - `+0x40..+0x4F`: `s_hpfA[2]`, `s_shelfA[2]` denominator coefficients
  - `+0x50..+0x70`: `s_hpfB[3]`, `s_hpfX[3]`, `s_hpfY[3]`
  - `+0x74..+0x94`: `s_shelfB[3]`, `s_shelfX[3]`, `s_shelfY[3]`
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `1/255`: `0.003921569f` (`PLUGIN+0x1348`)
  - Parameter slew step: `0.003f` per block (`Boost`, `Low Cut`)
  - Gate attack/release IIR poles: `0.995f` / `0.999f`; threshold offset `-5.231248f` dB, span `-100.0f` dB
  - HPF Q denominator: `1.414f`; frequency range `100.0f + lowCut * 200.0f` Hz
  - High-shelf frequency: `omega = 0.2849517f` (`2000 Hz` at `44.1 kHz`), gain `0..+4 dB`
- **Shared `global.c` Tables**: None.

## Source Code

Decompiled C99 implementation: [Gated_Boost.c](../../../Components/Effects/Decompiled/FX1/Gated_Boost.c)
