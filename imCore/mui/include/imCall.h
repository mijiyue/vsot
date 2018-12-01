/**
 * @file imCall.h
 * @brief imCore通话相关的API
 * @author  Candy 2018-12-03
 */
#ifndef _IM_CALL_API_H_
#define _IM_CALL_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


/**
 * @brief imCall模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleInit();

/**
 * @brief imCall模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

