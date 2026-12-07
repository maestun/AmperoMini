/*
 * 可选硬件串口 MIDI IN 驱动实现（31,250 bps, 8N1, 中断环形缓冲 + MIDI 1.0 流解析）。
 * Optional hardware UART MIDI IN driver (31,250 bps, 8N1, IRQ ring buffer + MIDI 1.0 stream parser).
 */

#include "MidiHwIn.h"

#if MIDI_IN_HW_ENABLED

#include "fsl_clock.h"
#include "fsl_iomuxc.h"
#include "fsl_lpuart.h"
#include "MidiMapping.h"
#include "MidiProcess.h"

#define MIDI_HW_BAUDRATE     31250U
#define MIDI_HW_RING_SIZE    256U
#define MIDI_HW_RING_MASK    (MIDI_HW_RING_SIZE - 1U)

#if (MIDI_IN_HW_PORT == 8)
#define MIDI_HW_UART_BASE    LPUART8
#define MIDI_HW_UART_IRQn    LPUART8_IRQn
#define MIDI_HW_UART_HANDLER LPUART8_IRQHandler
#define MIDI_HW_RX_PINMUX    IOMUXC_GPIO_SD_B0_05_LPUART8_RX
#elif (MIDI_IN_HW_PORT == 4)
#define MIDI_HW_UART_BASE    LPUART4
#define MIDI_HW_UART_IRQn    LPUART4_IRQn
#define MIDI_HW_UART_HANDLER LPUART4_IRQHandler
#define MIDI_HW_RX_PINMUX    IOMUXC_GPIO_SD_B1_01_LPUART4_RX
#else
#error "MIDI_IN_HW_PORT must be 8 (GPIO_SD_B0_05 / ball J2) or 4 (GPIO_SD_B1_01 / ball M5)"
#endif

static volatile uint8_t s_rx_ring[MIDI_HW_RING_SIZE];
static volatile uint16_t s_rx_wr = 0U;
static volatile uint16_t s_rx_rd = 0U;
static MidiStreamParser_t s_hw_parser;

static uint32_t midi_hw_uart_clk_hz(void)
{
	if (CLOCK_GetMux(kCLOCK_UartMux) == 0U)
	{
		return (CLOCK_GetPllFreq(kCLOCK_PllUsb1) / 6U) / (CLOCK_GetDiv(kCLOCK_UartDiv) + 1U);
	}
	return CLOCK_GetOscFreq() / (CLOCK_GetDiv(kCLOCK_UartDiv) + 1U);
}

void MIDI_HW_UART_HANDLER(void)
{
	uint32_t flags = LPUART_GetStatusFlags(MIDI_HW_UART_BASE);

	if (flags & (kLPUART_RxOverrunFlag | kLPUART_FramingErrorFlag | kLPUART_NoiseErrorFlag))
	{
		LPUART_ClearStatusFlags(MIDI_HW_UART_BASE,
		                        kLPUART_RxOverrunFlag | kLPUART_FramingErrorFlag | kLPUART_NoiseErrorFlag);
	}

	while ((LPUART_GetStatusFlags(MIDI_HW_UART_BASE) & kLPUART_RxDataRegFullFlag) != 0U)
	{
		uint8_t b = LPUART_ReadByte(MIDI_HW_UART_BASE);
		uint16_t next = (uint16_t)((s_rx_wr + 1U) & MIDI_HW_RING_MASK);
		if (next != s_rx_rd)
		{
			s_rx_ring[s_rx_wr] = b;
			s_rx_wr = next;
		}
	}
}

void MidiHwIn_Init(void)
{
	lpuart_config_t cfg;

	s_rx_wr = 0U;
	s_rx_rd = 0U;
	MidiStreamParserInit(&s_hw_parser);

	CLOCK_EnableClock(kCLOCK_Iomuxc);
	/* Mux chosen free pad to LPUART RX with internal 100k pull-up + hysteresis (0x01B0B0u) */
	IOMUXC_SetPinMux(MIDI_HW_RX_PINMUX, 0U);
	IOMUXC_SetPinConfig(MIDI_HW_RX_PINMUX, 0x01B0B0U);

	LPUART_GetDefaultConfig(&cfg);
	cfg.baudRate_Bps = MIDI_HW_BAUDRATE;
	cfg.parityMode = kLPUART_ParityDisabled;
	cfg.dataBitsCount = kLPUART_EightDataBits;
	cfg.stopBitCount = kLPUART_OneStopBit;
	cfg.enableTx = false;
	cfg.enableRx = true;
	cfg.rxFifoWatermark = 0U;

	LPUART_Init(MIDI_HW_UART_BASE, &cfg, midi_hw_uart_clk_hz());
	LPUART_EnableInterrupts(MIDI_HW_UART_BASE,
	                        kLPUART_RxDataRegFullInterruptEnable | kLPUART_RxOverrunInterruptEnable);
	NVIC_SetPriority(MIDI_HW_UART_IRQn, 5U);
	EnableIRQ(MIDI_HW_UART_IRQn);
}

void MidiHwIn_Poll(void)
{
	uint8_t msg[3];
	uint8_t len = 0U;

	while (s_rx_rd != s_rx_wr)
	{
		uint8_t b = s_rx_ring[s_rx_rd];
		s_rx_rd = (uint16_t)((s_rx_rd + 1U) & MIDI_HW_RING_MASK);

		if (MidiStreamParserFeed(&s_hw_parser, b, msg, &len))
		{
			MidiDispatchRaw(msg, len);
		}
	}
}

#else

void MidiHwIn_Init(void)
{
}

void MidiHwIn_Poll(void)
{
}

#endif
