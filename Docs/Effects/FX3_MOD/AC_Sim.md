# AC Sim

**AC Sim** is an acoustic guitar simulator effect designed to transform an electric guitar pickup signal into the multi-resonant acoustic body and top-plate response of an acoustic guitar. It employs a parallel multi-band IIR filter bank with four selectable acoustic voicings (`Mode 0..3`), a clickless 2000-sample crossfade engine on mode changes, and custom 256-entry taper curves for `Body`, `Top`, and `Volume`.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[18]` *(primary)* | `AcSim` | 7460 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x00040559` | `0x000407AD` |
| `FX1[7]` | `AcSim` | 7460 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023959` | `0x00023BAD` |
| `FX2_DRV[23]` | `AcSim` | 7460 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x00029D59` | `0x00029FAD` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Body` | `kBodyTable[knob[0]]` (`0.05..0.599`, plugin-local table @ `PLUGIN+0x1858`), slewed at `±0.0005 / sample`<br>Body gain: `9.999e-05f + 0.9999f * curBody` | Controls the level of the three parallel low/mid acoustic body formant resonators (`Branch 2 + Branch 4 + Branch 5`). |
| `knob[1]` | `Top` | `kTopTable[knob[1]]` (`0.0..1.0`, plugin-local table @ `PLUGIN+0x1458`), slewed at `±0.0005 / sample`<br>Top HF gain: `0.292304f + 0.88462f * curTop` (Modes 0..2) or `0.1f + 1.076924f * curTop` (Mode 3)<br>Mid presence gain: `(1.0f - 0.8f * curTop) * 1.315328f` | Cross-balances high-frequency acoustic top-plate sparkle (`pre1 -> pre2 -> topShape`) against the mid-range presence band (`Branch 1`). |
| `knob[2]` | `Volume` | `kVolTable[knob[2]]` (`0.0..0.8`, plugin-local table @ `PLUGIN+0x1058`, zero for indices `0..4`) | Master output level multiplier applied to the summed top and body paths. |
| `knob[3]` | `Mode` | Integer mode `0..3` (`AC_Sim_init` maps `0->0, 1->1, 2->2, 4->3`; `AC_Sim_process` maps `0..3 -> 0.0f..3.0f`) | Selects between 4 acoustic body/top filter voicings with automatic clickless fade-out/fade-in (`2000` samples each). |

## DSP Signal Flow & Algorithm

```text
                       ┌──► Pre1 (IIR2) ──► Pre2 (IIR3, M2 vs M0/1/3) ──► × TopGain ──► topShape (IIR2) ────┐
                       │                                                                                    │
data[i] ─► Fade Gain ──┼──► Branch 1 (IIR2 BPF, Mode 0..3) ──► × MidGain ──► bodyShape1 (IIR2) ────────────┼──► (+) ──► × Volume ──┬──► data[i]   (L)
                       │                                                                                    │                     └──► data[i+1] (R)
                       └──► Stage A (IIR3 LPF) ──┬──► Stage B (IIR2) ──► Branch 2 (IIR1, M01/M2/M3) ──┐    │
                                                 │                                                    ├──► (+) ──► × BodyGain ──► bodyShape2 (IIR2) ──┘
                                                 ├──► Branch 3 (IIR2, M0/M13/M2) ──► Branch 4 (IIR1) ─┤
                                                 │                                                    │
                                                 └──► Branch 5 BPF (IIR2, M1 vs M023) ──► LPF (IIR1) ─┘
```

### Stage-by-Stage Breakdown

1. **Parameter Slew & Clickless Mode Transition**
   - `Body` and `Top` targets are read via `kBodyTable[knob[0]]` and `kTopTable[knob[1]]` and linearly slewed per sample by `±0.0005f` (~45 ms full-scale at `44.1 kHz`).
   - When `targetMode != curMode`, the input scaling factor `fadeOut` ramps down from `1.0f` to `0.0f` by `0.0005f / sample` (`2000` samples). Once `< 0.0f`, `curMode` switches to `targetMode` and `fadeIn` ramps from `0.0f` back to `1.0f` by `0.0005f / sample`.
2. **Pre-Emphasis High-Pass Top Path (`Pre1 -> Pre2 -> topShape`)**
   - `Pre1` (`s_pre1`, common 2nd-order filter): `b = [-5.361471, 10.72294, -5.361471]`, `a = [1, -0.7898341, 0.3547541]`.
   - `Pre2` (3rd-order filter): Mode 2 uses `b = [0.4971324, -1.491397, 1.491397, -0.4971324]`, `a = [1, -1.565557, 1.082933, -0.3285691]`; Modes 0, 1, 3 use `b = [0.3914735, -1.17442, 1.17442, -0.3914735]`, `a = [1, -1.216605, 0.690605, -0.224578]`.
   - Scaled by `0.292304f + 0.88462f * curTop` (Modes 0..2) or `0.1f + 1.076924f * curTop` (Mode 3), then shaped by `s_topShape` (`b = [-3.089245, 0, 3.089245]`, `a = [1, -0.1678809, -0.05377571]`).
3. **Mid/Top Presence Branch (`Branch 1 -> bodyShape1`)**
   - Mode-specific 2nd-order band-pass resonator (`b1 = 0`, `b2 = -b0`) with mode-tuned pole angle `a1`:
     - Mode 0: `b0 = -0.04790135f`, `a = [1, -1.852043, 0.8902225]`
     - Mode 1: `b0 = -0.0581702f`, `a = [1, -1.870348, 0.889604]`
     - Mode 2: `b0 = -0.05730538f`, `a = [1, -1.816505, 0.890972]`
     - Mode 3: `b0 = -0.03262266f`, `a = [1, -1.769885, 0.8921565]`
   - Scaled inversely with `Top` by `(1.0f - 0.8f * curTop) * 1.315328f`, then filtered by `s_bodyShape1` (`b = [-0.9759852, 0, 0.9759852]`, `a = [1, -0.7397186, -0.1485078]`).
4. **Acoustic Body Resonance Bank (`Stage A` + 3 Parallel Formants -> `bodyShape2`)**
   - `Stage A` (common 3rd-order LPF): `b = 9.37884e-5 * [1, 3, 3, 1]`, `a = [1, -2.716057, 2.449585, -0.732778]`.
   - Feeds three parallel resonant formant paths, each followed by a mode-dependent 1st-order smoothing LPF:
     - **Formant 1**: common `Stage B` (`b0 = -0.02302086f`, `a = [1, -1.973908, 0.9792342]`) -> `Branch 2` 1st-order LPF (shared `0/1`, `2`, `3`).
     - **Formant 2**: `Branch 3` (`0`, shared `1/3`, `2`) -> `Branch 4` 1st-order LPF (shared `0/1`, `2`, `3`).
     - **Formant 3**: `Branch 5 BPF` (`1` vs shared `0/2/3`) -> `Branch 5 LPF` (shared `0/1/2` vs `3`).
   - The three formant outputs are summed, scaled by `9.999e-05f + 0.9999f * curBody`, and passed through `s_bodyShape2` (`b = [-6.973315, 0, 6.973315]`, `a = [1, -0.8351454, -0.1622192]`).
5. **Output Sum, Stereo Handling & Bypass**
   - Sums `topOut + body1Out + body2Out`, multiplies by `kVolTable[knob[2]]`, and writes identical mono-derived output to `data[i]` and `data[i + 1]`.
   - When `*moduleSwitch == 0`, per-sample DSP is skipped and input passes through unmodified (`bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 604 bytes)**:
  - `+0x00..+0x28`: `s_modeFadingOut`, target/slewed `Body`, `Top`, `Vol`, `Mode`, and `fadeOut`/`fadeIn` gains.
  - `+0x2C..+0xAB`: 8 `AcIir1State` delay buffers (4 floats each, 128 bytes).
  - `+0xAC..+0x25B`: 14 `AcIir2State` (6 floats each) and 3 `AcIir3State` (8 floats each) delay buffers (432 bytes).
- **SDRAM Buffers**: None (`0x80800000` unused).
- **Plugin-Local Lookup Tables (`RODATA` in ITCM)**:
  - `kVolTable[256]` @ `PLUGIN+0x1058` (`0x00041458`): `0.0f..0.8f` output volume taper.
  - `kTopTable[256]` @ `PLUGIN+0x1458` (`0x00041858`): `0.0f..1.0f` top presence taper.
  - `kBodyTable[256]` @ `PLUGIN+0x1858` (`0x00041C58`): `0.05f..0.599f` body resonance taper.
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [AC_Sim.c](../../../Components/Effects/Decompiled/FX3_MOD/AC_Sim.c)
