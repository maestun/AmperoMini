# Face Fuzz

**Face Fuzz** is a Dallas Arbiter Fuzz Face-style vintage germanium fuzz model. It amplifies the mono input signal by `400×`, rolls off highs with a `~480 Hz` 1st-order low-pass filter, applies `Fuzz` gain (`B25` taper) and a 2nd-order smoothing biquad, and drives a `2×` oversampled (`88.2 kHz`) symmetric `[-1.0, +1.0]` hard clipper decimated by a cascaded 2-stage 4-tap boxcar filter (`((1 + z^-1 + z^-2 + z^-3)/4)^2`). A post-clip DC-blocking/attenuating high-pass filter (`0.0764×`), `4.0×` makeup gain, and `Volume` control (`B25` taper) feed the dual-mono output.

Decompiled source: [Face_Fuzz.c](../../../Components/Effects/Decompiled/FX1/Face_Fuzz.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[26]` *(primary)* | `FaceFuzz` | 2760 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023959` | `0x00023A8D` |
| `FX2_DRV[5]` | `FaceFuzz` | 2760 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029D59` | `0x00029E8D` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Fuzz** | `B25[knob[0]]` (`0.0 .. 1.0`), slewed `±0.005f` / frame | Pre-clip drive gain (`y1 * s_fuzz_cur`) before the Stage 2 biquad and hard clipper |
| `knob[1]` | **Volume** | `B25[knob[1]]` (`0.0 .. 1.0`), slewed `±0.005f` / frame | Output level scaling (`out = y4 * 4.0f * s_vol_cur`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 400.0] ─► [LPF1 ~480 Hz] ─► [× Fuzz] ─► [Pre-Clip Biquad] ─► [2× Linear Upsample]
                                                                                       │
                                                                                       ▼
                                                                            [Hard Clip [-1.0, +1.0]]
                                                                                       │
                                                                                       ▼
                                                                            [2-Stage 4-Tap Boxcar Decim]
                                                                             ((1+z^-1+z^-2+z^-3)/4)^2
                                                                                       │
                                                                                       ▼
data[i] (L), data[i+1] (R) ◄────── [× 4.0 · Volume] ◄────── [Post-Clip HPF] ◄──────────┘
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Smoothing**
   - Reads `B25[knob[0]]` and `B25[knob[1]]` and linearly slews `s_fuzz_cur` and `s_vol_cur` by `±0.005f` once per frame.

2. **Input Gain & 1st-Order LPF (Stage 1)**
   - Scales mono input `data[i]` by `400.0f`.
   - 1st-order LPF ($f_c \approx 480\text{ Hz}$ at `44.1 kHz`, `0 dB` DC gain, `-7.26 dB` @ `1 kHz`, `-20.73 dB` @ `5 kHz`):
     $$b = [0.03320312,\; 0.03320312], \quad a = [1.0,\; -0.9335938]$$

3. **Fuzz Gain & Pre-Clip Smoothing Biquad (Stage 2)**
   - Multiplies `y1` by `s_fuzz_cur` and filters through a normalized Direct Form I biquad (`0 dB` flat to `5 kHz`, `-3.94 dB` @ `15 kHz`):
     $$b = [0.4492188,\; 0.8994141,\; 0.4492188], \quad a = [1.0,\; 0.5683594,\; 0.2294922]$$

4. **2× Oversampled Hard Clipper & Cascaded Boxcar Decimator (Stage 3)**
   - Generates 2 sub-samples at `88.2 kHz`: `u0_raw = s_os_x_prev`, `u1_raw = 0.5f * (u0_raw + y2)`.
   - Symmetric hard clip to `[-1.0f, +1.0f]` (`clamp_f(u, -1.0f, 1.0f)`).
   - Filters the `88.2 kHz` clipped stream through two cascaded 4-tap moving-average (boxcar) FIR stages:
     $$H_{\text{dec}}(z) = \left(\frac{1 + z^{-1} + z^{-2} + z^{-3}}{4}\right)^2$$
     and decimates by keeping the even-phase output `b0`.

5. **Post-Clip HPF & Output Stage (Stages 4–5)**
   - 1st-order DC-blocking and attenuating HPF ($f_c \approx 18.9\text{ Hz}$, `-22.33 dB` passband):
     $$b = [0.07641602,\; -0.07641602], \quad a = [1.0,\; -0.9973145]$$
   - Multiplies by `4.0f * s_vol_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`88200.0f` Hz internal 2× oversampled clipper).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 176 bytes `0x000..0x0AF`)**:
  - `+0x000..+0x028`: 2× oversampler and cascaded 4-tap boxcar state (`s_os_x_prev`, `s_clip_hist[4]`, `s_box1_hist[4]`, `s_box2_last`).
  - `+0x02C..+0x050`: 1st-order feedback coefficients, smoothed `Fuzz`/`Volume` pairs, and oversampler/decimator scratch.
  - `+0x054..+0x0AF`: Coefficients and Direct Form I histories for `lpf1`, `hpf`, and `bq`.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Input gain: `400.0f`; hard clip bounds: `±1.0f`; output makeup gain: `4.0f`; slew rate: `0.005f` / frame.
- **Shared `global.c` Tables**:
  - `B25[256]` (embedded at `0x00023E10`): Taper LUT for `Fuzz` and `Volume`.
