#ifndef __NOISE_API_H__
#define __NOISE_API_H__

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*
 * @brief 噪音检测回调函数
 */
typedef status_t (*noiseDecibelCheckPtr)(bool_t isStart, int32_t decibel, int32_t interval);

/*
 *@brief 噪音检测回调函数注册
 *@func 回调函数
 *@return 无
 */
void noiseDecibelCheckCbRegister(noiseDecibelCheckPtr func);

/*
 *@brief 噪音检测使能
 *@return OK/ERROR
 */
status_t noiseAlarmEnableProcess();

/*
 *@brief 噪音分贝上报
 *@param decibel 分贝
 *@return OK/ERROR
 */
status_t IODeviceNoiseDecibelReport(int32_t decibel);

/*
 *@brief 噪音检测模块初始化
 */
void noiseMoudleInit();

/*
 *@brief 噪音检测模块卸载
 */
void noiseMoudleUninit();

#ifdef __cplusplus
}
#endif

#endif