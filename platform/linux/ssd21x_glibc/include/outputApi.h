/**
 * @file outputApi.h
 * @brief output 模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _OUTPUT_API_H_
#define _OUTPUT_API_H_

#include "coreBaseTypes.h"
#include "IODeviceApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define OUTPUT_NUMS_MAX  (10)
#define OUTPUT_TRIGGER_CODE_MAX  40
#define OUTPUT_TRIGGER_VALUE_MAX 100

/**
 * @brief 输出口由DTMF触发后重置的方式
 */
typedef enum
{
    OUTPUT_DTMF_RESET_BY_DURATION = 0,  /**< 超时重置*/
    OUTPUT_DTMF_RESET_BY_CALL = 1,      /**< 通话结束重置*/
    
}outputDtmfResetBy_e;

/**
 * @brief 输出口的状态定义
 */
typedef enum
{
    OUTPUT_TRIGGER_BY_NONE = 0,
    OUTPUT_TRIGGER_BY_SMS,
    OUTPUT_TRIGGER_BY_DTMF,
    OUTPUT_TRIGGER_BY_URI,
    OUTPUT_TRIGGER_BY_INPUT,
    OUTPUT_TRIGGER_BY_CALL,
    OUTPUT_TRIGGER_BY_ATE,
    OUTPUT_TRIGGER_BY_DSSKEY,
   
}outputTriggerMode_e;

/**
 * @brief DM上报输出口状态发生变化
 */
status_t outputStateChangedProcess(levelStatus_e state, int32_t index);

/**
 * @brief 输入口触发输出口
 */
status_t outputTriggerByInputProcess(bool_t inputTrigger, char *inputStr);

/**
 * @brief 短消息触发输出口
 */
status_t outputTriggerBySmsProcess(char *message);

/**
 * @brief active URI 触发输出口
 */
status_t outputTriggerByUriProcess(int32_t index, char *message);

/**
 * @brief DTMF触发输出口
 */
bool_t outputTriggerByDtmfProcess(char *dtmfBuf);

/**
 * @brief 通话结束把DTMF复位
 */
status_t outputResetByCallProcess();

/**
 * @brief 通话状态触发输出口
 */
status_t outputTriggerByCallProcess(char *strState);

/**
 * @brief ate 退出时，输出口状态恢复
 */
status_t outputResetByAte();

status_t IODeviceOutputResetTimeOutInform(int32_t index, outputTriggerMode_e mode);

status_t outputResetProcess(int32_t index, outputTriggerMode_e mode);

/**
 * @brief dsskey触发输出口
 */
status_t outputTriggerByDsskeyProcess(char *dsskeyValue);

/**
 * @brief 初始化输出口的电平状态
 */
void outputStatusInit();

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

