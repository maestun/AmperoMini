# Harmony

**Harmony** is a dual-voice chromatic pitch shifter generating simultaneous **upper harmony (`0` to `+24 semitones`)** and **lower harmony (`0` to `-24 semitones`)** voices alongside a clean dry blend. Each voice uses a dual-tap `4096`-sample (`~92.9 ms`) SDRAM delay line with `180°`-offset sawtooth delay modulation (`12..4084` samples), linear fractional interpolation, raised-cosine (`|cos(pi * u)|`) splice crossfading, and a `~12 kHz` 1st-order anti-aliasing low-pass filter.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[22]` *(primary)* | `Harmony` | 2776 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` (`FX3_MOD_SDRAM`) | `0x00040881` | `0x00040981` |
| `FX1[14]` | `Harmony` | 2776 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x00023C81` | `0x00023D81` |
| `FX2_DRV[30]` | `Harmony` | 2776 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002A081` | `0x0002A181` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Hi Pitch` | Integer semitone offset `0..24`, looked up at `kPitchRatioTable[24 + HiPitch]` (`2^(HiPitch/12)`, `1.0x..4.0x`). | Sets the upward pitch ratio of Voice 0 (`0` to `+24 st`). |
| `knob[1]` | `Low Pitch` | Integer semitone offset `0..24`, negated and looked up at `kPitchRatioTable[24 - LowPitch]` (`2^(-LowPitch/12)`, `1.0x..0.25x`). | Sets the downward pitch ratio of Voice 1 (`0` to `-24 st`). |
| `knob[2]` | `Dry` | `knob[2] / 255.0f` (`0.0..1.0`) | Linear dry signal mix level. |
| `knob[3]` | `Hi Volume` | `(knob[3] / 255.0f) * 0.7f` (`0.0..0.7`) | Linear wet level for the upper harmony voice. |
| `knob[4]` | `Low Volume` | `(knob[4] / 255.0f) * 0.7f` (`0.0..0.7`) | Linear wet level for the lower harmony voice. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬─► Voice 0 (+Hi Pitch): Dual SDRAM Delay (4096) ─► Cosine Crossfade ─► 12 kHz LPF ─► (× 0.7 × Hi Vol) ──┐
             │                                                                                                         ▼
             ├─► Voice 1 (-Lo Pitch): Dual SDRAM Delay (4096) ─► Cosine Crossfade ─► 12 kHz LPF ─► (× 0.7 × Lo Vol) ─►(+)─► L & R
             │                                                                                                         ▲
             └─────────────────────────────────────────────────────────► (× Dry) ──────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Pitch Ratio Lookup & Delay Drift**
   - For each voice (`voice = 0` for Hi Pitch, `voice = 1` for Low Pitch), `kPitchRatioTable[24 + pitchSt]` returns `ratio = 2^(pitchSt / 12)`.
   - When `ratio == 1.0f` (`0 st`), Tap 0's fractional delay is reset to `2048.0f` samples (`step = 0.0f`).
   - Otherwise, Tap 0's delay drifts by `step = 1.0f - ratio` samples/sample and wraps modulo `4072.0f` inside `[12.0f, 4084.0f]`.
   - Tap 1's delay is offset by half the active delay span (`delay1 = wrap(delay0 + 2036.0f)`), maintaining a `180°` phase relationship.
2. **Dual-Tap SDRAM Delay & Cosine Splice Crossfade**
   - Each voice writes `data[i]` into two `4096`-float circular SDRAM buffers (`s_delayBuf0[voice]` and `s_delayBuf1[voice]`) and reads linearly interpolated samples at `delay0` and `delay1`.
   - Crossfade weight is computed from Tap 0's normalized position across the `[12, 4084]` span:
     $$w = \left|\cos\!\left(\pi \cdot \frac{\text{delay}_0 - 12}{4072}\right)\right|, \qquad \text{wet} = (1 - w)\,\text{tap}_0 + w\,\text{tap}_1$$
   - Because `w = 1` when Tap 0 is at its wrap boundary (`12`/`4084`) and `w = 0` when Tap 1 is at its wrap boundary (`2048`), wrap discontinuities are silenced at zero weight.
3. **1st-Order 12 kHz Anti-Aliasing LPF & Output Mix**
   - Each voice passes through a 1st-order bilinear LPF (`fc ≈ 12 kHz` at `44.1 kHz`):
     $$y[n] = 0.5347844\,x[n] + 0.5347844\,x[n-1] - 0.06956889\,y[n-1]$$
   - The two filtered wet voices are scaled by `0.7f` and their respective volume knobs, summed with `inL * Dry`, and written identically to `data[i]` (L) and `data[i + 1]` (R).
4. **Mono-to-Stereo & Bypass Behavior**
   - Reads only `data[i]` (L) and overwrites both `data[i]` (L) and `data[i + 1]` (R).
   - **Bypass (`*moduleSwitch == 0`)**: Sample processing is skipped, leaving `data[i]` and `data[i + 1]` untouched without clearing the delay buffers or filter states. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 136 bytes / 34 words)**:
  - `+0x00..+0x04`: `s_delayLen` (`4096`), `s_lpfA1` (`0.06956889f`)
  - `+0x08..+0x2C`: `Hi Pitch`, `Low Pitch`, `Dry`, `Hi Volume`, `Low Volume` current and init caches
  - `+0x30..+0x54`: `s_lpfB[2]` (`0.5347844f`), `s_lpfX[2][2]`, `s_lpfY[2][2]`
  - `+0x58..+0x84`: `s_delayFloat[2][2]`, `s_writeIdx[2][2]`, `s_readIdx[2][2]`
- **SDRAM Buffers (`FX3_MOD_SDRAM` @ `0x80800000` & `0x80808000`, 65536 bytes total)**:
  - `s_delayBuf0[2][4096]` (`0x80800000`, 32768 B) and `s_delayBuf1[2][4096]` (`0x80808000`, 32768 B): two `4096`-float circular delay banks for the two harmony voices (`~92.88 ms` each at `44.1 kHz`), zeroed in `init`.
- **Key Numeric Constants**:
  - `1/255`: `0.003921569f` (`PLUGIN+0x980`), wet scale `0.7f`
  - Delay span bounds: `12.0f..4084.0f` (`span = 4072.0f`, `half = 2036.0f`, `mid = 2048.0f`, `1/4072 = 0.0002455796f`)
  - 1st-order 12 kHz LPF: `b0 = b1 = 0.5347844f`, `a1 = 0.06956889f`
  - Plugin-local LUT: `kPitchRatioTable[49]` (`PLUGIN+0x98C`, `0x00040D8C`)
- **Shared `global.c` Tables**: None.

## Source Code

Decompiled C99 implementation: [Harmony.c](../../../Components/Effects/Decompiled/FX3_MOD/Harmony.c)
