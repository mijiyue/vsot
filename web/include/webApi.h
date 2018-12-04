/**
 * @file imApi.h
 * @brief vSot web 模块对外的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_WEB_API_H_
#define _VSOT_WEB_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief vSot web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t webModuleInit();

#ifdef __cplusplus
}
#endif

#endif

