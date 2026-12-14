/*
 * 声明预设、克隆音色、脉冲响应与系统设置的闪存访问接口。
 * Declares flash access functions for presets, clone data, impulse responses and system settings.
 */

#ifndef __FLASHDATAPROCESS_H
#define __FLASHDATAPROCESS_H

#include "fsl_device_registers.h"
#include "algorithm.h"
#include "config.h"
#include "snapshot.h"
#include "ext_slots.h"
#include "w25q64_flexspi.h"

uint8_t FlashDataProcessInit(void);

uint8_t ReadFlashCloneData(uint32_t FileNum, CloneNam_t *CloneNam);
uint8_t WriteUserFlashCloneData(uint32_t FileNum, CloneNam_t *CloneNam);
uint8_t ReadCloneName(uint32_t FileNum, uint32_t *CloneName);
uint8_t DeleUserFlashCloneData(uint32_t FileNum);

uint8_t ReadFlashNamA2Data(uint32_t Slot, uint8_t *Buf, uint32_t MaxLen, uint32_t *OutLen);
uint8_t ReadFlashNamA2Name(uint32_t Slot, char *NameOut);
uint8_t WriteFlashNamA2Data(uint32_t Slot, const uint8_t *Buf, uint32_t Len);
uint8_t DeleteFlashNamA2Data(uint32_t Slot);

uint8_t ReadFlashIRData(uint32_t FileNum, IRWav_t *IRWav);
uint8_t WriteUserFlashIRData(uint32_t FileNum, IRWav_t *IRWav);
uint8_t ReadIRName(uint32_t FileNum, uint32_t *IRName);
uint8_t DeleUserFlashIRData(uint32_t FileNum);

uint8_t ReadFlashBankData(uint32_t BankNum, PresetPara_t *Data);
uint8_t WriteUserBankData(uint32_t BankNum, PresetPara_t *Data);
uint8_t DeleUserBankData(uint32_t BankNum);
uint8_t ReadFlashPresetSnapshots(uint32_t BankNum, PresetSnapshots_t *Data);
uint8_t WriteFlashPresetSnapshots(uint32_t BankNum, PresetSnapshots_t *Data);
uint8_t ReadFlashPresetExtSlots(uint32_t BankNum, PresetExtSlots_t *Data);
uint8_t WriteFlashPresetExtSlots(uint32_t BankNum, PresetExtSlots_t *Data);

uint8_t ReadGlobalData(GlobalPara_t *GlobalPara);
uint8_t WriteGlobalData(GlobalPara_t *GlobalPara);

uint8_t ReadEXPCalibrationData(EXPCalibration_t *EXPCalibration);
uint8_t WriteEXPCalibrationData(EXPCalibration_t *EXPCalibration);

uint32_t ClearUserDataInit(void);
uint32_t ClearAllUserData(void);
#endif
