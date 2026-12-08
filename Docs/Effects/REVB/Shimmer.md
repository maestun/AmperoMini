# Shimmer

Shimmer is an octave-up ambient shimmer reverb that couples a stereo dual-tap `+12` semitone granular pitch shifter in a regenerative feedback loop around a modulated pre-delay chorus and a 4-channel orthogonal Feedback Delay Network (FDN). The post-FDN stereo output passes through a user-tunable 2-band shelving filter (`Lo End` at `250.0 Hz`, `Hi End` at `3000.0 Hz`) before feeding back into the pitch shifter alongside the dry input, producing cascading harmonic overtones as the reverb tail decays.

Decompiled source: [Shimmer.c](../../../Components/Effects/Decompiled/REVB/Shimmer.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[9]` | `Shimmer` | 20160 B | `0x00049000` | `0x20021800` | `0x80720000` | `0x0004B14D` | `0x0004B1F5` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `knob[0] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | 50/50 constant-boost wet/dry crossfade (`0.0`: 100% dry, `0.5`: 100% dry + 100% wet, `1.0`: 100% wet) |
| `knob[1]` | **Pre Delay** | `knob[1] * d255` (`0.0 .. 1.0`), smoothed (`k = 0.00022676` / sample) | Sets base pre-delay (`0.0 .. 100.0 ms`, added to `50.0 +/- 2.5 ms` modulated delay for `50.0 .. 150.0 ms` total) |
| `knob[2]` | **Decay** | `0.5f + pow0_5[knob[2]] * 0.45f` (`0.50 .. 0.95`) | Scales the 4x4 orthogonal FDN feedback matrix (`g = decay * 0.7071f`), controlling reverb tail and shimmer regeneration |
| `knob[3]` | **Lo End** | `s_lo_end = 1.0f - knob[3] * d255` (`1.0 .. 0.0`) | Controls post-FDN low-shelf gain at `250.0 Hz`: `-3.0 - 6.0 * s_lo_end` dB (`-9.0 dB` @ `knob=0` to `-3.0 dB` @ `knob=255`) |
| `knob[4]` | **Hi End** | `s_hi_end = 1.0f - knob[4] * d255` (`1.0 .. 0.0`) | Controls post-FDN high-shelf gain at `3000.0 Hz`: `-3.0 - 6.0 * s_hi_end` dB (`-9.0 dB` @ `knob=0` to `-3.0 dB` @ `knob=255`) |
| `knob[5]` | **Trail** | `(float)knob[5]` (`0.0` = OFF, `1.0` = ON) | Preserves the decaying FDN reverb tail on top of unity dry audio when `moduleSwitch == 0`; resets reverb + pitch shifter once when OFF |

Fixed internal voicing parameters set in `Shimmer_process`:
- **Pitch Shift**: `+12.0f` semitones (exact `+1` octave up)
- **Modulation Rate**: `1.0f` Hz sine LFO
- **Modulation Depth**: `0.5f` (`+/- 5%` of `2205` samples = `+/- 110.25` samples = `+/- 2.5 ms`)

## DSP Signal Flow & Algorithm

```text
in_L ──┬───────────────────────► [* 0.6] ──► (+) ──┐
       │                                      ▲    │
       ▼                                      │    ▼
   (+) ──► [Pitch Shift +12st L] ──► [* 0.4] ─┘  0.5*(L+R) ─┬─────────────► (+) ──► [* 0.5] ──► [* 0.3]
    ▲                                                ▲      │                ▲                     │
    │                                                │      └►[Mod Pre-Delay]┘                     │
    │  ┌───────────────────────────────────────┐     │              ▲                              │
    │  │                                       │     │        [1 Hz Sine LFO]                      ▼
in_R ─┼┼───┬───────────────────► [* 0.6] ──► (+) ────┘                              ┌──────────────────────────┐
    │ ││   │                                  ▲                                     │ 4x4 Orthogonal FDN Tank  │
    │ ││   ▼                                  │                                     │  (g=decay*0.7071, ±1.7)  │
    │ │└─►(+) ► [Pitch Shift +12st R] ► [*0.4]┘                                     │  (2048, 2187, 2401, 3125)│
    │ │    ▲                                                                        └───────┬──────────┬───────┘
    │ │    │                                                                        (d0+d2) │          │ (d1+d3)
    │ │    │                                                                                ▼          ▼
    │ │    │                                                                         [2-Band Shelf L & R]
    │ │    │                                                                         (250 Hz / 3000 Hz)
    │ │    │                                                                                │          │
    │ │    └─────────────────────── s_shimmer_fb[1] ────────────────────────────────────────┼──────────┼──► [Mix] ─► out_R
    └─┴──────────────────────────── s_shimmer_fb[0] ────────────────────────────────────────┴► [* 0.8] ──► [Mix] ─► out_L
```

### Stage-by-Stage Breakdown

1. **Stereo Dual-Tap `+12` Semitone Pitch Shifter (`shimmer_pitch_shift`, `0x0004BC48`)**
   - Each channel sums the dry input with the previous sample's post-shelf reverb output (`in_L + s_shimmer_fb[0]`, `in_R + s_shimmer_fb[1]`) and writes it into a `4096`-sample circular SDRAM buffer (`REVB_SDRAM+0x0000` for L, `+0x4000` for R).
   - Pitch ratio `2^(12 / 12) = 2.0`, so tap phase increment is `(1.0 - 2.0) * 256.0 = -256.0` per sample in `2^20` (`1048576`) phase units.
   - Two read taps per channel start `180°` apart (`0` and `524288`):
     - Read delay in samples is `p >> 8` (`0 .. 4095`) with 8-bit fractional linear interpolation (`(p & 0xFF) / 256.0f`).
     - Each tap is multiplied by a Q15 half-sine window from `s_pitch_win[513]` (`PLUGIN+0x42F8`) via `win_pos = p >> 5`, `win_idx = win_pos >> 7`, `win_frac = win_pos & 127`.
   - The windowed sum is scaled by `1.5f / 32768.0f` (`1.5f * 3.051758e-05f`) and smoothed by a 1st-order `12 kHz` bilinear LPF (`b0 = b1 = 0.5347844f`, `a1 = 0.06956889f`).

2. **Shimmer Input Blend & Modulated Pre-Delay Chorus**
   - Pitch-shifted audio is blended 60/40 with the dry stereo input (`0.6f * in + 0.4f * pitch_out`), then summed to mono: `mono_in = 0.5f * (blend_L + blend_R)`.
   - A 1.0 Hz sine LFO advances over a 2048-point SDRAM sine table (`s_sine_table` at `REVB_SDRAM+0x8000`) with linear interpolation.
   - Smoothed pre-delay (`s_pre_delay_cur * 4410.0f`) plus modulated delay (`(1.0f - 0.05f * lfo_val) * 2205.0f`) yields `47.5 .. 152.5 ms` inside a 9000-sample circular SDRAM buffer (`REVB_SDRAM+0xA000`).
   - Pre-delayed signal is averaged 50/50 with `mono_in`: `fdn_in = 0.5f * (pre_out + mono_in)`.

3. **4-Channel Orthogonal FDN Tank**
   - `fdn_in` is scaled by `0.3f` and injected equally into all 4 FDN channels.
   - Feedback mixing uses the scaled 4x4 orthogonal matrix `M = (decay * 0.7071f) * A`:
     ```text
           [  0   1   1   0 ]
       A = [ -1   0   0  -1 ]
           [  1   0   0  -1 ]
           [  0   1  -1   0 ]
     ```
   - Each channel calls `shimmer_fdn_delay_line` (`0x0004BAB4`): hard-clips input to `[-1.7f, +1.7f]` and reads from a 3200-float circular SDRAM buffer (`REVB_SDRAM+0x12CA0`) using mutually prime delay lengths `2048, 2187, 2401, 3125` samples.
   - Unlike Oceandeep and Sweet Space, Shimmer has **no** shelving filter inside the FDN feedback loop and **no** fixed RBJ output LPF.

4. **Post-FDN Stereo 2-Band Shelving Filter & Shimmer Feedback**
   - Stereo taps `d0 + d2` (L) and `d1 + d3` (R) pass through a shared 2-band shelving biquad (`shimmer_update_shelf`, `0x0004B97C`) recomputed whenever `s_lo_end_cur` or `s_hi_end_cur` changes:
     - High shelf gain: `hi_db = -3.0f - 6.0f * s_hi_end_cur` (`-9.0 .. -3.0 dB`), `fH = 3000.0 Hz` (`wH = sin(0.4274276f)`).
     - Low shelf gain: `lo_db = -3.0f - 6.0f * s_lo_end_cur` (`-9.0 .. -3.0 dB`), `fL = 250.0 Hz` (`wL = sin(0.03561896f)`).
   - The post-shelf L and R outputs are stored into `s_shimmer_fb[0]` and `s_shimmer_fb[1]` for injection into the pitch shifter on the next sample (`wet_L = shelf_L * 0.8f`, `wet_R = shelf_R`).

5. **Wet/Dry Mix & Bypass/Trail Behavior**
   - `s_pre_delay_cur` and `s_mix_cur` are smoothed per sample by `(target - cur) * 0.00022676f` (100 ms time constant).
   - **Active (`moduleSwitch != 0`)**:
     - `mix < 0.5`: `out = in + 2 * mix * wet`
     - `mix >= 0.5`: `out = wet + 2 * (1 - mix) * in`
   - **Bypass + Trail ON (`moduleSwitch == 0 && trail == 1`)**: Pitch shifter and pre-delay are bypassed and `0.0f` is injected into the FDN so the existing reverb tail decays naturally through the post-FDN shelf filter. Output always preserves unity dry signal (`in + min(2 * mix, 1.0) * wet`).
   - **Bypass + Trail OFF (`moduleSwitch == 0 && trail == 0`)**: True dry pass-through; calls `shimmer_reset_buffers()` once (guarded by `s_cleared`), zeroing the pitch shifter, pre-delay, FDN buffers, and filter states.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`44.1f` samples/ms).
- **DTCM (`REVB_RAM`, base `0x20021800`, 420 bytes `0x000..0x1A3`)**:
  - `+0x00..+0x01`: `s_cleared`, `s_trail_flag`.
  - `+0x04..+0x0B`: `s_pitch_buf_len` (`4096`), `s_pitch_lpf_a1` (`0.06956889f`).
  - `+0x0C..+0x43`: Parameters (`s_pre_delay_target/cur`, `s_decay_target/cur`, `s_mix_target/cur`, `s_mod_rate`, `s_mod_depth`, `s_lo_end_target/cur`, `s_hi_end_target/cur`, `s_trail_target/cur`).
  - `+0x44..+0x4F`: `s_lfo_phase`, `s_pre_write_idx`, `s_pre_read_idx`.
  - `+0x50..+0x57`: `s_shimmer_fb[2]` (L/R post-shelf feedback).
  - `+0x58..+0x77`: `s_pitch_rd_idx[2]`, `s_pitch_wr_idx[2]`, `s_pitch_step`, `s_pitch_lpf_b[2]`.
  - `+0x78..+0x7F`: `s_shelf_a[2]`.
  - `+0x80..+0xC7`: `s_pitch_3tap_phase[2][3]` (init-only), `s_pitch_tap_phase[2][2]`, `s_pitch_lpf_x[2][2]`, `s_pitch_lpf_y[2][2]`.
  - `+0xC8..+0x117`: 4-channel FDN indices, taps, and `s_fdn_out[4]`.
  - `+0x118..+0x157`: `s_fdn_mat[4][4]` (16 floats).
  - `+0x158..+0x167`: `s_fdn_delay_len[4]` (`2048, 2187, 2401, 3125`).
  - `+0x168..+0x173`: `s_shelf_b[3]`.
  - `+0x174..+0x1A3`: Post-FDN stereo L/R shelving filter states (`x[3], y[3]` per channel).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`)**:
  - `+0x0000..+0x7FFF` (`32768` B): 2 x 4096-sample stereo pitch-shifter delay buffers (`s_pitch_buf`).
  - `+0x8000..+0xA003` (`8196` B): 2049-point sine LUT (`s_sine_table`).
  - `+0xA000..+0x12C9F` (`36000` B): 9000-sample modulated pre-delay circular buffer (`s_pre_delay_buf`).
  - `+0x12CA0..+0x1F49F` (`51200` B): 4 x 3200-sample FDN delay buffers (`s_fdn_buf`).
- **Shared `global.c` & Plugin `.rodata` Tables**:
  - `pow0_5[256]` (embedded at `0x0004CEEC`): square-root taper curve for `Decay`.
  - `d255` (`0x0004D2EC`, `1.0f / 255.0f = 0.003921569f`): linear 8-bit knob normalization.
  - `s_pitch_win[513]` (`0x0004D2F8`): Q15 512-period sine window LUT (`[0..256]` used for dual-tap pitch-shift crossfading).
