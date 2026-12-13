# Acoustic Refiner

Mono-to-dual-mono 6-band parametric acoustic body EQ implemented as 11 cascaded Direct Form I biquad stages. A single `Shape` knob (`0..255`) simultaneously indexes six 63-step precomputed biquad coefficient tables (five 4th-order dual-biquad bands and one 2nd-order single-biquad band) to reshape piezo/magnetic acoustic guitar pickups toward a balanced acoustic body resonance.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|------|---------------|-------------|-----------|-----------|------------|-------------|----------------|
| `FX3_MOD[17]` | `AcousticRefiner` | 10648 B | `0x00040400` | `0x2001E000` | `0x80800000` | `0x00040589` | `0x000405A9` |

## Parameters (Knobs)

| Knob | MCU Parameter | Scaling Formula / Curve | DSP Role |
|------|---------------|-------------------------|----------|
| `knob[0]` | Shape | Maps `0..255` to 6 band table indices (`0..62`) via linear and nonlinear (`s_shape_curve[256]`) scaling by `0.2470588f` (`63 / 255`) | Morphs all 6 parametric acoustic EQ bands simultaneously |

### Band Index Mapping (`scale = 0.2470588f`)

| Band | Stages | Table Offset | Index Formula | Index Range (`knob[0]=0..255`) |
|------|--------|--------------|---------------|--------------------------------|
| Band 0 | 2 (4th-order) | `PLUGIN+0xC00` | `(int32_t)((knob[0] * 0.5f + 127.5f) * scale)` | `31..62` |
| Band 2 | 2 (4th-order) | `PLUGIN+0x15D8` | `(int32_t)((127.5f - knob[0] * 0.25f) * scale)` | `15..31` |
| Band 3 | 2 (4th-order) | `PLUGIN+0x1AC4` | `(int32_t)((127.5f - s_shape_curve[knob[0]]) * scale)` | `0..31` |
| Band 4 | 2 (4th-order) | `PLUGIN+0x1FB0` | `(int32_t)((knob[0] * 0.125f + 127.5f) * scale)` | `31..39` |
| Band 5 | 2 (4th-order) | `PLUGIN+0x249C` | `(int32_t)((knob[0] * 0.25f + 100.0f) * scale)` | `24..40` |
| Band 1 | 1 (2nd-order) | `PLUGIN+0x10EC` | `(int32_t)((knob[0] * 0.25f + 127.5f) * scale)` | `31..47` |

## DSP Signal Flow & Algorithm

```
inL ──> [Band 0 x2] ──> [Band 2 x2] ──> [Band 3 x2] ──> [Band 4 x2] ──> [Band 5 x2] ──> [Band 1 x1] ──> outL/R
          (idx_b0)        (idx_b2)        (idx_b3)        (idx_b4)        (idx_b5)        (idx_b1)
```

### Stage-by-Stage Breakdown

1. **Block-Rate Coefficient Lookup**:
   At the beginning of `Acoustic_Refiner_process`, `knob[0]` computes the 6 integer step indices (`idx_b0`..`idx_b5`) into the 63-step precomputed numerator (`num[3]`) and normalized denominator (`den[2] = {a1, a2}`, implicit `a0 = 1.0f`) tables.
2. **11-Stage Cascaded Direct Form I Biquad Chain**:
   For each stereo sample pair when `*moduleSwitch != 0`, `inL = data[2*i]` passes sequentially through 11 Direct Form I biquad sections:
   `y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]`
   (two identical stages each for Bands 0, 2, 3, 4, 5, followed by one stage for Band 1).
3. **Output & Bypass**:
   - **Active (`*moduleSwitch != 0`)**: Writes the equalized mono signal to both `data[2*i]` and `data[2*i+1]` (dual-mono stereo).
   - **Bypassed (`*moduleSwitch == 0`)**: Leaves input stereo samples untouched in-place.

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`FS = 44100.0f`)
- **DTCM State (`FX3_MOD_RAM`, base `0x2001E000`, 264 B)**:
  - `+0x00..+0x83`: `float s_biquad_x[11][3]` (`132 B`)
  - `+0x84..+0x107`: `float s_biquad_y[11][3]` (`132 B`)
- **SDRAM Buffers**: None used.
- **Embedded Tables (8,584 B total in `.rodata`)**:
  - `s_shape_curve[256]` (`PLUGIN+0x800`, `1024 B`)
  - 6 × 63 biquad `num[3]` + `den[2]` tables (`PLUGIN+0xC00 .. 0x2987`, `6 * 1260 B = 7560 B`)
- **Shared Lookup Tables (`global.c`)**: None used.

## Source

Decompiled C99 implementation: [Acoustic_Refiner.c](../../../Components/Effects/Decompiled/FX3_MOD/Acoustic_Refiner.c)
