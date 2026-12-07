# Helix-Style Zero-Latency Snapshots (`S1`–`S4`)

Every user preset (`U01`–`U99`) on Ampero Mini now supports **4 instantaneous, zero-dropout Snapshots (`S1`, `S2`, `S3`, `S4`)**.

Unlike normal preset switching—which fades out, reloads effect binaries into ITCM (`AlgorBinCopy()`), resets delay/reverb memory, and creates a >20 ms audio gap—switching Snapshots updates all 9 block bypass states, all changed block parameters, Patch Volume, and Tap Tempo **atomically on the exact same 64-sample audio frame (`≤ 1.45 ms`, 0 ms audio dropout)** while **preserving full delay and reverb spillover trails**.

---

## 1. What a Snapshot Stores

Each Snapshot (`SnapshotSlot_t`, `292` bytes, protected by CRC-16-CCITT) captures:
- **Bypass state (`bypass_mask`)** for all 9 effect blocks (`FX1..REVB`)
- **All parameter values (`param_val[9][15]`)** across all 9 blocks
- **Patch Volume** (`0..100`)
- **Tap Tempo** (`240..1500 ms` = `40..250 BPM`)

### Guardrail (Preset-Level Parameters)
- **Effect Model (`LoadAlgorNum[]`)** and **Cabinet IR slot (`CAB` Param 0)** stay preset-level across `S1`–`S4`, because changing an algorithm reloads ITCM and changing an IR slot re-runs `ir_fft_init()`. Both `MainMCU` and `MainDSP` enforce this guard automatically.

---

## 2. How to Recall & Edit Snapshots

1. **Touchscreen (`Home` Screen)**:
   - Tap **`S1`**, **`S2`**, **`S3`**, or **`S4`** directly below the preset name to switch Snapshots instantaneously.
   - Any knob tweak, parameter edit, or block bypass toggle applies to the active Snapshot in RAM immediately (switching `S1 → S2 → S1` retains your live edits).
   - Pressing **Save** saves both the preset (`PresetPara_t`) and all 4 Snapshots (`PresetSnapshots_t`, with the active Snapshot set as the preset's default Snapshot) to Flash.

2. **MIDI (`CC 92`, over USB-C MIDI or optional Hardware UART MIDI IN)**:
   - `CC 92` value `0..3` → Recall **`S1`..`S4`** immediately
   - `CC 92` value `126` → Previous Snapshot (`S4 ← S1`)
   - `CC 92` value `127` → Next Snapshot (`S1 → S4`)

3. **External Footswitch (`Global → EXP2/FS`)**:
   - Assign External Left / Right Footswitches to **`Snap 1`**, **`Snap 2`**, **`Snap 3`**, **`Snap 4`**, **`Snap -`**, or **`Snap +`** (indices `23..28`, fully backward-compatible with all existing `0..22` assignments).

---

## 3. Non-Breaking Flash Layout & Atomic `LPSPI1` Protocol

- **Flash Partition (`MainMCU/Config/FlashSpaceConfig.h`)**:
  - Stock `PresetPara_t` (`556 B`) is **100% untouched** (full backward compatibility with stock V2.2 user presets & PC Editor).
  - User Snapshots are stored in the unused upper tail of `FLASH_RSER_BANK_DATA` at **`0x00798000`** (`FLASH_USER_SNAPSHOT_START_ADDER = FLASH_RSER_BANK_DATA_START_ADDER + 128 KiB`): `99 × 1,172 B = 116,028 B` (`0x00798000..0x007B453C`), leaving >230 KiB free and automatically wiped on Factory Reset.
  - Legacy presets with no saved Snapshot block automatically initialize `S1`–`S4` in RAM as clones of the base preset.
- **Atomic `LPSPI1` Protocol (`MainDSP/Audio/app_msg_process.c` & `MainMCU/Audio/dsp_realtime_control.c`)**:
  - `ADDR_SNAPSHOT_BEGIN` (`0x30010051`): Stages `bypass_mask`, `patch_vol`, `tap_tempo_ms`.
  - `ADDR_SNAPSHOT_DELTA` (`0x30010052`): Streams **only changed parameters** (up to 7 tuples per SPI packet → typically 1–2 SPI packets = `<0.5 ms`!).
  - `ADDR_SNAPSHOT_COMMIT` (`0x30010053`): Applies all staged bypasses, parameter deltas, volume, and tempo atomically inside `PendSV_Handler`'s `msg_process_task()` right before `audio_process_task()` renders the next 64-sample block.
