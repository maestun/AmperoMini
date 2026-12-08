# Bit Krusher

**Bit Krusher** is a lo-fi digital degradation effect combining a slewed sample-rate reducer (**Krush**), a variable bit-depth quantizer (**Bit**, `16` down to `4` bits), dual post-quantization Butterworth tone filters (**Hi Cut** and **Lo Cut**), and a quadratic wet/dry **Mix** stage.

Decompiled source: [Bit_Krusher.c](../../../Components/Effects/Decompiled/FX3_MOD/Bit_Krusher.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[26]` *(primary)* | `BitKrusher` | 7740 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x00041085` | `0x000412B1` |
| `FX1[18]` | `BitKrusher` | 7740 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00024485` | `0x000246B1` |
| `FX2_DRV[34]` | `BitKrusher` | 7700 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A885` | `0x0002AAB1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `m = knob[0] / 255.0f` (`0.0 .. 1.0`) | Quadratic dry/wet crossfade balance |
| `knob[1]` | **Krush** | `k = pow3[knob[1]] * 0.9f`, `period = (int)(2.0f + k * 254.0f)` (`2 .. 230` samples) | Sample-and-hold downsampling factor (`~22.05 kHz` down to `~191.7 Hz`), slewed by `±1.0f`/sample |
| `knob[2]` | **Bit** | `b = 1.0f - (knob[2] / 255.0f) * 0.8f` (`1.0 .. 0.2`), `bits = round(1.0f + 15.0f * b)` (`16 .. 4`) | Bit-depth reduction (`16`-bit at `0` down to `4`-bit at `255`) |
| `knob[3]` | **Hi Cut** | `h = 1.0f - knob[3] / 255.0f` (`1.0 .. 0.0`), `fc = 500 + 4500 * h` (`5000 .. 500 Hz`) | Post-crusher 2nd-order Butterworth LPF cutoff |
| `knob[4]` | **Lo Cut** | `l = knob[4] / 255.0f` (`0.0 .. 1.0`), `fc = 200 + 300 * l` (`200 .. 500 Hz`) | Post-crusher 2nd-order Butterworth HPF cutoff |

## DSP Signal Flow & Algorithm

```text
                ┌───────────────────────── Dry ─────────────────────────┐
                │                                                       ▼
data[i] (L) ────┼─► Sample-Rate Reducer ─► Bit Quantizer ─► Hi Cut ─► Lo Cut ─► Quadratic ─┬─► data[i] (L)
                    (Hold 2..230 smp)      (4..16 bits)     (LPF)     (HPF)       Mix      └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Sample-Rate Reduction (Sample-and-Hold)**
   - Target hold period in samples is `krush_target = (int32_t)(2.0f + (pow3[knob[1]] * 0.9f) * 254.0f)` (`2 .. 230` samples).
   - `s_krush_cur` slews toward `krush_target` by `±1.0f` per sample.
   - When `s_hold_cnt >= s_krush_cur`, the overshoot `diff = s_hold_cnt - s_krush_cur` linearly blends the new input with the previous held value: `held = (1.0f - diff) * in_l + s_held_sample * diff`, updates `s_held_sample`, and wraps `s_hold_cnt = diff + 1.0f`.

2. **Bit-Depth Quantizer**
   - Computes rounded integer bit depth `bits = (int32_t)((double)(1.0f + s_bit_cur * 15.0f) + 0.5)` (`4 .. 16` bits).
   - Computes quantization steps `levels = (int32_t)(powf(2.0f, (float)bits) - 1.0f)` (`15 .. 65535`).
   - Quantizes sample magnitude symmetrically: `q_step = (uint32_t)(int32_t)((double)(fabsf(held) * levels) + 0.5)`, `quant = ((float)q_step / (float)levels) * sign(held)`.

3. **Post-Quantization Hi-Cut LPF & Lo-Cut HPF**
   - Both filters are 2nd-order Butterworth biquads (`Q = 0.707` via `alpha = sin(w0) / 1.414f`) updated lazily when `s_hicut_target` or `s_locut_target` changes:
     - **Hi Cut LPF (`s_lpf`)**: `fc = 500.0f + (1.0f - knob[3]/255.0f) * 4500.0f` (`5000 Hz` down to `500 Hz`).
     - **Lo Cut HPF (`s_hpf`)**: `fc = 200.0f + (knob[4]/255.0f) * 300.0f` (`200 Hz` up to `500 Hz`).

4. **Quadratic Mix Law**
   - Uses a `50%` midpoint quadratic crossfade:
     - If `mix < 0.5f`: `out = dry + wet * (4.0f * mix * mix)` (full dry, quadratic wet fade-in).
     - If `mix >= 0.5f`: `out = wet + dry * (4.0f * (1.0f - mix) * (1.0f - mix))` (full wet, quadratic dry fade-out).

5. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, 148 bytes / 37 floats)**:
  - `+0x000..+0x030`: Sample-and-hold state (`s_hold_cnt`, `s_held_sample`, `s_krush_cur`) and knob targets/caches.
  - `+0x034..+0x060`: Hi-Cut LPF biquad coefficients (`b[3]`, `a[3]`) and delay lines (`x[3]`, `y[3]`).
  - `+0x064..+0x090`: Lo-Cut HPF biquad coefficients (`b[3]`, `a[3]`) and delay lines (`x[3]`, `y[3]`).
- **SDRAM Buffers**: None used.
- **Shared `global.c` Tables**: `pow3[256]` (matched at `0x00041C78`).
