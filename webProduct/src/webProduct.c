#include <stdio.h>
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


#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "uMem.h"
#include "ulist.h"
#include "logApi.h"
#include "osa.h"
#include "mtHttp.h"
#include "storageApi.h"
#include "configItemDefine.h"
#include "propApi.h"
#include "osaSocket.h"
#include "uString.h"
#include "cJSON.h"
#include "egsDbApi.h"
#include "relayLogs.h"
//#include "webApi.h"
#include "uParaJson.h"

#define HTTP_GET_JSON_DATA_NAME "/api/product/jsonData"

#define WEB_EGS_FACE_PICTURE_LENGTH_MAX   (1024*256)


STATIC void webAddNumberToObject(cJSON *object, char *itemName, int32_t number)
{
    char numberStr[40] = {0};

    snprintf(numberStr, sizeof(numberStr), "%d", number);
    cJSON_AddStringToObject(object, itemName, numberStr);
}

STATIC void webEgsCardJsonDataCreat(cJSON *responseData)
{
    cJSON *dataItem = NULL;
    int32_t numbers = 0;
    int32_t i = 0;
    egsCardInfo_t info;

    if (NULL == responseData)
    {
        return ;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    numbers = egsCardListTotalGet();
    uParaAddInt(&responseData, "total", numbers);
    for(i=0; i<numbers; i++)
    {
        cJSON *cardDataItem = NULL;
        cardDataItem = cJSON_CreateObject();

        memset(&info, 0, sizeof(egsCardInfo_t));
        egsCardInfoGetByIndex(i, &info);
        webAddNumberToObject(cardDataItem, "id", info.id);
        webAddNumberToObject(cardDataItem, "type", info.type);
        webAddNumberToObject(cardDataItem, "mode", info.status);
        webAddNumberToObject(cardDataItem, "times", info.times);
        webAddNumberToObject(cardDataItem, "relay", info.relay);
        webAddNumberToObject(cardDataItem, "issuingTime",info.issuingTime);
		
        cJSON_AddStringToObject(cardDataItem, "name", info.name);
        cJSON_AddStringToObject(cardDataItem, "number", info.cardId);
        cJSON_AddStringToObject(cardDataItem, "profile",info.profile);
		
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }
}

STATIC void webEgsPswdJsonDataCreat(cJSON *responseData)
{
    cJSON *dataItem = NULL;
    int32_t numbers = 0;
    int32_t i = 0;
    egsPwdInfo_t info;

    if (NULL == responseData)
    {
        return ;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    numbers = egsPwdListTotalGet();
    uParaAddInt(&responseData, "total", numbers);
    for(i=0; i<numbers; i++)
    {
        cJSON *cardDataItem = NULL;
        cardDataItem = cJSON_CreateObject();

        memset(&info, 0, sizeof(egsPwdInfo_t));
        egsPwdInfoGetByIndex(i, &info);
        webAddNumberToObject(cardDataItem, "id", info.id);
        webAddNumberToObject(cardDataItem, "type", info.type);
        webAddNumberToObject(cardDataItem, "mode", info.status);
        webAddNumberToObject(cardDataItem, "times", info.times);
        webAddNumberToObject(cardDataItem, "relay", info.relay);
        webAddNumberToObject(cardDataItem, "issuingTime",info.issuingTime);

        cJSON_AddStringToObject(cardDataItem, "name", info.name);
        cJSON_AddStringToObject(cardDataItem, "number", info.number);
        cJSON_AddStringToObject(cardDataItem, "profile",info.profile);
        cJSON_AddStringToObject(cardDataItem, "password",info.pwd);
		
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }
}

STATIC void webEgsProfileJsonDataCreat(cJSON *responseData)
{
    cJSON *dataItem = NULL;
    int32_t numbers = 0;
    int32_t i = 0;
    egsProfileInfo_t info;

    if (NULL == responseData)
    {
        return ;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    numbers = egsProfileListTotalGet();
    uParaAddInt(&responseData, "total", numbers);
    for(i=0; i<numbers; i++)
    {
        cJSON *cardDataItem = NULL;
        cardDataItem = cJSON_CreateObject();

        memset(&info, 0, sizeof(egsProfileInfo_t));
        egsProfileInfoGetByIndex(i, &info);
        webAddNumberToObject(cardDataItem, "id", info.id);
        webAddNumberToObject(cardDataItem, "type", info.type);
        webAddNumberToObject(cardDataItem, "issuingTime",info.issuingTime);
		
        cJSON_AddStringToObject(cardDataItem, "name", info.name);
        cJSON_AddStringToObject(cardDataItem, "data", info.date);
        cJSON_AddStringToObject(cardDataItem, "sTime",info.sTime);
        cJSON_AddStringToObject(cardDataItem, "eTime",info.eTime);
		
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }
}

STATIC void webEgsDoorLogsJsonDataCreat(cJSON *responseData, int32_t type)
{
    cJSON *dataItem = NULL;
    int32_t numbers = 0;
    int32_t i = 0;
    relayLogsInfo_t info;

    if (NULL == responseData)
    {
        return ;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    numbers = relayLogsListTotalGet();
    uParaAddInt(&responseData, "total", numbers);
    for(i=0; i<numbers; i++)
    {
        cJSON *cardDataItem = NULL;
        cardDataItem = cJSON_CreateObject();

        memset(&info, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(i, &info);

        //过人记录
        if (type == 1)
        {
            if (info.openResult==RELAY_OPEN_FAILED && 0==strlen(info.userName))
            {
                continue ;
            }
        }
        //陌生人
        else if (type == 2)
		{
            if (info.openResult==RELAY_OPEN_SUCCESS || 0!=strlen(info.userName))
            {
                continue ;
            }
		}
		
        webAddNumberToObject(cardDataItem, "id", info.id);
        webAddNumberToObject(cardDataItem, "relay", info.relay);
        webAddNumberToObject(cardDataItem, "openType",info.openType);
        webAddNumberToObject(cardDataItem, "openResult",info.openResult);
        webAddNumberToObject(cardDataItem, "openTime",info.openTime);
		
        cJSON_AddStringToObject(cardDataItem, "userName", info.userName);
        cJSON_AddStringToObject(cardDataItem, "extra", info.extra);
        cJSON_AddStringToObject(cardDataItem, "recordPic",info.recordPic);
        cJSON_AddStringToObject(cardDataItem, "currentPic",info.currentPic);
		
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }
}

STATIC void webEgsFaceJsonDataCreat(cJSON *responseData)
{
    cJSON *dataItem = NULL;
    int32_t numbers = 0;
    int32_t i = 0;
    egsFaceInfo_t info;

    if (NULL == responseData)
    {
        return ;
    }

    dataItem = cJSON_CreateArray();
    cJSON_AddItemToObject(responseData, "data", dataItem);

    numbers = egsFaceListTotalGet();
    uParaAddInt(&responseData, "total", numbers);
    for(i=0; i<numbers; i++)
    {
        cJSON *cardDataItem = NULL;
        cardDataItem = cJSON_CreateObject();

        memset(&info, 0, sizeof(egsFaceInfo_t));
        egsFaceInfoGetByIndex(i, &info);
        webAddNumberToObject(cardDataItem, "id", info.id);
        webAddNumberToObject(cardDataItem, "mode", info.status);
        webAddNumberToObject(cardDataItem, "issuingTime",info.issuingTime);
        webAddNumberToObject(cardDataItem, "times", info.times);
        webAddNumberToObject(cardDataItem, "relay", info.relay);
        webAddNumberToObject(cardDataItem, "faceId", info.faceId);
		
        cJSON_AddStringToObject(cardDataItem, "name", info.name);
        cJSON_AddStringToObject(cardDataItem, "picture", info.picturePath);
        cJSON_AddStringToObject(cardDataItem, "profile",info.profile);
		
        cJSON_AddItemToArray(dataItem, cardDataItem);
    }
}

STATIC int mtHttpProductGetDataProcess(int32_t socket, const char *clientIp, char *query)
{
    ulist_t *queryList = NULL;
    char listType[40] = {0};
    cJSON *responseData = NULL;
    char *strData = NULL;
    char msgLenStr[8] = {0};

    if (query == NULL)
    {
        return;
    }
    else
    {
        queryList = uParaUrlQuery(query);
        if (NULL == queryList)
        {
            return;
        }
        else
        {
            uParaQueryValueGet(queryList, "type", listType, sizeof(listType));
        }
    }

    responseData = cJSON_CreateObject();
    if(0==strcmp(listType,"egsCard"))
    {
        webEgsCardJsonDataCreat(responseData);
    }
    else if(0==strcmp(listType,"egsPassword"))
    {
        webEgsPswdJsonDataCreat(responseData);
    }
    else if(0==strcmp(listType,"egsProfile"))
    {
        webEgsProfileJsonDataCreat(responseData);
    }
    else if(0==strcmp(listType,"doorLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, 0);
    }
    else if(0==strcmp(listType,"passLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, 1);
    }
    else if(0==strcmp(listType,"strangerLogs"))
    {
        webEgsDoorLogsJsonDataCreat(responseData, 2);
    }
    else if(0==strcmp(listType,"egsFace"))
    {
        webEgsFaceJsonDataCreat(responseData);
    }
    else
    {
        cJSON_Delete(responseData);
        return 0;
    }


    strData = cJSON_Print(responseData);
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%d", strlen(strData?strData:""));
    HTTP11_RESP_SendMsgHdr (socket, "200 OK", "application/json", msgLenStr, NULL);
    HTTP11_RESP_SendMsgBody(socket, strData?strData:"", strlen(strData?strData:""));

    cJSON_Delete(responseData);
    uFree(strData);
    return 0;
}





/**
 * @brief 网页功能性按键类型定义
 */
typedef enum webButtonType_e
{
    WEB_BUTTON_TYPE_INVALID = -1,	   //无效按键
    WEB_BUTTON_TYPE_SUBMIT = 0,	   //提交按钮
    WEB_BUTTON_TYPE_DELETE,	   //删除按钮
    WEB_BUTTON_TYPE_DELETE_ALL,	   //删除全部
    WEB_BUTTON_TYPE_ADD,	   //添加按钮
    WEB_BUTTON_TYPE_MODIFY,	   //修改按钮
    WEB_BUTTON_TYPE_REBOOT,	   //重启按钮
    WEB_BUTTON_TYPE_SELSET_CLEAR,	   //清除按钮
    WEB_BUTTON_TYPE_LOGOUT,	   //退出按钮
    WEB_BUTTON_TYPE_DIAL,	   //拨号按钮
    WEB_BUTTON_TYPE_ADD_TO,	   //添加到
    WEB_BUTTON_TYPE_RESET,	   //恢复出厂
    WEB_BUTTON_TYPE_UPGRADE,	   //升级按钮
    WEB_BUTTON_TYPE_AUTO_PROVISION,	   //自动部署
    WEB_BUTTON_TYPE_HSM_EXT_CTRL,	   //
    WEB_BUTTON_TYPE_AUDITION,	   //
    WEB_BUTTON_TYPE_LOAD,	   //

}webButtonType_e;


webButtonType_e webGetButtonTypeByResource(char *resource)
{
    char *buttonStr = NULL;
    int32_t len = 0;

    if (NULL == resource)
    {
        return WEB_BUTTON_TYPE_INVALID;
    }

    len = strlen("/api/product/jsonData/");
    if (0 != strncmp(resource, "/api/product/jsonData/", len))
    {
        return WEB_BUTTON_TYPE_INVALID;
    }

    buttonStr = resource + len;
    if (NULL == buttonStr)
    {
        return WEB_BUTTON_TYPE_INVALID;
    }

    if (0 == strcmp(buttonStr, "DefaultSubmit"))
        return WEB_BUTTON_TYPE_SUBMIT;
    else if (0 == strcmp(buttonStr, "DefaultDelete"))
        return WEB_BUTTON_TYPE_DELETE;
    else if (0 == strcmp(buttonStr, "DefaultDeleteAll"))
        return WEB_BUTTON_TYPE_DELETE_ALL;
    else if (0 == strcmp(buttonStr, "DefaultAdd"))
        return WEB_BUTTON_TYPE_ADD;
    else if (0 == strcmp(buttonStr, "DefaultModify"))
        return WEB_BUTTON_TYPE_MODIFY;
    else if (0 == strcmp(buttonStr, "DefaultReboot"))
        return WEB_BUTTON_TYPE_REBOOT;
    else if (0 == strcmp(buttonStr, "DefaultSelsetClear"))
        return WEB_BUTTON_TYPE_SELSET_CLEAR;
    else if (0 == strcmp(buttonStr, "DefaultLogout"))
        return WEB_BUTTON_TYPE_LOGOUT;
    else if (0 == strcmp(buttonStr, "AutoDialSubmit"))
        return WEB_BUTTON_TYPE_DIAL;
    else if (0 == strcmp(buttonStr, "AddTo"))
        return WEB_BUTTON_TYPE_ADD_TO;
    else if (0 == strcmp(buttonStr, "DefaultReset"))
        return WEB_BUTTON_TYPE_RESET;
    else if (0 == strcmp(buttonStr, "WebUpgrade"))
        return WEB_BUTTON_TYPE_UPGRADE;
    else if (0 == strcmp(buttonStr, "autoProvisionNow"))
        return WEB_BUTTON_TYPE_AUTO_PROVISION;
    else if (0 == strcmp(buttonStr, "HsmExtCtrl"))
        return WEB_BUTTON_TYPE_HSM_EXT_CTRL;
    else if (0 == strcmp(buttonStr, "DefaultAudition"))
        return WEB_BUTTON_TYPE_AUDITION;
    else if (0 == strcmp(buttonStr, "Load"))
        return WEB_BUTTON_TYPE_LOAD;
    else
        return WEB_BUTTON_TYPE_INVALID;
}

static void getItemValueFromObject(char *itemName, char *value, int32_t length, cJSON *array)
{
    cJSON * item = NULL;

    if (NULL==itemName || NULL==value || NULL==array)
    {
        return ;
    }

    item = cJSON_GetObjectItem(array, itemName); 
    if (item)
    {
        snprintf(value, length, "%s", item->valuestring);
    }

    return ;
}


/* ----------------add------------ */
status_t webAddEsgCardByJson(cJSON *array, bool_t modify)
{
    egsCardInfo_t info;
    char lineStr[40] = {0};
    char typeStr[40] = {0};
    char modeStr[40] = {0};
    char timeStr[40] = {0};
    char relayStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;

    if (cJSON_Array == array->type)
    {
        return webAddEsgCardByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    memset(&info, 0, sizeof(egsCardInfo_t));	
    getItemValueFromObject("type", typeStr, sizeof(typeStr), array);
    info.type = atoi(typeStr);
    getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
    info.status = atoi(modeStr);
    getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
    info.times = atoi(timeStr);
    getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
    info.relay = atoi(relayStr);
    getItemValueFromObject("name", info.name, sizeof(info.name), array);
    getItemValueFromObject("number", info.cardId, sizeof( info.cardId), array);
    getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
    info.issuingTime = time(NULL);

    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            addResult = egsCardInfoSetById(&info, id);
        }
    }
    else
    {
        addResult = egsCardInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return ERROR;
    }

    return OK;    
}

status_t webAddEgsPasswordByJson(cJSON *array, bool_t modify)
{
    egsPwdInfo_t info;
    char lineStr[40] = {0};
    char typeStr[40] = {0};
    char modeStr[40] = {0};
    char timeStr[40] = {0};
    char relayStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;

    if (cJSON_Array == array->type)
    {
        return webAddEgsPasswordByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    memset(&info, 0, sizeof(egsPwdInfo_t));	
    getItemValueFromObject("type", typeStr, sizeof(typeStr), array);
    info.type = atoi(typeStr);
    getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
    info.status = atoi(modeStr);
    getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
    info.times = atoi(timeStr);
    getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
    info.relay = atoi(relayStr);
    getItemValueFromObject("name", info.name, sizeof(info.name), array);
    getItemValueFromObject("number", info.number, sizeof( info.number), array);
    getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
    getItemValueFromObject("password", info.pwd, sizeof(info.pwd), array);
    info.issuingTime = time(NULL);

    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            addResult = egsPwdInfoSetById(&info, id);
        }
    }
    else
    {
        addResult = egsPwdInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return ERROR;
    }

    return OK;    
}

status_t webAddEgsProfileByJson(cJSON *array, bool_t modify)
{
    egsProfileInfo_t info;
    char typeStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;

    if (cJSON_Array == array->type)
    {
        return webAddEgsProfileByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    memset(&info, 0, sizeof(egsProfileInfo_t));	
    getItemValueFromObject("name", info.name, sizeof(info.name), array);
    getItemValueFromObject("type", typeStr, sizeof(typeStr), array);
    info.type = atoi(typeStr);
    getItemValueFromObject("data", info.date, sizeof(info.date), array);
    getItemValueFromObject("sTime", info.sTime, sizeof( info.sTime), array);
    getItemValueFromObject("eTime", info.eTime, sizeof(info.eTime), array);
    info.issuingTime = time(NULL);

    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            addResult = egsProfileInfoSetById(&info, id);
        }
    }
    else
    {
        addResult = egsProfileInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return ERROR;
    }

    return OK;    
}

static void webEgsFacePictureSave(cJSON *array, char *picturePath)
{
    int32_t length = 0;
    int fd;
    cJSON * item = NULL;
    void *pic = NULL;

    if (NULL==array || NULL==picturePath)
    {
        return ;
    }
 
    pic = uMalloc(WEB_EGS_FACE_PICTURE_LENGTH_MAX);
    item = cJSON_GetObjectItem(array, "picture"); 				
    length = uB64_pton(item->valuestring+strlen("data:image/jpeg;base64,"), (unsigned char *)pic, WEB_EGS_FACE_PICTURE_LENGTH_MAX);

    fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
    write(fd, pic, length);
    close(fd);
    uFree(pic);
    return ;
}

status_t webAddEgsFaceByJson(cJSON *array, bool_t modify)
{
    egsFaceInfo_t info;
    char modeStr[40] = {0};
    char timeStr[40] = {0};
    char relayStr[40] = {0};
    char faceIdStr[40] = {0};
    int32_t addResult = 0;
    char tempmessage[8] = {0};
    int32_t id = 0;
    char fileName[FILE_PATH_LEN_MAX];

    if (cJSON_Array == array->type)
    {
        return webAddEgsFaceByJson(cJSON_GetArrayItem(array, 0), modify);
    }

    memset(&info, 0, sizeof(egsCardInfo_t));	
    getItemValueFromObject("mode", modeStr, sizeof(modeStr), array);
    info.status = atoi(modeStr);
    getItemValueFromObject("times", timeStr, sizeof(timeStr), array);
    info.times = atoi(timeStr);
    getItemValueFromObject("relay", relayStr, sizeof(relayStr), array);
    info.relay = atoi(relayStr);
    getItemValueFromObject("faceId", faceIdStr, sizeof(faceIdStr), array);
    info.faceId = atoi(faceIdStr);
    getItemValueFromObject("name", info.name, sizeof(info.name), array);
    getItemValueFromObject("profile", info.profile, sizeof(info.profile), array);
    info.issuingTime = time(NULL);
    snprintf(fileName, sizeof(fileName), "%d.jpg", info.issuingTime);
    sIoctl(SDEV_ETC_DEFALUT_MMISET_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info.picturePath);
    webEgsFacePictureSave(array, info.picturePath);
	
    if(modify)
    {
        getItemValueFromObject("selectItem", tempmessage, sizeof(tempmessage), array);
        id = atoi(tempmessage);
        if(id > 0)
        {
            addResult = egsFaceInfoSetById(&info, id);
        }
    }
    else
    {
        addResult = egsFaceInfoAdd(&info);
    }

    if(addResult < 0)
    {
        return ERROR;
    }

    return OK;    
}

STATIC void webAddProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = OK;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
		if (0 != strcmp(item->string, "subType"))
		{
			 return ;
		}

        if (0 == strcmp(item->valuestring, "egsCard"))
		{
            status = webAddEsgCardByJson(cJSON_GetArrayItem(root, 1), FALSE);
		}
		else if (0 == strcmp(item->valuestring, "egsPassword"))
		{
            status = webAddEgsPasswordByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
		else if (0 == strcmp(item->valuestring, "egsProfile"))
		{
            status = webAddEgsProfileByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
		else if (0 == strcmp(item->valuestring, "egsFace"))
		{
            status = webAddEgsFaceByJson(cJSON_GetArrayItem(root, 1), FALSE);
        }
        else
        {

        }    	
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status, "ERROR");
    }
}



/* ----------------modify------------ */
STATIC void webModifyProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = OK;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
		if (0 != strcmp(item->string, "subType"))
		{
			 return ;
		}

        if (0 == strcmp(item->valuestring, "egsCard"))
		{
			status = webAddEsgCardByJson(cJSON_GetArrayItem(root, 1), TRUE);
		}
		else if (0 == strcmp(item->valuestring, "egsPassword"))
		{
            status = webAddEgsPasswordByJson(cJSON_GetArrayItem(root, 1), TRUE);
        }
		else if (0 == strcmp(item->valuestring, "egsProfile"))
		{
            status = webAddEgsProfileByJson(cJSON_GetArrayItem(root, 1), TRUE);
        }
		else if (0 == strcmp(item->valuestring, "egsFace"))
		{
            status = webAddEgsFaceByJson(cJSON_GetArrayItem(root, 1), TRUE);
        }
        else
        {

        }    	
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status, "ERROR");
    }
}


/* ----------------delete------------ */
status_t webDeleteSelectItem(cJSON *array, FUNCPTR deleteSelectItemCb)
{
    char itemStr[400] = {0};
    char *tmp = NULL;
    char *pColon = NULL;
    int32_t i = 0;

    if (cJSON_Array == array->type)
    {
        return webDeleteSelectItem(cJSON_GetArrayItem(array, 0), (FUNCPTR)deleteSelectItemCb);
    }

    getItemValueFromObject("selectItem", itemStr, sizeof(itemStr), array);
    if(strlen(itemStr) <= 0)
    {
        return -1408;
    }

    pColon = strtok_r(itemStr,";",&tmp);
    while(pColon)
    {
        deleteSelectItemCb(atoi(pColon));
        i++;
        pColon = strtok_r(NULL,";",&tmp);
    }

    return OK;    
}

STATIC void webDeleteProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = OK;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
		if (0 != strcmp(item->string, "subType"))
		{
			 return ;
		}

        if (0 == strcmp(item->valuestring, "egsCard"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsCardInfoDelById);
		}
		else if (0 == strcmp(item->valuestring, "egsPassword"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsPwdInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "egsProfile"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsProfileInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "doorLogs"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)relayLogsInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "passLogs"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)relayLogsInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "strangerLogs"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)relayLogsInfoDelById);
        }
		else if (0 == strcmp(item->valuestring, "egsFace"))
		{
            status = webDeleteSelectItem(cJSON_GetArrayItem(root, 1), (FUNCPTR)egsFaceInfoDelById);
        }
        else
        {

        }    	
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status, "ERROR");
    }
}



/* ----------------deleteAll------------ */
STATIC void webDeleteAllProcessFromJson(int32_t sock, char *data)
{
    cJSON * root = NULL;
    status_t status = OK;
    cJSON * item = NULL;

    root = cJSON_Parse(data);
    if (root)
    {
        item = cJSON_GetArrayItem(root, 0);
		if (0 != strcmp(item->string, "subType"))
		{
			 return ;
		}

        if (0 == strcmp(item->valuestring, "egsCard"))
		{
            egsCardInfoDelAll();
		}
		else if (0 == strcmp(item->valuestring, "egsPassword"))
		{
            egsPwdInfoDelAll();
        }
		else if (0 == strcmp(item->valuestring, "egsProfile"))
		{
            egsProfileInfoDelAll();
        }
		else if (0 == strcmp(item->valuestring, "doorLogs"))
		{
            relayLogsInfoDelAll();
        }
		else if (0 == strcmp(item->valuestring, "passLogs"))
		{
            //relayLogsInfoDelAll();
        }
		else if (0 == strcmp(item->valuestring, "strangerLogs"))
		{
            //relayLogsInfoDelAll();
        }
		else if (0 == strcmp(item->valuestring, "egsFace"))
		{
            egsFaceInfoDelAll();
        }
        else
        {

        }    	
    }

    if (OK == status)
    {
        mmiSendJsonErrorCode(sock, status, "OK");
    }
    else
    {
        mmiSendJsonErrorCode(sock, status, "ERROR");
    }
}

STATIC status_t mtHttpProductPostDataProcess(mtHttpPostParam_t *param) 
{
    webButtonType_e buttonType = WEB_BUTTON_TYPE_INVALID;

    if (NULL==param || NULL==param->data)
    {
        return ERROR;
    }

    buttonType = webGetButtonTypeByResource(param->urlPath);
    switch(buttonType)
    {
        case WEB_BUTTON_TYPE_DELETE:
        {
            webDeleteProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_DELETE_ALL:
        {
            webDeleteAllProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_ADD:
        {
            webAddProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_MODIFY:
        {
            webModifyProcessFromJson(param->sock, param->data);
            break;
        }
        case WEB_BUTTON_TYPE_LOAD:
        {
            //webLoadProcessFromJson(param->sock, param->data);
            break;
        }
        default:
        {
            break;
        }
    }

    return OK;
}

status_t webProductHttpInit()
{
	//webModuleInitRegister(webModuleInit);
    mtAddHttpGetFunc(NULL, HTTP_GET_JSON_DATA_NAME, (FUNCPTR)mtHttpProductGetDataProcess, MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpPostSockFunc(NULL, (FUNCPTR)mtHttpProductPostDataProcess, HTTP_GET_JSON_DATA_NAME);
    return OK;
}
