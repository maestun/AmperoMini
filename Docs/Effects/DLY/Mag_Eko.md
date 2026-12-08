# Mag Eko

**Mag Eko** (`MagEko`) is a true-stereo magnetic tape echo emulation. Before entering the main 20 ms–4000 ms stereo delay line, each channel passes through a **0.6 Hz rectified-sine tape wow/flutter chorus modulator** (sweeping an 8.0–14.0 ms modulated tap mixed 50/50 with the input). Inside the delay feedback loop, each repeat is band-limited by a **1.63 kHz 2nd-order Butterworth low-pass filter** and a **100 Hz 1st-order high-pass filter**, reproducing the warm, focused midrange decay and tape-transport warble of vintage magnetic tape delays.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `DLY[4]` | `MagEko` | 4680 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000458F9` | `0x00045AAD` |

## Parameters (Knobs)

| Index | MCU Name | Range / Scaling Formula | DSP Role |
| --- | --- | --- | --- |
| `knob[0]` | **Mix** | `mix = knob[0] / 255.0f` (`[0.0, 1.0]`); snapped per block (see note below) | Parallel wet delay level added onto full-scale dry (`dry + mix * fbOut`) |
| `knob[1]` | **Feedback** | `fb = knob[1] / 255.0f` (`[0.0, 1.0]`); snapped per block (see note below) | Scales the LPF output inside `mag_eko_delay_process` before the HPF (controls both regeneration AND wet echo level) |
| `knob[2]` | **Time** | Sync=0: `delay = clamp(knob[2] * 44.1f, 882, 176400)` samples (20..4000 ms)<br>Sync=1: subdivision index `0..10` applied to `tapTempo[0] * 44.1f` | Stereo delay length; smoothed at `0.00022676f`/sample when Sync=0, instant jump when Sync=1 |
| `knob[3]` | **Sync** | `0` = Free (ms), `1` = Tap Tempo Sync | Switches between millisecond Time mode and tap-tempo musical subdivisions |
| `knob[4]` | **Trail** | `0` = Off (clear on bypass), `1` = On (preserve delay tails) | Controls whether echoes continue decaying when `*moduleSwitch == 0` |

> **Firmware Quirk Note**: In `Mag_Eko_process` (`0x00045B1C..0x00045B20`), `s_mixCur` and `s_fbCur` are overwritten with `s_mixTarget` and `s_fbTarget` immediately before computing `mixStep` and `fbStep`, so Mix and Feedback update once per audio block without per-sample ramping (whereas `s_delayCur` ramps normally at `0.00022676f`/sample when `Sync == 0`).

## DSP Signal Flow & Algorithm

```
 (Independent L and R channels, ch = 0, 1)

 dry[ch] ──┬──────────────────────────────────────────────────────────────────────────────────────────►(+)──► out[ch]
           │ (active only)                                                                              ▲
           └─►[Tape Mod / Chorus]─►(+)─►[× ramp]─►[SDRAM Delay]─►[LPF ~1.63kHz]─►[× fbCur]─►[HPF ~100Hz]┤
              (0.6Hz |sin|, 8..14ms  ▲            (176400 samp)                                         │
               50/50 dry+mod)        │                                                                  │
                                     └──────────────────────────(fbOut[ch])─────────────────────────────┤
                                                                                                        ▼
                                                                                                   [× mixCur]
```

### Stage-by-Stage Breakdown

1. **Pre-Delay Stereo Tape Modulator / Chorus (`mag_eko_mod_process`)**:
   - Runs only while active (`*moduleSwitch != 0`); bypassed during Trail mode so decaying repeats are not re-injected.
   - Uses a per-channel 618-sample circular buffer in SDRAM (`0x80420000` / `0x804209A8`) driven by a rectified-sine LFO:
     - `modDelay = |sin(phase * (pi / 73500.0))| * 265.0f` (double-precision phase multiply `4.27427572e-05` -> `sinf`).
     - `phase` increments by `1.0f` per sample and wraps `>= 73500.0f` back to `1.0f` (one half-sine arch every 73,500 samples = `1.6667 s`, i.e., `0.6 Hz` modulation rate).
   - Reads at `wIdx - 352 - modDelay` (8.0 ms to 14.0 ms total delay) with linear fractional interpolation and blends 50/50 with the unmodulated input: `modOut = 0.5f * (x + interpDelay)`.
2. **Main Stereo Fractional Delay Line (`mag_eko_delay_process`)**:
   - Sums `modOut[ch] + fbOut[ch]` (or `fbOut[ch]` alone in bypass Trail mode), scales by `rampGain` (`0 -> 1` at `0.0005f`/sample), and writes into a 176,400-sample per-channel SDRAM circular buffer (`0x80421350` / `0x804CD790`).
   - Unlike the other 4 DLY plugins in this batch, Mag Eko has no hard input clipper on the delay write.
3. **Band-Limited Tape Feedback Path (LPF -> Feedback Gain -> HPF)**:
   - **2nd-Order Butterworth LPF (~1.63 kHz)**: `b = [0.0173072, 0.03461439, 0.0173072]`, `a = [1, -1.647552, 0.7167805]` (same cutoff and voicing as Analog Eko's LPF1).
   - **Feedback Scaling**: multiplies the LPF output by `fbCur` *before* the HPF and wet mix tap. Consequently, `fbCur` acts as both regeneration and tape-head return gain (at `Feedback = 0`, wet output is silent).
   - **1st-Order HPF (~100 Hz)**: `b = [0.9929265, -0.9929265]`, `a = [1, -0.985853]`. Trims low-end rumble on each pass through the tape loop.
4. **Parallel Stereo Mix & Bypass/Trail**:
   - Active and Bypass with Trail=1: `out[ch] = dry[ch] + mixCur * fbOut[ch]`.
   - Bypass with Trail=0: clears both modulation buffers, both 4.0 s delay buffers, all phase/pointer/feedback states, and `rampGain = 0.0f` once (`cleared = 1`), passing dry stereo L/R straight through.

## Memory & Constants

- **Sample Rate**: `44.1 kHz`.
- **DTCM State (`0x20020800`, 232 bytes)**: `cleared` (`+0x00`), parameters & ramp (`+0x04..+0x40`), `modPhase[2]` (`+0x44`), mod & delay indices (`+0x4C..+0x6B`), `fbOut[2]` (`+0x6C`), HPF/LPF coefficients and stereo states (`+0x74..+0xE7`).
- **SDRAM Buffers (`0x80420000`, `1,416,144` bytes total)**:
  - `0x80420000`: `float modBuf[0][618]` (`2,472` bytes)
  - `0x804209A8`: `float modBuf[1][618]` (`2,472` bytes)
  - `0x80421350`: `float delayBuf[0][176400]` (`705,600` bytes)
  - `0x804CD790`: `float delayBuf[1][176400]` (`705,600` bytes)
- **Key Constants**:
  - `d255 = 0.00392156886f` (`PLUGIN+0x1160`)
  - LFO phase multiplier: `4.2742757191697865e-05` (`0x3F0668D5F45B5A92`, `pi / 73500.0`)
  - LFO sweep depth: `265.0f` samples (~6.0 ms), base offset `352` samples (~8.0 ms), wrap `73500.0f`
- **Shared `global.c` Tables**: None (uses only `d255`).

## Source

Decompiled C99 source: [Mag_Eko.c](../../../Components/Effects/Decompiled/DLY/Mag_Eko.c)
