#ifndef _automated_API_H_
#define _automated_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief 自动化模块的反初始化函数。
 *
 * 该函数用于释放自动化模块占用的资源并清理配置。
 *
 * @return status_t 返回操作状态码，成功返回 OK，失败返回错误码。
 */
status_t automatedModuleInit(void);

/**
 * @brief 反初始化自动化测试模块
 *
 * 该函数用于反初始化自动化测试模块的配置，释放相关资源。
 *
 * @return status_t 返回操作状态码，成功返回STATUS_SUCCESS，失败返回错误码。
 */
status_t automatedModuleUninit(void);


#ifdef __cplusplus
}
#endif

#endif