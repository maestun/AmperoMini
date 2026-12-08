# Slapback

**Slapback** is a vintage rockabilly/tape short slapback echo covering `20 ms` to `300 ms` (no tempo sync). Each channel passes through a fixed ~0.66 ms (`29`-sample) DTCM pre-delay into a `300 ms` SDRAM circular delay line. On the output, the Left delay tap passes through two cascaded `2 kHz` 2nd-order Butterworth low-pass filters: the 1st-stage (2nd-order) filtered output feeds the Left wet channel, while the 2nd-stage (4th-order, darker & phase-shifted) filtered output with a `1.3×` (`+2.28 dB`) boost feeds the Right wet channel, creating subtle pseudo-stereo width from the slapback repeat.

Decompiled source: [Slapback.c](../../../Components/Effects/Decompiled/DLY/Slapback.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base (`DLY_RAM`) | SDRAM Base (`DLY_SDRAM`) | `init` Addr | `process` Addr |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| `DLY[9]` | `Slapback` | 2,380 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000455A5` | `0x00045701` |

## Parameters (Knobs)

| Index | MCU Name | Raw Range | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :---: | :--- | :--- |
| `knob[0]` | **Mix** | `0..255` | `mix = knob[0] * (1.0f / 255.0f)` (`0.0..1.0`), ramped via `(target - cur) * 0.00022676f`. | Wet level added to unity dry (`L: +filt1*mix`, `R: +1.3*filt2*mix`). |
| `knob[1]` | **Feedback** | `0..255` | `fb = knob[1] * (1.0f / 255.0f)` (`0.0..1.0`), ramped via `(target - cur) * 0.00022676f`. | Delay feedback gain (`in = dry + fb_out * cur_feedback`). |
| `knob[2]` | **Time** | `20..300` ms | `samples = (int)knob[2] * 44.1f`, clamped to `[882, 13230]` samples (`20..300 ms`). Ramped via `(target - cur) * 0.00022676f`. | Main slapback delay time (in addition to the fixed 29-sample DTCM pre-delay). |
| `knob[3]` | **Trail** | `0..1` | `0.0f` = Clear buffers on bypass, `1.0f` = Trails ON | Selects whether slapback repeats ring out when bypassed. |

## DSP Signal Flow & Algorithm

```
dry_L ──┬──►(+)──►(* cur_fade)──►[Pre-Delay 29 smps (DTCM)]──►[Main Delay 20..300 ms (SDRAM)]──┬──►[LPF1 2kHz]──┬──►(* cur_mix)──────────►(+)──► out_L
        │    ▲                                                                                 │                │                           ▲
        │    └──────────────────────────────────(* cur_feedback)───────────────────────────────┘                ▼                           │
        │                                                                                                  [LPF2 2kHz]                      │
        │                                                                                                       │                           │
        │                                                                                                (* cur_mix * 1.3)                  │
        │                                                                                                       │                           │
dry_R ──┼──►(+)──►(* cur_fade)──►[Pre-Delay 29 smps (DTCM)]──►[Main Delay 20..300 ms (SDRAM)]──┐                ▼                           │
        │    ▲                                                                                 │   (dry_R)───►(+)───────────────────────────┼──► out_R
        │    └──────────────────────────────────(* cur_feedback)───────────────────────────────┘                                            │
        └───────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘
                                  (Note: ch1 delay runs & maintains fb_out[1], but wet output taps only ch0 -> LPF1 / LPF2)
```

1. **Pre-Delay + Main Fractional Delay (`sub_00045B50`)**:
   - Input is multiplied by `cur_fade` (slewed `0.0 → 1.0` at `0.0005`/sample, ~45.4 ms) with no hard-clip stage.
   - Enters an `80`-sample DTCM ring buffer (`pre_buf[ch][80]`) read `30` indices behind the post-incremented write pointer (effective fixed pre-delay of `29` samples ≈ `0.66 ms`).
   - Then enters the `13,230`-sample (`300 ms`) SDRAM circular buffer (`main_buf[ch][13230]`), read at `cur_delay_samples` with linear fractional interpolation (`s1 * frac + s0 * (1 - frac)`), and stored into `fb_out[ch]` for feedback.
2. **Asymmetric Cascaded 2 kHz Butterworth Low-Pass Network (Pseudo-Stereo Width)**:
   - Both stages use identical Direct Form I 2nd-order Butterworth LPF coefficients (`fc = 2000 Hz`, `Q = 0.7070` at `44.1 kHz`):
     - `b0 = b2 = 0.01681873`, `b1 = 0.03363746`, `a1 = -1.601052`, `a2 = 0.6683272` (unity DC gain).
   - **Stage 1** filters `dly_L` → `filt1` (12 dB/oct roll-off) and mixes onto **Left**: `out_L = dry_L + filt1 * cur_mix`.
   - **Stage 2** filters `filt1` → `filt2` (cascaded 24 dB/oct roll-off with additional phase shift) and mixes onto **Right** with a `1.3×` (`+2.28 dB`) boost to compensate for extra attenuation: `out_R = dry_R + filt2 * cur_mix * 1.3f`.
   - Note that while channel 1's delay line is clocked each sample (updating `fb_out[1]`), its output is discarded and only `dly_L` drives the stereo wet filter cascade.
3. **Bypass & Trail Behavior**:
   - **Active (`*moduleSwitch != 0`)**: Injects `dry + fb_out * cur_feedback` into the delay lines, clears `is_cleared = 0`, and mixes wet L/R onto dry L/R.
   - **Bypassed + Trail ON (`trail == 1.0f`)**: Injects only `fb_out * cur_feedback` (no dry) while continuing to filter and mix decaying repeats onto dry L/R.
   - **Bypassed + Trail OFF (`trail == 0.0f`)**: Passes `dry_L/R` straight through; on the first bypassed sample (`is_cleared == 0`), zeroes both DTCM `pre_buf` (`640` bytes) and SDRAM `main_buf` (`105,840` bytes), resets indices/feedback taps, sets `cur_fade = 0.0f`, and sets `is_cleared = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz`.
- **DTCM (`DLY_RAM = 0x20020800`, 792 bytes used)**:
  - `+0x00`: `is_cleared` (`uint8_t`)
  - `+0x04..+0x2F`: parameter & smoothing floats (`delay`, `time`, `mix`, `feedback`, `trail`, `fade`)
  - `+0x30..+0x57`: `pre_rd_idx[2]`, `pre_wr_idx[2]`, `main_rd_idx[2]`, `main_wr_idx[2]`, `fb_out[2]`
  - `+0x58..+0x67`: 4 unused floats initialized to `{1.0f, -1.0f, 0.0f, 1.0f}`
  - `+0x68..+0x2E7`: `pre_buf[2][80]` (`640` bytes = `0x280`)
  - `+0x2E8..+0x317`: `lpf1_x[3]`, `lpf1_y[3]`, `lpf2_x[3]`, `lpf2_y[3]` (`48` bytes)
- **SDRAM (`DLY_SDRAM = 0x80420000`, 105,840 bytes = `0x00019D70`)**:
  - `s_sb_main_buf[2][13230]` (`52,920` bytes per channel).
- **Key Constants**: `d255 = 0.003921569f` (`PLUGIN+0x8A4`), `param_step = 0.00022676f`, `fade_step = 0.0005f`, `right_wet_gain = 1.3f`, LPF `2000 Hz` `Q = 0.707`.
- **Shared `global.c` Tables**: None (`{}`).
