/**
 * @file duressAlarmConfig.h
 * @brief DURESS 配置模块提供的API
 */
#ifndef _DURESS_CONFIG_H_
#define _DURESS_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief duress config 初始化
 * @param void
 * @param OK/ERROR
 */
status_t duressAlarmConfigModuleInit();

/**
 * @brief duress config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t duressAlarmConfigModuleUninit();


bool_t *duressAlarmConfigCheckPwd(char *pwd);
int32_t duressAlarmConfigEnableSmsGet();
int32_t duressAlarmConfigTriggerDsskeyIndexGet();
#ifdef __cplusplus
}
#endif

#endif