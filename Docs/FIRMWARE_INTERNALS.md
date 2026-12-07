# Ampero Mini Firmware — Detailed Low-Level Internals

This document covers the low-level implementation details of the **Ampero Mini V2.2** firmware across both NXP **i.MX RT1052** (`MIMXRT1052DVL6B`) processors: bootloading, memory & MPU configuration, Flash layout, real-time audio DMA/PendSV execution, dynamic Thumb-2 DSP plugin loading, inter-MCU SPI protocols, USB/GUI/input internals, binary container formats, and GNU GCC / ARMCC ABI details.

For a high-level overview, see [ARCHITECTURE.md](ARCHITECTURE.md). For Linux/macOS build instructions, see [BUILD.md](BUILD.md).

---

## 1. Boot Sequence & Runtime Initialization

Both processors run an identical two-stage startup:

### Stage 1: Resident Bootloader (Flash `0x00000000`–`0x0007FFFF`)
Neither application executes in place (XIP) from QSPI Flash. At power-on, the factory bootloader initializes SEMC (32 MB SDRAM) and FlexSPI (W25Q64 Flash), then reads the **28-byte application header** (`APP_HEADER`, struct `<7I`) at Flash offset `0x00080000`:

| Offset | Field | Value / Meaning |
| --- | --- | --- |
| `0x00` | `rom_flash_start` | `0x0008001C` (start of ITCM payload in Flash) |
| `0x04` | `rom_len` | Byte length of `VECTOR_ROM_MP_0x00000000` (copied to ITCM `0x00000000`) |
| `0x08` | `sdram_flash_start` | `0x0008001C + rom_len` (start of SDRAM payload in Flash) |
| `0x0C` | `sdram_len` | Byte length of `VOIDEO_MEMORY_SDRAM_Name_0x800000000` (copied to SDRAM `0x80000000`) |
| `0x10` | `magic0` | `0x55555555` |
| `0x14` | `magic1` | `0xAAAAAAAA` |
| `0x18` | `magic2` | `0xA5A5A5A5` |

After verifying the magic words and copying both segments into ITCM and SDRAM, the bootloader reads the initial `MSP` (`[0x00000000]`) and `Reset_Handler` (`[0x00000004]`) from the ITCM vector table and branches to the application.

### Stage 2: Application Startup (`Reset_Handler` → `main()`)
Implemented in `SDK/devices/MIMXRT1052/gcc/startup_MIMXRT1052.S` (GCC) and `SDK/devices/MIMXRT1052/arm/startup_MIMXRT1052.s` (Keil):

1. Mask IRQs (`cpsid i`), write `SCB->VTOR = __Vectors` (`0x00000000`), and reload `MSP = __StackTop` (`0x20004C00` on MainMCU, `0x20001000` on MainDSP).
2. Call `SystemInit()` (`SDK/devices/MIMXRT1052/system_MIMXRT1052.c`):
   - Enables FPU full access (`SCB->CPACR |= (3UL << 20) | (3UL << 22)`).
   - Disables `WDOG1`, `WDOG2`, and `RTWDOG` (critical before zeroing 24+ MB of SDRAM).
   - Disables `SysTick` if left running by boot ROM.
   - Enables L1 I-Cache and D-Cache.
3. Run the **copy table** (`__copy_table_start__`..`__copy_table_end__`):
   - **MainMCU**: copies DTCM `.data` from ITCM LMA → `0x20004C00`, `tunerlib.o` code+constdata from SDRAM LMA → `0x81C10000`, and OCRAM `.data` from SDRAM LMA → `0x20200000`.
   - **MainDSP**: copies DTCM `.data` from ITCM LMA → `0x20001000`, and OCRAM `.data` from SDRAM LMA → `0x20200000`.
4. Run the **zero table** (`__zero_table_start__`..`__zero_table_end__`):
   - **MainMCU**: zeroes DTCM `.bss`, 8 MB emWin heap (`NonCacheable`), OCRAM `.bss` (USB + DMA buffers), and 1.5 MB LCD VRAM (`0x81D00000`).
   - **MainDSP**: zeroes DTCM `.bss`, OCRAM `.bss`, all 9 ITCM algorithm code slots, all 9 DTCM algorithm RAM slots, and all 6 SDRAM algorithm buffers (including the 24.192 MB looper buffer).
5. Execute `dsb; isb; cpsie i`, call `__libc_init_array`, and enter `main()`.
6. Inside `main()`:
   - `BOARD_ConfigMPU()` disables & cleans/invalidates caches (making `tunerlib.o` code copied to SDRAM cache-coherent), programs MPU regions 0–8, and re-enables caches.
   - `BOARD_BootClockRUN()` configures ARM PLL (`24 MHz × 100 / 2 = 1200 MHz`, ARM PODF `/2` → **600 MHz** core clock), System PLL (528 MHz), USB1 PLL (480 MHz), and Audio/Video PLLs.

---

## 2. Memory Maps, MPU Regions & Cache Architecture

### Cortex-M7 MPU Configuration (`MainMCU/Board/board.c`, `MainDSP/Board/board.c`)

Both cores configure the MPU identically, with Region 8 added on `MainMCU` for non-cacheable LCD framebuffers:

| Region | Base Address | Size | Attributes (TEX, C, B) | Purpose |
| --- | --- | --- | --- | --- |
| 0 | `0x00000000` | 4 GB | TEX=2, C=0, B=0 (Device) | Default background deny-cache |
| 1 | `0x80000000` | 1 GB | TEX=2, C=0, B=0 (Device) | External memory default |
| 2 | `0x60000000` | 512 MB | TEX=2, C=0, B=0 (Non-XIP) | FlexSPI AHB space |
| 3 | `0x00000000` | 1 GB | TEX=2, C=0, B=0 | Lower address space |
| 4 | `0x00000000` | 512 KB | TEX=1, C=0, B=0 (Normal, Non-Cacheable) | **ITCM** (dedicated 0-wait TCM bus) |
| 5 | `0x20000000` | 512 KB | TEX=1, C=0, B=0 (Normal, Non-Cacheable) | **DTCM** (dedicated 0-wait TCM bus) |
| 6 | `0x20200000` | 512 KB | TEX=1, C=0, B=0 (Normal, Non-Cacheable) | **OCRAM** (DMA-coherent without manual cache flush!) |
| 7 | `0x80000000` | 32 MB | TEX=1, C=1, B=1 (Normal, WB/WA Cached) | **SDRAM** (assets, `ADSP_Algor`, delay/looper buffers) |
| 8 *(MCU only)* | `0x81D00000` | 4 MB | TEX=1, C=0, B=0 (Normal, Non-Cacheable) | **LCD VRAM** (eLCDIF DMA scanout coherent!) |

> **Why OCRAM (`0x20200000`) and LCD VRAM (`0x81D00000`) are critical:** All eDMA buffers (SAI1/SAI2 I2S, LPSPI1/LPSPI3, UART MIDI), USB EHCI descriptors/buffers, and eLCDIF double-buffers are placed in Regions 6 and 8 so peripheral DMA masters never see stale L1 D-Cache lines.

### MainDSP Memory Map (`MainDSP/Project/Memory/memory_layout.h`)

FlexRAM split: **320 KB ITCM** + **160 KB DTCM** + **32 KB OCRAM** = 512 KB.

| Bus | Region | VMA Start | Size | Contents / Usage |
| --- | --- | --- | --- | --- |
| **ITCM** | `VORT_ROM` | `0x00000000` | 1 KB | Vector table (256 entries) |
| **ITCM** | `FIRMWARE_ROM` | `0x00000400` | 141 KB | All MainDSP `.text` + `.data` LMA (~53 KB used) |
| **ITCM** | `FX1_ROM` | `0x00023800` | 25 KB | Fixed execution slot for active FX1 plugin |
| **ITCM** | `FX2_DRV_ROM` | `0x00029C00` | 25 KB | Fixed execution slot for active FX2/DRV plugin |
| **ITCM** | `AMP_ROM` | `0x00030000` | 32 KB | Fixed execution slot for active AMP/Clone plugin |
| **ITCM** | `NR_ROM` | `0x00038000` | 13 KB | Fixed execution slot for active NR plugin |
| **ITCM** | `IR_CAB_ROM` | `0x0003B400` | 1 KB | Reserved IR/CAB slot (native C used instead) |
| **ITCM** | `EQ_ROM` | `0x0003B800` | 19 KB | Fixed execution slot for active EQ plugin |
| **ITCM** | `FX3_MOD_ROM` | `0x00040400` | 20 KB | Fixed execution slot for active FX3/MOD plugin |
| **ITCM** | `DLY_ROM` | `0x00045400` | 15 KB | Fixed execution slot for active DLY plugin |
| **ITCM** | `REVB_ROM` | `0x00049000` | 25 KB | Fixed execution slot for active REVB plugin |
| **ITCM** | `DRUM`/`LOOP`/`Tuner` | `0x0004F400` | 3 × 1 KB | Reserved |
| **DTCM** | `HEAP_RAM` | `0x20000000` | 2 KB | C heap (`__HeapBase`..`__HeapLimit`) |
| **DTCM** | `STACK_RAM` | `0x20000800` | 2 KB | Main stack (`__StackTop = 0x20001000`) |
| **DTCM** | `FIRMWARE_RAM` | `0x20001000` | 87 KB | `.data` + `.bss` (Cabinet IR FFT arrays, audio buffers, msg state; ~83.8 KB used) |
| **DTCM** | `FX1`..`REVB_RAM` | `0x20016C00` | 53 KB | Fixed per-module plugin state RAM (9/9/6/2/1/2/10/4/10 KB) |
| **DTCM** | `DRUM`/`LOOP`/`Tuner` | `0x20024000` | 16 KB | Reserved (5/10/1 KB) |
| **OCRAM** | `ALL_OCRAM` | `0x20200000` | 32 KB | Non-cacheable `MIDI_rec`/`MIDI_send`, SAI1/SAI2 DMA buffers, `NoCacheRam.LSPI` (~27.3 KB used) |
| **SDRAM** | `VOIDEO_SDRAM` | `0x80000000` | 3,904 KB | All `.rodata` including `_acADSP_Algor` (1.97 MB) + OCRAM `.data` LMA (~2.06 MB used) |
| **SDRAM** | `ALGOR_SDRAM` | `0x803D0000` | 64 KB | Reserved |
| **SDRAM** | `FX2_DRV_SDRAM` | `0x803E0000` | 256 KB | FX2/DRV working SDRAM |
| **SDRAM** | `DLAY_SDRAM` | `0x80420000` | 3 MB | Delay line SDRAM |
| **SDRAM** | `REVB_SDRAM` | `0x80720000` | 384 KB | Reverb buffer SDRAM |
| **SDRAM** | `FX1_SDRAM` | `0x80780000` | 512 KB | FX1 working SDRAM |
| **SDRAM** | `FX3_MOD_SDRAM` | `0x80800000` | 128 KB | Reserved |
| **SDRAM** | `LOOP_SDRAM` | `0x80820000` | 24,192 KB | Looper recording buffer (`~23.6 MiB`) |
| **SDRAM** | `AMP_SDRAM` | `0x81FC0000` | 256 KB | AMP/Clone working SDRAM |

### MainMCU Memory Map (`MainMCU/Project/Memory/memory_layout.h`)

FlexRAM split: **320 KB ITCM** + **128 KB DTCM** + **64 KB OCRAM** = 512 KB.

| Bus | Region | VMA Start | Size | Contents / Usage |
| --- | --- | --- | --- | --- |
| **ITCM** | `VORT_ROM` | `0x00000000` | 1 KB | Vector table (256 entries) |
| **ITCM** | `FIRMWARE_ROM` | `0x00000400` | 318.25 KB | All MainMCU + emWin `.text` + `.data` LMA (~292 KB used) |
| **ITCM** | `FX1`..`Tuner_ROM` | `0x0004FD00` | 12 × 64 B | Unused stubs (GC'd) |
| **DTCM** | `HEAP_RAM` | `0x20000000` | 2 KB | C heap |
| **DTCM** | `STACK_RAM` | `0x20000800` | 17 KB | Main stack (`__StackTop = 0x20004C00`) |
| **DTCM** | `FIRMWARE_RAM` | `0x20004C00` | 108 KB | `.data` + `.bss` (~101 KB used) |
| **OCRAM** | `ALL_OCRAM` | `0x20200000` | 64 KB | USB stack RW/ZI (`usb_*.o`, `audio_speaker.o`, `USBD_MIDI.o`), `NonCacheable2.init` (SPI/I2S/UART DMA), `NoCacheRam.LSPI` (~62 KB used) |
| **SDRAM** | `VOIDEO_SDRAM` | `0x80000000` | 28 MB | `.rodata` (4.24 MB GUI fonts/bitmaps/drum PCM) + LMAs for `.tuner_ro`/`.ocram_data` + 8 MB `s_gui_memory` (`NonCacheable`) |
| **SDRAM** | `TUNER_TAB_SDRAM` | `0x81C10000` | 64 KB | `tunerlib.o` code & `.constdata` (~26 KB, copied at boot; called via Thumb-2 long-branch veneers) |
| **SDRAM** | `LCD_VRAM_SDRAM` | `0x81D00000` | 3 MB | Non-cacheable eLCDIF double framebuffer `s_vram_buffer` (`480 × 800 × 2 B × 2 = 1,536,000 B`) |

---

## 3. External QSPI NOR Flash Partition Map (`W25Q64`, 8 MB)

Both MCUs access their respective 8 MB Winbond `W25Q64` Flash chips via FlexSPI (`Drivers/Flash/Main{MCU,DSP}/w25q64_flexspi.c`, 4 KB erase sectors).

### MainMCU Flash (`MainMCU/Config/FlashSpaceConfig.h`)

| Offset | Size | Region | Contents |
| --- | --- | --- | --- |
| `0x00000000` | 128 KB | `FLASH_BOOTLOAD` | Factory bootloader |
| `0x00020000` | 384 KB | `FLASH_FIRMWARE_UPDATE` | Updater/recovery image; last 4 KB (`0x0007F000`) holds `PRODUCT_INFO_ADDR` (`HardwareInfo_t`) |
| `0x00080000` | 5,888 KB | `FLASH_APP` | `MainMCU.bin` (28-byte header + ITCM + SDRAM) |
| `0x00640000` | 128 KB | `FLASH_RSER_CLONE_NAM_DATA` | User NAM/Clone neural models (`CloneNam_t`) |
| `0x00660000` | 384 KB | `FLASH_SYS_IR_WAV_DATA` | Factory Cabinet IRs (`SysWavIR.bin`; last 8 KB reserved for display/touch flags) |
| `0x006C0000` | 128 KB | `FLASH_RSER_IR_WAV_DATA` | User Cabinet IRs (`IRWav_t`, 1024 × `uint32_t` + 32-byte name) |
| `0x006E0000` | 480 KB | `FLASH_SYS_BANK_DATA` | Factory presets (`SysBank.bin`, array of packed `PresetPara_t` = 556 B each) |
| `0x00758000` | 480 KB | `FLASH_RSER_BANK_DATA` | User presets (array of packed `PresetPara_t` = 556 B each) |
| `0x007D0000` | 56 KB | `FLASH_GLOAB_DATA` | Global parameters (`GlobalPara_t`, 250 B packed) |
| `0x007DE000` | 4 KB | `FLASH_EXP_CALIBRATION_DATA` | Expression pedal min/max/trigger calibration (`EXPCalibration_t`) |
| `0x007DF000` | 4 KB | `FLASH_UPDATA_FLAG` | Firmware update status flag |

### MainDSP Flash (`MainDSP/Config/FlashSpaceConfig.h`)
- `0x00000000` (128 KB): Bootloader
- `0x00020000` (384 KB): Firmware updater
- `0x00080000` (5 MB): `MainDSP.bin` (28-byte header + ITCM + SDRAM)
- `0x00580000`+: Reserved data partitions (not used by DSP runtime, which receives IRs/Clones/presets from MainMCU over `LPSPI1`).

### Packed Flash Structures (`MainMCU/Config/config.h`)
All Flash-persisted structs are byte-packed (`typedef __PACKED_STRUCT`):
- **`PresetPara_t` (556 bytes)**: 19-byte `PresetName`, `volPosition`, `PatchVol`, `AlgorProcessSequence[ALGOR_TYPE_NUM]`, `LoadAlgorNum[ALGOR_TYPE_NUM]`, `AlgorPresetPara[ALGOR_TYPE_NUM][15]`, `AlgorOFFON[]`, EXP target assignments, trail/tempo fields, and a trailing 16-bit additive checksum verified byte-by-byte in `Drivers/FlexSPI/FlashDataProcess.c`.
- **`GlobalPara_t` (250 bytes)**: Current bank/preset, input/output gains, USB audio routing & gains, LCD backlight/contrast, MIDI channel, footswitch assignments, drum/looper/tuner defaults, skin/language/sleep settings, and 32-bit CRC.
- **`HardwareInfo_t`**, **`EXPCalibration_t`**, **`GameData_t`**: Packed metadata & calibration blocks.

---

## 4. Real-Time Audio Engine (`MainDSP`)

### Timing & Interrupt Hierarchy
- **Sample rate**: `44,100 Hz` (`SAMP_FREQ_44_1KHZ`), 2 channels (stereo), 32-bit word slots (24-bit audio).
- **Frame size**: `64` stereo sample frames = `AUDIO_FRAME_LEN` (`128` `int32_t` words = **512 bytes**), yielding a hard real-time deadline of **1.451 ms per block**.
- **SAI1 eDMA ISR** (`Drivers/SAI/MainDSP/sai1_edma.c`): Ping-pong double buffers (`I2S_DMA_rec_buff1a/b`, `I2S_DMA_send_buff1a/b`, `I2S_DMA_send_buff3a/b`). Every 64 frames, the DMA completion callback invokes the audio handoff (`app_audio_process.c`):
  1. Copies finished output block (`audio_send_buff1` / `audio_send_buff3`) into the inactive SAI DMA buffer.
  2. Copies newly captured codec input into `audio_rec_buff1`.
  3. Starts a non-blocking **512-byte full-duplex `LPSPI3` eDMA transfer at 30 MHz** (`SpiAudioTransferData(audio_send_buff3, drum_audio_buff, 512)`), sending USB-record audio to `MainMCU` and simultaneously receiving mixed USB-playback + Drum audio into `drum_audio_buff`.
  4. Checks `audio_ready_flag`:
     - If `0`, sets `audio_ready_flag = 1` and triggers **`PendSV`** (`SCB->ICSR = SCB_ICSR_PENDSVSET_Msk`, NVIC priority `5`).
     - If still `1` (previous frame overran its 1.45 ms budget), increments `overload_cnt`; after 5 consecutive overruns sets `_param.audio_process_time = 1500` to trigger MainMCU's DSP overload warning.

### `PendSV_Handler` Execution (`MainDSP/Core/audio_pendsv.c` → `ProcessMain.c`)
`PendSV_Handler` measures microsecond execution time (`audioProcessTime`) and calls `Processmain()`:
1. **`msg_process_task()`**: Drains pending control commands received from `MainMCU` over `LPSPI1` (parameter updates, preset swaps, IR/Clone buffer loads, looper state changes).
2. **`audio_process_task()` → `audio_process()`**:
   - Applies smoothed input gain (`gain_control()`).
   - Runs `input_gradual_process()` (256-step linear fade-out → 10-frame mute → fade-in during preset/chain transitions).
   - Dispatches on `_param.work_state`:
     - `WORK_STATE_ALG_RUNING`: Converts `int32_t` → `float` (`RCPUNIT`), runs `preProcess()` + `preProcessUsb()`, routes Looper in **PRE** or **POST** position, executes `algorithm_process()`, converts back to `int32_t`.
     - `WORK_STATE_MUTE` / `WORK_STATE_BYPASS` / `WORK_STATE_PARALLEL` / `WORK_STATE_GAIN` / `WORK_STATE_CROSS` (diagnostic & mute/bypass modes).
   - Runs `output_gradual_process()`, routes selected Dry/Wet channels to `audio_send_buff3` (`usb_audio_output()`), mixes `drum_audio_buff` (`drum_process()`), applies smoothed `global_vol`, and updates the 3-channel attack/release envelope detectors (`GainDetectorProcess`, 10 ms attack / 500 ms release) used by the GUI level meters.

### 9-Slot Reorderable Effects Chain (`MainDSP/Audio/app_algorithm.c`)
`algorithm_list[9]` represents the 9 effect modules (`FX1`, `FX2/DRV`, `AMP`, `NR`, `CAB`, `EQ`, `FX3/MOD`, `DLY`, `REVB`). Each slot stores `process_sequence` (0..8), `algor` (model ID), `off_on`, `param_val[15]`, `ext_param_val[15]`, and function pointers `fun_init` / `fun_process`.
- Before running the chain, the dry input left channel is saved into `NR_audio_buff` so the Noise Reduction (`ALG_NR`) module can use the clean guitar input as its sidechain detector (on channel R) even when placed after high-gain drive/amp blocks!
- `_param.cab_isolate` supports routing the Cabinet IR (`ALG_CAB`) selectively to left/right outputs (e.g., for running one output to a real guitar cab and the other to FOH/monitors).
- After the 9 modules, `GlobalEQProcess()` and `postProcess()` apply the global EQ and output conditioning.

---

## 5. Dynamic DSP Plugin Loader (`ADSP_Algor`)

Rather than statically linking all 248 effect algorithms into 320 KB of ITCM, `MainDSP` embeds a **1,969,244-byte precompiled plugin archive** (`_acADSP_Algor` in `Components/Effects/ADSP_Algor.c`, stored in `.rodata` in SDRAM) and dynamically loads only the 9 active effects into ITCM!

### Binary Container Format (`AlgorSaveHand_t`, `Tools/convert_algor.py`)
```text
Offset 0x0000: uint32_t checksum      (32-bit additive sum of bytes [4..end])
Offset 0x0004: 9 group index tables in order:
               NR (2), FX1 (60), FX2_DRV (60), AMP (60), IR_CAB (1),
               EQ (7), FX3_MOD (30), DLY (17), REVB (11)   [248 plugins total]
               Each table: uint32_t count, followed by count × { uint32_t offset, uint32_t size }
Offset TAG:    uint32_t format = 0x3035504D ("MP50")
Payload:       Raw position-dependent ARM Thumb-2 machine code blocks
```

Each plugin binary starts with a 20-byte `ALGOR_LIST_t` header:
```c
typedef struct LIST_t {
    const uint8_t      *AlgorName;
    AlgorFunctionInit_t AlgorFunInit;   // Thumb entry point inside the module's fixed ITCM slot
    AlgorFunction_t     AlgorFun;       // Thumb entry point inside the module's fixed ITCM slot
    uint32_t            crc;
    const struct LIST_t *NextList;
} ALGOR_LIST_t;
```

### Runtime Loading (`AlgorBinCopy()` in `MainDSP/Project/Memory/memory_layout.c`)
1. `MemoryAllocationInit()` records the fixed ITCM (`FX1_Program`..`REVB_Program`), DTCM (`FX1_Memory`..`REVB_Memory`), and SDRAM (`FX1_SDRAM_Memory`..`AMP_SDRAM_Memory`) slot base addresses and verifies `AlgorSaveHand->format == 0x3035504D`.
2. When a preset or effect changes (`algorithm_list_load()`):
   - For `ALG_CAB`, it binds the native C functions `IR_CAB_IR_init` and `IR_CAB_IR_process`.
   - For all other modules, `AlgorBinCopy()` zeroes the module's fixed ITCM code slot and DTCM RAM slot, copies the plugin bytes from `_acADSP_Algor + offset + 4` into ITCM, and extracts `AlgorFunInit` / `AlgorFun` from the copied `ALGOR_LIST_t`.
   - **Neural Amp / Pedal Clones**: For `FX1`, `FX2`, or `AMP` with `Algor >= 55`, `fun_init` receives `(param_val, (uint16_t *)Clone_Nam_data)` instead of `&_param.tap_tempo`, passing the 8 KB neural model weights previously uploaded from `MainMCU`.

> **Critical linker invariant:** Because every plugin in `_acADSP_Algor` is linked for absolute ITCM/DTCM/SDRAM addresses (checked by `Tools/convert_algor.py`), the GCC linker script (`MainDSP/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.ld.S`) MUST keep all `*_ROM`, `*_RAM`, and `*_SDRAM` sections at the exact addresses defined in `memory_layout.h`.

---

## 6. Native Audio Subsystems

### Cabinet IR Convolution (`Components/Effects/cabinet_ir.c`)
- **Impulse response**: 1,024 samples (`IR_wav_data[1024]`, 24-bit Q23 fixed-point scaled to float).
- **Algorithm**: Uniformly Partitioned Overlap-Add (UPOLS) FFT convolution:
  - Block size `B = 64` samples, FFT size `N = 128` points, `1024 / 64 = 16` frequency-domain partitions (`ir_fft[16][256]`, `convolution_add_array[16][256]` in DTCM).
  - Uses CMSIS-DSP `arm_cortexM7lfsp_math.lib` FFT & complex MAC routines.
- **Post-IR voicing**: 4-stage cascaded biquad microphone model (e.g., Cond67, Dyn57, etc.), 3-band Bass/Mid/Treble EQ, and variable High-Pass / Low-Pass cuts.

### Looper (`MainDSP/Audio/app_looper.c`)
- **Storage**: Uses the `24,192 KB` `LOOP_SDRAM_Memory` region at `0x80820000`.
- **Capacity**: `LOOPER_MAX_RECORD_SAMPLES = 128 × 689 × 50 = 4,409,600` stereo sample words (~50 s stereo, ~100 s mono at 44.1 kHz).
- **Features**: Record, Play, Overdub (`looper_sup`), Stop, Clear, Undo/Redo, Half-Speed (with linear interpolation), Reverse playback, PRE/POST chain placement, and **Drum-Looper Beat Sync** (`looper_drum_sync()` watches edges on the `DRUM_SYNC` GPIO from `MainMCU` and quantizes loop start/end length to the drum beat period within a 100–500 ms sync window).

### Drum Machine (`Components/Drum/`)
- Executes on **`MainMCU`**: `TMR4` (500 µs tick) advances the step sequencer (`drum_style.c`) and toggles `DRUM_SYNC` (`GPIO1_IO10`) on beat boundaries.
- `drum_tone.c` synthesizes 64-sample audio blocks from PCM sample tables in `drum_data.c`.
- Inside `MainMCU`'s `PendSV_Handler` (`Drivers/SPI/MainMCU/SpiAudio.c`), drum output is summed with USB playback audio, soft-limited (`limter24`), post-processed, and transmitted to `MainDSP` over `LPSPI3`.

### Hardware Tuner (`Components/Tuner/`)
- Analog input zero-crossing comparator pulses trigger `GPIO1_Combined_16_31_IRQHandler` (`GPIO1_IO21`) on `MainMCU`.
- `TMR3` captures pulse intervals into `PEAKTIME[32]`, which is processed by `Components/Tuner/tunerlib3.lib` (`init`, `Display`, `GetPitchName`, `GetSharp`, `GetCentOffsetTarget`, `GetIndexOfPitchName`).
- `tunerlib.o` is placed at `0x81C10000` (`TUNER_TAB_SDRAM`, ~26 KB); because `0x81C10000` exceeds ARM Thumb-2 `BL` ±16 MB range from ITCM `0x0000xxxx`, GNU `ld` automatically emits 8-byte `ldr.w pc, [pc]` long-branch veneers in both directions.

---

## 7. Inter-MCU Communication Protocols

### A. Full-Duplex Digital Audio Link (`LPSPI3` @ 30 MHz)
- **Topology**: `MainDSP` = Master (`Drivers/SPI/MainDSP/spi_audio_master.c`), `MainMCU` = Slave (`Drivers/SPI/MainMCU/SpiAudio.c`).
- **DMA**: Double-buffered eDMA channels (`CH7` / `CH23`) using 4-byte-aligned buffers in non-cacheable OCRAM (`NoCacheRam.LSPI`).
- **Frame**: 512 bytes = 64 stereo 32-bit samples per block, triggered synchronously by `MainDSP` `SAI1` every ~1.45 ms.
- **MCU Audio Interrupt Chain**: `LPSPI3` eDMA RX complete → `SpiAudioSlaveRec()` triggers `MainMCU` `PendSV` (priority 2) → `PendSV_Handler()`:
  1. Scales incoming 32-bit samples (`>> 8`) and pushes them into the USB Audio Record ring buffer (`WriteRecData()`).
  2. Pops 64 stereo frames from the USB Audio Playback ring buffer (`ReadPlayData()`), synthesizes 64 drum frames (`drum_process()`), mixes & limits them, and stages the next 512-byte TX buffer.

### B. Control, Parameter, IR/Clone & Firmware Update Link (`LPSPI1`)
- **Topology**: `MainMCU` = Master (`MainMCU/Audio/dsp_realtime_control.c`, `Drivers/SPI/MainMCU/lpspi1_dma_master.c`), `MainDSP` = Slave (`Drivers/SPI/MainDSP/lpspi1_dma_slave.c`, `MainDSP/Audio/app_msg_process.c`).
- **Flow control**: `MainDSP` drives `GPIO3_IO16` (`LPSPI_IO_SLAVE_FLAG`) to signal slave DMA readiness.
- **Packet framing**: Fixed 96-byte control frames (`SPI_BUFF_LEN = 96`: 17-byte header + payload + 5-byte tail) with transaction types `0x11` (`MIDI_REQUEST_DATA`), `0x12` (`MIDI_SEND_DATA`), and `0x13` (`MIDI_ACK`).
- **Command Address Spaces (`SPI_CMD_ADDR`)**:
  - `0x30010001`–`0x3001002B`: Work state, algorithm selection/order/bypass/params, preset bulk load, IR upload/read (`ADDR_LOAD_IR_DATA`), NAM/Clone upload/read (`ADDR_LOAD_CLONE_DATA`), tap tempo, volumes, USB rec select, input gain, cab isolate, drum BPM, Global EQ, DSP CPU time telemetry.
  - `0x30020001`–`0x30020016`: Looper play/rec volumes, PRE/POST, state, speed, reverse, progress/rec time, drum-loop sync, undo/redo/clear, cab state, DSP firmware version.
  - `0x30030001`–`0x30030004`: Boot select, DSP firmware update (`ADDR_UPDATE_FW`, 90-byte data frames), run check, drum pin test.

---

## 8. USB Audio/MIDI, GUI & Input Subsystems (`MainMCU`)

### Composite USB Device (`Components/USB/MainMCU/AudioPlayRecMIDIDeviceClass/`)
- **Identifiers**: `VID = 0x84EF`, `PID = 0x0080`, USB 2.0 High-Speed (`USB_OTG1`, bare-metal `USB_STACK_BM`).
- **Interfaces (4)**: Audio Control, Audio Streaming OUT (isochronous playback, 192 B max packet), Audio Streaming IN (isochronous record, 192 B max packet), and USB MIDI Streaming (Bulk OUT 256 B / Bulk IN 64 B).
- **PC Editor & MIDI Protocol** (`Components/MIDI/MidiProcess.c`, `MidiDeal.c`, `MIDIOrder_Proc.c`): Handles standard MIDI CC/PC messages (both USB MIDI and `UARTMidi.c`) plus proprietary SysEx commands for the Hotone PC Editor (preset read/write/rename, real-time parameter editing, IR/NAM import, and USB firmware flashing).

### emWin Display & Touch (`MainMCU/GUI/`)
- **Display**: 480×800 RGB565 (`16 bpp`, ST7701 panel initialized via `Drivers/Display/st7701_panel.c`), driven by NXP `eLCDIF` using 2 framebuffers (`s_vram_buffer`, `1,536,000 B`) in non-cacheable SDRAM `0x81D00000`.
- **Vsync**: `LCDIF_IRQHandler` catches `kELCDIF_CurFrameDone` and calls `GUI_MULTIBUF_Confirm()` for tear-free buffer swaps.
- **emWin Library**: Prebuilt `SDK/middleware/emwin/emWin_library/emWin_M4F.lib` (V5.38) backed by an 8 MB GUI heap (`s_gui_memory` in SDRAM) and 172 compiled font/image asset `.c` files in `.sdram_rodata`.
- **Touch**: Goodix GT9xx (`Drivers/Touch/MainMCU/gt9xx_touch.c`, `LPI2C1`, IRQ on `GPIO3_IO03`) with fallback support for FocalTech FT6236U.

### Main Loop & State Machine (`MainMCU/Core/main.c`, `app_state_machine.c`)
After hardware initialization, `main()` runs a cooperative loop:
1. `StateMsgProcess()` — dispatches queued UI/button/footswitch/encoder/touch messages to the active screen's `TaskProcess` handler (14 registered states).
2. `USB_Volume_GainCalculate()`, `MIDI_IN_EncodingSend()`, `MIDI_OUT_Process()` — services USB Audio gain and USB/UART MIDI queues.
3. Screen sleep timer check (dims LCD backlight after idle timeout).
4. `MIDIOrder1ms()` & `GuiProc1ms()` — runs MIDI timed tasks and the active screen's `Task1ms` + `GUI_Exec()`.
5. When `TMR2` sets `TimeTaskFlag`: runs `ResourcesWarning1ms()` (DSP overload alert) and `AlogParaPro_1ms()` (pushes pending parameter/EXP changes to `MainDSP` over `LPSPI1`).

---

## 9. USB Firmware Package Format (`Tools/pack_usb.py`)

A USB upgrade `.bin` file in `Tools/Output/` has the following binary layout:

```text
[0x00..0x2F]  48-byte USB_HEADER (<4sIHBBHH16s16s):
                magic        = "FRMW"
                payload_len  = len(segment_table + all 4 segments)
                release_type = 3 ('V' release) or 1 ('B' beta)
                minor, major = version bytes (e.g. 2, 2 for V2.2)
                reserved     = 0
                checksum     = sum(payload) & 0xFF
                model        = "Ampero Mini\0..." (16 bytes)
                extra        = { 1, patch, 0... } (16 bytes)

[0x30..0x4F]  32-byte SEGMENT_TABLE (<8I): 4 × (offset_from_payload_start, length)
                [0] MainMCU.bin  (max 5,888 KB)
                [1] MainDSP.bin  (max 5,120 KB, padded with 0xFF for 90B frame / 4096B sector boundary)
                [2] SysWavIR.bin (max 376 KB, preserving top 8 KB display/touch flags)
                [3] SysBank.bin  (max 480 KB)

[0x50..end]   Concatenated segment payloads
```

> **DSP transfer padding (`dsp_usb_segment`):** During a USB update, `MainMCU` forwards `MainDSP.bin` in 90-byte data frames and erases/writes 4096-byte Flash sectors. `pack_usb.py` pads the DSP segment with `0xFF` bytes so the final 90-byte frame lands cleanly inside the announced sector count.

---

## 10. GNU GCC Toolchain & ABI Compatibility Notes

To link the GCC-compiled sources cleanly with the three ARMCC5 prebuilt `.lib` archives (`emWin_M4F.lib`, `tunerlib3.lib`, `arm_cortexM7lfsp_math.lib`), the open-source build enforces exact binary compatibility:

| Compatibility Requirement | How It Is Handled |
| --- | --- |
| **Hard-FP SP-only & short enums** | `-mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard -fshort-enums` matches the `.ARM.attributes` tags of all three `.lib` archives. |
| **ARMCC5 `.symtab` ordering** | `Tools/fix_armcc_lib.py` reorders `STB_LOCAL` symbols before global symbols in `arm_cortexM7lfsp_math.lib` and remaps all `R_ARM_*` relocation indices into a build-dir `.a` copy. |
| **ARMCC5 section names** | Both `.ld.S` linker scripts explicitly collect `i.*`, `". text"`, `.rev16_text`, `.revsh_text`, `.rrx_text` into `.text`, and `.constdata*`, `.conststring*` into `.sdram_rodata`. |
| **AEABI & `__hardfp_*` helpers** | `SDK/devices/MIMXRT1052/gcc/armcc_compat.c` wraps `__aeabi_memcpy*`/`memmove*`/`memset*`/`memclr*` (accounting for `__aeabi_memset`'s swapped `(dest, n, c)` arguments) and tail-calls `ceil`/`floor`/`sqrt` from `__hardfp_ceil`/`floor`/`sqrt` (matching `vmov d0, r0, r1` hard-FP double passing verified in `emWin_M4F.lib`). |
| **MainDSP DTCM/OCRAM split** | Keil's `.ANY (+RW +ZI)` automatically spilled overflow RAM from 87 KB DTCM into 32 KB OCRAM. In GNU LD, `MainDSP`'s `.ld.S` explicitly routes `sai1_edma.o` and `sai2_edma.o` RW/ZI into non-cacheable `OCRAM`, keeping all real-time DSP modules in 0-wait-state DTCM with >5 KB headroom in both regions. |
| **Packed struct layout** | All `__packed typedef struct` declarations were updated to CMSIS `typedef __PACKED_STRUCT` (compatible with both ARMCC and GCC), verified byte-exact (`sizeof(PresetPara_t) == 556` matching `Tools/Bin/SysBank.bin`). |
