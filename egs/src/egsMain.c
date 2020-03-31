/**
 * @file egsMain.c
 * @brief EGS 主处理模块
 * @author Candy 2020-03-30
 */
 
#include "egsConfig.h"
#include "egsMain.h"
#include "egsApi.h"

#include "logApi.h"
#include "uString.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *egsMainLogName = "egs.main";
STATIC bool_t gEgsInitialized = FALSE;

/**
 * @brief egs模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleInit()
{
    if (TRUE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already init!\n");
        return OK;
    }

    egsOpenDatabase();
    gEgsInitialized = TRUE;
    logInfo(egsMainLogName, "egs init finished.");

    return OK;
}

/**
 * @brief egs模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleUnInit()
{
    if (FALSE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already uninit!\n");
        return OK;
    }

    gEgsInitialized = FALSE;
    logInfo(egsMainLogName, "egs uninit finished!\n");
    
    return OK;
}
