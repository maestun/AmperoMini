# Jetter N

**Jetter N** is the negative-feedback sibling of **Jetter**, implementing a classic stereo flanger with inverted (`-Feedback`) regeneration. Negative feedback cancels odd harmonics and shifts the comb-filter notch spacing to produce a hollow, vocal, "through-zero"-style flanging sweep.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[7]` *(primary)* | `JetterN` | 3840 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000408F9` | `0x0004099D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `d = knob[0] / 255.0f` (`0.0..1.0`), smoothed per block (`step = (target - cur) * 0.00022676f`)<br>`modSpan = 13.0f + 119.0f * d` (`13..132` samples) | LFO modulation sweep width (`~0.29 ms` to `~2.99 ms` peak-to-peak excursion). |
| `knob[1]` | `Rate` | When `Sync == 0`:<br>`rate = 2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` cycles/sample (`~0.10..10.0 Hz`)<br>When `Sync == 1`:<br>Selects tap-tempo multiplier `mult` (`0..10`: `4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`, default `1.0`)<br>`rate = 1.0f / (tapTempo * 44.1f * mult)` | LFO oscillation frequency (free-running via `pow1_5[256]` or subdivided from `*tapTempo` ms). |
| `knob[2]` | `Pre Delay` | `p = knob[2] / 255.0f` (`0.0..1.0`), smoothed per block<br>`baseDelay = 5.0f + 105.0f * p` (`5..110` samples) | Minimum base delay offset (`~0.11 ms` to `~2.49 ms`). |
| `knob[3]` | `Feedback` | `fb = knob[3] / 255.0f` (`0.0..1.0`), smoothed per block | Negative feedback regeneration gain (`-prevWet * fb`) fed back into each delay line. |
| `knob[4]` | `Sync` | Integer mode (`(int32_t)(float)knob[4] == 1` enables tap sync) | Toggles free-running `Rate` (`0`) vs. tap-tempo beat-synced LFO (`1`). |

## DSP Signal Flow & Algorithm

```text
                       ┌──► (-) ──► Clip[-1.7, 1.7] ──► Delay L (250 samp, frac) ──┬──► × 0.7 ──► (+) ──► data[i]   (L)
                       │     ▲                                                    │               ▲
data[i] (L Input) ─────┤     └──────────────────── × (-Feedback) ◄────────────────┘               │
                       │                                                                          ├── × 0.8 Dry
                       │     ┌──────────────────── × (-Feedback) ◄────────────────┐               ▼
                       └──► (-) ──► Clip[-1.7, 1.7] ──► Delay R (250 samp, frac) ──┴──► × 0.7 ──► (+) ──► data[i+1] (R)
                             ▲
                             └─── LFO L = sin(2π·rate·n), LFO R = -LFO L (180° out of phase)
```

### Stage-by-Stage Breakdown

1. **Block Parameter Smoothing & Rate Calculation**
   - Identical to **Jetter**: normalizes `knob[0,2,3]` by `1.0f / 255.0f`, computes free-running `rate` via `pow1_5[knob[1]]` or beat-synced `rate` from `*tapTempo` when `Sync == 1`, and applies per-sample block-linear smoothing `(target - cur) * 0.00022676f`.
2. **Anti-Phase Stereo Sine LFO & Delay Modulation**
   - `lfoL = sinf(rate * 6.283185f * lfoPhaseIdx)`, `lfoR = -lfoL`, phase wraps at `1.0f / rate`.
   - Computes `delayL` and `delayR` over `5.0..242.0` samples using `(5.0 + 105.0 * PreDelay) + (13.0 + 119.0 * Depth) * 0.5 * (1 ± lfoL)`.
3. **Negative Feedback & Fractional Delay Lines**
   - Differs from **Jetter** exclusively in feedback polarity: subtracts `prevWet * Feedback` from `inL` (`vmls.f32` instead of `vmla.f32`) before clamping to `[-1.7f, +1.7f]`.
   - Reads and linearly interpolates from dual 250-sample circular buffers (`s_delayBufL`, `s_delayBufR`).
4. **Dry/Wet Mix & Bypass Behavior**
   - Outputs `data[i] = 0.8f * inL + 0.7f * wetL` and `data[i+1] = 0.8f * inL + 0.7f * wetR`.
   - When `*moduleSwitch == 0`, processing is skipped and input passes through unmodified (`bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 2076 bytes)**:
  - `+0x00..+0x48`: LFO sample counter, smoothed/target parameters, previous wet outputs (`L/R`), circular write/read indices (`L/R`).
  - `+0x4C..+0x433`: `delayBufL[250]` (1000 bytes).
  - `+0x434..+0x81B`: `delayBufR[250]` (1000 bytes).
- **SDRAM Buffers**: None (`0x80800000` unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0xE68`)
  - Rate range: `2.2676e-06f` base + `0.0002244924f * pow1_5[knob[1]]`; smoothing factor `0.00022676f`
  - Delay geometry: base `5.0f + 105.0f * preDelay`, span `13.0f + 119.0f * depth`, buffer length `250`
  - Feedback clamp: `[-1.7f, +1.7f]`; dry/wet mix gains: `0.8f` dry, `0.7f` wet
- **Shared `global.c` Tables**: `pow1_5[256]` (referenced at `0x00040E68`).

## Source Code

Decompiled C99 implementation: [Jetter_N.c](../../../Components/Effects/Decompiled/FX3_MOD/Jetter_N.c)
