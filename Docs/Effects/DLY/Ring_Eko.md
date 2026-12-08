# Ring Eko

Stereo digital delay paired in parallel with a cosine ring modulator (100-2100 Hz carrier). The delay wet signal and ring-modulated signal are independently leveled (`Dly Mix` and `Ring Mix`), summed through a shared 2nd-order Butterworth tone low-pass filter (500-5000 Hz), and added back to the unity dry signal.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `DLY[14]` | `RingEko` | 9628 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x0004620D` | `0x00046369` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Dly Mix | `knob[0] / 255.0` (smoothed, `0.0..1.0`) | Level of delayed signal summed into Tone LPF |
| `knob[1]` | Feedback | `knob[1] / 255.0` (smoothed, `0.0..1.0`) | Delay line feedback gain |
| `knob[2]` | Time | Unsynced: `knob[2] * 44.1` samples (`20..4000 ms`, clamped `[882, 176400]`); Synced: subdivision index `0..10` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25` x `tapTempo * 44.1`) | Delay line length in samples |
| `knob[3]` | Ring Mix | `knob[3] / 255.0` (smoothed, `0.0..1.0`) | Level of ring-modulated signal summed into Tone LPF |
| `knob[4]` | Freq | `f = knob[4] / 255.0` (smoothed); `fc = 100 + 2000 * f^3` Hz (`100..2100 Hz`) | Ring modulator cosine carrier frequency |
| `knob[5]` | Tone | `knob[5] / 255.0` (smoothed); `fc = 500 + 4500 * tone` Hz (`500..5000 Hz`) | Cutoff frequency of shared post-sum 2nd-order Butterworth LPF |
| `knob[6]` | Sync | `0` = free ms, `1` = tap-tempo sync (`knob[2]` selects subdivision `0..10`) | Enables tempo sync for the delay time |
| `knob[7]` | Trail | `0` = hard bypass & buffer clear, `1` = trails on | Controls delay tail decay when bypassed (ring mod is muted during trails) |

## DSP Signal Flow & Algorithm

```
inL/R ──┬──────────────────────────────────────────────────────────────────────(+)──> outL/R
        │                                                                       ▲
        ├─> [Cosine Ring Mod (100..2100 Hz)] ──> [* fade] ──> [* Ring Mix] ──┐  │
        │                                                                    ▼  │
        │   ┌─────────── feedback ───────────┐                              (+)─┴─> [Tone LPF]
        │   ▼                                │                               ▲      (500..5000 Hz)
        └──(+)──> [clip ±1.7] ──> [* fade] ──┴──> [Delay Line (L/R)] ──> [* Dly Mix]
                                                  (20..4000 ms, lin.interp)
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Smoothing**:
   `dlyMix`, `feedback`, `ringMix`, `freqKnob`, `tone`, and `currentDelaySamples` (when unsynced) advance per stereo sample pair by `(target - current) * 0.00022676` (`1 / 4410`). Synced delay time snaps immediately. Whenever `tone != toneTarget`, the Tone LPF coefficients are recomputed.
2. **Parallel Cosine Ring Modulator**:
   - Carrier frequency follows a cubic curve: $f_c = 100 + 2000 \cdot \text{freq}^3$ Hz (`100..2100 Hz`), normalized to $f_{\text{norm}} = f_c / 44100$.
   - Maintains per-channel phase-continuous sample counters `ringCounter[ch]`; on frequency change, rescales `ringCounter[ch] *= (prevFreq / curFreq)`.
   - Computes `ringOut = in * cosf(phase) * fadeGain` (with single-wrap `if (phase > 2*pi) phase -= 2*pi`).
3. **Parallel Stereo Fractional Delay Line (`sub_00046B44`)**:
   - Sums dry `in + delayOut * feedback`, hard-clips to `[-1.7, +1.7]`, multiplies by `fadeGain` (`0 -> 1` at `0.0005` per sample), writes to a `176,400`-sample circular SDRAM buffer (`4.0 s`), and reads back with 2-point linear interpolation.
4. **Shared Tone Low-Pass Filter (`sub_00046A70`)**:
   - Bilinear 2nd-order Butterworth LPF with $Q = 0.707$ and $f_c = 500 + 4500 \cdot \text{tone}$ Hz:
     - $k = \tan(\pi f_c / 44100)$, $a_0 = 0.707 k^2 + k + 0.707$
     - $b_0 = b_2 = 0.707 k^2 / a_0$, $b_1 = 2 b_0$
     - $a_1 = 1.414(k^2 - 1) / a_0$, $a_2 = (0.707 k^2 - k + 0.707) / a_0$
   - Filters `delayOut * dlyMix + ringOut * ringMix` per channel, then adds directly to unity dry input (`out = dry + lpfOut`).
5. **Bypass & Trail Behavior**:
   - **Active (`*moduleSwitch != 0`)**: Runs both ring modulator and delay line, sums both into Tone LPF, outputs `dry + lpfOut`, sets `clearedFlag = 0`.
   - **Bypassed with Trail ON (`trail == 1`)**: Ring modulator is silenced; delay line receives only `delayOut * feedback`, scales by `dlyMix`, passes through the Tone LPF, and sums with unity dry (`out = dry + lpfOut`).
   - **Bypassed with Trail OFF (`trail == 0`)**: Passes dry audio through; on the first bypassed sample resets delay read/write indices and taps, clears the stereo SDRAM buffer (`0x158880` bytes), sets `fadeGain = 0`, and sets `clearedFlag = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`DLY_RAM`, base `0x20020800`, 216 B)**: Parameters (`+0x00..0x50`), ring modulator oscillator state (`+0x54..0x68`), Tone LPF `a1/a2` (`+0x6C..0x70`), delay indices and taps (`+0x74..0x98`), Tone LPF `b0..b2` (`+0x9C..0xA4`), and stereo LPF `x`/`y` state (`+0xA8..0xD4`).
- **SDRAM Buffers (`DLY_SDRAM`, base `0x80420000`, 1,411,200 B = `0x158880`)**:
  - Contiguous stereo buffer `delayBuf[2][176400]` (`4.0 s` per channel).
- **Shared Lookup Tables (`global.c`)**:
  - `d255` (`1 / 255 = 0.0039215686f`)

## Source

Decompiled C99 implementation: [Ring_Eko.c](../../../Components/Effects/Decompiled/DLY/Ring_Eko.c)
