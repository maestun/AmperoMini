# Ampage Flip

**Ampage Flip** models the classic Ampeg B-15N Portaflex ("Flip Top") tube bass combo amplifier. It pairs a 3-knob preamp (`Volume`, `Bass`, `Treble`) built from a fixed 2nd-order pre-voicing stage, a 4th-order Baxandall `Bass`/`Treble` tone stack, and a 2nd-order `Volume`-dependent coupling filter with a **4× oversampled (`176.4 kHz`) symmetric exponential soft-clipping power/tube saturation stage** and a 40-tap anti-aliasing decimation FIR filter.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[49]` *(primary)* | `AmpageFilp` | 4652 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x000304D9` | `0x00030669` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Volume` | `v = (float)knob[0] * d255` (`0.0f..1.0f`), slewed per sample by `±0.0001f` | Controls drive level and frequency-dependent loading into the tube saturation stage via a quadratic 2nd-order Volume filter. |
| `knob[1]` | `Bass` | `b = (float)knob[1] * d255` (`0.0f..1.0f`), slewed per sample by `±0.0001f` | Controls low-frequency boost/cut in the 4th-order Baxandall tone stack (`sub_00030B68`). |
| `knob[2]` | `Treble` | `t = (float)knob[2] * d255` (`0.0f..1.0f`), slewed per sample by `±0.0001f` | Controls high-frequency boost/cut in the 4th-order Baxandall tone stack (`sub_00030B68`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre IIR2 ─► 4th-Order Tone Stack ─► 2nd-Order Volume IIR ─► × 0.5f ─► 4× Linear Interp ─► Exp Soft Clipper ─► 40-tap AA FIR ─► × 0.2f ─┬─► data[i] (L)
               (fixed)      (float32: Bass,Treb)    (quadratic in Vol)                (176.4 kHz, 3-step)  (±40, 1-exp(-0.2|x|)) (4x15k decimate)      │
                                                                                                                                                       └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Per-Sample Linear Slewing & Dynamic Coefficient Updates**
   - All three knobs are linearly normalized via `d255 = 1.0f / 255.0f` and slewed every sample by `±0.0001f` (`~0.227 s` full sweep at `44.1 kHz`), even when bypassed.
   - When active and `s_bass_cur` or `s_treble_cur` is slewing, `ampage_flip_update_tonestack_coeffs()` (`sub_00030B68`) updates the 4th-order tone stack.
   - When active and `s_vol_cur` is slewing, `ampage_flip_update_vol_coeffs()` updates the 2nd-order Volume filter inline.
2. **Fixed 2nd-Order Pre-Voicing Filter (`s_pre`)**
   - Direct Form I 2nd-order IIR ($a_0 = 1.0$):
     $$b = [15.34285,\,14.39491,\,1.956452], \qquad a = [1.0,\,0.7974165,\,0.0285244]$$
   - Provides `+24.8 dB` flat passband gain (`30 Hz`–`2 kHz`) with a gentle high-frequency roll-off (`-0.8 dB` at `10 kHz`).
3. **4th-Order Baxandall Tone Stack (`s_ts`)**
   - Direct Form I 4th-order IIR with explicit division by $a_0$, evaluated in single precision.
   - All 10 coefficients (`b[0..4]`, `a[0..4]`) are biquadratic polynomials in $(b, t)$ spanning $\{b^2 t^2,\,b^2 t,\,b^2,\,b t^2,\,b t,\,b,\,t^2,\,t,\,1\}$.
4. **2nd-Order Volume-Dependent Filter (`s_vol`)**
   - Direct Form I 2nd-order IIR parameterized quadratically in $v = \text{s\_vol\_cur}$:
     $$b_0 = v^2 - 1.002268 v, \quad b_1 = -2 v^2 + 2 v, \quad b_2 = v^2 - 0.9977324 v$$
     $$a_0 = v^2 - 0.9994331 v - 0.002835753, \quad a_1 = -2 v^2 + 2 v - 2.570945\times10^{-6}, \quad a_2 = v^2 - 1.000567 v + 0.002833182$$
   - Produces zero output at $v = 0$ and rises to full drive into the waveshaper at $v = 1$, modeling the volume-pot loading and coupling capacitor interaction.
5. **4× Linear Oversampling (`176.4 kHz`) & Exponential Soft Clipper**
   - Scales `y3` by `0.5f` to form `cur = s_os_cur_in`, and generates 4 oversampled points between `prev = s_os_prev_in` and `cur` using a 3-step linear ramp (`step = (cur - prev) / 3.0f`):
     $$\text{os\_in}[k] = \text{prev} + k \cdot \frac{\text{cur} - \text{prev}}{3}, \quad k \in \{0, 1, 2, 3\}$$
   - Each of the 4 oversampled samples passes through a symmetric exponential soft-clipping waveshaper:
     $$f(x) = \begin{cases} 40.0, & x \ge 40.0 \\ -40.0, & x \le -40.0 \\ \operatorname{sgn}(x)\cdot 40.0 \cdot \left(1 - e^{-0.2 |x|}\right), & |x| < 40.0 \end{cases}$$
   - Small-signal slope is $40 \times 0.2 = 8.0\times$ (`+18.1 dB`), compressing smoothly toward `±40.0` at high `Volume` settings for warm odd-harmonic tube saturation.
6. **40-Tap Anti-Aliasing Decimation FIR & Output**
   - Shifts the 40-sample delay line `s_aa_buf[40]` by 4 samples (`memmove`), loads the 4 waveshaped samples newest-first (`s_aa_buf[3..0] = os_out[0..3]`), and convolves with `coeffAntiAliasing4x15k[40]` (linear-phase `15 kHz` low-pass FIR at `176.4 kHz`).
   - Updates `s_os_prev_in = s_os_cur_in`, scales the decimated output by `0.2f`, and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues per-sample knob slewing and passes `data[i]` / `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` baseband; `176400 Hz` (`4×` oversampled) inside the waveshaper and decimation FIR.
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 368 bytes)**:
  - `+0x00..+0x04`: `s_os_cur_in`, `s_os_prev_in` (4× interpolation endpoints).
  - `+0x08..+0x1C`: Target and slewed `float` states for Volume, Bass, and Treble.
  - `+0x20..+0x4C`: Fixed pre-voicing 2nd-order filter (`b[3], a[3], x[3], y[3]`).
  - `+0x50..+0x9C`: 4th-order Bass/Treble tone stack (`b[5], a[5], x[5], y[5]`).
  - `+0xA0..+0xCC`: 2nd-order Volume filter (`b[3], a[3], x[3], y[3]`).
  - `+0xD0..+0x16F`: `s_aa_buf[40]` (40-tap decimation FIR delay line, 160 bytes).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Per-sample slew step = `0.0001f`
  - Pre-waveshaper scale = `0.5f`; waveshaper clamp = `±40.0f`, exponential drive = `-0.2f`
  - Post-FIR output scale = `0.2f`
- **Shared `global.c` Lookup Tables**:
  - `d255` (`0.00392156886f` = `1.0f / 255.0f`, embedded at `0x0003110C`)
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00031110`)

## Source Code

Decompiled C99 implementation: [Ampage_Flip.c](../../../Components/Effects/Decompiled/AMP/Ampage_Flip.c)
