/**
 * @file ledMain.c
 * @brief 负责LED灯的主处理
 * @author Candy 2018-12-12
 */

#include "imCall.h"
#include "cfmApi.h"
#include "dmApi.h"
#include "coreKeyDefs.h"
#include "vSotBaseDefs.h"
#include "ulist.h"
#include "uString.h"
#include "uMem.h"
#include "osaMsg.h"
#include "osaTask.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imLedLogName = "vsot.imCore.ledMain";

/**
 * @brief imLed模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imLedModuleInit()
{
    vSotDebug(imLedLogName, "imLed init finished!\n");
    
    return OK;
}

/**
 * @brief imLed模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imLedModuleUnInit()
{
    vSotDebug(imLedLogName, "imLed Uninit finished!\n");
    
    return OK;
}
