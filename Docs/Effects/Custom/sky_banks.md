# Sky reverbs on Ampero Mini

With all Sky models enabled, [Sky Cloud](sky_cloud.md) remains REVB 13. The following native slots share
sky_banks.c. All provide Mix, Pre (0–100 ms) and Trail.

| REVB | PC code | Model | Additional controls |
|---|---|---|---|
| 14 | 0x0203 | Sky Bloom | Decay, Length, Feedback |
| 15 | 0x0204 | Sky Chorale | Decay, Vowel, Reso, Mod |
| 16 | 0x0205 | Sky Shimmer | Decay, Shift1, Shift2, Amount, Mode |
| 17 | 0x0206 | Sky Magneto | Width, Wet dB |
| 18 | 0x0207 | Sky Nonlinear | Width, Wet dB |
| 19 | 0x0208 | Sky Reflections | Width, Wet dB |
| 20 | 0x0209 | Sky Room | Width, Wet dB |
| 21 | 0x020A | Sky Hall | Width, Wet dB |
| 22 | 0x020B | Sky Plate | Width, Wet dB |
| 23 | 0x020C | Sky Spring | Width, Wet dB |
| 24 | 0x020D | Sky Swell | Decay |

REVB 17–23 keep the internal voicings reconstructed in Heaven. Width ranges from 0 to 200% and wet gain from −24 to +18 dB.
The wet path runs at 48 kHz via the shared 160/147 filters. The direct path
stays at 44.1 kHz. Shimmer uses cosf. ARM float rounding and flush-to-zero
can differ from desktop results.

From strymon-re/bigsky, run `make all` then `python3 tools/export_sky.py /path/to/AmperoMini`
to regenerate banks from the C kernels and initialization snapshots.
Run `sh tools/sky_compare.sh /path/to/AmperoMini` for static wet comparisons
against Twelve Study Live. These tests do not measure physical hardware.

The maximum instance reserves 2 KiB of fast state and 1,703,936 bytes of
SDRAM. Delay pages are cleared on demand. GCC places the new kernels in
executable SDRAM. Check the DSP link map after any change to code or flags.
The 55% load estimate (40% for Sky Cloud) is provisional. Measure worst-case
64-frame processing time, model changes, trails and combined effects on M7
before relying on real-time operation. Keil builds remain unverified.
