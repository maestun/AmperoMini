# Pure Eko

**Pure Eko** (`PureEko`) is a transparent, true-stereo digital delay with up to 4.0 seconds of delay time, linear fractional-sample interpolation, tap-tempo subdivision sync, a ±2.0 input limiter inside the delay feedback loop, a constant-headroom wet/dry mixer, and click-free bypass/trail management. It applies no tonal filtering or modulation to the repeats, producing pristine digital echoes.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `DLY[2]` | `PureEko` | 2176 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000455A5` | `0x00045685` |

## Parameters (Knobs)

| Index | MCU Name | Range / Scaling Formula | DSP Role |
| --- | --- | --- | --- |
| `knob[0]` | **Mix** | `mix = knob[0] / 255.0f` (`[0.0, 1.0]`), smoothed by `0.00022676f`/sample | Constant-headroom dry/wet crossfade (0..0.5 boosts wet to unity; 0.5..1.0 attenuates dry to 0) |
| `knob[1]` | **Feedback** | `fb = knob[1] / 255.0f` (`[0.0, 1.0]`), smoothed by `0.00022676f`/sample | Regeneration gain returning each channel's delay output to its delay input |
| `knob[2]` | **Time** | Sync=0: `delay = clamp(knob[2] * 44.1f, 882, 176400)` samples (20..4000 ms)<br>Sync=1: subdivision index `0..10` applied to `tapTempo[0] * 44.1f` | Delay length per channel; smoothed by `0.00022676f`/sample when Sync=0, instant jump when Sync=1 |
| `knob[3]` | **Sync** | `0` = Free (ms), `1` = Tap Tempo Sync | Switches between millisecond Time mode and musical note-division sync |
| `knob[4]` | **Trail** | `0` = Off (clear on bypass), `1` = On (preserve delay tails) | Controls whether repeats decay naturally when `*moduleSwitch == 0` |

### Tap Tempo Subdivisions (`Sync == 1`)

| `knob[2]` | Division | Multiplier | `knob[2]` | Division | Multiplier |
| --- | --- | --- | --- | --- | --- |
| `0` | 1/1 (Whole) | `4.0` | `6` | 1/4T (Quarter triplet) | `2/3` (`0.666666687`) |
| `1` | 1/2 (Half) | `2.0` | `7` | 1/8 (Eighth) | `0.5` |
| `2` | 1/2. (Dotted half) | `3.0` | `8` | 1/8. (Dotted eighth) | `0.75` |
| `3` | 1/2T (Half triplet) | `4/3` (`1.33333325`) | `9` | 1/8T (Eighth triplet) | `1/3` (`0.333333313`) |
| `4` | 1/4 (Quarter, default) | `1.0` | `10` | 1/16 (Sixteenth) | `0.25` |
| `5` | 1/4. (Dotted quarter) | `1.5` | | | |

## DSP Signal Flow & Algorithm

```
 (Independent L and R channels, ch = 0, 1)

 dry[ch] ──┬──────────────────────────────────────────────────────┐
           │ (active only)                                        ▼
           └──►(+)──►[Clip ±2.0]──►[× rampGain]──►[SDRAM Delay]──►[Wet/Dry Mix]──► out[ch]
                ▲                                 (176400 samp,
                │                                  lin. interp)
                │                                       │
                └──────────────[× fbCur]◄───────────────┘
```

### Stage-by-Stage Breakdown

1. **Parameter Smoothing**:
   - At the beginning of each block (`Pure_Eko_process`), per-sample linear step increments are computed for Mix, Feedback, and Delay time: `step = (target - cur) * 0.00022676f` (`≈ 1 / 4410`, i.e., ~100 ms ramp at 44.1 kHz).
   - When `Sync == 1`, `delayCur` jumps immediately to `delayTarget` on every sample (avoiding pitch-glide artifacts during tap-tempo changes); when `Sync == 0`, `delayCur` ramps smoothly, producing classic pitch-shift Doppler effects when turning the Time knob.
2. **Feedback Summation & Input Limiting**:
   - Active: `in[ch] = dry[ch] + delayOut[ch] * fbCur`.
   - Bypass with Trail=1: `in[ch] = delayOut[ch] * fbCur` (input muted, repeats continue circulating).
   - Hard-clipped to `[-2.0f, +2.0f]` to keep runaway feedback bounded (`fbCur = 1.0f` self-oscillation).
3. **De-click Input Ramp (`rampGain`)**:
   - The delay input is multiplied by `rampGain`, which ramps linearly from `0.0f` to `1.0f` at `0.0005f` per sample (2000 samples ≈ 45.4 ms) after initialization or a bypass buffer clear.
4. **Fractional Circular Delay Line (`pure_eko_delay_line`)**:
   - Each channel uses an independent 176,400-sample circular buffer in SDRAM.
   - Delay length `D` is split into integer `dInt = (int)D` and fractional `frac = D - dInt`.
   - Reads `buf[wIdx - dInt]` and `buf[wIdx - dInt - 1]` (wrapped modulo `176400`) and computes linear interpolation: `sampleA * (1 - frac) + sampleB * frac`.
5. **Stereo Wet/Dry Mixing**:
   - Active (`*moduleSwitch != 0`):
     - `mix < 0.5`: `out = dry + 2 * mix * wet` (dry stays at 0 dB while wet rises to 0 dB at 50%).
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * dry` (wet stays at 0 dB while dry fades to $-\infty$ at 100%).
   - Bypass with Trail=1:
     - `mix < 0.5`: `out = dry + 2 * mix * wet`.
     - `mix >= 0.5`: `out = dry + wet` (full dry signal is always restored on bypass).
   - Bypass with Trail=0:
     - On the first bypassed sample (`cleared == 0`), zeroes all delay indices, feedback registers, `rampGain`, and the entire 1.41 MB SDRAM buffer, then passes dry stereo audio straight through untouched.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`44.1` samples/ms).
- **DTCM State (`0x20020800`, 100 bytes)**: `cleared` (`+0x00`), smoothed parameters (`+0x04..+0x38`), `writeIdx[2]` (`+0x3C`), `readIdx[2]` (`+0x44`), `sampleA[2]` (`+0x4C`), `sampleB[2]` (`+0x54`), `delayOut[2]` (`+0x5C`).
- **SDRAM Buffer (`0x80420000`, `0x00158880` = 1,411,200 bytes)**: `float delayBuf[2][176400]` (2 × 4.0 s stereo).
- **Key Constants**:
  - `d255 = 1.0f / 255.0f = 0.00392156886f` (`PLUGIN+0x7E0`)
  - Parameter smoothing factor: `0.00022676f` (`0x396DC66D`)
  - De-click ramp increment: `0.0005f` (`0x3A03126F`)
  - Delay bounds: `882.0f` .. `176400.0f` samples (`20 ms` .. `4000 ms`)
  - Delay input hard-clip bounds: `±2.0f`
- **Shared `global.c` Tables**: None (uses only `d255`).

## Source

Decompiled C99 source: [Pure_Eko.c](../../../Components/Effects/Decompiled/DLY/Pure_Eko.c)
