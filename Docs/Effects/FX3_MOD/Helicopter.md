# Helicopter

Mono-to-stereo trapezoidal autopanner / helicopter rotor tremolo. Reads the left input channel and pans it in anti-phase between the left and right outputs using a symmetric clipped-triangle (trapezoidal) LFO, with smoothed modulation depth and free-running (`0.1–10 Hz`) or tap-tempo synced rate.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `FX3_MOD[15]` | `Helicopter` | 3472 B | `0x00040400` | `0x2001E000` | `0x80800000` | `0x000409D5` | `0x00040A25` |
| `FX1[49]` | `Helicopter` | 3472 B | `0x00023800` | `0x20016C00` | `0x80780000` | `0x00023DD5` | `0x00023E25` |
| `FX2_DRV[49]` | `Helicopter` | 3472 B | `0x00029C00` | `0x20019000` | `0x803E0000` | `0x0002A1D5` | `0x0002A225` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Depth | `knob[0] * d255` (`0.0..1.0`, smoothed) | Autopanner / rotor modulation depth (`0` = dual-mono unity, `1` = full anti-phase L/R pan) |
| `knob[1]` | Rate | Unsynced (`Sync != 1`): `2.2676e-06 + pow1_5[knob[1]] * 0.0002244924` cycles/sample (`0.1..10.0 Hz`, smoothed); Synced (`Sync == 1`): subdivision index `0..10` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25` × `tapTempo * 44.1`) | LFO modulation frequency |
| `knob[2]` | Sync | `0` = free-running rate, `1` = tap-tempo sync | Selects free Hz rate vs. tap-tempo beat subdivision |

## DSP Signal Flow & Algorithm

```
         ┌───────────────────────────────────────── * (1 - depth) ──────────┬──> (+) ──> outL
         │                                                                  │
inL ─────┼──> [ * ((1 + trap_lfo) / 2) ] ──> * depth ───────────────────────┘
         │
         └──> [ * ((1 - trap_lfo) / 2) ] ──> * depth ──> (+) <── (1 - depth) * inL ──> outR
```

### Stage-by-Stage Breakdown

1. **Per-Block Parameter Targets & Smoothing**:
   - `depthTarget = knob[0] / 255.0f` and `rateTarget` (either `0.1..10.0 Hz` via `pow1_5[knob[1]]` or `1.0f / (tapTempo_ms * 44.1f * mult)`) are computed at block entry.
   - Per-sample smoothing increments `depthStep = (depthTarget - s_depth) * 0.00022676f` and `rateStep = (rateTarget - s_rate) * 0.00022676f` (`1 / 4410`, ~100 ms time constant) are applied inside the active sample loop.
2. **Trapezoidal LFO Generator**:
   - Evaluates a normalized triangle wave `tri = (2 / pi) * asinf(sinf(2 * pi * s_rate * s_lfo_counter))` in `[-1, +1]`.
   - Hard-clips `tri` to `[-0.5, +0.5]` and multiplies by `2.0f` to form a symmetric trapezoidal waveform `trap` in `[-1.0, +1.0]` (25% linear rise, 25% flat top at `+1`, 25% linear fall, 25% flat bottom at `-1`), giving the characteristic chopper/rotor envelope.
   - `s_lfo_counter` increments by `1` per stereo frame and wraps to `0` when `(float)s_lfo_counter >= 1.0f / s_rate`.
3. **Anti-Phase Stereo Panning & Bypass**:
   - **Active (`*moduleSwitch != 0`)**: Reads `inL = data[2*i]` (mono input; `data[2*i+1]` is ignored) and computes:
     - `outL = (1.0f - depth) * inL + depth * ((1.0f + trap) * 0.5f) * inL`
     - `outR = (1.0f - depth) * inL + depth * ((1.0f - trap) * 0.5f) * inL`
   - **Bypassed (`*moduleSwitch == 0`)**: Leaves input stereo samples untouched in-place and halts smoothing/LFO updates.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`FX3_MOD_RAM`, base `0x2001E000`, 36 B)**:
  - `+0x00`: `int32_t s_lfo_counter`
  - `+0x04..+0x20`: `s_rate_target`, `s_rate`, `s_depth_target`, `s_depth`, `s_rate_knob_target`, `s_rate_knob`, `s_sync_knob_target`, `s_sync_knob`
- **SDRAM Buffers**: None used.
- **Key Constants**:
  - `0.00022676f` (`1 / 4410`, parameter smoother step)
  - `2.2676e-06f` (`0.1 Hz / 44100 Hz`), `0.0002244924f` (`9.9 Hz / 44100 Hz`)
  - `6.283185f` (`2 * pi`), `0.6366197f` (`2 / pi`)
- **Shared Lookup Tables (`global.c`)**:
  - `pow1_5[256]` (`0x00040D1C`)
  - `d255` (`1 / 255 = 0.003921569f`)

## Source

Decompiled C99 implementation: [Helicopter.c](../../../Components/Effects/Decompiled/FX3_MOD/Helicopter.c)
