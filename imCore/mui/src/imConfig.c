/**
 * @file imConfig.c
 * @brief 负责处理非通话相关的事件
 * @author Candy 2018-12-03
 */

#include "imConfig.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imConfigLogName = "vsot.imCore.Config";


/**
 * @brief imConfig模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imConfigModuleInit()
{
    vSotDebug(imConfigLogName, "imConfig init finished!\n");
    
    return OK;
}

/**
 * @brief imConfig模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imConfigModuleUnInit()
{
    vSotDebug(imConfigLogName, "imConfig Uninit finished!\n");
    
    return OK;
}
