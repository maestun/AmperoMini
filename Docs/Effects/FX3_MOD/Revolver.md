# Revolver

**Revolver** is a stereo 4-stage Uni-Vibe simulation with **asymmetric lamp/photocell LFO shaping**, staggered phase-shifting filter stages, switchable **Chorus / Vibrato** modes, and optional tap-tempo sync. It drives two parallel 4-stage staggered-pole 1st-order filter networks from the mono left input with opposite-phase shaped LFO sweeps, adding `+0.35` feedback and dry mix in Chorus mode or operating 100% wet without feedback in Vibrato mode.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[14]` *(primary)* | `Revolver` | 4448 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | — | `0x00040851` | `0x00040931` |
| `FX1[48]` | `Revolver` | 4448 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | — | `0x00023C51` | `0x00023D31` |
| `FX2_DRV[48]` | `Revolver` | 4448 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | — | `0x0002A051` | `0x0002A131` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `knob[0] / 255.0f` (`0.0..1.0`), slewed per sample by `(target - cur) * 0.00022676f`. | Scales the shaped LFO sweep added to the baseline photocell resistance parameter `0.009761f`. |
| `knob[1]` | `Rate` | **Sync = 0**: `freqTarget = 2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` cycles/sample (`0.1 Hz` to `10.0 Hz` at `44.1 kHz`).<br>**Sync = 1**: integer division index `0..10` selecting multiplier `mult ∈ {4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25}` (`default 1.0`), `freqTarget = 1.0f / (*tapTempo * 44.1f * mult)`. | Controls the LFO sweep rate (free-running in Hz or tempo-synced relative to `*tapTempo` in ms). |
| `knob[2]` | `Volume` | `knob[2] / 255.0f` (`0.0..1.0`), slewed per sample by `(target - cur) * 0.00022676f`. | Master stereo output level multiplier. |
| `knob[3]` | `Mode` | `0` = Chorus, non-zero (`1`) = Vibrato. | In Chorus mode (`0`), enables `+0.35` feedback from Stage 4 to Stage 1 and mixes dry + wet; in Vibrato mode (`!= 0`), disables feedback and outputs 100% wet. |
| `knob[4]` | `Sync` | Integer `0` (Free) or `1` (Tempo Sync). | Switches `Rate` between free-running `pow1_5` frequency scaling and tap-tempo beat-division sync. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬───────────────────────────────[Mode=0: +dry]──────────────────────►(+)─► (× Volume) ─► L
             │                                                                     ▲
             ├─►(+)─►[Stg0_L]─►[Stg1_L]─►[Stg2_L]─►[Stg3_L]─┬──────────────────────┘
             │   ▲                                          │
             │   └────────[Mode=0: +0.35 × prev]────────────┘
             │
             ├─►(+)─►[Stg0_R]─►[Stg1_R]─►[Stg2_R]─►[Stg3_R]─┬──────────────────────┐
             │   ▲                                          │                      ▼
             │   └────────[Mode=0: +0.35 × prev]────────────┘                      │
             │                                                                     ▼
             └───────────────────────────────[Mode=0: +dry]──────────────────────►(+)─► (× Volume) ─► R

Shaped Asymmetric LFO (+0.7 cos for L, -0.7 cos for R) ──► c_L, c_R ──► 4 Staggered Uni-Vibe Stages
```

### Stage-by-Stage Breakdown

1. **Parameter Slewing & Asymmetric Photocell LFO**
   - `Depth`, normalized `Rate` (`s_freqTarget`), and `Volume` are slewed per sample with step `(target - cur) * 0.00022676f` (`≈ 10 / 44100`).
   - Computes $\cos(2\pi \cdot s\_\text{freqCur} \cdot s\_\text{lfoCounter})$ (wrapping `s_lfoCounter` at `1 / s_freqCur`) and passes $x = \pm 0.7 \cos(\theta)$ (Left `+0.7`, Right `-0.7`) through a symmetric odd rational shaper offset by `+0.6`:
     $$a = |x|,\qquad \text{lfo} = 0.6 + \operatorname{sgn}(x)\,\frac{0.8374 a^3 + 0.1297 a^2 + 0.2423 a}{a^3 + 0.7854 a^2 - 0.2664 a + 0.34}$$
     producing an asymmetric bulb-like sweep in `[0.0095, 1.1905]`.
   - Channel modulation parameters: $c_L = 0.009761 + \text{lfo}_L \cdot s\_\text{depthCur}$, $c_R = 0.009761 + \text{lfo}_R \cdot s\_\text{depthCur}$.
2. **Staggered 4-Stage Uni-Vibe Filter Network**
   - Each channel runs 4 cascaded 1st-order stages $y[n] = (b_0 x[n] + b_1 x[n-1] - a_1 y[n-1]) / a_0$ with distinct staggered pole/zero constants modeling the Univox Uni-Vibe's unequal capacitor/resistor network:
     - **Stage 0**: $b_0 = c - 0.001328049$, $b_1 = -c - 0.001328049$, $a_0 = c + 0.002059345$, $a_1 = 0.0009793449 - c$
     - **Stage 1**: $b_0 = c - 9.05488\times 10^{-5}$, $b_1 = -c - 9.05488\times 10^{-5}$, $a_0 = c + 0.0006435917$, $a_1 = -c - 0.0004364083$
     - **Stage 2**: $b_0 = c - 0.04238455$, $b_1 = -c - 0.04238455$, $a_0 = c + 0.04902973$, $a_1 = 0.04794974 - c$
     - **Stage 3**: $b_0 = c - 0.004238456$, $b_1 = -c - 0.004238456$, $a_0 = c + 0.005388973$, $a_1 = 0.004308973 - c$
3. **Chorus vs. Vibrato Mode & Stereo Output**
   - **Chorus (`Mode == 0`)**: Adds `+0.35f * stages[3].y` (previous sample's Stage 3 output) to `inL` at the Stage 0 input, and sums the Stage 3 output with `inL` before multiplying by `Volume`.
   - **Vibrato (`Mode != 0`)**: Feeds `inL` directly into Stage 0 with no feedback, and outputs `stages[3].y * Volume` (100% wet).
4. **Mono-to-Stereo & Bypass Behavior**
   - Only `data[i]` (L) is read; `data[i + 1]` (R) is overwritten with the opposite-phase modulated right channel.
   - **Bypass (`*moduleSwitch == 0`)**: Sample processing is skipped, leaving `data[i]` and `data[i + 1]` untouched without clearing filter states or resetting `s_lfoCounter`. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 308 bytes / 77 words)**:
  - `+0x00..+0x30`: `s_lfoCounter`, `s_freqTarget`, `s_freqCur`, `s_depthTarget`, `s_depthCur`, `s_rateRaw`, `s_rateInit`, `s_volTarget`, `s_volCur`, `s_modeRaw`, `s_modeInit`, `s_syncRaw`, `s_syncInit`
  - `+0x34..+0xB0`: Left 4-stage filter coefficients & state (`4 × 32 B`: `{b0, b1, a0, a1, x, xPrev, y, yPrev}`)
  - `+0xB4..+0x130`: Right 4-stage filter coefficients & state (`4 × 32 B`: `{b0, b1, a0, a1, x, xPrev, y, yPrev}`)
- **SDRAM Buffers**: None.
- **Key Numeric Constants**:
  - `1/255`: `0.003921569f` (`PLUGIN+0x110C`), `REVOLVER_BASE_C = 0.009761f`, `REVOLVER_FEEDBACK = 0.35f`
  - `REVOLVER_SLEW_STEP = 0.00022676f` (`≈ 10 / 44100`)
  - LFO rational shaper constants: `0.7f`, `0.6f`, numerator `{0.8374f, 0.1297f, 0.2423f}`, denominator `{1.0f, 0.7854f, -0.2664f, 0.34f}`
  - Free-rate range constants: `2.2676e-06f` (`0.1 Hz / 44100 Hz`), `0.0002244924f` (`9.9 Hz / 44100 Hz`)
  - Tempo sync scale: `44.1f` samples/ms
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (originally embedded at `0x0004110C`)

## Source Code

Decompiled C99 implementation: [Revolver.c](../../../Components/Effects/Decompiled/FX3_MOD/Revolver.c)
