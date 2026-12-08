# Multi Head

**Multi Head** (internal name `MultiEko`) is a classic 4-head modulated tape echo modeled after vintage multi-head magnetic drum/tape units (such as the Binson Echorec / Roland RE-201). It reads four playback heads spaced at `1/4`, `1/2`, `3/4`, and `1×` of the base delay time (up to 4.0 seconds), shapes each head through a tunable 2nd-order low-pass filter (`1 kHz – 5 kHz`), selects among **12 head-combination modes** (each also setting a tape-flutter modulation depth), and routes the combined heads through a 7.96 ms pre-delay, a 2.5 Hz sine-modulated tape-flutter delay line, and a secondary half-time feedback delay loop.

Decompiled source: [Multi_Head.c](../../../Components/Effects/Decompiled/DLY/Multi_Head.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base (`DLY_RAM`) | SDRAM Base (`DLY_SDRAM`) | `init` Addr | `process` Addr |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| `DLY[8]` | `MultiEko` | 7,216 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x00045A75` | `0x00045B95` |

## Parameters (Knobs)

| Index | MCU Name | Raw Range | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :---: | :--- | :--- |
| `knob[0]` | **Mix** | `0..255` | `mix = knob[0] * (1.0f / 255.0f)` (`0.0..1.0`), ramped via `(target - cur) * 0.00022676f`. | Piecewise-linear wet/dry blend: for `m < 0.5`, `dry + 2*m*wet`; for `m >= 0.5`, `wet + 2*(1-m)*dry` (kill-dry at `m = 1.0`). |
| `knob[1]` | **Feedback** | `0..255` | `fb = knob[1] * (1.0f / 255.0f)` (`0.0..1.0`), ramped via `(target - cur) * 0.00022676f`. | Regeneration gain around the secondary half-time feedback delay loop (`fb_in = mod_out + fb_state * cur_feedback`). |
| `knob[2]` | **Time** | ms (`20..4000`) or `0..10` | If `Sync == 0`: `samples = time * 44.1f`<br>If `Sync == 1`: `samples = tapTempo * 44.1f * mult[time]`<br>Clamped to `[882, 176400]` samples (`20..4000 ms`). | Base delay time `T` for Head 4 (Heads 1–3 sit at `0.25T`, `0.50T`, `0.75T`; secondary feedback delay sits at `0.50T`). |
| `knob[3]` | **Tone** | `0..255` | `t = knob[3] * (1.0f / 255.0f)`<br>`fc = 1000.0f + 4000.0f * t * t` Hz | Cutoff frequency (`1,000 Hz` to `5,000 Hz`, quadratic taper) of the 5 shared 2nd-order Tone LPFs (`Q = 0.8071`). Recomputed only when `Tone` changes (`sub_00045F4C`). |
| `knob[4]` | **Mode** | `0..11` | Discrete integer `0..11` (stored as float) | Selects which of the 4 playback heads (`H1..H4`) are summed and sets the tape-flutter modulation depth (`0.25`, `0.50`, or `0.85`). |
| `knob[5]` | **Sync** | `0..1` | `0.0f` = Free ms, `1.0f` = Tap-tempo sync | Selects 11 beat subdivisions against `*tapTempo` (`4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`). Jumps delay time immediately when `Sync == 1`. |
| `knob[6]` | **Trail** | `0..1` | `0.0f` = Clear buffers on bypass, `1.0f` = Trails ON | Keeps heads and feedback loop ringing on bypass (dry stays at unity regardless of `Mix`). |

### Mode Head Combinations (`knob[4]`)

| Mode | Active Heads | Head Mix Formula | Flutter `mod_depth` | Mod Delay Excursion |
| :---: | :--- | :--- | :---: | :--- |
| `0` | H2 | `h2` | `0.50` | `10.0 .. 66.5` smps (`0.23 .. 1.51 ms`) |
| `1` | H1 + H2 | `(h1 + h2) * 0.50` | `0.50` | `10.0 .. 66.5` smps |
| `2` | H2 + H3 | `(h2 + h3) * 0.50` | `0.50` | `10.0 .. 66.5` smps |
| `3` | H3 + H4 | `(h3 + h4) * 0.50` | `0.50` | `10.0 .. 66.5` smps |
| `4` | H1 + H3 | `(h1 + h3) * 0.50` | `0.50` | `10.0 .. 66.5` smps |
| `5` | H2 + H4 | `(h2 + h4) * 0.50` | `0.50` | `10.0 .. 66.5` smps |
| `6` | H1 + H4 | `(h1 + h4) * 0.50` | `0.50` | `10.0 .. 66.5` smps |
| `7` | H1 + H2 + H3 | `(h1 + h2 + h3) * 0.33` | `0.85` | `10.0 .. 106.05` smps (`0.23 .. 2.40 ms`) |
| `8` | H2 + H3 + H4 | `(h2 + h3 + h4) * 0.33` | `0.50` | `10.0 .. 66.5` smps |
| `9` | H1 + H2 + H4 | `(h1 + h2 + h4) * 0.33` | `0.50` | `10.0 .. 66.5` smps |
| `10` | H1 + H3 + H4 | `(h1 + h3 + h4) * 0.33` | `0.25` | `10.0 .. 38.25` smps (`0.23 .. 0.87 ms`) |
| `11` | H1 + H2 + H3 + H4 | `(h1 + h2 + h3 + h4) * 0.25` | `0.85` | `10.0 .. 106.05` smps |

## DSP Signal Flow & Algorithm

```
dry_L ─┬──►(* cur_fade)──►[4-Head Delay Buffer (SDRAM 176400)]
       │                     ├── 0.25T ─►[Tone LPF 0] (h1) ─┐
       │                     ├── 0.50T ─►[Tone LPF 1] (h2) ─┼──►[Mode Mixer (0..11)]──► head_mix ─────────────┐
       │                     ├── 0.75T ─►[Tone LPF 2] (h3) ─┤          │ (mod_depth)       │                   │
       │                     └── 1.00T ─►[Tone LPF 3] (h4) ─┘          ▼                   ▼                   │
       │                                                       [2.5 Hz Sine LFO]   [351-smp Pre-Delay]         │
       │                                                               │                   │                   │
       │                                                               ▼                   ▼                   │
       │                                                       [133-smp Modulated Flutter Delay Line]          │
       │                                                                                   │                   │
       │                                                                                   ▼                   │
       │                ┌───────────────────────(* cur_feedback)───────────────────────┐  (+)                  │
       │                │                                                              │   │                   │
       │                │                                                              ▼   ▼                   │
       │                │                                                          [Clip ±1.7]                 │
       │                │                                                              │ (* cur_fade)          │
       │                │                                                              ▼                       │
       │                │                                               [Feedback Delay (SDRAM, 0.5T)]         │
       │                │                                                              │                       │
       │                │                                                              ▼                       │
       │                └───────────────────────────────────────────────────────┬─[Tone LPF 4]──► fb_out ──►(+)─► wet
       │                                                                                                       │
       └───────────────────────────────────────────────────────────────────────────────►[Piecewise Mix (m)]◄───┘
                                                                                                 │
                                                                                                 ▼
                                                                                     out_L = out_R = out
```

1. **Mono Processing / Dual-Mono Output**: When active or trailing, `Multi_Head` processes `dry_L` (`data[i]`) and writes the identical mono result to both `data[i]` and `data[i+1]`. Only in hard bypass (`*moduleSwitch == 0 && trail == 0`) does stereo `dry_L`/`dry_R` pass through unaltered.
2. **4-Head Primary Delay Line (`buf_heads`, SDRAM `+0xAC440`)**:
   - Input is scaled by `cur_fade` (`0 → 1` at `0.0005`/sample) and written to a `176,400`-sample circular buffer.
   - Four heads read at integer offsets `(int)(0.25*D)`, `(int)(0.50*D)`, `(int)(0.75*D)`, and `(int)D`, each linearly interpolated against its own 1-sample previous read (`cur * (1 - frac) + prev * frac`, where `frac = D - (int)D`).
3. **Tunable 2nd-Order Bilinear Tone LPF (`sub_00045F4C`)**:
   - Triggered lazily whenever `knob[3]` changes.
   - `fc = 1000 + 4000 * tone^2` Hz, `K = tan(pi * fc / 44100)`, `Q = 0.80710679` (`1/sqrt(2) + 0.1`):
     - `a0 = Q*K^2 + K + Q`
     - `b0 = b2 = (Q*K^2) / a0`, `b1 = 2 * b0`
     - `a1 = 2*Q*(K^2 - 1) / a0`, `a2 = (Q*K^2 - K + Q) / a0`
   - Five Direct Form I filter instances share these coefficients: instances `0..3` filter the four heads individually, and instance `4` filters the feedback delay line output.
4. **Pre-Delay & 2.5 Hz Sine Tape-Flutter Modulator**:
   - The mode-mixed `head_mix` passes through a fixed `351`-sample (`~7.96 ms`) DTCM ring buffer (`pre_buf[352]`), then into a `133`-sample modulated DTCM delay line (`mod_buf[133]`).
   - A `2.5 Hz` sine LFO (`lfo_phase` incrementing by `1.0` modulo `17,640` samples = `0.4 s`, computed in double precision `lfo_phase * 0.00035618962612164767`) sweeps the delay between `10.0` and `10.0 + 113.0 * mod_depth` samples with linear interpolation.
5. **Secondary Half-Time Feedback Loop (`buf_fb`, SDRAM `+0x0`)**:
   - Sums `mod_out + fb_state * cur_feedback`, hard-clips symmetrically at `±1.7f`, multiplies by `cur_fade`, delays by **`0.5 * cur_delay_samples`** in a second `176,400`-sample SDRAM buffer with linear interpolation, and passes through Tone LPF instance `#4` to produce `fb_out`.
   - The total wet signal is `wet = fb_out + head_mix`, giving immediate multi-head rhythmic taps plus progressively modulated, darker tape regeneration.
6. **Mix & Bypass / Trail Law**:
   - **Active**: `m < 0.5 ? dry_L + 2*m*wet : wet + 2*(1 - m)*dry_L`.
   - **Bypass + Trail ON (`trail == 1.0f`)**: Feeds `0.0f` into the engine; for `m < 0.5` mixes `dry_L + 2*m*wet`, and for `m >= 0.5` mixes `wet + dry_L` (keeping dry at unity so bypassing does not attenuate the guitar when Mix > 50%).
   - **Bypass + Trail OFF (`trail == 0.0f`)**: Passes stereo dry through and performs a one-shot clear of all DTCM delay buffers, head tap states, and both SDRAM buffers (`sub_0004600C`) with `cur_fade = 0.0f`.

## Memory & Constants

- **Sample Rate**: `44.1 kHz`.
- **DTCM (`DLY_RAM = 0x20020800`, 2,308 bytes used)**:
  - `+0x00..+0xA3`: control flags, parameter smoothing states, Tone LPF intermediate vars, LFO phase, buffer pointers
  - `+0xA4..+0xAB`: `lpf_a[2]` (`a1`, `a2`)
  - `+0xAC..+0x62B`: `pre_buf[352]` (`1,408` bytes)
  - `+0x62C..+0x83F`: `mod_buf[133]` (`532` bytes)
  - `+0x840..+0x8B7`: `lpf_x[5][3]` & `lpf_y[5][3]` (`120` bytes)
  - `+0x8B8..+0x8C3`: `lpf_b[3]` (`b0`, `b1`, `b2`)
  - `+0x8C4..+0x903`: `head_rd_idx[4]`, `head_cur[4]`, `head_prev[4]`, `head_tap[4]` (`64` bytes)
- **SDRAM (`DLY_SDRAM = 0x80420000`, 1,411,200 bytes = `0x158880`)**:
  - `DLY_SDRAM + 0x00000` (`0x80420000`): `s_mh_fb_buf[176400]` (`0xAC440` bytes)
  - `DLY_SDRAM + 0xAC440` (`0x804CC440`): `s_mh_heads_buf[176400]` (`0xAC440` bytes)
- **Key Constants**: `d255 = 0.003921569f` (`PLUGIN+0x1B24`), `param_step = 0.00022676f`, `fade_step = 0.0005f`, `clip = ±1.7f`, `Q = 0.80710679f`, `LFO_omega = 0.00035618962612164767` (`2.5 Hz`), `LFO_period = 17640`.
- **Shared `global.c` Tables**: None (`{}`).
