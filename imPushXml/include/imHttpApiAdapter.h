#ifndef _HTTP_API_ADAPTER_H_
#define _HTTP_API_ADAPTER_H_

#include "coreBaseTypes.h"
#include "cJSON.h"
#include "egsApi.h"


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
#define IM_HTTP_API_SYSINFO_CGI_SOURCE_NAME "/cgi-bin/sysInfo"
#define IM_HTTP_API_PERIOD_SOURCE_NAME "/api/period"
#define IM_HTTP_API_CALL_STATUS_CGI_NAME "/cgi-bin/call-status"
#define IM_HTTP_API_KEY_PRESS_CGI_NAME "/cgi-bin/key/press"
#define IM_HTTP_API_KEY_RELEASE_CGI_NAME "/cgi-bin/key/release"
#define IM_HTTP_API_TIME_DATE_INFO_CGI_NAME "/cgi-bin/time-date-info"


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

