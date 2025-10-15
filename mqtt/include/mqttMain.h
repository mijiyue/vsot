/**
 * @file mqttMain.h
 *
 * @brief mqtt 模块内部接口数据定义
 *
 * @author ying.chen 2023-3-13
 */

#ifndef _MQTT_MAIN_H
#define _MQTT_MAIN_H

#include "coreBaseTypes.h"
#include "mqttclient.h"
#include "ulist.h"
#include "osaMsg.h"
#include "mqttApi.h"
#include "pfmCallLog.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_TASK_NAME            "mqttTask"
#define MQTT_TASK_PRIORITY        100
#define MQTT_TASK_STACK_SIZE      4*1024
#define MQTT_MSG_NUM_MAX          32

#define MQTT_CONNECT_RETYR_TIME   3000 /*ms*/

#define MQTT_NOT_SUPPORT_FACE_BUFFER_SIZE          10*1024
#define MQTT_SUPPORT_FACE_BUFFER_SIZE          150*1024

#define MQTT_TOPIC_SIZE           64

#define MQTT_TOPIC_SIZE           64

typedef struct
{
    char *cmdReq;
    char *cfgReq;
    char *diagReq;
    char *notify;
    char *inform;
    char *msgUp;
    char *cmdAck;
    char *cfgAck;
    char *diagAck;
    char *informAck;
    char *token;
    char *tokenAck;
    char *rino;
    char *rinoAck;
    char *sipUp;
    char *sipDown;
    char *channelUp;
    char *channelDown;
    char *frpReq;
    char *frpAck;
}mqttFanvilTopicInfo_t;


/**
 * @brief mqtt收到的事件类型
 */
typedef enum
{
    MQTT_EVENT_CONNECT,
    MQTT_EVENT_RECONNECTED,
    MQTT_EVENT_TOPIC_SEND,
    MQTT_EVENT_TOPIC_ADD,
    MQTT_EVENT_TOPIC_DEL,
    MQTT_EVENT_ALARM_STOP,
    MQTT_EVENT_EXIT,
    MQTT_EVENT_ALARM_REPORT,
    MQTT_EVENT_ALARM_RESET,
    MQTT_EVENT_RECONNECT_FAIL,
    MQTT_EVENT_TOKEN_GET,
    MQTT_EVENT_RINO_INFO_GET,
    MQTT_EVENT_CALL_LOG,
    MQTT_EVENT_CHANNEL_CHANGR,
    MQTT_EVENT_BASE_INFO_CHANGE,
    MQTT_EVENT_ZONE_MODE_CHANGE,
    MQTT_EVENT_FRP_STATUS_CHANGE,
}mqttEventType_e;

typedef struct
{
    char server[MQTT_BUFFER_SIZE_128];
    char portStr[8];
    char user[MQTT_BUFFER_SIZE_32];
    char pwd[MQTT_BUFFER_SIZE_64];
    char clientId[MAC_LEN_MAX];
}mqttConnectInfo_t;


typedef struct
{
    int32_t qos;
    char filter[MQTT_TOPIC_SIZE];
    void* payload;
}mqttTopicInfo_t;

typedef struct
{
    int32_t failReason;
}mqttReconnectFailInfo_t;

typedef struct
{
    char appId[16];
    char channelName[64];
}mqttChannelChangeInfo_t;

typedef struct
{
    char mac[MQTT_BUFFER_SIZE_16];
    char name[MQTT_BUFFER_SIZE_64];
}mqttNameChangeInfo_t;

/**
 * @brief 报警模式选择
 */
typedef enum
{
    MQTT_ALARM_MODE_NONE = -2,  /**< 不支持布防*/
    MQTT_ALARM_MODE_DISARMED,  /**< 撤防*/
    MQTT_ALARM_MODE_HOME,      /**< 在家*/
    MQTT_ALARM_MODE_AWAY,      /**< 离家*/
    MQTT_ALARM_MODE_NIGHT,     /**< 夜间*/
    MQTT_ALARM_MODE_MAX,
}mqttFcmsAlarmMode_e;

typedef struct
{
    mqttFcmsAlarmMode_e mode;
}mqttAlarmZoneModeInfo_t;

typedef struct
{
    int32_t mode;  //0:关闭, 1:开启 2:已开启
    char subdomain[MQTT_BUFFER_SIZE_128];
}mqttFrpInfo_t;

/**
 * @brief mqtt接收事件的参数定义 
 */
typedef struct
{
    mqttEventType_e event;   /*mqtt收到的事件类型*/

    union
    {
        mqttTopicInfo_t *topicInfo;
        mqttReconnectFailInfo_t *reconnectFailInfo;
        mqttAlarmReportInfo_t *alarmReportInfo;
        mqttTokenGetInfo_t *tokenGetInfo;
        pfmCallLogInfo_t *callLogInfo;
        mqttChannelChangeInfo_t *changeInfo;
        mqttBaseInfoChangeInfo_t *baseInfo;
        mqttNameChangeInfo_t *nameInfo;
        mqttAlarmZoneModeInfo_t *modeInfo;
        mqttFrpInfo_t *frpInfo;
    }u;
}mqttMsgInfo_t;

typedef struct{
    int32_t qos;
    char topic[MQTT_TOPIC_LEN_MAX]; 
    mqttClientTopicMessageCb cb;
}mqttTopicInfoEx_t;

typedef struct
{
    int32_t isRunning;
    mqtt_client_t *client;
    MSG_Q_ID msgQ;
    ulist_t *subscribeList;
    int32_t connectRetryTimerId;
    bool_t alarmRingStart;
    mqttConnectInfo_t *connectInfo;
    int32_t ReconnectTimes;
    int32_t connectHostRetryTerm;
    int32_t informRetryTimerId;
    ulist_t *subscribeListEx; // 针对支持外部订阅topic 的扩展list
    bool_t connectEx; // 针对支持外部订阅topic，单独添加一个标记, ture:已连接 false 未连接
    
}mqttContext_t;

typedef void (*fcmsReconnectCb)();

/**
* @brief 重新连接fcms回调函数注册接口
*/
status_t fcmsMqttReconnectCbRegister(fcmsReconnectCb cb);

/**
 * @brief mqtt客户端重置连接
 */
void mqttClientReset();

/**
 * @brief mqtt客户端设置密码
 */
status_t mqttClientPwdSet(char *password);

/**
 * @brief mqtt是否启用tls加密
 */
status_t mqttEnableTlsSet(bool_t status);

/**
 * @brief mqtt客户端连接成功以后处理函数
 */
status_t mqttFanvilConnect(int32_t isReconnect);

/**
 * @brief mqtt客户端inform上报处理开始
 */
void mqttInformStart(int32_t eventCode);

/**
 * @brief mqtt客户端inform上报处理停止
 */
void mqttInformStop();

#ifdef __cplusplus
}
#endif

#endif

