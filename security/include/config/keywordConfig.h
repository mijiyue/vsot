#ifndef _KEYWORD_CONFIG_H_
#define _KEYWORD_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief keyword config 初始化
 * @param void
 * @param OK/ERROR
 */
status_t keywordConfigModuleInit();

/**
 * @brief keyword config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t keywordConfigModuleUninit();


/*keyword配置的获取函数*/
bool_t keywordConfigEnableGet();
int32_t keywordConfigAlarmDurationGet();
int32_t keywordConfigAlarmIntervalGet();
int32_t keywordConfigTimesThresholdGet();
int32_t keywordConfigCountsThresholdGet();
int32_t keywordConfigScoresThresholdGet();
char *keywordConfigAlarmRingGet(char *ringName, int32_t len);

#ifdef __cplusplus
}
#endif

#endif
