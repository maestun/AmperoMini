# Hotone Ampero Mini — Multiplatform Desktop DSP Emulator

A native **macOS** (Apple Silicon & Intel), **Linux**, and **Windows** desktop emulator of the **Hotone Ampero Mini** multi-effects pedal built in **C99 + SDL3**. It directly compiles and runs all **151 decompiled stock Ampero Mini C99 DSP effects**, plus the custom **`Poly Whammy`** and **`Stone Pha`** effects, all **60 factory cabinet IRs** (`Tools/Bin/SysWavIR.bin`), and all **99 factory presets** (`Tools/Bin/SysBank.bin`).

## Features

- **Authentic 9-Block Reorderable Signal Chain**: `FX1`, `FX2`, `AMP`, `NR`, `CAB`, `EQ`, `FX3`, `DLY`, `REVB` — **329 effect slots** total, exact MCU→DSP parameter scaling, defaults, and display formatting.
- **Full Stock + Custom Effect Library**:
  - All 151 stock effects compiled directly from [`Components/Effects/Decompiled/`](../Components/Effects/Decompiled/)
  - Custom **`Poly Whammy`** (4096-pt phase-locked polyphonic pitch shifter, ±2 octaves & Dive Bomb in FX1/FX2/FX3)
  - Custom **`Stone Pha`** (Zoom MS-70CDR Small Stone phaser in FX3)
  - **60 real Factory Cabinet IRs** + 10 User `.wav` IR slots (drag-and-drop `.wav` onto the window while editing a User IR slot!) + 12 microphone voicing models, XYZ tone, Low Cut, Hi Cut
  - **99 real Factory Presets (`P01`–`P99`)** + 4 custom showcase presets (`U01 Poly Whammy +12`, `U02 Poly Drop -6 st`, `U03 Dive Bomb Metal`, `U04 Stone Pha Clean`)
- **Multiple Audio Sources**:
  - **LIVE IN**: Real-time low-latency sound card / USB guitar interface input (CoreAudio on macOS, PipeWire/ALSA on Linux, WASAPI on Windows) with live device cycling and `CH1`/`CH2`/`L+R` routing
  - **WAV FILE**: Drag-and-drop or click `LOAD WAV` (supports 16/24/32-bit PCM & 32-bit Float WAV at any sample rate, auto-resampled to 44.1 kHz stereo)
  - **DI RIFF**: Built-in 6-string Karplus-Strong polyphonic guitar riff generator to audition every effect immediately without plugging in a guitar
  - **Offline WAV Render**: Batch-process any dry guitar recording via `--render in.wav out.wav`
- **Authentic Ampero Mini Hardware & Touchscreen UI**:
  - 7 selectable Ampero Mini skin themes (`Vanilla`, `Orange`, `Marigold`, `Matcha`, `Ocean`, `Purple`, `Crimson`)
  - Home, Edit (with rotary knobs & full searchable model browser), CTRL/EXP assignment, Chromatic Tuner (`A4 = 440 Hz`), and Preset Bank screens
  - Dual stompbox footswitches (`PATCH -` / `PATCH +`), `TAP TEMPO`, `BYPASS`, Master Volume knob, and interactive **EXP1 Expression Pedal**
- **macOS CoreMIDI Input**: Automatically listens to connected MIDI controllers for `CC #11` (EXP1), `CC #93` (direct Poly Whammy), **Pitch Bend (`0xE0`)** (direct Poly Whammy), `PC` (preset recall), `CC 48..56` (block bypass), and `CC 102..119` (block/param control).

## Building & Running (macOS)

Prerequisite: `sdl3` (`brew install sdl3`).

```bash
cd Emulator
make -j8
./ampero_mini_emu
```

### Command-Line Options

```bash
./ampero_mini_emu                                      # Launch interactive GUI
./ampero_mini_emu --live                               # Start directly on live audio interface
./ampero_mini_emu --wav my_guitar_di.wav --preset 1    # Load WAV on U02 (Poly Drop -6 st)
./ampero_mini_emu --render dry.wav wet.wav --preset 0  # Offline render through U01 (Poly Whammy)
./ampero_mini_emu --self-test                          # Headless test across all 329 effect slots
```

### Keyboard Shortcuts

- `Left` / `Right`: Previous / Next preset
- `Space`: Play/Pause DI Riff or WAV track
- `1` / `2` / `3` / `4`: Switch Home / Edit / CTRL-EXP / Presets screens
- `T`: Toggle Chromatic Tuner
- `B`: Toggle Global True Bypass

## DAW Plugin (GarageBand / Logic Pro / macOS Audio Unit)

GarageBand on macOS loads **Audio Unit v2 (`.component`)** plugins (it does not load VST2/VST3). The `au` target compiles the complete Ampero Mini DSP engine (all 151 stock effects + `Poly Whammy` + `Stone Pha` + 60 factory Cab IRs + 99 factory presets) with a native Cocoa UI into a self-contained, `auval`-validated **Audio Unit v2** bundle (`build/AmperoMini.component`). It works in **GarageBand**, **Logic Pro**, **MainStage**, **Reaper**, **Ableton Live**, and any macOS AU host.

### Build, Install & Validate

```bash
cd Emulator
make -j8 au          # Build & ad-hoc sign build/AmperoMini.component
make install-au      # Install to ~/Library/Audio/Plug-Ins/Components/AmperoMini.component
killall -9 AudioComponentRegistrar   # Refresh macOS AU cache
auval -v aufx AmMn HtnE              # Verify Apple AU validation passes
```

### Loading in GarageBand

1. Open **GarageBand → Settings → Audio/MIDI** and ensure **Audio Units** is enabled.
2. Create or select a **Guitar / Audio** track and open **Smart Controls (`B`) → Plug-ins**.
3. Click an empty plug-in slot and choose **Audio Units → Hotone → Ampero Mini**.
4. Click the **Ampero Mini** slot to open the custom Cocoa pedalboard UI:
   - Choose any of the **103 presets** (`U01–U04` custom + `P01–P99` factory) from the top bar or GarageBand's preset menu.
   - Click any of the **9 signal-chain blocks** (`FX1`, `FX2`, `AMP`, `NR`, `CAB`, `EQ`, `FX3`, `DLY`, `REVB`) to toggle it on/off, reorder the chain (`<<` / `>>`), pick any of the **329 effect models**, and tweak all parameters.
   - Use the right-side **EXP1 / Whammy** pedal slider — or press **`A`** in GarageBand to draw track automation for **EXP1 Pedal**, **Whammy Shift**, **Whammy Mix**, **Input Gain**, **Master Volume**, **Patch Volume**, or **Global Bypass**.
   - Full rig state (all 9 blocks, models, parameters, chain order) is automatically saved inside your GarageBand `.band` project.
