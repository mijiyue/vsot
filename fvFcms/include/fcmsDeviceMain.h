#ifndef _FCMS_DEVICE_MAIN_H
#define _FCMS_DEVICE_MAIN_H

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_RESET_INPUT    "MQTT_RESET_INPUT"

#define FV_SERVER_SERVER_LEN	    128
#define FV_SERVER_PORT_LEN	        8

/**
 * @brief mqtt信息请求结构体
 */
typedef struct
{
    char mqttUrl[FV_SERVER_SERVER_LEN];
    char mqttPort[FV_SERVER_PORT_LEN];
    char username[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
}fvlReqMqttClientInfo_t;

/**
 * @brief 是否使能ipcamera list
 */
status_t fcmsIpcameraListEnableSet(bool_t flag);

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

