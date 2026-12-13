# Glacian Clean

**Glacian Clean** models a boutique American clean amplifier with a switchable `Bright` cap network, multi-stage pre- and post-clipping cabinet/voicing EQ, a `~50 ms` envelope-follower-driven power-tube sag stage inside a `4×`-oversampled exponential soft-clipper, and a `10 kHz` RBJ peaking `Presence` control.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[7]` *(primary)* | `GlacianClean` | 16344 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00031889` | `0x00031D15` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Sets preamp gain (`y_ts * g` when `Bright` is OFF) and shapes the `Bright` 1st-order high-shelf filter when `Bright` is ON. |
| `knob[1]` | `Presence` | `p = pow3[knob[1]]` (`0.0 .. 1.0`) | Controls boost (`0 .. +13 dB`) of the post-clipping `10 kHz` RBJ peaking EQ (`Q = 0.23`). |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Scales signal level into the `4×` sagging power-amp clipper (`y_m3 * m`). |
| `knob[3]` | `Bass` | `b = pow3[knob[3]]` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Controls low-frequency response in the 3rd-order `Bass`/`Treble` passive tone stack (`s_ts`). |
| `knob[4]` | `Treble` | `t = pow3[knob[4]]` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Controls high-frequency response in the 3rd-order `Bass`/`Treble` passive tone stack (`s_ts`). |
| `knob[5]` | `Bright` | `br = (float)knob[5]` (`0.0f` = OFF, non-zero = ON) | Toggles the `Gain`-dependent 1st-order bright-cap shelf network after the tone stack. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► × 1.1 ─► Pre-EQ1 ─► Pre-EQ2 ─► 3rd-Order Tone Stack ─┬─[Bright == 0]─► × Gain ──────┬─► × 5.0
                                                (Bass, Treble)      │                              │
                                                                    └─[Bright != 0]─► Bright IIR ──┘
                                                                                      (1st-order, Gain)
    ┌─────────────────────────────────────────────────────────────────────────────────────────────────┘
    ▼
Mid-EQ1 ─► Mid-EQ2 ─► Mid-EQ3 ─► × Master ─┬─► 4× Linear Upsample
                                           │            │
                                           │            ▼
                                           │   Symmetric Exp Clipper ◄─── (ceiling=0.05, drive=1+env,
                                           │            │                  sag=max(0.1, 1/(1+3·drive)))
                                           │            ▼
                                           │   40-Tap 4× AA FIR (coeffAntiAliasing4x15k)
                                           │            │
                                           └─► |x| ─► 50 ms 2-Pole Env Follower
                                                        │
                                                        ▼
data[i] (L) ◄─┬─ × 200.0 ◄─ Post-EQ3 ◄─ Post-EQ2 ◄─ Post-EQ1 ◄─ Presence RBJ Peaking (10 kHz, Q=0.23)
data[i+1](R) ◄┘
```

### Stage-by-Stage Breakdown

1. **Input Gain & Pre-Tone-Stack Voicing (`s_pre1`, `s_pre2`)**
   - Scales `data[i]` by `1.1f` and cascades two fixed Direct Form I biquads:
     - `s_pre1`: $b = [7.673871,\; -8.255765,\; 0.7065004]$, $a = [1.0,\; -1.130622,\; 0.1543916]$.
     - `s_pre2`: $b = [8.255765,\; 4.35471,\; 9.8\times 10^{-6}]$, $a = [1.0,\; 0.4710495,\; 1.3\times 10^{-5}]$.
2. **3rd-Order Passive Tone Stack (`s_ts`, `sub_000327C0`)**
   - Lazily recomputed while `s_bass_cur` or `s_treble_cur` is slewing, evaluated in Direct Form I with explicit division by `s_ts_a[0]`:
     $$b_0 = 0.1194639 b + 0.001613107 t + bt + 0.0001851421$$
     $$b_1 = -0.3161494 b - 0.00161062 t - 3 bt - 0.0001337138$$
     $$b_2 = 0.2761725 b - 0.001613107 t + 3 bt - 0.0001851421$$
     $$b_3 = -0.07948697 b + 0.00161062 t - bt + 0.0001337138$$
     $$a = [1.353717 b + 0.002176124,\; -3.550403 b - 0.00136704,\; 3.041919 b - 0.00217496,\; -0.8452335 b + 0.001365876]$$
3. **Bright Switch & Pre-Clip Mid-Voicing (`s_bright`, `s_mid1..3`)**
   - **Bright OFF (`s_bright_cur == 0.0f`)**: Multiplies `y_ts` by `s_gain_cur`.
   - **Bright ON (`s_bright_cur != 0.0f`)**: Applies a Gain-dependent 1st-order bright-cap shelf:
     $$b_0 = g^2 - 1.113379 g, \quad b_1 = 0.8866213 g - g^2, \quad a_0 = g^2 - g - 0.1133787, \quad a_1 = g - g^2 - 0.1133787$$
   - Scales by `5.0f`, cascades three fixed mid-voicing biquads (`s_mid1`, `s_mid2`, `s_mid3`), and scales by `s_master_cur`.
4. **Envelope Detector & 4× Oversampled Sagging Soft-Clipper**
   - **Envelope follower (`s_env`)**: Rectifies `|y_master|` and filters through a critically-damped 2nd-order lowpass with pole $p = e^{-\ln(9)/2205} \approx 0.999004$ (`~50 ms` time constant).
   - **Dynamic clipper parameters**:
     $$\text{drive} = 1.0 + y_{\text{env}}, \quad \text{sag\_gain} = \max\!\left(0.1,\; \frac{1.0}{1.0 + 3.0\cdot\text{drive}}\right)$$
   - Linearly interpolates 4 sub-samples ($176.4\text{ kHz}$), applies $f(u) = \text{sag\_gain} \cdot \operatorname{sgn}(u) \cdot 0.05\,(1 - e^{-\text{drive}|u|})$, and decimates with `coeffAntiAliasing4x15k[40]`.
5. **Presence RBJ Peaking EQ, Post-Voicing Biquads & Output Gain**
   - **Presence (`s_pres`, `sub_000328DC`)**: RBJ Peaking EQ at $\omega_0 = 1.424759\text{ rad/sample}$ ($f_0 \approx 10.0\text{ kHz}$), $2Q = 0.46$ ($Q = 0.23$), and gain $A = 10^{(13 p)/40}$ (`0 .. +13 dB` boost).
   - Cascades three fixed post-clipping biquads (`s_post1`, `s_post2`, `s_post3`) and scales by `200.0f`, outputting dual-mono to `data[i]` and `data[i + 1]`.
6. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues per-sample slewing of `Gain`, `Master`, `Bass`, and `Treble` while passing `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 756 bytes / 189 floats)**:
  - `+0x000..+0x034`: Clipper interpolation history (`cur`, `prev`) and target/active/slewed states for all 6 knobs.
  - `+0x038..+0x250`: Coefficients and Direct Form I delay lines for `s_pre1`, `s_pre2`, `s_ts`, `s_bright`, `s_mid1..3`, `s_pres`, `s_post1..3`, and `s_env`.
  - `+0x254..+0x2F0`: `s_aa_buf[40]` 40-tap `4×` FIR decimation delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kGlacianInv255 = 1.0f / 255.0f` (`PLUGIN+0x3C3C`)
  - Per-sample slew step = `0.0001f`
  - Pre-gain = `1.1f`, post-bright gain = `5.0f`, output gain = `200.0f`
  - Envelope pole = `exp(-log(9.0) / 2205.0)`
  - Clipper ceiling = `0.05f`, drive = `1.0f + env`, sag floor = `0.1f`
  - Presence RBJ Peaking EQ: $\omega_0 = 1.424759\text{ rad/sample}$, $2Q = 0.46$, max gain = `13.0 dB`
- **Shared `global.c` Tables**:
  - `pow2[256]` (embedded at `0x0003343C`), `pow3[256]` (embedded at `0x0003383C`)
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x00033C40`)

## Source Code

Decompiled C99 implementation: [Glacian_Clean.c](../../../Components/Effects/Decompiled/AMP/Glacian_Clean.c)
