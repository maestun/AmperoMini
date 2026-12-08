# Vintage Rack

Early-1980s rack-mount digital delay emulation featuring a pre-delay stereo pitch modulator, a 20-4000 ms stereo delay line, a variable 1-5 kHz 2nd-order Butterworth tone low-pass filter, fixed 2x sample-and-hold decimation (22.05 kHz effective rate), and 12-bit converter quantization (`4095` levels).

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `DLY[10]` | `VintageRack` | 9404 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x00045F51` | `0x000460C9` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Mix | `knob[0] / 255.0` (smoothed, `0.0..1.0`) | Equal-midpoint crossfading wet/dry mix (`mix < 0.5`: `dry + 2*mix*wet`; `mix >= 0.5`: `wet + 2*(1-mix)*dry`) |
| `knob[1]` | Feedback | `knob[1] / 255.0` (smoothed, `0.0..1.0`) | Delay feedback gain (pre-filter delayed signal) |
| `knob[2]` | Time | Unsynced: `knob[2] * 44.1` samples (`20..4000 ms`, clamped `[882, 176400]`); Synced: subdivision index `0..10` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25` x `tapTempo * 44.1`) | Main delay line length in samples |
| `knob[3]` | Mod | `knob[3] / 255.0` (direct, `0.0..1.0`) | Pre-delay pitch modulation sweep depth (`0..91` samples, up to `2.06 ms`) |
| `knob[4]` | Tone | `knob[4] / 255.0` (smoothed, `0.0..1.0`); `fc = 1000 + 4000 * tone` Hz | Post-delay 2nd-order Butterworth LPF cutoff (`1.0..5.0 kHz`) |
| `knob[5]` | Sync | `0` = free ms, `1` = tap-tempo sync (`knob[2]` selects subdivision `0..10`) | Enables tempo sync for the delay time |
| `knob[6]` | Trail | `0` = hard bypass & buffer clear, `1` = trails on | Controls delay tail decay when bypassed |

## DSP Signal Flow & Algorithm

```
inL/R ──┬────────────────────────────────────────────────────────────────────────────────────────> [Wet/Dry Mix] ──> outL/R
        │                                                                                                ▲
        │                                 ┌──────── feedback ────────┐                                   │ * 0.8
        │                                 ▼                          │                                   │
        └─> [Pre-Delay Mod (257-smp)] ──>(+)──> [clip ±2] ──> [*fade]┴──> [Delay Line] ──> [Tone LPF] ──> [22.05 kHz S/H] ──> [12-bit Quant]
            (2 Hz anti-phase tri LFO)                                     (20..4000 ms)   (1..5 kHz)
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Smoothing**:
   `mix`, `feedback`, `tone`, and `currentDelaySamples` (when unsynced) advance per stereo sample pair by `(target - current) * 0.00022676` (`1 / 4410`). `mod` updates immediately. Whenever `tone != toneTarget`, the Tone LPF biquad coefficients are recomputed.
2. **Pre-Delay Stereo Pitch Modulator (`sub_00046978`)**:
   - Fixed-rate anti-phase triangle LFO with phase increment `9.070295e-5` (`4 / 44100`, i.e., `2.0 Hz` full up-and-down cycle), initialized to `L: (phase=0, dir=+1)` and `R: (phase=1, dir=-1)`.
   - Modulated read delay `144 + 10 + 91 * lfoPhase * mod` samples (`3.49..5.56 ms`) inside a 257-sample DTCM circular buffer per channel with 2-point linear interpolation.
3. **Main Stereo Fractional Delay Line (`sub_00046A88`)**:
   - Sums modulated input with `delayOut[ch] * feedback`, hard-clips to `[-2.0, +2.0]`, scales by `fadeGain` (`0 -> 1` at `0.0005` per sample), writes to a `176,400`-sample circular SDRAM buffer (`4.0 s`), and reads back with linear interpolation.
4. **Tone Low-Pass Filter (`sub_000468A4`)**:
   - Bilinear 2nd-order Butterworth LPF with $Q = 0.707$ and $f_c = 1000 + 4000 \cdot \text{tone}$ Hz:
     - $k = \tan(\pi f_c / 44100)$, $a_0 = 0.707 k^2 + k + 0.707$
     - $b_0 = b_2 = 0.707 k^2 / a_0$, $b_1 = 2 b_0$
     - $a_1 = 1.414(k^2 - 1) / a_0$, $a_2 = (0.707 k^2 - k + 0.707) / a_0$
5. **Vintage Converter Emulation (22.05 kHz / 12-bit)**:
   - **2x Sample-and-Hold**: Updates `holdL/R` every 2nd sample (`decimCounter >= 2.0f -> hold = lpf, decimCounter = 0; decimCounter += 1`), simulating a `22.05 kHz` DAC rate.
   - **12-bit Quantization**: Symmetric mid-tread quantization with `4095` levels (`sign(x) * round(|x| * 4095) / 4095`), followed by a `0.8x` (`-1.94 dB`) wet trim.
6. **Wet/Dry Mix & Bypass/Trail**:
   - **Active (`*moduleSwitch != 0`)**: `mix < 0.5`: `dry + 2 * mix * wet`; `mix >= 0.5`: `wet + 2 * (1 - mix) * dry`.
   - **Bypassed with Trail ON (`trail == 1`)**: Feeds only `delayOut * feedback` into the delay line (modulator bypassed), runs Tone LPF + 22.05 kHz S/H + 12-bit quantizer + `0.8x` trim, and preserves unity dry for `mix >= 0.5` (`out = dry + wet`).
   - **Bypassed with Trail OFF (`trail == 0`)**: Passes dry signal directly and, on the first bypassed sample, resets delay indices, modulation LFO phases/buffers, clears the stereo SDRAM delay buffer (`0x158880` bytes), sets `fadeGain = 0`, and sets `clearedFlag = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`DLY_RAM`, base `0x20020800`, 2,280 B)**: Parameters and decimation state (`+0x00..0x58`), delay indices and taps (`+0x5C..0x80`), stereo mod LFO (`+0x84..0x98`), LPF `a1/a2` (`+0x9C..0xA0`), `2 x 257`-float modulation buffers (`+0xA4..0x8A8`), LPF `b0..b2` (`+0x8AC..0x8B4`), and stereo LPF `x`/`y` state (`+0x8B8..0x8E4`).
- **SDRAM Buffers (`DLY_SDRAM`, base `0x80420000`, 1,411,200 B = `0x158880`)**:
  - Contiguous stereo buffer `delayBuf[2][176400]` (`4.0 s` per channel).
- **Shared Lookup Tables (`global.c`)**:
  - `d255` (`1 / 255 = 0.0039215686f`)

## Source

Decompiled C99 implementation: [Vintage_Rack.c](../../../Components/Effects/Decompiled/DLY/Vintage_Rack.c)
