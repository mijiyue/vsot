/**
 * @file mqttFanvil.h
 *
 * @brief mqtt fanvil 模块内部接口数据定义
 *
 * @author ying.chen 2023-3-13
 */

#ifndef _MQTT_FANVIL_H
#define _MQTT_FANVIL_H

#include "coreBaseTypes.h"
#include "mqttclient.h"
#include "mqttApi.h"
#include "lb.h"
#include "mqttMain.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_FANVIL_TITLE_LEN_MAX   64
#define MQTT_FANVIL_CONTENT_LEN_MAX   512

typedef enum
{
    MQTT_FV_MSG_TYPE_NONE = 0,         
    MQTT_FV_MSG_TYPE_DOOR_ACTION,
    MQTT_FV_MSG_TYPE_REBOOT,
    MQTT_FV_MSG_TYPE_RESET,
    MQTT_FV_MSG_TYPE_OTA,

    MQTT_FV_MSG_TYPE_TIMES_SET,
    MQTT_FV_MSG_TYPE_EGS_SET,
    MQTT_FV_MSG_TYPE_EGS_CSV_SET,
    MQTT_FV_MSG_TYPE_BLUETOOTH_SET,

    MQTT_FV_MSG_TYPE_CFG,

    MQTT_FV_MSG_TYPE_SCREENSHOT,
    MQTT_FV_MSG_TYPE_UPLOAD_CFG,
    MQTT_FV_MSG_TYPE_GET_INFO,
    MQTT_FV_MSG_TYPE_PING_START,
    MQTT_FV_MSG_TYPE_PING_STOP,
    MQTT_FV_MSG_TYPE_TRACEROUTE_START,
    MQTT_FV_MSG_TYPE_TRACEROUTE_STOP,
    MQTT_FV_MSG_TYPE_PCAP_START,
    MQTT_FV_MSG_TYPE_PCAP_STOP,
    MQTT_FV_MSG_TYPE_LOG_START,
    MQTT_FV_MSG_TYPE_LOG_STOP,
    MQTT_FV_MSG_TYPE_MSG_PUSH,

    MQTT_FV_MSG_TYPE_DEVICE_MANAGE_ADD,
    MQTT_FV_MSG_TYPE_DEVICE_MANAGE_DELETE,
    MQTT_FV_MSG_TYPE_DEVICE_MANAGE_MODIFY,
    MQTT_FV_MSG_TYPE_ALARM_HANDLE,
    MQTT_FV_MSG_TYPE_INFORM_ACK,
    MQTT_FV_MSG_TYPE_TOKEN_ACK,
    MQTT_FV_MSG_TYPE_GROUP_CALL_RULE,
    MQTT_FV_MSG_TYPE_GROUP_CONTACTS,
    MQTT_FV_MSG_TYPE_RINO_INFO_ACK,
    MQTT_FV_MSG_TYPE_APP_ONLINE,
    MQTT_FV_MSG_TYPE_INFO_CHANGE_NOTIFY,
    MQTT_FV_MSG_TYPE_CALL_MODE_NOTIFY,
    MQTT_FV_MSG_TYPE_CALL_SEQUENCE_NOTIFY,
    MQTT_FV_MSG_TYPE_ALARM_ZONE_SET,
    
    MQTT_FV_MSG_TYPE_FRP_START,
    
    MQTT_FV_MSG_TYPE_LIFT_CONTROL_CONFIG,
    MQTT_FV_MSG_TYPE_PUBLIC_EGS_ADD,
    MQTT_FV_MSG_TYPE_PUBLIC_EGS_DELETE,
    MQTT_FV_MSG_TYPE_DOOR_OPEN_TYPE,
    MQTT_FV_MSG_TYPE_IPC_CAMERA_SET,
    MQTT_FV_MSG_TYPE_RELAY_SET,
    MQTT_FV_MSG_TYPE_RELAY_GET,
    MQTT_FV_MSG_TYPE_MAX,
}mqttFvMsgType_e;

typedef enum 
{
    MQTT_CLIENT_NOT_CONFIG = 0,
    MQTT_CLIENT_DISCONNECT,
    MQTT_CLIENT_CONNECT,
}mqttClientStatus_e;

/**
 * @brief 设备类型
*/
typedef enum
{
    DEVICE_CLIENT_INDOORS = 1,
    DEVICE_CLIENT_DOOR_PHONE,
    //暂定话机 = 3
    DEVICE_CLIENT_APP = 4,
    DEVICE_CLIENT_MANAGEMENT_MACHINE = 5
}mqttClientDeviceType_e;

typedef enum
{
    APP_CLIEN_NORMAL_USER = 1,
    APP_CLIEN_PROPERTY_MANAGER = 2,
}mqttClientAppType_e;

typedef struct
{
    char url[URL_LEN_MAX];
}mqttOtaInfo_t;

typedef struct
{
    char url[URL_LEN_MAX];
    char username[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
    char dataStr[URL_LEN_MAX];      //目的主机、log level、文件类型
    int times;                      //次数、持续时间
}mqttDiagInfo_t;

typedef struct
{
    mqttAlarmReportType_e type;
    int32_t index;
}mqttAlarmHandleInfo_t;

typedef struct
{
    int id;
    char content[MQTT_FANVIL_CONTENT_LEN_MAX];
    char createTime[64];
    char title[MQTT_FANVIL_TITLE_LEN_MAX];
}mqttNotifyInfo_t;

typedef struct
{
    char sipNumber[MQTT_NUMBER_LEN];
    char ip[MQTT_BUFFER_SIZE_16];
    char mac[MQTT_BUFFER_SIZE_16];
    mqttClientDeviceType_e type;
}mqttGroupMemberInfo_t;

typedef struct
{
    int  egsDoorNo;
    char egsDoorName[MQTT_BUFFER_SIZE_64];
    char egsDoorDtmf[MQTT_BUFFER_SIZE_64];
}egsDoorInfo_t;

typedef struct
{
    char nameOld[NAME_LEN_MAX];
    char name[NAME_LEN_MAX];
    char mac[MQTT_BUFFER_SIZE_16];
    mqttClientDeviceType_e type;
    char sipNumber[MQTT_NUMBER_LEN];
    char username[MQTT_BUFFER_SIZE_32];
    char password[MQTT_BUFFER_SIZE_64];
    char ip[MQTT_BUFFER_SIZE_16];
    ulist_t *groupMemberList;
    char doorUsername[MQTT_BUFFER_SIZE_32];
    char doorPassword[MQTT_BUFFER_SIZE_64];
    egsDoorInfo_t egsDoors[MQTT_EGS_DOORS_MAX_NUM];
    mqttClientAppType_e appType;
    char bluetoothMac[MAC_LEN_MAX]; /* 与 pnpMqttDeviceManagerInfo_t 布局对齐 */
    bool_t isPublicEgs;
    int32_t allowMonitorDevice;     /* 0=不允许终端用户监控, 1=允许 */
}mqttDeviceManagerInfo_t;

typedef struct
{
    char mac[MQTT_BUFFER_SIZE_32];
    char serverIp[MQTT_BUFFER_SIZE_32];
    int32_t serverPort;
    int32_t liftEnable;
    char userName[MQTT_BUFFER_SIZE_64];
    char passwd[MQTT_BUFFER_SIZE_64];
} mqttDoorphoneLiftItem_t;

typedef struct
{
    char mac[MQTT_BUFFER_SIZE_32];
    char serverIp[MQTT_BUFFER_SIZE_32];
    char lable[MQTT_BUFFER_SIZE_64];
    int32_t serverPort;
    int32_t liftEnable;
    char userName[MQTT_BUFFER_SIZE_64];
    char passwd[MQTT_BUFFER_SIZE_64];
    char url[MQTT_BUFFER_SIZE_128];
} mqttIndoorLiftItem_t;


typedef struct
{
    int32_t action;
    ulist_t *liftList;
    int32_t deviceLocation;
}mqttLiftControlConfigInfo_t;

typedef struct
{
    char mac[MQTT_BUFFER_SIZE_16];
}mqttGroupModifyInfo_t;

typedef struct
{
    char groupCallNumber[MQTT_NUMBER_LEN];
    ulist_t *groupMemberList;
    ulist_t *groupModifyList;
}mqttGroupCallInfo_t;

/**
 * @brief FCMS 群呼条目类型（写入 mqttGroupCallRuleContact_t.deviceType；数值须与 fvFcmsPnp fcmsPnpApi.h 中 fcmsGroupCallEntryType_e 保持一致）
 */
typedef enum
{
    MQTT_GROUP_CALL_ENTRY_TYPE_BUILDING = 0,
    MQTT_GROUP_CALL_ENTRY_TYPE_ROOM,
    MQTT_GROUP_CALL_ENTRY_TYPE_INDOOR,
    MQTT_GROUP_CALL_ENTRY_TYPE_ACCESS,
    MQTT_GROUP_CALL_ENTRY_TYPE_CONTACT,
    MQTT_GROUP_CALL_ENTRY_TYPE_PHONE_APP,
} mqttGroupCallRuleEntryType_e;

/** SIP 线路由业务自动选择；数值须与 fcmsPnpApi.h 中 FCMS_GROUP_CALL_SIP_LINE_AUTO 一致 */
#define MQTT_GROUP_CALL_RULE_SIP_LINE_AUTO   (-1)
/** custom 字段长度；须与 fcmsPnpApi.h 中 FCMS_GROUP_CALL_CUSTOM_LEN 一致 */
#define MQTT_GROUP_CALL_RULE_CUSTOM_LEN      128

/**
 * @brief FCMS 群呼规则：单条联系人/群组行（房间行 number 为房间 rule、belongGroup 为楼栋 rule 键/unitNumber；成员行 number 为成员键值/当前存 mac，拨号值走 ip/sipNumber；与 fcmsPnpMain.h 中 pnpMqttGroupCallRuleContact_t 布局一致）
 */
typedef struct
{
    char name[NAME_LEN_MAX];
    char number[MQTT_NUMBER_LEN];
    char belongGroup[MQTT_BUFFER_SIZE_64];
    int32_t deviceType;
    int32_t sipLine;
    char ip[MQTT_BUFFER_SIZE_16];
    char sipNumber[MQTT_NUMBER_LEN];
    char custom[MQTT_GROUP_CALL_RULE_CUSTOM_LEN];
} mqttGroupCallRuleContact_t;

/**
 * @brief FCMS 群呼规则：data 数组中一项对应一条联系人子链表
 */
typedef struct
{
    ulist_t *contactList;
    /** 楼栋展示名（unitName）；与头节点 belongGroup（unitNumber）成对出现 */
    char buildingName[MQTT_BUFFER_SIZE_64];
} mqttGroupCallRuleBlock_t;
/** 云端 ipc_camera_set_act 单条（url/refid/name 与 pnp 侧链表节点布局一致） */
typedef struct
{
    char url[MQTT_IPC_CAMERA_URL_MAX];
    char refid[MQTT_REFID_LEN];
    char name[NAME_LEN_MAX];
} mqttIpcCameraInfo_t;

typedef struct
{
    char mac[MQTT_BUFFER_SIZE_16];
    int32_t num;
    int32_t index[MQTT_RELAY_OUTPUT_MAX];
    int32_t action[MQTT_RELAY_OUTPUT_MAX];
} mqttRelayInfo_t;

typedef struct
{
    mqttFvMsgType_e type;
    char msgId[MQTT_MSG_ID_LEN];
    union
    {
        /*cmd*/
        mqttDoorCtrlInfo_t doorCtrlInfo;
        mqttRelayInfo_t relayInfo;
        mqttOtaInfo_t otaInfo;
        mqttAlarmHandleInfo_t alarmInfo;
        /*cfg*/
        char config[PDU_BUFF_LIMITED_SIZE];
        /*diag*/
        mqttDiagInfo_t diagInfo;

        /*notify*/
        mqttNotifyInfo_t notifyInfo;
    }u;

    status_t ret;
}mqttFvMsgInfo_t;

/**
 * @brief 呼出方式
 */
typedef enum
{
    MQTT_DIAL_CALL_NOROMAL = 0,           /*普通群呼*/
    MQTT_DIAL_CALL_INDOOR_NEXT_APP,       /*先室内机后APP*/
    MQTT_DIAL_CALL_APP_NEXT_INDOOR,       /*先App后室内机*/
}mqttDialCallType_e;

/**
 * @brief mqtt消息类型转换成字符串
 */
const char *fvMsgTypeStrGet(mqttFvMsgType_e type);

/**
 * @brief cmd topic消息解析
 */
status_t fvCmdMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);


/**
 * @brief Diag topic消息解析
 */
status_t fvDiagMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);

/**
 * @brief notify topic消息解析
 */
status_t fvNotifyMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);

/**
 * @brief Cfg topic消息解析
 */
status_t fvCfgMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);

/**
 * @brief informAck topic消息解析
 */
status_t fvInformAckMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);

status_t fvRinoInfoAckMsgParse(mqtt_client_t *client, char *src, int32_t size, mqttFvMsgInfo_t *dst);

/**
 * @brief tokenAck topic消息解析
 */
status_t fvTokenAckMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);

/**
 * @brief sipDown topic消息解析
 */
status_t fvSipDownMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);

/**
 * @brief channelDown topic消息解析
 */
status_t fvChannelDownMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst);

/**
 * @brief mqtt注册消息创建
 */
char *fvRegisterMsgCreate();

/**
 * @brief 安防报警消息创建
 */
char *fvAlarmReportMsgCreate(mqttAlarmReportInfo_t *alarmReportInfo);

/**
 * @brief 安防复位消息创建
 */
char *fvAlarmResetMsgCreate(mqttAlarmReportInfo_t *alarmReportInfo);

/**
 * @brief 设备连接mqtt服务器消息创建
 */
char *fvInformMsgCreate(int32_t eventCode);

/**
 * @brief 通用设备回复ACK消息创建
 */
char *fvCommonAckCreate(mqttFvMsgInfo_t *reqMsg);
char *fvRelayGetAckMsgCreate(mqttFvMsgInfo_t *cmdMsg);

/**
 * @brief 开门指令复ACK消息创建
 */
char *fvDoorActionAckMsgCreate(mqttFvMsgInfo_t *cmdMsg, mqttDoorCtrlResultInfo_t *resultInfo);

/**
 * @brief 设备基本信息消息创建
 */
char *fvDevBasicInfoCreate(mqttFvMsgInfo_t *cmdMsg);

/**
 * @brief 声网token获取消息创建
 */
char *fvTokenGetMsgCreate(mqttTokenGetInfo_t *tokenGetInfo);

/**
 * @brief 三元组获取消息创建
 */
char *fvRinoInfoGetMsgCreate();

/**
 * @brief 通话日志消息创建
 */
char *fvCallLogMsgCreate(pfmCallLogInfo_t *callLogInfo);

/**
 * @brief 声网通道改变消息创建
 */
char *fvChannelChangeMsgCreate(mqttChannelChangeInfo_t *info);

/**
 * @brief 基本信息改变消息创建
 */
char *fvBaseInfoChangeMsgCreate(mqttBaseInfoChangeInfo_t *info);

/**
 * @brief 布防模式改变消息创建
 */
char *fvAlarmZoneChangeMsgCreate(mqttAlarmZoneModeInfo_t *info);

/**
 * @brief sip消息创建
 */
char *fvSipUpMsgCreate(char *sipData,lbSipHeader_t *sipHeader, char *channel);

/**
 * @brief 设备安防日志上报
 */
status_t mqttFanvilAlarmReportSend(mqtt_client_t *client, mqttAlarmReportInfo_t *alarmReportInfo);

/**
 * @brief 设备安防复位上报
 */
status_t mqttFanvilAlarmResetSend(mqtt_client_t *client, mqttAlarmReportInfo_t *alarmReportInfo);

/**
 * @brief 声网token获取处理函数
 */
status_t mqttFanvilTokenGetSend(mqtt_client_t *client, mqttTokenGetInfo_t *tokenGetInfo);

/**
 * @brief 三元组信息获取处理函数
 */
status_t mqttFanvilRinoInfoGetSend(mqtt_client_t *client);

/**
 * @brief 通话记录上传处理函数
 */
status_t mqttFanvilCallLogSend(mqtt_client_t *client, pfmCallLogInfo_t *callLogInfo);

/**
 * @brief 声网通道改变处理函数
 */
status_t mqttFanvilChannelChangeSend(mqtt_client_t *client, mqttChannelChangeInfo_t *info);

/**
 * @brief 基本信息改变处理函数
 */
status_t mqttFanvilBaseInfoChangeSend(mqtt_client_t *client, mqttBaseInfoChangeInfo_t *info);

/**
 * @brief 布防模式改变处理函数
 */
status_t mqttFanvilAlarmZoneChangeSend(mqtt_client_t *client, mqttAlarmZoneModeInfo_t *info);

/**
 * @brief sip消息发送处理函数
 */
status_t mqttFanvilSipUpSend(mqtt_client_t *client, char *data, lbSipHeader_t *sipHeader, char *channel);

/**
 * @brief mqtt客户端发布订阅
 */
void mqttClientFanvilSubcribe(mqtt_client_t *client);

/**
 * @brief mqtt客户端取消订阅
 */
void mqttClientFanvilUnsubcribe(mqtt_client_t *client);

/**
 * @brief mqtt客户端topic初始化
 */
void mqttFanvilTopicInit();

/**
 * @brief mqtt客户端topic释放
 */
void mqttFanvilTopicFree();

/**
 * @brief mqtt客户端发布基本信息
 */
void mqttClientFanvilInform(mqtt_client_t *client, int32_t eventCode);

/**
 * @brief mqtt客户端处理设备管理消息(添加)
 */
status_t mqttFanvilManagerHandler(mqttDeviceManagerInfo_t *info);

/**
 * @brief mqtt客户端处理设备管理消息(修改)
 */
status_t mqttFanvilManagerHandlerModify(mqttDeviceManagerInfo_t *info);

/**
 * @brief mqtt客户端处理设备管理消息(删除)
 */
status_t mqttFanvilManagerHandlerDelete(mqttDeviceManagerInfo_t *info);

/**
 * @brief mqtt客户端sip topic初始化
 */
status_t mqttClientFanvilSipTopicSubcribe(mqtt_client_t *client,int32_t uid);

/**
 * @brief mqtt客户端sip topic释放
 */
status_t mqttClientFanvilSipTopicUnsubcribe(mqtt_client_t *client);

/**
 * @brief 初始化mqtt Fanvil JSON处理
 */
status_t mqttFanvilJsonInit();

/**
 * @brief 清理mqtt Fanvil JSON处理
 */
status_t mqttFanvilJsonUninit();

#ifdef __cplusplus
}
#endif

#endif /* _MQTT_FANVIL_H */

