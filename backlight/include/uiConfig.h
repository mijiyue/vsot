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
#define SCREENSAVER_SCROLL_INTERVAL_MAX 600

#define UI_IDENTIFY_SUCCESSFUL_TITLE_SET_DEFAULT   "$name"
#define UI_IDENTIFY_SUCCESSFUL_STATUS_SET_DEFAULT   ""
#define UI_IDENTIFY_SUCCESSFUL_PROMPT_SET_DEFAULT   ""
#define UI_IDENTIFY_FAILURE_TITLES_SET_DEFAULT      ""
#define UI_IDENTIFY_FAILURE_STATUS_SET_DEFAULT      ""
#define UI_IDENTIFY_FAILURE_PROMPT_SET_DEFAULT      ""
#define UI_OPEN_SUCCESSFUL_STATUS_SET_DEFAULT       ""
#define UI_OPEN_FAILURE_STATUS_SET_DEFAULT          ""
#define UI_UNSET_TIME_FAILURE_PROMPT_SET_DEFAULT    ""
#define UI_ANOMALY_TEMPERATURE_PROMPT_SET_DEFAULT   ""
#define UI_FACE_MAX_SIMILARITY_SET_DEFAULT          "85.0"
#define UI_FACE_TO_SCREEN_TEXT_SET_DEFAULT          ""
#define UI_BAN_OUTGOING_PROMPT                      ""
#define UI_BUTTONS_DISPLAY_SET_DEFAULT              "pwd;dial;contacts"

typedef enum
{
    UI_CONTACT_DISPLAY_MODE_ALL_CONTACTS = 1,
    UI_CONTACT_DISPLAY_MODE_GROUP_ONLY,
    UI_CONTACT_DISPLAY_MODE_EXPANDABLE_GROUP,
} uiContactDisplayMode_e;

typedef enum
{
    UI_CONTACT_SORT_MODE_ASCII = 1,
    UI_CONTACT_SORT_MODE_ROOM_NUMBER,
    UI_CONTACT_SORT_MODE_IMPORT_ORDER,
} uiContactSortMode_e;

/*
 * @brief 自定义提示语配置模块数据结构
 */
typedef struct 
{
    char *identifySuccessfulTitle;//识别成功标题
    char *identifySuccessfulStatus;//识别成功状态提示
    char *identifySuccessfulPrompt;//识别成功提示语
    char *identifyFailureTitles;   //识别失败标题
    char *identifyFailureStatus;   //识别失败状态提示
    char *identifyFailurePrompt;   //识别失败提示语
    char *opendoorSuccessfulStatus;//开门成功状态提示
    char *opendoorFailureStatus;   //开门失败状态提示
    char *unsetTimeFailurePrompt;  //非时间段失败提示语
    char *anomalyTemperaturePrompt;//温度异常提示语
    /*屏幕设置*/
    int32_t timeoutToScreensaver;                     //屏保超时时间
    int32_t screensaverScrollInterval;            //屏保轮换间隔

    int32_t defaultStandbyMode;                       //默认显示界面选项
    int32_t theme;                           //默认主题
    int32_t displayIp;                       //可见IP
    int32_t wakemode;                       //解锁模式
    char *buttonsDisplay;                    //可见按键
    int32_t fillLightCount;                           //补光灯次数
    int32_t fillLightTime;                            //补光灯时间
    char *maxSimilarity; //人脸识别最大相似度
    int32_t infraredLightMode;               //红外补光灯模式
    int32_t whiteLightMode;               //白色补光灯模式
    int32_t LightBrightnessMode;               //补光灯亮度模式
    char *faceToScreenText;//正对屏幕
    char *banOutgoingPrompt;//禁止呼叫提示语
    int32_t healthCodeDisplayResult; //健康码结果显示时间
    int32_t whiteFillLightMode;                            //补光灯策略
    int32_t kitMode;                        //fcms 套装
    int32_t dialDisplayInterface;           //dial窗口显示模式，0是	拨号+快捷列表，1是优先显示快捷列表
    int32_t speedDialVisible;               //快速拨号图标显示
    int32_t contactDisplayMode;             //联系人显示模式
    int32_t contactSortMode;                //联系人排序模式
    int32_t contactRowCallEnable;           //联系人整行可呼叫
    int32_t contactSearchBoxVisible;        //联系人列表搜索框显示
    int32_t volumeDisplay;                  //i67、i68振铃和通话音量条显示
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


