# Smooth Dist

**Smooth Dist** is a multi-stage cascaded high-gain distortion model featuring **three** independent `4×` oversampled (`176.4 kHz`) nonlinear clipping stages, each decimated with a `40`-tap `15 kHz` anti-aliasing FIR filter (`coeffAntiAliasing4x15k`). An inverting `58.4×` pre-emphasis differentiator feeds a `±4.25` hard clipper, followed by a `24 Hz` DC blocker, a quadratic-coefficient `Gain`-dependent pre-EQ biquad driving a `±2.5` hard clipper, a fixed mid-contour biquad driving a 3-region piecewise-cubic soft clipper, a `Tone` low-pass biquad, and a `×1.5` output `Volume` stage.

Decompiled source: [Smooth_Dist.c](../../../Components/Effects/Decompiled/FX1/Smooth_Dist.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[29]` *(primary)* | `SmoothDist` | 4052 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023A85` | `0x00023D35` |
| `FX2_DRV[8]` | `SmoothDist` | 4052 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A135` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `(float)knob[0] * d255` (`0.0 .. 1.0` linear, immediate lazy update) | Updates the quadratic-coefficient 2nd-order pre-EQ biquad (`s_gain`) between Clipper 1 and Clipper 2 |
| `knob[1]` | **Tone** | `(float)knob[1] * d255 * 0.75f` (`0.0 .. 0.75` linear, immediate lazy update) | Updates the numerator zeros of the post-clipping 2nd-order `Tone` biquad (`s_tone`) |
| `knob[2]` | **Volume** | `(float)knob[2] * d255` (`0.0 .. 1.0` linear), slewed `±0.005f` / frame | Linear output level scaling (`out = y_tone * 1.5f * s_vol_cur`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Inv HPF1] ─► [4× Hard Clip ±4.25 + AA FIR] ─► [HPF2 ~24 Hz] ─► [Gain Biquad]
                                                                                     │
                                                                                     ▼
                                                                      [4× Hard Clip ±2.5 + AA FIR]
                                                                                     │
                                                                                     ▼
data[i] (L), data[i+1] (R) ◄── [× 1.5 · Volume] ◄── [Tone Biquad] ◄── [4× Cubic Clip + AA FIR] ◄── [Mid Biquad]
```

### Stage-by-Stage Breakdown

1. **Parameter Handling**
   - `Gain` (`0.0 .. 1.0`) and `Tone` (`0.0 .. 0.75`) are compared against their cached values inside the sample loop; when changed, filter coefficients are updated immediately without ramping.
   - `Volume` (`0.0 .. 1.0`) is ramped linearly once per frame by `±0.005f` before entering the sample loop.

2. **Stage 1: Inverting Pre-Emphasis HPF**
   - 1st-order inverting differentiator/HPF ($f_c \approx 694\text{ Hz}$ at `44.1 kHz`) with heavy pre-gain:
     $$b = [-58.4243,\; 58.4243], \quad a = [1.0,\; -0.906]$$

3. **Stage 2: 4× Oversampled Hard Clipper 1 (`±4.25`)**
   - Linearly interpolates 4 sub-samples between `s_os1_x_prev` and `s_os1_x_cur` (`dx = (cur - prev) / 3.0f`), hard-clips each at `±4.25f`, and decimates via the 40-tap FIR (`s_aa1_buf[40]` with `coeffAntiAliasing4x15k`).

4. **Stage 3: 1st-Order DC-Blocking HPF**
   - 1st-order HPF ($f_c \approx 23.2\text{ Hz}$ at `44.1 kHz`):
     $$b = [0.9983,\; -0.9983], \quad a = [1.0,\; -0.9967]$$

5. **Stage 4: Gain-Dependent 2nd-Order Pre-EQ Biquad**
   - Unnormalized Direct Form I biquad parameterized quadratically by `g = s_gain_cur` (`g2 = g * g`):
     - $b_0 = 1.5\,(g^2 - 1.047241\,g - 1.187348)$
     - $b_1 = 1.5\,(-2.0\,g^2 + 2.094\,g - 0.0005470096)$
     - $b_2 = 1.5\,(g^2 - 1.046759\,g + 1.186801)$
     - $a_0 = g^2 + 0.08654562\,g - 1.187348$
     - $a_1 = -2.0\,g^2 + 2.094\,g - 0.0005470096$
     - $a_2 = g^2 - 2.180546\,g + 1.186801$

6. **Stage 5: 4× Oversampled Hard Clipper 2 (`±2.5`)**
   - Linearly interpolates 4 sub-samples (`s_os2_x_prev -> s_os2_x_cur`), hard-clips each at `±2.5f`, and decimates via `s_aa2_buf[40]` and `coeffAntiAliasing4x15k`.

7. **Stage 6: Fixed Mid-Shaping Biquad**
   - Normalized Direct Form I biquad (`a0 = 1.0`):
     $$b = [0.2822,\; 0.0374,\; -0.2449], \quad a = [1.0,\; -0.973,\; 0.0718]$$

8. **Stage 7: 4× Oversampled Piecewise-Cubic Soft Clipper**
   - Linearly interpolates 4 sub-samples (`s_os3_x_prev -> s_os3_x_cur`) and applies a symmetric 3-region piecewise-polynomial clipper `clip_piecewise_cubic` ($a = |u|$):
     $$f(u) = \begin{cases} 0.987\,u, & |u| \le 0.5753 \\ \operatorname{sgn}(u)\,(0.4062\,a^3 - 1.5287\,a^2 + 1.9707\,a - 0.1377), & 0.5753 < |u| \le 1.5385 \\ \operatorname{sgn}(u)\,(0.7051 + 0.0323\,a), & |u| > 1.5385 \end{cases}$$
   - Decimates via `s_aa3_buf[40]` and `coeffAntiAliasing4x15k`.

9. **Stage 8 & 9: Tone Biquad & Output Stage**
   - Normalized Direct Form I `Tone` biquad (`a0 = 1.0`, `t = s_tone_cur` in `0.0 .. 0.75`):
     $$b = [0.01993094 + 0.6332614\,t,\; 0.002158944 - 1.276623\,t,\; 0.6401393\,t - 0.01777199]$$
     $$a = [1.0,\; -1.82506,\; 0.8304738]$$
   - Scales `y_tone` by `1.5f * s_vol_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.

10. **Stereo Handling & Bypass**
    - Processes mono left input `data[i]` and outputs identical dual-mono samples to `data[i]` and `data[i + 1]`.
    - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clippers).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 720 bytes `0x000..0x2CF`)**:
  - `+0x000..+0x004`: 1st-order feedback poles (`s_f1_a1`, `s_f2_a1`).
  - `+0x008..+0x01C`: Three 4× oversampler histories (`s_os3`, `s_os1`, `s_os2`).
  - `+0x020..+0x034`: Parameter targets and current values (`s_gain`, `s_tone`, `s_vol`).
  - `+0x038..+0x0EC`: Filter coefficients and delay lines (`s_f1`, `s_f2`, `s_mid_a`, `s_tone_a`, `s_gain`, `s_mid`, `s_tone`).
  - `+0x0F0..+0x18F`: 40-float AA FIR buffer 3 (`s_aa3_buf[40]`, 160 bytes).
  - `+0x190..+0x22F`: 40-float AA FIR buffer 1 (`s_aa1_buf[40]`, 160 bytes).
  - `+0x230..+0x2CF`: 40-float AA FIR buffer 2 (`s_aa2_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`)
  - `Tone` max scale: `0.75f`; `Volume` per-frame slew rate: `0.005f`
  - Hard clipper limits: `±4.25f` (Stage 2), `±2.5f` (Stage 5)
  - Piecewise-cubic thresholds: `0.5753f` and `1.5385f`
  - Output makeup gain: `1.5f`
- **Shared `global.c` Tables**:
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024690`): 40-tap `15 kHz` 4× decimation FIR coefficients used by all three oversampled stages.
