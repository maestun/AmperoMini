# Choruium B

**Choruium B** is a bass-oriented stereo chorus (inspired by the Boss CEB-3 Bass Chorus). It preserves low-end punch by keeping the dry path unfiltered while sending the wet path through a `1st`-order `~20 Hz` high-pass filter, a `3rd`-order BBD anti-aliasing filter, dual `300`-sample interpolated delay lines modulated `180°` out of phase by a triangle LFO with tap-tempo **Sync**, and `3rd`-order post-delay reconstruction filters blended by **E.Level**.

Decompiled source: [Choruium_B.c](../../../Components/Effects/Decompiled/FX3_MOD/Choruium_B.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[3]` *(primary)* | `ChoruiumB` | 4596 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x00040A25` | `0x00040BBD` |
| `FX1[40]` | `ChoruiumB` | 4596 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023E25` | `0x00023FBD` |
| `FX2_DRV[40]` | `ChoruiumB` | 4596 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A225` | `0x0002A3BD` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Depth** | `d = (knob[0] / 255.0f) * 0.7f` (`0.0 .. 0.7`), slewed per sample by `(target - cur) * 0.00022676f` | Scales delay modulation swing (`154.0 .. 154.0 + 91.0 * d` samples, up to `217.7` samples) |
| `knob[1]` | **Rate** | Free (`Sync != 1`): `inc = 2.2676e-6f + pow1_5[knob[1]] * 2.244924e-4f` (`0.1 .. 10.0 Hz`, slewed); Sync (`Sync == 1`): index `0..10` selects beat subdivision | Controls LFO frequency (`0.1 .. 10 Hz`) or tap-tempo note division |
| `knob[2]` | **E.Level** | `e = knob[2] / 255.0f` (`0.0 .. 1.0`), slewed per sample by `(target - cur) * 0.00022676f` | Linearly scales wet output blend (`dry + wet * e`) |
| `knob[3]` | **Sync** | `sync = (int32_t)knob[3]` (`0` = free Rate, `1` = tap-tempo sync) | Switches LFO rate calculation between `pow1_5[Rate]` and `tapTempo` beat divisions |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬─────────────────────────────────────────────────────────────────────►(+)─► data[i] (L)
             │                                                                       ▲
             ├─► 1st-Order HPF (~20 Hz) ─► 3rd-Order AA IIR ─┬─► Delay L [300] ─► 3rd-Order Post L ─► × E.Level
             │                                               │  (154 + 91·d·(1+tri)/2)
             │                                               │
             │                                               └─► Delay R [300] ─► 3rd-Order Post R ─► × E.Level
             │                                                  (154 + 91·d·(1-tri)/2) │
             └─────────────────────────────────────────────────────────────────────────►(+)─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Wet High-Pass & Anti-Aliasing (`s_hpf`, `s_aa`)**
   - Mono input `data[i]` passes directly to the dry output sum and feeds the wet branch:
     - **1st-order HPF (`s_hpf`)**: `b = [0.9985773f, -0.9985773f]`, `a = [1.0f, -0.9971545f]` (`~20 Hz` cutoff).
     - **3rd-order BBD AA IIR (`s_aa`)**: `b = [0.04490419f, 0.1347126f, 0.1347126f, 0.04490419f]`, `a = [1.0f, -1.229875f, 0.7447681f, -0.1556594f]` (unity DC gain).

2. **Triangle LFO & Tap-Tempo Sync**
   - When `Sync == 1`, `s_lfo_inc_target = 1.0f / (tapTempo[0] * 44.1f * subdiv)` using `knob[1]` (`0..10`) for `[4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25]` (default `1.0`).
   - Otherwise, `s_lfo_inc_target = 2.2676e-6f + pow1_5[knob[1]] * 2.244924e-4f` (`0.1 Hz` to `10.0 Hz`).
   - Computes complementary triangle waves in `[0, 1]`: `lfo_l = 0.5 * (1 + tri)`, `lfo_r = 0.5 * (1 - tri)` where $\text{tri} = \frac{2}{\pi}\arcsin(\sin(2\pi \cdot \text{inc} \cdot n))$.

3. **Stereo Delay Lines & Reconstruction (`s_delay_buf_l/r`, `s_post_l/r`)**
   - Modulated delays:
     - `delay_l = 154.0f + 91.0f * lfo_l * depth` (`154.0 .. 217.7` samples)
     - `delay_r = 154.0f + 91.0f * lfo_r * depth`.
   - Linearly interpolated `300`-sample circular buffers feed identical 3rd-order reconstruction filters (`s_post_l`, `s_post_r`, sharing `s_aa` coefficients).
   - Output mix: `data[i] = x_in + wet_l * e_level`, `data[i + 1] = x_in + wet_r * e_level`.

4. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` into stereo output `(data[i], data[i+1])` with `180°` out-of-phase modulation.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`FS`).
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, ~2640 bytes)**:
  - `+0x000..+0x057`: LFO counter/increment, parameter targets/currents, delay indices, `s_hpf`.
  - `+0x058..+0x9B7`: `s_delay_buf_l[300]` (`+0x058`) and `s_delay_buf_r[300]` (`+0x508`).
  - `+0x9B8..+0xA4F`: Coefficients and delay lines for `s_aa` and `s_post` (L/R).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (embedded at `0x0004114C`).
