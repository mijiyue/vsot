/**
 *@file uiConfig.h
 *@brief doorPhone自定义提示语模块配置相关处理。
 *@author chaoqian.liu
 *@date 2021-8-11
 */
#ifndef _UI_CONFIG_H_
#define _UI_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UI_STRING_MAX_LEN   256
#define TEMPERATURE_MAX_LEN   10
#define TIMEOUT_TO_SCREENSAVER_MAX 21600

#define UI_IDENTIFY_SUCCESSFUL_TITLE_SET_DEFAULT   "$name"
#define UI_IDENTIFY_SUCCESSFUL_STATUS_SET_DEFAULT   "Successful"
#define UI_IDENTIFY_SUCCESSFUL_PROMPT_SET_DEFAULT   "Welcome"
#define UI_IDENTIFY_FAILURE_TITLES_SET_DEFAULT      "Stranger"
#define UI_IDENTIFY_FAILURE_STATUS_SET_DEFAULT      "Failed"
#define UI_IDENTIFY_FAILURE_PROMPT_SET_DEFAULT      "Please contact the administrator"
#define UI_OPEN_SUCCESSFUL_STATUS_SET_DEFAULT       "Successful"
#define UI_OPEN_FAILURE_STATUS_SET_DEFAULT          "Failed"
#define UI_UNSET_TIME_FAILURE_PROMPT_SET_DEFAULT    "Failed"
#define UI_ANOMALY_TEMPERATURE_PROMPT_SET_DEFAULT   "Temperature Abnormal"
#define UI_FACE_MAX_SIMILARITY_SET_DEFAULT          "0.375"
#define UI_FACE_TO_SCREEN_TEXT_SET_DEFAULT          "Please look straight at the camera"
#define UI_FACE_TO_SCREEN_TEXT_SET_DEFAULT          "Please look straight at the camera"
#define UI_BAN_OUTGOING_PROMPT                      "Ban Outgoing"

/*
 * @brief 自定义提示语配置模块数据结构
 */
typedef struct 
{
    char identifySuccessfulTitle[UI_STRING_MAX_LEN];//识别成功标题
    char identifySuccessfulStatus[UI_STRING_MAX_LEN];//识别成功状态提示
    char identifySuccessfulPrompt[UI_STRING_MAX_LEN];//识别成功提示语
    char identifyFailureTitles[UI_STRING_MAX_LEN];   //识别失败标题
    char identifyFailureStatus[UI_STRING_MAX_LEN];   //识别失败状态提示
    char identifyFailurePrompt[UI_STRING_MAX_LEN];   //识别失败提示语
    char opendoorSuccessfulStatus[UI_STRING_MAX_LEN];//开门成功状态提示
    char opendoorFailureStatus[UI_STRING_MAX_LEN];   //开门失败状态提示
    char unsetTimeFailurePrompt[UI_STRING_MAX_LEN];  //非时间段失败提示语
    char anomalyTemperaturePrompt[UI_STRING_MAX_LEN];//温度异常提示语
    /*屏幕设置*/
    int32_t timeoutToScreensaver;                     //屏保超时时间

    int32_t defaultDisplay;                           //默认显示界面选项
    int32_t fillLightCount;                           //补光灯次数
    int32_t fillLightTime;                            //补光灯时间
    char maxSimilarity[TEMPERATURE_MAX_LEN]; //人脸识别最大相似度
    int32_t infraredLightMode;               //红外补光灯模式
    char faceToScreenText[UI_STRING_MAX_LEN];//正对屏幕
    char banOutgoingPrompt[UI_STRING_MAX_LEN];//禁止呼叫提示语
}uiConfig_t;

/*
 * @brief uiConfig模块初始化
 * @param none
 * @return OK/ERROR
 */
status_t uiConfigModuleInit();

/*
 * @brief uiConfig模块初始化
 * @param none
 * @return OK/ERROR
 */
status_t uiConfigModuleUninit();

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif


