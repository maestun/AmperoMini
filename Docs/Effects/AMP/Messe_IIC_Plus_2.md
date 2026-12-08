# Messe IIC+ 2

**Messe IIC+ 2** is Channel 2 (tightened crunch/overdrive voicing) of a Mesa/Boogie Mark IIC+ guitar amplifier model. It shares the core topology of [Messe IIC+ 1](Messe_IIC_1.md), substituting a tighter high-pass input voicing biquad (`s_pre1`) for focused low-end attack and slewing the 3rd-order `Bass`/`Middle`/`Treble` tone stack once per block (`±0.004f`) instead of per sample.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[22]` *(primary)* | `MesseIICPlus2` | 12472 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031385` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), slewed per sample by `±0.0001f` | Controls the 1st-order bright/volume shelving stage (`s_drive`) immediately before the `4×` clipper. |
| `knob[1]` | `Presence` | `p = knob[1] / 255.0f` (`0.0..1.0`, clamped to `0.01f` if `0.0f`) | Recomputes the 2nd-order bilinear `1.5 kHz` Presence shelving network (`s_pres`) when changed. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Linear output volume right after the `4×` FIR decimator and before the Presence/post-EQ stages. |
| `knob[3]` | `Bass` | `b = pow4[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), slewed once per block by `±0.004f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`) once per block. |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed once per block by `±0.004f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`) once per block. |
| `knob[5]` | `Treble` | `t = 0.01f + 0.99f * pow3[knob[5]]` (`0.01..1.0`), slewed once per block by `±0.004f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`) once per block. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 (Tight) ─► 2 kHz Butterworth LPF ─► 3rd-Order Tone Stack (Bass/Mid/Treble)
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
                                                         × Master ─► Presence 2nd-Order Shelf
                                                                    │
                                                                    ▼
                                                         Post-EQ 1..6 ─┬─► data[i] (L)
                                                                       └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Conditioning (`s_pre1`, `s_pre2`)**
   - **Pre-EQ 1** *(Channel 2 voicing)*: $b = [2509.014,\; -5004.283,\; 2495.272]$, $a = [1,\; -1.989044,\; 0.9890789]$ (higher-Q / tighter sub-bass roll-off compared to `Messe_IIC_1`).
   - **Pre-EQ 2**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.2849517\text{ rad/sample}$ ($f_c \approx 2000\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.

2. **3rd-Order Interactive Tone Stack (`s_tone`)**
   - `s_bass_cur`, `s_mid_cur`, and `s_treble_cur` slew once per `process` block by `±0.004f` (prior to the sample loop) and recompute `s_tone` (`sub_00031CEC`) using the same coefficient matrix as `Messe_IIC_1`.

3. **Gain-Dependent Bright/Volume Shelving Filter (`s_drive`)**
   - Recomputed per sample while `s_gain_cur != s_gain_target`: $b_0 = g^2 - 1.094482 g$, $b_1 = 0.9055178 g - g^2$, $a_0 = g^2 - g - 0.09448224$, $a_1 = g - g^2 - 0.09448224$.

4. **4× Oversampled Asymmetric Tube Clipper & FIR Decimation**
   - Identical to `Messe_IIC_1`: 4× linear interpolation (`diff = (x[n] - x[n-1])/3`), asymmetric exponential clipping (`k_pos = -5.0f`, `k_neg = -4.0f`, `±1.3f` ceiling via 10 squarings of `1 + k*|u|/1024`), and 40-tap FIR decimation (`coeffAntiAliasing4x15k`).

5. **Master Volume, Presence & Six Post-EQ Biquads**
   - Scales by `s_master_cur`, passes through the 2nd-order `1.5 kHz` Presence network (`sub_0003207C`, updated instantaneously when `knob[1]` changes), and cascades through the same six fixed post-EQ biquads (`s_post1..s_post6`) as `Messe_IIC_1`.

6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-block tone-stack slewing (`Bass`, `Middle`, `Treble`) and per-sample `Gain`/`Master` slewing continue to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 712 bytes / 178 floats)**:
  - `+0x000..+0x034`: clipper interpolation history and 6 knob targets/current/slewed values.
  - `+0x038..+0x224`: coefficients and delay lines for `s_drive`, `s_tone`, `s_pre1`, `s_pre2`, `s_pres`, and `s_post1..s_post6`.
  - `+0x228..+0x2C4`: `s_aa_y[40]` 4× decimation FIR delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kMesseIic2Inv255 = 1.0f / 255.0f` (`PLUGIN+0x2DEC`)
  - Per-block slew step = `0.004f` (`Bass`, `Middle`, `Treble`); per-sample slew step = `0.0001f` (`Gain`, `Master`)
  - Pre-LPF $\omega_0 = 0.2849517\text{ rad/sample}$, $2Q = 1.414$; Presence $\omega_0/2 = 0.1068569\text{ rad}$
  - Clipper thresholds `±1.3f`, positive knee `5.0f`, negative knee `4.0f`, scale `0.0009765625f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x000321EC`)
  - `pow3[256]` (`0x000325EC`)
  - `pow4[256]` (`PLUGIN+0x29EC`, `0x000329EC`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032DF0`)

Source: [Messe_IIC_Plus_2.c](../../../Components/Effects/Decompiled/AMP/Messe_IIC_Plus_2.c)
