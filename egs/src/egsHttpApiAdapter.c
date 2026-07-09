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
#include "uSocket.h"

#define EGS_REPORT_TASK_NAME            "egsReportTask"
#define EGS_REPORT_TASK_PRIORITY        139
#define EGS_REPORT_TASK_STACK_SIZE      4*1024
#define EGS_REPORT_MSG_NUM_MAX          3

#define EGS_HTTP_API_POST_DEVICE_LOG_URL   "http://127.0.0.1:8888/v1/api/device_log"
#define EGS_MQTT_AGENT_HTTP_API_POST_DEVICE_LOG_URL   "http://127.0.0.1:9999/v1/api/device_log"
#define PLATFORM_ACCESS_CONFIG_ENABLE       1

STATIC char *egsHttpApiLogName = "egs.httpapi";


#define EGS_JSON_KEY_MAC           "mac"
#define EGS_JSON_KEY_RESULT        "result"
#define EGS_JSON_KEY_REASON        "reason"
#define EGS_JSON_KEY_TYPE          "type"
#define EGS_JSON_KEY_EXTRA         "extra"
#define EGS_JSON_KEY_NAME          "name"
#define EGS_JSON_KEY_USER_ID      "userId"
#define EGS_JSON_KEY_RELAY         "relay"
#define EGS_JSON_KEY_TIME          "time"

#define EGS_LOG_NAME_PREFIX        "egs"

// STATIC char *egsPostDeviceLogsInfoByDatetimeGet(cJSON *logItem);

#define FCMS_RELAY_OPEN_INDEX_1        "1"
#define FCMS_RELAY_OPEN_INDEX_2        "2"
#define FCMS_RELAY_OPEN_INDEX_ALL      "1&2"

typedef enum
{
    FCMS_RELAY_OPEN_FAIL = 0, 
    FCMS_RELAY_OPEN_SUCCESS,
}fcmsRelayOpenResult_e;

STATIC MSG_Q_ID gEgsReportMsgQ = NULL;
STATIC bool_t gEgsReportTaskRunning = FALSE;

STATIC status_t egsReportConfigChangeCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize);
STATIC status_t egsReportMsgSend(egsReportInfo_t *msg);


STATIC const char *egsReportTypeToString(egsReportType_e type)
{
    switch(type)
    {
        case EGS_REPORT_RELAY_OPEN:     return "relay open report";
        default:                        return "invalid event";
    }
}

int32_t cJSONAddItemToObjectForHttpApi(cJSON *object,const char *string,cJSON *item)
{
    if (!object || !string)
    {
        return ERROR;
    }

    if (item)
    {
        cJSON_AddStringToObject(object, string, item);
    }
    else
    {
        cJSON_AddStringToObject(object, string, "");
    }
    return OK;
}

STATIC time_t egsApiGetSecTime(int tm_year,int tm_mon,int tm_mday,int tm_hour,int tm_min, int tm_sec, int secOffset)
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

STATIC int32_t egsRelayExtraInfoHeaderCheck(char *string)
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

STATIC int32_t egsPeriodItemCopy(char *src, char *dest, int destLen)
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

static int egsWebEgsFacePictureSave(cJSON *array, char *picturePath)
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
        b64Len = strlen(item->valuestring);
        if (b64Len == 0) return -1;

        if (0 == strncasecmp(item->valuestring, "data:image/", strlen("data:image/")))
        {
            pic = uMalloc(b64Len);
            if (pic)
            {
                length = uB64_pton(item->valuestring+strlen("data:image/jpeg;base64,"), (unsigned char *)pic, b64Len);

                fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
                if (fd < 0)
                {
                    uFree(pic);
                    pic = NULL;
                    logDebug(egsHttpApiLogName, "%s: open error", __FUNCTION__);
                    return -1;
                }
                write(fd, pic, length);
                close(fd);
                uFree(pic);
                pic = NULL;
                return 0;
            }
        }
        else
        {
            pic = uMalloc(b64Len);
            if (pic)
            {
                length = uB64_pton(item->valuestring, (unsigned char *)pic, b64Len);

                fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
                if (fd < 0)
                {
                    uFree(pic);
                    pic = NULL;
                    logDebug(egsHttpApiLogName, "%s: open error.", __FUNCTION__);
                    return -1;
                }
                write(fd, pic, length);
                close(fd);
                uFree(pic);
                pic = NULL;

                return 0;
            }
        }
    }

    return -1;
}

char *egsGetPersionsInfoByJson()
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
    typeItem = cJSON_CreateObject();
    if (NULL == responseData || NULL == dataItem || NULL == typeItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
            responseData = NULL;
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
            dataItem = NULL;
        }
        if (typeItem)
        {
            cJSON_Delete(typeItem);
            typeItem = NULL;
        }
        return NULL;
    }

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "persons_all");
    uParaAddString(&typeItem, "cmd", "get");

    uParaAddObject(&responseData, "data", &dataItem);

    //人像数量
    total = egsSummaryListTotalGet();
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

char *egsAddPersonsByJson(cJSON *array)
{
    egsSummaryInfo_t info;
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
    char cardType[16] = {'\0'};
    char pwdType[16] = {'\0'};
    char relay[8] = {0};
    struct timeval second;
    int32_t ret = 0;

    if (0 != access(EGS_PICTURE_FACE_PATH, 0))
    {
        char cmd[64];
        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "mkdir -p %s", EGS_PICTURE_FACE_PATH);
        osaSystem(cmd);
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

        memset(&info, 0, sizeof(egsSummaryInfo_t));
        memset(status, 0, sizeof(status));
        memset(times, 0, sizeof(times));
        memset(face_id, 0, sizeof(face_id));
        imGetItemValueFromObject("name", info.name, sizeof(info.name), personObject);
        imGetItemValueFromObject("faceID", face_id, sizeof(face_id), personObject);
        imGetItemValueFromObject("status", status, sizeof(status), personObject);
        imGetItemValueFromObject("relay", relay, sizeof(relay), personObject);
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
                    egsPeriodItemCopy(periodValue->valuestring, info.profile, sizeof(info.profile));
                }
            }
        }

        imGetItemValueFromObject(EGS_ITEM_PERSON_OWNER, info.ownerId, sizeof(info.ownerId), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_CARD_TYPE, cardType, sizeof(cardType), personObject);
        info.cardType = atoi(cardType);
        imGetItemValueFromObject(EGS_ITEM_PERSON_CARDID, info.cardId, sizeof(info.cardId), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_NUMBER, info.number, sizeof(info.number), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_SEC_NUMBER, info.secNumber, sizeof(info.secNumber), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_PWD, info.pwd, sizeof(info.pwd), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_PWD_TYPE, pwdType, sizeof(pwdType), personObject);
        info.pwdType = atoi(pwdType);
        imGetItemValueFromObject(EGS_ITEM_PERSON_LOCATION, info.location, sizeof(info.location), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_QR_NUMBER, info.qrNumber, sizeof(info.qrNumber), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_BLUETOOTH_USR_ID, info.bluetoothUsrId, sizeof(info.bluetoothUsrId), personObject);
        imGetItemValueFromObject("floor", info.floorAccess, sizeof(info.floorAccess), personObject);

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
        if (IM_TABLE_SUCCESS == egsFaceInfoGetByFaceId(info.faceId, &info, -1))
        {
            addResult = IM_TABLE_FACEID_EXIST;
        }
        else if (IM_TABLE_SUCCESS == egsSummaryInfoGetByRefId(info.refId, &info, -1))
        {
            addResult = IM_TABLE_REFID_EXIST;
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

            if (0 == strcasecmp(relay, "all") || 0 == strcasecmp(relay, "3"))
            {
                info.relay = RELAY_ALL;
            }
            else if (0 == strcasecmp(relay, "1"))
            {
                info.relay = RELAY_1;
            }
            else if (0 == strcasecmp(relay, "2"))
            {
                info.relay = RELAY_2;
            }

            info.issuingTime = time(NULL);
            gettimeofday(&second,NULL);
            snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);

            //添加人像图片路径改为 绝对路径，需要产品根据需求修改下
            sIoctl(SDEV_ETC_DEFALUT_MMISET_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info.picturePath);
            snprintf(info.picturePath, sizeof(info.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);
            ret = egsWebEgsFacePictureSave(personObject, info.picturePath);
            if (ret == -1)
            {
                memset(info.picturePath, 0, sizeof(info.picturePath));
            }
            //需要返回faceID,传入下面得response中
            response = info.faceId;

            addResult = egsSummaryInfoAdd(&info);
        }
        responseItem = cJSON_CreateObject();
        cJSONAddItemToObjectForHttpApi(responseItem, "name", info.name);
        cJSONAddItemToObjectForHttpApi(responseItem, "faceID", face_id);//faceId
        if (NULL != result)
        {
            cJSONAddItemToObjectForHttpApi(responseItem, "refid", info.refId);//faceId
        }

        if (addResult != 0)
        {
            addResult -= 80000;
        }
        sprintf(reason,"%d",addResult);
        cJSONAddItemToObjectForHttpApi(responseItem, "reason", reason);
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

char *egsAddPeopleByJson(cJSON *array)
{
    egsSummaryInfo_t info;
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

        memset(&info, 0, sizeof(egsSummaryInfo_t));

        if (IM_TABLE_SUCCESS == egsSummaryInfoGetByRefId(info.refId, &info, -1))
        {
            addResult = IM_TABLE_REFID_EXIST;
        }
        else
        {
            imGetItemValueFromObject("name", info.name, sizeof(info.name), personObject);
            imGetItemValueFromObject("refid", info.refId, sizeof(info.refId), personObject);
            imGetItemValueFromObject("address", info.location, sizeof(info.location), personObject);
            imGetItemValueFromObject("virtualCardNumber", info.qrNumber, sizeof(info.qrNumber), personObject);
            info.issuingTime = time(NULL);
            addResult = egsSummaryInfoAdd(&info);
            printf("addResult:%d\n",addResult);
        }

        responseItem = cJSON_CreateObject();
        cJSONAddItemToObjectForHttpApi(responseItem, "name", info.name);
        cJSONAddItemToObjectForHttpApi(responseItem, "refid", info.refId);
        sprintf(reason,"%d",addResult);
        cJSONAddItemToObjectForHttpApi(responseItem, "reason", reason);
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

char *egsDelPersonsByJson(cJSON *array)
{
    int32_t result = IM_TABLE_ERROR;
    char fileName[FILE_PATH_LEN_MAX];
    int total = 0;
    int i = 0, j = 0;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *responseItem = NULL;
    char *strInfo = NULL;
    char reason[16] = {0};
    char searchValue[64] = {0};
    char searchType[64] = {0};
    sDbResult_t *searchResult = NULL;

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

        if(NULL != imGetItemValueFromObject("refid", searchValue, sizeof(searchValue), personObject))
        {
            strncpy(searchType, "refid", strlen("refid"));
        }
        else if ( NULL != imGetItemValueFromObject("faceID", searchValue, sizeof(searchValue), personObject))
        {
            strncpy(searchType, "faceID", strlen("faceID"));
        }
        else if ( NULL != imGetItemValueFromObject("name", searchValue, sizeof(searchValue), personObject))
        {
            strncpy(searchType, "name", strlen("name"));
        }
        else if ( NULL != imGetItemValueFromObject("cardId", searchValue, sizeof(searchValue), personObject))
        {
            strncpy(searchType, "cardId", strlen("cardId"));
        }
        else
        {
            cJSON_Delete(responseData);
            return NULL;
        }

        searchResult = egsDbInfoGet(searchType, searchValue);

        if(searchResult)
        {
            for (j = searchResult->column; j < (searchResult->row + 1) * (searchResult->column); j += searchResult->column)
            {
                result = egsSummaryInfoDelById(strtoull(searchResult->result[j + EGS_ITEM_PERSON_ID_DB_NUM], NULL, 0));
            }
            egsSearchResultFree(searchResult);
        }

        if (result != 0)
        {
            result -= 80000;
        }
        
        responseItem = cJSON_CreateObject();
        cJSONAddItemToObjectForHttpApi(responseItem, searchType, searchValue);

        sprintf(reason,"%d",result);
        cJSONAddItemToObjectForHttpApi(responseItem, "reason", reason);
        cJSON_AddItemToArray(dataItem, responseItem);
    }

    if (result != IM_TABLE_SUCCESS)
    {
        uParaAddString(&responseData, "code", "404");
    }
    else
    {
        uParaAddString(&responseData, "code", "200");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *egsDelAllPersonsByJson(cJSON *array)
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
    total = egsSummaryListTotalGet();
    if (total == 0)
    {
        result = IM_TABLE_NUMBER_EMPTY;
    }
    while (i < total)
    {
        searchResult = egsSummaryInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsHttpApiLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                result = IM_TABLE_ERROR;
                break; 
            }
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {    
                faceId = strtoull(searchResult->result[j+EGS_ITEM_PERSON_FACEID_DB_NUM], NULL, 0);
                if (faceId <= 0)
                {
                    continue;
                }
                result = egsFaceDel(faceId);
                remove(searchResult->result[j+EGS_ITEM_PERSON_PICTURE_DB_NUM]);
                remove(searchResult->result[j+EGS_ITEM_PERSON_FEATURE_DB_NUM]);
                responseItem = cJSON_CreateObject();
                cJSONAddItemToObjectForHttpApi(responseItem, "faceID", searchResult->result[j+EGS_ITEM_PERSON_FACEID_DB_NUM]);
                sprintf(reason,"%d",result);
                cJSONAddItemToObjectForHttpApi(responseItem, "reason", reason);
                cJSON_AddItemToArray(dataItem, responseItem);
            }
            i += searchResult->row;
            egsSearchResultFree(searchResult);
        }
        else
        {
            logError(egsHttpApiLogName, "%s: searchResult Search error.", __FUNCTION__);
            result = IM_TABLE_ERROR;
            break; 
        }
    }	   
    ret = egsDbTableClear(EGS_TABLE_NAME_STR);
    if (result == IM_TABLE_SUCCESS || ret == IM_TABLE_SUCCESS)
    {
        uParaAddString(&responseData, "code", "200");
    }
    else
    {
        uParaAddString(&responseData, "code", "406");
    }
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
    return strInfo;
}

char *egsDelPeopleByJson(cJSON *array, char *condition)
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
    egsSummaryInfo_t personInfo;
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

        if (condition != NULL && (0 == strcmp(condition, "people") || 0 == strcmp(condition, "virtualCard") || 
            0 == strcmp(condition, "face")))
        {
            result = egsSummaryInfoGetByRefId(personInfo.refId, &personInfo, -1);
          
            if(result == IM_TABLE_SUCCESS)
            {
                result = egsSummaryInfoDelById(personInfo.id);
            }
        }
        else
        {
            
        }

        responseItem = cJSON_CreateObject();
        cJSONAddItemToObjectForHttpApi(responseItem, "refid", personInfo.refId);
        sprintf(reason,"%d",result);
        cJSONAddItemToObjectForHttpApi(responseItem, "reason", reason);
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

STATIC void egsConvertSearchResultToJson(sDbResult_t *searchResult, cJSON *dataItem)
{
    int i = 0;
    cJSON *cardDataItem = NULL;

    if (!searchResult || !dataItem)
    {
        return;
    }

    for (i = searchResult->column; i < (searchResult->row + 1) * (searchResult->column); i += searchResult->column)
    {
        cardDataItem = cJSON_CreateObject();
        if (!cardDataItem)
        {
            return;
        }

        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_NAME, searchResult->result[i + EGS_ITEM_PERSON_NAME_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_STATUS, searchResult->result[i + EGS_ITEM_PERSON_STATUS_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_TIMES, searchResult->result[i + EGS_ITEM_PERSON_TIMES_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_RELAY, searchResult->result[i + EGS_ITEM_PERSON_RELAY_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_OWNER, searchResult->result[i + EGS_ITEM_PERSON_OWNER_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_NUMBER, searchResult->result[i + EGS_ITEM_PERSON_NUMBER_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_SEC_NUMBER, searchResult->result[i + EGS_ITEM_PERSON_SEC_NUMBER_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_REF_ID, searchResult->result[i + EGS_ITEM_PERSON_REF_ID_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_FACEID, searchResult->result[i + EGS_ITEM_PERSON_FACEID_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, "pictureData", searchResult->result[i + EGS_ITEM_PERSON_PICTURE_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, "faceFeatures", searchResult->result[i + EGS_ITEM_PERSON_FEATURE_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_CARDID, searchResult->result[i + EGS_ITEM_PERSON_CARDID_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_CARD_TYPE, searchResult->result[i + EGS_ITEM_PERSON_CARD_TYPE_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_PWD, searchResult->result[i + EGS_ITEM_PERSON_PWD_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_PWD_TYPE, searchResult->result[i + EGS_ITEM_PERSON_PWD_TYPE_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_QR_NUMBER, searchResult->result[i + EGS_ITEM_PERSON_QR_NUMBER_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_LOCATION, searchResult->result[i + EGS_ITEM_PERSON_LOCATION_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_BLUETOOTH_USR_ID, searchResult->result[i + EGS_ITEM_PERSON_BLUETOOTH_USR_ID_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, "period", searchResult->result[i+EGS_ITEM_PERSON_PROFILE_DB_NUM]);
        cJSONAddItemToObjectForHttpApi(cardDataItem, "floor", searchResult->result[i+EGS_ITEM_PERSON_FLOORS_DB_NUM]);
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }
}

STATIC void egsConvertSummaryInfoToJson(egsSummaryInfo_t *info, cJSON *dataItem)
{
    char type[8];
    cJSON *cardDataItem = NULL;

    if (!info || !dataItem)
    {
        return;
    }

    cardDataItem = cJSON_CreateObject();
    if (!cardDataItem)
    {
        return;
    }

    cJSONAddItemToObjectForHttpApi(cardDataItem, "name", info->name);
    cJSONAddItemToObjectForHttpApi(cardDataItem, "refid", info->refId);
    cJSONAddItemToObjectForHttpApi(cardDataItem, "faceId", info->faceId);
    cJSONAddItemToObjectForHttpApi(cardDataItem, "pictureData", info->picturePath);
    cJSONAddItemToObjectForHttpApi(cardDataItem, "faceFeatures", info->featurePath);
    cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_CARDID, info->cardId);
    snprintf(type, sizeof(type), "%d", info->cardType);
    cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_CARD_TYPE, type);
    cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_PWD, info->pwd);
    snprintf(type, sizeof(type), "%d", info->pwdType);
    cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_PWD_TYPE, type);
    cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_QR_NUMBER, info->qrNumber);
    cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_LOCATION, info->location);
    cJSONAddItemToObjectForHttpApi(cardDataItem, EGS_ITEM_PERSON_BLUETOOTH_USR_ID, info->bluetoothUsrId);
    cJSONAddItemToObjectForHttpApi(cardDataItem, "period", info->profile);

    cJSON_AddItemToArray(dataItem, cardDataItem);
}

char *egsGetPersonsByJson(cJSON *array, char *condition)
{
    sDbResult_t *searchResult = NULL;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    int32_t i = 0;
    cJSON *responseData = NULL;
    char indexStr[64] = {0};
    char indexList[2][8];
    char faceIdStr[16] = {0};
    char refid[16] = {0};
    egsSummaryInfo_t info;
    char *strInfo = NULL;
    cJSON *typeItem = NULL;
    cJSON *item = NULL;
    int16_t total = 0;
    char type[8] = {0};
    char searchValue[64] = {0};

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

            if (atoi(indexList[1]) >= atoi(indexList[0]) && atoi(indexList[1]) > 0)
            {
                searchResult = egsSummaryInfoSearch(atoi(indexList[1])-atoi(indexList[0])+1, atoi(indexList[0])-1);
            }
        }
        else
        {
            if (TRUE == uStrIsDigit(indexStr) && atoi(indexStr) > 0)
            {
                searchResult = egsSummaryInfoSearch(1, atoi(indexStr)-1);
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

        egsConvertSearchResultToJson(searchResult, dataItem);

        egsSearchResultFree(searchResult);
    }
    else if (condition && ( 0==strcmp(condition, "faceID") || 0==strcmp(condition, "refid") 
            || 0 == strcmp(condition, "cardId") || 0==strcmp(condition, "name")))
    {
        total = cJSON_GetArraySize(array);
        for (i = 0; i < total; i++)
        {
            cJSON *personObject = NULL;
            personObject = cJSON_GetArrayItem(array, i);
    
            if (NULL == personObject)
            {
                cJSON_Delete(responseData);
                return NULL;
            }
            imGetItemValueFromObject(condition, searchValue, sizeof(searchValue), personObject);
            searchResult = egsDbInfoGet(condition, searchValue);
            if (NULL == searchResult)
            {
                continue;
            }

            egsConvertSearchResultToJson(searchResult, dataItem);
            egsSearchResultFree(searchResult);
        }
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

char *egsGetPeopleByJson(cJSON *array, char *condition)
{
    sDbResult_t *searchResult = NULL;
    egsSummaryInfo_t peopleInfo;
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

    peopleObject = cJSON_GetArrayItem(array, i);
    if(NULL == peopleObject)
    {
        cJSON_Delete(responseData);
        return NULL;
    }

    memset(&peopleInfo, 0, sizeof(egsSummaryInfo_t));
    if (condition && 0==strcmp(condition, "index"))
    {
        indexStr = cJSON_Print(peopleObject);
        memset(indexList, 0, sizeof(indexList));

        uStrListGet(indexStr, indexList, 2, 8, '-');

        uFree(indexStr);
        indexStr = NULL;

        if (strchr(indexList[0], '-') != NULL)
        {
            memset(numsList, 0, sizeof(numsList));
            uStrListGet(indexList[0], numsList, 2, 8, '-');

            if (atoi(numsList[1]) >= atoi(numsList[0]) && atoi(numsList[1]) > 0)
            {   
                searchResult = egsSummaryInfoSearch(atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0]) - 1);
            }
        }
        else if (TRUE == uStrIsDigit(indexList[0]) && atoi(indexList[0]) > 0)
        {
             searchResult = egsSummaryInfoSearch(1, atoi(indexList[0]) - 1);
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
            peopleDataItem = cJSON_CreateObject();

            cJSONAddItemToObjectForHttpApi(peopleDataItem, "refid", searchResult->result[i+EGS_ITEM_PERSON_REF_ID_DB_NUM]);
            cJSONAddItemToObjectForHttpApi(peopleDataItem, "name", searchResult->result[i+EGS_ITEM_PERSON_NAME_DB_NUM]);
            cJSONAddItemToObjectForHttpApi(peopleDataItem, "address", searchResult->result[i+EGS_ITEM_PERSON_LOCATION_DB_NUM]);
            cJSONAddItemToObjectForHttpApi(peopleDataItem, "cardNumber", searchResult->result[i+EGS_ITEM_PERSON_CARDID_DB_NUM]);
            cJSONAddItemToObjectForHttpApi(peopleDataItem, "virtualCardNumber", searchResult->result[i+EGS_ITEM_PERSON_QR_NUMBER_DB_NUM]);

            cJSON_AddItemToArray(dataItem, peopleDataItem);
        }

        egsSearchResultFree(searchResult);
    }
    else if (condition && 0==strcmp(condition, "refid"))
    {
        imGetItemValueFromObject("refid", refIdStr, sizeof(refIdStr), peopleObject);

        egsSummaryInfoGetByRefId(refIdStr, &peopleInfo, -1);
        uParaAddString(&responseData, "code", "200");

        peopleDataItem = cJSON_CreateObject();

        cJSONAddItemToObjectForHttpApi(peopleDataItem, "refid", peopleInfo.refId);
        cJSONAddItemToObjectForHttpApi(peopleDataItem, "name", peopleInfo.name);
        cJSONAddItemToObjectForHttpApi(peopleDataItem, "address", peopleInfo.location);

        cJSONAddItemToObjectForHttpApi(peopleDataItem, "cardNumber", peopleInfo.cardId);
        cJSONAddItemToObjectForHttpApi(peopleDataItem, "virtualCardNumber", peopleInfo.qrNumber);
        imPictureToBase64(peopleInfo.picturePath, facePic, IM_PIC_BASE64);
        cJSONAddItemToObjectForHttpApi(peopleDataItem, "pictureData", facePic);

        cJSON_AddItemToArray(dataItem, peopleDataItem);
    }
    else
    {

    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *egsModifyPersonsByJson(cJSON *array)
{
    egsSummaryInfo_t info;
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
    char cardType[16] = {'\0'};
    char pwdType[16] = {'\0'};
    char refid[64] = {0};
    char relay[8] = {0};
    cJSON *pictureItem = NULL;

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
        memset(&info, 0, sizeof(egsSummaryInfo_t));

        if (NULL != imGetItemValueFromObject("refid", refid, sizeof(refid), personObject))
        {
            addResult = egsSummaryInfoGetByRefId(refid,  &info, -1);
            snprintf(face_id, sizeof(face_id), "%llu", info.faceId);
        }
        else if (NULL != imGetItemValueFromObject("faceID", face_id, sizeof(face_id), personObject))
        {
            faceID = strtoull(face_id, NULL, 0);
            addResult = egsFaceInfoGetByFaceId(faceID, &info, -1);
        }
        else
        {
            
        }
        
        imGetItemValueFromObject("name", info.name, sizeof(info.name), personObject);
        imGetItemValueFromObject("status", status, sizeof(status), personObject);
        if (NULL != imGetItemValueFromObject("times", times, sizeof(times), personObject))
        {
            info.times = atoi(times);
        }
        imGetItemValueFromObject("relay", relay, sizeof(relay), personObject);
        
        periodItem = cJSON_GetObjectItem(personObject, "period");
        if (periodItem != NULL)
        {
            memset(info.profile, 0, sizeof(info.profile));
            periodNum = cJSON_GetArraySize(periodItem);
            for (j = 0; j < periodNum; j++)
            {
                cJSON *periodValue = NULL;
                periodValue = cJSON_GetArrayItem(periodItem, j);
                if (periodValue)
                {
                    egsPeriodItemCopy(periodValue->valuestring, info.profile, sizeof(info.profile));
                }
            }
        }

        imGetItemValueFromObject(EGS_ITEM_PERSON_OWNER, info.ownerId, sizeof(info.ownerId), personObject);
        if (NULL != imGetItemValueFromObject(EGS_ITEM_PERSON_CARD_TYPE, cardType, sizeof(cardType), personObject))
        {
            info.cardType = atoi(cardType);
        }
        imGetItemValueFromObject(EGS_ITEM_PERSON_CARDID, info.cardId, sizeof(info.cardId), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_NUMBER, info.number, sizeof(info.number), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_SEC_NUMBER, info.secNumber, sizeof(info.secNumber), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_PWD, info.pwd, sizeof(info.pwd), personObject);
        if (NULL != imGetItemValueFromObject(EGS_ITEM_PERSON_PWD_TYPE, pwdType, sizeof(pwdType), personObject))
        {
            info.pwdType = atoi(pwdType);
        }
        imGetItemValueFromObject(EGS_ITEM_PERSON_LOCATION, info.location, sizeof(info.location), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_QR_NUMBER, info.qrNumber, sizeof(info.qrNumber), personObject);
        imGetItemValueFromObject(EGS_ITEM_PERSON_BLUETOOTH_USR_ID, info.bluetoothUsrId, sizeof(info.bluetoothUsrId), personObject);
        imGetItemValueFromObject("floor", info.floorAccess, sizeof(info.floorAccess), personObject);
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
            }
            
            if (0 == strcasecmp(relay, "all") || 0 == strcasecmp(relay, "3"))
            {
                info.relay = RELAY_ALL;
            }
            else if (0 == strcasecmp(relay, "1"))
            {
                info.relay = RELAY_1;
            }
            else if (0 == strcasecmp(relay, "2"))
            {
                info.relay = RELAY_2;
            }

            pictureItem = cJSON_GetObjectItem(personObject, "pictureData");
            if (pictureItem && pictureItem->valuestring)
            {
                if (strlen(info.featurePath) > 0)
                {
                    remove(info.featurePath);
                }
                if (strlen(info.picturePath) > 0)
                {
                    remove(info.picturePath);
                }
                egsFaceDel(info.faceId);
                gettimeofday(&second,NULL);
                snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);
                snprintf(info.picturePath, sizeof(info.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);
                egsWebEgsFacePictureSave(personObject, info.picturePath);
                egsFaceAdd(info.faceId, info.picturePath);
                sprintf(info.featurePath ,"%s/%llu", EGS_FEATURE_PATH, info.faceId);
            }
            addResult = egsSummaryInfoSetById(&info, info.id);
        }
        else
        {
            responseItem = cJSON_CreateObject();

            if (addResult < 0)
            {
                addResult -= 80000;
            }
            sprintf(reason,"%d",addResult);
            cJSONAddItemToObjectForHttpApi(responseItem, "reason", reason);
            cJSON_AddItemToArray(dataItem, responseItem);
            uParaAddString(&responseData, "code", "406");
            strInfo = cJSON_Print(responseData);
            cJSON_Delete(responseData);
            return strInfo;
        }

        responseItem = cJSON_CreateObject();
        cJSONAddItemToObjectForHttpApi(responseItem, "name", info.name);
        cJSONAddItemToObjectForHttpApi(responseItem, "faceID", face_id);  //faceId
        cJSONAddItemToObjectForHttpApi(responseItem, "refid", info.refId);  //refid
        sprintf(reason,"%d",addResult);
        cJSONAddItemToObjectForHttpApi(responseItem, "reason", reason);
        uParaAddString(&responseData, "code", "200");
        cJSON_AddItemToArray(dataItem, responseItem);
    }
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *egsModifyPeopleByJson(cJSON *array, char *condition)
{
    egsSummaryInfo_t personInfoGet;
    egsSummaryInfo_t faceInfoGet;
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

        memset(&personInfoGet, 0, sizeof(egsSummaryInfo_t));
        imGetItemValueFromObject("name", name, sizeof(name), personObject);
        imGetItemValueFromObject("refid", refId, sizeof(refId), personObject);
        imGetItemValueFromObject("address", address, sizeof(address), personObject);
        imGetItemValueFromObject("virtualCardNumber", cardNumber, sizeof(cardNumber), personObject);
        personInfoGet.issuingTime = time(NULL);

        if (condition && 0==strcmp(condition, "people"))
        {
            if (IM_TABLE_SUCCESS == egsSummaryInfoGetByRefId(refId, &personInfoGet, -1))
            {
                uStrSafeCopy(personInfoGet.name, sizeof(personInfoGet.name), name);
                uStrSafeCopy(personInfoGet.location, sizeof(personInfoGet.location), address);
                uStrSafeCopy(personInfoGet.qrNumber, sizeof(personInfoGet.qrNumber), cardNumber);
            }
            
            egsSummaryInfoSetById(&personInfoGet, personInfoGet.id);
        }
        else if (condition && 0==strcmp(condition, "face"))
        {
            if (IM_TABLE_SUCCESS == egsSummaryInfoGetByRefId(refId, &faceInfoGet, -1))
            {
                egsSummaryInfoDelById(faceInfoGet.id);

                uStrSafeCopy(faceInfoGet.name, sizeof(faceInfoGet.name), name);
                faceInfoGet.issuingTime = time(NULL);
                gettimeofday(&second,NULL);
                snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);
                
                snprintf(faceInfoGet.picturePath, sizeof(faceInfoGet.picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);
                egsWebEgsFacePictureSave(personObject, faceInfoGet.picturePath);
                faceInfoGet.source = EGS_SOURCE_MANUAL_HTTPAPI;
                egsSummaryInfoAdd(&faceInfoGet);
            }
        }
        else
        {

        }
        modifyResult = egsSummaryInfoSetById(&personInfoGet, personInfoGet.id);

        responseItem = cJSON_CreateObject();
        cJSONAddItemToObjectForHttpApi(responseItem, "name", personInfoGet.name);
        cJSONAddItemToObjectForHttpApi(responseItem, "refid", refId);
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

char *egsGetPostAccessLogByIndex(cJSON *root, char *subtypeStr)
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
    if(NULL == root || NULL == subtypeStr || 0 == strlen(subtypeStr))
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
        if (responseData)
        {
            cJSON_Delete(responseData);
            responseData = NULL;
        }
        if (returnType)
        {
            cJSON_Delete(returnType);
            returnType = NULL;
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
            dataItem = NULL;
        }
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
            uFree(indexStr);
            indexStr = NULL;
            if (strchr(indexList[0], '-') != NULL)
            {
                memset(numsList, 0, sizeof(numsList));
                uStrListGet(indexList[0], numsList, 2, 8, '-');
                
                if (atoi(numsList[1]) >= atoi(numsList[0]) && atoi(numsList[1]) > 0)
                {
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
                    cJSONAddItemToObjectForHttpApi(logDataItem, "id", searchResult->result[i]);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "faceID", searchResult->result[i+11]);
                    
                    cJSONAddItemToObjectForHttpApi(logDataItem, "userName", searchResult->result[i+5]);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "extra", searchResult->result[i+6]);
                    //pictureData
                    imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "pictureData", buffer);
                    //snapshotData
                    memset(buffer, 0 ,sizeof(buffer));
                    imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "snapshotData", buffer);
                    memset(buffer, 0 ,sizeof(buffer));
                    imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "faceData", buffer);
                    sprintf(relayStr,"%d",atoi(searchResult->result[i+1])+1);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "relay", relayStr);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "openType", searchResult->result[i+2]);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "openResult", searchResult->result[i+3]);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "openTime", searchResult->result[i+4]);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "reason", searchResult->result[i+10]);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "faceSimilarity", searchResult->result[i+13]);
                    cJSONAddItemToObjectForHttpApi(logDataItem, "facePosition", searchResult->result[i+14]);
                    if (OK == egsRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
                    {
                        extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
                        if (extraJsonInfo)
                        {
                            cJSONAddItemToObjectForHttpApi(logDataItem, "extraJson", extraJsonInfo);
                            free(extraJsonInfo);
                        }
                    }
                    else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
                    {
                        extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
                        if (extraJsonInfo)
                        {
                            cJSONAddItemToObjectForHttpApi(logDataItem, "extraJson", extraJsonInfo);
                            free(extraJsonInfo);
                        }
                    }
                    else
                    {
                        cJSONAddItemToObjectForHttpApi(logDataItem, "extraJson", "");
                    }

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

char *egsPostAccessLogByJson(cJSON *logItem, char *subtypeStr)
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
    startTime = egsApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);

    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 3, 32, ' ');

        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(dateList[1], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = egsApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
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
            cJSONAddItemToObjectForHttpApi(logDataItem, "id", searchResult->result[i]);
            cJSONAddItemToObjectForHttpApi(logDataItem, "faceID", searchResult->result[i+11]);
            
            cJSONAddItemToObjectForHttpApi(logDataItem, "userName", searchResult->result[i+5]);
            cJSONAddItemToObjectForHttpApi(logDataItem, "extra", searchResult->result[i+6]);
            //pictureData
            imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
            cJSONAddItemToObjectForHttpApi(logDataItem, "pictureData", buffer);
            //snapshotData
            memset(buffer, 0 ,sizeof(buffer));
            imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
            cJSONAddItemToObjectForHttpApi(logDataItem, "snapshotData", buffer);
            memset(buffer, 0 ,sizeof(buffer));
            imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
            cJSONAddItemToObjectForHttpApi(logDataItem, "faceData", buffer);
            sprintf(relayStr,"%d",atoi(searchResult->result[i+1])+1);
            cJSONAddItemToObjectForHttpApi(logDataItem, "relay", relayStr);
            cJSONAddItemToObjectForHttpApi(logDataItem, "openType", searchResult->result[i+2]);
            cJSONAddItemToObjectForHttpApi(logDataItem, "openResult", searchResult->result[i+3]);
            cJSONAddItemToObjectForHttpApi(logDataItem, "openTime", searchResult->result[i+4]);
            cJSONAddItemToObjectForHttpApi(logDataItem, "reason", searchResult->result[i+10]);
            cJSONAddItemToObjectForHttpApi(logDataItem, "faceSimilarity", searchResult->result[i+13]);
            cJSONAddItemToObjectForHttpApi(logDataItem, "facePosition", searchResult->result[i+14]);
            if (OK == egsRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
            {
                extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
                if (extraJsonInfo)
                {
                    cJSONAddItemToObjectForHttpApi(logDataItem, "extraJson", extraJsonInfo);
                    free(extraJsonInfo);
                }
            }
            else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
            {
                extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
                if (extraJsonInfo)
                {
                    cJSONAddItemToObjectForHttpApi(logDataItem, "extraJson", extraJsonInfo);
                    free(extraJsonInfo);
                }
            }
            else
            {
                cJSONAddItemToObjectForHttpApi(logDataItem, "extraJson", "");
            }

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
STATIC char * egsPostAccessLogByJsonDelAll(char *subtypeStr)
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;

    logInfo(egsHttpApiLogName, "%s ",__FUNCTION__);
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
 * @brief httpApi通过时间段删除过人记录
 * 
 * @param logItem 时间短数据
 * @return STATIC* 
 */
STATIC char * egsPostAccessLogByDatetimeDel(cJSON *logItem, char *subtypeStr)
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
    logInfo(egsHttpApiLogName, "%s ",__FUNCTION__);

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
    startTime = egsApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);
    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 3, 32, ' ');

        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(dateList[1], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = egsApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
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

STATIC int32_t egsApiProductGetPersionsInfoProcess(int32_t socket, const char *clientIp, char *query)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = egsGetPersionsInfoByJson();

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

int32_t egsGetPeopleAllByJson(int32_t socket)
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    char msgLenStr[8] = {0};
    int32_t faceNums = 0;
    int32_t cardNums = 0;
    int32_t personNums = 0;
    int32_t qrCodeNums = 0;
    char faceNumStr[8] = {0};
    char cardNumStr[8] = {0};
    char personNumStr[8] = {0};
    char qrCodeNumStr[8] = {0};

    responseData = cJSON_CreateObject();
    dataItem = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    if (NULL == responseData || NULL == dataItem || NULL == typeItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
            responseData = NULL;
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
            dataItem = NULL;
        }
        if (typeItem)
        {
            cJSON_Delete(typeItem);
            typeItem = NULL;
        }
        return NULL;
    }

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "people_all");

    uParaAddObject(&responseData, "data", &dataItem);

    egsSummaryListTypeTotalGet(&faceNums, &cardNums, NULL, &qrCodeNums);
    personNums = egsSummaryListTotalGet();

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
        cJSON_Delete(responseData);
        responseData = NULL;
        imApiSendResult(socket, IM_ERRORCODE_500, "");
        return OK;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (socket, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(socket, strInfo, strlen(strInfo));
    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
    cJSON_Delete(responseData);
    uFree(strInfo);
    strInfo = NULL;
    return OK;
}

/*--------------------------Record--------------------------*/
STATIC int32_t egsApiAddPersonsByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = egsAddPersonsByJson(array);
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

STATIC int32_t egsApiAddPeopleByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = egsAddPeopleByJson(array);
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t egsApiDelPersonsByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = egsDelPersonsByJson(array);
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_406, "");
        return OK;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t egsApiDelPeopleByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = egsDelPeopleByJson(array, condition);
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t egsApiGetPersonsByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = egsGetPersonsByJson(array, condition);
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

STATIC int32_t egsApiGetPeopleByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[16] = {0};

    strData = egsGetPeopleByJson(array, condition);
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

STATIC int32_t egsApiModifyPersonsByJson(int32_t sock, cJSON *array)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = egsModifyPersonsByJson(array);

    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    return OK;
}

STATIC int32_t egsApiModifyPeopleByJson(int32_t sock, cJSON *array, char *condition)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    strData = egsModifyPeopleByJson(array, condition);
    if (strData == NULL)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "");
        return OK;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
    uFree(strData);
    strData = NULL;
    return OK;
}

STATIC int32_t egsApiPostPersonsProcess(mtHttpPostParam_t *param)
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
            cJSON_Delete(root);  
            return ERROR;
        }
        logInfo(egsHttpApiLogName, "%s json type get success",__FUNCTION__);
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        logDebug(egsHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
        if(0 == strcmp(cmdStr, "delAll"))
        {
            char msgLenStr[16] = {0};
            strData = egsDelAllPersonsByJson(cJSON_GetObjectItem(root, "persons"));
            if (strData == NULL)
            {
                imApiSendResult(param->sock, IM_ERRORCODE_500, "");
                cJSON_Delete(root);  
                return OK;
            }            
            memset(msgLenStr, 0, sizeof(msgLenStr));
            snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
            HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
            HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
            //logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
            uFree(strData);
            cJSON_Delete(root);  
            return OK;
        }

        subType = cJSON_GetObjectItem(root, "persons");
        if (NULL == subType)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "");
            cJSON_Delete(root);  
            return ERROR;
        }
        logInfo(egsHttpApiLogName, "%s json subType get success",__FUNCTION__);
        if (0 == strcmp(cmdStr, "add"))
        {
            status = egsApiAddPersonsByJson(param->sock, subType);
            cJSON_Delete(root);  
            return status;

        }
        else if(0 == strcmp(cmdStr, "del"))
        {
            status = egsApiDelPersonsByJson(param->sock, subType);
            cJSON_Delete(root);  
            return status;
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(egsHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            status =  egsApiGetPersonsByJson(param->sock, subType, conditionStr);
            cJSON_Delete(root);  
            return status;
        }
        else if(0 == strcmp(cmdStr, "modify"))
        {
            status =  egsApiModifyPersonsByJson(param->sock, subType);
            cJSON_Delete(root);  
            return status;
        }
    }
    logDebug(egsHttpApiLogName, "%s json parse error",__FUNCTION__);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    return OK;
}

STATIC int32_t egsApiPostPersonsManagementProcess(mtHttpPostParam_t *param)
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
            cJSON_Delete(root);  
            return ERROR;
        }
        logInfo(egsHttpApiLogName, "%s json type get success",__FUNCTION__);
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        logDebug(egsHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
        if(0 == strcmp(cmdStr, "delAll"))
        {
            char msgLenStr[16] = {0};
            strData = egsDelAllPersonsByJson(cJSON_GetObjectItem(root, "persons"));
            if (strData == NULL)
            {
                imApiSendResult(param->sock, IM_ERRORCODE_500, "");
                cJSON_Delete(root);  
                return OK;
            }            
            memset(msgLenStr, 0, sizeof(msgLenStr));
            snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
            HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
            HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
            //logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strData);
            uFree(strData);
            cJSON_Delete(root);  
            return OK;
        }

        subType = cJSON_GetObjectItem(root, "persons");
        if (NULL == subType)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "");
            cJSON_Delete(root);  
            return ERROR;
        }
        logInfo(egsHttpApiLogName, "%s json subType get success",__FUNCTION__);
        if (0 == strcmp(cmdStr, "add"))
        {
            status =  egsApiAddPersonsByJson(param->sock, subType);
            cJSON_Delete(root); 
            return status; 

        }
        else if(0 == strcmp(cmdStr, "del"))
        {
            status =  egsApiDelPersonsByJson(param->sock, subType);
            cJSON_Delete(root); 
            return status; 
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(egsHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            status =  egsApiGetPersonsByJson(param->sock, subType, conditionStr);
            cJSON_Delete(root); 
            return status; 
        }
        else if(0 == strcmp(cmdStr, "modify"))
        {
            status =  egsApiModifyPersonsByJson(param->sock, subType);
            cJSON_Delete(root); 
            return status; 
        }
    }
    logDebug(egsHttpApiLogName, "%s json parse error",__FUNCTION__);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    return OK;
}

STATIC int32_t egsApiPostPeopleProcess(mtHttpPostParam_t *param)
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
            cJSON_Delete(root);  
            return ERROR;
        }
        logInfo(egsHttpApiLogName, "%s json type get success",__FUNCTION__);
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        logDebug(egsHttpApiLogName, "%s cmdStr is :(%s)",__FUNCTION__,cmdStr);
        if(0 == strcmp(cmdStr, "delAll"))
        {
            egsSummaryInfoDelAll();       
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
            logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
            uFree(strInfo);
            strInfo = NULL;
            cJSON_Delete(root);  
            return OK;
        }
        else if(0 == strcmp(cmdStr, "peopleAll"))
        {
            egsGetPeopleAllByJson(param->sock);
        }

        subType = cJSON_GetObjectItem(root, "people");
        if (NULL == subType)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "");
            cJSON_Delete(root);  
            return ERROR;
        }
        logInfo(egsHttpApiLogName, "%s json subType get success",__FUNCTION__);
        if (0 == strcmp(cmdStr, "add"))
        {
            status =  egsApiAddPeopleByJson(param->sock, subType);
            cJSON_Delete(root); 
            return status; 
            
        }
        else if(0 == strcmp(cmdStr, "del"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(egsHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            status = egsApiDelPeopleByJson(param->sock, subType, conditionStr);
            cJSON_Delete(root); 
            return status; 
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(egsHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            status =  egsApiGetPeopleByJson(param->sock, subType, conditionStr);
            cJSON_Delete(root); 
            return status; 
        }
        else if(0 == strcmp(cmdStr, "modify"))
        {
            imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
            logDebug(egsHttpApiLogName, "%s conditionStr is:(%s)",__FUNCTION__,conditionStr);
            status =  egsApiModifyPeopleByJson(param->sock, subType, conditionStr);
            cJSON_Delete(root); 
            return status; 
        }
    }

    imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    return OK;
}

// /*--------------------------Record--------------------------*/
// /*
// STATIC void egsApiPostRecordProcess(int32_t sock, char *data)
// {
//     cJSON * root = NULL;
//     cJSON * dataItem = NULL;
//     relayLogsInfo_t info;
//     char relayStr[8] = {0};
//     char openTypeStr[8] = {0};
//     char openResultStr[8] = {0};
//     char openTimeStr[8] = {0};
//     status_t status = ERROR;

//     root = cJSON_Parse(data);
//     if (root)
//     {
//         dataItem = cJSON_GetObjectItem(root, "data");
//         if (NULL==dataItem)
//         {
//             imApiSendResult(sock, IM_ERRORCODE_301, "");
//             return;
//         }

//         if (cJSON_Array == dataItem->type)
//         {
//             dataItem = cJSON_GetArrayItem(dataItem, 0);
//         }

//         memset(&info, 0, sizeof(relayLogsInfo_t));
//         getItemValueFromObject("id", info.id, sizeof(info.id), array);
//         imGetItemValueFromObject("relay", relayStr, sizeof(relayStr), dataItem);
//         info.relay = atoi(relayStr);
//         imGetItemValueFromObject("openType", openTypeStr, sizeof(openTypeStr), dataItem);
//         info.openType = atoi(openTypeStr);
//         imGetItemValueFromObject("openResult", openResultStr, sizeof(openResultStr), dataItem);
//         info.openResult = atoi(openResultStr);
//         imGetItemValueFromObject("openTime", openTimeStr, sizeof(openTimeStr), dataItem);
//         info.openTime = atoi(openTimeStr);
//         imGetItemValueFromObject("userName", info.userName, sizeof(info.userName), dataItem);
//         imGetItemValueFromObject("extra", info.extra, sizeof(info.extra), dataItem);

//         imGetItemValueFromObject("pictureData", info.recordPic, sizeof(info.recordPic), dataItem);
//         imGetItemValueFromObject("snapshotData", info.currentPic, sizeof(info.currentPic), dataItem);

//         getItemValueFromObject("reason", info.reason, sizeof(info.reason), dataItem);

//         status = relayLogsInfoAdd(&info);
//     }

//     if (status < 0)
//     {
//         imApiSendResult(sock, IM_ERRORCODE_301, "");
//     }
//     else
//     {
//         imApiSendResult(sock, IM_SUCCESSCODE_200, "");
//     }
// }
// */

STATIC char * egsPostAccessLogByIndexDel(cJSON *logItem, char *subtypeStr)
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

    logInfo(egsHttpApiLogName, "%s ",__FUNCTION__);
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

STATIC int32_t egsApiPostAccessLogProcess(mtHttpPostParam_t *param)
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
            strData = egsGetPostAccessLogByIndex(root, subtypeStr);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = egsPostAccessLogByJson(logItem, subtypeStr);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(egsHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            cJSON_Delete(root);  
            return OK;
        }
    }
    else if (0 == strcmp(cmdStr, "delAll"))
    {
        strData = egsPostAccessLogByJsonDelAll(subtypeStr);
    }
    else if (0 == strcmp(cmdStr, "del"))
    {
        if(0 == strcmp(conditionStr, "index"))
        {
            strData = egsPostAccessLogByIndexDel(logItem, subtypeStr);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = egsPostAccessLogByDatetimeDel(logItem, subtypeStr);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(egsHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            cJSON_Delete(root);  
            return OK;
        }
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        logError(egsHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,cmdStr);
        cJSON_Delete(root);  
        return OK;
    }
    if (strData == NULL)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        cJSON_Delete(root);  
        return OK;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
    logDebug(egsHttpApiLogName, "%s strlen(strData) = %d",__FUNCTION__,strlen(strData));
    cJSON_Delete(root);  
    uFree(strData);
    return OK;
}

/**
 * @brief httpApi删除全部开门日志
 * 
 * @return char* 
 */
STATIC char * egsPostDeviceLogByJsonDelAll()
{
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;

    logInfo(egsHttpApiLogName, "%s ",__FUNCTION__);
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
STATIC char * egsPostDeviceLogByindexDel(cJSON *logItem)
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

    logInfo(egsHttpApiLogName, "%s ",__FUNCTION__);
    if (NULL == imGetItemValueFromObject("index", typeStr, sizeof(typeStr), logItem))
    {
        logInfo(egsHttpApiLogName, "%s have not index item!!!",__FUNCTION__);
        return NULL;
    }
    Total = relayLogsListTotalGetByType(RELAY_LOGS_NORMAL_TABLE);
    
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

/**
 * @brief httpApi通过时间段删除过人记录
 * 
 * @param logItem 时间短数据
 * @return STATIC* 
 */
STATIC char * egsPostDeviceLogByDatetimeDel(cJSON *logItem)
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
    logInfo(egsHttpApiLogName, "%s ",__FUNCTION__);

    if (NULL == imGetItemValueFromObject("datetime", typeStr, sizeof(typeStr), logItem))
    {
        logInfo(egsHttpApiLogName, "%s have not datetime item!!",__FUNCTION__);
        return NULL;
    }

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == typeItem || NULL == dataItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
            responseData = NULL;
        }
        if (typeItem)
        {
            cJSON_Delete(typeItem);
            typeItem = NULL;
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
            dataItem = NULL;
        }
        return NULL;
    }
    uParaAddObject(&responseData, "type", &typeItem);
    cJSON_AddItemToObject(responseData, "data", dataItem);
    uParaAddString(&typeItem, "item", "device_log");
    uParaAddString(&typeItem, "cmd", "del");
    uParaAddString(&typeItem, "condition", "datetime");
    uParaAddString(&responseData, "code", "200");


    memset(dateList, 0, sizeof(dateList));
    uStrListGet(typeStr, dateList, 2, 32, '-');
    uStrListGet(dateList[0], startList, 2, 32, ' ');
    memset(startDateList, 0, sizeof(startDateList));
    memset(startTimeList, 0, sizeof(startTimeList));
    uStrListGet(startList[0], startDateList, 3, 16, '.');
    uStrListGet(startList[1], startTimeList, 3, 16, ':');

    startTime = egsApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);
    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 2, 32, ' ');
        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(endList[0], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = egsApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
    }
    else
    {
        endTime = time(NULL);
    }
    searchResult = relayLogsAllInfoSearchByTime(startTime,endTime);
    if (NULL != searchResult)
    {
        uParaAddInt(&responseData, "total", searchResult->row);

        relayLogsDelInfo_t delInfo;
        memset(&delInfo,0,sizeof(relayLogsDelInfo_t));
        delInfo.type = RELAY_LOGS_DELETE_BY_DATETIME;
        delInfo.startTime = startTime;
        delInfo.endTime = endTime;
        delInfo.limit = searchResult->row;
        uStrSafeCopy(delInfo.tableName,sizeof(delInfo.tableName),NORMAL_RELAY_LOGS_TABLE_NAME_STR);
        egsSearchResultFree(searchResult);
        ret = relayLogsDel(&delInfo);
        if(IM_TABLE_SUCCESS != ret)
        {
            uParaAddInt(&responseData, "total", 0);
        }

        egsSearchResultFree(searchResult);
        searchResult = NULL;
    }
    else
    {
        uParaAddInt(&responseData, "total", 0);
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *egsPostDeviceLogsInfoByJson(cJSON *root)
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
        if (responseData)
        {
            cJSON_Delete(responseData);
            responseData = NULL;
        }
        if (returnType)
        {
            cJSON_Delete(returnType);
            returnType = NULL;
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
            dataItem = NULL;
        }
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

                if (atoi(numsList[1]) >= atoi(numsList[0]) && atoi(numsList[1]) > 0)
                {   
                    searchResult = relayLogsAllInfoSearch(SORT_INVALID,atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                }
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
                uFree(indexStr);
                return strInfo;
            }
            uParaAddInt(&responseData, "total", searchResult->row);
            uParaAddString(&responseData, "code", "200");
            for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
            {
                 logsDataItem = cJSON_CreateObject();
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "id", searchResult->result[i]); 
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "faceID", searchResult->result[i+11]);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "userName", searchResult->result[i+5]);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "extra", searchResult->result[i+6]);
                 //pictureData
                 imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "pictureData", buffer);
                 //snapshotData
                 memset(buffer, 0 ,sizeof(buffer));
                 imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "snapshotData", buffer);
                 memset(buffer, 0 ,sizeof(buffer));
                 imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "faceData", buffer);
                 cJSON_AddNumberToObject(logsDataItem, "relay", atoi(searchResult->result[i+1])+1);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "openType", searchResult->result[i+2]);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "openResult", searchResult->result[i+3]);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "openTime", searchResult->result[i+4]);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "reason", searchResult->result[i+10]);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "faceSimilarity", searchResult->result[i+13]);
                 cJSONAddItemToObjectForHttpApi(logsDataItem, "facePosition", searchResult->result[i+14]);
                 if (OK == egsRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
                 {
                     extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
                     if (extraJsonInfo)
                     {
                         cJSONAddItemToObjectForHttpApi(logsDataItem, "extraJson", extraJsonInfo);
                         free(extraJsonInfo);
                     }
                 }
                 else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
                 {
                     extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
                     if (extraJsonInfo)
                     {
                         cJSONAddItemToObjectForHttpApi(logsDataItem, "extraJson", extraJsonInfo);
                         free(extraJsonInfo);
                     }
                 }
                 else
                 {
                     cJSONAddItemToObjectForHttpApi(logsDataItem, "extraJson", "");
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
        uFree(indexStr);
        return strInfo;
    }
}

STATIC char *egsPostDeviceLogsInfoByDatetimeGet(cJSON *logItem)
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
    logInfo(egsHttpApiLogName, "%s ",__FUNCTION__);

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
    startTime = egsApiGetSecTime(atoi(startDateList[0]), atoi(startDateList[1])-1, atoi(startDateList[2]), atoi(startTimeList[0]), atoi(startTimeList[1]), atoi(startTimeList[2]), 0);
    if (strlen(dateList[1]))
    {
        uStrListGet(dateList[1], endList, 3, 32, ' ');

        memset(endDateList, 0, sizeof(endDateList));
        memset(endTimeList, 0, sizeof(endTimeList));
        uStrListGet(dateList[1], endDateList, 3, 16, '.');
        uStrListGet(endList[1], endTimeList, 3, 16, ':');
        endTime = egsApiGetSecTime(atoi(endDateList[0]), atoi(endDateList[1])-1, atoi(endDateList[2]), atoi(endTimeList[0]), atoi(endTimeList[1]), atoi(endTimeList[2]), 0);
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
        cJSONAddItemToObjectForHttpApi(logsDataItem, "id", searchResult->result[i]); 
        cJSONAddItemToObjectForHttpApi(logsDataItem, "faceID", searchResult->result[i+11]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "userName", searchResult->result[i+5]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "extra", searchResult->result[i+6]);
        //pictureData
        imPictureToBase64(searchResult->result[i+7], buffer, IM_PIC_BASE64);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "pictureData", buffer);
        //snapshotData
        memset(buffer, 0 ,sizeof(buffer));
        imPictureToBase64(searchResult->result[i+8], buffer, IM_PIC_BASE64);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "snapshotData", buffer);
        memset(buffer, 0 ,sizeof(buffer));
        imPictureToBase64(searchResult->result[i+12], buffer, IM_PIC_BASE64);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "faceData", buffer);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "relay", searchResult->result[i+1]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "openType", searchResult->result[i+2]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "openResult", searchResult->result[i+3]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "openTime", searchResult->result[i+4]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "reason", searchResult->result[i+10]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "faceSimilarity", searchResult->result[i+13]);
        cJSONAddItemToObjectForHttpApi(logsDataItem, "facePosition", searchResult->result[i+14]);
        if (OK == egsRelayExtraInfoHeaderCheck(searchResult->result[i+6]))
        {
            extraJsonInfo = imExtraInfoCreatByJson(searchResult->result[i+6]);
            if (extraJsonInfo)
            {
                cJSONAddItemToObjectForHttpApi(logsDataItem, "extraJson", extraJsonInfo);
                free(extraJsonInfo);
            }
        }
        else if (strlen(searchResult->result[i+6]) > 0)/*兼容*/
        {
            extraJsonInfo = imExtraInfoCompatibleCreatByJson(searchResult->result[i+6], atoi(searchResult->result[i+2]));
            if (extraJsonInfo)
            {
                cJSONAddItemToObjectForHttpApi(logsDataItem, "extraJson", extraJsonInfo);
                free(extraJsonInfo);
            }
        }
        else
        {
            cJSONAddItemToObjectForHttpApi(logsDataItem, "extraJson", "");
        }
        cJSON_AddItemToArray(dataItem, logsDataItem);
    }
    egsSearchResultFree(searchResult);
    
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *egsDeviceLogCreatByJson(egsReportInfo_t *receiveInfo)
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
    int32_t snapshotMode = securityConfigIncludeSnapshotEnableGet();
    if (NULL == receiveInfo)
    {
        logError(egsHttpApiLogName, "%s receive Info is NULL!!\n", __FUNCTION__);
        return NULL;
    }

    logDebug(egsHttpApiLogName, "%s snapshotMode = %d\n", __FUNCTION__, snapshotMode);

    openInfo.result = receiveInfo->u.openInfo.result;
    openInfo.type = receiveInfo->u.openInfo.type;
    openInfo.relayIndex = receiveInfo->u.openInfo.relayIndex+1;
    openInfo.reason = receiveInfo->u.openInfo.reason;
    uStrSafeCopy(openInfo.extra, sizeof(openInfo.extra), receiveInfo->u.openInfo.extra);


    if (snapshotMode & SECURITY_CONFIG_SNAPSHOT_SCENE_BIT) // 上报场景图
    {
        if (0 != strlen(receiveInfo->u.openInfo.extraSnapshotPicture)) //优先使用额外抓拍的图片,编码后及时删除
        {   
            imPictureToBase64(receiveInfo->u.openInfo.extraSnapshotPicture, recordPic, IM_PIC_BASE64);
            if (remove(receiveInfo->u.openInfo.extraSnapshotPicture) != 0)
            {
                logError(egsHttpApiLogName, "%s: Failed to remove picture at %s\n", __FUNCTION__, receiveInfo->u.openInfo.recordPic);
            }
        }
        else
        {
            imPictureToBase64(receiveInfo->u.openInfo.recordPic, recordPic, IM_PIC_BASE64);
        }
    }

    if (snapshotMode & SECURITY_CONFIG_SNAPSHOT_FACE_BIT) // 上报场景中的人脸图
    {
        imPictureToBase64(receiveInfo->u.openInfo.currentPic, currentPic, IM_PIC_BASE64);
    }
    if (snapshotMode & SECURITY_CONFIG_SNAPSHOT_FACE_RECOGNITION_BIT) // 上报人脸识别图
    {
        imPictureToBase64(receiveInfo->u.openInfo.facePic, facePic, IM_PIC_BASE64);
    }
    uStrSafeCopy(openInfo.refID, sizeof(openInfo.refID), receiveInfo->u.openInfo.refID);
    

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
    cJSONAddItemToObjectForHttpApi(openInfoItem, "refID", openInfo.refID);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "mac", macStr);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "userName", receiveInfo->u.openInfo.userName);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "extra", openInfo.extra);

    if (0 != strlen(recordPic))
    {
        cJSONAddItemToObjectForHttpApi(openInfoItem, "snapshot", recordPic); //场景图
    }
    
    if (0 != strlen(currentPic))
    {
        cJSONAddItemToObjectForHttpApi(openInfoItem, "faceSnapshot", currentPic); //场景图裁出来的人脸
    }
    if (0 != strlen(facePic))
    {
        cJSONAddItemToObjectForHttpApi(openInfoItem, "faceData", facePic); //人脸识别图
    }

    snprintf(temp, sizeof(temp), "%d", openInfo.relayIndex);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "relay", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.type);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "openType", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.result);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "openResult", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.reason);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "reason", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openTime);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "openTime", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%lf", receiveInfo->u.openInfo.faceSimilarity);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "faceSimilarity", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d,%d,%d,%d", receiveInfo->u.openInfo.faceRect.x, receiveInfo->u.openInfo.faceRect.y,
                            receiveInfo->u.openInfo.faceRect.w, receiveInfo->u.openInfo.faceRect.h);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "facePosition", temp);

    if (OK == egsRelayExtraInfoHeaderCheck(openInfo.extra))
    {
        extraJsonInfo = imExtraInfoCreatByJson(openInfo.extra);
        if (extraJsonInfo)
        {
            cJSONAddItemToObjectForHttpApi(openInfoItem, "extraJson", extraJsonInfo);
            free(extraJsonInfo);
        }
    }
    else
    {
        cJSONAddItemToObjectForHttpApi(openInfoItem, "extraJson", "");
    }

    cJSON_AddItemToArray(dataItem, openInfoItem);

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    return strInfo;
}

char *egsDeviceLogNoFaceInfoCreatByJson(egsReportInfo_t *receiveInfo)
{
    egsRelayOpenInfo_t openInfo = {0};
    cJSON *openInfoItem = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    char macStr[40] = {0};
    int32_t openTime = 0;
    char *strInfo = NULL;
    char temp[32] = {'\0'};
    char *extraJsonInfo = NULL;
    char snapShotPic[IM_PIC_BASE64] = {0};
    int32_t snapshotMode = securityConfigIncludeSnapshotEnableGet();
    if (NULL == receiveInfo)
    {
        logError(egsHttpApiLogName, "%s receive Info is NULL!!\n", __FUNCTION__);   
        return NULL;
    }

    openInfo.result = receiveInfo->u.openInfo.result;
    openInfo.type = receiveInfo->u.openInfo.type;
    openInfo.relayIndex = receiveInfo->u.openInfo.relayIndex+1;
    openInfo.reason = receiveInfo->u.openInfo.reason;
    uStrSafeCopy(openInfo.recordPic, sizeof(openInfo.recordPic), receiveInfo->u.openInfo.recordPic);
    uStrSafeCopy(openInfo.extraSnapshotPicture, sizeof(openInfo.extraSnapshotPicture), receiveInfo->u.openInfo.extraSnapshotPicture);

    uStrSafeCopy(openInfo.extra, sizeof(openInfo.extra), receiveInfo->u.openInfo.extra);

    uStrSafeCopy(openInfo.refID, sizeof(openInfo.refID), receiveInfo->u.openInfo.refID);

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
    cJSONAddItemToObjectForHttpApi(openInfoItem, "mac", macStr);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "userName", receiveInfo->u.openInfo.userName);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "extra", openInfo.extra);

    snprintf(temp, sizeof(temp), "%d", openInfo.relayIndex);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "relay", temp);

    cJSONAddItemToObjectForHttpApi(openInfoItem, "refID", openInfo.refID);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.type);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "openType", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.result);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "openResult", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openInfo.reason);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "reason", temp);

    memset(temp, 0, sizeof(temp));
    snprintf(temp, sizeof(temp), "%d", openTime);
    cJSONAddItemToObjectForHttpApi(openInfoItem, "openTime", temp);

    if(snapshotMode & SECURITY_CONFIG_SNAPSHOT_SCENE_BIT)
    {
        if (strlen(openInfo.extraSnapshotPicture) > 0 && access(openInfo.extraSnapshotPicture, F_OK) == 0)
        {
            imPictureToBase64(openInfo.extraSnapshotPicture, snapShotPic, IM_PIC_BASE64); // 转换图片为Base64编码
            cJSONAddItemToObjectForHttpApi(openInfoItem, "snapshot", snapShotPic);
            if(remove(openInfo.extraSnapshotPicture) != 0)
            {
                logError(egsHttpApiLogName, "%s: Failed to remove picture at %s\n", __FUNCTION__, openInfo.extraSnapshotPicture);
            }
        }

    }

    if (OK == egsRelayExtraInfoHeaderCheck(openInfo.extra))
    {
        extraJsonInfo = imExtraInfoCreatByJson(openInfo.extra);
        if (extraJsonInfo)
        {
            cJSONAddItemToObjectForHttpApi(openInfoItem, "extraJson", extraJsonInfo);
            free(extraJsonInfo);
        }
    }
    else
    {
        cJSONAddItemToObjectForHttpApi(openInfoItem, "extraJson", "");
    }

    cJSON_AddItemToArray(dataItem, openInfoItem);

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    return strInfo;
}

STATIC int32_t egsApiPostDeviceLogProcess(mtHttpPostParam_t *param)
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
        cJSON_Delete(root);
        logError(egsHttpApiLogName, "%s root json info error\n", __FUNCTION__);
        return OK;
    }

    if (0 == strcmp(cmdStr, "get"))
    {
        if(0 == strcmp(conditionStr, "index"))
        {
            strData = egsPostDeviceLogsInfoByJson(root);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = egsPostDeviceLogsInfoByDatetimeGet(logItem);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(egsHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            cJSON_Delete(root);  
            return OK;
        }  
    }
    else if(0 == strcmp(cmdStr, "delAll"))
    {
        strData = egsPostDeviceLogByJsonDelAll();
    }
    else if(0 == strcmp(cmdStr, "del"))
    {
        if(0 == strcmp(conditionStr, "index"))
        {
            strData = egsPostDeviceLogByindexDel(logItem);
        }
        else if(0 == strcmp(conditionStr, "datetime"))
        {
            strData = egsPostDeviceLogByDatetimeDel(logItem);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_406, "");
            logError(egsHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,conditionStr);
            cJSON_Delete(root);  
            return OK;
        }
    }
    else
    {
        cJSON_Delete(root);
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        logError(egsHttpApiLogName, "%s [%s] json info error\n", __FUNCTION__,cmdStr);
        return OK;
    }

    if (strData == NULL)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        logError(egsHttpApiLogName, "%s strData == NULL.\n", __FUNCTION__);
        cJSON_Delete(root);  
        return OK;
    }
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
    cJSON_Delete(root);  
    uFree(strData);
    return OK;
}

int32_t egsParseCardInfoForJson(egsSummaryInfo_t *cardInfo, cJSON *item)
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
        memset(cardInfo->profile, 0, sizeof(cardInfo->profile));
        periodNum = cJSON_GetArraySize(periodItem);
        for (j = 0; j < periodNum; j++)
        {
            cJSON *periodValue = NULL;
            periodValue = cJSON_GetArrayItem(periodItem, j);
            if (periodValue)
            {
                egsPeriodItemCopy(periodValue->valuestring, cardInfo->profile, sizeof(cardInfo->profile));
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

char *egsPostCardInfoByJson(cJSON *root)
{
    cJSON * typeItem = NULL;
    cJSON * dooropenItem = NULL;
    cJSON * responseData = NULL;
    cJSON * returnData = NULL;
    cJSON * returnType = NULL;
    cJSON * dataItem = NULL;
    cJSON *cardDataItem = NULL;
    char refId[64] = {0};
    char cardId[64] = {0};
    char cmdStr[64] = {0};
    char relayStr[32];
    char cardNumber[128] = {'\0'};
    egsSummaryInfo_t info;
    egsSummaryInfo_t getCardInfo;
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

    memset(&info, 0, sizeof(egsSummaryInfo_t));
    memset(&getCardInfo, 0, sizeof(egsSummaryInfo_t));
    
    typeItem = cJSON_GetObjectItem(root, "type");
    dooropenItem = cJSON_GetObjectItem(root, "card");
    if (NULL == typeItem || NULL == dooropenItem)
    {
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    logDebug(egsHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
    responseData = cJSON_CreateObject();

    returnType = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
            responseData = NULL;
        }
        if (returnType)
        {
            cJSON_Delete(returnType);
            returnType = NULL;
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
            dataItem = NULL;
        }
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
            memset(&info, 0, sizeof(egsSummaryInfo_t));
            cJSON *cardObject = NULL;
            cardObject = cJSON_GetArrayItem(dooropenItem, i);
            if(NULL == cardObject)
            {
               cJSON_Delete(responseData);
               return NULL;
            }
            
            egsParseCardInfoForJson(&info, cardObject);  
            if(0 != strlen(info.refId))
            {
                dbRes = egsSummaryInfoGetByRefId(info.refId, &getCardInfo, -1);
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
            ret = egsSummaryInfoAdd(&info);
            if (ret >= 0)
            {   
                result = OK;
                logDebug(egsHttpApiLogName, "%s egsCardInfoAdd :%s success!!\n", __FUNCTION__, info.cardId);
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
                dbRes = egsSummaryInfoGetByRefId(refId, &getCardInfo, -1);
            }
            else
            {
                imGetItemValueFromObject("cardNumber", cardNumber, sizeof(cardNumber), cardObject);
                dbRes = egsCardInfoGetByCardId(cardNumber, &getCardInfo, -1);
            }
            if(dbRes >= 0)
            {
                ret = egsSummaryInfoDelById(getCardInfo.id);
                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(egsHttpApiLogName, "%s egsCardInfoDelById :%s success!!\n", __FUNCTION__, info.cardId);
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
    // else if (0 == strcmp(cmdStr, "delAll"))
    // {
    //     uParaAddString(&returnType, "cmd", "delAll");
    //     dataItem = cJSON_CreateArray();
    //     cJSON_AddItemToObject(responseData, "data", dataItem);
    //     ret = egsCardInfoDelAll();
    //     if (ret >= 0)
    //     {   
    //         result = OK;
    //         logDebug(egsHttpApiLogName, "%s egsCardInfoDelAll success!!\n", __FUNCTION__);
    //     }
    //     else
    //     {
    //         result = IM_TABLE_ERROR;
    //     }
    // }
    else if (0 == strcmp(cmdStr, "modify"))
    {
            uParaAddString(&returnType, "cmd", "modify");		         
            total = cJSON_GetArraySize(dooropenItem);
            for(i=0; i<total; i++)
            {
                memset(&info, 0, sizeof(egsSummaryInfo_t));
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
                    dbRes = egsSummaryInfoGetByRefId(refId, &info, -1);
                }
                else
                {
                    imGetItemValueFromObject("cardNumber", cardId, sizeof(cardId), cardObject);
                    dbRes = egsCardInfoGetByCardId(cardId, &info, -1);
                }

                egsParseCardInfoForJson(&info, cardObject);

                if (dbRes < 0)      /*查询失败重新添加*/
                {
                    ret = egsSummaryInfoAdd(&info);
                }
                else
                { 
                    ret = egsSummaryInfoSetById(&info, info.id);
                }

                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(egsHttpApiLogName, "%s egsCardInfomodify :%s success!!\n", __FUNCTION__, info.cardId);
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
                //  if(conditionStr && 0==strcmp(conditionStr, "index"))
                //  {
                //      indexStr = cJSON_Print(cardObject); 
                //      memset(indexList, 0, sizeof(indexList));
                //      uStrListGet(indexStr, indexList, 2, 8, '-');
                //      if (strchr(indexList[0], '-') != NULL)
                //      {
                //          memset(numsList, 0, sizeof(numsList));
                //          uStrListGet(indexList[0], numsList, 2, 8, '-');                         
                //          searchResult = egsCardInfoSearch(atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                //      }
                //      else if (TRUE == uStrIsDigit(indexList[0]) && atoi(indexList[0]) > 0)
                //      {
                //          searchResult = egsCardInfoSearch(1, atoi(indexList[0])-1);
                //      }

                //      if (NULL==searchResult)
                //      {
                //          uParaAddInt(&responseData, "total", 0);
                //          uParaAddString(&responseData, "code", "200");
                //          strInfo = cJSON_Print(responseData);
                //          cJSON_Delete(responseData);
                //          return strInfo;
                //      }
                //      uParaAddInt(&responseData, "total", searchResult->row);
                //      uParaAddString(&responseData, "code", "200");
                //      for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
                //      {
                //          cardDataItem = cJSON_CreateObject();
                //          cJSONAddItemToObjectForHttpApi(cardDataItem, "name", searchResult->result[i+8]);
                //          cJSONAddItemToObjectForHttpApi(cardDataItem, "cardNumber", searchResult->result[i+7]);
                //          cJSONAddItemToObjectForHttpApi(cardDataItem, "status", searchResult->result[i+2]);  
                //          if (atoi(searchResult->result[i+5]) == RELAY_ALL)
                //          {
                //              memset(relayStr, 0, sizeof(relayStr));
                //              for (offset = 0, j = 0; j < RELAY_ALL; j++)
                //              {
                //                  offset += sprintf(offset+relayStr, "%d", j+1);
                //                  if (j+1 < RELAY_ALL)
                //                  {
                //                      offset += sprintf(offset+relayStr, "&");
                //                  }
                //              }
                //              cJSONAddItemToObjectForHttpApi(cardDataItem, "relay", relayStr);
                //          }
                //          else
                //          {
                //              cJSON_AddNumberToObject(cardDataItem, "relay", atoi(searchResult->result[i+5])+1);
                //          }
                //          cJSONAddItemToObjectForHttpApi(cardDataItem, "period", searchResult->result[i+6]);
                //          cJSONAddItemToObjectForHttpApi(cardDataItem, "times", searchResult->result[i+4]);
                //          cJSON_AddItemToArray(dataItem, cardDataItem);
                //      }
                //      egsSearchResultFree(searchResult);
                //      }                    
                //   else 
                  if (conditionStr && 0==strcmp(conditionStr, "cardNumber"))
                  {
                      imGetItemValueFromObject("cardNumber", cardIdStr, sizeof(cardIdStr), cardObject);
                      memset(&info, 0, sizeof(egsSummaryInfo_t));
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
                         cJSONAddItemToObjectForHttpApi(cardDataItem, "name", info.name);
                         cJSONAddItemToObjectForHttpApi(cardDataItem, "cardNumber", info.cardId);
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
                             cJSONAddItemToObjectForHttpApi(cardDataItem, "relay", relayStr);
                         }
                         else
                         {
                             cJSON_AddNumberToObject(cardDataItem, "relay", info.relay+1);
                         }
                         cJSONAddItemToObjectForHttpApi(cardDataItem, "period", info.profile);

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

STATIC int32_t egsApiPostCardInfoProcess(mtHttpPostParam_t *param)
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
        strInfo = egsPostCardInfoByJson(root); 
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }

    if (NULL == strInfo)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        cJSON_Delete(root);  
        return ERROR;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
    uFree(strInfo);
    cJSON_Delete(root);
    return OK;
}

int32_t egsParsePwdInfoForJson(egsSummaryInfo_t *pwdInfo, cJSON *item)
{
    char type[32] = {'\0'};
    char userName[32] = {'\0'};
    char number[64] = {'\0'};
    char password[128] = {'\0'};
    char location[128] = {'\0'};
    char refId[128] = {'\0'};
    char status[32] = {'\0'};
    char relay[8] = {'\0'};
    char times[16] = {'\0'};
    char secNumber[512] = {'\0'};
    cJSON * periodItem = NULL;
    int periodNum = 0, j = 0;
    int ret = -1;

    if (NULL == pwdInfo || NULL == item)
    {
        return ERROR;
    }
    imGetItemValueFromObject("type", type, sizeof(type), item);
    pwdInfo->pwdType = egsPwdTypeValueGet(&type);
    imGetItemValueFromObject("name", userName, sizeof(userName), item);
    imGetItemValueFromObject("number", number, sizeof(number), item);
    imGetItemValueFromObject("secNumber", secNumber, sizeof(secNumber), item);
    imGetItemValueFromObject("password", password, sizeof(password), item);
	imGetItemValueFromObject("location", location, sizeof(location), item);
    imGetItemValueFromObject("refid", refId, sizeof(refId), item);
    imGetItemValueFromObject("status", status, sizeof(status), item);
    imGetItemValueFromObject("relay", relay, sizeof(relay), item);
    imGetItemValueFromObject("times", times, sizeof(times), item);
    pwdInfo->times = atoi(times);

    memset(pwdInfo->profile, 0, sizeof(pwdInfo->profile));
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
                egsPeriodItemCopy(periodValue->valuestring, pwdInfo->profile, sizeof(pwdInfo->profile));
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
    uStrSafeCopy(pwdInfo->secNumber, sizeof(pwdInfo->secNumber), secNumber);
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

char *egsPostPwdInfoByJson(cJSON *root)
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
    egsSummaryInfo_t info;
    egsSummaryInfo_t getPwdInfo;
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
    memset(&info, 0, sizeof(egsSummaryInfo_t));
    memset(&getPwdInfo, 0, sizeof(egsSummaryInfo_t));
    typeItem = cJSON_GetObjectItem(root, "type");
    dooropenItem = cJSON_GetObjectItem(root, "password");
    if (NULL == typeItem || NULL == dooropenItem)
    {
        return NULL;
    }
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    logDebug(egsHttpApiLogName, "%s cmdStr is:(%s)",__FUNCTION__,cmdStr);
    responseData = cJSON_CreateObject();

    returnType = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
            responseData = NULL;
        }
        if (returnType)
        {
            cJSON_Delete(returnType);
            returnType = NULL;
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
            dataItem = NULL;
        }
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
            memset(&info, 0, sizeof(egsSummaryInfo_t));
            cJSON *pwdObject = NULL;
            pwdObject = cJSON_GetArrayItem(dooropenItem, i);
            if(NULL == pwdObject)
            {
               cJSON_Delete(responseData);
               return NULL;
            }
            egsParsePwdInfoForJson(&info, pwdObject); 
            if(0 != strlen(info.refId))
            {
                dbRes = egsSummaryInfoGetByRefId(info.refId, &getPwdInfo, -1);
 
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
            ret = egsSummaryInfoAdd(&info);
            if (ret >= 0)
            {   
                result = OK;
                logDebug(egsHttpApiLogName, "%s egsPwdInfoAdd :%s success!!\n", __FUNCTION__, info.refId);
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
                dbRes = egsSummaryInfoGetByRefId(refId, &getPwdInfo, -1);
            }
            if(dbRes >= 0)
            {
                ret = egsSummaryInfoDelById(getPwdInfo.id);
                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(egsHttpApiLogName, "%s egsPwdInfoDelById :%s success!!\n", __FUNCTION__, info.refId);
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
    // else if (0 == strcmp(cmdStr, "delAll"))
    // {
    //     uParaAddString(&returnType, "cmd", "delAll");	
    //     dataItem = cJSON_CreateArray();
    //     cJSON_AddItemToObject(responseData, "data", dataItem);
    //     ret = egsPwdInfoDelAll();
    //     if (ret >= 0)
    //     {   
    //         result = OK;
    //         logDebug(egsHttpApiLogName, "%s egsPwdInfoDelAll success!!\n", __FUNCTION__);
    //     }
    //     else
    //     {
    //         result = IM_TABLE_ERROR;
    //     }
    // }
    else if (0 == strcmp(cmdStr, "modify"))
    {
            uParaAddString(&returnType, "cmd", "modify");        
            total = cJSON_GetArraySize(dooropenItem);
            for(i=0; i<total; i++)
            {
                memset(&info, 0, sizeof(egsSummaryInfo_t));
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
                    dbRes = egsSummaryInfoGetByRefId(refId, &info, -1);
                }
                else 
                {
                    ret = IM_TABLE_NO_EXISTING;
                }

                egsParsePwdInfoForJson(&info, pwdObject);

                if (dbRes < 0)      
                {
                    ret = IM_TABLE_ERROR;
                }
                else
                { 
                    ret = egsSummaryInfoSetById(&info, info.id);
                }

                if (ret >= 0)
                {   
                    result = OK;
                    logDebug(egsHttpApiLogName, "%s egsPwdInfomodify :%s success!!\n", __FUNCTION__, info.refId);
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
                //  if(conditionStr && 0==strcmp(conditionStr, "index"))
                //  {
                //      indexStr = cJSON_Print(pwdObject);         
                //      memset(indexList, 0, sizeof(indexList));
                //      uStrListGet(indexStr, indexList, 2, 8, '-');
                //      if (strchr(indexList[0], '-') != NULL)
                //      {
                //          memset(numsList, 0, sizeof(numsList));
                //          uStrListGet(indexList[0], numsList, 2, 8, '-');
                //          searchResult = egsPwdInfoSearch(atoi(numsList[1])-atoi(numsList[0])+1, atoi(numsList[0])-1);
                //      }
                //      else if (TRUE == uStrIsDigit(indexList[0]) && atoi(indexList[0]) > 0)
                //      {
                //          searchResult = egsPwdInfoSearch(1, atoi(indexList[0])-1);
                //      }
                     
                //      if (NULL==searchResult)
                //      {
                //          uParaAddInt(&responseData, "total", 0);
                //          uParaAddString(&responseData, "code", "200");
                //          strInfo = cJSON_Print(responseData);
                //          cJSON_Delete(responseData);
                //          return strInfo;
                //      }
                //      uParaAddInt(&responseData, "total", searchResult->row);
                //      uParaAddString(&responseData, "code", "200");
                //      for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
                //      {                        
                //          pwdDataItem = cJSON_CreateObject();
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "type", searchResult->result[i+1]);
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "name", searchResult->result[i+7]);
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "Number", searchResult->result[i+8]);
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "password", searchResult->result[i+9]);
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "refid", searchResult->result[i+11]);
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "status", searchResult->result[i+2]);
                //          if (atoi(searchResult->result[i+5]) == RELAY_ALL)
                //          {
                //              memset(relayStr, 0, sizeof(relayStr));
                //              for (offset = 0,j = 0; j < RELAY_ALL; j++)
                //              {
                //                  offset += sprintf(offset+relayStr, "%d", j+1);
                //                  if (j+1 < RELAY_ALL)
                //                  {
                //                      offset += sprintf(offset+relayStr, "&");
                //                  }
                //              }
                //              cJSONAddItemToObjectForHttpApi(pwdDataItem, "relay", relayStr);
                //          }
                //          else
                //          {
                //              cJSON_AddNumberToObject(pwdDataItem, "relay", atoi(searchResult->result[i+5])+1);
                //          }                         
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "location", searchResult->result[i+12]);
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "period", searchResult->result[i+6]);
                //          cJSONAddItemToObjectForHttpApi(pwdDataItem, "times", searchResult->result[i+4]);
                //          cJSON_AddItemToArray(dataItem, pwdDataItem);
                //      }
                //      egsSearchResultFree(searchResult);
                //      }                    
                //   else 
                  if (conditionStr && 0==strcmp(conditionStr, "refid"))
                  {
                      imGetItemValueFromObject("refid", pwdIdStr, sizeof(pwdIdStr), pwdObject);
                      ret = egsSummaryInfoGetByRefId(pwdIdStr, &info, -1);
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
                         cJSON_AddNumberToObject(pwdDataItem, "type", info.pwdType);
                         cJSONAddItemToObjectForHttpApi(pwdDataItem, "name", info.name);
                         cJSONAddItemToObjectForHttpApi(pwdDataItem, "Number", info.number);
                         cJSONAddItemToObjectForHttpApi(pwdDataItem, "password", info.pwd);
                         cJSONAddItemToObjectForHttpApi(pwdDataItem, "refid", info.refId);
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
                             cJSONAddItemToObjectForHttpApi(pwdDataItem, "relay", relayStr);
                         }
                         else
                         {
                             cJSON_AddNumberToObject(pwdDataItem, "relay", info.relay+1);
                         }
                         cJSON_AddNumberToObject(pwdDataItem, "status", info.status);
                         cJSONAddItemToObjectForHttpApi(pwdDataItem, "location", info.location);
                         cJSONAddItemToObjectForHttpApi(pwdDataItem, "period", info.profile);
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

STATIC int32_t egsApiPostPwdInfoProcess(mtHttpPostParam_t *param)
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
    logInfo(egsHttpApiLogName, "%s json type get success",__FUNCTION__);
    root = cJSON_Parse(param->data);
    if (root)
    {
        strInfo = egsPostPwdInfoByJson(root); 
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        return ERROR;
    }
    logInfo(egsHttpApiLogName, "%s json to Parse OK",__FUNCTION__);
    if (NULL == strInfo)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        cJSON_Delete(root);
        return ERROR;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));

    logInfo(egsHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
    cJSON_Delete(root);
    uFree(strInfo);
    return OK;
}


STATIC char *egsRelayLogReportMsgCreate(char *mac,egsReportInfo_t* reportInfo,time_t *relayTime)
{
    struct tm *tm = NULL;
    cJSON *root = NULL;
    char timeStr[64] = {0};
    char *msg = NULL;

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, EGS_JSON_KEY_MAC, mac);
    if(RELAY_1 == reportInfo->u.openInfo.relayIndex)
    {
        cJSON_AddStringToObject(root, EGS_JSON_KEY_RELAY, FCMS_RELAY_OPEN_INDEX_1);
    }
    else if(RELAY_2 == reportInfo->u.openInfo.relayIndex)
    {
        cJSON_AddStringToObject(root, EGS_JSON_KEY_RELAY, FCMS_RELAY_OPEN_INDEX_2);
    }
    else if(RELAY_ALL == reportInfo->u.openInfo.relayIndex)
    {
        cJSON_AddStringToObject(root, EGS_JSON_KEY_RELAY, FCMS_RELAY_OPEN_INDEX_ALL);
    }
    else
    {
        cJSON_AddStringToObject(root, EGS_JSON_KEY_RELAY, FCMS_RELAY_OPEN_INDEX_1);
    }

    if(RELAY_OPEN_SUCCESS == reportInfo->u.openInfo.result)
    {
        cJSON_AddNumberToObject(root, EGS_JSON_KEY_RESULT, FCMS_RELAY_OPEN_SUCCESS);
    }
    else
    {
        cJSON_AddNumberToObject(root, EGS_JSON_KEY_RESULT, FCMS_RELAY_OPEN_FAIL);
    }
    cJSON_AddStringToObject(root, EGS_JSON_KEY_NAME, reportInfo->u.openInfo.userName);
    cJSON_AddStringToObject(root, EGS_JSON_KEY_USER_ID, reportInfo->u.openInfo.ownerId);
    cJSON_AddNumberToObject(root, EGS_JSON_KEY_TYPE, reportInfo->u.openInfo.type);
    cJSON_AddStringToObject(root, EGS_JSON_KEY_EXTRA, reportInfo->u.openInfo.extra);
    cJSON_AddNumberToObject(root, EGS_JSON_KEY_REASON, reportInfo->u.openInfo.reason);
    tm = localtime(relayTime);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", tm);
    cJSON_AddStringToObject(root, EGS_JSON_KEY_TIME, timeStr);

    msg = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);

    return msg;
}

STATIC status_t cameraCaptureLogReportServer(egsReportInfo_t* reportInfo)
{
    struct tm *tm = NULL;
    time_t relayTime = {0};
    curlClientMime_t *mime = NULL;
    ulist_t *mimeList = NULL;
    curlClientParam_t param = {0};
    status_t ret = ERROR;
    int32_t curlProgress = 0;
    int32_t len = 0;
    int32_t fd = -1;
    bool_t isExtraSnapshotPicture = FALSE;
    char mac[MAC_LEN_MAX] = {0};
    unsigned char buf[512] = {0};
    char fileName[64] = {0};
    char timeStr[64] = {0};
    char *dataJson = NULL;
    char *serverUrl = NULL;
    char *picPathToUse = NULL;
    serverUrl = securityConfigRelayLogSeverAddrGet();

    if (NULL == reportInfo)
    {
        logError(egsHttpApiLogName, "[%s][%d]reportInfo is NULL.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    if (NULL == serverUrl || strlen(serverUrl) == 0)
    {
        if (0 != strlen(reportInfo->u.openInfo.extraSnapshotPicture))
        {
            remove(reportInfo->u.openInfo.extraSnapshotPicture);
        }
        logError(egsHttpApiLogName, "[%s][%d]serverUrl error.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    relayTime = time(NULL);
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    dataJson = egsRelayLogReportMsgCreate(mac,reportInfo,&relayTime);
    if(NULL == dataJson)
    {
        logError(egsHttpApiLogName, "[%s][%d]json data get error.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    mimeList = uListInit(FALSE);
    if(NULL == mimeList)
    {
        free(dataJson);
        dataJson = NULL;
        logError(egsHttpApiLogName, "[%s][%d]list init error.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    memset(&fileName, 0, sizeof(fileName));
    memset(&timeStr, 0, sizeof(timeStr));

    tm = localtime(&relayTime);
    strftime(timeStr, sizeof(timeStr), "%Y%m%d%H%M%S", tm);
    snprintf(fileName, sizeof(fileName), "%s_%s.jpeg", EGS_LOG_NAME_PREFIX,timeStr);

    param.url = (char *)serverUrl;
    param.connectTimeout = 10;
    param.lifeTime = 20;
    param.method = CURL_METHOD_POST;
    param.mutipartPost = TRUE;
    param.postName = "file";
    param.postFileName = fileName;
    param.postDataLen = -1;
    param.progress = &curlProgress;
    param.operation = CURL_DATA_OPERATION_BY_FD;
    param.mimeList = mimeList;
    param.contentType = "image/jpeg";

    mime = (curlClientMime_t *)uMalloc(sizeof(curlClientMime_t));
    if (NULL != mime)
    {
        mime->name = "mac";
        mime->data = mac;
        uListAppend(mimeList, (addr_t)mime);
    }   

    mime = (curlClientMime_t *)uMalloc(sizeof(curlClientMime_t));
    if (NULL != mime)
    {
        mime->name = "eventType";
        mime->data = "2";
        uListAppend(mimeList, (addr_t)mime);
    }

    mime = (curlClientMime_t *)uMalloc(sizeof(curlClientMime_t));
    if (NULL != mime)
    {
        mime->name = "data";
        mime->data = dataJson;
        uListAppend(mimeList, (addr_t)mime);
    }

    ret = curlClientProcess(&param);
    if(OK != ret)
    {
        logError(egsHttpApiLogName, "[%s][%d]curlClientProcess error[%d].", __FUNCTION__,__LINE__,ret);
    }

    if(TRUE == securityConfigIncludeSnapshotEnableGet())
    {
        //优先使用extraSnapshotPicture，如果没有则使用recordPic

        if (0 != strlen(reportInfo->u.openInfo.extraSnapshotPicture) && 
            0 == access(reportInfo->u.openInfo.extraSnapshotPicture, F_OK))
        {
            picPathToUse = reportInfo->u.openInfo.extraSnapshotPicture;
            isExtraSnapshotPicture = TRUE;
        }
        else if (0 != strlen(reportInfo->u.openInfo.recordPic) && 
                 0 == access(reportInfo->u.openInfo.recordPic, F_OK))
        {
            picPathToUse = reportInfo->u.openInfo.recordPic;
        }
        else
        {
            //do nothing
        }
        
        if (picPathToUse != NULL)
        {
            //传输图片
            fd = open(picPathToUse, O_RDONLY);
            if (fd != -1)
            {
                while(1)
                {
                    len = read(fd, buf, sizeof(buf));
                    if (len > 0)
                    {
                        uSocketSafeWriteData(param.u.socketFd, buf, len);
                        memset(buf,0,sizeof(buf));
                    }
                    else
                    {
                        break;
                    }
                }
                close(fd);
            }
            else
            {
                logError(egsHttpApiLogName, "[%s][%d]open error!", __FUNCTION__,__LINE__);
            }

            if (isExtraSnapshotPicture) // 使用额外抓图的图片，使用后需要删除
            {
                if(remove(picPathToUse) != 0)
                {
                    logError(egsHttpApiLogName, "%s: Failed to remove picture at %s\n", __FUNCTION__, picPathToUse);
                }
            }
            else
            {
                //do nothing
            }
        }
        else
        {
            logError(egsHttpApiLogName, "[%s][%d] no valid picture.", __FUNCTION__,__LINE__);
        }
    }
    else
    {
        //do nothing
    }

    close(param.u.socketFd);

    free(dataJson);
    dataJson = NULL;

    param.mimeList = NULL;

    uListSpecialClear(mimeList, NULL);
    uListUninit(mimeList);
    mimeList = NULL;

    return ret;
}

status_t egsRelayOpenReportProcess(egsReportInfo_t *reportInfo)
{
    int32_t fd = -1;
    int32_t platformEnable = platformAccessEnableGet();
    int32_t platformType = platformAccessTypeGet();
    int32_t relayLogSeverType = securityConfigRelayLogSeverTypeGet();
    int32_t relayLogSeverPort = securityConfigRelayLogSeverPortGet();
    int32_t relayLogExportEnable = securityConfigRelayLogExportEnableGet();
    int32_t includeFaceRecognition = FALSE;
    char * strInfo = NULL;
    char *relayLogSeverAddr = securityConfigRelayLogSeverAddrGet();
    char deviceLogUrl[128] = {0};

    if (NULL == reportInfo)
    {
        return ERROR;
    }

    logDebug(egsHttpApiLogName, "%s platformEnable = %d platformType = %d\n", __FUNCTION__,platformEnable,platformType);
    if(PLATFORM_ACCESS_CONFIG_ENABLE == platformEnable && PLATFORM_UCLOUD == platformType)
    {
        logDebug(egsHttpApiLogName, "%s xl_mqtt start OK!\n", __FUNCTION__);
        strInfo = egsDeviceLogCreatByJson(reportInfo);
        if (NULL != strInfo)
        {
            fd = curlClientPostOpen(EGS_HTTP_API_POST_DEVICE_LOG_URL, 10, NULL, NULL, NULL, NULL, NULL, strInfo);
            if (fd >= 0)
            {
                close(fd);
            }
            uFree(strInfo);
            strInfo = NULL;
        }
        else
        {
            if (0 != strlen(reportInfo->u.openInfo.extraSnapshotPicture) && 0 == access(reportInfo->u.openInfo.extraSnapshotPicture, F_OK))
            {
                remove(reportInfo->u.openInfo.extraSnapshotPicture);
            }
        }
    }
    else if(EGS_LOG_SERVER_TYPE_HTTP_API == relayLogSeverType && relayLogExportEnable)
    {
        logDebug(egsHttpApiLogName, "%s relayLogSeverAddr = %s relayLogSeverPort = %d\n", __FUNCTION__,relayLogSeverAddr,relayLogSeverPort);
        includeFaceRecognition = (reportInfo->u.openInfo.type == RELAY_OPEN_TYPE_FACE || \
                                  reportInfo->u.openInfo.type == RELAY_OPEN_TYPE_FACE_AND_CARD || \
                                  reportInfo->u.openInfo.type == RELAY_OPEN_TYPE_FACE_AND_PWD);
        if (includeFaceRecognition)
        {
            strInfo = egsDeviceLogCreatByJson(reportInfo);
        }
        else
        {
            strInfo = egsDeviceLogNoFaceInfoCreatByJson(reportInfo);
        }

        if (NULL != strInfo)
        {
            snprintf(deviceLogUrl, sizeof(deviceLogUrl), "http://%s:%d/v1/api/device_log", relayLogSeverAddr, relayLogSeverPort);
            fd = curlClientPostOpen(deviceLogUrl, 10, NULL, NULL, NULL, NULL, NULL, strInfo);
            if (fd >= 0)
            {
                close(fd);
            }
            uFree(strInfo);
            strInfo = NULL;
        }
        else
        {
            if (0 != strlen(reportInfo->u.openInfo.extraSnapshotPicture) && 0 == access(reportInfo->u.openInfo.extraSnapshotPicture, F_OK))
            {
                remove(reportInfo->u.openInfo.extraSnapshotPicture);
            }
        }
    }
    else if(EGS_LOG_SERVER_TYPE_FCMS == relayLogSeverType && relayLogExportEnable)
    {
        logDebug(egsHttpApiLogName, "%s relayLogSeverAddr = %s\n", __FUNCTION__,relayLogSeverAddr);
        if (ERROR == cameraCaptureLogReportServer(reportInfo))
        {
            if (0 != strlen(reportInfo->u.openInfo.extraSnapshotPicture) && 0 == access(reportInfo->u.openInfo.extraSnapshotPicture, F_OK))
            {
                remove(reportInfo->u.openInfo.extraSnapshotPicture);
            }
        }
    }
    else
    {
        logDebug(egsHttpApiLogName, "%s xl_mqtt start error or relayLogSeverType is not HttpApi!\n", __FUNCTION__);
    }
    return OK;
}

status_t egsMqttAgentHttpApiEgsEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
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
    logDebug(egsHttpApiLogName, "%s platformEnable = %d platformType = %d\n", __FUNCTION__,platformEnable,platformType);
    if(PLATFORM_ACCESS_CONFIG_ENABLE == platformEnable && PLATFORM_XH == platformType)
    {
        logDebug(egsHttpApiLogName, "%s mqttAgent start OK!\n", __FUNCTION__);
        reportInfo = (egsReportInfo_t*) eventParam;
        strInfo = egsDeviceLogCreatByJson(reportInfo);
        if (NULL != strInfo)
        {
            fd = curlClientPostOpen(EGS_MQTT_AGENT_HTTP_API_POST_DEVICE_LOG_URL, 10, NULL, NULL, NULL, NULL, NULL, strInfo);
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
        logDebug(egsHttpApiLogName, "%s mqttAgent start error!\n", __FUNCTION__);
    }

    return OK;
}

status_t egsReportEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    egsReportInfo_t* reportInfo = NULL;
    egsReportInfo_t info = {0};
    status_t ret = ERROR;

    if(NULL == eventParam)
    {
        logError(egsHttpApiLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    reportInfo = (egsReportInfo_t*) eventParam;

    memcpy(&info,reportInfo,sizeof(egsReportInfo_t));
    ret = egsReportMsgSend(&info);
    if (ret != OK)
    {
        if (0 != strlen(reportInfo->u.openInfo.extraSnapshotPicture) && 0 == access(reportInfo->u.openInfo.extraSnapshotPicture, F_OK))
        {
            if(remove(reportInfo->u.openInfo.extraSnapshotPicture) != 0)
            {
                logError(egsHttpApiLogName, "%s: Failed to remove picture at %s\n", __FUNCTION__, reportInfo->u.openInfo.extraSnapshotPicture);
            }
        }
        logError(egsHttpApiLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

/**
 * @brief msg发送接口
 */
STATIC status_t egsReportMsgSend(egsReportInfo_t *msg)
{
    int32_t ret = ERROR;
    
    if (gEgsReportMsgQ)
    {
        ret = msgQSend(gEgsReportMsgQ, (char *)msg, sizeof(egsReportInfo_t), NO_WAIT, MSG_PRI_NORMAL);
        if (ret != OK)
        {
            logError(egsHttpApiLogName, "[%s]fvRinoLink msg send error \n",__FUNCTION__);
        }
    }
    return ret;
}

/**
 * @brief 主任务事件处理
 */
STATIC status_t egsReportTaskCenter()
{
    egsReportInfo_t msg;

    gEgsReportTaskRunning = TRUE;
    uEventClear(CONFIG_EVENT_NAME, (EVENTPROCESS)egsReportConfigChangeCb, NULL);
    while (TRUE)
    {
        memset(&msg, 0, sizeof(egsReportInfo_t));
        msgQReceive(gEgsReportMsgQ, (char *)&msg, sizeof(egsReportInfo_t), WAIT_FOREVER);
        logDebug(egsHttpApiLogName, "[%s][%d] receive msg type=[%s]\n",__FUNCTION__,__LINE__,egsReportTypeToString(msg.type));
        if(EGS_REPORT_RELAY_OPEN == msg.type)
        {
            egsRelayOpenReportProcess(&msg);
        }
        else
        {
            logWarn(egsHttpApiLogName, "[%s][%d]not handle type=[%d]\n",__FUNCTION__,__LINE__,msg.type);
        }
    }

	return OK;
}

STATIC status_t egsReportTaskCenterStart()
{
    if(TRUE == gEgsReportTaskRunning)
    {
        logDebug(egsHttpApiLogName, "%s egs report task running !\n", __FUNCTION__);
        return OK;
    }

    if(NULL == gEgsReportMsgQ)
    {
        gEgsReportMsgQ = msgQCreate(EGS_REPORT_MSG_NUM_MAX, sizeof(egsReportInfo_t), MSG_Q_FIFO);
        if(NULL != gEgsReportMsgQ)
        {
            taskSpawn(EGS_REPORT_TASK_NAME, EGS_REPORT_TASK_PRIORITY, 0, EGS_REPORT_TASK_STACK_SIZE, (FUNCPTR)egsReportTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        }
        else
        {
            logError(egsHttpApiLogName, "[%s] msg create error !\n", __FUNCTION__);
            return ERROR;
        } 
    }
    else
    {
        taskSpawn(EGS_REPORT_TASK_NAME, EGS_REPORT_TASK_PRIORITY, 0, EGS_REPORT_TASK_STACK_SIZE, (FUNCPTR)egsReportTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        logWarn(egsHttpApiLogName, "[%s] maybe task start error !\n", __FUNCTION__);
    }

    return OK;
}

/**
 * @brief relay log上报配置改变处理函数
 */
STATIC status_t egsReportConfigChangeCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    egsLogExport_e enableFlag = EGS_RELAY_LOG_EXPORT_DISABLE;
    char serverUrl[URL_LEN_MAX] = {0};

    configChangeEvent_t *newEventParam = (configChangeEvent_t*)eventParam;

    if(NULL != newEventParam && 
        0 == strcmp(newEventParam->moduleName, CONFIG_VSOT_SECURITY_MODULE) && 
        0 == strcmp(newEventParam->subModuleName, ""))
    {
        configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE,"",CONFIG_VSOT_RELAY_SERVER_ADDR,serverUrl,sizeof(serverUrl));
        enableFlag = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE,"",CONFIG_VSOT_RELAY_LOG_EXPORT_ENABLE);
        if(0 != strlen(serverUrl) && EGS_RELAY_LOG_EXPORT_ENABLE == enableFlag)
        {
            egsReportTaskCenterStart();
            logInfo(egsHttpApiLogName, "[%s][%d] egs report task start", __FUNCTION__,__LINE__);
        }
    }
    return OK;
}

STATIC int32_t egsApiProductGetUserlistsProcess(int32_t socket, const char *clientIp, char *query)
{
    logInfo(egsHttpApiLogName, "[%s] starting to export userlist\n", __FUNCTION__);
    if (0 == egsSummaryHttpExport(socket, clientIp, "person"))
    {
        return OK;
    }
    else
    {
        return ERROR;
    }
}

STATIC status_t egsApiPeriodSendJsonBody(int32_t sock, cJSON *responseData)
{
    char *strData = NULL;
    char msgLenStr[8] = {0};

    if (NULL == responseData)
    {
        return ERROR;
    }

    strData = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    if (NULL == strData)
    {
        imApiSendResult(sock, IM_ERRORCODE_500, "query profile failed");
        return ERROR;
    }

    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
    HTTP11_RESP_SendMsgHdr(sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(sock, strData, strlen(strData));
    uFree(strData);
    return OK;
}

STATIC status_t egsApiPeriodSendCmdResult(int32_t sock, const char *cmd, const char *dataMsg, int32_t code)
{
    cJSON *responseData = NULL;
    cJSON *typeItem = NULL;
    char codeStr[8] = {0};

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    if (NULL == responseData || NULL == typeItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
        }
        if (typeItem)
        {
            cJSON_Delete(typeItem);
        }
        imApiSendResult(sock, IM_ERRORCODE_500, "query profile failed");
        return ERROR;
    }

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "period");
    uParaAddString(&typeItem, "cmd", cmd);
    uParaAddString(&responseData, "data", dataMsg);
    snprintf(codeStr, sizeof(codeStr), "%d", code);
    uParaAddString(&responseData, "code", codeStr);
    return egsApiPeriodSendJsonBody(sock, responseData);
}

STATIC status_t egsApiPeriodInfoAppendToArray(cJSON *dataItem, egsProfileInfo_t *info)
{
    cJSON *item = NULL;
    char typeStr[8] = {0};

    if (NULL == dataItem || NULL == info)
    {
        return ERROR;
    }

    item = cJSON_CreateObject();
    if (NULL == item)
    {
        return ERROR;
    }

    uParaAddString(&item, "name", info->name);
    snprintf(typeStr, sizeof(typeStr), "%d", info->type);
    uParaAddString(&item, "type", typeStr);
    uParaAddString(&item, "date", info->date);
    uParaAddString(&item, "sTime", info->sTime);
    uParaAddString(&item, "eTime", info->eTime);
    cJSON_AddItemToArray(dataItem, item);
    return OK;
}

STATIC status_t egsApiPostPeriodParseAndValidate(mtHttpPostParam_t *param, cJSON *periodItem, egsProfileInfo_t *info)
{
    char tmpTypeStr[8] = {0};

    if (NULL == param || NULL == periodItem || NULL == info)
    {
        return ERROR;
    }

    memset(info, 0, sizeof(egsProfileInfo_t));

    imGetItemValueFromObject("name", info->name, sizeof(info->name), periodItem);
    if(0 == strlen(info->name))
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "name is NULL");
        return ERROR;
    }

    imGetItemValueFromObject("type", tmpTypeStr, sizeof(tmpTypeStr), periodItem);
    info->type = (egsProfileRepeatType_e)atoi(tmpTypeStr);
    if (info->type < EGS_PROFILE_REPAT_NONE || info->type >= EGS_PROFILE_REPAT_TYPE_MAX)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "type is invalid");
        return ERROR;
    }

    imGetItemValueFromObject("sTime", info->sTime, sizeof(info->sTime), periodItem);
    imGetItemValueFromObject("eTime", info->eTime, sizeof(info->eTime), periodItem);

    if(0 == strlen(info->sTime) || 0 == strlen(info->eTime))
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "sTime or eTime is NULL");
        return ERROR;
    }

    // 每周/每月时需要date；不重复时没有年份时需要date；有年份时候不检查date，年份用是否包含空格判断
    if(info->type == EGS_PROFILE_REPAT_WEEKLY || info->type == EGS_PROFILE_REPAT_MONTHLY ||
        (info->type == EGS_PROFILE_REPAT_NONE && NULL == strstr(info->sTime, " ") && NULL == strstr(info->eTime, " ")))
    {
        imGetItemValueFromObject("date", info->date, sizeof(info->date), periodItem);
        if(0 == strlen(info->date))
        {
            imApiSendResult(param->sock, IM_ERRORCODE_301, "date is NULL");
            return ERROR;
        }
    }

    info->issuingTime = time(NULL);
    info->source = EGS_SOURCE_MANUAL_HTTPAPI;

    if(OK != egsProfilePeriodCheck(info))
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "period check failed");
        return ERROR;
    }

    return OK;
}

STATIC status_t egsApiPostPeriodSetProcess(mtHttpPostParam_t *param, cJSON *root, const char *successMsg)
{
    cJSON *periodItem = NULL;
    egsProfileInfo_t info = {0};
    imTableExecResult_e dbRet = IM_TABLE_ERROR;

    if (NULL == param || NULL == root)
    {
        return ERROR;
    }

    periodItem = cJSON_GetObjectItem(root, "period");
    if (NULL == periodItem)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "period is NULL");
        return ERROR;
    }

    if (OK != egsApiPostPeriodParseAndValidate(param, periodItem, &info))
    {
        return ERROR;
    }

    dbRet = egsProfileInfoAdd(&info);
    if (IM_TABLE_SUCCESS > dbRet)
    {
        return egsApiPeriodSendCmdResult(param->sock, "set", "add profile failed", IM_ERRORCODE_500);
    }

    return egsApiPeriodSendCmdResult(param->sock, "set", "add profile success", IM_SUCCESSCODE_200);
}

STATIC status_t egsApiPostPeriodModifyProcess(mtHttpPostParam_t *param, cJSON *root)
{
    cJSON *periodItem = NULL;
    egsProfileInfo_t info = {0};
    egsProfileInfo_t existInfo = {0};
    char name[NAME_LEN_MAX] = {0};
    imTableExecResult_e dbRet = IM_TABLE_ERROR;

    if (NULL == param || NULL == root)
    {
        return ERROR;
    }

    periodItem = cJSON_GetObjectItem(root, "period");
    if (NULL == periodItem)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "period is NULL");
        return ERROR;
    }

    imGetItemValueFromObject("name", name, sizeof(name), periodItem);
    if(0 == strlen(name))
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "name is NULL");
        return ERROR;
    }

    if (IM_TABLE_SUCCESS != egsProfileInfoGetByName(name, &existInfo, -1))
    {
        return egsApiPeriodSendCmdResult(param->sock, "modify", "period not found", IM_ERRORCODE_404);
    }

    if (OK != egsApiPostPeriodParseAndValidate(param, periodItem, &info))
    {
        return ERROR;
    }

    uStrSafeCopy(info.refId, sizeof(info.refId), existInfo.refId);
    info.source = existInfo.source;
    info.issuingTime = existInfo.issuingTime;

    dbRet = egsProfileInfoSetById(&info, existInfo.id);
    if (IM_TABLE_SUCCESS > dbRet)
    {
        return egsApiPeriodSendCmdResult(param->sock, "modify", "modify profile failed", IM_ERRORCODE_500);
    }

    return egsApiPeriodSendCmdResult(param->sock, "modify", "modify profile success", IM_SUCCESSCODE_200);
}

STATIC int32_t egsApiProductGetPeriodAllProcess(int32_t socket, const char *clientIp, char *query)
{
    cJSON *responseData = NULL;
    cJSON *typeItem = NULL;
    cJSON *dataItem = NULL;
    int32_t dbTotal = 0;
    int32_t dataCount = 0;
    int32_t i = 0;
    egsProfileInfo_t info = {0};

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == typeItem || NULL == dataItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
        }
        if (typeItem)
        {
            cJSON_Delete(typeItem);
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
        }
        imApiSendResult(socket, IM_ERRORCODE_500, "query profile failed");
        return OK;
    }

    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "period_all");
    uParaAddString(&typeItem, "cmd", "get");
    cJSON_AddItemToObject(responseData, "data", dataItem);

    dbTotal = egsProfileListTotalGet();
    for (i = 0; i < dbTotal; i++)
    {
        memset(&info, 0, sizeof(info));
        if (IM_TABLE_SUCCESS == egsProfileInfoGetByIndex(i, &info))
        {
            if (OK != egsApiPeriodInfoAppendToArray(dataItem, &info))
            {
                cJSON_Delete(responseData);
                imApiSendResult(socket, IM_ERRORCODE_500, "query profile failed");
                return OK;
            }
            dataCount++;
        }
    }

    uParaAddInt(&responseData, "total", dataCount);
    uParaAddString(&responseData, "code", "200");
    egsApiPeriodSendJsonBody(socket, responseData);
    return OK;
}

STATIC status_t egsApiPostPeriodGetInfoProcess(mtHttpPostParam_t *param, cJSON *root)
{
    cJSON *responseData = NULL;
    cJSON *responseTypeItem = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *periodArray = NULL;
    char conditionStr[64] = {0};
    char name[NAME_LEN_MAX] = {0};
    int32_t total = 0;
    int32_t i = 0;
    egsProfileInfo_t info = {0};

    if (NULL == param || NULL == root)
    {
        return ERROR;
    }

    typeItem = cJSON_GetObjectItem(root, "type");
    if (NULL == typeItem)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "type is NULL");
        return ERROR;
    }

    imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
    if (0 != strcmp(conditionStr, "name"))
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "condition error");
        return ERROR;
    }

    periodArray = cJSON_GetObjectItem(root, "period");
    if (NULL == periodArray || cJSON_Array != periodArray->type)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
        return ERROR;
    }

    total = cJSON_GetArraySize(periodArray);
    if (0 == total)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
        return ERROR;
    }

    responseData = cJSON_CreateObject();
    responseTypeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == responseTypeItem || NULL == dataItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
        }
        if (responseTypeItem)
        {
            cJSON_Delete(responseTypeItem);
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
        }
        imApiSendResult(param->sock, IM_ERRORCODE_500, "query profile failed");
        return ERROR;
    }

    uParaAddObject(&responseData, "type", &responseTypeItem);
    uParaAddString(&responseTypeItem, "item", "period");
    uParaAddString(&responseTypeItem, "cmd", "get");
    uParaAddString(&responseTypeItem, "condition", "name");
    cJSON_AddItemToObject(responseData, "data", dataItem);

    for (i = 0; i < total; i++)
    {
        cJSON *periodItem = cJSON_GetArrayItem(periodArray, i);

        if (NULL == periodItem)
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
            return ERROR;
        }

        memset(name, 0, sizeof(name));
        imGetItemValueFromObject("name", name, sizeof(name), periodItem);
        if (0 == strlen(name))
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
            return ERROR;
        }

        memset(&info, 0, sizeof(info));
        if (IM_TABLE_SUCCESS != egsProfileInfoGetByName(name, &info, -1))
        {
            continue;
        }

        if (OK != egsApiPeriodInfoAppendToArray(dataItem, &info))
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_500, "query profile failed");
            return ERROR;
        }
    }

    uParaAddString(&responseData, "code", "200");
    return egsApiPeriodSendJsonBody(param->sock, responseData);
}

STATIC status_t egsApiPostPeriodDeleteProcess(mtHttpPostParam_t *param, cJSON *root)
{
    cJSON *responseData = NULL;
    cJSON *responseTypeItem = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    cJSON *periodArray = NULL;
    char conditionStr[64] = {0};
    char name[NAME_LEN_MAX] = {0};
    int32_t total = 0;
    int32_t i = 0;

    if (NULL == param || NULL == root)
    {
        return ERROR;
    }

    typeItem = cJSON_GetObjectItem(root, "type");
    if (NULL == typeItem)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "type is NULL");
        return ERROR;
    }

    imGetItemValueFromObject("condition", conditionStr, sizeof(conditionStr), typeItem);
    if (0 != strcmp(conditionStr, "name"))
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "condition error");
        return ERROR;
    }

    periodArray = cJSON_GetObjectItem(root, "period");
    if (NULL == periodArray || cJSON_Array != periodArray->type)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
        return ERROR;
    }

    total = cJSON_GetArraySize(periodArray);
    if (0 == total)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
        return ERROR;
    }

    responseData = cJSON_CreateObject();
    responseTypeItem = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == responseTypeItem || NULL == dataItem)
    {
        if (responseData)
        {
            cJSON_Delete(responseData);
        }
        if (responseTypeItem)
        {
            cJSON_Delete(responseTypeItem);
        }
        if (dataItem)
        {
            cJSON_Delete(dataItem);
        }
        imApiSendResult(param->sock, IM_ERRORCODE_500, "query profile failed");
        return ERROR;
    }

    uParaAddObject(&responseData, "type", &responseTypeItem);
    uParaAddString(&responseTypeItem, "item", "period");
    uParaAddString(&responseTypeItem, "cmd", "del");
    uParaAddString(&responseTypeItem, "condition", "name");
    cJSON_AddItemToObject(responseData, "data", dataItem);

    for (i = 0; i < total; i++)
    {
        cJSON *periodItem = cJSON_GetArrayItem(periodArray, i);
        cJSON *resultItem = NULL;
        egsProfileInfo_t info = {0};
        char reason[16] = {0};
        imTableExecResult_e result = IM_TABLE_NO_EXISTING;

        if (NULL == periodItem)
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
            return ERROR;
        }

        memset(name, 0, sizeof(name));
        imGetItemValueFromObject("name", name, sizeof(name), periodItem);
        if (0 == strlen(name))
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_301, "period is invalid");
            return ERROR;
        }

        resultItem = cJSON_CreateObject();
        if (NULL == resultItem)
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_500, "query profile failed");
            return ERROR;
        }

        uParaAddString(&resultItem, "name", name);
        result = egsProfileInfoGetByName(name, &info, -1);
        if (IM_TABLE_SUCCESS == result)
        {
            result = egsProfileInfoDelById(info.id);
        }

        if (result < 0)
        {
            result -= 80000;
        }
        snprintf(reason, sizeof(reason), "%d", result);
        uParaAddString(&resultItem, "reason", reason);
        cJSON_AddItemToArray(dataItem, resultItem);
    }

    uParaAddString(&responseData, "code", "200");
    return egsApiPeriodSendJsonBody(param->sock, responseData);
}

STATIC status_t egsApiPostPeriodProcess(mtHttpPostParam_t *param)
{
    cJSON *root = NULL;
    cJSON *typeItem = NULL;
    char cmdStr[64] = {0};
    status_t ret = ERROR;

    if (NULL == param || NULL == param->data)
    {
        return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (NULL == root)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "data is NULL");
        return ERROR;
    }

    typeItem = cJSON_GetObjectItem(root, "type");
    if (NULL == typeItem)
    {
        cJSON_Delete(root);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "type is NULL");
        return ERROR;
    }

    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    if (0 == strcmp(cmdStr, "get"))
    {
        ret = egsApiPostPeriodGetInfoProcess(param, root);
    }
    else if (0 == strcmp(cmdStr, "set"))
    {
        ret = egsApiPostPeriodSetProcess(param, root, "add profile success");
    }
    else if (0 == strcmp(cmdStr, "modify"))
    {
        ret = egsApiPostPeriodModifyProcess(param, root);
    }
    else if (0 == strcmp(cmdStr, "del"))
    {
        ret = egsApiPostPeriodDeleteProcess(param, root);
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "cmd error");
        ret = ERROR;
    }

    cJSON_Delete(root);
    return ret;
}

status_t egsApiProductHttpInit()
{
    bool_t customAuth = TRUE;
    egsLogExport_e enableFlag = EGS_RELAY_LOG_EXPORT_DISABLE;
    char serverUrl[URL_LEN_MAX] = {0};

    imHttpApiConfigModuleInit();
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)egsApiPostPersonsProcess, IM_HTTP_API_PERSONS_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)egsApiPostPeopleProcess, IM_HTTP_API_PEOPLE_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)egsApiPostAccessLogProcess, IM_HTTP_API_ACCESSLOG_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)egsApiPostDeviceLogProcess, IM_HTTP_API_RELAYLOGS_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)egsApiPostCardInfoProcess, IM_HTTP_API_CARDINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)egsApiPostPwdInfoProcess, IM_HTTP_API_PWDINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)egsApiPostPeriodProcess, IM_HTTP_API_PERIOD_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_PERIOD_SOURCE_NAME, (FUNCPTR)egsApiProductGetPeriodAllProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_PERSONS_SOURCE_NAME, (FUNCPTR)egsApiProductGetPersionsInfoProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_USERLIST_SOURCE_NAME, (FUNCPTR)egsApiProductGetUserlistsProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);

    /*主动上传过人记录*/
    uEventCare("EGS_EVENT_REPORT", (EVENTPROCESS)egsReportEventHandleProcess, NULL);
    // uEventCare("EGS_MQTT_AGENT_EVENT_REPORT", (EVENTPROCESS)egsMqttAgentHttpApiEgsEventHandleProcess, NULL);

    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE,"",CONFIG_VSOT_RELAY_SERVER_ADDR,serverUrl,sizeof(serverUrl));
    enableFlag = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE,"",CONFIG_VSOT_RELAY_LOG_EXPORT_ENABLE);
    if(0 != strlen(serverUrl) && EGS_RELAY_LOG_EXPORT_ENABLE == enableFlag)
    {
        egsReportTaskCenterStart();
    }
    else
    {
        uEventCare(CONFIG_EVENT_NAME, (EVENTPROCESS)egsReportConfigChangeCb, NULL);
    }
    
    return OK;
}

