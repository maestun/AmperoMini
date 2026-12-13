# Jazz Clean

**Jazz Clean** models the clean preamp and tone stack of a classic solid-state stereo chorus combo (Roland JC-120 Jazz Chorus). Unlike tube-driven amp models, it contains no nonlinear waveshaping stage; instead it uses a 64-bit double-precision 3rd-order passive tone stack controlled by `Bass`, `Middle`, and `Treble` with smooth per-sample parameter slewing, followed by a switchable `Bright` network whose high-frequency shelf tracks the `Volume` taper.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[4]` *(primary)* | `JazzClean` | 7496 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030159` | `0x00030251` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Volume` | `v = A25[knob[0]]`, slewed per sample by `±0.0001f` | Sets output level (`60.0 * v` when `Bright` is OFF) and shapes the `Bright` 1st-order high-shelf filter when `Bright` is ON. |
| `knob[1]` | `Bright` | `br = (float)knob[1]` (`0.0f` = OFF, non-zero = ON) | Switches between flat linear Volume scaling and the Bright high-shelf capacitor network (`+4.08 dB` overall level boost at `Volume = 1.0`, stronger treble bypass at lower Volume settings). |
| `knob[2]` | `Bass` | `b = A25[knob[2]]`, slewed per sample by `±0.0001f` | Controls low-frequency response in the 3rd-order double-precision tone stack (including `Bass * Middle` and `Bass * Treble` interaction terms). |
| `knob[3]` | `Middle` | `m = B25[knob[3]]`, slewed per sample by `±0.0001f` | Controls midrange scoop/body in the 3rd-order double-precision tone stack. |
| `knob[4]` | `Treble` | `t = B25[255 - knob[4]]`, slewed per sample by `±0.0001f` | Controls high-frequency treble boost/cut in the 3rd-order tone stack (reverse-indexed `B25` taper). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► (double) ─► 3rd-Order Tone Stack ─┬─[Bright == 0]─► × 6.0 · Volume ───────┬─► × 10.0f ─┬─► data[i] (L)
                           (64-bit IIR: B, M, T) │                                       │            │
                                                 └─[Bright != 0]─► × 9.6 ─► Bright IIR ──┘            └─► data[i+1] (R)
                                                                            (1st-order, Volume)
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Slewing**
   - At the start of each `process` block, target values are looked up from `A25`/`B25` (`knob[4]` is inverted via `255 - knob[4]`).
   - On every sample iteration (even when bypassed), `s_vol_cur`, `s_bass_cur`, `s_mid_cur`, and `s_treble_cur` slew linearly by `0.0001f` per sample toward their targets (`~0.227 s` for a full `0..1` sweep at `44.1 kHz`).
   - When active and any tone-stack parameter is slewing (`cur != target`), `jazz_clean_update_tonestack_coeffs()` recomputes all 8 `double` coefficients (`s_ts_b[0..3]`, `s_ts_a[0..3]`). When Volume is slewing, `jazz_clean_update_bright_coeffs()` updates the Bright filter coefficients.
2. **Double-Precision 3rd-Order Tone Stack (`s_ts`)**
   - Converts `data[i]` to 64-bit `double` (`__aeabi_f2d`) and evaluates a Direct Form I 3rd-order IIR filter with explicit division by `s_ts_a[0]` (`__aeabi_ddiv`):
     $$y[n] = \frac{\sum_{k=0}^{3} b_k x[n-k] - \sum_{k=1}^{3} a_k y[n-k]}{a_0}$$
   - The polynomial coefficients couple $b$ (Bass), $m$ (Middle), $t$ (Treble), $b \cdot m$, and $b \cdot t$ (with $0.9951800236\,bt\,(1 - z^{-1})^3$ and $2.985540071\,bt\,(-z^{-1} + z^{-2})$ shaping the treble/bass interaction).
3. **Bright Switch & Output Gain**
   - **Bright OFF (`s_bright_cur == 0.0f`)**: Multiplies `y_ts` in double precision by `6.0 * (double)s_vol_cur`, casts to `float`, and multiplies by `10.0f` (total gain `60.0 * s_vol_cur`).
   - **Bright ON (`s_bright_cur != 0.0f`)**: Scales `y_ts` by `9.600000381` (cast to `float`) and filters through a 1st-order IIR bright-cap model parameterized by Volume $v = \text{s\_vol\_cur}$:
     $$b_0 = v^2 - 1.051536 v, \quad b_1 = 0.9484642 v - v^2$$
     $$a_0 = v^2 - v - 0.05153577, \quad a_1 = v - v^2 - 0.05153577$$
     At $v = 1.0$, this collapses to unity ($H(z) = 1$); at lower $v$, Nyquist gain stays higher than DC gain, emulating a bright capacitor across the volume pot. The output is scaled by `10.0f` (`96.0x` flat at $v = 1.0$).
4. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and outputs dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues per-sample knob slewing and passes `data[i]` and `data[i + 1]` through untouched; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (no oversampling).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 200 bytes)**:
  - `+0x00..+0x24`: Target and active/slewed `float` states for Volume, Bright, Bass, Middle, and Treble.
  - `+0x28..+0x44`: Bright 1st-order IIR coefficients (`b0, b1, a0, a1`) and state (`x[0..1], y[0..1]`).
  - `+0x48..+0xC7`: Double-precision 3rd-order tone stack coefficients (`b[0..3], a[0..3]`) and delay lines (`x[0..3], y[0..3]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Per-sample slew step = `0.0001f`
  - Bright filter constants = `1.051536f`, `0.9484642f`, `0.05153577f`
  - Output scaling = `6.0` (Bright OFF) / `9.600000381` (Bright ON) × `10.0f`
- **Shared `global.c` Tables**:
  - `A25[256]` (embedded at `0x000314D4`)
  - `B25[256]` (embedded at `0x000318D4`)

## Source Code

Decompiled C99 implementation: [Jazz_Clean.c](../../../Components/Effects/Decompiled/AMP/Jazz_Clean.c)
