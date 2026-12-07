/*
 * 分派 USB 和串口 MIDI 命令，处理预设切换、控制变更和 SysEx 消息。
 * Dispatches USB and serial MIDI commands for preset selection, control changes and SysEx messages.
 */

#include "MidiProcess.h"
#include "MidiMapping.h"
#include "audio.h"
#include "UsartMidi.h"

PresetPara_t *PresetPara;
uint8_t FactoryState = 0;

uint8_t MidiProcessInit(void)
{
	return 0;
}

uint8_t MidiProcess1ms(void)
{
	return 0;
}

void CC_Control_Change(uint8_t * Message);
uint8_t CC0command = 0;

uint8_t MidiCmdOUTProcess(uint8_t * Message)
{
	uint8_t dataType,temp;
	uint16_t CH[1];

	MidiCmd_t *midiCmd = (MidiCmd_t *)(Message);

	(void)midiCmd;

	dataType = midiCmd->MidiCmdData_p[0];

	SetSendToPC();
	if(!FactoryState)
	{
		switch(dataType & 0xf0)
		{
			case PC_DATA:
				{
					GetUSBMIDI_CH(CH);

					if(MidiChannelMatches(CH[0], dataType))
					{
						temp = MidiCalcPatchIndex(CC0command, midiCmd->MidiCmdData_p[1]);
						ReadParaSet(temp, 
												1, 
												(PresetPara_t *)&HardwareParamter.PresetPara);
					}
				}
				break;
			case CC_DATA:
				{
					GetUSBMIDI_CH(CH);

					if(MidiChannelMatches(CH[0], dataType))
					{
						if((midiCmd->MidiCmdData_p[1] == MIDI_CC_BANK_SELECT_MSB) ||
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
				}
				break;
			case SYSEX_DATA:
				if(midiCmd->MidiCmdData_p[1] == 0x21 && midiCmd->MidiCmdData_p[2] == 0x25)
				{
					if(midiCmd->MidiCmdData_p[COMMAND_ID] == DATA_REQUEST)
					{
						SysExRequestDeal(midiCmd);
					}
					else
					{
						SysExSendDeal(midiCmd);
					}
				}
				break;
			default :;break;
		}
	}
	ClearSendToPC();
	return 0;
}

uint8_t UART_MidiCmdOUTProcess(uint8_t * Message)
{
  uint8_t dataType,temp;
	uint16_t CH[1];

	MidiCmd_t *midiCmd = (MidiCmd_t *)(Message);

	(void)midiCmd;

	if(!FactoryState)
	{
		dataType = midiCmd->MidiCmdData_p[0];
		GetUSBMIDI_CH(CH);

		if(MidiChannelMatches(CH[0], dataType))
		{
			switch(dataType & 0xf0)
			{
				case PC_DATA:
					{
						temp = MidiCalcPatchIndex(CC0command, midiCmd->MidiCmdData_p[1]);

						ReadParaSet(temp, 
												1, 
												(PresetPara_t *)&HardwareParamter.PresetPara);
					}
					break;
				case CC_DATA:
					{
						if((midiCmd->MidiCmdData_p[1] == MIDI_CC_BANK_SELECT_MSB) ||
						   (midiCmd->MidiCmdData_p[1] == MIDI_CC_BANK_SELECT_LSB))
						{
							CC0command = (midiCmd->MidiCmdData_p[2] != 0U) ? 1U : 0U;
						}
						else
						{
							CCControlDeal(midiCmd);
						}
					}
					break;

				default :;break;
			}

			midiCmd->MidiCmdLen = 0;
			midiCmd->MidiCmdData_p[0] = 0;
			midiCmd->MidiCmdData_p[1] = 0;
			midiCmd->MidiCmdData_p[2] = 0;
		}
	}
	return 0;
}
