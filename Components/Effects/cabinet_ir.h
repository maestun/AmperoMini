/*
 * 声明箱体脉冲响应效果的初始化与音频帧处理接口（支持多实例原生状态）。
 * Declares multi-instance and legacy initialization and audio processing interfaces
 * for the cabinet impulse response effect.
 */

#ifndef __IR_CAB_IR_H
#define __IR_CAB_IR_H

#include "memory_layout.h"
#include "arm_const_structs.h"
#include "arm_math.h"
#include "config.h"
#include "fsl_device_registers.h"
#include "math.h"
#include "global.h"

#define CABINET_IR_FRAME_SAMPLES      64U
#define CABINET_IR_IMPULSE_SAMPLES    1024U
#define CABINET_IR_FFT_POINTS         (CABINET_IR_FRAME_SAMPLES * 2U)
#define CABINET_IR_PARTITION_COUNT    (CABINET_IR_IMPULSE_SAMPLES / CABINET_IR_FRAME_SAMPLES)
#define CABINET_IR_FFT_BUFFER_FLOATS  (2U * CABINET_IR_FFT_POINTS)
#define CABINET_IR_MIC_FILTER_STAGES  4U

/* Per-instance 32 KB SDRAM partition buffer (allocated from dynamic native SDRAM arena) */
typedef struct
{
	float convolution_add_array[CABINET_IR_PARTITION_COUNT][CABINET_IR_FFT_BUFFER_FLOATS];
	float ir_fft[CABINET_IR_PARTITION_COUNT][CABINET_IR_FFT_BUFFER_FLOATS];
} CabIrSdram_t;

/* Per-instance DTCM filter & overlap state (~640 B, allocated from dynamic native DTCM arena) */
typedef struct
{
	CabIrSdram_t *sdram;
	float ref_old[CABINET_IR_FRAME_SAMPLES];
	float knobGain;
	float knobGainOld;
	float xMicPhone[CABINET_IR_MIC_FILTER_STAGES + 1U][3];
	float yMicPhone[CABINET_IR_MIC_FILTER_STAGES][3];
	float numBass[3], denBass[3], xBass[3], yBass[3];
	float numMiddle[3], denMiddle[3], xMiddle[3], yMiddle[3];
	float numTreble[3], denTreble[3], xTreble[3], yTreble[3];
	float gainBassOld;
	float gainMiddleOld;
	float gainTrebleOld;
	float knobLowCut;
	float knobLowCutOld;
	float knobHiCut;
	float knobHiCutOld;
	float numLP[3], denLP[3], xLP[3], yLP[3];
	float numHP[3], denHP[3], xHP[3], yHP[3];
} CabIrState_t;

/* Multi-instance native VTable API */
void cabinet_ir_native_init(void *state, void *sdram_buf, uint32_t sdram_bytes,
                            volatile uint16_t *knob, uint16_t *tap_tempo);
void cabinet_ir_native_process(void *state, float *data, uint16_t frame_size,
                               volatile uint16_t *knob, uint8_t *bypass_type,
                               uint8_t *module_switch, uint16_t *tap_tempo,
                               uint16_t *ext_param);

/* Backward-compatible single-instance wrappers (delegates to default instance if needed) */
void IR_CAB_IR_process(float *data, uint16_t frameSize, __IO uint16_t *knob,
                       uint8_t *bypassType, uint8_t *moduleSwitch,
                       uint16_t *tapTempo, uint16_t *extParam);
void IR_CAB_IR_init(__IO uint16_t *knob, uint16_t *tapTempo);

#endif
