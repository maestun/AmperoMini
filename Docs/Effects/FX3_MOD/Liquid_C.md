# Liquid C

**Liquid C** is a Roland Dimension C / Boss DC-2 style 4-mode spatial stereo chorus. It uses a single **Mode** selector (`0..3`) to choose between four preset LFO rate/depth combinations driving two `180°` out-of-phase triangle LFOs, dual `430`-sample BBD delay lines with `3rd`-order anti-aliasing and reconstruction filters, asymmetric wet high-pass mixing, and a cross-coupled stereo spatial feedback matrix.

Decompiled source: [Liquid_C.c](../../../Components/Effects/Decompiled/FX3_MOD/Liquid_C.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[2]` *(primary)* | `LiquidC` | 3300 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000405A5` | `0x000408CD` |
| `FX1[39]` | `LiquidC` | 3300 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x000239A5` | `0x00023CCD` |
| `FX2_DRV[39]` | `LiquidC` | 3300 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x00029DA5` | `0x0002A0CD` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mode** | Integer mode `0..3`:<br>`0`: `inc = 1.7939175e-5f` (`~0.396 Hz`), `depth = 0.5f`<br>`1`: `inc = 1.7939175e-5f` (`~0.396 Hz`), `depth = 0.7333333f`<br>`2`: `inc = 2.37232e-5f` (`~0.523 Hz`), `depth = 0.9f`<br>`3`: `inc = 2.37232e-5f` (`~0.523 Hz`), `depth = 1.0f` | Selects one of the 4 Dimension C preset LFO rate & modulation depth pairs |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► 3rd-Order Pre1 ─┬─► × 1.42 ─────────────────────────►(+)─► dry_sum
                               │                                     ▲
                               └─► 1st-Order Pre2 LPF ─┬─► × 0.214 ──┘
                                                       │
                                                       ▼
                                               3rd-Order AA IIR
                                                       │
                                       ┌───────────────┴───────────────┐
                                       ▼                               ▼
                              Delay 1 [430]                   Delay 2 [430]
                          (165 + 263·lfo1·depth)          (165 + 263·lfo2·depth)
                                       │                               │
                                       ▼                               ▼
                              3rd-Order Post 1                3rd-Order Post 2
                                       │                       ┌───────┴───────┐
                                       ▼                       ▼               ▼
                                  1st-Order HP1           1st-Order HP2   1st-Order HP3
                                       │                       │               │
                                       └──────►(+)◄─── × 1.2 ──┼───────────────┘
                                                │              │
                                              × 1.23         × 1.23
                                                │              │
                        dry_sum ───────────────►(+)           (+)◄──────────── dry_sum
                                                 │             │
                                        ┌───────►(-)          (-)◄──────┐
                                        │        │             │        │
                                        │        ▼             ▼        │
                                        │    Out1 Biquad   Out1 Biquad  │
                                        │       (L)           (R)       │
                                        │        ├──► data[i]  ├──► ×1.3 ─► data[i+1]
                                        │        ▼             ▼        │
                                        │    Out2 Biquad   Out2 Biquad  │
                                        │       (L)           (R)       │
                                        │        └─────────────┼────────┘
                                        └──────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Input Conditioning & Dry Blend (`s_pre1`, `s_pre2`)**
   - `s_pre1` (3rd-order IIR): `b = [-2.073246f, 1.904416f, 2.073208f, -1.904454f]`, `a = [1.0f, -0.9702294f, -0.4213815f, 0.3917196f]`.
   - `s_pre2` (1st-order LPF, `~106 Hz`): `b = [0.007521783f, 0.007521783f]`, `a = [1.0f, -0.9849564f]`.
   - `dry_sum = 1.42f * y_pre1 + 0.214f * y_pre2`.

2. **3rd-Order Anti-Aliasing & Dual Delay Lines (`s_aa`, `s_delay_buf_1/2`)**
   - `s_aa` (shared with `s_post1` and `s_post2`): `b = [0.3446668f, 1.034f, 1.034f, 0.3446668f]`, `a = [1.0f, 0.9776689f, 0.5547262f, 0.2249393f]`.
   - Two complementary triangle LFOs (`lfo1` initialized to `0.0`, dir `+1.0`; `lfo2` initialized to `1.0`, dir `-1.0`) bounce in `[0.0, 1.0]` by `±lfo_inc` per sample:
     - `delay_1 = 165.0f + 263.0f * lfo1 * depth` (`165.0 .. 428.0` samples)
     - `delay_2 = 165.0f + 263.0f * lfo2 * depth`.
   - Reads from two `430`-sample circular buffers with linear interpolation and filters through `s_post1` and `s_post2`.

3. **Wet High-Pass Filters & Asymmetric Mix (`s_hp1`, `s_hp2`, `s_hp3`)**
   - `hp1` (`post1`) and `hp2` (`post2`) share `b = [0.9867755f, -0.9867755f]`, `a = [1.0f, -0.973551f]` (`~188 Hz` HPF).
   - `hp3` (`post2`) uses `b = [0.9841059f, -0.9841059f]`, `a = [1.0f, -0.9682118f]` (`~227 Hz` HPF).
   - Asymmetric pre-matrix mix:
     - `mix_l = dry_sum + 1.23f * (hp1_out + 1.2f * hp3_out)`
     - `mix_r = dry_sum + 1.23f * hp2_out`.

4. **Cross-Coupled Stereo Output Matrix (`s_out1`, `s_out2`)**
   - `s_out1` (reconstruction LPF): `b = [-0.2007469f, -0.07802966f, 0.1227173f]`, `a = [1.0f, 0.01500791f, -0.8589486f]`.
   - `s_out2` (cross-feed HPF): `b = [-1.243918f, 2.382168f, -1.13825f]`, `a = [1.0f, -1.405728f, 0.4211772f]`.
   - `out1_l = out1(mix_l - out2_r_prev)`, `out2_l = out2(out1_l)`.
   - `out1_r = out1(mix_r - out2_l)`, `out2_r = out2(out1_r)`.
   - Outputs `data[i] = out1_l`, `data[i + 1] = out1_r * 1.3f`.

5. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` into true stereo `(data[i], data[i+1])`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`FS`).
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, ~3916 bytes)**:
  - `+0x000..+0x0A8`: LFO state, mode state, delay indices, `s_pre2`, `s_hp1..3`, and `s_out1/2` denominators.
  - `+0x0AC..+0xE1B`: `s_delay_buf_1[430]` (`+0x0AC`) and `s_delay_buf_2[430]` (`+0x764`).
  - `+0xE1C..+0xF4B`: Coefficients and delay lines for `s_pre1`, `s_aa`, `s_post1/2`, `s_out1` (L/R), and `s_out2` (L/R).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**: None.
