# Lofi Eko

Stereo digital delay with a post-delay lo-fi degradation chain consisting of a sample-rate reducer ("Krush"), a bit-depth quantizer ("Bit"), and a fixed 2 kHz 2nd-order Butterworth low-pass anti-imaging filter. Delay feedback is tapped before the lo-fi stages so repeats remain clean in memory while each echo is crushed at the wet output.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `DLY[13]` | `LofiEko` | 7400 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x00045C9D` | `0x00045DED` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Mix | `knob[0] / 255.0` (smoothed, `0.0..1.0`) | Wet level added to unity dry signal (`dry + wet * mix`) |
| `knob[1]` | Feedback | `knob[1] / 255.0` (smoothed, `0.0..1.0`) | Delay feedback gain (pre-crush delayed signal) |
| `knob[2]` | Time | Unsynced: `knob[2] * 44.1` samples (`20..4000 ms`, clamped `[882, 176400]`); Synced: subdivision index `0..10` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25` x `tapTempo * 44.1`) | Delay line length in samples |
| `knob[3]` | Bit | `bitParam = 1.0 - knob[3] / 255.0` (smoothed); `bits = round(8 + 8 * bitParam)` (`16..8` bits) | Bit-depth reduction (higher knob = fewer bits) |
| `knob[4]` | Krush | `pow3[knob[4]]` (smoothed, `0.0..1.0`); `period = floor(2 + 62 * krush)` (`2..64` samples) | Sample-rate decimation factor (`22.05 kHz` down to `689 Hz`) |
| `knob[5]` | Sync | `0` = free ms, `1` = tap-tempo sync (`knob[2]` selects subdivision `0..10`) | Enables tempo sync for the delay time |
| `knob[6]` | Trail | `0` = hard bypass & buffer clear, `1` = trails on (see firmware quirk below) | Controls delay tail behavior when bypassed |

## DSP Signal Flow & Algorithm

```
inL/R ──┬─────────────────────────────────────────────────────────────────────────────(+)──> outL/R
        │                                                                              ▲
        │  ┌─────────── feedback ───────────┐                                          │ * mix
        │  ▼                                │                                          │
        └─(+)──> [* fade] ──> [Delay Line (L/R)] ──> [Krush (S/H 2..64x)] ──> [Bit (16..8b)] ──> [2 kHz LPF]
                              (20..4000 ms)
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Smoothing**:
   `mix`, `feedback`, `bitParam`, `krush`, and `currentDelaySamples` (when unsynced) advance per stereo sample by `(target - current) * 0.00022676` (`1 / 4410`). When `Sync == 1`, delay time snaps immediately.
2. **Stereo Fractional Delay Line (`sub_00046398`)**:
   - Sums `in + delayOut * feedback`, multiplies by `fadeGain` (ramping `0 -> 1` at `0.0005` per sample; no hard clipper), and writes to a `176,400`-sample circular SDRAM buffer (`4.0 s`).
   - Reads back with 2-point linear interpolation and stores the result in `delayOut[ch]` for feedback.
3. **Sample-Rate Reducer / "Krush" (`sub_0004645C`)**:
   - Integer hold period `N = (int)(2.0f + 62.0f * krush)` in `[2, 64]`, corresponding to effective sample rates from `22.05 kHz` down to `689.1 Hz`.
   - Accumulates `srCounter[ch] += 1.0f`; while `srCounter[ch] < N`, outputs the held sample `srHold[ch]`. When `diff = srCounter[ch] - N >= 0`, updates `srHold[ch] = (1 - diff) * x + diff * srHold[ch]` and wraps `srCounter[ch] = diff`.
4. **Bit-Depth Quantizer / "Bit" (`sub_000462F0`)**:
   - `bits = (int)((double)(8.0f + 8.0f * bitParam) + 0.5)` (`16` down to `8` bits as `Bit` increases from `0` to `255`).
   - `levels = (int)(2^bits - 1)` (`65535` down to `255`).
   - Symmetric mid-tread quantization: `y = sign(x) * round(|x| * levels) / levels`.
5. **Fixed 2 kHz Butterworth Low-Pass Filter**:
   - Direct Form I biquad smoothing high-frequency aliasing/imaging from the bitcrusher and sample-rate reducer:
     - `b0 = 0.01681873`, `b1 = 0.03363746`, `b2 = 0.01681873`
     - `a1 = -1.601052`, `a2 = 0.6683272`
6. **Output Mixing & Bypass/Trail Quirk**:
   - **Active (`*moduleSwitch != 0`)**: `out = in + wet * mix`, sets `clearedFlag = 0`.
   - **Bypassed with Trail ON (`trail == 1`) — Original Firmware Bug**: At `0x000460E6`, the binary executes `cmp.w r9, #0` (comparing the `moduleSwitch` pointer address against `NULL` rather than checking `*moduleSwitch == 0`). For any valid non-NULL pointer, the trail DSP branch is skipped.
   - **Bypassed with Trail OFF (`trail == 0`)**: Passes dry audio through; on the first bypassed sample clears the entire stereo SDRAM buffer (`0x158880` bytes), resets `readIdx[0]`, `writeIdx[0]`, `delayOut[0..1]`, `fadeGain = 0`, and sets `clearedFlag = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`DLY_RAM`, base `0x20020800`, 176 B)**: Parameter targets/smoothed values (`+0x00..0x4C`), delay indices and feedback taps (`+0x50..0x6C`), sample-rate reducer state (`+0x70..0x7C`), and stereo biquad `x`/`y` state (`+0x80..0xAC`).
- **SDRAM Buffers (`DLY_SDRAM`, base `0x80420000`, 1,411,200 B = `0x158880`)**:
  - Contiguous stereo buffer `delayBuf[2][176400]` (`4.0 s` per channel).
- **Shared Lookup Tables (`global.c`)**:
  - `pow3[256]` (`0x00046AEC`) for the `Krush` curve
  - `d255` (`1 / 255 = 0.0039215686f`)

## Source

Decompiled C99 implementation: [Lofi_Eko.c](../../../Components/Effects/Decompiled/DLY/Lofi_Eko.c)
