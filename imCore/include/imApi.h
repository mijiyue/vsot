/**
 * @file imApi.h
 * @brief imCore模块对外提供的接口
 * @author  Candy 2018-12-03
 */
#ifndef _IM_API_H_
#define _IM_API_H_

#include "coreBaseTypes.h"
#include "dmApi.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

status_t imPlayRing(char *ringName);

status_t imStopRing();






/**
 * @brief imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleInit();

/**
 * @brief imCore模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

