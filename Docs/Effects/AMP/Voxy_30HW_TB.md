# Voxy 30HW TB

**Voxy 30HW TB** models a Vox AC30 Hand-Wired Top Boost guitar amplifier (`Voxy30HWTB`). It processes mono input through a `×1.1` input stage, two fixed preamp voicing biquads, a `Volume`-dependent quadratic preamp biquad (emulating bright-cap/gain interaction), and a `Char`-switchable 3rd-order `Bass`/`Treble` Top Boost tone stack. The signal is then driven by `6.0 × Master` through a `Tone Cut` `2 kHz` bilinear shelf filter into a `4×` oversampled (`176.4 kHz`) symmetric exponential power-stage soft clipper (`±0.1 · (1 - exp(-k|u|))`), whose saturation hardness `k = 6.0 + 5.0 · env` is dynamically modulated by a `~10 ms` rectified 2nd-order envelope follower (emulating power-supply / rectifier sag). After `15 kHz` 40-tap FIR decimation (`coeffAntiAliasing4x15k`), a second `Tone Cut` `10 kHz` peaking filter and five cascaded fixed post-voicing biquads shape the output before a `×70.0` makeup gain stage.

Decompiled source: [Voxy_30HW_TB.c](../../../Components/Effects/Decompiled/AMP/Voxy_30HW_TB.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[11]` *(primary)* | `Voxy30HWTB` | 17520 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` *(unused)* | `0x00031A09` | `0x00031EA5` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Volume** | `pow2[knob[0]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Updates the quadratic-coefficient 2nd-order preamp biquad (`s_vol_b`, `s_vol_a`). |
| `knob[1]` | **Tone Cut** | `pow3[knob[1]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Controls both a `2 kHz` pre-clip bilinear high-shelf/tilt filter (`+10 dB` at `0.0` to `-30 dB` at `1.0`) and a `10 kHz` post-clip peaking cut (`0 dB` to `-12 dB`). |
| `knob[2]` | **Master** | `(float)knob[2] * d255` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | Scales drive into the power-amp clipper (`y4 * 6.0f * s_master_cur`). |
| `knob[3]` | **Bass** | `pow3[knob[3]] * 0.9f` (`0.0 .. 0.9`), slewed `±0.0001f` / sample | Low-frequency control in the 3rd-order Top Boost tone stack (active when `Char == 0`). |
| `knob[4]` | **Treble** | `pow3[knob[4]]` (`0.0 .. 1.0`), slewed `±0.0001f` / sample | High-frequency control in the 3rd-order Top Boost tone stack (active when `Char == 0`). |
| `knob[5]` | **Char** | `(float)knob[5]` (unsmoothed) | Tone-stack bypass character switch (`0.0f` = Top Boost 3rd-order `Bass`/`Treble` tone stack active; non-zero = tone stack bypassed). |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [× 1.1] ─► [Pre-EQ BQ1] ─► [Pre-EQ BQ2] ─► [Volume BQ]
                                                                │
              ┌─────────────────[Char == 0]─────────────────────┤
              ▼                                                 │ [Char != 0]
      [3rd-Order Top Boost                                      │ (Bypass)
       Tone Stack (B, T)] ──────────────────────────────────────┤
                                                                ▼
                                                    [× 6.0 · Master]
                                                                │
                                                                ▼
                                                  [Tone Cut Shelf (2 kHz)]
                                                                │
                                            ┌───────────────────┴───────────────────┐
                                            ▼                                       ▼
                                    [|x| ─► Env LPF]                       [4× Linear Upsample]
                                    (tau ~ 10 ms)                                   │
                                            │                                       ▼
                                            └──► k = 6.0 + 5.0·env ──► [Sag-Mod Exp Soft Clipper]
                                                                        ±0.1·(1 - exp(-k|u|)) · scale
                                                                                    │
                                                                                    ▼
                                                                      [40-Tap 15kHz AA FIR Decim]
                                                                       (coeffAntiAliasing4x15k)
                                                                                    │
                                                                                    ▼
data[i] (L), data[i+1] (R) ◄── [× 70.0] ◄── [Post-EQ BQ1..BQ5] ◄── [Tone Cut Peak (10 kHz)]
```

### Stage-by-Stage Breakdown

1. **Per-Sample Parameter Smoothing**
   - At the start of `Voxy_30HW_TB_process`, target values are computed from `knob[0..5]` and stored in DTCM.
   - On every sample iteration (even when `*moduleSwitch == 0`), `s_vol_cur`, `s_tonecut_cur`, `s_master_cur`, `s_bass_cur`, and `s_treble_cur` ramp linearly toward their targets by `0.0001f` per sample (`10000` samples = `~226.8 ms` for a full `0.0 -> 1.0` sweep at `44.1 kHz`). `s_char_cur` updates immediately without slewing.
   - When active (`*moduleSwitch != 0`), `update_vol_biquad()`, `update_tonestack_iir()`, and `update_tonecut_shelf()` / `update_tonecut_peak()` are invoked lazily whenever their respective smoothed parameters are still moving (`cur != target`).

2. **Input Gain & Fixed Pre-EQ Biquads (Stages 1–2)**
   - Reads mono left input `data[i]` and scales by `1.1f`.
   - Evaluates two normalized (`a0 = 1.0f`) Direct Form I biquads:
     - **Pre-EQ BQ1**: $b = [6.593889,\; -9.447031,\; 2.856721]$, $\quad a = [1.0,\; -1.426531,\; 0.4273275]$
     - **Pre-EQ BQ2**: $b = [9.447031,\; 8.167877,\; 0.8710531]$, $\quad a = [1.0,\; 0.7421281,\; 0.0126189]$

3. **Volume-Dependent Preamp Biquad (Stage 3)**
   - Unnormalized 2nd-order Direct Form I biquad parameterized quadratically by `vol = s_vol_cur`:
     - $b_0 = v^2 - 1.377929\,v$, $\quad b_1 = -2v^2 + 2v$, $\quad b_2 = v^2 - 0.6220711\,v$
     - $a_0 = v^2 - 0.9517538\,v - 0.4444089$, $\quad a_1 = -2v^2 + 2v - 0.03646731$, $\quad a_2 = v^2 - 1.048246\,v + 0.4079415$

4. **Char-Gated 3rd-Order Top Boost Tone Stack (Stage 4)**
   - Evaluated only when `s_char_cur == 0.0f` (`knob[5] == 0`); bypassed directly (`y4 = y3`) when `s_char_cur != 0.0f`.
   - Unnormalized 3rd-order Direct Form I IIR parameterized by $B = \text{s\_bass\_cur}$ and $T = \text{s\_treble\_cur}$ (with $B^2 = B \cdot B$):
     - $b_0 = 0.9911131 B^2 T - 0.00103443 T - B T - 0.140283 B + 0.1403464 B^2 - 0.0001370405$
     - $b_1 = 0.3558829 B + 0.001029112 T + 3.002054 B T - 2.973339 B^2 T - 0.3559217 B^2 + 8.770166 \times 10^{-5}$
     - $b_2 = 0.00103443 T - 0.2958068 B - 3.004097 B T + 2.973339 B^2 T + 0.2957434 B^2 + 0.0001370405$
     - $b_3 = 0.08020683 B - 0.001029112 T + 1.002043 B T - 0.9911131 B^2 T - 0.08016807 B^2 - 8.770166 \times 10^{-5}$
     - $a_0 = 1.370547 B^2 - 1.381514 B - 0.001421007$
     - $a_1 = -3.568348 B^2 + 3.599663 B + 0.0008659945$
     - $a_2 = 3.029995 B^2 - 3.05867 B + 0.001418441$
     - $a_3 = -0.8321937 B^2 + 0.8405258 B - 0.0008685599$

5. **Master Drive & Tone Cut 2 kHz Bilinear Shelf (Stage 5)**
   - Scales `y4` by `6.0f * s_master_cur`.
   - Filters through `s_tonecut1` (2nd-order bilinear cascade at $\omega_0 = 0.2849517\text{ rad/sample} \approx 2\text{ kHz}$), where $g_2 = 10^{(10 - 40 \cdot \text{tonecut})/20}$ sweeps high-frequency shelf gain from `+10 dB` (`tonecut = 0`) to `-30 dB` (`tonecut = 1`) while maintaining `0 dB` at DC.

6. **Envelope-Modulated 4× Oversampled Clipper & Anti-Aliasing FIR (Stage 6)**
   - **Rectified Envelope Follower (`s_env_lpf`)**: Takes `fabsf(y_tc1)` and filters it with a 2nd-order critically damped low-pass filter initialized with $c = \exp(-\ln(9) / 441) \approx 0.9950300\text{f}$ ($\tau \approx 10\text{ ms}$):
     $$H_{\text{env}}(z) = \frac{(1 - c)^2}{1 - 2c\,z^{-1} + c^2 z^{-2}}$$
   - **Dynamic Sag Hardness & Scale**: Computes $k = 6.0 + 5.0 \cdot y_{\text{env}}$ and `post_scale = max(0.1f, 1.0f / (1.0f + 3.0f * k))`.
   - **4× Linear-Interpolated Clipper**: Generates 4 sub-samples between `s_os_x_prev` and `s_os_x_cur` with step `dx = (s_os_x_cur - s_os_x_prev) / 3.0f`, applies the symmetric exponential soft clipper scaled by `post_scale`:
     $$f(u, k) = \text{post\_scale} \cdot \begin{cases} 0.1\,(1 - e^{-k u}), & u > 0 \\ -0.1\,(1 - e^{k u}), & u \le 0 \end{cases}$$
   - **Decimation**: Shifts the 40-tap FIR buffer `s_aa_buf[40]` by 4 floats (`memmove`), inserts the 4 clipped sub-samples at `s_aa_buf[3..0]`, and decimates via dot product with `coeffAntiAliasing4x15k[40]`.

7. **Tone Cut 10 kHz Peaking Cut & 5 Post-Voicing Biquads (Stages 7–9)**
   - **Tone Cut Peaking Filter (`s_tonecut2`)**: RBJ peaking EQ at $\omega_0 = 1.424759\text{ rad/sample} \approx 10\text{ kHz}$, $\alpha = \sin(\omega_0) / 1.414$, $A = 10^{-12 \cdot \text{tonecut} / 40}$ (`0 dB` at `tonecut = 0`, `-12 dB` cut at `tonecut = 1`).
   - **5 Fixed Post-Voicing Biquads (`a0 = 1.0f`)**:
     - **Post-EQ BQ1**: $b = [0.7166045,\; -1.427479,\; 0.7109452]$, $\quad a = [1.0,\; -1.995416,\; 0.9955151]$
     - **Post-EQ BQ2**: $b = [0.8948262,\; -1.427479,\; 0.8120898]$, $\quad a = [1.0,\; -1.598948,\; 0.9117234]$
     - **Post-EQ BQ3**: $b = [1.427479,\; -0.1420228,\; 0.0195656]$, $\quad a = [1.0,\; -0.4935801,\; 0.232331]$
     - **Post-EQ BQ4**: $b = [1.427479,\; 0.1004903,\; 0.0046343]$, $\quad a = [1.0,\; 0.8192653,\; 0.2567372]$
     - **Post-EQ BQ5**: $b = [0.890276,\; 1.427479,\; 0.6107417]$, $\quad a = [1.0,\; 1.340788,\; 0.5161586]$
   - **Output Stage**: Multiplies by `70.0f` and writes identical dual-mono samples to `data[i]` and `data[i + 1]`.

8. **Stereo Handling & Bypass**
   - Processes mono left channel `data[i]` and outputs dual-mono to `data[i]` and `data[i + 1]`.
   - **Bypass (`*moduleSwitch == 0`)**: Continues per-sample parameter slewing for `Volume`, `Tone Cut`, `Master`, `Bass`, and `Treble` (and updates `Char`), while passing `data[i]` and `data[i + 1]` through untouched; `bypassType` is ignored.

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× oversampled clipper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 772 bytes `0x000..0x303`)**:
  - `+0x000..+0x004`: 4× oversampler state (`s_os_x_cur`, `s_os_x_prev`).
  - `+0x008..+0x034`: Target/current knob states for `Volume`, `Bass`, `Treble`, `Tone Cut`, `Master`, and `Char`.
  - `+0x038..+0x07C`: Feedback coefficients `a[1..2]` (`a0 = 1.0`) for `s_pre1`, `s_pre2`, `s_tonecut1`, `s_post1..5`, and `s_env_lpf`.
  - `+0x080..+0x263`: Coefficients and Direct Form I delay lines for `s_pre1`, `s_pre2`, `s_vol`, `s_ts` (3rd-order), `s_tonecut1`, `s_tonecut2`, `s_post1..5`, and `s_env_lpf`.
  - `+0x264..+0x303`: 40-float anti-aliasing FIR delay line (`s_aa_buf[40]`, 160 bytes).
- **SDRAM Buffers (`0x81FC0000`)**: None used.
- **Key Numeric Constants**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`, embedded at `0x000340F4`)
  - Per-sample slew step: `0.0001f`
  - Input gain: `1.1f`; Master drive multiplier: `6.0f`; Output makeup gain: `70.0f`
  - Envelope follower time constant: $c = \exp(-\ln(9) / 441) \approx 0.9950300\text{f}$ (`~10 ms`)
  - Clipper ceiling: `±0.1f`, dynamic hardness $k = 6.0 + 5.0 \cdot y_{\text{env}}$, post-scale $\max(0.1\text{f},\; 1/(1 + 3k))$
- **Shared `global.c` Tables**:
  - `pow2[256]` (embedded at `0x000338F4`): `x^2` taper for `Volume`.
  - `pow3[256]` (embedded at `0x00033CF4`): `x^3` taper for `Tone Cut`, `Bass` (`* 0.9f`), and `Treble`.
  - `coeffAntiAliasing4x15k[40]` (embedded at `0x000340F8`): 40-tap `15 kHz` 4× decimation FIR coefficients.
