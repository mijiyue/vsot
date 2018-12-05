/**
 * @file outputApi.h
 * @brief output 模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _VSOT_OUTPUT_API_H_
#define _VSOT_OUTPUT_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define OUTPUT_TRIGGER_CODE_MAX  40
#define OUTPUT_TRIGGER_VALUE_MAX 100

typedef enum
{
    OUTPUT_STATE_HIGH = 0,
    OUTPUT_STATE_LOW = 1,
    
}outputState_e;

/**
 * @brief output模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t outputModuleInit();

/**
 * @brief output模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t outputModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

