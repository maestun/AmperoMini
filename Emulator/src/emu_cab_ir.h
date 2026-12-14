/* Bounds-safe host Ampero Mini Cabinet IR convolution & microphone modeler.
 * Loads all 60 factory IRs from Tools/Bin/SysWavIR.bin plus up to 10 user WAV IRs. */
#ifndef EMU_CAB_IR_H_
#define EMU_CAB_IR_H_

#include <stdint.h>

#define EMU_CAB_FACTORY_COUNT 60
#define EMU_CAB_USER_COUNT    10
#define EMU_CAB_TOTAL_COUNT   (EMU_CAB_FACTORY_COUNT + EMU_CAB_USER_COUNT)
#define EMU_CAB_IR_SAMPLES    1024

/* Load 60 factory IRs from SysWavIR.bin (returns number loaded, or 0 on fallback synthetic IRs) */
int emu_cab_load_factory_bank(const char *sys_wav_ir_path);

/* Load a mono/stereo PCM or float WAV file into User IR slot (user_slot 0..9 -> cab 60..69) */
int emu_cab_load_user_wav(int user_slot, const char *wav_path);

/* Select active cabinet slot (0..69) and rebuild IR impulse buffer */
void emu_cab_select_slot(int slot_idx);
int  emu_cab_get_slot(void);
const char *emu_cab_get_slot_name(int slot_idx);

/* Standard Ampero Mini DSP plugin interface */
void emu_cab_ir_init(uint16_t *knob, uint16_t *tapTempo);
void emu_cab_ir_process(float *data, uint16_t frameSize, uint16_t *knob,
                        uint8_t *bypassType, uint8_t *moduleSwitch,
                        uint16_t *tapTempo, uint16_t *extParam);

#endif /* EMU_CAB_IR_H_ */
