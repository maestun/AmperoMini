# Acoustic Preamp 1

**Acoustic Preamp 1** is a clean, linear acoustic guitar preamp model (low-mid parametric EQ voicing) designed to shape piezo/magnetic acoustic pickups without distortion. It features a `Balance`-driven two-band body tilt network (wide bass and treble peaking filters) blended with the dry pickup signal via the `Tone` control, followed by a fully parametric low-mid peaking EQ (`100 Hz – 1560 Hz`, `Q = 3.6 – 0.6`, `±15 dB`), a fixed `550 Hz` `+1.75 dB` high-shelf presence filter, and a `Volume` output stage.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[52]` *(primary)* | `AcousticPreamp1` | 15028 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x000315E9` | `0x0003182D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Volume` | `v = knob[0] * d255`, slewed per sample by `±0.0001f` | Linear output level (`y4 * 2.0f * v`, up to `+6.02 dB`). |
| `knob[1]` | `Tone` | `tone = pow2[knob[1]]`, slewed per sample by `±0.0001f` | Wet/dry blend between the `Balance` contour path (`Filter 1 -> Filter 2`) and the dry input: `y2 * tone + x_in * (1 - tone)`. |
| `knob[2]` | `Balance` | `bal = knob[2] * d255`, slewed per sample by `±0.0001f` when active | Controls the low/high body tilt: sweeps Filter 1 (`17 Hz`) from `+20 dB` down to `-5 dB` (`-5 + 25*(1 - bal^4)`) and Filter 2 (`12 kHz -> 10 kHz`) from `0 dB` up to `+12 dB` (`min(22*bal, 12)`). |
| `knob[3]` | `EQ Freq` | `f = s_eq_freq_taper[knob[3]]` (`~(i/255)^4` @ `0x00032FC0`), slewed `±0.0001f` | Sets Filter 3 parametric center frequency: `fc = 100.0f + f * 1460.0f` (`100 Hz .. 1560 Hz`). |
| `knob[4]` | `EQ Q` | `q = s_eq_q_taper[knob[4]]` (`~(i/255)^0.2` @ `0x000333D4`), slewed `±0.0001f` | Sets Filter 3 parametric bandwidth (inverted): `Q = 0.6f + (1.0f - q) * 3.0f` (`3.6` narrow at `0` to `0.6` wide at `255`). |
| `knob[5]` | `EQ Gain` | `g = knob[5] * d255`, slewed per sample by `±0.0001f` | Sets Filter 3 parametric gain: `gain_db = -15.0f + g * 30.0f` (`-15 dB .. +15 dB`). |

## DSP Signal Flow & Algorithm

```text
           ┌─► Filter 1 (17 Hz Tilt) ─► Filter 2 (12..10 kHz Tilt) ─► × Tone ──────┐
data[i] ───┼─────────────────────────────────────────────────────────► × (1-Tone) ─┴─► (+) ─► Filter 3 (Parametric EQ)
(L mono)                                                                                      100..1560 Hz, Q 3.6..0.6
                                                                                                       │
                                                                                                       ▼
                                                          data[i] (L) ◄─┬─ × 2.0f · Volume ◄─ Filter 4 (550 Hz High Shelf)
                                                          data[i+1] (R) ┘                     +1.75 dB fixed presence
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Slewing**
   - `Volume`, `Tone`, `EQ Gain`, `EQ Q`, and `EQ Freq` slew linearly by `±0.0001f` per sample on every iteration (even while bypassed).
   - `Balance` slews by `±0.0001f` per sample only when `*moduleSwitch != 0`, recomputing Filter 1 and Filter 2 whenever `s_bal_cur != s_bal_target`.
   - Whenever any of `EQ Gain`, `EQ Q`, or `EQ Freq` is slewing (`cur != target`), Filter 3 is recomputed.
2. **Parallel Body-Tilt Contour & `Tone` Blend (`s_flt1`, `s_flt2`)**
   - **Filter 1 (`sub_00031ED8`)**: Fixed-frequency RBJ peaking EQ at $f_0 = 17.0\text{ Hz}$ ($\omega_0 = 0.00242209\text{ rad/sample}$), ultra-wide $\alpha = \sin(\omega_0)/0.626$ ($Q = 0.313$), gain $G_1 = -5 + 25(1 - \text{bal}^4)\text{ dB}$ (`+20 dB` at `Balance = 0`, `-5 dB` at `Balance = 1`).
   - **Filter 2 (`sub_00032084`)**: Variable-frequency RBJ peaking EQ at $f_2 = 12000 - 2000\cdot\text{bal}\text{ Hz}$, ultra-wide $\alpha = \sin(\omega_0)/0.68$ ($Q = 0.34$), gain $G_2 = \min(22\cdot\text{bal}, 12)\text{ dB}$ (`0 dB` at `Balance = 0`, reaching `+12 dB` at `Balance >= 0.545`).
   - **`Tone` Wet/Dry Mix**: Crossfades the dry input with the contoured path: `y_mix = y2 * s_tone_cur + x_in * (1.0f - s_tone_cur)`.
3. **Low-Mid Parametric Peaking EQ (`s_flt3`, `sub_00031F90`)**
   - Standard RBJ peaking EQ biquad (Direct Form I, unnormalized `a0`):
     - $f_c = 100 + 1460 \cdot \text{eq\_freq}\text{ Hz}$ (`100 Hz – 1560 Hz`)
     - $Q = 0.6 + 3.0 \cdot (1 - \text{eq\_q})$ (`3.6 – 0.6`)
     - $G = -15 + 30 \cdot \text{eq\_gain}\text{ dB}$, $A = 10^{G/40}$, $\alpha = \sin(\omega_0)/(2Q)$
     - $b = [1 + \alpha A,\; -2\cos\omega_0,\; 1 - \alpha A]$, $a = [1 + \alpha/A,\; -2\cos\omega_0,\; 1 - \alpha/A]$.
   - This parametric band range (`100–1560 Hz`, `Q` up to `3.6`) is the sole functional DSP difference from **Acoustic Preamp 2** (which covers `844–13016 Hz`, `Q` up to `2.6`).
4. **Fixed 550 Hz High-Shelf Presence Filter (`s_flt4`)**
   - Computed once in `init` from `s_shelf_param = 0.5f` (`gain = 0.5 * 3.5 = +1.75 dB`), $\omega_0 = 0.07836173\text{ rad/sample}$ ($550\text{ Hz}$), $\beta = 2\sqrt{A}\sin(\omega_0)$:
     - $b_0 = A((A+1) + (A-1)\cos\omega_0 + \beta)$, $b_1 = -2A((A-1) + (A+1)\cos\omega_0)$, $b_2 = A((A+1) + (A-1)\cos\omega_0 - \beta)$
     - $a_0 = (A+1) - (A-1)\cos\omega_0 + \beta$, $a_1 = 2((A-1) - (A+1)\cos\omega_0)$, $a_2 = (A+1) - (A-1)\cos\omega_0 - \beta$ (computed in double precision via `cos(0.0783617273)`).
5. **Output Gain, Stereo Handling & Bypass**
   - Scales `y4` by `2.0f * s_vol_cur` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues slewing `Volume`, `Tone`, `EQ Gain`, `EQ Q`, and `EQ Freq` (while freezing `Balance`) and leaves `data[i]`/`data[i + 1]` unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` (no oversampling).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 252 bytes)**:
  - `+0x00..+0x2C`: Target/current floats for Volume, Balance, Tone, EQ Gain, EQ Q, and EQ Freq.
  - `+0x30..+0x38`: Static init parameters (`s_mode_flag = 0.0f`, `s_init_one = 1.0f`, `s_shelf_param = 0.5f`).
  - `+0x3C..+0xFB`: Four 48-byte Direct Form I unnormalized biquad structs (`b[3], a[3], x[3], y[3]`) for `s_flt1..s_flt4`.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - Slew step = `0.0001f`/sample
  - Filter 1: $\omega_0 = 0.00242209\text{ f}$ (`17 Hz`), `2*Q = 0.626f`, gain `-5..+20 dB`
  - Filter 2: $f_c = 12000..10000\text{ Hz}$, `2*Q = 0.68f`, gain `0..+12 dB` (clamped)
  - Filter 3: $f_c = 100..1560\text{ Hz}$, $Q = 3.6..0.6$, gain `-15..+15 dB`
  - Filter 4: $\omega_0 = 0.07836173\text{ f}$ (`550 Hz`), gain `+1.75 dB`
  - Output scale = `2.0f * Volume`
- **Shared `global.c` & Embedded RODATA Tables**:
  - `pow2[256]` (embedded at `0x00032BC0`)
  - `d255` (`0.0039215686f`, embedded at `0x000333C0`)
  - Custom 256-entry `s_eq_freq_taper[256]` (embedded at `0x00032FC0`, `~(i/255)^4`)
  - Custom 256-entry `s_eq_q_taper[256]` (embedded at `0x000333D4`, `~(i/255)^0.2` with end deadbands)

## Source Code

Decompiled C99 implementation: [Acoustic_Preamp_1.c](../../../Components/Effects/Decompiled/AMP/Acoustic_Preamp_1.c)
