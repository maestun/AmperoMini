# Bend Fuzz

**Bend Fuzz** is a Sola Sound Tone Bender-style fuzz model. Compared to **Face Fuzz**, it uses lower input gain (`50×`) into a `+9.5 dB` 1st-order treble-emphasis high-pass filter, tighter `[-0.6, +0.6]` hard clipping in the `2×` oversampled (`88.2 kHz`) stage, and places its 2nd-order mid-scooped voicing biquad *after* the cascaded boxcar decimation filter before `3.0×` makeup gain and `Volume` scaling.

Decompiled source: [Bend_Fuzz.c](../../../Components/Effects/Decompiled/FX1/Bend_Fuzz.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[27]` *(primary)* | `BendFuzz` | 2640 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023959` | `0x00023A71` |
| `FX2_DRV[6]` | `BendFuzz` | 2640 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029D59` | `0x00029E71` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Fuzz** | `B25[knob[0]]` (`0.0 .. 1.0`), slewed `±0.005f` / frame | Pre-clip drive gain (`y1 * s_fuzz_cur`) feeding the 2× oversampled hard clipper |
| `knob[1]` | **Volume** | `B25[knob[1]]` (`0.0 .. 1.0`), slewed `±0.005f` / frame | Output level scaling (`out = y4 * 3.0f * s_vol_cur`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 50.0] ─► [HPF1 +9.5 dB] ─► [× Fuzz] ─► [2× Linear Upsample] ─► [Hard Clip [-0.6, +0.6]]
                                                                                              │
                                                                                              ▼
                                                                                  [2-Stage 4-Tap Boxcar Decim]
                                                                                   ((1+z^-1+z^-2+z^-3)/4)^2
                                                                                              │
                                                                                              ▼
data[i] (L), data[i+1] (R) ◄────── [× 3.0 · Volume] ◄──────── [Post-Clip Voicing Biquad] ◄────┘
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Smoothing**
   - Reads `B25[knob[0]]` and `B25[knob[1]]` and linearly slews `s_fuzz_cur` and `s_vol_cur` by `±0.005f` once per frame.

2. **Input Gain & 1st-Order Pre-Emphasis HPF (Stage 1)**
   - Scales mono input `data[i]` by `50.0f`.
   - 1st-order HPF ($f_c \approx 3.4\text{ Hz}$ DC pole with `+9.49 dB` passband gain):
     $$b = [2.980957,\; -2.980469], \quad a = [1.0,\; -0.9995117]$$

3. **Fuzz Gain & 2× Oversampled Hard Clipper + Boxcar Decimator (Stages 2–3)**
   - Multiplies `y1` by `s_fuzz_cur`.
   - Generates 2 sub-samples at `88.2 kHz`: `u0_raw = s_os_x_prev`, `u1_raw = 0.5f * (u0_raw + x_clip)`.
   - Symmetric hard clip to `[-0.6f, +0.6f]` (`clamp_f(u, -0.6f, 0.6f)`).
   - Filters the `88.2 kHz` clipped stream through two cascaded 4-tap moving-average (boxcar) FIR stages:
     $$H_{\text{dec}}(z) = \left(\frac{1 + z^{-1} + z^{-2} + z^{-3}}{4}\right)^2$$
     and decimates by keeping the even-phase output `b0`.

4. **Post-Clip Voicing Biquad & Output Stage (Stages 4–5)**
   - Normalized Direct Form I biquad (`-5.47 dB` @ `20 Hz`, `-9.99 dB` @ `1 kHz` mid dip, `-6.96 dB` @ `15 kHz`):
     $$b = [0.4335938,\; -0.7802734,\; 0.3544922], \quad a = [1.0,\; -1.736328,\; 0.7509766]$$
   - Multiplies by `3.0f * s_vol_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.

5. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`88200.0f` Hz internal 2× oversampled clipper).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 148 bytes `0x000..0x093`)**:
  - `+0x000..+0x028`: 2× oversampler and cascaded 4-tap boxcar state (`s_os_x_prev`, `s_clip_hist[4]`, `s_box1_hist[4]`, `s_box2_last`).
  - `+0x02C..+0x04C`: 1st-order HPF feedback coefficient, smoothed `Fuzz`/`Volume` pairs, and oversampler/decimator scratch.
  - `+0x050..+0x090`: Coefficients and Direct Form I histories for `hpf1` and `bq`.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Input gain: `50.0f`; hard clip bounds: `±0.6f`; output makeup gain: `3.0f`; slew rate: `0.005f` / frame.
- **Shared `global.c` Tables**:
  - `B25[256]` (embedded at `0x00023DB4`): Taper LUT for `Fuzz` and `Volume`.
