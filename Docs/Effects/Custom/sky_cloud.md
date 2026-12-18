# Sky Cloud

Select **REVB → Sky Cloud** (index 13, preset code 0x0202). The stock Cloud at
index 10 is unchanged. This experimental port uses the Twelve Study reconstruction
of bank 09 of BigSky 1.49. It has not been measured on the hardware.

| Control | Default | Mapping |
|---|---:|---|
| Mix | 35 | Linear wet percentage with smoothing |
| Pre Delay | 35 | 0–100 ms, quantized to 256 steps |
| Decay | 38 | 1–50 s, quadratic, about 8 s at the default |
| Low End | 50 | Input high-pass control |
| Diffusion | 86 | Six groups of four diffusers |
| Tone | 68 | Feedback damping and bass shaping |
| Mod | 48 | Modulation rate and depth |
| Trail | On | Stop feeding the wet path on bypass, preserving its tail |

The MCU sends percentages as floor(255 × value / 100). Trail Off bypasses
immediately and invalidates the old tail on restart. A topology change can
also reset an instance. The dry path stays at 44.1 kHz. The mono excitation
and stereo wet return use causal 32-tap Blackman-windowed sinc filters at a
160/147 ratio. Run `python3 Components/Effects/ThirdParty/Strymon/BigSky/generate_fir.py` to
rebuild the coefficient include. Eight frames of wet latency match Twelve Study.
The circular pre-delay, float libm controls and LFO, native float operations,
and mix/trail handling are target adaptations.

Each instance reserves 2 KiB in the fast arena and 1,067,776 bytes in SDRAM.
The GCC NOLOAD pool was increased by one such tank. A bitmap clears 32-word
pages on first write. Unwritten pages and unfilled pre-delay samples read
as zero. No heap allocation or bulk tank reset occurs in the audio callback.
The emulator embeds one independent state in each engine. Firmware instances
use the native allocator. Additional instances depend on contiguous free regions.

## Verification

Run `make -C Emulator test au` on macOS, `make -j4 dsp mcu` and `make test`.
The native harness checks stereo output, stale memory, delay, bypass and trails.
The emulator test requires a nonzero late tail. The optional firmware container
test needs both packed app images. GCC is the tested ARM toolchain.

The 40% CPU reservation is provisional. Measure worst-case block time against
the 1.45 ms deadline on the M7, including control changes, Trails, cache misses
and other active effects. Start with one instance. The desktop tests do not
establish real-time performance, pedal equivalence or update safety.
