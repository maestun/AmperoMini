# Ekoverb

Ekoverb combines a clean mono digital delay (up to 4.0 s with tempo sync) and a lush stereo 4-channel Feedback Delay Network (FDN) reverb in a hybrid series/parallel routing. The delay's input plus feedback signal drives both the delay line and the FDN reverb tank simultaneously, creating dense ambient echo-washed soundscapes with adjustable reverb high-cut damping, decay time, and independent delay/reverb wet mixes.

Decompiled source: [Ekoverb.c](../../../Components/Effects/Decompiled/DLY/Ekoverb.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `DLY[15]` | `Ekoverb` | 11280 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x00045F51` | `0x000461D1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Dly Mix** | `knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676`) | Wet level of the mono delay added to both L and R outputs |
| `knob[1]` | **Feedback** | `knob[1] * d255` (`0.0 .. 1.0`), smoothed | Delay line feedback gain (also feeds the FDN reverb input) |
| `knob[2]` | **Time** | Sync OFF: `knob[2] * 44.1` samples (ms); Sync ON: subdivision index `0..10`; clamped `[882, 176400]` | Delay time (`20 ms .. 4000 ms` @ 44.1 kHz) or tempo-synced note value |
| `knob[3]` | **Rvb Mix** | `knob[3] * d255` (`0.0 .. 1.0`), smoothed | Wet level of the stereo FDN reverb added to L and R outputs |
| `knob[4]` | **Hi Cut** | `hiCut = 1.0f - knob[4] * d255`; `fc = 500 + hiCut * 4500` Hz (`5000 Hz .. 500 Hz`), smoothed | Cutoff frequency of the 4 per-line 2nd-order Butterworth LPFs inside the FDN loop |
| `knob[5]` | **Decay** | `0.5f + pow0_5[knob[5]] * 0.45f` (`0.50 .. 0.95`), smoothed | Overall gain scaling `g = decay * 0.7071` of the 4x4 orthogonal FDN feedback matrix |
| `knob[6]` | **Sync** | `0` = Free (ms), `1` = Tap Tempo Sync (`tapTempo[0]` in ms) | Enables musical note subdivisions and disables delay-time glide smoothing |
| `knob[7]` | **Trail** | `0` = Hard Bypass (clears buffers), `1` = Trails ON | Preserves delay & reverb decay tails when `moduleSwitch == 0` |

## DSP Signal Flow & Algorithm

```text
in_L ──┬─────────────────────────────────────────────────────────────────────► (+) ──► out_L
       │                                                                        ▲  ▲
       ▼                                                                        │  │
      (+) ──► [clip ±1.7] ─► [* fade] ─► [Mono Delay 176400] ─► dly_out ──┬─► [* Dly Mix]
       ▲  │   (active only)              (linear frac interp)      │      │        │
       │  │                                                        │      │        ▼
       │  └──────────────────────────┐       ┌─ [* Feedback] ◄─────┘      │   ┌─► (+) ──► out_R
       └─────────────────────────────│───────┘                            │   │    ▲
                                     ▼                                    │   │    │
                                  [* 0.3] (injected to all 4 FDN lines)   │   │  in_R
                                     │                                    │   │
           ┌─────────────────────────┴──────────────────────────┐         │   │
           ▼                                                    ▼         │   │
     ┌────────────────────────────────────────────────────────────┐       │   │
     │  4x4 Orthogonal FDN Matrix (scaled by decay * 0.7071)      │       │   │
     │  ──► [clip ±1.7] ─► [* fade] ─► 4 Delay Lines              │       │   │
     │      (2048, 2187, 2401, 3125 samples)                      │       │   │
     │  ──► 4x 2nd-Order Butterworth LPF (Hi Cut: 500..5000 Hz)   │       │   │
     └───────┬──────────────────────────┬─────────────────────────┘       │   │
             │ y0 + y2                  │ y1 + y3                         │   │
             ▼                          ▼                                 │   │
        [* Rvb Mix]                [* Rvb Mix]                            │   │
             │                          └─────────────────────────────────┘   │
             └────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Delay Time & Tempo Sync (`ekoverb_calc_delay_samples`, `0x00046F1C`)**
   - When `Sync == 0`, `target = knob[2] * 44.1f` (milliseconds to samples).
   - When `Sync == 1`, `target = tapTempo[0] * 44.1f * mult`, where `mult` maps `knob[2]` across 11 musical subdivisions:
     `0: 4.0 (1/1)`, `1: 2.0 (1/2)`, `2: 3.0 (1/2D)`, `3: 4/3 (1/2T)`, `4: 1.0 (1/4)`, `5: 1.5 (1/4D)`, `6: 2/3 (1/4T)`, `7: 0.5 (1/8)`, `8: 0.75 (1/8D)`, `9: 1/3 (1/8T)`, `10: 0.25 (1/16)`.
   - Clamped to `[882.0f, 176400.0f]` samples (`20 ms .. 4000 ms`).
   - Parameter smoothing computes block-start per-sample increments `delta * 0.00022676f` (`~1 / 4410`, 100 ms time constant). When `Sync == 1`, `delay_samples_cur` snaps immediately to `delay_samples_target` without pitch glide.

2. **Mono Interpolated Delay Line**
   - In active mode, `dly_in = in_L + dly_out * feedback_cur` (Left channel feeds the mono delay; Right channel dry signal passes through unmodified).
   - Before writing to the circular SDRAM buffer (`176400` floats), `dly_in` is hard-clipped to `[-1.7f, +1.7f]` and scaled by the anti-click fade ramp `fade_cur` (linearly ramped `0.0 -> 1.0` at `0.0005f`/sample after `init` or hard-bypass clear).
   - Readback uses two-point linear fractional interpolation between `buf[r]` and `buf[r - 1]`.

3. **4-Channel FDN Stereo Reverb**
   - The **unclipped** delay sum `dly_in` (or `dly_out * feedback_cur` in Trail mode) is attenuated by `0.3f` and injected equally into all 4 FDN channels.
   - Feedback mixing uses a scaled 4x4 orthogonal matrix `M = (decay * 0.7071f) * A`:
     ```text
           [  0   1   1   0 ]
       A = [ -1   0   0  -1 ]
           [  1   0   0  -1 ]
           [  0   1  -1   0 ]
     ```
     Each row has Euclidean norm `1.0` before `decay` (`0.50 .. 0.95`), guaranteeing energy conservation and smooth modal decay.
   - Each FDN channel passes through `ekoverb_rvb_delay_line` (`0x00046E1C`): hard clip `[-1.7f, +1.7f]`, `* fade_cur`, and circular delay buffer (`3200` floats/channel) with mutually prime power-of-prime delay lengths:
     - Ch 0: `2048` (`2^11`, `46.44 ms`)
     - Ch 1: `2187` (`3^7`, `49.59 ms`)
     - Ch 2: `2401` (`7^4`, `54.44 ms`)
     - Ch 3: `3125` (`5^5`, `70.86 ms`)

4. **Per-Line 2nd-Order Butterworth Low-Pass Damping (`0x00046D30`)**
   - All 4 FDN outputs pass through identical 2nd-order Butterworth LPFs (`Q = 0.707`) recomputed whenever `hi_cut_cur != hi_cut_target`:
     - `fc = 500.0f + hi_cut_cur * 4500.0f` (`500 Hz .. 5000 Hz`)
     - `K = (float)tan((double)(fc * PI / 44100.0f))`
     - `a0 = 0.707 * K^2 + K + 0.707`
     - `b0 = b2 = (0.707 * K^2) / a0`, `b1 = 2 * b0`
     - `a1 = (1.414 * (K^2 - 1)) / a0`, `a2 = (0.707 * K^2 - K + 0.707) / a0`
     - `y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]`
   - The filtered outputs `rvb_out[0..3]` feed back into the 4x4 matrix on the next sample.

5. **Stereo Output Summing & Bypass/Trail Behavior**
   - `dly_wet = dly_out * dly_mix_cur` (mono, summed to both L and R).
   - `rvb_L = (rvb_out[0] + rvb_out[2]) * rvb_mix_cur`, `rvb_R = (rvb_out[1] + rvb_out[3]) * rvb_mix_cur` (true stereo decorrelated reverb).
   - `out_L = in_L + dly_wet + rvb_L`, `out_R = in_R + dly_wet + rvb_R`.
   - **Bypass + Trail ON (`moduleSwitch == 0 && trail == 1`)**: Dry input to delay/reverb is muted (`dly_in = dly_out * feedback`), allowing existing delay repeats and FDN reverb tail to decay naturally on top of clean dry stereo audio.
   - **Bypass + Trail OFF (`moduleSwitch == 0 && trail == 0`)**: Passes `(in_L, in_R)` directly and clears both the delay and FDN buffers once (guarded by `delay_cleared` / `reverb_cleared` flags), resetting `fade_cur = 0.0f` for a clickless fade-in upon re-engagement.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1f` samples/ms).
- **DTCM (`DLY_RAM`, base `0x20020800`, 380 bytes used `0x000..0x17B`)**:
  - `+0x00..+0x01`: `delay_cleared`, `reverb_cleared` flags.
  - `+0x04..+0x48`: Current/target parameters and `fade_cur` / `fade_target`.
  - `+0x4C..+0x64`: Main delay length, read/write indices, taps, and `dly_out`.
  - `+0x68..+0x6F`: Butterworth LPF `a[0..1]` coefficients.
  - `+0x70..+0xBF`: 4-channel FDN indices, taps, and `rvb_out[4]`.
  - `+0xC0..+0xFF`: 4x4 FDN matrix (`16` floats).
  - `+0x100..+0x10F`: FDN delay lengths (`2048, 2187, 2401, 3125`).
  - `+0x110..+0x11B`: Butterworth LPF `b[0..2]` coefficients.
  - `+0x11C..+0x17B`: 4x biquad state arrays (`24` floats: `x[0..2], y[0..2]` per channel).
- **SDRAM (`DLY_SDRAM`, base `0x80420000`)**:
  - `0x80420000` (`DLY_SDRAM+0x00000`): Mono delay buffer, `176400` floats (`0xAC440` = 705,600 bytes; note the original firmware's `memclr4` clears `0x158880` bytes starting at `0x80420000`, overlapping the FDN region before re-clearing it).
  - `0x804CC440` (`DLY_SDRAM+0xAC440`): 4-channel FDN reverb buffers, `4 x 3200` floats (`51,200` bytes).
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x00047A38`): Square-root taper for the `Decay` knob.
  - `d255` (`0x00047E38`, `1.0f / 255.0f = 0.0039215689f`).
- **Key Numeric Constants**:
  - Hard clip threshold: `±1.7f` (`0x3FD9999A` / `0xBFD9999A`).
  - Parameter smoother gain: `0.00022676f` (`0x396DC66D`, `~1/4410`).
  - Fade-in ramp step: `0.0005f` (`0x3A03126F`).
  - FDN injection gain: `0.3f` (`0x3E99999A`); FDN matrix normalization: `0.7071f` (`0x3F350481`).
  - LPF Butterworth constants: `Q = 0.707f` (`0x3F34FDF4`), `sqrt(2) = 1.414f` (`0x3FB4FDF4`).
