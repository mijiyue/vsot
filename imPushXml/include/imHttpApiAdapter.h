#ifndef _HTTP_API_ADAPTER_H_
#define _HTTP_API_ADAPTER_H_

#include "coreBaseTypes.h"
#include "cJSON.h"
#include "egsApi.h"


#ifdef __cplusplus
extern "C"
{
#endif

#define IM_BYTE_256K    (1<<18)
#define IM_PIC_BASE64 IM_BYTE_256K*3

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

cJSON *imGetItemValueFromObject(char *itemName, char *value, int32_t length, cJSON *array);

char *imGetPersionsInfoByJson();

char *imGetAccessLogInfoByJson();

char *imAddPersonsByJson(cJSON *array);

char *imDelPersonsByJson(cJSON *array);

char *imGetPersonsByJson(cJSON *array, char *condition);

char *imModifyPersonsByJson(cJSON *array);

char *imPostConfigByJson(char *cmdStr, cJSON *array);

char *imPostAccessLogByJson(cJSON *logItem, char *subtypeStr);
char *imGetPostAccessLogByIndex(cJSON *root, char *subtypeStr);


char *imPostDeviceByJson(cJSON *dooropenItem);

char *imPostCardInfoByJson(cJSON *root);
char *imPostPwdInfoByJson(cJSON *root);

status_t imApiProductHttpInit();
int16_t imPictureToBase64(char *path, char *buffer, uint32_t length);

status_t imHttpApiHealthCodeGetProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize);

status_t imHttpApiEgsEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize);
status_t imMqttAgentHttpApiEgsEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize);
char *imPostSystemInfoByJson(cJSON *root);
char *imDeviceLogCreatByJson(egsReportInfo_t *receiveInfo);
char *imPostDeviceLogsInfoByJson(cJSON *root);
char *imIOLogCreatByJson(imInputRaiseInfo_t *inputInfo, int32_t modeFlag, imOutputRaiseInfo_t *outputInfo);
char *imGetHealthCodeDataByJson(egsHealthCodeInfoGet_t *info, imProtocolType_e protocol);

int imInetNtoa(uint32_t n, char *buf, int len);

#ifdef __cplusplus
}
#endif

#endif

