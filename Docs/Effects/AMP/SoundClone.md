# SoundClone_AMP

**SoundClone_AMP** (`SoundClone`) is Hotone's hardware **Tone Capture / Sound Clone** playback engine, shared identically across 15 user-clone slots (`AMP[55..59]`, `FX1[55..59]`, and `FX2_DRV[55..59]`). Rather than a fixed circuit model, `SoundClone_init` receives a pointer to a loaded binary capture model (via the second ABI parameter) describing a **Wiener–Hammerstein** nonlinear system: a double-precision pre-EQ biquad, a pre-nonlinearity impulse response (`H1`), a `4×` HIIR polyphase IIR oversampled (`176.4 kHz`) asymmetric exponential waveshaper (`A_+`, `A_-`, `k_+`, `k_-`), a double-precision post-waveshaper biquad, and a post-nonlinearity impulse response (`H2`, up to `1024` taps) convolved via uniformly partitioned `128`-point FFT overlap-save (`B = 64`). A 3-band RBJ post-EQ (`Bass` `125 Hz` peaking, `Middle` `800 Hz` peaking, `Treble` `1600 Hz` high-shelf) and `±24 dB` input `Gain` / output `VOL` controls wrap the capture engine.

Decompiled source: [SoundClone.c](../../../Components/Effects/Decompiled/AMP/SoundClone.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `AMP[55]` *(primary)* | `SoundClone_AMP` | 15960 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` (`AMP_SDRAM`) | `0x00031BF1` | `0x00031D95` |
| `AMP[56]` | `SoundClone_AMP` | 15960 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` (`AMP_SDRAM`) | `0x00031BF1` | `0x00031D95` |
| `AMP[57]` | `SoundClone_AMP` | 15960 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` (`AMP_SDRAM`) | `0x00031BF1` | `0x00031D95` |
| `AMP[58]` | `SoundClone_AMP` | 15960 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` (`AMP_SDRAM`) | `0x00031BF1` | `0x00031D95` |
| `AMP[59]` | `SoundClone_AMP` | 15960 B | `0x00030000` | `0x2001B400` (`AMP_RAM`) | `0x81FC0000` (`AMP_SDRAM`) | `0x00031BF1` | `0x00031D95` |
| `FX1[55]` | `SoundClone_AMP` | 15960 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000253F1` | `0x00025595` |
| `FX1[56]` | `SoundClone_AMP` | 15960 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000253F1` | `0x00025595` |
| `FX1[57]` | `SoundClone_AMP` | 15960 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000253F1` | `0x00025595` |
| `FX1[58]` | `SoundClone_AMP` | 15960 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000253F1` | `0x00025595` |
| `FX1[59]` | `SoundClone_AMP` | 15960 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` (`FX1_SDRAM`) | `0x000253F1` | `0x00025595` |
| `FX2_DRV[55]` | `SoundClone_AMP` | 15960 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002B7F1` | `0x0002B995` |
| `FX2_DRV[56]` | `SoundClone_AMP` | 15960 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002B7F1` | `0x0002B995` |
| `FX2_DRV[57]` | `SoundClone_AMP` | 15960 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002B7F1` | `0x0002B995` |
| `FX2_DRV[58]` | `SoundClone_AMP` | 15960 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002B7F1` | `0x0002B995` |
| `FX2_DRV[59]` | `SoundClone_AMP` | 15960 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` (`FX2_SDRAM`) | `0x0002B7F1` | `0x0002B995` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Gain** | `k_db_gain_table[(int)((float)knob[0] * d255 * 100.0f)]` (`-24 .. +24 dB`, `0.0631 .. 15.849` linear), slewed `±0.05f` / block | Pre-clone input drive multiplier applied to mono left input before the Wiener–Hammerstein engine. |
| `knob[1]` | **VOL** | `k_db_gain_table[(int)((float)knob[1] * d255 * 100.0f)]` (`-24 .. +24 dB`, `0.0631 .. 15.849` linear), slewed `±0.05f` / block | Post-EQ master output gain applied before dual-mono L/R write. |
| `knob[2]` | **Bass** | `(float)(knob[2] * 12) * d255 - 6.0f` (`-6.0 .. +6.0 dB`), slewed `±0.1f` dB / block | Gain of the `125 Hz` (`Q = 0.707`) RBJ peaking EQ biquad (`sub_00032E70`). |
| `knob[3]` | **Middle** | `(float)(knob[3] * 12) * d255 - 6.0f` (`-6.0 .. +6.0 dB`), slewed `±0.1f` dB / block | Gain of the `800 Hz` (`Q = 0.707`) RBJ peaking EQ biquad (`sub_00032E70`). |
| `knob[4]` | **Treble** | `(float)(knob[4] * 12) * d255 - 6.0f` (`-6.0 .. +6.0 dB`), slewed `±0.1f` dB / block | Gain of the `1600 Hz` (`Q = 0.707`) RBJ high-shelf EQ biquad (`sub_00032AF8`). |

## DSP Signal Flow & Algorithm

```text
data[2*i] (L) ─► [× Gain (-24..+24 dB)]
                         │
                         ▼
       ┌─── Wiener-Hammerstein SoundClone Engine (64-sample blocks) ───┐
       │                                                               │
       │  [Pre-EQ Double-Precision DF-II Biquad (×1000 / ×0.001)]      │
       │                         │                                     │
       │                         ▼                                     │
       │  [Pre-IR H1 Partitioned FFT Overlap-Save Conv (B=64, N=128)]  │
       │                         │                                     │
       │                         ▼                                     │
       │  [4× HIIR Polyphase IIR Upsampler (7-stage + 5-stage)]        │
       │                         │                                     │
       │                         ▼                                     │
       │  [Asymmetric Exponential Waveshaper @ 176.4 kHz]              │
       │     u > 0 :  A+ · (1 - exp(-k+ · u))                          │
       │     u ≤ 0 : -A- · (1 - exp( k- · u))                          │
       │                         │                                     │
       │                         ▼                                     │
       │  [4× HIIR Polyphase IIR Downsampler (4-stage + 6-stage)]      │
       │                         │                                     │
       │                         ▼                                     │
       │  [Post-WS Double-Precision DF-II Biquad (×1000 / ×0.001)]     │
       │                         │                                     │
       │                         ▼                                     │
       │  [Post-IR H2 Partitioned FFT Overlap-Save Conv (≤ 1024 taps)] │
       └─────────────────────────┬─────────────────────────────────────┘
                                 │
                                 ▼
               [Bass Peaking EQ (125 Hz, Q=0.707)]
                                 │
                                 ▼
              [Middle Peaking EQ (800 Hz, Q=0.707)]
                                 │
                                 ▼
            [Treble High-Shelf EQ (1600 Hz, Q=0.707)]
                                 │
                                 ▼
data[2*i] (L), data[2*i+1] (R) ◄─┴─ [× VOL (-24..+24 dB)]
```

### Stage-by-Stage Breakdown

1. **Model Header Validation & Initialization (`SoundClone_init`, `lib_0003020C`)**
   - `SoundClone_init` interprets its second pointer parameter (`r1`, nominally `tapTempo`) as a pointer to the loaded binary capture model:
     - `model + 0x12..0x13`: 2 format/flag bytes (both must be `0` for `soundclone_engine_init` to proceed).
     - `model + 0x18..0x3F` (5 `double`s): Pre-EQ DF-II biquad coefficients (`b[0..2]`, `a[1..2]`).
     - `model + 0x40..0x67` (5 `double`s): Post-waveshaper DF-II biquad coefficients (`b[0..2]`, `a[1..2]`).
     - `model + 0x68..0x77` (4 `float`s): Asymmetric exponential waveshaper parameters (`A_+`, `A_-`, `k_+`, `k_-`).
     - `model + 0x78`, `model + 0x7C`: `ir1_off` (float offset from `model + 0x88`) and `ir1_len` (Pre-IR length in samples).
     - `model + 0x80`, `model + 0x84`: `ir2_off` (float offset from `model + 0x88`) and `ir2_len` (Post-IR length in samples, clamped to `<= 1024`).
   - `s_model_valid` (`AMP_RAM+0xB8`) is set to `1` only when `ir1_len != 0 && ir2_len != 0`.

2. **Block-Rate Parameter Smoothing**
   - At the start of every `SoundClone_process` call (even when bypassed or invalid), target values are read from `knob[0..4]`.
   - `Gain` and `VOL` ramp linearly by `±0.05f` per block; `Bass`, `Middle`, and `Treble` ramp by `±0.1f` dB per block, lazily recomputing their biquad coefficients whenever their smoothed value changes.

3. **Pre-EQ & Post-Waveshaper Double-Precision DF-II Biquads (`lib_000303A0`)**
   - Both filters run in IEEE-754 `double` precision (`vcvt.f64.f32` / `vcvt.f32.f64`) to prevent coefficient quantization/limit-cycle issues on high-Q/low-frequency captured poles:
     $$w[n] = 1000\,x[n] - a_1 w[n-1] - a_2 w[n-2], \qquad y[n] = 0.001\,\bigl(b_0 w[n] + b_1 w[n-1] + b_2 w[n-2]\bigr)$$

4. **Uniformly Partitioned FFT Overlap-Save Convolvers (`H1` & `H2`)**
   - Block / hop size `B = 64` samples (returns early if `num_samples` is not a multiple of `64`), FFT size `N = 128` points, up to `16` partitions (`1024` taps for `H2`).
   - At `init`, each `64`-sample IR partition is zero-padded to `128` complex samples and transformed via forward `128`-point `arm_cfft_f32`.
   - At `process`, the `[prev_block(64) | cur_block(64)]` frame undergoes a `128`-point `arm_rfft_fast_f32` followed by explicit conjugate-symmetry unpacking to 128 complex bins, stored into a circular Frequency-Domain Delay Line (`fdl`), complex-multiplied and accumulated (`arm_cmplx_mult_cmplx_f32`) with all `num_parts` IR spectra, inverse-transformed via `128`-point `arm_cfft_f32` (`ifftFlag = 1`), and the valid second half (`samples 64..127`) replaces `block[0..63]`.

5. **4× HIIR Polyphase IIR Oversampled Asymmetric Waveshaper (`0x32CE0`)**
   - **Upsampling (`1× -> 2× -> 4×`, `0x30CD8`)**: Two cascaded 2× Laurent de Soras HIIR polyphase half-band allpass filters using `7` first-order $z^{-2}$ allpass sections (4+3 paths) for `1× -> 2×` and `5` sections (3+2 paths) for `2× -> 4×`:
     $$y = s + c \cdot x, \qquad s \leftarrow x - c \cdot y$$
   - **Asymmetric Exponential Nonlinearity (`176.4 kHz`)**:
     $$f(u) = \begin{cases} A_+\,(1 - e^{-k_+ u}), & u > 0 \\ -A_-\,(1 - e^{k_- u}), & u \le 0 \end{cases}$$
   - **Downsampling (`4× -> 2× -> 1×`, `0x30C10`)**: Two cascaded 2× HIIR polyphase half-band decimators using `4` sections (2+2 paths) for `4× -> 2×` and `6` sections (3+3 paths) for `2× -> 1×`, combining paths as $y = 0.5\,(d_{\text{prev}} + y_A),\; d_{\text{prev}} \leftarrow y_B$.

6. **3-Band Post-EQ & Output Stage**
   - Three in-place Direct Form I biquads (`lib_00030D80`, 4× unrolled) process the `64`-sample mono block:
     - **Bass**: RBJ Peaking EQ at `125 Hz`, `Q = 0.707`, `±6 dB` (`sub_00032E70`)
     - **Middle**: RBJ Peaking EQ at `800 Hz`, `Q = 0.707`, `±6 dB` (`sub_00032E70`)
     - **Treble**: RBJ High-Shelf EQ at `1600 Hz`, `Q = 0.707`, `±6 dB` (`sub_00032AF8`)
   - Output is multiplied by `s_vol_cur` and written as dual-mono (`data[2*i] = data[2*i+1]`).

7. **Stereo Handling, Bypass & Empty-Slot Muting**
   - Processes mono left channel (`data[2*i]`) and outputs dual-mono to `data[2*i]` and `data[2*i+1]`.
   - **Bypass (`*moduleSwitch == 0`)**: On active-to-inactive transition (`s_was_active`), zeroes all 3 post-EQ biquad states; passes `data` through unmodified. `bypassType` is ignored.
   - **Empty / Invalid Model (`*moduleSwitch != 0 && s_model_valid == 0`)**: Clears post-EQ states on transition and **explicitly mutes output** (`data[2*i] = data[2*i+1] = 0.0f`).

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz base rate (`176400.0f` Hz internal 4× HIIR oversampled waveshaper).
- **DTCM (`AMP_RAM` @ `0x2001B400`, 186 bytes `0x000..0x0B9`)**:
  - `+0x000..+0x02F`: Target/current smoothed parameters (`Gain`, `VOL`, `Bass`, `Middle`, `Treble`, `moduleSwitch`).
  - `+0x030`: Unused debug capture buffer pointer (`s_capture_ptr`).
  - `+0x034..+0x0B7`: Coefficients (`b[3]`, `a[2]`) and DF-I delay states (`x[3]`, `y[3]`) for Bass, Middle, and Treble biquads.
  - `+0x0B8..+0x0B9`: Flags `s_model_valid` and `s_was_active`.
- **SDRAM (`AMP_SDRAM` @ `0x81FC0000`, 75464 bytes `0x00000..0x126C7`)**:
  - `+0x00000..+0x0006F` (112 B): Copied capture parameters (`pre_bq`, `post_bq`, waveshaper `A+/A-/k+/k-`, `ir1_ptr/len`, `ir2_ptr/len`).
  - `+0x00070..+0x0027F` (528 B): 4× HIIR polyphase upsampler/downsampler counts, coefficients, allpass states, and path delays.
  - `+0x00280..+0x0918B` (36620 B): Pre-IR partitioned FFT convolver (`H1`, 16 partition slots, `N=128`, `B=64`).
  - `+0x0918C..+0x12097` (36620 B): Post-IR partitioned FFT convolver (`H2`, up to 16 partitions = `1024` taps).
  - `+0x12098..+0x126C7` (1584 B): `512 B` scratch buffer, `256`-float `os_buf` (`1024 B`), and `pre_bq_w[3]` / `post_bq_w[3]` double states (`48 B`).
- **Key Numeric Constants & Embedded Tables**:
  - `d255 = 1.0f / 255.0f` (`0.0039215689f`, embedded at `PLUGIN+0x2FE0`)
  - `k_db_gain_table[101]` (embedded at `PLUGIN+0x2FF4`): `-24.0 dB` (`0.0630957f`) to `+24.0 dB` (`15.848932f`) in `0.48 dB` steps (`index 50 = 1.0f`)
  - HIIR allpass tables at `PLUGIN+0x3188..0x3277`: upsample counts `[7, 5, 4, 4]`, downsample counts `[6, 4, 3, 3]`
  - CMSIS-DSP FFT twiddle and bit-reversal tables for `N=64` and `N=128` at `PLUGIN+0x3278..0x3C98`
- **Shared `global.c` Tables**: None (uses its own embedded `d255` and `k_db_gain_table[101]`).
