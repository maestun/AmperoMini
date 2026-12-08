# Ring Mod

**Ring Mod** is a classic amplitude/ring modulator that multiplies the dry input signal by a phase-continuous internal cosine carrier (`75 Hz .. 2125 Hz`), shapes the modulated sidebands with a 1-pole **Tone** low-pass filter, and blends wet and dry signals via a sample-slewed **Mix** control.

Decompiled source: [Ring_Mod.c](../../../Components/Effects/Decompiled/FX3_MOD/Ring_Mod.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[27]` *(primary)* | `RingMod` | 4084 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x00040831` | `0x000408C9` |
| `FX1[19]` | `RingMod` | 4084 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023C31` | `0x00023CC9` |
| `FX2_DRV[35]` | `RingMod` | 4084 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A031` | `0x0002A0C9` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `mix = B25[knob[0]]` (`0.0 .. 1.0`), sample-slewed by `±0.0005f` | Linear wet/dry crossfade |
| `knob[1]` | **Freq** | `f = B25[knob[1]]`, coarse carrier `100.0f + 2000.0f * f^3` (`100 .. 2100 Hz`) | Coarse carrier oscillator frequency |
| `knob[2]` | **Fine** | `fine = B25[knob[2]] - 0.5f`, offset `50.0f * fine` (`-25 .. +25 Hz`) | Fine carrier frequency detune |
| `knob[3]` | **Tone** | `tone = kRingModToneTable[knob[3]]` (`0.1 .. 1.0`) | 1-pole low-pass filter smoothing coefficient on modulated output |

## DSP Signal Flow & Algorithm

```text
               ┌────────────────────────── (1 - Mix) ──────────────────────────┐
               │                                                               ▼
data[i] (L) ───┴──► (×) ──► 1-Pole Tone LPF ───────────────────────────────► Wet/Dry Mix ─┬─► data[i] (L)
                     ▲      y[n] = t*x[n] + (1-t)*y[n-1]                      (±0.0005/s) └─► data[i+1] (R)
                     │
             Cosine Oscillator
       fc = 100 + 2000*f^3 + 50*fine
```

### Stage-by-Stage Breakdown

1. **Carrier Frequency & Phase Continuity**
   - Computes carrier frequency `fc_hz = 100.0f + 2000.0f * f^3 + 50.0f * (B25[Fine] - 0.5f)` (`75 Hz .. 2125 Hz`), normalized as `fc_norm = fc_hz / 44100.0f`.
   - When `fc_norm` changes (`s_fc_prev != fc_norm`), the sample phase counter `s_phase` is rescaled by `s_fc_prev / fc_norm` so the instantaneous phase `fc_norm * s_phase` remains click-free.
   - Generates `carrier = cosf(fc_norm * 6.283185f * s_phase)`, increments `s_phase += 1.0f`, and wraps by `-= 1.0f / fc_norm` when `s_phase > 1.0f / fc_norm`.

2. **Ring Modulation & Tone Filter**
   - Multiplies mono left input `data[i]` by `carrier`.
   - Applies a 1st-order IIR low-pass filter (`b = [tone, 0]`, `a1 = tone - 1.0f`):
     $$y[n] = \text{tone} \cdot \text{mod}[n] + (1 - \text{tone}) \cdot y[n-1]$$
   - `kRingModToneTable` clamps at `0.1f` for indices `0..2`, ramps linearly from `0.1f` to `1.0f` over indices `2..253`, and clamps at `1.0f` for indices `253..255`.

3. **Slewed Wet/Dry Mix & Stereo Handling**
   - `s_mix_cur` slews toward `B25[knob[0]]` by `±0.0005f` per sample.
   - Outputs `y * mix + (1.0f - mix) * data[i]` as dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Passes `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM (`FX3_MOD_RAM`, base `0x2001E000`, 56 bytes)**:
  - `+0x000`: `uint8_t s_freq_changed` pending phase-rescale flag.
  - `+0x004..+0x01C`: Oscillator phase (`s_phase`), filter `a1`, slewed mix (`s_mix_cur`), and cached carrier frequencies (`s_fc_prev`, `s_fc_cur`).
  - `+0x020..+0x034`: Tone LPF state (`y[2]`, `x[2]`) and feedforward coefficients (`b[2]`).
- **SDRAM Buffers**: None used.
- **Shared `global.c` & Embedded RODATA Tables**:
  - `B25[256]` (matched at `0x00040B74`).
  - `kRingModToneTable[256]` (embedded at `PLUGIN+0xB7C` / `0x00040F7C`, ramping `0.1f .. 1.0f`).
