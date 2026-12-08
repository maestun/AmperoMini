# Jetter

**Jetter** is a stereo modulated flanger effect with positive feedback (emulating classic studio/analog jet flanging), tempo sync support, adjustable pre-delay, and hard-clipped feedback regeneration. A single mono input is fed into dual anti-phase LFO-modulated fractional delay lines to produce a wide stereo flanging sweep.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[5]` *(primary)* | `Jetter` | 3840 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000408F9` | `0x0004099D` |
| `FX1[42]` | `Jetter` | 3840 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023CF9` | `0x00023D9D` |
| `FX2_DRV[42]` | `Jetter` | 3840 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A0F9` | `0x0002A19D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `d = knob[0] / 255.0f` (`0.0..1.0`), smoothed per block (`step = (target - cur) * 0.00022676f`)<br>`modSpan = 13.0f + 119.0f * d` (`13..132` samples) | LFO modulation sweep width (`~0.29 ms` to `~2.99 ms` peak-to-peak excursion). |
| `knob[1]` | `Rate` | When `Sync == 0`:<br>`rate = 2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` cycles/sample (`~0.10..10.0 Hz`)<br>When `Sync == 1`:<br>Selects tap-tempo multiplier `mult` (`0..10`: `4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`, default `1.0`)<br>`rate = 1.0f / (tapTempo * 44.1f * mult)` | LFO oscillation frequency (free-running via `pow1_5[256]` or subdivided from `*tapTempo` ms). |
| `knob[2]` | `Pre Delay` | `p = knob[2] / 255.0f` (`0.0..1.0`), smoothed per block<br>`baseDelay = 5.0f + 105.0f * p` (`5..110` samples) | Minimum base delay offset (`~0.11 ms` to `~2.49 ms`), shifting the comb-filter notch/peak spacing. |
| `knob[3]` | `Feedback` | `fb = knob[3] / 255.0f` (`0.0..1.0`), smoothed per block | Positive feedback regeneration gain from each delay output back into its delay input. |
| `knob[4]` | `Sync` | Integer mode (`(int32_t)(float)knob[4] == 1` enables tap sync) | Toggles free-running `Rate` (`0`) vs. tap-tempo beat-synced LFO (`1`). |

## DSP Signal Flow & Algorithm

```text
                       ┌──► (+) ──► Clip[-1.7, 1.7] ──► Delay L (250 samp, frac) ──┬──► × 0.7 ──► (+) ──► data[i]   (L)
                       │     ▲                                                    │               ▲
data[i] (L Input) ─────┤     └──────────────────── × (+Feedback) ◄────────────────┘               │
                       │                                                                          ├── × 0.8 Dry
                       │     ┌──────────────────── × (+Feedback) ◄────────────────┐               ▼
                       └──► (+) ──► Clip[-1.7, 1.7] ──► Delay R (250 samp, frac) ──┴──► × 0.7 ──► (+) ──► data[i+1] (R)
                             ▲
                             └─── LFO L = sin(2π·rate·n), LFO R = -LFO L (180° out of phase)
```

### Stage-by-Stage Breakdown

1. **Block Parameter Smoothing & Rate Calculation**
   - `Depth`, `Pre Delay`, and `Feedback` are normalized by `1.0f / 255.0f`.
   - When `Sync == 1`, `rate` is derived from `*tapTempo` (milliseconds) and the discrete subdivision multiplier table (`0..10`):
     $$\text{rate} = \frac{1}{\text{tapTempo} \times 44.1 \times \text{mult}}$$
   - When `Sync == 0`, `rate` uses the `pow1_5[256]` curve spanning `0.10 Hz` (`2.2676e-6` cycles/sample) to `10.0 Hz` (`2.2676e-4` cycles/sample).
   - At block entry, a per-sample linear increment `(target - cur) * 0.00022676f` (`1.0f / 4410.0f`) is computed for `Depth`, `Rate`, `Pre Delay`, and `Feedback` and added on each active sample.
2. **Anti-Phase Stereo Sine LFO**
   - Computes $\text{lfo}_L = \sin(2\pi \cdot \text{rate} \cdot n)$, with sample counter $n$ wrapping to `0` once $n \ge 1/\text{rate}$.
   - Left and right channels receive opposite-polarity modulation ($\text{lfo}_R = -\text{lfo}_L$), mapped to unipolar `[0, 1]` via `(lfo + 1.0f) * 0.5f`.
   - Instantaneous delay lengths:
     $$\text{delay}_{L,R} = (5.0 + 105.0 \cdot \text{PreDelay}) + (13.0 + 119.0 \cdot \text{Depth}) \cdot \frac{1 \pm \text{lfo}_L}{2}$$
     Total delay spans `5.0..242.0` samples (`0.11..5.49 ms`).
3. **Positive Feedback & Linearly Interpolated Delay Lines**
   - Feedback adds `+prevWet * Feedback` to the mono input `data[i]`, then hard-clips to `[-1.7f, +1.7f]` to prevent runaway self-oscillation.
   - Each channel uses a 250-float circular delay buffer (`s_delayBufL`, `s_delayBufR`) with linear interpolation between adjacent integer taps `buf[r]` and `buf[r-1]`.
4. **Dry/Wet Mix & Bypass Behavior**
   - Outputs `data[i] = 0.8f * inL + 0.7f * wetL` and `data[i+1] = 0.8f * inL + 0.7f * wetR`.
   - When `*moduleSwitch == 0`, the per-sample processing body is skipped and audio passes through unmodified (`bypassType` is ignored).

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

Decompiled C99 implementation: [Jetter.c](../../../Components/Effects/Decompiled/FX3_MOD/Jetter.c)
