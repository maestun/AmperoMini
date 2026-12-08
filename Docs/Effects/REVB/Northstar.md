# Northstar

Northstar is a bright, shimmering ambient stereo reverb built around a modulated pre-delay feedforward chorus feeding a 4-channel orthogonal Feedback Delay Network (FDN). A subtle `+0.10 dB` high-shelf boost inside every FDN feedback path gives the decaying tail an airy, crystalline high-frequency bloom, while an 8 kHz 2nd-order Butterworth-Q low-pass filter on the stereo output keeps the upper spectrum smooth and musical.

Decompiled source: [Northstar.c](../../../Components/Effects/Decompiled/REVB/Northstar.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[6]` | `Northstar` | 14076 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004A775` | `0x0004A955` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | 50/50 constant-boost wet/dry crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Decay** | `0.5f + pow0_5[knob[1]] * 0.45f` (`0.50 .. 0.95`) | Scales the 4x4 orthogonal FDN feedback matrix (`g = decay * 0.7071f`), controlling reverb tail length |
| `knob[2]` | **Trail** | `(float)knob[2]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail on top of unity dry audio when `moduleSwitch == 0`; clears buffers once when OFF |

Fixed internal voicing parameters set in `Northstar_process`:
- **Pre-Delay**: `0.75f` (`3307.5` samples = `75.0 ms` base + `50.0 ms` modulated center = `125.0 ms`)
- **Modulation Rate**: `1.0f` Hz sine LFO
- **Modulation Depth**: `0.5f` (`+/- 5%` of `2205` samples = `+/- 110.25` samples = `+/- 2.5 ms`)

## DSP Signal Flow & Algorithm

```text
in_L ──┬──────────────────────────────────────────────────────────────────────────► [Mix Crossfade] ──► out_L
       │                                                                                 ▲
       ▼                                                                                 │
   0.5*(L+R) ─┬────────────────────────────► (+) ──► [* 0.5] ──► [* 0.3]                 │
       ▲      │                               ▲                      │                   │
       │      └─► [Mod Pre-Delay: 125±2.5ms] ─┘                      │                   │
in_R ──┼──────────────────▲──────────────────────────────────────────│───────────────────┼──► [Mix] ──► out_R
       │           [1 Hz Sine LFO]                                   ▼                   │      ▲
       │                                      ┌──────────────────────────────────────┐   │      │
       │                                      │ 4x4 Orthogonal FDN Matrix            │   │      │
       │                                      │   (g = decay * 0.7071, 0.50..0.95)   │   │      │
       │                                      │ ─► [clip ±1.7] ─► 4 Delay Lines      │   │      │
       │                                      │    (2048, 2187, 2401, 3125 samples)  │   │      │
       │                                      │ ─► 4x 2-Band Shelving Biquad         │   │      │
       │                                      │    (Lo: 0dB @ 400Hz, Hi:+0.1dB@682Hz)│   │      │
       │                                      └──────────┬──────────────────┬────────┘   │      │
       │                                                 │ (f0 + f2)*0.73   │ (f1 + f3)  │      │
       │                                                 ▼                  ▼            │      │
       │                                       [8 kHz RBJ LPF L]  [8 kHz RBJ LPF R]      │      │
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
   - Pre-delay length is `pre_samples = 0.75f * 4410.0f + (1.0f - 0.05f * lfo_val) * 2205.0f = 5512.5f +/- 110.25f` samples (`125.0 ms +/- 2.5 ms`) inside a 9000-sample circular SDRAM buffer with linear fractional interpolation.
   - The pre-delayed signal is averaged 50/50 with the undelayed mono input (`fdn_in = 0.5f * (mono_in + pre_out)`), creating a lush feedforward chorus/early-reflection pre-stage before entering the reverb tank.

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
   - Each channel calls `northstar_fdn_delay_line` (`0x0004B2D0`): hard-clips input to `[-1.7f, +1.7f]` and reads from a 3200-float circular SDRAM buffer using mutually prime power-of-prime delay lengths:
     - Ch 0: `2048` (`2^11`, `46.44 ms`)
     - Ch 1: `2187` (`3^7`, `49.59 ms`)
     - Ch 2: `2401` (`7^4`, `54.44 ms`)
     - Ch 3: `3125` (`5^5`, `70.86 ms`)

3. **In-Loop 2-Band Shelving Filter (High-Frequency Bloom)**
   - Every FDN channel passes through an identical 2nd-order shelving biquad (designed once in `Northstar_init`) before feeding back into the 4x4 matrix:
     - High shelf gain `gH = 10^(+0.1 / 20) = 10^0.005 = 1.01158` (`+0.10 dB`) with `wH = sin(0.09723977f)` (`fH = 682.5 Hz`).
     - Low shelf gain `gL = 10^(0.0 / 20) = 1.0` (`0.0 dB`) with `wL = sin(0.05699034f)` (`fL = 400.0 Hz`).
     - Constructed from cascaded 1st-order high- and low-shelf factors (`A = 2/(g+1)`, `B = 2/(1/g+1)`, `a0 = (wH + A_H)(1 + wL*A_L)`):
       - `b0 = (wH + B_H)(wL*B_L - 1) / a0 = -0.901632`
       - `b1 = ((wH + B_H)(1 + wL*B_L) + (wH - B_H)(wL*B_L - 1)) / a0 = 1.753435`
       - `b2 = (wH - B_H)(1 + wL*B_L) / a0 = -0.832626`
       - `a1 = ((wH + A_H)(wL*A_L - 1) + (wH - A_H)(1 + wL*A_L)) / a0 = -1.714297`
       - `a2 = (wH - A_H)(wL*A_L - 1) / a0 = 0.733473`
   - Because `max_decay * gH = 0.95 * 1.01158 = 0.961 < 1.0`, the feedback loop remains strictly stable while letting upper harmonics decay slightly slower than lows for Northstar's bright, starry character.

4. **Stereo Tap Summing & 8 kHz Output LPF**
   - Left wet tap: `wet_L_in = (f0 + f2) * 0.73f` (note the fixed `0.73f` left-channel balance factor).
   - Right wet tap: `wet_R_in = f1 + f3`.
   - Both channels pass through a fixed 2nd-order RBJ low-pass filter (`w0 = 2*pi*8000/44100 = 1.139807f`, `alpha = sin(w0) / 1.414f`, `Q = 0.707`):
     `b0 = b2 = (1 - cos(w0)) / 2`, `b1 = 1 - cos(w0)`, `a0 = 1 + alpha`, `a1 = -2*cos(w0)`, `a2 = 1 - alpha`.

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_mix_cur` is smoothed per sample by `(s_mix_target - s_mix_cur) * 0.00022676f` (100 ms time constant).
   - **Active (`moduleSwitch != 0`)**:
     - `mix < 0.5`: `out = in + 2 * mix * wet`
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * in`
   - **Bypass + Trail ON (`moduleSwitch == 0 && trail == 1`)**: Pre-delay is skipped and `0.0f` is injected into the FDN so the existing reverb tail decays naturally. Output always preserves unity dry signal (`in + min(2 * mix, 1.0) * wet`).
   - **Bypass + Trail OFF (`moduleSwitch == 0 && trail == 0`)**: True dry pass-through; calls `northstar_reset_buffers()` once (guarded by `s_cleared`) to zero all delay lines and filter histories.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1f` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 400 bytes `0x000..0x18F`)**:
  - `+0x00`: `s_cleared` flag.
  - `+0x04..+0x24`: Parameters (`s_pre_delay`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_trail_target/cur`).
  - `+0x28..+0x30`: `s_lfo_phase`, `s_pre_write_idx`, `s_pre_read_idx`.
  - `+0x34..+0x3B`: `s_shelf_a[2]`.
  - `+0x3C..+0x8B`: 4-channel FDN indices, taps, and `s_fdn_out[4]`.
  - `+0x8C..+0xCB`: `s_fdn_mat[4][4]` (16 floats).
  - `+0xCC..+0xDB`: `s_fdn_delay_len[4]` (`2048, 2187, 2401, 3125`).
  - `+0xDC..+0xE7`: `s_shelf_b[3]`.
  - `+0xE8..+0x147`: 4x shelving filter states (`x[3], y[3]` per channel).
  - `+0x148..+0x15F`: Output 8 kHz LPF coefficients (`b[3], a[3]`).
  - `+0x160..+0x18F`: Stereo L/R output LPF states (`x[3], y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `0x80720000` (`+0x0000`): 2048-point sine LUT (`8192` B; init writes 2049 floats where entry 2048 overlaps `+0x2000` before `memclr4`, and runtime wraps indices via `& 2047`).
  - `0x80722000` (`+0x2000`): Pre-delay circular buffer, `9000` floats (`36,000` B).
  - `0x8072ACA0` (`+0xACA0`): 4-channel FDN delay buffers, `4 x 3200` floats (`51,200` B).
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x0004C000`): Square-root curve for `Decay`.
  - `d255` (`0x0004C400`, `1.0f / 255.0f = 0.0039215689f`).
