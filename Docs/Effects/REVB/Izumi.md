# Izumi

**Izumi** is a lush, ambient stereo reverb combining a deeply modulated `125 ms` feedforward pre-delay with a 4-channel sparse orthogonal Feedback Delay Network (FDN). A fixed in-loop dual-shelf filter attenuates high frequencies (`-5.0 dB` above `3 kHz`) while adding subtle low-mid warmth (`+0.5 dB` below `720 Hz`), and a `5.0 kHz` 2nd-order Butterworth output low-pass filter (with a `0.77` left-channel balance) produces a wide, natural acoustic tail.

Decompiled source: [Izumi.c](../../../Components/Effects/Decompiled/REVB/Izumi.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[5]` | `Izumi` | 14060 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004A775` | `0x0004A94D` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `(float)knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | Unity-center wet/dry crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Decay** | `0.5f + pow0_5[knob[1]] * 0.4f` (`0.50 .. 0.90`, square-root taper) | Scales the 4x4 sparse orthogonal FDN feedback matrix (`g = decay * 0.7071f`), controlling reverb tail length |
| `knob[2]` | **Trail** | `(float)knob[2]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail on top of unity dry audio when `*moduleSwitch == 0`; clears buffers once when OFF |

Fixed internal voicing parameters set in `Izumi_process`:
- **Pre-Delay**: `0.75f` (`3307.5` samples = `75.0 ms` base + `50.0 ms` modulated center = `125.0 ms`)
- **Modulation Rate**: `0.5f` Hz sine LFO
- **Modulation Depth**: `1.0f` (`±10%` of `2205` samples = `±220.5` samples = `±5.0 ms`)

## DSP Signal Flow & Algorithm

```text
in_L ──┬──────────────────────────────────────────────────────────────────────────► [Mix Crossfade] ──► out_L
       │                                                                                 ▲
       ▼                                                                                 │
   0.5*(L+R) ─┬────────────────────────────► (+) ──► [* 0.5] ──► [* 0.3]                 │
       ▲      │                               ▲                      │                   │
       │      └─► [Mod Pre-Delay: 125±5.0ms] ─┘                      │                   │
in_R ──┼──────────────────▲──────────────────────────────────────────│───────────────────┼──► [Mix] ──► out_R
       │          [0.5 Hz Sine LFO]                                  ▼                   │      ▲
       │                                      ┌──────────────────────────────────────┐   │      │
       │                                      │ 4x4 Orthogonal FDN Matrix            │   │      │
       │                                      │   (g = decay * 0.7071, 0.50..0.90)   │   │      │
       │                                      │ ─► [clip ±1.7] ─► 4 Delay Lines      │   │      │
       │                                      │    (2048, 2187, 2401, 3125 samples)  │   │      │
       │                                      │ ─► 4x Fixed 2-Band Shelving Biquad   │   │      │
       │                                      │    (Lo:+0.5dB@720Hz, Hi:-5dB@3kHz)   │   │      │
       │                                      └──────────┬──────────────────┬────────┘   │      │
       │                                                 │ (f0 + f2)*0.77   │ (f1 + f3)  │      │
       │                                                 ▼                  ▼            │      │
       │                                       [5.0 kHz RBJ LPF L] [5.0 kHz RBJ LPF R]   │      │
       │                                                 │                  │            │      │
       │                                                 └──────────────────┼────────────┘      │
       │                                                                    └───────────────────┘
       └────────────────────────────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Mono Sum & Deeply Modulated Pre-Delay Feedforward**
   - Stereo input is summed to mono: `mono_in = (in_L + in_R) * 0.5f`.
   - A `0.5 Hz` sine LFO steps through a 2048-point SDRAM sine wavetable (`s_sine_table`) with linear interpolation:
     `s_lfo_phase += (0.5f * 2048.0f) / 44100.0f` (wrapped modulo `2048.0f`).
   - Pre-delay length is `delay_samples = 0.75f * 4410.0f + (1.0f - (1.0f * 0.1f) * lfo_val) * 2205.0f = 5512.5f ± 220.5f` samples (`125.0 ms ± 5.0 ms`) in a 9000-sample circular SDRAM buffer (`s_predly_buf`) with linear fractional interpolation.
   - The delayed signal is blended 50/50 with the undelayed mono input (`fdn_in = (mono_in + predly_out) * 0.5f`).

2. **4-Channel Sparse Orthogonal FDN Tank**
   - `fdn_in` is scaled by `0.3f` and injected equally into all 4 FDN channels.
   - Feedback mixing uses the scaled 4x4 sparse orthogonal matrix `M = (decay * 0.7071f) * A` (`izumi_update_fdn_matrix`), recomputed whenever `s_decay_cur != s_decay_target`:
     ```text
           [  0   1   1   0 ]
       A = [ -1   0   0  -1 ]
           [  1   0   0  -1 ]
           [  0   1  -1   0 ]
     ```
   - Each channel calls `izumi_fdn_delay_line`: hard-clips the input to `[-1.7f, +1.7f]` and reads from a 3200-float circular SDRAM buffer using mutually prime power-of-prime delay lengths:
     - Ch 0: `2048.0f` (`2^11`, `46.44 ms`)
     - Ch 1: `2187.0f` (`3^7`, `49.59 ms`)
     - Ch 2: `2401.0f` (`7^4`, `54.44 ms`)
     - Ch 3: `3125.0f` (`5^5`, `70.86 ms`)

3. **In-Loop Fixed 2nd-Order Dual-Shelf Damping Filter**
   - Every FDN channel passes through an identical fixed 2nd-order shelving biquad computed once in `Izumi_init`:
     - High-shelf (`fc = 3000 Hz`): gain `gH = 10^-0.25 ≈ 0.56234` (`-5.0 dB`).
     - Low-shelf (`fc = 720 Hz`): gain `gL = 10^+0.025 ≈ 1.05925` (`+0.5 dB`).
     - Warping factors in `Izumi.c`: `tH = tanf(0.2137138f)` (`pi * 3000 / 44100`) and `tL = tanf(0.05129131f)` (`pi * 720 / 44100`; note that the original binary calls `sinf` on these constants).
     - 1st-order shelf factors `cH1 = 2/(gH+1)`, `cH0 = 2/(1/gH+1)`, `cL1 = 2/(gL+1)`, `cL0 = 2/(1/gL+1)` are convolved into `s_damp_b[0..2]` and `s_damp_a[0..1]` (normalized by `a0 = (tH + cH1) * (1 + tL * cL1)`).

4. **Stereo Tap Summing & 5.0 kHz Output LPF**
   - Left wet tap: `sum_l = (s_fdn_out[0] + s_fdn_out[2]) * 0.77f` (fixed `0.77f` left-channel balance factor).
   - Right wet tap: `sum_r = s_fdn_out[1] + s_fdn_out[3]`.
   - Both channels pass through a fixed 2nd-order RBJ Butterworth low-pass filter (`w0 = 2*pi*5000/44100 = 0.7123793f`, `alpha = sinf(w0) / 1.414f`, `Q ≈ 0.707`):
     `b0 = b2 = (1 - cos(w0)) * 0.5`, `b1 = 1 - cos(w0)`, `a0 = 1 + alpha`, `a1 = -2*cos(w0)`, `a2 = 1 - alpha`.

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_mix_cur` is smoothed per sample by `(s_mix_target - s_mix_cur) * 0.00022676f` (`~100 ms` time constant at `44.1 kHz`).
   - **Active (`*moduleSwitch != 0`)**:
     - `mix < 0.5f`: `out = in + (wet * mix) * 2.0f`
     - `mix >= 0.5f`: `out = wet + ((1.0f - mix) * in) * 2.0f`
   - **Bypass + Trail ON (`*moduleSwitch == 0 && s_trail_cur == 1.0f`)**: Injects `0.0f` into `izumi_run_fdn_step` so the existing tank tail decays naturally, summed onto unity dry input: `in + wet` when `mix >= 0.5f`, or `in + (wet * mix) * 2.0f` when `mix < 0.5f`.
   - **Bypass + Trail OFF (`*moduleSwitch == 0 && s_trail_cur == 0.0f`)**: True dry pass-through; calls `izumi_reset_state()` once (guarded by `s_cleared_flag`) to clear delay buffers and biquad states.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 400 bytes `0x000..0x18F`)**:
  - `+0x000`: `s_cleared_flag` (`uint8_t`).
  - `+0x004..+0x024`: Parameters (`s_predelay_param`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_trail_target/cur`).
  - `+0x028..+0x030`: `s_lfo_phase`, `s_predly_wr_idx`, `s_predly_rd_idx`.
  - `+0x034..+0x03B`: `s_damp_a[2]`.
  - `+0x03C..+0x08B`: 4-channel FDN indices (`wr`, `rd`), interpolation taps (`tap`, `prev_tap`), and `s_fdn_out[4]`.
  - `+0x08C..+0x0CB`: `s_fdn_mat[4][4]` (16 floats).
  - `+0x0CC..+0x0DB`: `s_fdn_len[4]` (`2048, 2187, 2401, 3125`).
  - `+0x0DC..+0x147`: `s_damp_b[3]` and 4x damping filter states (`s_damp_x[4][3]`, `s_damp_y[4][3]`).
  - `+0x148..+0x18F`: Output `5.0 kHz` LPF coefficients (`s_out_lpf_b[3]`, `s_out_lpf_a[3]`) and L/R states (`x[3]`, `y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `0x80720000` (`+0x0000`): 2049-float sine LUT (`s_sine_table[2049]`; `8196` bytes, where index `2048` overlaps `+0x2000` before `s_predly_buf` is zeroed and runtime wraps via `& 2047u`).
  - `0x80722000` (`+0x2000`): Pre-delay circular buffer (`s_predly_buf[9000]`, `36,000` bytes).
  - `0x8072ACA0` (`+0xACA0`): 4-channel FDN delay buffers (`s_fdn_buf[4][3200]`, `51,200` bytes).
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - Mix smoother step: `0.00022676f` per sample
  - FDN injection gain: `0.3f`; hard clip threshold: `±1.7f`; left tap balance: `0.77f`
  - Output LPF: `w0 = 0.7123793f` (`5000 Hz`), `2Q = 1.414f`
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x0004BFF4`): Square-root taper for `Decay`.
