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
#include <sys/statvfs.h>
#include <dirent.h>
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
#include "imPushXmlApi.h"
#include "egsApi.h"
#include "nmApi.h"
#include "curl_client.h"
#include "uEvent.h"
#include "egsMain.h"
#include "imCallApi.h"
#include "imApi.h"
#include "vSotBaseDefs.h"

#define IM_WEB_EGS_FACE_PICTURE_LENGTH_MAX   (1024*256)
#define BYTE0(xxx) ((int)((xxx)&0x0ff))

#define MAX_FILE_NAMES  8  // 最大支持的文件数量
#define MAX_NAME_LEN    128  // 单个文件名最大长度
#define MAX_PATH_ARGS_NUMS 4
#define MAX_PATH_ARGS_LEN    32  
#define AUDIO_FILE_USED_SIZE_RATIO  0.8
static char gHttpServerUrl[128] = {'\0'};

STATIC int32_t gSignId = -1;

STATIC char *imHttpApiLogName = "i10v.httpapi";

static apiTakePhotoFunc_t g_api_take_photo_cb;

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

STATIC status_t imNcGetLeafNode(ncElement_t *ncElement, cJSON *dataItem)
{    
    ncElement_t *childElement = NULL;
    char *itemValue = NULL;
    char *prefix = "cfg.";
    char buf[NC_VALUE_LEN_MAX];
    int32_t pos = 0;

    if(NULL == ncElement || NULL == dataItem)
    {
        logInfo(imHttpApiLogName, "%s: ncElement is NULL", __FUNCTION__);
        return ERROR;
    }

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
                    if (path)
                    {
                        ncGetElementAncestorPath(childElement, path, NC_DOT_NAME_LEN_MAX);
                        path[strlen(path)-1] = '\0';    
                        childElement->getFunc(path, numBuf, sizeof(numBuf));
                        totalInstanceNum = atoi(numBuf);
                        uFree(path);
                        path = NULL;
                    }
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

    response = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    uParaAddObject(&response, "type", &typeItem);
    uParaAddString(&typeItem, "item", "config");
    uParaAddString(&typeItem, "cmd", cmdStr);

    if (cmdStr == NULL || strlen(cmdStr) == 0 || array == NULL || cJSON_GetArraySize(array) == 0)
    {
        uParaAddString(&response, "code", "406");
        strInfo = cJSON_Print(response);
        cJSON_Delete(response);
        return strInfo;
    }

    if (cJSON_Array == array->type)
    {
        array = cJSON_GetArrayItem(array, 0);
    }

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

    if (0 == strcmp(cmdStr, "set"))
    {
        if (OK==configApplySave())
        {
            uParaAddString(&response, "code", "200");
        }
        else
        {
            uParaAddString(&response, "code", "406");
        }
    }

    strInfo = cJSON_Print(response);
    cJSON_Delete(response);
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
    char dateList[4][16];
    char setDateList[3][16];
    char setTimeList[3][16];
    time_t timeStamp = 0;
    struct tm* timeInfo;
    status_t result = OK;
    char buffer[128] = {0};
    int32_t i = 0, bufferNums, dataNums, timeNums;
    char key[4] = {'.', '-', '/', ' '};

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
        if (TRUE == uStrIsDigit(timeStr))
        {
            timeStamp = strtol(timeStr, NULL, 0);

            timeInfo = localtime(&timeStamp);
            strftime(buffer,sizeof(buffer),"%Y/%m/%d %H:%M:%S",timeInfo);

            memset(dateList, 0, sizeof(dateList));
            memset(setDateList, 0, sizeof(setDateList));
            memset(setTimeList, 0, sizeof(setTimeList));
            bufferNums = uStrListGet(buffer, dateList, 2, 16, ' ');
            dataNums = uStrListGet(dateList[0], setDateList, 3, 16, '/');
            timeNums = uStrListGet(dateList[1], setTimeList, 3, 16, ':');
            if (bufferNums < 2 || dataNums < 3 || timeNums < 3)
            {
                result = ERROR;
            }
        }
        else 
        {
            sprintf (buffer, "%s", uStrStripDoubleQoute(timeStr));
            while(i < sizeof(key))
            {
                if (NULL != strchr(buffer, key[i]))
                {
                    if (key[i] != ' ')
                    {
                        bufferNums = uStrListGet(buffer, dateList, 2, 16, ' ');
                        dataNums = uStrListGet(dateList[0], setDateList, 3, 16, key[i]);
                        timeNums = uStrListGet(dateList[1], setTimeList, 3, 16, ':');
                        if (bufferNums < 2 || dataNums < 3 || timeNums < 3)
                        {
                            result = ERROR;
                        }
                    }
                    else 
                    {
                        bufferNums = uStrListGet(buffer, dateList, 4, 16, ' ');
                        timeNums = uStrListGet(dateList[3], setTimeList, 3, 16, ':');
                        if (bufferNums < 4 || timeNums < 3)
                        {
                            result = ERROR;
                        }
                        else
                        {
                            memcpy(setDateList, dateList, sizeof(char)*3*16);
                        }
                    }
                    break;
                }	
                i++;
            }
        }
    }

    if (OK == result)
    {        
		configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "0");
		
        if (OK == configApplySave())
        {            
            tmSettingTimeManual(atoi(setDateList[0]), atoi(setDateList[1])-1, atoi(setDateList[2]), atoi(setTimeList[0]), atoi(setTimeList[1]), atoi(setTimeList[2]), 0);
            uParaAddString(&responseData, "code", "200");
        }
        else
        {
            uParaAddString(&responseData, "code", "406");
        }
    }
    else 
    {
        configCancel();
        uParaAddString(&dataItem, "time", timeStr);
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
            cJSON_Delete(root);
            return ERROR;
        }

        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        array = cJSON_GetObjectItem(root, "config");

        strData = imPostConfigByJson(cmdStr, array);
        
        if (strData == NULL)
        {
            imApiSendResult(param->sock, IM_ERRORCODE_500, "");
            cJSON_Delete(root);
            return ERROR;
        }
        
        snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
        HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
        HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));

        uFree(strData);
    }
    cJSON_Delete(root);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "");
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
        uEventRaise(EGS_EVENT_RELAY_OPEN_REPORT, &openInfo, sizeof(egsRelayOpenInfo_t));
    }
    else
    {
        uEventRaise(EGS_EVENT_RELAY_CLOSE_REPORT, &openInfo, sizeof(egsRelayOpenInfo_t));
    }
    //opendoor
    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

/**
 * @brief 外电切换JSON处理函数
 * @param ctrlItem 外电切换JSON对象
 * @return JSON响应字符串
 */
char *imPostExternalPowerSwitchByJson(cJSON *ctrlItem)
{
    char actionStr[64] = {0};
    char *strInfo = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    status_t ret = ERROR;

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "exPowerSwitch");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    if (NULL == ctrlItem)
    {
        uParaAddString(&responseData, "code", "406");
        strInfo = cJSON_Print(responseData);
        cJSON_Delete(responseData);
        return strInfo;
    }

    imGetItemValueFromObject("action", actionStr, sizeof(actionStr), ctrlItem);

    if (0 == strcmp(actionStr, "switch"))
    {
        /* 高电平控制，开启外电切换 */
        ret = externalPowerSwitch();
        logInfo(imHttpApiLogName, "External power control: ON (high level)\n");
    }
    else
    {
        uParaAddString(&responseData, "code", "406");
        strInfo = cJSON_Print(responseData);
        cJSON_Delete(responseData);
        return strInfo;
    }

    if (OK == ret)
    {
        uParaAddString(&responseData, "code", "200");
    }
    else
    {
        uParaAddString(&responseData, "code", "500");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}

char *imPostAlarmLightCtrlByJson(cJSON *alarmLightCtrlItem)
{
    char actionStr[64] = {0};
    char *strInfo = NULL;
    cJSON *responseData = NULL;
    cJSON *dataItem = NULL;
    cJSON *typeItem = NULL;
    status_t ret = ERROR;

    responseData = cJSON_CreateObject();
    typeItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &typeItem);
    uParaAddString(&typeItem, "item", "alarmLightCtrl");

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    if (NULL == alarmLightCtrlItem)
    {
        uParaAddString(&responseData, "code", "406");
        strInfo = cJSON_Print(responseData);
        cJSON_Delete(responseData);
        return strInfo;
    }

    imGetItemValueFromObject("action", actionStr, sizeof(actionStr), alarmLightCtrlItem);

    if (0 == strcmp(actionStr, "on"))
    {
        ret = alarmLightControl(TRUE);
        logInfo(imHttpApiLogName, "Alarm light control: ON\n");
    }
    else
    {
        ret = alarmLightControl(FALSE);
        logInfo(imHttpApiLogName, "Alarm light control: OFF\n");
    }
    
    if (OK == ret)
    {
        uParaAddString(&responseData, "code", "200");
    }
    else
    {
        uParaAddString(&responseData, "code", "500");
    }

    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    return strInfo;
}
char *imBase64DateGetByCamera()
{
    cJSON *responseData = NULL;
    char *jsonResponse = NULL;
    cJSON *typeItem = NULL;
    char photoPath[256] = {0};
    char facePic[IM_PIC_BASE64] = {0};
    void *photoData = NULL;
    int32_t length = 0;
    int32_t fd = 0;
    time_t activeTime;
    DIR *dp = NULL;

    imCoreAppState_e curAppState = IMCORE_APP_STATE_IDLE;
    cfmCallState_e curCallState = CALL_STATE_IDLE;

    curAppState = imAppGetCurrentState();
    curCallState = imCallCallInfoGetCallState(imCallCallInfoGetCurrentChan());

    if (IMCORE_APP_STATE_IDLE == curAppState && CALL_STATE_IDLE == curCallState &&
        g_api_take_photo_cb.f_takePhoto && g_api_take_photo_cb.f_loadPhoto)
    {
        if(g_api_take_photo_cb.f_takePhotoLock) 
        {
            g_api_take_photo_cb.f_takePhotoLock();
        }

        if (OK == g_api_take_photo_cb.f_takePhoto())
        {
            length = g_api_take_photo_cb.f_loadPhoto(&photoData);
            if (length <= 0 || NULL == photoData)
            {
                if(g_api_take_photo_cb.f_takePhotoUnlock) 
                {
                    g_api_take_photo_cb.f_takePhotoUnlock();
                }
                return NULL;
            }
            else
            {
                dp = opendir(EGS_PICTURE_PHOTO_PATH);
                if (!dp)
                {
                    snprintf(photoPath, sizeof(photoPath), "mkdir -p %s", EGS_PICTURE_PHOTO_PATH);
                    vSystem(photoPath);
                }
                else
                {
                    closedir(dp);
                }

                snprintf(photoPath, sizeof(photoPath), "rm -f %s/*", EGS_PICTURE_PHOTO_PATH);
                vSystem(photoPath);
                vSystem("sync");

                activeTime = time(NULL);
                snprintf(photoPath, sizeof(photoPath), "%s/%d.jpg", EGS_PICTURE_PHOTO_PATH, activeTime);
                fd = open(photoPath, O_CREAT | O_APPEND | O_RDWR, S_IRWXU | S_IRWXG | S_IRWXO);
                if (fd < 0)
                {
                    if(g_api_take_photo_cb.f_takePhotoUnlock) 
                    {
                        g_api_take_photo_cb.f_takePhotoUnlock();
                    }
                    return NULL;
                }
                else
                {
                    write(fd, photoData, length);
                    close(fd);

                    imPictureToBase64(photoPath, facePic, IM_PIC_BASE64);
                }
            }
        }
        else
        {
            if(g_api_take_photo_cb.f_takePhotoUnlock) 
            {
                g_api_take_photo_cb.f_takePhotoUnlock();
            }
            return NULL;
        }
        if(g_api_take_photo_cb.f_takePhotoUnlock) 
        {
            g_api_take_photo_cb.f_takePhotoUnlock();
        }
    }
    else
    {
        return NULL;
    }

    responseData = cJSON_CreateObject();
    if (responseData == NULL)
    {
        return NULL;
    }

    typeItem = cJSON_CreateObject();
    cJSON_AddStringToObject(typeItem, "cmd", "takephoto");
    cJSON_AddItemToObject(responseData, "type", typeItem);

    cJSON_AddStringToObject(responseData, "code", "200");
    cJSON_AddStringToObject(responseData, "base64", facePic);

    jsonResponse = cJSON_Print(responseData);
    cJSON_Delete(responseData);

    return jsonResponse;
}

STATIC int32_t imApiPostDeviceProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    cJSON * typeItem = NULL;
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
        cJSON *externalPowerSwitchItem = cJSON_GetObjectItem(root, "exPowerSwitch");
        cJSON *alarmLightCtrlItem = cJSON_GetObjectItem(root, "alarmLightCtrl");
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
        else if(0 == strcmp(cmdStr, "exPowerSwitch"))
        {
            strData = imPostExternalPowerSwitchByJson(externalPowerSwitchItem);
        }
        else if(0 == strcmp(cmdStr, "alarmLightCtrl"))
        {
            strData = imPostAlarmLightCtrlByJson(alarmLightCtrlItem);
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            strData = imPostGetDeviceByJson();
        }
        else if(0 == strcmp(cmdStr, "takephoto"))
        {
            strData = imBase64DateGetByCamera();
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        }

        if (strData == NULL)
        {
            cJSON_Delete(responseData);
            imApiSendResult(param->sock, IM_ERRORCODE_500, "");
            cJSON_Delete(root);
            return OK;
        }

        memset(msgLenStr, 0, sizeof(msgLenStr));
        snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
        HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
        HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
        logInfo(imHttpApiLogName, "%s strData = %s",__FUNCTION__,strData);
        uFree(strData);
        cJSON_Delete(root);
        return OK;
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    }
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
        cJSON_Delete(root);
        return ERROR;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
    uFree(strInfo);
    strInfo = NULL;
    cJSON_Delete(root);
    return OK;
}

STATIC int32_t imApiPostTimeProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    cJSON * typeItem = NULL;
    cJSON * timeItem = NULL;
    cJSON * responseData = NULL;
    char msgLenStr[8] = {0};
    char cmdStr[64] = {0};
    char *strData = NULL;

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        timeItem = cJSON_GetObjectItem(root, "data");
        imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        if(0 == strcmp(cmdStr, "set"))
        {
            strData = imPostSetTimeByJson(timeItem);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_404, "");
        }

        if (strData == NULL)
        {
            cJSON_Delete(responseData);
            cJSON_Delete(root);
            imApiSendResult(param->sock, IM_ERRORCODE_500, "");
            return OK;
        }

        memset(msgLenStr, 0, sizeof(msgLenStr));
        snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData));
        HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
        HTTP11_RESP_SendMsgBody(param->sock, strData, strlen(strData));
        logInfo(imHttpApiLogName, "%s strData = %s",__FUNCTION__,strData);
        uFree(strData);
        cJSON_Delete(root);
        return OK;
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "");
    }
    return OK;
}



ulist_t* imListDirFiles(const char *dirPath, char *pattern)
{
    if (!dirPath || !pattern)
    {
        return NULL;
    }
    sIoctlFileNameArg_t arg = {
        .pattern = pattern,
        .fileList = uListInit(FALSE)
    };
    
    sIoctl(dirPath, "*", STORAGE_IOCTL_FILE_NAME_GET, (addr_t)&arg);
    return arg.fileList;
}



STATIC int imSystemPartitionSizeGet(char *path, uint64_t *totalSize, uint64_t *freeSize)
{
    struct statvfs diskInfo;
    uint64_t blocksize = 0;
    int ret = ERROR;
    
    if (NULL == totalSize || NULL == freeSize || NULL == path)
    {
        return ERROR;
    }

    if (0 == access(path, F_OK))
    {
        ret = statvfs(path, &diskInfo);
        if (ret < 0)
        {
            logDebug(imHttpApiLogName, "%s  statvfs ret error.", __FUNCTION__);
            return ret;
        }
        
        blocksize = diskInfo.f_bsize;                  //每个block里面包含的字节数
        
        *totalSize = blocksize * diskInfo.f_blocks;    //总的字节数
        *freeSize = blocksize * diskInfo.f_bfree;      //剩余的空间大小
    }
    else
    {
        logDebug(imHttpApiLogName, "%s error, %s not exit.", __FUNCTION__, path);

    }

    return ret;
}

status_t imGetAudioStoragePathByParam(const char *param, char *storagePath, int32_t pathSize)
{
    char devicePath[64] = {0};
    if (storagePath == NULL || pathSize == 0 || param == NULL)
    {
        return ERROR; 
    }

    if (strcmp(param, "sd") == 0)
    {
        sIoctl(SYSINFO_SD_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
        if (0 != access(devicePath, 0))
        {
            logError(imHttpApiLogName, "%s: sdcard not exist.", __FUNCTION__);
            return ERROR;
        }
        else
        {
            uStrSafeCopy(storagePath, pathSize, SYSINFO_SD_MOUNT_PATH);
        }
    } 
    else if (strcmp(param, "usb") == 0)
    {
        sIoctl(SDEV_USB_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
        if(OK == imVerifyPathHasFile(devicePath))
        {
            uStrSafeCopy(storagePath, pathSize, SDEV_USB_MOUNT_PATH);
        }
        else
        {
            logError(imHttpApiLogName, "%s: usb not exist.", __FUNCTION__);
            return ERROR;
        }
    }
    else if (strcmp(param, "local") == 0)
    {
        uStrSafeCopy(storagePath, pathSize, SDEV_ETC_USER_RING_NAME);
    } 
    else
    {
        return ERROR;
    }
    return OK;
}

status_t imGetAudioRegisterPathByParam(const char *param, char *storagePath, int32_t pathSize)
{
    char devicePath[64] = {0};
    if (storagePath == NULL || pathSize == 0 || param == NULL)
    {
        return ERROR; 
    }

    if (strcmp(param, "sd") == 0)
    {
        sIoctl(SYSINFO_SD_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
        if (0 != access(devicePath, 0))
        {
            logError(imHttpApiLogName, "%s: sdcard not exist.", __FUNCTION__);
            return ERROR;
        }
        else
        {
            sIoctl(SYSINFO_SD_MOUNT_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, storagePath);
        }
    } 
    else if (strcmp(param, "usb") == 0)
    {
        sIoctl(SDEV_USB_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
        if(OK == imVerifyPathHasFile(devicePath))
        {
            sIoctl(SDEV_USB_MOUNT_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, storagePath);
        }
        else
        {
            logError(imHttpApiLogName, "%s: usb not exist.", __FUNCTION__);
            return ERROR;
        }
    }
    else if (strcmp(param, "local") == 0)
    {
        sIoctl(SDEV_ETC_USER_RING_NAME, "*", STORAGE_IOCTL_FILE_PATH_GET, storagePath);
    } 
    else
    {
        return ERROR;
    }
    return OK;
}

void imCreateDirectoryHierarchy(const char *storagePath) {
    if (storagePath == NULL)
    {
        return ;
    }
    char cmd[256] = {0};
    if (access(storagePath, F_OK) != 0) {
        sprintf(cmd, "mkdir -p %s", storagePath);
        vSystem(cmd);
    }

}


STATIC mtUpdateResult_e imDownloadFile(char *url, const char *localPath, mtUpdateFileType_e type)
{
    mtUpdateResult_e ret = MT_UPDATE_RESULT_NONE;
    mtRequestInfo_t requestInfo;
    uint64_t totalSize = 0, freeSize = 0;
    long fileSize = 0;
    int32_t curlRet = 0;
    if (NULL == localPath || NULL == url)
    {
        logError(imHttpApiLogName,"%s :fullPath or url is NULL!\n", __FUNCTION__);
        return ERROR;
    }
    imSystemPartitionSizeGet(localPath, &totalSize, &freeSize);
    curlRet = curlGetRemoteFileSize(url, NULL, NULL, &fileSize);
    if (curlRet != 0)
    {
        logError(imHttpApiLogName, "%s: curl error Ret=%d\n", __FUNCTION__, curlRet);
        return ERROR;
    }

    if(freeSize + fileSize < totalSize * (1.0 - AUDIO_FILE_USED_SIZE_RATIO))
    {
        logError(imHttpApiLogName,"%s :freeSize is not enough!totalsize=%llu,freeszie=%llu,fileSize=%ld\n", __FUNCTION__, totalSize, freeSize, fileSize);
        return ERROR;
    }

    memset(&requestInfo, 0, sizeof(mtRequestInfo_t));
    requestInfo.mode = MT_FILE_UPDATE_NOBLOCKING;
    requestInfo.infc = MT_UPDATE_INTERFACE_NONE;
    requestInfo.from = MT_UPDATE_FROM_URL;
    requestInfo.fileType = type;
    requestInfo.digest = NULL;
    requestInfo.key = NULL;                
    requestInfo.requestParam.fromUrl.url = url;  //http://IP:port/路径/
    requestInfo.sdevPathName = localPath;
    ret = mtUpdateRequest(&requestInfo);
    logDebug(imHttpApiLogName, "%s: download result=%d\n", __FUNCTION__, ret);

    return ret;
}

STATIC int32_t imApiPostAudioFileAddProcess(mtHttpPostParam_t *param)
{
    cJSON *root = NULL;
    cJSON *typeItem = NULL;
    cJSON *audioFiles = NULL;
    cJSON *audioFile = NULL;
    cJSON *response = NULL;
    cJSON *typeObj = NULL;
    cJSON *results = NULL;
    cJSON *result = NULL;
    cJSON *serverUrlItem = NULL;
    cJSON *pathItem = NULL;
    char cmdStr[64] = {0};
    char fileNameBuffer[MAX_FILE_NAMES][MAX_NAME_LEN] = {0};
    char storagePath[128] = {0};
    int32_t i = 0;
    char msgLenStr[8] = {0};
    char *jsonResponse = NULL;
    int32_t ret = 0;
    int32_t count = 0;
    status_t getAudioPathResult = OK;

    if (!param)
    {
        return ERROR;
    }

    response = cJSON_CreateObject();
    if (!response)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR; 
    }

    typeObj = cJSON_AddObjectToObject(response, "type");
    if (!typeObj)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    results = cJSON_AddArrayToObject(response, "results");
    if (!results)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (!root) {
        goto error_response;
    }

    typeItem = cJSON_GetObjectItemCaseSensitive(root, "type");
    if (!typeItem) {
        goto error_response;
    }

    if (!imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem))
    {
        goto error_response;
    }
    if (strcmp(cmdStr, "add") != 0)
    {
        goto error_response;
    }

    audioFiles = cJSON_GetObjectItemCaseSensitive(root, "audioFile");
    if (!cJSON_IsArray(audioFiles))
    {
        goto error_response;
    }

    count = cJSON_GetArraySize(audioFiles);
    for (i = 0; i < count; i++)
    {
        audioFile = cJSON_GetArrayItem(audioFiles, i);
        serverUrlItem = cJSON_GetObjectItemCaseSensitive(audioFile, "serverUrl");
        pathItem = cJSON_GetObjectItemCaseSensitive(audioFile, "path");

        if (!serverUrlItem || !pathItem)
        {
            continue;
        }

        getAudioPathResult = imGetAudioRegisterPathByParam(pathItem->valuestring, storagePath ,sizeof(storagePath));
        if (OK != getAudioPathResult)
        {
            result = cJSON_CreateObject();
            cJSON_AddStringToObject(result, "name", serverUrlItem->valuestring);
            cJSON_AddNumberToObject(result, "result", -1);
            cJSON_AddItemToArray(results, result);
            continue;
        }
        imCreateDirectoryHierarchy(storagePath); // 创建目录

        snprintf(fileNameBuffer[i], sizeof(fileNameBuffer[i]), "%s", serverUrlItem->valuestring);

        result = cJSON_CreateObject();

        // 下载文件
        ret = imDownloadFile(fileNameBuffer[i], storagePath, MT_FILE_UPDATE_ETC);

        // 构建结果
        cJSON_AddStringToObject(result, "name", fileNameBuffer[i]);
        cJSON_AddNumberToObject(result, "result", ret);
        cJSON_AddItemToArray(results, result);
    }
    
    // 构建响应
    cJSON_AddStringToObject(typeObj, "cmd", "add"); // 
    uParaAddString(&response, "code", "200");

    jsonResponse = cJSON_Print(response);
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(jsonResponse));
    HTTP11_RESP_SendMsgHdr(param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, jsonResponse, strlen(jsonResponse));
    cJSON_Delete(root);
    cJSON_Delete(response);
    if(jsonResponse)
    {
        uFree(jsonResponse);
        jsonResponse = NULL; 
    }
    return OK;

error_response:
    cJSON_Delete(response); 
    cJSON_Delete(root);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "Invalid request format");
    return ERROR;
}

STATIC int32_t imApiPostAudioFileDelProcess(mtHttpPostParam_t *param)
{
    cJSON *root = NULL;
    cJSON *typeItem = NULL;
    cJSON *audioFiles = NULL;
    cJSON *audioFile = NULL;
    cJSON *pathItem = NULL;
    cJSON *nameItem = NULL;
    cJSON *result = NULL;
    char msgLenStr[8] = {0};
    char cmdStr[64] = {0};
    char fileNameBuffer[MAX_FILE_NAMES][MAX_NAME_LEN] = {0};
    int32_t i = 0;
    int32_t count = 0;
    char storagePath[128] = {0};
    char filePath[256] = {0};
    char *jsonResponse = NULL;
    status_t getAudioPathResult = OK;

    if (!param)
    {
        return ERROR;
    }

    cJSON *response = cJSON_CreateObject();
    if (!response)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR; 
    }

    cJSON *typeObj = cJSON_AddObjectToObject(response, "type");
    if (!typeObj)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    cJSON *results = cJSON_AddArrayToObject(response, "results");
    if (!results)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (!root)
    {
        goto error_response;
    }

    typeItem = cJSON_GetObjectItemCaseSensitive(root, "type");
    if (!typeItem)
    {
        goto error_response;
    }

    if (!imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem))
    {
        goto error_response;
    }

    if (strcmp(cmdStr, "del") != 0)
    {
        goto error_response;
    }

    audioFiles = cJSON_GetObjectItemCaseSensitive(root, "audioFile");
    if (!cJSON_IsArray(audioFiles))
    {
        goto error_response;
    }

    cJSON_ArrayForEach(audioFile, audioFiles)
    {
        pathItem = cJSON_GetObjectItemCaseSensitive(audioFile, "path");
        nameItem = cJSON_GetObjectItemCaseSensitive(audioFile, "name");

        if (!pathItem || !nameItem)
        {
            continue;
        }
        memset(fileNameBuffer, 0, sizeof(fileNameBuffer));
        count = uStrListGet(nameItem->valuestring, fileNameBuffer, MAX_FILE_NAMES,MAX_NAME_LEN, ';');
        if (count <= 0)
        {
            continue;
        }
        getAudioPathResult = imGetAudioRegisterPathByParam(pathItem->valuestring, storagePath ,sizeof(storagePath));
        if (OK != getAudioPathResult)
        {
            continue;
        }
        for (i = 0; i < count; i++)
        {
            result = cJSON_CreateObject();
            memset(filePath, 0, sizeof(filePath));
            snprintf(filePath, sizeof(filePath), "%s/%s", storagePath, fileNameBuffer[i]);

            // 检查文件是否存在
            if (access(filePath, F_OK) != 0)
            {
                cJSON_AddStringToObject(result, "name", fileNameBuffer[i]);
                cJSON_AddStringToObject(result, "result", "File not found");
                cJSON_AddItemToArray(results, result);
                continue;
            }

            // 执行删除操作
            if (remove(filePath) == 0)
            {
                cJSON_AddStringToObject(result, "name", fileNameBuffer[i]);
                cJSON_AddStringToObject(result, "result", "Success");
            }
            else
            {
                cJSON_AddStringToObject(result, "file", fileNameBuffer[i]);
                cJSON_AddStringToObject(result, "result", "Delete failed");
            }
            
            cJSON_AddItemToArray(results, result);
        }

    }
    sIoctl(SDEV_ETC_USER_RING_NAME, "*", STORAGE_IOCTL_UPDATED, NULL); //remove文件后需要通知下
    // 构建响应
    cJSON_AddStringToObject(typeObj, "cmd", "del");
    uParaAddString(&response, "code", "200");
    jsonResponse = cJSON_Print(response);
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(jsonResponse));
    HTTP11_RESP_SendMsgHdr(param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, jsonResponse, strlen(jsonResponse));
    
    cJSON_Delete(root);
    cJSON_Delete(response);
    if(jsonResponse)
    {
        uFree(jsonResponse);
        jsonResponse = NULL; 
    }
    return OK;

error_response:
    cJSON_Delete(response); 
    cJSON_Delete(root);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "Invalid request format");
    return ERROR;
}


STATIC int32_t imApiPostAudioFileGetProcess(mtHttpPostParam_t *param)
{
    cJSON *root = NULL;
    cJSON *typeItem = NULL;
    cJSON *audioFiles = NULL;
    cJSON *pathItem = NULL;
    cJSON *fileArray = NULL;
    char cmdStr[64] = {0};
    char pathNameBuffer[MAX_PATH_ARGS_NUMS][MAX_PATH_ARGS_LEN] = {0};
    char dirPath[256] = {0};
    ulist_t *files = NULL;
    int32_t i = 0, j = 0, pos = 0;
    char msgLenStr[8] = {0};
    char *jsonResponse = NULL;
    int count = 0;
    int32_t isAll = FALSE;
    char *fileName = NULL;
    const char *validStorages[] = {"local", "usb", "sd"};
    int validCount = sizeof(validStorages)/sizeof(char*);
    status_t getAudioPathResult = OK;

    if (!param)
    {
        return ERROR;
    }

    cJSON *response = cJSON_CreateObject();
    if (!response)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR; 
    }

    cJSON *typeObj = cJSON_AddObjectToObject(response, "type");
    if (!typeObj)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    cJSON *results = cJSON_AddObjectToObject(response, "results");
    if (!results)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (!root)
    {
        goto error_response;
    }
    typeItem = cJSON_GetObjectItemCaseSensitive(root, "type");
    if (!typeItem) 
    {
        goto error_response;
    }

    if (!imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem))
    {
        goto error_response;
    }

    if (strcmp(cmdStr, "get") != 0)
    {
        goto error_response;
    }
    audioFiles = cJSON_GetObjectItemCaseSensitive(root, "audioFile");
    if (!audioFiles)
    {
        goto error_response;
    }

    pathItem = cJSON_GetObjectItemCaseSensitive(audioFiles, "path");
    if (!pathItem) 
    {
        goto error_response;
    }
    count = uStrListGet(pathItem->valuestring, pathNameBuffer, MAX_PATH_ARGS_NUMS, MAX_PATH_ARGS_LEN, ';');
    for (i = 0; i < count; i++)
    {
        if (strcmp(pathNameBuffer[i], "all") == 0)
        {
            isAll = TRUE;
            break;
        }
    }

    if (isAll) {
        for (i = 0; i < validCount; i++)
        {
            getAudioPathResult = imGetAudioStoragePathByParam(validStorages[i], dirPath ,sizeof(dirPath));
            if (OK != getAudioPathResult)
            {
                continue;
            }
            files = imListDirFiles(dirPath, "*.wav|*.mp3");
            if (files)
            {
                fileArray = cJSON_CreateArray();
                for (pos = 0; pos < uListSize(files); pos++)
                {
                    fileName = (char *)uListGet(files, pos);
                    if (fileName)
                    {
                        cJSON_AddItemToArray(fileArray, cJSON_CreateString(fileName));
                    }
                }
                cJSON_AddItemToObject(results, validStorages[i], fileArray);
                uListSpecialClear(files, NULL);
                uListUninit(files);
                files = NULL;
            }
        }
    }
    else
    {
        for (i = 0; i < count; i++)
        {
            for (j = 0; j < validCount; j++)
            {
                if (strcmp(pathNameBuffer[i], validStorages[j]) == 0)
                {
                    getAudioPathResult = imGetAudioStoragePathByParam(validStorages[j], dirPath ,sizeof(dirPath));
                    if (OK != getAudioPathResult)
                    {
                        continue;
                    }
                    files = imListDirFiles(dirPath, "*.wav|*.mp3");
                    if (files)
                    {
                        fileArray = cJSON_CreateArray();
                        for (pos = 0; pos < uListSize(files); pos++)
                        {
                            fileName = (char *)uListGet(files, pos);
                            if (fileName)
                            {
                                cJSON_AddItemToArray(fileArray, cJSON_CreateString(fileName));
                            }
                        }
                        cJSON_AddItemToObject(results, validStorages[j], fileArray);
                        uListSpecialClear(files, NULL);
                        uListUninit(files);
                        files = NULL;
                    }
                    break;
                }
            }
        }
    }
    // 构建响应
    cJSON_AddStringToObject(typeObj, "cmd", "get");
    uParaAddString(&response, "code", "200");
    jsonResponse = cJSON_Print(response);
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(jsonResponse));
    HTTP11_RESP_SendMsgHdr(param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, jsonResponse, strlen(jsonResponse));

    cJSON_Delete(root);
    cJSON_Delete(response);
    if(jsonResponse)
    {
        uFree(jsonResponse);
        jsonResponse = NULL; 
    }
    return OK;

error_response:
    cJSON_Delete(response); 
    cJSON_Delete(root);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "Invalid request format");
    return ERROR;
}

STATIC int32_t imApiPostAudioPlayProcess(mtHttpPostParam_t *param)
{
    cJSON *root = NULL;
    char msgLenStr[8] = {0};
    char *jsonResponse = NULL;
    cJSON * audioPlayItem = NULL;
    char path[8] = {0};
    char times[4] = {0};
    char nameStr[256] = {0};
    char ringName[64] = {0};
    char ringPath[128] = {0};
    status_t ret = OK;

    if (!param)
    {
        return ERROR;
    }

    cJSON *response = cJSON_CreateObject();
    if (!response)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR; 
    }

    cJSON *typeObj = cJSON_AddObjectToObject(response, "type");
    if (!typeObj)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (!root)
    {
        goto error_response;
    }

    audioPlayItem = cJSON_GetObjectItem(root, "audioPlay");
    if (NULL == audioPlayItem)
    {
        goto error_response;
    }
    imGetItemValueFromObject("times", times, sizeof(times), audioPlayItem);
    imGetItemValueFromObject("name", nameStr, sizeof(nameStr), audioPlayItem);
    imGetItemValueFromObject("path", path, sizeof(path), audioPlayItem);

    if (strcasecmp(path, "url") == 0)
    {
        gSignId = pfmDynamicRingUpdatePlayBySignId(nameStr, atoi(times));
        if (gSignId <= 0)
        {
            uParaAddString(&response, "code", "500");
            ret = ERROR;
        }
    }
    else
    { 
        if (strcasecmp(path, "local") != 0)
        {
            memset(ringName, 0, sizeof(ringName));
            snprintf(ringName, sizeof(ringName), "%s/%s", path, nameStr);
            if (OK != pfmRingNameCheck(ringName, ringPath))
            {
                logInfo(imHttpApiLogName, "%s: ringName=[%s] not exist !\n", __FUNCTION__, ringName);
                uParaAddString(&response, "code", "404");
                ret = ERROR;
            }
        }

        if (OK == ret)
        {
            ret = imRingTonePlayWithReason(IM_TONE_RING, nameStr, ringPath, atoi(times), CFM_RING_REASON_HTTP_API);
            if (ERROR == ret)
            {
                uParaAddString(&response, "code", "500");
            }
        }
    }

    // 构建响应
    if (OK == ret)
    {
        uParaAddString(&response, "code", "200");
    }

    cJSON_AddStringToObject(typeObj, "cmd", "play");
    jsonResponse = cJSON_Print(response);
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(jsonResponse));
    HTTP11_RESP_SendMsgHdr(param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, jsonResponse, strlen(jsonResponse));
    
    cJSON_Delete(root);
    cJSON_Delete(response);
    if(jsonResponse)
    {
        uFree(jsonResponse);
        jsonResponse = NULL; 
    }
    return OK;

error_response:
    cJSON_Delete(response); 
    cJSON_Delete(root);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "Invalid request format");
    return ERROR;
}

STATIC int32_t imApiPostAudioStopProcess(mtHttpPostParam_t *param)
{
    cJSON *root = NULL;
    char msgLenStr[8] = {0};
    char *jsonResponse = NULL;
    cJSON * audioPlayItem = NULL;
    char path[8] = {0};
    status_t ret = OK;

    if (!param)
    {
        return ERROR;
    }

    cJSON *response = cJSON_CreateObject();
    if (!response)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR; 
    }

    cJSON *typeObj = cJSON_AddObjectToObject(response, "type");
    if (!typeObj)
    {
        cJSON_Delete(response);
        imApiSendResult(param->sock, IM_ERRORCODE_301, "malloc fail");
        return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (!root)
    {
        goto error_response;
    }

    audioPlayItem = cJSON_GetObjectItem(root, "audioPlay");
    if (NULL == audioPlayItem)
    {
        goto error_response;
    }
    imGetItemValueFromObject("path", path, sizeof(path), audioPlayItem);

    if (0 == strcasecmp(path, "url")) 
    {
        if(ERROR == (ret = pfmDynamicRingStopBySignId(gSignId)))
        {
            uParaAddString(&response, "code", "500");
            ret = ERROR;
        }
    }
    else 
    {
        imRingToneStopWithReason(IM_TONE_RING, CFM_RING_REASON_HTTP_API);
    }

    // 构建响应
    if (OK == ret)
    {
        uParaAddString(&response, "code", "200");
    }
    cJSON_AddStringToObject(typeObj, "cmd", "stop");
    jsonResponse = cJSON_Print(response);
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(jsonResponse));
    HTTP11_RESP_SendMsgHdr(param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, jsonResponse, strlen(jsonResponse));
    
    cJSON_Delete(root);
    cJSON_Delete(response);
    if(jsonResponse)
    {
        uFree(jsonResponse);
        jsonResponse = NULL; 
    }
    return OK;

error_response:
    cJSON_Delete(response); 
    cJSON_Delete(root);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "Invalid request format");
    return ERROR;
}

STATIC int32_t imApiPostAudioFileProcess(mtHttpPostParam_t *param)
{
    cJSON * root = NULL;
    cJSON * typeItem = NULL;
    cJSON * timeItem = NULL;
    cJSON * responseData = NULL;
    char msgLenStr[8] = {0};
    char cmdStr[64] = {0};
    char *strData = NULL;

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItemCaseSensitive(root, "type");
        if (!typeItem || !imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem))
        {
            goto error_response;
        }
    
        if(0 == strcmp(cmdStr, "add"))
        {
            imApiPostAudioFileAddProcess(param);
        }
        else if(0 == strcmp(cmdStr, "del"))
        {
            imApiPostAudioFileDelProcess(param);
        }
        else if(0 == strcmp(cmdStr, "get"))
        {
            imApiPostAudioFileGetProcess(param);
        }
        else if(0 == strcmp(cmdStr, "play"))
        {
            imApiPostAudioPlayProcess(param);
        }
        else if (0 == strcmp(cmdStr, "stop"))
        {
            imApiPostAudioStopProcess(param);
        }
        else
        {
            goto error_response;
        }
    }
    else
    {
        goto error_response;
    }

    return OK;
error_response:
    cJSON_Delete(root);
    imApiSendResult(param->sock, IM_ERRORCODE_301, "Invalid request format");
    return ERROR;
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

/**
 * @brief 外电状态变化事件处理函数
 * @param inputInfo 输入口信息
 * @return OK/ERROR
 */
STATIC status_t imHttpApiExternalPowerChangedProcess(imInputRaiseInfo_t *inputInfo)
{
    imExternalPowerStatus_e powerStatus = IM_EXTERNAL_POWER_STATE_UNAVAILABLE;
    char statusStr[32] = {0};
    
    if (NULL == inputInfo)
    {
        return ERROR;
    }
    
    /* 输入口1用于外电检测（GPIO73）
     * 高电平(trigger=1) = 外电消失
     * 低电平(trigger=0) = 外电正常
     */
    if (inputInfo->index == 1)
    {
        if (inputInfo->trigger == 1)
        {
            powerStatus = IM_EXTERNAL_POWER_STATE_LOST;  /* 高电平，外电消失 */
            snprintf(statusStr, sizeof(statusStr), "lost");
        }
        else
        {
            powerStatus = IM_EXTERNAL_POWER_STATE_NORMAL; /* 低电平，外电正常 */
            snprintf(statusStr, sizeof(statusStr), "normal");
        }
        
        logInfo(imHttpApiLogName, "External power status changed: index=%d, trigger=%d, status=%s\n", 
                inputInfo->index, inputInfo->trigger, statusStr);
        
        /* 这里可以添加外电状态变化的上报逻辑，例如通过HTTP API上报到服务器 */
        /* TODO: 如果需要上报外电状态变化，可以在这里添加上报逻辑 */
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

    /* 处理外电检测状态变化（输入口1，GPIO73） */
    imHttpApiExternalPowerChangedProcess(inputInfo);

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

status_t imHttpApiRingEventProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    if (NULL == eventParam)
    {
        return ERROR;
    }

    gSignId = *eventParam;

    return OK;
}

imBatteryStatusCb batteryStatusGetCb = NULL;
imElectrValueCb electrValueGetCb = NULL;

int32_t imBatteryRegister(imBatteryDeviceInfo_t *param)
{
    int32_t ret = -1;
    if (NULL == param)
    {
        logDebug(imHttpApiLogName, "param error!\n");
        return -1;
    }
    if (param->batteryStatusCb)
    {
        batteryStatusGetCb = param->batteryStatusCb;
        ret = 0;
    }
    if (param->electrValueCb)
    {
        electrValueGetCb = param->electrValueCb;
        ret = 0;
    }
    return ret;
}

imBatteryStatus_e batteryStatusGet()
{
     if (batteryStatusGetCb)
    {
        return batteryStatusGetCb();
    }

    return IM_BATTERY_STATE_UNAVAILABLE;
}

int32_t electrValueGet()
{
    if(electrValueGetCb)
    {
        return electrValueGetCb();
    }
    return -1;
}

/* 外电检测相关变量和函数 */
imExternalPowerStatusCb externalPowerStatusGetCb = NULL;

int32_t imExternalPowerSupplyRegister(imExternalPowerStatusCb externalPowerStatusCb)
{
    int32_t ret = -1;
    if (NULL == externalPowerStatusCb)
    {
        logDebug(imHttpApiLogName, "externalPowerStatusCb error!\n");
        return -1;   
    }
    else
    {
        externalPowerStatusGetCb = externalPowerStatusCb;
        ret = 0;
        logInfo(imHttpApiLogName, "External power status callback registered successfully\n");
    }
    return ret;
}

imExternalPowerStatus_e externalPowerStatusGet()
{
    logInfo(imHttpApiLogName, "[%s] Enter function, externalPowerStatusGetCb=%p", __FUNCTION__, externalPowerStatusGetCb);
    if (externalPowerStatusGetCb)
    {
        logInfo(imHttpApiLogName, "[%s] Calling externalPowerStatusGetCb callback", __FUNCTION__);
        imExternalPowerStatus_e status = externalPowerStatusGetCb();
        logInfo(imHttpApiLogName, "[%s] Callback returned: %d", __FUNCTION__, status);
        return status;
    }
    logInfo(imHttpApiLogName, "[%s] externalPowerStatusGetCb is NULL, returning UNAVAILABLE", __FUNCTION__);
    return IM_EXTERNAL_POWER_STATE_UNAVAILABLE;
}

/* 外电切换相关变量和函数 */
imExternalPowerSwitch exPowerSwitchCb = NULL;

int32_t imExternalPowerSwitchRegister(imExternalPowerSwitch externalPowerSwitchCb)
{
    int32_t ret = -1;
    if (NULL == externalPowerSwitchCb)
    {
        logDebug(imHttpApiLogName, "externalPowerSwitch error!\n");
        return -1;
    }
    if (externalPowerSwitchCb)
    {
        exPowerSwitchCb = externalPowerSwitchCb;
        ret = 0;
        logInfo(imHttpApiLogName, "External power switch callback registered successfully\n");
    }
    return ret;
}

status_t externalPowerSwitch()
{
    if (exPowerSwitchCb)
    {
        return exPowerSwitchCb();
    }
    return ERROR;
}
/* 报警灯控制相关变量和函数 */
imAlarmLightControl alarmLightCtrlCb = NULL;

int32_t imAlarmLightControlRegister(imAlarmLightControl alarmLightControlCb)
{
    int32_t ret = -1;
    if (NULL == alarmLightControlCb)
    {
        logDebug(imHttpApiLogName, "alarmLightControlCb error!\n");
        return -1;
    }
    if (alarmLightControlCb)
    {
        alarmLightCtrlCb = alarmLightControlCb;
        ret = 0;
        logInfo(imHttpApiLogName, "Alarm light control callback registered successfully\n");
    }
    return ret;
}

int alarmLightControl(bool_t enable)
{
    int ret = -1;
    if (alarmLightCtrlCb)
    {
        return alarmLightCtrlCb(enable);
    }
    return ret;
}

imAlarmLightStateCb alarmLightStateGetCb = NULL;

int32_t imAlarmLightStateRegister(imAlarmLightStateCb alarmLightStateCb)
{
    int32_t ret = -1;
    if (NULL == alarmLightStateCb)
    {
        logDebug(imHttpApiLogName, "alarmLightStateCb error!\n");
        return -1;
    }
    if (alarmLightStateCb)
    {
        alarmLightStateGetCb = alarmLightStateCb;
        ret = 0;
        logInfo(imHttpApiLogName, "Alarm light state callback registered successfully\n");
    }
    return ret;
}

imAlarmLightState_e alarmLightStateGet()
{
    if (alarmLightStateGetCb)
    {
        return alarmLightStateGetCb();
    }
    return IM_ALARM_LIGHT_STATE_UNAVAILABLE;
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
	
    imBatteryStatus_e result;
    char itemValue[64] = {0};
    int32_t batteryValue = -1;
    int32_t externalPowerStatus = -1;
    int32_t alarmLightState = -1;
    
    logInfo(imHttpApiLogName, "[%s] Enter function", __FUNCTION__);
    
    if (NULL == root)
    {
        logError(imHttpApiLogName, "[%s] root is NULL", __FUNCTION__);
        return NULL;
    }
    
    typeItem = cJSON_GetObjectItem(root, "type");
    deviceItem = cJSON_GetObjectItem(root, "info");
    if (NULL == typeItem || NULL == deviceItem)
    {
        logError(imHttpApiLogName, "[%s] typeItem or deviceItem is NULL", __FUNCTION__);
        return NULL;
    }
    
    imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
    logInfo(imHttpApiLogName, "[%s] cmdStr is: %s", __FUNCTION__, cmdStr);
    responseData = cJSON_CreateObject();

    returnType = cJSON_CreateObject();
    dataItem = cJSON_CreateArray();
    if (NULL == responseData || NULL == returnType || NULL == dataItem)
    {
        logError(imHttpApiLogName, "[%s] Failed to create JSON objects", __FUNCTION__);
        return NULL;
    }
    uParaAddObject(&responseData, "type", &returnType);
    uParaAddObject(&responseData, "info", &returnData);    
    uParaAddString(&returnType, "item", "device_info");
	uParaAddString(&returnType, "cmd", cmdStr);

    if (0 == strcmp(cmdStr, "get"))
    {
        int32_t infoArraySize = cJSON_GetArraySize(deviceItem);
        logInfo(imHttpApiLogName, "[%s] Processing get command, info array size: %d", __FUNCTION__, infoArraySize);
    	for(i = 0; i < infoArraySize; i++)
    	{
    	    memset(data, 0, sizeof(data));
    	    cJSON* sipType = cJSON_GetArrayItem(deviceItem, i);
    	    char *itemName = NULL;
    	    
    	    /* 获取数组元素的值：如果是字符串类型，使用valuestring；如果是对象类型，使用string */
    	    if (sipType->valuestring != NULL)
    	    {
    	        itemName = sipType->valuestring;  /* 字符串数组元素 */
    	        logDebug(imHttpApiLogName, "[%s] Array element[%d]: string value = %s", __FUNCTION__, i, itemName);
    	    }
    	    else if (sipType->string != NULL)
    	    {
    	        itemName = sipType->string;  /* 对象数组元素的键名 */
    	        logDebug(imHttpApiLogName, "[%s] Array element[%d]: object key = %s", __FUNCTION__, i, itemName);
    	    }
    	    else
    	    {
    	        logInfo(imHttpApiLogName, "[%s] Array element[%d]: invalid element, skipping", __FUNCTION__, i);
    	        continue;  /* 跳过无效元素 */
    	    }
    	    
            if(0 == strcmp(itemName, "info.battery.status"))//外电2
            {
                logInfo(imHttpApiLogName, "[%s] Matched info.battery.status", __FUNCTION__);
                result = batteryStatusGet();
                snprintf(itemValue,sizeof(itemValue),"%d",result);
                uParaAddString(&returnData, itemName, itemValue);
                logInfo(imHttpApiLogName, "[%s] Get battery.status: %d", __FUNCTION__, result);
            }
            else if(0 == strcmp(itemName, "info.battery.value"))
            {
                logInfo(imHttpApiLogName, "[%s] Matched info.battery.value", __FUNCTION__);
                batteryValue = electrValueGet();
                snprintf(itemValue,sizeof(itemValue),"%d",batteryValue);
                uParaAddString(&returnData, itemName, itemValue);
                logInfo(imHttpApiLogName, "[%s] Get battery.value: %d", __FUNCTION__, batteryValue);
            }
            else if(0 == strcmp(itemName, "info.external_power.status"))//外电1
            {
                logInfo(imHttpApiLogName, "[%s] Matched info.external_power.status, calling externalPowerStatusGet()", __FUNCTION__);
                externalPowerStatus = externalPowerStatusGet();
                logInfo(imHttpApiLogName, "[%s] externalPowerStatusGet() returned: %d", __FUNCTION__, externalPowerStatus);
                snprintf(itemValue,sizeof(itemValue),"%d",externalPowerStatus);
                uParaAddString(&returnData, itemName, itemValue);
                logInfo(imHttpApiLogName, "[%s] Get external_power.status: %d", __FUNCTION__, externalPowerStatus);
            }
            else if(0 == strcmp(itemName, "info.alarm_light.state"))
            {
                logInfo(imHttpApiLogName, "[%s] Matched info.alarm_light.state", __FUNCTION__);
                alarmLightState = alarmLightStateGet();
                snprintf(itemValue,sizeof(itemValue),"%d",alarmLightState);
                uParaAddString(&returnData, itemName, itemValue);
                logInfo(imHttpApiLogName, "[%s] Get alarm_light.state: %d", __FUNCTION__, alarmLightState);
            }
            else 
            {
                logInfo(imHttpApiLogName, "[%s] No match found for itemName: [%s], processing as other item", __FUNCTION__, itemName);
                logDebug(imHttpApiLogName, "[%s] Processing other item: %s", __FUNCTION__, itemName);
                if (0 == strcmp(itemName, "."))
                {
                    snprintf (data, sizeof(data), "info.%s", itemName);
                }
                else
                {
                    snprintf (data, sizeof(data), "%s", itemName);
                }
                imPostNcValueGet(returnData, data);
           }
        }
        uParaAddString(&responseData, "code", "200");
        logInfo(imHttpApiLogName, "[%s] Get command processed successfully", __FUNCTION__);
    }
    else 
    {
    	logInfo(imHttpApiLogName, "[%s] Unknown command: %s", __FUNCTION__, cmdStr);
    	/* do nothing */
    }

    strInfo = cJSON_Print(responseData);
    if (NULL == strInfo)
    {
        logError(imHttpApiLogName, "[%s] Failed to print JSON response", __FUNCTION__);
        cJSON_Delete(responseData);
        return NULL;
    }
    
    logDebug(imHttpApiLogName, "[%s] Response JSON: %s", __FUNCTION__, strInfo);
    cJSON_Delete(responseData);
    
    logInfo(imHttpApiLogName, "[%s] Exit function, return response", __FUNCTION__);
    return strInfo;
}

STATIC int32_t imApiPostCallLogProcess(mtHttpPostParam_t *param)
{
    cJSON *responseData = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    cJSON * root = NULL;
    char cmdStr[64] = {0};
    cJSON *responseDataItem = NULL;
    char msgLenStr[8] = {0};

    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);

    if (NULL == param || NULL == param->data)
    {
       return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        if(typeItem)
        {
            imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_500, "");
            return OK;
        }
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        return OK;
    }

    responseData = cJSON_CreateObject();

    responseDataItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &responseDataItem);
    if(0 == strcmp(cmdStr, "delAll"))
    {
        delAllCallLog();
        uParaAddString(&responseDataItem, "item", "delAll_calllog");
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        return OK;
    }
    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    if (strInfo == NULL)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        return OK;
    }
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
    logDebug(imHttpApiLogName, "%s strlen(strInfo) = %d",__FUNCTION__,strlen(strInfo));
    uFree(strInfo);
    return OK;
}

STATIC int32_t imApiPostSmsProcess(mtHttpPostParam_t *param)
{
    cJSON *responseData = NULL;
    cJSON *typeItem = NULL;
    char *strInfo = NULL;
    cJSON * root = NULL;
    char cmdStr[64] = {0};
    cJSON *responseDataItem = NULL;
    char msgLenStr[8] = {0};

    logInfo(imHttpApiLogName, "%s ",__FUNCTION__);

    if (NULL == param || NULL == param->data)
    {
       return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (root)
    {
        typeItem = cJSON_GetObjectItem(root, "type");
        if(typeItem)
        {
            imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem);
        }
        else
        {
            imApiSendResult(param->sock, IM_ERRORCODE_500, "");
            return OK;
        }
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        return OK;
    }

    responseData = cJSON_CreateObject();

    responseDataItem = cJSON_CreateObject();
    uParaAddObject(&responseData, "type", &responseDataItem);
    if(0 == strcmp(cmdStr, "delAll"))
    {
        delAllSms();
        uParaAddString(&responseDataItem, "item", "delAll_sms");
    }
    else
    {
        imApiSendResult(param->sock, IM_ERRORCODE_406, "");
        return OK;
    }

    uParaAddString(&responseData, "code", "200");
    strInfo = cJSON_Print(responseData);
    cJSON_Delete(responseData);
    if (strInfo == NULL)
    {
        imApiSendResult(param->sock, IM_ERRORCODE_500, "");
        return OK;
    }
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));
    logDebug(imHttpApiLogName, "%s strlen(strInfo) = %d",__FUNCTION__,strlen(strInfo));
    uFree(strInfo);
    return OK;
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
        cJSON_Delete(root);
        return ERROR;
    }

    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strInfo));
    HTTP11_RESP_SendMsgHdr (param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, strInfo, strlen(strInfo));

    logInfo(imHttpApiLogName, "[%s]return data: %s",__FUNCTION__,strInfo);
    cJSON_Delete(root);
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

    if (NULL == info)
    {
        return NULL;
    }

    getHealthCodeData = cJSON_CreateObject();
    if (NULL == getHealthCodeData)
    {
        return NULL;
    }

    deviceInfo = cJSON_CreateObject();
    if (NULL == deviceInfo)
    {
        cJSON_Delete(getHealthCodeData);
        return NULL;
    }

    deviceType = cJSON_CreateArray();
    if (NULL == deviceType)
    {
        cJSON_Delete(getHealthCodeData);
        cJSON_Delete(deviceInfo);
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
        if (NULL == info->IDCardNumber || NULL == info->name)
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

STATIC int32_t imApiProductPostUserListAddProcess(mtHttpPostParam_t *param)
{
    cJSON *root = NULL;
    cJSON *typeItem = NULL;
    cJSON *userList = NULL;
    cJSON *userListItem = NULL;
    cJSON *response = NULL;
    cJSON *typeObj = NULL;
    cJSON *results = NULL;
    cJSON *result = NULL;
    cJSON *serverUrlItem = NULL;
    char cmdStr[64] = {0};
    char fileNameBuffer[MAX_FILE_NAMES][MAX_NAME_LEN] = {0};
    char storagePath[128] = {0};
    char msgLenStr[8] = {0};
    char *jsonResponse = NULL;
    int32_t count = 0;
    int32_t i = 0;
    int32_t ret = 0;

    logInfo(imHttpApiLogName, "[%s] starting to import userlist\n", __FUNCTION__);

    if (!param)
    {
        imApiSendResult(param->sock, 400, "Invalid parameter");
        return ERROR;
    }

    root = cJSON_Parse(param->data);
    if (!root)
    {
        imApiSendResult(param->sock, 400, "Invalid request format");
        return ERROR;
    }

    typeItem = cJSON_GetObjectItemCaseSensitive(root, "type");
    userList = cJSON_GetObjectItemCaseSensitive(root, "userList");
    if (!typeItem || !userList)
    {
        cJSON_Delete(root);
        imApiSendResult(param->sock, 400, "Invalid request format");
        return ERROR;
    }

    if (!imGetItemValueFromObject("cmd", cmdStr, sizeof(cmdStr), typeItem) || strcmp(cmdStr, "add") != 0)
    {
        cJSON_Delete(root);
        imApiSendResult(param->sock, 400, "Invalid command");
        return ERROR;
    }

    response = cJSON_CreateObject();
    if (!response)
    {
        cJSON_Delete(root);
        imApiSendResult(param->sock, 500, "Memory allocation failed");
        return ERROR;
    }

    typeObj = cJSON_AddObjectToObject(response, "type");
    results = cJSON_AddArrayToObject(response, "results");

    uStrSafeCopy(storagePath, sizeof(storagePath), EGS_USERLIST_PATH);
    imCreateDirectoryHierarchy(storagePath);

    count = cJSON_GetArraySize(userList);
    for (i = 0; i < count; i++)
    {
        userListItem = cJSON_GetArrayItem(userList, i);
        serverUrlItem = cJSON_GetObjectItemCaseSensitive(userListItem, "serverUrl");
        if (!serverUrlItem)
        {
            cJSON_Delete(response);
            cJSON_Delete(root);
            imApiSendResult(param->sock, 400, "Invalid request format");
            return ERROR;
        }

        snprintf(fileNameBuffer[i], sizeof(fileNameBuffer[i]), "%s", serverUrlItem->valuestring);

        result = cJSON_CreateObject();
        ret = imDownloadFile(fileNameBuffer[i], storagePath, MT_FILE_UPDATE_USERLIST);
        cJSON_AddStringToObject(result, "serverUrl", fileNameBuffer[i]);
        cJSON_AddNumberToObject(result, "result", ret);
        cJSON_AddItemToArray(results, result);
    }

    cJSON_AddStringToObject(typeObj, "cmd", "add");
    cJSON_AddStringToObject(response, "code", "200");

    jsonResponse = cJSON_Print(response);
    if (!jsonResponse)
    {
        cJSON_Delete(response);
        cJSON_Delete(root);
        imApiSendResult(param->sock, 500, "Memory allocation failed");
        return ERROR;
    }

    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(jsonResponse));
    HTTP11_RESP_SendMsgHdr(param->sock, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(param->sock, jsonResponse, strlen(jsonResponse));

    cJSON_Delete(root);
    cJSON_Delete(response);
    uFree(jsonResponse);
    return OK;
}

void apiProductTakePhotoCbRegister(apiTakePhotoFunc_t * funcs)
{
    g_api_take_photo_cb.f_loadPhoto = funcs->f_loadPhoto;
    g_api_take_photo_cb.f_takePhoto = funcs->f_takePhoto;
    g_api_take_photo_cb.f_takePhotoLock = funcs->f_takePhotoLock;
    g_api_take_photo_cb.f_takePhotoUnlock = funcs->f_takePhotoUnlock;
}

status_t imApiProductHttpInit()
{
    bool_t customAuth = TRUE;
    imHttpApiConfigModuleInit();

    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostConfigProcess, IM_HTTP_API_CONFIG_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostSystemInfoProcess, IM_HTTP_API_SYSTEMINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostCallLogProcess, IM_HTTP_API_CALLLOG_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostSmsProcess, IM_HTTP_API_SMS_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostDeviceProcess, IM_HTTP_API_DEVICE_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostConfigFileProcess, IM_HTTP_API_CONFIGFILE_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostServerInfoProcess, IM_HTTP_API_SERVERINFO_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostTimeProcess, IM_HTTP_API_TIME_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiPostAudioFileProcess, IM_HTTP_API_AUDIO_FILE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpPostSockFuncWithAuth(NULL, (FUNCPTR)imApiProductPostUserListAddProcess, IM_HTTP_API_USERLIST_SOURCE_NAME, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);

    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_ACCESSLOG_SOURCE_NAME, (FUNCPTR)imApiProductGetAccessLogInfoProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);
    mtAddHttpGetFuncWithAuth(NULL, IM_HTTP_API_CONFIGFILE_SOURCE_NAME, (FUNCPTR)imApiProductGetConfigDataProcess, MT_HTTP_GET_SYNC_SELF_RSP, customAuth, (cgiHttpAuthCb)imHttpApiAuthProcess);

    uEventCare(IM_SECURITY_INPUT_TRIGGER, (EVENTPROCESS)imHttpApiInputChangedEventProcess, NULL);
    uEventCare(IM_SECURITY_OUTPUT_TRIGGER, (EVENTPROCESS)imHttpApiOutputChangedEventProcess, NULL);
    uEventCare("PFM_DYNAMIC_RING_END", (EVENTPROCESS)imHttpApiRingEventProcess, NULL);
    uEventCare("PFM_DYNAMIC_RING_START", (EVENTPROCESS)imHttpApiRingEventProcess, NULL);

    return OK;
}
