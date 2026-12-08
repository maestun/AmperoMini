# Trem Jet

**Trem Jet** is a dual-stage stereo flanger-into-tremolo modulation effect (inspired by the classic EHX/analog "jet plane" flanger paired with an amplitude tremolo). A mono input feeds two 180-degree phase-inverted modulated flanger delay lines with feedback saturation, followed by a shared sine-wave amplitude tremolo.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `FX3_MOD[8]` *(primary)* | `TremJet` | 5840 B | `0x00040400` | `0x2001E000` (`FX3_MOD_RAM`) | `0x80800000` *(unused)* | `0x000408F9` | `0x000409C1` |

## Parameters (Knobs)

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Flg Depth` | `knob[0] * (1.0f / 255.0f)` (`0.0..1.0`)<br>Sweep span: `13.0f + depth * 119.0f` (`13..132` samples) | Flanger delay modulation depth (spans `44.1` to `176.1` samples / `1.0..4.0 ms`). |
| `knob[1]` | `Flg Rate` | If `Flg Sync != 1`: `2.2676e-06f + pow1_5[knob[1]] * 0.0002244924f` (`0.1..10.0 Hz`)<br>If `Flg Sync == 1`: 11-entry beat-multiplier table (`0..10` -> `4, 2, 3, 4/3, 1, 1.5, 2/3, 0.5, 0.75, 1/3, 0.25`) | Flanger LFO frequency (free-running Hz or tap-tempo beat division). |
| `knob[2]` | `Feedback` | `knob[2] * (1.0f / 255.0f)` (`0.0..1.0`) | Positive feedback gain from each flanger delay output back into its delay input. |
| `knob[3]` | `Trm Depth` | `knob[3] * (1.0f / 255.0f)` (`0.0..1.0`) | Tremolo amplitude modulation depth (`0` = bypass tremolo, `1` = full `0..100%` AM). |
| `knob[4]` | `Trm Rate` | Same curve/sync table as `Flg Rate` using `knob[4]` and `knob[6]` | Tremolo LFO frequency (`0.1..10.0 Hz` or tap-tempo subdivision). |
| `knob[5]` | `Flg Sync` | Integer `0` or `1` | Tap-tempo sync toggle for the flanger LFO. |
| `knob[6]` | `Trm Sync` | Integer `0` or `1` | Tap-tempo sync toggle for the tremolo LFO. |

## DSP Signal Flow & Algorithm

```text
                                 ┌──► [Delay L (200) ◄── fb × clip(±1.7)] ──► × 0.7 ──┐
data[i] (L Input) ──┬────────────┤      ▲ delay = 44.1 + span * LFO_Flg(+)            ├──► (+) ──► Tremolo AM ──► data[i]   (L)
                    │            └──► [Delay R (200) ◄── fb × clip(±1.7)] ──► × 0.7 ──┼──► (+) ──► Tremolo AM ──► data[i+1] (R)
                    │                   ▲ delay = 44.1 + span * LFO_Flg(-)            ▲              ▲
                    └──► × 0.8 ───────────────────────────────────────────────────────┘              └── LFO_Trm (unipolar)
```

### Stage-by-Stage Breakdown

1. **Dual Independent LFOs & Parameter Slewing**
   - Flanger and tremolo each compute an independent target LFO frequency (cycles/sample):
     - Free-running (`Sync != 1`): `2.2676e-06f + pow1_5[rate] * 0.0002244924f` (`0.1..10.0 Hz` at `44.1 kHz`).
     - Synced (`Sync == 1`): `1.0f / (*tapTempo * 44.1f * beatMult)` using the 11-entry beat-multiplier table.
   - Five active parameters (`Flg Depth`, `Flg Freq`, `Feedback`, `Trm Depth`, `Trm Freq`) are slewed per sample using a per-block linear step `(target - current) * 0.00022676f`.
   - Flanger uses anti-phase sine LFOs (`+sin` for L, `-sin` for R) converted to unipolar `[0, 1]`; tremolo uses a single shared unipolar sine LFO `(sin + 1) * 0.5`.
2. **Stereo Flanger Delay Lines with Feedback Clipping**
   - Each channel sums the mono input `data[i]` with `s_flgPrevOut[ch] * Feedback` and hard-clips to `[-1.7f, +1.7f]` to keep high-feedback jet resonance bounded.
   - Delays span `44.1f` (`1.0 ms`) plus `(13.0f + FlgDepth * 119.0f) * flgLfo` (`0.30..2.99 ms` sweep, up to `176.1` samples / `3.99 ms`), read from two 200-sample DTCM circular buffers with linear fractional interpolation.
   - Wet/dry mix is computed in double precision (`0.7 * flgOut + 0.8 * inL`) and converted back to `float`.
3. **Tremolo Amplitude Modulation & Bypass**
   - Applies linear dry/AM blend to both stereo flanger outputs:
     $$\text{out}_{L,R} = \text{flgMix}_{L,R} \cdot \left((1 - \text{TrmDepth}) + \text{TrmDepth} \cdot \text{LFO}_{\text{Trm}}\right)$$
   - Writes `data[i]` and `data[i + 1]`. When `*moduleSwitch == 0`, the per-sample loop body is skipped (audio passes through unmodified; `bypassType` is ignored).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (interleaved stereo float frames, stepped by `i += 2`).
- **DTCM State (`FX3_MOD_RAM` @ `0x2001E000`, 1696 bytes)**:
  - `+0x000..+0x04C`: LFO sample counters (`s_flgLfoIdx`, `s_trmLfoIdx`), slewed LFO frequencies, previous flanger outputs (`s_flgPrevOutL/R`), and knob/slewed parameter states.
  - `+0x050..+0x05C`: circular delay write/read indices (`s_writeIdx[2]`, `s_readIdx[2]`).
  - `+0x060..+0x37F`: `s_delayBufL[200]` (800 bytes).
  - `+0x380..+0x69F`: `s_delayBufR[200]` (800 bytes).
- **SDRAM Buffers**: None (SDRAM region unused).
- **Key Numeric Constants**:
  - `kInv255 = 0.003921569f` (`PLUGIN+0x1624`)
  - LFO rate bounds: `2.2676e-06f` + `pow1_5[rate] * 0.0002244924f`; slew factor `0.00022676f`
  - Flanger delay base: `44.1f` samples; sweep span: `13.0f + depth * 119.0f` samples; feedback clip: `±1.7f`; buffer size: `200` samples
  - Flanger wet/dry gains: `0.7` (wet, `double`) and `0.8f` (dry)
- **Shared `global.c` Tables**: `pow1_5[256]` (`0x00041624`).

## Source Code

Decompiled C99 implementation: [Trem_Jet.c](../../../Components/Effects/Decompiled/FX3_MOD/Trem_Jet.c)
