# Classic PS

**Classic PS** is a Whammy-style monophonic pitch shifter (`-24` to `+24` semitones across 6 selectable intervals) built around a pitch-adaptive anti-aliasing filter, a zero-crossing + AMDF fundamental period tracker with transient/octave guards, and a time-domain raised-cosine splice crossfader.

Decompiled source: [Classic_PS.c](../../../Components/Effects/Decompiled/FX3_MOD/Classic_PS.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[29]` *(primary)* | `ClassicPS` | 10432 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` (`FX3_MOD_SDRAM`) | `0x000411B1` | `0x000414C5` |
| `FX1[20]` | `ClassicPS` | 10432 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000245B1` | `0x000248C5` |
| `FX2_DRV[36]` | `ClassicPS` | 10432 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002A9B1` | `0x0002ACC5` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Range** | Integer index `0..5` selecting `(semi_min, semi_max)`: `0:(0,-24)`, `1:(0,-12)`, `2:(0,+12)`, `3:(0,+24)`, `4:(-12,+12)`, `5:(-24,+24)` | Sets semitone sweep endpoints for **Position** |
| `knob[1]` | **Position** | `pos = knob[1] / 255.0f` (`0.0 .. 1.0`), sample-slewed by `±0.01f`; `ratio = 2^((semi_min + pos*(semi_max - semi_min)) / 12)` | Sweeps pitch ratio (`0.25x .. 4.0x`, `-2` to `+2` octaves) |
| `knob[2]` | **Mix** | `mix = knob[2] / 255.0f` (`0.0 .. 1.0`), block-slewed by `±0.001f * frameSize` | Quadratic wet/dry crossfade |
| `knob[3]` | **Level** | `level = knob[3] / 255.0f` (`0.0 .. 1.0`), block-slewed by `±0.001f * frameSize` | Post-mix master output level |

## DSP Signal Flow & Algorithm

```text
                ┌────────────────────────────── Dry ──────────────────────────────┐
                │                                                                 ▼
data[i] (L) ────┼─► 20 Hz HPF ─► Adaptive AA LPF ─► 4000-Sample Delay Line ─► Quadratic ─► × Level ─┬─► data[i] (L)
                                 (fc<=22000/ratio)  + Linear Interp + Splice     Mix                 └─► data[i+1] (R)
                                                           ▲
                                                           │ period (samples)
                                        Zero-Crossing + AMDF Pitch Detector
                                        (64-sample rate, 3-pt median, onset holdoff)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning & Adaptive Anti-Aliasing**
   - **20 Hz HPF (`s_hpf`)**: Fixed 2nd-order Butterworth HPF (`w0 = 0.002849517 rad`, `Q = 0.707`) strips DC and sub-audio thumps before zero-crossing tracking.
   - **Pitch-Adaptive Anti-Aliasing LPF (`s_lpf`)**: Recomputed lazily whenever `ratio` changes, setting `fc = min(22000.0f, (44100.0f / 2.001f) / ratio)` so pitch-up shifts do not fold high-frequency harmonics above Nyquist.

2. **Zero-Crossing & AMDF Pitch Period Tracker (`classic_ps_pitch_detect`)**
   - Writes filtered audio into the 4000-sample SDRAM buffer (`s_delay_buf`), initially primed with `s_write_idx = 3744`.
   - Detects strict 7-point local extrema (`[center - 4 .. center + 2]` where `center = s_write_idx - 220`) exceeding `5%` (post-onset) or `30%` (steady-state) of local peak magnitude to arm anchor zero-crossings (`s_zc_pos[50]`), interpolated sub-sample via `s_m1 / (s_m1 - s_0)`.
   - Every `64` samples, evaluates Average Magnitude Difference Function (AMDF) over candidate zero-crossings (strided by `4` samples across `win = 110` steps, range `>= 30` samples), applying `0.8x` hysteresis within `±2%` of the current period and rejecting `2x/3x/4x` octave jumps outside of `100 ms` (`4410`-sample) transient holdoff.
   - A 3-point stability smoother (`s_zc_recent[3]`) averages consecutive estimates within `±3%`.

3. **Pitch-Synchronous Splice & Raised-Cosine Crossfade**
   - Advances fractional read pointer `s_read_pos += ratio` (with `+0.0001f` drift correction at `ratio == 1.0f` when lag exceeds `100` samples).
   - **Pitch-Up (`ratio > 1.0f`)**: When `s_write_idx - s_read_pos < 220`, jumps `s_read_pos` backward by `s_est_period` (or `100.0f` if uninitialized) and crossfades from `s_read_pos2` over `0.5 * xfade_len` (`xfade_len = min(256 * ratio, available)`).
   - **Pitch-Down (`ratio <= 1.0f`)**: When `s_write_idx - (int)s_read_pos > s_est_period + 20.0f` and no crossfade is active, jumps `s_read_pos` forward by integer multiples of `s_est_period` with raised-cosine crossfade `w1 = 0.5f * (1.0f - cosf(2*pi * cnt / xfade_len))`.

4. **Envelope Follower, Buffer Shift & Mix**
   - Tracks output envelope (`s_env_ring[100]`, attack `0.9931418f`, release `0.002488077f`) to detect note onsets (`ratio >= 3.2f`, `env > 0.01f`) and transients (`ratio >= 1.6f`, `env >= 0.001f`, triggering `4410`-sample holdoff).
   - Shifts `s_delay_buf` left by `s_shift_chunk = 256` samples whenever `s_write_idx >= 4000`, rebasing all zero-crossing and read/write cursors.
   - Applies the quadratic Mix law (`0..0.5` and `0.5..1.0` around midpoint `0.5f`) followed by `s_level_cur` scaling, writing dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, 964 bytes)**:
  - `+0x000..+0x09C`: Parameter slews, read/write pointers, splice crossfade state, AMDF/onset/transient state.
  - `+0x0A0..+0x0CC`: `s_range_min[6]` and `s_range_max[6]` interval tables.
  - `+0x0D0..+0x15C`: Adaptive anti-aliasing LPF and fixed `20 Hz` HPF normalized biquads.
  - `+0x160..+0x3C3`: `s_zc_pos[50]`, `s_zc_recent[3]`, and `s_env_ring[100]`.
- **SDRAM (`FX3_MOD_SDRAM`, base `0x80800000`, 16000 bytes)**: `s_delay_buf[4000]` float delay line.
- **Shared `global.c` Tables**: None used.
