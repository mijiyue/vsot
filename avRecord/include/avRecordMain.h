 /**
 * @file avRecodeMain.h
 * @brief AVRECODE 模块的
 * @author Zhanglei 2025/08/21
 */
 
#ifndef _AV_RECODE_MAIN_H_
#define _AV_RECODE_MAIN_H_

#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C" {
#endif

//3.0未带修改，临时处理，后续更新录音录像修改后，删除此部分
#ifndef __PLATFORM_MASTER_V4__
typedef enum
{
    RECORD_AUDIO_AND_VIDEO = 0, /**< @brief 本地录制音视频*/
    RECORD_AUDIO,               /**< @brief 本地录制音频*/
    RECORD_VIDEO,               /**< @brief 本地录制视频*/
}cfmRecordType_e;

typedef enum
{
    RECORD_FILE_INVALID = -1,
    RECORD_FILE_MKV = 0,           /**< @brief 本地录制MKV类型*/
    RECORD_FILE_WAV,               /**< @brief 本地录制WAV类型*/
}cfmRecordFileType_e;
#endif

typedef enum
{
    AV_RECORD_EVENT_INVILD = -1,
    AV_RECORD_EVENT_TIMEOUT = 0,  /*定时器超时*/
    AV_RECORD_EVENT_INPUT,        /*输入口*/
    AV_RECORD_EVENT_OUTPUT,       /*输出口*/
    AV_RECORD_EVENT_CALL,         /*通话状态变化*/   
    AV_RECORD_EVENT_PERSON_DETECT,  /*人型检测*/
    AV_RECORD_EVENT_KEYWORD,      /*关键词*/
    AV_RECORD_EVENT_CONFIG_CHANGED, /*配置变更*/

    AV_RECORD_EVENT_BY_MAX,
    
}avRecordEventType_e;

typedef enum
{
    AV_RECORD_KEYWORD_ALERT_NONE = -1,
    AV_RECORD_KEYWORD_ALERT_REPORT,       // 报警
    AV_RECORD_KEYWORD_ALERT_HELP,         // 救命
    AV_RECORD_KEYWORD_ALERT_FIRE,         // 着火
    AV_RECORD_KEYWORD_ALERT_DONT_HIT_ME,  // 别打我
    AV_RECORD_KEYWORD_ALERT_FIGHT,        // 打架
    AV_RECORD_KEYWORD_ALERT_ATTACK,       // 打人
    AV_RECORD_KEYWORD_ALERT_ROBBERY,      // 抢劫
    AV_RECORD_KEYWORD_ALERT_MAX
}avRecordKeywordAlertType_e;

typedef enum
{
    AV_RECORD_OUTPUT_MODE_NONE = 0,  /*无*/
    AV_RECORD_OUTPUT_MODE_SMS,
    AV_RECORD_OUTPUT_MODE_DTMF,
    AV_RECORD_OUTPUT_MODE_URI,
    AV_RECORD_OUTPUT_MODE_INPUT,
    AV_RECORD_OUTPUT_MODE_CALL,
    AV_RECORD_OUTPUT_MODE_ATE,
    AV_RECORD_OUTPUT_MODE_DSSKEY,
    AV_RECORD_OUTPUT_MODE_EGS,
    AV_RECORD_OUTPUT_MODE_ONVIF,
    AV_RECORD_OUTPUT_MODE_AI_DETECT,
    AV_RECORD_OUTPUT_MODE_KEYWORD,
    AV_RECORD_OUTPUT_MODE_SIP_LINE,
}avRecordOutputMode_e;

typedef enum
{
    AV_RECORD_SOURCE_NONE = 0, /*无*/
    AV_RECORD_SOURCE_EVENT, /*事件触发*/
    AV_RECORD_SOURCE_TIMER, /*定时触发*/
    AV_RECORD_SOURCE_MAX, /*最大值*/
}avRecordSource_e;

typedef struct 
{
    avRecordSource_e source;     /*录制文件来源*/
    cfmRecordType_e format; /*录制格式*/
    cfmRecordFileType_e recordFileType; /*录制文件类型*/
    time_t time;        /*录制的时间*/
    char *fileName;     /*录制文件名*/
    char *localPath;    /*录制文件本地路径*/
    char *extra;        /*详细信息*/
    int32_t nums;       /*录制时间拆分的次数*/

}avRecordInfo_t;


typedef struct
{
    int32_t timerId;  /*定时器ID*/
    bool_t isRunning; /*定时器是否正在运行*/
    avRecordInfo_t info;
    
}avRecordContext_t;

typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    
}avRecordInputChangeEvent_t;

/**
 * @brief 输出口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输出口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    int32_t mode;    /*输出口的模式*/
}avRecordOutputChangeEvent_t;

/**
 * @brief 关键字识别上报给应用层的数据定义
 */
typedef struct
{
    avRecordKeywordAlertType_e keywordAlertType;
}avRecordKeywordEvent_t;

/**
 * @brief 通话的相关信息
 */
typedef struct
{
    cfmCallState_e state;
    int32_t chan;
}avRecordCallInfo_t;

/**
 * @brief 配置变更信息
 */
typedef struct
{
    bool_t avRecordEnableChanged;  /*AV录制功能是否启用状态发生变化*/
    bool_t avRecordServerChanged; /*AV录制服务器配置是否发生变化*/
    bool_t avRecordFormatChanged; /*AV录制文件格式是否发生变化*/
    bool_t avRecordSaveTypeChanged; /*AV录制保存类型是否发生变化*/
    
}avRecordConfigChangeInfo_t;

/**
 * @brief avRecord接收事件的参数定义 
 */
typedef struct
{
    avRecordEventType_e event;   /*avRecord收到的事件类型*/

    union
    {     
        avRecordInputChangeEvent_t inputChanged;   /*输入口状态变化*/
        avRecordOutputChangeEvent_t outputChanged;  /*输出口状态变化*/
        avRecordKeywordEvent_t keywordReceived; /*关键字识别*/
        avRecordCallInfo_t callChanged;   /*通话状态发生变化*/
        avRecordConfigChangeInfo_t configChanged; /*配置变更*/
    }u;
    
}avRecordMsg_t;

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t avRecordMsgSend(avRecordMsg_t *msg);

/**
 * @brief 处理音视频录制配置变更请求。
 *
 * 该函数接收一个配置变更信息结构体，将其封装为消息并发送给音视频录制模块。
 * 主要用于通知录制模块配置的变更情况（如启用状态、保存类型或服务器地址的变更）。
 *
 * @param changeInfo 指向配置变更信息的指针，包含变更的具体内容。
 *                   - avRecordEnableChanged: 录制启用状态是否变更。
 *                   - avRecordSaveTypeChanged: 录制保存类型是否变更。
 *                   - avRecordServerChanged: 录制服务器地址是否变更。
 *
 * @return 返回操作状态：
 *         - OK: 操作成功完成。
 *         - ERROR: 参数无效（changeInfo为NULL）。
 */
status_t avRecordConfigChange(avRecordConfigChangeInfo_t *changeInfo);

/**
 * 获取当前音视频记录的文件名。
 *
 * @return 返回指向文件名字符串的指针，该字符串存储在全局上下文 `gAvRecordContext` 中。
 */
char* avRecordGetFileName();

/**
 * 将枚举类型 `avRecordKeywordAlertType_e` 转换为对应的字符串表示。
 *
 * @param keyword 输入的枚举值，表示特定的警报类型。
 * @return 返回与枚举值对应的字符串，如果枚举值无效，则返回 "invalid keyword"。
 *
 * @note 支持的枚举值及其对应的字符串：
 * - AV_RECORD_KEYWORD_ALERT_REPORT: "report"
 * - AV_RECORD_KEYWORD_ALERT_HELP: "help"
 * - AV_RECORD_KEYWORD_ALERT_FIRE: "fire"
 * - AV_RECORD_KEYWORD_ALERT_DONT_HIT_ME: "dontHitMe"
 * - AV_RECORD_KEYWORD_ALERT_FIGHT: "fight"
 * - AV_RECORD_KEYWORD_ALERT_ATTACK: "attack"
 * - AV_RECORD_KEYWORD_ALERT_ROBBERY: "robbery"
 * - AV_RECORD_KEYWORD_ALERT_NONE: "none"
 */
char *avRecordKeywordAlertTypeToString(avRecordKeywordAlertType_e keyword);

/**
 * @brief 将通话状态枚举转换为对应的字符串描述。
 *
 * 该函数用于将通话状态枚举值（cfmCallState_e）转换为易于理解的字符串描述。
 * 适用于日志记录、调试或其他需要显示通话状态的场景。
 *
 * @param state 通话状态枚举值。
 * @return 返回与状态对应的字符串描述。如果状态未知，则返回 "unknown state"。
 */
char *avRecordCallInfoToString(cfmCallState_e state);

/**
 * @brief 初始化AV录制工具模块。
 *
 * 该函数用于初始化AV录制工具模块，清空注册回调结构体并记录初始化日志。
 *
 * @return status_t 返回操作状态，成功时返回OK。
 */
status_t avRecordUtilsInit();

/**
 * @brief 标记系统已启动状态
 *
 * 此函数用于设置全局变量 `gSystemIsStarted` 为 `TRUE`，表示系统已成功启动。
 *
 * @return status_t 返回状态码 `OK`，表示操作成功。
 */
status_t avRecordSystemStartedProcess();

#ifdef __cplusplus
}
#endif

#endif