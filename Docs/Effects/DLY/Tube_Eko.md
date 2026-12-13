# Tube Eko

**Tube Eko** is a true-stereo vintage tube-driven echo delay (up to 4.0 seconds) modeled after classic warm tube tape/oil-can echo units. It features symmetric hard-clipping protection (`±1.7`) on the delay input, independent L/R circular delay lines with linear fractional interpolation, tap-tempo synchronization across 11 rhythmic subdivisions, and a resonant 4th-order cascaded low-pass tone-shaping network (`2 kHz` + `3 kHz`) on the wet output path to impart a warm, dark tube-echo voice.

Decompiled source: [Tube_Eko.c](../../../Components/Effects/Decompiled/DLY/Tube_Eko.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base (`DLY_RAM`) | SDRAM Base (`DLY_SDRAM`) | `init` Addr | `process` Addr |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| `DLY[5]` | `TubeEko` | 2,816 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000455A5` | `0x000456BD` |

## Parameters (Knobs)

| Index | MCU Name | Raw Range | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :---: | :--- | :--- |
| `knob[0]` | **Mix** | `0..255` | `mix = knob[0] * (1.0f / 255.0f)` (`0.0..1.0`) | Wet level added on top of unity dry (`out = dry + wet * mix`). Ramped per-sample via `(target - cur) * 0.00022676f`; note the active branch directly reads `target_mix` while the trail branch uses `cur_mix`. |
| `knob[1]` | **Feedback** | `0..255` | `fb = knob[1] * (1.0f / 255.0f)` (`0.0..1.0`) | Delay feedback gain (`in = dry + fb_out * cur_feedback`). Ramped via `(target - cur) * 0.00022676f`. |
| `knob[2]` | **Time** | ms (`20..4000`) or `0..10` | If `Sync == 0`: `samples = time * 44.1f`<br>If `Sync == 1`: `samples = tapTempo * 44.1f * mult[time]`<br>Clamped to `[882, 176400]` samples (`20..4000 ms`). | Delay time. Smoothly ramped (`0.00022676f` step) when `Sync == 0`; jumps immediately to target when `Sync == 1`. |
| `knob[3]` | **Sync** | `0..1` | `0.0f` = Free ms, `1.0f` = Tap-tempo sync | Enables beat subdivision lookup from `*tapTempo` (ms per quarter note). |
| `knob[4]` | **Trail** | `0..1` | `0.0f` = Hard clear on bypass, `1.0f` = Trails ON | Selects whether echo tails ring out when `*moduleSwitch == 0`. |

### Tempo Sync Subdivisions (`Sync == 1`)

| `knob[2]` | Multiplier | Musical Note Value |
| :---: | :---: | :--- |
| `0` | `4.0` | Whole note |
| `1` | `2.0` | Half note |
| `2` | `3.0` | Dotted half note |
| `3` | `1.33333325` (`4/3`) | Half-note triplet |
| `4` | `1.0` | Quarter note (also default) |
| `5` | `1.5` | Dotted quarter note |
| `6` | `0.66666669` (`2/3`) | Quarter-note triplet |
| `7` | `0.5` | Eighth note |
| `8` | `0.75` | Dotted eighth note |
| `9` | `0.33333331` (`1/3`) | Eighth-note triplet |
| `10` | `0.25` | Sixteenth note |

## DSP Signal Flow & Algorithm

```
                 ┌───────────────────────────────────────────┐
                 │             (Active only)                 │
dry_L/R ─────────┼──►(+)──►[Clip ±1.7]──►(* cur_fade)──►[Delay L/R (SDRAM)]──┬──►[LPF1 2kHz Q=1.08]──►[LPF2 3kHz Q=1.40]──►(* mix)──┐
  │              │    ▲                                  (20..4000 ms, lin)  │                                                       │
  │              │    └──────────────────(* cur_feedback)────────────────────┘                                                       ▼
  └────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────►(+)──► out_L/R
```

1. **Stereo Architecture**: True dual-channel stereo (`L` = `data[i]`, `R` = `data[i+1]`). Both channels share the same delay time, feedback, and mix parameters, with independent SDRAM circular buffers and independent biquad filter state.
2. **Feedback & Input Hard Clipping**:
   - In active mode, `in = dry + fb_out * cur_feedback`.
   - Before writing to SDRAM (`sub_00045C60`), `in` is symmetrically hard-clipped to `[-1.7f, +1.7f]` to prevent runaway self-oscillation from overflowing the delay line, then scaled by `cur_fade` (an anti-click ramp from `0.0` to `1.0` at `0.0005` per sample, ~45.4 ms).
   - Notice the wet tone-shaping LPFs sit **outside** the feedback loop, so repeats do not darken cumulatively—every repeat passes once through the resonant 4th-order LPF.
3. **Fractional Circular Delay Line**:
   - Length `176,400` samples (`4.0 s`) per channel.
   - Delay index `d_int = (int)delay_samples`, fractional part `frac = delay_samples - d_int`.
   - Reads `s0 = buf[(wr - d_int) mod N]` and `s1 = buf[(wr - d_int - 1) mod N]`, outputting `s1 * frac + s0 * (1.0f - frac)`.
4. **Cascaded 4th-Order Resonant Low-Pass Filter (Wet Output)**:
   - Direct Form I biquads (`y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]`) applied independently to L and R:
     - **Stage 1** (`fc = 2000 Hz`, `Q = 1.08`, unity DC gain): `b0 = b2 = 0.01784055`, `b1 = 0.03568109`, `a1 = -1.698324`, `a2 = 0.7696859`.
     - **Stage 2** (`fc = 3000 Hz`, `Q = 1.40`, unity DC gain): `b0 = b2 = 0.03918172`, `b1 = 0.07836343`, `a1 = -1.585362`, `a2 = 0.7420892`.
   - The slightly underdamped `Q` values (`1.08` and `1.40`) create a warm resonant upper-mid shoulder around 1.8–2.8 kHz followed by a steep 24 dB/oct roll-off reminiscent of tube echo electronics.
5. **Output Mix & Bypass / Trail Behavior**:
   - **Active (`*moduleSwitch != 0`)**: `out = dry + wet * target_mix`, clears `is_cleared = 0`.
   - **Bypassed + Trail ON (`trail == 1.0f`)**: Zero dry signal enters the delay line (`in = fb_out * cur_feedback`), while existing echoes keep recirculating through the delay lines and LPFs and mixing onto dry (`out = dry + wet * cur_mix`).
   - **Bypassed + Trail OFF (`trail == 0.0f`)**: Passes `dry_L/R` straight through; on the first bypassed sample (`is_cleared == 0`), zeroes both SDRAM buffers (`2 × 705,600` bytes), resets indices/feedback taps, sets `cur_fade = 0.0f`, and marks `is_cleared = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`44.1` samples/ms).
- **DTCM (`DLY_RAM = 0x20020800`, 184 bytes used)**:
  - `+0x00`: `is_cleared` (`uint8_t`)
  - `+0x04..+0x34`: parameter/ramp floats (`target_delay`, `cur_delay`, `time`, `sync`, `cur_mix`, `target_mix`, `trail`, `trail_raw`, `cur_fb`, `target_fb`, `target_fade`, `cur_fade`, `last_read_s0`)
  - `+0x38..+0x54`: `read_idx[2]`, `write_idx[2]`, `fb_out[2]`, `last_read_s1[2]`
  - `+0x58..+0xB4`: 8 × 3-float biquad state buffers (`lpf1_x_l`, `lpf1_y_l`, `lpf2_x_l`, `lpf2_y_l`, `lpf1_x_r`, `lpf1_y_r`, `lpf2_x_r`, `lpf2_y_r`)
- **SDRAM (`DLY_SDRAM = 0x80420000`, 1,411,200 bytes = `0x158880`)**:
  - `DLY_SDRAM + 0x00000` (`0x80420000`): Left delay buffer (`176,400` floats = `0xAC440` bytes)
  - `DLY_SDRAM + 0xAC440` (`0x804CC440`): Right delay buffer (`176,400` floats = `0xAC440` bytes)
- **Key Constants**: `d255 = 0.003921569f` (`PLUGIN+0xA6C`), `param_step = 0.00022676f`, `fade_step = 0.0005f`, `clip = ±1.7f`.
- **Shared `global.c` Tables**: None (`{}`).
