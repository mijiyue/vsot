/**
 * @file tamperConfig.h
 * @brief tamper 配置模块提供的API
 * @author Candy 2018-12-04
 */
#ifndef _TAMPER_CONFIG_H_
#define _TAMPER_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief tamper config 初始化
 * @param void
 * @param OK/ERROR
 */
status_t tamperConfigModuleInit();

/**
 * @brief tamper config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t tamperConfigModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

