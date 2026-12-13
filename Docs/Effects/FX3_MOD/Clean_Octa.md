# Clean Octa

**Clean Octa** is a polyphonic-style dual-octave pitch shifter generating simultaneous **-1 octave (`-12 semitones`)** and **+1 octave (`+12 semitones`)** voices alongside a clean dry blend. It writes the mono left input into a `4096`-sample (`~92.9 ms`) SDRAM circular buffer, reads a 3-grain (`120°`-spaced) sub-octave voice and a 2-grain (`180°`-spaced) upper-octave voice with Q24.8 linear interpolation and half-sine windowing, passes the upper-octave voice through a `~12 kHz` 1st-order anti-aliasing low-pass filter, and sums all three voices with independent level controls.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[21]` *(primary)* | `CleanOcta` | 3768 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` (`FX3_MOD_SDRAM`) | `0x000405A5` | `0x000406A9` |
| `FX1[13]` | `CleanOcta` | 3768 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000239A5` | `0x00023AA9` |
| `FX2_DRV[29]` | `CleanOcta` | 3768 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x00029DA5` | `0x00029EA9` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Low Oct` | `knob[0] / 255.0f` (`0.0..1.0`) | Linear wet level for the `-1 octave` (`-12 st`) voice. |
| `knob[1]` | `High Oct` | `knob[1] / 255.0f` (`0.0..1.0`) | Linear wet level for the LPF-filtered `+1 octave` (`+12 st`) voice. |
| `knob[2]` | `Dry` | `knob[2] / 255.0f` (`0.0..1.0`) | Linear mix level for the dry pass-through signal. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬─► SDRAM Ring Buffer (4096 samples) ─┬─► 3-Grain Low Oct (-12 st, +128 Q8/samp) ─► (÷ 32768) ──────────────────► (× Low Oct) ──┐
             │                                     │                                                                                           ▼
             │                                     └─► 2-Grain High Oct (+12 st, -256 Q8/samp) ─► (× 1.5 / 32768) ─► 12 kHz LPF ─► (× High Oct) ─►(+)─► L & R
             │                                                                                                                                 ▲
             └─────────────────────────────────────────────────────────► (× Dry) ──────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Parameter Handling**
   - All three knobs (`Low Oct`, `High Oct`, `Dry`) are scaled linearly by `1 / 255` (`0.003921569f`) at the start of `process` without per-sample slewing.
2. **Stage 1: SDRAM Ring Buffer Write**
   - Reads mono input `data[i]` (L) and writes it into `s_delayBuf[s_writeIdx[0]]` (`4096` floats = `~92.88 ms` at `44.1 kHz`), advancing `s_writeIdx[0]` modulo `4096`.
3. **Stage 2: Low-Octave (`-12 st`) 3-Grain Pitch Shifter**
   - Three grains initialized `120°` apart in Q24.8 phase (`0`, `0x55555`, `0xAAAAA` across period `1048576 = 4096 << 8`).
   - Each sample advances each grain phase by `+128.0f` Q8 sub-samples (`(1 - 2^(-1)) * 256 = +0.5` samples/sample), wrapping into `[0, 1048576]`.
   - Reads two adjacent delay samples at `s_writeIdx[0] - (phase >> 8)` and `idx - 1`, linearly interpolates using `phase & 0xFF`, and multiplies by a fixed-point half-sine window interpolated from `kWindowTable[513]` (`winIdx = phase >> 12`, `winFrac = (phase >> 5) & 0x7F`).
   - Summed 3-grain output is normalized by `1 / 32768` (`3.051758e-05f`).
4. **Stage 3: High-Octave (`+12 st`) 2-Grain Pitch Shifter & 12 kHz LPF**
   - Two grains initialized `180°` apart (`0`, `0x80000` across period `1048576`) advance by `-256.0f` Q8 sub-samples (`(1 - 2^(+1)) * 256 = -1.0` sample/sample).
   - Uses the exact same Q24.8 delay interpolation and `kWindowTable` half-sine windowing; the 2-grain sum is scaled by `1.5f / 32768.0f`.
   - Filtered by a 1st-order bilinear low-pass filter (`fc ≈ 12 kHz` at `44.1 kHz`) to attenuate upward-shift aliasing:
     $$y[n] = 0.5347844\,x[n] + 0.5347844\,x[n-1] - 0.06956889\,y[n-1]$$
5. **Stage 4: Output Mix & Bypass Behavior**
   - Output is `lowOct * LowOct + highOctLpf * HighOct + inL * Dry`, duplicated identically to `data[i]` (L) and `data[i + 1]` (R).
   - **Bypass (`*moduleSwitch == 0`)**: Sample processing is skipped, leaving `data[i]` and `data[i + 1]` untouched without clearing the delay buffer or filter state. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 136 bytes / 34 words)**:
  - `+0x00..+0x04`: `s_delayLen` (`4096`), `s_lpfA1` (`0.06956889f`)
  - `+0x08..+0x1C`: `Low Oct`, `High Oct`, `Dry` current and init caches
  - `+0x20..+0x3C`: `s_readIdx[2]`, `s_writeIdx[2]`, `s_lowSpeed` (`128.0f`), `s_highSpeed` (`-256.0f`), `s_lpfB[2]` (`0.5347844f`)
  - `+0x40..+0x84`: `s_lowPhase[2][3]`, `s_highPhase[2][2]`, `s_lpfX[2][2]`, `s_lpfY[2][2]` (channel 1 arrays are initialized in `init` but unused in `process`)
- **SDRAM Buffers (`FX3_MOD_SDRAM` @ `0x80800000`, 16384 bytes)**:
  - `s_delayBuf[4096]`: `4096`-float mono circular delay buffer (`~92.88 ms` at `44.1 kHz`), zeroed in `init`.
- **Key Numeric Constants**:
  - `1/255`: `0.003921569f` (`PLUGIN+0x634`)
  - Low-octave Q8 speed: `128.0f`; High-octave Q8 speed: `-256.0f`
  - Window normalization: `1/32768` (`3.051758e-05f`), High-octave grain gain `1.5f`
  - 1st-order 12 kHz LPF: `b0 = b1 = 0.5347844f`, `a1 = 0.06956889f`
  - Plugin-local LUT: `kWindowTable[513]` (`PLUGIN+0x644`, `0x00040A44`)
- **Shared `global.c` Tables**: None.

## Source Code

Decompiled C99 implementation: [Clean_Octa.c](../../../Components/Effects/Decompiled/FX3_MOD/Clean_Octa.c)
