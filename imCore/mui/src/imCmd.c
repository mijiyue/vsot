/**
 * @file imCmd.c
 * @brief 负责命令行模式的处理
 * @author Candy 2018-12-04
 */

#include "imCmd.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imCmdLogName = "vsot.imCore.cmd";


status_t imCoreCmdStartProcess()
{
    return OK;
}



/**
 * @brief imCmd模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleInit()
{
    vSotDebug(imCmdLogName, "imCmd init finished!\n");
    
    return OK;
}

/**
 * @brief imCmd模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleUnInit()
{
    vSotDebug(imCmdLogName, "imCmd Uninit finished!\n");
    
    return OK;
}
