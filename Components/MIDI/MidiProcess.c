/*
 * 分派 USB 和串口 MIDI 命令，处理预设切换、控制变更、MIDI 时钟同步和 SysEx 消息。
 * Dispatches USB and serial MIDI commands for preset selection, CCs, MIDI Clock sync, and SysEx messages.
 */

#include "MidiProcess.h"
#include "MidiMapping.h"
#include "audio.h"
#include "UsartMidi.h"

PresetPara_t *PresetPara;
uint8_t FactoryState = 0;

void CC_Control_Change(uint8_t * Message);
uint8_t CC0command = 0;

static MidiClockTracker_t s_midi_clock;

uint8_t MidiProcessInit(void)
{
	MidiClockInit(&s_midi_clock);
	return 0;
}

uint8_t MidiProcess1ms(void)
{
	return 0;
}

static void MidiHandleRealtime(uint8_t rt_byte)
{
	uint16_t clk_sync = 1U;
	GetMidiClockSync(&clk_sync);
	if (!clk_sync)
	{
		return;
	}

	switch (rt_byte)
	{
	case MIDI_RT_CLOCK:
		{
			uint8_t bpm = 0U;
			if (MidiClockOnTick(&s_midi_clock, GetSysTime(), &bpm))
			{
				MidiSetTempo(bpm);
			}
		}
		break;

	case MIDI_RT_START:
	case MIDI_RT_CONTINUE:
		MidiClockResetPhase(&s_midi_clock);
		DrumONOFF(1U);
		break;

	case MIDI_RT_STOP:
		MidiClockResetPhase(&s_midi_clock);
		DrumONOFF(0U);
		break;

	default:
		break;
	}
}

static void MidiDispatchChannelMsg(MidiCmd_t *midiCmd)
{
	uint8_t dataType = midiCmd->MidiCmdData_p[0];
	uint8_t temp;
	uint16_t CH[1];

	if (dataType >= 0xF8U)
	{
		MidiHandleRealtime(dataType);
		return;
	}

	switch (dataType & 0xF0U)
	{
	case PC_DATA:
		GetUSBMIDI_CH(CH);
		if (MidiChannelMatches(CH[0], dataType))
		{
			temp = MidiCalcPatchIndex(CC0command, midiCmd->MidiCmdData_p[1]);
			ReadParaSet(temp, 1, (PresetPara_t *)&HardwareParamter.PresetPara);
		}
		break;

	case CC_DATA:
		GetUSBMIDI_CH(CH);
		if (MidiChannelMatches(CH[0], dataType))
		{
			if ((midiCmd->MidiCmdData_p[1] == MIDI_CC_BANK_SELECT_MSB) ||
			    (midiCmd->MidiCmdData_p[1] == MIDI_CC_BANK_SELECT_LSB))
			{
				CC0command = (midiCmd->MidiCmdData_p[2] != 0U) ? 1U : 0U;
			}
			else
			{
				CCControlDeal(midiCmd);
				CTRL_CCControlDeal(midiCmd);
			}
		}
		break;

	case PB_DATA:
		GetUSBMIDI_CH(CH);
		if (MidiChannelMatches(CH[0], dataType))
		{
			uint16_t pos = MidiScalePitchBend14ToParam(
				midiCmd->MidiCmdData_p[1], midiCmd->MidiCmdData_p[2], 0U, 100U);
			MidiSetPolyWhammyPosition(pos);
		}
		break;

	default:
		break;
	}
}

void MidiDispatchRaw(const uint8_t *msg, uint8_t len)
{
	uint8_t buf[3] = {0U, 0U, 0U};
	MidiCmd_t cmd;

	if (FactoryState || !msg || (len == 0U))
	{
		return;
	}

	if (msg[0] >= 0xF8U)
	{
		MidiHandleRealtime(msg[0]);
		return;
	}

	buf[0] = msg[0];
	if (len >= 2U) buf[1] = msg[1];
	if (len >= 3U) buf[2] = msg[2];

	cmd.MidiCmdLen = len;
	cmd.MidiCmdData_p = buf;
	MidiDispatchChannelMsg(&cmd);
}

uint8_t MidiCmdOUTProcess(uint8_t * Message)
{
	MidiCmd_t *midiCmd = (MidiCmd_t *)(Message);
	uint8_t dataType = midiCmd->MidiCmdData_p[0];

	SetSendToPC();
	if (!FactoryState)
	{
		if (dataType == SYSEX_DATA)
		{
			if (midiCmd->MidiCmdData_p[1] == 0x21 && midiCmd->MidiCmdData_p[2] == 0x25)
			{
				if (midiCmd->MidiCmdData_p[COMMAND_ID] == DATA_REQUEST)
				{
					SysExRequestDeal(midiCmd);
				}
				else
				{
					SysExSendDeal(midiCmd);
				}
			}
		}
		else
		{
			MidiDispatchChannelMsg(midiCmd);
		}
	}
	ClearSendToPC();
	return 0;
}

uint8_t UART_MidiCmdOUTProcess(uint8_t * Message)
{
	MidiCmd_t *midiCmd = (MidiCmd_t *)(Message);

	if (!FactoryState)
	{
		MidiDispatchChannelMsg(midiCmd);
		midiCmd->MidiCmdLen = 0;
		midiCmd->MidiCmdData_p[0] = 0;
		midiCmd->MidiCmdData_p[1] = 0;
		midiCmd->MidiCmdData_p[2] = 0;
	}
	return 0;
}
