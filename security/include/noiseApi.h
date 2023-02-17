/**
 * @file noiseApi.h 
 * @brief noise 模块对外提供的API
 * @author JI.Li
 */
#ifndef _VSOT_NOISE_API_H_
#define _VSOT_NOISE_API_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"
#include "coreKeyDefs.h"


#ifdef __cplusplus
extern "C"
{
#endif

/*
 *@brief 噪音检测模块初始化
 */
void noiseMoudleInit();


status_t imSecurityNoiseAlarmRingToneTimeOutInform(int32_t status);
status_t imSecurityNoiseAlarmeIntervalTimeOutInform();
STATIC status_t imSecurityNoiseAlarmRingPlayProcess();

/*
 *@brief 噪音检测模块卸载
 */
void noiseMoudleUninit();

#ifdef __cplusplus
}
#endif

#endif


