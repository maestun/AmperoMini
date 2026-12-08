# Recaller

**Recaller** (`Recaller`) is a mono-input, dual-mono-output vintage analog BBD delay modeled after classic bucket-brigade pedals (such as the Electro-Harmonix Deluxe Memory Man / Boss DM-2 topology). It models the full analog signal path: an inverting preamp stage, pre-delay anti-aliasing filters, a 20 ms–4000 ms delay line, a **delay-time-dependent low-pass filter** that darkens the bandwidth as delay time increases (emulating BBD clock-rate scaling), a multi-stage reconstruction and midrange-voicing IIR cascade, and a dedicated low-pass filtered feedback loop with ±1.7 rail clamping.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `DLY[1]` | `Recaller` | 3180 B | `0x00045400` | `0x20020800` | `0x80420000` | `0x000455A5` | `0x0004571D` |

## Parameters (Knobs)

| Index | MCU Name | Range / Scaling Formula | DSP Role |
| --- | --- | --- | --- |
| `knob[0]` | **Mix** | `mix = knob[0] / 255.0f` (`[0.0, 1.0]`), smoothed by `0.00022676f`/sample | Linear wet/dry blend: `((1 - mix) * dryInv + mix * wet) * 0.8` |
| `knob[1]` | **Feedback** | `fb = knob[1] / 255.0f` (`[0.0, 1.0]`), smoothed by `0.00022676f`/sample | Feedback loop gain (`fbBqOut * -2.564103 * fb * 0.35`, effective max ~`-0.8974`) |
| `knob[2]` | **Time** | Sync=0: `delay = clamp(knob[2] * 44.1f, 882, 176400)` samples (20..4000 ms)<br>Sync=1: subdivision index `0..10` applied to `tapTempo[0] * 44.1f` | Delay length AND cutoff modulation for the dynamic BBD clock LPF; smoothed at `0.00022676f`/sample when Sync=0, instant jump when Sync=1 |
| `knob[3]` | **Sync** | `0` = Free (ms), `1` = Tap Tempo Sync | Switches between millisecond Time mode and tap-tempo musical subdivisions |
| `knob[4]` | **Trail** | `0` = Off (clear on bypass), `1` = On (preserve delay tails) | Controls whether repeats ring out when `*moduleSwitch == 0` |

## DSP Signal Flow & Algorithm

```
 dryL ──►[× -2.3404]──┬─────────────────────────────────────────────────────────────────────┐
                      │ (active only)                                                       ▼
                      └─►[× -1.785714]─►(+)─►[Clip ±1.7]─►[× ramp]─►[PreBq LPF]─►[PreLPF1]  │
                                         ▲                                            │     │
                                         │                                            ▼     │
                                    [Clip ±1.7]                                 [SDRAM Delay]
                                         ▲                                      (176400 samp)
                                         │                                            │
                            [× (-2.564103 * 0.35 * fb)]                               ▼
                                         ▲                                  [DynLPF(delayTime)]
                                         │                                            │
                                   [FbBq LPF ~930Hz]                                  ▼
                                         ▲                                     [PostBq1 LPF]
                                         │                                            │
                                         │                                            ▼
                                         │                                      [PostIIR3]
                                         │                                            │
                                         │                                            ▼
                                         │                                   [PostBq2a × 2]
                                         │                                            │
                                         └────────────────────────────────────────────┤
                                                                                      ▼
                                                                                 [× -0.39]
                                                                                      │
                                                                                      ▼
                                                                             [Wet/Dry Mix × 0.8]
                                                                                      │
                                                                                      ▼
                                                                             outL = outR = out
```

### Stage-by-Stage Breakdown

1. **Inverting Input Preamp & Mono Processing**:
   - When active or bypassed with Trail=1, Recaller reads only the Left channel (`data[i]`) and writes identical dual-mono output to both Left and Right (`data[i] = data[i+1] = out`).
   - `dryInv = -(dryL * 2.3404f)`.
   - Active delay input: `delayIn = dryInv * (-1.785714f) + fbState` (total dry drive into delay is `+4.1793 * dryL`).
2. **Pre-Delay Clipping, De-click Ramp & Anti-Aliasing Filters**:
   - Hard-clipped to `[-1.7f, +1.7f]` and scaled by `rampGain` (`0 -> 1` at `0.0005f`/sample).
   - **PreBq LPF (2nd-order, ~2.6 kHz, DC gain ~1.385)**: `b = [0.04583293, 0.09166586, 0.04583293]`, `a = [1, -1.36956215, 0.50196844]`.
   - **PreLPF1 (1st-order, ~3.1 kHz, DC gain ~0.244)**: `b = [0.04515545, 0.04515545]`, `a = [1, -0.62972528]`.
3. **Mono SDRAM Fractional Delay Line**:
   - 176,400-sample circular buffer (`0x80420000`) with linear fractional-sample interpolation.
4. **Delay-Time-Dependent BBD Clock LPF (`dynLpf`)**:
   - Models analog bucket-brigade bandwidth narrowing as clock frequency drops at longer delay times:
     - `normT = (delaySamples - 882.0f) / 175518.0f` (`0.0` at 20 ms, `1.0` at 4000 ms)
     - `a0 = normT + 0.4831297f`, `a1 = -normT - 0.2668703f`, `b0 = b1 = 0.108129643f`
     - `y[n] = (b0*x[n] + b1*x[n-1] - a1*y[n-1]) / a0`
   - Maintains exact unity DC gain (`a0 + a1 = 2 * b0 = 0.216259`) while sweeping its cutoff from ~4.2 kHz (20 ms) down to ~1.1 kHz (4000 ms).
5. **Post-Delay Reconstruction & Analog Voicing Cascade**:
   - **PostBq1**: Identical 2nd-order LPF as `PreBq` (`b = [0.04583293, 0.09166586, 0.04583293]`, `a = [1, -1.36956215, 0.50196844]`).
   - **PostIIR3 (3rd-order IIR)**: `b = [0.09274481, 0.09278170, -0.09267104, -0.09270792]`, `a = [1, -2.61495614, 2.38699150, -0.77188784]`.
   - **PostBq2a & PostBq2b (two identical cascaded biquads, DC-blocking)**: `b = [-2.08249402, 3.75538611, -1.67289197]`, `a = [1, -1.58751702, 0.58803308]`.
   - The output of `PostBq2b` splits into:
     - **Wet bus**: multiplied by `-0.39f`.
     - **Feedback bus**: passed through **FbBq** (~930 Hz 2nd-order LPF, `b = [0.0044, 0.0089, 0.0044]`, `a = [1, -1.7336, 0.7513]`), scaled by `-2.564103f * fbCur * 0.35f` (where `-2.564103 ≈ -1 / 0.39`), and clamped to `[-1.7f, +1.7f]` into `fbState`.
6. **Wet/Dry Mix & Bypass/Trail**:
   - Active: `out = ((1.0f - mixCur) * dryInv + mixCur * wet) * 0.8f` (dual mono).
   - Bypass with Trail=1: runs `recaller_core(fbState, delayCur)` with dry input disconnected from the delay, outputs `(dryInv + mixCur * wet) * 0.8f` (dual mono).
   - Bypass with Trail=0: zeroes `writeIdx`, `readIdx`, `fbState`, `rampGain`, and the 705.6 KB SDRAM delay buffer once (`cleared = 1`), and passes true-stereo `dryL, dryR` straight through.

## Memory & Constants

- **Sample Rate**: `44.1 kHz`.
- **DTCM State (`0x20020800`, 360 bytes)**: flags (`+0x00..+0x02`), delay indices & `fbState` (`+0x04..+0x0C`), smoothed parameters (`+0x10..+0x4C`), and 8 IIR filter state blocks (`+0x50..+0x167`).
- **SDRAM Buffer (`0x80420000`, `0x000AC440` = 705,600 bytes)**: `float delayBuf[176400]` (mono 4.0 s).
- **Embedded `.rodata` Tables (`0x00045F18 .. 0x00045F90`)**: `d255` plus all 7 filter coefficient sets listed above.
- **Shared `global.c` Tables**: None (uses only `d255`).

## Source

Decompiled C99 source: [Recaller.c](../../../Components/Effects/Decompiled/DLY/Recaller.c)
