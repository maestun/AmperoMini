# Plate

Plate is a bright, dense studio plate reverb built around a fixed `100 ms` modulated pre-delay chorus feeding a 4-channel orthogonal Feedback Delay Network (FDN) with user-adjustable high-frequency loop damping. Compared to Room, Hall, and Church, Plate trades the Pre Delay knob for a **High Damp** control that dynamically varies the in-loop `2400 Hz` high-shelf attenuation from `-0.5 dB` to `-1.5 dB`, paired with a wide `7.8 kHz` Butterworth output low-pass filter for crisp metallic shimmer.

Decompiled source: [Plate.c](../../../Components/Effects/Decompiled/REVB/Plate.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[3]` | `Plate` | 14188 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004A775` | `0x0004A875` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | 50/50 linear-knee dry/wet crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Decay** | `0.4f + pow0_5[knob[1]] * 0.55f` (`0.40 .. 0.95`) | Scales the 4x4 orthogonal FDN feedback matrix (`g = decay * 0.7071f`), controlling plate tail duration |
| `knob[2]` | **High Damp** | `knob[2] * d255` (`0.0 .. 1.0`), step-updated | Sets FDN high-shelf attenuation (`-0.5 - damp` dB = `-0.5 .. -1.5 dB` @ `2400 Hz`), recomputing damping biquad coefficients on change |
| `knob[3]` | **Trail** | `(float)knob[3]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail over unity dry audio when `moduleSwitch == 0`; clears all buffers once when OFF |

Fixed internal voicing parameters set in `Plate_process`:
- **Pre-Delay**: `0.5f` (`2205.0` samples = `50.0 ms` base + `50.0 ms` modulated center = `100.0 ms` total)
- **Modulation Rate**: `1.0f` Hz sine LFO
- **Modulation Depth**: `0.15f` (`±1.5%` of `2205` samples = `±33.075` samples = `±0.75 ms`)

## DSP Signal Flow & Algorithm

```text
in_L ──┬──────────────────────────────────────────────────────────────────────────► [Mix Crossfade] ──► out_L
       │                                                                                 ▲
       ▼                                                                                 │
   0.5*(L+R) ─┬────────────────────────────► (+) ──► [* 0.5] ──► [* 0.3]                 │
       ▲      │                               ▲                      │                   │
       │      └─► [Mod Pre-Delay: 100±0.75ms] ┘                      │                   │
in_R ──┼──────────────────▲──────────────────────────────────────────│───────────────────┼──► [Mix] ──► out_R
       │           [1 Hz Sine LFO]                                   ▼                   │      ▲
       │                                      ┌──────────────────────────────────────┐   │      │
       │                                      │ 4x4 Orthogonal FDN Matrix            │   │      │
       │                                      │   (g = decay * 0.7071, 0.40..0.95)   │   │      │
       │                                      │ ─► [clip ±1.7] ─► 4 Delay Lines      │   │      │
       │                                      │    (2048, 2401, 3125, 3481 samples)  │   │      │
       │                                      │ ─► 4x 2-Band Shelving Biquad         │   │      │
       │                                      │    (Lo:+0.1dB@720Hz, Hi:-0.5..-1.5dB)│   │      │
       │                                      └──────────┬──────────────────┬────────┘   │      │
       │                                                 │ (y0 + y2)*0.9    │ (y1 + y3)  │      │
       │                                                 ▼                  ▼            │      │
       │                                      [7.8 kHz RBJ LPF L] [7.8 kHz RBJ LPF R]    │      │
       │                                                 │                  │            │      │
       │                                                 └──────────────────┼────────────┘      │
       │                                                                    └───────────────────┘
       └────────────────────────────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Mono Sum & Fixed Modulated Pre-Delay Chorus**
   - Stereo input is summed to mono: `mono_in = (in_l + in_r) * 0.5f`.
   - A `1.0 Hz` sine LFO advances over a 2048-point SDRAM sine table (`s_sine_table`) with linear interpolation:
     `s_lfo_phase += (1.0f * 2048.0f) / 44100.0f` (wrapped modulo `2048.0f`).
   - Pre-delay length is `delay_samples = 0.5f * 4410.0f + (1.0f - 0.015f * lfo_val) * 2205.0f = 4410.0f ± 33.075f` samples (`100.0 ms ± 0.75 ms`) inside a 9000-sample (`204.08 ms`) circular SDRAM buffer with linear fractional interpolation.
   - The pre-delayed output is averaged 50/50 with the dry mono input (`fdn_in = (mono_in + predly_out) * 0.5f`).

2. **4-Channel Orthogonal FDN Tank**
   - `fdn_in` is scaled by `0.3f` and injected equally into all 4 FDN channels inside `plate_run_fdn_step`.
   - Feedback mixing uses the scaled 4x4 orthogonal matrix `M = (decay * 0.7071f) * A`:
     ```text
           [  0   1   1   0 ]
       A = [ -1   0   0  -1 ]
           [  1   0   0  -1 ]
           [  0   1  -1   0 ]
     ```
     The matrix is recomputed whenever `s_decay_cur != s_decay_target`.
   - Each channel calls `plate_fdn_delay_line` (`0x0004B338`): hard-clips input to `[-1.7f, +1.7f]` and reads from a 3500-float circular SDRAM buffer using mutually coprime power-of-prime delay lengths:
     - Ch 0: `2048` (`2^11`, `46.44 ms`)
     - Ch 1: `2401` (`7^4`, `54.44 ms`)
     - Ch 2: `3125` (`5^5`, `70.86 ms`)
     - Ch 3: `3481` (`59^2`, `78.93 ms`)

3. **Dynamic In-Loop 2-Band Shelving Damping Biquad**
   - Every FDN channel passes through a 2nd-order dual-shelf biquad updated via `plate_update_damp_coeffs` (`0x0004B208`) at initialization and whenever `s_damp_cur != s_damp_target`:
     - High shelf gain `gH = 10^((-0.5 - damp) / 20)` (`-0.5 .. -1.5 dB`), `tH = tan(0.170971f)` (`fH = 2400 Hz`).
     - Low shelf gain `gL = 10^(+0.1 / 20) = 10^0.005 = 1.011579` (`+0.1 dB`), `tL = tan(0.05129131f)` (`fL = 720 Hz`).
     - At `High Damp = 0.0` (`-0.5 dB` HF): `b = [-0.859092, 1.552386, -0.665055]`, `a = [1.0, -1.615457, 0.643373]`.
     - At `High Damp = 1.0` (`-1.5 dB` HF): `b = [-0.778831, 1.394942, -0.589159]`, `a = [1.0, -1.628554, 0.655197]`.

4. **Stereo Tap Summing & 7800 Hz Output LPF**
   - Left wet tap: `sum_l = (s_fdn_out[0] + s_fdn_out[2]) * 0.9f` (fixed `0.9f` left-channel balance trim).
   - Right wet tap: `sum_r = s_fdn_out[1] + s_fdn_out[3]`.
   - Both channels pass through a fixed 2nd-order RBJ Butterworth low-pass filter (`fc = 7800 Hz`, `w0 = 1.111312f`, `alpha = sin(w0) / 1.414f`, `Q = 0.707`):
     - `b0 = b2 = (1 - cos(w0)) * 0.5 = 0.278257`, `b1 = 1 - cos(w0) = 0.556514`
     - `a0 = 1 + alpha = 1.633862`, `a1 = -2 * cos(w0) = -0.886973`, `a2 = 1 - alpha = 0.366138`

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_mix_cur` is smoothed per sample by `(s_mix_target - s_mix_cur) * 0.00022676f` (`~100 ms` time constant).
   - **Active (`moduleSwitch != 0`)**:
     - `mix < 0.5`: `out = in + 2 * mix * wet`
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * in`
   - **Bypass + Trail ON (`moduleSwitch == 0 && s_trail_cur == 1.0f`)**: Pre-delay is bypassed and `plate_run_fdn_step(0.0f, &wet_l, &wet_r)` lets the existing FDN tail decay naturally over unity dry audio (`in + min(2 * mix, 1.0) * wet`).
   - **Bypass + Trail OFF (`moduleSwitch == 0 && s_trail_cur == 0.0f`)**: Hard dry bypass; calls `plate_reset_state()` once (guarded by `s_cleared_flag`) to zero all delay buffers and filter histories.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1f` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 408 bytes `0x000..0x197`)**:
  - `+0x000`: `s_cleared_flag`.
  - `+0x004..+0x02C`: Parameters (`s_predelay_param`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_damp_target/cur`, `s_trail_target/cur`).
  - `+0x030..+0x038`: `s_lfo_phase`, `s_predly_wr_idx`, `s_predly_rd_idx`.
  - `+0x03C..+0x043`: `s_damp_a[2]`.
  - `+0x044..+0x093`: 4-channel FDN indices, taps, and `s_fdn_out[4]`.
  - `+0x094..+0x0D3`: `s_fdn_mat[4][4]` (16 floats).
  - `+0x0D4..+0x0E3`: `s_fdn_len[4]` (`2048, 2401, 3125, 3481`).
  - `+0x0E4..+0x0EF`: `s_damp_b[3]`.
  - `+0x0F0..+0x14F`: 4x damping biquad states (`x[3], y[3]` per channel).
  - `+0x150..+0x167`: Output 7.8 kHz LPF coefficients (`b[3], a[3]`).
  - `+0x168..+0x197`: Stereo L/R output LPF states (`x[3], y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `0x80720000` (`+0x0000`): 2048-point sine LUT (`8192` B; init writes indices `0..2048` where entry 2048 overlaps `+0x2000` before `memset`, and runtime wraps indices via `& 2047`).
  - `0x80722000` (`+0x2000`): Pre-delay circular buffer, `9000` floats (`36,000` B).
  - `0x8072ACA0` (`+0xACA0`): 4-channel FDN delay buffers, `4 x 3500` floats (`56,000` B).
- **Shared `global.c` Tables & Constants**:
  - `pow0_5[256]` (embedded at `0x0004C068`): Square-root taper curve for `Decay`.
  - `d255` (`0x0004C468`, `1.0f / 255.0f = 0.003921569f`).
