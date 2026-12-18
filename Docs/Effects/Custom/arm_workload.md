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
