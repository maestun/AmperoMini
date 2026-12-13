# Sweep Eko

Stereo digital delay featuring a post-delay triangle-LFO-swept resonant bandpass filter on the echoes. The left and right filter LFOs run 180 degrees out of phase, creating a wide auto-wah / sweeping filter motion across stereo delay repeats while the feedback path remains unfiltered.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `DLY[11]` | `SweepEko` | 5024 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000458E5` | `0x00045B01` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Mix | `knob[0] / 255.0` (smoothed, `0.0..1.0`) | Wet level added to unity dry signal (`dry + wet * mix`) |
| `knob[1]` | Feedback | `knob[1] / 255.0` (smoothed, `0.0..1.0`) | Delay feedback gain (pre-filter delayed signal fed back to input) |
| `knob[2]` | Time | Unsynced: `knob[2] * 44.1` samples (`20..4000 ms`, clamped `[882, 176400]`); Synced: subdivision index `0..10` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25` x `tapTempo * 44.1`) | Delay line length in samples |
| `knob[3]` | Sweep Depth | `knob[3] / 255.0` (smoothed, `0.0..1.0`) | Scales bandpass filter sweep range (`100 Hz` up to `100 + 2900 * depth` Hz) |
| `knob[4]` | Sweep Rate | Unsynced: `2.2676e-6 + pow3[knob[4]] * 0.0002244924` phase/sample (`0.05..5.0 Hz` full triangle cycle); Synced: `1 / (tapTempo * 44.1 * mult)` | Triangle LFO rate for the bandpass sweep |
| `knob[5]` | Swp Sync | `0` = free rate, `1` = tap-tempo sync (`knob[4]` selects note subdivision `0..10`) | Enables tempo sync for the sweep LFO |
| `knob[6]` | Time Sync | `0` = free ms, `1` = tap-tempo sync (`knob[2]` selects note subdivision `0..10`) | Enables tempo sync for the delay time |
| `knob[7]` | Trail | `0` = hard bypass & buffer clear, `1` = trails on | Controls delay tail decay when bypassed |

## DSP Signal Flow & Algorithm

```
inL/R ──┬──────────────────────────────────────────────────────────(+)──> outL/R
        │                                                           ▲
        │  ┌────────────────────── feedback ─────────────────────┐  │ * mix
        │  ▼                                                     │  │
        └─(+)──> [* fade] ──> [clip ±1.7] ──> [* fade] ──> [Delay Line (L/R)] ──> [Swept BPF Q=5, *4]
                                                           (20..4000 ms, lin.interp)  ▲
                                                                                      │
                                                           [Stereo Triangle LFO 180°] ┘
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Smoothing**:
   At the start of each frame, `mix`, `feedback`, `sweepDepth`, `currentDelaySamples` (when `Time Sync == 0`), and `lfoStep` (when `Swp Sync == 0`) compute a per-sample step `(target - current) * 0.00022676` (`1 / 4410`, ~100 ms time constant) added on every stereo sample pair. When sync is enabled (`== 1.0f`), delay time and/or LFO step snap immediately to the synced target.
2. **Input Soft-Fade & Limiter**:
   The summed `in + feedback * delayOut` is multiplied by `fadeGain`, hard-clipped to `[-1.7, +1.7]`, and multiplied by `fadeGain` a second time before writing to the circular SDRAM delay line. `fadeGain` ramps linearly from `0.0` to `1.0` at `0.0005` per sample (~45 ms) after initialization or trail-off bypass clear.
3. **Stereo Fractional Delay Line**:
   Independent L/R circular buffers of `176,400` floats (`4.0 s` at `44.1 kHz`) read with 2-point linear interpolation (`d1 * frac + d0 * (1 - frac)`). The raw interpolated delay output is stored in `delayOut[ch]` for feedback before filtering.
4. **Stereo Anti-Phase Triangle LFO**:
   Each channel maintains `lfoPhase[ch]` in `[0, 1]` and direction `lfoDir[ch]` in `{-1, +1}`, initialized to `L: (phase=0, dir=+1)` and `R: (phase=1, dir=-1)` so left and right sweep in opposite directions.
5. **Swept 2nd-Order Resonant Bandpass Filter**:
   - Cutoff frequency: $f_c = 100 + 2900 \cdot \text{lfoPhase} \cdot \text{sweepDepth}$ Hz.
   - Frequency warping factor: $k = \sin(\pi f_c / 44100)$, $Q = 5.0$.
   - Transfer function coefficients:
     - $a_0 = 5 k^2 + k + 5$
     - $b_0 = k / a_0$, $b_1 = 0$, $b_2 = -b_0$
     - $a_1 = 10(k^2 - 1) / a_0$, $a_2 = (5 k^2 - k + 5) / a_0$
   - Direct Form I biquad followed by `+12 dB` (`* 4.0f`) makeup gain.
6. **Output Mixing & Bypass/Trail**:
   - **Active (`*moduleSwitch != 0`)**: `out = in + wet * mix`, clears `clearedFlag = 0`.
   - **Bypassed with Trail ON (`trail == 1`)**: Delay input receives only `delayOut * feedback` (dry input muted from delay line), delay and swept BPF continue running, and `out = in + wet * mix`.
   - **Bypassed with Trail OFF (`trail == 0`)**: Passes dry input through; on the first bypassed sample, clears both SDRAM delay lines, resets `readIdx[0]`, `writeIdx[0]`, `delayOut[0..1]`, sets `fadeGain = 0`, and sets `clearedFlag = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`DLY_RAM`, base `0x20020800`, 180 B)**: Parameter targets/smoothed values (`+0x00..0x58`), read/write indices (`+0x5C..0x68`), feedback tap (`+0x6C..0x70`), stereo triangle LFO state (`+0x74..0x80`), and 2x3 biquad `x`/`y` state (`+0x84..0xB0`).
- **SDRAM Buffers (`DLY_SDRAM`, base `0x80420000`, 1,411,200 B)**:
  - Left delay line: `0x80420000` (`176,400` floats = `0xAC440` bytes)
  - Right delay line: `0x804CC440` (`176,400` floats = `0xAC440` bytes)
- **Shared Lookup Tables (`global.c`)**:
  - `pow3[256]` (`0x000462BC`) for non-synced sweep rate curve
  - `d255` (`1 / 255 = 0.0039215686f`)

## Source

Decompiled C99 implementation: [Sweep_Eko.c](../../../Components/Effects/Decompiled/DLY/Sweep_Eko.c)
