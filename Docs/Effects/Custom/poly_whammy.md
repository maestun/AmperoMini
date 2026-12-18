# Poly Whammy

Poly Whammy is a polyphonic pitch shifter with expression and Dive Bomb controls.
It uses a 2048-point asymmetric Tukey-Hann STFT at 22.05 kHz with peak phase
locking and spectral-flux transient detection.

## Metadata & Slot Mapping

| Block | Effect Index | MCU Enum | Display Name | DTCM State | SDRAM Working Buffer |
| :--- | ---: | :--- | :--- | :--- | :--- |
| `FX1` | `60` (`FX1_POLY_WHAMMY_ID`) | `FX1_TYPE_Poly_Whammy` | `Poly Whammy` | `FX1_Memory` (~300 B) | `FX1_SDRAM_Memory` (~48 KiB / 512 KB) |
| `FX2` | `60` (`FX2_POLY_WHAMMY_ID`) | `FX2_TYPE_Poly_Whammy` | `Poly Whammy` | `FX2_DRV_Memory` (~300 B) | `FX2_DRV_SDRAM_Memory` (~48 KiB / 256 KB) |
| `FX3 / MOD` | `31` (`FX3_MOD_POLY_WHAMMY_ID`) | `FX3_TYPE_Poly_Whammy` | `Poly Whammy` | `FX3_MOD_Memory` (~300 B) | `FX3_MOD_MEMORY_SDRAM` (~48 KiB / 128 KB) |

Each slot owns its synthesis history and DTCM state. The firmware runs slots
sequentially and reuses the two shared 8 KiB FFT scratch buffers and transform
tables. The host implementation provides private FFT scratch per instance.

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
Stereo In (L, R) ─┬─► 0.5*(L+R) ─► 2:1 decimator → 2048-pt ring ─► Asymmetric Tukey-Hann Window
                  │                                           (768 rise + 1152 flat + 128 fall)
                  │                                                        │
                  │                                                        ▼
                  │                                          2048-pt Real FFT (10.77 Hz/bin)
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
                  │                                      (16-bin smoothstep below 1024/ratio)
                  │                                                        │
                  │                                                        ▼
                  │                                             2048-pt Inverse Real FFT
                  │                                                        │
                  │                                                        ▼
                  │                              Low-Latency 256-pt Hann OLA on newest [1792..2047]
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

1. A half-band filter decimates the mono input to 22.05 kHz. A 2048-sample
   analysis window has a 768-sample rise and a 128-sample fall. The last 256
   samples use a periodic Hann synthesis window. Bin spacing is 10.77 Hz.
2. The two analysis buffers retain adjacent spectra. Magnitudes are replaced
   after the flux calculation. The synthesis pass reads all previous peak
   phases before replacing the bins. The previous cutoff marks invalid bins
   when a pitch change expands the band. Each slot saves 12,292 bytes.
3. At ratios up to 2, the forward and inverse transforms run on alternating
   blocks. Above 2, a block can contain both transforms. The ratio-4 case
   needs a separate hardware stress test.
4. The GCC firmware keeps FFT scratch in DTCM. Shared read-only twiddles
   occupy 16 KiB of ITCM and the bit reversal table uses 3,600 bytes in DTCM.
   See [ARM measurements](arm_workload.md). Instruction counts do not measure
   cache misses, SDRAM stalls or timing of a complete preset.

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

- Header: [`Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.h`](../../../Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.h)
- Implementation: [`Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.c`](../../../Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.c)
- Unit tests: [`Tools/tests/test_poly_whammy.py`](../../../Tools/tests/test_poly_whammy.py)
