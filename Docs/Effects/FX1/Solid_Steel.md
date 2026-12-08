# Solid Steel

**Solid Steel** is a high-gain overdrive/distortion pedal with a clean blend control and 3-way post-EQ voicing switch (inspired by modern CMOS/transistor bass & guitar drive circuits). It features a gain-controlled 1st-order high-shelf pre-amplifier feeding a 4× oversampled, 6-segment asymmetric waveshaper whose transfer curve morphs continuously with the Gain knob, followed by a 40-tap anti-aliasing decimation FIR, a variable Tone biquad, 3 selectable voicing modes, and a parallel clean Blend stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX1[33]` *(primary)* | `SolidSteel` | 6520 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023A85` | `0x00023D71` |
| `FX2_DRV[12]` | `SolidSteel` | 6520 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x00029E85` | `0x0002A171` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = A25[knob[0]]` (`0.0..1.0`, audio-taper LUT) | Drives both the pre-gain high-shelf boost (`+6 dB..+46.6 dB` above ~339 Hz) and the waveshaper curve crossfade weight `wA(g) / wB(g)`. |
| `knob[1]` | `Tone` | `t = B25[knob[1]]` (`0.0..1.0`, reverse/S-taper LUT) | Controls the post-clipping 2nd-order passive-style tone biquad coefficients (`b0..b2`, `a0..a2` quadratic polynomials in `t`). |
| `knob[2]` | `Volume` | `v = A25[knob[2]]` (`0.0..1.0`, audio-taper LUT)<br>Block-slewed at `±0.005 / block` | Master output level applied after the clean/wet Blend mixer and fixed `0.8×` trim. |
| `knob[3]` | `Mode` | `mode = (float)knob[3]` (`0`, `1`, or `2`) | Post-Tone EQ voicing selector: `0` = Flat, `1` = Mid-Scoop (`~-3.5 dB` @ ~750 Hz), `2` = Low-Mid Dip (`~-1.6 dB` @ ~200 Hz) + Presence Boost (`~+4.5 dB` @ ~3 kHz) × `0.8`. |
| `knob[4]` | `Blend` | `blend = knob[4] / 255.0f` (`0.0..1.0`)<br>Block-slewed at `±0.005 / block` | Crossfades between clean DC-blocked input (`4.0 * hpfOut * (1 - blend)`) and distorted wet path (`wetOut * blend`). |

## DSP Signal Flow & Algorithm

```text
                    ┌──────────────────────────────────────────► × 4.0 ──► × (1 - Blend) ──┐
                    │                                                                      │
data[i] ──► DC-Block HPF (~1.6 Hz)                                                         │
                    │                                                                      ▼
                    └──► Pre-Gain High-Shelf ──► × 1.3 ──► 4x Linear Upsample            ( + ) ──► × 0.8 ──► × Volume ──┬──► data[i]   (L)
                         (0 dB DC, +6..46.6 dB HF)               │                         ▲                            └──► data[i+1] (R)
                                                                 ▼                         │
                                                 6-Segment Asymmetric Waveshaper           │
                                                 (wA(g)*yA(x) + wB(g)*yB(x))               │
                                                                 │                         │
                                                                 ▼                         │
                                                 40-Tap Anti-Aliasing FIR (15 kHz)         │
                                                                 │                         │
                                                                 ▼                         │
                                                 Tone Biquad (quadratic in t)              │
                                                                 │                         │
                                                                 ▼                         │
                                                 Mode EQ (0:Flat / 1:Scoop / 2:Boost) ──► × Blend
```

### Stage-by-Stage Breakdown

1. **Block-Rate Parameter Smoothing**
   - `Gain` (`A25`), `Tone` (`B25`), `Volume` (`A25`), `Mode` (`0/1/2`), and `Blend` (`knob[4]/255`) are loaded per block.
   - `Volume` and `Blend` are linearly slewed once per audio block by `±0.005f`.
   - `Gain` and `Tone` filter coefficients are lazily recomputed inside the sample loop only when their values change.
2. **Stage 1 — Input DC-Blocking HPF (`~1.6 Hz`)**
   - 1st-order IIR: $y[n] = 0.9998866\,(x[n] - x[n-1]) + 0.9997733\,y[n-1]$.
   - Its output `hpfOut` is tapped both for the overdrive chain and for the clean side of the Blend mixer.
3. **Stage 2 — Pre-Gain High-Shelf Booster**
   - 1st-order non-inverting op-amp shelf model (pole near `339 Hz`, `a1 = -0.9528902f`):
     $$b_0 = 1.976445 + 207.7543\,g, \quad b_1 = -1.929335 - 207.7543\,g$$
   - Preserves unity (`0 dB`) gain at DC while boosting upper frequencies from `+6.0 dB` (`g = 0`) up to `+46.6 dB` (`g = 1`). The output is scaled by `1.3f` before entering the waveshaper.
4. **Stage 3 — 4× Oversampled Gain-Interpolated Asymmetric Waveshaper**
   - Linearly upsamples between `s_wsPrevIn` and `s_wsCurIn` into 4 samples (`prev + k*(cur - prev)/3` for `k = 0..3`).
   - Evaluates two continuous 6-segment asymmetric rational/cubic transfer curves (`yA` for low gain, `yB` for high gain) partitioned at `x ∈ {-10.0, -0.8, 0.0, 0.4, 8.0}`:
     - Negative saturation compresses softly around `-1.37` (`yA`) / `-1.07` (`yB`); positive saturation clips harder around `+0.68` (`yA`) / `+0.53` (`yB`), generating strong even and odd harmonics.
   - Morphs between `yA` and `yB` using the gain-dependent blend weight:
     $$w_A(g) = 0.28669 - 0.50126\,g + 0.15087\,g^2 + \frac{0.71538}{1 + 10g} - \frac{0.002069}{(1 + 10g)^2}, \quad w_B(g) = 1 - w_A(g)$$
     which transitions smoothly from `wA ≈ 1.0` at `g = 0` to `wB ≈ 1.0` at `g = 1`.
   - Decimates back to 44.1 kHz via a 40-tap FIR anti-aliasing filter (`coeffAntiAliasing4x15k[40]`).
5. **Stage 4 — Variable Tone Biquad**
   - Unnormalized Direct Form I biquad whose numerator and denominator are quadratic polynomials in `t = B25[knob[1]]`, rolling off treble smoothly from dark (`t = 0`, `-8.2 dB` @ 1 kHz) to bright (`t = 1`, `-1.4 dB` @ 1 kHz, `-8.9 dB` @ 4 kHz).
6. **Stage 5 — 3-Mode Post-EQ Selector (`knob[3]`)**
   - **Mode 0**: Bypass / flat pass-through (`wetOut = toneOut`).
   - **Mode 1**: Single normalized biquad (`b = {0.975, -1.8957, 0.9301}`, `a = {1, -1.8957, 0.9052}`) providing a ~`-3.5 dB` mid scoop centered near `750 Hz`.
   - **Mode 2**: Two cascaded normalized biquads — Stage A (`~-1.6 dB` low-mid dip near `200 Hz`) followed by Stage B (`~+4.5 dB` presence peak near `3 kHz`) — scaled by `0.8f`.
7. **Stage 6 — Clean Blend, Volume, Stereo & Bypass**
   - Sums `(hpfOut * 4.0f) * (1.0f - blend) + wetOut * blend`, applies fixed `0.8f` output trim and slewed `Volume`, and writes the mono result to both `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes audio through untouched without executing filters or writing output buffers. `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base (`176400 Hz` internal 4× oversampled waveshaper), interleaved stereo float frames.
- **DTCM State (`FX1_RAM` @ `0x20016C00`, 444 bytes / 111 floats)**:
  - `+0x000..+0x034`: IIR1 poles, waveshaper previous/current samples, target/cached/slewed knob parameters.
  - `+0x038..+0x07C`: DC-block HPF, pre-gain shelf, and Mode 1/2 feedback coefficients & states.
  - `+0x080..+0x118`: Tone biquad and Mode 1/2A/2B biquad delay lines & feedforward coefficients.
  - `+0x11C..+0x1BB`: 40-float (`160 B`) 4× anti-aliasing FIR delay line.
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 1.0f / 255.0f` (`PLUGIN+0x1028`)
  - Block slew step `0.005f`, pre-waveshaper gain `1.3f`, clean blend gain `4.0f`, Mode 2 trim `0.8f`, master trim `0.8f`.
- **Shared `global.c` Tables**:
  - `coeffAntiAliasing4x15k[40]` (`0x0002482C`) — 40-tap 4× decimation anti-aliasing FIR
  - `A25[256]` (`0x000248CC`) — audio-taper knob curve (`Gain`, `Volume`)
  - `B25[256]` (`0x00024CCC`) — tone-taper knob curve (`Tone`)

## Source Code

Decompiled C99 implementation: [Solid_Steel.c](../../../Components/Effects/Decompiled/FX1/Solid_Steel.c)
