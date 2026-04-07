/**
 * @file intelligentVolumeConfig.h
 * @brief 智能音量配置访问
 */
#ifndef _VSOT_INTELLIGENT_VOLUME_CONFIG_H_
#define _VSOT_INTELLIGENT_VOLUME_CONFIG_H_

#include "coreBaseTypes.h"

bool_t intelligentVolumeEnableGet(void);
int32_t intelligentVolumeThresholdDbGet(void);
int32_t intelligentVolumeTargetLevelGet(void);
int32_t intelligentVolumeDetectDurationSecGet(void);

status_t intelligentVolumeConfigModuleInit(void);
status_t intelligentVolumeConfigModuleUninit(void);

#endif
