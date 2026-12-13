# Messe IIC+ 3

**Messe IIC+ 3** is Channel 3 (lead / mid-shifted voicing) of a Mesa/Boogie Mark IIC+ guitar amplifier model. It retains the same `2 kHz` input LPF, `Gain`-dependent bright/volume filter, `4×` oversampled asymmetric tube clipper, `1.5 kHz` Presence network, and six post-EQ biquads as [Messe IIC+ 1](Messe_IIC_1.md), while re-voicing the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`sub_00031D10`) and adding per-sample slewing (`±0.0001f`) to the `Presence` parameter.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[23]` *(primary)* | `MesseIICPlus3` | 12508 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031385` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Controls the 1st-order bright/volume shelving stage (`s_drive`) immediately before the `4×` clipper. |
| `knob[1]` | `Presence` | `p = knob[1] / 255.0f` (`0.0..1.0`, clamped to `0.01f` if `0.0f`), slewed per sample by `±0.0001f` | Recomputes the 2nd-order bilinear `1.5 kHz` Presence shelving network (`s_pres`) smoothly per sample. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linear output volume right after the `4×` FIR decimator and before the Presence/post-EQ stages. |
| `knob[3]` | `Bass` | `b = pow4[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Updates the mid-shifted 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the mid-shifted 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = 0.01f + 0.99f * pow3[knob[5]]` (`0.01..1.0`), slewed per sample by `±0.0001f` | Updates the mid-shifted 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► 2 kHz Butterworth LPF ─► 3rd-Order Tone Stack (Ch.3 Mid-Shift)
                                                            │
                                                            ▼
                                                 Gain 1st-Order Bright/Vol
                                                            │
                                                            ▼
                                                 4× Linear Upsample (176.4 kHz)
                                                            │
                                                            ▼
                                                 Asymmetric Tube Clipper (±1.3)
                                                            │
                                                            ▼
                                                 40-Tap FIR Decimator (coeffAntiAliasing4x15k)
                                                            │
                                                            ▼
                                                 × Master ─► Presence 2nd-Order Shelf (Slewed)
                                                            │
                                                            ▼
                                                 Post-EQ 1..6 ─┬─► data[i] (L)
                                                               └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning (`s_pre1`, `s_pre2`)**
   - Identical to `Messe_IIC_1`: `s_pre1` ($b = [2465.733,\; -4912.225,\; 2446.552]$, $a = [1,\; -1.956369,\; 0.9569137]$) followed by the `2 kHz` 2nd-order RBJ Butterworth LPF (`s_pre2`, $\omega_0 = 0.2849517\text{ rad/sample}$, $2Q = 1.414$).

2. **Mid-Shifted 3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed per sample while `s_bass_cur`, `s_mid_cur`, or `s_treble_cur` are slewing (`±0.0001f` per sample). Uses the Channel 3 coefficient matrix (`sub_00031D10`) with shifted Bass/Mid component ratios (e.g., `1.049664 b` vs `1.186095 b` in `a0`, `0.1445805 b*m` vs `0.1581859 b*m` in `b0`) while preserving the same `t^2` and `b*m*t^2` high-frequency terms.

3. **Gain-Dependent Bright/Volume Shelving Filter (`s_drive`)**
   - Identical to `Messe_IIC_1` and `Messe_IIC_2`: $b_0 = g^2 - 1.094482 g$, $b_1 = 0.9055178 g - g^2$, $a_0 = g^2 - g - 0.09448224$, $a_1 = g - g^2 - 0.09448224$.

4. **4× Oversampled Asymmetric Tube Clipper & FIR Decimation**
   - Identical to `Messe_IIC_1` and `Messe_IIC_2`: 4× linear interpolation (`diff = (x[n] - x[n-1])/3`), asymmetric exponential clipping (`k_pos = -5.0f`, `k_neg = -4.0f`, `±1.3f` ceiling via 10 squarings of `1 + k*|u|/1024`), and 40-tap FIR decimation (`coeffAntiAliasing4x15k`).

5. **Master Volume, Slewed Presence & Six Post-EQ Biquads**
   - Scales by `s_master_cur`, passes through the 2nd-order `1.5 kHz` Presence network (`sub_000320A0`, here slewed smoothly per sample by `±0.0001f`), and cascades through the same six fixed post-EQ biquads (`s_post1..s_post6`).

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing for all 6 knobs (`Gain`, `Master`, `Bass`, `Middle`, `Treble`, `Presence`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 712 bytes / 178 floats)**:
  - `+0x000..+0x034`: clipper interpolation history and 6 knob targets/current/slewed values.
  - `+0x038..+0x224`: coefficients and delay lines for `s_drive`, `s_tone`, `s_pre1`, `s_pre2`, `s_pres`, and `s_post1..s_post6`.
  - `+0x228..+0x2C4`: `s_aa_y[40]` 4× decimation FIR delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kMesseIic3Inv255 = 1.0f / 255.0f` (`PLUGIN+0x2E10`)
  - Per-sample slew step = `0.0001f` (all 6 knobs: `Gain`, `Master`, `Bass`, `Middle`, `Treble`, `Presence`)
  - Pre-LPF $\omega_0 = 0.2849517\text{ rad/sample}$, $2Q = 1.414$; Presence $\omega_0/2 = 0.1068569\text{ rad}$
  - Clipper thresholds `±1.3f`, positive knee `5.0f`, negative knee `4.0f`, scale `0.0009765625f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x00032210`)
  - `pow3[256]` (`0x00032610`)
  - `pow4[256]` (`PLUGIN+0x2A10`, `0x00032A10`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032E14`)

Source: [Messe_IIC_Plus_3.c](../../../Components/Effects/Decompiled/AMP/Messe_IIC_Plus_3.c)
