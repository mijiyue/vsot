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
    MQTT_SERVER_INVALID = 0,
    MQTT_SERVER_FSDS,           //方位云服务的服务器为门禁子系统
    MQTT_SERVER_DEV,            //方位云服务的服务器为设备
    MQTT_SERVER_SELF,           //
    MQTT_SERVER_DJX,            //
    MQTT_SERVER_NCS,            //
    MQTT_SERVER_MAX,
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
    bool_t isBootStrap;
}mqttConfig_t;


typedef struct
{
    int32_t qos;
    char name[USERNAME_LEN_MAX];
    char filter[URL_LEN_MAX];
    char alarmMsg[VALUE_LEN_MAX];
    char resetMsg[VALUE_LEN_MAX];
}mqttTopicConfig_t;

void mqttConfigInitByDefault();
status_t mqttConfigInit();
status_t mqttConfigUnInit();
int32_t mqttConfigEnableGet();
int32_t mqttConfigServerTypeGet();
int32_t mqttConfigServerPortGet();
char *mqttConfigServerAddrGet(char *value, int32_t len);
char *mqttConfigServerUserGet(char *value, int32_t len);
char *mqttConfigServerPwdGet(char *value, int32_t len);
int32_t mqttConfigIntervalGet();
void mqttConfigEnableSet(int32_t value);

#ifdef __cplusplus
}
#endif

#endif

