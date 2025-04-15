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

#define PNP_MQTT_BUFFER_SIZE_16      16
#define PNP_MQTT_BUFFER_SIZE_32      32
#define PNP_MQTT_BUFFER_SIZE_64      64
#define PNP_MQTT_BUFFER_SIZE_128     128
#define PNP_MQTT_NUMBER_LEN          32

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
    char mac[PNP_MQTT_BUFFER_SIZE_16];
    char name[PNP_MQTT_BUFFER_SIZE_64];
    char ip[PNP_MQTT_BUFFER_SIZE_16];
    char username[PNP_MQTT_BUFFER_SIZE_32];
    char password[PNP_MQTT_BUFFER_SIZE_64];
}pnpMqttBaseInfoChangeInfo_t;

typedef struct
{
    char sipNumber[PNP_MQTT_NUMBER_LEN];
    char ip[PNP_MQTT_BUFFER_SIZE_16];
    char mac[PNP_MQTT_BUFFER_SIZE_16];
    pnpMqttClientDeviceType_e type;

}pnpMqttGroupMemberInfo_t;

typedef struct
{
    char nameOld[NAME_LEN_MAX];
    char name[NAME_LEN_MAX];
    char mac[PNP_MQTT_BUFFER_SIZE_16];
    pnpMqttClientDeviceType_e type;
    char sipNumber[PNP_MQTT_NUMBER_LEN];
    char username[PNP_MQTT_BUFFER_SIZE_64];
    char password[PNP_MQTT_BUFFER_SIZE_64];
    char ip[PNP_MQTT_BUFFER_SIZE_16];
    ulist_t *groupMemberList;
}pnpMqttDeviceManagerInfo_t;

typedef enum
{
    PNP_MQTT_LIST_INVALID = -1,
    PNP_MQTT_LIST_SET = 0,
    PNP_MQTT_LIST_DEL,
    PNP_MQTT_LIST_MODIFY,
}pnpMqttListAction_e;

/**
 * @brief 事件类型
*/
typedef enum
{
    FCMS_PNP_UNKNOWN_EVENT = -1,
    FCMS_PNP_CLOUD_DEVICE_MANAGE_EVENT,
    FCMS_PNP_CALL_GROUP_EVENT,
    FCMS_PNP_FDDP_DEVICE_MANAGE_EVENT,
    FCMS_PNP_BASE_INFO_UPDATE_EVENT,
    FCMS_PNP_CALL_MODE_SET_EVENT,
    FCMS_PNP_CLEAR_EVENT,
    FCMS_PNP_RECV_PNP_DISABLE_EVENT,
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

/**
 * @brief 设备信息改变
*/
typedef struct
{
    char mac[MAC_LEN_MAX];
    char name[FCMS_PNP_NAME_LEN];
    char ip[FCMS_PNP_IP_LEN];
    char username[FCMS_PNP_USERNAME_LEN];
    char password[FCMS_PNP_PASSWORD_LEN];
}fcmsPnpBaseInfoUpdateInfo_t;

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
        fcmsPnpBaseInfoUpdateInfo_t *updateInfo;
        fcmsPnpCallModeInfo_t *callMode;
        fcmsPnpClearInfo_t *clearInfo;
        ulist_t *fddpList;
        fcmsPnpRecvPnpDisableInfo_t *disableInfo;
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
 * @brief 对端即插即用关闭
 * @param mac 对端mac
 * @return OK/ERROR
 */
status_t fcmsPnpRecvPnpDisableMsgSend(char *mac);

/**
 * @brief 信息绑定回调注册
 * @param infoHandle 回调接口
 * @return OK/ERROR
 */
status_t fcmsPnpBindHandleCbRegistry(fcmsPnpBindHandleCbRegistry_t *infoHandle);

status_t fcmsPnpCloudMsgSend(ulist_t *infoList,pnpMqttListAction_e action);
status_t fcmsPnpCallGroupMsgSend(ulist_t *infoList,pnpMqttListAction_e action);
status_t fcmsPnpCallModeSet(pnpMqttCallMode_e mode);
status_t fcmsPnpBaseInfoUpdateMsgSend(pnpMqttBaseInfoChangeInfo_t *baseInfo);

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

#ifdef __cplusplus
}
#endif

#endif