# Voxy Bass

**Voxy Bass** models the clean bass preamp and passive Baxandall/Vox-style two-band tone stack of a vintage British bass amplifier (Vox AC100 / Vox Bass). It is a purely linear preamp model (no waveshaper or oversampling) consisting of two cascaded fixed pre-voicing biquads, a 3rd-order passive `Bass`/`Treble` tone stack with smooth per-sample parameter slewing, and a linear `Volume` output stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[50]` *(primary)* | `VoxyBass` | 4512 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030159` | `0x0003026D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Volume` | `v = B25[knob[0]]`, slewed per sample by `±0.0001f` | Linear output gain control (`y * v * 50.0f`, up to `+34 dB` makeup gain for the passive tone stack attenuation). |
| `knob[1]` | `Bass` | `b = s_bass_taper[knob[1]] * 0.9f` (custom 256-entry log taper @ `0x00030D58`, range `0.0009..0.855`), slewed per sample by `±0.0001f` | Controls both the numerator (`b`, `b^2`, `b*t`, `b^2*t`) and denominator (`b`, `b^2`) of the 3rd-order passive tone stack. |
| `knob[2]` | `Treble` | `t = B25[knob[2]]`, slewed per sample by `±0.0001f` | Controls the treble numerator terms (`t`, `b*t`, `b^2*t`) of the 3rd-order passive tone stack. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-Voicing Biquad 1 ─► Pre-Voicing Biquad 2 ─► 3rd-Order Passive Tone Stack ─► × Volume ─► × 50.0f ─┬─► data[i] (L)
               (sub-bass roll-off)     (+2.54 dB / 9.5 kHz)    (Bass, Treble, unnorm a0)                            └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Slewing**
   - At the start of each `process` block, `s_vol_target`, `s_bass_target`, and `s_treble_target` are looked up from `B25[256]` and the embedded custom log taper `s_bass_taper[256]` (`× 0.9f`).
   - On every sample iteration (even when bypassed), `vol_cur`, `bass_cur`, and `treble_cur` slew linearly by `±0.0001f` per sample (`~0.227 s` for a full `0..1` sweep at `44.1 kHz`).
   - When active and either `bass_cur != s_bass_target` or `treble_cur != s_treble_target`, the 8 tone-stack coefficients (`s_ts_b[0..3]`, `s_ts_a[0..3]`) are recomputed in place.
2. **Pre-Voicing Biquad Cascade (`s_pre1`, `s_pre2`)**
   - Two Direct Form I biquads (`a0 = 1.0f`) shape the input prior to the tone stack:
     - **Stage 1 (`s_pre1`)**: `b = {0.7310825, -1.334223, 0.6036582}`, `a = {1, -1.830879, 0.8317154}` — gentle sub-bass attenuation (`-4.2 dB` at DC, `-2.4 dB` around `306 Hz`, `-2.7 dB` at `10 kHz`).
     - **Stage 2 (`s_pre2`)**: `b = {1.334223, 0.282383, 0.032157}`, `a = {1, 0.2000547, 0.0309731}` — `+2.54 dB` broadband makeup with slight high-frequency presence (`+2.59 dB` @ `9.5 kHz`) and Nyquist roll-off. Together the two stages yield nearly unity midband gain with gentle sub-bass tightening.
3. **3rd-Order Passive Tone Stack (`s_ts`)**
   - Evaluates a single-precision Direct Form I 3rd-order IIR filter with explicit division by `s_ts_a[0]`:
     $$y[n] = \frac{\sum_{k=0}^{3} b_k x[n-k] - \sum_{k=1}^{3} a_k y[n-k]}{a_0}$$
   - Denominator coefficients `a[0..3]` are quadratic polynomials in `b = bass_cur` alone, while numerator coefficients `b[0..3]` combine `b`, `b^2`, `t`, `b*t`, and `b^2*t` (characteristic of a passive Vox/Baxandall 2-knob tone network discretized via bilinear transform).
4. **Output Scaling, Stereo Handling & Bypass**
   - Multiplies `y_ts` by `vol_cur * 50.0f` and writes dual-mono output to `data[i]` (L) and `data[i + 1]` (R).
   - **Bypass (`*moduleSwitch == 0`)**: Continues slewing all 3 parameters per sample and leaves `data[i]` and `data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (no oversampling).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 176 bytes)**:
  - `+0x00..+0x14`: Target and slewed `float` states for Volume, Bass, and Treble.
  - `+0x18..+0x24`: Feedback coefficients `a1, a2` for `s_pre1` and `s_pre2`.
  - `+0x28..+0x6C`: Feedforward coefficients `b[0..2]` and delay lines `x[0..2], y[0..2]` for `s_pre1` and `s_pre2`.
  - `+0x70..+0xAC`: 3rd-order tone stack coefficients `b[0..3], a[0..3]` and delay lines `x[0..3], y[0..3]`.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Slew step = `0.0001f`/sample
  - Bass pot scale = `0.9f`
  - Output makeup gain = `50.0f`
- **Shared `global.c` & Embedded RODATA Tables**:
  - `B25[256]` (embedded at `0x0003094C`)
  - Custom 256-entry Bass log taper `s_bass_taper[256]` (embedded at `0x00030D58`: `[0.01, 0.01, 0.001, ..., 0.723504, 0.95, 0.95]`)

## Source Code

Decompiled C99 implementation: [Voxy_Bass.c](../../../Components/Effects/Decompiled/AMP/Voxy_Bass.c)
