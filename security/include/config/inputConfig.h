/**
 * @file inputConfig.h
 * @brief input 配置模块提供的API
 * @author Candy 2018-12-04
 */
#ifndef _INPUT_CONFIG_H_
#define _INPUT_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define INPUT_NUMS_MAX  (5)

/**
 * @brief input config 初始化
 * @param nums 输入口的个数
 * @param OK/ERROR
 */
status_t inputConfigModuleInit(int32_t nums);

/**
 * @brief input config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t inputConfigModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

