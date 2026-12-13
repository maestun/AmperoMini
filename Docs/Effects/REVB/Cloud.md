# Cloud

Cloud is an expansive, lush 8-channel modulated stereo reverb (internally named `Church` in firmware metadata, distinct from slot `REVB[2]` [Church](Church.md)). It combines a `1.6 Hz` sine-modulated pre-delay line (with 20% FDN feedback recirculation) and an 8-channel Walsh-Hadamard Feedback Delay Network (FDN) featuring per-channel 2-band shelving damping, even/odd stereo tap summing, and cascaded 2nd-order Butterworth high-pass and low-pass output shaping.

Decompiled source: [Cloud.c](../../../Components/Effects/Decompiled/REVB/Cloud.c)

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `REVB[10]` *(primary)* | `Church` | 9344 B | `0x00049000` | `0x20021800` (`REVB_RAM`) | `0x80720000` (`REVB_SDRAM`) | `0x00049EB5` | `0x0004A0DD` |

## Parameters (Knobs)

| Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :---: | :--- | :--- | :--- |
| `knob[0]` | **Mix** | `knob[0] * (1 / 255)` (`0.0 .. 1.0`), sample-slewed (`±0.0005f` / sample) | Quadratic dry/wet mix (`4 * mix^2` wet below `0.5`, `4 * (1 - mix)^2` dry at/above `0.5`) |
| `knob[1]` | **Pre Delay** | `1.0f + (knob[1] / 255.0f * 100.0f) * 44.09667f` (`1.0 .. 4410.67` samples = `0.02 .. 100.0 ms`), smoothed per sample by `(target - cur) * 0.0002267f` | Sets base pre-delay length before the `1.6 Hz` LFO modulation offset |
| `knob[2]` | **Decay** | `pow0_5[knob[2]]` (`0.0 .. 1.0`), block-slewed (`±0.003f` / block) | Scales the 8x8 Walsh-Hadamard FDN feedback matrix by `0.5 * (0.6 + 0.29 * decay)` (`0.30 .. 0.445`) |
| `knob[3]` | **Low Damp** | `knob[3] * (1 / 255)` (`0.0 .. 1.0`), block-slewed (`±0.003f` / block) | Sweeps FDN in-loop low-shelf attenuation (`-6 dB` below `10 .. 150 Hz`) and output Butterworth HPF (`100 .. 300 Hz`) |
| `knob[4]` | **Hi Damp** | `knob[4] * (1 / 255)` (`0.0 .. 1.0`), block-slewed (`±0.003f` / block) | Sweeps FDN in-loop high-shelf attenuation (`-6 dB` above `13000 .. 5000 Hz`) and output Butterworth LPF (`13000 .. 7000 Hz`) |
| `knob[5]` | **Mod** | `0.3f + (knob[5] / 255.0f) * 0.7f` (`0.30 .. 1.00`), sample-slewed (`±0.0005f` / sample) | Scales pre-delay `1.6 Hz` unipolar sine LFO depth (`30.0 .. 100.0` samples = `0.68 .. 2.27 ms`) |
| `knob[6]` | **Trail** | `(float)knob[6]` (`0.0` = OFF, `1.0` = ON) | Controls wet output gate target when bypassed (`s_trail_gain` slews at `±0.0001f` / sample) |

## DSP Signal Flow & Algorithm

```text
in_L ──┬──────────────────────────────────────────────────────────────────────► [Quadratic Mix] ──► out_L
       │                                                                               ▲
       ▼                                                                               │
   0.5*(L+R) ──► [*0.5] ──► (+) ──► [Modulated Pre-Delay]                              │
       ▲                     ▲       (1..4411 samp + 30..100 samp @ 1.6 Hz)            │
       │            0.2*mean(fdn_out)         │                                        │
in_R ──┼─────────────────────┴────────────────┼────────────────────────────────────────┼──► [Mix] ──► out_R
       │                                      ▼                                        │      ▲
       │              ┌───────────────────────────────────────────────────────┐        │      │
       │              │ 8x8 Walsh-Hadamard FDN (scale = 0.5*(0.6 + 0.29*dec)) │        │      │
       │              │ ─► (+ pre_out) * 0.75 ─► 8 Delay Lines (3114..4793)   │        │      │
       │              │ ─► 8x 2-Band Shelving Damping Biquad (-6 dB lo/hi)    │        │      │
       │              └──────────────┬────────────────────────┬───────────────┘        │      │
       │                             │ ch 0+2+4+6             │ ch 1+3+5+7             │      │
       │                             ▼                        ▼                        │      │
       │                   [LPF 7..13kHz] ──► [HPF 100..300Hz] (L & R) * 0.5           │      │
       │                             │                        │                        │      │
       │                             └────────► * s_trail_gain ┴───────────────────────┘      │
       └──────────────────────────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **Mono Sum, FDN Recirculation & Modulated Pre-Delay**
   - Stereo input is summed to mono (`(in_L + in_R) * 0.5f`, or `0.0f` when bypassed), scaled by `0.5f`, and summed with `0.2f * (mean of raw s_fdn_out[0..7])`.
   - A `1.6 Hz` sine LFO (`s_lfo_phase` incrementing by `1.0f` modulo `27562.5f`, phase step `0.0002279614 rad/sample`) generates a unipolar sweep `0.5f * (1.0f + sin(...))`, scaled by `s_mod_cur * 100.0f` (`30..100` samples) and added to `s_predelay_cur`.
   - The 14,000-sample circular SDRAM buffer (`s_predelay_buf`) uses linear fractional interpolation between adjacent taps.

2. **8-Channel Walsh-Hadamard FDN Tank**
   - The 8 feedback outputs (`s_fdn_filt_out[0..7]`) are multiplied by the 8x8 Walsh-Hadamard matrix scaled by `0.5f * (0.6f + 0.29f * s_decay_cur)`.
   - Each channel sums its matrix row output with `pre_out`, scales by `0.75f`, and enters an independent 10,000-sample SDRAM delay buffer with fractional lengths:
     - `3114.0`, `3278.0`, `3485.0`, `3691.0`, `3956.0`, `4175.0`, `4497.0`, `4793.0` samples (`70.6 .. 108.7 ms` at `44.1 kHz`).

3. **In-Loop 2-Band Shelving Damping Biquad**
   - Each FDN channel passes through a Direct Form II biquad updated whenever `Low Damp` or `Hi Damp` changes:
     - Low shelf: `-6 dB` (`10^-0.3`) with corner `f_lo = 10.0f + s_low_damp_cur * 140.0f` (`10..150 Hz`), `k_lo = sin(f_lo * PI / FS)`.
     - High shelf: `-6 dB` (`10^-0.3`) with corner `f_hi = 5000.0f + (1.0f - s_hi_damp_cur) * 8000.0f` (`13000..5000 Hz`), `k_hi = sin(f_hi * PI / FS)`.

4. **Stereo Summing & Cascaded Output Butterworth Filters**
   - Even FDN channels (`0, 2, 4, 6`) sum to Left; odd channels (`1, 3, 5, 7`) sum to Right.
   - Each stereo channel passes through a 2nd-order RBJ Butterworth LPF (`f_lpf = 7000..13000 Hz`, `Q = 0.707`, `1/2Q -> /1.414f`) followed by a 2nd-order RBJ Butterworth HPF (`f_hpf = 100..300 Hz`, `/1.414f`), then is scaled by `0.5f`.

5. **Quadratic Mix & Bypass/Trail Behavior**
   - `wet_L/R` is multiplied by `s_trail_gain` (slewed per sample by `±0.0001f` towards `1.0f` when `*moduleSwitch == 1` or `(float)(int32_t)knob[6]` when bypassed).
   - **Active (`*moduleSwitch == 1`)**:
     - `mix < 0.5`: `out = in + gated_wet * (4 * mix^2)`
     - `mix >= 0.5`: `out = gated_wet + in * (4 * (1 - mix)^2)`
   - **Bypassed (`*moduleSwitch != 1`)**:
     - Input injection into pre-delay is muted (`0.0f`).
     - With `Trail = 1`, `s_trail_gain` stays `1.0f` and the tank tail decays naturally over unity dry (`in + gated_wet` when `mix >= 0.5`, or `in + gated_wet * 4 * mix^2` when `mix < 0.5`).
     - With `Trail = 0`, `s_trail_gain` ramps smoothly to `0.0f` at `0.0001f`/sample (`~226.8 ms`).

## Memory & Constants

- **Sample Rate**: `44100.0f` Hz (`1/44100 = 2.267574e-05f`).
- **DTCM (`REVB_RAM`, base `0x20021800`, 756 bytes `0x000..0x2F3`)**:
  - `+0x000`: `s_cleared` flag.
  - `+0x004..+0x054`: Parameter targets/slewed values, `s_trail_gain`, `s_lfo_phase`, pre-delay indices/smoothing.
  - `+0x058..+0x06C`: Output HPF, output LPF, and FDN damping denominator pairs (`a1, a2`).
  - `+0x070..+0x20C`: 8-channel FDN indices, `s_fdn_filt_out[8]`, `s_fdn_mat[8][8]`, `s_fdn_delay_len[8]`, `s_fdn_out[8]`.
  - `+0x210..+0x2F0`: Output HPF/LPF and 8-channel FDN damping numerators (`b0..b2`) and DF-II states (`w[3]`).
- **SDRAM (`REVB_SDRAM`, base `0x80720000`, 376,000 bytes)**:
  - `0x80720000` (`+0x0000`): Pre-delay circular buffer, `14,000` floats (`56,000` B).
  - `0x8072DAC0` (`+0xDAC0`): 8x FDN delay buffers (`8 x 10,000` floats = `320,000` B).
- **Shared `global.c` Tables**:
  - `pow0_5[256]` (embedded at `0x0004AE7C`).
