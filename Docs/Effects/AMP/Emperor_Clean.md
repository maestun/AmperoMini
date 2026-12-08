# Emperor Clean

**Emperor Clean** is an `8×`-oversampled boutique clean tube amplifier model featuring Gain-squared input drive, `Bass` and `Middle` pre-clipping EQ biquads, a hyperbolic soft-clipping saturator, a `Treble`/`Master`-coupled 3rd-order tone stack, and a negative-feedback `Presence` biquad. Linear-phase `8×` polyphase FIR interpolation (`numInt18K[8][5]`) and `40`-tap symmetric FIR decimation (`numDec18K[20]`) keep harmonic aliasing below the `18 kHz` band edge.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[5]` *(primary)* | `EmperorClean` | 9612 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030285` | `0x0003054D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = kEmperorGainTable[knob[0]]` (`0.0 .. 0.381568`, plugin LUT @ `0x0003191C`), slewed per sample by `±0.0001f` | Scales input drive quadratically (`40.0f * g * g`) prior to the pre-EQ and `8×` soft-clipper. |
| `knob[1]` | `Presence` | `p = 1.0f - kEmperorPresTable[knob[1]]` (`0.0 .. 1.0`, plugin LUT @ `0x00031D1C`) | Controls the 2nd-order post-tone-stack Presence high-shelf/peak biquad. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Scales output level (`30.0f * m`) and interacts with `Treble` in the 3rd-order tone stack. |
| `knob[3]` | `Bass` | `b = C25[knob[3]]` (`0.0 .. 1.0`, shared `global.c` LUT) | Updates the 2nd-order Bass pre-clipping EQ biquad (`s_pre_eq1`). |
| `knob[4]` | `Middle` | `mid = A25[knob[4]]` (`0.0 .. 1.0`, shared `global.c` LUT) | Updates the 2nd-order Middle pre-clipping EQ biquad (`s_pre_eq2`). |
| `knob[5]` | `Treble` | `t = kEmperorTrebleTable[knob[5]]` (`0.0 .. 1.0`, plugin LUT @ `0x0003211C`) | Updates the 3rd-order tone stack (`s_ts`) coupled with `Master`. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × 40.0 · g² ─► 1st-Order HPF ─► Bass Biquad ─► Middle Biquad ─► 8× Polyphase Interp (numInt18K × 8)
                                                                                                │
                                                                                                ▼
data[i] (L) ◄─┬─ × 30.0 · m ◄─ Presence Biquad ◄─ 3rd-Order Tone Stack ◄─ 40-Tap 8× Decim ◄─ Hyperbolic Clipper
data[i+1](R) ◄┘                 (Presence)         (Treble + Master)       (numDec18K)       0.1677u / (|u|+0.08215)
```

### Stage-by-Stage Breakdown

1. **Input Gain & 1st-Order HPF/Shelf (`s_in_hpf`)**
   - Multiplies mono input `data[i]` by `40.0f * s_gain_cur * s_gain_cur` (up to `~5.82×` peak pre-gain at `g = 0.381568`).
   - Filters through a fixed 1st-order Direct Form I IIR: $b = [1.048771,\; -0.8439329]$, $a = [1.0,\; -0.8927039]$.
2. **Pre-Clipping Bass & Middle Biquads (`s_pre_eq1`, `s_pre_eq2`)**
   - **Bass EQ (`s_pre_eq1`)**, lazily updated from $b = \text{C25}[\text{knob}[3]]$:
     $$b_0 = 0.9282434 b + 0.01278746, \quad b_1 = -1.856487 b - 0.01687715, \quad b_2 = 0.9282434 b + 0.004089691$$
     $$a_0 = b + 0.01308201, \quad a_1 = -1.856487 b - 0.01680992, \quad a_2 = 0.8564868 b + 0.003862377$$
   - **Middle EQ (`s_pre_eq2`)**, lazily updated from $m = \text{A25}[\text{knob}[4]]$:
     $$b_0 = m + 0.2855689, \quad b_1 = a_1 = -1.873559 m - 0.5614941, \quad b_2 = 0.8735586 m + 0.2770721$$
     $$a_0 = m + 0.3235013, \quad a_2 = 0.8735586 m + 0.2391396$$
3. **8× Oversampled Polyphase Interpolation, Hyperbolic Soft-Clipper & FIR Decimation**
   - Shifts the 5-sample delay line `s_up_x[0..4]` and computes 8 interpolated sub-samples (`352.8 kHz`) using `numInt18K[8][5]` multiplied by `8.0f`.
   - Applies a symmetric rational soft-clipper to each sub-sample $u_k$:
     $$c_k = \frac{0.1677\,u_k}{|u_k| + 0.08215}$$
   - Shifts `s_dec_buf[40]` by 8 floats (`memmove`), inserts `c[0..7]` in reverse order at `s_dec_buf[7..0]`, and evaluates the 40-tap symmetric linear-phase FIR using `numDec18K[20]`:
     $$y_{\text{dec}} = \sum_{k=0}^{19} \text{numDec18K}[k]\cdot\big(s_{\text{dec\_buf}}[k] + s_{\text{dec\_buf}}[39-k]\big)$$
4. **3rd-Order Treble/Master Tone Stack (`s_ts`)**
   - Lazily recomputed whenever `Treble` changes or `Master` is slewing (`s_master_cur != s_master_target`).
   - Direct Form I 3rd-order IIR in single-precision float (`sub_00030E00`), coupling $t = \text{s\_treble\_cur}$ and $m = \text{s\_master\_cur}$ (with $tm$, $tm^2$, and $m^2$ cross terms).
5. **Presence Biquad (`s_pres`) & Master Output Gain**
   - Lazily updated from $p = 1.0 - \text{kEmperorPresTable}[\text{knob}[1]]$:
     $$b_0 = 1.035669 - 0.9993705 p, \quad b_1 = 1.998741 p - 2.063216, \quad b_2 = 1.027547 - 0.9993705 p$$
     $$a_0 = p - 1.01483, \quad a_1 = 2.020228 - 1.998741 p, \quad a_2 = 0.998741 p - 1.005408$$
   - Output is scaled by `s_master_cur * 30.0f` and written dual-mono to `data[i]` and `data[i + 1]`.
6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and outputs dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues per-sample slewing of `Gain` and `Master` while passing `data[i]` and `data[i + 1]` through untouched; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`352800 Hz` internal `8×` oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 468 bytes / 117 floats)**:
  - `+0x000..+0x02C`: Target and active/slewed states for `Gain`, `Presence`, `Master`, `Bass`, `Middle`, `Treble`.
  - `+0x030..+0x11C`: Coefficients and Direct Form I delay lines for `s_in_hpf` (1st-order), `s_pre_eq1` (2nd-order), `s_pre_eq2` (2nd-order), `s_ts` (3rd-order), and `s_pres` (2nd-order).
  - `+0x120..+0x130`: `s_up_x[5]` polyphase interpolation history.
  - `+0x134..+0x1D0`: `s_dec_buf[40]` 40-tap FIR decimation delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kEmperorInv255 = 1.0f / 255.0f` (`PLUGIN+0x1018`)
  - Per-sample slew step = `0.0001f` (`Gain`, `Master`)
  - Input gain = `40.0f * gain^2`, interpolation gain = `8.0f`, output gain = `30.0f * master`
  - Clipper parameters: ceiling = `0.1677f`, knee = `0.08215f`
- **Plugin-Local & Shared `global.c` Tables**:
  - `kEmperorGainTable[256]` (embedded at `0x0003191C`), `kEmperorPresTable[256]` (embedded at `0x00031D1C`), `kEmperorTrebleTable[256]` (embedded at `0x0003211C`)
  - `A25[256]` (embedded at `0x0003101C`), `C25[256]` (embedded at `0x0003141C`)
  - `numInt18K[8][5]` (embedded at `0x0003181C`), `numDec18K[20]` (embedded at `0x000318BC`)

## Source Code

Decompiled C99 implementation: [Emperor_Clean.c](../../../Components/Effects/Decompiled/AMP/Emperor_Clean.c)
