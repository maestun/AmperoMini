# Future Firmware Modification Plans (Roadmap)

This document provides concrete, codebase-grounded engineering plans for five future modifications to the Hotone Ampero Mini (V2.2) dual-`MIMXRT1052` firmware:

1. **DSP Load (%) Display** — Real-time DSP CPU utilization readout on the GUI.
2. **MIDI IN Support** — Complete USB MIDI IN, hardware UART (`LPUART1`) MIDI IN, and optional `EXP/CTRL` TRS soft-UART MIDI IN.
3. **"Snapshot" Support (Helix-Style)** — Instantaneous, zero-dropout multi-parameter & bypass switching via a single footswitch press or MIDI CC.
4. **NAM A2 Lite Support** — Running open-source Neural Amp Modeler Architecture 2 Lite models natively on `MainDSP`.
5. **Any Effect in Any Block** — Removing fixed 1-per-category module restrictions (e.g., running 3 Reverbs or 2 Delays in one signal chain).

All addresses, symbol names, memory sizes, and file paths below are verified against the current V2.2 codebase built with the open-source `arm-none-eabi-gcc` toolchain (see [Docs/BUILD.md](BUILD.md) and [Docs/FIRMWARE_INTERNALS.md](FIRMWARE_INTERNALS.md)).

---

## 1. Executive Summary & Recommended Implementation Order

The five features have strong technical synergies: **DSP Load (%)** gives immediate visibility when profiling **NAM A2 Lite** and **Any Effect in Any Block**; **MIDI IN** provides the CC/Clock transport needed by **Snapshots**; and **NAM A2 Lite** establishes the native open-source multi-instance DSP plugin pattern used to unlock **Any Effect in Any Block**.

```mermaid
flowchart LR
    P1["1. DSP Load % Display"]
    P2["2. MIDI IN Support"]
    P3["3. Zero-Latency Snapshots"]
    P4["4. NAM A2 Lite Engine"]
    P5["5. Any Effect in Any Block"]

    P1 -->|"CPU profiling & gating"| P4
    P1 -->|"CPU load guard"| P5
    P2 -->|"CC #69 recall & Clock"| P3
    P4 -->|"Native C DSP plugin pattern"| P5
    P3 -.->|"Extends to N generic slots"| P5
```

### Summary Comparison Matrix

| Order | Feature | Effort | Risk | MainDSP RAM/ROM Impact | Flash Impact (MainMCU) | PC Editor Compat |
| :---: | :--- | :---: | :---: | :--- | :--- | :--- |
| **1** | **DSP Load (%) Display** | Low (1–2 days) | Very Low | < 1 KB ITCM, 16 B DTCM | 1 byte in `GlobalPara_t` (optional) | 100% compatible |
| **2** | **MIDI IN Support** | Medium (1–2 weeks) | Low | Minimal (Tap/Clock sync only) | Optional MIDI CC map in unused `FLASH_GLOAB_DATA` | 100% compatible |
| **3** | **Zero-Latency Snapshots** | Medium (2–3 weeks) | Low–Med | ~2 KB ITCM, ~512 B DTCM | ~126 KB in unused tail of `FLASH_RSER_BANK_DATA` | Backward-compatible (`PresetPara_t` unchanged) |
| **4** | **NAM A2 Lite Support** | High (4–6 weeks) | Medium | ~15–25 KB ITCM, 12–24 KB DTCM (slot), 256 KB SDRAM | ~128–512 KB (in `FLASH_RSER_CLONE_NAM_DATA` or `FLASH_APP` tail) | Custom PC/CLI uploader needed for `.nama2` |
| **5** | **Any Effect in Any Block** | Very High (6–12+ weeks) | High | Major refactor of plugin slots & SDRAM/DTCM arenas | Extended preset table in unused `FLASH_RSER_BANK_DATA` tail | Requires custom editor or fallback mode for legacy slots |

---

## 2. Shared Hardware & Memory Headroom Baseline

Before planning changes, note the exact available headroom in the current open-source GCC build:

### MainDSP (`MIMXRT1052` @ 600 MHz, 44.1 kHz / 64-sample block = 1,451.25 µs = 870,748 cycles/block)

| Region | Address Range | Total | Currently Used | Free Headroom | Notes |
| :--- | :--- | ---: | ---: | ---: | :--- |
| ITCM `FIRMWARE_ROM` | `0x00000400`–`0x000237FF` | 141.0 KB | 52.7 KB | **~88.3 KB** | Ideal for native DSP engines (NAM A2 Lite, native Reverbs/Delays, Snapshot handler) |
| ITCM Plugin Slots (`FX1`..`REVB`) | `0x00023800`–`0x0004F3FF` | 175.0 KB | Dynamic | Fixed per category | Overwritten on patch load by `AlgorBinCopy()` |
| DTCM `FIRMWARE_RAM` | `0x20001000`–`0x20016BFF` | 87.0 KB | 83.8 KB | **~3.2 KB** | Tight — avoid large globals; use plugin DTCM slots (`FX1_RAM`..`REVB_RAM`, 63 KB total) |
| OCRAM (Non-Cacheable) | `0x20200000`–`0x20207FFF` | 32.0 KB | 27.3 KB | **~4.7 KB** | Holds SAI1/SAI2 eDMA buffers and LPSPI DMA |
| SDRAM `VOIDEO_SDRAM` | `0x80000000`–`0x803E6BFF` | 3.90 MB | 2.06 MB | **~1.84 MB** | Cached SDRAM — plenty of room for weights, multi-instance states |
| SDRAM `AMP_SDRAM` | `0x81FC0000`–`0x81FFFFFF` | 256 KB | Per-AMP | **256 KB** | Dedicated AMP SDRAM region, directly usable for NAM A2 Lite |
| SDRAM `DLAY` / `REVB` / `FX` | `0x80420000`–`0x80900000` | ~4.88 MB | Per-slot | Shared | `DLY` 3 MB, `REVB` 384 KB, `FX1` 512 KB, `FX3` 1 MB |

### MainMCU External 8 MB W25Q64 Flash (`MainMCU/Config/FlashSpaceConfig.h`)

The 8 MB Flash reaches `0x00800000` with zero bytes free at the very end, **but large unused interiors exist inside existing partitions** (enabling non-breaking extensions without shifting bootloader or factory partition addresses):

| Partition | Start Address | Size | Actual Usage | Unused Interior Space |
| :--- | :---: | ---: | ---: | ---: |
| `FLASH_APP` | `0x00080000` | 6,016 KB | ~4,637 KB (`MainMCU.bin`) | **~1,379 KB** at tail |
| `FLASH_RSER_CLONE_NAM_DATA` | `0x00660000` | 128 KB | 15 × 8 KB legacy clones | **128 KB** (if repurposed/shared) |
| `FLASH_SYS_BANK_DATA` | `0x00700000` | 480 KB | 99 × 556 B ≈ 53.8 KB | **~426 KB** at tail |
| `FLASH_RSER_BANK_DATA` | `0x00778000` | 480 KB | 99 × 556 B ≈ 53.8 KB | **~426 KB** at tail |
| `FLASH_GLOAB_DATA` | `0x007F0000` | 56 KB | 250 B (`GlobalPara_t`) | **~55.7 KB** at tail |

> **Important Note on Factory Reset**: `Drivers/FlexSPI/FlashDataProcess.c:280` (`ClearAllUserBankData`) erases all 120 × 4 KB sectors of `FLASH_RSER_BANK_DATA` (`0x00778000`–`0x007EFFFF`). Placing user **Snapshots** and **Extended Slot Configs** in the upper tail of `FLASH_RSER_BANK_DATA` guarantees they are cleanly wiped on factory reset while keeping legacy presets at offsets `0..55,043` untouched!

---

## 3. Plan 1: Real-Time DSP Load (%) Display

### 3.1 Existing Code Audit (90% Already Built!)

Most of the measurement and IPC pipeline is already implemented in V2.2:

- **Timing Measurement (`MainDSP`)**:
  - `MainDSP/Core/audio_pendsv.c`: `PendSV_Handler` already measures total DSP frame execution time in microseconds into `audioProcessTime` using the hardware microsecond timer.
  - `MainDSP/Audio/app_audio_process.c`: `audio_process_task()` also measures `tmp_process_time` in microseconds and triggers overload protection when `tmp_process_time > 1450` µs for 5 consecutive frames (`overload_cnt >= 5`).
- **IPC Telemetry (`LPSPI1`)**:
  - `MainDSP/Audio/app_msg_process.c` (`ADDR_GET_AUDIO_PROCESS_TIME` = `0x30010021`) already sends `_param.audio_process_time` (`uint32_t`) alongside the 3 input/output gain meter values.
- **MCU Polling (`MainMCU`)**:
  - `MainMCU/GUI/Notifications/dsp_overload_warning.c` (`ResourcesWarning1ms()`) already polls `GetAudioProcessTime(&ProcessTime)` every **200 ms** via `ADSP_GetAudioProcessTime()` (`MainMCU/Audio/dsp_realtime_control.c`) and stores the result in `HardwareParamter.ProcessTime`.

**What is missing**: On `MainDSP`, `_param.audio_process_time` is **only** ever assigned the magic sentinel `1500` on overload (and `0` on mute). It is never populated with the real measured execution time!

### 3.2 Design & Implementation Steps

#### Step 1 — `MainDSP`: Report Peak & Smoothed Frame Time Without Breaking Overload Logic
- **Files**: `MainDSP/Core/audio_pendsv.c`, `MainDSP/Audio/app_audio_process.c`, `MainDSP/Audio/app_algorithm.c`, `MainDSP/Audio/app_msg_process.c`
- In `PendSV_Handler` (`audio_pendsv.c`), maintain two static variables:
  - `uint32_t dsp_peak_us`: peak `audioProcessTime` observed since the last `ADDR_GET_AUDIO_PROCESS_TIME` poll (captures worst-case spikes like FFT cab blocks or reverb bursts).
  - `uint32_t dsp_avg_us_q4`: exponential moving average (`avg = (avg * 15 + cur) >> 4`) for smooth display.
- **Preserve the `1500` overload sentinel**: `MainDSP/Audio/app_algorithm.c:508` checks `_param.audio_process_time != 1500` to suppress audio recovery during an overload condition, and `MainMCU/GUI/Notifications/dsp_overload_warning.c` triggers the overload banner when `ProcessTime >= 1500`.
  - When NOT overloaded (`overload_cnt < 5`), write `min(dsp_peak_us, 1451)` (or pack `(peak_us & 0xFFFF) | (avg_us << 16)` if both peak and average are desired, keeping the lower 16 bits strictly `< 1499` unless overloaded!).
  - When `ADDR_GET_AUDIO_PROCESS_TIME` is read in `app_msg_process.c`, reset `dsp_peak_us = 0` so each 200 ms poll gets the true peak of the last ~138 audio blocks.
  - When overloaded (`overload_cnt >= 5`), continue setting `_param.audio_process_time = 1500`.

#### Step 2 — `MainMCU`: Convert Microseconds to Percentage
- **Files**: `MainMCU/GUI/Notifications/dsp_overload_warning.c`, `MainMCU/Config/hardware_parameter.h`
- The exact audio frame budget at 44.1 kHz / 64 samples is:
  $$\text{Frame Budget} = \frac{64}{44100}\text{ s} \approx 1451.25\text{ }\mu\text{s}$$
- Add a helper in `dsp_overload_warning.c`:
  ```c
  uint8_t dsp_load_pct = (ProcessTime >= 1500U) ? 100U
                       : (uint8_t)((ProcessTime * 100U + 725U) / 1451U);
  if (dsp_load_pct > 100U) dsp_load_pct = 100U;
  ```
- Store `HardwareParamter.DspLoadPct` (0–100) and `HardwareParamter.DspOverload` (bool).

#### Step 3 — `MainMCU` GUI: Status Bar Readout & Settings Toggle
- **Files**: `MainMCU/GUI/Screens/preset_home_screen.c`, `MainMCU/GUI/Screens/preset_edit_screen.c`, `MainMCU/GUI/Screens/global_settings.c`
- Add a compact widget (e.g., `DSP 42%` plus a 30×6 px mini progress bar) in an uncluttered corner of the top status bar on both the Home and Edit screens.
- Color-code the readout for at-a-glance readability:
  - **Green** (`0%–69%`): safe headroom
  - **Yellow / Amber** (`70%–89%`): approaching limit
  - **Red** (`90%–100%` or overload): critical / dropout risk
- Update the widget on the existing 200 ms GUI refresh timer only when `DspLoadPct` changes (avoiding unnecessary emWin redraw overhead).
- Add a toggle (`Show DSP Load: ON/OFF`, default ON) in Global Settings, persisted in an unused padding/extension byte of `FLASH_GLOAB_DATA`.

### 3.3 Verification Plan
1. Load an empty preset (all modules bypassed) → verify stable baseline readout (~10–15% for DMA, I/O, noise floor, drum/looper idle).
2. Progressively enable FX1 + FX2 + AMP + CAB (IR FFT) + DLY + REVB → verify monotonic increase in `%` matching measured `audioProcessTime`.
3. Confirm the stock `ResourcesWarning` overload popup still triggers cleanly if a synthetic delay exceeds 1451 µs for ≥5 frames.

---

## 4. Plan 2: Comprehensive MIDI IN Support

### 4.1 Hardware & Software Reality Check

Inspecting the codebase and NXP `MIMXRT1052` pin-muxing reveals **three distinct MIDI IN transport layers**:

1. **USB MIDI IN (Works on stock hardware, zero mods)**
   - `Components/MIDI/MidiProcess.c` (`MidiCmdOUTProcess()`) already parses USB-MIDI 4-byte Event Packets for Program Change (`0xC0`), CC0 Bank Select, fixed CCs (`CCControlDeal()`), and SysEx.
   - **Existing Bug Found (`MidiProcess.c:46` vs `:109`)**: USB MIDI checks `CH[0] == (status & 0x0f)` (0-based channel comparison), whereas UART MIDI checks `CH[0] == (status & 0x0f) + 1` (1-based). When `USBMIDI_CH` is set to `1..16` (`0` = Omni), USB MIDI is off by 1 channel!
   - **Missing Features**: No MIDI Clock (`0xF8` / `0xFA` / `0xFC`) tap-tempo / drum / looper sync; fixed hardcoded CC assignments (cannot map arbitrary CCs or trigger Snapshots); incomplete bypass CC coverage; no dedicated MIDI monitor screen.
2. **Hardware UART MIDI IN via `LPUART1` (Internal PCB mod / TRS or 5-pin DIN)**
   - `Drivers/UART/UARTMidi.c` **already implements** a 31,250 baud `LPUART1` + eDMA RX/TX driver on `GPIO_AD_B0_12` (TX) / `GPIO_AD_B0_13` (RX) with ring buffer `USART_MIDI_INBuff`!
   - `Components/MIDI/MidiProcess.c` already has `UART_MidiCmdOUTProcess()`.
   - **Why it does not work today**: `UART_MIDI_Init()` and `UART_MIDI_IN_Process()` are **never called** in `MainMCU/Core/main.c`, and `Components/MIDI/UsartMidi.c` (`Usart_CC_Control_Deal`) is an empty stub.
3. **Optional / Experimental: TRS MIDI IN over the External 1/4" `EXP/CTRL` Jack**
   - The Ampero Mini chassis has no dedicated MIDI jack—only USB-C and a 1/4" TRS `EXP/CTRL` jack connected to `GPIO_AD_B1_01` (Ring / `KEY_EXP_ID_R`) and `GPIO_AD_B1_02` (Tip / `KEY_EXP_ID_L` / `EXPADC2`).
   - Checking `SDK/devices/MIMXRT1052/drivers/fsl_iomuxc.h`: **neither `GPIO_AD_B1_01` nor `GPIO_AD_B1_02` has an `LPUARTx_RX` mux option** (`AD_B1_02` has `LPUART2_TX` only).
   - **However**, both pins mux to **`QTIMER3` capture inputs (`QTIMER3_TIMER1` / `QTIMER3_TIMER2`) and `GPIO1` edge interrupts**. At 31,250 baud (32 µs per bit = 19,200 CPU cycles/bit at 600 MHz!), a **timer-sampled software UART RX** on `GPIO_AD_B1_02` (Tip) is completely feasible when paired with an external 3.3V opto-isolated MIDI-to-TRS adapter!

### 4.2 Layered Implementation Plan

#### Layer 1 — Unified MIDI Parser & Full USB MIDI IN (Immediate Value, Zero Hardware Mod)
- **Files**: `Components/MIDI/MidiProcess.c`, `Components/MIDI/MidiDeal.c`, `Components/MIDI/MIDIOrder_Proc.c`, `MainMCU/Config/config.h`
- **Fix channel-matching bug**: Standardize channel filtering in a shared helper:
  ```c
  static inline bool midi_channel_matches(uint8_t cfg_ch, uint8_t status_byte) {
      return (cfg_ch == 0) || (cfg_ch == ((status_byte & 0x0F) + 1)); // 0 = Omni, 1..16
  }
  ```
- **Unified MIDI Dispatcher**: Route both USB MIDI (`MidiCmdOUTProcess`) and UART/TRS MIDI into a single `MidiDispatchMessage(uint8_t status, uint8_t d1, uint8_t d2)` function so both transports have 100% feature parity.
- **Expanded CC & PC Mapping**:
  - Bank Select (`CC #0` / `CC #32`) + Program Change (`0xC0`) → load preset `0..197` (`P01..P99`, `U01..U99`).
  - Individual module bypass CCs (FX1, FX2, AMP, NR, CAB, EQ, FX3, DLY, REVB) — value `0..63` = OFF, `64..127` = ON.
  - **Snapshot recall**: `CC #69` (Line 6 Helix convention), value `0..3` → Snapshot 1–4 (hooks directly into Plan 3).
  - Expression pedal / Patch volume / Tap Tempo (`CC #64` or configurable) / Tuner toggle / Looper (Rec, Play, Stop, Undo, Half, Rev) / Drum Machine Start-Stop.
  - **User CC Remap Table** (optional Phase 1b): Store a small 32-entry `{cc_num, target_action}` table in unused `FLASH_GLOAB_DATA` (offset `+4 KB`, keeping `GlobalPara_t` untouched) configurable via Global Settings or a MIDI Learn mode.
- **MIDI Clock Sync (`0xF8`, `0xFA`, `0xFC`)**:
  - Measure inter-pulse interval using `MainMCU`'s 1 ms or µs timer over 24 pulses per quarter note (PPQN) with a median/EMA filter.
  - When `MIDI Clock Sync = ON` in Global Settings, compute BPM (`60,000,000 / (avg_us_per_pulse * 24)`), clamp to `40..250 BPM`, and push updated tempo to `MainDSP` (`ADDR_SET_TAP_TIME`) when BPM shifts by ≥0.5 BPM.
  - Map `0xFA` (Start) / `0xFC` (Stop) to optionally start/stop the Drum Machine.

#### Layer 2 — Enable Hardware `LPUART1` UART MIDI IN (Internal DIY DIN/TRS Mod)
- **Files**: `MainMCU/Core/main.c`, `Drivers/UART/UARTMidi.c`, `Components/MIDI/MidiProcess.c`, `Components/MIDI/UsartMidi.c`
- Call `UART_MIDI_Init()` during `MainMCU` peripheral startup (gated by a Global Setting `UART MIDI: ON/OFF` so unused floating RX pins don't inject noise when no mod is installed; also enable internal pull-up on `GPIO_AD_B0_13`!).
- Replace the naive 3-byte framing in `UART_MidiCmdOUTProcess()` with a proper **MIDI 1.0 Byte-Stream State Machine**:
  - Support **Running Status** (data bytes reusing the previous channel status byte).
  - Handle **System Real-Time bytes (`0xF8`–`0xFF`) interleaved anywhere inside a multi-byte channel or SysEx message** without clobbering running status.
  - Safely skip/buffer SysEx (`0xF0`..`0xF7`) with overflow protection.
- Call `UART_MIDI_IN_Process()` every main-loop iteration (~1 ms) to drain the eDMA RX ring buffer into `MidiDispatchMessage()`.

#### Layer 3 — Experimental Soft-UART TRS MIDI IN via `EXP/CTRL` Jack
- **Files**: `Drivers/ADC/adc_sampling.c`, `MainMCU/Input/key.c`, new `Drivers/UART/SoftUartMidi.c`
- Add a new `EXP2ConnectType` option in Global Settings: **`TRS MIDI IN`** (alongside `EXP Pedal`, `Single FS`, `Dual FS`).
- When `TRS MIDI IN` is selected:
  - Disable ADC polling on `EXPADC2` (`GPIO_AD_B1_02`) and disable switch debouncing on `KEY_EXP_ID_L/R`.
  - Re-mux `GPIO_AD_B1_02` (Tip) to `GPIO1_IO18` input with internal pull-up and **falling-edge IRQ** (MIDI idle = HIGH `3.3V`, start bit = LOW `0V`).
  - On falling edge (start bit): disable the GPIO IRQ, arm a dedicated hardware timer (`QTIMER3` or `PIT` channel at highest non-audio IRQ priority) for `1.5 × 32 µs = 48 µs` (center of bit 0), then sample 8 data bits + stop bit every `32.0 µs`, push completed byte into a 256-byte lock-free ring buffer, and re-enable the falling-edge IRQ.
  - Feed the ring buffer into the exact same MIDI 1.0 byte-stream state machine from Layer 2!
- **Electrical Safety Warning (Must be documented for end users)**:
  - Standard MIDI is a **5 mA current loop** (5V or 3.3V). Never connect raw 5V MIDI directly to the `EXP/CTRL` jack!
  - Users must use a tiny **external opto-isolated adapter** (e.g., 6N138 / H11L1 powered from the jack's Ring 3.3V pull-up or external 3.3V, outputting clean 0–3.3V CMOS idle-high UART on Tip).

### 4.3 Verification Plan
1. **USB MIDI**: Send PC, CC0+PC, module bypass CCs, CC #69, and 120 BPM MIDI Clock from a Linux/macOS host (`amidi` / `mido` Python script) across channels 1, 16, and Omni; verify zero channel off-by-one errors and steady BPM lock.
2. **UART MIDI**: Inject 31,250 baud test streams with Running Status and interleaved `0xF8` clock bytes via a USB-TTL 3.3V adapter on `GPIO_AD_B0_13` (and on `GPIO_AD_B1_02` for Layer 3); verify 0% dropped bytes over 10,000 back-to-back messages while GUI and audio run at 80% DSP load.

---

## 5. Plan 3: Helix-Style Zero-Latency "Snapshots"

### 5.1 Why Normal Preset Switching Has Latency — And Why Snapshots Have Zero Dropout

When switching presets today (`ADDR_SET_PRESET_PARA` / `ADDR_SET_ALGOR_PARAM`), `MainDSP` sets `_param.algorithm_init_flag = 1` and calls `gradual_check()`. That triggers:
1. 256-sample (~5.8 ms) fade-out.
2. `AlgorBinCopy()` reloading binary plugins into ITCM + `fun_init()` clearing delay/reverb memory.
3. 10 silent frames (~14.5 ms) + fade-in → **>20 ms audible gap & killed reverb/delay trails**.

By contrast, look at `MainDSP/Audio/app_msg_process.c:902` (`ADDR_SET_PARA`):
- Directly updating `algorithm_list[slot].param_val[p]`, `algorithm_list[slot].off_on`, `_param.algorithm_vol`, and `_param.tap_tempo` **does NOT trigger `gradual_check()`, does NOT call `fun_init()`, and does NOT reload ITCM**.
- The new parameters take effect on the **very next 64-sample audio block** (≤1.45 ms worst-case latency, **0 ms audio dropout**, and **full delay/reverb spillover trails preserved**!).

### 5.2 Snapshot Data Model & Non-Breaking Flash Storage

#### Design Choices
- **4 Snapshots per Preset (`S1`–`S4`)** — matches Ampero Mini's 2 onboard footswitches + optional 2-button external CTRL footswitch (4 direct-access switches!) and keeps RAM/Flash compact.
- **What a Snapshot controls**:
  - Bypass state (`off_on` bitmask) of all 9 effect blocks (`FX1`..`REVB`).
  - Up to **32 parameter overrides** per snapshot (or full 9 × 15 `uint16_t` parameter array = 270 bytes; storing the **full parameter table** is actually simpler, faster, and supports changing *every* parameter in the preset simultaneously with zero tracking bugs!).
  - Patch Volume (`algorithm_vol`), Tap Tempo (`tap_tempo`), and Global/Patch EQ toggle.
  - Snapshot Name (8 chars, e.g., `"CLEAN"`, `"CRUNCH"`, `"LEAD"`, `"AMBIENT"`) + LED/UI accent color index.
- **Exception / Guardrail**:
  - **Cannot change Effect Model (`algor_id`) or Cab IR index (`ALG_CAB` param 0)** inside a Snapshot, because changing an algorithm reloads ITCM and changing a Cab IR re-runs `ir_fft_init()` with `gradual_check()`. The UI will visibly lock algorithm-type and IR-slot selectors as "Preset-level (shared across snapshots)".

#### Struct Size & Flash Layout (Zero Impact on `PresetPara_t`!)
```c
typedef __PACKED_STRUCT {
    uint16_t magic;            // 0x534E ('SN') when valid, 0xFFFF when uninitialized
    uint8_t  version;          // 1
    uint8_t  color_id;         // UI badge color (0..7)
    char     name[8];          // Short snapshot label
    uint16_t bypass_mask;      // Bits 0..8 = off_on for FX1..REVB
    uint16_t patch_vol;        // 0..100
    uint16_t tap_tempo_x10;    // BPM * 10 (e.g. 1200 = 120.0 BPM; 0 = inherit preset)
    uint16_t reserved;
    uint16_t param_val[9][15]; // 270 bytes: full parameter snapshot for all 9 blocks
    uint16_t crc16;            // Integrity check
} SnapshotSlot_t;              // Total = 292 bytes

typedef __PACKED_STRUCT {
    uint8_t        default_snap; // 0..3 loaded when preset is recalled
    uint8_t        flags;        // bit0: auto-save edits vs discard on snap switch
    uint16_t       reserved;
    SnapshotSlot_t snap[4];      // 4 * 292 = 1,168 bytes
} PresetSnapshots_t;             // Total = 1,172 bytes (~1.14 KB per preset)
```

- **Where to store it in Flash**:
  - `FLASH_RSER_BANK_DATA` (`0x00778000`, 480 KB) currently uses only `0x00000..0x0D704` (55,044 B for 99 user presets).
  - Reserve **`FLASH_USER_SNAPSHOT_START = FLASH_RSER_BANK_DATA_START_ADDER + (128 * 1024)`** (`0x00798000`).
  - `99 user presets × 1,172 B = 116,028 B` (~113.3 KB) → occupies `0x00798000`–`0x007B453C`, leaving **>230 KB still free** in `FLASH_RSER_BANK_DATA` (reserved for Plan 5 extended presets!).
  - **Backward compatibility**: Existing `PresetPara_t` (556 B) stays 100% untouched. When loading a preset whose Snapshot magic != `0x534E`, auto-initialize `S1`–`S4` in RAM as clones of the base preset.

### 5.3 Atomic Zero-Latency DSP Protocol (`LPSPI1`)

Each `LPSPI1` packet is 96 bytes (~35 decoded payload bytes after nibble encoding), so sending all changed parameters individually could span 2–5 SPI transactions (~2–5 ms) if applied immediately—causing staggered parameter jumps across several audio frames.

**Solution — Double-Buffered Atomic Commit on `MainDSP`**:
1. Add 3 new `LPSPI1` command IDs in `MainDSP/Audio/app_msg_process.c` & `MainMCU/Audio/dsp_realtime_control.c`:
   - `ADDR_SNAPSHOT_BEGIN` (`0x30010050`): clears a staging buffer `snap_stage` in `MainDSP` DTCM (~320 B) and stores `bypass_mask`, `patch_vol`, `tap_tempo`.
   - `ADDR_SNAPSHOT_DELTA` (`0x30010051`): appends up to 8 `(uint8_t slot, uint8_t param_idx, uint16_t value)` tuples per SPI packet into `snap_stage`. **Only changed parameters** between the current Snapshot and the target Snapshot are sent! (Typically 5–15 changed params = **1–2 SPI packets = <0.5 ms transfer time**!).
   - `ADDR_SNAPSHOT_COMMIT` (`0x30010052`): sets `snap_stage.ready = 1`.
2. **Atomic execution in `PendSV`**:
   - At the top of `msg_process_task()` inside `PendSV_Handler`, before `audio_process_task()` runs, check `if (snap_stage.ready)`:
     - Loop over `snap_stage.count` deltas and write `algorithm_list[slot].param_val[p] = val` (skipping `ALG_CAB` param 0 as a safety guard).
     - Apply `bypass_mask` to `algorithm_list[i].off_on` (for `DLY`/`REVB` with trails enabled, only mute wet-in/dry-mix cleanly via existing spillover logic).
     - Update `_param.algorithm_vol` (already ramped smoothly by `volume_control_float()` to prevent clicks!).
     - Clear `snap_stage.ready = 0`.
   - Every single parameter changes on the **exact same sample boundary**!
3. **Click-Free Parameter Smoothing**:
   - Check sensitive parameters (AMP Gain, AMP Master, EQ band gains, Volume) during testing: if any closed-source `ADSP_Algor` binary clicks on a large 1-frame jump, add an optional lightweight 2-frame (~3 ms) linear slew helper in `MainDSP` (`param_slew_table[]`) for gain/level parameters while keeping bypass/switch params instantaneous.

### 5.4 Control Triggers & UI Integration

- **Footswitch Integration** (`MainMCU/Input/fs_process.c`, `MainMCU/Input/FS_FunDef.c`):
  - Add a new **Snapshot Footswitch Mode** (selectable alongside Patch Mode and Stomp Mode):
    - **Onboard FS1 / FS2**: Short press recalls `S1` / `S2` (or `Snap -` / `Snap +` cycling `S1→S2→S3→S4`); Press FS1+FS2 together = Tuner (unchanged).
    - **External Dual CTRL Footswitch**: Direct recall of `S3` / `S4` (giving 4-snapshot single-stomp access with a standard $20 dual TRS footswitch!).
  - Also allow assigning individual footswitches in Stomp/CTRL mode to `Snapshot 1..4` or `Snapshot Toggle (A/B)`.
- **MIDI Trigger** (from Plan 2):
  - `CC #69` value `0..3` → calls `RecallSnapshot(val)` immediately!
- **GUI** (`MainMCU/GUI/Screens/preset_home_screen.c`, `preset_edit_screen.c`, `preset_save_screen.c`):
  - Display an interactive 4-pill bar `[ S1 ][ S2 ][ S3 ][ S4 ]` on the Home and Edit screens (touchable to switch snapshots directly on screen).
  - Turning any knob or toggling any block edits the active Snapshot in RAM immediately (with a dirty `*` indicator); pressing **Save** writes both `PresetPara_t` (synced with `default_snap`) and `PresetSnapshots_t` to Flash.

### 5.5 Verification Plan
1. **Latency & Dropout Measurement**: Feed a continuous 440 Hz sine wave into Input, switch between Snapshot 1 (Clean, DLY ON, REVB ON) and Snapshot 2 (High-Gain, +12 dB gain jump, EQ boost, DLY bypassed with trails) while recording the analog output at 48 kHz; inspect waveform in Audacity to confirm **0 ms silent gap**, **continuous reverb/delay tails**, and **no DC pop/click**.
2. **Stress Test**: Rapidly fire `CC #69` alternating `0, 1, 2, 3` every 50 ms for 60 seconds; verify SPI queue never stalls and GUI remains responsive.
3. **Backward Compatibility**: Upgrade from stock V2.2 with existing user presets in Flash; verify all 99 user presets load identically and factory reset cleanly clears both presets and snapshots.

---

## 6. Plan 4: NAM A2 Lite Support (Neural Amp Modeler Architecture 2 Lite)

### 6.1 Why Existing "Clone" Support Cannot Run NAM A2 Lite Directly

Inspecting `MainDSP/Audio/namClo.c`, `MainDSP/Audio/app_algorithm.c`, and `MainMCU/Audio/dsp_realtime_control.c`:
- Stock Ampero Mini "Sound Clone" (`CloneNam_t`) is a **fixed 8,192-byte** blob (`uint32_t Clone_NamData[2048]`) with a proprietary `"VTSI"` header (not open-source `.nam` JSON/WaveNet).
- `ADSP_LoadCloneData()` sends strictly `256 × 32 B = 8,192 B` over `LPSPI1` into `MainDSP`'s fixed `Clone_Nam_data[2048]` buffer, which is consumed by closed-source `ADSP_Algor` binary plugins (`Algor >= 55`).
- **NAM Architecture 2 (A2) Lite** (modern open-source Neural Amp Modeler A2 WaveNet Lite / Slim / Nano architectures with dilated causal 1D convolutions, gated/FiLM activations, and optional slim channel counts `ch = 4..8`) has completely different math and typically requires **16 KB – 120 KB** of weights (fp32) or **8 KB – 60 KB** (fp16/int8).

**Conclusion**: NAM A2 Lite must be implemented as a **native open-source C/CMSIS-DSP inference engine inside `MainDSP`**, wired into `algorithm_list_load()` exactly like the existing open-source `ALG_CAB` (`cabinet_ir.c`) bypasses `AlgorBinCopy()`!

### 6.2 Real-Time CPU & Memory Feasibility on `MIMXRT1052` @ 600 MHz

Let's verify the hard math for a 64-sample audio block (`1,451.25 µs` = `870,748` CPU cycles at 600 MHz):

#### Compute Budget (Cortex-M7 FPv5-SP-D16 Single-Precision FPU)
- Cortex-M7 dual-issue pipeline with `VFMA.F32` (fused multiply-accumulate) achieves **~1.2–1.8 cycles per MAC** on well-unrolled 4×4 matrix-vector / 1D-conv inner loops when input activations & delay ring buffers sit in **zero-wait-state DTCM** and weights are sequential in L1 D-Cache (32 KB D-Cache, 32-byte cache lines).
- Consider representative NAM A2 Lite WaveNet topologies (e.g., 2 WaveNet stages, `kernel_size = 3`, dilations `1, 2, 4, 8, 16, 32` or `1..64`):
  - **Nano / Ultra-Lite (`C = 4` channels, 2 blocks × 6–8 layers)**: ~1,500–2,200 MACs/sample → 96k–140k MACs/block → **~180k–280k cycles ≈ 0.30–0.47 ms (~21%–32% DSP load)**.
  - **A2 Lite (`C = 6..8` channels, 2 blocks × 5–7 layers, gated/tanh/SiLU)**: ~3,500–5,500 MACs/sample → 224k–352k MACs/block → **~400k–620k cycles ≈ 0.67–1.03 ms (~46%–71% DSP load)**.
  - **Standard/Full NAM (`C = 16`, 10+8 layers)**: ~22,000 MACs/sample → ~1.4M MACs/block → **~2.5 ms (>170% DSP load — NOT feasible in real time on 600 MHz M7)**.
- **Key Takeaway**: **NAM A2 Lite / Nano / Slim models (`≤ 5,000 MACs/sample`) are comfortably feasible in real time** alongside CAB IR + EQ + DLY + REVB, leaving ~25%–55% DSP headroom for the rest of the chain!

#### Memory Budget on `MainDSP`
| Component | Size | Placement |
| :--- | ---: | :--- |
| Native NAM A2 Lite C Engine Code (`nam_a2_engine.c`) | ~12–20 KB | ITCM `FIRMWARE_ROM` (**88 KB free!**) |
| Ring Buffers (dilated conv history) & Layer Scratchpads | ~6–10 KB | `AMP_RAM_MEM` DTCM (`0x2001B800`, **10 KB dedicated to AMP!**) |
| Active Model Weights (fp32 or dequantized fp16→fp32) | Up to 128 KB | `AMP_SDRAM` (`0x81FC0000`, **256 KB dedicated to AMP!**) |
| Optional Pre-Weight Cache (for instant switching) | Up to 128 KB | Remaining half of `AMP_SDRAM` |

Notice how cleanly this fits: **`AMP_RAM_MEM` (10 KB DTCM)** and **`AMP_SDRAM` (256 KB SDRAM)** are *already allocated and completely unused* whenever a native AMP model runs instead of a closed-source `ADSP_Algor` AMP binary!

### 6.3 Architecture & Implementation Plan

#### Step 1 — Compact Binary Model Format (`.nama2`) & PC Converter Tool
- Create `Tools/nam_to_a2bin.py` (Python 3, zero heavy dependencies):
  - Parses standard open-source `.nam` JSON files (Architecture 2 Lite WaveNet / FiLM / Slim / Nano configs).
  - **Validates CPU & RAM budget at conversion time**: Computes exact `MACs/sample`, DTCM ring-buffer bytes, and weight bytes; rejects models that exceed Ampero Mini's real-time budget (e.g., `> 5,500 MACs/sample` or `> 128 KB` weights) with a clear diagnostic message.
  - **Sample-Rate Handling (48 kHz → 44.1 kHz)**: Most `.nam` models are trained at **48 kHz**, while Ampero Mini runs at **44.1 kHz**.
    - Option A (zero DSP overhead): Warn user or support native 44.1 kHz-trained models; optionally store `model_sr` in header.
    - Option B (recommended for 48 kHz models): Apply a lightweight polyphase / 2-tap cubic-Hermite or short-FIR resampling wrapper only if `model_sr == 48000` (costs ~2–3% DSP), OR re-calibrate dilation/pre-emphasis at conversion time. Document exact tonal accuracy tradeoff and offer a toggle in the converter.
  - **Weight Packing & Optional fp16 Storage**:
    - Pack weights in **layer-major, SIMD-friendly 4-aligned layout** (pre-transposed so the Cortex-M7 inner loop reads weights sequentially without striding!).
    - Support **IEEE 754 `fp16` storage in Flash** (halves Flash footprint and `LPSPI1` transfer time!), expanding to `fp32` into `AMP_SDRAM` during model load using Cortex-M7 hardware `VCVTB.F32.F16` (`__builtin_arm_vcvt` / CMSIS).
  - Emit a self-describing binary header:
    ```c
    typedef struct {
        uint32_t magic;            // 0x32414D4E ('NMA2')
        uint16_t format_ver;       // 1
        uint16_t arch_type;        // WaveNet A2 Lite, Gated, FiLM, etc.
        uint32_t sample_rate;      // 44100 or 48000
        uint32_t flags;            // bit0: fp16_weights, bit1: has_head_bias, ...
        float    input_gain_db;    // Calibration level (dBu -> digital)
        float    output_gain_db;
        uint8_t  num_blocks;       // e.g., 2
        uint8_t  reserved[3];
        uint32_t total_weight_bytes;
        uint32_t crc32;
        /* Followed by block descriptors + packed weights */
    } NamA2Header_t;
    ```

#### Step 2 — High-Speed Native Inference Engine on `MainDSP`
- **New files**: `MainDSP/Audio/nam_a2_engine.h`, `MainDSP/Audio/nam_a2_engine.c`, `MainDSP/Audio/nam_a2_activations.h`
- **Block-Oriented Execution (64 samples at once!)**:
  - Process an entire 64-sample block per layer (`layer 0..L-1`) instead of sample-by-sample across all layers!
  - **Why this is huge on Cortex-M7**: Each layer's weights (~1–4 KB) stay **100% resident in the 32 KB L1 Data Cache** across all 64 samples, turning SDRAM bandwidth from a bottleneck into a single sequential burst read per layer!
- **Optimization Checklist**:
  - Keep all dilated causal delay ring buffers (`max_dilation + 64` samples × `C` channels) in `AMP_RAM_MEM` DTCM (`0x2001B800`).
  - Unroll channel inner loops `4×` (for `C=4, 8`) using `float` accumulators (compiled with `-O3 -ffast-math -mcpu=cortex-m7 -mfpu=fpv5-sp-d16`).
  - Use branchless fast rational approximations for activations (accurate to `< 1e-4`, ~8–12 cycles vs ~120 cycles for `libm tanhf()`):
    - Fast `tanh(x)`: Padé `[3/2]` or `[5/4]` clamped to `[-4.97, 4.97]`: `x * (27 + x^2) / (27 + 9*x^2)` (or higher-order `[7/6]` for amp-grade accuracy).
    - Fast `sigmoid(x)`: `0.5f + 0.5f * fast_tanh(0.5f * x)`.
    - Fast `SiLU(x)` / `HardSwish` / `LeakyReLU` as required by A2 Lite activation metadata.
  - Add a **3-band Post-Tone Stack** (Bass/Mid/Treble biquad EQ) + **Input Gain** + **Output Level** + **Noise Gate trim** driven by `algorithm_list[ALG_AMP].param_val[0..5]`, so the user's AMP knobs work naturally on any loaded NAM A2 Lite model!
- **Hook into `MainDSP/Audio/app_algorithm.c`**:
  - Reserve new native AMP algorithm IDs (e.g., `AMP_ALGOR_NAM_A2_LITE = 90`) in `algorithm_list_load()`.
  - When `algor == AMP_ALGOR_NAM_A2_LITE`, skip `AlgorBinCopy()` and bind `fun_init = nam_a2_init` and `fun_process = nam_a2_process` (exact same pattern as `ALG_CAB` / `cabinet_ir.c`).

#### Step 3 — Variable-Length `LPSPI1` Model Loader & Flash Storage
- **Flash Storage (`MainMCU`)**:
  - Allocate a dedicated **512 KB NAM A2 Model Store** at the unused upper tail of `FLASH_APP` (e.g., `0x005E0000`–`0x00660000`, since `MainMCU.bin` ends around `0x00507400` leaving >850 KB margin!), OR share `FLASH_RSER_CLONE_NAM_DATA` (`0x00660000`, 128 KB → 4 × 32 KB fp16 slots).
  - Using `0x005E0000` (512 KB, 16 × 32 KB slots in fp16 = **up to 64 KB fp32 equivalent per model!**) preserves all existing factory/user Clone slots intact while holding 16 full NAM A2 Lite rigs.
  - Guard the `MainMCU` linker script (`MainMCU/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.ld.S` / `pack_usb.py`) with a size assertion so `MainMCU.bin` can never collide with `0x005E0000`.
- **Variable-Length `LPSPI1` Protocol**:
  - Add `ADDR_NAM_A2_LOAD_BEGIN` (total size, CRC32, header), `ADDR_NAM_A2_LOAD_CHUNK` (offset + 32 B payload), `ADDR_NAM_A2_LOAD_COMMIT` (verify CRC32, expand fp16→fp32 into `AMP_SDRAM`, reset ring buffers).
  - At `LPSPI1` transfer rate, a 32 KB fp16 model (~1,024 chunks) transfers in **~35–60 ms** during a preset change (and **0 ms** if the next preset uses the same NAM A2 slot ID — cache the active slot ID on `MainDSP`!).
- **Model Upload to Device**:
  - Add a custom USB MIDI SysEx command (in `Components/MIDI/MidiProcess.c`) + companion CLI script `Tools/upload_nama2.py` to flash `.nama2` files directly into slots `0..15` over standard USB-C without needing Hotone's closed-source PC Editor!

### 6.4 Verification Plan
1. **Desktop Bit-Exact Validation**: Compile `nam_a2_engine.c` natively on Linux/macOS (`gcc -O3`) inside `Tests/` and compare its output against Python/PyTorch reference inference on a test guitar DI clip — target **ESR (Error-to-Signal Ratio) < 0.001** (and verify fp16 weight quantization ESR delta < 0.0005).
2. **On-Target Profiling**: Using Plan 1's **DSP Load (%) Display**, benchmark 3 model sizes (Nano `C=4`, Lite `C=6`, Lite `C=8`) on real hardware and record exact µs/frame and % load.
3. **Full Chain Test**: Run NAM A2 Lite + 1024-pt Cabinet IR + Stereo Delay + Reverb simultaneously at <85% DSP load with zero audio glitches.

---

## 7. Plan 5: Any Effect in Any Block (e.g., 3 Reverbs in a Chain)

### 7.1 Root Architectural Bottleneck (Deep Dive)

Today, Ampero Mini has 9 fixed effect modules (`FX1`, `FX2`, `AMP`, `NR`, `CAB`, `EQ`, `FX3`, `DLY`, `REVB`) whose signal-chain *order* can be permuted (`ModuleOrder[9]`), but **only one instance of each category can exist**.

Why? Look at `Components/Effects/ADSP_Algor.c` and `MainDSP/Project/Memory/memory_layout.h`:
- All 248 stock effects (except `CAB` IR) are **precompiled, position-dependent ARM Thumb-2 binary blobs** linked at **hardcoded absolute addresses** per category:

| Category | Fixed ITCM Code Address | Fixed DTCM State Address | Fixed SDRAM Buffer Address |
| :--- | :---: | :---: | :---: |
| `FX1` | `0x00023800` (25 KB) | `0x20016C00` (9 KB) | `0x80780000` (512 KB) |
| `FX2` | `0x00029C00` (25 KB) | `0x20019000` (10 KB) | `0x803F0000` (192 KB) |
| `AMP` | `0x00030000` (25 KB) | `0x2001B800` (10 KB) | `0x81FC0000` (256 KB) |
| `NR` | `0x00036400` (5 KB) | `0x2001E000` (2 KB) | — |
| `CAB` (Native C) | `FIRMWARE_ROM` | `0x2001E800` (2 KB) | `VOIDEO_SDRAM` |
| `EQ` | `0x0003C800` (10 KB) | `0x2001F000` (2 KB) | — |
| `FX3` | `0x0003F000` (25 KB) | `0x2001F800` (4 KB) | `0x80800000` (1 MB) |
| `DLY` | `0x00045400` (15 KB) | `0x20020800` (4 KB) | `0x80420000` (3 MB) |
| `REVB` | `0x00049000` (25 KB) | `0x20021800` (10 KB) | `0x80720000` (384 KB) |

Because a stock `REVB` binary has literal-pool pointers hardcoded to `0x00049000` (code), `0x20021800` (DTCM), and `0x80720000` (SDRAM reverb tank), loading a second stock `REVB` binary into another address would immediately crash or corrupt the first reverb's state!

### 7.2 Evaluation of Three Architectural Approaches

| Approach | How It Works | Pros | Cons | Verdict |
| :--- | :--- | :--- | :--- | :--- |
| **A. Runtime Context-Swap of Legacy Blobs** | Copy DTCM/SDRAM state in & out of the fixed slot on every 64-sample frame | Works for closed-source blobs without binary patching | Swapping 384 KB `REVB` or 3 MB `DLY` SDRAM per 1.45 ms frame exceeds memory bandwidth; only viable for tiny DTCM-only plugins (`EQ`/`NR`, 2 KB) | **Partial** (only for small DTCM-only legacy effects) |
| **B. Static Binary Relocation of `ADSP_Algor`** | Offline Python tool disassembles Thumb-2 blobs, patches literal-pool addresses & `MOVW`/`MOVT` pairs to target N generic slots | Could theoretically reuse closed-source stock algorithms | Fragile (risk of misidentifying data vs. pointers, computed jumps, PC-relative tables); legally/practically brittle to maintain across 248 blobs | **Not Recommended** as primary path |
| **C. Hybrid Generic-Slot Engine + Native Open-Source Multi-Instance DSP Library** | Refactor signal chain into **N generic slots** (`N = 9`) with a clean `EffectInstance_t` API + dynamic DTCM/SDRAM arena. Native C effects (Reverbs, Delays, Drives, EQs, Mod, Cab IR, NAM A2 Lite) support **unlimited instances** in any slot; legacy `ADSP_Algor` plugins still run with **at-most-1 instance per legacy category** | 100% safe, zero binary-patching crashes, full backward compatibility with all 248 stock effects, unlocks 3+ Reverbs, 4+ Delays, dual Cabs, dual NAM/Drives, clean open-source ecosystem | Requires writing/porting a core set of high-quality open-source C/C++ DSP effects (Reverb, Delay, Drive, Mod, EQ, Comp) | **Recommended** |

### 7.3 Detailed Architecture (Recommended Hybrid Approach C)

#### Phase 1 — Generic N-Slot Pipeline & Dynamic Memory Arenas (`MainDSP`)
- **Files**: `MainDSP/Audio/app_algorithm.h`, `MainDSP/Audio/app_algorithm.c`, `MainDSP/Audio/app_audio_process.c`
- **Refactor `algorithm_list[9]`**:
  - Currently indexed by fixed category enum (`ALG_FX1 = 0 .. ALG_REVB = 8`) with `ModuleOrder[]` indirection.
  - Change to **9 position-ordered generic slots** (`slot[0]..slot[8]`):
    ```c
    typedef struct EffectVTable {
        uint16_t effect_id;
        uint8_t  category;         // FX1, DRV, AMP, CAB, EQ, MOD, DLY, REVB, ...
        uint8_t  is_native;        // 1 = multi-instance native C; 0 = legacy ADSP_Algor
        uint32_t dtcm_bytes;       // Required per-instance DTCM state
        uint32_t sdram_bytes;      // Required per-instance SDRAM delay/reverb tank
        uint8_t  est_cpu_pct;      // Static CPU load estimate for UI budgeting
        void (*init)(void *state, void *sdram_buf, uint16_t *params);
        void (*process)(void *state, float *inL, float *inR, float *outL, float *outR,
                        uint16_t *params, uint16_t block_len);
    } EffectVTable_t;

    typedef struct {
        uint8_t  category;
        uint16_t effect_id;
        uint8_t  off_on;
        uint8_t  is_native;
        void    *dtcm_state;       // Allocated from native arena (or fixed legacy slot)
        void    *sdram_buf;        // Allocated from SDRAM arena (e.g. 384 KB reverb tank)
        const EffectVTable_t *vtable;
        uint16_t param_val[15];
    } GenericSlot_t;
    ```
- **Dynamic Per-Patch Arena Allocator (Zero Fragmentation)**:
  - On preset load (`algorithm_list_load()`), reset two bump allocators:
    - **Native SDRAM Pool (~4.5 MB)**: Uses `VOIDEO_SDRAM` free space (~1.84 MB) PLUS any legacy SDRAM regions (`FX1_SDRAM`, `DLAY_SDRAM`, `REVB_SDRAM`, `FX3_MOD_SDRAM`) whose legacy category is **not** used in the current preset! (For example, if a preset uses 3 Native Reverbs and 0 legacy `DLY`/`REVB`, >4 MB of SDRAM is available for 3+ rich stereo FDN/Shimmer reverb tanks!)
    - **Native DTCM Pool**: Uses any unused legacy DTCM slots (`FX1_RAM`..`REVB_RAM`, up to 63 KB total!) whose legacy category is not loaded in the current preset!
  - **Enforcement Rule**:
    - Native effects (`is_native == 1`): Can be placed in **any** of the 9 slots, **any number of times** (e.g., 3 Reverbs, 3 Delays, 2 Drives, 2 EQs), bounded only by the DTCM/SDRAM arena and DSP CPU % budget!
    - Legacy `ADSP_Algor` effects (`is_native == 0`): Can be placed in **any** slot position, up to **1 active instance per legacy category** (because its fixed ITCM/DTCM/SDRAM slot is occupied while loaded).

#### Phase 2 — Core Open-Source Multi-Instance Native DSP Effect Suite
Place native multi-instance DSP engines in `MainDSP/Audio/NativeFX/` (executed from `FIRMWARE_ROM` ITCM, where ~88 KB is free—expandable further by reclaiming unused `DRUM`/`TUNER` ITCM if needed):
1. **Native Reverbs** (enables the exact "3 Reverbs in a chain" goal!):
   - *Room / Hall / Plate*: 8-channel Hadamard Feedback Delay Network (FDN) with modulated allpass diffusers + damping filters (~120 KB SDRAM tank, ~1.5 KB DTCM, ~6–8% DSP per instance → **3 simultaneous stereo reverbs cost only ~20–24% DSP!**).
   - *Cloud / Shimmer Reverb*: FDN + dual pitch-shifted feedback tap (~180 KB SDRAM, ~10% DSP).
2. **Native Delays**:
   - *Digital / Analog / Tape / Ping-Pong / Reverse Delay*: Stereo interpolated circular buffer in SDRAM (up to 2 s = 352 KB SDRAM, ~512 B DTCM, ~3–5% DSP per instance).
3. **Native Multi-Instance Cabinet IR**:
   - Refactor existing `MainDSP/Audio/cabinet_ir.c` from global static state to a `CabIrState_t *state` struct → immediately unlocks **Dual Cab IRs** (stereo L/R or blended cabs)!
4. **Native EQ / Dynamics / Drives / Modulation**:
   - Parametric & 10-Band Graphic EQ (biquad cascade, ~2% DSP), Compressor/Gate (~2% DSP), Overdrive/Fuzz (oversampled soft/hard clipper + tone stack, ~4–6% DSP), Chorus/Flanger/Phaser/Tremolo (~3–5% DSP).
5. **NAM A2 Lite** (from Plan 4): Automatically plugs into the exact same `EffectVTable_t` interface!

#### Phase 3 — Extended Preset Format & `LPSPI1` Protocol
- **Backward-Compatible Preset Storage**:
  - Keep `PresetPara_t` (556 B) intact for standard 1-per-category presets.
  - Add an **Extended Slot Table** (`PresetExtSlots_t`, ~64 bytes/preset: magic `0x4558`, 9 × `{category, effect_id, is_native, reserved}`, CRC16) stored in `FLASH_RSER_BANK_DATA` right after the Snapshot table (`0x007B8000`, `99 × 64 B = 6.3 KB`).
  - When `PresetExtSlots_t` magic is absent, `MainMCU` transparently falls back to the standard 1-per-category mapping from `PresetPara_t`!
- **`LPSPI1` Protocol**:
  - Add `ADDR_SET_SLOT_CONFIG` (`0x30010060`): sends `{slot_idx (0..8), category, effect_id, is_native}` to `MainDSP`.
  - `ADDR_SET_PARA`, `ADDR_SET_ALGOR_OFF_ON`, and **Plan 3 Snapshots** simply address `slot_idx (0..8)` instead of hardcoded category IDs!

#### Phase 4 — `MainMCU` UI & CPU Load Gating
- **Files**: `MainMCU/GUI/Screens/preset_edit_screen.c`, `MainMCU/GUI/Screens/preset_home_screen.c`, `MainMCU/GUI/Widgets/`
- **Two-Step Effect Picker on Each Slot**:
  - Tapping a block in `preset_edit_screen.c` now offers a **[Category]** selector bar (`FX1 / DRV / AMP / CAB / EQ / MOD / DLY / REVB / NAM`) above the model list, instead of locking that slot to a single category.
  - Dynamically update the block's color and icon on the 9-slot chain bar based on the chosen category (so 3 Reverbs show 3 purple `REVB` blocks with distinct model labels, e.g., `Plate → Hall → Shimmer`).
- **Smart Conflict & Resource Gating (Powered by Plan 1!)**:
  - Gray out legacy `ADSP_Algor` models whose legacy category is *already* in use in another slot (with a tooltip `"Legacy slot in use — choose Native"`).
  - Check remaining DTCM/SDRAM arena space AND predicted CPU load (`current_dsp_load_pct + effect.est_cpu_pct < 92%`) before activating a new block, preventing users from accidentally overloading `MainDSP`.

### 7.4 Phased Rollout Strategy for Plan 5
1. **Milestone 5A**: Refactor `MainDSP` `algorithm_list[]` to `GenericSlot_t[9]` + arena allocator while keeping 100% identical stock behavior (verified by running all 99 factory presets).
2. **Milestone 5B**: Port `cabinet_ir.c` to multi-instance + implement first 2 Native multi-instance effects (FDN Reverb & Stereo Delay). Prove **3 simultaneous Reverbs** running smoothly with <35% DSP load.
3. **Milestone 5C**: Update `MainMCU` UI category picker, `PresetExtSlots_t` Flash persistence, and Snapshot compatibility.
4. **Milestone 5D**: Incrementally expand the Native open-source effect library (Drives, EQs, Mod, Dynamics, NAM A2 Lite).

---

## 8. Cross-Cutting Concerns & Safety Guidelines

### 8.1 Flash Map After All 5 Features

```text
0x00000000 - 0x0001FFFF  (128 KB)  Bootloader                [UNCHANGED]
0x00020000 - 0x0007FFFF  (384 KB)  Firmware Update Staging   [UNCHANGED]
0x00080000 - 0x005DFFFF (5504 KB)  MainMCU.bin (~4637 KB)    [+867 KB headroom]
0x005E0000 - 0x0065FFFF  (512 KB)  [NEW] NAM A2 Lite Models  (16 × 32 KB fp16 slots)
0x00660000 - 0x0067FFFF  (128 KB)  Legacy User Clones        [UNCHANGED]
0x00680000 - 0x006DFFFF  (384 KB)  Factory Cab IRs           [UNCHANGED]
0x006E0000 - 0x006FFFFF  (128 KB)  User Cab IRs              [UNCHANGED]
0x00700000 - 0x00777FFF  (480 KB)  Factory Presets (54 KB)   [UNCHANGED]
0x00778000 - 0x00797FFF  (128 KB)  User Presets (55 KB)      [UNCHANGED]
0x00798000 - 0x007B7FFF  (128 KB)  [NEW] User Snapshots      (99 × 1.17 KB = 113 KB)
0x007B8000 - 0x007BFFFF   (32 KB)  [NEW] Extended Slot Maps  (99 × 64 B = 6.3 KB)
0x007C0000 - 0x007EFFFF  (192 KB)  Free User Flash Reserve
0x007F0000 - 0x007F0FFF    (4 KB)  GlobalPara_t (250 B)      [UNCHANGED]
0x007F1000 - 0x007FDFFF   (52 KB)  [NEW] MIDI CC Map & Ext Global Settings
0x007FE000 - 0x007FEFFF    (4 KB)  EXP Pedal Calibration     [UNCHANGED]
0x007FF000 - 0x007FFFFF    (4 KB)  Update Flag               [UNCHANGED]
```

### 8.2 Hotone PC Editor Compatibility
- Because `PresetPara_t` (556 B), `GlobalPara_t` (250 B), `CloneNam_t`, and `IRWav_t` keep their exact byte layouts and Flash addresses, **the stock Hotone PC Editor continues to work** for firmware flashing (`Tools/Output/*.bin`), IR loading, and standard preset editing.
- New capabilities (`.nama2` uploading, Snapshot backup/restore, Extended Slot editing, MIDI CC map backup) can be exposed over clean vendor-specific **USB MIDI SysEx** commands with open-source Python CLI/WebMIDI tools (`Tools/ampero_cli.py`).

### 8.3 Safe Testing & Recovery Discipline
- **Never touch `FLASH_BOOTLOAD` (`0x00000000`) or `FLASH_FIRMWARE_UPDATE` (`0x00020000`)**: The stock USB DFU / bootloader recovery path remains intact even if an experimental `MainMCU` or `MainDSP` build crashes.
- **Host-side unit testing (`make test`)**: Every new algorithm (`nam_a2_engine.c`, FDN Reverb, MIDI 1.0 parser, Snapshot delta encoder, Flash layout struct size checks via `_Static_assert`) should have a host-compiled unit test under `Tests/` executed on every build before flashing hardware.
- **Compile-time Guardrails**: Add `_Static_assert` checks for every packed Flash struct (`PresetPara_t == 556`, `GlobalPara_t == 250`, `SnapshotSlot_t`, `NamA2Header_t`) and linker/script assertions preventing `MainMCU.bin` from overflowing into `0x005E0000`.
