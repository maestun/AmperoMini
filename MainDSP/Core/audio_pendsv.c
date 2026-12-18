/*
 * 配置并触发 PendSV 中断，在其中执行 DSP 音频处理。
 * Configures and triggers the PendSV interrupt that runs DSP audio processing.
 */

#include "app.h"
#include "audio_pendsv.h"

#define  NVIC_INT_CTRL      0xE000ED04
#define  NVIC_PENDSV_SET    0x10000000
#define  NVIC_SYSPRI2       0xE000ED20
#define  NVIC_PENDSV_PRI    0x000000FF
#define  MEM32(addr)        *(volatile unsigned long *)(addr)
#define  MEM8(addr)         *(volatile unsigned char *)(addr)

void Init_PendSV(void)
{
	NVIC_SetPriority(PendSV_IRQn, 5);
}

void trigger_PendSV(void)
{
    SCB->ICSR = SCB_ICSR_PENDSVSET_Msk;
}

uint64_t audioProcessTime = 0;

static volatile uint32_t dsp_window_peak_us = 0;
static uint32_t dsp_smoothed_us = 0;
static volatile uint8_t  dsp_window_valid = 0;

void DspLoadReset(void)
{
	dsp_window_peak_us = 0;
	dsp_smoothed_us = 0;
	dsp_window_valid = 0;
}

uint32_t DspLoadConsumeReportUs(void)
{
	if ((_param.audio_process_time == DSP_LOAD_OVERLOAD_US) || (overload_cnt >= DSP_MISS_LIMIT))
	{
		return DSP_LOAD_OVERLOAD_US;
	}

	if (dsp_window_valid)
	{
		uint32_t peak = dsp_window_peak_us;
		if (dsp_smoothed_us == 0)
		{
			dsp_smoothed_us = peak;
		}
		else
		{
			dsp_smoothed_us = (dsp_smoothed_us + (peak * 3U) + 2U) >> 2;
		}
		if (dsp_smoothed_us > DSP_LOAD_NORMAL_MAX_US)
		{
			dsp_smoothed_us = DSP_LOAD_NORMAL_MAX_US;
		}
		dsp_window_peak_us = 0;
		dsp_window_valid = 0;
		if (overload_cnt < DSP_MISS_LIMIT)
		{
			_param.audio_process_time = dsp_smoothed_us;
		}
	}

	return _param.audio_process_time;
}

void PendSV_Handler(void)
{
	uint64_t process_start_us = GetTimeCun_u64();
	Processmain();
	uint64_t process_end_us = GetTimeCun_u64();

	if (process_end_us >= process_start_us)
	{
		audioProcessTime = process_end_us - process_start_us;
	}
	else
	{
		audioProcessTime = 0;
	}

	if (!_param.input_gradual_step && !_param.output_gradual_step &&
	    (_param.audio_process_time != DSP_LOAD_OVERLOAD_US) &&
	    (overload_cnt < DSP_MISS_LIMIT) &&
	    (audioProcessTime < 10000ULL))
	{
		uint32_t frame_us = (uint32_t)audioProcessTime;
		if (frame_us > DSP_LOAD_NORMAL_MAX_US)
		{
			frame_us = DSP_LOAD_NORMAL_MAX_US;
		}
		if (frame_us > dsp_window_peak_us)
		{
			dsp_window_peak_us = frame_us;
		}
		dsp_window_valid = 1;
	}
}
