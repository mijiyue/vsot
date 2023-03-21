/**
 * @file mqttConfig.h
 *
 * @brief mqtt 模块配置相关定义
 *
 * @author ying.chen 2023-3-13
 */

#ifndef _MQTT_CONFIG_H
#define _MQTT_CONFIG_H

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_TOPIC_NUMS_MAX     10

typedef enum
{
    MQTT_SERVER_NORMAL,
    MQTT_SERVER_FANVIL,
    MQTT_SERVER_DJX, 
    MQTT_SERVER_NCS,
}mqttServerType_e;

typedef struct
{
    int32_t enable;
    mqttServerType_e type;
    char server[URL_LEN_MAX];
    int32_t port;
    char user[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
    int32_t interval;
    char alarmRing[FILE_NAME_LEN_MAX];
    int32_t logsEnable;
}mqttConfig_t;


typedef struct
{
    int32_t qos;
    char name[USERNAME_LEN_MAX];
    char filter[URL_LEN_MAX];
    char alarmMsg[VALUE_LEN_MAX];
    char resetMsg[VALUE_LEN_MAX];
}mqttTopicConfig_t;

status_t mqttConfigInit();
status_t mqttConfigUnInit();


#ifdef __cplusplus
}
#endif

#endif

