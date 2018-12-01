/**
 * @file imCore.c
 * @brief vSot的主处理函数
 * @author Candy 2018-12-03
 */

#include "imApi.h"
#include "imCall.h"
#include "imConfig.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imCoreLogName = "vsot.imCore.main";
STATIC bool_t gImCoreInitialized = FALSE;

/**
 * @brief imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleInit()
{
    if (TRUE == gImCoreInitialized)
    {
        vSotDebug(imCoreLogName, "imCore already init!\n");
        return OK;
    }
    imConfigModuleInit();
    imCallModuleInit();
    
    gImCoreInitialized = TRUE;
    vSotDebug(imCoreLogName, "imCore init finished!\n");
    
    return OK;
}

/**
 * @brief imCore模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleUnInit()
{
    if (FALSE == gImCoreInitialized)
    {
        vSotDebug(imCoreLogName, "imCore already uninit!\n");
        return OK;
    }
    
    imCallModuleUnInit();
    imConfigModuleUnInit();
    
    vSotDebug(imCoreLogName, "imCore uninit finished!\n");
    
    return OK;
}
