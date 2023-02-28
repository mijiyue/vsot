#ifndef __U_INPUT_EVENT_H__
#define __U_INPUT_EVENT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#define INPUT_EVENT "INPUT_EVENT"

typedef enum
{
    eInputStart = 0,
    eInputStop,
    eInputTimeout,
    eInputConfirm,
    eInputCancel,
    eInputTimerRefresh,
}inputState_e;

typedef enum
{
    eInputIntfcTr069 = 0,
}inputInterface_e;

typedef struct
{
    inputState_e state;
    inputInterface_e intfc;
}inputMsg_t;

typedef struct
{
    char username[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
}inputParam_t;

typedef void (*inputEventProcessFuncPtr)(inputState_e state, inputParam_t *inputParam);

/**
 * @brief 上报输入请求消息
 * @param intfc 上报消息的接口
 * @param timeout 超时时间（秒）
 * @param processCb 事件发生或超时的处理函数
 * @return 成功OK，失败ERROR
 */
status_t uInputEventStart(inputInterface_e intfc, uint32_t timeout, inputEventProcessFuncPtr processCb);

/**
 * @brief 输入事件发生函数
 * @param msg 输入事件状态消息
 * @param eventParam 输入参数
 * @param paramSize 参数大小
 */
void uInputEventExecute(inputMsg_t *msg, inputParam_t *inputParam);

/**
 * @brief 停止输入事件请求
 * @param intfc 上报消息的接口
 */
void uInputEventStop(inputInterface_e intfc);

/**
 * @brief 输入事件初始化
 */
void uInputEventInit(void);

/**
 * @brief 输入事件去初始化
 */
void uInputEventUninit(void);

#ifdef __cplusplus
}
#endif

#endif

