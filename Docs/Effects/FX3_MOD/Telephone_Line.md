# Telephone Line

Lo-fi telephone handset simulator combining sparse Park-Miller LCG line-crackle noise, a 7-stage cascaded biquad bandpass/formant filter, a fixed 351-sample pre-delay, and a sine-modulated short delay line ("Shake") with `+23.5 dB` (`15x`) makeup gain, outputting dual-mono stereo.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `FX3_MOD[23]` | `TeleLine` | 4852 B | `0x00040400` | `0x2001E000` | `0x80800000` | `0x000408F9` | `0x000409C1` |
| `FX1[15]` | `TeleLine` | 4852 B | `0x00023800` | `0x20016C00` | `0x80780000` | `0x00023CF9` | `0x00023DC1` |
| `FX2_DRV[31]` | `TeleLine` | 4852 B | `0x00029C00` | `0x20019000` | `0x803E0000` | `0x0002A0F9` | `0x0002A1C1` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Noise | `A25[knob[0]]` (`0.0..1.0`) | Level of sparse static/crackle impulses mixed into the input prior to the bandpass filter |
| `knob[1]` | Shake | `B25[knob[1]] * 0.8f` (`0.0..0.8`, slewed by `0.001f` per `process` call) | Modulated delay excursion depth (`10.0` to `10.0 + depth * 129.0` samples at `~1.66 Hz`) |

## DSP Signal Flow & Algorithm

```
inL ──> (+) ──> [7-Stage Biquad Bandpass] ──> [Fixed Delay (351 smp)] ──> [Mod Delay "Shake"] ──> [* 15.0] ──> outL/R
         ▲                                                                       ▲
         │                                                                       │
  [Park-Miller LCG]                                                        [Sine LFO ~1.66 Hz]
  (thresh >= 0.995, * 0.1 * Noise)                                          (10 .. 10 + 129*depth smp)
```

### Stage-by-Stage Breakdown

1. **Sparse Line Crackle Noise (`Noise`)**:
   - Advances a 31-bit Park-Miller LCG (`seed = 16807 * seed mod (2^31 - 1)`, initialized to `1`) via Schrage's method (`q = 127773`, `r = 2836`).
   - Maps the integer state to uniform `(-1.0, +1.0)` and gates out all values `< 0.995f` (`0.25%` impulse density, ~110 crackles/sec at `44.1 kHz`).
   - Scales surviving impulses by `0.1f * A25[knob[0]]` and sums them with `data[2*i]`.
2. **7-Stage Cascaded Biquad Telephone Filter**:
   - Processes the noisy mono signal through 7 Direct Form I biquad sections in series (`PLUGIN+0x11CC` numerators, `PLUGIN+0x1220` denominators), forming a steep telephone handset bandpass/resonance profile.
3. **Fixed Pre-Delay**:
   - Writes the filtered signal into a `352`-sample circular buffer (`write_idx` initialized to `351`, `read_idx` initialized to `0`), providing a constant `351`-sample (~7.96 ms) offset.
4. **Modulated Delay ("Shake") & Makeup Gain**:
   - Runs a fixed-rate sine LFO (`freq = 5.102041e-06f + 0.3f * 0.0001082766f = 3.7585e-05` cycles/sample, `~1.6575 Hz`) with phase-continuity scaling (`s_lfo_counter *= prevFreq / curFreq`).
   - Modulates a `150`-sample circular delay line between `10.0` and `10.0 + s_shake_depth * 129.0` samples (`149 - 20 = 129`) with 2-point linear interpolation.
   - Multiplies by `15.0f` (`+23.5 dB`) makeup gain and writes the result to both `data[2*i]` and `data[2*i+1]` (dual-mono stereo).
5. **Bypass**:
   - When `*moduleSwitch == 0`, leaves `data[2*i]` and `data[2*i+1]` untouched in-place.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`FX3_MOD_RAM`, base `0x2001E000`, 2,240 B)**:
  - `+0x00..+0x3F`: Control/LFO/RNG state (`s_lfo_counter`, `s_rng_state`, delay indices, `s_shake_depth`)
  - `+0x40..+0x5BF`: Fixed delay buffer (`352` floats = `1408 B`)
  - `+0x5C0..+0x817`: Modulated delay buffer (`150` floats = `600 B`)
  - `+0x818..+0x8BF`: 7-stage biquad `x[7][3]` (`84 B`) and `y[7][3]` (`84 B`)
- **SDRAM Buffers**: None used.
- **Embedded Tables**: 7-stage biquad SOS coefficients (`PLUGIN+0x11CC`, 42 floats total).
- **Shared Lookup Tables (`global.c`)**:
  - `A25[256]` (`0x00040DC0`) for Noise level
  - `B25[256]` (`0x000411C0`) for Shake depth

## Source

Decompiled C99 implementation: [Telephone_Line.c](../../../Components/Effects/Decompiled/FX3_MOD/Telephone_Line.c)
