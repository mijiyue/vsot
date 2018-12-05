/**
 * @file securityApi.h
 * @brief 安防模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _VSOT_SECURITY_API_H_
#define _VSOT_SECURITY_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define SECURITY_SERVER_ADDR_LEN  128

/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleInit();

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

