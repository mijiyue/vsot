#ifndef _VSOT_DURESS_API_H_
#define _VSOT_DURESS_API_H_

#include "coreBaseTypes.h"
#include "coreKeyDefs.h"


#ifdef __cplusplus
extern "C"
{
#endif


/**
 * @brief keyword模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t duressAlarmMoudleInit();

/**
 * @brief keyword模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t duressAlarmMoudleUninit();

status_t imSecurityDuressAlarmTriggerProcess();

#ifdef __cplusplus
}
#endif

#endif

