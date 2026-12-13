# Pulser

**Pulser** is a stereo rotary-speaker / Doppler vibrato modulation effect with fixed pre- and post-modulation spectral shaping. It conditions the mono input through two cascaded 2nd-order IIR filters, splits it into two 180-degree out-of-phase modulated delay lines (`20–89` samples), and passes the stereo outputs through a matched 4th-order + 2nd-order + 3rd-order IIR cabinet EQ cascade.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[9]` *(primary)* | `Pulser` | 4928 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000408F9` | `0x00040BE1` |
| `FX1[44]` | `Pulser` | 4928 B | `0x00023800` | `0x20016C00` (`FX1_RAM`) | `0x80780000` *(unused)* | `0x00023CF9` | `0x00023FE1` |
| `FX2_DRV[44]` | `Pulser` | 4928 B | `0x00029C00` | `0x20019000` (`FX2_RAM`) | `0x803E0000` *(unused)* | `0x0002A0F9` | `0x0002A3E1` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Depth` | `knob[0] * (1.0f / 255.0f)` (`0.0..1.0`)<br>Slewed by `(target - cur) * 0.00022676f` | Delay modulation depth (`delay = 20.0f + 69.0f * LFO * Depth`, spanning `0.45..2.02 ms`). |
| `knob[1]` | `Rate` | If `Sync != 1`: `2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` (`0.1..10.0 Hz`)<br>If `Sync == 1`: 11-entry beat-multiplier table (`0..10` -> `4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`) | LFO modulation frequency (free-running Hz or tap-tempo beat division). Slewed by `(target - cur) * 0.00022676f`. |
| `knob[2]` | `Sync` | Integer `0` or `1` | Tap-tempo sync switch (`1` locks LFO period to `*tapTempo * 44.1f * beatMult` samples). |

## DSP Signal Flow & Algorithm

```text
                                                ┌──► Delay L (100, +sin) ──► IIR3(4th) ──► IIR4(2nd) ──► IIR5(3rd) ──► data[i]   (L)
data[i] (L Input) ──► IIR1(2nd) ──► IIR2(2nd) ──┤
                                                └──► Delay R (100, -sin) ──► IIR3(4th) ──► IIR4(2nd) ──► IIR5(3rd) ──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **LFO Rate, Tap-Tempo Sync & Slewing**
   - Computes target LFO frequency in cycles/sample: `2.2676e-06f + pow1_5[rate] * 0.0002244924f` (`0.1..10.0 Hz`) when `Sync != 1`, or `1.0f / (*tapTempo * 44.1f * beatMult)` when `Sync == 1`.
   - Advances `s_curDepth` and `s_curLfoFreq` per sample by `(target - cur) * 0.00022676f`.
   - Generates anti-phase unipolar sine LFOs `(sin + 1) * 0.5` and `(-sin + 1) * 0.5`, resetting `s_lfoIdx` to `0` when `(float)s_lfoIdx >= 1.0f / s_curLfoFreq`.
2. **Pre-Delay Mono IIR Cascade**
   - **Filter 1 (2nd-order Direct Form I)**:
     - `b = {-5.389611f, -0.3199824f, 5.069628f}`, `a = {1.0f, 0.1230826f, -0.4831178f}`.
   - **Filter 2 (2nd-order Direct Form I)**:
     - `b = {0.690354f, 1.380708f, 0.690354f}`, `a = {1.0f, 0.8758876f, 0.8855283f}`.
3. **Anti-Phase Modulated Delay Lines**
   - Feeds the pre-filtered mono signal into two 100-sample DTCM circular buffers (`s_delayBufL`, `s_delayBufR`).
   - Modulated delays equal `20.0f + 69.0f * unipolarLfo * Depth` (`20.0..89.0` samples, linear fractional interpolation between adjacent taps).
4. **Post-Delay Stereo Cabinet EQ Cascade & Bypass**
   - Each delayed channel passes independently through three fixed Direct Form I IIR filters:
     - **Filter 3 (4th-order)**: `b = {0.1167112f, 0.2334224f, 0.0f, -0.2334224f, -0.1167112f}`, `a = {1.0f, -1.247839f, 0.6399807f, -0.5399928f, 0.1492166f}`.
     - **Filter 4 (2nd-order)**: `b = {0.5103133f, 1.020627f, 0.5103133f}`, `a = {1.0f, 0.40133f, 0.639923f}`.
     - **Filter 5 (3rd-order)**: `b = {-0.1931397f, 0.137938f, 0.1931397f, -0.137938f}`, `a = {1.0f, -0.9852522f, -0.909152f, 0.8949369f}`.
   - Writes `data[i]` and `data[i + 1]`. When `*moduleSwitch == 0`, the per-sample loop body is skipped (audio passes through unmodified; `bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 1236 bytes)**:
  - `+0x000..+0x020`: LFO counter, slewed frequency/depth, and knob states (`Depth`, `Rate`, `Sync`).
  - `+0x024..+0x030`: circular delay write/read indices (`s_writeIdx[2]`, `s_readIdx[2]`).
  - `+0x034..+0x353`: `s_delayBufL[100]` (400 bytes) and `s_delayBufR[100]` (400 bytes).
  - `+0x354..+0x4D3`: fixed coefficients and Direct Form I delay lines for pre-delay Filters 1–2 and post-delay stereo Filters 3–5.
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0x12C0`)
  - LFO rate bounds: `2.2676e-06f` + `pow1_5[rate] * 0.0002244924f`; slew factor `0.00022676f`
  - Delay base offset: `20.0f` samples; sweep span: `69.0f` samples; circular buffer length: `100` samples
- **Shared `global.c` Tables**: `pow1_5[256]` (`0x000412C0`).

## Source Code

Decompiled C99 implementation: [Pulser.c](../../../Components/Effects/Decompiled/FX3_MOD/Pulser.c)
