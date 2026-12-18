# Generate a consistent selection before make reads the dependency graph.
ifneq ($(shell python3 Tools/strymon.py && echo OK),OK)
$(error Invalid StrymonEffects.conf or generation failed)
endif
ASTRA_CONFIG := Components/Effects/ThirdParty/Strymon/Shared/generated/selection.h
# Open-source Linux & macOS build system for Ampero Mini V2.2 firmware
# Requires: arm-none-eabi-gcc (GNU Arm Embedded Toolchain), GNU Make, Python 3.8+
#
# Usage:
#   make               Build MainDSP and MainMCU firmware images
#   make dsp           Build MainDSP only
#   make mcu           Build MainMCU only
#   make splash        Regenerate MainMCU/GUI/Assets/Images/Power_ON.c from Assets/Power_ON.gif
#   make pack          Build both images and create USB upgrade package in Tools/Output/
#   make clean         Remove all GCC build outputs
#   make check-tools   Verify required open-source tools are installed

SHELL := /bin/bash

CROSS_COMPILE ?= arm-none-eabi-
CC            := $(CROSS_COMPILE)gcc
AR            := $(CROSS_COMPILE)ar
OBJCOPY       := $(CROSS_COMPILE)objcopy
OBJDUMP       := $(CROSS_COMPILE)objdump
SIZE          := $(CROSS_COMPILE)size
PYTHON        ?= python3

# Optimization level (override with OPT=-O2 or OPT=-Os)
OPT           ?= -Os

# Optional DIY hardware UART MIDI IN (0 = USB-C MIDI only, 1 = enable LPUART RX)
# MIDI_IN_HW_PORT: 8 = LPUART8_RX on GPIO_SD_B0_05 (ball J2, default), 4 = LPUART4_RX on GPIO_SD_B1_01 (ball M5)
MIDI_IN_HW_ENABLED ?= 0
MIDI_IN_HW_PORT    ?= 8

MCU_EXTRA_DEFINES :=
ifeq ($(MIDI_IN_HW_ENABLED),1)
MCU_EXTRA_DEFINES += -DMIDI_IN_HW_ENABLED=1 -DMIDI_IN_HW_PORT=$(MIDI_IN_HW_PORT)
endif

# Common ARM Cortex-M7 (i.MX RT1052, single-precision FPv5) flags
# ABI matches prebuilt ARMCC .lib archives: hard-fp SP-only, short enums
ARCH_FLAGS := \
	-mcpu=cortex-m7 \
	-mthumb \
	-mfpu=fpv5-sp-d16 \
	-mfloat-abi=hard \
	-fshort-enums

COMMON_CFLAGS := \
	$(ARCH_FLAGS) \
	$(OPT) \
	-std=c99 \
	-ffunction-sections \
	-fdata-sections \
	-fno-common \
	-fno-strict-aliasing \
	-funsigned-char \
	-Wall \
	-Wno-unused-variable \
	-Wno-unused-function \
	-Wno-unused-but-set-variable \
	-Wno-pointer-sign \
	-Wno-missing-braces \
	-Wno-char-subscripts \
	-Wno-comment \
	-Wno-parentheses \
	-Wno-sign-compare \
	-Wno-strict-aliasing \
	-Wno-implicit-fallthrough \
	-MMD -MP

COMMON_ASFLAGS := \
	$(ARCH_FLAGS) \
	-x assembler-with-cpp \
	-D__STARTUP_INITIALIZE_NONCACHEDATA

COMMON_LDFLAGS := \
	$(ARCH_FLAGS) \
	--specs=nano.specs \
	--specs=nosys.specs \
	-Wl,--gc-sections \
	-Wl,--no-wchar-size-warning \
	-Wl,--print-memory-usage

# Shared GCC startup and ARMCC runtime compatibility files
GCC_STARTUP_SRC := SDK/devices/MIMXRT1052/gcc/startup_MIMXRT1052.S
GCC_COMPAT_SRC  := SDK/devices/MIMXRT1052/gcc/armcc_compat.c
GCC_FASTMEM_SRC := SDK/devices/MIMXRT1052/gcc/fast_mem.S

# Build directories (kept inside Keil's gitignored Build/ folders so
# Tools/pack_usb.py picks up the generated load-region binaries directly)
DSP_BUILD_DIR := MainDSP/Project/Build/gcc
MCU_BUILD_DIR := MainMCU/Project/Build/gcc

DSP_OBJ_OUT   := MainDSP/Project/Build/Objects/MainDSP.bin
MCU_OBJ_OUT   := MainMCU/Project/Build/Objects/MainMCU.bin

DSP_ELF       := $(DSP_BUILD_DIR)/MainDSP.elf
MCU_ELF       := $(MCU_BUILD_DIR)/MainMCU.elf

DSP_LD_TMPL   := MainDSP/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.ld.S
MCU_LD_TMPL   := MainMCU/Project/Memory/MIMXRT1052xxxxx_sdram_MP1000.ld.S

DSP_LD        := $(DSP_BUILD_DIR)/MainDSP.ld
MCU_LD        := $(MCU_BUILD_DIR)/MainMCU.ld

DSP_MANIFEST  := $(DSP_BUILD_DIR)/manifest.mk
MCU_MANIFEST  := $(MCU_BUILD_DIR)/manifest.mk

DSP_BIN_ROM   := $(DSP_OBJ_OUT)/VECTOR_ROM_MP_0x00000000
DSP_BIN_SDRAM := $(DSP_OBJ_OUT)/VOIDEO_MEMORY_SDRAM_Name_0x800000000
MCU_BIN_ROM   := $(MCU_OBJ_OUT)/VECTOR_ROM_MP_0x00000000
MCU_BIN_SDRAM := $(MCU_OBJ_OUT)/VOIDEO_MEMORY_SDRAM_Name_0x800000000

MCU_SPLASH_GIF := Assets/Power_ON.gif
MCU_SPLASH_C   := MainMCU/GUI/Assets/Images/Power_ON.c

.PHONY: all dsp mcu splash pack clean test check-tools

all: dsp mcu

check-tools:
	@command -v $(CC) >/dev/null 2>&1 || { \
		echo "Error: $(CC) not found in PATH."; \
		echo "Install GNU Arm Embedded Toolchain:"; \
		echo "  Ubuntu/Debian: sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-arm-none-eabi"; \
		echo "  macOS:         brew install --cask gcc-arm-embedded  (or: brew install arm-none-eabi-gcc)"; \
		echo "  Arch Linux:    sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib"; \
		exit 1; \
	}
	@command -v $(PYTHON) >/dev/null 2>&1 || { \
		echo "Error: $(PYTHON) not found in PATH."; \
		exit 1; \
	}
	@$(CC) --version | head -n 1

# Generate manifests from .uvprojx when not cleaning
ifeq (,$(filter clean check-tools splash,$(MAKECMDGOALS)))
$(shell $(PYTHON) Tools/uvprojx_to_mk.py MainDSP/Project/MainDSP.uvprojx --prefix DSP --obj-dir $(DSP_BUILD_DIR)/obj --output $(DSP_MANIFEST))
$(shell $(PYTHON) Tools/uvprojx_to_mk.py MainMCU/Project/MainMCU.uvprojx --prefix MCU --obj-dir $(MCU_BUILD_DIR)/obj --output $(MCU_MANIFEST))
-include $(DSP_MANIFEST)
-include $(MCU_MANIFEST)
endif

include Components/Effects/ThirdParty/Strymon/Shared/generated/sources.mk
ASTRA_OBJS := $(addprefix $(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Strymon/,$(ASTRA_FILES:.c=.o))
# RT1052 has a double-precision FPv5. Keep the hard-float ABI and explicit
# rounding in the lifted kernels, but avoid soft-double helpers inside the ISR.
STRYMON_FLAGS := -mfpu=fpv5-d16 -O2 -fno-trapping-math
$(ASTRA_OBJS): COMMON_CFLAGS += $(STRYMON_FLAGS) -ffp-contract=off -fno-math-errno -fno-strict-aliasing
# Object lists
DSP_OBJS := \
	$(DSP_C_OBJS) $(ASTRA_OBJS) \
	$(DSP_BUILD_DIR)/obj/$(GCC_COMPAT_SRC:.c=.o) \
	$(DSP_BUILD_DIR)/obj/$(GCC_FASTMEM_SRC:.S=.o) \
	$(DSP_BUILD_DIR)/obj/$(GCC_STARTUP_SRC:.S=.o)

MCU_OBJS := \
	$(MCU_C_OBJS) \
	$(MCU_BUILD_DIR)/obj/$(GCC_COMPAT_SRC:.c=.o) \
	$(MCU_BUILD_DIR)/obj/$(GCC_FASTMEM_SRC:.S=.o) \
	$(MCU_BUILD_DIR)/obj/$(GCC_STARTUP_SRC:.S=.o)

# =============================================================================
# MainDSP targets
# =============================================================================
dsp: check-tools $(DSP_BIN_ROM) $(DSP_BIN_SDRAM)
	@echo "=== MainDSP built successfully ==="
	@ls -lh $(DSP_BIN_ROM) $(DSP_BIN_SDRAM)

$(DSP_LD): $(DSP_LD_TMPL) MainDSP/Project/Memory/memory_layout.h
	@mkdir -p $(dir $@)
	$(CC) -E -P -x c -IMainDSP/Project/Memory $< -o $@

$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Strymon/BigSky/sky_cloud.o: COMMON_CFLAGS += -O3 -ffp-contract=off -fno-math-errno
$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Strymon/BigSky/sky_banks.o: COMMON_CFLAGS += $(STRYMON_FLAGS) -ffp-contract=off -fno-math-errno
# Compile hot DSP kernels with -O3 + hardware FP math (overrides -Os from COMMON_CFLAGS)
$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.o: COMMON_CFLAGS += -DPW_TCM_TABLES -O3 -fno-math-errno -fno-trapping-math
$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Custom/DualBarberpolePhaser/barber_pha.o: COMMON_CFLAGS += -O3 -fno-math-errno -fno-trapping-math
$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Zoom/MS-70CDR/RackComp/zoom_rack_comp.o: COMMON_CFLAGS += -O3 -fno-math-errno -fno-trapping-math
$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Zoom/MS-70CDR/Vibrato/zoom_vibrato.o: COMMON_CFLAGS += -O3 -fno-math-errno -fno-trapping-math
$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Zoom/MS-70CDR/PitchShft/zoom_pitch_shft.o: COMMON_CFLAGS += -O3 -fno-math-errno -fno-trapping-math
$(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Zoom/MS-70CDR/LoFiDelay/zoom_lofi_delay.o: COMMON_CFLAGS += -O3 -fno-math-errno -fno-trapping-math

$(DSP_BUILD_DIR)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(COMMON_CFLAGS) $(DSP_DEFINES) $(DSP_INCLUDES) -c $< -o $@

$(DSP_BUILD_DIR)/obj/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(COMMON_ASFLAGS) $(DSP_DEFINES) $(DSP_INCLUDES) -c $< -o $@

DSP_FIXED_LIBS := $(patsubst %.lib,$(DSP_BUILD_DIR)/libs/%.a,$(DSP_LIBS))
MCU_FIXED_LIBS := $(patsubst %.lib,$(MCU_BUILD_DIR)/libs/%.a,$(MCU_LIBS))

$(DSP_BUILD_DIR)/libs/%.a: %.lib Tools/fix_armcc_lib.py
	@mkdir -p $(dir $@)
	$(PYTHON) Tools/fix_armcc_lib.py --ar $(AR) $< $@

$(MCU_BUILD_DIR)/libs/%.a: %.lib Tools/fix_armcc_lib.py
	@mkdir -p $(dir $@)
	$(PYTHON) Tools/fix_armcc_lib.py --ar $(AR) $< $@

$(DSP_ELF): $(DSP_OBJS) $(DSP_LD) $(DSP_FIXED_LIBS)
	@mkdir -p $(dir $@)
	$(CC) $(COMMON_LDFLAGS) -T$(DSP_LD) -Wl,-Map=$(DSP_BUILD_DIR)/MainDSP.map \
		$(DSP_OBJS) -Wl,--start-group $(DSP_FIXED_LIBS) -lm -lc -lgcc -Wl,--end-group -o $@
	$(SIZE) $@

$(DSP_BIN_ROM): $(DSP_ELF)
	@mkdir -p $(dir $@)
	$(OBJCOPY) -O binary \
		--only-section=.isr_vector \
		--only-section=.text \
		--only-section=.ARM.exidx \
		--only-section=.data \
		$< $@

$(DSP_BIN_SDRAM): $(DSP_ELF)
	@mkdir -p $(dir $@)
	$(OBJCOPY) -O binary \
		--only-section=.sdram_rodata \
		--only-section=.ocram_data \
		$< $@

# =============================================================================
# MainMCU targets
# =============================================================================
splash: $(MCU_SPLASH_C)

$(MCU_SPLASH_C): $(MCU_SPLASH_GIF) Tools/splash_tool.py
	$(PYTHON) Tools/splash_tool.py build $< --pad-black -o $@

mcu: check-tools $(MCU_BIN_ROM) $(MCU_BIN_SDRAM)
	@echo "=== MainMCU built successfully ==="
	@ls -lh $(MCU_BIN_ROM) $(MCU_BIN_SDRAM)

$(MCU_LD): $(MCU_LD_TMPL) MainMCU/Project/Memory/memory_layout.h
	@mkdir -p $(dir $@)
	$(CC) -E -P -x c -IMainMCU/Project/Memory $< -o $@

$(MCU_BUILD_DIR)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(COMMON_CFLAGS) $(MCU_DEFINES) $(MCU_EXTRA_DEFINES) $(MCU_INCLUDES) -c $< -o $@

$(MCU_BUILD_DIR)/obj/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(COMMON_ASFLAGS) $(MCU_DEFINES) $(MCU_INCLUDES) -c $< -o $@

$(MCU_ELF): $(MCU_OBJS) $(MCU_LD) $(MCU_FIXED_LIBS)
	@mkdir -p $(dir $@)
	$(CC) $(COMMON_LDFLAGS) -T$(MCU_LD) -Wl,-Map=$(MCU_BUILD_DIR)/MainMCU.map \
		$(MCU_OBJS) -Wl,--start-group $(MCU_FIXED_LIBS) -lm -lc -lgcc -Wl,--end-group -o $@
	$(SIZE) $@

$(MCU_BIN_ROM): $(MCU_ELF)
	@mkdir -p $(dir $@)
	$(OBJCOPY) -O binary \
		--only-section=.isr_vector \
		--only-section=.text \
		--only-section=.ARM.exidx \
		--only-section=.data \
		$< $@

$(MCU_BIN_SDRAM): $(MCU_ELF)
	@mkdir -p $(dir $@)
	$(OBJCOPY) -O binary \
		--only-section=.sdram_rodata \
		--only-section=.tuner_ro \
		--only-section=.ocram_data \
		$< $@

# =============================================================================
# Packaging & Tests
# =============================================================================
pack: dsp mcu
	$(PYTHON) Tools/pack_usb.py $(PACK_ARGS)

test:
	$(PYTHON) -m unittest discover -s Tools/tests -v

clean:
	rm -rf MainDSP/Project/Build MainMCU/Project/Build

# Include auto-generated header dependency files
-include $(DSP_OBJS:.o=.d)
-include $(MCU_OBJS:.o=.d)

$(DSP_OBJS) $(MCU_OBJS): $(ASTRA_CONFIG)
# Recompile unchanged kernels as well when the target FPU options change.
$(ASTRA_OBJS) $(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Strymon/BigSky/sky_banks.o $(DSP_BUILD_DIR)/obj/Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.o: Makefile
