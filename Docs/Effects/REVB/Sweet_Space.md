# Sweet Space

Sweet Space is a warm, expansive 6-knob modulated stereo ambient reverb built around a variable-delay modulated pre-delay feedforward chorus feeding a 4-channel orthogonal Feedback Delay Network (FDN). User-tunable `Lo End` and `Hi End` controls dynamically recompute a 2-band shelving biquad inside every FDN feedback path (`-5.5 .. +0.5 dB` below `400.0 Hz`, `-9.0 .. -3.0 dB` above `1500.0 Hz`), while a `3 kHz` 2nd-order Butterworth-Q low-pass filter on the stereo output delivers a smooth, rounded ambient tail.

Decompiled source: [Sweet_Space.c](../../../Components/Effects/Decompiled/REVB/Sweet_Space.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[8]` | `SweetSpace` | 14016 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004A775` | `0x0004A8A1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | 50/50 constant-boost wet/dry crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Pre Delay** | `knob[1] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | Sets base pre-delay (`0.0 .. 100.0 ms`, added to `50.0 +/- 2.5 ms` modulated delay for `50.0 .. 150.0 ms` total) |
| `knob[2]` | **Decay** | `0.5f + pow0_5[knob[2]] * 0.45f` (`0.50 .. 0.95`) | Scales the 4x4 orthogonal FDN feedback matrix (`g = decay * 0.7071f`), controlling reverb tail length |
| `knob[3]` | **Lo End** | `s_lo_end = 1.0f - knob[3] * d255` (`1.0 .. 0.0`) | Controls in-loop low-shelf gain at `400.0 Hz`: `0.5 - 6.0 * s_lo_end` dB (`-5.5 dB` @ `knob=0` to `+0.5 dB` @ `knob=255`) |
| `knob[4]` | **Hi End** | `s_hi_end = 1.0f - knob[4] * d255` (`1.0 .. 0.0`) | Controls in-loop high-shelf gain at `1500.0 Hz`: `-3.0 - 6.0 * s_hi_end` dB (`-9.0 dB` @ `knob=0` to `-3.0 dB` @ `knob=255`) |
| `knob[5]` | **Trail** | `(float)knob[5]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail on top of unity dry audio when `moduleSwitch == 0`; clears buffers once when OFF |

Fixed internal voicing parameters set in `Sweet_Space_process`:
- **Modulation Rate**: `1.0f` Hz sine LFO
- **Modulation Depth**: `0.5f` (`+/- 5%` of `2205` samples = `+/- 110.25` samples = `+/- 2.5 ms`)

## DSP Signal Flow & Algorithm

```text
in_L ──┬──────────────────────────────────────────────────────────────────────────► [Mix Crossfade] ──► out_L
       │                                                                                 ▲
       ▼                                                                                 │
   0.5*(L+R) ─┬────────────────────────────► (+) ──► [* 0.5] ──► [* 0.3]                 │
       ▲      │                               ▲                      │                   │
       │      └─► [Mod Pre-Delay:50..150±2.5] ┘                      │                   │
in_R ──┼──────────────────▲──────────────────────────────────────────│───────────────────┼──► [Mix] ──► out_R
       │           [1 Hz Sine LFO]                                   ▼                   │      ▲
       │                                      ┌──────────────────────────────────────┐   │      │
       │                                      │ 4x4 Orthogonal FDN Matrix            │   │      │
       │                                      │   (g = decay * 0.7071, 0.50..0.95)   │   │      │
       │                                      │ ─► [clip ±1.7] ─► 4 Delay Lines      │   │      │
       │                                      │    (2048, 2187, 2401, 3125 samples)  │   │      │
       │                                      │ ─► 4x Tunable 2-Band Shelving Biquad │   │      │
       │                                      │    (Lo @ 400Hz, Hi @ 1500Hz)         │   │      │
       │                                      └──────────┬──────────────────┬────────┘   │      │
       │                                                 │ (f0 + f2)*0.8    │ (f1 + f3)  │      │
       │                                                 ▼                  ▼            │      │
       │                                       [3 kHz RBJ LPF L]  [3 kHz RBJ LPF R]      │      │
       │                                                 │                  │            │      │
       │                                                 └──────────────────┼────────────┘      │
       │                                                                    └───────────────────┘
       └────────────────────────────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Mono Sum & Modulated Pre-Delay Chorus**
   - Stereo input is summed to mono: `mono_in = 0.5f * (in_L + in_R)`.
   - A 1.0 Hz sine LFO advances over a 2048-point SDRAM sine table (`s_sine_table`) with linear interpolation:
     `phase += (1.0f * 2048.0f) / 44100.0f` (wrapped modulo `2048.0f`).
   - Smoothed pre-delay (`s_pre_delay_cur`) adds `0 .. 4410.0f` samples (`0 .. 100.0 ms`) to the modulated delay `(1.0f - 0.05f * lfo_val) * 2205.0f` (`50.0 ms +/- 2.5 ms`), yielding `2094.75 .. 6725.25` samples (`47.5 .. 152.5 ms`) inside a 9000-sample circular SDRAM buffer with linear fractional interpolation.
   - The pre-delayed signal is averaged 50/50 with the undelayed mono input (`fdn_in = 0.5f * (mono_in + pre_out)`).

2. **4-Channel Orthogonal FDN Tank**
   - `fdn_in` is scaled by `0.3f` and injected equally into all 4 FDN channels.
   - Feedback mixing uses the scaled 4x4 orthogonal matrix `M = (decay * 0.7071f) * A`:
     ```text
           [  0   1   1   0 ]
       A = [ -1   0   0  -1 ]
           [  1   0   0  -1 ]
           [  0   1  -1   0 ]
     ```
     The matrix is recomputed whenever `s_decay_cur != s_decay_target`.
   - Each channel calls `sweet_space_fdn_delay_line` (`0x0004B280`): hard-clips input to `[-1.7f, +1.7f]` and reads from a 3200-float circular SDRAM buffer using mutually prime power-of-prime delay lengths:
     - Ch 0: `2048` (`2^11`, `46.44 ms`)
     - Ch 1: `2187` (`3^7`, `49.59 ms`)
     - Ch 2: `2401` (`7^4`, `54.44 ms`)
     - Ch 3: `3125` (`5^5`, `70.86 ms`)

3. **In-Loop Tunable 2-Band Shelving Filter (`Lo End` & `Hi End`)**
   - Whenever `s_lo_end_cur != s_lo_end_target` or `s_hi_end_cur != s_hi_end_target`, `sweet_space_update_shelf` (`0x0004B140`) recomputes the shared 2nd-order shelving biquad applied to all 4 FDN feedback paths:
     - High shelf gain: `hi_db = -3.0f - 6.0f * s_hi_end_cur` (`-9.0 .. -3.0 dB`), `gH = 10^(hi_db / 20)`, `wH = sin(0.2137138f)` (`fH = 1500.0 Hz`).
     - Low shelf gain: `lo_db = 0.5f - 6.0f * s_lo_end_cur` (`-5.5 .. +0.5 dB`), `gL = 10^(lo_db / 20)`, `wL = sin(0.05699034f)` (`fL = 400.0 Hz`).
     - Constructed from cascaded 1st-order high- and low-shelf factors (`A = 2/(g+1)`, `B = 2/(1/g+1)`, `a0 = (wH + A_H)(1 + wL*A_L)`):
       - `b0 = (wH + B_H)(wL*B_L - 1) / a0`
       - `b1 = ((wH + B_H)(1 + wL*B_L) + (wH - B_H)(wL*B_L - 1)) / a0`
       - `b2 = (wH - B_H)(1 + wL*B_L) / a0`
       - `a1 = ((wH + A_H)(wL*A_L - 1) + (wH - A_H)(1 + wL*A_L)) / a0`
       - `a2 = (wH - A_H)(wL*A_L - 1) / a0`
   - Note that both `knob[3]` (`Lo End`) and `knob[4]` (`Hi End`) are stored inverted (`1.0 - knob * d255`), so turning either knob clockwise increases the corresponding shelf gain (less attenuation / brighter or warmer tail).

4. **Stereo Tap Summing & 3 kHz Output LPF**
   - Left wet tap: `wet_L_in = (f0 + f2) * 0.8f`.
   - Right wet tap: `wet_R_in = f1 + f3`.
   - Both channels pass through a fixed 2nd-order RBJ low-pass filter (`w0 = 2*pi*3000/44100 = 0.4274276f`, `alpha = sin(w0) / 1.414f`, `Q = 0.707`):
     `b0 = b2 = (1 - cos(w0)) / 2`, `b1 = 1 - cos(w0)`, `a0 = 1 + alpha`, `a1 = -2*cos(w0)`, `a2 = 1 - alpha`.

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_pre_delay_cur` and `s_mix_cur` are smoothed per sample by `(target - cur) * 0.00022676f` (100 ms time constant).
   - **Active (`moduleSwitch != 0`)**:
     - `mix < 0.5`: `out = in + 2 * mix * wet`
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * in`
   - **Bypass + Trail ON (`moduleSwitch == 0 && trail == 1`)**: Pre-delay is skipped and `0.0f` is injected into the FDN so the existing reverb tail decays naturally. Output always preserves unity dry signal (`in + min(2 * mix, 1.0) * wet`).
   - **Bypass + Trail OFF (`moduleSwitch == 0 && trail == 0`)**: True dry pass-through; calls `sweet_space_reset_buffers()` once (guarded by `s_cleared`) to zero all delay lines and filter histories.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1f` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 420 bytes `0x000..0x1A3`)**:
  - `+0x00`: `s_cleared` flag.
  - `+0x04..+0x3B`: Parameters (`s_pre_delay_target/cur`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_lo_end_target/cur`, `s_hi_end_target/cur`, `s_trail_target/cur`).
  - `+0x3C..+0x47`: `s_lfo_phase`, `s_pre_write_idx`, `s_pre_read_idx`.
  - `+0x48..+0x4F`: `s_shelf_a[2]`.
  - `+0x50..+0x9F`: 4-channel FDN indices, taps, and `s_fdn_out[4]`.
  - `+0xA0..+0xDF`: `s_fdn_mat[4][4]` (16 floats).
  - `+0xE0..+0xEF`: `s_fdn_delay_len[4]` (`2048, 2187, 2401, 3125`).
  - `+0xF0..+0xFB`: `s_shelf_b[3]`.
  - `+0xFC..+0x15B`: 4x shelving filter states (`x[3], y[3]` per channel).
  - `+0x15C..+0x173`: Output 3 kHz LPF coefficients (`b[3], a[3]`).
  - `+0x174..+0x1A3`: Stereo L/R output LPF states (`x[3], y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `+0x0000..+0x2003` (`8196` B): 2049-point sine LUT (`s_sine_table`).
  - `+0x2000..+0xAC9F` (`36000` B): 9000-sample modulated pre-delay circular buffer (`s_pre_delay_buf`).
  - `+0xACA0..+0x1749F` (`51200` B): 4 x 3200-sample FDN delay buffers (`s_fdn_buf`).
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x0004BFB0`): square-root taper curve for `Decay`.
  - `d255` (`0x0004C3B0`, `1.0f / 255.0f = 0.003921569f`): linear 8-bit knob normalization.
