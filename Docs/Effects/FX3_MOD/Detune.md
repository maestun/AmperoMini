# Detune

**Detune** is a time-domain dual-tap micro-pitch-shifter (`±50 cents`, i.e., `±0.5` semitones) that thickens the signal with a slightly detuned copy. It uses two `4096`-sample SDRAM circular delay lines (`4072`-sample active span with `12`-sample guard bands) read at `180°`-offset fractional taps, blended with a cosine crossfade window (`|cos(...)|`), smoothed through a `1st`-order `~10 kHz` lowpass filter, and mixed via **Wet** (`× 0.7`) and **Dry**.

Decompiled source: [Detune.c](../../../Components/Effects/Decompiled/FX3_MOD/Detune.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[4]` *(primary)* | `Detune` | 10016 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` (`FX3_MOD_SDRAM`) | `0x000416A5` | `0x00041781` |
| `FX1[41]` | `Detune` | 10016 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x00024AA5` | `0x00024B81` |
| `FX2_DRV[41]` | `Detune` | 10016 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002AEA5` | `0x0002AF81` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Range** | `r = knob[0] / 255.0f` (`0.0 .. 1.0`), slewed `±0.001f` per frame; `semitones = r - 0.5f` (`-0.5 .. +0.5`) | Sets micro-pitch shift (`-50 .. +50 cents`, ratio `2^(semitones/12)`, tap rate `1 - ratio`) |
| `knob[1]` | **Wet** | `w = knob[1] / 255.0f` (`0.0 .. 1.0`), slewed `±0.001f` per frame | Linearly scales the pitch-shifted wet output (`0.7 * w`) |
| `knob[2]` | **Dry** | `d = knob[2] / 255.0f` (`0.0 .. 1.0`), slewed `±0.001f` per frame | Linearly scales the dry pass-through signal (`x_in * d`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬────────────────────────────────────────── × Dry ─────────────┐
             │                                                              │
             ├─► SDRAM Buf 0 [4096] (tap0) ──► × (1 - w) ──┐                ▼
             │                                             ├─► (+) ─► 1st-Order LPF ─► × 0.7 · Wet ─►(+)─► data[i] (L)
             └─► SDRAM Buf 1 [4096] (tap1) ──► × w ────────┘                                           └─► data[i+1] (R)
                  (tap1 = tap0 + 2036, wrapped)
```

### Stage-by-Stage Breakdown

1. **Pitch Ratio & Dual-Tap Delay Modulation**
   - Converts `Range` (`0.0 .. 1.0`) to `semitones = s_range_cur - 0.5f` (`±0.5` semitones = `±50` cents) and computes the pitch ratio in double precision:
     $$\text{ratio} = 2^{\text{semitones} / 12.0}$$
   - When `ratio != 1.0f`, `tap_inc = 1.0f - ratio`; when `ratio == 1.0f`, `tap_inc = 0.0f` and `s_delay_tap[0]` resets to `2048.0f`.
   - Advances `tap0 = s_delay_tap[0] + tap_inc` and wraps within `[12.0f, 4084.0f]` (`span = 4072.0f`).
   - Computes the second tap `180°` out of phase: `tap1 = tap0 + 2036.0f`, also wrapped within `[12.0f, 4084.0f]`.

2. **SDRAM Fractional Delay Buffers & Cosine OLA Crossfade**
   - Writes `data[i]` into both `s_sdram_buf_0[4096]` and `s_sdram_buf_1[4096]` and reads `grain0`, `grain1` with linear fractional interpolation.
   - Computes a cosine crossfade weight from `tap0`:
     $$w = \left|\cos\!\left(\frac{\pi\,(\text{tap}_0 - 12)}{4072}\right)\right|$$
   - Blends `xfade = (1.0f - w) * grain0 + w * grain1`, muting each grain smoothly (`w = 1` or `w = 0`) as its tap crosses the `12..4084` wrap boundary.

3. **Smoothing Lowpass Filter & Output Mix**
   - Filters `xfade` through a 1st-order IIR (`~10 kHz` Butterworth lowpass):
     - `b = [0.5347844f, 0.5347844f]`, `a = [1.0f, 0.06956889f]` (unity DC gain).
   - Mixes `out = y_lpf * s_wet_cur * 0.7f + x_in * s_dry_cur`.

4. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`FS`).
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, 96 bytes)**:
  - `+0x000..+0x03F`: Buffer size (`4096`), `s_lpf_a1`, parameter targets/currents, `s_lpf_b[2]`, `s_delay_tap[2]`, write/read indices (`s_w_idx[2]`, `s_r_idx[2]`).
  - `+0x040..+0x05F`: `s_lpf_x[2][2]` and `s_lpf_y[2][2]` filter state.
- **SDRAM (`FX3_MOD_SDRAM`, base `0x80800000`, 32768 bytes)**:
  - `+0x0000..+0x3FFF`: `s_sdram_buf_0[4096]` (16 KB).
  - `+0x4000..+0x7FFF`: `s_sdram_buf_1[4096]` (16 KB).
- **Shared `global.c` Tables**: None.
