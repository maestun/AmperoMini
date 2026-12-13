# Trem Eko

Stereo digital delay with a pre-delay anti-phase stereo sine tremolo modulator. Before entering the left and right delay lines, the wet send is amplitude-modulated by opposite-phase unipolar sine waves (tempo-syncable or free-running), producing pulsing stereo repeats while keeping the dry signal unmodulated.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `DLY[12]` | `TremEko` | 5000 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000458F9` | `0x00045ADD` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Mix | `knob[0] / 255.0` (smoothed, `0.0..1.0`) | Equal-midpoint wet/dry mix (`mix < 0.5`: `dry + 2*mix*wet`; `mix >= 0.5`: `wet + 2*(1-mix)*dry`) |
| `knob[1]` | Feedback | `knob[1] / 255.0` (smoothed, `0.0..1.0`) | Delay feedback gain |
| `knob[2]` | Time | Unsynced: `knob[2] * 44.1` samples (`20..4000 ms`, clamped `[882, 176400]`); Synced: subdivision index `0..10` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25` x `tapTempo * 44.1`) | Delay line length in samples |
| `knob[3]` | Trem Depth | `knob[3] / 255.0` (smoothed, `0.0..1.0`) | Amplitude modulation boost depth (`1.0` to `1.0 + depth`, up to `+6 dB`) |
| `knob[4]` | Trem Rate | Unsynced: `4e-5 + pow3[knob[4]] * 0.00043` cycles/sample (`1.764..20.727 Hz`); Synced: `1 / (tapTempo * 44.1 * mult)` | Tremolo LFO frequency |
| `knob[5]` | Trem Sync | `0` = free rate, `1` = tap-tempo sync (`knob[4]` selects subdivision `0..10`) | Enables tempo sync for the tremolo LFO |
| `knob[6]` | Time Sync | `0` = free ms, `1` = tap-tempo sync (`knob[2]` selects subdivision `0..10`) | Enables tempo sync for the delay time |
| `knob[7]` | Trail | `0` = hard bypass & buffer clear, `1` = trails on | Controls delay tail decay when bypassed |

## DSP Signal Flow & Algorithm

```
inL/R ──┬─────────────────────────────────────────────────────────────> [Wet/Dry Mix] ──> outL/R
        │                                                                      ▲
        │                                  ┌─────────── feedback ──────────┐   │
        │                                  ▼                               │   │
        └─> [Anti-Phase Sine Tremolo] ──> (+) ──> [clip ±1.7] ──> [* fade] ┴──> [Delay Line (L/R)]
             L: 1 + depth*(1+sin)/2                                             (20..4000 ms, lin.interp)
             R: 1 + depth*(1-sin)/2
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Smoothing**:
   `mix`, `feedback`, `tremDepth`, `currentDelaySamples` (when unsynced), and `tremFreq` (when unsynced) advance per sample by `(target - current) * 0.00022676` (`1 / 4410`). Synced delay time and tremolo rate snap immediately.
2. **Pre-Delay Anti-Phase Stereo Sine Tremolo**:
   - Uses a shared phase counter `lfoCounter` with phase-continuity compensation on frequency change: `lfoCounter *= (prevFreq / curFreq)`.
   - The counter increments by `1.0` for L and `1.0` for R (total `+2.0` per stereo sample pair), while the sine argument uses `freq * 2*pi * 0.5 * lfoCounter`, yielding an effective LFO rate of `freq * 44100` Hz.
   - Left gain: `1.0 + tremDepth * 0.5 * (1.0 + sin(...))`
   - Right gain: `1.0 + tremDepth * 0.5 * (1.0 - sin(...))`
3. **Stereo Fractional Delay Line**:
   Each channel sums its tremolo-modulated input with `delayOut[ch] * feedback`, hard-clips to `[-1.7, +1.7]`, scales by `fadeGain` (ramping `0 -> 1` at `0.0005` per sample), writes to a `176,400`-sample circular SDRAM buffer (`4.0 s`), and reads back with 2-point linear interpolation.
4. **Mix Law & Bypass/Trail**:
   - **Active (`*moduleSwitch != 0`)**:
     - `mix < 0.5`: `out = dry + 2 * mix * wet`
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * dry`
   - **Bypassed with Trail ON (`trail == 1`)**: Delay lines receive only `delayOut * feedback` (tremolo LFO paused). Dry signal stays at unity even for `mix >= 0.5` (`out = dry + wet`), while `mix < 0.5` uses `dry + 2 * mix * wet`.
   - **Bypassed with Trail OFF (`trail == 0`)**: Passes dry signal directly; on first bypassed sample clears both SDRAM delay buffers, resets read/write indices, scratch samples, `mix`/`mixTarget`, `fadeGain = 0`, and sets `clearedFlag = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`DLY_RAM`, base `0x20020800`, 144 B)**: Parameter targets/smoothed values (`+0x00..0x6C`), delay read/write indices (`+0x70..0x7C`), feedback taps (`+0x80..0x84`), and interpolation scratch (`+0x0C`, `+0x88..0x8C`).
- **SDRAM Buffers (`DLY_SDRAM`, base `0x80420000`, 1,411,200 B)**:
  - Left delay line: `0x80420000` (`176,400` floats = `0xAC440` bytes)
  - Right delay line: `0x804CC440` (`176,400` floats = `0xAC440` bytes)
- **Shared Lookup Tables (`global.c`)**:
  - `pow3[256]` (`0x0004629C`) for free-running tremolo rate curve
  - `d255` (`1 / 255 = 0.0039215686f`)

## Source

Decompiled C99 implementation: [Trem_Eko.c](../../../Components/Effects/Decompiled/DLY/Trem_Eko.c)
