/**
 * @file tamperApi.h
 * @brief tamper 模块对外提供的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_TAMPER_API_H_
#define _VSOT_TAMPER_API_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"

#ifdef __cplusplus
extern "C"
{
#endif


#define TAMPER_CODE_MAX  40
#define IM_SECURITY_TAMPER_URI_PREFIX    "tamper"
#define IM_SECURITY_TAMPER_URI_RESET     "Tamper_Reset"  

/**
 * @brief DM上报防拆按键状态发生变化的处理
 */
status_t imSecurityTamperStateChangedProcess(imTamperStatus_e state);

/**
 * @brief 通过发短信进行防拆复位
 */
status_t imSecurityTamperResetBySmsProcess(char *message);

/**
 * @brief 按键,web等模块请求防拆复位
 */
status_t imSecurityTamperResetRequest();

/**
 * @brief url请求防拆复位
 */
status_t imSecurityTamperResetByUriProcess(char *message);


/**
 * @brief 更新防拆的状态
 */
status_t imSecurityTamperStateUpdate(imTamperStatus_e state);

/**
 * @brief 获取防拆的状态
 */
imTamperStatus_e imSecurityTamperStateGet(void);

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

