/**
 * @file outputConfig.h
 * @brief output 配置模块提供的API
 * @author Candy 2018-12-05
 */
#ifndef _OUTPUT_CONFIG_H_
#define _OUTPUT_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define OUTPUT_NUMS_MAX  (5)


/**
 * @brief output config 初始化
 * @param nums 输出口的个数
 * @param OK/ERROR
 */
status_t outputConfigModuleInit(int32_t nums);

/**
 * @brief output config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t outputConfigModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

