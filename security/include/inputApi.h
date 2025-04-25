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

/**
 * @brief 输入口复位码校验并处理，如果成功则关闭提示音，失败什么也不做
 * @param index 输入口索引
 * @param code 用户输入的复位码
 * @return TRUE/FALSE 是否校验成功
 */
bool_t inputResetCodeVerificationProc(int32_t index, char *code);

/**
 * @brief 输入口复位布防处理，如果成功则重置定时器，失败什么也不做
 * @param index 输入口索引
 * @return TRUE/FALSE 是否重置成功
 */
bool_t inputAlarmResetCodeVerificationProc(int32_t index);

#ifdef __cplusplus
}
#endif

#endif

