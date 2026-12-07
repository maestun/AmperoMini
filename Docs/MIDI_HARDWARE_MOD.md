# DIY Hardware MIDI IN Mod for Hotone Ampero Mini

The stock Hotone Ampero Mini has **no physical 5-pin DIN or 3.5 mm TRS MIDI jack** — its MIDI input is only accessible over the USB-C port (as a USB-MIDI Device). However, a full pinout audit of the `MainMCU` (`NXP MIMXRT1052DVL6A`, 196-ball MAPBGA) shows **two completely unused hardware `LPUART` RX pins** that can be wired to an internal opto-isolated MIDI IN circuit and enabled at compile time with `MIDI_IN_HW_ENABLED=1`.

> **WARNING — Hardware Modification Risk:** Opening your Ampero Mini and soldering to the mainboard voids the warranty and can permanently damage the MCU if done improperly. **Never** connect a MIDI cable directly to an MCU pin without an optocoupler, and **never** connect MIDI ground/shield directly to MCU GND on the MIDI IN side (MIDI 1.0 requires galvanic isolation to prevent ground loops and 5 V over-voltage damage to the 3.3 V `MIMXRT1052`).

---

## 1. MainMCU (`MIMXRT1052DVL6A`) Free Pin Audit

Auditing every `IOMUXC` pin across `MainMCU/`, `Drivers/`, and `Components/` (82 non-SDRAM pads total) reveals:

### Recommended Free Hardware `LPUART` RX Pins (Safe — Not Boot Straps, Not SWD)

| Compile Option | Peripheral | Pad Name | MAPBGA-196 Ball | MUX Alt | Status in Stock Firmware |
| :--- | :--- | :--- | :---: | :---: | :--- |
| **`MIDI_IN_HW_PORT=8`** *(default)* | **`LPUART8_RX`** | **`GPIO_SD_B0_05`** | **`J2`** *(outer row 2)* | `ALT2` | **100% FREE** (unused `USDHC1_DATA3`; sits right next to `LPSPI1` on `SD_B0_00..03`) |
| **`MIDI_IN_HW_PORT=4`** | **`LPUART4_RX`** | **`GPIO_SD_B1_01`** | **`M5`** | `ALT4` | **100% FREE** (unused `USDHC2_DATA2`) |

### Other Free Pads (For Future MIDI OUT or Activity LED)

| Pad Name | MAPBGA-196 Ball | Alternate Function | Notes |
| :--- | :---: | :--- | :--- |
| `GPIO_SD_B0_04` | `H2` *(outer row 2)* | `LPUART8_TX` (`ALT2`) | 100% free (pairs with `LPUART8_RX` on `J2`) |
| `GPIO_SD_B1_00` | `L5` | `LPUART4_TX` (`ALT4`) | 100% free (pairs with `LPUART4_RX` on `M5`) |
| `GPIO_SD_B1_02` | `M3` | `GPIO3_IO02` | 100% free general-purpose GPIO |
| `GPIO_AD_B0_15` | `L10` | `GPIO1_IO15` | 100% free general-purpose GPIO |
| `GPIO_AD_B1_09` | `M13` | `GPIO1_IO25` | 100% free general-purpose GPIO |
| `GPIO_AD_B1_10` | `L13` | `LPUART8_TX` / `GPIO1_IO26` | 100% free general-purpose GPIO |

### Pins You MUST NOT Use for MIDI IN

| Pad(s) | Why Off-Limits |
| :--- | :--- |
| **`GPIO_AD_B0_13` (`LPUART1_RX`)** & **`GPIO_AD_B0_12` (`LPUART1_TX`)** | **WIRED TO FOOTSWITCHES `FS1` & `FS2`** (`MainMCU/Input/key.h`)! Even though Hotone left a legacy `LPUART1` driver in `Drivers/UART/UARTMidi.c` from the larger Ampero, enabling `LPUART1` on Ampero Mini will break both onboard footswitches! |
| `GPIO_AD_B0_04..09` | Boot mode / SWD / JTAG (`SWCLK = AD_B0_06`, `SWDIO = AD_B0_07`) — keep free for recovery/debugging. |
| `GPIO_B0_00..15`, `GPIO_B1_00..03` | 16-bit RGB LCD interface (and `B0_04..15` are `BT_CFG` boot strap pins). |
| `GPIO_B1_04..11` | Unused upper LCD lines, safe only if not pulled hard at reset. |
| `GPIO_EMC_00..39` | 16-bit SEMC external SDRAM bus (active at 166 MHz). |

> **Why 31,250 baud is exact:** `MainMCU` clocks `LPUART` at `80 MHz` (`PLL3 / 6`). `80,000,000 / (16 × 160) = 31,250.00 bps` — **0.000% baud rate error**.

---

## 2. Electrical Schematic (3.3 V Opto-Isolated MIDI IN)

Standard MIDI 1.0 is a **5 mA current loop** that works with both 5 V and 3.3 V transmitters. The receiver **must** use a high-speed optocoupler rated for 3.3 V operation on the MCU side.

### Option A — H11L1M / H11L1S (Recommended: Built-in Schmitt Trigger, Fewest Parts)

```text
MIDI IN Jack (TRS Type-A or 5-pin DIN)                    3.3 V MainMCU Side (Isolated!)
                                                          
  DIN Pin 4 / TRS Ring  o──[ R1: 220 Ω ]──┬──► Pin 1 (Anode)   ┌──────────┐  Pin 6 (Vcc) ──┬── o +3.3V (MainMCU rail)
                                          │                    │  H11L1M  │                │
                                       [ D1 ]                  │  (6-pin  │              [C1: 100 nF]
                                       1N4148                  │  DIP/SMD)│                │
                                       (cathode to Pin 1)      │          │  Pin 4 (Out) ──┼──[ R2: 1 kΩ ]── o +3.3V
                                          │                    │          │                │
  DIN Pin 5 / TRS Tip   o─────────────────┴──► Pin 2 (Cathode) │          │                └──► MainMCU LPUART8_RX
                                                               │          │                     (GPIO_SD_B0_05 / ball J2)
  DIN Pin 2 / TRS Sleeve o── (Shield: LEAVE FLOATING on IN!)   │          │  Pin 5 (GND) ───── o GND (MainMCU GND)
                                                               └──────────┘
```

### Option B — 6N138 / 6N139 (Widely Available Darlington Optocoupler)

```text
MIDI IN Jack                                                   3.3 V MainMCU Side (Isolated!)

  DIN Pin 4 / TRS Ring  o──[ R1: 220 Ω ]──┬──► Pin 2 (Anode)   ┌──────────┐  Pin 8 (Vcc) ──┬── o +3.3V
                                          │                    │  6N138   │                │
                                       [ D1 ] 1N4148           │  (8-pin) │              [C1: 100 nF]
                                          │                    │          │  Pin 6 (Vo)  ──┼──[ R2: 1 kΩ ]── o +3.3V
  DIN Pin 5 / TRS Tip   o─────────────────┴──► Pin 3 (Cathode) │          │                └──► MainMCU LPUART8_RX
                                                               │          │                     (GPIO_SD_B0_05 / ball J2)
  DIN Pin 2 / TRS Sleeve o── (Leave floating on MIDI IN!)      │          │  Pin 7 (Vb)  ──[ R3: 4.7 kΩ ]── o GND
                                                               │          │  Pin 5 (GND) ───── o GND (MainMCU GND)
                                                               └──────────┘
```

*(Other valid 3.3 V fast optocouplers: **PC900V**, **6N137** (needs 5 V or 3.3 V **VO2601 / TLP2361 / TLP2362**), **SFH618A**.)*

### TRS 3.5 mm Type-A vs. 5-Pin DIN Pinout

For the compact Ampero Mini enclosure, a **3.5 mm stereo TRS panel jack** wired to the official **MIDI Association TRS Type-A** standard is strongly recommended:

| Signal | 5-Pin DIN (180°) | 3.5 mm TRS Type-A |
| :--- | :---: | :---: |
| **Current Source (+)** | Pin 4 | **Ring** |
| **Current Sink (−)** | Pin 5 | **Tip** |
| **Shield / Cable Screen** | Pin 2 | **Sleeve** *(do NOT tie to MainMCU GND on MIDI IN)* |

---

## 3. Bill of Materials (BOM)

| Ref | Component | Spec / Notes | Qty |
| :--- | :--- | :--- | :-: |
| `U1` | Optocoupler | **H11L1M / H11L1S** (preferred) or **6N138** (SOIC-6/8 saves space) | 1 |
| `R1` | Current-limiting resistor | `220 Ω`, 1/8 W (or 0603/0805 SMD), 1–5% | 1 |
| `R2` | RX pull-up resistor | `1 kΩ` (H11L1 / 6N138; sharpens rising edge at 31.25 kbps) | 1 |
| `R3` | Base bleed resistor *(6N138 only)* | `4.7 kΩ` (improves turn-off speed; omit for H11L1) | 0–1 |
| `D1` | Reverse-polarity protection diode | `1N4148` or `BAT54` (cathode toward Pin 4/Ring, anode toward Pin 5/Tip) | 1 |
| `C1` | Decoupling capacitor | `100 nF` (0.1 µF) ceramic X7R, ≥ 10 V, close to `U1` Vcc–GND | 1 |
| `J1` | MIDI IN jack | Insulated 3.5 mm TRS panel-mount jack (e.g., Lumberg / PJ-392A plastic barrel so Sleeve stays isolated from the aluminum chassis!) | 1 |
| — | Wire | 30 AWG Kynar / PTFE wire-wrap wire for MCU RX, +3.3 V, and GND | — |

---

## 4. Physical Installation & PCB Probing Tips

1. **Locate `MainMCU` on the PCB**: The Ampero Mini has two `MIMXRT1052DVL6A` BGA chips (`MainMCU` near the LCD/USB-C/W25Q64 Flash, and `MainDSP` near the audio codecs). Identify `MainMCU` by confirming continuity from its `GPIO_SD_B1_06..11` pins to the W25Q64 QSPI Flash or `GPIO_B0_00..15` to the LCD ribbon connector.
2. **Finding `GPIO_SD_B0_05` (`LPUART8_RX`, ball `J2`) or `GPIO_SD_B1_01` (`LPUART4_RX`, ball `M5`)**:
   - Because `MIMXRT1052DVL6A` is a 0.8 mm pitch MAPBGA-196 package, inspect the PCB under magnification for unpopulated test pads or breakout vias near **row 2 (`J2`, adjacent to `LPSPI1` `GPIO_SD_B0_00..03` traces running toward `MainDSP`)** or **ball `M5` (`GPIO_SD_B1_01`, adjacent to `GPIO_SD_B1_03` touchscreen INT)**.
   - Confirm with a multimeter (power OFF!) that the candidate pad/via is **not** shorted to GND or +3.3 V (it should read high-Z / diode drop ~0.5–0.7 V to GND in diode mode).
   - If you tap `M5` (`GPIO_SD_B1_01`) instead of `J2` (`GPIO_SD_B0_05`), simply pass `MIDI_IN_HW_PORT=4` at compile time.
3. **Power & Ground Tap**:
   - Tap **+3.3 V** and **GND** from the decoupling capacitor next to the `MainMCU` W25Q64 Flash (`VCC` pin 8 = +3.3 V, `GND` pin 4 = GND) — these are easy-to-solder SOIC-8 / WSON-8 pads.
   - Verify `+3.3 V` (never `5 V` or `9 V`!) with a multimeter before soldering `U1`.
4. **Mechanical Mounting**:
   - Build the tiny optocoupler circuit on a ~12 × 15 mm piece of perfboard or custom micro-PCB wrapped in Kapton tape.
   - Drill a 6 mm hole on the side or top rear edge of the aluminum enclosure (check internal clearance from the main PCB, jacks, and LCD ribbon first!) and mount an **insulated-barrel 3.5 mm TRS jack** so the TRS Sleeve stays floating from chassis ground.
5. **Pre-Power-On Verification**:
   - Measure `U1` output pin (`Pin 4` on H11L1 / `Pin 6` on 6N138) with a multimeter or logic analyzer **before** connecting it to `MainMCU`:
     - Idle (no MIDI data): should read **`+3.3 V`** (pulled high by `R2`).
     - Sending MIDI PC/CC from a controller: should dip cleanly toward `0 V` with 32 µs bit periods (31,250 bps).
     - Never exceeds `+3.3 V`!

---

## 5. Building Firmware with `MIDI_IN_HW_ENABLED=1`

By default (`MIDI_IN_HW_ENABLED=0`), hardware UART MIDI IN is completely compiled out (zero RAM/ROM overhead, stock USB-C MIDI only).

To enable hardware MIDI IN on **`LPUART8_RX` (`GPIO_SD_B0_05`, ball `J2`)**:
```bash
make clean
make -j$(nproc) MIDI_IN_HW_ENABLED=1 pack
```

To use the alternative pin **`LPUART4_RX` (`GPIO_SD_B1_01`, ball `M5`)**:
```bash
make clean
make -j$(nproc) MIDI_IN_HW_ENABLED=1 MIDI_IN_HW_PORT=4 pack
```

*(For Keil µVision 5 builds, add `MIDI_IN_HW_ENABLED=1` and optionally `MIDI_IN_HW_PORT=4` under **Options for Target → C/C++ → Define** in `MainMCU.uvprojx`.)*

### Feature Parity Between USB-C MIDI and Hardware UART MIDI
Both transports route through the exact same unified dispatcher (`MidiDispatchRaw()` in [MidiProcess.c](file:///media/nas/src/embedded/AmperoMini/Components/MIDI/MidiProcess.c)) and support:
- Full MIDI 1.0 Running Status & interleaved Real-Time messages (`MidiStreamParserFeed()`)
- Program Change (`PC 0..127`) + Bank Select (`CC 0` / `CC 32`)
- All Control Changes (`CC 7..119`, including `CC 90` MIDI channel, `CC 91` Clock Sync, and `CC 102..119` block/effect/bypass/parameter control)
- MIDI Beat Clock (`0xF8` → 24 PPQN Tap Tempo sync) & Start/Continue/Stop (`0xFA`/`0xFB`/`0xFC` → Drum Machine transport)
- Simultaneous use: USB-C MIDI and Hardware UART MIDI can both remain active at the same time!
