/*
 * 可选硬件串口 MIDI IN 驱动（默认禁用，通过 MIDI_IN_HW_ENABLED=1 启用）。
 * Optional hardware UART MIDI IN driver (disabled by default; enable with -DMIDI_IN_HW_ENABLED=1).
 *
 * Supported free MIMXRT1052DVL6A MainMCU LPUART RX pins (not used by stock peripherals, SWD, or boot straps):
 *   - MIDI_IN_HW_PORT = 8 (default): LPUART8_RX on GPIO_SD_B0_05 (MAPBGA-196 ball J2)
 *   - MIDI_IN_HW_PORT = 4          : LPUART4_RX on GPIO_SD_B1_01 (MAPBGA-196 ball M5)
 */

#ifndef __MIDI_HW_IN_H
#define __MIDI_HW_IN_H

#include <stdint.h>

#ifndef MIDI_IN_HW_ENABLED
#define MIDI_IN_HW_ENABLED 0
#endif

#ifndef MIDI_IN_HW_PORT
#define MIDI_IN_HW_PORT 8
#endif

void MidiHwIn_Init(void);
void MidiHwIn_Poll(void);

#endif
