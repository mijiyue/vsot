 /**
 * @file avRecodeApi.h
 * @brief AVRECODE 模块的API
 * @author Zhanglei 2025/08/20
 */
 
#ifndef _AV_RECODE_API_H_
#define _AV_RECODE_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AV_RECORD_TRIGGER_EVENT_NAME "AV_RECORD_TRIGGER_EVENT_NAME"

/**
 * @brief avRecord模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t avRecordModuleInit();

/**
 * @brief avRecord模块的反初始化
 * @param void
 * @return OK/ERROR
 */
status_t avRecordModuleUninit();

#ifdef __cplusplus
}
#endif

#endif