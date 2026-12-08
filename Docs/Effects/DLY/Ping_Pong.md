# Ping Pong

**Ping Pong** is a stereo alternating ("ping-pong") delay (20 ms to 4.0 s) with tap-tempo synchronization and an in-loop bandpass filter (`400 Hz` HPF + `8.8 kHz` LPF). The left input signal enters a serial two-stage circular delay loop where each stage adds delay `T`: odd echoes (`T, 3T, 5T, ...`) appear on the Left channel and even echoes (`2T, 4T, 6T, ...`) bounce to the Right channel, progressively band-limited on every bounce.

Decompiled source: [Ping_Pong.c](../../../Components/Effects/Decompiled/DLY/Ping_Pong.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base (`DLY_RAM`) | SDRAM Base (`DLY_SDRAM`) | `init` Addr | `process` Addr |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| `DLY[7]` | `PingPong` | 4,372 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x00045A49` | `0x00045C8D` |

## Parameters (Knobs)

| Index | MCU Name | Raw Range | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :---: | :--- | :--- |
| `knob[0]` | **Mix** | `0..255` | `mix = knob[0] * (1.0f / 255.0f)` (`0.0..1.0`), ramped via `(target - cur) * 0.00022676f`. | Wet bounce level added to unity stereo dry (`out_L = dry_L + tap_L * cur_mix`, `out_R = dry_R + tap_R * cur_mix`). |
| `knob[1]` | **Feedback** | `0..255` | `fb = knob[1] * (1.0f / 255.0f)` (`0.0..1.0`), ramped via `(target - cur) * 0.00022676f`. | Cross-feedback gain from the Right bounce (`fb_out[0]`) back into the Left delay input (`ch1`). |
| `knob[2]` | **Time** | ms (`20..4000`) or `0..10` | If `Sync == 0`: `samples = time * 44.1f`<br>If `Sync == 1`: `samples = tapTempo * 44.1f * mult[time]`<br>Clamped to `[882, 176400]` samples (`20..4000 ms`). | Per-bounce delay interval `T`. Smoothly ramped (`0.00022676f` step) when `Sync == 0`; jumps immediately when `Sync == 1`. |
| `knob[3]` | **Sync** | `0..1` | `0.0f` = Free ms, `1.0f` = Tap-tempo sync | Selects 11 musical beat subdivisions against `*tapTempo` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`). |
| `knob[4]` | **Trail** | `0..1` | `0.0f` = Hard clear on bypass, `1.0f` = Trails ON | Controls whether ping-pong echoes keep bouncing when bypassed. |

## DSP Signal Flow & Algorithm

```
dry_L ──┬──►(+)──►[Clip ±2.0]──►[Delay ch1 (T)]──►[LPF 8.8kHz]──►[HPF 400Hz]──┬──►(* cur_mix)──►(+)──► out_L
        │    ▲                                                                 │                  ▲
        │    │                                                     (fb_out[1]) │                  │
        │    │                                                                 ▼                  │
        │    │   ┌────────────────(* cur_feedback)──────────────────┐    [Clip ±2.0]              │
        │    └───┤                                                  │          │                  │
        │        │                                       (fb_out[0])│   [Delay ch0 (T)]           │
        │        └──────────────────────────────────────────────────┴──◄[HPF 400Hz]◄─[LPF 8.8kHz]─┘
        │                                                           │
        └───────────────────────────────────────────────────────────┼─────────────────────────────┘
                                                                    ▼
dry_R ──────────────────────────────────────────────────────────►(* cur_mix)──►(+)──► out_R
```

1. **Mono-to-Stereo Ping-Pong Topology**:
   - Only `dry_L` (`data[i]`) feeds the delay chain; `dry_R` (`data[i+1]`) passes directly to the right dry mix.
   - `ch1` delay line receives `dry_L + fb_out[0] * cur_feedback`, runs through the bandpass pair, and outputs to **Left** (`t = T, 3T, 5T, ...`).
   - `ch0` delay line receives `fb_out[1]` directly at unity gain (no feedback scaling between L→R), runs through the bandpass pair, and outputs to **Right** (`t = 2T, 4T, 6T, ...`).
   - Because `cur_feedback` is only applied on the R→L return leg, each L/R bounce pair decays together by `cur_feedback` per round trip (`2T`).
2. **Delay Line (`sub_00046244`)**:
   - Hard-clips input symmetrically at `±2.0f`, scales by `cur_fade` (slewed `0.0 → 1.0` at `0.0005`/sample), writes to a `176,400`-sample (`4.0 s`) SDRAM ring buffer per channel, and reads with linear fractional interpolation.
3. **In-Loop Bandpass Filter (RBJ Audio EQ Cookbook Biquads)**:
   - Computed once in `Ping_Pong_init` using `sinf`/`cosf` and evaluated in Direct Form I (`y = (b0*x[0] + b1*x[1] + b2*x[2] - a1*y[1] - a2*y[2]) / a0`) **inside** the feedback loop so every bounce is filtered again:
     - **LPF** (`w0 = 1.253788 rad` ⇒ `fc = 8,800 Hz`, `Q = 1.0`, `alpha = sin(w0)/2.0`):
       `b0 = b2 = (1 - cos(w0))/2`, `b1 = 1 - cos(w0)`, `a0 = 1 + alpha`, `a1 = -2*cos(w0)`, `a2 = 1 - alpha`.
     - **HPF** (`w0 = 0.05699034 rad` ⇒ `fc = 400 Hz`, `Q = 0.8`, `alpha = sin(w0)/1.6`):
       `b0 = b2 = (1 + cos(w0))/2`, `b1 = -1 - cos(w0)`, `a0 = 1 + alpha`, `a1 = -2*cos(w0)`, `a2 = 1 - alpha`.
4. **Bypass & Trail Behavior**:
   - **Active (`*moduleSwitch != 0`)**: Processes delay loop with `dry_L` injection and mixes `f1 * cur_mix` onto L and `f0 * cur_mix` onto R.
   - **Bypassed + Trail ON (`trail == 1.0f`)**: Cuts `dry_L` injection (`in_ch1 = fb_out[0] * cur_feedback`) while continuing to run both delay lines, bandpass filters, and stereo wet output mixing.
   - **Bypassed + Trail OFF (`trail == 0.0f`)**: Leaves `data[]` unmodified in-place; on first bypassed sample (`is_cleared == 0`), zeroes SDRAM (`0x158880` bytes), resets indices/feedback taps, sets `cur_fade = 0.0f`, and sets `is_cleared = 1`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz`.
- **DTCM (`DLY_RAM = 0x20020800`, 244 bytes used)**:
  - `+0x00`: `is_cleared` (`uint8_t`)
  - `+0x04..+0x38`: parameter & smoothing floats (`delay`, `mix`, `feedback`, `time`, `sync`, `trail`, `fade`)
  - `+0x3C..+0x63`: `write_idx[2]`, `read_idx[2]`, `last_s0[2]`, `last_s1[2]`, `fb_out[2]`
  - `+0x64..+0xAB`: `lpf` RBJ biquad (`b[3]`, `a[3]`, `x[2][3]`, `y[2][3]`, 72 bytes)
  - `+0xAC..+0xF3`: `hpf` RBJ biquad (`b[3]`, `a[3]`, `x[2][3]`, `y[2][3]`, 72 bytes)
- **SDRAM (`DLY_SDRAM = 0x80420000`, 1,411,200 bytes = `0x00158880`)**:
  - `s_pp_delay_buf[2][176400]` (`705,600` bytes = `0xAC440` per channel).
- **Key Constants**: `d255 = 0.003921569f` (`PLUGIN+0x1050`), `param_step = 0.00022676f`, `fade_step = 0.0005f`, `clip = ±2.0f`, `w0_lpf = 1.253788f`, `w0_hpf = 0.05699034f`, `2*Q_hpf = 1.6f`.
- **Shared `global.c` Tables**: None (`{}`).
