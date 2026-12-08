# Super Drive

Asymmetric soft-clipping overdrive pedal model (Boss SD-1 Super Overdrive style) built around a `~721 Hz` non-inverting op-amp pre-emphasis stage, **4× oversampled asymmetric exponential diode clipping** (simulating a 2-diode positive / 1-diode negative clipping network), a **40-tap anti-aliasing decimation FIR**, clean-plus-clipped op-amp summation, a **3rd-order active Tone IIR filter**, slewed **Volume**, and **4 cascaded fixed post-EQ voicing biquads**.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|---|---|---|---|---|---|---|---|
| `FX1[22]` | `SuperDrive` | 6480 B | `0x00023800` | `0x20016C00` | `0x80780000` (unused) | `0x00023CD9` | `0x00023F69` |
| `FX2_DRV[1]` | `SuperDrive` | 6480 B | `0x00029C00` | `0x20019000` | `0x803E0000` (unused) | `0x0002A0D9` | `0x0002A369` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|---|---|---|---|
| `knob[0]` | `Gain` | `g = pow1_5[knob[0]]` (`0.0` to `1.0`) | Scales the 1st-order pre-clipping high-shelf gain (`~8×` to `~221×` HF gain, unity DC) and slightly compresses clipper ceilings (`V_pos = 1.4 - 0.3g`, `V_neg = 0.65 - 0.15g`) |
| `knob[1]` | `Tone` | `t = pow2[knob[1]]` (`0.0` to `1.0`) | Quadratic polynomial morphing of all 8 coefficients (`b[0..3]`, `a[0..3]`) of the 3rd-order active Tone IIR |
| `knob[2]` | `Volume` | `target = knob[2] * (1.0f / 255.0f)`, linear slew `±0.005` / block; applied as `0.8f * vol` | Output level control prior to the 4-biquad voicing filter (`0.0×` to `0.8×`) |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ──► [Input HPF Biquad] ──┬────────────────────────────────────────────────┐
                                     │                                                ▼
                                     ▼                                               (+)
                            [1st-Order ~721Hz]                                        ▲
                            [Drive High-Shelf]                                        │
                            [    * 3.0f      ]                                        │
                                     │                                                │
                                     ▼                                                │
                            [4x Linear Interp]                                        │
                                     │                                                │
                                     ▼                                                │
                            [Asymmetric Diode ]                                       │
                            [Exp Waveshaper   ]                                       │
                                     │                                                │
                                     ▼                                                │
                            [40-Tap FIR Decim.] ──────────────────────────────────────┘
                            [coeffAntiAliasing]
                                     │
                                     ▼ (after sum)
                            [3rd-Order Active ]
                            [   Tone IIR      ]
                                     │
                                     ▼
                            [* 0.8f * vol_prev]
                                     │
                                     ▼
                            [Post-EQ Biquad 0 ] ─► [Biquad 1] ─► [Biquad 2] ─► [Biquad 3]
                                                                                     │
                                                                                     ├──► data[i]   (L)
                                                                                     └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input High-Pass Biquad (`0x0002414C..0x000241AE`)**
   - Fixed normalized Direct-Form I biquad (`a0 = 1.0f`) removing sub-bass and shaping input impedance:
     - `b = [0.9474373, -1.653877, 0.7064399]`
     - `a = [1.0, -1.731344, 0.7357801]`
   - Its output `hpf_out` feeds both the drive/clipping branch and the clean feedforward path into the Tone input sum.

2. **1st-Order Pre-Clipping Drive Shelf (`0x000241B0..0x000241F4`)**
   - Models the non-inverting op-amp RC feedback high-shelf (`f_p ≈ 721 Hz`, pole at `z = 0.9023599`):
     $$b_0(g) = 7.678497 + 202.3787\,g, \quad b_1(g) = -202.3787\,g - 7.580857, \quad a_1 = -0.9023599$$
   - DC gain is identically unity (`(7.678497 - 7.580857) / (1 - 0.9023599) = 1.0000`) for all `Gain` settings, while high frequencies boost up to `+46.9 dB`.
   - The feedback state `y[n-1]` stores the unscaled filter output `drv_u`, while `drv_u * 3.0f` feeds the 4× oversampler.

3. **4× Oversampled Asymmetric Exponential Diode Clipper & 40-Tap Decimation FIR (`0x000241F8..0x0002436E`)**
   - Linearly interpolates 4 sub-samples across `[s_os_prev, s_os_cur]` with step `delta = (s_os_cur - s_os_prev) / 3.0f`.
   - Gain-dependent asymmetric ceilings:
     $$V_{\text{pos}} = 1.4 - 0.3\,g, \quad V_{\text{neg}} = 0.65 - 0.15\,g$$
   - Waveshaper applied to each of the 4 sub-samples (with `0.5%` linear feedthrough):
     $$f(x) = \begin{cases} V_{\text{pos}}(1 - e^{-x}), & x > 0 \\ -V_{\text{neg}}(1 - e^{2x}), & x \le 0 \end{cases}, \qquad y = 0.995\,f(x) + 0.004999995\,x$$
   - Shifts the 40-float FIR buffer by 4 slots via `memmove`, inserts `[y3, y2, y1, y0]` at indices `[0..3]`, and convolves with `coeffAntiAliasing4x15k[40]` to decimate back to `44.1 kHz`.

4. **Op-Amp Clean+Clipped Sum & 3rd-Order Active Tone IIR (`0x0002436A, 0x00024424..0x000244AA`)**
   - Sums `hpf_out + aa_out` (emulating the non-inverting op-amp output `V_in + V_diode`) and processes through an unnormalized 3rd-order Direct-Form I IIR filter (`sub_00024660`) whose 8 coefficients are quadratic functions of `t = pow2[knob[1]]`:
     - `b0 =  0.05925575 t² - 0.06227284 t - 0.002636647`
     - `b1 = -0.04718737 t² + 0.04417027 t - 0.000388622`
     - `b2 = -0.05925575 t² + 0.06227284 t + 0.00212987`
     - `b3 =  0.04718737 t² - 0.04417027 t - 0.0001181547`
     - `a0 =  1.0        t² - 0.9703721  t - 0.07412393`
     - `a1 = -2.677823   t² + 2.654229   t + 0.1007541`
     - `a2 =  2.379782   t² - 2.40941    t - 0.005807722`
     - `a3 = -0.7019593  t² + 0.725553   t - 0.02183601`

5. **Output Volume & 4-Stage Post-EQ Voicing Cascade (`0x000244AC..0x00024638`)**
   - Multiplies by `0.8f * vol_prev`, then cascades 4 normalized Direct-Form I biquads:
     - **Biquad 0**: `b = [0.6423919, -1.177958, 0.5358011]`, `a = [1, -1.900312, 0.9014434]`
     - **Biquad 1**: `b = [0.7553991, -1.478904, 0.7241716]`, `a = [1, -1.914366, 0.9152732]`
     - **Biquad 2**: `b = [1.478904, -1.36205, 0.2232545]`, `a = [1, -0.7326539, 0.0624952]`
     - **Biquad 3**: `b = [1.478904, -0.0232218, 0.0002093]`, `a = [1, -0.1356064, 0.0139669]`
   - Processes mono L input (`data[i]`) and writes dual-mono output (`data[i]`, `data[i + 1]`).
   - Hard bypass when `*moduleSwitch == 0` (`bypassType` unused).

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`44100.0f`), with internal `4×` (`176.4 kHz`) oversampling in the diode clipper.
- **DTCM (`FX1_RAM = 0x20016C00`, `504 B` total)**:
  - `+0x00..+0x23`: `pre_drv_a1`, `os_cur`, `os_prev`, `{cur, prev}` pairs for `Gain`, `Tone`, `Volume`
  - `+0x24..+0x63`: `pre_hpf_a[2]`, `pre_drv_b[2]`, `pre_drv_x[2]`, `pre_drv_y[2]`, `post_bq_a[4][2]`
  - `+0x64..+0x87`: `pre_hpf` (`b[3], x[3], y[3]`)
  - `+0x88..+0xC7`: `tone_b[4]`, `tone_a[4]`, `tone_x[4]`, `tone_y[4]`
  - `+0xC8..+0x157`: `post_bq[4]` (each `b[3], x[3], y[3]`, 36 B × 4)
  - `+0x158..+0x1F7`: `aa_buf[40]` (`160 B`)
- **SDRAM**: Unused (`0x80780000` assigned to FX1 slot, not accessed).
- **Shared `global.c` Lookup Tables**:
  - `pow1_5[256]` (`0x000247EC`) — Gain taper
  - `pow2[256]` (`0x00024BEC`) — Tone taper
  - `coeffAntiAliasing4x15k[40]` (`0x00024FF0`) — 4× decimation FIR (15 kHz passband)

## Decompiled Source

- [Super_Drive.c](../../../Components/Effects/Decompiled/FX1/Super_Drive.c)
