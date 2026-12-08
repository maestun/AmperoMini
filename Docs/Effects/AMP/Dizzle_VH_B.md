# Dizzle VH B

**Dizzle VH B** is a Diezel VH4 (Blue-panel / Channel 3-4) high-gain guitar amplifier model. Unlike single-stage models, it uses a dual-clipper topology: an input voicing biquad, a `Gain`-dependent 1st-order bright/HPF stage, and a `1 kHz` 2nd-order Butterworth LPF feed a first `4×` oversampled (`176.4 kHz`) asymmetric tube clipper (`+0.6 / -0.8`), followed by a 3rd-order `Bass`/`Middle`/`Treble` tone stack, a `Master`-driven second `4×` oversampled asymmetric power-amp clipper (`+1.0 / -0.8`), a 2nd-order `Presence` shelving network, six post-presence voicing biquads, and a `5.0×` output makeup gain.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[30]` *(primary)* | `DizzleVHB` | 11984 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00030F2D` | `0x00031371` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Gain` | `g = pow2[knob[0]]` (`0.0..1.0`, shared `global.c` LUT), lazy update (not slewed) | Controls the 1st-order bright/HPF gain stage (`s_drive`) before the `1 kHz` LPF and Stage 1 clipper. |
| `knob[1]` | `Presence` | `p = pow2[knob[1]]` (`0.0..1.0`, clamped to `0.01f` if `0.0f`), lazy update | Recomputes the 2nd-order bilinear Presence shelving network (`s_pres`) when changed. |
| `knob[2]` | `Master` | `m = knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Scales signal level into the Stage 2 `4×` oversampled power-amp clipper (`s_clip2`). |
| `knob[3]` | `Bass` | `b = pow2_5[knob[3]]` (`0.0..1.0`, shared `global.c` LUT), lazy update (not slewed) | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[4]` | `Middle` | `m = knob[4] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |
| `knob[5]` | `Treble` | `t = knob[5] / 255.0f` (`0.0..1.0`), slewed per sample by `±0.0001f` | Updates the 3rd-order `Bass`/`Middle`/`Treble` tone stack (`s_tone`). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► Pre-EQ 1 ─► Gain 1st-Order HPF ─► 1 kHz Butterworth LPF ─► × 0.4
                                                                           │
                                                                           ▼
                                               4× Linear Upsample ─► Clipper 1 (+0.6/-0.8) ─► 40-Tap FIR
                                                                                                  │
                                                                                                  ▼
                                               3rd-Order Tone Stack (Bass/Mid/Treble) ◄───────────┘
                                                           │
                                                           ▼
                                               × Master ─► 4× Linear Upsample ─► Clipper 2 (+1.0/-0.8) ─► 40-Tap FIR
                                                                                                              │
                                                                                                              ▼
                                                           data[i] (L) ◄─┬─ × 5.0 ◄─ Post-EQ 1..6 ◄─ Presence ◄┘
                                                           data[i+1] (R) ┘
```

### Stage-by-Stage Breakdown

1. **Input Conditioning & Gain Stage (`s_pre1`, `s_drive`, `s_pre2`)**
   - **Pre-EQ 1 (`s_pre1`)**: $b = [1574.018,\; -3129.692,\; 1555.675]$, $a = [1,\; -1.987109,\; 0.9871238]$.
   - **Drive Filter (`s_drive`)**: Recomputed when `knob[0]` changes ($g = \text{pow2}[\text{knob}[0]]$):
     $$b_0 = 0.9222159\,g, \quad b_1 = -0.9222159\,g$$
     $$a_0 = g + 0.8655279, \quad a_1 = -0.9936631\,g - 0.7806889$$
     Evaluated as $y[n] = (b_0 x[n] + b_1 x[n-1] - a_1 y[n-1]) / a_0$, forming a DC-blocking / bright high-pass stage whose gain scales with `g`.
   - **Pre-EQ 2 (`s_pre2`)**: 2nd-order RBJ Butterworth LPF with $\omega_0 = 0.1424759\text{ rad/sample}$ ($f_c \approx 1000\text{ Hz}$ at `44.1 kHz`), $2Q = 1.414$, $\alpha = \sin(\omega_0) / 1.414$.

2. **Stage 1: `4×` Oversampled Preamp Clipper & FIR Decimation**
   - Scales input by `0.4f` and linearly interpolates 4 sub-samples ($176.4\text{ kHz}$).
   - Applies hard-limited asymmetric saturation ($e^{-k|u|} \approx (1 - k|u|/1024)^{1024}$ via 10 squarings):
     $$f_1(u) = \begin{cases} 0.6, & u \ge 0.6 \\ -0.8, & u \le -0.8 \\ 0.6 \big(1 - (1 - 4|u|/1024)^{1024}\big), & 0 < u < 0.6 \\ -0.8 \big(1 - (1 - 5|u|/1024)^{1024}\big), & -0.8 < u \le 0 \end{cases}$$
   - Decimates with the 40-tap FIR `coeffAntiAliasing4x15k` (`s_aa1_y`).

3. **3rd-Order Interactive Tone Stack (`s_tone`)**
   - Recomputed whenever `s_bass_cur != s_bass_target` or while `s_mid_cur` / `s_treble_cur` are slewing (`±0.0001f` per sample). Evaluates polynomial terms in $(b, m, m^2, t, t^2)$ for `b0..b3` and `a0..a3` (`sub_00031DA4`) in Direct Form I normalized by `a0`.

4. **Stage 2: Master Volume & `4×` Oversampled Power-Amp Clipper**
   - Scales the tone-stack output by `s_master_cur`, linearly interpolates 4 sub-samples, and applies:
     $$f_2(u) = \begin{cases} 1.0, & u \ge 1.0 \\ -0.8, & u \le -0.8 \\ 1.0 \big(1 - (1 - 3|u|/1024)^{1024}\big), & 0 < u < 1.0 \\ -0.8 \big(1 - (1 - 5|u|/1024)^{1024}\big), & -0.8 < u \le 0 \end{cases}$$
   - Decimates with `coeffAntiAliasing4x15k` (`s_aa2_y`).

5. **Presence, Six Post-EQ Biquads & Output Gain**
   - **Presence (`s_pres`)**: Recomputed when `knob[1]` changes (`p = pow2[knob[1]]`, clamped to `0.01f` if zero). Computes $A_{\text{hi}} = 10^{4p/20}$, $A_{\text{lo}} = 10^{-2p/20}$, and forms a 2nd-order bilinear shelving network using $\sin(0.01424759)$ ($200\text{ Hz}$).
   - **Post-EQ 1..6**: Six fixed cascaded Direct Form I biquads (`s_post1..s_post6`), followed by `5.0f` output makeup gain.

6. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and writes dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Per-sample parameter slewing (`Master`, `Middle`, `Treble`) continues to advance, while audio samples pass through unmodified; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100 Hz` base rate (`176400 Hz` internal `4×` oversampled clippers).
- **DTCM State (`AMP_RAM` @ `0x2001B400`, 880 bytes / 220 floats)**:
  - `+0x000..+0x00C`: two clipper interpolation histories (`s_clip1_cur/prev`, `s_clip2_cur/prev`).
  - `+0x010..+0x03C`: 6 knob target/current states.
  - `+0x040..+0x22C`: coefficients and delay lines for `s_drive` (1st-order), `s_tone` (3rd-order), and 9 biquads (`s_pre1`, `s_pre2`, `s_pres`, `s_post1..s_post6`).
  - `+0x230..+0x36C`: two 40-tap FIR decimation delay lines (`s_aa1_y[40]`, `s_aa2_y[40]`).
- **SDRAM Buffers**: None used.
- **Key Numeric Constants**:
  - `kDizzleVhbInv255 = 1.0f / 255.0f` (`PLUGIN+0x2C00`)
  - Per-sample slew step = `0.0001f` (`Master`, `Middle`, `Treble`)
  - Pre-LPF $\omega_0 = 0.1424759\text{ rad/sample}$, $2Q = 1.414$; Presence $\omega_0/2 = 0.01424759\text{ rad}$
  - Stage 1 drive = `0.4f`, thresholds `+0.6f / -0.8f`, knees `-4.0f / -5.0f`
  - Stage 2 thresholds `+1.0f / -0.8f`, knees `-3.0f / -5.0f`; output gain = `5.0f`
- **Shared `global.c` Tables**:
  - `pow2[256]` (`0x00032400`)
  - `pow2_5[256]` (`0x00032800`)
  - `coeffAntiAliasing4x15k[40]` (`0x00032C04`)

Source: [Dizzle_VH_B.c](../../../Components/Effects/Decompiled/AMP/Dizzle_VH_B.c)
