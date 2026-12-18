# Generate a consistent selection before make reads the dependency graph.
ifneq ($(shell python3 ../Tools/strymon.py && echo OK),OK)
$(error Invalid StrymonEffects.conf or generation failed)
endif
ASTRA_CONFIG := ../Components/Effects/ThirdParty/Strymon/Shared/generated/selection.h
# Multiplatform Makefile for the Hotone Ampero Mini Desktop Emulator
# Primary target: macOS (Apple Silicon & Intel via SDL3 + CoreAudio + CoreMIDI)
# Also portable to Linux (SDL3 + PipeWire/ALSA) and Windows/MinGW (SDL3 + WASAPI)

CC       ?= clang
.DEFAULT_GOAL := all
UNAME_S  := $(shell uname -s)

SDL3_CFLAGS := $(shell pkg-config --cflags sdl3 2>/dev/null || echo -I/opt/homebrew/include)
SDL3_LIBS   := $(shell pkg-config --libs sdl3 2>/dev/null || echo -L/opt/homebrew/lib -Wl,-rpath,/opt/homebrew/lib -lSDL3)

CFLAGS   := -std=c99 -O2 -fPIC -Wall -Wextra \
            -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -Wno-missing-field-initializers \
            -DPOLY_WHAMMY_HOST_TEST \
            -Isrc/host_compat -Isrc -I../MainDSP/Audio -I../Components/Effects \
            -I../Components/Effects/ThirdParty \
            $(SDL3_CFLAGS)

LDFLAGS  := $(SDL3_LIBS) -lm
ifeq ($(UNAME_S),Darwin)
  LDFLAGS += -framework CoreMIDI -framework CoreFoundation
endif

BUILD_DIR := build
TARGET    := ampero_mini_emu
AU_BUNDLE := $(BUILD_DIR)/AmperoMini.component
AU_BIN    := $(AU_BUNDLE)/Contents/MacOS/AmperoMini

-include generated_sources.mk

DSP_CORE_SRCS := \
	src/emu_dsp.c \
	src/emu_cab_ir.c \
	src/generated_dsp_registry.c \
	../MainDSP/Audio/global.c \
	../MainDSP/Audio/GlobalEQ.c \
	../Components/Effects/ThirdParty/Strymon/BigSky/sky_cloud.c \
	../Components/Effects/ThirdParty/Strymon/BigSky/sky_banks.c \
	../Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.c \
	../Components/Effects/ThirdParty/Custom/DualBarberpolePhaser/barber_pha.c \
	../Components/Effects/ThirdParty/Zoom/MS-70CDR/StonePha/stone_pha.c \
	../Components/Effects/ThirdParty/Zoom/MS-70CDR/RackComp/zoom_rack_comp.c \
	../Components/Effects/ThirdParty/Zoom/MS-70CDR/Vibrato/zoom_vibrato.c \
	../Components/Effects/ThirdParty/Zoom/MS-70CDR/PitchShft/zoom_pitch_shft.c \
	../Components/Effects/ThirdParty/Zoom/MS-70CDR/LoFiDelay/zoom_lofi_delay.c

APP_ONLY_SRCS := \
	src/main.c \
	src/emu_audio.c \
	src/emu_ui.c

include ../Components/Effects/ThirdParty/Strymon/Shared/generated/sources.mk
DSP_CORE_SRCS += $(addprefix ../Components/Effects/ThirdParty/Strymon/,$(ASTRA_FILES))
$(BUILD_DIR)/up/Components/Effects/ThirdParty/Strymon/%.o: CFLAGS += -ffp-contract=off -fno-strict-aliasing
ALL_DSP_SRCS := $(DSP_CORE_SRCS) $(DECOMPILED_SRCS)
DSP_OBJS     := $(patsubst %.c,$(BUILD_DIR)/%.o,$(subst ../,up/,$(ALL_DSP_SRCS)))
APP_OBJS     := $(patsubst %.c,$(BUILD_DIR)/%.o,$(subst ../,up/,$(APP_ONLY_SRCS)))

AU_CFLAGS := -O2 -fPIC -Wall -Wextra \
             -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -Wno-missing-field-initializers \
             -DPOLY_WHAMMY_HOST_TEST \
             -Isrc/host_compat -Isrc -Iplugin -I../MainDSP/Audio -I../Components/Effects \
             -I../Components/Effects/ThirdParty
AU_LDFLAGS := -bundle -lm -framework AudioToolbox -framework AudioUnit -framework CoreAudio -framework CoreFoundation -framework Cocoa

TP := ../Components/Effects/ThirdParty
TP_OBJ := $(BUILD_DIR)/up/Components/Effects/ThirdParty
$(TP_OBJ)/Strymon/Deco/deco.o: $(wildcard $(TP)/Strymon/Deco/*.inc $(TP)/Strymon/Deco/*.h)
$(TP_OBJ)/Strymon/ElCapistan/capistan.o: $(TP)/Strymon/ElCapistan/tape_pages.h
$(TP_OBJ)/Strymon/Shared/strymon.o $(TP_OBJ)/Strymon/BigSky/sky_banks.o: $(TP)/Strymon/Shared/stereo_fir.h
$(APP_OBJS) $(BUILD_DIR)/src/emu_dsp.o $(BUILD_DIR)/plugin/ampero_au.o $(BUILD_DIR)/plugin/ampero_au_ui.o $(TP_OBJ)/Custom/PolyWhammy/poly_whammy.o: $(TP)/Custom/PolyWhammy/poly_whammy.h

# Rebuild existing emulators when the embedded per-engine state changes.
$(APP_OBJS) $(BUILD_DIR)/src/emu_dsp.o $(BUILD_DIR)/plugin/ampero_au.o $(BUILD_DIR)/plugin/ampero_au_ui.o: src/emu_dsp.h ../Components/Effects/ThirdParty/Strymon/BigSky/sky_cloud.h ../Components/Effects/ThirdParty/Strymon/BigSky/sky_banks.h
$(BUILD_DIR)/up/Components/Effects/ThirdParty/Strymon/BigSky/sky_banks.o: CFLAGS += -ffp-contract=off -fno-strict-aliasing
$(BUILD_DIR)/up/Components/Effects/ThirdParty/Strymon/BigSky/sky_banks.o: ../Components/Effects/ThirdParty/Strymon/BigSky/sky_banks.h $(wildcard ../Components/Effects/ThirdParty/Strymon/BigSky/banks/*)
$(BUILD_DIR)/up/Components/Effects/ThirdParty/Strymon/BigSky/sky_cloud.o: CFLAGS += -ffp-contract=off -fno-strict-aliasing
$(BUILD_DIR)/up/Components/Effects/ThirdParty/Strymon/BigSky/sky_cloud.o: ../Components/Effects/ThirdParty/Strymon/BigSky/fir.inc ../Components/Effects/ThirdParty/Strymon/BigSky/sky_cloud.h

.PHONY: all au install-au clean regenerate test run

all: generated_sources.mk $(TARGET)

generated_sources.mk src/generated_dsp_registry.c src/generated_dsp_registry.h: tools/gen_dsp_registry.py $(ASTRA_CONFIG)
	python3 tools/gen_dsp_registry.py

$(TARGET): $(DSP_OBJS) $(APP_OBJS)
	$(CC) $(DSP_OBJS) $(APP_OBJS) $(LDFLAGS) -o $@
	@echo "=== Built $@ (macOS/Multiplatform Ampero Mini Emulator) ==="

$(BUILD_DIR)/plugin/ampero_au.o: plugin/ampero_au.c plugin/ampero_au_shared.h
	@mkdir -p $(dir $@)
	$(CC) -std=c99 $(AU_CFLAGS) -c $< -o $@

$(BUILD_DIR)/plugin/ampero_au_ui.o: plugin/ampero_au_ui.m plugin/ampero_au_shared.h
	@mkdir -p $(dir $@)
	$(CC) -fobjc-arc $(AU_CFLAGS) -c $< -o $@

au: generated_sources.mk $(AU_BUNDLE)

$(AU_BUNDLE): $(DSP_OBJS) $(BUILD_DIR)/plugin/ampero_au.o $(BUILD_DIR)/plugin/ampero_au_ui.o plugin/Info.plist
	@mkdir -p $(AU_BUNDLE)/Contents/MacOS $(AU_BUNDLE)/Contents/Resources/Tools/Bin
	$(CC) $(DSP_OBJS) $(BUILD_DIR)/plugin/ampero_au.o $(BUILD_DIR)/plugin/ampero_au_ui.o $(AU_LDFLAGS) -o $(AU_BIN)
	cp plugin/Info.plist $(AU_BUNDLE)/Contents/Info.plist
	@if [ -f ../Tools/Bin/SysWavIR.bin ]; then cp ../Tools/Bin/SysWavIR.bin $(AU_BUNDLE)/Contents/Resources/Tools/Bin/; fi
	@if [ -f ../Tools/Bin/SysBank.bin ]; then cp ../Tools/Bin/SysBank.bin $(AU_BUNDLE)/Contents/Resources/Tools/Bin/; fi
	codesign --force --deep --sign - $(AU_BUNDLE)
	@echo "=== Built Audio Unit plugin: $(AU_BUNDLE) ==="

install-au: au
	@mkdir -p "$$HOME/Library/Audio/Plug-Ins/Components"
	rm -rf "$$HOME/Library/Audio/Plug-Ins/Components/AmperoMini.component"
	cp -R $(AU_BUNDLE) "$$HOME/Library/Audio/Plug-Ins/Components/AmperoMini.component"
	@echo "=== Installed to ~/Library/Audio/Plug-Ins/Components/AmperoMini.component ==="
	@echo "Tip: Run 'killall -9 AudioComponentRegistrar' if GarageBand does not pick it up immediately."

$(BUILD_DIR)/up/%.o: ../%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	./$(TARGET) --self-test

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

$(APP_OBJS) $(DSP_OBJS) $(BUILD_DIR)/src/emu_dsp.o $(BUILD_DIR)/plugin/ampero_au.o $(BUILD_DIR)/plugin/ampero_au_ui.o: $(ASTRA_CONFIG)
