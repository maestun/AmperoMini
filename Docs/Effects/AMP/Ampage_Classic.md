# Ampage Classic

**Ampage Classic** models the preamp and tone-shaping architecture of the iconic Ampeg SVT Classic bass amplifier. It is a purely linear multi-stage IIR filter chain with no waveshaper, featuring a slewed input `Gain` stage, two fixed pre-voicing biquads, a 4th-order Baxandall-style `Bass`/`Treble` tone stack, a dedicated 3rd-order `Treble` voicing network, a 3rd-order 5-position Ultra-Midrange filter (`~220 Hz`, `~450 Hz`, `~800 Hz`, `~1.6 kHz`, `~3.0 kHz`), and a slewed `Master` output stage. All variable tone-stack coefficients are computed in IEEE-754 double precision (`64-bit`) and cast to single precision (`32-bit`) for real-time audio filtering.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[48]` *(primary)* | `AmpageClassic` | 14084 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030159` | `0x000302E9` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = B25[knob[0]]`, slewed per sample by `±0.0001f` | Input preamp gain (`data[i] * 70.0f * g`). |
| `knob[1]` | `Bass` | `b = B25[knob[1]]`, updated at block rate | Controls low-frequency boost/cut in the 4th-order Bass/Treble tone stack (`sub_000307E8`). |
| `knob[2]` | `Middle` | `m = kAmpageMidTable[knob[2]]` (linear `0.2f`..`0.9f`, `PLUGIN+0x329C`), updated at block rate | Controls midrange boost/cut depth in the 3rd-order 5-position Midrange filter (`sub_000315D8`). |
| `knob[3]` | `Midrange` | `sel = (float)knob[3]` (`0.0f`, `1.0f`, `2.0f`, `3.0f`, `4.0f`), updated at block rate | Selects the 5 SVT Midrange center frequencies: `0` ≈ `220 Hz`, `1` ≈ `450 Hz`, `2` ≈ `800 Hz`, `3` ≈ `1.6 kHz`, `4` ≈ `3.0 kHz`. |
| `knob[4]` | `Treble` | Dual-mapped at block rate: `t = B25[knob[4]]` (Bass/Treble stack) and `tl = kAmpageTrebleTable[knob[4]]` (linear `0.6f`..`1.0f`, `PLUGIN+0x2E9C`, Treble voicing stage) | Jointly controls high-frequency shelving in the 4th-order Bass/Treble tone stack and upper-harmonic voicing in the 3rd-order Treble filter (`sub_00032128`). |
| `knob[5]` | `Master` | `mv = B25[knob[5]]`, slewed per sample by `±0.0001f` | Output master volume (`y * 2.0f * mv`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × 70.0f × Gain ─► Pre Biquad 1 ─► Pre Biquad 2 ─► 4th-Order Bass/Treble ─► 3rd-Order Treble ─► 3rd-Order Midrange ─► × 2.0f × Master ─┬─► data[i] (L)
                                   (fixed)         (fixed)        (B25 Bass, B25 Treble)   (lin 0.6..1.0)      (5-pos: 0..4, Mid)                    │
                                                                                                                                                     └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Block-Rate Tone-Stack Updates & Per-Sample Gain Slewing**
   - At block entry, all knob targets are updated. Tone-stack filter coefficients are recalculated once per block whenever their respective controls change:
     - `Bass` or `Treble (B25)` change → `ampage_classic_update_bt_coeffs()` (`sub_000307E8`)
     - `Treble (0.6..1.0)` change → `ampage_classic_update_treble_coeffs()` (`sub_00032128`)
     - `Middle` or `Midrange` change → `ampage_classic_update_midrange_coeffs()` (`sub_000315D8`)
   - Because Cortex-M7 `fpv5-sp-d16` lacks hardware double-precision arithmetic, these coefficient-design routines invoke software IEEE-754 double routines (`__aeabi_f2d`, `__aeabi_dmul`, `__aeabi_dadd`, `__aeabi_dsub`, `__aeabi_drsub`, `__aeabi_dneg`, `__aeabi_d2f`) to avoid precision loss in the high-order polynomial cancellations, storing the final `float` coefficients into DTCM.
   - Inside the sample loop, `s_gain_cur` and `s_master_cur` slew linearly by `±0.0001f` per sample (even while bypassed) and are written back after the loop.
2. **Input Gain & Fixed Pre-Voicing Biquads (`s_pre1`, `s_pre2`)**
   - Input is scaled by `70.0f * gain_cur`.
   - Two Direct Form I biquads with implicit $a_0 = 1$:
     - **Biquad 1**: $b = [0.7322989,\,-1.171834,\,0.4405594]$, $a = [1,\,-1.814524,\,0.8153989]$.
     - **Biquad 2**: $b = [1.132599,\,-1.171834,\,0.227122]$, $a = [1,\,-0.8842405,\,0.1811192]$.
   - Combined response imparts a subtle bass-amp input contour: `-1.2 dB` at `30 Hz`, `+0.1 dB` at `250 Hz`, rolling off to `-1.7 dB` at `10 kHz`.
3. **4th-Order Bass/Treble Tone Stack (`s_bt`)**
   - Direct Form I 4th-order IIR filter with explicit division by $a_0$:
     $$y[n] = \frac{\sum_{k=0}^{4} b_k x[n-k] - \sum_{k=1}^{4} a_k y[n-k]}{a_0}$$
   - Each of the 10 coefficients (`b[0..4]`, `a[0..4]`) is a biquadratic polynomial in $(b, t)$ containing all 9 monomials $\{b^2 t^2,\,b^2 t,\,b^2,\,b t^2,\,b t,\,b,\,t^2,\,t,\,1\}$.
4. **3rd-Order Treble Voicing Filter (`s_treb`)**
   - Direct Form I 3rd-order IIR parameterized quadratically in $tl \in [0.6,\,1.0]$ (`kAmpageTrebleTable[knob[4]]`), reinforcing the top-end presence/treble shelf independently of the main Baxandall network.
5. **3rd-Order 5-Position Midrange Filter (`s_mid`)**
   - Direct Form I 3rd-order IIR switched by `knob[3]` (`0..4`), with quadratic polynomials in $m \in [0.2,\,0.9]$ (`kAmpageMidTable[knob[2]]`).
   - Measured peak boost/cut span (`m = 0.9` vs. `m = 0.2`) across the 5 positions:
     - Position `0`: `~220 Hz` (`+16.2 dB` span, peak at `202 Hz`)
     - Position `1`: `~450 Hz` (`+16.2 dB` span, peak at `463 Hz`)
     - Position `2`: `~800 Hz` (`+16.2 dB` span, peak at `834 Hz`)
     - Position `3`: `~1.6 kHz` (`+18.3 dB` span, peak at `1607 Hz`)
     - Position `4`: `~3.0 kHz` (`+20.6 dB` span, peak at `2891 Hz`)
   - Values of `knob[3]` outside `0..4` leave the previous `s_mid` coefficients unchanged.
6. **Master Output, Stereo Handling & Bypass**
   - Output is scaled by `2.0f * master_cur` (`140.0f * gain_cur * master_cur` net linear gain multiplier before filter responses).
   - Mono left channel `data[i]` is duplicated dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Still executes block-rate coefficient updates and per-sample `Gain`/`Master` slewing while passing `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (no oversampling).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 352 bytes)**:
  - `+0x00..+0x34`: Target and active/slewed `float` states for Gain, Bass, Middle, Midrange, Treble (B25), Treble (linear), and Master.
  - `+0x38..+0x44`: Normalized denominator pairs `(a1, a2)` for `pre1` and `pre2`.
  - `+0x48..+0x8C`: `b[3]`, `x[3]`, `y[3]` for `pre1` and `pre2`.
  - `+0x90..+0xDC`: `b[5]`, `a[5]`, `x[5]`, `y[5]` for the 4th-order Bass/Treble tone stack.
  - `+0xE0..+0x11C`: `b[4]`, `a[4]`, `x[4]`, `y[4]` for the 3rd-order Treble voicing filter.
  - `+0x120..+0x15C`: `b[4]`, `a[4]`, `x[4]`, `y[4]` for the 3rd-order Midrange filter.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Per-sample slew step (`Gain`, `Master`) = `0.0001f`
  - Input gain factor = `70.0f`, output master factor = `2.0f`
- **Lookup Tables**:
  - Shared `global.c`: `B25[256]` (embedded at `0x00032A8C`)
  - Plugin-embedded: `kAmpageTrebleTable[256]` at `0x00032E9C` (linear `0.6f..1.0f`)
  - Plugin-embedded: `kAmpageMidTable[256]` at `0x0003329C` (linear `0.2f..0.9f`)

## Source Code

Decompiled C99 implementation: [Ampage_Classic.c](../../../Components/Effects/Decompiled/AMP/Ampage_Classic.c)
