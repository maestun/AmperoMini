# Sweller

**Sweller** is a Boss Slow Gear-style auto-volume-swell effect that uses a `3300`-sample (`~74.8 ms`) SDRAM lookahead delay line and an `800`-sample (`~18.1 ms`) windowed peak onset detector to mute pick attacks and smoothly fade each note in according to **Attack** time and **Curve** shape.

Decompiled source: [Sweller.c](../../../Components/Effects/Decompiled/FX3_MOD/Sweller.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[28]` *(primary)* | `Sweller` | 1484 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` (`FX3_MOD_SDRAM`) | `0x00040601` | `0x00040679` |
| `FX1[51]` | `Sweller` | 1484 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x00023A01` | `0x00023A79` |
| `FX2_DRV[51]` | `Sweller` | 1484 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x00029E01` | `0x00029E79` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Attack** | `attack_ms = (float)knob[0]`, `ramp_step = 1.0f / (attack_ms * 44.1f - 3300.0f)` | Swell fade-in duration in ms after the `3300`-sample (`74.8 ms`) lookahead mute period |
| `knob[1]` | **Curve** | Integer selector: `0` = Linear (`g`), `1` = Quadratic (`g^2`), `2` = Square-root (`sqrtf(g)`) | Shapes the volume swell envelope curve |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──► 3300-Sample Lookahead Delay (4000-float SDRAM ring) ──► (×) ─┬─► data[i] (L)
                                                                          ▲   └─► data[i+1] (R)
                                                                          │
data[i+1] (R) ─► |x| ─► 800-Sample Peak Window ─► Onset Trigger ──► Mute/Ramp Gen ──► Curve Shape
                         ((cur-prev)/cur > 0.49)   (800-smp holdoff)  (0.0005/s down,  (Lin / x^2 / sqrt)
                                                                       ramp_step up)
```

### Stage-by-Stage Breakdown

1. **Lookahead Delay Line (`s_delay_buf[4000]`)**
   - Writes `data[i]` into a `4000`-float SDRAM circular buffer and reads `3300` samples (`74.83 ms` at `44.1 kHz`) behind the write cursor.

2. **Windowed Peak Onset Detector**
   - Tracks `fabsf(data[i + 1])` across consecutive `800`-sample (`18.14 ms`) windows (`s_peak_cur`).
   - At each window boundary, computes `s_attack_ratio = (s_peak_cur - s_peak_prev) / s_peak_cur` and rotates `s_peak_prev = s_peak_cur; s_peak_cur = 0.0f`.
   - When `s_attack_ratio > 0.49f` and the `800`-sample retrigger holdoff (`s_hold_cnt`) has expired, triggers a new swell (`s_mute_cnt = 0`, `s_hold_cnt = 800`).

3. **Two-Phase Swell Envelope & Curve Shaping**
   - **Mute Phase (`s_mute_cnt < 3300`)**: Slews `s_ramp_gain` down toward `0.0f` by `0.0005f` per sample while the new note traverses the `3300`-sample lookahead buffer.
   - **Swell Phase (`s_mute_cnt >= 3300`)**: Increments `s_ramp_gain` by `1.0f / (knob[0] * 44.1f - 3300.0f)` per sample until clamped at `1.0f`.
   - Applies **Curve** shaping (`knob[1] == 1` -> `g * g`, `knob[1] == 2` -> `sqrtf(g)`, `0` -> linear `g`) and multiplies the delayed audio, writing dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`44.1f` samples/ms).
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, 80 bytes)**:
  - `+0x000..+0x020`: Attack/Curve knobs, shaped `s_env_gain`, peak window trackers (`s_peak_cur`, `s_peak_prev`, `s_abs_in`).
  - `+0x024..+0x04C`: Circular pointers (`s_read_idx`, `s_write_idx`), `s_attack_ratio`, `s_ramp_gain`, state/window/mute/hold counters, `s_buf_len = 4000`, `s_delay_samples = 3300`.
- **SDRAM (`FX3_MOD_SDRAM`, base `0x80800000`, 16000 bytes)**: `s_delay_buf[4000]` lookahead circular buffer.
- **Shared `global.c` Tables**: None used.
