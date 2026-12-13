# Spring

**Spring** is a vintage-voiced stereo spring reverb simulation built around a subtly modulated `50 ms` feedforward pre-delay feeding a 4-channel orthogonal Hadamard Feedback Delay Network (FDN). A user-adjustable `Tone` high-shelf damping filter inside every FDN feedback loop (`-3.0 dB` to `0.0 dB` at `3 kHz`), combined with `±1.7` hard clipping in the delay lines and a warm `2.2 kHz` 2nd-order Butterworth output low-pass filter, yields the dark, splashy, mid-focused character of a classic guitar amp spring tank.

Decompiled source: [Spring.c](../../../Components/Effects/Decompiled/REVB/Spring.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[4]` | `Spring` | 14148 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004A775` | `0x0004A875` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `(float)knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | Unity-center wet/dry crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Decay** | `pow0_5[knob[1]] * 0.9f` (`0.00 .. 0.90`, square-root taper) | Scales the 4x4 Hadamard FDN feedback matrix (`g = decay * 0.5f`), controlling reverb tail length |
| `knob[2]` | **Tone** | `damp = 1.0f - (float)knob[2] * d255` (`1.0 .. 0.0`) | Controls the in-loop `3 kHz` high-shelf damping attenuation (`-3.0 * damp` dB, from `-3.0 dB` dark to `0.0 dB` bright) |
| `knob[3]` | **Trail** | `(float)knob[3]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail on top of unity dry audio when `*moduleSwitch == 0`; clears buffers once when OFF |

Fixed internal voicing parameters set in `Spring_process`:
- **Pre-Delay**: `0.0f` (`0 ms` base + `50.0 ms` modulated center = `50.0 ms`)
- **Modulation Rate**: `1.0f` Hz sine LFO
- **Modulation Depth**: `0.15f` (`±1.5%` of `2205` samples = `±33.075` samples = `±0.75 ms`)

## DSP Signal Flow & Algorithm

```text
in_L ──┬──────────────────────────────────────────────────────────────────────────► [Mix Crossfade] ──► out_L
       │                                                                                 ▲
       ▼                                                                                 │
   0.5*(L+R) ─┬────────────────────────────► (+) ──► [* 0.5] ──► [* 0.3]                 │
       ▲      │                               ▲                      │                   │
       │      └─► [Mod Pre-Delay: 50±0.75ms] ─┘                      │                   │
in_R ──┼──────────────────▲──────────────────────────────────────────│───────────────────┼──► [Mix] ──► out_R
       │           [1 Hz Sine LFO]                                   ▼                   │      ▲
       │                                      ┌──────────────────────────────────────┐   │      │
       │                                      │ 4x4 Hadamard H4 FDN Matrix           │   │      │
       │                                      │   (g = decay * 0.5, 0.00..0.45)      │   │      │
       │                                      │ ─► [clip ±1.7] ─► 4 Delay Lines      │   │      │
       │                                      │    (2048, 2187, 3125, 2401 samples)  │   │      │
       │                                      │ ─► 4x 2-Band Shelving Biquad (Tone)  │   │      │
       │                                      │    (Lo: 0dB, Hi: -3*damp dB @ 3kHz)  │   │      │
       │                                      └──────────┬──────────────────┬────────┘   │      │
       │                                                 │ (f0 + f2)        │ (f1 + f3)  │      │
       │                                                 ▼                  ▼            │      │
       │                                       [2.2 kHz RBJ LPF L] [2.2 kHz RBJ LPF R]   │      │
       │                                                 │                  │            │      │
       │                                                 └──────────────────┼────────────┘      │
       │                                                                    └───────────────────┘
       └────────────────────────────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Mono Sum & Modulated Pre-Delay Feedforward**
   - Stereo input is summed to mono: `mono_in = (in_L + in_R) * 0.5f`.
   - A `1.0 Hz` sine LFO steps through a 2048-point SDRAM sine wavetable (`s_sine_table`) with linear interpolation:
     `s_lfo_phase += (1.0f * 2048.0f) / 44100.0f` (wrapped modulo `2048.0f`).
   - Pre-delay length is `delay_samples = 0.0f * 4410.0f + (1.0f - (0.15f * 0.1f) * lfo_val) * 2205.0f = 2205.0f ± 33.075f` samples (`50.0 ms ± 0.75 ms`) in a 9000-sample circular SDRAM buffer (`s_predly_buf`) with linear fractional interpolation.
   - The delayed tap is blended 50/50 with the undelayed mono input (`fdn_in = (mono_in + predly_out) * 0.5f`).

2. **4-Channel Hadamard FDN Tank**
   - `fdn_in` is scaled by `0.3f` and injected equally into all 4 FDN channels.
   - Feedback mixing uses the scaled 4x4 orthogonal Hadamard matrix `M = (decay * 0.5f) * H4` (`spring_update_fdn_matrix`), recomputed whenever `s_decay_cur != s_decay_target`:
     ```text
           [  1   1   1   1 ]
      H4 = [  1  -1   1  -1 ]
           [  1   1  -1  -1 ]
           [  1  -1  -1   1 ]
     ```
   - Each channel passes through `spring_fdn_delay_line`: hard-clips the input to `[-1.7f, +1.7f]` and reads from a 3200-float circular SDRAM buffer using mutually prime power-of-prime delay lengths:
     - Ch 0: `2048.0f` (`2^11`, `46.44 ms`)
     - Ch 1: `2187.0f` (`3^7`, `49.59 ms`)
     - Ch 2: `3125.0f` (`5^5`, `70.86 ms`)
     - Ch 3: `2401.0f` (`7^4`, `54.44 ms`)

3. **In-Loop 2nd-Order Dual-Shelf Tone/Damping Filter**
   - Every FDN channel passes through an identical 2nd-order shelving biquad (`spring_update_damp_coeffs`), recomputed whenever `s_damp_cur != s_damp_target`:
     - High-shelf (`fc = 3000 Hz`): gain `gH = 10^((-3.0 * damp) / 20.0)` (`-3.0 dB` at `Tone = 0` to `0.0 dB` at `Tone = 255`).
     - Low-shelf (`fc = 3000 Hz`): gain `gL = 10^0.0 = 1.0f` (`0.0 dB`, allpass factor).
     - Warping factor: `tH = tL = tanf(0.2137138f)` in `Spring.c` (`0.2137138f = pi * 3000 / 44100`; note that the original binary calls `sinf(0.2137138f)`).
     - 1st-order shelf factors `cH1 = 2/(gH+1)`, `cH0 = 2/(1/gH+1)`, `cL1 = 2/(gL+1)`, `cL0 = 2/(1/gL+1)` are convolved into Direct Form I coefficients `s_damp_b[0..2]` and `s_damp_a[0..1]` (normalized by `a0 = (tH + cH1) * (1 + tL * cL1)`).

4. **Stereo Tap Summing & 2.2 kHz Output LPF**
   - Left wet tap: `sum_l = s_fdn_out[0] + s_fdn_out[2]`.
   - Right wet tap: `sum_r = s_fdn_out[1] + s_fdn_out[3]`.
   - Both channels pass through a fixed 2nd-order RBJ Butterworth low-pass filter (`w0 = 2*pi*2200/44100 = 0.3134469f`, `alpha = sinf(w0) / 1.414f`, `Q ≈ 0.707`):
     `b0 = b2 = (1 - cos(w0)) * 0.5`, `b1 = 1 - cos(w0)`, `a0 = 1 + alpha`, `a1 = -2*cos(w0)`, `a2 = 1 - alpha`.

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_mix_cur` is smoothed per sample by `(s_mix_target - s_mix_cur) * 0.00022676f` (`~100 ms` time constant at `44.1 kHz`).
   - **Active (`*moduleSwitch != 0`)**:
     - `mix < 0.5f`: `out = in + (wet * mix) * 2.0f`
     - `mix >= 0.5f`: `out = wet + ((1.0f - mix) * in) * 2.0f`
   - **Bypass + Trail ON (`*moduleSwitch == 0 && s_trail_cur == 1.0f`)**: Injects `0.0f` into `spring_run_fdn_step` so the existing tank tail decays naturally, summed onto unity dry input: `in + wet` when `mix >= 0.5f`, or `in + (wet * mix) * 2.0f` when `mix < 0.5f`.
   - **Bypass + Trail OFF (`*moduleSwitch == 0 && s_trail_cur == 0.0f`)**: True dry pass-through; calls `spring_reset_state()` once (guarded by `s_cleared_flag`) to clear delay buffers and biquad states.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 408 bytes `0x000..0x197`)**:
  - `+0x000`: `s_cleared_flag` (`uint8_t`).
  - `+0x004..+0x02C`: Parameters (`s_predelay_param`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_damp_target/cur`, `s_trail_target/cur`).
  - `+0x030..+0x038`: `s_lfo_phase`, `s_predly_wr_idx`, `s_predly_rd_idx`.
  - `+0x03C..+0x043`: `s_damp_a[2]`.
  - `+0x044..+0x093`: 4-channel FDN indices (`wr`, `rd`), interpolation taps (`tap`, `prev_tap`), and `s_fdn_out[4]`.
  - `+0x094..+0x0D3`: `s_fdn_mat[4][4]` (16 floats).
  - `+0x0D4..+0x0E3`: `s_fdn_len[4]` (`2048, 2187, 3125, 2401`).
  - `+0x0E4..+0x14F`: `s_damp_b[3]` and 4x damping filter states (`s_damp_x[4][3]`, `s_damp_y[4][3]`).
  - `+0x150..+0x197`: Output `2.2 kHz` LPF coefficients (`s_out_lpf_b[3]`, `s_out_lpf_a[3]`) and L/R states (`x[3]`, `y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `0x80720000` (`+0x0000`): 2049-float sine LUT (`s_sine_table[2049]`; `8196` bytes, where index `2048` overlaps `+0x2000` before `s_predly_buf` is zeroed and runtime wraps via `& 2047u`).
  - `0x80722000` (`+0x2000`): Pre-delay circular buffer (`s_predly_buf[9000]`, `36,000` bytes).
  - `0x8072ACA0` (`+0xACA0`): 4-channel FDN delay buffers (`s_fdn_buf[4][3200]`, `51,200` bytes).
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - Mix smoother step: `0.00022676f` per sample
  - FDN injection gain: `0.3f`; hard clip threshold: `±1.7f`
  - Output LPF: `w0 = 0.3134469f` (`2200 Hz`), `2Q = 1.414f`
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x0004C040`): Square-root taper for `Decay`.
