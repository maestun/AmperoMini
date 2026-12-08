# Green Phaser

**Green Phaser** is a stereo 4-stage allpass phaser with **triangle-wave LFO modulation**, 5th-order polynomial sweep shaping, and adjustable modulation **Depth** (inspired by classic green Japanese 4-stage phaser pedals such as the Boss PH-1 / Ibanez PT9 without resonance feedback). It drives two parallel 4-stage 1st-order allpass cascades from the mono left input using opposite-polarity triangle LFO phases (`+tri` on Left, `-tri` on Right) and sums each wet cascade equally with the dry signal.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[13]` *(primary)* | `GreenPhaser` | 4220 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | — | `0x000409D5` | `0x00040A85` |
| `FX1[47]` | `GreenPhaser` | 4220 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | — | `0x00023DD5` | `0x00023E85` |
| `FX2_DRV[47]` | `GreenPhaser` | 4220 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | — | `0x0002A1D5` | `0x0002A285` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `knob[0] / 255.0f` (`0.0..1.0`), slewed per sample by `(target - cur) * 0.00022676f`. | Scales the unipolar triangle LFO sweep excursion prior to 5th-order polynomial shaping. |
| `knob[1]` | `Rate` | **Sync = 0**: `freqTarget = 2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` cycles/sample (`0.1 Hz` to `10.0 Hz` at `44.1 kHz`).<br>**Sync = 1**: integer division index `0..10` selecting multiplier `mult ∈ {4.0, 2.0, 3.0, 4/3, 1.0, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25}` (`default 1.0`), `freqTarget = 1.0f / (*tapTempo * 44.1f * mult)`. | Controls the triangle LFO sweep rate (free-running in Hz or tempo-synced relative to `*tapTempo` in ms). |
| `knob[2]` | `Sync` | Integer `0` (Free) or `1` (Tempo Sync). | Switches `Rate` between free-running `pow1_5` frequency scaling and tap-tempo beat-division sync. |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─┬──────────────────────────►(+)─► data[i] (L)
             │                            ▲
             ├─►[AP0_L]─►[AP1_L]─►[AP2_L]─►[AP3_L]
             │
             ├─►[AP0_R]─►[AP1_R]─►[AP2_R]─►[AP3_R]
             │                            ▼
             └──────────────────────────►(+)─► data[i+1] (R)

Triangle LFO (+tri for L, -tri for R) ──► Depth & x^5+x Shaper ──► Allpass α = (c - 10)/(c + 10)
```

### Stage-by-Stage Breakdown

1. **Parameter Slewing & Triangle LFO**
   - Both `Depth` and normalized frequency `s_freqTarget` are slewed per sample toward their targets with step `(target - cur) * 0.00022676f` (`≈ 10 / 44100`).
   - Generates a normalized triangle LFO in `[-1.0, +1.0]` using `asin(sin(phase))`:
     $$\text{triLfo} = \frac{2}{\pi} \arcsin\!\left(\sin\!\left(2\pi \cdot s\_\text{freqCur} \cdot s\_\text{lfoCounter}\right)\right)$$
   - `s_lfoCounter` increments per sample and resets to `0` when `(float)s_lfoCounter >= 1.0f / s_freqCur`.
2. **5th-Order Polynomial Sweep Shaper & Allpass Coefficients**
   - For Left (`+triLfo`) and Right (`-triLfo`):
     $$x = \frac{1}{4}\,(1 \pm \text{triLfo}) \cdot s\_\text{depthCur}, \qquad c = 882.0 \cdot \frac{x^5 + x}{4}$$
   - Updates 1st-order allpass coefficients with fixed constant $k = 10.0$:
     $$b_0 = c - 10,\quad b_1 = -(c + 10),\quad a_0 = 10 + c,\quad a_1 = 10 - c$$
     realizing $H(z) = \frac{\alpha - z^{-1}}{1 - \alpha z^{-1}}$ with $\alpha = \frac{c - 10}{c + 10}$.
3. **4-Stage Allpass Cascade & Output Mix**
   - Feeds mono `data[i]` through 4 series allpass stages per channel (no external feedback path), then sums the 4th-stage output equally with the dry input (`out = ap3 + inL`).
4. **Mono-to-Stereo & Bypass Behavior**
   - Only `data[i]` (L) is read; `data[i + 1]` (R) is ignored as input and overwritten with the right-channel phaser output.
   - **Bypass (`*moduleSwitch == 0`)**: Sample processing is skipped, leaving `data[i]` and `data[i + 1]` untouched without clearing allpass delay states or resetting `s_lfoCounter`. `bypassType` is unused.

## Memory & Constants

- **Sample Rate**: `44100 Hz`.
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 196 bytes / 49 words)**:
  - `+0x00..+0x20`: `s_lfoCounter`, `s_freqTarget`, `s_freqCur`, `s_rateRaw`, `s_rateInit`, `s_depthTarget`, `s_depthCur`, `s_syncRaw`, `s_syncInit`
  - `+0x24..+0x30`: Left allpass coefficients (`b0, b1, a0, a1`)
  - `+0x34..+0x70`: Left 4-stage allpass state (`4 × {x, xPrev, y, yPrev}`)
  - `+0x74..+0x80`: Right allpass coefficients (`b0, b1, a0, a1`)
  - `+0x84..+0xC0`: Right 4-stage allpass state (`4 × {x, xPrev, y, yPrev}`)
- **SDRAM Buffers**: None.
- **Key Numeric Constants**:
  - `1/255`: `0.003921569f` (`PLUGIN+0xF68`)
  - `GREEN_PHASER_TWO_OVER_PI = 0.6366197f` (`2/π`)
  - `GREEN_PHASER_ALLPASS_K = 10.0f`, `GREEN_PHASER_SWEEP_SCALE = 882.0f`
  - `GREEN_PHASER_SLEW_STEP = 0.00022676f` (`≈ 10 / 44100`)
  - Free-rate range constants: `2.2676e-06f` (`0.1 Hz / 44100 Hz`), `0.0002244924f` (`9.9 Hz / 44100 Hz`)
  - Tempo sync scale: `44.1f` samples/ms
- **Shared `global.c` Tables**:
  - `pow1_5[256]` (originally embedded at `0x00040F68`)

## Source Code

Decompiled C99 implementation: [Green_Phaser.c](../../../Components/Effects/Decompiled/FX3_MOD/Green_Phaser.c)
