# Bass EQ 1

5-band graphic/tone-shaping equalizer voiced for electric bass guitar (`33 Hz`, `150 Hz`, `600 Hz`, `2 kHz`, `8 kHz`) with an output volume control. Instead of computing trigonometric filter coefficients at runtime, each band indexes a 63-step precomputed `.rodata` biquad lookup table and runs **two identical cascaded Direct-Form I biquad sections** (4th-order per band, 10 biquads total) for a smooth `±12 dB` boost/cut range (low shelf at `33 Hz`, three mid peaking bands, and high shelf at `8 kHz`).

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|---|---|---|---|---|---|---|---|
| `EQ[2]` | `BassEQ1` | 8152 B | `0x0003B800` | `0x2001D800` | None | `0x0003B9A5` | `0x0003B9E5` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|---|---|---|---|
| `knob[0]` | `33Hz` | `target = knob[0] * 0.247058794f` (`0..62.99999`), smoothed → `idx = (int32_t)s_band_smooth[0]` (`0..62`, flat at `31`) | Band 0: 4th-order (2× cascaded) Low Shelf @ `33 Hz`, approx. `−12.7 dB` to `+11.6 dB` |
| `knob[1]` | `150Hz` | `target = knob[1] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 1: 4th-order (2× cascaded) Peaking EQ @ `150 Hz`, `−12.0 dB` to `+12.0 dB` |
| `knob[2]` | `600Hz` | `target = knob[2] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 2: 4th-order (2× cascaded) Peaking EQ @ `600 Hz`, `−12.0 dB` to `+12.0 dB` |
| `knob[3]` | `2kHz` | `target = knob[3] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 3: 4th-order (2× cascaded) Peaking EQ @ `2 kHz`, `−12.0 dB` to `+12.0 dB` |
| `knob[4]` | `8kHz` | `target = knob[4] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 4: 4th-order (2× cascaded) High Shelf @ `8 kHz`, `−12.0 dB` to `+12.0 dB` |
| `knob[5]` | `Volume` | `target = knob[5] * (1.0f / 255.0f)` (`0.0..1.0`), linear slew `±0.005` / block; applied as `2.0f * vol` | Output level (`0.0×` to `2.0×`, `−∞` to `+6.02 dB`, unity at `knob[5] ≈ 128`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──► [Band 0: 33Hz Low Shelf x2] ──► [Band 1: 150Hz Peak x2]
                                                        │
           ┌────────────────────────────────────────────┘
           ▼
    [Band 2: 600Hz Peak x2] ──► [Band 3: 2kHz Peak x2] ──► [Band 4: 8kHz High Shelf x2]
                                                                       │
                                                                       ▼
                                                            * (2.0f * vol_cur)
                                                                 ├──► data[i]   (L)
                                                                 └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Per-Block Band Index Smoother (`0x0003BA08..0x0003BA76`)**
   - Each band `b ∈ [0..4]` maps `knob[b] ∈ [0..255]` to a floating-point table index `target = knob[b] * 0.247058794f` (`0x3E7CFCFB`, slightly below `63/255` so `knob = 255` truncates to index `62`, keeping all indices strictly in `[0..62]`).
   - Computes `diff = |target - prev|`. If `diff > 0.0036f` (`0x3B6BEDFA`), the step size is `diff * 0.125f` (exponential approach); otherwise the step size floors at `0.000225f` (`0x396BEDFA`).
   - Moves `prev` toward `target` by `step`, snapping directly to `target` when `|target - prev| <= step`.
   - Stores the smoothed float to `s_band_smooth[b]` and `s_band_out[b]`, and truncates `(int32_t)next` into `s_band_idx[b]`.

2. **Per-Block Volume Smoother (`0x0003BA78..0x0003BAD4`)**
   - Scales `knob[5]` by `1.0f / 255.0f` (`0.00392156886f`).
   - Linearly ramps `s_vol_cur` toward `s_vol_target` by `±0.005f` per `process` call, clamping at `s_vol_target`.

3. **5-Band 4th-Order Cascaded Biquad Filter Bank (`0x0003BB06..0x0003BE6C`)**
   - Each band `b` looks up 3 numerator coefficients `(b0, b1, b2)` and 2 normalized denominator coefficients `(a1, a2)` (`a0 = 1.0f`) at `s_band_idx[b]`.
   - Each band processes **two identical Direct-Form I biquad sections in series**:
     $$y[n] = b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]$$
   - Because each single section provides `±6 dB` (flat `b0 = 1, b1 = a1, b2 = a2` at index `31`), the doubled section yields `±12 dB` with a steeper 4th-order skirt.

4. **Stereo / Mono Handling & Bypass (`0x0003BAFC..0x0003BE88`)**
   - Iterates `i = 0, 2, ..., frameSize - 2`.
   - When `*moduleSwitch == 0`, the sample pair is skipped untouched (hard bypass; filter state is frozen, `bypassType` is unused).
   - When active, reads mono input from the left channel `data[i]`, runs all 10 biquad sections, scales by `2.0f * s_vol_cur`, and writes the identical mono result to both `data[i]` (L) and `data[i + 1]` (R).

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`, baked into precomputed `.rodata` coefficients).
- **DTCM (`EQ_RAM = 0x2001D800`)**:
  - `EQ_RAM+0x000`: `s_vol_target` (`float`)
  - `EQ_RAM+0x004`: `s_vol_cur` (`float`)
  - `EQ_RAM+0x008..0x07F`: `s_x[10][3]` (`120 B`, zeroed in `init`)
  - `EQ_RAM+0x080..0x0F7`: `s_y[10][3]` (`120 B`, zeroed in `init`)
  - `EQ_RAM+0x0F8..0x10F`: `s_band_smooth[6]` (first 5 used)
  - `EQ_RAM+0x110..0x127`: `s_band_out[6]` (first 5 used)
  - `EQ_RAM+0x128..0x13F`: `s_band_idx[6]` (first 5 used)
- **SDRAM**: None.
- **Plugin `.rodata` Coefficient Tables (`6300 B`)**:
  - `PLUGIN+0x0708`: `1.0f / 255.0f` (`0.00392156886f`)
  - `PLUGIN+0x0714` / `0x0A08`: Band 0 (`33 Hz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x0C00` / `0x0EF4`: Band 1 (`150 Hz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x10EC` / `0x13E0`: Band 2 (`600 Hz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x15D8` / `0x18CC`: Band 3 (`2 kHz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x1AC4` / `0x1DB8`: Band 4 (`8 kHz`) `num[63][3]` / `den[63][2]`
- **Key Numeric Constants**: `0.247058794f` (`0x3E7CFCFB`), `0.0036f` (`0x3B6BEDFA`), `0.000225f` (`0x396BEDFA`), `0.125f`, `0.005f`, `2.0f`.
- **Shared `global.c` Lookup Tables**: None (`{}`).

## Decompiled Source

- [Bass_EQ_1.c](../../../Components/Effects/Decompiled/EQ/Bass_EQ_1.c)
