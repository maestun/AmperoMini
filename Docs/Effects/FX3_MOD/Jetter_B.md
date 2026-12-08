# Jetter B

**Jetter B** is a bass-voiced variant of the **Jetter N** negative-feedback stereo flanger. It shares the exact dual anti-phase LFO-modulated delay topology and negative feedback (`-Feedback`) engine of **Jetter N**, and adds a fixed stereo `80 Hz` (`+1 dB`) RBJ peaking EQ biquad stage at the output to preserve low-end weight and punch for bass instruments.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[6]` *(primary)* | `JetterB` | 4004 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000408F9` | `0x00040A0D` |
| `FX1[43]` | `JetterB` | 4004 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023CF9` | `0x00023E0D` |
| `FX2_DRV[43]` | `JetterB` | 4004 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A0F9` | `0x0002A20D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `d = knob[0] / 255.0f` (`0.0..1.0`), smoothed per block (`step = (target - cur) * 0.00022676f`)<br>`modSpan = 13.0f + 119.0f * d` (`13..132` samples) | LFO modulation sweep width (`~0.29 ms` to `~2.99 ms` peak-to-peak excursion). |
| `knob[1]` | `Rate` | When `Sync == 0`:<br>`rate = 2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` cycles/sample (`~0.10..10.0 Hz`)<br>When `Sync == 1`:<br>Selects tap-tempo multiplier `mult` (`0..10`: `4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`, default `1.0`)<br>`rate = 1.0f / (tapTempo * 44.1f * mult)` | LFO oscillation frequency (free-running via `pow1_5[256]` or subdivided from `*tapTempo` ms). |
| `knob[2]` | `Pre Delay` | `p = knob[2] / 255.0f` (`0.0..1.0`), smoothed per block<br>`baseDelay = 5.0f + 105.0f * p` (`5..110` samples) | Minimum base delay offset (`~0.11 ms` to `~2.49 ms`). |
| `knob[3]` | `Feedback` | `fb = knob[3] / 255.0f` (`0.0..1.0`), smoothed per block | Negative feedback regeneration gain (`-prevWet * fb`) fed back into each delay line. |
| `knob[4]` | `Sync` | Integer mode (`(int32_t)(float)knob[4] == 1` enables tap sync) | Toggles free-running `Rate` (`0`) vs. tap-tempo beat-synced LFO (`1`). |

## DSP Signal Flow & Algorithm

```text
                       ┌──► (-) ──► Clip[-1.7, 1.7] ──► Delay L (250 samp, frac) ──┬──► × 0.7 ──► (+) ──► 80 Hz PEQ (+1 dB) L ──► data[i]   (L)
                       │     ▲                                                    │               ▲
data[i] (L Input) ─────┤     └──────────────────── × (-Feedback) ◄────────────────┘               │
                       │                                                                          ├── × 0.8 Dry
                       │     ┌──────────────────── × (-Feedback) ◄────────────────┐               ▼
                       └──► (-) ──► Clip[-1.7, 1.7] ──► Delay R (250 samp, frac) ──┴──► × 0.7 ──► (+) ──► 80 Hz PEQ (+1 dB) R ──► data[i+1] (R)
                             ▲
                             └─── LFO L = sin(2π·rate·n), LFO R = -LFO L (180° out of phase)
```

### Stage-by-Stage Breakdown

1. **Flanger Engine (Identical to Jetter N)**
   - Normalizes knobs, computes free-running (`pow1_5[knob[1]]`) or tap-tempo synced LFO rate, smooths parameters by `(target - cur) * 0.00022676f` per sample, and drives dual 250-sample circular delay buffers with anti-phase sine LFOs (`lfoL = -lfoR`) and negative feedback hard-clipped to `[-1.7f, +1.7f]`.
2. **Dry/Wet Mix**
   - Forms the stereo pre-EQ flanger output `mixL = 0.8f * inL + 0.7f * wetL` and `mixR = 0.8f * inL + 0.7f * wetR`.
3. **Output 80 Hz Bass Peaking EQ Biquad (`L/R`)**
   - Each channel passes through a fixed normalized (`a0 = 1.0`) Direct Form I 2nd-order peaking EQ initialized in `Jetter_B_init`:
     - $b = [1.002918,\; -1.977333,\; 0.9745433]$
     - $a = [1.0,\; -1.977333,\; 0.9774613]$
   - Corresponds to an RBJ peaking boost centered at `~80 Hz` ($\cos\omega_0 \approx 0.999935$) with `~+1.0 dB` gain ($A \approx 1.122$), reinforcing bass fundamentals against comb-filter cancellation.
4. **Bypass Behavior**
   - When `*moduleSwitch == 0`, per-sample DSP is skipped and audio passes through unmodified (`bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 2144 bytes)**:
  - `+0x00..+0x48`: LFO sample counter, smoothed/target parameters, previous wet outputs (`L/R`), circular write/read indices (`L/R`).
  - `+0x4C..+0x53`: `s_peqA[2]` (`a1`, `a2` coefficients).
  - `+0x54..+0x43B`: `delayBufL[250]` (1000 bytes).
  - `+0x43C..+0x823`: `delayBufR[250]` (1000 bytes).
  - `+0x824..+0x85F`: `s_peqB[3]` and Direct Form I filter state (`s_peqXL[3]`, `s_peqYL[3]`, `s_peqXR[3]`, `s_peqYR[3]`).
- **SDRAM Buffers**: None (`0x80800000` unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0xF04`)
  - Rate range: `2.2676e-06f` base + `0.0002244924f * pow1_5[knob[1]]`; smoothing factor `0.00022676f`
  - Delay geometry: base `5.0f + 105.0f * preDelay`, span `13.0f + 119.0f * depth`, buffer length `250`
  - Feedback clamp: `[-1.7f, +1.7f]`; dry/wet mix gains: `0.8f` dry, `0.7f` wet
  - Output PEQ (`~80 Hz, +1 dB`): `b0=1.002918f, b1=-1.977333f, b2=0.9745433f, a1=-1.977333f, a2=0.9774613f`
- **Shared `global.c` Tables**: `pow1_5[256]` (referenced at `0x00040F04`).

## Source Code

Decompiled C99 implementation: [Jetter_B.c](../../../Components/Effects/Decompiled/FX3_MOD/Jetter_B.c)
