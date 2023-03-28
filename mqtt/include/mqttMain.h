/**
 * @file mqttMain.h
 *
 * @brief mqtt 模块内部接口数据定义
 *
 * @author ying.chen 2023-3-13
 */

#ifndef _EGS_MAIN_API_H
#define _EGS_MAIN_API_H

#include "coreBaseTypes.h"
#include "mqttclient.h"
#include "ulist.h"
#include "osaMsg.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_TASK_NAME            "mqttTask"
#define MQTT_TASK_PRIORITY        100
#define MQTT_TASK_STACK_SIZE      64*1024
#define MQTT_MSG_NUM_MAX          32

#define MQTT_CONNECT_RETYR_TIME   3000 /*ms*/

#define MQTT_BUFFER_SIZE          1024

/**
 * @brief mqtt收到的事件类型
 */
typedef enum
{
    MQTT_EVENT_CONNECT,
    MQTT_EVENT_TOPIC_SEND,
    MQTT_EVENT_TOPIC_ADD,
    MQTT_EVENT_TOPIC_DEL,
    MQTT_EVENT_ALARM_STOP,
    MQTT_EVENT_EXIT,
}mqttEventType_e;

typedef struct
{
    char server[URL_LEN_MAX];
    char portStr[8];
    char user[USERNAME_LEN_MAX];
    char pwd[PASSWORD_LEN_MAX];
    char clientId[MAC_LEN_MAX];
}mqttConnectInfo_t;


typedef struct
{
    int32_t qos;
    char filter[VALUE_LEN_MAX];
    void* payload;
}mqttTopicInfo_t;


/**
 * @brief mqtt接收事件的参数定义 
 */
typedef struct
{
    mqttEventType_e event;   /*mqtt收到的事件类型*/

    union
    {
        mqttTopicInfo_t *topicInfo;
    }u;
    
}mqttMsgInfo_t;

typedef struct
{
    int32_t isRunning;
    mqtt_client_t *client;
    MSG_Q_ID msgQ;
    ulist_t *subscribeList;
    int32_t connectRetryTimerId;
    bool_t alarmRingStart;
    mqttConnectInfo_t *connectInfo;
}mqttContext_t;

status_t mqttWebModuleInit();

#ifdef __cplusplus
}
#endif

#endif

