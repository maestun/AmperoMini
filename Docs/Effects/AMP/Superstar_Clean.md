# Superstar Clean

**Superstar Clean** models a high-headroom American tube clean amplifier (Fender Twin/Superstar style) with an envelope-driven power-tube sag stage. It shapes the input through a high-gain pre-emphasis biquad, a 3rd-order `Bass`/`Middle`/`Treble` passive tone stack, a `Gain`-dependent 1st-order bright/gain stage, and a `Master`/`Presence` negative-feedback biquad before entering a `4×`-oversampled exponential soft-clipper whose drive hardness and sag attenuation dynamically respond to the signal envelope (`~50 ms` 2nd-order follower), followed by three post-clipping cabinet/voicing biquads.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[6]` *(primary)* | `SuperStarClean` | 13504 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030DC9` | `0x000310FD` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow3[knob[0]]` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Controls the 1st-order preamp bright/gain shelf (`s_drive_hpf`) and modulates clipper ceiling (`0.2 - 0.1g`) and base hardness (`5.0 + 5.0g`). |
| `knob[1]` | `Presence` | `p = pow3[knob[1]]` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Controls high-frequency presence lift in the `Presence`/`Master` 2nd-order network (`s_pres`). |
| `knob[2]` | `Master` | `m = pow2_5[knob[2]]` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Sets DC/overall level (`H(1) = m`) and power-amp feedback interaction in `s_pres`. |
| `knob[3]` | `Bass` | `b = kSuperstarBassTable[knob[3]]` (`0.0 .. 1.0`, plugin LUT @ `0x00032EA0`) | Controls low-frequency response in the 3rd-order passive tone stack (`s_ts`). |
| `knob[4]` | `Middle` | `mid = knob[4] / 255.0f` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Controls midrange scoop/body in the 3rd-order passive tone stack (`s_ts`). |
| `knob[5]` | `Treble` | `t = pow3[knob[5]]` (`0.0 .. 1.0`), slewed per sample by `±0.0001f` | Controls treble response in the 3rd-order passive tone stack (`s_ts`, including `bt*(1 - z^-1)^3` cross-coupling). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Input Pre-Biquad ─► 3rd-Order Tone Stack ─► 1st-Order Gain Shelf ─► Presence/Master Biquad
                                    (Bass, Mid, Treble)      (Gain) × 15.0         (Presence, Master)
                                                                                            │
                    ┌───────────────────────────────────────────────────────────────────────┴──────┐
                    ▼                                                                              ▼
           4× Linear Upsample                                                          |x| ─► 50 ms 2-Pole
                    │                                                                          Env Follower
                    ▼                                                                              │
        Symmetric Exp Clipper ◄─── (ceiling=0.2-0.1g, drive=5+5g+15·env, sag=max(0.4, 1/(1+3·drive)))
                    │
                    ▼
        40-Tap 4× AA FIR (coeffAntiAliasing4x15k) ─► Post-EQ 1 ─► Post-EQ 2 ─► Post-EQ 3 ─► × 13.0 ─┬─► data[i] (L)
                                                                                                      └─► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Input Pre-Emphasis Biquad (`s_pre_biquad`)**
   - Normalized Direct Form I biquad: $b = [61.19267,\; -114.8034,\; 53.62115]$, $a = [1.0,\; -1.874851,\; 0.8751769]$ (`~32×` DC gain, `~61×` Nyquist gain).
2. **3rd-Order Passive Tone Stack (`s_ts`, `sub_00031990`)**
   - Direct Form I 3rd-order IIR evaluated with explicit division by `s_ts_a[0]`, parameterized by $b = \text{Bass}$, $m = \text{Middle}$, $t = \text{Treble}$, $bm$, and $bt$ (`bt*(1 - z^-1)^3` in the numerator).
3. **Gain-Dependent 1st-Order Shelf (`s_drive_hpf`)**
   - Lazily updated while `s_gain_cur` is slewing:
     $$b_0 = g^2 - 1.176482 g, \quad b_1 = 0.9875178 g - g^2, \quad a_0 = g^2 - g - 0.1764822, \quad a_1 = g - g^2 - 0.01248224$$
   - Evaluates Direct Form I (`y_raw / a0`) and scales by `15.0f`.
4. **Presence & Master 2nd-Order Network (`s_pres`, `sub_00031B18`)**
   - Lazily updated while `s_master_cur` or `s_pres_cur` is slewing, coupling $p = \text{Presence}$ and $m = \text{Master}$ with `H(1) = m` at DC and high-frequency feedback lift controlled by `p`.
5. **Envelope Detector & 4× Oversampled Sagging Soft-Clipper**
   - **Envelope follower (`s_env`)**: Rectifies `|y_pres|` and filters through a critically-damped 2nd-order lowpass with pole $p = e^{-\ln(9)/2205} \approx 0.999004$ (`b0 = (1-p)^2`, `a1 = -2p`, `a2 = p^2`, `~50 ms` time constant).
   - **Dynamic clipper parameters**:
     $$\text{ceiling} = 0.2 - 0.1 g, \quad \text{drive} = 5.0 + 5.0 g + 15.0\,y_{\text{env}}, \quad \text{sag\_gain} = \max\!\left(0.4,\; \frac{1.0}{1.0 + 3.0\cdot\text{drive}}\right)$$
   - Linearly interpolates 4 sub-samples ($u_k = x[n-1] + k\,\frac{x[n]-x[n-1]}{3}$ for $k=0..3$), applies $f(u) = \operatorname{sag\_gain} \cdot \operatorname{sgn}(u)\,\text{ceiling}\,(1 - e^{-\text{drive}|u|})$, and decimates via the 40-tap `coeffAntiAliasing4x15k` FIR.
6. **Post-Clipping Voicing Biquads & Output Gain**
   - Cascades three fixed Direct Form I biquads (`s_post1`, `s_post2`, `s_post3`) and scales by `13.0f`, writing dual-mono to `data[i]` and `data[i + 1]`.
7. **Stereo Handling & Bypass**
   - Processes mono left input `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues per-sample slewing of `Gain`, `Presence`, `Master`, `Middle`, and `Treble` while passing `data[i]` and `data[i + 1]` through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled waveshaper).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 580 bytes / 145 floats)**:
  - `+0x000..+0x034`: Clipper interpolation history (`cur`, `prev`) and target/active/slewed states for all 6 knobs.
  - `+0x038..+0x1A0`: Coefficients and Direct Form I delay lines for `s_pre_biquad`, `s_drive_hpf`, `s_ts`, `s_pres`, `s_post1`, `s_post2`, `s_post3`, and `s_env`.
  - `+0x1A4..+0x240`: `s_aa_buf[40]` 40-tap `4×` FIR decimation delay line.
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kSuperstarInv255 = 1.0f / 255.0f` (`PLUGIN+0x32A0`)
  - Per-sample slew step = `0.0001f`
  - Drive stage gain = `15.0f`; output gain = `13.0f`
  - Envelope pole = `exp(-log(9.0) / 2205.0)`
  - Clipper ceiling = `0.2f - 0.1f * gain`, drive = `5.0f + 5.0f * gain + 15.0f * env`, sag floor = `0.4f`
- **Plugin-Local & Shared `global.c` Tables**:
  - `kSuperstarBassTable[256]` (embedded at `0x00032EA0`)
  - `pow2_5[256]` (embedded at `0x000326A0`), `pow3[256]` (embedded at `0x00032AA0`)
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x000332A4`)

## Source Code

Decompiled C99 implementation: [Superstar_Clean.c](../../../Components/Effects/Decompiled/AMP/Superstar_Clean.c)
