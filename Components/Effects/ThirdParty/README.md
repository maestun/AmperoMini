# Additional DSP engines

Use `Manufacturer/Product/Algorithm` when a product has separate engines.
Keep shared algorithms in a single implementation. The stock Hotone kernels
stay in `../Decompiled`. The registry and memory allocator stay in `../NativeFX`.

- **Strymon** contains [BigSky](Strymon/BigSky), [Flint](Strymon/Flint), [Deco](Strymon/Deco) and [El Capistan](Strymon/ElCapistan).
  Flint separates Tremolo, Reverb and Routing. BigSky shares its bank adapter
  across eleven kernels and has a dedicated Cloud implementation.
  [Shared](Strymon/Shared) holds the Ampero adapter, conversion filters and
  generated tables. Edit [StrymonEffects.conf](../../../StrymonEffects.conf)
  to choose models. See the [build notes](../../../Docs/Effects/Custom/astra.md).
- **Zoom** groups five [MS-70CDR](Zoom/MS-70CDR) ports by algorithm.
- **[Custom](Custom)** contains original implementations including PolyWhammy
  and DualBarberpolePhaser. FDNReverb shares its tank between Plate and Shimmer.
  The other engines are DualTapeDelay, AsymmetricOverdrive, ParametricEQ and NoiseGate.

When adding a source, update the main DSP project file used by the GCC manifest,
the emulator if applicable and the host tests. Selectable Strymon sources
are listed in `Tools/strymon.py`. Run `make -j6 dsp mcu`, `make test` and
`make -C Emulator -j6 test au` from the repository root.
