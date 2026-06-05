/**
 * @file fcmsPnpApi.h
 * @brief fcms pnp模块API
 * @author Lyx 2024
 */

#ifndef _FCMS_PNP_API_H
#define _FCMS_PNP_API_H


#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FCMS_GROUP_CALL_NAME_LEN         64
#define FCMS_GROUP_CALL_RULE_LEN         32
#define FCMS_GROUP_CALL_PARENT_RULE_LEN  32
#define FCMS_GROUP_CALL_IP_LEN           16
#define FCMS_GROUP_CALL_SIP_NUMBER_LEN   32
/** 群呼表 alias 文本列长度（与通讯录 contactInfo_t.alias 一致） */
#define FCMS_GROUP_CALL_ALIAS_LEN        64
/** 群呼库 / MQTT 规则：SIP 线路由业务自动选择（非具体线路号） */
#define FCMS_GROUP_CALL_SIP_LINE_AUTO     (-1)
/** 群呼表 custom 文本列及 MQTT 联系人扩展字段长度（须与 mqttFanvil.h 中 mqttGroupCallRuleContact_t.custom 一致） */
#define FCMS_GROUP_CALL_CUSTOM_LEN       128

typedef enum
{
    FCMS_GROUP_CALL_TYPE_BUILDING = 0,
    FCMS_GROUP_CALL_TYPE_ROOM,
    FCMS_GROUP_CALL_TYPE_INDOOR,
    FCMS_GROUP_CALL_TYPE_ACCESS,
    FCMS_GROUP_CALL_TYPE_CONTACT,
    FCMS_GROUP_CALL_TYPE_PHONE_APP,
} fcmsGroupCallEntryType_e;

/**
 * @brief pnp消息发送方式
 */
typedef enum
{
    SEND_TYPE_FDDP = 0,
    SEND_TYPE_UDP,
    SEND_TYPE_ALL,
}fcmsPnpSendMethod_e;

//存储位置格式："groupCall:xxx;contacts:xxx;dssCall:xxx;rtsp:xxxx;door:xxx,xxx;"xxx为index
#define FCMS_PNP_LOCALTION_GROUP_CALL       "groupCall:"
#define FCMS_PNP_LOCALTION_CONTACTS         "contacts:"
#define FCMS_PNP_LOCALTION_DSS_CALL         "dssCall:"
#define FCMS_PNP_LOCALTION_RTSP             "rtsp:"
#define FCMS_PNP_LOCALTION_DOOR             "door:"
#define FCMS_PNP_LOCALTION_ACCESS           "access:"
#define FCMS_PNP_LOCALTION_LIFT             "lift:"
#define FCMS_PNP_LOCALTION_CONFERENCE       "Conference:"

#define FCMS_PNP_BIND_INFO_LEN              128
#define FCMS_PNP_BIND_LOCATION_LEN          64
#define FCMS_PNP_BIND_NAME_LEN              64

/**
 * @brief 数据操作
*/
typedef enum
{
    FCMS_PNP_SET = 0,
    FCMS_PNP_DEL,
    FCMS_PNP_MODIFY,
}fcmsPnpAction_e;

/**
 * @brief 设备类型
*/
typedef enum
{
    PNP_DEVICE_CLIENT_INDOORS = 1,
    PNP_DEVICE_CLIENT_DOOR_PHONE,
    //暂定话机 = 3
    PNP_PNP_DEVICE_CLIENT_APP = 4,
    PNP_PNP_DEVICE_CLIENT_MANAGEMENT_MACHINE = 5,
    PNP_PNP_DEVICE_CLIENT_H501X = 100,
    PNP_DEVICE_CLIENT_IP_CAMERA = 101, /* 其他品牌网络摄像头 */
}pnpMqttClientDeviceType_e;

typedef enum
{
    PNP_PNP_APP_CLIEN_NORMAL_USER = 1,
    PNP_PNP_APP_CLIEN_PROPERTY_MANAGER = 2,
}pnpMqttClientAppType_e;

/**
 * @brief 数据绑定结构体
*/
typedef struct
{
    char newInfo[FCMS_PNP_BIND_INFO_LEN];
    char oldInfo[FCMS_PNP_BIND_INFO_LEN];
    char newName[FCMS_PNP_BIND_NAME_LEN];
    char oldName[FCMS_PNP_BIND_NAME_LEN];
    char location[FCMS_PNP_BIND_LOCATION_LEN];
    pnpMqttClientDeviceType_e deviceType;
    pnpMqttClientAppType_e appType;
}fcmsPnpBindInfo_t;

#define FCMS_PNP_GROUP_CALL_SHARE_MEM_PATH "/tmp/ipc_share_mem"

/**
 * @brief 群组呼叫配置同步完成事件的变更原因（uEventRaise 第二参数指向该枚举，第三参数为 sizeof）
 */
typedef enum
{
    FCMS_PNP_GROUP_CALL_CONFIG_SYNC_REASON_RULE_DATA = 0, /**< 群呼条目/规则等内容变更 */
    FCMS_PNP_GROUP_CALL_CONFIG_SYNC_REASON_SORT_ORDER,  /**< 排序方式等排序相关配置变更 */
    FCMS_PNP_GROUP_CALL_CONFIG_SYNC_REASON_OTHER,        /**< 其他或未细分原因 */
} fcmsPnpGroupCallConfigSyncReason_e;

/** 群组呼叫配置已写入数据库并完成同步后发出 */
#define FCMS_PNP_GROUP_CALL_CONFIG_SYNCED_EVENT "FCMS_PNP_GROUP_CALL_CONFIG_SYNCED_EVENT"

/**
 * @brief 群组呼叫共享内存头
*/
typedef struct
{
    int32_t total;
}fcmsPnpGroupCallShareMemHeader_t;

/**
 * @brief 群组呼叫共享内存节点数据
*/
typedef struct
{
    int32_t childCount;
    fcmsGroupCallEntryType_e type;
    int32_t source;
    int32_t sipLine;
    char name[FCMS_GROUP_CALL_NAME_LEN];
    char rule[FCMS_GROUP_CALL_RULE_LEN];
    char parentRule[FCMS_GROUP_CALL_PARENT_RULE_LEN];
}fcmsPnpGroupCallShareMemInfo_t;

typedef status_t (*fcmsPnpContactHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpRtspHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpOpenDoorHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpConferenceHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpDssCallHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpSupportCheckCb)(pnpMqttClientDeviceType_e deviceType);
typedef status_t (*fcmsPnpConferenceSupportCheckCb)(pnpMqttClientDeviceType_e deviceType);


/**
 * @brief 服务器下发的数据处理回调结构体
 */
typedef struct
{
    fcmsPnpContactHandleCb onFcmsPnpContactHandleCb;
    fcmsPnpRtspHandleCb onFcmsPnpRtspHandleCb;
    fcmsPnpOpenDoorHandleCb onFcmsPnpOpenDoorHandleCb;
    fcmsPnpConferenceHandleCb onFcmsPnpConferenceHandleCb;
    fcmsPnpDssCallHandleCb onFcmsPnpDssCallHandleCb;
    fcmsPnpSupportCheckCb onFcmsPnpSupportCheckCb;
    fcmsPnpConferenceSupportCheckCb onFcmsPnpConferenceSupportCheckCb;
}fcmsPnpBindHandleCbRegistry_t;

/**
 * @brief 信息绑定回调注册
 * @param infoHandle 回调接口
 * @return OK/ERROR
 */
status_t fcmsPnpBindHandleCbRegistry(fcmsPnpBindHandleCbRegistry_t *infoHandle);

/**
 * @brief 套装通知请求fdps接口
 * @param mac 目的设备mac，二层发送时使用
 * @param ip 目的设备ip，三层发送时使用
 * @param method 发送方式，支持二层、三层或同时发送
 * @return OK/ERROR
 */
extern status_t fcmsPnpFdpsStarSend(char *mac, char *ip, fcmsPnpSendMethod_e method);

/**
 * @brief 设置是否受FCMS下发的call Type控制
 * @param  
 * @return OK/ERROR
 */
extern status_t setFcmsPnpCallTypeControl(bool_t enableControl);

/**
 * @brief 扫描周围设备
 */
extern void fcmsPnpScanDevice();

/**
 * @brief 根据IP获取数据库中保存的设备名
 * @return OK/ERROR
 */
extern status_t fcmsPnpGetDeviceNameByIp(char *ip, char *deviceName, int deviceNameSize);

/**
 * @brief 根据IP设置其他设备的设备名
 * @return OK/ERROR
 */
extern status_t fcmsPnpSetDeviceNameByIp(char *ip, char *deviceName);


/**
 * @brief 通过ip查询pnp数据库中对应的用户名和密码
 * @param ip ip地址
 * @param username 要查询的用户名
 * @param userLen 用户名缓冲区长度
 * @param password 要查询的密码
 * @param passLen 密码缓冲区长度
 * @return OK/ERROR
 */
extern status_t fcmsPnpGetUserPassByIp(const char *ip, char *username, int userLen, char *password, int passLen);

#ifdef __FCMS_GROUP_CALL__
/**
 * @brief 将群呼数据库导出到共享内存
 * @param nameFilter 按 name 子串模糊匹配筛选；为 NULL 或空串时导出全表（与历史行为一致）。非空时仅保留匹配项及其按 parentRule 回溯的父节点，排序与写入规则不变。
 * @return OK/ERROR；若与群呼写库/同步等路径争用，本接口非阻塞并可能立即返回 ERROR，调用方可稍后重试。
 */
extern status_t fcmsPnpGroupCallWriteToShareMem(const char *nameFilter);

/**
 * @brief 按房间规则名或规则号匹配群呼房间条目，并按当前呼叫模式发起组呼/单呼
 * @param roomRule 房间规则名或规则号；优先按 room.rule 匹配，兼容按 room.name 匹配
 * @return OK 全部子项外呼已发起；ERROR 参数/数据/CFM 失败或中途失败（已尝试挂断已建立外呼）
 */
extern status_t fcmsPnpGroupCallDialByRoomRule(const char *roomRule);
#endif

/**
 * @brief fcmsPnp模块初始化
 * @return OK/ERROR
 */
status_t fcmsPnpMoudleInit();

#ifdef __cplusplus
}
#endif

#endif
