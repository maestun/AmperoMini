# Big Pie

**Big Pie** is an Electro-Harmonix Big Muff Pi-style dual-stage transistor fuzz/distortion model. It shapes the incoming mono guitar signal through a fixed low-mid-emphasis input biquad, a `Sustain`-scaled `1.56 Hz` DC-blocking high-pass filter, and a second fixed pre-emphasis biquad before driving two cascaded `4×` oversampled (`176.4 kHz`) dual-curve piecewise-rational transistor clippers (`waveshape_bigpie`) separated by an inter-stage shaping biquad and each decimated with a `40`-tap `15 kHz` anti-aliasing FIR (`coeffAntiAliasing4x15k`). A `64`-step `Tone` biquad sweeps from dark low-pass through the classic Big Muff mid scoop to bright high-pass before linear `Volume` output scaling.

Decompiled source: [Big_Pie.c](../../../Components/Effects/Decompiled/FX1/Big_Pie.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[25]` *(primary)* | `BigPie` | 5204 B | `0x00023800` | `0x20016C00` | `0x80780000` *(unused)* | `0x00023A85` | `0x00023BA5` |
| `FX2_DRV[4]` | `BigPie` | 5204 B | `0x00029C00` | `0x20019000` | `0x803E0000` *(unused)* | `0x00029E85` | `0x00029FA5` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Sustain** | `s_sustain_table[knob[0] >> 2]` (`0.01768 .. 1.49100`); `s = (float)knob[0] * 0.003921569f` drives `blend` | Sets Stage 2 HPF gain and morphs both 4× oversampled waveshapers via `blend` |
| `knob[1]` | **Tone** | `s_tone_bq_table[knob[1] >> 2][0..2]` (`64`-entry LUT for `b[0..2]`) | Sweeps Stage 7 2nd-order Tone biquad from dark (`-22.9 dB` @ `10 kHz`), mid-scooped (`-10.5 dB` @ `1 kHz`), to bright (`-16.3 dB` @ `100 Hz`) |
| `knob[2]` | **Volume** | `(float)knob[2] * 0.003921569f` (`0.0 .. 1.0`), slewed `±0.005f` / frame | Linear output level scaling (`out = y7 * s_vol_cur`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre-EQ BQ1] ─► [Sustain HPF ~1.56 Hz] ─► [Pre-EQ BQ2]
                                                               │
                                                               ▼
                                                    [4× Linear Upsample]
                                                               │
                                                               ▼
                                                    [Waveshaper 1 (blend)]
                                                               │
                                                               ▼
                                                    [40-Tap 15kHz AA FIR 1]
                                                               │
                                                               ▼
                                                     [Inter-Stage BQ3]
                                                               │
                                                               ▼
                                                    [4× Linear Upsample]
                                                               │
                                                               ▼
                                                    [Waveshaper 2 (blend)]
                                                               │
                                                               ▼
                                                    [40-Tap 15kHz AA FIR 2]
                                                               │
                                                               ▼
data[i] (L), data[i+1] (R) ◄────── [× Volume] ◄────── [Tone Biquad BQ4]
```

### Stage-by-Stage Breakdown

1. **Per-Frame Parameter Computation**
   - `Sustain` (`knob[0]`) indexes the 64-entry `s_sustain_table` (`knob[0] >> 2`) to set the Stage 2 HPF feedforward gain (`0.01768f` to `1.490995f`), and computes the normalized `sustain = (float)knob[0] * 0.003921569f` used to evaluate the waveshaper morph weight (`inv = 1.0f / (1.0f + 10.0f * sustain)`):
     $$\text{blend} = 0.34377 - 0.54302\,s + 0.186192\,s^2 + 0.092401\,\text{inv} + 0.56383\,\text{inv}^2$$
   - `Tone` (`knob[1] >> 2`) selects the 3 numerator coefficients `{b0, b1, b2}` from `s_tone_bq_table[64][3]`.
   - `Volume` (`knob[2]`) scales linearly by `0.003921569f` and ramps toward its target by `±0.005f` once per frame.

2. **Pre-EQ Biquad 1 (Stage 1)**
   - Normalized Direct Form I biquad (`a0 = 1.0`):
     $$b = [-0.5437,\; 0.0,\; 0.5437], \quad a = [1.0,\; -1.8669,\; 0.8672]$$
     (`+18.2 dB` @ `200 Hz`, `+15.3 dB` @ `1 kHz`, `-3.45 dB` @ `10 kHz`).

3. **Sustain-Scaled 1st-Order HPF (Stage 2)**
   - 1st-order DC/sub-bass HPF ($f_c \approx 1.56\text{ Hz}$ at `44.1 kHz`):
     $$b = [g_{\text{sus}},\; -g_{\text{sus}}], \quad a = [1.0,\; -0.99977726]$$

4. **Pre-Clip Biquad 2 & Inter-Stage Biquad 3 (Stages 3 & 5)**
   - Both stages share the same fixed Direct Form I biquad coefficients (`a0 = 1.0`):
     $$b = [-1.8678,\; 0.0,\; 1.8678], \quad a = [1.0,\; -1.7147,\; 0.7149]$$
     (`+22.3 dB` @ `200 Hz`, `+21.6 dB` @ `1 kHz`, `+7.88 dB` @ `10 kHz`).

5. **Dual 4× Oversampled Transistor Waveshapers & AA FIRs (Stages 4 & 6)**
   - Each stage linearly upsamples between `x_prev` and `x_cur` by `4×` (`dx = (x_cur - x_prev) / 3.0f`), evaluates `waveshape_bigpie(u, blend)` across 6 continuous piecewise rational intervals (`u < -4.0`, `[-4.0, -0.6)`, `[-0.6, 0.0)`, `[0.0, 0.45]`, `(0.45, 5.0)`, `u >= 5.0`), and blends curves `c0` and `c1` via `(1.0f - blend) * c0 + blend * c1`.
   - Each stage pushes the 4 clipped sub-samples into a 40-tap FIR delay line (`s_aa1_buf[40]` / `s_aa2_buf[40]`) and decimates via dot product with `coeffAntiAliasing4x15k[40]`.

6. **Tone Biquad 4 & Output Volume (Stages 7–8)**
   - Normalized Direct Form I biquad with `s_tone_bq_table[knob[1] >> 2]` numerator and fixed denominator:
     $$a = [1.0,\; -1.6049891,\; 0.63677901]$$
   - Output is multiplied by `s_vol_cur` and written dual-mono to `data[i]` and `data[i + 1]`.

7. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through); `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clippers).
- **DTCM (`FX1_RAM` @ `0x20016C00` / `FX2_RAM` @ `0x20019000`, 528 bytes `0x000..0x20F`)**:
  - `+0x000..+0x024`: Oversampling state (`s_os1_x_cur/prev`, `s_bq3_y_last`, `s_os2_x_prev`) and `s_vol_cur`.
  - `+0x028..+0x03C`: Filter coefficients (`s_bq1_a`, `s_hpf_b`, `s_bq2_a`).
  - `+0x040..+0x0CC`: Biquad and HPF delay lines/coefficients (`bq1`, `hpf`, `bq2`, `bq3`, `bq4`).
  - `+0x0D0..+0x16F`: Stage 4 40-tap anti-aliasing FIR buffer (`s_aa1_buf[40]`, 160 bytes).
  - `+0x170..+0x20F`: Stage 6 40-tap anti-aliasing FIR buffer (`s_aa2_buf[40]`, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants & Plugin-Local Tables**:
  - `0.003921569f` (`1/255`), volume slew `0.005f` / frame
  - `s_hpf_a1 = -0.99977726f` (`PLUGIN+0xFE8`)
  - `s_bq4_a = { -1.6049891f, 0.63677901f }` (`PLUGIN+0xFEC..0xFF0`)
  - `s_sustain_table[64]` (`PLUGIN+0xFF4`): 64-entry Sustain gain table
  - `s_tone_bq_table[64][3]` (`PLUGIN+0x10F4`): 64-entry Tone numerator coefficient table
- **Shared `global.c` Tables**:
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00024740`): 40-tap `15 kHz` 4× decimation FIR coefficients.
