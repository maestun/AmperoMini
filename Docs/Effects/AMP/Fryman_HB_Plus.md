# Fryman HB+

**Fryman HB+** models the tighter-voiced **HBE+** variant of the Friedman BE-100 high-gain channel. Its signal chain is structurally identical to **Fryman HB**—four pre-clip biquads, a `2.5 kHz` 2nd-order Butterworth LPF, `Gain` scaling, a `4×` (`176.4 kHz`) oversampled asymmetric exponential soft clipper (`+0.8` / `-0.8`, slopes `3.0` / `2.8`) with `40`-tap anti-aliasing decimation, 3rd-order `Bass`/`Middle`/`Treble`/`Master` tone stack, `5.0×` make-up gain, variable-cutoff `Presence` peaking EQ, and six post-presence voicing biquads—differing solely in the `Pre4` pre-clip voicing biquad, which applies a steeper low-frequency roll-off (`-27 dB` at `50 Hz`, `-21 dB` at `100 Hz`, `-6 dB` above `2 kHz`) for tighter palm-muted high-gain response.

Decompiled source: [Fryman_HB_Plus.c](../../../Components/Effects/Decompiled/AMP/Fryman_HB_Plus.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[35]` *(primary)* | `FrymanHBPlus` | 12908 B | `0x00030000` | `0x2001B400` | `0x81FC0000` *(unused)* | `0x00030DB1` | `0x000312B1` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `pow2[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Pre-clipping drive gain applied after the `2.5 kHz` LPF |
| `knob[1]` | **Presence** | `pow1_5[knob[1]]` (`0.0 .. 1.0`), stepped on change | Controls both boost (`6.25·P / 2` dB) and cutoff (`4543 - 1300·P` Hz) of the Presence peaking EQ |
| `knob[2]` | **Master** | `knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Scales the numerator coefficients `b[0..3]` of the 3rd-order tone stack |
| `knob[3]` | **Bass** | `pow3[knob[3]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Low-frequency control in the 3rd-order tone stack |
| `knob[4]` | **Middle** | `knob[4] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Mid-frequency control in the 3rd-order tone stack |
| `knob[5]` | **Treble** | `knob[5] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | High-frequency control in the 3rd-order tone stack |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Pre1..Pre3 (norm)] ─► [Pre4 (unnorm, HB+)] ─► [2.5 kHz LPF] ─► [× Gain]
                                                                                   │
                                                                                   ▼
                                                                    [4× Linear Upsample (176.4 kHz)]
                                                                                   │
                                                                                   ▼
                                                                    [Asym Exp Clipper (+0.8 / -0.8)]
                                                                                   │
                                                                                   ▼
data[i] (L), data[i+1] (R) ◄─ [Post1..Post6] ◄─ [Presence EQ] ◄─ [× 5.0] ◄─ [Tone Stack (B/M/T/Master)] ◄─ [40-Tap FIR Decim]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing & Updates**
   - `Gain`, `Master`, `Bass`, `Middle`, and `Treble` all slew linearly by `±0.0001f` per sample (even when bypassed).
   - When `*moduleSwitch != 0`:
     - If any of `Treble`, `Bass`, `Middle`, or `Master` differs from its target, `update_tone_stack()` updates the 3rd-order tone stack.
     - If `Presence` differs from its target, `s_pres_cur` snaps to `s_pres_target` and `update_presence_filter()` updates the Presence peaking EQ.

2. **Preamp Voicing & Gain (Stages 1–5)**
   - **Pre1** (normalized DF-I): $b = [8.151379,\; -16.12848,\; 7.978319]$, $a = [1,\; -1.918033,\; 0.9204468]$.
   - **Pre2** (normalized DF-I): $b = [11.98623,\; -16.12848,\; 5.151795]$, $a = [1,\; -1.482054,\; 0.5490513]$.
   - **Pre3** (normalized DF-I): $b = [16.12848,\; 14.57254,\; 3.341721]$, $a = [1,\; 0.6005561,\; 0.0013756]$.
   - **Pre4** (unnormalized DF-I, tighter HB+ low-cut voicing, `-27 dB` at `50 Hz`, `-21 dB` at `100 Hz`, `-6 dB` above `2 kHz`):
     $b = [0.4817448,\; -0.9356323,\; 0.4538875]$, $a = [1.0,\; -1.869153,\; 0.8733758]$.
   - **Pre5 LPF** (2nd-order Butterworth LPF at $\omega_0 = 0.3561896\text{ rad} \approx 2500\text{ Hz}$, $1/Q = 1.414$).
   - Multiplies by `s_gain_cur`.

3. **4× Oversampled Asymmetric Waveshaper & Decimator (Stage 6)**
   - Linearly interpolates 4 sub-samples from `s_ws_x_prev` to `x_cur` at `176.4 kHz`.
   - Asymmetric exponential clipper with rails `±0.8`, positive slope `3.0`, and negative slope `2.8`:
     $$y = \begin{cases} 0.8, & u \ge 0.8 \\ -0.8, & u \le -0.8 \\ 0.8\left(1 - \left(1 - \frac{3.0|u|}{1024}\right)^{1024}\right), & 0 < u < 0.8 \\ -0.8\left(1 - \left(1 - \frac{2.8|u|}{1024}\right)^{1024}\right), & -0.8 < u \le 0 \end{cases}$$
   - Decimates back to `44.1 kHz` with the 40-tap FIR `coeffAntiAliasing4x15k[40]`.

4. **Tone Stack, Make-up Gain, Presence & 6-Stage Post Voicing (Stages 7–10)**
   - **Tone Stack**: 3rd-order Direct Form I IIR (stored in 5-tap arrays with 5th tap `b[4] = a[4] = 0.0f`), where `s_master_cur` scales `b[0..3]` and `(Bass, Middle, Treble)` parameterize the polynomials.
   - **Make-up Gain**: Multiplies tone-stack output by `5.0f` to restore output level after the `±0.8` clipper.
   - **Presence Peaking EQ**: Variable-cutoff peaking EQ with $f_c = 4543.0 - 1300.0 \cdot P\text{ Hz}$ ($4543 \to 3243\text{ Hz}$), $A = 10^{6.25 P / 40}$, $\alpha = \sin(\omega_0) / 0.728$.
   - **Post1–Post6**: Six cascaded normalized DF-I biquads shaping the final power-amp/cabinet impedance curve (identical to `Fryman HB`).

5. **Stereo Handling & Bypass**
   - Processes mono left channel (`data[i]`) and writes dual-mono output to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Leaves `data[i]` and `data[i + 1]` untouched (true dry pass-through; `bypassType` ignored). Parameter smoothing still runs per sample.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`176400.0f` Hz internal 4× waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 836 bytes `0x000..0x343`)**:
  - `+0x000..+0x034`: Oversampler input state and 6 knob target/current pairs.
  - `+0x038..+0x2A0`: Coefficients and histories for `pre1..pre4`, `lpf`, `tone`, `pres`, and `post1..post6`.
  - `+0x2A4..+0x340`: 40-float FIR anti-aliasing history buffer.
- **SDRAM Buffers**: None used (`0x81FC0000` unused).
- **Shared `global.c` Tables**:
  - `pow1_5[256]`, `pow2[256]`, `pow3[256]`, `coeffAntiAliasing4x15k[40]`.
