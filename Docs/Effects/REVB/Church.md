# Church

Church is a large, warm, low-mid-resonant cathedral stereo reverb that shares the exact engine and FDN delay lengths of [Hall](Hall.md), re-voiced with a subtle `+0.1 dB` low-shelf boost below `630 Hz`, `-0.5 dB` high-shelf attenuation above `2300 Hz`, and a darker `2.0 kHz` 2nd-order Butterworth output low-pass filter.

Decompiled source: [Church.c](../../../Components/Effects/Decompiled/REVB/Church.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[2]` | `Church` | 14144 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004A775` | `0x0004A965` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | 50/50 linear-knee dry/wet crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Pre Delay** | `knob[1] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | Sets pre-delay base offset (`0 .. 4410` samples = `0 .. 100 ms`) on top of the `50 ms ± 0.75 ms` modulated offset (`50 .. 150 ms` total) |
| `knob[2]` | **Decay** | `0.4f + pow0_5[knob[2]] * 0.55f` (`0.40 .. 0.95`) | Scales the 4x4 orthogonal FDN feedback matrix (`g = decay * 0.7071f`), controlling cathedral tail length |
| `knob[3]` | **Trail** | `(float)knob[3]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail over unity dry audio when `moduleSwitch == 0`; clears all buffers once when OFF |

Fixed internal modulation parameters set in `Church_process`:
- **Modulation Rate**: `1.0f` Hz sine LFO
- **Modulation Depth**: `0.15f` (`mod_amp = 0.015f`, yielding `±1.5%` of `2205` samples = `±33.075` samples = `±0.75 ms`)

## DSP Signal Flow & Algorithm

```text
in_L ──┬──────────────────────────────────────────────────────────────────────────► [Mix Crossfade] ──► out_L
       │                                                                                 ▲
       ▼                                                                                 │
   0.5*(L+R) ─┬────────────────────────────► (+) ──► [* 0.5] ──► [* 0.3]                 │
       ▲      │                               ▲                      │                   │
       │      └─► [Mod Pre-Delay: 50..150ms] ─┘                      │                   │
in_R ──┼──────────────────▲──────────────────────────────────────────│───────────────────┼──► [Mix] ──► out_R
       │           [1 Hz Sine LFO]                                   ▼                   │      ▲
       │                                      ┌──────────────────────────────────────┐   │      │
       │                                      │ 4x4 Orthogonal FDN Matrix            │   │      │
       │                                      │   (g = decay * 0.7071, 0.40..0.95)   │   │      │
       │                                      │ ─► [clip ±1.7] ─► 4 Delay Lines      │   │      │
       │                                      │    (2187, 2401, 3125, 4096 samples)  │   │      │
       │                                      │ ─► 4x 2-Band Shelving Biquad         │   │      │
       │                                      │    (Lo:+0.1dB@630Hz, Hi:-0.5dB@2.3k) │   │      │
       │                                      └──────────┬──────────────────┬────────┘   │      │
       │                                                 │ (y0 + y2)*0.9    │ (y1 + y3)  │      │
       │                                                 ▼                  ▼            │      │
       │                                      [2.0 kHz RBJ LPF L] [2.0 kHz RBJ LPF R]    │      │
       │                                                 │                  │            │      │
       │                                                 └──────────────────┼────────────┘      │
       │                                                                    └───────────────────┘
       └────────────────────────────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Mono Sum & Modulated Pre-Delay Chorus**
   - Stereo input is summed to mono: `mono_in = (in_L + in_R) * 0.5f`.
   - A `1.0 Hz` sine LFO advances over a 2048-point SDRAM sine table (`s_sine_table`) with linear interpolation:
     `s_lfo_phase += (1.0f * 2048.0f) / 44100.0f` (wrapped modulo `2048.0f`).
   - Total pre-delay length in samples is `delay_samples = s_predelay_cur * 4410.0f + (1.0f - 0.015f * lfo) * 2205.0f`, spanning `2205.0 .. 6615.0` samples (`50.0 .. 150.0 ms`) with `±33.075` samples (`±0.75 ms`) of modulation inside a 9000-sample (`204.08 ms`) circular SDRAM buffer with linear fractional interpolation.
   - The pre-delayed signal is averaged 50/50 with the dry mono input (`tank_in = (mono_in + predelay_out) * 0.5f`).

2. **4-Channel Orthogonal FDN Tank**
   - `tank_in` is scaled by `0.3f` and injected equally into all 4 FDN channels.
   - Feedback mixing uses the scaled 4x4 orthogonal matrix `M = (decay * 0.7071f) * A`:
     ```text
           [  0   1   1   0 ]
       A = [ -1   0   0  -1 ]
           [  1   0   0  -1 ]
           [  0   1  -1   0 ]
     ```
     The matrix is updated whenever `s_decay_cur != s_decay_target`.
   - Each channel calls `church_fdn_delay_line` (`0x0004B310`): hard-clips input to `[-1.7f, +1.7f]` and reads from a 4100-float circular SDRAM buffer using mutually coprime power-of-prime delay lengths:
     - Ch 0: `2187` (`3^7`, `49.59 ms`)
     - Ch 1: `2401` (`7^4`, `54.44 ms`)
     - Ch 2: `3125` (`5^5`, `70.86 ms`)
     - Ch 3: `4096` (`2^12`, `92.88 ms`)

3. **In-Loop 2-Band Shelving Damping Biquad**
   - Every FDN channel passes through an identical Direct Form I 2-band shelving biquad (designed once in `Church_init`) before feeding back into the 4x4 matrix:
     - High shelf gain `g_hi = 10^(-0.5 / 20) = 10^-0.025 = 0.944061` (`-0.5 dB`), `k_hi = tan(0.1638472f)` (`f_hi = 2300 Hz`).
     - Low shelf gain `g_lo = 10^(+0.1 / 20) = 10^+0.005 = 1.011579` (`+0.1 dB`), `k_lo = tan(0.04487989f)` (`f_lo = 630 Hz`).
     - Cascaded 1st-order shelf synthesis (`p = 2/(g+1)`, `z = 2/(1/g+1)`, `a0 = (k_hi + p_hi) * (1 + k_lo * p_lo)`):
       - `b0 = -0.869969`, `b1 = 1.569145`, `b2 = -0.675230`
       - `a1 = -1.637604`, `a2 = 0.661276`
   - Because `max_decay * g_lo = 0.95 * 1.01158 = 0.961 < 1.0`, the loop remains strictly stable while lending warm low-end weight to the long cathedral decay.

4. **Stereo Tap Summing & 2000 Hz Output LPF**
   - Left wet tap: `wet_L_in = (s_fdn_out[0] + s_fdn_out[2]) * 0.9f` (fixed `0.9f` left-channel balance trim).
   - Right wet tap: `wet_R_in = s_fdn_out[1] + s_fdn_out[3]`.
   - Both channels pass through a fixed 2nd-order RBJ Butterworth low-pass filter (`fc = 2000 Hz`, `w0 = 0.2849517f`, `alpha = sin(w0) / 1.414f`, `Q = 0.707`):
     - `b0 = b2 = (1 - cos(w0)) * 0.5 = 0.020162`, `b1 = 1 - cos(w0) = 0.040325`
     - `a0 = 1 + alpha = 1.198806`, `a1 = -2 * cos(w0) = -1.919350`, `a2 = 1 - alpha = 0.801194`

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_predelay_cur` and `s_mix_cur` are smoothed per sample by `(target - cur) * 0.00022676f` (`~100 ms` time constant).
   - **Active (`moduleSwitch != 0`)**:
     - `mix < 0.5`: `out = in + 2 * mix * wet`
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * in`
   - **Bypass + Trail ON (`moduleSwitch == 0 && s_trail_cur == 1.0f`)**: Pre-delay is skipped and `0.0f` is injected into the FDN so the existing reverb tail decays naturally over unity dry signal (`in + min(2 * mix, 1.0) * wet`).
   - **Bypass + Trail OFF (`moduleSwitch == 0 && s_trail_cur == 0.0f`)**: Hard dry bypass; calls `church_reset_state()` once (guarded by `s_cleared`) to zero all delay buffers and filter histories.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1f` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 404 bytes `0x000..0x193`)**:
  - `+0x00`: `s_cleared` flag.
  - `+0x04..+0x28`: Parameters (`s_predelay_target/cur`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_trail_target/cur`).
  - `+0x2C..+0x34`: `s_lfo_phase`, `s_predelay_wr`, `s_predelay_rd`.
  - `+0x38..+0x3F`: `s_damp_a[2]`.
  - `+0x40..+0x8F`: 4-channel FDN indices, taps, and `s_fdn_out[4]`.
  - `+0x90..+0xCF`: `s_fdn_mat[4][4]` (16 floats).
  - `+0xD0..+0xDF`: `s_fdn_delay_len[4]` (`2187, 2401, 3125, 4096`).
  - `+0xE0..+0xEB`: `s_damp_b[3]`.
  - `+0xEC..+0x14B`: 4x damping biquad states (`x[3], y[3]` per channel).
  - `+0x14C..+0x163`: Output 2.0 kHz LPF coefficients (`b[3], a[3]`).
  - `+0x164..+0x193`: Stereo L/R output LPF states (`x[3], y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `0x80720000` (`+0x0000`): 2048-point sine LUT (`8192` B; init writes indices `0..2048` where entry 2048 overlaps `+0x2000` before `memset`, and runtime wraps indices via `& 2047`).
  - `0x80722000` (`+0x2000`): Pre-delay circular buffer, `9000` floats (`36,000` B).
  - `0x8072ACA0` (`+0xACA0`): 4-channel FDN delay buffers, `4 x 4100` floats (`65,600` B).
- **Shared `global.c` Tables & Constants**:
  - `pow0_5[256]` (embedded at `0x0004C044`): Square-root taper curve for `Decay`.
  - `d255` (`0x0004C444`, `1.0f / 255.0f = 0.003921569f`).
