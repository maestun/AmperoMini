# Grand Vibrato

**Grand Vibrato** is a stereo analog-style pitch vibrato effect featuring a multi-stage pre/post-delay IIR filter network, a depth-dependent low-pass tone filter, and a regenerative feedback loop around two anti-phase modulated delay lines (`82–169` samples).

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[10]` *(primary)* | `GrandVibrato` | 6808 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000408F9` | `0x00040B99` |
| `FX1[45]` | `GrandVibrato` | 6808 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023CF9` | `0x00023F99` |
| `FX2_DRV[45]` | `GrandVibrato` | 6808 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A0F9` | `0x0002A399` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `0.1f + (knob[0] * (1.0f / 255.0f)) * 0.9f` (`0.1..1.0`)<br>Slewed per block by `±0.001f` | Modulates delay sweep (`82.0` to `82.0 + 87.0 * depth` samples), feedback gain (`0.5 + 0.3 * depth`), and Filter 2 cutoff. |
| `knob[1]` | `Rate` | If `Sync != 1`: `2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` (`0.1..10.0 Hz`)<br>If `Sync == 1`: 11-entry beat-multiplier table (`0..10` -> `4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`) | LFO modulation frequency (free-running Hz or tap-tempo beat division). Slewed per sample by `(target - cur) * 0.00022676f`. |
| `knob[2]` | `Volume` | `knob[2] * (1.0f / 255.0f)` (`0.0..1.0`)<br>Slewed per sample by `(target - cur) * 0.00022676f` | Input-side linear level control (`in * 0.3f * curVol`) scaling both wet and parallel dry paths. |
| `knob[3]` | `Sync` | Integer `0` or `1` | Tap-tempo sync switch (`1` locks LFO period to `*tapTempo * 44.1f * beatMult` samples). |

## DSP Signal Flow & Algorithm

```text
                                ┌──► (+) ──► IIR3(3rd) ──► Delay L (300, +sin) ──► IIR2(1st, depth) ──► IIR4(4th) ──┬──► × 0.68 ──► (+) ──► data[i]   (L)
                                │     ▲                                                                               │              ▲
data[i] × 0.3 × Vol ──► IIR1 ───┼─────┼───────────────────────────────────────────────────────────────────────────────┼──► × 0.0666 ─┤
                        (1st)   │     └─── × (0.5 + 0.3 * Depth) ◄────────────────────────────────────────────────────┘              │
                                │                                                                                                    │
                                └──► (+) ──► IIR3(3rd) ──► Delay R (300, -sin) ──► IIR2(1st, depth) ──► IIR4(4th) ──┬──► × 0.68 ──► (+) ──► data[i+1] (R)
                                      ▲                                                                               │
                                      └─── × (0.5 + 0.3 * Depth) ◄────────────────────────────────────────────────────┘
```

### Stage-by-Stage Breakdown

1. **LFO, Parameter Slewing & Input Conditioning**
   - `Depth` is scaled to `[0.1f, 1.0f]` and slewed once per block by `±0.001f`. `LFO frequency` and `Volume` advance per sample by `(target - cur) * 0.00022676f`.
   - Mono input `data[i]` is scaled by `0.3f * s_curVol` and passed through **Filter 1** (1st-order high-pass/pre-emphasis: `b = {47.88689f, -47.88208f}`, `a = {1.0f, -0.995187f}`).
2. **Feedback Loop & 3rd-Order Pre-Delay Filtering**
   - Each stereo branch sums `f1Out` with `s_f4Y[ch][0] * (0.5f + 0.3f * curDepth)`.
   - Both branches pass through **Filter 3** (3rd-order Direct Form I IIR: `b = {0.1231729f, 0.1405277f, -0.08846341f, -0.1058182f}`, `a = {1.0f, -1.365546f, 0.7855644f, -0.1978773f}`).
3. **Anti-Phase Modulated Delay Lines**
   - Generates 180-degree out-of-phase unipolar sine LFOs `(±sin + 1.0f) * 0.5f`.
   - Delay lengths equal `80.0f + (float)(2.0 + 0.5 * (double)(174.0f * unipolarLfo * curDepth))` (`82.0..169.0` samples / `1.86..3.83 ms`), linearly interpolated from two 300-sample DTCM circular buffers.
4. **Depth-Dependent LPF, 4th-Order Post-Filter, Mix & Bypass**
   - **Filter 2 (1st-order)** updates its denominator when `s_curDepth != s_targetDepth`: `b = {0.605526f, 0.605526f}`, `a = {curDepth + 2.605526f, -curDepth - 1.394474f}` (unit DC gain).
   - **Filter 4 (4th-order)** filters each channel (`b = {0.0257303f, 0.1029212f, 0.1543818f, 0.1029212f, 0.0257303f}`, `a = {1.0f, -0.09892656f, -0.2396467f, -0.106889f, -0.1428529f}`) and feeds both the output mix (`× 0.68f + f1Out * 0.066666f`) and the regenerative feedback path.
   - When `*moduleSwitch == 0`, the per-sample loop body is skipped (audio passes through unmodified; `bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 2756 bytes)**:
  - `+0x000..+0x03B`: LFO counter, slewed parameters, knob states, and circular delay write/read indices.
  - `+0x03C..+0x08B`: Filter 1 (1st-order mono) and Filter 2 (1st-order stereo) coefficients and histories.
  - `+0x08C..+0x9EB`: `s_delayBufL[300]` (1200 bytes) and `s_delayBufR[300]` (1200 bytes).
  - `+0x9EC..+0xAC3`: Filter 3 (3rd-order stereo) and Filter 4 (4th-order stereo) coefficients and histories.
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0x19B8`)
  - Depth range: `0.1f + norm * 0.9f`; block slew `0.001f`; feedback gain `0.5f + 0.3f * Depth`
  - Delay formula: `80.0f + (float)(2.0 + 0.5 * (double)(174.0f * lfo * Depth))` (`82..169` samples); buffer size `300` samples
  - Input gain `0.3f`; output wet/dry blend `0.68f` wet + `0.066666f` pre-filtered dry
- **Shared `global.c` Tables**: `pow1_5[256]` (`0x000419B8`).

## Source Code

Decompiled C99 implementation: [Grand_Vibrato.c](../../../Components/Effects/Decompiled/FX3_MOD/Grand_Vibrato.c)
