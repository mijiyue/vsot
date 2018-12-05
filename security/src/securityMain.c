/**
 * @file securityMain.c
 * @brief security模块主处理函数
 * @author Candy 2018-12-05
 */

#include "securityApi.h"
#include "securityConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imsecurityLogName = "vsot.security.main";
STATIC bool_t gsecurityInitialized = FALSE;

/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleInit()
{
    int32_t securityNums = 0;
    
    if (TRUE == gsecurityInitialized)
    {
        vSotDebug(imsecurityLogName, "security already init!\n");
        return OK;
    }
    

    securityConfigModuleInit();
    inputModuleInit();
    outputModuleInit();
    tamperModuleInit();

    gsecurityInitialized = TRUE;
    vSotDebug(imsecurityLogName, "security init finished.");

    return OK;
    
    
}

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleUnInit()
{
    if (FALSE == gsecurityInitialized)
    {
        vSotDebug(imsecurityLogName, "security already uninit!\n");
        return OK;
    }

    tamperModuleUnInit();
    outputModuleUnInit();
    inputModuleUnInit();
    securityConfigModuleUnInit();

    gsecurityInitialized = FALSE;
    vSotDebug(imsecurityLogName, "security uninit finished!\n");
    
    return OK;
}

