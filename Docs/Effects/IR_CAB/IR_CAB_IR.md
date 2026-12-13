# IR_CAB_IR

**IR_CAB_IR** is a 52-byte no-op placeholder binary in `ADSP_Algor.bin` occupying the `IR_CAB[0]` plugin slot. Both its `init` and `process` entry points consist of a single Thumb `bx lr` return instruction. On the Ampero Mini hardware, cabinet impulse-response convolution, microphone modeling, position offsets, and low/high cut filtering are implemented natively in `MainDSP` firmware (`cabinet_ir.h`) rather than loaded as a relocatable plugin from `ADSP_Algor.bin`; `MainDSP/Audio/app_algorithm.c` overrides `ALG_CAB` directly to bind the built-in `IR_CAB_IR_init` and `IR_CAB_IR_process` symbols.

## Metadata & Slot Mapping

| Slot | Internal Name | Binary Size | ITCM Base | DTCM Base | SDRAM Base | `init` Addr | `process` Addr |
| :--- | :--- | ---: | :--- | :--- | :--- | :--- | :--- |
| `IR_CAB[0]` | `IR_CAB_IR` | 52 B | `0x0003B400` | `0x2001D400` (`IR_CAB_RAM`) | None | `0x0003B423` | `0x0003B425` |

## Parameters (Knobs)

All 7 MCU parameters are defined by `MainMCU/Audio/ir_cab_parameters.c` for the native firmware IR engine and are unused by this 52-byte binary stub:

| Knob Index | MCU Name | Scaling Formula / Curve | DSP Role |
| :--- | :--- | :--- | :--- |
| `knob[0]` | `Mic Type` | Unused in binary stub | Selects virtual microphone model (`Off`, `Dyn57`, `Dyn58`, `Dyn421`, `Dyn16`, `Dyn112`, `Dyn609`, `ConU67`, `Con87A`, `Con U87`, `Rib 121`) in native `MainDSP` IR engine. |
| `knob[1]` | `Volume` | Unused in binary stub | Output level control in native `MainDSP` IR engine. |
| `knob[2]` | `Position X` | Unused in binary stub | Microphone horizontal (center-to-edge) position in native `MainDSP` IR engine. |
| `knob[3]` | `Position Y` | Unused in binary stub | Microphone vertical position in native `MainDSP` IR engine. |
| `knob[4]` | `Position Z` | Unused in binary stub | Microphone distance from speaker grille in native `MainDSP` IR engine. |
| `knob[5]` | `Low Cut` | Unused in binary stub | High-pass (low-cut) filter frequency in native `MainDSP` IR engine. |
| `knob[6]` | `Hi Cut` | Unused in binary stub | Low-pass (high-cut) filter frequency in native `MainDSP` IR engine. |

## DSP Signal Flow & Algorithm

```text
data[0 .. frameSize-1] ──────────► ( no-op: bx lr ) ──────────► data[0 .. frameSize-1]
```

### Stage-by-Stage Breakdown

1. **`IR_CAB_IR_init` (`0x0003B422`)**: Immediately returns (`bx lr`), touching no RAM or registers.
2. **`IR_CAB_IR_process` (`0x0003B424`)**: Immediately returns (`bx lr`), leaving the audio buffer unmodified regardless of `moduleSwitch` or `bypassType`.
3. **Runtime Dispatch Context**: In `MainDSP/Audio/app_algorithm.c`, `algorithm_list_load()` checks `if (i == ALG_CAB)` and bypasses `AlgorBinCopy()` altogether, assigning the compiled-in firmware functions `IR_CAB_IR_init` and `IR_CAB_IR_process` (from `cabinet_ir.h`). Before invoking `ALG_CAB` in normal routing (`cab_isolate == 0`), `MainDSP` also copies the right channel into the left channel (`aduio_data[j] = aduio_data[j + 1]`).

## Memory & Constants

- **Sample Rate**: `44100 Hz` (not referenced by this stub).
- **DTCM State**: `0` bytes used (slot base `0x2001D400` is never addressed).
- **SDRAM Buffers**: None.
- **Binary Layout (52 bytes total)**:
  - `0x00..0x1F`: Standard Hotone plugin header (entry addresses `0x0003B423`/`0x0003B425`, magic `0x5555AAAA`, minimal Thumb veneers).
  - `0x22..0x25`: `init` (`4770` = `bx lr`) and `process` (`4770` = `bx lr`).
  - `0x26..0x33`: Null-padded ASCII plugin name `"IR_CAB_IR"`.
- **Shared `global.c` Tables**: None (`{}`).

## Source Code

Decompiled C99 implementation: [IR_CAB_IR.c](../../../Components/Effects/Decompiled/IR_CAB/IR_CAB_IR.c)
