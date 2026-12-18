# Ampero Mini Stock DSP Effects — Decompiled C & Technical Reference

Complete technical reference and C99 decompilation for all **151 unique stock DSP effect algorithms** (covering all **248 plugin slots** in `_acADSP_Algor` / `ADSP_Algor.bin`).

- **Extraction & disassembly tool:** [`Tools/extract_algor.py`](../../Tools/extract_algor.py) (outputs raw `.bin` and annotated `.asm` under gitignored `bin/hotone-mini/`)
- **Shared C99 header:** [`Components/Effects/Decompiled/decompiled_effect_common.h`](../../Components/Effects/Decompiled/decompiled_effect_common.h)
- **[Additional effects by manufacturer](../../Components/Effects/ThirdParty/README.md)**
  - [Selectable Strymon effects](Custom/astra.md) — firmware selection, controls, memory and testing
  - [Sky Cloud](Custom/sky_cloud.md) — 48 kHz Cloud wet engine with stereo 44.1 kHz return (`REVB[13]`)
  - [Sky Bloom through Sky Swell](Custom/sky_banks.md) — eleven additional reverbs (`REVB[14..24]`)
  - [`Stone Pha`](../../Components/Effects/ThirdParty/Zoom/MS-70CDR/StonePha/stone_pha.c) — Zoom MS-70CDR Small Stone phaser port (`FX3_MOD[30]`)
  - [`Poly Whammy`](ThirdParty/Custom/PolyWhammy/poly_whammy.md) ([`poly_whammy.c`](../../Components/Effects/ThirdParty/Custom/PolyWhammy/poly_whammy.c)) — Low-latency 4096-pt phase-locked polyphonic pitch shifter, ±2 octaves & Dive Bomb (`FX1[60]`, `FX2[60]`, `FX3_MOD[31]`)

## Summary by Category

| Category | Unique Effects | Total Slots |
| --- | ---: | ---: |
| Noise Reduction (`NR`) | 2 | 6 |
| Cabinet IR (`IR_CAB`) | 1 | 1 |
| Equalizers (`EQ`) | 7 | 7 |
| Delays (`DLY`) | 17 | 17 |
| Reverbs (`REVB`) | 11 | 11 |
| Dynamics, Filters, Pitch & Drives (`FX1` / `FX2_DRV`) | 27 | 54 |
| Modulation & Specialty (`FX3_MOD`) | 30 | 82 |
| Amplifiers & Preamps (`AMP`) | 56 | 70 |
| **Total** | **151** | **248** |

## Noise Reduction (`NR`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **Smart Gate** (`SmartGate`) | `NR[0], FX1[5], FX2_DRV[21]` | 4,516 | Threshold | [`Smart_Gate.md`](NR/Smart_Gate.md) | [`Smart_Gate.c`](../../Components/Effects/Decompiled/NR/Smart_Gate.c) |
| **Fast Gate** (`FastGate`) | `NR[1], FX1[6], FX2_DRV[22]` | 4,660 | Threshold, Mode | [`Fast_Gate.md`](NR/Fast_Gate.md) | [`Fast_Gate.c`](../../Components/Effects/Decompiled/NR/Fast_Gate.c) |

## Cabinet IR (`IR_CAB`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **IR_CAB_IR** (`IR_CAB_IR`) | `IR_CAB[0]` | 52 | Mic Type, Volume, Position X, Position Y, Position Z, Low Cut, Hi Cut | [`IR_CAB_IR.md`](IR_CAB/IR_CAB_IR.md) | [`IR_CAB_IR.c`](../../Components/Effects/Decompiled/IR_CAB/IR_CAB_IR.c) |

## Equalizers (`EQ`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **Guitar EQ 1** (`GuitarEQ1`) | `EQ[0]` | 8,424 | 125Hz, 400Hz, 800Hz, 1.6kHz, 4kHz, Volume | [`Guitar_EQ_1.md`](EQ/Guitar_EQ_1.md) | [`Guitar_EQ_1.c`](../../Components/Effects/Decompiled/EQ/Guitar_EQ_1.c) |
| **Guitar EQ 2** (`GuitarEQ2`) | `EQ[1]` | 8,424 | 100Hz, 500Hz, 1kHz, 3kHz, 6kHz, Volume | [`Guitar_EQ_2.md`](EQ/Guitar_EQ_2.md) | [`Guitar_EQ_2.c`](../../Components/Effects/Decompiled/EQ/Guitar_EQ_2.c) |
| **Bass EQ 1** (`BassEQ1`) | `EQ[2]` | 8,152 | 33Hz, 150Hz, 600Hz, 2kHz, 8kHz, Volume | [`Bass_EQ_1.md`](EQ/Bass_EQ_1.md) | [`Bass_EQ_1.c`](../../Components/Effects/Decompiled/EQ/Bass_EQ_1.c) |
| **Bass EQ 2** (`BassEQ2`) | `EQ[3]` | 8,152 | 50Hz, 120Hz, 400Hz, 800Hz, 4.5kHz, Volume | [`Bass_EQ_2.md`](EQ/Bass_EQ_2.md) | [`Bass_EQ_2.c`](../../Components/Effects/Decompiled/EQ/Bass_EQ_2.c) |
| **Para EQ** (`ParaEQ`) | `EQ[4]` | 7,968 | Band 1, Q 1, Gain 1, Band 2, Q 2, Gain 2, Band 3, Q 3, Gain 3, Band 4, Q 4, Gain 4, Lo Shelf, Hi Shelf, Volume | [`Para_EQ.md`](EQ/Para_EQ.md) | [`Para_EQ.c`](../../Components/Effects/Decompiled/EQ/Para_EQ.c) |
| **Graphic EQ** (`GraphicEQ`) | `EQ[5]` | 8,936 | 31Hz, 63Hz, 125Hz, 250Hz, 500Hz, 1kHz, 2kHz, 4kHz, 8kHz, 16kHz, Volume | [`Graphic_EQ.md`](EQ/Graphic_EQ.md) | [`Graphic_EQ.c`](../../Components/Effects/Decompiled/EQ/Graphic_EQ.c) |
| **V-EQ** (`VEQ`) | `EQ[6]` | 8,496 | 80Hz, 240Hz, 750Hz, 2.2kHz, 6.6kHz | [`V-EQ.md`](EQ/V-EQ.md) | [`V-EQ.c`](../../Components/Effects/Decompiled/EQ/V-EQ.c) |

## Delays (`DLY`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **Sweetie** (`Sweetie`) | `DLY[0]` | 5,172 | Mix, Feedback, Time, Sync, Trail | [`Sweetie.md`](DLY/Sweetie.md) | [`Sweetie.c`](../../Components/Effects/Decompiled/DLY/Sweetie.c) |
| **Recaller** (`Recaller`) | `DLY[1]` | 3,180 | Mix, Feedback, Time, Sync, Trail | [`Recaller.md`](DLY/Recaller.md) | [`Recaller.c`](../../Components/Effects/Decompiled/DLY/Recaller.c) |
| **Pure Eko** (`PureEko`) | `DLY[2]` | 2,176 | Mix, Feedback, Time, Sync, Trail | [`Pure_Eko.md`](DLY/Pure_Eko.md) | [`Pure_Eko.c`](../../Components/Effects/Decompiled/DLY/Pure_Eko.c) |
| **Analog Eko** (`AnalogEko`) | `DLY[3]` | 3,648 | Mix, Feedback, Time, Sync, Trail | [`Analog_Eko.md`](DLY/Analog_Eko.md) | [`Analog_Eko.c`](../../Components/Effects/Decompiled/DLY/Analog_Eko.c) |
| **Mag Eko** (`MagEko`) | `DLY[4]` | 4,680 | Mix, Feedback, Time, Sync, Trail | [`Mag_Eko.md`](DLY/Mag_Eko.md) | [`Mag_Eko.c`](../../Components/Effects/Decompiled/DLY/Mag_Eko.c) |
| **Tube Eko** (`TubeEko`) | `DLY[5]` | 2,816 | Mix, Feedback, Time, Sync, Trail | [`Tube_Eko.md`](DLY/Tube_Eko.md) | [`Tube_Eko.c`](../../Components/Effects/Decompiled/DLY/Tube_Eko.c) |
| **Backmask** (`Backmask`) | `DLY[6]` | 2,240 | Mix, Feedback, Time, Sync, Trail | [`Backmask.md`](DLY/Backmask.md) | [`Backmask.c`](../../Components/Effects/Decompiled/DLY/Backmask.c) |
| **Ping Pong** (`PingPong`) | `DLY[7]` | 4,372 | Mix, Feedback, Time, Sync, Trail | [`Ping_Pong.md`](DLY/Ping_Pong.md) | [`Ping_Pong.c`](../../Components/Effects/Decompiled/DLY/Ping_Pong.c) |
| **Multi Head** (`MultiEko`) | `DLY[8]` | 7,216 | Mix, Feedback, Time, Tone, Mode, Sync, Trail | [`Multi_Head.md`](DLY/Multi_Head.md) | [`Multi_Head.c`](../../Components/Effects/Decompiled/DLY/Multi_Head.c) |
| **Slapback** (`Slapback`) | `DLY[9]` | 2,380 | Mix, Feedback, Time, Trail | [`Slapback.md`](DLY/Slapback.md) | [`Slapback.c`](../../Components/Effects/Decompiled/DLY/Slapback.c) |
| **Vintage Rack** (`VintageRack`) | `DLY[10]` | 9,404 | Mix, Feedback, Time, Mod, Tone, Sync, Trail | [`Vintage_Rack.md`](DLY/Vintage_Rack.md) | [`Vintage_Rack.c`](../../Components/Effects/Decompiled/DLY/Vintage_Rack.c) |
| **Sweep Eko** (`SweepEko`) | `DLY[11]` | 5,024 | Mix, Feedback, Time, Sweep Depth, Sweep Rate, Swp Sync, Time Sync, Trail | [`Sweep_Eko.md`](DLY/Sweep_Eko.md) | [`Sweep_Eko.c`](../../Components/Effects/Decompiled/DLY/Sweep_Eko.c) |
| **Trem Eko** (`TremEko`) | `DLY[12]` | 5,000 | Mix, Feedback, Time, Trem Depth, Trem Rate, Trem Sync, Time Sync, Trail | [`Trem_Eko.md`](DLY/Trem_Eko.md) | [`Trem_Eko.c`](../../Components/Effects/Decompiled/DLY/Trem_Eko.c) |
| **Lofi Eko** (`LofiEko`) | `DLY[13]` | 7,400 | Mix, Feedback, Time, Bit, Krush, Sync, Trail | [`Lofi_Eko.md`](DLY/Lofi_Eko.md) | [`Lofi_Eko.c`](../../Components/Effects/Decompiled/DLY/Lofi_Eko.c) |
| **Ring Eko** (`RingEko`) | `DLY[14]` | 9,628 | Dly Mix, Feedback, Time, Ring Mix, Freq, Tone, Sync, Trail | [`Ring_Eko.md`](DLY/Ring_Eko.md) | [`Ring_Eko.c`](../../Components/Effects/Decompiled/DLY/Ring_Eko.c) |
| **Ekoverb** (`Ekoverb`) | `DLY[15]` | 11,280 | Dly Mix, Feedback, Time, Rvb Mix, Hi Cut, Decay, Sync, Trail | [`Ekoverb.md`](DLY/Ekoverb.md) | [`Ekoverb.c`](../../Components/Effects/Decompiled/DLY/Ekoverb.c) |
| **2290 Mod** (`2290Mod`) | `DLY[16]` | 4,552 | Mix, Feedback, Time, Mod Rate, Mod Depth, Phase Reverse, Low Cut, High Cut, Level, Sync, Trail | [`2290_Mod.md`](DLY/2290_Mod.md) | [`2290_Mod.c`](../../Components/Effects/Decompiled/DLY/2290_Mod.c) |

## Reverbs (`REVB`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **Room** (`Room`) | `REVB[0]` | 14,104 | Mix, Pre Delay, Decay, Trail | [`Room.md`](REVB/Room.md) | [`Room.c`](../../Components/Effects/Decompiled/REVB/Room.c) |
| **Hall** (`Hall`) | `REVB[1]` | 14,144 | Mix, Pre Delay, Decay, Trail | [`Hall.md`](REVB/Hall.md) | [`Hall.c`](../../Components/Effects/Decompiled/REVB/Hall.c) |
| **Church** (`Church`) | `REVB[2]` | 14,144 | Mix, Pre Delay, Decay, Trail | [`Church.md`](REVB/Church.md) | [`Church.c`](../../Components/Effects/Decompiled/REVB/Church.c) |
| **Plate** (`Plate`) | `REVB[3]` | 14,188 | Mix, Decay, High Damp, Trail | [`Plate.md`](REVB/Plate.md) | [`Plate.c`](../../Components/Effects/Decompiled/REVB/Plate.c) |
| **Spring** (`Spring`) | `REVB[4]` | 14,148 | Mix, Decay, Tone, Trail | [`Spring.md`](REVB/Spring.md) | [`Spring.c`](../../Components/Effects/Decompiled/REVB/Spring.c) |
| **Izumi** (`Izumi`) | `REVB[5]` | 14,060 | Mix, Decay, Trail | [`Izumi.md`](REVB/Izumi.md) | [`Izumi.c`](../../Components/Effects/Decompiled/REVB/Izumi.c) |
| **Northstar** (`Northstar`) | `REVB[6]` | 14,076 | Mix, Decay, Trail | [`Northstar.md`](REVB/Northstar.md) | [`Northstar.c`](../../Components/Effects/Decompiled/REVB/Northstar.c) |
| **Oceandeep** (`Oceandeep`) | `REVB[7]` | 14,076 | Mix, Decay, Trail | [`Oceandeep.md`](REVB/Oceandeep.md) | [`Oceandeep.c`](../../Components/Effects/Decompiled/REVB/Oceandeep.c) |
| **Sweet Space** (`SweetSpace`) | `REVB[8]` | 14,016 | Mix, Pre Delay, Decay, Lo End, Hi End, Trail | [`Sweet_Space.md`](REVB/Sweet_Space.md) | [`Sweet_Space.c`](../../Components/Effects/Decompiled/REVB/Sweet_Space.c) |
| **Shimmer** (`Shimmer`) | `REVB[9]` | 20,160 | Mix, Pre Delay, Decay, Lo End, Hi End, Trail | [`Shimmer.md`](REVB/Shimmer.md) | [`Shimmer.c`](../../Components/Effects/Decompiled/REVB/Shimmer.c) |
| **Cloud** (`Church`) | `REVB[10]` | 9,344 | Mix, Pre Delay, Decay, Low Damp, Hi Damp, Mod, Trail | [`Cloud.md`](REVB/Cloud.md) | [`Cloud.c`](../../Components/Effects/Decompiled/REVB/Cloud.c) |

## Dynamics, Filters, Pitch & Drives (`FX1` / `FX2_DRV`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **Comprosso** (`Comprosso`) | `FX1[0], FX2_DRV[16]` | 5,632 | Sustain, Output | [`Comprosso.md`](FX1/Comprosso.md) | [`Comprosso.c`](../../Components/Effects/Decompiled/FX1/Comprosso.c) |
| **Green Drive** (`GreenDrive`) | `FX1[21], FX2_DRV[0]` | 6,472 | Gain, Tone, Volume | [`Green_Drive.md`](FX1/Green_Drive.md) | [`Green_Drive.c`](../../Components/Effects/Decompiled/FX1/Green_Drive.c) |
| **Squeezer** (`Squeezer`) | `FX1[1], FX2_DRV[17]` | 8,820 | Threshold, Ratio, Output, Attack, Release, Tone, Blend | [`Squeezer.md`](FX1/Squeezer.md) | [`Squeezer.c`](../../Components/Effects/Decompiled/FX1/Squeezer.c) |
| **Super Drive** (`SuperDrive`) | `FX1[22], FX2_DRV[1]` | 6,480 | Gain, Tone, Volume | [`Super_Drive.md`](FX1/Super_Drive.md) | [`Super_Drive.c`](../../Components/Effects/Decompiled/FX1/Super_Drive.c) |
| **Affinity Boost** (`AffinityBoost`) | `FX1[2], FX2_DRV[18]` | 7,068 | Gain, Volume, Bass, Treble | [`Affinity_Boost.md`](FX1/Affinity_Boost.md) | [`Affinity_Boost.c`](../../Components/Effects/Decompiled/FX1/Affinity_Boost.c) |
| **Screamood** (`Screamood`) | `FX1[23], FX2_DRV[2]` | 6,696 | Gain, Tone, Volume, Fat, Air | [`Screamood.md`](FX1/Screamood.md) | [`Screamood.c`](../../Components/Effects/Decompiled/FX1/Screamood.c) |
| **FET Boost** (`FETBooster`) | `FX1[3], FX2_DRV[19]` | 6,792 | Bass, Treble, Volume, Low Cut | [`FET_Boost.md`](FX1/FET_Boost.md) | [`FET_Boost.c`](../../Components/Effects/Decompiled/FX1/FET_Boost.c) |
| **Zen Garden** (`ZenGarden`) | `FX1[24], FX2_DRV[3]` | 4,488 | Gain, Tone, Volume, Voice | [`Zen_Garden.md`](FX1/Zen_Garden.md) | [`Zen_Garden.c`](../../Components/Effects/Decompiled/FX1/Zen_Garden.c) |
| **Big Pie** (`BigPie`) | `FX1[25], FX2_DRV[4]` | 5,204 | Sustain, Tone, Volume | [`Big_Pie.md`](FX1/Big_Pie.md) | [`Big_Pie.c`](../../Components/Effects/Decompiled/FX1/Big_Pie.c) |
| **Enhancer** (`Enhancer`) | `FX1[4], FX2_DRV[20]` | 5,024 | +3dB, Bright, Volume | [`Enhancer.md`](FX1/Enhancer.md) | [`Enhancer.c`](../../Components/Effects/Decompiled/FX1/Enhancer.c) |
| **Face Fuzz** (`FaceFuzz`) | `FX1[26], FX2_DRV[5]` | 2,760 | Fuzz, Volume | [`Face_Fuzz.md`](FX1/Face_Fuzz.md) | [`Face_Fuzz.c`](../../Components/Effects/Decompiled/FX1/Face_Fuzz.c) |
| **Bend Fuzz** (`BendFuzz`) | `FX1[27], FX2_DRV[6]` | 2,640 | Fuzz, Volume | [`Bend_Fuzz.md`](FX1/Bend_Fuzz.md) | [`Bend_Fuzz.c`](../../Components/Effects/Decompiled/FX1/Bend_Fuzz.c) |
| **Black Tail** (`BlackTail`) | `FX1[28], FX2_DRV[7]` | 8,940 | Gain, Filter, Volume | [`Black_Tail.md`](FX1/Black_Tail.md) | [`Black_Tail.c`](../../Components/Effects/Decompiled/FX1/Black_Tail.c) |
| **Smooth Dist** (`SmoothDist`) | `FX1[29], FX2_DRV[8]` | 4,052 | Gain, Tone, Volume | [`Smooth_Dist.md`](FX1/Smooth_Dist.md) | [`Smooth_Dist.c`](../../Components/Effects/Decompiled/FX1/Smooth_Dist.c) |
| **Governor** (`Governor`) | `FX1[30], FX2_DRV[9]` | 6,796 | Gain, Volume, Bass, Middle, Treble | [`Governor.md`](FX1/Governor.md) | [`Governor.c`](../../Components/Effects/Decompiled/FX1/Governor.c) |
| **Crunchist** (`Crunchist`) | `FX1[31], FX2_DRV[10]` | 4,616 | Gain, Tone, Volume | [`Crunchist.md`](FX1/Crunchist.md) | [`Crunchist.c`](../../Components/Effects/Decompiled/FX1/Crunchist.c) |
| **Voxy Wah** (`VoxyWah`) | `FX1[10], FX2_DRV[26]` | 4,724 | Range, Q, Volume | [`Voxy_Wah.md`](FX1/Voxy_Wah.md) | [`Voxy_Wah.c`](../../Components/Effects/Decompiled/FX1/Voxy_Wah.c) |
| **Bass Crusher** (`BassCrusher`) | `FX1[32], FX2_DRV[11]` | 7,016 | Gain, Blend, Volume, Bass, Treble | [`Bass_Crusher.md`](FX1/Bass_Crusher.md) | [`Bass_Crusher.c`](../../Components/Effects/Decompiled/FX1/Bass_Crusher.c) |
| **Cry Wah** (`CryWah`) | `FX1[11], FX2_DRV[27]` | 4,644 | Range, Q, Volume | [`Cry_Wah.md`](FX1/Cry_Wah.md) | [`Cry_Wah.c`](../../Components/Effects/Decompiled/FX1/Cry_Wah.c) |
| **Bass Press** (`BassPress`) | `FX1[12], FX2_DRV[28]` | 4,656 | Range, Q, Volume | [`Bass_Press.md`](FX1/Bass_Press.md) | [`Bass_Press.c`](../../Components/Effects/Decompiled/FX1/Bass_Press.c) |
| **Solid Steel** (`SolidSteel`) | `FX1[33], FX2_DRV[12]` | 6,520 | Gain, Tone, Volume, Mode, Blend | [`Solid_Steel.md`](FX1/Solid_Steel.md) | [`Solid_Steel.c`](../../Components/Effects/Decompiled/FX1/Solid_Steel.c) |
| **Magic T** (`MagicT`) | `FX1[34], FX2_DRV[13]` | 7,756 | Gain, Volume, Bass, Treble, Mode | [`Magic_T.md`](FX1/Magic_T.md) | [`Magic_T.c`](../../Components/Effects/Decompiled/FX1/Magic_T.c) |
| **Blues Butter** (`BluesButter`) | `FX1[35], FX2_DRV[14]` | 5,216 | Gain, Tone, Volume | [`Blues_Butter.md`](FX1/Blues_Butter.md) | [`Blues_Butter.c`](../../Components/Effects/Decompiled/FX1/Blues_Butter.c) |
| **Dr.Blues** (`DrBlues`) | `FX1[36], FX2_DRV[15]` | 5,844 | Gain, Tone, Volume | [`Dr.Blues.md`](FX1/Dr.Blues.md) | [`Dr.Blues.c`](../../Components/Effects/Decompiled/FX1/Dr.Blues.c) |
| **Gated Boost** (`GatedBoost`) | `FX1[52], FX2_DRV[52]` | 5,416 | Boost, Gate, Low Cut | [`Gated_Boost.md`](FX1/Gated_Boost.md) | [`Gated_Boost.c`](../../Components/Effects/Decompiled/FX1/Gated_Boost.c) |
| **Pitch Shift** (`PitchShift`) | `FX1[53], FX2_DRV[53]` | 3,884 | Pitch, Volume, Position, Dry | [`Pitch_Shift.md`](FX1/Pitch_Shift.md) | [`Pitch_Shift.c`](../../Components/Effects/Decompiled/FX1/Pitch_Shift.c) |
| **Precise Attack** (`PreciseAttack`) | `FX1[54], FX2_DRV[54]` | 17,828 | Gain, Tone, Volume, Attack, Gate | [`Precise_Attack.md`](FX1/Precise_Attack.md) | [`Precise_Attack.c`](../../Components/Effects/Decompiled/FX1/Precise_Attack.c) |

## Modulation & Specialty (`FX3_MOD`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **Aozora Chorus** (`AozoraChorus`) | `FX3_MOD[0], FX1[37], FX2_DRV[37]` | 5,876 | Depth, Rate, Tone, Sync | [`Aozora_Chorus.md`](FX3_MOD/Aozora_Chorus.md) | [`Aozora_Chorus.c`](../../Components/Effects/Decompiled/FX3_MOD/Aozora_Chorus.c) |
| **Grand Choruium** (`GrandChoruium`) | `FX3_MOD[1], FX1[38], FX2_DRV[38]` | 7,272 | Depth, Rate, E. Level, Sync | [`Grand_Choruium.md`](FX3_MOD/Grand_Choruium.md) | [`Grand_Choruium.c`](../../Components/Effects/Decompiled/FX3_MOD/Grand_Choruium.c) |
| **Liquid C** (`LiquidC`) | `FX3_MOD[2], FX1[39], FX2_DRV[39]` | 3,300 | Mode | [`Liquid_C.md`](FX3_MOD/Liquid_C.md) | [`Liquid_C.c`](../../Components/Effects/Decompiled/FX3_MOD/Liquid_C.c) |
| **Choruium B** (`ChoruiumB`) | `FX3_MOD[3], FX1[40], FX2_DRV[40]` | 4,596 | Depth, Rate, E.Level, Sync | [`Choruium_B.md`](FX3_MOD/Choruium_B.md) | [`Choruium_B.c`](../../Components/Effects/Decompiled/FX3_MOD/Choruium_B.c) |
| **Detune** (`Detune`) | `FX3_MOD[4], FX1[41], FX2_DRV[41]` | 10,016 | Range, Wet, Dry | [`Detune.md`](FX3_MOD/Detune.md) | [`Detune.c`](../../Components/Effects/Decompiled/FX3_MOD/Detune.c) |
| **Jetter** (`Jetter`) | `FX3_MOD[5], FX1[42], FX2_DRV[42]` | 3,840 | Depth, Rate, Pre Delay, Feedback, Sync | [`Jetter.md`](FX3_MOD/Jetter.md) | [`Jetter.c`](../../Components/Effects/Decompiled/FX3_MOD/Jetter.c) |
| **Jetter B** (`JetterB`) | `FX3_MOD[6], FX1[43], FX2_DRV[43]` | 4,004 | Depth, Rate, Pre Delay, Feedback, Sync | [`Jetter_B.md`](FX3_MOD/Jetter_B.md) | [`Jetter_B.c`](../../Components/Effects/Decompiled/FX3_MOD/Jetter_B.c) |
| **AC Sim** (`AcSim`) | `FX3_MOD[18], FX1[7], FX2_DRV[23]` | 7,460 | Body, Top, Volume, Mode | [`AC_Sim.md`](FX3_MOD/AC_Sim.md) | [`AC_Sim.c`](../../Components/Effects/Decompiled/FX3_MOD/AC_Sim.c) |
| **Jetter N** (`JetterN`) | `FX3_MOD[7]` | 3,840 | Depth, Rate, Pre Delay, Feedback, Sync | [`Jetter_N.md`](FX3_MOD/Jetter_N.md) | [`Jetter_N.c`](../../Components/Effects/Decompiled/FX3_MOD/Jetter_N.c) |
| **Toucher** (`Toucher`) | `FX3_MOD[19], FX1[8], FX2_DRV[24]` | 4,636 | Sens, Range, Q, Mix, Mode | [`Toucher.md`](FX3_MOD/Toucher.md) | [`Toucher.c`](../../Components/Effects/Decompiled/FX3_MOD/Toucher.c) |
| **Trem Jet** (`TremJet`) | `FX3_MOD[8]` | 5,840 | Flg Depth, Flg Rate, Feedback, Trm Depth, Trm Rate, Flg Sync, Trm Sync | [`Trem_Jet.md`](FX3_MOD/Trem_Jet.md) | [`Trem_Jet.c`](../../Components/Effects/Decompiled/FX3_MOD/Trem_Jet.c) |
| **Crier** (`Crier`) | `FX3_MOD[20], FX1[9], FX2_DRV[25]` | 5,280 | Depth, Rate, Volume, Low, Q, High, Sync | [`Crier.md`](FX3_MOD/Crier.md) | [`Crier.c`](../../Components/Effects/Decompiled/FX3_MOD/Crier.c) |
| **Pulser** (`Pulser`) | `FX3_MOD[9], FX1[44], FX2_DRV[44]` | 4,928 | Depth, Rate, Sync | [`Pulser.md`](FX3_MOD/Pulser.md) | [`Pulser.c`](../../Components/Effects/Decompiled/FX3_MOD/Pulser.c) |
| **Grand Vibrato** (`GrandVibrato`) | `FX3_MOD[10], FX1[45], FX2_DRV[45]` | 6,808 | Depth, Rate, Volume, Sync | [`Grand_Vibrato.md`](FX3_MOD/Grand_Vibrato.md) | [`Grand_Vibrato.c`](../../Components/Effects/Decompiled/FX3_MOD/Grand_Vibrato.c) |
| **Shiver T** (`ShiverT`) | `FX3_MOD[11]` | 3,676 | Sens, Rate, Output, Sync | [`Shiver_T.md`](FX3_MOD/Shiver_T.md) | [`Shiver_T.c`](../../Components/Effects/Decompiled/FX3_MOD/Shiver_T.c) |
| **90 Phaser** (`Phaser90`) | `FX3_MOD[12], FX1[46], FX2_DRV[46]` | 3,704 | Rate, Sync | [`90_Phaser.md`](FX3_MOD/90_Phaser.md) | [`90_Phaser.c`](../../Components/Effects/Decompiled/FX3_MOD/90_Phaser.c) |
| **Clean Octa** (`CleanOcta`) | `FX3_MOD[21], FX1[13], FX2_DRV[29]` | 3,768 | Low Oct, High Oct, Dry | [`Clean_Octa.md`](FX3_MOD/Clean_Octa.md) | [`Clean_Octa.c`](../../Components/Effects/Decompiled/FX3_MOD/Clean_Octa.c) |
| **Green Phaser** (`GreenPhaser`) | `FX3_MOD[13], FX1[47], FX2_DRV[47]` | 4,220 | Depth, Rate, Sync | [`Green_Phaser.md`](FX3_MOD/Green_Phaser.md) | [`Green_Phaser.c`](../../Components/Effects/Decompiled/FX3_MOD/Green_Phaser.c) |
| **Harmony** (`Harmony`) | `FX3_MOD[22], FX1[14], FX2_DRV[30]` | 2,776 | Hi Pitch, Low Pitch, Dry, Hi Volume, Low Volume | [`Harmony.md`](FX3_MOD/Harmony.md) | [`Harmony.c`](../../Components/Effects/Decompiled/FX3_MOD/Harmony.c) |
| **Revolver** (`Revolver`) | `FX3_MOD[14], FX1[48], FX2_DRV[48]` | 4,448 | Depth, Rate, Volume, Mode, Sync | [`Revolver.md`](FX3_MOD/Revolver.md) | [`Revolver.c`](../../Components/Effects/Decompiled/FX3_MOD/Revolver.c) |
| **Helicopter** (`Helicopter`) | `FX3_MOD[15], FX1[49], FX2_DRV[49]` | 3,472 | Depth, Rate, Sync | [`Helicopter.md`](FX3_MOD/Helicopter.md) | [`Helicopter.c`](../../Components/Effects/Decompiled/FX3_MOD/Helicopter.c) |
| **Telephone Line** (`TeleLine`) | `FX3_MOD[23], FX1[15], FX2_DRV[31]` | 4,852 | Noise, Shake | [`Telephone_Line.md`](FX3_MOD/Telephone_Line.md) | [`Telephone_Line.c`](../../Components/Effects/Decompiled/FX3_MOD/Telephone_Line.c) |
| **Custom Trem** (`CustomTrem`) | `FX3_MOD[16], FX1[50], FX2_DRV[50]` | 5,344 | Depth, Rate, Volume, Color, Shape, Bias, Sync | [`Custom_Trem.md`](FX3_MOD/Custom_Trem.md) | [`Custom_Trem.c`](../../Components/Effects/Decompiled/FX3_MOD/Custom_Trem.c) |
| **Satisfaction** (`Satisfaction`) | `FX3_MOD[24], FX1[16], FX2_DRV[32]` | 5,744 | Saturation, Mix, Output, High Cut | [`Satisfaction.md`](FX3_MOD/Satisfaction.md) | [`Satisfaction.c`](../../Components/Effects/Decompiled/FX3_MOD/Satisfaction.c) |
| **Acoustic Refiner** (`AcousticRefiner`) | `FX3_MOD[17]` | 10,648 | Shape | [`Acoustic_Refiner.md`](FX3_MOD/Acoustic_Refiner.md) | [`Acoustic_Refiner.c`](../../Components/Effects/Decompiled/FX3_MOD/Acoustic_Refiner.c) |
| **Path Filter** (`PathFilter`) | `FX3_MOD[25], FX1[17], FX2_DRV[33]` | 4,056 | Step 1, Step 2, Step 3, Step 4, Rate, Sync | [`Path_Filter.md`](FX3_MOD/Path_Filter.md) | [`Path_Filter.c`](../../Components/Effects/Decompiled/FX3_MOD/Path_Filter.c) |
| **Bit Krusher** (`BitKrusher`) | `FX3_MOD[26], FX1[18], FX2_DRV[34]` | 7,740 | Mix, Krush, Bit, Hi Cut, Lo Cut | [`Bit_Krusher.md`](FX3_MOD/Bit_Krusher.md) | [`Bit_Krusher.c`](../../Components/Effects/Decompiled/FX3_MOD/Bit_Krusher.c) |
| **Ring Mod** (`RingMod`) | `FX3_MOD[27], FX1[19], FX2_DRV[35]` | 4,084 | Mix, Freq, Fine, Tone | [`Ring_Mod.md`](FX3_MOD/Ring_Mod.md) | [`Ring_Mod.c`](../../Components/Effects/Decompiled/FX3_MOD/Ring_Mod.c) |
| **Classic PS** (`ClassicPS`) | `FX3_MOD[29], FX1[20], FX2_DRV[36]` | 10,432 | Range, Position, Mix, Level | [`Classic_PS.md`](FX3_MOD/Classic_PS.md) | [`Classic_PS.c`](../../Components/Effects/Decompiled/FX3_MOD/Classic_PS.c) |
| **Sweller** (`Sweller`) | `FX3_MOD[28], FX1[51], FX2_DRV[51]` | 1,484 | Attack, Curve | [`Sweller.md`](FX3_MOD/Sweller.md) | [`Sweller.c`](../../Components/Effects/Decompiled/FX3_MOD/Sweller.c) |

## Amplifiers & Preamps (`AMP`)

| Effect | Slots | Size (B) | Parameters | Doc | Decompiled C |
| --- | --- | ---: | --- | --- | --- |
| **Tweed Lux** (`TweedLux`) | `AMP[0]` | 13,408 | Volume, Tone, Output | [`Tweed_Lux.md`](AMP/Tweed_Lux.md) | [`Tweed_Lux.c`](../../Components/Effects/Decompiled/AMP/Tweed_Lux.c) |
| **Baseman Norm** (`BasemanNorm`) | `AMP[1]` | 16,620 | Volume, Presence, Output, Bass, Middle, Treble | [`Baseman_Norm.md`](AMP/Baseman_Norm.md) | [`Baseman_Norm.c`](../../Components/Effects/Decompiled/AMP/Baseman_Norm.c) |
| **Black Twin** (`BlackTwin`) | `AMP[2]` | 12,096 | Gain, Master, Bass, Middle, Treble, Bright | [`Black_Twin.md`](AMP/Black_Twin.md) | [`Black_Twin.c`](../../Components/Effects/Decompiled/AMP/Black_Twin.c) |
| **Voxy 30HW Norm** (`Voxy30HWNorm`) | `AMP[3]` | 16,016 | Volume, Tone Cut, Master, Bright | [`Voxy_30HW_Norm.md`](AMP/Voxy_30HW_Norm.md) | [`Voxy_30HW_Norm.c`](../../Components/Effects/Decompiled/AMP/Voxy_30HW_Norm.c) |
| **Jazz Clean** (`JazzClean`) | `AMP[4]` | 7,496 | Volume, Bright, Bass, Middle, Treble | [`Jazz_Clean.md`](AMP/Jazz_Clean.md) | [`Jazz_Clean.c`](../../Components/Effects/Decompiled/AMP/Jazz_Clean.c) |
| **Emperor Clean** (`EmperorClean`) | `AMP[5]` | 9,612 | Gain, Presence, Master, Bass, Middle, Treble | [`Emperor_Clean.md`](AMP/Emperor_Clean.md) | [`Emperor_Clean.c`](../../Components/Effects/Decompiled/AMP/Emperor_Clean.c) |
| **Superstar Clean** (`SuperStarClean`) | `AMP[6]` | 13,504 | Gain, Presence, Master, Bass, Middle, Treble | [`Superstar_Clean.md`](AMP/Superstar_Clean.md) | [`Superstar_Clean.c`](../../Components/Effects/Decompiled/AMP/Superstar_Clean.c) |
| **Glacian Clean** (`GlacianClean`) | `AMP[7]` | 16,344 | Gain, Presence, Master, Bass, Treble, Bright | [`Glacian_Clean.md`](AMP/Glacian_Clean.md) | [`Glacian_Clean.c`](../../Components/Effects/Decompiled/AMP/Glacian_Clean.c) |
| **Tweed Prince** (`TweedPrince`) | `AMP[8]` | 4,688 | Volume, Tone, Output | [`Tweed_Prince.md`](AMP/Tweed_Prince.md) | [`Tweed_Prince.c`](../../Components/Effects/Decompiled/AMP/Tweed_Prince.c) |
| **Black Prince** (`BlackPrince`) | `AMP[9]` | 8,424 | Volume, Output, Bass, Treble | [`Black_Prince.md`](AMP/Black_Prince.md) | [`Black_Prince.c`](../../Components/Effects/Decompiled/AMP/Black_Prince.c) |
| **Baseman Bright** (`BasemanBright`) | `AMP[10]` | 16,612 | Volume, Presence, Output, Bass, Middle, Treble | [`Baseman_Bright.md`](AMP/Baseman_Bright.md) | [`Baseman_Bright.c`](../../Components/Effects/Decompiled/AMP/Baseman_Bright.c) |
| **Voxy 30HW TB** (`Voxy30HWTB`) | `AMP[11]` | 17,520 | Volume, Tone Cut, Master, Bass, Treble, Char | [`Voxy_30HW_TB.md`](AMP/Voxy_30HW_TB.md) | [`Voxy_30HW_TB.c`](../../Components/Effects/Decompiled/AMP/Voxy_30HW_TB.c) |
| **Emperor Drive** (`EmperorDrive`) | `AMP[12]` | 9,652 | Gain, Presence, Master, Bass, Middle, Treble | [`Emperor_Drive.md`](AMP/Emperor_Drive.md) | [`Emperor_Drive.c`](../../Components/Effects/Decompiled/AMP/Emperor_Drive.c) |
| **Superstar Drive** (`SuperStarDrive`) | `AMP[13]` | 15,264 | Gain, Drive, Master, Bass, Middle, Treble | [`Superstar_Drive.md`](AMP/Superstar_Drive.md) | [`Superstar_Drive.c`](../../Components/Effects/Decompiled/AMP/Superstar_Drive.c) |
| **Marshell 45** (`Marshell45`) | `AMP[14]` | 11,300 | Volume, Presence, Output, Bass, Middle, Treble | [`Marshell_45.md`](AMP/Marshell_45.md) | [`Marshell_45.c`](../../Components/Effects/Decompiled/AMP/Marshell_45.c) |
| **Marshell 45+** (`Marshell45Plus`) | `AMP[15]` | 11,856 | Volume, Presence, Output, Bass, Middle, Treble | [`Marshell_45_Plus.md`](AMP/Marshell_45_Plus.md) | [`Marshell_45_Plus.c`](../../Components/Effects/Decompiled/AMP/Marshell_45_Plus.c) |
| **Marshell 45 Jump** (`Marshell45Jump`) | `AMP[16]` | 12,396 | Gain, Presence, Output, Bass, Middle, Treble | [`Marshell_45_Jump.md`](AMP/Marshell_45_Jump.md) | [`Marshell_45_Jump.c`](../../Components/Effects/Decompiled/AMP/Marshell_45_Jump.c) |
| **Marshell 50** (`Marshell50`) | `AMP[17]` | 11,560 | Volume, Presence, Output, Bass, Middle, Treble | [`Marshell_50.md`](AMP/Marshell_50.md) | [`Marshell_50.c`](../../Components/Effects/Decompiled/AMP/Marshell_50.c) |
| **Marshell 50+** (`Marshell50Plus`) | `AMP[18]` | 11,776 | Volume, Presence, Output, Bass, Middle, Treble | [`Marshell_50_Plus.md`](AMP/Marshell_50_Plus.md) | [`Marshell_50_Plus.c`](../../Components/Effects/Decompiled/AMP/Marshell_50_Plus.c) |
| **Marshell 50 Jump** (`Marshell50Jump`) | `AMP[19]` | 12,860 | Gain, Presence, Output, Bass, Middle, Treble | [`Marshell_50_Jump.md`](AMP/Marshell_50_Jump.md) | [`Marshell_50_Jump.c`](../../Components/Effects/Decompiled/AMP/Marshell_50_Jump.c) |
| **Hot Kitty Drive** (`HotKittyDrive`) | `AMP[20]` | 10,988 | Gain, Presence, Master, Bass, Edge, Treble | [`Hot_Kitty_Drive.md`](AMP/Hot_Kitty_Drive.md) | [`Hot_Kitty_Drive.c`](../../Components/Effects/Decompiled/AMP/Hot_Kitty_Drive.c) |
| **Messe IIC+ 1** (`MesseIICPlus1`) | `AMP[21]` | 12,436 | Gain, Presence, Master, Bass, Middle, Treble | [`Messe_IIC_Plus_1.md`](AMP/Messe_IIC_Plus_1.md) | [`Messe_IIC_Plus_1.c`](../../Components/Effects/Decompiled/AMP/Messe_IIC_Plus_1.c) |
| **Messe IIC+ 2** (`MesseIICPlus2`) | `AMP[22]` | 12,472 | Gain, Presence, Master, Bass, Middle, Treble | [`Messe_IIC_Plus_2.md`](AMP/Messe_IIC_Plus_2.md) | [`Messe_IIC_Plus_2.c`](../../Components/Effects/Decompiled/AMP/Messe_IIC_Plus_2.c) |
| **Messe IIC+ 3** (`MesseIICPlus3`) | `AMP[23]` | 12,508 | Gain, Presence, Master, Bass, Middle, Treble | [`Messe_IIC_Plus_3.md`](AMP/Messe_IIC_Plus_3.md) | [`Messe_IIC_Plus_3.c`](../../Components/Effects/Decompiled/AMP/Messe_IIC_Plus_3.c) |
| **Soloist 100 Crunch** (`Soloist100Crunch`) | `AMP[24]` | 11,580 | Gain, Presence, Master, Bass, Middle, Treble | [`Soloist_100_Crunch.md`](AMP/Soloist_100_Crunch.md) | [`Soloist_100_Crunch.c`](../../Components/Effects/Decompiled/AMP/Soloist_100_Crunch.c) |
| **Marshell 800** (`Marshell800`) | `AMP[25]` | 9,584 | Gain, Presence, Master, Bass, Middle, Treble | [`Marshell_800.md`](AMP/Marshell_800.md) | [`Marshell_800.c`](../../Components/Effects/Decompiled/AMP/Marshell_800.c) |
| **Fryman B1** (`FrymanB1`) | `AMP[26]` | 12,908 | Gain, Presence, Master, Bass, Middle, Treble | [`Fryman_B1.md`](AMP/Fryman_B1.md) | [`Fryman_B1.c`](../../Components/Effects/Decompiled/AMP/Fryman_B1.c) |
| **Fryman B2** (`FrymanB2`) | `AMP[27]` | 12,896 | Gain, Presence, Master, Bass, Middle, Treble | [`Fryman_B2.md`](AMP/Fryman_B2.md) | [`Fryman_B2.c`](../../Components/Effects/Decompiled/AMP/Fryman_B2.c) |
| **Glacian Drive** (`GlacianDrive`) | `AMP[28]` | 18,060 | Gain, Presence, Master, Bass, Middle, Treble | [`Glacian_Drive.md`](AMP/Glacian_Drive.md) | [`Glacian_Drive.c`](../../Components/Effects/Decompiled/AMP/Glacian_Drive.c) |
| **Marshell 900** (`Marshell900`) | `AMP[29]` | 7,808 | Gain, Presence, Master, Bass, Middle, Treble | [`Marshell_900.md`](AMP/Marshell_900.md) | [`Marshell_900.c`](../../Components/Effects/Decompiled/AMP/Marshell_900.c) |
| **Dizzle VH B** (`DizzleVHB`) | `AMP[30]` | 11,984 | Gain, Presence, Master, Bass, Middle, Treble | [`Dizzle_VH_B.md`](AMP/Dizzle_VH_B.md) | [`Dizzle_VH_B.c`](../../Components/Effects/Decompiled/AMP/Dizzle_VH_B.c) |
| **Dizzle VH S** (`DizzleVHS`) | `AMP[31]` | 11,760 | Gain, Presence, Master, Bass, Middle, Treble | [`Dizzle_VH_S.md`](AMP/Dizzle_VH_S.md) | [`Dizzle_VH_S.c`](../../Components/Effects/Decompiled/AMP/Dizzle_VH_S.c) |
| **Engle Saga 1** (`EngleSaga1`) | `AMP[32]` | 10,692 | Gain, Presence, Master, Bass, Middle, Treble | [`Engle_Saga_1.md`](AMP/Engle_Saga_1.md) | [`Engle_Saga_1.c`](../../Components/Effects/Decompiled/AMP/Engle_Saga_1.c) |
| **Engle Saga 2** (`EngleSaga2`) | `AMP[33]` | 10,724 | Gain, Presence, Master, Bass, Middle, Treble | [`Engle_Saga_2.md`](AMP/Engle_Saga_2.md) | [`Engle_Saga_2.c`](../../Components/Effects/Decompiled/AMP/Engle_Saga_2.c) |
| **Fryman HB** (`FrymanHB`) | `AMP[34]` | 12,916 | Gain, Presence, Master, Bass, Middle, Treble | [`Fryman_HB.md`](AMP/Fryman_HB.md) | [`Fryman_HB.c`](../../Components/Effects/Decompiled/AMP/Fryman_HB.c) |
| **Fryman HB+** (`FrymanHBPlus`) | `AMP[35]` | 12,908 | Gain, Presence, Master, Bass, Middle, Treble | [`Fryman_HB_Plus.md`](AMP/Fryman_HB_Plus.md) | [`Fryman_HB_Plus.c`](../../Components/Effects/Decompiled/AMP/Fryman_HB_Plus.c) |
| **Eddie 51** (`Eddie51`) | `AMP[36]` | 12,056 | Gain, Presence, Master, Bass, Middle, Treble | [`Eddie_51.md`](AMP/Eddie_51.md) | [`Eddie_51.c`](../../Components/Effects/Decompiled/AMP/Eddie_51.c) |
| **Soloist 100 Lead** (`Soloist100Lead`) | `AMP[37]` | 12,388 | Gain, Presence, Master, Bass, Middle, Treble | [`Soloist_100_Lead.md`](AMP/Soloist_100_Lead.md) | [`Soloist_100_Lead.c`](../../Components/Effects/Decompiled/AMP/Soloist_100_Lead.c) |
| **Messe IV Lead 1** (`MesseIVLead1`) | `AMP[38]` | 11,640 | Gain, Presence, Master, Bass, Middle, Treble | [`Messe_IV_Lead_1.md`](AMP/Messe_IV_Lead_1.md) | [`Messe_IV_Lead_1.c`](../../Components/Effects/Decompiled/AMP/Messe_IV_Lead_1.c) |
| **Messe IV Lead 2** (`MesseIVLead2`) | `AMP[39]` | 11,592 | Gain, Presence, Master, Bass, Middle, Treble | [`Messe_IV_Lead_2.md`](AMP/Messe_IV_Lead_2.md) | [`Messe_IV_Lead_2.c`](../../Components/Effects/Decompiled/AMP/Messe_IV_Lead_2.c) |
| **Messe IV Lead 3** (`MesseIVLead3`) | `AMP[40]` | 11,632 | Gain, Presence, Master, Bass, Middle, Treble | [`Messe_IV_Lead_3.md`](AMP/Messe_IV_Lead_3.md) | [`Messe_IV_Lead_3.c`](../../Components/Effects/Decompiled/AMP/Messe_IV_Lead_3.c) |
| **Tangerine R100** (`TangerineR100`) | `AMP[41]` | 6,072 | Gain, Master, Bass, Middle, Treble | [`Tangerine_R100.md`](AMP/Tangerine_R100.md) | [`Tangerine_R100.c`](../../Components/Effects/Decompiled/AMP/Tangerine_R100.c) |
| **Rector Dual V** (`RectorDualV`) | `AMP[42]` | 11,708 | Gain, Presence, Master, Bass, Middle, Treble | [`Rector_Dual_V.md`](AMP/Rector_Dual_V.md) | [`Rector_Dual_V.c`](../../Components/Effects/Decompiled/AMP/Rector_Dual_V.c) |
| **Rector Dual M** (`RectorDualM`) | `AMP[43]` | 11,624 | Gain, Presence, Master, Bass, Middle, Treble | [`Rector_Dual_M.md`](AMP/Rector_Dual_M.md) | [`Rector_Dual_M.c`](../../Components/Effects/Decompiled/AMP/Rector_Dual_M.c) |
| **Dizzle VH+ B** (`DizzleVHBPlus`) | `AMP[44]` | 11,980 | Gain, Presence, Master, Bass, Middle, Treble | [`Dizzle_VH_Plus_B.md`](AMP/Dizzle_VH_Plus_B.md) | [`Dizzle_VH_Plus_B.c`](../../Components/Effects/Decompiled/AMP/Dizzle_VH_Plus_B.c) |
| **Dizzle VH+ S** (`DizzleVHSPlus`) | `AMP[45]` | 11,788 | Gain, Presence, Master, Bass, Middle, Treble | [`Dizzle_VH_Plus_S.md`](AMP/Dizzle_VH_Plus_S.md) | [`Dizzle_VH_Plus_S.c`](../../Components/Effects/Decompiled/AMP/Dizzle_VH_Plus_S.c) |
| **Boger XT Red M** (`BogerXTRedM`) | `AMP[46]` | 12,272 | Gain, Presence, Master, Bass, Middle, Treble | [`Boger_XT_Red_M.md`](AMP/Boger_XT_Red_M.md) | [`Boger_XT_Red_M.c`](../../Components/Effects/Decompiled/AMP/Boger_XT_Red_M.c) |
| **Alchemy Pre** (`AlchemyPre`) | `AMP[47]` | 4,848 | Volume, Bright, Bass, Middle, Treble | [`Alchemy_Pre.md`](AMP/Alchemy_Pre.md) | [`Alchemy_Pre.c`](../../Components/Effects/Decompiled/AMP/Alchemy_Pre.c) |
| **Ampage Classic** (`AmpageClassic`) | `AMP[48]` | 14,084 | Gain, Bass, Middle, Midrange, Treble, Master | [`Ampage_Classic.md`](AMP/Ampage_Classic.md) | [`Ampage_Classic.c`](../../Components/Effects/Decompiled/AMP/Ampage_Classic.c) |
| **Ampage Flip** (`AmpageFilp`) | `AMP[49]` | 4,652 | Volume, Bass, Treble | [`Ampage_Flip.md`](AMP/Ampage_Flip.md) | [`Ampage_Flip.c`](../../Components/Effects/Decompiled/AMP/Ampage_Flip.c) |
| **Voxy Bass** (`VoxyBass`) | `AMP[50]` | 4,512 | Volume, Bass, Treble | [`Voxy_Bass.md`](AMP/Voxy_Bass.md) | [`Voxy_Bass.c`](../../Components/Effects/Decompiled/AMP/Voxy_Bass.c) |
| **Messe Bass 400** (`MesseBass400`) | `AMP[51]` | 7,216 | Volume, Master, Bass, Middle, Treble | [`Messe_Bass_400.md`](AMP/Messe_Bass_400.md) | [`Messe_Bass_400.c`](../../Components/Effects/Decompiled/AMP/Messe_Bass_400.c) |
| **Acoustic Preamp 1** (`AcousticPreamp1`) | `AMP[52]` | 15,028 | Volume, Tone, Balance, EQ Freq, EQ Q, EQ Gain | [`Acoustic_Preamp_1.md`](AMP/Acoustic_Preamp_1.md) | [`Acoustic_Preamp_1.c`](../../Components/Effects/Decompiled/AMP/Acoustic_Preamp_1.c) |
| **Acoustic Preamp 2** (`AcousticPreamp2`) | `AMP[53]` | 15,012 | Volume, Tone, Balance, EQ Freq, EQ Q, EQ Gain | [`Acoustic_Preamp_2.md`](AMP/Acoustic_Preamp_2.md) | [`Acoustic_Preamp_2.c`](../../Components/Effects/Decompiled/AMP/Acoustic_Preamp_2.c) |
| **Match 30 Clean** (`Match30Clean`) | `AMP[54]` | 10,292 | Volume, Tone Cut, Master, Bass, Treble | [`Match_30_Clean.md`](AMP/Match_30_Clean.md) | [`Match_30_Clean.c`](../../Components/Effects/Decompiled/AMP/Match_30_Clean.c) |
| **SoundClone_AMP** (`SoundClone_AMP`) | `AMP[55], AMP[56], AMP[57], AMP[58], AMP[59], FX1[55], FX1[56], FX1[57], FX1[58], FX1[59], FX2_DRV[55], FX2_DRV[56], FX2_DRV[57], FX2_DRV[58], FX2_DRV[59]` | 15,960 | Gain, VOL, Bass, Middle, Treble | [`SoundClone.md`](AMP/SoundClone.md) | [`SoundClone.c`](../../Components/Effects/Decompiled/AMP/SoundClone.c) |
