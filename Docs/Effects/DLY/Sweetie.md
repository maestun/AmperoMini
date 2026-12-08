# Sweetie

**Sweetie** (`Sweetie`) is a lush, warm analog-voiced delay (mono-in, dual-mono-out when active or trailing) modeled on classic boutique analog/BBD delay pedals (such as the Mad Professor Deep Blue Delay). Its signature warmth comes from a **4× oversampled odd-symmetric rational-polynomial soft-clipping waveshaper** placed directly after the delay line and decimated by a 40-tap anti-aliasing FIR (`coeffAntiAliasing4x15k`), surrounded by a 265 Hz feedback high-pass filter, a delay-time-dependent low-pass filter, 3rd-order pre- and post-delay Butterworth LPFs, and complementary phase-inverting input/output voicing biquads.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `DLY[0]` | `Sweetie` | 5172 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x00045685` | `0x000457E9` |

## Parameters (Knobs)

| Index | MCU Name | Range / Scaling Formula | DSP Role |
| --- | --- | --- | --- |
| `knob[0]` | **Mix** | `mix = knob[0] / 255.0f` (`[0.0, 1.0]`), smoothed by `0.00022676f`/sample | Parallel wet level summed onto the dry voiced bus (`inVoiced + mix * delayOut`) |
| `knob[1]` | **Feedback** | `fb = s_fbCurve[knob[1]] * 0.8f` (`0.0 .. 0.5155`, jumping to `0.704` at steps 254–255), smoothed by `0.00022676f`/sample | Custom-tapered feedback gain applied after the 265 Hz feedback HPF |
| `knob[2]` | **Time** | Sync=0: `delay = clamp(knob[2] * 44.1f, 882, 176400)` samples (20..4000 ms)<br>Sync=1: subdivision index `0..10` applied to `tapTempo[0] * 44.1f` | Delay length AND dynamic LPF cutoff; smoothed at `0.00022676f`/sample when Sync=0, instant jump when Sync=1 |
| `knob[3]` | **Sync** | `0` = Free (ms), `1` = Tap Tempo Sync | Switches between millisecond Time mode and tap-tempo musical subdivisions |
| `knob[4]` | **Trail** | `0` = Off (clear on bypass), `1` = On (preserve delay tails) | Controls whether repeats continue decaying when `*moduleSwitch == 0` |

## DSP Signal Flow & Algorithm

```
 dryL ─►[InBq]─┬───────────────────────────────────────────────────────────────────────────────────────►(+)─►[OutBq]─► outL, outR
               │ (active only)                                                                           ▲
               └─►(+)─►[Clip ±1.7]─►[× ramp]─►[PreIIR3 LPF]─►[SDRAM Delay]─►[× 1.5]─►[4× Waveshaper]     │
                   ▲                                         (176400 samp)          + [40-tap FIR]       │
                   │                                                                       │             │
                   │                                                                       ▼         [× mixCur]
                   │                                                               [DynLPF(time)]        ▲
                   │                                                                       │             │
                   │                                                                       ▼             │
                   │                                                                [PostIIR3 LPF]       │
                   │                                                                       │             │
                   │                                                                       ▼             │
                   │                                                                 [PostBq LPF]        │
                   │                                                                       │             │
                   │                                                                       ▼             │
                   └─────────────────[× fbCur]◄──[FbHPF ~265Hz]◄─────────────────────[Clip ±1.7]─────────┘
```

### Stage-by-Stage Breakdown

1. **Complementary Input & Output Voicing Biquads (`inBq`, `outBq`)**:
   - `inBq` filters `dryL`: `b = [-3.554754, -0.2020532, 3.3527]`, `a = [1, -0.3003005, -0.2955931]` (DC gain = `-1.0`).
   - `outBq` filters the summed `inVoiced + mixCur * delayOut`: `b = [-0.1837262, -0.05251121, 0.131215]`, `a = [1, -0.07804453, -0.816933]` (DC gain = `-1.0`).
   - Together, `inBq` and `outBq` restore positive polarity and unity DC gain on the dry path while shaping the analog preamp/mix-bus response.
2. **Feedback High-Pass Filter (`fbHpf`, ~265 Hz)**:
   - 1st-order HPF on `delayOut` before scaling by `fbCur`: `b = [0.981454, -0.981454]`, `a = [1, -0.962908]`. Prevents low-frequency mud and DC buildup during high-feedback repeats.
3. **Pre-Delay Limiting, De-click Ramp & 3rd-Order LPF (`preIir3`)**:
   - Hard-clipped to `[-1.7f, +1.7f]` and scaled by `rampGain` (`0 -> 1` at `0.0005f`/sample).
   - 3rd-order Butterworth LPF (~2.7 kHz): `b = [0.00535023, 0.01605069, 0.01605069, 0.00535023]`, `a = [1, -2.2307899, 1.71432924, -0.44073746]` (unity DC gain).
4. **Mono SDRAM Fractional Delay Line**:
   - 176,400-sample circular buffer (`0x80420000`) with linear fractional-sample interpolation.
5. **4× Oversampled Rational-Polynomial Waveshaper + 40-Tap Anti-Aliasing FIR**:
   - Scales delayed output by `shaperDrive = 1.5f` and linearly interpolates 4 sub-samples between `prevIn` and `curIn` (`delta = (curIn - prevIn) / 3.0f`, evaluating at `prevIn + k * delta` for `k = 0, 1, 2, 3`).
   - Applies the odd-symmetric rational saturator to each sub-sample:
     $$f(u) = \operatorname{sgn}(u) \cdot \frac{2.024|u|^3 - 3.141|u|^2 + 3.104|u|}{|u|^3 - 0.4667|u|^2 - 1.141|u| + 2.549}$$
     (small-signal gain `1.218`, asymptotic limit `±2.024`).
   - Shifts the 4 shaped samples into a 40-sample history buffer and decimates via the shared 40-tap FIR `coeffAntiAliasing4x15k[40]`.
6. **Delay-Time-Dependent Dynamic LPF (`dynLpf`)**:
   - `normT = (delaySamples - 882.0f) / 175518.0f`, `a0 = normT + 1.229361f`, `a1 = -normT - 1.056353f`, `b0 = b1 = 0.0865037143f` (unity DC gain across all delay times).
7. **Post-Delay Reconstruction LPFs & Output Clamp**:
   - **PostIIR3 (3rd-order LPF, ~3.3 kHz)**: `b = [0.00894797, 0.02684392, 0.02684392, 0.00894797]`, `a = [1, -1.75839269, 0.81797874, 0.01199776]`.
   - **PostBq (2nd-order LPF)**: `b = [0.08147873, 0.16295746, 0.08147873]`, `a = [1, -1.4685533, 0.79446828]`.
   - Clamped to `[-1.7f, +1.7f]`.
8. **Bypass & Trail**:
   - Active: dual mono output `outL = outR = outBq(inVoiced + mixCur * delayOut)`.
   - Bypass with Trail=1: keeps `inBq` and `outBq` running on `dryL` for clickless continuity, feeds only `fbCur * fbHpf(delayOut)` into `sweetie_core`, outputs dual mono.
   - Bypass with Trail=0: clears `delayOut`, `readIdx`, `writeIdx`, `rampGain`, and the 705.6 KB SDRAM buffer once (`cleared = 1`), passing true-stereo `dryL, dryR` straight through.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (waveshaper internally oversampled 4× to `176.4 kHz`).
- **DTCM State (`0x20020800`, 452 bytes)**: flags (`+0x00..+0x01`), delay indices & `delayOut` (`+0x04..+0x0C`), smoothed parameters & shaper constants (`+0x10..+0x60`), 8 IIR filter states (`+0x64..+0x123`), and 40-float FIR ring buffer (`+0x124..+0x1C3`).
- **SDRAM Buffer (`0x80420000`, `0x000AC440` = 705,600 bytes)**: `float delayBuf[176400]`.
- **Embedded `.rodata` Tables**:
  - `d255 = 0.00392156886f` (`PLUGIN+0xE68`)
  - `s_fbCurve[256]` (`PLUGIN+0xF24`, 1024 bytes, `float`)
  - Filter coefficient arrays at `0x00046314..0x00046320` and `0x00046724..0x00046764`
- **Shared `global.c` Tables**:
  - `coeffAntiAliasing4x15k[40]` (`0x0004626C`) — 40-tap 4× anti-aliasing decimation FIR.

## Source

Decompiled C99 source: [Sweetie.c](../../../Components/Effects/Decompiled/DLY/Sweetie.c)
