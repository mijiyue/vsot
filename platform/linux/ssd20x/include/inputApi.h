/**
 * @file inputApi.h
 * @brief input 模块对外提供的API
 * @author Candy 2018-12-04
 */
#ifndef _INPUT_API_H_
#define _INPUT_API_H_

#include "coreBaseTypes.h"
#include "IODeviceApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define INPUT_NUMS_MAX  (10)

#define INPUT_SEND_SMS           "sms"
#define INPUT_DSSKEY             "dsskey"

/**
 * @brief DM模块上报输入口的状态发生变化的处理
 */
status_t inputStateChangedProcess(levelStatus_e state, int32_t index);

/**
 * @brief 输入口复位码校验并处理，如果成功则关闭提示音，失败什么也不做
 * @param index 输入口索引
 * @param code 用户输入的复位码
 * @return TRUE/FALSE 是否校验成功
 */
bool_t inputResetCodeVerificationProc(int32_t index, char *code);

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

