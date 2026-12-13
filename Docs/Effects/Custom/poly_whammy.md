# Poly Whammy

**Poly Whammy** is a high-quality, low-latency **polyphonic pitch shifter, Whammy expression pedal, and Dive Bomb** effect inspired by the DigiTech Whammy V (Chords mode) and Boss XS-1. Unlike single-voice time-domain granular pitch shifters (such as the stock `Pitch Shift`), `Poly Whammy` operates in the frequency domain with a **4096-point asymmetric Tukey-Hann STFT**, **valley-split Scaled Identity Phase Locking (Laroche & Dolson)**, **spectral-flux transient phase reset**, and **zero-phase brickwall STFT anti-aliasing**, enabling rock-solid chord tracking across **-24 to +24 semitones** (±2 octaves) plus a **-4 octave Dive Bomb** mode with **~15.8 ms** total latency.

## Metadata & Slot Mapping

| Block | Effect Index | MCU Enum | Display Name | DTCM State | SDRAM Working Buffer |
| :--- | ---: | :--- | :--- | :--- | :--- |
| `FX1` | `60` (`FX1_POLY_WHAMMY_ID`) | `FX1_TYPE_Poly_Whammy` | `Poly Whammy` | `FX1_Memory` (~300 B) | `FX1_SDRAM_Memory` (~110 KB / 512 KB) |
| `FX2` | `60` (`FX2_POLY_WHAMMY_ID`) | `FX2_TYPE_Poly_Whammy` | `Poly Whammy` | `FX2_DRV_Memory` (~300 B) | `FX2_DRV_SDRAM_Memory` (~110 KB / 256 KB) |
| `FX3 / MOD` | `31` (`FX3_MOD_POLY_WHAMMY_ID`) | `FX3_TYPE_Poly_Whammy` | `Poly Whammy` | `FX3_MOD_Memory` (~300 B) | `FX3_MOD_MEMORY_SDRAM` (~110 KB / 128 KB) |

Each block owns its own isolated DTCM state (`PolyWhammyState_t`) and SDRAM workspace (`PolyWhammySdram_t`), consuming **0 bytes** of `FIRMWARE_RAM` and allowing independent instances in FX1, FX2, and FX3 simultaneously (for example, placing `Poly Whammy` pre-amp in FX1 for authentic Whammy tracking or post-cab in FX3 for synth-like stereo harmonies).

## Parameters (Knobs)

| Knob Index | MCU Name | MCU Range | DSP Range | Default | Display Format | DSP Role |
| :---: | :--- | :--- | :--- | :---: | :--- | :--- |
| `knob[0]` | `Position` | `0..100` | `0..255` | `100` | `0..100` | Heel (`0%`) to Toe (`100%`) Whammy sweep. Defaults to `100` so static shifts (e.g., ±6 st, ±12 st, ±24 st) are active immediately without an expression pedal. |
| `knob[1]` | `Shift` | `0..49` | `0..49` | `36` (`+12`) | `-24 .. +24`, `Dive` | Toe-down target pitch shift in semitones (`24 = 0 st`), or `49 = Dive` (**Dive Bomb**, sweeping smoothly from `0 st` down to `-48 st` with slack-string fade to silence). |
| `knob[2]` | `Heel` | `0..48` | `0..48` | `24` (`0`) | `-24 .. +24` | Heel-down pitch shift in semitones (`24 = 0 st` Unison). Ignored in `Dive` mode (heel is always `0 st`). |
| `knob[3]` | `Detune` | `0..100` | `0..255` | `50` (`0`) | `-50 .. +50 Cents` | Fine pitch micro-detune offset (`-0.5` to `+0.5` semitones), ideal for subtle doubling/chorus when blended with dry. |
| `knob[4]` | `Mix` | `0..100` | `0..255` | `100` | `0..100` | Linear dry/wet balance (`0` = 100% dry, `50` = equal harmony blend, `100` = 100% pitch-shifted wet). |
| `knob[5]` | `Tone` | `0..100` | `0..255` | `65` | `0..100` | 1-pole wet-path low-pass smoothing filter (`alpha = 0.14 + 0.84 * tone`) to tame high-frequency harmonics on +1/+2 octave shifts. |
| `knob[6]` | `Level` | `0..100` | `0..255` | `50` (`0 dB`) | `0..100` | Master output trim from `-12 dB` (`0`) through `0 dB` (`50`) to `+12 dB` (`100`). |

### Usage Presets
- **Static Drop-Tuning / Capo** (e.g., `-6 st` or `+6 st`): Leave `Position = 100`, `Mix = 100`, set `Shift` to `-6` (or `+6`), `Tone = 75`.
- **Classic +2 Octave Whammy**: Set `Shift = +24`, `Heel = 0`, `Mix = 100`, assign EXP1/EXP2 (or send MIDI CC #93 / Pitch Bend) to sweep `Position`.
- **Dive Bomb**: Set `Shift = Dive` (`49`), `Mix = 100`, sweep `Position` from `0` (unison) → `100` (4-octave dive fading smoothly to silence above 94%).
- **12-String / Octaver Harmony**: Set `Shift = +12` (or `-12`), `Detune = +8 Cents`, `Mix = 45..55`, `Position = 100`.

## Expression Pedal & MIDI Control

| Control Source | Target | Behavior |
| :--- | :--- | :--- |
| **EXP1 / EXP2 Pedal** (or **MIDI CC #11**) | Assign to FX1/FX2/FX3 → `Poly Whammy` → `Position` | Full heel-to-toe sweep with configurable Min, Max, and taper curve (`MainMCU/Input/exp_target_control.c`). |
| **MIDI CC #93** (`MIDI_CC_WHAMMY_PEDAL`) | Any active `Poly Whammy` in FX1/FX2/FX3 | Zero-config direct control: `0..127` scales linearly to `Position 0..100`. |
| **MIDI Pitch Bend** (`0xE0`, 14-bit) | Any active `Poly Whammy` in FX1/FX2/FX3 | Zero-config 14-bit sweep (`0..16383` → `Position 0..100`) over USB MIDI or UART MIDI. |
| **MIDI CC #102 + CC #105..111** | Selected block (`0=FX1`, `1=FX2`, `6=FX3`) | Controls `Position` (`105`), `Shift` (`106`), `Heel` (`107`), `Detune` (`108`), `Mix` (`109`), `Tone` (`110`), `Level` (`111`). |

## DSP Signal Flow & Algorithm

```text
Stereo In (L, R) ─┬─► 0.5*(L+R) ─► 4096-pt Circular Ring ─► Asymmetric Tukey-Hann Window
                  │                                           (1536 rise + 2304 flat + 256 fall)
                  │                                                        │
                  │                                                        ▼
                  │                                          4096-pt Real FFT (10.77 Hz/bin)
                  │                                                        │
                  │                                                        ▼
                  │                                     Polar + Spectral-Flux Transient Detector
                  │                                                        │
                  │                                                        ▼
                  │                                  Valley-Split Scaled Identity Phase Locking
                  │                                   (or Transient / Unison exact phase reset)
                  │                                                        │
                  │                                                        ▼
                  │                                   Zero-Phase Brickwall STFT Anti-Aliasing
                  │                                      (24-bin cosine taper above 2048/ratio)
                  │                                                        │
                  │                                                        ▼
                  │                                             4096-pt Inverse Real FFT
                  │                                                        │
                  │                                                        ▼
                  │                              Low-Latency 512-pt Hann OLA on newest [3584..4095]
                  │                                  Exact Normalization (ola_acc / ola_norm)
                  │                                                        │
                  │                                                        ▼
                  │                                4-pt Catmull-Rom Cubic-Hermite Resampler
                  │                                  + Adaptive FIFO Lock + DC Blocker + Tone LPF
                  │                                            + Dive Bomb Smooth Mute
                  │                                                        │
                  └───────────────────────► (× (1 - Mix)) ────────►(+)◄────┴── (× Mix)
                                                                    │
                                                                    ▼ (× Level)
                                                            Stereo Out (L, R)
```

### Stage-by-Stage Breakdown

1. **Asymmetric Low-Latency Analysis Window (`N = 4096`, `fs = 44.1 kHz`)**:
   - `n = 0..1535` (34.8 ms): rising half-Hann taper (`ana_rise[1536]`).
   - `n = 1536..3839` (52.2 ms): flat unity plateau (`1.0f`, zero multiplies during windowing).
   - `n = 3840..4095` (5.8 ms): short falling half-Hann taper (`ana_fall[256]`).
   - This decouples frequency resolution from latency: the 2304-sample plateau yields `10.77 Hz/bin` resolution capable of isolating individual fundamentals of low guitar chords (e.g., E3 `164.8 Hz`, G#3 `207.7 Hz`, B3 `246.9 Hz`), while the 256-sample right taper keeps lookahead latency to only **5.8 ms**.
2. **Valley-Split Scaled Identity Phase Locking (IPL)**:
   - Local magnitude maxima (`mag[k] > mag[k-1] && mag[k] >= mag[k+1]`) are detected as harmonic peaks (up to `512` peaks).
   - Each peak advances its synthesis phase by its exact instantaneous frequency $\omega_p = \frac{2\pi p}{N} + \frac{\operatorname{wrap}(\Delta\phi_p - \frac{2\pi p H_a}{N})}{H_a}$.
   - Regions of influence between adjacent peaks are split at the **true minimum-magnitude valley bin** rather than the arithmetic midpoint, and every non-peak bin locks rigidly to its governing peak's phase rotation $\phi_{\text{syn}}[k] = \phi_{\text{ana}}[k] + (\phi_{\text{syn}}[p] - \phi_{\text{ana}}[p])$.
3. **Spectral-Flux Transient Reset**:
   - Computes half-wave rectified spectral flux across bins `k >= 24` (> ~250 Hz). When frame energy jumps `> 2.6x` and positive flux exceeds `36%` of total spectral magnitude (with a 4-hop refractory cooldown), synthesis phases reset directly to analysis phases (`phase_syn = phase_ana`) to preserve crisp pick attacks.
4. **Zero-Phase Brickwall STFT Anti-Aliasing**:
   - Whenever `ratio > 1.01`, spectrum bins above $k_{\text{cut}} = 2048 / \text{ratio}$ are smoothly tapered over 24 bins (~260 Hz) with a raised cosine and zeroed before IFFT, preventing fold-back aliasing during resampling up to `+24 st` (`ratio = 4.0`).
5. **Exact Normalized Low-Latency OLA + Cubic-Hermite Resampling**:
   - Only the newest 512 samples (`[3584..4095]`) are multiplied by a 512-pt Hann `syn_win` and overlap-added into `ola_acc`, while `ana_win[3584+n] * syn_win[n]` is accumulated into `ola_norm`. Finalized samples are normalized via `ola_acc / ola_norm` for exact unity gain across static shifts and rapid pedal sweeps.
   - A 4-point Catmull-Rom Cubic-Hermite resampler reads the stretched FIFO at `step = ratio_sm * trim`, with adaptive `target_fill` (`192` samples for `r <= 1.0`, `192 + 48*(r - 1)` for `r > 1.0`) and gentle proportional lock (`±0.2%` max transient trim, `0%` steady-state) to guarantee zero underruns or clicks.
   - In `Dive` mode, sweeping `pos_sm` from `0.0` to `1.0` sweeps pitch smoothly from `0 st` down to `-48 st` (`ratio = 0.0625`), with a smooth quadratic mute fade (`dive_gain_sm`) over the final 6% of pedal travel (`pos_sm > 0.94`).

## Measured DSP Performance (Host Unit Tests)

Verified via [`Tools/tests/test_poly_whammy.py`](../../../Tools/tests/test_poly_whammy.py):

| Test Case | Measured Result |
| :--- | :--- |
| **Unison Impulse Latency** | **15.80 ms** (`697` samples @ 44.1 kHz) |
| **Single-Note Accuracy (`-24`, `-12`, `-6`, `0`, `+6`, `+12`, `+24` st)** | **0.017% – 0.133%** frequency error, **0.998 – 1.000** spectral purity |
| **Polyphonic 3-Note Chord (E3 + G#3 + B3) at `-12`, `-6`, `+6`, `+12`, `+24` st** | All 3 shifted fundamentals tracked within **< 0.3%** of theoretical frequency |
| **Continuous Whammy Sweep (`330 → 660 Hz`)** | `max_step = 0.0381` (vs theoretical sine slope `0.0376` — zero clicks/glitches) |
| **Dive Bomb (`Position 0% → 50% → 100%`)** | `440.4 Hz` → `109.4 Hz` (`-24 st`) → `0.000000` RMS silent fade |
| **Dual-Instance Isolation** | Concurrent `+12 st` and `-12 st` instances produce `880.9 Hz` & `220.0 Hz` with zero cross-talk |

## Source Code

- Header: [`Components/Effects/Custom/poly_whammy.h`](../../../Components/Effects/Custom/poly_whammy.h)
- Implementation: [`Components/Effects/Custom/poly_whammy.c`](../../../Components/Effects/Custom/poly_whammy.c)
- Unit tests: [`Tools/tests/test_poly_whammy.py`](../../../Tools/tests/test_poly_whammy.py)
