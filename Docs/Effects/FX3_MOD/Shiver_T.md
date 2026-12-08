# Shiver T

**Shiver T** is an envelope-controlled stereo pitch vibrato effect. It tracks the input signal's amplitude envelope and inversely scales the modulation depth of dual 180-degree out-of-phase delay lines, suppressing pitch wobble on loud transients and letting wide stereo vibrato bloom as notes decay.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[11]` *(primary)* | `ShiverT` | 3676 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000408F9` | `0x0004097D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Sens` | `knob[0] * (1.0f / 255.0f)` (`0.0..1.0`) | Envelope sensitivity. Multiplies `fabsf(inL) * 30.0f`; higher values cause softer input signals to duck the vibrato depth. |
| `knob[1]` | `Rate` | If `Sync != 1`: `f_norm = 2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` (`0.1..10.0 Hz` at `44.1 kHz`)<br>If `Sync == 1`: index into 11-entry beat-multiplier table (`0..10` -> `4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`) | LFO modulation frequency (free-running Hz or tap-tempo subdivision). Slewed per sample by `(target - cur) * 0.00022676f`. |
| `knob[2]` | `Output` | `knob[2] * (1.0f / 255.0f)` (`0.0..1.0`)<br>Slewed per sample by `(target - cur) * 0.00022676f` | Linear output level gain applied to both left and right wet outputs. |
| `knob[3]` | `Sync` | Integer `0` or `1` | Tap-tempo sync switch (`1` locks LFO period to `*tapTempo * 44.1f * beatMult` samples). |

## DSP Signal Flow & Algorithm

```text
                                ┌──► |x| * 30 * Sens ──► Asymmetric Envelope Follower ──► clamp(0..1) ──► (1 - env)
                                │                                                                               │
data[i] (L Input) ──────────────┼──► 250-sample Delay L (delay = 10 + 222 * LFO_L * modDepth) ──► × Output ──► data[i]   (L)
                                │                                                                ▲
                                └──► 250-sample Delay R (delay = 10 + 222 * LFO_R * modDepth) ──► × Output ──► data[i+1] (R)
                                                                       ▲
                                     Rate / Sync / tapTempo ──► Sine LFO (L: +sin, R: -sin)
```

### Stage-by-Stage Breakdown

1. **LFO Rate & Tap-Tempo Sync**
   - When `Sync == 1`, `knob[1]` selects one of 11 tap-tempo beat multipliers (`4.0`, `2.0`, `3.0`, `4/3`, `1.0`, `1.5`, `2/3`, `0.5`, `0.75`, `1/3`, `0.25`, defaulting to `1.0`). The cycle period in samples is `*tapTempo * 44.1f * beatMult`, and target frequency in cycles/sample is `1.0f / periodSamples`.
   - When `Sync != 1`, target frequency in cycles/sample is `2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` (`0.1 Hz` to `10.0 Hz` at `44.1 kHz`).
   - Both LFO frequency and `Output` gain advance smoothly inside the sample loop using a per-block step computed as `(target - current) * 0.00022676f`.
2. **Envelope Follower (Inverse Depth Control)**
   - Computes `targetEnv = fabsf(inL) * 30.0f * Sens`.
   - Linearly slews `s_env` toward `targetEnv` with an attack step of `+0.0002267574f` (`10.0 / 44100`) and a release step of `-0.0001133787f` (`5.0 / 44100`), clamping `s_env` to `targetEnv` on overshoot.
   - Clamps the active envelope to `[0.0f, 1.0f]` (`envClamped`) and computes `modDepth = 1.0f - envClamped`.
3. **Quadrature/Anti-Phase Sine LFO & Modulated Delay Lines**
   - Computes `lfoSin = sinf(s_curLfoFreq * 2 * pi * s_lfoSampleIdx)` and `lfoNeg = -lfoSin`, incrementing `s_lfoSampleIdx` and wrapping to `0` once `(float)s_lfoSampleIdx >= 1.0f / s_curLfoFreq`.
   - Unipolar modulation terms `(lfo + 1.0f) * 0.5f * 222.0f` are scaled by `modDepth` and added to a `10.0f`-sample base offset, yielding modulated delays spanning `10.0..232.0` samples (`0.23..5.26 ms`).
   - Writes the mono input `data[i]` into two 250-sample DTCM circular buffers (`s_delayBufL`, `s_delayBufR`) and reads each with linear fractional interpolation between adjacent integer taps.
4. **Stereo Output & Bypass Behavior**
   - Multiplies each channel's interpolated delay output by `s_curOutput` and writes `data[i]` and `data[i + 1]`.
   - When `*moduleSwitch == 0`, the per-sample loop body is skipped (true audio pass-through; `bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 2060 bytes)**:
  - `+0x000..+0x028`: LFO sample counter, target/slewed LFO frequency, envelope state, and knob states (`Sens`, `Rate`, `Output`, `Sync`).
  - `+0x02C..+0x038`: circular delay write/read indices (`s_writeIdx[2]`, `s_readIdx[2]`).
  - `+0x03C..+0x423`: `s_delayBufL[250]` (1000 bytes).
  - `+0x424..+0x80B`: `s_delayBufR[250]` (1000 bytes).
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0xDD4`)
  - Free-running LFO rate bounds: `2.2676e-06f` (`0.1 Hz / 44100`) + `pow1_5[rate] * 0.0002244924f` (`9.9 Hz / 44100`)
  - Slew factor: `0.00022676f`; Envelope attack/release steps: `0.0002267574f` / `0.0001133787f`; input envelope gain `30.0f`
  - Delay base offset: `10.0f` samples; max sweep span: `222.0f` samples; circular buffer length: `250` samples
- **Shared `global.c` Tables**: `pow1_5[256]` (`0x00040DD4`).

## Source Code

Decompiled C99 implementation: [Shiver_T.c](../../../Components/Effects/Decompiled/FX3_MOD/Shiver_T.c)
