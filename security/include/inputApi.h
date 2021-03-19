/**
 * @file inputApi.h
 * @brief input 模块对外提供的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_INPUT_API_H_
#define _VSOT_INPUT_API_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"
#include "coreKeyDefs.h"


#ifdef __cplusplus
extern "C"
{
#endif

#define INPUT_NUMS_MAX  (KEY_INPUT_MAX-KEY_INPUT1+1)

/**
 * @brief DM模块上报输入口的状态发生变化的处理
 */
status_t imSecurityInputStateChangedProcess(imInputStatus_e state, int32_t index);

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

