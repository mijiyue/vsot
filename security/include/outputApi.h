/**
 * @file outputApi.h
 * @brief output 模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _VSOT_OUTPUT_API_H_
#define _VSOT_OUTPUT_API_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"
#include "egsApi.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define OUTPUT_NUMS_MAX  (5)
#define OUTPUT_TRIGGER_CODE_MAX  40
#define OUTPUT_TRIGGER_VALUE_MAX 100
#define IM_SECURITY_OUTPUT_URI_PREFIX    "output"
#define SMART_HOME_RELAY_UPDATE          "SMART_HOME_RELAY_UPDATE"

/**
 * @brief 输出口由DTMF触发后重置的方式
 */
typedef enum
{
    OUTPUT_DTMF_RESET_BY_DURATION = 0,  /**< 超时重置*/
    OUTPUT_DTMF_RESET_BY_CALL = 1,      /**< 通话结束重置*/
    
}outputDtmfResetBy_e;

typedef enum
{
    OUTPUT_DSSKEY_TRIGGER_BY_NONE = 0,  /**< 无触发方式*/
    OUTPUT_DSSKEY_TRIGGER_BY_REGISTER_FAIL = 1, /**< 注册失败或未注册触发条件*/
    OUTPUT_DSSKEY_TRIGGER_MAX ,

}outputDsskeyCondition_e;

typedef enum
{
    OUTPUT_SIP_RESET_BY_LINE = 0,  /**< 注册成功后重置*/
    OUTPUT_SIP_RESET_BY_DURATION = 1,      /**< 持续一段时间后重置*/

    OUTPUT_SIP_RESET_BY_MAX,

}outputSipRegisterRestMode_e;

typedef enum
{
    OUTPUT_SMART_HOME_TYPE_NONE = 0,        /**< 无智能家居继电器 */
    OUTPUT_SMART_HOME_TYPE_LIGHT,           /**< 灯 */
    OUTPUT_SMART_HOME_TYPE_ELECTRICITY,     /**< 电表 */
    OUTPUT_SMART_HOME_TYPE_WATER,           /**< 水表 */
    OUTPUT_SMART_HOME_TYPE_CURTAIN,         /**< 窗帘 */
    OUTPUT_SMART_HOME_TYPE_GAS,             /**< 燃气表 */
    OUTPUT_SMART_HOME_TYPE_DOOR,            /**< 门 */
    OUTPUT_SMART_HOME_TYPE_AIR_CONDITIONER, /**< 空调 */
    OUTPUT_SMART_HOME_TYPE_CUSTOM,          /**< 自定义 */
    OUTPUT_SMART_HOME_TYPE_MAX,
}outputSmartHomeType_e;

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
    OUTPUT_TRIGGER_BY_EGS,
    OUTPUT_TRIGGER_BY_ONVIF,
    OUTPUT_TRIGGER_BY_AI_DETECT,
    OUTPUT_TRIGGER_BY_KEYWORD,
    OUTPUT_TRIGGER_BY_SIP_LINE,
    OUTPUT_TRIGGER_BY_BTKEY,
    OUTPUT_TRIGGER_BY_SMART_HOME,
}outputTriggerMode_e;

typedef enum
{
    OUTPUT_STATE_ERROR = -1,
    OUTPUT_STATE_TRIGGER = 0,
    OUTPUT_STATE_RESET,
}outputState_e;

/**
 * @brief DM上报输出口状态发生变化
 */
status_t imSecurityOutputStateChangedProcess(imOutputStatus_e state, int32_t index);

/**
 * @brief 输入口触发输出口
 */
status_t imSecurityOutputTriggerByInputProcess(bool_t inputTrigger, char *inputStr);

/** 
 * @brief 输入口恢复输出口
*/
status_t imSecurityOutputResetByInputProcess(bool_t inputTrigger, char *inputStr);

/**
 * @brief 短消息触发输出口
 */
status_t imSecurityOutputTriggerBySmsProcess(imSecuritySmsEvent_t smsReceived);
status_t imSecurityOutputTriggerBySmsWithIndex(int32_t index, char *message, bool_t mode);
status_t imSecurityOutputResetBySms(int32_t index, char *message);
status_t outputSmsJsonProcess(imSecuritySmsEvent_t param);

/**
 * @brief active URI 触发输出口
 */
status_t imSecurityOutputTriggerByUriProcess(char *message);

/**
 * @brief DTMF触发输出口
 */
bool_t imSecurityOutputTriggerByDtmfProcess(char *dtmfBuf);

/**
 * @brief 通话结束把DTMF复位
 */
status_t imSecurityOutputResetByCallProcess();

/**
 * @brief 通话状态触发输出口
 */
status_t imSecurityOutputTriggerByCallProcess(int32_t chan, cfmCallState_e state);

/**
 * @brief onvif状态触发输出口
 */

status_t imSecurityOutputTriggerByOnvifProcess(imSecurityOnvifEvent_t event);

/**
 * @brief ate 退出时，输出口状态恢复
 */
status_t imSecurityOutputResetByAte();

status_t imSecurityOutputResetTimeOutInform(int32_t index, outputTriggerMode_e mode);

status_t imSecurityOutputHangupTimeOutInform();

status_t imSecurityOutputHangupProcess();

status_t imSecurityOutputResetProcess(int32_t index, outputTriggerMode_e mode);

status_t imSecurityOutputTriggerByEgsProcess(int32_t on, egsRelayOpenInfo_t *openInfo);

/**
 * @brief dsskey触发输出口
 */
status_t imSecurityOutputTriggerByDsskeyProcess(char *dsskeyValue);
/**
 * @brief ai detect 触发输出口
 */
status_t imSecurityOutputTriggerByHumanoidProcess();

/**
 * @brief 关键字触发输出口
 * @param index 输出口索引，从0开始
 * @return OK/ERROR
 */
status_t imSecurityOutputTriggerByKeywordProcess(int32_t index);

/**
 * @brief 智能家居页触发输出口
 * @param relayNo 输出口编号，从1开始
 * @param action 输出口动作，见 imSmartHomeRelayAction_e
 * @return OK/ERROR
 */
status_t imSecurityOutputTriggerBySmartHomeProcess(int32_t relayNo, int32_t action);

/**
 * @brief sip注册状态触发输出口
 * @param index 输出口索引，从0开始
 * @return OK/ERROR
 */
status_t imSecurityOutputTriggerBySipLineProcess(int32_t index);

/**
 * @brief 初始化输出口的电平状态
 */
void imSecurityOutputStatusInit();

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

