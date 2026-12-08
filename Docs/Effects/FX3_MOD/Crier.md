# Crier

**Crier** is an LFO-driven auto-wah / resonant band-pass filter effect. It sweeps a 2nd-order resonant band-pass filter between configurable low (`200–500 Hz`) and high (`1000–5000 Hz`) frequency bounds using a triangle LFO with adjustable resonance (`Q` from `1` to `10`), tap-tempo sync, and output gain.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[20]` *(primary)* | `Crier` | 5280 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x00040895` | `0x00040969` |
| `FX1[9]` | `Crier` | 5280 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023C95` | `0x00023D69` |
| `FX2_DRV[25]` | `Crier` | 5280 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A095` | `0x0002A169` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `knob[0] * (1.0f / 255.0f)` (`0.0..1.0`)<br>Slewed by `(target - cur) * 0.00022676f` | Filter sweep depth scaling the excursion above `fLow`. |
| `knob[1]` | `Rate` | If `Sync != 1`: `2.2676e-06f + pow3[knob[1]] * 0.0002244924f`<br>If `Sync == 1`: 11-entry beat-multiplier table (`0..10` -> `4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`) | Triangle LFO rate (or tap-tempo division). Slewed per sample by `(target - cur) * 0.00022676f`. |
| `knob[2]` | `Volume` | `knob[2] * (1.0f / 255.0f)` (`0.0..1.0`)<br>Slewed by `(target - cur) * 0.00022676f` | Linear output level gain applied after the `× 5.0f` BPF makeup gain. |
| `knob[3]` | `Low` | `knob[3] * (1.0f / 255.0f)` -> `fLow = 200.0f + low * 300.0f` | Lower sweep boundary (`200 Hz .. 500 Hz`). |
| `knob[4]` | `Q` | `1.0f + (knob[4] * 9) * (1.0f / 255.0f)` (`1.0..10.0`) | Resonance (`Q`) of the 2nd-order band-pass filter. |
| `knob[5]` | `High` | `knob[5] * (1.0f / 255.0f)` -> `fHigh = 1000.0f + high * 4000.0f` | Upper sweep boundary (`1000 Hz .. 5000 Hz`). |
| `knob[6]` | `Sync` | Integer `0` or `1` | Tap-tempo sync toggle (`1` sets full up-down triangle period to `*tapTempo * 44.1f * beatMult` samples). |

## DSP Signal Flow & Algorithm

```text
data[i] (L Input) ──► Dynamic 2nd-Order Resonant BPF ──► × 5.0 ──► × Volume ──┬──► data[i]   (L)
                                    ▲                                           └──► data[i+1] (R)
                                    │ fc = fLow + (fHigh - fLow) * LFO_tri * Depth
                      Triangle LFO (0..1..0)
```

### Stage-by-Stage Breakdown

1. **Triangle LFO & Tap-Tempo Sync**
   - In free-running mode (`Sync != 1`), `targetFreq` is mapped through `pow3[knob[1]]` as `2.2676e-06f + pow3[rate] * 0.0002244924f` (half-triangle ramp rate `0.1..10.0 / 44100`).
   - In sync mode (`Sync == 1`), `targetFreq = (float)(1.0 / ((double)(*tapTempo * 44.1f * beatMult) * 0.5))` so a complete `0 -> 1 -> 0` triangle cycle equals one synced beat period.
   - `Depth`, `LFO step`, and `Volume` advance per sample using per-block step `(target - cur) * 0.00022676f`.
   - Each sample updates `s_lfoPhase += s_lfoDir * s_curLfoFreq`, reversing direction and clamping at `[0.0f, 1.0f]`.
2. **Dynamic Band-Pass Filter Coefficient Calculation**
   - Computes instantaneous cutoff frequency:
     $$f_{\text{low}} = 200 + 300 \cdot \text{Low}, \qquad f_{\text{high}} = 1000 + 4000 \cdot \text{High}$$
     $$f_c = f_{\text{low}} + (f_{\text{high}} - f_{\text{low}}) \cdot \text{LFO}_{\text{tri}} \cdot \text{Depth}$$
   - Evaluates $\sin(\pi f_c / 44100)$ (`sn`) and computes normalized 2nd-order Direct Form I BPF coefficients:
     $$a_0 = Q(1 + \text{sn}^2) + \text{sn}, \quad b_0 = \frac{\text{sn}}{a_0}, \quad b_1 = 0, \quad b_2 = -b_0$$
     $$a_1 = \frac{2Q(\text{sn}^2 - 1)}{a_0}, \quad a_2 = \frac{Q(1 + \text{sn}^2) - \text{sn}}{a_0}$$
3. **Biquad Filtering, Gain & Stereo Output**
   - Runs Direct Form I difference equation on mono input `data[i]`, scales by `5.0f * s_curVolume`, and writes the identical signal to `data[i]` and `data[i + 1]`.
   - When `*moduleSwitch == 0`, the per-sample loop body is skipped (audio passes through unmodified; `bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 120 bytes)**:
  - `+0x00..+0x44`: LFO state (`s_targetLfoFreq`, `s_curLfoFreq`, `s_lfoDir`, `s_lfoPhase`) and knob/slewed parameters (`Depth`, `Rate`, `Volume`, `Low`, `Q`, `High`, `Sync`).
  - `+0x48..+0x77`: BPF coefficients `s_b[3]`, `s_a[3]` and Direct Form I delay lines `s_x[3]`, `s_y[3]`.
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0x140C`)
  - Cutoff bounds: `fLow = 200.0f + 300.0f * Low`, `fHigh = 1000.0f + 4000.0f * High`
  - Resonance range: `Q = 1.0f .. 10.0f`; post-filter makeup gain: `5.0f`
  - Slew factor: `0.00022676f`; LFO curve bounds: `2.2676e-06f` + `pow3[rate] * 0.0002244924f`
- **Shared `global.c` Tables**: `pow3[256]` (`0x0004140C`).

## Source Code

Decompiled C99 implementation: [Crier.c](../../../Components/Effects/Decompiled/FX3_MOD/Crier.c)
