/**
 * @file noiseConfig.h
 * @brief tamper 配置模块提供的API
 * @author JI.Li
 */
#ifndef _TAMPER_CONFIG_H_
#define _TAMPER_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief tamper config 初始化
 * @param void
 * @param OK/ERROR
 */
status_t noiseConfigModuleInit();

/**
 * @brief tamper config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t noiseConfigModuleUninit();


/*noise配置的获取函数*/
bool_t noiseConfigAlarmEnableGet();
int32_t noiseConfigAlarmDecibelGet();
int32_t noiseConfigAlarmDurationGet();
int32_t noiseConfigAlarmIntervalGet();


#ifdef __cplusplus
}
#endif

#endif

