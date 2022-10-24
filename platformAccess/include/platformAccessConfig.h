/**
 * @file  platformAccessConfig.h
 * @brief platformAccess配置提供的API
 * @author lyx 2022-08-25
 */

#ifndef _PLATFORM_ACCESS_CONFIG_H_
#define _PLATFORM_ACCESS_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CONFIG_PLATFORM_ACCESS_TABLE_HEAD                     "<PLATFORM ACCESS CONFIG MODULE>"
#define CONFIG_PLATFORM_ACCESS_ALIAS                          "vPlatformAccess"
#define CONFIG_WEBSOCKET_ENABLE                               "Enable Websocket              :"
#define CONFIG_WEBSOCKET_TYPE                                 "Websocket Type                :"
#define CONFIG_WEBSOCKET_ADDRESS                              "Websocket Address             :"
#define CONFIG_WEBSOCKET_HEARTBEAT_INTERVAL                   "Websocket Heartbeat Interval  :"
#define CONFIG_MQTT_ENABLE                                    "Enable MQTT                   :"
#define CONFIG_MQTT_SERVER_ADDRESS                            "MQTT Server Address           :"

#define CONFIG_ENABLE_PLATFORM                                "Enable Platform               :"
#define CONFIG_PLATFORM_TYPE                                  "Platform Type                 :"
#define CONFIG_PLATFORM_ADDRESS                               "Platform Address              :"
#define CONFIG_PLATFORM_REGISTER_ADDRESS                      "Platform Register Address     :"
#define CONFIG_HEARTBEAT_INTERVAL                             "Heartbeat Interval            :"
#define CONFIG_REPORT_FACE_PICTURE                            "Report Face Picture           :"
#define CONFIG_REPORT_ACCESS_LOG_PICTURE                      "Report Access Log Picture     :"

#define SERVER_ADDR_MAX_LEN    256
/*
* @brief platformAccess配置模块数据结构
*/
typedef struct
{
    int32_t websocketType;
    int32_t platformEnable;
    int32_t platformType;
    char platformAddress[SERVER_ADDR_MAX_LEN];
    char platformRegisterAddress[SERVER_ADDR_MAX_LEN];
    int32_t heartbeatInterval;
    int32_t reportFacePicture;
    int32_t reportAccessLogPicture;
}platformAccessConfig_t;

enum PlatformType 
{
    PLATFORM_COMMON = 1,
    PLATFORM_UCLOUD,
    PLATFORM_XH,
    PLATFORM_WEBSOCKET,
    PLATFORM_MAX,
};

typedef int (*callBackFunction)(int32_t platformEnable,int32_t platformType);

/*
* @brief platformAccessConfig模块初始化
* @param none
* @return OK/ERROR
*/
status_t platformAccessConfigModuleInit();

/*
* @brief 模块释放资源，取消初始化
* @param none
* @return OK/ERROR
*/
status_t platformAccessConfigModuleUninit();

/*
* @brief 注册platformAccessConfig模块的回调函数
* @param func 回调函数
* @return OK/ERROR
*/
status_t platformAccessConfigChangeCb(callBackFunction func);

/**
 * @brief 获取平台接入模块是否使能
 * 
 * @return platformEnable 
 */
int platformAccessEnableGet();

/**
 * @brief 获取平台接入的类型
 * 
 * @return platformType
 */
int platformAccessTypeGet();

#ifdef __cplusplus
}
#endif

#endif

