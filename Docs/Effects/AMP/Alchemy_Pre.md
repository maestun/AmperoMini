# Alchemy Pre

**Alchemy Pre** models a classic all-tube clean bass preamp (Alembic F-2B style, derived from the Fender Showman/Twin passive tone-stack topology). It is a purely linear filter-based preamp model with no nonlinear waveshaper: two fixed pre-voicing biquads feed a 3rd-order single-precision passive `Bass`/`Middle`/`Treble` tone stack, followed by a switchable dual-biquad `Bright` voicing network and a slewed linear `Volume` output stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[47]` *(primary)* | `AlchemyPre` | 4848 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030159` | `0x000303F9` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Volume` | `v = B25[knob[0]]`, slewed per sample by `±0.0001f` | Linear post-voicing output level (`y * v * 0.025f`). |
| `knob[1]` | `Bright` | `br = (float)knob[1]` (`0.0f` = OFF, non-zero = ON) | Selects between the warm `Bright OFF` dual-biquad cascade (`-5.6 dB` roll-off at `10 kHz`) and the `Bright ON` dual-biquad cascade (`+0.5 dB` lift at `5–10 kHz`, `+6.1 dB` brighter at `10 kHz`). |
| `knob[2]` | `Bass` | `b = kAlchemyBassTable[knob[2]]` (`0.00996f`..`1.0f`, custom plugin LUT at `PLUGIN+0x0E78`), updated directly (un-slewed) | Controls low-frequency response and `Bass * Middle` / `Bass * Treble` coupling in the 3rd-order passive tone stack. |
| `knob[3]` | `Middle` | `m = B25[knob[3]]`, slewed per sample by `±0.0001f` | Controls midrange body/scoop in the 3rd-order passive tone stack. |
| `knob[4]` | `Treble` | `t = B25[knob[4]]`, slewed per sample by `±0.0001f` | Controls high-frequency treble tilt and `Bass * Treble` numerator interaction in the 3rd-order passive tone stack. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre Biquad 1 ─► Pre Biquad 2 ─► 3rd-Order Tone Stack ─┬─[Bright == 0]─► Off Biquad 1 ─► Off Biquad 2 ─┬─► × Volume × 0.025f ─┬─► data[i] (L)
                (fixed)         (fixed)        (float32 IIR: B,M,T)  │                                               │                      │
                                                                     └─[Bright != 0]─► On Biquad 1  ─► On Biquad 2  ─┘                      └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Parameter Acquisition & Per-Sample Slewing**
   - At block entry, target values are fetched from `B25[256]` (Volume, Middle, Treble), `kAlchemyBassTable[256]` (Bass), and `(float)knob[1]` (Bright).
   - Inside the sample loop (even when bypassed), `s_vol_cur`, `s_mid_cur`, and `s_treble_cur` slew linearly toward their targets at `±0.0001f` per sample (`~0.227 s` for a full `0..1` sweep at `44.1 kHz`).
   - Whenever active and `s_treble_cur != s_treble_target || s_mid_cur != s_mid_target || s_bass_cur != s_bass_target`, `s_bass_cur` snaps to `s_bass_target` and `alchemy_update_tonestack_coeffs()` (`sub_000308A0`) recomputes all 8 tone-stack coefficients.
2. **Fixed Pre-Voicing Cascade (`s_pre1`, `s_pre2`)**
   - Two Direct Form I biquads with implicit $a_0 = 1$:
     - **Biquad 1**: $b = [5.588956,\,-9.256,\,3.667084]$, $a = [1,\,-1.656742,\,0.6567492]$ (DC-blocking sub-bass high-pass pole near $z = 1$ with input gain).
     - **Biquad 2**: $b = [9.256,\,2.803437,\,0.0850923]$, $a = [1,\,0.163252,\,0.000938]$.
   - Combined response provides `+35.3 dB` flat passband gain from `30 Hz` to `2 kHz`, rolling off gently by `-0.7 dB` at `10 kHz`.
3. **3rd-Order Passive Tone Stack (`s_ts`)**
   - Direct Form I 3rd-order IIR evaluated in 32-bit float with explicit division by $a_0$:
     $$y[n] = \frac{\sum_{k=0}^{3} b_k x[n-k] - \sum_{k=1}^{3} a_k y[n-k]}{a_0}$$
   - Numerator coefficients couple $b$ (Bass), $m$ (Middle), $t$ (Treble), $b \cdot m$, and $b \cdot t$ (with a pure high-pass $bt(1 - z^{-1})^3$ treble term); denominator coefficients depend on $b$, $m$, and $b \cdot m$ plus small constant offsets ensuring numerical stability at zero knob settings.
4. **Switchable Bright Voicing Network**
   - Selects between two independent 2-biquad cascades (each keeping its own persistent delay-line state):
     - **Bright OFF (`s_bright_target == 0.0f`)**:
       - Stage 1: $b = [3.022165,\,-0.0148473,\,2.7\times10^{-6}]$, $a = [1,\,-0.4131615,\,1.1\times10^{-6}]$.
       - Stage 2: $b = [5.0386,\,1.947125,\,0.050814]$, $a = [1,\,0.193712,\,5.0\times10^{-7}]$.
       - Combined response: `+29.6 dB` low/mid gain, rolling off to `+27.4 dB` at `5 kHz` and `+24.0 dB` at `10 kHz`.
     - **Bright ON (`s_bright_target != 0.0f`)**:
       - Stage 1: $b = [4.36549,\,-7.312,\,2.951438]$, $a = [1,\,-1.660223,\,0.6614283]$.
       - Stage 2: $b = [7.312,\,0.0004087,\,0.0069188]$, $a = [1,\,-5.73\times10^{-5},\,0.0010827]$.
       - Combined response: `+29.7 dB` low/mid gain rising to `+30.1 dB` at `5–10 kHz`.
5. **Output Gain, Stereo Handling & Bypass**
   - Scales the voicing output by `s_vol_cur * 0.025f` (`-32.04 dB`, compensating the fixed gain stages and passive tone-stack insertion loss).
   - Mono left input `data[i]` is written dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues per-sample knob slewing and leaves `data[i]` / `data[i + 1]` untouched; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (no oversampling).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 368 bytes)**:
  - `+0x00..+0x24`: Target and active/slewed `float` states for Volume, Bright, Bass, Middle, and Treble.
  - `+0x28..+0x54`: Normalized denominator pairs `(a1, a2)` for the six fixed biquads (`pre1`, `pre2`, `off1`, `off2`, `on1`, `on2`).
  - `+0x58..+0x9C`: `b[3]`, `x[3]`, `y[3]` for `pre1` and `pre2`.
  - `+0xA0..+0xDC`: `b[4]`, `a[4]`, `x[4]`, `y[4]` for the 3rd-order passive tone stack.
  - `+0xE0..+0x16C`: `b[3]`, `x[3]`, `y[3]` for `off1`, `off2`, `on1`, and `on2`.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Per-sample slew step = `0.0001f`
  - Output gain constant = `0.025f`
- **Lookup Tables**:
  - Shared `global.c`: `B25[256]` (embedded at `0x00030A6C`)
  - Plugin-embedded: `kAlchemyBassTable[256]` at `0x00030E78` (`0.00996f` flat floor for indices `0..7`, rising nonlinearly to `1.0f` at indices `253..255`).

## Source Code

Decompiled C99 implementation: [Alchemy_Pre.c](../../../Components/Effects/Decompiled/AMP/Alchemy_Pre.c)
