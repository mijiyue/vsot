#ifndef _HTTP_API_ADAPTER_H_
#define _HTTP_API_ADAPTER_H_

#include "coreBaseTypes.h"
#include "cJSON.h"
#include "egsApi.h"
#include <stdint.h>


#ifdef __cplusplus
extern "C"
{
#endif

#define IM_HTTP_API_CONFIG_SOURCE_NAME "/api/config"
#define IM_HTTP_API_DEVICE_SOURCE_NAME "/api/device"
#define IM_HTTP_API_ACCESSLOG_SOURCE_NAME "/api/access_log"
#define IM_HTTP_API_CONFIGFILE_SOURCE_NAME "/api/config_file"
#define IM_HTTP_API_SERVERINFO_SOURCE_NAME "/api/server_sync"
#define IM_HTTP_API_SYSTEMINFO_SOURCE_NAME "/api/device_info"
#define IM_HTTP_API_PERSONS_SOURCE_NAME "/api/persons"
#define IM_HTTP_API_PEOPLE_SOURCE_NAME "/api/people"
#define IM_HTTP_API_CARDINFO_SOURCE_NAME "/api/card_info"
#define IM_HTTP_API_RELAYLOGS_SOURCE_NAME "/api/device_log"
#define IM_HTTP_API_PWDINFO_SOURCE_NAME "/api/password_info"
#define IM_HTTP_API_TIME_SOURCE_NAME "/api/time"
#define IM_HTTP_API_AUDIO_FILE_NAME "/api/audio_file"
#define IM_HTTP_API_USERLIST_SOURCE_NAME "/api/userlist"
#define IM_HTTP_API_CALLLOG_SOURCE_NAME "/api/call_log"
#define IM_HTTP_API_SMS_SOURCE_NAME "/api/sms"

#define IM_BYTE_256K    (1<<18)
#define IM_PIC_BASE64 IM_BYTE_256K*3

#define IM_ERRORCODE_301 301
#define IM_ERRORCODE_404 404
#define IM_ERRORCODE_406 406
#define IM_ERRORCODE_500 500
#define IM_SUCCESSCODE_200 200

typedef int (*apiTakePhotoProcessCb)(void);
typedef int (*apiLoadPhotoDataCb)(void ** photoData);
typedef void (*apiTakePhotoDataLockCb)();
typedef void (*apiTakePhotoDataUnlockCb)();

typedef struct
{
    apiTakePhotoProcessCb f_takePhoto;
    apiLoadPhotoDataCb f_loadPhoto;
    apiTakePhotoDataLockCb f_takePhotoLock;
    apiTakePhotoDataUnlockCb f_takePhotoUnlock;
} apiTakePhotoFunc_t;

void apiProductTakePhotoCbRegister(apiTakePhotoFunc_t * funcs);

typedef enum
{
    IM_HTTPAPI_RELAY_INVALID,
    IM_HTTPAPI_RELAY_1,
    IM_HTTPAPI_RELAY_2,
    IM_HTTPAPI_RELAY_ALL,
    IM_HTTPAPI_RELAY_MAX
}imHttpApiRelay_e;

typedef enum
{
    IM_PROTOCOL_TYPE_INVALID = 0,
    IM_PROTOCOL_TYPE_HTTP_API,
    IM_PROTOCOL_TYPE_WEB_SOCKET
}imProtocolType_e;

typedef enum
{
    IM_HTTP_API_ACCESS_LOG_NONE = 0,    //不上传抓拍图和场景图
    IM_HTTP_API_ACCESS_LOG_CAPTURE,     //上传抓拍图
    IM_HTTP_API_ACCESS_LOG_SCENE,       //上传场景图
    IM_HTTP_API_ACCESS_LOG_ALL          //上传抓拍图和场景图
}imHttpApiAccessLogPicType_e;

/**
 * @brief 设备的供电状态定义
 */
typedef enum
{
    IM_BATTERY_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    IM_BATTERY_STATE_IDLE = 0,    /**< 不充电状态*/
    IM_BATTERY_STATE_POWER = 1,   /**< 充电状态*/
    
}imBatteryStatus_e;

typedef imBatteryStatus_e(*imBatteryStatusCb)();

typedef int (*imElectrValueCb)();

/**
 *@brief 设备的电池状态
 */
typedef struct 
{
    imBatteryStatusCb batteryStatusCb;
    imElectrValueCb electrValueCb;
}imBatteryDeviceInfo_t;

/**
 * @brief 设备电池状态信息注册到vSot的注册函数
 */
int32_t imBatteryRegister(imBatteryDeviceInfo_t *param);

/**
 * @brief 外电检测状态定义
 */
typedef enum
{
    IM_EXTERNAL_POWER_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    IM_EXTERNAL_POWER_STATE_LOST = 0,        /**< 外电消失（高电平，无外电）*/
    IM_EXTERNAL_POWER_STATE_NORMAL = 1,      /**< 外电正常（低电平，有外电）*/  
}imExternalPowerStatus_e;

/**
 * @brief 外电状态回调函数类型
 */
typedef imExternalPowerStatus_e(*imExternalPowerStatusCb)();

/**
 * @brief 外电状态信息注册到vSot的注册函数
 * @param externalPowerStatusCb 外电状态回调函数指针
 * @return OK/ERROR
 */
int32_t imExternalPowerSupplyRegister(imExternalPowerStatusCb externalPowerStatusCb);

typedef int (*imExternalPowerSwitch)();
/**
 * @brief 外电切换注册到vSot的注册函数
 * @param externalPowerSwitchCb 外电切换回调函数指针
 * @return OK/ERROR
 */
int32_t imExternalPowerSwitchRegister(imExternalPowerSwitch externalPowerSwitchCb);

typedef int (*imAlarmLightControl)(bool_t enable);
/**
 * @brief 报警灯控制注册到vSot的注册函数
 * @param alarmLightControlCb 报警灯控制回调函数指针
 * @return OK/ERROR
 */
int32_t imAlarmLightControlRegister(imAlarmLightControl alarmLightControlCb);

/**
* @brief 报警灯状态定义
*/
typedef enum
{
    IM_ALARM_LIGHT_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    IM_ALARM_LIGHT_STATE_ON = 0,          /**< 报警灯开启*/
    IM_ALARM_LIGHT_STATE_OFF = 1,         /**< 报警灯关闭*/
}imAlarmLightState_e;

typedef imAlarmLightState_e(*imAlarmLightStateCb)();

/**
 * @brief 获取报警灯状态回调函数注册到vSot的注册函数
 * @param alarmLightStateCb 报警灯状态回调函数指针
 * @return OK/ERROR
 */
int32_t imAlarmLightStateRegister(imAlarmLightStateCb alarmLightStateCb);

int imInetNtoa(uint32_t n, char *buf, int len);
int16_t imPictureToBase64(char *path, char *buffer, uint32_t length);
cJSON *imGetItemValueFromObject(char *itemName, char *value, int32_t length, cJSON *array);
char *imPostConfigByJson(char *cmdStr, cJSON *array);
char *imPostDeviceByJson(cJSON *dooropenItem);
char *imPostSystemInfoByJson(cJSON *root);
char *imIOLogCreatByJson(imInputRaiseInfo_t *inputInfo, int32_t modeFlag, imOutputRaiseInfo_t *outputInfo);
char *imGetHealthCodeDataByJson(egsHealthCodeInfoGet_t *info, imProtocolType_e protocol);
status_t imApiProductHttpInit();
status_t imHttpApiAuthProcess(const char *userName, const char *password);
status_t imHttpApiHealthCodeGetProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize);

char *egsGetPersionsInfoByJson();
char *egsGetAccessLogInfoByJson();
char *egsAddPersonsByJson(cJSON *array);
char *egsDelPersonsByJson(cJSON *array);
char *egsGetPersonsByJson(cJSON *array, char *condition);
char *egsModifyPersonsByJson(cJSON *array);
char *egsPostAccessLogByJson(cJSON *logItem, char *subtypeStr);
char *egsGetPostAccessLogByIndex(cJSON *root, char *subtypeStr);
char *egsPostCardInfoByJson(cJSON *root);
char *egsPostPwdInfoByJson(cJSON *root);
char *egsDeviceLogCreatByJson(egsReportInfo_t *receiveInfo);
char *egsDeviceLogNoFaceInfoCreatByJson(egsReportInfo_t *receiveInfo);
char *egsPostDeviceLogsInfoByJson(cJSON *root);
status_t egsHttpApiEgsEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize);
status_t egsMqttAgentHttpApiEgsEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize);

#ifdef __cplusplus
}
#endif

#endif

