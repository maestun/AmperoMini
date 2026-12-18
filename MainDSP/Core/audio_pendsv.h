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

/* The DMA runs every 64 stereo samples. Retire one isolated deadline miss
 * after 64 healthy callbacks (~93 ms). Five clustered misses still trip
 * the existing latch, which only a patch reload may clear. */
#define DSP_MISS_LIMIT 5U
#define DSP_RECOVERY_BLOCKS 64U
static inline uint8_t DspMissUpdate(uint8_t misses, uint8_t *healthy, int missed)
{
    if (misses >= DSP_MISS_LIMIT) return DSP_MISS_LIMIT;
    if (missed || !misses) {
        *healthy = 0;
        return misses + (missed != 0);
    }
    if (++*healthy >= DSP_RECOVERY_BLOCKS) {
        *healthy = 0;
        return misses - 1U;
    }
    return misses;
}

void Init_PendSV(void);
void trigger_PendSV(void);

void DspLoadReset(void);
uint32_t DspLoadConsumeReportUs(void);

#endif
