#ifndef _automated_CONFIG_H_
#define _automated_CONFIG_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 启用自动化配置模块。
 *
 * @return status_t 返回操作状态：
 *                 - OK: 操作成功。
 *                 - ERROR: 操作失败。
 *
 * @note 此函数用于初始化自动化配置模块，并注册相关配置表。
 *       如果注册失败，会记录错误日志并返回 ERROR。
 */

status_t automatedConfigModuleInit();

/**
 * @brief 自动配置模块的反初始化函数。
 *
 * 该函数用于释放自动配置模块占用的资源，并将其状态重置为未初始化状态。
 *
 * @return status_t 返回操作状态码，成功返回 STATUS_SUCCESS，失败返回相应的错误码。
 */
status_t automatedConfigModuleUnInit();

/**
 * @brief 获取自动配置功能的启用状态。
 *
 * @return int32_t 返回当前自动配置功能的启用状态（1表示启用，0表示禁用）。
 */
int32_t automatedConfigEnableGet();

#ifdef __cplusplus
}
#endif

#endif