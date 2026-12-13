# 90 Phaser

**90 Phaser** is a classic 4-stage allpass phaser modeled after the MXR Phase 90, extended with **stereo anti-phase LFO modulation** (`+sin` on the left channel, `-sin` on the right channel) and optional tap-tempo sync. It takes the mono left input, feeds it through two parallel 4-stage 1st-order allpass cascades with internal negative feedback from stage 4 back into stage 2, and sums each wet allpass output equally with the dry signal.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[12]` *(primary)* | `Phaser90` | 3704 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | — | `0x000408A9` | `0x0004093D` |
| `FX1[46]` | `Phaser90` | 3704 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | — | `0x00023CA9` | `0x00023D3D` |
| `FX2_DRV[46]` | `Phaser90` | 3704 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | — | `0x0002A0A9` | `0x0002A13D` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Rate` | **Sync = 0**: `freqTarget = 2.2676e-06f + pow1_5[knob[0]] * 0.0002244924f` cycles/sample (`0.1 Hz` to `10.0 Hz` at `44.1 kHz`).<br>**Sync = 1**: integer division index `0..10` selecting multiplier `mult ∈ {4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25}` (`default 1.0`), `freqTarget = 1.0f / (*tapTempo * 44.1f * mult)`. | Controls the LFO sweep rate (free-running in Hz or tempo-synced relative to `*tapTempo` in ms). |
| `knob[1]` | `Sync` | Integer `0` (Free) or `1` (Tempo Sync). | Switches `Rate` between free-running `pow1_5` frequency scaling and tap-tempo beat-division sync. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬───────────────────────────►(+)─► data[i] (L)
             │                             ▲
             └─►[AP0_L]─►(+)─►[AP1_L]─►[AP2_L]─►[AP3_L]─┐
                          ▲  (-0.44 × prev)             │
                          └─────────────────────────────┘
             │
             └─►[AP0_R]─►(+)─►[AP1_R]─►[AP2_R]─►[AP3_R]─┐
                          ▲  (-0.44 × prev)             │
                          └─────────────────────────────┘
             │                                          │
             └─────────────────────────────────────────►(+)─► data[i+1] (R)

LFO (+sin for L, -sin for R) ──► c_L, c_R ∈ [0.089684, 0.261032] ──► Allpass α = (c - k)/(c + k)
```

### Stage-by-Stage Breakdown

1. **LFO Rate Slewing & Sine Oscillator**
   - Target normalized frequency `s_freqTarget` (cycles/sample) is slewed per sample toward the target using step `(s_freqTarget - s_freqCur) * 0.00022676f` (`≈ 10 / 44100`).
   - Phase is tracked via integer sample counter `s_lfoCounter`:
     $$\text{lfo} = \sin\!\left(2\pi \cdot s\_\text{freqCur} \cdot s\_\text{lfoCounter}\right)$$
   - `s_lfoCounter` increments each sample and resets to `0` when `(float)s_lfoCounter >= 1.0f / s_freqCur`.
2. **Stereo Anti-Phase Sweep Law**
   - Unipolar sweep parameters for Left (`+lfo`) and Right (`-lfo`) are computed as:
     $$c_L = 0.089684 + 0.171348 \cdot \frac{1 + \text{lfo}}{2}, \qquad c_R = 0.089684 + 0.171348 \cdot \frac{1 - \text{lfo}}{2}$$
   - Each channel updates its shared 1st-order allpass coefficients with constant $k = 0.01030715$:
     $$b_0 = c - k,\quad b_1 = -(c + k),\quad a_0 = c + k,\quad a_1 = k - c$$
   - This realizes the 1st-order allpass transfer function:
     $$H(z) = \frac{\alpha - z^{-1}}{1 - \alpha z^{-1}}, \qquad \alpha = \frac{c - k}{c + k}$$
     which sweeps each allpass corner frequency between approximately `554 Hz` ($c = 0.261032$) and `1602 Hz` ($c = 0.089684$).
3. **4-Stage Allpass Cascade with Internal Feedback**
   - For each channel independently (both fed by mono `data[i]`):
     - Stage 0 filters the dry input: `ap0 = AP0(inL)`.
     - Previous sample's stage-3 output is subtracted as negative feedback (`-0.44f * stages[3].y`) before stage 1: `fbIn = ap0 - 0.44f * stages[3].y`.
     - Stages 1, 2, and 3 process `fbIn` in series to produce `ap3`.
   - Output sums dry + wet equally: `out = ap3 + inL`, producing two swept frequency notches per channel in wide stereo (`180°` out-of-phase L/R sweep).
4. **Mono-to-Stereo & Bypass Behavior**
   - Only `data[i]` (left channel) is read; `data[i + 1]` (right channel) is ignored as input and overwritten with the right-channel phaser output.
   - **Bypass (`*moduleSwitch == 0`)**: Sample processing is skipped, leaving `data[i]` and `data[i + 1]` untouched without clearing allpass states or resetting `s_lfoCounter`. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 188 bytes / 47 words)**:
  - `+0x00..+0x18`: `s_lfoCounter`, `s_freqTarget`, `s_freqCur`, `s_rateRaw`, `s_rateInit`, `s_syncRaw`, `s_syncInit`
  - `+0x1C..+0x28`: Left allpass coefficients (`b0, b1, a0, a1`)
  - `+0x2C..+0x68`: Left 4-stage allpass state (`4 × {x, xPrev, y, yPrev}`)
  - `+0x6C..+0x78`: Right allpass coefficients (`b0, b1, a0, a1`)
  - `+0x7C..+0xB8`: Right 4-stage allpass state (`4 × {x, xPrev, y, yPrev}`)
- **SDRAM Buffers**: None.
- **Key Numeric Constants**:
  - `PHASER90_ALLPASS_K = 0.01030715f`, `PHASER90_SWEEP_MIN = 0.089684f`, `PHASER90_SWEEP_SPAN = 0.171348f`
  - `PHASER90_FEEDBACK = 0.44f`
  - `PHASER90_SLEW_STEP = 0.00022676f` (`≈ 10 / 44100`)
  - Free-rate range constants: `2.2676e-06f` (`0.1 Hz / 44100 Hz`), `0.0002244924f` (`9.9 Hz / 44100 Hz`)
  - Tempo sync scale: `44.1f` samples/ms (`44100 Hz / 1000`)
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (originally embedded at `0x00040D70`)

## Source Code

Decompiled C99 implementation: [90_Phaser.c](../../../Components/Effects/Decompiled/FX3_MOD/90_Phaser.c)
