/**
 * @file imConfig.h
 * @brief imCore模块非通话相关的API
 * @author Candy 2018-12-03
 */
#ifndef _IM_CONFIG_API_H_
#define _IM_CONFIG_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


/**
 * @brief imConfig模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imConfigModuleInit();

/**
 * @brief imConfig模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imConfigModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

