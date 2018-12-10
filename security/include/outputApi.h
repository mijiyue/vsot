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

#define OUTPUT_NUMS_MAX  (5)
#define OUTPUT_TRIGGER_CODE_MAX  40
#define OUTPUT_TRIGGER_VALUE_MAX 100

/**
 * @brief 输出口的状态定义
 */
typedef enum
{
    OUTPUT_TRIGGER_BY_SMS,
    OUTPUT_TRIGGER_BY_DTMF,
    OUTPUT_TRIGGER_BY_URI,
    OUTPUT_TRIGGER_BY_INPUT,
    OUTPUT_TRIGGER_BY_CALL,
    
}outputTriggerMode_e;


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

