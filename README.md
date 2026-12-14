# EXPERIMENTAL, AI-ASSISTED CUSTOM FIRMWARE FORK

Use at your own risk.

### What this firmware adds over stock Ampero Mini V2.2

- **Any Effect in Any Block**: Assign any effect category (`FX1`, `FX2`, `AMP`, `NR`, `CAB`, `EQ`, `FX3`, `DLY`, `RVB`) to any of the 9 signal-chain slots, including multiple instances of native C effects (reentrant `EffectVTable_t` + dynamic DTCM/SDRAM arena allocator).
- **Zero-Latency Snapshots (S1–S4)**: 4 per-preset snapshots (touchscreen pills, footswitches, and MIDI CC) that atomically switch bypass states, parameters, patch volume, and tempo inside the DSP audio frame with zero mute gap. ([Guide](Docs/SNAPSHOTS.md))
- **Live DSP Load Meter**: Real-time DSP CPU percentage and color-coded load bar on the Home and Edit screens, plus custom-firmware branding on the boot splash screen and `Global > About`.
- **Custom & Native DSP Effects**:
  - **Poly Whammy** (`FX1` / `FX2` / `FX3`): low-latency polyphonic pitch shifter (±2 octaves, static semitone shifting, dive-bomb mode, expression pedal & MIDI CC control). ([Docs](Docs/Effects/Custom/poly_whammy.md))
  - **Stone Phaser** (`FX3`): Small Stone phaser emulation ported from Zoom MS-70CDR.
  - **Decompiled Stock Effects**: all 151 stock `_acADSP_Algor` effects extracted, decompiled to C99, and documented. ([Effects Index](Docs/Effects/README.md))
- **NAM A2 Lite Amp Capture Support**: 8 native neural amp-capture slots with 48 kHz resampling and SysEx/CLI tooling. ([Guide](Docs/NAM_A2.md))
- **Expanded MIDI Control**: Full USB-C MIDI CC control (block selection, effect/parameter control, snapshots, Whammy pedal, MIDI Clock sync) plus optional DIY hardware UART MIDI IN. ([MIDI Reference](Docs/MIDI.md) · [Hardware Mod](Docs/MIDI_HARDWARE_MOD.md))
- **Open-Source Linux & macOS Build + Performance Fixes**: Build both `MainDSP` and `MainMCU` with `arm-none-eabi-gcc` and pack USB `.bin` updates without Keil, including Cortex-M7 32-byte burst `memcpy`/`memset` for fast emWin UI rendering. ([Build Guide](Docs/BUILD.md))
- **Desktop Emulator & macOS Audio Unit (AUv2) Plugin**: Standalone macOS/desktop Ampero Mini UI & DSP emulator and DAW plugin (`AmperoMini.component`) running the firmware's effects in real time. ([Emulator README](Emulator/README.md))
- **Binary Modding & Drum Tools**: CLI tools for inspecting/editing presets, IRs, drum samples/patterns, and USB packages. ([Binary Formats Guide](Docs/BIN_FORMATS.md))

# Ampero Mini 固件 / Firmware

[简体中文](#简体中文) · [English](#english)

## 简体中文

### 项目简介与源码开放范围

本仓库以源码开放（Source Available）形式提供 Ampero Mini V2.2 的两个 Keil 应用工程和 USB 固件打包工具。MainDSP 负责音频效果处理，MainMCU 负责设备控制和用户界面。[MainDSP 工程](MainDSP/Project/MainDSP.uvprojx) · [MainMCU 工程](MainMCU/Project/MainMCU.uvprojx)

### 工程目录

```text
./
├── MainDSP/        DSP 音频应用，Keil 工程位于 Project/
├── MainMCU/        MCU 控制应用，界面位于 GUI/，Keil 工程位于 Project/
├── Components/     效果算法、鼓机、MIDI、调音器和 USB 组件
├── Drivers/        编解码器、显示、存储及总线驱动
├── SDK/            芯片支持包、CMSIS 和中间件
├── Tools/          算法转换与 USB 固件打包工具
│   ├── Bin/        MCU、DSP 应用镜像及出厂资源
│   └── Output/     生成的 USB 固件包
├── Emulator/       桌面端模拟器与 macOS Audio Unit (AUv2) 插件
└── Docs/           构建指南、技术架构文档、底层原理文档及依赖校验清单
```

### 技术文档

- [Linux / macOS 开源构建指南](Docs/BUILD.md)
- [高层架构总览](Docs/ARCHITECTURE.md)
- [固件底层实现详解](Docs/FIRMWARE_INTERNALS.md)
- [USB-C MIDI 控制参考](Docs/MIDI.md) · [DIY 硬件 MIDI IN 改装指南](Docs/MIDI_HARDWARE_MOD.md)
- [Tools/Bin 二进制格式与魔改指南](Docs/BIN_FORMATS.md)
- [NAM A2 Lite 音箱捕获支持指南](Docs/NAM_A2.md)
- [零延迟快照（Snapshots）指南](Docs/SNAPSHOTS.md)
- [内置及自定义效果文档索引](Docs/Effects/README.md) · [Poly Whammy 效果说明](Docs/Effects/Custom/poly_whammy.md)
- [桌面模拟器与 DAW 插件](Emulator/README.md)
- [未来固件改造与功能规划](Docs/MODIFICATION_PLANS.md)
- [依赖校验清单](Docs/mcu-local-dependencies.sha256)

### 依赖说明

两个工程使用 Keil µVision 5 和 Arm Compiler 5.06 update 7。MainMCU 使用 emWin V5.38 和调音器库 `Components/Tuner/tunerlib3.lib`。可用清单中的 `tuner/tunerlib3.lib` 条目核对该库的 SHA-256。[依赖校验清单](Docs/mcu-local-dependencies.sha256)

### 一键生成 USB 固件包

#### Linux / macOS（开源工具链）

在 Linux 或 macOS 上无需 Keil，仅需安装开源的 GNU Arm Embedded Toolchain（`arm-none-eabi-gcc`）、GNU Make 和 Python 3.8+：

- **Ubuntu / Debian**: `sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-arm-none-eabi make python3`
- **Arch Linux**: `sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib make python`
- **macOS (Homebrew)**: `brew install --cask gcc-arm-embedded`（或 `brew install arm-none-eabi-gcc`）

在仓库根目录运行：

```bash
make -j$(nproc) pack           # Linux：编译 MainDSP、MainMCU 并打包到 Tools/Output/
make -j$(sysctl -n hw.ncpu) pack # macOS
```

也可单独执行 `make dsp`、`make mcu`、`make clean` 或 `make test`。构建规则由 [Makefile](Makefile) 和 [Tools/uvprojx_to_mk.py](Tools/uvprojx_to_mk.py) 直接同步自两个 `.uvprojx` 工程。

#### Windows（Keil）

两个工程的 `Firmware` 目标构建成功后，在装有 Python 3.8 或更高版本的 Windows 上双击 `Tools/pack_usb.cmd`。脚本会自动使用本次构建的 MCU 和 DSP 镜像以及随附的出厂资源，将 USB 固件包写入 `Tools/Output/`。[打包脚本](Tools/pack_usb.cmd)

### 固件升级

前往 [Hotone 官网](https://www.hotone.com/)，在页面底部的 **Software** 下载适用于 Ampero Mini 的 PC 编辑器。安装后，用 USB 连接设备与电脑，在编辑器的固件升级功能中选择 `Tools/Output/` 中刚生成的 `.bin` 固件包，按提示完成升级。

### 许可证与项目声明

源码的使用、修改及分发条件以项目许可证为准。请一并阅读项目声明。[许可证](LICENSE) · [中文声明](DISCLAIMER_CN.md) · [英文声明](DISCLAIMER_EN.md)

## English

### Project overview and source availability

This repository makes the two Keil application projects and the USB firmware packaging tool for Ampero Mini V2.2 available under a source-available license. MainDSP processes audio effects. MainMCU handles device control and the user interface. [MainDSP project](MainDSP/Project/MainDSP.uvprojx) · [MainMCU project](MainMCU/Project/MainMCU.uvprojx)

### Repository layout

```text
./
├── MainDSP/        DSP audio application, with its Keil project in Project/
├── MainMCU/        MCU control application, with the UI in GUI/ and the Keil project in Project/
├── Components/     Effects, drum machine, MIDI, tuner, and USB components
├── Drivers/        Codec, display, storage, and bus drivers
├── SDK/            Device support files, CMSIS, and middleware
├── Tools/          Algorithm conversion and USB firmware packaging tools
│   ├── Bin/        MCU and DSP application images and factory resources
│   └── Output/     Generated USB firmware packages
├── Emulator/       Desktop Ampero Mini emulator and macOS Audio Unit (AUv2) plugin
└── Docs/           Build guide, architecture docs, low-level internals, and checksums
```

### Documentation

- [Linux & macOS Open-Source Build Guide](Docs/BUILD.md)
- [High-Level Technical Architecture](Docs/ARCHITECTURE.md)
- [Detailed Low-Level Firmware Internals](Docs/FIRMWARE_INTERNALS.md)
- [USB-C MIDI Reference](Docs/MIDI.md) · [DIY Hardware MIDI IN Mod Guide](Docs/MIDI_HARDWARE_MOD.md)
- [Tools/Bin Binary Formats & Hacking Guide](Docs/BIN_FORMATS.md)
- [NAM A2 Lite Capture Support](Docs/NAM_A2.md)
- [Zero-Latency Snapshots Guide](Docs/SNAPSHOTS.md)
- [Stock & Custom Effects Index](Docs/Effects/README.md) · [Poly Whammy Docs](Docs/Effects/Custom/poly_whammy.md)
- [Desktop Emulator & DAW Plugin](Emulator/README.md)
- [Future Firmware Modification Plans (Roadmap)](Docs/MODIFICATION_PLANS.md)
- [Dependency Checksums](Docs/mcu-local-dependencies.sha256)

### Dependencies

Both projects use Keil µVision 5 and Arm Compiler 5.06 update 7. MainMCU uses emWin V5.38 and the tuner library at `Components/Tuner/tunerlib3.lib`. To verify the library, compare its SHA-256 with the `tuner/tunerlib3.lib` entry in the checksum list. [Dependency checksums](Docs/mcu-local-dependencies.sha256)

### One-click USB firmware packaging

#### Linux / macOS (open-source toolchain)

No Keil or commercial tools are required on Linux or macOS. Install the open-source GNU Arm Embedded Toolchain (`arm-none-eabi-gcc`), GNU Make, and Python 3.8+:

- **Ubuntu / Debian**: `sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-arm-none-eabi make python3`
- **Arch Linux**: `sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib make python`
- **macOS (Homebrew)**: `brew install --cask gcc-arm-embedded` (or `brew install arm-none-eabi-gcc`)

From the repository root, run:

```bash
make -j$(nproc) pack             # Linux: build MainDSP + MainMCU and pack into Tools/Output/
make -j$(sysctl -n hw.ncpu) pack # macOS
```

You can also run `make dsp`, `make mcu`, `make clean`, or `make test`. The [Makefile](Makefile) stays synchronized with both Keil `.uvprojx` files via [Tools/uvprojx_to_mk.py](Tools/uvprojx_to_mk.py).

#### Windows (Keil)

After building the `Firmware` target in both projects, double-click `Tools/pack_usb.cmd` on a Windows system with Python 3.8 or later. The script uses the newly built MCU and DSP images and the bundled factory resources to create a USB firmware package in `Tools/Output/`. [Packaging script](Tools/pack_usb.cmd)

### Firmware update

Visit the [Hotone website](https://www.hotone.com/) and select **Software** at the bottom of the page to download the PC editor for Ampero Mini. Install the editor and connect your Ampero Mini to the computer via USB. In the editor, start the firmware update, select the `.bin` package you just generated in `Tools/Output/`, and follow the prompts.

### License and project disclaimer

The project license governs use, modification, and distribution of the source code. Please read it together with the project disclaimer. [License](LICENSE) · [Disclaimer in English](DISCLAIMER_EN.md) · [Disclaimer in Chinese](DISCLAIMER_CN.md)
