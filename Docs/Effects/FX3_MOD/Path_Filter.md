# Path Filter

**Path Filter** is a 4-step sequenced resonant bandpass filter (inspired by step-filter / sample-and-hold modulation pedals such as the ZVex Seek Wah / Line 6 Obi-Wah) featuring a fixed `100 Hz` input high-pass filter, free-running or Tap-Tempo-synced step rate control, and a sweeping bandpass filter whose center frequency and Q-factor track each step level.

Decompiled source: [Path_Filter.c](../../../Components/Effects/Decompiled/FX3_MOD/Path_Filter.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[25]` *(primary)* | `PathFilter` | 4056 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000409F9` | `0x00040B41` |
| `FX1[17]` | `PathFilter` | 4056 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023DF9` | `0x00023F41` |
| `FX2_DRV[33]` | `PathFilter` | 4056 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A1F9` | `0x0002A341` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Step 1** | `s1 = knob[0] / 255.0f` (`0.0 .. 1.0`) | Filter target for step 1 (`fc = 420 .. 2100 Hz`, `Q = 6.0 .. 2.0`) |
| `knob[1]` | **Step 2** | `s2 = knob[1] / 255.0f` (`0.0 .. 1.0`) | Filter target for step 2 (`fc = 420 .. 2100 Hz`, `Q = 6.0 .. 2.0`) |
| `knob[2]` | **Step 3** | `s3 = knob[2] / 255.0f` (`0.0 .. 1.0`) | Filter target for step 3 (`fc = 420 .. 2100 Hz`, `Q = 6.0 .. 2.0`) |
| `knob[3]` | **Step 4** | `s4 = knob[3] / 255.0f` (`0.0 .. 1.0`) | Filter target for step 4 (`fc = 420 .. 2100 Hz`, `Q = 6.0 .. 2.0`) |
| `knob[4]` | **Rate** | Free (`Sync != 1`): `rate = 2.2676e-6f + pow3[knob[4]] * 2.244924e-4f` cycles/sample (`0.1 .. 10.0 Hz`). Sync (`Sync == 1`): subdivision index `0..10` | Controls full 4-step cycle speed (or beat subdivision when synced) |
| `knob[5]` | **Sync** | Integer flag `0` (Free) or `1` (Tap Tempo Sync) | Switches between free-running `Rate` (`0.1..10.0 Hz`) and `*tapTempo` beat sync |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► 100 Hz Butterworth HPF ─► Resonant Bandpass Filter ─┬─► data[i] (L)
                 (Q = 0.707, fixed)      (fc = 420 + 1680*step,    └─► data[i+1] (R)
                                          Q = 2 + 4*(1-step), +17 dB)
                                                    ▲
                                                    │ step_val
                                           4-Step Sequencer
                                        [Step 1, Step 2, Step 3, Step 4]
                                                    ▲
                                                    │ rate (smoothed)
                                     Free (pow3) / Tap Tempo Sync
```

### Stage-by-Stage Breakdown

1. **Fixed Input High-Pass Filter (`s_hpf`)**
   - A 2nd-order Butterworth HPF (`w0 = 0.01424759 rad`, `fc = 100 Hz`, `Q = 0.707` via `alpha = sin(w0) / 1.414f`) removes sub-bass rumble before the resonant bandpass stage.
   - Implemented as an unnormalized Direct Form I biquad with explicit division by `a0`.

2. **Rate & Tap-Tempo Sync Generator**
   - When `Sync != 1`: `target_rate = 2.2676e-6f + pow3[knob[4]] * 0.0002244924f` cycles/sample (corresponding to `0.1 Hz .. 10.0 Hz` at `44.1 kHz`).
   - When `Sync == 1`: `target_rate = 1.0f / (tapTempo[0] * 44.1f * mult)`, where `mult` maps `knob[4]` (`0..10`, else `1.0f`) to `[4.0, 2.0, 3.0, 1.33333325, 1.0, 1.5, 0.66666669, 0.5, 0.75, 0.33333331, 0.25]`.
   - `s_rate_cur` is linearly ramped per sample by `(target_rate - s_rate_cur) * 0.00022676f`.

3. **4-Step Sequencer**
   - Quarter-period duration in samples is `step_len = (1.0f / s_rate_cur) * 0.25f`.
   - Sample counter `s_step_phase` increments by `1.0f` per sample and wraps to `0.0f` when `s_step_phase >= 4.0f * step_len`, selecting `s_step[0..3]` across the four equal quadrants.

4. **Dynamic Resonant Bandpass Filter (`s_bpf`)**
   - Recomputes biquad coefficients per sample from `step_val`:
     - Center frequency: `fc = 420.0f + 1680.0f * step_val` (`420 Hz .. 2100 Hz`).
     - Quality factor: `Q = 2.0f + 4.0f * (1.0f - step_val)` (`6.0` at `420 Hz`, `2.0` at `2100 Hz`).
     - `alpha = sinf(w0) / (2.0f * Q)`, `b0 = 7.0795f * alpha`, `b1 = 0`, `b2 = -b0`, `a0 = 1 + alpha`, `a1 = -2 * cosf(w0)`, `a2 = 1 - alpha`.
   - The `7.0795f` scaling provides `+17.0 dB` passband makeup gain.

5. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`44.1f` samples/ms).
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, 144 bytes / 36 floats)**:
  - `+0x000..+0x028`: Sequencer phase (`s_step_phase`), rate state (`s_rate_target`, `s_rate_cur`), step targets `s_step[0..3]`, and cached knob parameters.
  - `+0x02C..+0x058`: Fixed `100 Hz` HPF coefficients (`b[3]`, `a[3]`) and state (`x[3]`, `y[3]`).
  - `+0x05C..+0x088`: Dynamic BPF coefficients (`b[3]`, `a[3]`) and state (`x[3]`, `y[3]`).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**: `pow3[256]` (matched at `0x00040F5C`).
