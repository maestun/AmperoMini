/*
 * 声明用于延后执行 DSP 音频处理的 PendSV 初始化与触发接口。
 * Declares the PendSV setup and trigger functions for deferred DSP audio processing.
 */

#ifndef __PENDSV_H
#define __PENDSV_H

#include <stdint.h>

#define DSP_LOAD_FRAME_BUDGET_US  1451U
#define DSP_LOAD_NORMAL_MAX_US    1439U
#define DSP_LOAD_OVERLOAD_US      1500U

void Init_PendSV(void);
void trigger_PendSV(void);

void DspLoadReset(void);
uint32_t DspLoadConsumeReportUs(void);

#endif
