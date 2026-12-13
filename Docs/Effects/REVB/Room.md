# Room

Room is a tight, natural-sounding stereo acoustic room reverb built on a 1.0 Hz LFO-modulated pre-delay chorus feeding a 4-channel orthogonal Feedback Delay Network (FDN). Compared to the larger Hall and Church spaces, Room uses shorter coprime delay lines (`31.0–70.9 ms`), stronger in-loop low- and high-frequency shelving attenuation (`-1.0 dB` at both `327 Hz` and `1761 Hz`), a brighter `5.0 kHz` output low-pass filter, and unity L/R stereo tap summing without left-channel attenuation.

Decompiled source: [Room.c](../../../Components/Effects/Decompiled/REVB/Room.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[0]` | `Room` | 14104 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004A775` | `0x0004A959` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | 50/50 linear-knee dry/wet crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Pre Delay** | `knob[1] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | Sets pre-delay base offset (`0 .. 4410` samples = `0 .. 100 ms`) on top of the `50 ms ± 0.75 ms` modulated offset (`50 .. 150 ms` total) |
| `knob[2]` | **Decay** | `pow0_5[knob[2]] * 0.75f` (`0.00 .. 0.75`) | Scales the 4x4 orthogonal FDN feedback matrix (`g = decay * 0.7071f`), controlling room tail decay |
| `knob[3]` | **Trail** | `(float)knob[3]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail over unity dry audio when `moduleSwitch == 0`; clears all buffers once when OFF |

Fixed internal modulation parameters set in `Room_process`:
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
       │                                      │   (g = decay * 0.7071, 0.00..0.75)   │   │      │
       │                                      │ ─► [clip ±1.7] ─► 4 Delay Lines      │   │      │
       │                                      │    (1369, 1849, 3125, 2809 samples)  │   │      │
       │                                      │ ─► 4x 2-Band Shelving Biquad         │   │      │
       │                                      │    (Lo:-1dB@327Hz, Hi:-1dB@1761Hz)   │   │      │
       │                                      └──────────┬──────────────────┬────────┘   │      │
       │                                                 │ (y0 + y2)        │ (y1 + y3)  │      │
       │                                                 ▼                  ▼            │      │
       │                                       [5 kHz RBJ LPF L]  [5 kHz RBJ LPF R]      │      │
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
   - The pre-delayed signal is averaged 50/50 with the dry mono input (`tank_in = (mono_in + predelay_out) * 0.5f`) to thicken early reflections before entering the reverb tank.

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
   - Each channel calls `room_fdn_delay_line` (`0x0004B2E8`): hard-clips input to `[-1.7f, +1.7f]` and reads from a 3200-float circular SDRAM buffer using mutually coprime power-of-prime delay lengths:
     - Ch 0: `1369` (`37^2`, `31.04 ms`)
     - Ch 1: `1849` (`43^2`, `41.93 ms`)
     - Ch 2: `3125` (`5^5`, `70.86 ms`)
     - Ch 3: `2809` (`53^2`, `63.70 ms`)

3. **In-Loop 2-Band Shelving Damping Biquad**
   - Every FDN channel passes through an identical Direct Form I 2-band shelving biquad (designed once in `Room_init`) before feeding back into the 4x4 matrix:
     - High shelf gain `g_hi = 10^(-1.0 / 20) = 10^-0.05 = 0.891251` (`-1.0 dB`), `k_hi = tan(0.12545f)` (`f_hi = 1761 Hz`).
     - Low shelf gain `g_lo = 10^(-1.0 / 20) = 10^-0.05 = 0.891251` (`-1.0 dB`), `k_lo = tan(0.0232948f)` (`f_lo = 327 Hz`).
     - Cascaded 1st-order shelf synthesis (`p = 2/(g+1)`, `z = 2/(1/g+1)`, `a0 = (k_hi + p_hi) * (1 + k_lo * p_lo)`):
       - `b0 = -0.861779`, `b1 = 1.558850`, `b2 = -0.687937`
       - `a1 = -1.738810`, `a2 = 0.749059`
   - Attenuating both low (`327 Hz`) and high (`1761 Hz`) frequencies on every pass prevents bass mud and excessive brightness in small-room reflections.

4. **Stereo Tap Summing & 5000 Hz Output LPF**
   - Left wet tap: `wet_L_in = s_fdn_out[0] + s_fdn_out[2]`.
   - Right wet tap: `wet_R_in = s_fdn_out[1] + s_fdn_out[3]`.
   - Both channels pass through a fixed 2nd-order RBJ Butterworth low-pass filter (`fc = 5000 Hz`, `w0 = 0.7123793f`, `alpha = sin(w0) / 1.414f`, `Q = 0.707`):
     - `b0 = b2 = (1 - cos(w0)) * 0.5 = 0.121596`, `b1 = 1 - cos(w0) = 0.243191`
     - `a0 = 1 + alpha = 1.462260`, `a1 = -2 * cos(w0) = -1.513618`, `a2 = 1 - alpha = 0.537740`

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_predelay_cur` and `s_mix_cur` are smoothed per sample by `(target - cur) * 0.00022676f` (`~100 ms` time constant).
   - **Active (`moduleSwitch != 0`)**:
     - `mix < 0.5`: `out = in + 2 * mix * wet`
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * in`
   - **Bypass + Trail ON (`moduleSwitch == 0 && s_trail_cur == 1.0f`)**: Pre-delay is skipped and `0.0f` is injected into the FDN so the existing reverb tail decays naturally over unity dry signal (`in + min(2 * mix, 1.0) * wet`).
   - **Bypass + Trail OFF (`moduleSwitch == 0 && s_trail_cur == 0.0f`)**: Hard dry bypass; calls `room_reset_state()` once (guarded by `s_cleared`) to zero all delay buffers and filter histories.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1f` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 404 bytes `0x000..0x193`)**:
  - `+0x00`: `s_cleared` flag.
  - `+0x04..+0x28`: Parameters (`s_predelay_target/cur`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_trail_target/cur`).
  - `+0x2C..+0x34`: `s_lfo_phase`, `s_predelay_wr`, `s_predelay_rd`.
  - `+0x38..+0x3F`: `s_damp_a[2]`.
  - `+0x40..+0x8F`: 4-channel FDN indices, taps, and `s_fdn_out[4]`.
  - `+0x90..+0xCF`: `s_fdn_mat[4][4]` (16 floats).
  - `+0xD0..+0xDF`: `s_fdn_delay_len[4]` (`1369, 1849, 3125, 2809`).
  - `+0xE0..+0xEB`: `s_damp_b[3]`.
  - `+0xEC..+0x14B`: 4x damping biquad states (`x[3], y[3]` per channel).
  - `+0x14C..+0x163`: Output 5 kHz LPF coefficients (`b[3], a[3]`).
  - `+0x164..+0x193`: Stereo L/R output LPF states (`x[3], y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `0x80720000` (`+0x0000`): 2048-point sine LUT (`8192` B; init writes indices `0..2048` where entry 2048 overlaps `+0x2000` before `memset`, and runtime wraps indices via `& 2047`).
  - `0x80722000` (`+0x2000`): Pre-delay circular buffer, `9000` floats (`36,000` B).
  - `0x8072ACA0` (`+0xACA0`): 4-channel FDN delay buffers, `4 x 3200` floats (`51,200` B).
- **Shared `global.c` Tables & Constants**:
  - `pow0_5[256]` (embedded at `0x0004C018`): Square-root taper curve for `Decay`.
  - `d255` (`0x0004C418`, `1.0f / 255.0f = 0.003921569f`).
