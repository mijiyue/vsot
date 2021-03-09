/**
 * @file securityApi.h
 * @brief 安防模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _VSOT_SECURITY_API_H_
#define _VSOT_SECURITY_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define SECURITY_SERVER_ADDR_LEN  128
#define INPUT_DEVICE_NAME_LEN 128

#define IM_SECURITY_INPUT_TRIGGER    "IM_SECURITY_INPUT_TRIGGER"
#define IM_SECURITY_OUTPUT_TRIGGER   "IM_SECURITY_OUTPUT_TRIGGER"
#define IM_SECURITY_TAMPER_TRIGGER   "IM_SECURITY_TAMPER_TRIGGER"

/**
 * @brief 输入口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    char deviceName[INPUT_DEVICE_NAME_LEN]; /*设备名字*/
}imInputRaiseInfo_t;

/**
 * @brief 输出口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输出口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
}imOutputRaiseInfo_t;

/**
 * @brief 检查铃声名字是否合法
 */
bool_t imSecurityCheckRingNameIsValid(char *ringName);

/**
 * @brief 发送短消息的接口
 */
status_t imSecuritySmsSendRequest(char *prefix, int32_t line, char *number, char *portStr);

/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleInit();

/**
 * @brief security输入输出等口的状态获取
 * @param void
 * @param OK/ERROR
 */
status_t securityStateInit();

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif

