# Selectable Strymon effects on Ampero Mini

See [ARM workload measurements](arm_workload.md) for limitations before testing on hardware.

Edit [StrymonEffects.conf](../../../StrymonEffects.conf) in the repository root.
Use `[x]` to include a model and `[ ]` to omit it. Keep every line exactly once.
Comments begin with `#`. The GCC Makefiles generate tables for both processors
and the desktop emulator. Build from the repository root with the usual toolchain.

```sh
make -j6 pack PACK_ARGS="--output Tools/Output/AmperoMini_Astra.bin"
make -C Emulator -j6 test au
make test
```

The first command produces a USB image using the packer's default bank and IRs.
It does not flash a device. Keep the two firmware halves on the same selection.
Back up user patches and keep the configuration alongside the image. PC codes
are stable. Local model numbers are compacted within each category. Check
patches using raw extension-slot numbers after changing the selection. Old
Sky patches may require Width 100 and Wet dB 0 (stored as 24).

| Block | Models | PC codes |
|---|---|---|
| REVB | [Sky Cloud](sky_cloud.md) and [11 Sky banks](sky_banks.md) | 0202–020D |
| FX3 | Flint Harm, Tube, Photo | 0310–0312 |
| REVB | Flint Spring, Plate, Hall | 0320–0322 |
| FX2 | Deco Classic, Cassette | 0330–0331 |
| FX3 | Deco Sum, Invert, Bounce, Flange | 0340–0343 |
| DLY | Cap Fixed, Multi, Single | 0350–0352 |

Each Cap delay has modes A/B/C. Tap follows the Ampero interval in ms when
enabled. In Single C, switch Tap off and on to issue a sound-on-sound press.
Hold is a separate switch. Flange engages Deco's auto-flange control.
The Flint and Deco halves run independently. Shared engines remain linked
as long as one of their models needs them.

Sky uses its existing 48 kHz kernels. The other engines run at 96 kHz with
32-tap polyphase filters to and from stereo 44.1 kHz. Dry paths and control
mappings are software reconstructions. Refresh these engines with
`python3 Tools/import_astra.py ../strymon-re` only when updating the sources.
Ordinary builds are self-contained. The supported build here is GNU Make/GCC.

The full build reserves 6,553,600 bytes at the end of the looper SDRAM region.
A compile-time check protects the existing 50-second buffer and a guard frame.
This is a shared pool for active instances. A Cap delay can consume the whole
pool. Other native effects can use unused legacy regions. If a contiguous
allocation fails the slot is bypassed. A model being present in the firmware
does not guarantee that all combinations run together.

CPU weights are estimates. Before live use, measure processing time on the
physical M7 with a 64-frame deadline of about 1.45 ms. Check patch changes,
delay clears, looper overdubs, tails and worst-case chains. Host tests check
routing, finite output, changes and mode selection. They cannot establish
hardware timing or analog equivalence.
