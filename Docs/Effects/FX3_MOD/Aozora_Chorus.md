# Aozora Chorus

**Aozora Chorus** is an analog BBD-style stereo chorus (inspired by the Boss CE-2 / Arion SCH-Z) featuring a 3-biquad pre-emphasis network with a **Tone** shelving control, a 4th-order BBD anti-aliasing filter with `0.35×` wet feedback, a dual-phase triangle LFO (`asin(sin(...))`) with tap-tempo **Sync**, modulated `260`-sample stereo delay lines, and two cascaded 3rd-order IIR post-delay reconstruction filters.

Decompiled source: [Aozora_Chorus.c](../../../Components/Effects/Decompiled/FX3_MOD/Aozora_Chorus.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[0]` *(primary)* | `AozoraChorus` | 5876 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x00040A25` | `0x00040DF5` |
| `FX1[37]` | `AozoraChorus` | 5876 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023E25` | `0x000241F5` |
| `FX2_DRV[37]` | `AozoraChorus` | 5876 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A225` | `0x0002A5F5` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Depth** | `d = 0.25f + (knob[0] / 255.0f) * 0.6f` (`0.25 .. 0.85`), slewed per sample by `(target - cur) * 0.00022676f` | Scales delay modulation swing (`2.0 .. 2.0 + 255 * d` samples, i.e., `~65.8` to `~218.8` samples max) |
| `knob[1]` | **Rate** | Free (`Sync != 1`): `inc = 2.2676e-6f + pow1_5[knob[1]] * 2.244924e-4f` (`0.1 .. 10.0 Hz`, slewed); Sync (`Sync == 1`): index `0..10` selects beat subdivision | Controls LFO frequency (`0.1 .. 10 Hz`) or tap-tempo note division |
| `knob[2]` | **Tone** | `t = knob[2] / 255.0f` (`0.0 .. 1.0`), lazy-updated | Sweeps the numerator coefficients of pre-filter stage 2 (`s_tone`) |
| `knob[3]` | **Sync** | `sync = (int32_t)knob[3]` (`0` = free Rate, `1` = tap-tempo sync) | Switches LFO rate calculation between `pow1_5[Rate]` and `tapTempo` beat divisions |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-Biquad 1 ─► Tone Biquad 2 ─► Pre-Biquad 3 ─┬─► Dry EQ Biquad ───────────────┐
                                                              │                                │
                 ┌──────────── × 0.35 (wet_l_prev) ──────────►(+)                              │
                 │                                            │                                │
                 │                                            ▼                                │
                 │                                 4th-Order BBD AA IIR                        │
                 │                                            │                                │
                 │                                  ┌─────────┴─────────┐                      │
                 │                                  ▼                   ▼                      │
                 │                         Delay L [260]       Delay R [260]                   │
                 │                      (2 + d·255·(1+tri)/2) (2 + d·255·(1-tri)/2)            │
                 │                                  │                   │                      │
                 │                                  ▼                   ▼                      │
                 │                         Post IIR3 #1 (L)    Post IIR3 #1 (R)                │
                 │                                  │                   │                      │
                 │                                  ▼                   ▼                      │
                 └──────────────────────── Post IIR3 #2 (L)    Post IIR3 #2 (R)                │
                                                    │                   │                      │
                                                    ▼                   ▼                      │
                                            data[i] = L+Dry     data[i+1] = R+Dry ◄────────────┘
```

### Stage-by-Stage Breakdown

1. **Pre-Emphasis & Tone Conditioning (`s_pre1`, `s_tone`, `s_pre3`)**
   - Processes mono left input `data[i]` through three cascaded Direct Form I biquads:
     - **Stage 1 (`s_pre1`)**: `b = [-3.554754f, -0.2020532f, 3.3527f]`, `a = [1.0f, -0.3003005f, -0.2955931f]`.
     - **Stage 2 (`s_tone`)**: Recomputed lazily whenever `s_tone_cur != s_tone_target` (`t = knob[2] / 255.0f`):
       - `b0 = 0.0281267f + 0.8888539f * t`
       - `b1 = 0.002098434f - 1.777708f * t`
       - `b2 = 0.8888539f * t - 0.02602826f`
       - `a = [1.0f, -1.847256f, 0.8514533f]` (DC gain = `1.0` across all `t`; Nyquist zero at `t = 0`).
     - **Stage 3 (`s_pre3`)**: `b = [2.491296f, -4.916235f, 2.424939f]`, `a = [1.0f, -1.931303f, 0.9314535f]`.

2. **Dry Conditioning Path (`s_dry_eq`)**
   - Taps `y3` (output of `s_pre3`) into a biquad with `b = [-0.1837262f, -0.05251121f, 0.131215f]`, `a = [1.0f, -0.07804453f, -0.816933f]` (phase- and tone-matching dry blend).

3. **4th-Order BBD Anti-Aliasing Filter (`s_bbd_aa`)**
   - Sums `y3 + 0.35f * s_wet_l` (feedback from the previous left wet output) and filters via a 4th-order IIR:
     - `b = [0.04354177f, 0.08708353f, 0.0f, -0.08708353f, -0.04354177f]`
     - `a = [1.0f, -2.182001f, 1.900185f, -0.856479f, 0.1406887f]`.

4. **Triangle LFO & Tap-Tempo Sync**
   - When `Sync == 1`, `s_lfo_inc_target = 1.0f / (tapTempo[0] * 44.1f * subdiv)` with subdivision table for `knob[1]` (`0..10`):
     `[4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 1/3]` (default `1.0`).
   - Otherwise, `s_lfo_inc_target = 2.2676e-6f + pow1_5[knob[1]] * 2.244924e-4f` (`0.1 Hz` to `10.0 Hz` at `44.1 kHz`).
   - Computes an exact triangle wave in `[-1.0, +1.0]`:
     $$\text{tri} = \frac{2}{\pi}\arcsin\!\left(\sin(2\pi \cdot \text{inc} \cdot n)\right)$$
     wrapping integer counter `n` when `(float)n >= 1.0f / inc`.
   - Generates complementary unipolar swings in `[0, 255]`: `lfo_l = 0.5 * (1 + tri) * 255.0f`, `lfo_r = 0.5 * (1 - tri) * 255.0f`.

5. **Stereo Interpolated Delay Lines & 6th-Order Reconstruction**
   - Writes `aa_out` into two `260`-sample circular buffers (`s_delay_buf_l`, `s_delay_buf_r`) and reads with linear fractional interpolation at delays `2.0f + lfo_l * depth` and `2.0f + lfo_r * depth`.
   - Filters each channel through two cascaded 3rd-order IIR reconstruction filters (`s_post1`, `s_post2`):
     - `s_post1`: `b = [0.03394702f, 0.1018411f, 0.1018411f, 0.03394702f]`, `a = [1.0f, -1.287718f, 0.8553271f, -0.2322126f]`
     - `s_post2`: `b = [-0.218526f, 0.1560686f, 0.218526f, -0.1560686f]`, `a = [1.0f, -1.051961f, -0.7409242f, 0.7956243f]`.
   - Stores `s_wet_l` and `s_wet_r` and outputs `data[i] = wet_l + dry_out`, `data[i + 1] = wet_r + dry_out`.

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` into stereo output `(data[i], data[i+1])` with `180°` out-of-phase L/R modulation.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (`FS`).
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, ~2584 bytes)**:
  - `+0x000..+0x043`: LFO counter/increment, cached wet outputs, parameter targets/currents, delay indices.
  - `+0x044..+0x063`: Feedback/denominator coefficients for `s_pre1`, `s_tone`, `s_pre3`, `s_dry_eq`.
  - `+0x064..+0x883`: `s_delay_buf_l[260]` (`+0x064`) and `s_delay_buf_r[260]` (`+0x474`).
  - `+0x884..+0xA17`: Numerator/denominator coefficients and delay lines for `s_pre1`, `s_tone`, `s_pre3`, `s_bbd_aa`, `s_dry_eq`, `s_post1` (L/R), and `s_post2` (L/R).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (embedded at `0x0004163C`).
