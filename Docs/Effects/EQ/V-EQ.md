# V-EQ

5-band graphic equalizer modeled after the classic **Mesa/Boogie Mark-series ("V-curve") 5-band graphic EQ** (`80 Hz`, `240 Hz`, `750 Hz`, `2.2 kHz`, `6.6 kHz`). Rather than using symmetric constant-Q filters at the nominal slider labels, V-EQ replicates the measured analog inductor/gyrator behavior of the hardware EQ: asymmetric boost/cut dB ranges per band, wide low-end shaping (`31 Hz`, `Q = 0.216`), and **slider-dependent center-frequency and Q drift** on the `750 Hz`, `2.2 kHz`, and `6.6 kHz` bands. Unlike the other EQ modules, V-EQ has **no output volume control** and outputs at unity gain (`1.0×`).

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
|---|---|---|---|---|---|---|---|
| `EQ[6]` | `VEQ` | 8496 B | `0x0003B800` | `0x2001D800` | None | `0x0003C485` | `0x0003C571` |

## Parameters (Knobs)

All five knobs are normalized to $k = \text{knob}[b] / 255.0 \in [0, 1]$ (`0.00392156886f`).

| Knob | MCU Parameter | Gain Formula (dB) | Center Frequency `fc` | Band `Q` (`2Q`) | DSP Role |
|---|---|---|---|---|---|
| `knob[0]` | `80Hz` | `-15.0f + 30.0f * k` (`−15` to `+15 dB`) | Fixed `31.0 Hz` (`w0 = 0.004416752`) | Fixed `0.216` (`2Q = 0.432`) | Stage 0 broad low-end peaking biquad |
| `knob[1]` | `240Hz` | `-8.0f + 18.0f * k` (`−8` to `+10 dB`) | Fixed `370.0 Hz` (`w0 = 0.05271607`) | Fixed `0.712` (`2Q = 1.424`) | Stage 1 low-mid peaking biquad |
| `knob[2]` | `750Hz` | `-10.0f + 20.0f * k` (`−10` to `+10 dB`) | `664.0f + 49.0f * k` (`664..713 Hz`) | `0.727 - 0.245 * k` (`0.727..0.482`) | Stage 2 dynamic-fc/Q mid-scoop peaking biquad |
| `knob[3]` | `2.2kHz` | `-8.0f + 16.0f * k` (`−8` to `+8 dB`) | `1446.0f + 318.0f * k` (`1446..1764 Hz`) | Fixed `0.442` (`2Q = 0.884`) | Stage 3 dynamic-fc upper-mid peaking biquad |
| `knob[4]` | `6.6kHz` | `-10.0f + 20.0f * k` (`−10` to `+10 dB`) | `5849.0f + 352.0f * k` (`5849..6201 Hz`) | `0.923 - 0.241 * k` (`0.923..0.682`) | Stage 4 dynamic-fc/Q treble peaking biquad |

## DSP Signal Flow & Algorithm

```text
data[i] (L) ─► [Stage 0: 31Hz] ─► [Stage 1: 370Hz] ─► [Stage 2: 664..713Hz]
                                                               │
                    ┌──────────────────────────────────────────┘
                    ▼
           [Stage 3: 1446..1764Hz] ─► [Stage 4: 5849..6201Hz]
                                                │
                                                ├──► data[i]   (L)
                                                └──► data[i+1] (R)
```

### Stage-by-Stage Breakdown

1. **Parameter Normalization (`0x0003C582..0x0003C5E5`)**
   - Multiplies `knob[0..4]` by `1.0f / 255.0f` (`0.00392156886f`) and stores into `s_band[0..4].cur`.

2. **Lazy RBJ Peaking EQ Coefficient Updates (`0x0003C628..0x0003CA1F`, `sub_0003D000`, `CD1C`, `CEE8`, `CC44`, `CDD0`)**
   - Recomputed whenever `s_band[b].prev != s_band[b].cur` (and for all 5 bands during `init`).
   - Standard RBJ peaking coefficients for each stage:
     $$A = 10^{\text{gain\_dB}/40}, \quad \alpha = \frac{\sin\omega_0}{2Q}$$
     $$b_0 = 1 + \alpha A, \quad b_1 = -2\cos\omega_0, \quad b_2 = 1 - \alpha A$$
     $$a_0 = 1 + \frac{\alpha}{A}, \quad a_1 = -2\cos\omega_0, \quad a_2 = 1 - \frac{\alpha}{A}$$
   - On bands 2 and 4, `Q` is computed in IEEE-754 double precision via software FP helpers (`__aeabi_f2d`, `__aeabi_dmul`, `__aeabi_drsub`, `__aeabi_d2f`) from the original C expression `0.727f - 0.245 * k` (exact constants `0.72699999809265137` and `0.24499999809265137`) and `0.923f - 0.241 * k` (`0.92299997806549072` and `0.24099997806549072`), broadening the bandwidth as the slider moves from cut (`k = 0`) to boost (`k = 1`).
   - On bands 2, 3, and 4, the center frequency shifts upward linearly with `k`: $\omega_0 = 2\pi f_c(k) / 44100$.

3. **5-Stage Cascaded Unnormalized Direct-Form I Biquads (`0x0003CA20..0x0003CC25`)**
   - Runs all 5 peaking stages in series with per-sample `a[0]` normalization:
     $$y[n] = \frac{b_0 x[n] + b_1 x[n-1] + b_2 x[n-2] - a_1 y[n-1] - a_2 y[n-2]}{a_0}$$

4. **Stereo / Mono Handling & Bypass (`0x0003C614..0x0003CC34`)**
   - Loops `i = 0, 2, ..., frameSize - 2`.
   - When `*moduleSwitch == 0`, skips processing (hard bypass; buffer untouched, `bypassType` unused).
   - When active, processes mono left input `data[i]` and writes the unity-gain output directly to both `data[i]` (L) and `data[i + 1]` (R).

## Memory & Constants

- **Sample Rate**: `44.1 kHz` (`44100.0f`).
- **DTCM (`EQ_RAM = 0x2001D800`)**:
  - `EQ_RAM+0x000..0x027`: `s_band[5]` (`5 × {cur, prev}` = `40 B`)
  - `EQ_RAM+0x028..0x117`: `s_stages[5]` (`5 × 48 B` = `240 B`; each `{b[3], a[3], x[3], y[3]}` at `+0x028, +0x058, +0x088, +0x0B8, +0x0E8`)
- **SDRAM**: None.
- **Key Numeric Constants**: `44100.0f`, `6.28318548f` (`0x40C90FDB`), `40.0f`, `0.00392156886f` (`PLUGIN+0x1F80`), `0.004416752f` (`31 Hz`), `0.432f`, `0.05271607f` (`370 Hz`), `1.424f`, `664.0f`, `49.0f`, `0.727`, `0.245`, `1446.0f`, `318.0f`, `0.884f`, `5849.0f`, `352.0f`, `0.923`, `0.241`.
- **Shared `global.c` Lookup Tables**: None (`{}`).

## Decompiled Source

- [V-EQ.c](../../../Components/Effects/Decompiled/EQ/V-EQ.c)
