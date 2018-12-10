/**
 * @file tamperApi.h
 * @brief tamper 模块对外提供的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_TAMPER_API_H_
#define _VSOT_TAMPER_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


#define TAMPER_CODE_MAX  40


/**
 * @brief tamper模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t tamperModuleInit();

/**
 * @brief tamper模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t tamperModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

