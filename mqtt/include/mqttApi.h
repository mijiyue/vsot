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
// #include "RinoLink_API.h"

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
#define MQTT_RELAY_OUTPUT_MAX    2

#define MQTT_NUMBER_LEN     32
#define MQTT_REFID_LEN      64
#define MQTT_IPC_CAMERA_URL_MAX     128
#define MQTT_TIME_LEN       128
#define MQTT_EXTRA_LEN      128

#define MQTT_OWNER_LEN      32

#define MQTT_MSG_ID_LEN      64

#define MQTT_BUFFER_SIZE_16      16
#define MQTT_BUFFER_SIZE_32      32
#define MQTT_BUFFER_SIZE_64      64
#define MQTT_BUFFER_SIZE_128     128

#define MQTT_EGS_DOORS_MAX_NUM   2

#define MAX_TOKEN_LENGTH 512

#define MQTT_PID_LEN      16
#define MQTT_UUID_LEN     32
#define MQTT_SECRET_LEN   128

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
    MQTT_DOOR_OPEN_ALWAYS,
}mqttDoorAction_e;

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
    MQTT_TIMES_LEASE,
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

typedef struct {

	unsigned char 		pid[MQTT_PID_LEN];
	unsigned char 		uuid[MQTT_UUID_LEN];
	unsigned char  		secret[MQTT_SECRET_LEN];
} mqttRinolink_SnParam_t;

typedef struct
{
    char mac[MQTT_BUFFER_SIZE_16];
    char name[MQTT_BUFFER_SIZE_64];
    char ip[MQTT_BUFFER_SIZE_16];
    int port;
    char username[MQTT_BUFFER_SIZE_32];
    char password[MQTT_BUFFER_SIZE_64];
    char doorUsername[MQTT_BUFFER_SIZE_32];
    char doorPassword[MQTT_BUFFER_SIZE_64];
    char bluetoothMac[MAC_LEN_MAX];
}mqttBaseInfoChangeInfo_t;

/**
 * @brief 呼叫优先级
*/
typedef enum
{
    MQTT_CALL_MODE_CLOUD = 1,
    MQTT_CALL_MODE_LOCAL,
}mqttCallMode_e;
typedef struct
{
    char channelName[64];
    char remoteNumber[16];
    int32_t uid;
    bool_t rejoin;
    int32_t connectId;
    mqttChannelNameType_e type;
}mqttFvRinoLinkTokenGetInfo_t;

typedef struct
{
    mqttFvRinoLinkTokenGetInfo_t tokenGetInfo;
    int32_t timeout;
    char tokenStr[MAX_TOKEN_LENGTH];
}mqttFvRinoLinkTokenAckInfo_t;

typedef status_t (*alarmHandleResetCb)(int32_t index);
typedef status_t (*tamperHandleResetCb)();
typedef status_t (*inputalarmHandleResetCb)(int32_t index);
typedef status_t (*frpStatusHandleCb)(char* config);
typedef int32_t (*mqttOutputStatusGetCb)(int32_t relayNo);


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
typedef status_t (*mqttBluetoothMacGetCb)(char *mac, int32_t bufLen);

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
typedef status_t (*mqttLiftControlHandleCb)(ulist_t *info);
typedef status_t (*mqttIpcCameraHandleCb)(ulist_t *infoList, mqttListAction_e action);

/**
 * @brief 服务器下发的数据处理回调结构体
 */
typedef struct
{
    mqttDeviceManageHandleCb onMqttDeviceManageHandleCb;
    mqttGroupCalleHandleCb onMqttGroupCalleHandleCb;
    mqttGroupCalleHandleCb onMqttFcmsGroupCallRuleHandleCb;
    mqttCallModeSetCb onMqttCallModeSetCb;
    mqttBaseInfoChangeHandleCb onMqttBaseInfoChangeHandleCb;
    mqttLiftControlHandleCb onMqttLiftControlHandleCb;
    mqttIpcCameraHandleCb onMqttIpcCameraHandleCb;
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
 * @brief 产品层注册：获取本机蓝牙 MAC。
 * @param cb 实现函数；
 * @return OK/ERROR
 */
int32_t mqttBluetoothMacGetCbRegister(mqttBluetoothMacGetCb cb);

/**
 * @brief 取本机蓝牙 MAC
 */
status_t mqttGetEgsDeviceBluetoothMac(char *mac, int32_t bufLen);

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
* @brief frpc回调函数注册接口
*/
status_t frpStatusCbRegister(frpStatusHandleCb cb);

/**
* @brief 输出口状态查询回调函数注册接口
* @param cb 回调函数
* @return OK or ERROR
*/
status_t mqttOutputStatusGetCbRegister(mqttOutputStatusGetCb cb);

/**
* @brief 获取输出口状态（通过回调，不直接依赖 security 模块）
* @param relayNo 输出口编号，从1开始
* @return 1=打开 0=关闭或无效
*/
int32_t mqttOutputStatusGet(int32_t relayNo);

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
 * @brief 释放 FCMS 群呼规则 MQTT 解析生成的 blockList（含各 block 内联系人子链表）
 * @param blockList uListInit 创建的外层链表，可为 NULL
 */
void mqttGroupCallRuleListFree(ulist_t *blockList);

/**
* @brief 设备基本信息改变上报服务器
* @param baseInfo 设备基本信息
* @return OK/ERROR
*/
status_t mqttClientBaseInfoChangeSend(mqttBaseInfoChangeInfo_t *baseInfo);

/**
* @brief 布防模式改变上报服务器
* @param mode 布防模式
* @return OK/ERROR
*/
status_t mqttClientAlarmZoneChangeSend(int32_t mode);

/**
* @brief 模块初始化
* @param 
* @return OK or ERROR
*/
status_t mqttClientMoudleInit();

/**
* @brief 模块反初始化
* @param 
* @return OK or ERROR
*/
status_t mqttClientMoudleUninit();


typedef status_t (*fvRinoLinkStartCb)(mqttRinolink_SnParam_t  *, char *);
typedef int32_t  (*fvRinoLinkAidGetCb)(void);
typedef status_t (*fvRinoLinkTokenSetCb)(mqttFvRinoLinkTokenAckInfo_t*);
typedef status_t (*fvRinoLinkUidSetCb)(int);
typedef mqttSipRegisterType_e (*fvRinoLinkSipRegGetCb)(void);
typedef status_t (*fvRinoLinkRecvSipPreviewCb)(char *);
typedef bool_t   (*fvRinoLinkCallChannelHaveCheckCb)(char *);
typedef status_t (*fvRinoLinkChannelBoundCb)(char *, char *, bool_t);
typedef status_t (*fvRinoLinkChannelUseUnboundCb)(char *);
typedef char *   (*fvRinoLinkChannelNameGetCb)(char *);
typedef bool_t   (*fvRinoLinkCallIdExistCheckCb)(char *number, char *callId);

typedef struct 
{
    fvRinoLinkStartCb onFvRinoLinkStartCb;
    fvRinoLinkAidGetCb onFvRinoLinkAidGetCb;
    fvRinoLinkTokenSetCb onFvRinoLinkTokenSetCb;
    fvRinoLinkUidSetCb onFvRinoLinkUidSetCb;
    fvRinoLinkSipRegGetCb onFvRinoLinkSipRegGetCb;
    fvRinoLinkRecvSipPreviewCb onFvRinoLinkRecvSipPreviewCb;
    fvRinoLinkCallChannelHaveCheckCb onFvRinoLinkCallChannelHaveCheckCb;
    fvRinoLinkChannelBoundCb onFvRinoLinkChannelBoundCb;
    fvRinoLinkChannelUseUnboundCb onFvRinoLinkChannelUseUnboundCb;
    fvRinoLinkChannelNameGetCb onFvRinoLinkChannelNameGetCb;
    fvRinoLinkCallIdExistCheckCb onFvRinoLinkCallIdExistCheckCb;
} fvRinoLinkCbRegistry_t;

extern fvRinoLinkCbRegistry_t gFvRinoLinkCallbacks;

void regFvRinoLinkStartCb(fvRinoLinkStartCb callback);
void regFvRinoLinkAidGetCb(fvRinoLinkAidGetCb callback);
void regFvRinoLinkTokenSetCb(fvRinoLinkTokenSetCb callback); 
void regFvRinoLinkUidSetCb(fvRinoLinkUidSetCb callback);
void regFvRinoLinkSipRegGetCb(fvRinoLinkSipRegGetCb callback);
void regFvRinoLinkRecvSipPreviewCb(fvRinoLinkRecvSipPreviewCb callback);
void regFvRinoLinkCallChannelHaveCheckCb(fvRinoLinkCallChannelHaveCheckCb callback);
void regFvRinoLinkChannelBoundCb(fvRinoLinkChannelBoundCb callback);
void regFvRinoLinkChannelUseUnboundCb(fvRinoLinkChannelUseUnboundCb callback);
void regFvRinoLinkChannelNameGetCb(fvRinoLinkChannelNameGetCb callback);
void regFvRinoLinkCallIdExistCheckCb(fvRinoLinkCallIdExistCheckCb callback);

#ifdef __cplusplus
}
#endif

#endif


