/**
 * @file imApp.h
 * @brief imCore模块非通话相关的API
 * @author Candy 2018-12-04
 */
#ifndef _IM_APP_API_H_
#define _IM_APP_API_H_

#include "coreBaseTypes.h"
#include "coreKeyDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 非通话的状态值
 */
typedef enum
{
    IMCORE_APP_STATE_IDLE = 0,
    IMCORE_APP_STATE_CMD,
    IMCORE_APP_STATE_ATE,
    
}imCoreAppState_e;

imCoreAppState_e imCoreAppGetCurrentState();

status_t imCoreAppKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status);



/**
 * @brief imApp模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleInit();

/**
 * @brief imApp模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

