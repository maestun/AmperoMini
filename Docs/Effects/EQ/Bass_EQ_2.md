# Bass EQ 2

5-band bass equalizer with alternate band centers (`50 Hz`, `120 Hz`, `400 Hz`, `800 Hz`, `4.5 kHz`) and an output volume control. It shares the exact same executable machine code and DTCM layout as **Bass EQ 1** (`EQ[2]`), differing solely in its five embedded 63-step `.rodata` biquad coefficient tables. Each band runs **two identical cascaded Direct-Form I biquads** (4th-order per band, 10 biquads total) providing `±12 dB` of boost/cut (low shelf at `50 Hz`, three mid peaking bands, and high shelf at `4.5 kHz`).

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|---|---|---|---|---|---|---|---|
| `EQ[3]` | `BassEQ2` | 8152 B | `0x0003B800` | `0x2001D800` | None | `0x0003B9A5` | `0x0003B9E5` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|---|---|---|---|
| `knob[0]` | `50Hz` | `target = knob[0] * 0.247058794f` (`0..62.99999`), smoothed → `idx = (int32_t)s_band_smooth[0]` (`0..62`, flat at `31`) | Band 0: 4th-order (2× cascaded) Low Shelf @ `50 Hz`, approx. `−12.1 dB` to `+12.2 dB` |
| `knob[1]` | `120Hz` | `target = knob[1] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 1: 4th-order (2× cascaded) Peaking EQ @ `120 Hz`, `−12.0 dB` to `+12.0 dB` |
| `knob[2]` | `400Hz` | `target = knob[2] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 2: 4th-order (2× cascaded) Peaking EQ @ `400 Hz`, `−12.0 dB` to `+12.0 dB` |
| `knob[3]` | `800Hz` | `target = knob[3] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 3: 4th-order (2× cascaded) Peaking EQ @ `800 Hz`, `−12.0 dB` to `+12.0 dB` |
| `knob[4]` | `4.5kHz` | `target = knob[4] * 0.247058794f` (`0..62.99999`), smoothed → `idx = 0..62` (flat at `31`) | Band 4: 4th-order (2× cascaded) High Shelf @ `4.5 kHz`, `−12.0 dB` to `+12.0 dB` |
| `knob[5]` | `Volume` | `target = knob[5] * (1.0f / 255.0f)` (`0.0..1.0`), linear slew `±0.005` / block; applied as `2.0f * vol` | Output level (`0.0×` to `2.0×`, `−∞` to `+6.02 dB`, unity at `knob[5] ≈ 128`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──► [Band 0: 50Hz Low Shelf x2] ──► [Band 1: 120Hz Peak x2]
                                                        │
           ┌────────────────────────────────────────────┘
           ▼
    [Band 2: 400Hz Peak x2] ──► [Band 3: 800Hz Peak x2] ──► [Band 4: 4.5kHz High Shelf x2]
                                                                       │
                                                                       ▼
                                                            * (2.0f * vol_cur)
                                                                 ├──► data[i]   (L)
                                                                 └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Per-Block Band Index Smoother (`0x0003BA08..0x0003BA76`)**
   - Identical to **Bass EQ 1**: maps `knob[b] ∈ [0..255]` via `0.247058794f` (`0x3E7CFCFB`) into `[0.0 .. 62.99999]`.
   - Applies an exponential (`0.125 * |target - prev|`) + linear floor (`0.000225f` when `|diff| <= 0.0036f`) slew limiter per audio block, then truncates to `s_band_idx[b] ∈ [0..62]`.

2. **Per-Block Volume Smoother (`0x0003BA78..0x0003BAD4`)**
   - Scales `knob[5]` by `1.0f / 255.0f` and linearly slews `s_vol_cur` toward `s_vol_target` by `±0.005f` per block.

3. **5-Band 4th-Order Cascaded Biquad Filter Bank (`0x0003BB06..0x0003BE6C`)**
   - Each band runs two consecutive identical Direct-Form I biquads (`a0 = 1.0f`) loaded from `s_biquad_num[b][idx]` and `s_biquad_den[b][idx]`:
     $$y[n] = b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]$$
   - Index `31` is exact unity (`0 dB` flat); indices `0` and `62` produce `−12 dB` and `+12 dB` respectively across the doubled section.

4. **Stereo / Mono Handling & Bypass (`0x0003BAFC..0x0003BE88`)**
   - Loops `i = 0, 2, ..., frameSize - 2`.
   - When `*moduleSwitch == 0`, bypasses cleanly (input buffer left untouched; `bypassType` ignored).
   - When active, processes `data[i]` (mono L input) and writes `out = sig * 2.0f * s_vol_cur` to both `data[i]` (L) and `data[i + 1]` (R).

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`, baked into precomputed `.rodata` tables).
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
  - `PLUGIN+0x0714` / `0x0A08`: Band 0 (`50 Hz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x0C00` / `0x0EF4`: Band 1 (`120 Hz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x10EC` / `0x13E0`: Band 2 (`400 Hz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x15D8` / `0x18CC`: Band 3 (`800 Hz`) `num[63][3]` / `den[63][2]`
  - `PLUGIN+0x1AC4` / `0x1DB8`: Band 4 (`4.5 kHz`) `num[63][3]` / `den[63][2]`
- **Key Numeric Constants**: `0.247058794f` (`0x3E7CFCFB`), `0.0036f` (`0x3B6BEDFA`), `0.000225f` (`0x396BEDFA`), `0.125f`, `0.005f`, `2.0f`.
- **Shared `global.c` Lookup Tables**: None (`{}`).

## Decompiled Source

- [Bass_EQ_2.c](../../../Components/Effects/Decompiled/EQ/Bass_EQ_2.c)
