# Ampero Mini Firmware — High-Level Technical Architecture

This document provides an architectural overview of the **Ampero Mini V2.2** firmware: its dual-processor hardware platform, subsystem responsibilities, audio and control data flows, repository layout, and firmware packaging pipeline.

For register-level, memory-map, protocol, and DSP implementation details, see [FIRMWARE_INTERNALS.md](FIRMWARE_INTERNALS.md). For Linux/macOS build instructions, see [BUILD.md](BUILD.md).

---

## 1. Dual-MCU Hardware Platform

The Ampero Mini uses **two identical NXP i.MX RT1052** (`MIMXRT1052DVL6B`, ARM Cortex-M7 @ 600 MHz with single-precision FPv5 FPU and 512 KB on-chip FlexRAM) processors, each paired with its own **32 MB external SDRAM** (SEMC) and **8 MB QSPI NOR Flash** (W25Q64 via FlexSPI):

- **MainMCU** acts as the **system controller & human-interface processor** (touchscreen GUI, footswitches/knobs/EXP pedal, USB Audio/MIDI interface, drum machine synthesis, tuner, preset/IR/clone Flash storage, and firmware update host).
- **MainDSP** acts as the **dedicated real-time audio effects engine** (audio codec I/O, 9-module reorderable guitar effects chain, cabinet IR convolution, neural amp/pedal clone inference, global EQ, and 50s/100s SDRAM looper).

```mermaid
flowchart LR
    subgraph EXT["External I/O"]
        GUITAR["Instrument / Line In & Out"]
        USBHOST["PC / Mobile Host (USB 2.0 HS)"]
        UI["480x800 LCD + Capacitive Touch"]
        CTRL["Footswitches, Encoder, EXP Pedal, ADC"]
        UARTM["UART MIDI"]
    end

    subgraph MCU["MainMCU (i.MX RT1052 @ 600 MHz)"]
        MCU_UI["emWin GUI (eLCDIF + Touch)"]
        MCU_SM["App State Machine & Preset Manager"]
        MCU_USB["USB Composite Audio + MIDI"]
        MCU_DRUM["Drum Machine Synth"]
        MCU_TUNER["Pulse Tuner (tunerlib3)"]
        MCU_FLASH["W25Q64 8MB Flash (Presets, IRs, Clones)"]
        MCU_SDRAM["32 MB SDRAM (Assets, GUI Heap, VRAM)"]
    end

    subgraph DSP["MainDSP (i.MX RT1052 @ 600 MHz)"]
        DSP_CODEC["CS4272 Codec (SAI1 eDMA, 44.1 kHz)"]
        DSP_CHAIN["9-Slot Effects Chain + Global EQ"]
        DSP_CAB["Cabinet IR (1024-pt Partitioned FFT)"]
        DSP_LOOP["Looper (24 MB SDRAM Buffer)"]
        DSP_ALGOR["ADSP_Algor Plugin Store (1.97 MB)"]
        DSP_FLASH["W25Q64 8MB Flash (DSP Boot & App)"]
    end

    UI <--> MCU_UI
    CTRL --> MCU_SM
    UARTM <--> MCU_SM
    USBHOST <--> MCU_USB
    MCU_SM <--> MCU_FLASH
    MCU_UI <--> MCU_SDRAM

    MCU_SM -- "LPSPI1 DMA (Control, Params, IR/Clone, FW Update)" --> DSP_CHAIN
    MCU_DRUM -- "DRUM_SYNC GPIO" --> DSP_LOOP
    MCU_USB <-->|"LPSPI3 eDMA 30 MHz (Full-Duplex Stereo Audio)"| DSP_CODEC
    MCU_DRUM -->|"Mixed into LPSPI3 Audio"| DSP_CODEC

    GUITAR <--> DSP_CODEC
    DSP_CODEC <--> DSP_CHAIN
    DSP_CHAIN <--> DSP_CAB
    DSP_CHAIN <--> DSP_LOOP
    DSP_ALGOR --> DSP_CHAIN
    DSP_CHAIN <--> DSP_FLASH
```

---

## 2. Responsibility Split

| Domain | MainMCU | MainDSP |
| --- | --- | --- |
| **Core Clock & Memory** | 600 MHz Cortex-M7, 320 KB ITCM, 128 KB DTCM, 64 KB OCRAM, 32 MB SDRAM | 600 MHz Cortex-M7, 320 KB ITCM, 160 KB DTCM, 32 KB OCRAM, 32 MB SDRAM |
| **Audio Interfaces** | USB Audio Class (Play/Rec, 44.1 kHz) + LPSPI3 Slave (30 MHz) | CS4272 Audio Codec via SAI1 eDMA (44.1 kHz, 64-frame blocks) + LPSPI3 Master |
| **Real-Time Audio Processing** | Drum machine synthesis, USB playback + drum mixing, tuner pitch detection | Input gain/pre-processing, 9-slot effects chain, Cab IR convolution, Global EQ, Looper, output limiting & level metering |
| **Effect Algorithms** | Parameter metadata, UI labels, defaults, preset storage, EXP pedal mapping | Dynamic loading & execution of precompiled Thumb-2 plugins (`ADSP_Algor`) + native Cab IR & Global EQ |
| **Control & UI** | 480×800 RGB565 emWin GUI (14 screens), capacitive touch, footswitches, rotary encoder, expression pedal, USB MIDI + PC editor protocol, UART MIDI | SPI slave command parser (`LPSPI1`), DSP work-state transitions, mute/fade ramping, overload & CPU timing telemetry |
| **Non-Volatile Storage** | Owns factory & user presets, factory & user IRs, NAM/Clone data, global settings, EXP calibration, update flags | Boots its own application image from its local W25Q64 Flash; receives DSP updates from MainMCU over `LPSPI1` |

---

## 3. High-Level Audio Signal Path

Audio runs synchronously in **64-sample stereo frames** at **44.1 kHz** (~1.45 ms per frame), clocked by the audio codec (`CS4272` on `MainDSP` `SAI1`):

```mermaid
flowchart LR
    IN["CS4272 ADC (SAI1 RX DMA)"] --> GAIN["Input Gain & Pre-Process"]
    GAIN --> PRE{"Looper PRE?"}
    PRE -- "Yes" --> LPRE["Looper Record / Play / Overdub"]
    LPRE --> CHAIN["9-Slot Effects Chain (Configurable Order)"]
    PRE -- "No" --> CHAIN

    subgraph CHAIN["9-Slot Effects Chain (MainDSP)"]
        M1["FX1"] --> M2["FX2 / DRV"] --> M3["AMP / Clone"] --> M4["NR"] --> M5["IR / CAB"] --> M6["EQ"] --> M7["FX3 / MOD"] --> M8["DLY"] --> M9["REVB"]
    end

    CHAIN --> GEQ["Global EQ & Post-Process"]
    GEQ --> POST{"Looper POST?"}
    POST -- "Yes" --> LPOST["Looper Record / Play / Overdub"]
    LPOST --> MIX["Mix Drum + USB Playback (from MainMCU via LPSPI3)"]
    POST -- "No" --> MIX
    MIX --> VOL["Global Volume & Output Fade"]
    VOL --> OUT["CS4272 DAC (SAI1 TX DMA)"]

    GAIN -. "USB Dry" .-> USBSEL["USB Rec Source Select (Dry / Wet)"]
    GEQ -. "USB Wet" .-> USBSEL
    USBSEL -->|"LPSPI3 TX (30 MHz)"| MCU_USB["MainMCU USB Audio IN"]
    MCU_PLAY["MainMCU USB Audio OUT + Drum Synth"] -->|"LPSPI3 RX (30 MHz)"| MIX
```

Key design points:
- **Zero-wait-state execution**: All DSP code and active effect plugin binaries run out of **ITCM** (`0x00000000`), while per-frame audio buffers and active plugin state reside in **DTCM** (`0x20000000`). Large delay lines, reverb tanks, and the looper buffer live in cached **SDRAM** (`0x80000000`).
- **Clickless switching**: Preset changes, bypass toggling, and module reordering are synchronized through an input/output fade-out → mute → swap → fade-in state machine (`input_gradual_process` / `output_gradual_process`) so switching produces no pops or clicks.
- **CPU overload protection**: If a DSP frame misses its ~1.45 ms deadline 5 consecutive times, `MainDSP` reports overload telemetry to `MainMCU`, which displays the DSP overload warning dialog (`MainMCU/GUI/Notifications/dsp_overload_warning.c`).

---

## 4. High-Level Control & UI Architecture

`MainMCU` uses a **cooperative super-loop + interrupt-driven event architecture** (bare-metal, no RTOS):

1. **Interrupt Layer**:
   - `SysTick` (1 kHz): System clock (`SysTime`), screen sleep timer, CPU utilization counter.
   - `TMR2` (10 kHz / 100 µs): Periodic scanning/tick flag (`TimeTaskFlag`) driving parameter sync (`AlogParaPro_1ms`), hardware input polling, and overload checks.
   - `TMR4` (2 kHz / 500 µs): Drum machine rhythm sequencer & `DRUM_SYNC` GPIO beat pulse to `MainDSP`.
   - `TMR3` + `GPIO1_IO21`: Zero-crossing pulse period capture for the hardware tuner.
   - `GPIO3_IO03` + `LPI2C1`: GT9xx capacitive touch interrupt & coordinate read.
   - `LCDIF`: Vertical-blank (`CurFrameDone`) interrupt confirming emWin double-buffer page flips.
   - `LPSPI3` eDMA → `PendSV`: Full-duplex audio frame exchange with `MainDSP` (USB audio + drum mixing).
   - `USB_OTG1`: High-speed USB Audio streaming and USB MIDI packets.

2. **Application State Machine** (`MainMCU/Core/app_state_machine.c`):
   Each of the **14 UI screens/modes** (`POWER_ON`, `NORMAL_WORKING`, `EDIT`, `SAVE`, `TUNER`, `DRUM`, `LOOP`, `CTRL_EXP_SET`, `GLOBAL`, `FACTORY_RESET`, `EXP_CALIBRATION`, `HARDWARE_TEST`, `UPDATE`, `LOCKED`) registers four callbacks: `TaskInit`, `TaskDeInit`, `Task1ms`, and `TaskProcess` (message handler).

3. **Inter-MCU Synchronization** (`MainMCU/Audio/dsp_realtime_control.c` ↔ `MainDSP/Audio/app_msg_process.c`):
   Whenever a preset is loaded, a parameter knob/EXP pedal moves, a module is toggled, or an IR/NAM file is changed, `MainMCU` sends framed command packets over `LPSPI1` DMA to `MainDSP`. `MainDSP` queues incoming commands and applies them safely at the start of the `PendSV` audio task (`msg_process_task()`).

---

## 5. Repository Structure

```text
.
├── Makefile                        # Open-source Linux/macOS GNU Make build system
├── MainDSP/                        # DSP core firmware (NXP i.MX RT1052 #2)
│   ├── Audio/                      # Audio loop, algorithm loader, looper, GlobalEQ, SPI msg parser
│   ├── Board/                      # Clocks, pin mux, MPU/cache config, IRQ handlers
│   ├── Config/                     # DSP config macros & W25Q64 Flash partition map
│   ├── Core/                       # main(), PendSV audio trigger, state machine, timers
│   ├── State/                      # Power-on and normal-operation states
│   └── Project/                    # Keil .uvprojx, Memory/ (memory_layout.*, .scf, .ld.S)
├── MainMCU/                        # Control/UI core firmware (NXP i.MX RT1052 #1)
│   ├── Audio/                      # Parameter metadata, defaults, DSP SPI control, ID maps
│   ├── Board/                      # Clocks, pin mux, MPU/cache config, IRQ handlers
│   ├── Config/                     # Packed preset/global structs, product config, Flash map
│   ├── Core/                       # main(), 14-state machine, message queue, assert UI
│   ├── GUI/                        # emWin display driver, 14 screens, dialogs, 172 asset files
│   ├── Input/                      # Footswitches, encoder, keys, ADC filter, EXP pedal, touch
│   └── Project/                    # Keil .uvprojx, Memory/ (memory_layout.*, .scf, .ld.S)
├── Components/                     # Shared/reusable middleware components
│   ├── Drum/                       # Drum synthesizer engine, styles, tones, PCM drum samples
│   ├── Effects/                    # ADSP_Algor.c (248 binary DSP plugins) + native cabinet_ir.c
│   ├── MIDI/                       # USB/UART MIDI protocol & PC Editor command dispatcher
│   ├── Tuner/                      # Tuner processing + prebuilt tunerlib3.lib
│   └── USB/                        # Composite USB Audio Play/Rec + MIDI device class
├── Drivers/                        # Low-level peripheral & board drivers (Codec, Display, Flash,
│                                   # FlexSPI, GPIO, I2C, SAI, SPI, Touch, UART, ADC)
├── SDK/                            # NXP MIMXRT1052 SDK, CMSIS (Core + DSP), USB stack, emWin
│   └── devices/MIMXRT1052/gcc/     # GNU AS startup & ARMCC runtime compatibility shims
├── Tools/                          # Build helpers, USB firmware packager, algorithm converter,
│   ├── uvprojx_to_mk.py            # Syncs Keil .uvprojx -> GNU Make rules
│   ├── fix_armcc_lib.py            # Normalizes ARMCC5 .lib ELF symtabs for GNU ld
│   ├── pack_usb.py                 # Packages MCU + DSP + IR + Bank into USB FRMW .bin
│   ├── convert_algor.py            # Legacy -> Ampero Mini ADSP_Algor index converter
│   ├── Bin/                        # Application images & factory SysWavIR.bin / SysBank.bin
│   └── Output/                     # Final USB upgrade .bin packages
└── Docs/                           # Technical documentation & dependency SHA-256 manifest
```

---

## 6. Firmware Image & USB Packaging Pipeline

Neither processor executes in-place (XIP) from Flash. On every boot, the resident bootloader (stored at Flash `0x00000000`–`0x0007FFFF`) reads a **28-byte application header** at Flash offset `0x00080000`, copies the **ITCM segment** to `0x00000000` and the **SDRAM segment** to `0x80000000`, and jumps to `Reset_Handler`.

```mermaid
flowchart TD
    DSP_ELF["MainDSP.elf"] -->|objcopy| DSP_ROM["VECTOR_ROM_MP_0x00000000 (ITCM)"]
    DSP_ELF -->|objcopy| DSP_SDRAM["VOIDEO_MEMORY_SDRAM_Name_0x800000000 (SDRAM)"]
    MCU_ELF["MainMCU.elf"] -->|objcopy| MCU_ROM["VECTOR_ROM_MP_0x00000000 (ITCM)"]
    MCU_ELF -->|objcopy| MCU_SDRAM["VOIDEO_MEMORY_SDRAM_Name_0x800000000 (SDRAM)"]

    DSP_ROM & DSP_SDRAM -->|pack_usb.py| DSP_BIN["Tools/Bin/MainDSP.bin (28B hdr + ITCM + SDRAM)"]
    MCU_ROM & MCU_SDRAM -->|pack_usb.py| MCU_BIN["Tools/Bin/MainMCU.bin (28B hdr + ITCM + SDRAM)"]

    MCU_BIN & DSP_BIN & IR["Tools/Bin/SysWavIR.bin"] & BANK["Tools/Bin/SysBank.bin"] -->|pack_usb.py| USB["Tools/Output/Ampero_Mini_firmware_V2.2_YYYYMMDD.bin (FRMW USB Package)"]
```

During a USB firmware upgrade, the PC Editor sends the `FRMW` package over USB MIDI SysEx to `MainMCU`, which writes:
- Segment 0 (`MainMCU.bin`) to `MainMCU` Flash `0x00080000`,
- Segment 1 (`MainDSP.bin`, padded to satisfy 90-byte frame / 4096-byte sector transfer boundaries) over `LPSPI1` (`ADDR_UPDATE_FW`) to `MainDSP` Flash `0x00080000`,
- Segment 2 (`SysWavIR.bin`) to `MainMCU` factory IR Flash (`0x006A0000`), and
- Segment 3 (`SysBank.bin`) to `MainMCU` factory preset Flash (`0x00720000`).
