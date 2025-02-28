/**
 * @file mqttApi.h
 *
 * @brief mqtt 模块提供给外界的接口
 *
 * @author ying.chen 2023-3-13
 */

#ifndef _MQTT_API_H
#define _MQTT_API_H

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "pfmCallLog.h"
#include "egsDbApi.h"
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 自定义topic 收到的消息后上报此 event，参数是 mqttLogsInfo_t
 */
#define MQTT_EVENT_NORMAL_MESSAGE    "MQTT_EVENT_NORMAL_MESSAGE"
#define MQTT_EVENT_ALARM_MESSAGE     "MQTT_EVENT_ALARM_MESSAGE"
#define MQTT_EVENT_RESET_MESSAGE     "MQTT_EVENT_RESET_MESSAGE"

#define MQTT_RESET_INPUT    "MQTT_RESET_INPUT"

// #define MQTT_WEB_TOPIC_ENABLE

#define MQTT_FV_DOOR_MAX    2

#define MQTT_NUMBER_LEN     32
#define MQTT_REFID_LEN      64
#define MQTT_TIME_LEN       128
#define MQTT_EXTRA_LEN      128

#define MQTT_OWNER_LEN      32

#define MQTT_MSG_ID_LEN      64

#define MQTT_BUFFER_SIZE_16      16
#define MQTT_BUFFER_SIZE_32      32
#define MQTT_BUFFER_SIZE_64      64
#define MQTT_BUFFER_SIZE_128     128

typedef enum
{
    MQTT_RESULT_FAIL = 0, 
    MQTT_RESULT_SUCCESS,
}mqttResult_e;

typedef enum
{
    MQTT_REASON_NONE = 0, 
}mqttReason_e;

typedef struct
{
    mqttResult_e result[MQTT_FV_DOOR_MAX];
    mqttReason_e reason[MQTT_FV_DOOR_MAX];
}mqttDoorCtrlResultInfo_t;

typedef enum
{
    MQTT_DOOR_CLOSE = 0, 
    MQTT_DOOR_OPEN,
}mqttDoorAction_e;

typedef enum
{
    MQTT_PWD_LOCAL = 0, 
    MQTT_PWD_REMOTE,
    MQTT_PWD_BOTH,
}mqttPwdType_e;

typedef enum
{
    MQTT_CARD_NORMAL = 0, 
    MQTT_CARD_ADD,
    MQTT_CARD_DEL,
}mqttCardType_e;

typedef enum
{
    MQTT_LIST_DISABLE = 0,
    MQTT_LIST_ENABLE,
    MQTT_LIST_PERIOD,
}mqttListStatus_e;

typedef enum
{
    MQTT_LIST_INVALID = -1,
    MQTT_LIST_SET = 0,
    MQTT_LIST_DEL,
    MQTT_LIST_MODIFY,
}mqttListAction_e;

typedef enum
{
    MQTT_DATA_TYPE = 0,
    MQTT_DATA_TYPE_PART = 1, /*增量*/
    MQTT_DATA_TYPE_ALL = 2,  /*全量*/
}mqttListDataType_e;

typedef enum
{
    MQTT_LIST_INFO_INVALID = 0,
    MQTT_LIST_INFO_CARD,
    MQTT_LIST_INFO_PWD,
    MQTT_LIST_INFO_FACE,
    MQTT_LIST_INFO_QR_CODE,
    MQTT_LIST_INFO_BLUETOOTH,
}mqttListInfoType_e;

typedef struct
{
    char user[MQTT_BUFFER_SIZE_64];
    int32_t num;
    int32_t index[MQTT_FV_DOOR_MAX];
    mqttDoorAction_e action[MQTT_FV_DOOR_MAX];
}mqttDoorCtrlInfo_t;

typedef enum
{
    MQTT_OPEN_TYPE_LOCALPWD = 0, /*本地密码*/
    MQTT_OPEN_TYPE_REMOTEPWD,    /*远程密码*/
    MQTT_OPEN_TYPE_CARD,         /*读卡器*/
    MQTT_OPEN_TYPE_ACTIVE_URI,   /*active URI*/
    MQTT_OPEN_TYPE_TR069,        /*tr069*/
    MQTT_OPEN_TYPE_WEB,          /*web*/
    
    MQTT_OPEN_TYPE_INDOOR,       /*室内开门*/
    MQTT_OPEN_TYPE_TIMEOUT,      /*超时*/
    MQTT_OPEN_TYPE_FACE,         /*人脸*/

    /*output*/
    MQTT_OPEN_TYPE_INPUT,        /*输入口*/
    MQTT_OPEN_TYPE_SMS,          /*短消息*/
    
    MQTT_OPEN_TYPE_CALL_STATE,   /*通话状态*/
    MQTT_OPEN_TYPE_DSS,          /*dss key*/
    MQTT_OPEN_TYPE_HTTP_API,     /*push xml*/
    MQTT_OPEN_TYPE_TIME_PLAN,    /*定时*/
    
    MQTT_OPEN_TYPE_QR_CODE,      /*二维码*/
    MQTT_OPEN_TYPE_ONVIF,        /*onvif*/
    MQTT_OPEN_TYPE_MQTT,         /*mqtt*/
    MQTT_OPEN_TYPE_BLUETOOTH,         /*蓝牙*/
}mqttOpenType_e;

typedef enum
{
    MQTT_OPEN_REASON_NONE = 0,
        
    MQTT_OPEN_REASON_PWD_ERROR,      /*密码错误*/
    MQTT_OPEN_REASON_CARD_ERROR,     /*卡号错误*/
    MQTT_OPEN_REASON_FACE_ERROR,     /*人脸错误*/
    MQTT_OPEN_REASON_IDENTIFY_ERROR, /*身份证错误*/
    MQTT_OPEN_REASON_TIME_FAIL,      /*时间段错误*/
    
    MQTT_OPEN_REASON_TEMP_FAIL,      /*温度错误*/
    MQTT_OPEN_REASON_DISABLE,        /*条目被关闭*/
    MQTT_OPEN_REASON_QR_CODE_FAIL,   /*二维码错误*/
    MQTT_OPEN_REASON_HEALTH_CODE_YELLOW, /*健康码异常(黄码)*/
    MQTT_OPEN_REASON_HEALTH_CODE_RED,    /*健康码异常(红码)*/
    
    MQTT_OPEN_REASON_HEALTH_CODE_GRAY,   /*健康码异常(灰码)*/
    MQTT_OPEN_REASON_MASK_FAIL,          /*未带口罩*/
    MQTT_OPEN_REASON_NUCLEIC_ACID_POSITIVE,   /*核酸异常(阳性)*/
    MQTT_OPEN_REASON_NUCLEIC_ACID_INVALID,    /*核酸无效*/
    MQTT_OPEN_REASON_ANTIGEN_POSITIVE,        /*抗原异常(阳性)*/
    MQTT_OPEN_REASON_ANTIGEN_INVALID,         /*抗原结果未知*/
    MQTT_OPEN_REASON_VERIFICATION_FAIL,       /*核验异常*/
    MQTT_OPEN_REASON_CHECK_IDCARD_TIMEOUT,    /*人证核验超时*/
    MQTT_OPEN_REASON_CHECK_HEALTH_CODE_TIMEOUT,    /*健康码超时*/
    MQTT_OPEN_REASON_HEALTH_CODE_INQUIRE_FAIL,    /*健康码查询失败*/
}mqttOpenReason_e;


typedef struct
{
    int32_t relay;
    mqttResult_e result;
    char name[NAME_LEN_MAX];
    char deviceName[NAME_LEN_MAX];
    mqttOpenType_e type;
    char extra[MQTT_EXTRA_LEN];
    mqttOpenReason_e reason;
    time_t time;
}mqttOpenlogInfo_t;

typedef struct
{
    mqttDoorCtrlInfo_t ctrlInfo;
    mqttDoorCtrlResultInfo_t resultInfo;
}mqttEventDoorCtrlInfo_t;

typedef enum
{
    MQTT_TIMES_NONE = 0, 
    MQTT_TIMES_NO_REPET, 
    MQTT_TIMES_DAILY,
    MQTT_TIMES_WEEKLY,
    MQTT_TIMES_MONTHLY,
}mqttTimesType_e;

typedef struct
{
    mqttListAction_e action;
    mqttTimesType_e type;
    char name[NAME_LEN_MAX];
    char data[MQTT_TIME_LEN];
    char sTime[MQTT_TIME_LEN];
    char eTime[MQTT_TIME_LEN];
    char refid[MQTT_REFID_LEN];
}mqttTimesInfo_t;

typedef enum
{
    MQTT_AlARM_REPORT_TYPE_CUSTOM = 0,
    MQTT_AlARM_REPORT_TYPE_TAMPER,
    MQTT_AlARM_REPORT_TYPE_MOTION_DETECTION,
    MQTT_AlARM_REPORT_TYPE_MAX,
}mqttAlarmReportType_e;

typedef struct
{
    mqttAlarmReportType_e type;
    int32_t index;
    char desc[64];
    time_t alarmTime;
}mqttAlarmReportInfo_t;

typedef enum 
{
	MQTT_RINO_CHANNEL_JOIN_ERROR = 0,//hold一小时以后在加入需要重新获取token，待后续扩展
    MQTT_RINO_CHANNEL_REFRESH,
    MQTT_RINO_CALL_CHANNEL_CREATE,
    MQTT_RINO_MONITOR_CHANNEL_CREATE,
    MQTT_RINO_CHANNEL_UNBOUND,
}mqttChannelNameType_e;

typedef struct
{
    bool_t rejoin;
    int32_t connectId;
    int32_t aid;
    char channelName[DISPLAY_NAME_LEN_MAX];
    char remoteNumber[16];
    mqttChannelNameType_e type;
}mqttTokenGetInfo_t;

typedef enum
{
    MQTT_SIP_NO_REGISTER = -1,
    MQTT_SIP_REGISTER = 0,
}mqttSipRegisterType_e;

typedef struct
{
    char mac[MQTT_BUFFER_SIZE_16];
    char name[MQTT_BUFFER_SIZE_64];
    char ip[MQTT_BUFFER_SIZE_16];
    char username[MQTT_BUFFER_SIZE_32];
    char password[MQTT_BUFFER_SIZE_64];
}mqttBaseInfoChangeInfo_t;

/**
 * @brief 呼叫优先级
*/
typedef enum
{
    MQTT_CALL_MODE_CLOUD = 1,
    MQTT_CALL_MODE_LOCAL,
}mqttCallMode_e;

typedef status_t (*alarmHandleResetCb)(int32_t index);
typedef status_t (*tamperHandleResetCb)();
typedef status_t (*inputalarmHandleResetCb)(int32_t index, char *code);


/*******************回调接口，函数指针声明**********************************/
typedef status_t (*mqttEgsProfileGetIdCb)(char* refId);
typedef status_t (*mqttEgsProfileDelByIdCb)(int32_t id);
typedef status_t (*mqttEgsProfileSetByIdCb)(egsProfileInfo_t *info, int32_t id);
typedef status_t (*mqttEgsProfileaAddCb)(egsProfileInfo_t *info);

typedef status_t (*mqttEgsSummaryGetIdCb)(char* refId);
typedef status_t (*mqttEgsSummarySetByIdCb)(egsSummaryInfo_t *info, int32_t id);
typedef status_t (*mqttEgsSummaryDelByIdCb)(int32_t id);
typedef status_t (*mqttEgsSummaryAddCb)(egsSummaryInfo_t *info);
typedef status_t (*mqttEgsSummaryDelWithConditionsCb)(deleteCondition_t info);

typedef status_t (*mqttEgsBluetoothGetByIdCb)(char *bluetoothUsrId, egsSummaryInfo_t *cardInfo, int32_t exceptId);
typedef status_t (*mqttEgsFacePicRemoveCb)(int32_t id);
typedef status_t (*mqttEgsFacePicSaveCb)(char *faceData,int32_t faceDataLen,char *picturePath);

typedef struct
{
    mqttEgsProfileGetIdCb onEgsProfileGetIDByRefId;
    mqttEgsProfileDelByIdCb onEgsProfileInfoDelById;
    mqttEgsProfileSetByIdCb onEgsProfileInfoSetById;
    mqttEgsProfileaAddCb onEgsProfileInfoAdd;
    
    mqttEgsSummaryGetIdCb onEgsSummaryGetIDByRefId;
    mqttEgsSummarySetByIdCb onEgsSummaryInfoSetById;
    mqttEgsSummaryDelByIdCb onEgsSummaryInfoDelById;
    mqttEgsSummaryAddCb onEgsSummaryInfoAdd;
    mqttEgsSummaryDelWithConditionsCb onEgsSummaryInfoDelWithConditions;

    mqttEgsBluetoothGetByIdCb onEgsBluetoothInfoGetById;
    mqttEgsFacePicRemoveCb onEgsFacePicRemove;
    mqttEgsFacePicSaveCb onEgsFacePictureSave;
        
}mqttCbRegistry_t;

typedef status_t (*mqttDeviceManageHandleCb)(ulist_t *infoList,mqttListAction_e action);
typedef status_t (*mqttGroupCalleHandleCb)(ulist_t *infoList,mqttListAction_e action);
typedef status_t (*mqttCallModeSetCb)(mqttCallMode_e mode);
typedef status_t (*mqttBaseInfoChangeHandleCb)(mqttBaseInfoChangeInfo_t *info);

/**
 * @brief 服务器下发的数据处理回调结构体
 */
typedef struct
{
    mqttDeviceManageHandleCb onMqttDeviceManageHandleCb;
    mqttGroupCalleHandleCb onMqttGroupCalleHandleCb;
    mqttCallModeSetCb onMqttCallModeSetCb;
    mqttBaseInfoChangeHandleCb onMqttBaseInfoChangeHandleCb;
}mqttInfoHandleCbRegistry_t;

status_t mqttSaveEgsFacePic(char *faceData,int32_t faceDataLen,char *picturePath);
status_t mqttRemoveEgsFacePic(int32_t id) ;
status_t mqttGetEgsBluetoothById(char *bluetoothUsrId, egsSummaryInfo_t *cardInfo, int32_t exceptId);
status_t mqttDelEgsSummaryWithConditions(deleteCondition_t info);
status_t mqttAddEgsSummary(egsSummaryInfo_t *info);
status_t mqttDelEgsSummaryById(int32_t id);
status_t mqttSetEgsSummaryById(egsSummaryInfo_t *info, int32_t id);
status_t mqttGetEgsSummaryIdByRefId(char* refId);
status_t mqttAddEgsProfile(egsProfileInfo_t *info);
status_t mqttSetEgsProfileById(egsProfileInfo_t *info, int32_t id);
status_t mqttDelEgsProfileById(int32_t id);
status_t mqttGetEgsProfileIdByRefId(char* refId);

/**
 * @brief 是否设置ipcamera list
 * @param flag 是否使能
 * @return OK/ERROR 成功/失败
 */
status_t mqttFanvilIpcameraListEnableSet(bool_t flag);

/**
 * @brief egs注册回调给mqtt，mqtt后续的请求通过此回调通知产品执行特定指令
 * @param cb egs处理mqtt指令的回调函数
 * @return OK/ERROR 成功/失败
 */
int32_t mqttSetEgsCbRegister(mqttCbRegistry_t *mqttCbRegistry);

/**
* @brief 获取当前mqtt 是否启用报警铃声
* @param 
* @return TRUE or FALSE
*/
bool_t mqttAlarmRingStateGet();

/**
* @brief 停止报警铃声
* @param 
* @return OK or ERROR
*/
status_t mqttAlarmRingStop();

/**
* @brief 输入口报警复位回调函数注册接口
*/
status_t alarmHandleResetCbRegister(alarmHandleResetCb cb);

/**
* @brief 防拆复位回调函数注册接口
*/
status_t tamperHandleResetCbRegister(tamperHandleResetCb cb);

/**
* @brief 布防延迟报警回调函数注册接口，用于延迟时间内取消上报动作
*/
status_t inputAlarmHandleResetCbRegister(inputalarmHandleResetCb cb);

/**
* @brief 向云端申请加入声网通道的token
*/
status_t mqttClientTokenGetSend(mqttTokenGetInfo_t *tokenGetInfo);

/**
* @brief 向服务器申请rino三元组信息
*/
status_t mqttClientRinoInfoGetSend();

/**
* @brief 向服务器发送通话记录
*/
status_t mqttCalllogSend(pfmCallLogInfo_t *callLog);

/**
* @brief 发送 public 到服务器
* @param 
* @return OK or ERROR
*/
status_t mqttTopicSend(int32_t qos, char *topicFilter, char *payload);

/**
* @brief 发送 开门日志 到服务器
* @param 开门日志信息
* @return OK or ERROR
*/
status_t mqttOpenlogSend(mqttOpenlogInfo_t *openInfo);

/**
* @brief 发送 安防报警信息 到服务器
* @param 安防报警信息
* @return OK or ERROR
*/
status_t mqttClientAlarmReportSend(mqttAlarmReportInfo_t *alarmReportInfo);

/**
* @brief 发送 安防报警复位信息 到服务器
* @param 安防报警信息
* @return OK or ERROR
*/
status_t mqttClientAlarmResetSend(mqttAlarmReportInfo_t *alarmReportInfo);

/**
* @brief 发送 通道改变信息 到APP(服务器帮忙转发)
* @param 安防报警信息
* @return OK or ERROR
*/
status_t mqttClientChannelChangeSend(char *app, char *channelName);

/**
* @brief 获取mqtt状态来通知sip是否注册成功
* @param 
* @return 注册状态
*/
mqttSipRegisterType_e mqttSipRegGet();

/**
* @brief 云端数据处理回调注册
* @param infoHandle 回调接口
* @return OK/ERROR
*/
status_t mqttInfoHandleCbRegistry(mqttInfoHandleCbRegistry_t *infoHandle);

/**
* @brief 设备基本信息改变上报服务器
* @param baseInfo 设备基本信息
* @return OK/ERROR
*/
status_t mqttClientBaseInfoChangeSend(mqttBaseInfoChangeInfo_t *baseInfo);

/**
* @brief 模块初始化
* @param 
* @return OK or ERROR
*/
status_t mqttClientMoudleInit(int32_t listenPort);

/**
* @brief 模块反初始化
* @param 
* @return OK or ERROR
*/
status_t mqttClientMoudleUninit();

#ifdef __cplusplus
}
#endif

#endif


