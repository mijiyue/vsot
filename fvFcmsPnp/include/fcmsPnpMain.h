/**
 * @file fcmsPnpMain.h
 * @brief fcms pnp　主流程处理
 * @author Lyx 2024
 */

#ifndef _FCMS_PNP_MAIN_H
#define _FCMS_PNP_MAIN_H


#include "coreBaseDefs.h"
#include "fcmsPnpDb.h"
#include "fcmsPnpFddp.h"
#include "fcmsPnpApi.h"
#include "dsskeyApi.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    char mac[PNP_MQTT_BUFFER_SIZE_16];
}pnpMqttGroupModifyInfo_t;

typedef struct
{
    char groupCallNumber[PNP_MQTT_NUMBER_LEN];
    ulist_t *groupMemberList;
    ulist_t *groupModifyList;
}pnpMqttGroupCallInfo_t;

typedef struct
{
    char sipNumber[PNP_MQTT_NUMBER_LEN];
    char ip[PNP_MQTT_BUFFER_SIZE_16];
    char mac[PNP_MQTT_BUFFER_SIZE_16];
    pnpMqttClientDeviceType_e type;

}pnpMqttGroupMemberInfo_t;

/**
 * @brief FCMS 群呼规则：单条联系人/群组行（房间行 number 为房间 rule、belongGroup 为楼栋 rule 键/unitNumber；成员行 number 为成员键值/当前存 mac，拨号值走 ip/sipNumber；内存布局须与 mqttFanvil.h 中 mqttGroupCallRuleContact_t 一致）
 */
typedef struct
{
    char name[NAME_LEN_MAX];
    char number[PNP_MQTT_NUMBER_LEN];
    char belongGroup[PNP_MQTT_BUFFER_SIZE_64];
    int32_t deviceType;
    int32_t sipLine;
    char ip[PNP_MQTT_BUFFER_SIZE_16];
    char sipNumber[PNP_MQTT_NUMBER_LEN];
    char custom[FCMS_GROUP_CALL_CUSTOM_LEN];
} pnpMqttGroupCallRuleContact_t;

/**
 * @brief FCMS 群呼规则：data 数组中一项对应一条联系人子链表（内存布局须与 mqttFanvil.h 中 mqttGroupCallRuleBlock_t 一致）
 */
typedef struct
{
    ulist_t *contactList;
    /** 楼栋展示名（unitName）；与头节点 belongGroup（unitNumber）成对出现 */
    char buildingName[PNP_MQTT_BUFFER_SIZE_64];
} pnpMqttGroupCallRuleBlock_t;

/** 云端 ipc 摄像头 MQTT 链表节点（与 mqttIpcCameraInfo_t 布局一致） */
typedef struct
{
    char url[FCMS_PNP_BIND_INFO_LEN];
    char refid[PNP_MQTT_BUFFER_SIZE_64];
    char name[NAME_LEN_MAX];
} pnpMqttIpcCameraInfo_t;

// 定义门禁URL创建所需的参数结构体
typedef struct {
    const char *doorUsername;  // 门禁用户名
    const char *doorPasswd;    // 门禁密码
    const char *ip;            // 门禁设备IP地址
    const char *accessCode;    // 门禁授权码
} doorAccessUrlCreateParams;


typedef struct
{
    int  egsDoorNo;
    char egsDoorName[PNP_MQTT_BUFFER_SIZE_64];
    char egsDoorDtmf[PNP_MQTT_BUFFER_SIZE_64];
}mqttEgsDoorInfo_t;

typedef struct
{
    char nameOld[NAME_LEN_MAX];
    char name[NAME_LEN_MAX];
    char mac[PNP_MQTT_BUFFER_SIZE_16];
    pnpMqttClientDeviceType_e type;
    char sipNumber[PNP_MQTT_NUMBER_LEN];
    char username[PNP_MQTT_BUFFER_SIZE_32];
    char password[PNP_MQTT_BUFFER_SIZE_64];
    char ip[PNP_MQTT_BUFFER_SIZE_16];
    ulist_t *groupMemberList;
    char doorUsername[PNP_MQTT_BUFFER_SIZE_32];
    char doorPassword[PNP_MQTT_BUFFER_SIZE_64];
    mqttEgsDoorInfo_t egsDoors[PNP_MQTT_DOORS_MUN_MAX];
    pnpMqttClientAppType_e appType;
    char bluetoothMac[MAC_LEN_MAX];
    bool_t isPublicEgs;  //标识是否是公共区域门禁
    int32_t allowMonitorDevice;     /* 0=不允许终端用户监控, 1=允许 */
}pnpMqttDeviceManagerInfo_t;

typedef enum
{
    PNP_MQTT_LIST_INVALID = -1,
    PNP_MQTT_LIST_SET = 0,
    PNP_MQTT_LIST_DEL,
    PNP_MQTT_LIST_MODIFY,
}pnpMqttListAction_e;

typedef enum
{
    PNP_LIFT_LIST_INVALID = -1,
    PNP_LIFT_LIST_SET = 0,
    PNP_LIFT_LIST_DEL,
}pnpMqttLiftAction_e;

/**
 * @brief 事件类型
*/
typedef enum
{
    FCMS_PNP_UNKNOWN_EVENT = -1,
    FCMS_PNP_CLOUD_DEVICE_MANAGE_EVENT,
    FCMS_PNP_CALL_GROUP_EVENT,
    FCMS_PNP_GROUP_CALL_RULE_EVENT,
    FCMS_PNP_FDDP_DEVICE_MANAGE_EVENT,
    FCMS_PNP_BASE_INFO_UPDATE_EVENT,
    FCMS_PNP_CALL_MODE_SET_EVENT,
    FCMS_PNP_CLEAR_EVENT,
    FCMS_PNP_RECV_PNP_DISABLE_EVENT,
    FCMS_PNP_LIFT_CONTROL_CONFIG_EVENT,
    FCMS_PNP_RECV_CONFERENCE_DISABLE_EVENT,
    FCMS_PNP_FDDP_CONFERENCE_DEVICE_MANAGE_EVENT,
    FCMS_PNP_IPC_CAMERA_EVENT,
}fcmsPnpMsgEvent_e;

/**
 * @brief 云端设备管理
*/
typedef struct
{
    pnpMqttListAction_e action;
    ulist_t *deviceManageList;
}fcmsPnpDeviceManageInfo_t;

/**
 * @brief 云端拨号规则
*/
typedef struct
{
    pnpMqttListAction_e action;
    ulist_t *groupCallList;
}fcmsPnpGroupCallInfo_t;
typedef struct
{
    pnpMqttListAction_e action;
    ulist_t *ipcCameraList;
} fcmsPnpIpcCameraManageInfo_t;

/**
 * @brief 云端群呼规则（FCMS）异步处理载荷
 */
typedef struct
{
    pnpMqttListAction_e action;
    ulist_t *ruleList;
}fcmsPnpGroupCallRuleInfo_t;

/**
 * @brief 设备信息改变
*/
typedef struct
{
    char mac[MAC_LEN_MAX];
    char name[FCMS_PNP_NAME_LEN];
    char ip[FCMS_PNP_IP_LEN];
    int32_t port;
    char username[FCMS_PNP_USERNAME_LEN];
    char password[FCMS_PNP_PASSWORD_LEN];
    char doorUsername[FCMS_PNP_USERNAME_LEN];
    char doorPassword[FCMS_PNP_PASSWORD_LEN];
    char bluetoothMac[MAC_LEN_MAX];
}fcmsPnpBaseInfoUpdateInfo_t;

typedef struct
{
    char mac[PNP_MQTT_BUFFER_SIZE_32];
    char serverIp[PNP_MQTT_BUFFER_SIZE_32];
    int32_t serverPort;
    int32_t liftEnable;
    char userName[PNP_MQTT_BUFFER_SIZE_64];
    char passwd[PNP_MQTT_BUFFER_SIZE_64];
} mqttDoorphoneLiftConfigItem_t;

typedef struct
{
    char mac[PNP_MQTT_BUFFER_SIZE_32];
    char serverIp[PNP_MQTT_BUFFER_SIZE_32];
    char lable[PNP_MQTT_BUFFER_SIZE_64];
    int32_t serverPort;
    int32_t liftEnable;
    char userName[PNP_MQTT_BUFFER_SIZE_64];
    char passwd[PNP_MQTT_BUFFER_SIZE_64];
    char url[PNP_MQTT_BUFFER_SIZE_128];
} mqttIndoorLiftConfigItem_t;

typedef struct
{
    int32_t action;
    ulist_t *liftList;
    int32_t deviceLocation;
}liftControlConfigInfo_t;

/**
 * @brief 呼叫模式改变
*/
typedef struct
{
    pnpMqttCallMode_e mode;
}fcmsPnpCallModeInfo_t;

/**
 * @brief 数据清空
*/
typedef struct
{
    fcmsPnpSource_e source;
}fcmsPnpClearInfo_t;

/**
 * @brief 数据清空
*/
typedef struct
{
    char mac[MAC_LEN_MAX];
}fcmsPnpRecvPnpDisableInfo_t;

typedef struct
{
    int32_t action;
    int32_t liftNum;
    mqttDoorphoneLiftConfigItem_t singleLiftConfig[2];
    int32_t deviceLocation;
}fcmsPnpDoorphoneLiftConfigInfo_t;

typedef struct
{
    int32_t action;
    int32_t liftNum;
    mqttIndoorLiftConfigItem_t singleLiftConfig[2];
    int32_t deviceLocation;
}fcmsPnpIndoorLiftConfigInfo_t;

typedef struct {
    char mac[PNP_MQTT_BUFFER_SIZE_32];       // 电梯 MAC 地址
    char serverIp[PNP_MQTT_BUFFER_SIZE_32];  // 电梯服务器 IP
    int32_t  serverPort;              // 电梯服务器端口
    int32_t  liftEnable;              // 电梯启用状态
    char userName[PNP_MQTT_BUFFER_SIZE_64];  // 用户名
    char passwd[PNP_MQTT_BUFFER_SIZE_64];    // 密码
} fcmsPnpDoorphoneSingleLiftConfigInfo_t;

typedef struct {
    char mac[PNP_MQTT_BUFFER_SIZE_32];
    char serverIp[PNP_MQTT_BUFFER_SIZE_32];
    char lable[PNP_MQTT_BUFFER_SIZE_64];
    int32_t serverPort;
    int32_t liftEnable;
    char userName[PNP_MQTT_BUFFER_SIZE_64];
    char passwd[PNP_MQTT_BUFFER_SIZE_64];
    char url[PNP_MQTT_BUFFER_SIZE_128];
} fcmsPnpIndoorSingleLiftConfigInfo_t;


/**
 * @brief 主任务处理消息
*/
typedef struct
{
    fcmsPnpMsgEvent_e event;
    union
    {
        fcmsPnpDeviceManageInfo_t *deviceManage;
        fcmsPnpGroupCallInfo_t *groupCall;
        fcmsPnpGroupCallRuleInfo_t *groupCallRule;
        fcmsPnpBaseInfoUpdateInfo_t *updateInfo;
        fcmsPnpCallModeInfo_t *callMode;
        fcmsPnpClearInfo_t *clearInfo;
        ulist_t *fddpList;
        fcmsPnpRecvPnpDisableInfo_t *disableInfo;
        fcmsPnpDoorphoneLiftConfigInfo_t *doorphoneLiftConfigInfo;
        fcmsPnpIndoorLiftConfigInfo_t *indoorLiftConfigInfo;
        fcmsPnpIpcCameraManageInfo_t *ipcCameraManage;
    }data;
}fcmsPnpMsgInfo_t;

/**
 * @brief 呼出方式
 */
typedef enum
{
    FCMS_PNP_DIAL_CALL_NOROMAL = 0,           /*普通群呼*/
    FCMS_PNP_DIAL_CALL_INDOOR_NEXT_APP,       /*先室内机后APP*/
    FCMS_PNP_DIAL_CALL_APP_NEXT_INDOOR,       /*先App后室内机*/
}fcmsPnpDialCallType_e;

/**
 * @brief pnp功能设置接口
 * @param fddpList 设备链表
 * @return OK/ERROR
 */
status_t fcmsPnpFddpMsgSend(ulist_t *fddpList);

/**
 * @brief 会议功能设置接口
 * @param fddpList 设备链表
 * @return OK/ERROR
 */
status_t conferenceFddpMsgSend(ulist_t *fddpList);

/**
 * @brief pnp功能设置接口
 * @param mac 
 * @param name 
 * @return OK/ERROR
 */
status_t fcmsPnpNameUpdateMsgSend(char *mac,char *name);

/**
 * @brief 基本信息改变更新事件发送接口
 * @param baseInfo 基本信息
 * @return OK/ERROR
 */
status_t fcmsPnpBaseInfoUpdateMsgSend(pnpMqttBaseInfoChangeInfo_t *baseInfo);

/**
 * @brief fcmsPnp数据清空
 * @param source 来源
 * @return OK/ERROR
 */
status_t fcmsPnpInfoClearMsgSend(fcmsPnpSource_e source);

/**
 * @brief 对端即插即用或会议功能关闭
 * @param mac 对端mac
 * @return OK/ERROR
 */
status_t fcmsPnpRecvPnpDisableMsgSend(char *mac, pnpConferenceMatchResult_e type);

/**
 * @brief 信息绑定回调注册
 * @param infoHandle 回调接口
 * @return OK/ERROR
 */
status_t fcmsPnpBindHandleCbRegistry(fcmsPnpBindHandleCbRegistry_t *infoHandle);

/**
 * @brief 根据IP获取数据库中保存的设备名
 * @return OK/ERROR
 */
status_t fcmsPnpGetDeviceNameByIp(char *ip, char *deviceName, int deviceNameSize);

/**
 * @brief 根据IP设置其他设备的设备名
 * @return OK/ERROR
 */
status_t fcmsPnpSetDeviceNameByIp(char *ip, char *deviceName);

/**
 * @brief 判定当前设备是否支持即插即用或会议的功能
 * @return OK/ERROR
 */
bool_t fcmsPnpDeviceSupportCheck(pnpConferenceMatchResult_e service, pnpMqttClientDeviceType_e deviceType);

status_t fcmsPnpCloudMsgSend(ulist_t *infoList,pnpMqttListAction_e action);
status_t fcmsPnpCallGroupMsgSend(ulist_t *infoList,pnpMqttListAction_e action);
status_t fcmsPnpGroupCallRuleMqttHandle(ulist_t *infoList, pnpMqttListAction_e action);
status_t fcmsPnpIpcCameraMsgSend(ulist_t *infoList, pnpMqttListAction_e action);
status_t fcmsPnpCallModeSet(pnpMqttCallMode_e mode);
pnpMqttCallMode_e fcmsPnpCallModeGet(void);
status_t fcmsPnpLiftControlMsgSend(liftControlConfigInfo_t *liftInfo);

/**
 * @brief 快捷键群呼组划分
 * @param numberList 群呼号码list
 * @return OK/ERROR
 */
ulist_t *fcmsPnpDialCallListGetCb(ulist_t * numberList);

/**
 * @brief fcmsPnp模块初始化
 * @return OK/ERROR
 */
status_t fcmsPnpMoudleInit();

/**
 * @brief fcmsPnp模块反初始化
 * @return OK/ERROR
 */
status_t fcmsPnpMoudleUninit();


/** 
  *@brief setMode更新配置文件 
*/
STATIC status_t fcmsPnpInfoSetModeUpdateConfig(char *newInfo, fcmsPnpDbInfo_t dbInfo, char *oldInfo);
#ifdef __cplusplus
}
#endif

#endif