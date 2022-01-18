/**
 * @file tamperApi.h
 * @brief tamper 模块对外提供的API
 * @author Candy 2018-12-04
 */
#ifndef _TAMPER_API_H_
#define _TAMPER_API_H_

#include "coreBaseTypes.h"
#include "IODeviceApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define TAMPER_CODE_MAX  40

/**
 * @brief DM上报防拆按键状态发生变化的处理
 */
status_t tamperStateChangedProcess(levelStatus_e state);

/**
 * @brief 通过发短信进行防拆复位
 */
status_t tamperResetBySmsProcess(char *message);

/**
 * @brief 按键,web等模块请求防拆复位
 */
status_t tamperResetRequest();

/**
 * @brief 更新防拆的状态
 */
status_t tamperStateUpdate(levelStatus_e state);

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

