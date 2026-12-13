# Precise Attack

**Precise Attack** is a modern tight high-gain overdrive pedal modeled after the Horizon Devices Precision Drive. Designed specifically for extended-range and djent/metal guitar tones, it pairs a built-in input noise gate with a 6-position **Attack** low-cut/tightening switch feeding a 4× oversampled symmetrical diode soft-clipping stage (including the parallel clean feedthrough characteristic of a non-inverting Tube-Screamer-derived op-amp topology), followed by bilinear-modeled **Tone** and **Volume** networks and a 15-stage cascaded fixed post-EQ biquad bank that matches the analog pedal's overall frequency contour.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[54]` *(primary)* | `PreciseAttack` | 17828 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00024AF9` | `0x00025359` |
| `FX2_DRV[54]` | `PreciseAttack` | 17828 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002AEF9` | `0x0002B759` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow0_3[knob[0]]`; if `g == 0.0f`, clamped to `0.1f` (`0.1..1.0`). Slewed at `±0.0005f/sample`. | Controls the gain of the 3rd-order pre-clipping op-amp IIR stage (`sub_000260E0`), driving the signal harder into the 4× oversampled exponential soft clipper. |
| `knob[1]` | `Tone` | `t = pow0_7[knob[1]]` (`0.0..1.0`). Slewed at `±0.0005f/sample`. | Controls the quadratic bilinear coefficients of the post-clipping **Tone** biquad, sweeping from dark low-pass roll-off (`-14.6 dB` @ 2 kHz at `t=0`) through a subtle mid-hump (`t=0.5`) to a bright upper-mid/presence boost (`+10.3 dB` @ 2 kHz at `t=1`). |
| `knob[2]` | `Volume` | `v = knob[2] / 255.0f` (`0.0..1.0`). Slewed at `±0.0005f/sample`. | Controls the bilinear **Volume** output-coupling biquad (`B(z) ∝ v·(1 - z⁻¹)²`), scaling output level from complete mute (`v=0`) to `-0.9 dB` passband (`v=1`) while modeling output potentiometer loading. |
| `knob[3]` | `Attack` | `atk = (float)knob[3]` (discrete `0.0f..5.0f`, unsmoothed). | Selects one of 6 pre-clipping 3rd-order high-pass/gain response curves (`0` = fullest bass, ~350 Hz HPF; `5` = tightest low-cut, ~3.5 kHz HPF, `-23 dB` less 50 Hz sub-bass than position `0`). |
| `knob[4]` | `Gate` | `norm = 0.15f + (knob[4] / 255.0f) * 0.55f` (`0.15..0.70`)<br>`threshDb = (1.0f - norm) * (-100.0f)` (`-85 dB..-30 dB`)<br>`threshLin = (float)pow(10.0, threshDb / 20.0)` | Sets the input noise gate amplitude threshold (`5.62e-5 .. 3.16e-2`). Recomputed lazily whenever `knob[4]` changes. |

## DSP Signal Flow & Algorithm

```text
                       ┌────────────────────────────────────────────────────────────┐
                       │                 Parallel Clean Feedthrough (× 2.0)         │
                       │                                                            ▼
data[i] (L) ──┬────────┴──► |x| < threshLin? ──► Atk/Hold/Rel Smoother          ┌───────┐
              │                                    (3ms / 1smp / 100ms)         │       │
              │                                            │                    │       │
              └──► × 0.1 ──────────────────────────────► ( × )                  │       │
                                                           │                    │       │
                                                           ▼                    │       │
                                            3rd-Order Drive/Attack Pre-IIR      │       │
                                              (6 Attack positions 0..5)         │       │
                                                           │                    │       │
                                                           ▼                    │       │
                                            4× Linear Upsampler (step = Δ/3)    │       │
                                                           │                    │       │
                                                           ▼                    │       │
                                            Exponential Soft Clipper            │  ( + )│
                                            sgn(x)·0.5·(1 - exp(-2|x|))         │       │
                                                           │                    │       │
                                                           ▼                    │       │
                                            40-Tap 4× Anti-Aliasing FIR         │       │
                                            (coeffAntiAliasing4x15k[40]) ──────►│       │
                                                                                └───┬───┘
                                                                                    │
                                                                                    ▼
                                                                             Tone Biquad
                                                                                    │
                                                                                    ▼
                                                                            Volume Biquad
                                                                                    │
                                                                                    ▼
                                                                                 × 3.5
                                                                                    │
                                                                                    ▼
                                                                       15-Stage Fixed Post-EQ
                                                                       Cascaded SOS Bank (a0=1)
                                                                                    │
                                                                                    ▼
                                                                                × 400.0
                                                                                    │
                                                                          ┌─────────┴─────────┐
                                                                          ▼                   ▼
                                                                     data[i] (L)        data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Lazy Coefficient Updates**
   - `Gain`, `Tone`, and `Volume` are linearly slewed each sample toward their target values in steps of `0.0005f` (`s_gainCurr`, `s_toneCurr`, `s_volCurr`).
   - Filter coefficients are recomputed whenever the post-slew value still differs from its target (`s_gainCurr != s_gainTarget || s_attackCurr != s_attackTarget`, `s_toneCurr != s_toneTarget`, `s_volCurr != s_volTarget`). `Gate` is unsmoothed and recomputes `s_gateThresholdLin` lazily whenever `s_gateCurr != s_gateTarget`.
2. **Built-In Input Noise Gate**
   - Uses an instantaneous full-wave rectifier (`fabsf(inSample)`) compared directly against `s_gateThresholdLin` (`targetGain = 0.0f` if below threshold, `1.0f` otherwise) — unlike `Smart Gate`, there is no 20 Hz envelope LPF.
   - Smooths `targetGain` with the same 1-pole attack/hold/release envelope smoother as `Smart Gate`:
     - **Attack** (`target > prev`): `0.9835f * prev + (1 - 0.9835f) * target` (~3 ms rise time), resetting `holdCount = 0`.
     - **Hold** (`target <= prev && holdCount <= 0.0f`): holds `prev` for 1 sample and increments `holdCount += 1.0f`.
     - **Release** (`target <= prev && holdCount > 0.0f`): `0.9995f * prev + (1 - 0.9995f) * target` (~100 ms fall time).
   - Attenuates `inSample` by `0.1f` and multiplies by `s_gateGain`.
3. **3rd-Order Drive & Attack Pre-Clipping Filter (`sub_000260E0`)**
   - Direct Form I unnormalized 3rd-order IIR filter:
     $$y[n] = \frac{1}{a_0}\left(\sum_{k=0}^{3} b_k x[n-k] - \sum_{k=1}^{3} a_k y[n-k]\right)$$
   - Each coefficient is affine in `g = s_gainCurr` (`c_g * g + c_0`), selected across 6 discrete `Attack` positions (`0..5`, with `a[0] = g + 0.5024625f` shared across all 6 modes).
   - All 6 modes have a DC zero (`b[0]+b[1]+b[2]+b[3] ≈ 0`) and high-pass/band-pass shaping that progressively trims sub-bass before clipping as `Attack` increases from `0` to `5`:
     - At `g = 0.5`: gain at `50 Hz` drops from `+31.2 dB` (`Attack 0`) to `+8.1 dB` (`Attack 5`), while upper-mid/treble gain (`2–5 kHz`) remains `+44–48 dB`.
4. **4× Oversampled Exponential Diode Soft Clipper & Decimation**
   - Generates 4 linearly interpolated sub-samples between `s_prevPreClip` and `s_currPreClip` using `step = (curr - prev) / 3.0f`:
     $$x_m = x_{\text{prev}} + m \cdot \frac{x_{\text{curr}} - x_{\text{prev}}}{3}, \quad m \in \{0, 1, 2, 3\}$$
   - Applies an odd-symmetric exponential soft-clipping waveshaper (unity small-signal slope, asymptotic limit `±0.5`):
     $$f(x) = \begin{cases} 0.5\,(1 - e^{-2x}) & x > 0 \\ -0.5\,(1 - e^{2x}) & x \le 0 \end{cases}$$
   - Shifts the 40-float delay line `s_aaBuf[40]` by 4 (`memmove`), inserts `[y3, y2, y1, y0]` at indices `[0..3]`, and decimates via the 40-tap FIR filter `coeffAntiAliasing4x15k[40]` (`15 kHz` cutoff at `176.4 kHz`).
   - Adds `inSample * 2.0f` directly to the decimated clipped signal, modeling the clean signal feedthrough inherent to a non-inverting op-amp diode clipping stage (note: this parallel dry term uses the raw pre-gate `data[i]` directly).
5. **Tone & Volume Bilinear Biquads**
   - **Tone biquad** (Direct Form I, unnormalized `a[0]`): coefficients are quadratic functions of `t = s_toneCurr`:
     - `b0 = 0.04877097*t² - 0.08681233*t - 0.002648613`, `b1 = -0.00100538`, `b2 = -0.04877097*t² + 0.08681233*t + 0.001643233`
     - `a0 = t² - 0.9902458*t - 0.06406135`, `a1 = -1.892704*t² + 1.892704*t + 0.08217305`, `a2 = 0.8927039*t² - 0.9024581*t - 0.02032354`
   - **Volume biquad** (Direct Form I, unnormalized `a[0]`): models output AC coupling + volume pot loading as a function of `v = s_volCurr`:
     - `b0 = b2 = -0.09807692*v`, `b1 = 0.1961538*v`
     - `a0 = v² - 1.010113*v - 0.1002141`, `a1 = -2.0*v² + 2.02*v + 0.1981151`, `a2 = v² - 1.009887*v - 0.09790158`
   - Scaled by `3.5f` before entering the post-EQ bank.
6. **15-Stage Fixed Cascaded Post-EQ SOS Bank & Output**
   - Processes the signal serially through 15 normalized (`a0 = 1.0f`) Direct Form I biquads (`s_postEq[0..14]`, `s_postEqA[0..14]`), implementing a fixed 30th-order IIR spectral/tone-matching correction.
   - Multiplies the final output by `400.0f` (combining with the `3.5f` pre-scale and the SOS bank's normalized per-stage gains to yield roughly `+9.4..+16.4 dB` total passband shaping across `50 Hz..10 kHz`).
   - **Mono-to-Stereo Output**: Reads only the left input channel `data[i]` and writes the identical processed mono output to both `data[i]` and `data[i + 1]`.
   - **Bypass Behavior**: When `*moduleSwitch == 0`, the per-sample loop skips processing immediately (`continue`), leaving `data[i]` and `data[i + 1]` unmodified and preserving filter delay lines. `bypassType` is ignored (no trail behavior).

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal 4× oversampling rate for the clipping stage), interleaved stereo float frames stepped by `i += 2`.
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 1072 bytes / `0x430`)**:
  - `+0x000..+0x02F`: smoothed & target knob state (`Gain`, `Tone`, `Volume`, `Attack`, `Gate`) and upsampler sample history (`s_prevPreClip`, `s_currPreClip`).
  - `+0x030..+0x05B`: noise gate threshold, attack/release coefficients, hold counter, and gain state.
  - `+0x05C..+0x0D3`: feedback coefficients `(a1, a2)` for the 15 fixed post-EQ biquads (120 bytes).
  - `+0x0D4..+0x113`: 3rd-order Drive/Attack pre-clip IIR coefficients and delay lines (64 bytes).
  - `+0x114..+0x143`: Tone biquad coefficients and delay lines (48 bytes).
  - `+0x144..+0x173`: Volume biquad coefficients and delay lines (48 bytes).
  - `+0x174..+0x38F`: 15 fixed post-EQ biquads (`b[3], x[3], y[3]` × 15 = 540 bytes).
  - `+0x390..+0x42F`: 40-float 4× anti-aliasing FIR decimation buffer (`s_aaBuf[40]`, 160 bytes).
- **SDRAM Buffers**: None (SDRAM slot region is unused).
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`0x00027B3C`, `0x3B808081`)
  - Parameter slew step: `0.0005f` (`0x3A03126F`)
  - Noise gate: `attackCoeff = 0.9835f` (`0x3F7BC6A8`), `releaseCoeff = 0.9995f` (`0x3F7FDF3B`), `holdSamples = 0.0f`, `gateNorm ∈ [0.15f, 0.70f]`
  - Gain stages: input attenuation `0.1f`, parallel clean blend `2.0f`, post-Volume pre-SOS scale `3.5f`, final output makeup `400.0f`
- **Shared `global.c` / `.rodata` Lookup Tables**:
  - `pow0_3[256]` (`0x0002733C`, embedded in plugin `.rodata`, defined locally as `s_pow0_3[256]`)
  - `pow0_7[256]` (`0x0002773C`, embedded in plugin `.rodata`, defined locally as `s_pow0_7[256]`)
  - `coeffAntiAliasing4x15k[40]` (`0x00027B40`, shared from `MainDSP/Audio/global.c` via `decompiled_effect_common.h`)

## Source Code

Decompiled C99 implementation: [Precise_Attack.c](../../../Components/Effects/Decompiled/FX1/Precise_Attack.c)
