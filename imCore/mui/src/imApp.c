/**
 * @file imApp.c
 * @brief 负责处理非通话相关的事件
 * @author Candy 2018-12-04
 */

#include "imApp.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imAppLogName = "vsot.imCore.app";

imCoreAppState_e imCoreAppGetCurrentState()
{
    return IMCORE_APP_STATE_IDLE;
}

status_t imCoreAppKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    return OK;
}



/**
 * @brief imApp模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleInit()
{
    vSotDebug(imAppLogName, "imApp init finished!\n");
    
    return OK;
}

/**
 * @brief imApp模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleUnInit()
{
    vSotDebug(imAppLogName, "imApp Uninit finished!\n");
    
    return OK;
}
