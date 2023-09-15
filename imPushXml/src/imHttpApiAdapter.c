#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netinet/tcp.h>

#include <stdarg.h>
#include <linux/kernel.h>
#include <sys/sysinfo.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <time.h>
#include "stdint.h"

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "uMem.h"
#include "ulist.h"
#include "logApi.h"
#include "osa.h"
#include "mtHttp.h"
#include "storageApi.h"
#include "pmProtocol.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "securityApi.h"
#include "vSotConfigItem.h"
#include "propApi.h"
#include "osaSocket.h"
#include "sysInfoApi.h"
#include "uString.h"
#include "cJSON.h"
#include "egsDbApi.h"
#include "relayLogs.h"
#include "mtApi.h"
#include "vcoreReboot.h"
#include "osaSystem.h"
#include "uParaJson.h"
#include "uParaUrl.h"
#include "nc.h"
#include "imHttpApiAdapter.h"
#include "imHttpApiConfig.h"
#include "egsApi.h"
#include "nmApi.h"
#include "curl_client.h"
#include "uEvent.h"
#include "egsMain.h"
#include "platformAccessConfig.h"


#define IM_HTTP_API_CONFIG_SOURCE_NAME "/api/config"
#define IM_HTTP_API_DEVICE_SOURCE_NAME "/api/device"
#define IM_HTTP_API_PERSONS_SOURCE_NAME "/api/persons"
#define IM_HTTP_API_PEOPLE_SOURCE_NAME "/api/people"
#define IM_HTTP_API_ACCESSLOG_SOURCE_NAME "/api/access_log"
#define IM_HTTP_API_CONFIGFILE_SOURCE_NAME "/api/config_file"
#define IM_HTTP_API_CARDINFO_SOURCE_NAME "/api/card_info"
#define IM_HTTP_API_SERVERINFO_SOURCE_NAME "/api/server_sync"
#define IM_HTTP_API_RELAYLOGS_SOURCE_NAME "/api/device_log"
#define IM_HTTP_API_PWDINFO_SOURCE_NAME "/api/password_info"
#define IM_HTTP_API_SYSTEMINFO_SOURCE_NAME "/api/device_info"

#define IM_WEB_EGS_FACE_PICTURE_LENGTH_MAX   (1024*256)
#define BYTE0(xxx) ((int)((xxx)&0x0ff))
#define IM_ERRORCODE_301 301
#define IM_ERRORCODE_404 404
#define IM_ERRORCODE_406 406
#define IM_ERRORCODE_500 500
#define IM_SUCCESSCODE_200 200
#define IM_HTTP_API_POST_DEVICE_LOG_URL   "http://127.0.0.1:8888/v1/api/device_log"
#define IM_MQTT_AGENT_HTTP_API_POST_DEVICE_LOG_URL   "http://127.0.0.1:9999/v1/api/device_log"

#define PLATFORM_ACCESS_CONFIG_ENABLE       1

STATIC char *imPostDeviceLogsInfoByDatetimeGet(cJSON *logItem);

static char gHttpServerUrl[128] = {'\0'};

STATIC char *imHttpApiLogName = "i10v.httpapi";

STATIC int32_t gReportFacePicture       = -1;
STATIC int32_t gReportAccessLogPicture  = -1;

STATIC int32_t imRelayExtraInfoHeaderCheck(char *string)
{
    if (NULL == string)
    {
        return ERROR;
    }

    if (strcasestr(string, EGS_LOCALPWD_HEADER) || strcasestr(string, EGS_REMOTEPWD_HEADER) ||
        strcasestr(string, EGS_CARD_HEADER) || strcasestr(string, EGS_QR_CODE_HEADER) ||
        strcasestr(string, EGS_IDCARD_HEADER) || strcasestr(string, EGS_TEMPERATURE_HEADER) || strcasestr(string, EGS_SIP_NUMBER_HEADER))
    {
        return OK;
    }

    return ERROR;
}

char *imExtraInfoCreatByJson(char *extraInfo)
{
    char itemArray[EGS_EXTRA_ITEM_NUMBER_MAX][NAME_LEN_MAX] = {'\0'};
    int32_t num = 0, i = 0;
    cJSON *responseData = NULL;
    char *strInfo = NULL;
    
    
    if (NULL == extraInfo)
    {
        return NULL;
    }

    num = uStrListGet(extraInfo, itemArray, EGS_EXTRA_ITEM_NUMBER_MAX, NAME_LEN_MAX, ';');
    if (num > 0 && num <= EGS_EXTRA_ITEM_NUMBER_MAX)
    {
        i = 0;
        responseData = cJSON_CreateObject();
        
        while (i < num)
        {
            if (strcasestr(itemArray[i], EGS_IDCARD_HEADER))
            {
                cJSON_AddStringToObject(responseData, "idCardNumber", itemArray[i]+strlen(EGS_IDCARD_HEADER));
            }
            else if (strcasestr(itemArray[i], EGS_CARD_HEADER))
            {
                cJSON_AddStringToObject(responseData, "cardNumber", itemArray[i]+strlen(EGS_CARD_HEADER));
            }
            else if (strcasestr(itemArray[i], EGS_TEMPERATURE_HEADER))
            {
                cJSON_AddStringToObject(responseData, "temperature", itemArray[i]+strlen(EGS_TEMPERATURE_HEADER));
            }
            else if (strcasestr(itemArray[i], EGS_LOCALPWD_HEADER))
            {
                cJSON_AddStringToObject(responseData, "localPwd", itemArray[i]+strlen(EGS_LOCALPWD_HEADER));
            }
            else if (strcasestr(itemArray[i], EGS_REMOTEPWD_HEADER))
            {
                cJSON_AddStringToObject(responseData, "remotePwd", itemArray[i]+strlen(EGS_REMOTEPWD_HEADER));
            }
            else if (strcasestr(itemArray[i], EGS_QR_CODE_HEADER))
            {
                cJSON_AddStringToObject(responseData, "qrCode", itemArray[i]+strlen(EGS_QR_CODE_HEADER));
            }
            else if (strcasestr(itemArray[i], EGS_SIP_NUMBER_HEADER))
            {
                cJSON_AddStringToObject(responseData, "sipNumber", itemArray[i]+strlen(EGS_SIP_NUMBER_HEADER));
            }
            else if (strcasestr(itemArray[i], EGS_FACE_HEADER))
            {
                cJSON_AddStringToObject(responseData, "face", itemArray[i]+strlen(EGS_FACE_HEADER));
            }
            else
            {

            }
            i++;
        }
        
        strInfo = cJSON_PrintUnformatted(responseData);
        cJSON_Delete(responseData);

        return strInfo;
    }
    return NULL;
}

char *imExtraInfoCompatibleCreatByJson(char *extraInfo, relayOpenType_e type)
{
    char itemArray[EGS_EXTRA_ITEM_NUMBER_MAX][NAME_LEN_MAX] = {'\0'};
    int32_t num = 0, i = 0;
    cJSON *responseData = NULL;
    char *strInfo = NULL;
    
    if (NULL == extraInfo)
    {
        return NULL;
    }

    num = uStrListGet(extraInfo, itemArray, EGS_EXTRA_ITEM_NUMBER_MAX, NAME_LEN_MAX, ';');
    if (1 == num)
    {
        if (RELAY_OPEN_TYPE_CARD == type)
        {
            cJSON_AddStringToObject(responseData, "cardNumber", itemArray[0]);
        }
        else if (RELAY_OPEN_TYPE_LOCALPWD == type)
        {
            cJSON_AddStringToObject(responseData, "localPwd", itemArray[0]);
        }
        else if (RELAY_OPEN_TYPE_REMOTEPWD == type)
        {
            cJSON_AddStringToObject(responseData, "remotePwd", itemArray[0]);
        }
        else if (RELAY_OPEN_TYPE_QR_CODE == type)
        {
            cJSON_AddStringToObject(responseData, "qrCode", itemArray[0]);

        }
        else if (RELAY_OPEN_TYPE_FACE == type)
        {
            if (strlen(itemArray[0]) == 18)
            {
                cJSON_AddStringToObject(responseData, "idCardNumber", itemArray[0]);
            }
            else if (strstr(itemArray[i], "℃"))
            {
                cJSON_AddStringToObject(responseData, "temperature", itemArray[0]);
            }
            else
            {

            }
        }
        else
        {

        }

        strInfo = cJSON_PrintUnformatted(responseData);
        cJSON_Delete(responseData);
        return strInfo;
    }
    if (num > 1 && num <= EGS_EXTRA_ITEM_NUMBER_MAX)
    {
        i = 0;
        responseData = cJSON_CreateObject();
        
        while (i < num)
        {
            if (strlen(itemArray[i]) == 18)
            {
                cJSON_AddStringToObject(responseData, "idCardNumber", itemArray[i]);
            }
            else if (strstr(itemArray[i], "℃"))
            {
                cJSON_AddStringToObject(responseData, "temperature", itemArray[i]);
            }
            else
            {

            }
            i++;
        }
        
        strInfo = cJSON_PrintUnformatted(responseData);
        cJSON_Delete(responseData);
        return strInfo;
    }
    return NULL;

}

STATIC int32_t imPeriodItemCopy(char *src, char *dest, int destLen)
{
    if (NULL == src || NULL == dest)
    {
        return ERROR;
    }

    if (strlen(dest) == 0)
    {
        uStrSafeCopy(dest, destLen, src);
    }
    else
    {
        uStrSafeCat(dest, destLen, ";");
        uStrSafeCat(dest, destLen, src);
    }
    return OK;
}

int imInetNtoa(uint32_t n, char *buf, int len)
{
    if (buf == NULL)
    {
        return ERROR;
    }

    snprintf(buf, len, "%d.%d.%d.%d",
    BYTE0(n),
    BYTE0(n>>8),
    BYTE0(n>>16),
    BYTE0(n>>24));
    return OK;
}

STATIC void imWebAddNumberToObject(cJSON *object, char *itemName, int32_t number)
{
    char numberStr[40] = {0};
    snprintf(numberStr, sizeof(numberStr), "%d", number);
    cJSON_AddStringToObject(object, itemName, numberStr);
}

cJSON *imGetItemValueFromObject(char *itemName, char *value, int32_t length, cJSON *array)
{
    cJSON * item = NULL;

    if (NULL==itemName || NULL==value || NULL==array)
    {
        return NULL;
    }

    item = cJSON_GetObjectItem(array, itemName);
    if (item && item->valuestring)
    {
        snprintf(value, length, "%s", item->valuestring);
    }

    return item;
}

void imApiSendResult(int sock, int32_t errorCode, char *resultStr)
{
    char msgLenStr[8] = {0};
    cJSON *responseData = NULL;
    char *strData = NULL;
    
    responseData = cJSON_CreateObject();
    if (NULL == responseData)
    {
        return;
    }
    
    uParaAddString(&responseData, "data", resultStr);
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", errorCode);
    uParaAddString(&responseData, "code", msgLenStr);
    strData = cJSON_Print(responseData);
    
    if (strData == NULL)
    {
        cJSON_Delete(responseData);
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));

    cJSON_Delete(responseData);
    uFree(strData);
}

static int imWebEgsFacePictureSave(cJSON *array, char *picturePath)
{
    int32_t length = 0;
    int32_t b64Len = 0;
    int fd = 0;
    cJSON * item = NULL;
    void *pic = NULL;

    if (NULL==array || NULL==picturePath || 0 == strlen(picturePath))
    {
        return -1;
    }

    item = cJSON_GetObjectItem(array, "pictureData");
    if (item && item->valuestring)
    {
        if (0 == strncasecmp(item->valuestring, "data:image/", strlen("data:image/")))
        {
            b64Len = strlen(item->valuestring);
            pic = uMalloc(b64Len);
            length = uB64_pton(item->valuestring+strlen("data:image/jpeg;base64,"), (unsigned char *)pic, b64Len);

            fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
            write(fd, pic, length);
            close(fd);
            uFree(pic);
            return 0;
        }
        else
        {
            b64Len = strlen(item->valuestring);
            pic = uMalloc(b64Len);
            length = uB64_pton(item->valuestring, (unsigned char *)pic, b64Len);

            fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
            write(fd, pic, length);
            close(fd);
            uFree(pic);
            return 0;
        }
    }
    return -1;
}

STATIC time_t imApiGetSecTime(int tm_year,int tm_mon,int tm_mday,int tm_hour,int tm_min, int tm_sec, int secOffset)
{
    struct tm tm_now;

    tm_now.tm_year = tm_year-1900;
    tm_now.tm_mon = tm_mon;
    tm_now.tm_mday = tm_mday;
    tm_now.tm_hour = tm_hour;
    tm_now.tm_min = tm_min;
    tm_now.tm_sec = tm_sec;

    return mktime(&tm_now);
}

char *imGetPersionsInfoByJson()
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    int total = 0;
    char sdkVersion[64] = {0};
    char digest[64] = {0};

    responseData = cJSON_CreateObject();
    dataItem = cJSON_CreateObject();
    if (NULL == responseData || NULL == dataItem)
    {
        return NULL;
    }

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "persons_all");
    uParaAddString(&typeItem, "cmd", "get");
    
    uParaAddObject(&responseData, "data", &dataItem);

    //人像数量
    total = egsFaceListTotalGet();
    uParaAddInt(&dataItem, "total", total);
    //人像算法SDK版本
    egsFaceSdkVersion(sdkVersion, 64);

    if (strlen(sdkVersion) != 0)
    {
        uParaAddString(&dataItem, "sdkVersion", sdkVersion);
    }

    //所有人像的checksum
    //digest = ;
    uParaAddString(&dataItem, "digest", digest);
    uParaAddString(&responseData, "code", "200");

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imGetAccessLogInfoByJson()
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    int success = 0;
    int failed = 0;

    responseData = cJSON_CreateObject();
    
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "access_log_all");
    uParaAddString(&typeItem, "cmd", "get");
    
    dataItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "data", &dataItem);

    //成功过人记录总数
    success = relayLogsListTotalGetByType(RELAY_LOGS_PASS_TABLE);
    uParaAddInt(&dataItem, "success", success);
    //识别过人记录总数
    failed = relayLogsListTotalGetByType(RELAY_LOGS_STRANGER_TABLE);
    uParaAddInt(&dataItem, "failed", failed);
    uParaAddString(&responseData, "code", "200");

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imAddPersonsByJson(cJSON *array)
{
    egsFaceInfo_t info;
    int32_t addResult = -1;
    char fileName[FILE_PATH_LEN_MAX];
    int total = 0, periodNum = 0;
    int i = 0, j = 0;
    char *strInfo = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *responseItem = NULL;
    cJSON *result = NULL;
    cJSON *periodItem = NULL;
    int response = 0;
    char status[64] = {0};
    char face_id[256] = {0};
    char reason[16] = {0};
    char times[16] = {'\0'};
    struct timeval second;

    if (0 != access(EGS_PICTURE_FACE_PATH, 0))
    {
        char cmd[64];
        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "mkdir -p %s", EGS_PICTURE_FACE_PATH);
        vSystem(cmd);
    }

    responseData = cJSON_CreateObject();
    
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "persons");
    uParaAddString(&typeItem, "cmd", "add");
    
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    total = cJSON_GetArraySize(array);
    for(i=0; i<total; i++)
    {
        cJSON *personObject = NULL;
        personObject = cJSON_GetArrayItem(array, i);
        if(NULL == personObject)
        {
            cJSON_Delete(responseData);
            return NULL;
        }

        memset(&info, 0, sizeof(egsFaceInfo_t));
        memset(status, 0, sizeof(status));
        memset(times, 0, sizeof(times));
        memset(face_id, 0, sizeof(face_id));
        imGetItemValueFromObject("name", info.name, sizeof(info.name), personObject);
        imGetItemValueFromObject("faceID", face_id, sizeof(face_id), personObject);
        imGetItemValueFromObject("status", status, sizeof(status), personObject);
        imGetItemValueFromObject("faceFeatures", info.featurePath, sizeof(info.featurePath), personObject);
        imGetItemValueFromObject("times", times, sizeof(times), personObject);
        info.times = atoi(times);
        periodItem = cJSON_GetObjectItem(personObject, "period");
        if (periodItem != NULL)
        {
            periodNum = cJSON_GetArraySize(periodItem);
            for (j = 0; j < periodNum; j++)
            {
                cJSON *periodValue = NULL;
                periodValue = cJSON_GetArrayItem(periodItem, j);
                if (periodValue)
                {
                    imPeriodItemCopy(periodValue->valuestring, info.profile, sizeof(info.profile));
                }
            }
        }

        result = imGetItemValueFromObject("refid", info.refId, sizeof(info.refId), personObject);
        if (NULL == result)
        {
            uStrSafeCopy(info.refId, sizeof(info.refId), face_id);
        }

        if ( 0 != strlen(face_id))
        {
            info.faceId = strtoull(face_id, NULL, 0);
        }

        info.source = EGS_SOURCE_MANUAL_HTTPAPI;
        if (IM_TABLE_SUCCESS == egsFaceInfoGetByFaceId(info.faceId, &info))
        {
            addResult = IM_TABLE_EXISTING;
        }
        else if (IM_TABLE_SUCCESS == egsFaceInfoGetByRefId(info.refId, &info))
        {
            addResult = IM_TABLE_EXISTING;
        }
        else
        {
            if (0 == strcmp(status, "disable"))
            {
                info.status = EGS_TABLE_DISABLE;
            }
            else if (0 == strcmp(status, "enable"))
            {
                info.status = EGS_TABLE_ENABLE;
            }
            else if (0 == strcmp(status, "period"))
            {
                info.status = EGS_TABLE_PERIOD;
            }
            else
            {

            }

            info.issuingTime = time(NULL);
            gettimeofday(&second,NULL);
            snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);

            //添加人像图片路径改为 绝对路径，需要产品根据需求修改下
            sIoctl(SDEV_ETC_DEFALUT_MMISET_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info.picturePath);
            snprintf(info.picturePath, sizeof(info.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);
            imWebEgsFacePictureSave(personObject, info.picturePath);
            //需要返回faceID,传入下面得response中
            response = info.faceId;

            addResult = egsFaceInfoAdd(&info);
        }
        responseItem = cJSON_CreateObject();
        cJSON_AddStringToObject(responseItem, "name", info.name);
        cJSON_AddStringToObject(responseItem, "faceID", face_id);//faceId
        if (NULL != result)
        {
            cJSON_AddStringToObject(responseItem, "refid", info.refId);//faceId
        }

        if (addResult != 0)
        {
            addResult -= 80000;
        }
        sprintf(reason,"%d",addResult);
        cJSON_AddStringToObject(responseItem, "reason", reason);
        cJSON_AddItemToArray(dataItem, responseItem);
    }

    if (addResult < 0)
    {
        uParaAddString(&responseData, "code", "406");
    }
    else
    {
        uParaAddString(&responseData, "code", "200");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imAddPeopleByJson(cJSON *array)
{
    egsPersonInfo_t info;
    egsQrCodeInfo_t qrCodeInfo;
    int32_t addResult = -1;
    int total = 0;
    int i = 0, j = 0;
    char *strInfo = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *responseItem = NULL;
    cJSON *personObject = NULL;
    char reason[16] = {0};

    responseData = cJSON_CreateObject();
    
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "people");
    uParaAddString(&typeItem, "cmd", "add");
    
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    total = cJSON_GetArraySize(array);
    for(i=0; i<total; i++)
    {
        personObject = cJSON_GetArrayItem(array, i);
        if(NULL == personObject)
        {
            cJSON_Delete(responseData);
            return NULL;
        }

        memset(&info, 0, sizeof(egsPersonInfo_t));
        memset(&qrCodeInfo, 0, sizeof(egsQrCodeInfo_t));
        imGetItemValueFromObject("name", info.name, sizeof(info.name), personObject);
        imGetItemValueFromObject("refid", info.refId, sizeof(info.refId), personObject);
        imGetItemValueFromObject("address", info.address, sizeof(info.address), personObject);
        imGetItemValueFromObject("virtualCardNumber", qrCodeInfo.cardNumber, sizeof(qrCodeInfo.cardNumber), personObject);

        if (IM_TABLE_SUCCESS == egsQrCodeInfoGetByRefId(info.refId, &qrCodeInfo))
        {
            addResult = IM_TABLE_EXISTING;
        }
        else
        {
            qrCodeInfo.issuingTime = time(NULL);
            uStrSafeCopy(qrCodeInfo.refId, sizeof(qrCodeInfo.refId), info.refId);
            addResult = egsQrCodeInfoAdd(&qrCodeInfo);
            printf("addResult:%d\n",addResult);
        }

        if (IM_TABLE_SUCCESS == egsPersonInfoGetByRefId(info.refId, &info))
        {
            addResult = IM_TABLE_EXISTING;
        }
        else
        {
            info.issuingTime = time(NULL);
            addResult = egsPersonInfoAdd(&info);
        }

        responseItem = cJSON_CreateObject();
        cJSON_AddStringToObject(responseItem, "name", info.name);
        cJSON_AddStringToObject(responseItem, "refid", info.refId);
        sprintf(reason,"%d",addResult);
        cJSON_AddStringToObject(responseItem, "reason", reason);
        cJSON_AddItemToArray(dataItem, responseItem);
    }

    if (addResult < 0)
    {
        uParaAddString(&responseData, "code", "406");
    }
    else
    {
        uParaAddString(&responseData, "code", "200");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imDelPersonsByJson(cJSON *array)
{
    int32_t result = 0;
    char fileName[FILE_PATH_LEN_MAX];
    int total = 0;
    int i = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *responseItem = NULL;
    char *strInfo = NULL;
    char faceIdStr[128] = {0};
    egsFaceInfo_t faceInfo;
    char reason[16] = {0};

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "persons");
    uParaAddString(&typeItem, "cmd", "del");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    total = cJSON_GetArraySize(array);
    for(i=0; i<total; i++)
    {
        cJSON *personObject = NULL;
        personObject = cJSON_GetArrayItem(array, i);
        if(NULL == personObject)
        {
            cJSON_Delete(responseData);
            return NULL;
        }
        imGetItemValueFromObject("faceID", faceIdStr, sizeof(faceIdStr), personObject);
        //需要添加根据faceID删除接口
        result = egsFaceInfoGetByFaceId(strtoull(faceIdStr, NULL, 0), &faceInfo);
        if(result == IM_TABLE_SUCCESS)
        {
           result = egsFaceInfoDelById(faceInfo.id);
        }
        //egsFaceDel(strtoull(faceIdStr, NULL, 0));

        responseItem = cJSON_CreateObject();
        cJSON_AddStringToObject(responseItem, "faceID", faceIdStr);

        if (result != 0)
        {
            result -= 80000;
        }
        sprintf(reason,"%d",result);
        cJSON_AddStringToObject(responseItem, "reason", reason);
        cJSON_AddItemToArray(dataItem, responseItem);

    }

    if (result != IM_TABLE_SUCCESS)
    {
        uParaAddString(&responseData, "code", "406");
    }
    else
    {
        uParaAddString(&responseData, "code", "200");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imDelAllPersonsByJson(cJSON *array)
{
    int32_t result = -1;
    int32_t ret = 0;
    int32_t i = 0;
    int32_t j = 0;
    int total = 0;	
    cJSON *responseData = NULL;
    cJSON *responseItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *dataItem = NULL;
    sDbResult_t *searchResult = NULL;
    char *strInfo = NULL;
    char reason[16] = {0};
    uint64_t faceId = 0;

    responseData = cJSON_CreateObject();	
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "persons");
    uParaAddString(&typeItem, "cmd", "delAll");
    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);
    total = egsFaceListTotalGet();
    if (total == 0)
    {
        result = IM_TABLE_NO_EXISTING;
    }
    while (i < total)
    {
       searchResult = egsFaceInfoSearch(100, i);
       if (searchResult)
       {
          if (searchResult->row <= 0)
          {
              logError(imHttpApiLogName, "%s: search row failed.", __FUNCTION__);
              egsSearchResultFree(searchResult);
              result = IM_TABLE_ERROR;
              break; 
          }
          for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
          {    
               faceId = strtoull(searchResult->result[j+6], NULL, 0);
               result = egsFaceDel(faceId);
               remove(searchResult->result[j+7]);
               remove(searchResult->result[j+8]);
               responseItem = cJSON_CreateObject();
               cJSON_AddStringToObject(responseItem, "faceID", searchResult->result[j+6]);
               sprintf(reason,"%d",result);
               cJSON_AddStringToObject(responseItem, "reason", reason);
               cJSON_AddItemToArray(dataItem, responseItem);
          }
       }
          i += searchResult->row;
          egsSearchResultFree(searchResult);
    }	   
    ret = egsDbTableClear(EGS_FACE_TABLE_NAME_STR);
    if (result != IM_TABLE_SUCCESS||ret != IM_TABLE_SUCCESS)
    {
        uParaAddString(&responseData, "code", "406");
    }
    else
    {
        uParaAddString(&responseData, "code", "200");
    }
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
    return strInfo;
}

char *imDelPeopleByJson(cJSON *array, char *condition)
{
    int32_t result = 0;
    int32_t faceId = 0;
    int32_t qrCodeId = 0;
    int32_t cardId = 0;
    int total = 0;
    int i = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *responseItem = NULL;
    cJSON *personObject = NULL;
    char *strInfo = NULL;
    egsPersonInfo_t personInfo;
    char reason[16] = {0};

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "people");
    uParaAddString(&typeItem, "cmd", "del");
    uParaAddString(&typeItem, "condition", condition);

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    total = cJSON_GetArraySize(array);
    for(i=0; i<total; i++)
    {
        personObject = cJSON_GetArrayItem(array, i);

        if(NULL == personObject)
        {
            cJSON_Delete(responseData);
            return NULL;
        }
        imGetItemValueFromObject("refid", personInfo.refId, sizeof(personInfo.refId), personObject);

        if (condition && 0==strcmp(condition, "people"))
        {
            result = egsPersonInfoGetByRefId(personInfo.refId, &personInfo);
            faceId = egsFaceGetIDByRefId(personInfo.refId);
            cardId = egsCardGetIDByRefId(personInfo.refId);
            qrCodeId = egsQrCodeGetIDByRefId(personInfo.refId);
            if(result == IM_TABLE_SUCCESS)
            {
                egsFaceInfoDelById(faceId);
                egsCardInfoDelById(cardId);
                egsQrCodeInfoDelById(qrCodeId);
                result = egsPersonInfoDelById(personInfo.id);
            }
        }
        else if (condition && 0==strcmp(condition, "virtualCard"))
        {
            qrCodeId = egsQrCodeGetIDByRefId(personInfo.refId);
            result = egsQrCodeInfoDelById(qrCodeId);
        }
        else if (condition && 0==strcmp(condition, "face"))
        {
            faceId = egsFaceGetIDByRefId(personInfo.refId);
            result = egsFaceInfoDelById(faceId);
        }
        else
        {
            
        }

        responseItem = cJSON_CreateObject();
        cJSON_AddStringToObject(responseItem, "refid", personInfo.refId);
        sprintf(reason,"%d",result);
        cJSON_AddStringToObject(responseItem, "reason", reason);
        cJSON_AddItemToArray(dataItem, responseItem);

    }

    if (result != IM_TABLE_SUCCESS)
    {
        uParaAddString(&responseData, "code", "406");
    }
    else
    {
        uParaAddString(&responseData, "code", "200");
    }
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imGetPersonsByJson(cJSON *array, char *condition)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;
    cJSON *responseData = NULL;
    char indexStr[64] = {0};
    char indexList[2][8];
    char faceIdStr[16] = {0};
    egsFaceInfo_t info;
    char *strInfo = NULL;
    cJSON *typeItem = NULL;
    cJSON *item = NULL;
    int16_t total = 0;

    if(NULL == array || NULL == condition)
    {
        return NULL;
    }

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "persons");
    uParaAddString(&typeItem, "cmd", "get");
    uParaAddString(&typeItem, "condition", condition);

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);
    typeItem = cJSON_CreateArray();

    if (condition && 0==strcmp(condition, "index"))
    {
        item = imGetItemValueFromObject("index", indexStr, sizeof(indexStr), array);
        if (NULL == item)
        {
            uParaAddInt(&responseData, "total", 0);
            uParaAddString(&responseData, "code", "200");
            strInfo = cJSON_Print(responseData);
            cJSON_Delete(responseData);
            return strInfo;
        }

        if (strchr(indexStr, '-') != NULL)
        {
            memset(indexList, 0, sizeof(indexList));
            uStrListGet(indexStr, indexList, 2, 8, '-');
            searchResult = egsFaceInfoSearch(atoi(indexList[1]), atoi(indexList[0]));
        }
        else
        {
            if (TRUE == uStrIsDigit(indexStr) && atoi(indexStr) > 0)
            {
                searchResult = egsFaceInfoSearch(1, atoi(indexStr)-1);
            }
        }

        if (NULL==searchResult)
        {
            uParaAddInt(&responseData, "total", 0);
            uParaAddString(&responseData, "code", "200");
            strInfo = cJSON_Print(responseData);
            cJSON_Delete(responseData);
            return strInfo;
        }

        uParaAddInt(&responseData, "total", searchResult->row);
        uParaAddString(&responseData, "code", "200");

        for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
        {
            cardDataItem = cJSON_CreateObject();

            cJSON_AddStringToObject(cardDataItem, "faceId", searchResult->result[i+6]);
            //人像只需要传图片路径，由浏览器请求图片,需要具体base64加密图片数据，或跟产品确认传路径是否也可以
            cJSON_AddStringToObject(cardDataItem, "pictureData", searchResult->result[i+7]);
            //人像特征值,需要生成
            cJSON_AddStringToObject(cardDataItem, "faceFeatures", searchResult->result[i+7]);
            /*feature*/
            cJSON_AddStringToObject(cardDataItem, "name", searchResult->result[i+9]);

            cJSON_AddItemToArray(dataItem, cardDataItem);
        }

        egsSearchResultFree(searchResult);
    }
    else if (condition && 0==strcmp(condition, "faceID"))
    {
        total = cJSON_GetArraySize(array);
        for(i = 0; i < total; i++)
        {
            cJSON *personObject = NULL;
            personObject = cJSON_GetArrayItem(array, i);

            if(NULL == personObject)
            {
                cJSON_Delete(responseData);
                return NULL;
            }
            imGetItemValueFromObject("faceID", faceIdStr, sizeof(faceIdStr), personObject);
            memset(&info, 0, sizeof(egsCardInfo_t));
            egsFaceInfoGetByFaceId(strtoull(faceIdStr, NULL, 0), &info);
            cardDataItem = cJSON_CreateObject();
            
            cJSON_AddStringToObject(cardDataItem, "name", info.name);
            cJSON_AddNumberToObject(cardDataItem, "faceId", info.faceId);
            //人像只需要传图片路径，由浏览器请求图片,需要具体base64加密图片数据，或跟产品确认传路径是否也可以
            cJSON_AddStringToObject(cardDataItem, "pictureData", info.picturePath);
            //人像特征值,需要生成
            cJSON_AddStringToObject(cardDataItem, "faceFeatures", info.featurePath);
            
            cJSON_AddItemToArray(dataItem, cardDataItem);

        }
        uParaAddString(&responseData, "code", "200");

    }
    else
    {

    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imGetPeopleByJson(cJSON *array, char *condition)
{
    sDbResult_t *searchResult = NULL;
    egsFaceInfo_t faceInfo;
    egsCardInfo_t cardInfo;
    egsPersonInfo_t peopleInfo;
    egsQrCodeInfo_t qrCodeInfo;
    cJSON *peopleDataItem = NULL;
    cJSON *peopleObject = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;
    cJSON *responseData = NULL;
    char indexList[2][8];
    char numsList[2][8];
    char refIdStr[16] = {0};
    char facePic[IM_PIC_BASE64] = {0};
    char *strInfo = NULL;
    char *indexStr = NULL;
    cJSON *typeItem = NULL;

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "people");
    uParaAddString(&typeItem, "cmd", "get");
    uParaAddString(&typeItem, "condition", condition);

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);
    typeItem = cJSON_CreateArray();

    peopleObject = cJSON_GetArrayItem(array, i);
    if(NULL == peopleObject)
    {
        cJSON_Delete(responseData);
        return NULL;
    }
    
    memset(&faceInfo, 0, sizeof(egsFaceInfo_t));
    memset(&cardInfo, 0, sizeof(egsCardInfo_t));
    memset(&peopleInfo, 0, sizeof(egsPersonInfo_t));
    memset(&qrCodeInfo, 0, sizeof(egsQrCodeInfo_t));
    if (condition && 0==strcmp(condition, "index"))
    {
        indexStr = cJSON_Print(peopleObject);
        memset(indexList, 0, sizeof(indexList));
        memset(numsList, 0, sizeof(numsList));
        uStrListGet(indexStr, indexList, 2, 8, '-');
        uStrListGet(indexList[0], numsList, 2, 8, '-');
        searchResult = egsPersonInfoSearch(atoi(numsList[1]), atoi(numsList[0]) - 1);
        if (NULL==searchResult)
        {
            uParaAddInt(&responseData, "total", 0);
            uParaAddString(&responseData, "code", "200");
            strInfo = cJSON_Print(responseData);
            cJSON_Delete(responseData);
            return strInfo;
        }

        uParaAddInt(&responseData, "total", searchResult->row);
        uParaAddString(&responseData, "code", "200");

        for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
        {
            // memset(facePic,0, sizeof(facePic));
            memset(&qrCodeInfo, 0, sizeof(egsQrCodeInfo_t));
            memset(&cardInfo, 0, sizeof(egsCardInfo_t));
            peopleDataItem = cJSON_CreateObject();

            cJSON_AddStringToObject(peopleDataItem, "refid", searchResult->result[i+2]);
            cJSON_AddStringToObject(peopleDataItem, "name", searchResult->result[i+3]);
            cJSON_AddStringToObject(peopleDataItem, "address", searchResult->result[i+4]);

            // egsFaceInfoGetByRefId(searchResult->result[i+2], &faceInfo);
            egsCardInfoGetByRefId(searchResult->result[i+2], &cardInfo);
            cJSON_AddStringToObject(peopleDataItem, "cardNumber", cardInfo.cardId);
            egsQrCodeInfoGetByRefId(searchResult->result[i+2], &qrCodeInfo);
            cJSON_AddStringToObject(peopleDataItem, "virtualCardNumber", qrCodeInfo.cardNumber);
            // imPictureToBase64(faceInfo.picturePath, facePic, IM_BYTE_256K);
            // cJSON_AddStringToObject(peopleDataItem, "pictureData", facePic);
            cJSON_AddItemToArray(dataItem, peopleDataItem);
        }

        egsSearchResultFree(searchResult);
    }
    else if (condition && 0==strcmp(condition, "refid"))
    {
        imGetItemValueFromObject("refid", refIdStr, sizeof(refIdStr), peopleObject);

        egsPersonInfoGetByRefId(refIdStr, &peopleInfo);
        uParaAddString(&responseData, "code", "200");

        peopleDataItem = cJSON_CreateObject();

        cJSON_AddStringToObject(peopleDataItem, "refid", peopleInfo.refId);
        cJSON_AddStringToObject(peopleDataItem, "name", peopleInfo.name);
        cJSON_AddStringToObject(peopleDataItem, "address", peopleInfo.address);

        egsFaceInfoGetByRefId(peopleInfo.refId, &faceInfo);
        egsCardInfoGetByRefId(peopleInfo.refId, &cardInfo);
        egsQrCodeInfoGetByRefId(peopleInfo.refId, &qrCodeInfo);
        cJSON_AddStringToObject(peopleDataItem, "cardNumber", cardInfo.cardId);
        cJSON_AddStringToObject(peopleDataItem, "virtualCardNumber", qrCodeInfo.cardNumber);
        imPictureToBase64(faceInfo.picturePath, facePic, IM_PIC_BASE64);
        cJSON_AddStringToObject(peopleDataItem, "pictureData", facePic);

        cJSON_AddItemToArray(dataItem, peopleDataItem);
    }
    else
    {

    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imModifyPersonsByJson(cJSON *array)
{
    egsFaceInfo_t info;
    egsFaceInfo_t delInfo;
    int32_t addResult = -1;
    char fileName[FILE_PATH_LEN_MAX];
    int total = 0, periodNum = 0;
    int i = 0, j = 0;
    uint64_t faceID = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *responseItem = NULL;
    char *strInfo = NULL;
    cJSON *typeItem = NULL;
    cJSON *periodItem = NULL;
    char status[64] = {0};
    char face_id[256] = {0};
    char times[16] = {'\0'};
    char reason[16] = {0};
    struct timeval second;

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "persons");
    uParaAddString(&typeItem, "cmd", "modify");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    total = cJSON_GetArraySize(array);
    for(i=0; i<total; i++)
    {
        cJSON *personObject = NULL;
        personObject = cJSON_GetArrayItem(array, i);
        if(NULL == personObject)
        {
            cJSON_Delete(responseData);
            return NULL;
        }
        memset(&info, 0, sizeof(egsFaceInfo_t));
        imGetItemValueFromObject("name", info.name, sizeof(info.name), personObject);
        imGetItemValueFromObject("faceID", face_id, sizeof(face_id), personObject);
        imGetItemValueFromObject("status", status, sizeof(status), personObject);
        imGetItemValueFromObject("pictureData", info.picturePath, sizeof(info.picturePath), personObject);
        imGetItemValueFromObject("faceFeatures", info.featurePath, sizeof(info.featurePath), personObject);
        imGetItemValueFromObject("times", times, sizeof(times), personObject);
        info.times = atoi(times);
        faceID = strtoull(face_id, NULL, 0);
        periodItem = cJSON_GetObjectItem(personObject, "period");
        if (periodItem != NULL)
        {
            periodNum = cJSON_GetArraySize(periodItem);
            for (j = 0; j < periodNum; j++)
            {
                cJSON *periodValue = NULL;
                periodValue = cJSON_GetArrayItem(periodItem, j);
                if (periodValue)
                {
                    imPeriodItemCopy(periodValue->valuestring, info.profile, sizeof(info.profile));
                }
            }
        }

        memset(&delInfo, 0, sizeof(egsFaceInfo_t));
        addResult = egsFaceInfoGetByFaceId(faceID, &delInfo);
        if (IM_TABLE_SUCCESS == addResult)
        {
            if (0 == strcmp(status, "disable"))
            {
                info.status = EGS_TABLE_DISABLE;
            }
            else if (0 == strcmp(status, "enable"))
            {
                info.status = EGS_TABLE_ENABLE;
            }
            else if (0 == strcmp(status, "period"))
            {
                info.status = EGS_TABLE_PERIOD;
            }
            else
            {
                if (0 == delInfo.status)
                {
                    info.status = EGS_TABLE_DISABLE;
                }
                else if (1 == delInfo.status)
                {
                    info.status = EGS_TABLE_ENABLE;
                }
                else if (2 == delInfo.status)
                {
                    info.status = EGS_TABLE_PERIOD;
                }
            }

            if(strlen(info.profile) > 0)
            {
                uStrSafeCopy(delInfo.profile, sizeof(delInfo.profile), info.profile);
            }

            delInfo.status = info.status;

            if (strlen(info.featurePath) > 0)
            {
                uStrSafeCopy(delInfo.featurePath, sizeof(delInfo.featurePath), info.featurePath);
            }

            if (strlen(info.picturePath) > 0)
            {
                uStrSafeCopy(delInfo.picturePath, sizeof(delInfo.picturePath), info.picturePath);
                egsFaceDel(delInfo.faceId);
                gettimeofday(&second,NULL);
                snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);
                sIoctl(SDEV_ETC_DEFALUT_MMISET_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, delInfo.picturePath);
                snprintf(delInfo.picturePath, sizeof(delInfo.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);
                imWebEgsFacePictureSave(personObject, delInfo.picturePath);
            }

            if (strlen(times) > 0)
            {
                delInfo.times = info.times;
            }
            
            if (strlen(info.name) > 0)
            {
                uStrSafeCopy(delInfo.name, sizeof(delInfo.name), info.name);
            }
            addResult = egsFaceInfoSetById(&delInfo, delInfo.id);
        }
        else
        {
            responseItem = cJSON_CreateObject();

            if (addResult < 0)
            {
                addResult -= 80000;
            }
            sprintf(reason,"%d",addResult);
            cJSON_AddStringToObject(responseItem, "reason", reason);
            cJSON_AddItemToArray(dataItem, responseItem);
            uParaAddString(&responseData, "code", "406");
            strInfo = cJSON_Print(responseData);
            cJSON_Delete(responseData);
            return strInfo;
        }

        responseItem = cJSON_CreateObject();
        cJSON_AddStringToObject(responseItem, "name", info.name);
        cJSON_AddStringToObject(responseItem, "faceID", face_id);  //faceId
        sprintf(reason,"%d",addResult);
        cJSON_AddStringToObject(responseItem, "reason", reason);
        uParaAddString(&responseData, "code", "200");
        cJSON_AddItemToArray(dataItem, responseItem);
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imModifyPeopleByJson(cJSON *array, char *condition)
{
    egsPersonInfo_t personInfoGet;
    egsFaceInfo_t faceInfo;
    egsFaceInfo_t faceInfoGet;
    egsQrCodeInfo_t qrCodeInfoGet;
    int32_t modifyResult = -1;
    int total = 0;
    int i = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *responseItem = NULL;
    cJSON *personObject = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    char name[64] = {0};
    char refId[64] = {0};
    char address[256] = {0};
    char cardNumber[64] = {0};
    char fileName[FILE_PATH_LEN_MAX];
    struct timeval second;

    responseData = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    typeItem = cJSON_CreateObject();

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "people");
    uParaAddString(&typeItem, "cmd", "modify");
    cJSON_AddItemToObject(responseData, "data", dataItem);

    total = cJSON_GetArraySize(array);
    for(i=0; i<total; i++)
    {
        personObject = cJSON_GetArrayItem(array, i);
        if(NULL == personObject)
        {
            cJSON_Delete(responseData);
            return NULL;
        }

        memset(&personInfoGet, 0, sizeof(egsPersonInfo_t));
        memset(&faceInfo, 0, sizeof(egsFaceInfo_t));
        memset(&faceInfoGet, 0, sizeof(egsFaceInfo_t));
        imGetItemValueFromObject("name", name, sizeof(name), personObject);
        imGetItemValueFromObject("refid", refId, sizeof(refId), personObject);
        imGetItemValueFromObject("address", address, sizeof(address), personObject);
        imGetItemValueFromObject("pictureData", faceInfo.picturePath, sizeof(faceInfo.picturePath), personObject);
        imGetItemValueFromObject("virtualCardNumber", cardNumber, sizeof(cardNumber), personObject);
        personInfoGet.issuingTime = time(NULL);

        if (condition && 0==strcmp(condition, "people"))
        {
            if (IM_TABLE_SUCCESS == egsPersonInfoGetByRefId(refId, &personInfoGet))
            {
                uStrSafeCopy(personInfoGet.name, sizeof(personInfoGet.name), name);
                uStrSafeCopy(personInfoGet.address, sizeof(personInfoGet.address), address);
            }
            
            memset(&qrCodeInfoGet, 0, sizeof(egsQrCodeInfo_t));
            if (IM_TABLE_SUCCESS == egsQrCodeInfoGetByRefId(refId, &qrCodeInfoGet))
            {
                uStrSafeCopy(qrCodeInfoGet.cardNumber, sizeof(qrCodeInfoGet.cardNumber), cardNumber);
            }
            egsQrCodeInfoSetById(&qrCodeInfoGet, qrCodeInfoGet.id);
        }
        else if (condition && 0==strcmp(condition, "face"))
        {
            if (IM_TABLE_SUCCESS == egsFaceInfoGetByRefId(refId, &faceInfoGet))
            {
                egsFaceInfoDelById(faceInfoGet.id);

                uStrSafeCopy(faceInfo.refId, sizeof(faceInfo.refId), refId);
                uStrSafeCopy(faceInfo.name, sizeof(faceInfo.name), name);
                faceInfo.issuingTime = time(NULL);
                gettimeofday(&second,NULL);
                snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);
                
                sIoctl(SDEV_ETC_DEFALUT_MMISET_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, faceInfo.picturePath);
                snprintf(faceInfo.picturePath, sizeof(faceInfo.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);
                imWebEgsFacePictureSave(personObject, faceInfo.picturePath);
                faceInfo.source = EGS_SOURCE_MANUAL_HTTPAPI;
                faceInfo.status = faceInfoGet.status;
                egsFaceInfoAdd(&faceInfo);
            }
        }
        else
        {
            
        }
        modifyResult = egsPersonInfoSetById(&personInfoGet, personInfoGet.id);

        responseItem = cJSON_CreateObject();
        cJSON_AddStringToObject(responseItem, "name", personInfoGet.name);
        cJSON_AddStringToObject(responseItem, "refid", refId);
        cJSON_AddItemToArray(dataItem, responseItem);
    }

    if (modifyResult != IM_TABLE_SUCCESS)
    {
        uParaAddString(&responseData, "code", "406");
    }
    else
    {
        uParaAddString(&responseData, "code", "200");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

STATIC status_t imNcGetLeafNode(ncElement_t *ncElement, cJSON *dataItem)
{    
    ncElement_t *childElement = NULL;
    char *itemValue = NULL;
    char *prefix = "cfg.";
    char buf[NC_VALUE_LEN_MAX];
    int32_t pos = 0;

    if (uListSize(ncElement->childrenList) > 0)
    {
        while (!uListEol(ncElement->childrenList, pos))
        {
            childElement = (ncElement_t *)uListGet(ncElement->childrenList, pos);
            if (0 == strcasecmp(childElement->name, NC_INSTANCE_ELEMENT_NAME))
            {
                int32_t totalInstanceNum = 0;
                char numBuf[16];

                memset(numBuf, 0, sizeof(numBuf));
                if (childElement->getFunc)
                {
                    char *path = NULL;

                    path = (char *)uMalloc(NC_DOT_NAME_LEN_MAX);
                    ncGetElementAncestorPath(childElement, path, NC_DOT_NAME_LEN_MAX);
                    path[strlen(path)-1] = '\0';    
                    childElement->getFunc(path, numBuf, sizeof(numBuf));
                    totalInstanceNum = atoi(numBuf);
                    uFree(path);
                }

                if (totalInstanceNum > 0)
                {
                    int32_t i = 0;

                    for (i=0; i<totalInstanceNum; i++)
                    {
                        memset(numBuf, 0, sizeof(numBuf));
                        snprintf(numBuf, sizeof(numBuf), "%d", i+1);
                        ncSetElementValue(childElement, numBuf);
                        imNcGetLeafNode(childElement, dataItem);
                    }
                }
                else
                {
                    return ERROR;
                }
            }
            else
            {
                imNcGetLeafNode(childElement, dataItem);
            }
        
            pos++;
        }
    }
    else
    {
        char fullPath[NC_DOT_NAME_LEN_MAX];
    
        memset(fullPath, 0, sizeof(fullPath));
    
        ncGetElementDotDescription(ncElement, fullPath, sizeof(fullPath), NC_OUTPUT_NORMAL|NC_OUTPUT_ATTR);
        ncGetValue(fullPath, buf, sizeof(buf));
        itemValue = fullPath;
        if (0 == strncmp(fullPath, prefix, sizeof(prefix)))
        {
            itemValue = strchr(fullPath, '.')+1;
        }
        uParaAddString(&dataItem, itemValue, buf);
    }

    return OK;
}

STATIC char* imPostNcValueGet(cJSON *dataItem, char *ncItemName)
{    
    char itemValue[256] = {0};
    char *string = NULL;
    char *prefix = "cfg.";
    ncHandle_t *ncHandle = NULL;
    ncElement_t *ncElement = NULL;
    
    logInfo(imHttpApiLogName, "[%s] ncItemName: %s",__FUNCTION__,ncItemName);

    memset(itemValue, 0, sizeof(itemValue));
    if (0 != uStrTailCaseCmp(ncItemName, "."))
    {
        string = ncItemName;
        if (0 == strncmp(ncItemName, prefix, sizeof(prefix)))
        {
            string = strchr(ncItemName, '.')+1;
        }
        ncGetValue(ncItemName, itemValue, sizeof(itemValue));        
        uParaAddString(&dataItem, string, itemValue);
    }
    else
    {
        ncItemName[strlen(ncItemName)-1] = '\0';
        ncHandle = ncFindHandleByName(ncItemName);
        ncElement = ncGetElementByName(ncHandle, ncItemName);
        imNcGetLeafNode(ncElement, dataItem);
    }
}

char *imPostConfigByJson(char *cmdStr, cJSON *array)
{
    int i=0;
    char ncItemName[128] = {0};
    status_t ret = OK;
    cJSON *response = NULL;
    cJSON *dataItem = NULL;
    char *strInfo = NULL;
    cJSON *typeItem = NULL;

    if (cJSON_Array == array->type)
    {
        array = cJSON_GetArrayItem(array, 0);
    }
    response = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&response, "type", &typeItem);
    uParaAddString(&typeItem, "item", "config");
    uParaAddString(&typeItem, "cmd", cmdStr);

    dataItem = cJSON_CreateObject();
    uParaAddObject(&response, "data", &dataItem);

    for(i=0; i<cJSON_GetArraySize(array); i++)
    {
        cJSON * item = cJSON_GetArrayItem(array, i);

        snprintf(ncItemName, sizeof(ncItemName), "%s%s", "cfg.", item->string);
        if (0 == strcmp(cmdStr, "set"))
        {
            char *value = NULL;
            // nc支持节点
            value = cJSON_Print(item);
            if (value)
            {
                configErrNoSet(CONF_OK);
                ret = ncSetValue(ncItemName, uStrStripDoubleQoute(value));
                if (ret==ERROR || configErrNoGet()!=CONF_OK)
                {
                    uParaAddString(&dataItem, item->string, "");
                }
                if (OK==configApplySave())
                {
                    uParaAddString(&response, "code", "200");
                }
                else
                {
                    uParaAddString(&response, "code", "406");
                }
            }
            uFree(value);
        }
        else if (0 == strcmp(cmdStr, "get"))
        {
            imPostNcValueGet(dataItem, ncItemName);
            uParaAddString(&response, "code", "200");
        }
        else
        {

        }
    }

    strInfo = cJSON_Print(response);
    cJSON_Delete(response);
    return strInfo;
}

char *imGetPostAccessLogByIndex(cJSON *root, char *subtypeStr)
{
    status_t status = ERROR;
    char dateStr[64] = {0};
    char relayStr[8] = {0};
    cJSON *dataItem = NULL;
    cJSON * typeItem = NULL;
    int32_t i = 0,j = 0;
    char cmdStr[64] = {0};
    cJSON *responseData = NULL;
    sDbResult_t *searchResult = NULL;
    cJSON * logDataItem = NULL;
    char *strInfo = NULL;
    cJSON *returnType  = NULL;
    cJSON * AccessLogItem = NULL;
    int total = 0;
    char conditionStr[64] = {0};
    char *indexStr= NULL;
    char indexList[2][8];
    char numsList[2][8];
    char buffer[IM_PIC_BASE64] = {'\0'};
    char *extraJsonInfo = NULL;
    relayLogsInfo_t delInfo;
    if(NULL == root || 0 == strlen(subtypeStr))
    {
        return NULL;
    }
    typeItem = cJSON_GetObjectItem(root, "type");
    AccessLogItem = cJSON_GetObjectItem(root, "accessLog");
    if (NULL == typeItem || NULL == AccessLogItem)
    {
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    responseData = cJSON_CreateObject();
    returnType  = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        return NULL;
    }
    uParaAddObject(&responseData, "type", &returnType );
    uParaAddString(&returnType, "item", "access_log");
    uParaAddString(&returnType, "cmd", "get");
    uParaAddString(&returnType, "condition", "index");

    cJSON_AddItemToObject(responseData, "data", dataItem);
    total = cJSON_GetArraySize(AccessLogItem);
    for(i=0; i<total; i++)
    {
        cJSON *accesslogsObject = NULL;
        accesslogsObject = cJSON_GetArrayItem(AccessLogItem, i);
        if(NULL == accesslogsObject)
        {
            cJSON_Delete(responseData);
            return NULL;
        }
        imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);      
        if(conditionStr && 0==strcmp(conditionStr, "index"))
        {
            indexStr = cJSON_Print(accesslogsObject);
            memset(indexList, 0, sizeof(indexList));
            uStrListGet(indexStr, indexList, 2, 8, '-');
            if (strchr(indexList[0], '-') != NULL)
            {
                memset(numsList, 0, sizeof(numsList));
                uStrListGet(indexList[0], numsList, 2, 8, '-');
                
                if(subtypeStr && 0==strcmp(subtypeStr, "success"))
                {
                    searchResult = relayLogsFaceInfoSearch(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,SORT_INVALID,0,atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                }
                else if(subtypeStr && 0==strcmp(subtypeStr, "failed"))
                {
                    searchResult = relayLogsFaceInfoSearch(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,SORT_INVALID,1,atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                }
                else
                {
                    searchResult = relayLogsAllInfoSearch(SORT_INVALID,atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                }
            }
            else if (TRUE == uStrIsDigit(indexList[0]) && atoi(indexList[0]) > 0)
            {
                if(subtypeStr && 0==strcmp(subtypeStr, "success"))
                {
                    searchResult = relayLogsFaceInfoSearch(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,SORT_INVALID,0,1, atoi(numsList[0])-1);
                }
                else if(subtypeStr && 0==strcmp(subtypeStr, "failed"))
                {
                    searchResult = relayLogsFaceInfoSearch(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,SORT_INVALID,1,1, atoi(numsList[0])-1);
                }
                else
                {
                    searchResult = relayLogsAllInfoSearch(SORT_INVALID, 1, atoi(indexList[0])-1);
                }
            }

            if (NULL != searchResult)
            {
                uParaAddInt(&responseData, "total", searchResult->row);
                uParaAddString(&responseData, "code", "200");

                for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
                {
                    logDataItem = cJSON_CreateObject();
                    cJSON_AddStringToObject(logDataItem, "id", searchResult->result[i]);
                    cJSON_AddStringToObject(logDataItem, "faceID", searchResult->result[i+11]);
                    
                    cJSON_AddStringToObject(logDataItem, "userName", searchResult->result[i+5]);
                    cJSON_AddStringToObject(logDataItem, "extra", searchResult->result[i+6]);
                    //pictureData
                    imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
                    cJSON_AddStringToObject(logDataItem, "pictureData", buffer);
                    //snapshotData
                    memset(buffer, 0 ,sizeof(buffer));
                    imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
                    cJSON_AddStringToObject(logDataItem, "snapshotData", buffer);
                    memset(buffer, 0 ,sizeof(buffer));
                    imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
                    cJSON_AddStringToObject(logDataItem, "faceData", buffer);
                    sprintf(relayStr,"%d",atoi(searchResult->result[i+1])+1);
                    cJSON_AddStringToObject(logDataItem, "relay", relayStr);
                    cJSON_AddStringToObject(logDataItem, "openType", searchResult->result[i+2]);
                    cJSON_AddStringToObject(logDataItem, "openResult", searchResult->result[i+3]);
                    cJSON_AddStringToObject(logDataItem, "openTime", searchResult->result[i+4]);
                    cJSON_AddStringToObject(logDataItem, "faceSimilarity", searchResult->result[i+13]);
                    cJSON_AddStringToObject(logDataItem, "facePosition", searchResult->result[i+14]);
                    if (OK == imRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
                    {
                        extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
                        if (extraJsonInfo)
                        {
                            cJSON_AddStringToObject(logDataItem, "extraJson", extraJsonInfo);
                            free(extraJsonInfo);
                        }
                    }
                    else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
                    {
                        extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
                        if (extraJsonInfo)
                        {
                            cJSON_AddStringToObject(logDataItem, "extraJson", extraJsonInfo);
                            free(extraJsonInfo);
                        }
                    }
                    else
                    {
                        cJSON_AddStringToObject(logDataItem, "extraJson", "");
                    }

                    //reason
                    cJSON_AddItemToArray(dataItem, logDataItem);
                }
                egsSearchResultFree(searchResult);
            }
            else
            {
                uParaAddInt(&responseData, "total", 0);
                uParaAddString(&responseData, "code", "200");
            }
        } 
        else
        {
            uParaAddInt(&responseData, "total", 0);
            uParaAddString(&responseData, "code", "404");
        }
        strInfo = cJSON_Print(responseData);
        cJSON_Delete(responseData);
        return strInfo;
    }
}

char *imPostAccessLogByJson(cJSON *logItem, char *subtypeStr)
{
    status_t status = ERROR;
    char dateStr[64] = {0};
    char relayStr[8] = {0};
    char dateList[3][32];
    char startList[3][32];
    char endList[3][32];
    char startDateList[3][16];
    char startTimeList[3][16];
    char endDateList[3][16];
    char endTimeList[3][16];
    int startTime = 0;
    int endTime = 0;
    cJSON *dataItem = NULL;
    int32_t i = 0;
    cJSON *responseData = NULL;
    sDbResult_t *searchResult = NULL;
    cJSON * logDataItem = NULL;
    char *strInfo = NULL;
    cJSON *typeItem = NULL;
    char buffer[IM_PIC_BASE64] = {'\0'};
    char *extraJsonInfo = NULL;
    if(NULL == logItem || 0 == strlen(subtypeStr))
    {
        return NULL;
    }

    imGetItemValueFromObject("datetime", dateStr, sizeof(dateStr), logItem);

    memset(dateList, 0, sizeof(dateList));
    uStrListGet(dateStr, dateList, 2, 32, '-');

    uStrListGet(dateList[0], startList, 2, 32, ' ');

    memset(startDateList, 0, sizeof(startDateList));
    memset(startTimeList, 0, sizeof(startTimeList));
    uStrListGet(dateList[0], startDateList, 3, 16, '.');
    uStrListGet(startList[1], startTimeList, 3, 16, ':');
    startTime = imApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);

    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 3, 32, ' ');

        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(dateList[1], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = imApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
    }
    else
    {
        endTime = time(NULL);
    }

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "access_log");
    uParaAddString(&typeItem, "cmd", "get");
    uParaAddString(&typeItem, "condition", "datetime");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    //添加根据开始/结束时间查询过人记录接口
    searchResult = relayLogsFaceInfoSearchByTime(subtypeStr, startTime, endTime, 100, 0);

    if (NULL != searchResult)
    {
        uParaAddInt(&responseData, "total", searchResult->row);
        uParaAddString(&responseData, "code", "200");

        for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
        {
            logDataItem = cJSON_CreateObject();
            cJSON_AddStringToObject(logDataItem, "id", searchResult->result[i]);
            cJSON_AddStringToObject(logDataItem, "faceID", searchResult->result[i+11]);
            
            cJSON_AddStringToObject(logDataItem, "userName", searchResult->result[i+5]);
            cJSON_AddStringToObject(logDataItem, "extra", searchResult->result[i+6]);
            //pictureData
            imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
            cJSON_AddStringToObject(logDataItem, "pictureData", buffer);
            //snapshotData
            memset(buffer, 0 ,sizeof(buffer));
            imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
            cJSON_AddStringToObject(logDataItem, "snapshotData", buffer);
            memset(buffer, 0 ,sizeof(buffer));
            imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
            cJSON_AddStringToObject(logDataItem, "faceData", buffer);
            sprintf(relayStr,"%d",atoi(searchResult->result[i+1])+1);
            cJSON_AddStringToObject(logDataItem, "relay", relayStr);
            cJSON_AddStringToObject(logDataItem, "openType", searchResult->result[i+2]);
            cJSON_AddStringToObject(logDataItem, "openResult", searchResult->result[i+3]);
            cJSON_AddStringToObject(logDataItem, "openTime", searchResult->result[i+4]);
            cJSON_AddStringToObject(logDataItem, "faceSimilarity", searchResult->result[i+13]);
            cJSON_AddStringToObject(logDataItem, "facePosition", searchResult->result[i+14]);
            if (OK == imRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
            {
                extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
                if (extraJsonInfo)
                {
                    cJSON_AddStringToObject(logDataItem, "extraJson", extraJsonInfo);
                    free(extraJsonInfo);
                }
            }
            else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
            {
                extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
                if (extraJsonInfo)
                {
                    cJSON_AddStringToObject(logDataItem, "extraJson", extraJsonInfo);
                    free(extraJsonInfo);
                }
            }
            else
            {
                cJSON_AddStringToObject(logDataItem, "extraJson", "");
            }

            //reason
            cJSON_AddItemToArray(dataItem, logDataItem);
        }
        egsSearchResultFree(searchResult);
    }
    else
    {
        uParaAddInt(&responseData, "total", 0);
        uParaAddString(&responseData, "code", "200");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}
/**
 * @brief httpApi删除全部过人记录
 * 
 * @return char* 
 */
STATIC char * imPostAccessLogByJsonDelAll(char *subtypeStr)
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;

    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);
    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "access_log");
    uParaAddString(&typeItem, "cmd", "delAll");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);
    if (0 == strcmp(subtypeStr, "success"))
    {
        relayLogsInfoDelByType(RELAY_LOGS_PASS_TABLE);
    }
    else if (0 == strcmp(subtypeStr, "failed"))
    {
        relayLogsInfoDelByType(RELAY_LOGS_STRANGER_TABLE);
    }
    else
    {
        relayLogsInfoDelByType(RELAY_LOGS_PASS_TABLE);
        relayLogsInfoDelByType(RELAY_LOGS_STRANGER_TABLE);
    }

    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    
    return strInfo;
}
/**
 * @brief httpApi通过index删除过人记录
 * 
 * @param logItem 
 * @return STATIC* 
 */
STATIC char * imPostAccessLogByIndexDel(cJSON *logItem, char *subtypeStr)
{
    imTableExecResult_e ret = 0;
    relayLogsDelInfo_t delInfo;
    int32_t limit = 0;
    int32_t faceTotal = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    char typeStr[64] = {0};
    char indexList[2][8];

    if(NULL == logItem)
    {
        return NULL;
    }

    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);
    memset(&delInfo,0,sizeof(relayLogsDelInfo_t));
    imGetItemValueFromObject("index", typeStr, sizeof(typeStr), logItem);
    uStrListGet(typeStr, indexList, 2, 8, '-');
    if(atoi(indexList[1]) > atoi(indexList[0]))
    {
        limit = atoi(indexList[1]) - atoi(indexList[0]);
    }
    else if(atoi(indexList[1]) == atoi(indexList[0]))
    {
        limit = 0;
    }
    else
    {
        return NULL;
    }
    delInfo.type = RELAY_LOGS_DELETE_BY_INDEX;
    delInfo.limit = limit+1;
    delInfo.offset = atoi(indexList[0])-1;
    if (0 == strcmp(subtypeStr, "success"))
    {
        faceTotal = relayLogsListTotalGetByType(RELAY_LOGS_PASS_TABLE);
        uStrSafeCopy(delInfo.tableName,sizeof(delInfo.tableName),PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
    }
    else if (0 == strcmp(subtypeStr, "failed"))
    {
        faceTotal = relayLogsListTotalGetByType(RELAY_LOGS_STRANGER_TABLE);
        uStrSafeCopy(delInfo.tableName,sizeof(delInfo.tableName),STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
    }
    else
    {
        //do nothing
    }
    ret = relayLogsDel(&delInfo);
    if(IM_TABLE_SUCCESS != ret)
    {
        return NULL;
    }
    faceTotal = atoi(indexList[1]) <= faceTotal ? (limit+1):(faceTotal-atoi(indexList[0])+1);
    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "access_log");
    uParaAddString(&typeItem, "cmd", "del");
    uParaAddString(&typeItem, "condition", "index");

    uParaAddInt(&responseData, "total", faceTotal);
    cJSON_AddItemToObject(responseData, "data", dataItem);

    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    return strInfo;
}
/**
 * @brief httpApi通过时间段删除过人记录
 * 
 * @param logItem 时间短数据
 * @return STATIC* 
 */
STATIC char * imPostAccessLogByDatetimeDel(cJSON *logItem, char *subtypeStr)
{
    imTableExecResult_e ret = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    sDbResult_t *searchResult = NULL;
    char *strInfo = NULL;
    char typeStr[64] = {0};
    char dateList[3][32];
    char startList[3][32];
    char endList[3][32];
    char startDateList[3][16];
    char startTimeList[3][16];
    char endDateList[3][16];
    char endTimeList[3][16];
    int startTime = 0;
    int endTime = 0;
    if(NULL == logItem)
    {
        return NULL;
    }
    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    uParaAddObject(&responseData, "type", &typeItem);
    cJSON_AddItemToObject(responseData, "data", dataItem);
    uParaAddString(&typeItem, "item", "access_log");
    uParaAddString(&typeItem, "cmd", "del");
    uParaAddString(&typeItem, "condition", "datetime");
    uParaAddString(&responseData, "code", "200");
    
    imGetItemValueFromObject("datetime", typeStr, sizeof(typeStr), logItem);

    memset(dateList, 0, sizeof(dateList));
    uStrListGet(typeStr, dateList, 2, 32, '-');
    uStrListGet(dateList[0], startList, 2, 32, ' ');

    memset(startDateList, 0, sizeof(startDateList));
    memset(startTimeList, 0, sizeof(startTimeList));
    uStrListGet(dateList[0], startDateList, 3, 16, '.');
    uStrListGet(startList[1], startTimeList, 3, 16, ':');
    startTime = imApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);
    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 3, 32, ' ');

        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(dateList[1], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = imApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
    }
    else
    {
        endTime = time(NULL);
    }
    searchResult = relayLogsFaceInfoSearchByTime(subtypeStr, startTime, endTime, 0, 0);
    if (NULL != searchResult)
    {
        uParaAddInt(&responseData, "total", searchResult->row);
        egsSearchResultFree(searchResult);

        relayLogsDelInfo_t delInfo;
        memset(&delInfo, 0, sizeof(relayLogsDelInfo_t));
        delInfo.type = RELAY_LOGS_DELETE_BY_DATETIME;
        delInfo.startTime = startTime;
        delInfo.endTime = endTime;

        if (0 == strcmp(subtypeStr, "success"))
        {
            uStrSafeCopy(delInfo.tableName,sizeof(delInfo.tableName),PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
        }
        else if (0 == strcmp(subtypeStr, "failed"))
        {
            uStrSafeCopy(delInfo.tableName,sizeof(delInfo.tableName),STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
        }
        else
        {
            //do nothing
        }
        ret = relayLogsDel(&delInfo);
        if(IM_TABLE_SUCCESS != ret)
        {
            cJSON_Delete(responseData);
            return NULL;
        }
    }
    else
    {
        uParaAddInt(&responseData, "total", 0);
    }
    
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}
/**
 * @brief httpApi删除全部开门日志
 * 
 * @return char* 
 */
STATIC char * imPostDeviceLogByJsonDelAll()
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;

    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);
    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "device_log");
    uParaAddString(&typeItem, "cmd", "delAll");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    relayLogsInfoClean();

    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    
    return strInfo;
}

/**
 * @brief httpApi通过index删除开门日志
 * 
 * @return char* 
 */
STATIC char * imPostDeviceLogByindexDel(cJSON *logItem)
{
    imTableExecResult_e ret = 0;
    int32_t limit = 0;
    int32_t Total = 0;
    relayLogsDelInfo_t delInfo;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    char typeStr[64] = {0};
    char indexList[2][8];

    if(NULL == logItem)
    {
        return NULL;
    }

    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);
    Total = relayLogsListTotalGetByType(RELAY_LOGS_NORMAL_TABLE);
    imGetItemValueFromObject("index", typeStr, sizeof(typeStr), logItem);
    uStrListGet(typeStr, indexList, 2, 8, '-');
    if(atoi(indexList[1]) > atoi(indexList[0]))
    {
        limit = atoi(indexList[1]) - atoi(indexList[0]);
    }
    else if(atoi(indexList[1]) == atoi(indexList[0]))
    {
        limit = 0;
    }
    else
    {
        return NULL;
    }
    memset(&delInfo,0,sizeof(relayLogsDelInfo_t));
    delInfo.type = RELAY_LOGS_DELETE_BY_INDEX;
    delInfo.limit = limit+1;
    delInfo.offset = atoi(indexList[0])-1;
    uStrSafeCopy(delInfo.tableName,sizeof(delInfo.tableName),NORMAL_RELAY_LOGS_TABLE_NAME_STR);
    ret = relayLogsDel(&delInfo);
    if(IM_TABLE_SUCCESS != ret)
    {
        return NULL;
    }
    Total = atoi(indexList[1]) <= Total ? (limit+1):(Total-atoi(indexList[0])+1);
    
    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "device_log");
    uParaAddString(&typeItem, "cmd", "del");
    uParaAddString(&typeItem, "condition", "index");

    uParaAddInt(&responseData, "total", Total);
    cJSON_AddItemToObject(responseData, "data", dataItem);

    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    return strInfo;
}

char *imPostDeviceByJson(cJSON *dooropenItem)
{
    char relayStr[8] = {0};
    char actionStr[64] = {0};
    char modeStr[64] = {0};
    char *strInfo = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    egsRelayOpenInfo_t openInfo;
    cJSON *typeItem = NULL;

    memset(&openInfo, 0, sizeof(openInfo));

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "relayCtrl");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    imGetItemValueFromObject("relay", relayStr, sizeof(relayStr), dooropenItem);
    imGetItemValueFromObject("action", actionStr, sizeof(actionStr), dooropenItem);
    imGetItemValueFromObject("mode", modeStr, sizeof(modeStr), dooropenItem);
    
    if (0 == strcasecmp(relayStr, "all"))
    {
        openInfo.relayIndex = RELAY_ALL;
    }
    else
    {
       switch (atoi(relayStr))
       {
            case 1:
            {
                openInfo.relayIndex = RELAY_1;
                break;
            }
            case 2:
            {
                openInfo.relayIndex = RELAY_2;
                break;
            }
            case 3:
            {
                openInfo.relayIndex = RELAY_ALL;
                break;
            }
            default:
            {
                break;
            }
        }
   }
   openInfo.type = RELAY_OPEN_TYPE_HTTP_API;

    if (0 == strcmp(actionStr, "on"))
    {
        if (0 == strcmp(modeStr, "long"))
        {
            openInfo.isAlways = 1;
        }
        else
        {
            /*do nothing*/
        }
        egsInformRelayOpen(&openInfo);
    }
    else
    {
        egsInformRelayClose(&openInfo);
    }
    //opendoor
    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imPostSetTimeByJson(cJSON *timeItem)
{
    char timeStr[32] = {0};
    char timeZoneStr[64] = {0};
    char *strInfo = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char dateList[2][32];
    char setDateList[3][16];
    char setTimeList[3][16];
    time_t timeStamp = 0;
    struct tm* timeInfo;
    char buffer[128] = {0};

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "time");
    uParaAddString(&typeItem, "cmd", "set");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    imGetItemValueFromObject("time", timeStr, sizeof(timeStr), timeItem);
    imGetItemValueFromObject("timeZone", timeZoneStr, sizeof(timeZoneStr), timeItem);

    if (0 < strlen(timeZoneStr))
    {
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_TIME_ZONE_NAME, timeZoneStr);
    }

    if (0 < strlen(timeStr))
    {
        timeStamp = strtol(timeStr, NULL, 0);

        timeInfo = localtime(&timeStamp);
        strftime(buffer,sizeof(buffer),"%Y/%m/%d %H:%M:%S",timeInfo);

        memset(dateList, 0, sizeof(dateList));
        memset(setDateList, 0, sizeof(setDateList));
        memset(setTimeList, 0, sizeof(setTimeList));
        uStrListGet(buffer, dateList, 2, 32, ' ');
        uStrListGet(dateList[0], setDateList, 3, 16, '/');
        uStrListGet(dateList[1], setTimeList, 3, 16, ':');

        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "0");
        tmSettingTimeManual(atoi(setDateList[0]), atoi(setDateList[1])-1, atoi(setDateList[2]), atoi(setTimeList[0]), atoi(setTimeList[1]), atoi(setTimeList[2]), 0);
    }

    if (OK == configApplySave())
    {
        uParaAddString(&responseData, "code", "200");
    }
    else
    {
        uParaAddString(&responseData, "code", "406");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imPostGetDeviceByJson()
{
    char macStr[40] = {0};
    char buf[32] = {0};
    char sn[40] = {0};
    char addressStr[40] = {0};
    uint32_t activeIp = 0;
    char *strInfo = NULL;
    cJSON *responseData = NULL;
    cJSON *typeItem = NULL;

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "device_info");
    uParaAddString(&typeItem, "cmd", "get");

    nmGetMacAddress(macStr,NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    sysInfoGetAddress(addressStr,sizeof(addressStr));
    activeIp = nmGetActiveIp(NULL);
    imInetNtoa(activeIp, buf, sizeof(buf));
    sysInfoSnGet(sn, sizeof(sn));

    uParaAddString(&responseData, "macStr", macStr);
    uParaAddString(&responseData, "ipAddr", buf);
    uParaAddString(&responseData, "addressStr", addressStr);
    uParaAddString(&responseData, "sn", sn);

    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

STATIC int32_t imApiProductGetPersionsInfoProcess(int32_t socket, const char *clientIp, char *query)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = imGetPersionsInfoByJson();
    
    if (strData == NULL)
    {
        imApiSendResult(socket, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (socket, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(socket, strData, strlen(strData));

    uFree(strData);
    return OK;
}

STATIC int32_t imApiProductGetAccessLogInfoProcess(int32_t socket, const char *clientIp, char *query)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = imGetAccessLogInfoByJson();
    
    if (strData == NULL)
    {
        imApiSendResult(socket, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (socket, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(socket, strData, strlen(strData));

    uFree(strData);
    return OK;
}

STATIC int32_t imApiProductGetConfigDataProcess(int32_t socket, const char *clientIp, char *query)
{
    char *strData = NULL;
    int32_t pFileLen = 0;
    char msgLenStr[8] = {0};

    pFileLen = configFileDataGet(&strData, 3);
    if (strData == NULL)
    {
        imApiSendResult(socket, IM_ERRORCODE_500, "");
        return OK;
    }

    *(strData+pFileLen) = '\0';

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", pFileLen);
    HTTP11_RESP_SendMsgHdr (socket, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(socket, strData, strlen(strData));

    uFree(strData);
    return OK;
}

int32_t imGetPeopleAllByJson(int32_t socket)
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    char msgLenStr[8] = {0};
    int faceNums = 0;
    int cardNums = 0;
    int personNums = 0;
    int qrCodeNums = 0;
    char faceNumStr[8] = {0};
    char cardNumStr[8] = {0};
    char personNumStr[8] = {0};
    char qrCodeNumStr[8] = {0};

    responseData = cJSON_CreateObject();
    dataItem = cJSON_CreateObject();
    if (NULL == responseData || NULL == dataItem)
    {
        return NULL;
    }

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "people_all");
    
    uParaAddObject(&responseData, "data", &dataItem);

    faceNums = egsFaceListTotalGet();
    cardNums = egsCardListTotalGet();
    personNums = egsPersonListTotalGet();
    qrCodeNums = egsQrCodeListTotalGet();
    snprintf(faceNumStr, sizeof(faceNumStr), "%d", faceNums);
    snprintf(cardNumStr, sizeof(cardNumStr), "%d", cardNums);
    snprintf(personNumStr, sizeof(personNumStr), "%d", personNums);
    snprintf(qrCodeNumStr, sizeof(qrCodeNumStr), "%d", qrCodeNums);
    uParaAddString(&dataItem, "faceNums", faceNumStr);
    uParaAddString(&dataItem, "cardNums", cardNumStr);
    uParaAddString(&dataItem, "qrCodeNums", qrCodeNumStr);
    uParaAddString(&dataItem, "personNums", personNumStr);

    uParaAddString(&responseData, "code", "200");

    strInfo = cJSON_Print(responseData);
    if (strInfo == NULL)
    {
        imApiSendResult(socket, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (socket, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(socket, strInfo, strlen(strInfo));
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
    cJSON_Delete(responseData);
    uFree(strInfo);
    strInfo = NULL;
    return OK;
}

/*--------------------------Record--------------------------*/
STATIC int32_t imApiAddPersonsByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = imAddPersonsByJson(array);
    
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));

    uFree(strData);
    return OK;
}

STATIC int32_t imApiAddPeopleByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = imAddPeopleByJson(array);
    
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t imApiDelPersonsByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = imDelPersonsByJson(array);
    
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t imApiDelPeopleByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = imDelPeopleByJson(array, condition);
    
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t imApiGetPersonsByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = imGetPersonsByJson(array, condition);
    
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    uFree(strData);
    return OK;
}

STATIC int32_t imApiGetPeopleByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = imGetPeopleByJson(array, condition);
    
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    uFree(strData);
    return OK;
}

STATIC int32_t imApiModifyPersonsByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = imModifyPersonsByJson(array);
    
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t imApiModifyPeopleByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = imModifyPeopleByJson(array, condition);
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    strData = NULL;
    return OK;
}

STATIC int32_t imApiPostPersonsProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    status_t status = ERROR;
    cJSON * typeItem = NULL;
    cJSON * subType = NULL;
    cJSON * responseData = NULL;
    cJSON * dataItem = NULL;
    char *strInfo = NULL;
    char cmdStr[64] = {0};
    char msgLenStr[16] = {0};
    char conditionStr[64] = {0};
    char *strData = NULL;

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        if (NULL==typeItem)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "");
            return ERROR;
        }
        logInfo(imHttpApiLogName, "%s json type get success",__FUNCTION__);
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        logDebug(imHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
        if(0 == strcmp(cmdStr, "delAll"))
        {
            char msgLenStr[16] = {0};
            strData = imDelAllPersonsByJson(cJSON_GetObjectItem(root, "persons"));
            if (strData == NULL)
            {
                imApiSendResult(param->sock, IM_ERRORCODE_500, "");
                return OK;
            }            
            memset(msgLenStr, 0, sizeof(msgLenStr));
            snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
            HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
            HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
            //logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
            uFree(strData);
            return OK;
        }

        subType = cJSON_GetObjectItem(root, "persons");
        if (NULL == subType)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "");
            return ERROR;
        }
        logInfo(imHttpApiLogName, "%s json subType get success",__FUNCTION__);
        if (0 == strcmp(cmdStr, "add"))
        {
            return imApiAddPersonsByJson(param->sock, subType);
        }
        else if(0 == strcmp(cmdStr, "del"))
        {
            return imApiDelPersonsByJson(param->sock, subType);
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(imHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,strData);
            return imApiGetPersonsByJson(param->sock, subType, conditionStr);
        }
        else if(0 == strcmp(cmdStr, "modify"))
        {
            return imApiModifyPersonsByJson(param->sock, subType);
        }
    }
    logDebug(imHttpApiLogName, "%s json parse error",__FUNCTION__);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    return OK;
}

STATIC int32_t imApiPostPeopleProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    status_t status = ERROR;
    cJSON * typeItem = NULL;
    cJSON * subType = NULL;
    cJSON * responseData = NULL;
    cJSON * dataItem = NULL;
    char *strInfo = NULL;
    char cmdStr[64] = {0};
    char msgLenStr[16] = {0};
    char conditionStr[64] = {0};

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        if (NULL==typeItem)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "");
            return ERROR;
        }
        logInfo(imHttpApiLogName, "%s json type get success",__FUNCTION__);
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        logDebug(imHttpApiLogName, "%s cmdStr is :(%s)",__FUNCTION__,cmdStr);
        if(0 == strcmp(cmdStr, "delAll"))
        {
            egsFaceInfoDelAll();
            egsPersonInfoDelAll();
            egsQrCodeInfoDelAll();
            egsCardInfoDelAll();            
            responseData = cJSON_CreateObject();
            
            typeItem = cJSON_CreateObject();
            uParaAddObject(&responseData, "type", &typeItem);
            uParaAddString(&typeItem, "item", "people");
            uParaAddString(&typeItem, "cmd", "delAll");
            
            dataItem = cJSON_CreateArray();
            cJSON_AddItemToObject(responseData, "data", dataItem);
            uParaAddString(&responseData, "code", "200");
            
            strInfo = cJSON_Print(responseData);
            cJSON_Delete(responseData);

            memset(msgLenStr, 0, sizeof(msgLenStr));
            snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
            HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
            HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
            logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
            uFree(strInfo);
            strInfo = NULL;
            return OK;
        }
        else if(0 == strcmp(cmdStr, "peopleAll"))
        {
            imGetPeopleAllByJson(param->sock);
        }

        subType = cJSON_GetObjectItem(root, "people");
        if (NULL == subType)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "");
            return ERROR;
        }
        logInfo(imHttpApiLogName, "%s json subType get success",__FUNCTION__);
        if (0 == strcmp(cmdStr, "add"))
        {
            return imApiAddPeopleByJson(param->sock, subType);
        }
        else if(0 == strcmp(cmdStr, "del"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(imHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            return imApiDelPeopleByJson(param->sock, subType, conditionStr);
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(imHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            return imApiGetPeopleByJson(param->sock, subType, conditionStr);
        }
        else if(0 == strcmp(cmdStr, "modify"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(imHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            return imApiModifyPeopleByJson(param->sock, subType, conditionStr);
        }
    }

    imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    return OK;
}

/*--------------------------Record--------------------------*/
/*
STATIC void imApiPostRecordProcess(int32_t sock, char *data)
{
    cJSON * root = NULL;
    cJSON * dataItem = NULL;
    relayLogsInfo_t info;
    char relayStr[8] = {0};
    char openTypeStr[8] = {0};
    char openResultStr[8] = {0};
    char openTimeStr[8] = {0};
    status_t status = ERROR;

    root = cJSON_Parse(data);
    if (root)
    {
        dataItem = cJSON_GetObjectItem(root, "data");
        if (NULL==dataItem)
        {
            imApiSendResult(sock, IM_ERRORCODE_301, "");
            return;
        }

        if (cJSON_Array == dataItem->type)
        {
            dataItem = cJSON_GetArrayItem(dataItem, 0);
        }

        memset(&info, 0, sizeof(relayLogsInfo_t));
        //getItemValueFromObject("id", info.id, sizeof(info.id), array);
        imGetItemValueFromObject("relay", relayStr, sizeof(relayStr), dataItem);
        info.relay = atoi(relayStr);
        imGetItemValueFromObject("openType", openTypeStr, sizeof(openTypeStr), dataItem);
        info.openType = atoi(openTypeStr);
        imGetItemValueFromObject("openResult", openResultStr, sizeof(openResultStr), dataItem);
        info.openResult = atoi(openResultStr);
        imGetItemValueFromObject("openTime", openTimeStr, sizeof(openTimeStr), dataItem);
        info.openTime = atoi(openTimeStr);
        imGetItemValueFromObject("userName", info.userName, sizeof(info.userName), dataItem);
        imGetItemValueFromObject("extra", info.extra, sizeof(info.extra), dataItem);

        imGetItemValueFromObject("pictureData", info.recordPic, sizeof(info.recordPic), dataItem);
        imGetItemValueFromObject("snapshotData", info.currentPic, sizeof(info.currentPic), dataItem);

        //getItemValueFromObject("reason", info.reason, sizeof(info.reason), dataItem);

        status = relayLogsInfoAdd(&info);
    }

    if (status < 0)
    {
        imApiSendResult(sock, IM_ERRORCODE_301, "");
    }
    else
    {
        imApiSendResult(sock, IM_SUCCESSCODE_200, "");
    }
}
*/
/*--------------------Config--------------------*/
STATIC int32_t imApiPostConfigProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    cJSON * typeItem = NULL;
    char cmdStr[64] = {0};
    char *strData = NULL;
    char msgLenStr[8] = {0};
    cJSON *array = NULL;

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        if (NULL==typeItem)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            return ERROR;
        }

        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        array = cJSON_GetObjectItem(root, "config");

        strData = imPostConfigByJson(cmdStr, array);
        
        if (strData == NULL)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_500, "");
            return ERROR;
        }
        
        snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
        HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
        HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));

        uFree(strData);
    }
    
    imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    return OK;
}

STATIC int32_t imApiPostAccessLogProcess(mtHttpPostParam_t *param)
{
    cJSON * typeItem = NULL;
    cJSON * root = NULL;
    cJSON * logItem = NULL;
    char cmdStr[64] = {0};
    char conditionStr[64] = {0};
    char subtypeStr[64] = {0};
    char *strData = NULL;
    char msgLenStr[8] = {0};
    if (NULL == param || NULL == param->data)
    {
       return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
        imGetItemValueFromObject("subtype", subtypeStr, sizeof(subtypeStr), typeItem);
        logItem = cJSON_GetObjectItem(root, "accessLog");
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        return OK;
    }

    if (0 == strcmp(cmdStr, "get"))
    {
        if(0 == strcmp(conditionStr, "index"))
        {
            strData = imGetPostAccessLogByIndex(root, subtypeStr);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = imPostAccessLogByJson(logItem, subtypeStr);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(imHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            return OK;
        }
    }
    else if (0 == strcmp(cmdStr, "delAll"))
    {
        strData = imPostAccessLogByJsonDelAll(subtypeStr);
    }
    else if (0 == strcmp(cmdStr, "del"))
    {
        if(0 == strcmp(conditionStr, "index"))
        {
            strData = imPostAccessLogByIndexDel(logItem, subtypeStr);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = imPostAccessLogByDatetimeDel(logItem, subtypeStr);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(imHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            return OK;
        }
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        logError(imHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,cmdStr);
        return OK;
    }
    if (strData == NULL)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        return OK;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
    logDebug(imHttpApiLogName, "%s strlen(strData) = %d",__FUNCTION__,strlen(strData));
    uFree(strData);
    return OK;
}

char* imPostDeviceLogDelAllByJson()
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;

    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);
    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "device_log");
    uParaAddString(&typeItem, "cmd", "delAll");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    relayLogsInfoClean();

    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    
    return strInfo;
}

/**
 * @brief httpApi通过时间段删除过人记录
 * 
 * @param logItem 时间短数据
 * @return STATIC* 
 */
STATIC char * imPostDeviceLogByDatetimeDel(cJSON *logItem)
{
    imTableExecResult_e ret = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    sDbResult_t *searchResult = NULL;
    char *strInfo = NULL;
    char typeStr[64] = {0};
    char dateList[2][32];
    char startList[2][32];
    char endList[2][32];
    char startDateList[3][16];
    char startTimeList[3][16];
    char endDateList[3][16];
    char endTimeList[3][16];
    int startTime = 0;
    int endTime = 0;
    if(NULL == logItem)
    {
        return NULL;
    }
    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == typeItem || NULL == dataItem)
    {
        return NULL;
    }
    uParaAddObject(&responseData, "type", &typeItem);
    cJSON_AddItemToObject(responseData, "data", dataItem);
    uParaAddString(&typeItem, "item", "device_log");
    uParaAddString(&typeItem, "cmd", "del");
    uParaAddString(&typeItem, "condition", "datetime");
    uParaAddString(&responseData, "code", "200");
    
    imGetItemValueFromObject("datetime", typeStr, sizeof(typeStr), logItem);

    memset(dateList, 0, sizeof(dateList));
    uStrListGet(typeStr, dateList, 2, 32, '-');
    uStrListGet(dateList[0], startList, 2, 32, ' ');

    memset(startDateList, 0, sizeof(startDateList));
    memset(startTimeList, 0, sizeof(startTimeList));
    uStrListGet(dateList[0], startDateList, 3, 16, '.');
    uStrListGet(startList[1], startTimeList, 3, 16, ':');
    startTime = imApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);
    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 3, 32, ' ');

        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(dateList[1], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = imApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
    }
    else
    {
        endTime = time(NULL);
    }
    searchResult = relayLogsAllInfoSearchByTime(startTime,endTime);
    if (NULL != searchResult)
    {
        uParaAddInt(&responseData, "total", searchResult->row);
        egsSearchResultFree(searchResult);

        relayLogsDelInfo_t delInfo;
        memset(&delInfo,0,sizeof(relayLogsDelInfo_t));
        delInfo.type = RELAY_LOGS_DELETE_BY_DATETIME;
        delInfo.startTime = startTime;
        delInfo.endTime = endTime;
        delInfo.limit = searchResult->row;
        uStrSafeCopy(delInfo.tableName,sizeof(delInfo.tableName),NORMAL_RELAY_LOGS_TABLE_NAME_STR);
        ret = relayLogsDel(&delInfo);
        if(IM_TABLE_SUCCESS != ret)
        {
            uParaAddInt(&responseData, "total", 0);
        }
    }
    else
    {
        uParaAddInt(&responseData, "total", 0);
    }
    
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imPostDeviceLogsInfoByJson(cJSON *root)
{
    cJSON * typeItem = NULL;
    cJSON * dooropenItem = NULL;
    cJSON * responseData = NULL;
    cJSON * returnType = NULL;
    cJSON * dataItem = NULL;
    cJSON *logsDataItem = NULL;
    char cmdStr[64] = {0};
    char relayStr[32];
    char *strInfo = NULL;
    char *condition = NULL;
    char conditionStr[64] = {0};
    char *indexStr= NULL;
    char indexList[2][8];
    char numsList[2][8];
    int16_t result = ERROR;
    char buffer[IM_PIC_BASE64] = {'\0'};
    sDbResult_t *searchResult = NULL;
    int total = 0;
    int i = 0, j, offset = 0;
    char *extraJsonInfo = NULL;
    if (NULL == root)
    {
            return NULL;
    }
    typeItem = cJSON_GetObjectItem(root, "type");
    dooropenItem = cJSON_GetObjectItem(root, "deviceLog");
    if (NULL == typeItem || NULL == dooropenItem)
    {
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    responseData = cJSON_CreateObject();
    returnType = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        return NULL;
    }
    uParaAddObject(&responseData, "type", &returnType);
    cJSON_AddItemToObject(responseData, "data", dataItem);
    uParaAddString(&returnType, "item", "deviceLog");
    uParaAddString(&returnType, "condition", "index");
    uParaAddString(&returnType, "cmd", "get");   
    total = cJSON_GetArraySize(dooropenItem);
    for(i=0; i<total; i++)
    {
        cJSON *devicelogsObject = NULL;
        devicelogsObject = cJSON_GetArrayItem(dooropenItem, i);
        if(NULL == devicelogsObject)
        {
           cJSON_Delete(responseData);
           return NULL;
        }
        imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);      
        if(conditionStr && 0==strcmp(conditionStr, "index"))
        {
            indexStr = cJSON_Print(devicelogsObject);         
            memset(indexList, 0, sizeof(indexList));
            uStrListGet(indexStr, indexList, 2, 8, '-');
            if (strchr(indexList[0], '-') != NULL)
            {
                memset(numsList, 0, sizeof(numsList));
                uStrListGet(indexList[0], numsList, 2, 8, '-');
                searchResult = relayLogsAllInfoSearch(SORT_INVALID,atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
            }
            else if (TRUE == uStrIsDigit(indexList[0]) && atoi(indexList[0]) > 0)
            {
                searchResult = relayLogsAllInfoSearch(SORT_INVALID, 1, atoi(indexList[0])-1);
            }
            
            if (NULL==searchResult)
            {
                uParaAddInt(&responseData, "total", 0);
                uParaAddString(&responseData, "code", "200");
                strInfo = cJSON_Print(responseData);
                cJSON_Delete(responseData);
                return strInfo;
            }
            uParaAddInt(&responseData, "total", searchResult->row);
            uParaAddString(&responseData, "code", "200");
            for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
            {
                 logsDataItem = cJSON_CreateObject();
                 cJSON_AddStringToObject(logsDataItem, "id", searchResult->result[i]); 
                 cJSON_AddStringToObject(logsDataItem, "faceID", searchResult->result[i+11]);
                 cJSON_AddStringToObject(logsDataItem, "userName", searchResult->result[i+5]);
                 cJSON_AddStringToObject(logsDataItem, "extra", searchResult->result[i+6]);
                 //pictureData
                 imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
                 cJSON_AddStringToObject(logsDataItem, "pictureData", buffer);
                 //snapshotData
                 memset(buffer, 0 ,sizeof(buffer));
                 imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
                 cJSON_AddStringToObject(logsDataItem, "snapshotData", buffer);
                 memset(buffer, 0 ,sizeof(buffer));
                 imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
                 cJSON_AddStringToObject(logsDataItem, "faceData", buffer);
                 cJSON_AddNumberToObject(logsDataItem, "relay", atoi(searchResult->result[i+1])+1);
                 cJSON_AddStringToObject(logsDataItem, "openType", searchResult->result[i+2]);
                 cJSON_AddStringToObject(logsDataItem, "openResult", searchResult->result[i+3]);
                 cJSON_AddStringToObject(logsDataItem, "openTime", searchResult->result[i+4]);
                 cJSON_AddStringToObject(logsDataItem, "reason", searchResult->result[i+10]);
                 cJSON_AddStringToObject(logsDataItem, "faceSimilarity", searchResult->result[i+13]);
                 cJSON_AddStringToObject(logsDataItem, "facePosition", searchResult->result[i+14]);
                 if (OK == imRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
                 {
                     extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
                     if (extraJsonInfo)
                     {
                         cJSON_AddStringToObject(logsDataItem, "extraJson", extraJsonInfo);
                         free(extraJsonInfo);
                     }
                 }
                 else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
                 {
                     extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
                     if (extraJsonInfo)
                     {
                         cJSON_AddStringToObject(logsDataItem, "extraJson", extraJsonInfo);
                         free(extraJsonInfo);
                     }
                 }
                 else
                 {
                     cJSON_AddStringToObject(logsDataItem, "extraJson", "");
                 }
                 cJSON_AddItemToArray(dataItem, logsDataItem);
            }
            egsSearchResultFree(searchResult);
        }
        else
        {
            uParaAddInt(&responseData, "total", 0);
            uParaAddString(&responseData, "code", "404");
        }
        strInfo = cJSON_Print(responseData);
        cJSON_Delete(responseData);
        return strInfo;
}
}

STATIC char *imPostDeviceLogsInfoByDatetimeGet(cJSON *logItem)
{
    int i = 0;
    int startTime = 0;
    int endTime = 0;
    sDbResult_t *searchResult = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *logsDataItem = NULL;
    char *strInfo = NULL;
    char typeStr[64] = {0};
    char dateList[2][32];
    char startList[2][32];
    char endList[2][32];
    char startDateList[3][16];
    char startTimeList[3][16];
    char endDateList[3][16];
    char endTimeList[3][16];
    char buffer[IM_PIC_BASE64] = {'\0'};
    char *extraJsonInfo = NULL;
    
    if(NULL == logItem)
    {
        return NULL;
    }
    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    
    uParaAddObject(&responseData, "type", &typeItem);
    cJSON_AddItemToObject(responseData, "data", dataItem);
    uParaAddString(&typeItem, "item", "device_log");
    uParaAddString(&typeItem, "cmd", "get");
    uParaAddString(&typeItem, "condition", "datetime");
    uParaAddString(&responseData, "code", "200");
    
    imGetItemValueFromObject("datetime", typeStr, sizeof(typeStr), logItem);

    memset(dateList, 0, sizeof(dateList));
    uStrListGet(typeStr, dateList, 2, 32, '-');
    uStrListGet(dateList[0], startList, 2, 32, ' ');

    memset(startDateList, 0, sizeof(startDateList));
    memset(startTimeList, 0, sizeof(startTimeList));
    uStrListGet(dateList[0], startDateList, 3, 16, '.');
    uStrListGet(startList[1], startTimeList, 3, 16, ':');
    startTime = imApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);
    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 3, 32, ' ');

        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(dateList[1], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = imApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
    }
    else
    {
        endTime = time(NULL);
    }
    searchResult = relayLogsAllInfoSearchByTime(startTime, endTime);
    if (NULL==searchResult)
    {
        uParaAddInt(&responseData, "total", 0);
        uParaAddString(&responseData, "code", "200");
        strInfo = cJSON_Print(responseData);
        cJSON_Delete(responseData);
        return strInfo;
    }
    uParaAddInt(&responseData, "total", searchResult->row);
    uParaAddString(&responseData, "code", "200");
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        logsDataItem = cJSON_CreateObject();
        cJSON_AddStringToObject(logsDataItem, "id", searchResult->result[i]); 
        cJSON_AddStringToObject(logsDataItem, "faceID", searchResult->result[i+11]);
        cJSON_AddStringToObject(logsDataItem, "userName", searchResult->result[i+5]);
        cJSON_AddStringToObject(logsDataItem, "extra", searchResult->result[i+6]);
        //pictureData
        imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
        cJSON_AddStringToObject(logsDataItem, "pictureData", buffer);
        //snapshotData
        memset(buffer, 0 ,sizeof(buffer));
        imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
        cJSON_AddStringToObject(logsDataItem, "snapshotData", buffer);
        memset(buffer, 0 ,sizeof(buffer));
        imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
        cJSON_AddStringToObject(logsDataItem, "faceData", buffer);
        cJSON_AddStringToObject(logsDataItem, "relay", searchResult->result[i+1]);
        cJSON_AddStringToObject(logsDataItem, "openType", searchResult->result[i+2]);
        cJSON_AddStringToObject(logsDataItem, "openResult", searchResult->result[i+3]);
        cJSON_AddStringToObject(logsDataItem, "openTime", searchResult->result[i+4]);
        cJSON_AddStringToObject(logsDataItem, "reason", searchResult->result[i+10]);
        cJSON_AddStringToObject(logsDataItem, "faceSimilarity", searchResult->result[i+13]);
        cJSON_AddStringToObject(logsDataItem, "facePosition", searchResult->result[i+14]);
        if (OK == imRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
        {
            extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
            if (extraJsonInfo)
            {
                cJSON_AddStringToObject(logsDataItem, "extraJson", extraJsonInfo);
                free(extraJsonInfo);
            }
        }
        else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
        {
            extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
            if (extraJsonInfo)
            {
                cJSON_AddStringToObject(logsDataItem, "extraJson", extraJsonInfo);
                free(extraJsonInfo);
            }
        }
        else
        {
            cJSON_AddStringToObject(logsDataItem, "extraJson", "");
        }
        cJSON_AddItemToArray(dataItem, logsDataItem);
    }
    egsSearchResultFree(searchResult);
    
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

STATIC int32_t imApiPostDeviceLogProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    cJSON * typeItem = NULL;
    cJSON * logItem = NULL;
    char *strData = NULL;
    char msgLenStr[8] = {0};
    char cmdStr[64] = {0};
    char conditionStr[64] = {0};
    if (NULL == param || NULL == param->data)
    {
        return ERROR;
    }
    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
        logItem = cJSON_GetObjectItem(root, "deviceLog");
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        logError(imHttpApiLogName, "%s root json info error\n", __FUNCTION__);
        return OK;
    }

    if (0 == strcmp(cmdStr, "get"))
    {
        if(0 == strcmp(conditionStr, "index"))
        {
            strData = imPostDeviceLogsInfoByJson(root);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = imPostDeviceLogsInfoByDatetimeGet(logItem);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(imHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            return OK;
        }  
    }
    else if(0 == strcmp(cmdStr, "delAll"))
    {
        strData = imPostDeviceLogByJsonDelAll();
    }
    else if(0 == strcmp(cmdStr, "del"))
    {
        if(0 == strcmp(conditionStr, "index"))
        {
            strData = imPostDeviceLogByindexDel(logItem);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = imPostDeviceLogByDatetimeDel(logItem);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(imHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            return OK;
        }

    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        logError(imHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,cmdStr);
        return OK;
    }

    if (strData == NULL)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        logError(imHttpApiLogName, "%s strData == NULL.\n", __FUNCTION__);
        return OK;
    }
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));

    uFree(strData);
    return OK;
}

STATIC int32_t imApiPostDeviceProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    cJSON * typeItem = NULL;
    cJSON * timeItem = NULL;
    cJSON * dataItem = NULL;
    cJSON * dooropenItem = NULL;
    cJSON * responseData = NULL;
    char msgLenStr[8] = {0};
    char cmdStr[64] = {0};
    char *strData = NULL;

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        dooropenItem = cJSON_GetObjectItem(root, "dooropen");
        timeItem = cJSON_GetObjectItem(root, "data");
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        if (0 == strcmp(cmdStr, "reboot"))
        {
            responseData = cJSON_CreateObject();
            typeItem = cJSON_CreateObject();
            uParaAddObject(&responseData, "type", &typeItem);
            uParaAddString(&typeItem, "item", "reboot");
            uParaAddString(&responseData, "code", "200");
            dataItem = cJSON_CreateArray();
            cJSON_AddItemToObject(responseData, "data", dataItem);
            strData = cJSON_Print(responseData);
            cJSON_Delete(responseData);

            vcoreReboot(VCORE_REBOOT_SYS);
        }
        else if (0 == strcmp(cmdStr, "reset"))
        {
            responseData = cJSON_CreateObject();
            typeItem = cJSON_CreateObject();
            uParaAddObject(&responseData, "type", &typeItem);
            uParaAddString(&typeItem, "item", "reset");
            uParaAddString(&responseData, "code", "200");
            dataItem = cJSON_CreateArray();
            cJSON_AddItemToObject(responseData, "data", dataItem);
            strData = cJSON_Print(responseData);
            cJSON_Delete(responseData);

            storageResetAll();
        }
        else if(0 == strcmp(cmdStr, "relayCtrl"))
        {
            strData = imPostDeviceByJson(dooropenItem);
        }
        else if(0 == strcmp(cmdStr, "set"))
        {
            strData = imPostSetTimeByJson(timeItem);
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            strData = imPostGetDeviceByJson();
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        }

        if (strData == NULL)
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_500, "");
            return OK;
        }

        memset(msgLenStr, 0, sizeof(msgLenStr));
        snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
        HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
        HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
        logInfo(imHttpApiLogName, "%s strData = %s",__FUNCTION__,strData);
        uFree(strData);
        return OK;
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    }
    return OK;
}

int32_t imParseCardInfoForJson(egsCardInfo_t *cardInfo, cJSON *item)
{
    char userName[32] = {'\0'};
    char status[32] = {'\0'};
    char cardNumber[128] = {'\0'};
    char relay[8] = {'\0'};
    char times[16] = {'\0'};
    cJSON * periodItem = NULL;
    int periodNum = 0, j = 0;


    if (NULL == cardInfo || NULL == item)
    {
        return ERROR;
    }
    imGetItemValueFromObject("name", userName, sizeof(userName), item);
    imGetItemValueFromObject("cardNumber", cardNumber, sizeof(cardNumber), item);
    imGetItemValueFromObject("status", status, sizeof(status), item);
    imGetItemValueFromObject("refid", cardInfo->refId, sizeof(cardInfo->refId), item);
    imGetItemValueFromObject("relay", relay, sizeof(relay), item);
    imGetItemValueFromObject("times", times, sizeof(times), item);
    cardInfo->times = atoi(times);

    periodItem = cJSON_GetObjectItem(item, "period");
    if (periodItem != NULL)
    {
        periodNum = cJSON_GetArraySize(periodItem);
        for (j = 0; j < periodNum; j++)
        {
            cJSON *periodValue = NULL;
            periodValue = cJSON_GetArrayItem(periodItem, j);
            if (periodValue)
            {
                imPeriodItemCopy(periodValue->valuestring, cardInfo->profile, sizeof(cardInfo->profile));
            }
        }
    }

    if (0 == strcmp(status, "disable"))
    {
        cardInfo->status = EGS_TABLE_DISABLE;
    }
    else if (0 == strcmp(status, "enable"))
    {
        cardInfo->status = EGS_TABLE_ENABLE;
    }
    else if (0 == strcmp(status, "period"))
    {
        cardInfo->status = EGS_TABLE_PERIOD;
    }
    else
    {
        /*do nothing*/
    }
    uStrSafeCopy(cardInfo->name, sizeof(cardInfo->name), userName);
    uStrSafeCopy(cardInfo->cardId, sizeof(cardInfo->cardId), cardNumber);
    time(&cardInfo->issuingTime);
    cardInfo->source = EGS_SOURCE_MANUAL_HTTPAPI;

    if (0 == strcasecmp(relay, "all"))
    {
        cardInfo->relay = RELAY_ALL;
        return OK;
    }
    
    switch (atoi(relay))
    {
        case IM_HTTPAPI_RELAY_1:
        {
            cardInfo->relay = RELAY_1;
            break;
        }
        case IM_HTTPAPI_RELAY_2:
        {
            cardInfo->relay = RELAY_2;
            break;
        }
        case IM_HTTPAPI_RELAY_ALL:
        {
            cardInfo->relay = RELAY_ALL;
            break;
        }
        default:
        {
            break;
        }
    }
    return OK;
}

char *imPostCardInfoByJson(cJSON *root)
{
    cJSON * typeItem = NULL;
    cJSON * dooropenItem = NULL;
    cJSON * responseData = NULL;
    cJSON * returnData = NULL;
    cJSON * returnType = NULL;
    cJSON * dataItem = NULL;
    cJSON *cardDataItem = NULL;
    char refId[64] = {0};
    char cmdStr[64] = {0};
    char relayStr[32];
    char cardNumber[128] = {'\0'};
    egsCardInfo_t info;
    egsCardInfo_t getCardInfo;
    int32_t ret = -1;
    imTableExecResult_e dbRes = 0;
    char *strInfo = NULL;
    char *condition = NULL;
    char conditionStr[64] = {0};
    char *indexStr= NULL;
    char cardIdStr[64] = {0};
    char indexList[2][8];
    char numsList[2][8];
    int32_t result = ERROR;
    char times[16] = {'\0'};
    char reason[16] = {0};
    int32_t res =-1;
    sDbResult_t *searchResult = NULL;
    int total = 0;
    int i = 0, j, offset = 0;
    if (NULL == root)
    {
        return NULL;
    }

    memset(&info, 0, sizeof(egsCardInfo_t));
    memset(&getCardInfo, 0, sizeof(egsCardInfo_t));
    
    typeItem = cJSON_GetObjectItem(root, "type");
    dooropenItem = cJSON_GetObjectItem(root, "card");
    if (NULL == typeItem || NULL == dooropenItem)
    {
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    logDebug(imHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
    responseData = cJSON_CreateObject();

    returnType = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        return NULL;
    }
    uParaAddObject(&responseData, "type", &returnType);
    cJSON_AddItemToObject(responseData, "card", dataItem);
    
    uParaAddString(&returnType, "item", "card");
    
    if (0 == strcmp(cmdStr, "add"))
    {
        uParaAddString(&returnType, "cmd", "add");		         
        total = cJSON_GetArraySize(dooropenItem);
        for(i=0; i<total; i++)
        {
            memset(&info, 0, sizeof(egsCardInfo_t));
            cJSON *cardObject = NULL;
            cardObject = cJSON_GetArrayItem(dooropenItem, i);
            if(NULL == cardObject)
            {
               cJSON_Delete(responseData);
               return NULL;
            }
            
            imParseCardInfoForJson(&info, cardObject);  
            if(0 != strlen(info.refId))
            {
                dbRes = egsCardInfoGetByRefId(info.refId, &getCardInfo);
                if (dbRes == IM_TABLE_SUCCESS)
                {
                    returnData = cJSON_CreateObject();
                    uParaAddString(&returnData, "name", info.name);
                    uParaAddString(&returnData, "cardNumber", info.cardId);
                    dbRes -= 80000;
                    sprintf(reason,"%d",dbRes);
                    uParaAddString(&returnData, "reason", reason);
                    cJSON_AddItemToArray(dataItem, returnData); 
                    uParaAddString(&responseData, "code", "404");
                    strInfo = cJSON_Print(responseData);
                    cJSON_Delete(responseData);
                    
                    return strInfo;
                }
            }
            ret = egsCardInfoAdd(&info);
            if (ret >= 0)
            {   
                result = OK;
                logDebug(imHttpApiLogName, "%s egsCardInfoAdd :%s success!!\n", __FUNCTION__, info.cardId);
            }
            returnData = cJSON_CreateObject();
            uParaAddString(&returnData, "name", info.name);
            uParaAddString(&returnData, "cardNumber", info.cardId);
            uParaAddString(&returnData, "refid", info.refId);
            if (ret < 0)
            {
                ret -= 80000;
            }
            sprintf(reason,"%d",ret);
            uParaAddString(&returnData, "reason", reason);
            cJSON_AddItemToArray(dataItem, returnData);    
        }
    }
    else if(0 == strcmp(cmdStr, "del"))
    {
        uParaAddString(&returnType, "cmd", "del");		         
        total = cJSON_GetArraySize(dooropenItem);
        for(i=0; i<total; i++)
        {	    
            cJSON *cardObject = NULL;
            cardObject = cJSON_GetArrayItem(dooropenItem, i);
            if(NULL == cardObject)
            {
               cJSON_Delete(responseData);
               return NULL;
            }
            
            imGetItemValueFromObject("refid", refId, sizeof(refId), cardObject);
            if(0 != strlen(refId))
            {
                dbRes = egsCardInfoGetByRefId(refId, &getCardInfo);
            }
            else
            {
                imGetItemValueFromObject("cardNumber", cardNumber, sizeof(cardNumber), cardObject);
                dbRes = egsCardInfoGetByCardId(cardNumber, &getCardInfo, -1);
            }
            if(dbRes >= 0)
            {
                ret = egsCardInfoDelById(getCardInfo.id);
                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(imHttpApiLogName, "%s egsCardInfoDelById :%s success!!\n", __FUNCTION__, info.cardId);
                }
                else
                {
                    result = IM_TABLE_ERROR;
                }
            }
            else
            {
                result= dbRes;
            }            
            returnData = cJSON_CreateObject();
            uParaAddString(&returnData, "cardNumber", cardNumber);

            if (result < 0)
            {
                result -= 80000;
            }
            sprintf(reason,"%d",result);
            uParaAddString(&returnData, "reason", reason);
            cJSON_AddItemToArray(dataItem, returnData);
        }
    }
    else if (0 == strcmp(cmdStr, "delAll"))
    {
        uParaAddString(&returnType, "cmd", "delAll");
        dataItem = cJSON_CreateArray();
        cJSON_AddItemToObject(responseData, "data", dataItem);
        ret = egsCardInfoDelAll();
        if (ret >= 0)
        {   
            result = OK;
            logDebug(imHttpApiLogName, "%s egsCardInfoDelAll success!!\n", __FUNCTION__);
        }
        else
        {
            result = IM_TABLE_ERROR;
        }
    }
    else if (0 == strcmp(cmdStr, "modify"))
    {
            uParaAddString(&returnType, "cmd", "modify");		         
            total = cJSON_GetArraySize(dooropenItem);
            for(i=0; i<total; i++)
            {
                memset(&info, 0, sizeof(egsCardInfo_t));
                cJSON *cardObject = NULL;
                cardObject = cJSON_GetArrayItem(dooropenItem, i);
                if(NULL == cardObject)
                {
                   cJSON_Delete(responseData);
                   return NULL;
                }
                imParseCardInfoForJson(&info, cardObject);

                if(0 != strlen(info.refId))
                {
                    dbRes = egsCardInfoGetByRefId(info.refId, &getCardInfo);
                }
                else
                {
                    dbRes = egsCardInfoGetByCardId(info.cardId, &getCardInfo, -1);
                }

                if (dbRes < 0)      /*查询失败重新添加*/
                {
                    ret = egsCardInfoAdd(&info);
                }
                else
                { 
                    ret = egsCardInfoSetById(&info, getCardInfo.id);
                }

                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(imHttpApiLogName, "%s egsCardInfomodify :%s success!!\n", __FUNCTION__, info.cardId);
                }
                returnData = cJSON_CreateObject();
                uParaAddString(&returnData, "name", info.name);
                uParaAddString(&returnData, "cardNumber", info.cardId);

                if (ret < 0)
                {
                    ret -= 80000;
                }
                sprintf(reason,"%d",ret);
                uParaAddString(&returnData, "reason", reason);
                cJSON_AddItemToArray(dataItem, returnData);
            }
    }
    else if (0 == strcmp(cmdStr, "get"))
    {       
            uParaAddString(&returnType, "cmd", "get");		         
            total = cJSON_GetArraySize(dooropenItem);
            for(i=0; i<total; i++)
            {
                cJSON *cardObject = NULL;
                cardObject = cJSON_GetArrayItem(dooropenItem, i);
                if(NULL == cardObject)
                {
                   cJSON_Delete(responseData);
                   return NULL;
                }
                 imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);      
                 if(conditionStr && 0==strcmp(conditionStr, "index"))
                 {
                     indexStr = cJSON_Print(cardObject); 
                     memset(indexList, 0, sizeof(indexList));
                     uStrListGet(indexStr, indexList, 2, 8, '-');
                     if (strchr(indexList[0], '-') != NULL)
                     {
                         memset(numsList, 0, sizeof(numsList));
                         uStrListGet(indexList[0], numsList, 2, 8, '-');                         
                         searchResult = egsCardInfoSearch(atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                     }
                     else if (TRUE == uStrIsDigit(indexList[0]) && atoi(indexList[0]) > 0)
                     {
                         searchResult = egsCardInfoSearch(1, atoi(indexList[0])-1);
                     }
                     
                     if (NULL==searchResult)
                     {
                         uParaAddInt(&responseData, "total", 0);
                         uParaAddString(&responseData, "code", "200");
                         strInfo = cJSON_Print(responseData);
                         cJSON_Delete(responseData);
                         return strInfo;
                     }
                     uParaAddInt(&responseData, "total", searchResult->row);
                     uParaAddString(&responseData, "code", "200");
                     for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
                     {
                         cardDataItem = cJSON_CreateObject();
                         cJSON_AddStringToObject(cardDataItem, "name", searchResult->result[i+8]);
                         cJSON_AddStringToObject(cardDataItem, "cardNumber", searchResult->result[i+7]);
                         cJSON_AddStringToObject(cardDataItem, "status", searchResult->result[i+2]);  
                         if (atoi(searchResult->result[i+5]) == RELAY_ALL)
                         {
                             memset(relayStr, 0, sizeof(relayStr));
                             for (offset = 0, j = 0; j < RELAY_ALL; j++)
                             {
                                 offset += sprintf(offset+relayStr, "%d", j+1);
                                 if (j+1 < RELAY_ALL)
                                 {
                                     offset += sprintf(offset+relayStr, "&");
                                 }
                             }
                             cJSON_AddStringToObject(cardDataItem, "relay", relayStr);
                         }
                         else
                         {
                             cJSON_AddNumberToObject(cardDataItem, "relay", atoi(searchResult->result[i+5])+1);
                         }
                         cJSON_AddStringToObject(cardDataItem, "period", searchResult->result[i+6]);
                         cJSON_AddStringToObject(cardDataItem, "times", searchResult->result[i+4]);
                         cJSON_AddItemToArray(dataItem, cardDataItem);
                     }
                     egsSearchResultFree(searchResult);
                     }                    
                  else if (conditionStr && 0==strcmp(conditionStr, "cardNumber"))
                  {
                      imGetItemValueFromObject("cardNumber", cardIdStr, sizeof(cardIdStr), cardObject);
                      memset(&info, 0, sizeof(egsCardInfo_t));
                      res = egsCardInfoGetByCardId(cardIdStr, &info,-1);
                      if(res != IM_TABLE_SUCCESS)
                      {
                         uParaAddInt(&responseData, "total", 0);
                         uParaAddString(&responseData, "code", "404");
                         strInfo = cJSON_Print(responseData);
                         cJSON_Delete(responseData);
                         return strInfo;
                      }
                      else
                      { 
                         uParaAddString(&responseData, "code", "200");
                         cardDataItem = cJSON_CreateObject();
                         cJSON_AddStringToObject(cardDataItem, "name", info.name);
                         cJSON_AddStringToObject(cardDataItem, "cardNumber", info.cardId);
                         cJSON_AddNumberToObject(cardDataItem, "status", info.status);
                         if (info.relay == RELAY_ALL)
                         {
                             memset(relayStr, 0, sizeof(relayStr));

                             for (offset = 0,j = 0; j < RELAY_ALL; j++)
                             {
                                 offset += sprintf(offset+relayStr, "%d", j+1);
                                 if (j+1 < RELAY_ALL)
                                 {
                                     offset += sprintf(offset+relayStr, "&");
                                 }
                             }
                             cJSON_AddStringToObject(cardDataItem, "relay", relayStr);
                         }
                         else
                         {
                             cJSON_AddNumberToObject(cardDataItem, "relay", info.relay+1);
                         }
                         cJSON_AddStringToObject(cardDataItem, "period", info.profile);
                         cJSON_AddNumberToObject(cardDataItem, "times", info.times);
                         cJSON_AddItemToArray(dataItem, cardDataItem);
                      }
                  }
                  else
                  {
                      uParaAddString(&responseData, "code", "406");
                      strInfo = cJSON_Print(responseData);
                      cJSON_Delete(responseData);
                      return strInfo;  
                  }
                  strInfo = cJSON_Print(responseData);
                  cJSON_Delete(responseData);
                  return strInfo;  
            }   
    }
    else
    {
        /*do nothing*/
    }
    
    if (result == OK)
    {
        uParaAddString(&responseData, "code", "200");
    }
    else
    {
        uParaAddString(&responseData, "code", "404");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    return strInfo;

}
STATIC int32_t imApiPostCardInfoProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    int32_t ret = ERROR;
    char *strInfo = NULL;
    char msgLenStr[8] = {0};

    if (NULL == param->data)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        return ret;
    }

    root = cJSON_Parse(param->data);
    if (root)
    {
        strInfo = imPostCardInfoByJson(root); 
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }

    if (NULL == strInfo)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
    uFree(strInfo);
    return OK;

}

int32_t imParsePwdInfoForJson(egsPwdInfo_t *pwdInfo, cJSON *item)
{
    char type[32] = {'\0'};
    char userName[32] = {'\0'};
    char number[512] = {'\0'};
    char password[128] = {'\0'};
    char location[128] = {'\0'};
    char refId[128] = {'\0'};
    char status[32] = {'\0'};
    char relay[8] = {'\0'};
    char times[16] = {'\0'};
    cJSON * periodItem = NULL;
    int periodNum = 0, j = 0;
    int ret = -1;
    
    if (NULL == pwdInfo || NULL == item)
    {
        return ERROR;
    }
    imGetItemValueFromObject("type", type, sizeof(type), item);
    pwdInfo->type = egsPwdTypeValueGet(&type);
    imGetItemValueFromObject("name", userName, sizeof(userName), item);
    imGetItemValueFromObject("number", number, sizeof(number), item);
    imGetItemValueFromObject("password", password, sizeof(password), item);
	imGetItemValueFromObject("location", location, sizeof(location), item);
    imGetItemValueFromObject("refid", refId, sizeof(refId), item);
    imGetItemValueFromObject("status", status, sizeof(status), item);
    imGetItemValueFromObject("relay", relay, sizeof(relay), item);
    imGetItemValueFromObject("times", times, sizeof(times), item);
    pwdInfo->times = atoi(times);

    periodItem = cJSON_GetObjectItem(item, "period");
    if (periodItem != NULL)
    {
        periodNum = cJSON_GetArraySize(periodItem);
        for (j = 0; j < periodNum; j++)
        {
            cJSON *periodValue = NULL;
            periodValue = cJSON_GetArrayItem(periodItem, j);
            if (periodValue)
            {
                imPeriodItemCopy(periodValue->valuestring, pwdInfo->profile, sizeof(pwdInfo->profile));
            }
        }
    }

    if (0 == strcmp(status, "disable"))
    {
        pwdInfo->status = EGS_TABLE_DISABLE;
    }
    else if (0 == strcmp(status, "enable"))
    {
        pwdInfo->status = EGS_TABLE_ENABLE;
    }
    else if (0 == strcmp(status, "period"))
    {
        pwdInfo->status = EGS_TABLE_PERIOD;
    }
    else
    {
        /*do nothing*/
    }
    uStrSafeCopy(pwdInfo->name, sizeof(pwdInfo->name), userName);
    uStrSafeCopy(pwdInfo->refId, sizeof(pwdInfo->refId), refId);
    uStrSafeCopy(pwdInfo->pwd, sizeof(pwdInfo->pwd), password);  
    uStrSafeCopy(pwdInfo->number, sizeof(pwdInfo->number), number);
    uStrSafeCopy(pwdInfo->location, sizeof(pwdInfo->location), location);
    time(&pwdInfo->issuingTime);
    pwdInfo->source = EGS_SOURCE_MANUAL_HTTPAPI;

    if (0 == strcasecmp(relay, "all"))
    {
        pwdInfo->relay = RELAY_ALL;
        return OK;
    }

    switch (atoi(relay))
    {
        case IM_HTTPAPI_RELAY_1:
        {
            pwdInfo->relay = RELAY_1;
            break;
        }
        case IM_HTTPAPI_RELAY_2:
        {
            pwdInfo->relay = RELAY_2;
            break;
        }
        case IM_HTTPAPI_RELAY_ALL:
        {
            pwdInfo->relay = RELAY_ALL;
            break;
        }
        default:
        {
            break;
        }
    }
    return OK;
}

char *imPostPwdInfoByJson(cJSON *root)
{
    cJSON * typeItem = NULL;
    cJSON * dooropenItem = NULL;
    cJSON * responseData = NULL;
    cJSON * returnData = NULL;
    cJSON * returnType = NULL;
    cJSON * dataItem = NULL;
    cJSON * pwdDataItem = NULL;
    char refId[64] = {0};
    char cmdStr[64] = {0};
    char relayStr[32];
    char conditionStr[64] = {0};
    char pwdIdStr[64] = {0};
    char *indexStr= NULL;
    char indexList[2][8];
    char numsList[2][8];
    egsPwdInfo_t info;
    egsPwdInfo_t getPwdInfo;
    int32_t ret = -1;
    imTableExecResult_e dbRes = 0;
    char *strInfo = NULL;
    sDbResult_t *searchResult = NULL;
    int32_t result = ERROR;
    char times[16] = {'\0'};
    char reason[16] = {0};
    int total = 0;
    int i = 0, j, offset = 0;

    if (NULL == root)
    {
        return NULL;
    }
    memset(&info, 0, sizeof(egsPwdInfo_t));
    memset(&getPwdInfo, 0, sizeof(egsPwdInfo_t));
    typeItem = cJSON_GetObjectItem(root, "type");
    dooropenItem = cJSON_GetObjectItem(root, "password");
    if (NULL == typeItem || NULL == dooropenItem)
    {
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    logDebug(imHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
    responseData = cJSON_CreateObject();

    returnType = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        return NULL;
    }
    uParaAddObject(&responseData, "type", &returnType);
    cJSON_AddItemToObject(responseData, "password", dataItem);    
    uParaAddString(&returnType, "item", "password");
    
    if (0 == strcmp(cmdStr, "add"))
    {
        uParaAddString(&returnType, "cmd", "add");         
        total = cJSON_GetArraySize(dooropenItem);
        for(i=0; i<total; i++)
        {
            memset(&info, 0, sizeof(egsPwdInfo_t));
            cJSON *pwdObject = NULL;
            pwdObject = cJSON_GetArrayItem(dooropenItem, i);
            if(NULL == pwdObject)
            {
               cJSON_Delete(responseData);
               return NULL;
            }
            imParsePwdInfoForJson(&info, pwdObject); 
            if(0 != strlen(info.refId))
            {
                dbRes = egsPwdInfoGetByRefId(info.refId, &getPwdInfo);
 
                if (dbRes == IM_TABLE_SUCCESS)
                {
                    returnData = cJSON_CreateObject();
                    uParaAddString(&returnData, "name", info.name);
                    uParaAddString(&returnData, "refid", info.refId);
                    dbRes -= 80000;
                    sprintf(reason,"%d",dbRes);
                    uParaAddString(&returnData, "reason", reason);
                    cJSON_AddItemToArray(dataItem, returnData); 
                    uParaAddString(&responseData, "code", "404");
                    strInfo = cJSON_Print(responseData);
                    cJSON_Delete(responseData);
                    
                    return strInfo;
                }
            }
            ret = egsPwdInfoAdd(&info);
            if (ret >= 0)
            {   
                result = OK;
                logDebug(imHttpApiLogName, "%s egsPwdInfoAdd :%s success!!\n", __FUNCTION__, info.refId);
            }
            returnData = cJSON_CreateObject();
            uParaAddString(&returnData, "name", info.name);
            uParaAddString(&returnData, "refid", info.refId);

            if (ret < 0)
            {
                ret -= 80000;
            }
            sprintf(reason,"%d",ret);
            uParaAddString(&returnData, "reason", reason);
            cJSON_AddItemToArray(dataItem, returnData);    
        }
    }
    else if(0 == strcmp(cmdStr, "del"))
    {
        uParaAddString(&returnType, "cmd", "del");		         
        total = cJSON_GetArraySize(dooropenItem);
        for(i=0; i<total; i++)
        {	    
            cJSON *pwdObject = NULL;
            pwdObject = cJSON_GetArrayItem(dooropenItem, i);
            if(NULL == pwdObject)
            {
               cJSON_Delete(responseData);
               return NULL;
            }
            
            imGetItemValueFromObject("refid", refId, sizeof(refId), pwdObject);
            if(0 != strlen(refId))
            {
                dbRes = egsPwdInfoGetByRefId(refId, &getPwdInfo);
            }
            if(dbRes >= 0)
            {
                ret = egsPwdInfoDelById(getPwdInfo.id);
                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(imHttpApiLogName, "%s egsPwdInfoDelById :%s success!!\n", __FUNCTION__, info.refId);
                }
                else
                {
                    result = IM_TABLE_ERROR;
                }
            }
            else
            {
                result= dbRes;
            }            
            returnData = cJSON_CreateObject();
            uParaAddString(&returnData, "refid", refId);

            if (result < 0)
            {
                result -= 80000;
            }
            sprintf(reason,"%d",result);
            uParaAddString(&returnData, "reason", reason);
            cJSON_AddItemToArray(dataItem, returnData);
        }
    }
    else if (0 == strcmp(cmdStr, "delAll"))
    {
        uParaAddString(&returnType, "cmd", "delAll");	
        dataItem = cJSON_CreateArray();
        cJSON_AddItemToObject(responseData, "data", dataItem);
        ret = egsPwdInfoDelAll();
        if (ret >= 0)
        {   
            result = OK;
            logDebug(imHttpApiLogName, "%s egsPwdInfoDelAll success!!\n", __FUNCTION__);
        }
        else
        {
            result = IM_TABLE_ERROR;
        }
    }
    else if (0 == strcmp(cmdStr, "modify"))
    {
            uParaAddString(&returnType, "cmd", "modify");        
            total = cJSON_GetArraySize(dooropenItem);
            for(i=0; i<total; i++)
            {
                memset(&info, 0, sizeof(egsPwdInfo_t));
                cJSON *pwdObject = NULL;
                pwdObject = cJSON_GetArrayItem(dooropenItem, i);
                if(NULL == pwdObject)
                {
                   cJSON_Delete(responseData);
                   return NULL;
                }
                imParsePwdInfoForJson(&info, pwdObject);

                if(0 != strlen(info.refId))
                {
                    dbRes = egsPwdInfoGetByRefId(info.refId, &getPwdInfo);
                }

                if (dbRes < 0)      
                {
                    ret = IM_TABLE_ERROR;
                }
                else
                { 
                    ret = egsPwdInfoSetById(&info, getPwdInfo.id);
                }

                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(imHttpApiLogName, "%s egsPwdInfomodify :%s success!!\n", __FUNCTION__, info.refId);
                }
                returnData = cJSON_CreateObject();
                uParaAddString(&returnData, "name", info.name);
                uParaAddString(&returnData, "refid", info.refId);

                if (ret < 0)
                {
                    ret -= 80000;
                }
                sprintf(reason,"%d",ret);
                uParaAddString(&returnData, "reason", reason);
                cJSON_AddItemToArray(dataItem, returnData);
            }
    }
    else if (0 == strcmp(cmdStr, "get"))
    {       
            uParaAddString(&returnType, "cmd", "get");		         
            total = cJSON_GetArraySize(dooropenItem);
            for(i=0; i<total; i++)
            {
                cJSON *pwdObject = NULL;
                pwdObject = cJSON_GetArrayItem(dooropenItem, i);
                if(NULL == pwdObject)
                {
                   cJSON_Delete(responseData);
                   return NULL;
                }
                 imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);      
                 if(conditionStr && 0==strcmp(conditionStr, "index"))
                 {
                     indexStr = cJSON_Print(pwdObject);         
                     memset(indexList, 0, sizeof(indexList));
                     uStrListGet(indexStr, indexList, 2, 8, '-');
                     if (strchr(indexList[0], '-') != NULL)
                     {
                         memset(numsList, 0, sizeof(numsList));
                         uStrListGet(indexList[0], numsList, 2, 8, '-');
                         searchResult = egsPwdInfoSearch(atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                     }
                     else if (TRUE == uStrIsDigit(indexList[0]) && atoi(indexList[0]) > 0)
                     {
                         searchResult = egsPwdInfoSearch(1, atoi(indexList[0])-1);
                     }
                     
                     if (NULL==searchResult)
                     {
                         uParaAddInt(&responseData, "total", 0);
                         uParaAddString(&responseData, "code", "200");
                         strInfo = cJSON_Print(responseData);
                         cJSON_Delete(responseData);
                         return strInfo;
                     }
                     uParaAddInt(&responseData, "total", searchResult->row);
                     uParaAddString(&responseData, "code", "200");
                     for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
                     {                        
                         pwdDataItem = cJSON_CreateObject();
                         cJSON_AddStringToObject(pwdDataItem, "type", searchResult->result[i+1]);
                         cJSON_AddStringToObject(pwdDataItem, "name", searchResult->result[i+7]);
                         cJSON_AddStringToObject(pwdDataItem, "Number", searchResult->result[i+8]);
                         cJSON_AddStringToObject(pwdDataItem, "password", searchResult->result[i+9]);
                         cJSON_AddStringToObject(pwdDataItem, "refid", searchResult->result[i+11]);
                         cJSON_AddStringToObject(pwdDataItem, "status", searchResult->result[i+2]);
                         if (atoi(searchResult->result[i+5]) == RELAY_ALL)
                         {
                             memset(relayStr, 0, sizeof(relayStr));
                             for (offset = 0,j = 0; j < RELAY_ALL; j++)
                             {
                                 offset += sprintf(offset+relayStr, "%d", j+1);
                                 if (j+1 < RELAY_ALL)
                                 {
                                     offset += sprintf(offset+relayStr, "&");
                                 }
                             }
                             cJSON_AddStringToObject(pwdDataItem, "relay", relayStr);
                         }
                         else
                         {
                             cJSON_AddNumberToObject(pwdDataItem, "relay", atoi(searchResult->result[i+5])+1);
                         }                         
                         cJSON_AddStringToObject(pwdDataItem, "location", searchResult->result[i+12]);
                         cJSON_AddStringToObject(pwdDataItem, "period", searchResult->result[i+6]);
                         cJSON_AddStringToObject(pwdDataItem, "times", searchResult->result[i+4]);
                         cJSON_AddItemToArray(dataItem, pwdDataItem);
                     }
                     egsSearchResultFree(searchResult);
                     }                    
                  else if (conditionStr && 0==strcmp(conditionStr, "refid"))
                  {
                      imGetItemValueFromObject("refid", pwdIdStr, sizeof(pwdIdStr), pwdObject);
                      ret = egsPwdInfoGetByRefId(pwdIdStr, &info);
                      if(ret != IM_TABLE_SUCCESS)
                      {
                         uParaAddInt(&responseData, "total", 0);
                         uParaAddString(&responseData, "code", "404");
                         strInfo = cJSON_Print(responseData);
                         cJSON_Delete(responseData);
                         return strInfo;
                      }
                      else
                      { 
                         uParaAddString(&responseData, "code", "200");
                         pwdDataItem = cJSON_CreateObject();
                         cJSON_AddNumberToObject(pwdDataItem, "type", info.type);
                         cJSON_AddStringToObject(pwdDataItem, "name", info.name);
                         cJSON_AddStringToObject(pwdDataItem, "Number", info.number);
                         cJSON_AddStringToObject(pwdDataItem, "password", info.pwd);
                         cJSON_AddStringToObject(pwdDataItem, "refid", info.refId);
                         if (info.relay == RELAY_ALL)
                         {
                             memset(relayStr, 0, sizeof(relayStr));
                             for (offset = 0,j = 0; j < RELAY_ALL; j++)
                             {
                                 offset += sprintf(offset+relayStr, "%d", j+1);
                                 if (j+1 < RELAY_ALL)
                                 {
                                     offset += sprintf(offset+relayStr, "&");
                                 }
                             }
                             cJSON_AddStringToObject(pwdDataItem, "relay", relayStr);
                         }
                         else
                         {
                             cJSON_AddNumberToObject(pwdDataItem, "relay", info.relay+1);
                         }
                         cJSON_AddNumberToObject(pwdDataItem, "status", info.status);
                         cJSON_AddStringToObject(pwdDataItem, "location", info.location);
                         cJSON_AddStringToObject(pwdDataItem, "period", info.profile);
                         cJSON_AddNumberToObject(pwdDataItem, "times", info.times);
                         cJSON_AddItemToArray(dataItem, pwdDataItem);
                      }
                  }
                  else
                  {
                      uParaAddString(&responseData, "code", "406");
                      strInfo = cJSON_Print(responseData);
                      cJSON_Delete(responseData);
                      return strInfo;  
                  }
                  strInfo = cJSON_Print(responseData);
                  cJSON_Delete(responseData);
                  return strInfo;  
            }   
    }
    
    if (result == OK)
    {
        uParaAddString(&responseData, "code", "200");
    }
    else
    {
        uParaAddString(&responseData, "code", "404");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    return strInfo;

}

STATIC int32_t imApiPostPwdInfoProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    int32_t ret = ERROR;
    char *strInfo = NULL;
    char msgLenStr[8] = {0};

    if (NULL == param->data)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        return ret;
    }
    logInfo(imHttpApiLogName, "%s json type get success",__FUNCTION__);
    root = cJSON_Parse(param->data);
    if (root)
    {
        strInfo = imPostPwdInfoByJson(root); 
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }
    logInfo(imHttpApiLogName, "%s json to Parse OK",__FUNCTION__);
    if (NULL == strInfo)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
    
    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);

    uFree(strInfo);
    return OK;

}

STATIC int32_t imApiPostConfigFileProcess(mtHttpPostParam_t *param)
{
    status_t result = ERROR;

    if (NULL == param->data)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        return result;
    }

    if (0 == strncmp(param->data, DOT_CONFIG_IDENTIFICATION, strlen(DOT_CONFIG_IDENTIFICATION))) 
    {
        ncHandle_t *internalCfgNc = NULL;
        /* 由于目前实现是CONFIG_SYS_NC_NAME映射为CONFIG_NC_NAME的表示，所以升级时也需要对CONFIG_NC_NAME进行设置来保障升级的安全性 */
        internalCfgNc = ncFindHandleByName(CONFIG_NC_NAME);
        if (internalCfgNc)
        {
            ncLock(internalCfgNc);
            internalCfgNc->subState = NC_SUBSTATE_PARSING_DATA;
            if (OK == ncParseFromBuf(ncFindHandleByName(CONFIG_SYS_NC_NAME), param->data, NC_FILE_DOT))
            {
                result = MT_UPDATE_RESULT_OK;
            }

            ncParseFinished(internalCfgNc);
            internalCfgNc->subState = NC_SUBSTATE_IDLE;
            ncUnlock(internalCfgNc);
        }
    }

    imApiSendResult(param->sock, IM_SUCCESSCODE_200, "");
    return result;
}

int32_t imParseServerInfo(char *url, cJSON *item, int32_t len)
{

    if (NULL == url || NULL == item)
    {
        return ERROR;
    }
    imGetItemValueFromObject("url", url, len, item);
    return OK;
}

STATIC char *imPostServerInfoByJson(cJSON *root)
{
    char cmdStr[64] = {0};
    cJSON * typeItem = NULL, *dataValue = NULL;
    cJSON * responseData = NULL;
    cJSON * returnData = NULL;
    cJSON * returnType = NULL;
    char *strInfo = NULL;

    if (NULL == root)
    {
        return NULL;
    }

    typeItem = cJSON_GetObjectItem(root, "type");
    dataValue = cJSON_GetObjectItem(root, "data");
    if (NULL == typeItem || NULL == dataValue)
    {
        logError(imHttpApiLogName, "%s json info error\n", __FUNCTION__);
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);

    responseData = cJSON_CreateObject();

    returnType = cJSON_CreateObject();
    returnData = cJSON_CreateObject();
    if (NULL == responseData || NULL == returnType || NULL == returnData)
    {
        return NULL;
    }
    uParaAddObject(&responseData, "type", &returnType);
    uParaAddObject(&responseData, "data", &returnData);
    
    uParaAddString(&returnType, "item", "serverSync");
    
    if (0 == strcmp(cmdStr, "syncUrl"))
    {
        memset(gHttpServerUrl, 0, sizeof(gHttpServerUrl));
        uParaAddString(&returnType, "cmd", "syncUrl");
        if (ERROR == imParseServerInfo(gHttpServerUrl, dataValue, sizeof(gHttpServerUrl)))
        {
            uParaAddString(&responseData, "code", "406");
            logDebug(imHttpApiLogName, "%s gHttpServerUrl parse error\n", __FUNCTION__);
        }
        else
        {
            uParaAddString(&responseData, "code", "200");
            uParaAddString(&returnData, "url", gHttpServerUrl);
            logDebug(imHttpApiLogName, "%s gHttpServerUrl :%s parse success\n", __FUNCTION__, gHttpServerUrl);
        }
    }
    else
    {
        /*do nothing*/
    }
    
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    
    return strInfo;
}

STATIC int32_t imApiPostServerInfoProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    int32_t ret = ERROR;
    char *strInfo = NULL;
    char msgLenStr[8] = {0};

    if (NULL == param->data)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        return ret;
    }
    
    root = cJSON_Parse(param->data);
    if (root)
    {
        strInfo = imPostServerInfoByJson(root); 
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }

    if (NULL == strInfo)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
    uFree(strInfo);
    strInfo = NULL;
    
    return OK;
}

status_t imHttpApiAuthProcess(const char *userName, const char *password)
{
	int32_t enableHttpApi;
	char name[USERNAME_LEN_MAX];
	char pwd[PASSWORD_LEN_MAX];
	
	memset(name, 0, sizeof(name));
	memset(name, 0, sizeof(password));
	
    enableHttpApi = configItemValueGetInteger(CONFIG_PFM_MODULE, "", CONFIG_PFM_ENABLE_PUSH_XML_AUTH);
	if (enableHttpApi == 1)
	{
		if (NULL == userName || NULL == password)
	    {
	        return ERROR;
	    }
	    
		configItemValueGet(CONFIG_PFM_MODULE, CONFIG_VSOT_HTTPAPI_LIST, CONFIG_VOST_HTTPAPI_USERNAME, name);
		configItemValueGet(CONFIG_PFM_MODULE, CONFIG_VSOT_HTTPAPI_LIST, CONFIG_VOST_HTTPAPI_PASSWORD, pwd);
		if(0==strncmp(userName, name, USERNAME_LEN_MAX) &&
	        0==strncmp(password, pwd, PASSWORD_LEN_MAX))
	    {
	       	return OK;
	    }
	}
	else
	{
	    return OK;
	}
   
    return ERROR;
}

int16_t imPictureToBase64(char *path, char *buffer, uint32_t length)
{
    int fd = -1;
    struct stat statbuf;
    uint32_t fileLen = 0, pictureDataLength = 0;
    char *pictureData = NULL;

    if (NULL == path || NULL == buffer || length <= 0)
    {
        return ERROR;
    }
    
    if (-1 != access(path, F_OK))
    {
        if (stat(path, &statbuf) >= 0)
        {
            fileLen = statbuf.st_size;
            if (fileLen <= 0)
            {
                return ERROR;
            }
        }
    }
    else
    {
        logDebug(imHttpApiLogName, "%s path:%s not exit\n", __FUNCTION__, path);
        return ERROR;
    }
    if (fileLen > 0)
    {
        pictureData = uMalloc(fileLen+1);
    }
    
    if (pictureData == NULL)
    {
        return ERROR;
    }

    fd = open(path, O_RDWR);
    if (fd < 0)
    {
        uFree(pictureData);
        pictureData = NULL;
        return ERROR;
    }
    pictureDataLength = read(fd, pictureData, fileLen);

    if (pictureDataLength <= 0)
    {
        close(fd);
        uFree(pictureData);
        pictureData = NULL;
        return ERROR;
    }

    uB64_ntop((unsigned char *)pictureData, pictureDataLength, buffer, length);

    close(fd);
    
    uFree(pictureData);
    pictureData = NULL;

    return OK;
    
}

char *imDeviceLogCreatByJson(egsReportInfo_t *receiveInfo)
{
    egsRelayOpenInfo_t openInfo = {0};
    cJSON *openInfoItem = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char macStr[40] = {0};
    int32_t openTime = 0;
    char recordPic[IM_PIC_BASE64] = {0};
    char currentPic[IM_PIC_BASE64] = {0};
    char facePic[IM_PIC_BASE64] = {0};
    char *strInfo = NULL;
    char *currentPicStr = NULL;
    char *recordPicStr = NULL;
    struct stat statbuf;
    char tempPath[FILE_PATH_LEN_MAX];
    char currentPicPath[FILE_PATH_LEN_MAX];
    char temp[32] = {'\0'};
    char *extraJsonInfo = NULL;
    
    if (NULL == receiveInfo)
    {
        logError(imHttpApiLogName, "%s receive Info is NULL!!\n", __FUNCTION__);   
        return NULL;
    }

    if (receiveInfo->type != EGS_REPORT_RELAY_OPEN)
    {
        logError(imHttpApiLogName, "%s receive type is %d!!\n", __FUNCTION__, receiveInfo->type);   
        return NULL;
    }
    if(-1 == gReportFacePicture || -1 == gReportAccessLogPicture)
    {
        gReportFacePicture = configItemValueGetInteger(CONFIG_PLATFORM_ACCESS_TABLE_HEAD,"",CONFIG_REPORT_FACE_PICTURE);
        gReportAccessLogPicture = configItemValueGetInteger(CONFIG_PLATFORM_ACCESS_TABLE_HEAD,"",CONFIG_REPORT_ACCESS_LOG_PICTURE);
    }
    logDebug(imHttpApiLogName, "%s gReportFacePicture = %d\n", __FUNCTION__,gReportFacePicture);
    logDebug(imHttpApiLogName, "%s gReportAccessLogPicture = %d\n", __FUNCTION__,gReportAccessLogPicture);
    openInfo.result = receiveInfo->u.openInfo.result;
    openInfo.type = receiveInfo->u.openInfo.type;
    openInfo.relayIndex = receiveInfo->u.openInfo.relayIndex;
    openInfo.reason = receiveInfo->u.openInfo.reason;
    uStrSafeCopy(openInfo.extra, sizeof(openInfo.extra), receiveInfo->u.openInfo.extra);

    if (receiveInfo->u.openInfo.type == RELAY_OPEN_TYPE_FACE)
    {
        if (RELAY_OPEN_FAILED == receiveInfo->u.openInfo.result)
        {
            currentPicStr = uStrReverseChr(receiveInfo->u.openInfo.currentPic, '/');
            recordPicStr = uStrReverseChr(receiveInfo->u.openInfo.recordPic, '/');
            if (currentPicStr && recordPicStr)
            {
                memset(tempPath, 0, sizeof(tempPath));
                // uStrnSafeCopy(tempPath, sizeof(tempPath), receiveInfo->u.openInfo.currentPic, str-receiveInfo->u.openInfo.currentPic);
                // snprintf(currentPicPath, FILE_PATH_LEN_MAX, "%s/fail/%s", tempPath, str+1);
                snprintf(currentPicPath, FILE_PATH_LEN_MAX, "%s/%s", EGS_PICTURE_LOGS_FAIL_FACE_PATH, currentPicStr+1);
                snprintf(tempPath, FILE_PATH_LEN_MAX, "%s/%s", EGS_FAIL_SCENE_LOGS_PATH, recordPicStr+1);
                uStrSafeCopy(receiveInfo->u.openInfo.recordPic, FILE_PATH_LEN_MAX, tempPath);
            }
        }
        else
        {
            uStrSafeCopy(currentPicPath, FILE_PATH_LEN_MAX, receiveInfo->u.openInfo.currentPic);
        }

        if(1 == gReportFacePicture)
        {
            imPictureToBase64(receiveInfo->u.openInfo.facePic, facePic, IM_PIC_BASE64);
        }
        else
        {
            logDebug(imHttpApiLogName, "[%s]gReportFacePicture: %d",__FUNCTION__,gReportFacePicture);
        }
        
        switch (gReportAccessLogPicture)
        {
            case IM_HTTP_API_ACCESS_LOG_NONE:
                break;
            case IM_HTTP_API_ACCESS_LOG_CAPTURE:
                imPictureToBase64(currentPicPath, currentPic, IM_PIC_BASE64);
                break;
            case IM_HTTP_API_ACCESS_LOG_SCENE:
                imPictureToBase64(receiveInfo->u.openInfo.recordPic, recordPic, IM_PIC_BASE64);
                break;
            case IM_HTTP_API_ACCESS_LOG_ALL:
                imPictureToBase64(currentPicPath, currentPic, IM_PIC_BASE64);
                imPictureToBase64(receiveInfo->u.openInfo.recordPic, recordPic, IM_PIC_BASE64);
                break;
            default:
                break;
            }
        
        uStrSafeCopy(openInfo.refID, sizeof(openInfo.refID), receiveInfo->u.openInfo.refID);
    }
    if(receiveInfo->u.openInfo.type == RELAY_OPEN_TYPE_QR_CODE || receiveInfo->u.openInfo.type == RELAY_OPEN_TYPE_CARD)
    {
        uStrSafeCopy(openInfo.refID, sizeof(openInfo.refID), receiveInfo->u.openInfo.refID);
    }
    nmGetMacAddress(macStr,NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    openTime = time(NULL);
    if (strlen(openInfo.refID) == 0)
    {
        snprintf(openInfo.refID, sizeof(openInfo.refID), "%s", "0");
    }

    responseData = cJSON_CreateObject();

    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "device_log");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);
    openInfoItem = cJSON_CreateObject();
    cJSON_AddStringToObject(openInfoItem, "faceID", openInfo.refID);
    cJSON_AddStringToObject(openInfoItem, "mac", macStr);
    cJSON_AddStringToObject(openInfoItem, "userName", receiveInfo->u.openInfo.userName);
    cJSON_AddStringToObject(openInfoItem, "extra", openInfo.extra);
    cJSON_AddStringToObject(openInfoItem, "pictureData", recordPic);
    cJSON_AddStringToObject(openInfoItem, "snapshotData", currentPic);
    cJSON_AddStringToObject(openInfoItem, "faceData", facePic);
    snprintf(temp, sizeof(temp), "%d", openInfo.relayIndex);
    cJSON_AddStringToObject(openInfoItem, "relay", temp);
    
    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.type);
    cJSON_AddStringToObject(openInfoItem, "openType", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.result);
    cJSON_AddStringToObject(openInfoItem, "openResult", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.reason);
    cJSON_AddStringToObject(openInfoItem, "reason", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openTime);
    cJSON_AddStringToObject(openInfoItem, "openTime", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%lf", receiveInfo->u.openInfo.faceSimilarity);
    cJSON_AddStringToObject(openInfoItem, "faceSimilarity", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d,%d,%d,%d", receiveInfo->u.openInfo.faceRect.x,  receiveInfo->u.openInfo.faceRect.y, 
                            receiveInfo->u.openInfo.faceRect.w, receiveInfo->u.openInfo.faceRect.h);
    cJSON_AddStringToObject(openInfoItem, "facePosition", temp);

    if (OK == imRelayExtraInfoHeaderCheck(openInfo.extra))
    {
        extraJsonInfo = imExtraInfoCreatByJson(openInfo.extra);
        if (extraJsonInfo)
        {
            cJSON_AddStringToObject(openInfoItem, "extraJson", extraJsonInfo);
            free(extraJsonInfo);
        }
    }
    else
    {
        cJSON_AddStringToObject(openInfoItem, "extraJson", "");
    }

    cJSON_AddItemToArray(dataItem, openInfoItem);

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    
    return strInfo;
}

char *imIOLogCreatByJson(imInputRaiseInfo_t *inputInfo, int32_t modeFlag, imOutputRaiseInfo_t *outputInfo)
{
    cJSON *typeItem = NULL;
    cJSON *dataItem = NULL;
    cJSON *inputData = NULL;
    cJSON *outputData = NULL;
    cJSON *responseData = NULL;
    char macStr[40] = {0};
    char temp[32] = {0};
    char *strInfo = NULL;

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateObject();

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddObject(&responseData, "data", &dataItem);
    uParaAddString(&typeItem, "item", "IO_log");

    nmGetMacAddress(macStr,NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    cJSON_AddStringToObject(dataItem, "mac", macStr);

    if (inputInfo != NULL)
    {
        inputData = cJSON_CreateObject();
        uParaAddObject(&dataItem, "input", &inputData);

        if (modeFlag == 1)
        {
            memset(temp, 0, sizeof(temp));
            snprintf(temp, sizeof(temp), "switch%d", inputInfo->index);
        }
        else if (modeFlag == 2)
        {
            memset(temp, 0, sizeof(temp));
            snprintf(temp, sizeof(temp), "sensor%d", inputInfo->index);
        }
        else
        {
            memset(temp, 0, sizeof(temp));
            snprintf(temp, sizeof(temp), "input%d", inputInfo->index);
        }
        cJSON_AddStringToObject(inputData, "trigger", temp);

        if (inputInfo->trigger == 1)
        {
            cJSON_AddStringToObject(inputData, "status", "open");
        }
        else
        {
            cJSON_AddStringToObject(inputData, "status", "close");
        }
    }

    if (outputInfo != NULL)
    {
        outputData = cJSON_CreateObject();
        uParaAddObject(&dataItem, "output", &outputData);
        memset(temp, 0, sizeof(temp));
        snprintf(temp, sizeof(temp), "output%d", outputInfo->index);
        cJSON_AddStringToObject(outputData, "trigger", temp);
        if (outputInfo->trigger == 1)
        {
            cJSON_AddStringToObject(outputData, "status", "open");
        }
        else
        {
            cJSON_AddStringToObject(outputData, "status", "close");
        }
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

status_t imHttpApiEgsEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    int fd = -1;
    egsReportInfo_t* reportInfo = NULL;
    char * strInfo = NULL;
    int platformEnable = platformAccessEnableGet();
    int platformType = platformAccessTypeGet();

    if (NULL == eventParam)
    {
        return ERROR;
    }
    logDebug(imHttpApiLogName, "%s platformEnable = %d platformType = %d\n", __FUNCTION__,platformEnable,platformType);
    if(PLATFORM_ACCESS_CONFIG_ENABLE == platformEnable && PLATFORM_UCLOUD == platformType)
    {
        logDebug(imHttpApiLogName, "%s xl_mqtt start OK!\n", __FUNCTION__);
        reportInfo = (egsReportInfo_t*) eventParam;
        strInfo = imDeviceLogCreatByJson(reportInfo);
        if (NULL != strInfo)
        {
            fd = curlClientPostOpen(IM_HTTP_API_POST_DEVICE_LOG_URL, 10, NULL, NULL, NULL, NULL, NULL, strInfo);
            if (fd >= 0)
            {
                close(fd);
            }
        }

        if (strInfo)
        {
            uFree(strInfo);
            strInfo = NULL;
        }
    }
    else
    {
        logDebug(imHttpApiLogName, "%s xl_mqtt start error!\n", __FUNCTION__);
    }
    return OK;
}

status_t imHttpApiInputChangedEventProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    int32_t keyIndex = 0;
    int32_t modeFlag = 0;
    char *strInfo = NULL;
    imInputRaiseInfo_t *inputInfo = NULL;

    if (NULL == eventParam)
    {
        return ERROR;
    }

    inputInfo = (imInputRaiseInfo_t *)eventParam;

    keyIndex = inputConfigCheckInputActionWithSwitchkey(inputInfo->index);
    if (keyIndex > 0)
    {
        modeFlag = 1;
    }
    keyIndex = inputConfigCheckInputActionWithDoorSensorkey(inputInfo->index);
    if (keyIndex > 0)
    {
        modeFlag = 2;
    }
    strInfo = imIOLogCreatByJson(inputInfo, modeFlag, NULL);

    if (strInfo)
    {
        uFree(strInfo);
        strInfo = NULL;
    }
    return OK;
}

status_t imHttpApiOutputChangedEventProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    imOutputRaiseInfo_t *outputInfo = NULL;
    char *strInfo = NULL;

    if (NULL == eventParam)
    {
        return ERROR;
    }

    outputInfo = (imInputRaiseInfo_t *)eventParam;
    strInfo = imIOLogCreatByJson(NULL, 0, outputInfo);

    if (strInfo)
    {
        uFree(strInfo);
        strInfo = NULL;
    }

    return OK;
}

status_t imMqttAgentHttpApiEgsEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    int fd = -1;
    egsReportInfo_t* reportInfo = NULL;
    char * strInfo = NULL;
    int platformEnable = platformAccessEnableGet();
    int platformType = platformAccessTypeGet();

    if (NULL == eventParam)
    {
        return ERROR;
    }
    logDebug(imHttpApiLogName, "%s platformEnable = %d platformType = %d\n", __FUNCTION__,platformEnable,platformType);
    if(PLATFORM_ACCESS_CONFIG_ENABLE == platformEnable && PLATFORM_XH == platformType)
    {
        logDebug(imHttpApiLogName, "%s mqttAgent start OK!\n", __FUNCTION__);
        reportInfo = (egsReportInfo_t*) eventParam;
        strInfo = imDeviceLogCreatByJson(reportInfo);
        if (NULL != strInfo)
        {
            fd = curlClientPostOpen(IM_MQTT_AGENT_HTTP_API_POST_DEVICE_LOG_URL, 10, NULL, NULL, NULL, NULL, NULL, strInfo);
            if (fd >= 0)
            {
                close(fd);
            }
        }

        if (strInfo)
        {
            uFree(strInfo);
            strInfo = NULL;
        }
    }
    else
    {
        logDebug(imHttpApiLogName, "%s mqttAgent start error!\n", __FUNCTION__);
    }

    return OK;
}
status_t imConfigChangeProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    char * strInfo = NULL;
    cJSON *responseData = NULL;
    configChangeEvent_t *newEventParam = NULL;

    if (NULL == eventParam)
    {
        return ERROR;
    }

    newEventParam = (configChangeEvent_t*)eventParam;
    if ((!strcmp(newEventParam->moduleName, CONFIG_PLATFORM_ACCESS_TABLE_HEAD)))
    {
        gReportFacePicture = configItemValueGetInteger(CONFIG_PLATFORM_ACCESS_TABLE_HEAD,"",CONFIG_REPORT_FACE_PICTURE);
        gReportAccessLogPicture = configItemValueGetInteger(CONFIG_PLATFORM_ACCESS_TABLE_HEAD,"",CONFIG_REPORT_ACCESS_LOG_PICTURE);
    }
    responseData = cJSON_CreateObject();

    cJSON_AddStringToObject(responseData, "moduleName", newEventParam->moduleName);
    cJSON_AddStringToObject(responseData, "subModuleName", newEventParam->subModuleName);

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    if (strInfo)
    {
        uFree(strInfo);
        strInfo = NULL;
    }

    return OK;
}

char *imPostSystemInfoByJson(cJSON *root)
{
    cJSON * typeItem = NULL;
    cJSON * deviceItem = NULL;
    cJSON * responseData = NULL;
    cJSON * returnData = NULL;
    cJSON * returnType = NULL;
    cJSON * dataItem = NULL;
    char *strInfo;
    char cmdStr[64] = {0};
    char data[64] = {0};
    int32_t i;
	
    if (NULL == root)
    {
        return NULL;
    }
    typeItem = cJSON_GetObjectItem(root, "type");
    deviceItem = cJSON_GetObjectItem(root, "info");
    if (NULL == typeItem || NULL == deviceItem)
    {
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    logDebug(imHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
    responseData = cJSON_CreateObject();

    returnType = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        return NULL;
    }
    uParaAddObject(&responseData, "type", &returnType);
    uParaAddObject(&responseData, "info", &returnData);    
    uParaAddString(&returnType, "item", "device_info");
	uParaAddString(&returnType, "cmd", cmdStr);

    if (0 == strcmp(cmdStr, "get"))
    {
    	for(i = 0; i < cJSON_GetArraySize(deviceItem); i++)
    	{
    	    memset(data, 0, sizeof(data));
    	    cJSON* sipType = cJSON_GetArrayItem(deviceItem, i);
    	    if (0 == strcmp(sipType->string, "."))
    	    {
    	       snprintf (data, sizeof(data), "info.%s", sipType->string);
    	    }
    	    else
    	    {
    	       snprintf (data, sizeof(data), "%s", sipType->string);
    	    }
    	    imPostNcValueGet(returnData, data);
    	}
    	uParaAddString(&responseData, "code", "200");
    }
    else 
    {
    	/* do nothing */
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    
    return strInfo;
}

STATIC int32_t imApiPostSystemInfoProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    int32_t ret = ERROR;
    char *strInfo = NULL;
    char msgLenStr[8] = {0};

    if (NULL == param->data)
    {  
	imApiSendResult(param->sock, IM_ERRORCODE_406, "");
	return ret;
    }
    logInfo(imHttpApiLogName, "%s json type get success",__FUNCTION__);
    root = cJSON_Parse(param->data);
    if (root)
    {
	strInfo = imPostSystemInfoByJson(root); 
    }
    else
    {
	imApiSendResult(param->sock, IM_ERRORCODE_404, "");
	return ERROR;
    }
    logInfo(imHttpApiLogName, "%s json to Parse OK",__FUNCTION__);
    if (NULL == strInfo)
    {
	imApiSendResult(param->sock, IM_ERRORCODE_404, "");
	return ERROR;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));

    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);

    uFree(strInfo);
    return OK;
}

char *imGetHealthCodeDataByJson(egsHealthCodeInfoGet_t *info, imProtocolType_e protocol)
{
    status_t ret = ERROR;
    char *strData = NULL;
    cJSON *getHealthCodeData = NULL;
    cJSON *deviceInfo = NULL;
    cJSON *deviceType = NULL;
    cJSON *returnData = NULL;
    cJSON *typeItem = NULL;
    struct in_addr addr;
    char ip[32];
    char communityName[EGS_BUFFER_LEN_32_BYTES] = {'\0'};
    char dataSourceName[EGS_BUFFER_LEN_64_BYTES] = {'\0'};

    uint16_t dataSource = 0, i;

    getHealthCodeData = cJSON_CreateObject();
    deviceInfo = cJSON_CreateObject();

    deviceType = cJSON_CreateArray();

    if (NULL == getHealthCodeData || NULL == deviceInfo || NULL == deviceType)

    {
        return NULL;
    }

    memset(ip, 0, sizeof(ip));
    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntop(AF_INET, &addr, ip, sizeof(ip));

    ret = configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_COMMUNITY_NAME, communityName);
    if (OK == ret)
    {
        dataSource = atoi(communityName);
    }
    else
    {
        dataSource = 1;
    }

    uParaAddInt(&getHealthCodeData, "data_source", dataSource);
    uParaAddObject(&getHealthCodeData, "device_info", &deviceInfo);

    uParaAddObject(&getHealthCodeData, "data_types", &deviceType);
    uParaAddString(&deviceInfo, "ip", ip);
    uParaAddString(&deviceInfo, "address", "unknow");
    uParaAddString(&deviceInfo, "latitude", "43");
    uParaAddString(&deviceInfo, "longitude", "100");

    for (i = 1; i <= 5; i++)
    {
        cJSON_AddItemToArray(deviceType, cJSON_CreateNumber(i));

    }
    if (EGS_GET_HEALTH_CODE_BY_IDCARD == info->type)

    {
        if (NULL == info || NULL == info->IDCardNumber || NULL == info->name)
        {
            cJSON_Delete(getHealthCodeData);
            return NULL;
        }
        uParaAddString(&getHealthCodeData, "id_card_number", info->IDCardNumber);
        uParaAddString(&getHealthCodeData, "name", info->name);
    }
    else
    {

        if (NULL == info->qrCodeString)

        {
            cJSON_Delete(getHealthCodeData);
            return NULL;
        }

        uParaAddString(&getHealthCodeData, "qrcode", info->qrCodeString);
    }

    if (IM_PROTOCOL_TYPE_WEB_SOCKET == protocol)
    {
        returnData = cJSON_CreateObject();
        typeItem = cJSON_CreateObject();
    
        if (NULL == returnData || NULL == typeItem)
        {
            cJSON_Delete(getHealthCodeData);
            return NULL;
        }

        uParaAddObject(&returnData, "type", &typeItem);
        uParaAddObject(&returnData, "data", &getHealthCodeData);

        if (EGS_GET_HEALTH_CODE_BY_IDCARD == info->type)
        {
            uParaAddString(&typeItem, "item", "health_idcard");
        }
        else if (EGS_GET_HEALTH_CODE_BY_QRCODE == info->type)

        {
            uParaAddString(&typeItem, "item", "health_qr");
        }
        else
        {

        }
        strData = cJSON_Print(returnData);
        cJSON_Delete(returnData);
    }
    else
    {
        strData = cJSON_Print(getHealthCodeData);
        cJSON_Delete(getHealthCodeData);
    }

    return strData;
}

status_t imHttpApiHealthCodeGetProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    char *postData = NULL;
    int32_t curlFd = -1;
    uint32_t readLen = 0;
    char buf[10240] = {'\0'};
    char url[EGS_BUFFER_LEN_256_BYTES] = {'\0'};


    egsHealthCodeInfoGet_t *info;
    egsHealthCodeInfo_t healthCodeInfo;

    logDebug(imHttpApiLogName, "%s recv health code event\n", __FUNCTION__);

    if (NULL == eventParam)
    {
        return ERROR;
    }

    //getHealthCodePermissionInfo();
    memset(&healthCodeInfo, 0, sizeof(egsHealthCodeInfo_t));
    info = (egsHealthCodeInfoGet_t *)eventParam;

    if (EGS_GET_HEALTH_CODE_BY_IDCARD == info->type)
    {
        uStrSafeCopy(url, EGS_BUFFER_LEN_256_BYTES, EGS_HEALTH_CODE_GET_URL);
    }
    else if (EGS_GET_HEALTH_CODE_BY_QRCODE == info->type)
    {
        uStrSafeCopy(url, EGS_BUFFER_LEN_256_BYTES, EGS_HEALTH_CODE_GET_BY_QRCODE_URL);
    }
    
    postData = imGetHealthCodeDataByJson(info, IM_PROTOCOL_TYPE_HTTP_API);

    if (NULL != postData)
    {
        curlFd = curlClientPostOpen(url, 10, NULL, NULL, NULL, NULL, NULL, postData);
        if (curlFd >= 0)
        {
            readLen = uSocketReadNormalData(curlFd, buf, sizeof(buf)-1); 
            if (readLen > 0)
            {
                healthCodeInfo.buffer = uMalloc(strlen(buf)+1);
                if (NULL == healthCodeInfo.buffer)
                {
                    healthCodeInfo.state = EGS_GET_HEALTH_CODE_FAIL;
                    logError(imHttpApiLogName, "%s healthCodeInfo buffer null \n", __FUNCTION__);
                }
                else
                {
                    uStrSafeCopy(healthCodeInfo.buffer, strlen(buf)+1, buf);
                    healthCodeInfo.state = EGS_GET_HEALTH_CODE_SUCCESS;
                }
            }
            else
            {
                healthCodeInfo.state = EGS_GET_HEALTH_CODE_FAIL;
            }
        }
        else
        {
            healthCodeInfo.state = EGS_GET_HEALTH_CODE_FAIL;
        }
        close(curlFd);

        uFree(postData);
        postData = NULL;
    }
    else
    {
        healthCodeInfo.state = EGS_GET_HEALTH_CODE_FAIL;
    }
    
    healthCodeInfo.type = EGS_HEALTH_CODE_FORMAT_JSON_UCLOUD;
    uEventRaise(EGS_HEALTH_CODE_INFO_EVENT, &healthCodeInfo, sizeof(egsHealthCodeInfo_t));
    return OK;
}

status_t imApiProductHttpInit()
{
    bool_t customAuth = TRUE;
    imHttpApiConfigModuleInit();
    
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostPersonsProcess, IM_HTTP_API_PERSONS_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostPeopleProcess, IM_HTTP_API_PEOPLE_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostConfigProcess, IM_HTTP_API_CONFIG_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostAccessLogProcess, IM_HTTP_API_ACCESSLOG_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostSystemInfoProcess, IM_HTTP_API_SYSTEMINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostDeviceLogProcess, IM_HTTP_API_RELAYLOGS_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostDeviceProcess, IM_HTTP_API_DEVICE_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostConfigFileProcess, IM_HTTP_API_CONFIGFILE_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostCardInfoProcess, IM_HTTP_API_CARDINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostPwdInfoProcess, IM_HTTP_API_PWDINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostServerInfoProcess, IM_HTTP_API_SERVERINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_PERSONS_SOURCE_NAME, (FUNCPTR)imApiProductGetPersionsInfoProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_ACCESSLOG_SOURCE_NAME, (FUNCPTR)imApiProductGetAccessLogInfoProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_CONFIGFILE_SOURCE_NAME, (FUNCPTR)imApiProductGetConfigDataProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);

    /*主动上传过人记录*/
    uEventCare("EGS_EVENT_REPORT", imHttpApiEgsEventHandleProcess, NULL);
    uEventCare("EGS_MQTT_AGENT_EVENT_REPORT", imMqttAgentHttpApiEgsEventHandleProcess, NULL);
    uEventCare(CONFIG_EVENT_NAME, imConfigChangeProcess, NULL);
    uEventCare(IM_SECURITY_INPUT_TRIGGER, (EVENTPROCESS)imHttpApiInputChangedEventProcess, NULL);
    uEventCare(IM_SECURITY_OUTPUT_TRIGGER, (EVENTPROCESS)imHttpApiOutputChangedEventProcess, NULL);

    return OK;
}
