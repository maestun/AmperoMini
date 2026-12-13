# Analog Eko

**Analog Eko** (`AnalogEko`) is a warm, true-stereo analog-voiced delay modeled after classic bucket-brigade (BBD) echo units. It features a 20 ms–4000 ms stereo delay line with a 10× slower time-slew rate (producing dramatic vintage pitch bends when turning the Time knob), a custom 256-entry feedback taper curve, a ±1.7 limiter, and two cascaded 2nd-order Butterworth low-pass filters (~1.63 kHz and ~2.40 kHz) where feedback is tapped between the two filters so successive repeats progressively darken while the final wet tap receives additional high-frequency smoothing.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `DLY[3]` | `AnalogEko` | 3648 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000455A5` | `0x00045735` |

## Parameters (Knobs)

| Index | MCU Name | Range / Scaling Formula | DSP Role |
| --- | --- | --- | --- |
| `knob[0]` | **Mix** | `mix = knob[0] / 255.0f` (`[0.0, 1.0]`), smoothed by `0.00022676f`/sample | Constant-headroom dry/wet crossfade (identical law to Pure Eko) |
| `knob[1]` | **Feedback** | `fb = s_fbCurve[knob[1]] / 255.0f` (`[0.0, 1.0]`), smoothed by `0.00022676f`/sample | Nonlinear-taper regeneration gain returning LPF1 output to delay input |
| `knob[2]` | **Time** | Sync=0: `delay = clamp(knob[2] * 44.1f, 882, 176400)` samples (20..4000 ms)<br>Sync=1: subdivision index `0..10` applied to `tapTempo[0] * 44.1f` | Delay length per channel; smoothed at `0.000022676f`/sample (~1 s slew) when Sync=0, instant jump when Sync=1 |
| `knob[3]` | **Sync** | `0` = Free (ms), `1` = Tap Tempo Sync | Switches between millisecond Time mode and musical note-division sync |
| `knob[4]` | **Trail** | `0` = Off (clear on bypass), `1` = On (preserve delay tails) | Controls whether echoes continue decaying when `*moduleSwitch == 0` |

## DSP Signal Flow & Algorithm

```
 (Independent L and R channels, ch = 0, 1)

 dry[ch] ──┬──────────────────────────────────────────────────────────────────────────┐
           │ (active only)                                                            ▼
           └──►(+)──►[Clip ±1.7]──►[× rampGain]──►[SDRAM Delay]──►[LPF1 ~1.63kHz]─┬─►[LPF2 ~2.40kHz]──►[Wet/Dry Mix]──► out[ch]
                ▲                                 (176400 samp)                   │
                │                                                                 │
                └──────────────────────────[× fbCur]◄─────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing & Slow Analog Pitch Slew**:
   - Mix and Feedback smooth at `0.00022676f`/sample (~100 ms ramp).
   - Feedback passes through an embedded 256-entry integer LUT (`s_fbCurve[256]` at `0x00045DA8`) providing finer resolution in the lower half of the knob before normalizing by `1/255`.
   - When `Sync == 0`, delay time smooths 10× slower (`0.00022676f * 0.1f = 2.2676e-5`/sample, ~1.0 s ramp) to emulate the sluggish, musical pitch-slewing of an analog BBD clock. When `Sync == 1`, delay time jumps immediately to the tap-tempo subdivision.
2. **Input Limiter & De-click Ramp**:
   - Feedback sum `dry[ch] + fbOut[ch] * fbCur` (or `fbOut[ch] * fbCur` during bypass trail) is hard-clipped to `[-1.7f, +1.7f]` and multiplied by `rampGain` (`0.0 -> 1.0` at `0.0005f`/sample).
3. **Stereo Fractional Delay Line**:
   - Independent 176,400-sample circular buffers in SDRAM per channel with linear fractional-sample interpolation.
4. **Cascaded Dual Biquad Low-Pass Filters**:
   - **LPF1 (Inside Feedback Loop, ~1.63 kHz 2nd-order Butterworth)**:
     - `b = [0.0173072, 0.03461439, 0.0173072]`
     - `a = [1.0, -1.647552, 0.7167805]` (unity DC gain).
     - Its output is saved to `fbOut[ch]` for feedback, causing each repeat to lose high frequencies cumulatively.
   - **LPF2 (Output Post-Filter, ~2.40 kHz 2nd-order Butterworth)**:
     - `b = [0.03478604, 0.06957208, 0.03478604]`
     - `a = [1.0, -1.407505, 0.5466495]` (unity DC gain).
     - Applies additional analog anti-imaging roll-off to the wet output sent to the mixer without over-darkening the feedback loop.
5. **Wet/Dry Mix & Bypass/Trail**:
   - Active: `mix < 0.5 ? dry + 2*mix*wet : wet + 2*(1-mix)*dry`.
   - Bypass with Trail=1: `mix < 0.5 ? dry + 2*mix*wet : dry + wet`.
   - Bypass with Trail=0: clears read/write indices, `fbOut[2]`, `rampGain`, and the 1.41 MB SDRAM delay buffer once (`cleared = 1`), passing dry stereo L/R through untouched.

## Memory & Constants

- **Sample Rate**: `44.1 kHz`.
- **DTCM State (`0x20020800`, 224 bytes)**: `cleared` (`+0x00`), smoothed params (`+0x04..+0x34`), `readIdx[2]` (`+0x38`), `writeIdx[2]` (`+0x40`), `fbOut[2]` (`+0x48`), `sampleBTmp[2]` (`+0x50`), `lpf1_a[2]` (`+0x58`), `lpf2_a[2]` (`+0x60`), `lpf1_b[3]` (`+0x68`), `lpf1_x[2][3]` (`+0x74`), `lpf1_y[2][3]` (`+0x8C`), `lpf2_b[3]` (`+0xA4`), `lpf2_x[2][3]` (`+0xB0`), `lpf2_y[2][3]` (`+0xC8`).
- **SDRAM Buffer (`0x80420000`, `0x00158880` = 1,411,200 bytes)**: `float delayBuf[2][176400]`.
- **Embedded `.rodata` Tables**:
  - `d255 = 0.00392156886f` (`PLUGIN+0x998`)
  - `s_fbCurve[256]` (`PLUGIN+0x9A8`, 1024 bytes, `int32_t`)
- **Shared `global.c` Tables**: None (uses only `d255`).

## Source

Decompiled C99 source: [Analog_Eko.c](../../../Components/Effects/Decompiled/DLY/Analog_Eko.c)
