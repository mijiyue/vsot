#ifndef _FCMS_DEVICE_MAIN_H
#define _FCMS_DEVICE_MAIN_H

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_RESET_INPUT    "MQTT_RESET_INPUT"

#define FV_SERVER_PORT_LEN	 8
#define FV_DEV_RECONNECT_DURATION	 (rand() % 5400 + 5400)   /*1.5~3h中的随机数，单位:秒(s)*/
#define FV_FLS_RETYP_TIMES   3

/**
 * @brief mqtt信息请求结构体
 */
typedef struct
{
    char mqttUrl[URL_LEN_MAX];
    char username[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
}fvlReqMqttClientInfo_t;

/**
 * @brief fcms云服务模块初始化
 */
status_t fcmsDeviceMoudleInit();

/**
 * @brief fcms云服务模块反初始化
 */
status_t fcmsDeviceMoudleUninit();

#ifdef __cplusplus
}
#endif

#endif /* DEV_CONNECT_FLS_H */

