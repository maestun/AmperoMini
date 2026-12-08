/*
 * Ampero Mini DSP Effect Plugin (Decompiled): IR_CAB_IR (internal: IR_CAB_IR)
 * Primary slot: IR_CAB[0] (size 52B)
 *   ITCM base: 0x0003B400 | DTCM base: 0x2001D400 (IR_CAB_RAM, unused) | SDRAM: None
 *   init: 0x0003B423 | process: 0x0003B425
 *
 * Note:
 *   In ADSP_Algor.bin, IR_CAB[0] is a 52-byte no-op stub whose init and process
 *   entry points both consist solely of `bx lr`. At runtime, MainDSP overrides
 *   ALG_CAB in `MainDSP/Audio/app_algorithm.c` to call the native firmware IR
 *   convolution engine (`cabinet_ir.h`: IR_CAB_IR_init / IR_CAB_IR_process)
 *   directly rather than executing this binary plugin.
 */

#include "../decompiled_effect_common.h"

void IR_CAB_IR_init(uint16_t *knob, uint16_t *tapTempo)
{
    (void)knob;
    (void)tapTempo;
}

void IR_CAB_IR_process(float *data,
                       uint16_t frameSize,
                       uint16_t *knob,
                       uchar *bypassType,
                       uchar *moduleSwitch,
                       uint16_t *tapTempo,
                       uint16_t *extParam)
{
    (void)data;
    (void)frameSize;
    (void)knob;
    (void)bypassType;
    (void)moduleSwitch;
    (void)tapTempo;
    (void)extParam;
}
