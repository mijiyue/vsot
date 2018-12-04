/**
 * @file imCmd.h
 * @brief 命令行模式对外API
 * @author Candy 2018-12-04
 */
#ifndef _IM_CMD_API_H_
#define _IM_CMD_API_H_

#include "coreBaseTypes.h"
#include "coreKeyDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

status_t imCoreCmdStartProcess();



/**
 * @brief imCmd模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleInit();

/**
 * @brief imCmd模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

