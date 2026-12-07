# USB-C MIDI Mapping & Protocol Reference

Ampero Mini enumerates over its USB-C port as a class-compliant USB MIDI device (`Ampero Mini MIDI`) with no drivers required on Linux, macOS, Windows, iOS, or Android.

---

## 1. MIDI Receive Channel (Omni by Default)

On factory/first boot, the firmware defaults to **Omni mode (`USBMIDI_CH = 0`)**, accepting MIDI messages on **all channels 1–16**. When set to `1..16`, only messages on that exact 1-based MIDI channel are accepted. Changes are persisted to external Flash (`GlobalSave()`).

You can configure the MIDI receive channel in **three ways**:

### Option A — Specific MIDI CC Command (`CC 90`)

| CC # | Hex | Value | Effect |
| :---: | :---: | :---: | :--- |
| **90** | `0x5A` | `0` | **Omni** (receive on all MIDI channels 1–16) |
| **90** | `0x5A` | `1..16` | Lock to **MIDI Channel 1–16** (saved to Flash) |
| **90** | `0x5A` | `17..127` | Ignored (no-op) |

> `CC 90` must arrive on the currently active MIDI channel (or any channel while in Omni mode). If you lock to a specific channel and forget which one, use Option B below (SysEx is channel-independent).

### Option B — Remote USB App via SysEx (`GLOBAL_MIDI_CHANNEL = 0x00020602`)

SysEx messages have no channel nibble, so a remote USB app can **always** query or set the MIDI channel regardless of the current channel setting (including resetting back to Omni `0x00`):

- **Set MIDI Channel** (15 bytes):
  ```text
  F0 21 25 7F 4D 50 2D 32 12 00 02 06 02 <CH> F7
  ```
  where `<CH>` is `0x00` (Omni) or `0x01..0x10` (Channels 1–16). Values `> 0x10` are safely ignored.

- **Query Current MIDI Channel** (14 bytes):
  ```text
  F0 21 25 7F 4D 50 2D 32 11 00 02 06 02 F7
  ```
  Device replies with:
  ```text
  F0 21 25 7F 4D 50 2D 32 12 00 02 06 02 <CH> F7
  ```

### Option C — On-Device Touchscreen Menu (`Global → USB → Page 2`)

Open **Global Settings → USB → `>` (Page 2)**:
- **MIDI CH**: Select **`Omni`** or **`1..16`** (tap left/right, drag slider, or turn the main encoder; saved to Flash automatically).
- **MIDI CLK**: Toggle MIDI Beat Clock & Start/Stop sync **`ON`** / **`OFF`** (default `ON`, saved to Flash automatically).

> **DIY Hardware MIDI IN Jack**: Want a physical 3.5 mm TRS or 5-pin DIN MIDI IN jack inside the Ampero Mini? See [Docs/MIDI_HARDWARE_MOD.md](MIDI_HARDWARE_MOD.md) for the free-pin audit (`LPUART8_RX` on `GPIO_SD_B0_05` / ball `J2`, or `LPUART4_RX` on `GPIO_SD_B1_01` / ball `M5`), 3.3 V optocoupler schematic, BOM, and `make MIDI_IN_HW_ENABLED=1 pack` build instructions.

---

## 2. Patch Selection (`PC` + Bank Select `CC 0` / `CC 32`)

Ampero Mini stores **198 presets**: User `U01..U99` (internal index `0..98`) and Factory `P01..P99` (internal index `99..197`).

| Message | Value | Behavior |
| :--- | :--- | :--- |
| **`CC 0`** (`0x00`) or **`CC 32`** (`0x20`) | `0` | Select **User Bank** (default on boot) |
| **`CC 0`** (`0x00`) or **`CC 32`** (`0x20`) | `1..127` | Select **Factory Bank** (`+99` offset) |
| **`PC 0..98`** (User Bank) | `0..98` | Load User Preset `U01..U99` (index `0..98`) |
| **`PC 99..127`** (User Bank) | `99..127` | Load Factory Preset `P01..P29` directly without sending Bank Select |
| **`PC 0..98`** (Factory Bank) | `0..98` | Load Factory Preset `P01..P99` (index `99..197`) |
| **`PC 99..127`** (Factory Bank) | `99..127` | Clamped to Factory Preset `P99` (index `197`) |

---

## 3. Block, Effect Model & Parameter Control (`CC 102..119`)

These controls use the MIDI 1.0 Undefined range (`CC 102..119`) so they do not conflict with any stock Hotone CC. All edits take effect live in `MainDSP` and refresh the touchscreen immediately (not auto-saved to Flash until you press **Save**).

| CC # | Hex | Function | Value | Notes |
| :---: | :---: | :--- | :--- | :--- |
| **102** | `0x66` | **Select Active Block** | `0..8` | Sets the target block for `CC 103..119` (defaults to `2` = AMP on boot; values `>= 9` ignored) |
| **103** | `0x67` | **Select Effect Model** | `0..(N-1)` | Switches the effect algorithm in the active block while preserving its ON/OFF state (out-of-range values ignored) |
| **104** | `0x68` | **Active Block Bypass** | `0..63` / `64..127` | `0..63` = OFF (bypass), `64..127` = ON |
| **105..119** | `0x69..0x77` | **Set Parameter `0..14`** | `0..127` | `CC 105` = Param 0 … `CC 119` = Param 14 of the active block's current effect. Linearly scaled across `[min .. max]` (`min + round(cc * (max - min) / 127)`). Unused parameter slots are safely ignored. |

### Block IDs (`CC 102`) & Valid Effect Ranges (`CC 103`)

| `CC 102` Value | Block | Description | Valid `CC 103` Range | Model Count |
| :---: | :--- | :--- | :---: | :---: |
| `0` | `FX1` | Pre-FX (Comp, Wah, Pitch, Filter, Clones) | `0..59` | 60 |
| `1` | `FX2` | Drive / Overdrive / Distortion / Clones | `0..59` | 60 |
| `2` | `AMP` | Guitar / Bass / Acoustic Amps (`0..54`), Clones (`55..59`), & **NAM A2 Lite** (`60..67`) *(default)* | `0..67` | 68 |
| `3` | `NR` | Noise Gate | `0..1` | 2 |
| `4` | `CAB` | Factory Cab IRs (`0..49`, `60..69`) & User IRs (`50..59`) | `0..69` | 70 |
| `5` | `EQ` | Equalizer | `0..6` | 7 |
| `6` | `FX3` | Modulation (Chorus, Flanger, Phaser, Tremolo, etc.) | `0..29` | 30 |
| `7` | `DLY` | Delay | `0..16` | 17 |
| `8` | `REVB` | Reverb | `0..10` | 11 |

---

## 4. Complete MIDI CC Map (All Stock + Extended CCs)

| CC # | Hex | Name | Value / Behavior |
| :---: | :---: | :--- | :--- |
| **0** | `0x00` | Bank Select MSB | `0` = User (`0..98`), `1..127` = Factory (`99..197`) |
| **7** | `0x07` | Patch Volume | `0..99` (clamped at 99) |
| **8** | `0x08` | Volume EXP Position | `0` = Pre, `1` = Post |
| **11** | `0x0B` | Expression Pedal 1 | `0..127` |
| **13** | `0x0D` | EXP 1 Target Mode | `0..63` = Volume, `64..127` = Parameter |
| **16 / 17** | `0x10 / 0x11` | Quick Access Knob 1 MSB / LSB | 14-bit (`MSB * 128 + LSB`) |
| **18 / 19** | `0x12 / 0x13` | Quick Access Knob 2 MSB / LSB | 14-bit (`MSB * 128 + LSB`) |
| **20 / 21** | `0x14 / 0x15` | Quick Access Knob 3 MSB / LSB | 14-bit (`MSB * 128 + LSB`) |
| **22 / 23** | `0x16 / 0x17` | Bank Down / Bank Up | Any value (`-3` / `+3` presets) |
| **24 / 25** | `0x18 / 0x19` | Patch Down / Patch Up | Any value (`-1` / `+1` preset) |
| **26 / 27** | `0x1A / 0x1B` | Bank Pre-Select Down / Up | Any value (Home screen bank preview) |
| **32** | `0x20` | Bank Select LSB | Alias for `CC 0` (`0` = User, `1..127` = Factory) |
| **48** | `0x30` | `FX1` Bypass | `0..63` = OFF, `64..127` = ON |
| **49** | `0x31` | `FX2` Bypass | `0..63` = OFF, `64..127` = ON |
| **50** | `0x32` | `AMP` Bypass | `0..63` = OFF, `64..127` = ON |
| **51** | `0x33` | `NR` Bypass | `0..63` = OFF, `64..127` = ON |
| **52** | `0x34` | `CAB` Bypass | `0..63` = OFF, `64..127` = ON |
| **53** | `0x35` | `EQ` Bypass | `0..63` = OFF, `64..127` = ON |
| **54** | `0x36` | `FX3` Bypass | `0..63` = OFF, `64..127` = ON |
| **55** | `0x37` | `DLY` Bypass | `0..63` = OFF, `64..127` = ON |
| **56** | `0x38` | `REVB` Bypass | `0..63` = OFF, `64..127` = ON |
| **57** | `0x39` | Tuner Screen | `0..63` = Exit, `64..127` = Enter |
| **58** | `0x3A` | Drum Screen | `0..63` = Exit, `64..127` = Enter |
| **59** | `0x3B` | Drum Play / Stop | `0..63` = Stop, `64..127` = Play |
| **60** | `0x3C` | Drum Style | `0..99` |
| **61** | `0x3D` | Drum Volume | `0..99` |
| **62** | `0x3E` | Looper Screen | `0..63` = Exit, `64..127` = Enter |
| **63** | `0x3F` | Looper Rec / Play / Overdub | Any value (state toggle) |
| **64** | `0x40` | Looper Play / Stop | `0..63` = Stop, `64..127` = Play |
| **65** | `0x41` | Looper Speed | `0..63` = Half, `64..127` = Normal |
| **66** | `0x42` | Looper Direction | `0..63` = Reverse, `64..127` = Forward |
| **67** | `0x43` | Looper Undo / Redo | `0..63` / `64..127` |
| **68** | `0x44` | Looper Clear | Any value |
| **69** | `0x45` | Looper Rec Level | `0..99` |
| **70** | `0x46` | Looper Playback Level | `0..99` |
| **71** | `0x47` | Looper Pre / Post | `0..63` = Pre, `64..127` = Post |
| **72** | `0x48` | CTRL Function Trigger | Any value (toggles CTRL modules / Tap / EXP per preset config) |
| **73 / 74** | `0x49 / 0x4A` | Patch Tempo BPM MSB / LSB | `40..250` BPM (`MSB * 128 + LSB`) |
| **75** | `0x4B` | Tap Tempo | Any value (pulse per beat) |
| **76** | `0x4C` | Screen Lock / Unlock | `0..63` = Lock, `64..127` = Unlock |
| **78 / 79** | `0x4E / 0x4F` | Drum Tempo High / Low | `CC 78`: `val + 128` (`128..250` BPM); `CC 79`: `40..127` BPM |
| **85 / 86 / 87** | `0x55 / 0x56 / 0x57` | CTRL 1 / 2 / 3 Switch | Any value (triggers CTRL 1–3 footswitch action) |
| **90** *(new)* | `0x5A` | **Set MIDI Receive Channel** | `0` = Omni, `1..16` = Channel 1–16 (saved to Flash) |
| **91** *(new)* | `0x5B` | **MIDI Clock Sync ON/OFF** | `0..63` = OFF, `64..127` = ON (saved to Flash) |
| **92** *(new)* | `0x5C` | **Recall Snapshot (`S1`–`S4`)** | `0..3` = `S1`..`S4`, `126` = Prev, `127` = Next *(zero-latency; `CC 69` stays stock Looper Rec Level)* |
| **102** *(new)* | `0x66` | **Select Active Block** | `0..8` (`FX1..REVB`) |
| **103** *(new)* | `0x67` | **Select Active Block Effect** | `0..(N-1)` |
| **104** *(new)* | `0x68` | **Active Block Bypass** | `0..63` = OFF, `64..127` = ON |
| **105..119** *(new)* | `0x69..0x77` | **Active Block Params `0..14`** | `0..127` linearly scaled to parameter `[min .. max]` |

---

## 5. MIDI Beat Clock & Transport Sync (`0xF8` / `0xFA` / `0xFB` / `0xFC`)

Supported identically over both **USB-C MIDI** (USB-MIDI CIN `0x0F`) and optional **Hardware UART MIDI IN** (`MIDI_IN_HW_ENABLED=1`) whenever **MIDI CLK** is enabled (`ON` by default; toggle on-screen via `Global → USB → Page 2` or via `CC 91`):

| Byte | Message | Behavior on Ampero Mini |
| :---: | :--- | :--- |
| `0xF8` | **MIDI Timing Clock** (24 PPQN) | Measures 24-tick quarter-note interval with jitter smoothing and 2 s stale-timeout reset; updates Tap Tempo (`40..250 BPM`) only when BPM changes |
| `0xFA` | **MIDI Start** | Resets clock phase and starts the Drum Machine (`DrumONOFF(1)`) |
| `0xFB` | **MIDI Continue** | Resets clock phase and starts the Drum Machine (`DrumONOFF(1)`) |
| `0xFC` | **MIDI Stop** | Resets clock phase and stops the Drum Machine (`DrumONOFF(0)`) |

---

## 6. Practical Examples

### Linux (`amidi`)

```bash
# 1. List USB MIDI devices and find Ampero Mini's hw:X,0,0 port
amidi -l

# 2. Load User Preset U05 (PC 4 on Channel 1)
amidi -p hw:X,0,0 -S 'C0 04'

# 3. Load Factory Preset P01 (Bank 1, PC 0)
amidi -p hw:X,0,0 -S 'B0 00 01 C0 00'

# 4. Select REVB (8), turn it ON, pick effect #2, set Param 0 to ~50% (64)
amidi -p hw:X,0,0 -S 'B0 66 08 B0 68 7F B0 67 02 B0 69 40'

# 5. Set MIDI receive channel to Channel 3 via CC 90 (saved to Flash)
amidi -p hw:X,0,0 -S 'B0 5A 03'

# 6. Reset MIDI receive channel back to Omni (0) via channel-independent USB SysEx
amidi -p hw:X,0,0 -S 'F0 21 25 7F 4D 50 2D 32 12 00 02 06 02 00 F7'

# 7. Query current MIDI receive channel via USB SysEx
amidi -p hw:X,0,0 -S 'F0 21 25 7F 4D 50 2D 32 11 00 02 06 02 F7' -r /dev/stdout -t 1
```

### Python (`mido`) Remote Control Snippet

```python
import mido

port = mido.open_output("Ampero Mini MIDI")

# Set MIDI channel via SysEx (0 = Omni, 1..16 = specific channel)
def set_midi_channel(ch: int):
    port.send(mido.Message("sysex", data=[0x21, 0x25, 0x7F, 0x4D, 0x50, 0x2D, 0x32,
                                          0x12, 0x00, 0x02, 0x06, 0x02, ch]))

# Select AMP block (2), pick Amp #10, set Gain (Param 0) to 75% (95)
port.send(mido.Message("control_change", channel=0, control=102, value=2))
port.send(mido.Message("control_change", channel=0, control=103, value=10))
port.send(mido.Message("control_change", channel=0, control=105, value=95))
```
