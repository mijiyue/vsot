#ifndef _VSOT_KEYWORD_API_H_
#define _VSOT_KEYWORD_API_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"
#include "coreKeyDefs.h"


#ifdef __cplusplus
extern "C"
{
#endif

status_t imSecurityKeywordRingToneTimeOutInform(int32_t status);
status_t imSecurityKeywordAlarmIntervalTimeOutInform();
status_t imSecurityKeywordStateChangedProcess(imKeywordAlertType_e keywordAlertType);
void imSecurityKeywordStartWork();
void imSecurityKeywordStopWork();
status_t imSecurityKeywordAlarmIntervalTimeOutProcess();
status_t imSecurityKeywordAlarmTimeOutProcess();

void imSecurityKeywordEnableByCfg(bool_t enable);

/**
 * @brief keyword模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t keywordModuleInit();

/**
 * @brief keyword模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t keywordModuleUninit();

#ifdef __cplusplus
}
#endif

#endif

