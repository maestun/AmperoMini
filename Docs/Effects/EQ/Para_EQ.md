# Para EQ

6-band parametric equalizer combining **4 fully parametric peaking bands** (independent center frequency, Q factor, and `±12 dB` gain) with **2 fixed Butterworth shelving filters** (Low Shelf at `500 Hz`, High Shelf at `5 kHz`, `±12 dB`, `Q = 0.707`) and a slewed output volume control (`0.0×` to `2.0×`). All six stages use standard Robert Bristow-Johnson (RBJ) Audio EQ Cookbook biquad design equations computed lazily whenever any parameter changes, processed in series as unnormalized Direct-Form I biquads.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|---|---|---|---|---|---|---|---|
| `EQ[4]` | `ParaEQ` | 7968 B | `0x0003B800` | `0x2001D800` | None | `0x0003C4C1` | `0x0003C65D` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|---|---|---|---|
| `knob[0]` | `Band 1` | Direct float Hz: `fc = (float)knob[0]`, `w0 = (fc / 44100.0f) * 2*PI` | Band 1 peaking center frequency (Hz) |
| `knob[1]` | `Q 1` | If `0`, clamped to `1.0f`; `Q = q_raw * 0.1f` (MCU sends `10×Q`) | Band 1 peaking Q factor (`0.1` min) |
| `knob[2]` | `Gain 1` | `gain_dB = (float)knob[2] - 12.0f` (`0..24` → `−12..+12 dB`), `A = 10^(gain_dB / 40)` | Band 1 peaking boost/cut |
| `knob[3]` | `Band 2` | Direct float Hz: `fc = (float)knob[3]` | Band 2 peaking center frequency (Hz) |
| `knob[4]` | `Q 2` | If `0`, clamped to `1.0f`; `Q = q_raw * 0.1f` | Band 2 peaking Q factor |
| `knob[5]` | `Gain 2` | `gain_dB = (float)knob[5] - 12.0f` (`−12..+12 dB`) | Band 2 peaking boost/cut |
| `knob[6]` | `Band 3` | Direct float Hz: `fc = (float)knob[6]` | Band 3 peaking center frequency (Hz) |
| `knob[7]` | `Q 3` | If `0`, clamped to `1.0f`; `Q = q_raw * 0.1f` | Band 3 peaking Q factor |
| `knob[8]` | `Gain 3` | `gain_dB = (float)knob[8] - 12.0f` (`−12..+12 dB`) | Band 3 peaking boost/cut |
| `knob[9]` | `Band 4` | Direct float Hz: `fc = (float)knob[9]` | Band 4 peaking center frequency (Hz) |
| `knob[10]` | `Q 4` | If `0`, clamped to `1.0f`; `Q = q_raw * 0.1f` | Band 4 peaking Q factor |
| `knob[11]` | `Gain 4` | `gain_dB = (float)knob[11] - 12.0f` (`−12..+12 dB`) | Band 4 peaking boost/cut |
| `knob[12]` | `Lo Shelf` | `gain_dB = (float)knob[12] - 12.0f` (`−12..+12 dB`), `A = 10^(gain_dB / 40)` | Stage 4: Fixed Low Shelf @ `500 Hz`, `2Q = 1.414` (`Q = 0.707`) |
| `knob[13]` | `Hi Shelf` | `gain_dB = (float)knob[13] - 12.0f` (`−12..+12 dB`), `A = 10^(gain_dB / 40)` | Stage 5: Fixed High Shelf @ `5000 Hz`, `2Q = 1.414` (`Q = 0.707`) |
| `knob[14]` | `Volume` | `target = knob[14] * (1.0f / 255.0f)`, linear slew `±0.005` / block; applied as `2.0f * vol` | Output level (`0.0×` to `2.0×`, `−∞` to `+6.02 dB`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──► [Stage 0: Peak 1] ──► [Stage 1: Peak 2] ──► [Stage 2: Peak 3]
                                                                    │
           ┌────────────────────────────────────────────────────────┘
           ▼
    [Stage 3: Peak 4] ──► [Stage 4: Lo Shelf 500Hz] ──► [Stage 5: Hi Shelf 5kHz]
                                                                    │
                                                                    ▼
                                                         * (2.0f * vol_cur)
                                                              ├──► data[i]   (L)
                                                              └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Parameter Capture & Volume Slew (`0x0003C668..0x0003C79A`)**
   - Copies raw `uint16_t` knob values `knob[0..13]` into `s_params[0..13].cur` as `float`.
   - Scales `knob[14]` by `1.0f / 255.0f` and slews `s_params[14].prev` linearly by `±0.005f` per `process` block.

2. **Lazy RBJ Peaking EQ Coefficient Updates (Stages 0–3: `sub_0003D138`, `D220`, `D308`, `D3F0` and inline in `process`)**
   - Recomputed only when `freq`, `Q`, or `gain` differs from the cached `prev` value (dirty-checked on the first sample of a block).
   - Guards against division by zero: if raw `Q == 0.0f`, forces `prev_q = 1.0f` (`Q = 0.1f`).
   - Formulas:
     $$A = 10^{(\text{gain} - 12)/40}, \quad \omega_0 = \frac{2\pi f_c}{44100}, \quad \alpha = \frac{\sin\omega_0}{2 Q}$$
     $$b_0 = 1 + \alpha A, \quad b_1 = -2\cos\omega_0, \quad b_2 = 1 - \alpha A$$
     $$a_0 = 1 + \frac{\alpha}{A}, \quad a_1 = -2\cos\omega_0, \quad a_2 = 1 - \frac{\alpha}{A}$$

3. **Fixed Butterworth Low Shelf & High Shelf (Stages 4–5: `sub_0003CFC0`, `sub_0003CE48`)**
   - **Low Shelf (`500 Hz`)**: precomputed $\omega_0 = 0.07123794\text{ rad/sample}$, $\alpha = \sin\omega_0 / 1.414$:
     $$b_0 = A\big((A+1) - (A-1)\cos\omega_0 + 2\sqrt{A}\alpha\big)$$
     $$b_1 = 2A\big((A-1) - (A+1)\cos\omega_0\big)$$
     $$b_2 = A\big((A+1) - (A-1)\cos\omega_0 - 2\sqrt{A}\alpha\big)$$
     $$a_0 = (A+1) + (A-1)\cos\omega_0 + 2\sqrt{A}\alpha, \quad a_1 = -2\big((A-1) + (A+1)\cos\omega_0\big), \quad a_2 = (A+1) + (A-1)\cos\omega_0 - 2\sqrt{A}\alpha$$
   - **High Shelf (`5000 Hz`)**: precomputed $\omega_0 = 0.7123793\text{ rad/sample}$, $\alpha = \sin\omega_0 / 1.414$:
     $$b_0 = A\big((A+1) + (A-1)\cos\omega_0 + 2\sqrt{A}\alpha\big)$$
     $$b_1 = -2A\big((A-1) + (A+1)\cos\omega_0\big)$$
     $$b_2 = A\big((A+1) + (A-1)\cos\omega_0 - 2\sqrt{A}\alpha\big)$$
     $$a_0 = (A+1) - (A-1)\cos\omega_0 + 2\sqrt{A}\alpha, \quad a_1 = 2\big((A-1) - (A+1)\cos\omega_0\big), \quad a_2 = (A+1) - (A-1)\cos\omega_0 - 2\sqrt{A}\alpha$$

4. **Unnormalized Direct-Form I Cascade & Stereo/Bypass (`0x0003CBAA..0x0003CE32`)**
   - Each stage retains unnormalized coefficients and divides by `a[0]` every sample:
     $$y[n] = \frac{b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]}{a_0}$$
   - Processes `data[i]` (mono L) through all 6 stages, scales by `2.0f * vol_cur`, and writes dual-mono output to `data[i]` and `data[i + 1]`.
   - When `*moduleSwitch == 0`, skips processing (hard bypass, buffer untouched; `bypassType` unused).

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`44100.0f`).
- **DTCM (`EQ_RAM = 0x2001D800`)**:
  - `EQ_RAM+0x000..0x077`: `s_params[15]` (`15 × {cur, prev}` = `120 B`)
  - `EQ_RAM+0x078..0x197`: `s_stages[6]` (`6 × 48 B` = `288 B`; each `{b[3], a[3], x[3], y[3]}`)
    - Stage 0 (Band 1): `+0x078`, Stage 1 (Band 2): `+0x0A8`, Stage 2 (Band 3): `+0x0D8`, Stage 3 (Band 4): `+0x108`
    - Stage 4 (Lo Shelf): `+0x138`, Stage 5 (Hi Shelf): `+0x168`
- **SDRAM**: None.
- **Key Numeric Constants**: `44100.0f`, `6.28318548f` (`0x40C90FDB`), `0.1f`, `12.0f`, `40.0f`, `1.414f`, `0.07123794f` (`500 Hz`), `0.7123793f` (`5000 Hz`), `0.00392156886f` (`PLUGIN+0x1D1C`), `0.005f`, `2.0f`.
- **Shared `global.c` Lookup Tables**: None (`{}`).

## Decompiled Source

- [Para_EQ.c](../../../Components/Effects/Decompiled/EQ/Para_EQ.c)
