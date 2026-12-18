# DSP workload on Ampero Mini

The full 27-model selection and Poly Whammy were tested as **isolated**
Thumb callbacks under Unicorn 2.1.4. This measures instructions, not M7 cycles.
The input is a deterministic sine wave at 44.1 kHz, stereo, 64 frames per
block. The table averages blocks 5–12 and shows the maximum of those eight
blocks. The two builds produced identical SHA-256 digests of the twelve
output blocks for each row. This short run cannot validate reverb tails.
A separate host comparison exercised 2048 blocks per modified model.

Build with GCC Arm Embedded 15.3 and run from the project root.

```sh
make -j6 dsp
python3 Tools/benchmark_effects_arm.py MainDSP/Project/Build/gcc/MainDSP.elf
```

The optional probe needs Unicorn 2.1.4, a host C compiler and ARM binutils.
Pass optional symbol substrings to filter. Preserve a baseline ELF before
rebuilding. Results include all instructions in the kernel and its callees.
The benchmark does not include other effects, the looper or DMA interrupts.

| Symbol | Previous mean | New mean | New peak | Reduction |
|---|---:|---:|---:|---:|
| astra_CAP_FIXED | 1,031,384 | 673,378 | 690,521 | 34.7% |
| astra_CAP_MULTI | 1,032,231 | 674,242 | 691,384 | 34.7% |
| astra_CAP_SINGLE | 1,101,111 | 698,801 | 716,667 | 36.5% |
| astra_DECO_BOUNCE | 1,811,216 | 852,226 | 875,230 | 52.9% |
| astra_DECO_CASSETTE | 2,434,811 | 894,078 | 918,322 | 63.3% |
| astra_DECO_CLASSIC | 1,808,882 | 848,988 | 871,900 | 53.1% |
| astra_DECO_FLANGE | 1,815,416 | 856,706 | 879,838 | 52.8% |
| astra_DECO_INVERT | 1,810,656 | 851,666 | 874,654 | 53.0% |
| astra_DECO_SUM | 1,810,656 | 851,666 | 874,654 | 53.0% |
| astra_FLINT_HALL | 436,845 | 403,043 | 414,576 | 7.7% |
| astra_FLINT_HARM | 196,038 | 161,574 | 162,302 | 17.6% |
| astra_FLINT_PHOTO | 175,151 | 141,104 | 141,722 | 19.4% |
| astra_FLINT_PLATE | 758,180 | 725,003 | 748,176 | 4.4% |
| astra_FLINT_SPRING | 844,293 | 810,524 | 836,712 | 4.0% |
| astra_FLINT_TUBE | 302,244 | 146,625 | 147,287 | 51.5% |
| poly_whammy_init | 154,502 | 153,366 | 161,208 | 0.7% |
| sky_bloom_init | 1,340,414 | 1,067,826 | 1,097,104 | 20.3% |
| sky_chorale_init | 1,874,765 | 1,440,500 | 1,480,118 | 23.2% |
| sky_cloud_init | 261,356 | 261,356 | 262,725 | 0.0% |
| sky_hall_init | 2,199,887 | 1,334,248 | 1,372,325 | 39.3% |
| sky_magneto_init | 626,374 | 387,695 | 402,315 | 38.1% |
| sky_nonlinear_init | 2,455,452 | 1,655,714 | 1,701,291 | 32.6% |
| sky_plate_init | 500,998 | 397,014 | 407,416 | 20.8% |
| sky_reflections_init | 1,935,947 | 1,339,360 | 1,375,960 | 30.8% |
| sky_room_init | 2,027,028 | 1,334,335 | 1,371,818 | 34.2% |
| sky_shimmer_init | 1,508,982 | 1,216,574 | 1,249,886 | 19.4% |
| sky_spring_init | 1,471,913 | 930,669 | 955,666 | 36.8% |
| sky_swell_init | 1,644,343 | 1,190,528 | 1,223,748 | 27.6% |

## Hardware validation

At 600 MHz, 64 frames allow about 871,000 cycles for the **whole** audio
chain. The M7 can issue more than one instruction per cycle but has data
dependencies, memory stalls and interrupt overhead. In particular, Nonlinear,
Chorale, Hall, Room, Reflections, Shimmer and Swell still need substantial
work. None of the numbers is a safe CPU percentage.

Start with a single enabled model and observe the DSP meter and audio.
Test Poly Whammy at +12 and +24 semitones, repeated bypass, sustained tails
and El Capistan head changes. Check long runs before adding other slots.
Five clustered deadline misses still latch the overload protection. After
64 consecutive healthy callbacks one prior miss expires. A latched overload
still requires a patch reload. An isolated missed block can still be audible.

## Opt2, 2026-12-18

Measured on the pedal with Opt1 and one isolated effect. PolyWhammy 39%,
Flint Tube and Photo 42%, Harm 45%, Sky Magneto 73%, Plate 85%. The four
Doubletracker effects and the remaining Sky banks except Cloud overloaded.
No new physical reading for Cloud, Deco saturation, Flint reverbs or Capistan.

Mean ARM instructions per 64 frames from the Opt2 ELF, same probe as above.

| Kernel | Opt1 | Opt2 |
|---|---:|---:|
| astra_DECO_BOUNCE | 852226 | 357888 |
| astra_DECO_CASSETTE | 894078 | 681271 |
| astra_DECO_CLASSIC | 848988 | 639541 |
| astra_DECO_FLANGE | 856706 | 361808 |
| astra_DECO_INVERT | 851666 | 357048 |
| astra_DECO_SUM | 851666 | 357048 |
| sky_bloom_init | 1067826 | 983377 |
| sky_chorale_init | 1440500 | 1369536 |
| sky_hall_init | 1334248 | 1293783 |
| sky_magneto_init | 387695 | 351654 |
| sky_nonlinear_init | 1655714 | 1615564 |
| sky_plate_init | 397014 | 360221 |
| sky_reflections_init | 1339360 | 1322982 |
| sky_room_init | 1334335 | 1288428 |
| sky_shimmer_init | 1216574 | 1174355 |
| sky_spring_init | 930669 | 913776 |
| sky_swell_init | 1190528 | 1124404 |

Sky retains page validation on every tank access. A byte per page fits
the existing 128 KiB VM allocation. Reset clears an extra 10.5 KiB.
ARM probe output hashes agree for every model except the four Doubletrackers.
The expensive Sky banks remain above the practical budget.

Deco keeps the original eightfold path for Classic and Cassette. The standalone
Doubletracker has fixed saturation bypass, but still needs the transfer table
and FIR response. Opt2 runs the table at 96 kHz with phase-zero filters.
This approximation changes nonlinear aliasing and startup transients.
To restore the eightfold reference set DECO_TRACKER_96K to 0 in
Components/Effects/ThirdParty/Strymon/Deco/tracker_fir.h and rebuild.
Do not switch paths during playback. Both use the same scratch buffers.

With all four trackers selected, run python3 Tools/check_deco_tracker.py.
On this Mac the signal/error ratio on deterministic stereo noise and control
changes was 65.29–66.78 dB including startup, 102.25–102.60 dB after the
first 256 blocks. These figures apply only to this stimulus. Check activation
at low monitor level as the reference also has a strong startup transient.

## Opt3, 2026-12-18

All three profiles in the packaged image are Reference. Measurements on the
same 12-block ARM probe. All output hashes matched Opt2, including startup.

| Kernel | Opt2 mean | Opt3 mean | Opt3 peak | Reduction |
|---|---:|---:|---:|---:|
| Sky Chorale | 1,369,536 | 585,707 | 600,909 | 57.2% |
| Sky Bloom | 983,377 | 691,523 | 710,169 | 29.7% |
| Sky Magneto | 351,654 | 305,571 | 320,990 | 13.1% |

Chorale now uses a direct 16-voice delay network, feedback gains and stereo
PM sums. Bloom checks contiguous coefficient vectors once. All three use a
checked fast path for delay pages. Regenerate from strymon-re/bigsky with
tools/export_sky.py and its tools/ampero fragments. Keep the 48 kHz reference
for desktop comparisons. The 4096-block host sweep with knob and bypass
changes matched Opt2 for all three models. Confirm actual load individually
on hardware before assuming that Bloom or Chorale will fit.

A separate mixed build measured 663,093 instructions for Bloom Eco and
570,506 for Chorale High. Changing the FIR alone is a modest saving.
Neither lower setting is active in Opt3.

## Opt4, 2026-12-18

Hardware feedback on Opt3, isolated models. Bloom, Chorale and Shimmer
reached 100%. Magneto was at 70% and stays on Reference.

| Model | Opt3 mean | Opt4 mean | Opt4_Shimmer48 mean |
|---|---:|---:|---:|
| Bloom | 691,523 | 310,293 | 310,357 |
| Chorale | 585,707 | 262,899 | 262,963 |
| Shimmer | 1,174,355 | 236,545 | 532,997 |
| Magneto | 305,571 | 307,069 | 307,005 |

Both variants specialize the 16 Shimmer lines and PM accesses directly
in C. The 48 kHz Shimmer output hash matched Opt3 on the ARM probe.
The Live versions halve the host rate on the wet path and are approximate.
All three passed the wet-tail and automation smoke test. Shimmer Live
decayed faster than Reference in the noise-burst test. Neither image
has been tested on the physical pedal yet.

The shipped code executes native ARM instructions. SHARC register slots,
address translation and stack accesses still occur in lifted parts of the
C kernels. Cloud uses a direct algorithm. Profile further replacements at
48 kHz against the reference before considering more quality reductions.
