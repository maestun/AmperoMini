# Backmask

**Backmask** is a true-stereo reverse delay ("backmasking") effect with up to 2.0 seconds of delay time, tap-tempo synchronization, and clickless bypass/trail crossfading. Each stereo channel records continuously into a circular SDRAM buffer while reading backwards in delay-length chunks smoothed by a 128-sample trapezoidal de-click envelope. Uniquely, feedback is tapped from a **forward** delay head rather than the reversed output, ensuring that repeats decay rhythmically at the delay time without double-reversing.

Decompiled source: [Backmask.c](../../../Components/Effects/Decompiled/DLY/Backmask.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base (`DLY_RAM`) | SDRAM Base (`DLY_SDRAM`) | `init` Addr | `process` Addr |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| `DLY[6]` | `Backmask` | 2,240 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000455A5` | `0x00045669` |

## Parameters (Knobs)

| Index | MCU Name | Raw Range | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :---: | :--- | :--- |
| `knob[0]` | **Mix** | `0..255` | `mix = knob[0] * (1.0f / 255.0f)` (`0.0..1.0`); forced to `0.0f` when bypassed with `Trail == 0`. Slewed at `±0.0005f`/sample. | Quadratic wet/dry crossfade (`0.0` = 100% dry, `0.5` = 100% dry + 100% wet, `1.0` = 100% wet / kill-dry). |
| `knob[1]` | **Feedback** | `0..255` | `fb = knob[1] * (1.0f / 255.0f)` (`0.0..1.0`). Slewed at `±0.0005f`/sample. | Gain of forward-delay feedback tap recirculated into the buffer. |
| `knob[2]` | **Time** | ms (`20..2000`) or `0..10` | If `Sync == 0`: `samples = time * 44.1f`<br>If `Sync == 1`: `samples = tapTempo * 44.1f * mult[time]`<br>Clamped to `[882, 88200]` samples (`20..2000 ms`). | Reverse segment length & feedback period. Ramped via `(target - cur) * 0.00022676f` when free-running; jumps immediately when synced. |
| `knob[3]` | **Sync** | `0..1` | `0` = Free ms, `1` = Tap-tempo sync | Selects subdivision lookup against `*tapTempo` (11 subdivisions: `4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`). |
| `knob[4]` | **Trail** | `0..1` | `0` = Fade out tails on bypass, `1` = Keep tails ringing | Controls `target_wet_en = (trail || moduleSwitch) ? 1.0f : 0.0f`. |

## DSP Signal Flow & Algorithm

```
dry_L/R ─┬──►(* cur_in_en)──►(+)──►[Stereo Circular Buffer (SDRAM, 176401 smps/ch)]
         │                    ▲                  │                        │
         │                    │         (Forward tap @ -D)     (Reverse tap, decr by 1)
         │                    │                  │                        ▼
         │                    └─(* fb * wet_en)──┘              [128-smp Trapezoid Window]
         │                                                                │
         │                                                          (* cur_wet_en)
         │                                                                ▼
         ├──►(* cur_in_en)────────────────────────────────────►[Quadratic Mix (m)]──►(* 2*0.5)──►(+)──► out_L/R
         │                                                                                        ▲
         └─────────────────────────────────────────(* (1 - cur_in_en))────────────────────────────┘
```

1. **Dual-Pointer Reverse Delay (`sub_000459AC`)**:
   - **Write**: Writes incoming `in` to `buf[ch][wr]` before advancing `wr` modulo `176,401`.
   - **Forward Feedback Tap**: Computes `fwd_out[ch]` at `wr - d_int` (linearly interpolated with `frac = delay_samples - d_int`). Feeding this forward tap back into the buffer avoids "re-reversing" repeated echoes back into forward audio.
   - **Reverse Playback Tap**: Maintains a per-channel segment counter `rev_counter[ch]` and a decrementing read index `rev_read_idx[ch]`. Whenever `rev_counter[ch] >= d_int`, `rev_read_idx[ch]` resets to `wr - 1` and `rev_counter[ch]` resets to `0`. Each sample reads backwards (`rev_read_idx` decrements by 1 mod `176,401`) with linear fractional interpolation (`r1 * frac + r0 * (1 - frac)`).
   - **Trapezoidal De-Click Window**: To eliminate splice clicks at reverse chunk boundaries, the reversed sample is multiplied by a linear ramp over the first and last `128` samples (`~2.90 ms`):
     - If `rev_counter < 128`: gain = `rev_counter / 128.0f`
     - Else if `d_int - rev_counter - 1 < 128`: gain = `(d_int - rev_counter - 1) / 128.0f`
     - Else: gain = `1.0f`
2. **Quadratic Wet/Dry Crossfade Law**:
   - Let `m = cur_mix`, `dry_en = dry * cur_in_enable`, `wet_en = rev * cur_wet_enable`:
     - For `m < 0.5`: `mixed = dry_en + wet_en * (4 * m^2)` (unity dry, quadratic wet fade-in)
     - For `m >= 0.5`: `mixed = wet_en + dry_en * (4 * (1 - m)^2)` (unity wet, quadratic dry fade-out to full kill-dry at `m = 1.0`)
   - Output adds `dry * (1 - cur_in_enable)` so that when `cur_in_enable` slews to `0`, dry audio always stays at unity gain.
3. **Clickless Bypass & Trail Behavior**:
   - Unlike hard-clearing delays, `Backmask` never calls `memclr` inside `process()`. Instead, it slews `cur_in_enable` (`target = moduleSwitch`) and `cur_wet_enable` (`target = moduleSwitch || trail`) at `±0.0005`/sample (~45.4 ms).
   - When bypassed with **Trail ON**, `cur_in_enable` smoothly drops to `0` (muting new input into the buffer while maintaining full dry pass-through) and `cur_wet_enable` stays `1` so existing repeats keep reversing and decaying.
   - When bypassed with **Trail OFF**, both `cur_wet_enable` and `target_mix` ramp cleanly to `0`, muting both the feedback loop and wet output without clicks.

## Memory & Constants

- **Sample Rate**: `44.1 kHz`.
- **DTCM (`DLY_RAM = 0x20020800`, 92 bytes used)**:
  - `+0x00..+0x03`: `sync_cur`, `sync_init`, `trail_cur`, `trail_init` (`uint8_t`)
  - `+0x04..+0x30`: smoothed parameter floats (`mix`, `feedback`, `time`, `level = 0.5f`, `wet_enable`, `in_enable`, `delay_samples`)
  - `+0x34..+0x5B`: `write_idx[2]`, `fwd_read_idx[2]`, `fwd_out[2]`, `rev_read_idx[2]` (init `-1`), `rev_counter[2]`
- **SDRAM (`DLY_SDRAM = 0x80420000`, 1,411,208 bytes = `0x00158888`)**:
  - `s_bm_delay_buf[2][176401]` (`176,401` floats per channel; max delay clamped to `88,200` samples = `2.0 s`).
- **Key Constants**: `d255 = 0.003921569f` (`PLUGIN+0x824`), `delay_step = 0.00022676f`, `slew_step = 0.0005f`, `fade_samples = 128.0f`.
- **Shared `global.c` Tables**: None (`{}`).
