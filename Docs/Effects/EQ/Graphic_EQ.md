# Graphic EQ

10-band octave graphic equalizer covering `31 Hz` to `16 kHz` (`±12 dB` per band) with a slewed output volume control (`0.0×` to `2.0×`). Each band is an unnormalized RBJ peaking biquad whose center frequency and Q factor are tuned to measured analog graphic EQ values (narrower Q in the low bands, broader Q in the upper-mid/treble bands). Coefficients are recomputed lazily only when a band slider changes, and all 10 stages run in series on the left channel with dual-mono stereo output.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|---|---|---|---|---|---|---|---|
| `EQ[5]` | `GraphicEQ` | 8936 B | `0x0003B800` | `0x2001D800` | None | `0x0003C485` | `0x0003C651` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | Effective `fc` (`w0`) | Band `Q` (`2Q`) | DSP Role |
|---|---|---|---|---|---|
| `knob[0]` | `31Hz` | `gain_dB = knob[0] - 12.0f` (`0..24` → `−12..+12 dB`), `A = 10^(gain_dB / 40)` | `31.0 Hz` (`0.004416752`) | `4.3` (`8.6`) | Stage 0 peaking biquad |
| `knob[1]` | `63Hz` | `gain_dB = knob[1] - 12.0f` (`−12..+12 dB`) | `68.0 Hz` (`0.009688359`) | `2.9` (`5.8`) | Stage 1 peaking biquad |
| `knob[2]` | `125Hz` | `gain_dB = knob[2] - 12.0f` (`−12..+12 dB`) | `119.0 Hz` (`0.01695463`) | `2.4` (`4.8`) | Stage 2 peaking biquad |
| `knob[3]` | `250Hz` | `gain_dB = knob[3] - 12.0f` (`−12..+12 dB`) | `251.0 Hz` (`0.03576144`) | `1.6` (`3.2`) | Stage 3 peaking biquad |
| `knob[4]` | `500Hz` | `gain_dB = knob[4] - 12.0f` (`−12..+12 dB`) | `557.0 Hz` (`0.07935905`) | `2.4` (`4.8`) | Stage 4 peaking biquad |
| `knob[5]` | `1kHz` | `gain_dB = knob[5] - 12.0f` (`−12..+12 dB`) | `970.0 Hz` (`0.1382016`) | `1.4` (`2.8`) | Stage 5 peaking biquad |
| `knob[6]` | `2kHz` | `gain_dB = knob[6] - 12.0f` (`−12..+12 dB`) | `1947.0 Hz` (`0.2774005`) | `0.8` (`1.6`) | Stage 6 peaking biquad |
| `knob[7]` | `4kHz` | `gain_dB = knob[7] - 12.0f` (`−12..+12 dB`) | `4100.0 Hz` (`0.584151`) | `0.6` (`1.2`) | Stage 7 peaking biquad |
| `knob[8]` | `8kHz` | `gain_dB = knob[8] - 12.0f` (`−12..+12 dB`) | `8013.0 Hz` (`1.141659`) | `0.7` (`1.4`) | Stage 8 peaking biquad |
| `knob[9]` | `16kHz` | `gain_dB = knob[9] - 12.0f` (`−12..+12 dB`) | `15894.0 Hz` (`2.26451135`) | `1.0` (`2.0`) | Stage 9 peaking biquad |
| `knob[10]` | `Volume` | `target = knob[10] * (1.0f / 255.0f)`, linear slew `±0.005` / block; applied as `2.0f * vol` | — | — | Output level (`0.0×` to `2.0×`, `−∞` to `+6.02 dB`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [31Hz] ─► [68Hz] ─► [119Hz] ─► [251Hz] ─► [557Hz]
                                                            │
         ┌──────────────────────────────────────────────────┘
         ▼
      [970Hz] ─► [1947Hz] ─► [4100Hz] ─► [8013Hz] ─► [15894Hz]
                                                         │
                                                         ▼
                                               * (2.0f * vol_cur)
                                                   ├──► data[i]   (L)
                                                   └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Parameter Capture & Volume Slew (`0x0003C65C..0x0003C756`)**
   - Converts `knob[0..9]` directly to `float` in `s_band_gain[0..9].cur`.
   - Scales `knob[10]` by `1.0f / 255.0f` (`0.00392156886f`) and slews `s_vol.prev` linearly by `±0.005f` per `process` block.

2. **Lazy RBJ Peaking EQ Coefficient Updates (`0x0003C782..0x0003CD6B`, `sub_0003D28C..sub_0003D80C`, `sub_0003D1E0`)**
   - Whenever `s_band_gain[b].prev != s_band_gain[b].cur` (and for all 10 bands during `init`), updates:
     $$A = 10^{(\text{gain} - 12)/40}, \quad \alpha = \frac{\sin\omega_0}{2Q}$$
     $$b_0 = 1 + \alpha A, \quad b_1 = -2\cos\omega_0, \quad b_2 = 1 - \alpha A$$
     $$a_0 = 1 + \frac{\alpha}{A}, \quad a_1 = -2\cos\omega_0, \quad a_2 = 1 - \frac{\alpha}{A}$$
   - Note that the actual filter center frequencies (`31, 68, 119, 251, 557, 970, 1947, 4100, 8013, 15894 Hz`) and graded `Q` values (`4.3` down to `0.6–1.0`) deviate slightly from the nominal octave UI labels (`63, 125, 250, 500, 1k, 2k, 4k, 8k, 16k`), matching measured hardware graphic EQ band tolerances.

3. **10-Stage Cascaded Unnormalized Direct-Form I Biquads (`0x0003CD6C..0x0003D1BA`)**
   - Runs all 10 stages sequentially on each sample:
     $$y[n] = \frac{b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]}{a_0}$$

4. **Stereo / Mono Handling & Bypass (`0x0003C778..0x0003D1D6`)**
   - Iterates `i = 0, 2, ..., frameSize - 2`.
   - When `*moduleSwitch == 0`, skips processing (hard bypass; input left untouched, `bypassType` ignored).
   - When active, processes mono input `data[i]`, scales by `2.0f * s_vol.prev`, and writes identical output to `data[i]` (L) and `data[i + 1]` (R).

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`44100.0f`, baked into per-band `w0` constants).
- **DTCM (`EQ_RAM = 0x2001D800`)**:
  - `EQ_RAM+0x000..0x04F`: `s_band_gain[10]` (`10 × {cur, prev}` = `80 B`)
  - `EQ_RAM+0x050..0x057`: `s_vol` (`{cur, prev}` = `8 B`)
  - `EQ_RAM+0x058..0x237`: `s_stages[10]` (`10 × 48 B` = `480 B`; each `{b[3], a[3], x[3], y[3]}` at `+0x058, +0x088, +0x0B8, +0x0E8, +0x118, +0x148, +0x178, +0x1A8, +0x1D8, +0x208`)
- **SDRAM**: None.
- **Key Numeric Constants**: `12.0f`, `40.0f`, `0.00392156886f` (`PLUGIN+0x2100`), `0.005f`, `2.0f`, plus the 10 `(w0, 2Q)` pairs listed in the Parameters table.
- **Shared `global.c` Lookup Tables**: None (`{}`).

## Decompiled Source

- [Graphic_EQ.c](../../../Components/Effects/Decompiled/EQ/Graphic_EQ.c)
