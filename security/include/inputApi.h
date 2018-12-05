/**
 * @file inputApi.h
 * @brief input 模块对外提供的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_INPUT_API_H_
#define _VSOT_INPUT_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


typedef enum
{
    INPUT_STATE_HIGH = 0,
    INPUT_STATE_LOW = 1,
    
}inputState_e;

/**
 * @brief input模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t inputModuleInit();

/**
 * @brief input模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t inputModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

