# Multiplatform Makefile for the Hotone Ampero Mini Desktop Emulator
# Primary target: macOS (Apple Silicon & Intel via SDL3 + CoreAudio + CoreMIDI)
# Also portable to Linux (SDL3 + PipeWire/ALSA) and Windows/MinGW (SDL3 + WASAPI)

CC       ?= clang
UNAME_S  := $(shell uname -s)

SDL3_CFLAGS := $(shell pkg-config --cflags sdl3 2>/dev/null || echo -I/opt/homebrew/include)
SDL3_LIBS   := $(shell pkg-config --libs sdl3 2>/dev/null || echo -L/opt/homebrew/lib -Wl,-rpath,/opt/homebrew/lib -lSDL3)

CFLAGS   := -std=c99 -O2 -Wall -Wextra \
            -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -Wno-missing-field-initializers \
            -DPOLY_WHAMMY_HOST_TEST \
            -Isrc/host_compat -Isrc -I../MainDSP/Audio -I../Components/Effects \
            -I../Components/Effects/Custom -I../Components/Effects/Custom/ZoomMS70-CDR \
            $(SDL3_CFLAGS)

LDFLAGS  := $(SDL3_LIBS) -lm
ifeq ($(UNAME_S),Darwin)
  LDFLAGS += -framework CoreMIDI -framework CoreFoundation
endif

BUILD_DIR := build
TARGET    := ampero_mini_emu

-include generated_sources.mk

APP_SRCS := \
	src/main.c \
	src/emu_dsp.c \
	src/emu_cab_ir.c \
	src/emu_audio.c \
	src/emu_ui.c \
	src/generated_dsp_registry.c \
	../MainDSP/Audio/global.c \
	../MainDSP/Audio/GlobalEQ.c \
	../Components/Effects/Custom/poly_whammy.c \
	../Components/Effects/Custom/ZoomMS70-CDR/stone_pha.c

ALL_SRCS := $(APP_SRCS) $(DECOMPILED_SRCS)
OBJS     := $(patsubst %.c,$(BUILD_DIR)/%.o,$(subst ../,up/,$(ALL_SRCS)))

.PHONY: all clean regenerate test run

all: generated_sources.mk $(TARGET)

generated_sources.mk src/generated_dsp_registry.c src/generated_dsp_registry.h: tools/gen_dsp_registry.py
	python3 tools/gen_dsp_registry.py

$(TARGET): $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	@echo "=== Built $@ (macOS/Multiplatform Ampero Mini Emulator) ==="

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
