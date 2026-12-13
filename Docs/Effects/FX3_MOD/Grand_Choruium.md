# Grand Choruium

**Grand Choruium** is an analog BBD-style stereo chorus (inspired by the Boss CE-1 / Roland JC-120 Chorus Ensemble) featuring a `1st`-order high-frequency pre-emphasis stage, dual `3rd`-order BBD anti-aliasing filters with `0.9×` per-channel feedback, a dual-phase triangle LFO (`asin(sin(...))`) with tap-tempo **Sync**, `300`-sample stereo interpolated delay lines, a depth-coupled `1st`-order lowpass filter, `4th`-order BBD reconstruction filters, and an LFO-coupled stereo amplitude shimmer (`0.85 + 0.15 * lfo`) scaled by **E. Level**.

Decompiled source: [Grand_Choruium.c](../../../Components/Effects/Decompiled/FX3_MOD/Grand_Choruium.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[1]` *(primary)* | `GrandChoruium` | 7272 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x00040A25` | `0x00040CA1` |
| `FX1[38]` | `GrandChoruium` | 7272 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023E25` | `0x000240A1` |
| `FX2_DRV[38]` | `GrandChoruium` | 7272 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A225` | `0x0002A4A1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Depth** | `d = 0.1f + (knob[0] / 255.0f) * 0.6f` (`0.1 .. 0.7`), slewed `±0.001f` per frame | Scales delay modulation swing (`82.0 .. 82.0 + 174.0 * d` samples) and updates the depth-coupled `1st`-order LPF denominator |
| `knob[1]` | **Rate** | Free (`Sync != 1`): `inc = 2.2676e-6f + pow1_5[knob[1]] * 2.244924e-4f` (`0.1 .. 10.0 Hz`, slewed); Sync (`Sync == 1`): index `0..10` selects beat subdivision | Controls LFO frequency (`0.1 .. 10 Hz`) or tap-tempo note division |
| `knob[2]` | **E. Level** | `e = knob[2] / 255.0f` (`0.0 .. 1.0`), slewed per sample by `(target - cur) * 0.00022676f` | Linearly scales wet output blend (`0.68 * e`) |
| `knob[3]` | **Sync** | `sync = (int32_t)knob[3]` (`0` = free Rate, `1` = tap-tempo sync) | Switches LFO rate calculation between `pow1_5[Rate]` and `tapTempo` beat divisions |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × 0.25 ─► 1st-Order Pre-Emphasis ─┬─► × 0.066666 ──────────────────────────────────────────┐
                                                 │                                                        │
                 ┌──────── × 0.9 (wet_l_prev) ──►(+)─► 3rd-Order AA (L) ─► Delay L [300]                  │
                 │                                                      (82 + 174·d·(1+tri)/2)            │
                 │                                                            │                           │
                 │                                                            ▼                           │
                 │                                                     Depth LPF (L) ─► 4th-Order Post L │
                 │                                                                         │              │
                 └─────────────────────────────────────────────────────────────────────────┼─► × AM_L ───►(+)─► data[i] (L)
                                                                                           │              │
                 ┌──────── × 0.9 (wet_r_prev) ──►(+)─► 3rd-Order AA (R) ─► Delay R [300]   │              │
                 │                                                      (82 + 174·d·(1-tri)/2)            │
                 │                                                            │                           │
                 │                                                            ▼                           │
                 │                                                     Depth LPF (R) ─► 4th-Order Post R │
                 │                                                                         │              │
                 └─────────────────────────────────────────────────────────────────────────┴─► × AM_R ───►(+)─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Scaling & 1st-Order Pre-Emphasis (`s_pre1`)**
   - Scales mono input `data[i]` by `0.25f` and filters via a 1st-order IIR:
     - `b = [47.88689f, -47.88208f]`, `a = [1.0f, -0.995187f]` (unity DC gain `~1.0`, high-frequency boost `+33.6 dB`).
   - Feeds `y_pre1 * 0.066666f` directly to both output channels as the dry path.

2. **Dual-Channel 3rd-Order BBD Anti-Aliasing (`s_aa`)**
   - Sums `y_pre1 + 0.9f * wet_prev` separately for L and R and filters through a 3rd-order IIR:
     - `b = [0.1231729f, 0.1405277f, -0.08846341f, -0.1058182f]`
     - `a = [1.0f, -1.365546f, 0.7855644f, -0.1978773f]`.

3. **Triangle LFO & Tap-Tempo Sync**
   - When `Sync == 1`, `s_lfo_inc_target = 1.0f / (tapTempo[0] * 44.1f * subdiv)` using `knob[1]` (`0..10`) for `[4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25]` (default `1.0`).
   - Otherwise, `s_lfo_inc_target = 2.2676e-6f + pow1_5[knob[1]] * 2.244924e-4f` (`0.1 Hz` to `10.0 Hz`).
   - Computes complementary triangle waves in `[0, 1]`: `lfo_l = 0.5 * (1 + tri)`, `lfo_r = 0.5 * (1 - tri)` where $\text{tri} = \frac{2}{\pi}\arcsin(\sin(2\pi \cdot \text{inc} \cdot n))$.

4. **Interpolated Delay Lines, Depth-Coupled LPF & 4th-Order Reconstruction**
   - Writes `aa_l`, `aa_r` into two `300`-sample circular buffers (`s_delay_buf_l`, `s_delay_buf_r`) and reads with linear interpolation at delays:
     - `delay_l = 82.0f + 174.0f * lfo_l * depth` (`82.0 .. 203.8` samples)
     - `delay_r = 82.0f + 174.0f * lfo_r * depth`
   - Applies a depth-coupled 1st-order LPF (`b = [0.605526f, 0.605526f]`, `a = [depth + 2.605526f, -depth - 1.394474f]`, unity DC gain), updated whenever `s_depth_cur != s_depth_target`.
   - Applies a 4th-order BBD reconstruction filter (`s_post`):
     - `b = [0.0257303f, 0.1029212f, 0.1543818f, 0.1029212f, 0.0257303f]`
     - `a = [1.0f, -0.09892656f, -0.2396467f, -0.106889f, -0.1428529f]`.

5. **Output Mix with LFO Amplitude Shimmer**
   - Evaluates the final output in double precision:
     - `data[i] = y_pre1 * 0.066666f + wet_l * (0.85f + 0.15 * lfo_l) * 0.68f * e_level`
     - `data[i + 1] = y_pre1 * 0.066666f + wet_r * (0.85f + 0.15 * lfo_r) * 0.68f * e_level`.

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` into stereo output `(data[i], data[i+1])`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`FS`).
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, ~2744 bytes)**:
  - `+0x000..+0x087`: LFO state, parameter targets/currents, delay indices, `s_pre1`, and `s_depth_lpf`.
  - `+0x088..+0x9E7`: `s_delay_buf_l[300]` (`+0x088`) and `s_delay_buf_r[300]` (`+0x538`).
  - `+0x9E8..+0xAB7`: Coefficients and delay lines for `s_aa` (L/R) and `s_post` (L/R).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (embedded at `0x00041B8C`).
