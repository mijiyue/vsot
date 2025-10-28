#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "fcmsPnpFddp.h"
#include "fcmsPnpMain.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotConfigItem.h"
#include "nmApi.h"
#include "osaTask.h"
#include "fddpApi.h"
#include "uString.h"
#include "networkDevice.h"
#include "uMem.h"
#include "logApi.h"
#include "cJSON.h"
#include "otaApi.h"
#include <string.h>
#include <stdio.h>
#include "sysInfoApi.h"

#define PNP_TASK_NAME               "fcmsPnpTask"
#define PNP_TASK_PRIORITY           104
#define PNP_TASK_STACK_SIZE         4*1024

#define FDPS_START_TASK_NAME               "fdpsStartTask"
#define FDPS_START_TASK_PRIORITY           104
#define FDPS_START_TASK_STACK_SIZE         4*1024

#define PNP_BROADCAST_FLAG                  "ffffffffffff"
#define PNP_REBOOT_BROADCAST_TIMEOUT        6
#define PNP_BROADCAST_TIMEOUT               3
#define PNP_UNICAST_TIMEOUT                 2
#define CONFERENCE_UNICAST_TIMEOUT         1

#define FCMS_PNP_FDPS_TIMES                 50
#define FCMS_PNP_FDPS_INTERVAL              60

#define FCMS_PNP_FDDP_KEY_MSG       "msg"
#define FCMS_PNP_FDDP_KEY_NAME      "name"
#define FCMS_PNP_FDDP_KEY_IP        "ip"
#define FCMS_PNP_FDDP_KEY_USERNAME  "username"
#define FCMS_PNP_FDDP_KEY_PASSWORD  "password"
#define FCMS_PNP_FDDP_KEY_DOOR_USERNAME  "doorUsername"
#define FCMS_PNP_FDDP_KEY_DOOR_PASSWORD  "doorPassword"

#define FCMS_PNP_FDDP_VALUE_NAME_CHANGE   "name"
#define FCMS_PNP_FDDP_VALUE_BASE_CHANGE   "base"
#define FCMS_PNP_FDDP_VALUE_PNP_DISABLE   "pnpDisable"
#define FCMS_PNP_FDDP_VALUE_CONFERENCE_DISABLE   "ConferenceDisable"
#define FCMS_PNP_FDDP_VALUE_CONFERENCE_GET   "Conference"
#define FCMS_PNP_FDDP_VALUE_KIT_START     "kit"
#define FCMS_PNP_FDDP_VALUE_AUTH_GET      "authGet"
#define FCMS_PNP_FDDP_VALUE_AUTH_INFO     "authInfo"
#define FCMS_PNP_FDDP_VALUE_DEVICENAME_SET     "deviceName"

#define FCMS_PNP_FDDP_VALUE_ENABLE     "enable"
#define FCMS_PNP_FDDP_VALUE_DISABLE     "disable"

STATIC char *gFddpLogName = "fcmsPnp.fddp";

STATIC bool_t gFcmsEnable = FALSE;
STATIC bool_t gFddpPnpEnable = FALSE;
STATIC bool_t gFddpConferenceEnable = FALSE;
STATIC char gFddpPnpName[FCMS_PNP_NAME_LEN] = {0};

STATIC bool_t gPnpScanRun = FALSE;
STATIC pnpMqttClientDeviceType_e gPnpDeviceType = 0;
STATIC char gLocation[FDDP_DEVICE_LOCATION_LEN] = {0};

STATIC bool_t gFdpsRun = FALSE;



STATIC bool_t fcmsPnpInfoHaveCheck(ulist_t *list,char *mac)
{
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    int pos = 0;

    while(NULL != (fcmsPnpInfo = uListGet(list,pos)))
    {
        if(0 == strcmp(mac,fcmsPnpInfo->response->mac))
        {
            return TRUE;
        }
        pos++;
    }

    return FALSE;
}

status_t fcmsPnpCloudEnableSet()
{
    logDebug(gFddpLogName, "[%s][%d]\n", __FUNCTION__,__LINE__);
    gFcmsEnable = TRUE;
    return OK;
}

pnpMqttClientDeviceType_e fcmsPnpDeviceTypeGet()
{
    return gPnpDeviceType;
}

STATIC bool_t fdpsRequestResultCheck(otaUpdateResult_e downloadResult)
{
    if (OTA_UPDATE_RESULT_OK==downloadResult)
    {
        return FALSE;
    }
    else
    {
        return TRUE;
    }
}

/**
 * @brief 套装-重新请求fdps
 */
STATIC void fdpsStartHandle()
{
    otaUpdateResult_e ret;

    gFdpsRun = TRUE;
    ret = otaFdpsManualRun(FCMS_PNP_FDPS_TIMES,FCMS_PNP_FDPS_INTERVAL,fdpsRequestResultCheck);
    if(OTA_UPDATE_RESULT_OK != ret)
    {
        logError(gFddpLogName, "[%s][%d] request fdps error! ret = [%d]\n", __FUNCTION__,__LINE__,ret);
    }
    else
    {
        //do nothing
    }
    gFdpsRun = FALSE;
    return;
}

status_t fcmsPnpNameChangeSend(char *name)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};
    status_t ret = ERROR;

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d] name [%s]!\n", __FUNCTION__,__LINE__,name);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_NAME_CHANGE);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_NAME,name);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),PNP_BROADCAST_FLAG);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = 0;
        ret = fddpClientSendNotify(&clientInfo,&reqData,response);
        if(OK != ret)
        {
            logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
        }
        uFree(reqData.data);
        reqData.data = NULL;
    }

    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;
    return OK;
}

STATIC char *fcmsPnpAuthInfoCreate()
{
    cJSON *root = NULL;
    char *data = NULL;
    char itemName[NAME_LEN_MAX] = {0};
    char username[FCMS_PNP_USERNAME_LEN] = {0};
    char password[FCMS_PNP_PASSWORD_LEN] = {0};

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return data;
    }

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_AUTH_INFO);

    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_NAME);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, username, sizeof(username));
    
    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_PASSWORD);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, password, sizeof(password));

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_USERNAME,username);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_PASSWORD,password);

    memset(username,0,sizeof(username));
    memset(password,0,sizeof(password));
    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_USER, username, sizeof(username));
    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_PASSWD, password, sizeof(password));

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME,username);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD,password);

    data = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);
    root = NULL;

    return data;
}

STATIC char *conferenceInfoCreate()
{
    cJSON *root = NULL;
    char *data = NULL;

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return data;
    }

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_CONFERENCE_GET);

    if (TRUE == configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE))
    {
        cJSON_AddStringToObject(root,"value",FCMS_PNP_FDDP_VALUE_ENABLE);
    }
    else
    {
        cJSON_AddStringToObject(root,"value",FCMS_PNP_FDDP_VALUE_DISABLE);
    }

    data = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);
    root = NULL;

    return data;
}

STATIC fcmsPnpAuthInfo_t *fcmsPnpAuthInfoParse(fddpClientNotifyResponse_t *response)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;

    root = cJSON_Parse(response->data);
    if(!root)
    {
        logError(gFddpLogName, "[%s][%d] data parse error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,response->peerMac);

    if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_MSG))
    {
        if(0 == strcmp(FCMS_PNP_FDDP_VALUE_AUTH_INFO,item->valuestring))
        {
            authInfo = (fcmsPnpAuthInfo_t *)uMalloc(sizeof(fcmsPnpAuthInfo_t));
            if(authInfo)
            {
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_USERNAME))
                {
                    uStrSafeCopy(authInfo->username,sizeof(authInfo->username),item->valuestring);
                }
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_PASSWORD))
                {
                    uStrSafeCopy(authInfo->password,sizeof(authInfo->password),item->valuestring);
                }
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME))
                {
                    uStrSafeCopy(authInfo->doorUsername,sizeof(authInfo->doorUsername),item->valuestring);
                }
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD))
                {
                    uStrSafeCopy(authInfo->doorPassword,sizeof(authInfo->doorPassword),item->valuestring);
                }
            }
            else
            {
                logError(gFddpLogName, "[%s][%d] authInfo create error!\n", __FUNCTION__,__LINE__);
            }
        }
        else
        {
            logError(gFddpLogName, "[%s][%d] msg = [%s]!\n", __FUNCTION__,__LINE__,item->valuestring);
        }
    }
    else
    {
        logError(gFddpLogName, "[%s][%d] get %s error!\n", __FUNCTION__,__LINE__,FCMS_PNP_FDDP_KEY_MSG);
    }

    cJSON_Delete(root);
    root = NULL;

    return authInfo;
}

STATIC int conferenceInfoParse(fddpClientNotifyResponse_t *response)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    int ret = FALSE;

    root = cJSON_Parse(response->data);
    if(!root)
    {
        logError(gFddpLogName, "[%s][%d] data parse error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,response->peerMac);

    if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_MSG))
    {
        if(0 == strcmp(FCMS_PNP_FDDP_VALUE_CONFERENCE_GET,item->valuestring))
        {
            item = cJSON_GetObjectItem(root,"value");
            if (0 == strcmp(FCMS_PNP_FDDP_VALUE_ENABLE,item->valuestring))
            {
                ret = TRUE;
            }
        }
        else
        {
            logError(gFddpLogName, "[%s][%d] msg = [%s]!\n", __FUNCTION__,__LINE__,item->valuestring);
        }
    }
    else
    {
        logError(gFddpLogName, "[%s][%d] get %s error!\n", __FUNCTION__,__LINE__,FCMS_PNP_FDDP_KEY_MSG);
    }

    cJSON_Delete(root);
    root = NULL;

    return ret;
}

STATIC fcmsPnpAuthInfo_t *fcmsPnpAuthGetHandle(char *mac)
{
    cJSON *root = NULL;
    ulist_t *responseList = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};
    fddpClientNotifyResponse_t *responseItem = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    status_t ret = ERROR;

    if(NULL == mac || 0 == strlen(mac))
    {
        logError(gFddpLogName, "[%s][%d] mac info error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    responseList = uListInit(FALSE);
    if(NULL == responseList)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,mac);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_AUTH_GET);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),mac);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = PNP_UNICAST_TIMEOUT;
        ret = fddpClientSendNotify(&clientInfo,&reqData,responseList);
        if(OK != ret)
        {
            logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
        }
        uFree(reqData.data);
        reqData.data = NULL;
    }

    while (FALSE == uListEol(responseList, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseList,0))))
        {
            if(NULL == authInfo)
            {
                authInfo = fcmsPnpAuthInfoParse(responseItem);
            }
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }

    uListUninit(responseList);
    responseList = NULL;

    cJSON_Delete(root);
    root = NULL;
    return authInfo;
}

STATIC bool_t conferenceEnableGetHandle(char *mac)
{
    cJSON *root = NULL;
    ulist_t *responseList = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};
    fddpClientNotifyResponse_t *responseItem = NULL;
    status_t ret = FALSE;

    if(NULL == mac || 0 == strlen(mac))
    {
        logError(gFddpLogName, "[%s][%d] mac info error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    responseList = uListInit(FALSE);
    if(NULL == responseList)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,mac);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_CONFERENCE_GET);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),mac);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = CONFERENCE_UNICAST_TIMEOUT;
        ret = fddpClientSendNotify(&clientInfo,&reqData,responseList);
        if(OK != ret)
        {
            logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
        }
        uFree(reqData.data);
        reqData.data = NULL;
    }

    while (FALSE == uListEol(responseList, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseList,0))))
        {
            ret = conferenceInfoParse(responseItem);
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }

    uListUninit(responseList);
    responseList = NULL;

    cJSON_Delete(root);
    root = NULL;
    return ret;
}

bool_t conferenceSetOtherDeviceNameHandle(char *mac, char *deviceName)
{
    cJSON *root = NULL;
    ulist_t *responseList = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};
    fddpClientNotifyResponse_t *responseItem = NULL;
    status_t ret = FALSE;

    if(NULL == mac || 0 == strlen(mac))
    {
        logError(gFddpLogName, "[%s][%d] mac info error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    responseList = uListInit(FALSE);
    if(NULL == responseList)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,mac);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_DEVICENAME_SET);
    cJSON_AddStringToObject(root,"value",deviceName);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),mac);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = CONFERENCE_UNICAST_TIMEOUT;
        ret = fddpClientSendNotify(&clientInfo,&reqData,responseList);
        if(OK != ret)
        {
            logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
        }
        uFree(reqData.data);
        reqData.data = NULL;
    }

    while (FALSE == uListEol(responseList, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseList,0))))
        {
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }

    uListUninit(responseList);
    responseList = NULL;

    cJSON_Delete(root);
    root = NULL;
    return ret;
}

status_t fcmsPnpBaseChangeSend(pnpMqttBaseInfoChangeInfo_t *info)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};
    status_t ret = ERROR;

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d] ip [%s] rtsp user [%s] door user [%s]!\n", __FUNCTION__,__LINE__,
                                        info->ip,info->username,info->doorUsername);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_BASE_CHANGE);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_IP,info->ip);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_USERNAME,info->username);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_PASSWORD,info->password);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME,info->doorUsername);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD,info->doorPassword);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),PNP_BROADCAST_FLAG);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = 0;
        ret = fddpClientSendNotify(&clientInfo,&reqData,response);
        if(OK != ret)
        {
            logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
        }
        uFree(reqData.data);
        reqData.data = NULL;
    }
    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;
    return OK;
}

status_t fcmsPnpFdpsStarSend(char *mac)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};
    status_t ret = ERROR;

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d] dest mac = [%s]!\n", __FUNCTION__,__LINE__,mac);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_KIT_START);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),mac);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = 0;
        ret = fddpClientSendNotify(&clientInfo,&reqData,response);
        if(OK != ret)
        {
            logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
        }
        uFree(reqData.data);
        reqData.data = NULL;
    }

    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;
    return OK;
}

STATIC status_t fcmsPnpDisabelSend(pnpConferenceMatchResult_e type)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};
    status_t ret = ERROR;

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d]!\n", __FUNCTION__,__LINE__);

    if (FCMS_PNP_TYPE == type)
    {
        cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_PNP_DISABLE);
    }
    else
    {
        cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_CONFERENCE_DISABLE);
    }
    
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),PNP_BROADCAST_FLAG);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = 0;
        ret = fddpClientSendNotify(&clientInfo,&reqData,response);
        if(OK != ret)
        {
            logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
        }
        uFree(reqData.data);
        reqData.data = NULL;
    }

    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;
    return OK;
}

/**
 * @brief 即插即用功能
 */
STATIC void pnpScanHandle(bool_t reboot)
{
    fddpClientOption_t clientInfo = {0};
    ulist_t *resultList = NULL;
    ulist_t *deviceList = NULL;
    ulist_t *deviceListConference = NULL;
    fddpDiscoveryInfo_t *listItem = NULL;
    fddpDiscoveryInfo_t *listItemTemp = NULL;
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    fddpStatusCode_e retCode = -1;
    bool_t fddpPnpEnable = FALSE;
    bool_t pnpConferenceEnable = FALSE;
    int32_t times = 0;
    nmLinkProperties_t *lp = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;

    gPnpScanRun = TRUE;
    logDebug(gFddpLogName, "[%s][%d] start!\n", __FUNCTION__,__LINE__);
    deviceList = uListInit(FALSE);
    if(NULL == deviceList)
    {
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    deviceListConference = uListInit(FALSE);
    if(NULL == deviceListConference)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    resultList = uListInit(FALSE);
    if(NULL == resultList)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        uListUninit(deviceListConference);
        deviceListConference = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),PNP_BROADCAST_FLAG);
    if(TRUE == reboot)
    {
        clientInfo.recvTimeout = PNP_REBOOT_BROADCAST_TIMEOUT; 
    }
    else
    {
        clientInfo.recvTimeout = PNP_BROADCAST_TIMEOUT;
    }

    while(NULL == (lp = nmGetLinkProperties(NM_NET_TYPE_ETHERNET)))
    {
        times++;
        if(times > PNP_REBOOT_BROADCAST_TIMEOUT)
        {
            logError(gFddpLogName, "[%s][%d] not get eth ip!\n", __FUNCTION__, __LINE__);
            return;
        }

        sleep(1);
    }

    clientInfo.ifName = nmDevNicFullNameGet();
    retCode = fddpClientSendDiscovery(&clientInfo,resultList);
    if(FDDP_STATUS_OK != retCode)
    {
        logError(gFddpLogName, "[%s][%d] error code = [%d]!\n", __FUNCTION__,__LINE__,retCode);
    }

    while(NULL != (listItem = (fddpDiscoveryInfo_t *)uListRemove(resultList,0)))
    {
        if(/*NULL == listItem->description || */NULL == listItem->deviceLocation || NULL == listItem->deviceName 
            || NULL == listItem->ip || NULL == listItem->mac/* || NULL == listItem->model */
            /*|| NULL == listItem->softwareVersion*/)
        {
            fddpDiscoveryInfoFree(listItem);
            continue;
        }

        if (TRUE == listItem->autoDiscovery && TRUE != fcmsPnpInfoHaveCheck(deviceListConference,listItem->mac) && 0 == strcmp(gLocation,listItem->deviceLocation))
        {
            if (TRUE == fcmsPnpDeviceSupportCheck(FCMS_PNP_TYPE, listItem->deviceType))
            {
                listItemTemp = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if (listItemTemp)
                {
                    listItemTemp->description = uStrGetCopy(listItem->description);
                    listItemTemp->deviceLocation = uStrGetCopy(listItem->deviceLocation);
                    listItemTemp->deviceName = uStrGetCopy(listItem->deviceName);
                    listItemTemp->deviceType = listItem->deviceType;
                    listItemTemp->ip = uStrGetCopy(listItem->ip);
                    listItemTemp->mac = uStrGetCopy(listItem->mac);
                    listItemTemp->model = uStrGetCopy(listItem->model);
                    listItemTemp->softwareVersion = uStrGetCopy(listItem->softwareVersion);

                    if(PNP_DEVICE_CLIENT_DOOR_PHONE == listItem->deviceType)
                    {
                        authInfo = fcmsPnpAuthGetHandle(listItem->mac);
                    }

                    fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));
                    if(fcmsPnpInfo)
                    {
                        fcmsPnpInfo->response = listItemTemp;
                        fcmsPnpInfo->authInfo = authInfo;
                        uListAppend(deviceList,(addr_t)fcmsPnpInfo);
                        authInfo = NULL;
                        fcmsPnpInfo = NULL;
                    }
                    else
                    {
                        fddpDiscoveryInfoFree(listItemTemp);
                        if(authInfo)
                        {
                            uFree(authInfo);
                            authInfo = NULL;
                        }
                        logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                    }

                    listItemTemp = NULL;
                }
                else
                {
                    logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                }
                
            }
        }

        if (TRUE == conferenceEnableGetHandle(listItem->mac) && TRUE != fcmsPnpInfoHaveCheck(deviceListConference,listItem->mac) && 0 == strcmp(gLocation,listItem->deviceLocation))
        {
            if (TRUE == fcmsPnpDeviceSupportCheck(PNP_CONFERENCE_TYPE, listItem->deviceType))
            {
                listItemTemp = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if (listItemTemp)
                {
                    listItemTemp->description = uStrGetCopy(listItem->description);
                    listItemTemp->deviceLocation = uStrGetCopy(listItem->deviceLocation);
                    listItemTemp->deviceName = uStrGetCopy(listItem->deviceName);
                    listItemTemp->deviceType = listItem->deviceType;
                    listItemTemp->ip = uStrGetCopy(listItem->ip);
                    listItemTemp->mac = uStrGetCopy(listItem->mac);
                    listItemTemp->model = uStrGetCopy(listItem->model);
                    listItemTemp->softwareVersion = uStrGetCopy(listItem->softwareVersion);

                    if(PNP_DEVICE_CLIENT_DOOR_PHONE == listItem->deviceType)
                    {
                        authInfo = fcmsPnpAuthGetHandle(listItem->mac);
                    }

                    fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));
                    if(fcmsPnpInfo)
                    {
                        fcmsPnpInfo->response = listItemTemp;
                        fcmsPnpInfo->authInfo = authInfo;
                        uListAppend(deviceListConference,(addr_t)fcmsPnpInfo);
                        authInfo = NULL;
                        fcmsPnpInfo = NULL;
                    }
                    else
                    {
                        fddpDiscoveryInfoFree(listItemTemp);
                        if(authInfo)
                        {
                            uFree(authInfo);
                            authInfo = NULL;
                        }
                        logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                    }

                    listItemTemp = NULL;
                }
                else
                {
                    logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                }
            }
        }

        fddpDiscoveryInfoFree(listItem);
    }
    uListUninit(resultList);
    resultList = NULL;

    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    if(TRUE == fddpPnpEnable && FALSE == gFcmsEnable)
    {
        fcmsPnpFddpMsgSend(deviceList);
    }
    else
    {
        logWarn(gFddpLogName, "[%s][%d] fddpPnpEnable is [%d]!\n", __FUNCTION__,__LINE__,fddpPnpEnable);
        while(NULL != (fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uListRemove(deviceList,0)))//遍历链表
        {
            if(NULL != fcmsPnpInfo->response)
            {
                fddpDiscoveryInfoFree(fcmsPnpInfo->response);
            }
            if(fcmsPnpInfo->authInfo)
            {
                uFree(fcmsPnpInfo->authInfo);
                fcmsPnpInfo->authInfo = NULL;
            }
            else
            {
                //do nothing
            }
            uFree(fcmsPnpInfo);
            fcmsPnpInfo = NULL;
        }
        uListUninit(deviceList);
        deviceList = NULL;
    }

    pnpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    if(TRUE == pnpConferenceEnable)
    {
        conferenceFddpMsgSend(deviceListConference);
    }
    else
    {
        logWarn(gFddpLogName, "[%s][%d] pnpConferenceEnable is [%d]!\n", __FUNCTION__,__LINE__,fddpPnpEnable);
        while(NULL != (fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uListRemove(deviceListConference,0)))//遍历链表
        {
            if(NULL != fcmsPnpInfo->response)
            {
                fddpDiscoveryInfoFree(fcmsPnpInfo->response);
            }
            if(fcmsPnpInfo->authInfo)
            {
                uFree(fcmsPnpInfo->authInfo);
                fcmsPnpInfo->authInfo = NULL;
            }
            else
            {
                //do nothing
            }
            uFree(fcmsPnpInfo);
            fcmsPnpInfo = NULL;
        }
        uListUninit(deviceListConference);
        deviceListConference = NULL;
    }
    logDebug(gFddpLogName, "[%s][%d] end!\n", __FUNCTION__,__LINE__);
    gPnpScanRun = FALSE;
	return;
}

STATIC bool_t scanDevice()
{
    if(FALSE == gPnpScanRun)
    {
        taskSpawn(PNP_TASK_NAME, PNP_TASK_PRIORITY, 0, PNP_TASK_STACK_SIZE, (FUNCPTR)pnpScanHandle, FALSE, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    }
    return TRUE;
}

STATIC status_t fcmsPnpFddpEnableHandle()
{
    if(TRUE != gFcmsEnable)
    {
        //起任务扫描fddp
        scanDevice();
    }
    else
    {
        logDebug(gFddpLogName, "[%s][%d] fcms enable!\n", __FUNCTION__,__LINE__);
        //do nothing
    }
    return OK;
}

STATIC status_t fcmsPnpFddpDisableHandle()
{
    if(TRUE != gFcmsEnable)
    {
        fcmsPnpDisabelSend(FCMS_PNP_TYPE);
        fcmsPnpInfoClearMsgSend(FCMS_PNP_SOURCE_LOCAL);
    }
    else
    {
        logDebug(gFddpLogName, "[%s][%d] fcms enable!\n", __FUNCTION__,__LINE__);
        //do nothing
    }
    return OK;
}

STATIC status_t conferenceFddpEnableHandle()
{

    //起任务扫描fddp
    scanDevice();

    return OK;
}

STATIC status_t conferenceFddpDisableHandle()
{

    fcmsPnpDisabelSend(PNP_CONFERENCE_TYPE);
    fcmsPnpInfoClearMsgSend(FCMS_PNP_CONFERENCE_LOCAL);

    return OK;
}

void fcmsPnpFddpConfigPostHandle()
{
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    bool_t kitEnbale = FALSE;
    bool_t fddpPnpEnable = FALSE;
    bool_t pnpConferenceEnable = FALSE;
    char fddpPnpName[FCMS_PNP_NAME_LEN] = {0};
    char mac[MAC_LEN_MAX] = {0};
    char location[FDDP_DEVICE_LOCATION_LEN] = {0};

    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    pnpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,fddpPnpName,sizeof(fddpPnpName));
    if(fddpPnpEnable != gFddpPnpEnable)
    {
        if(TRUE == fddpPnpEnable)
        {
            configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
            fcmsPnpFddpEnableHandle();
        }
        else
        {
            fcmsPnpFddpDisableHandle();
        }
    }

    kitEnbale = configItemValueGetInteger(CONFIG_UI_MODULE, NULL, CONFIG_UI_KIT_MODE);
    if(TRUE == kitEnbale || TRUE == fddpPnpEnable || TRUE == pnpConferenceEnable)
    {
        if(0 != strcmp(gFddpPnpName,fddpPnpName))
        {
            uStrSafeCopy(baseInfo.name,sizeof(baseInfo.name),fddpPnpName);
            nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
            fcmsPnpNameChangeSend(fddpPnpName);
            if(TRUE == kitEnbale)
            {
                uEventRaise("MQTT_CLINET_BASE_INFO_EVENT", &baseInfo, sizeof(pnpMqttBaseInfoChangeInfo_t));
            }
        }
    }

    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,location,sizeof(location));
    if(0 != strcmp(gLocation,location))
    {
        if(TRUE == fddpPnpEnable)
        {
            fcmsPnpFddpDisableHandle();
        }
        
        if(TRUE == pnpConferenceEnable)
        {
            conferenceFddpDisableHandle();
        }
        
        configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));

        if(TRUE == fddpPnpEnable)
        {
            fcmsPnpFddpEnableHandle();
        }

        if(TRUE == pnpConferenceEnable)
        {
            conferenceFddpEnableHandle();
        }
    }

    return;
}

void fcmsPnpFddpConfigPreHandle()
{
    gFddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,gFddpPnpName,sizeof(gFddpPnpName));
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
    return;
}

void pnpConferenceFddpConfigPostHandle()
{
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    bool_t kitEnbale = FALSE;
    bool_t pnpConferenceEnable = FALSE;
    char fddpPnpName[FCMS_PNP_NAME_LEN] = {0};
    char mac[MAC_LEN_MAX] = {0};

    pnpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,fddpPnpName,sizeof(fddpPnpName));
    if(pnpConferenceEnable != gFddpConferenceEnable)
    {
        if(TRUE == pnpConferenceEnable)
        {
            configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
            conferenceFddpEnableHandle();
        }
        else
        {
            conferenceFddpDisableHandle();
        }
    }

    return;
}

void pnpConferenceFddpConfigPreHandle()
{
    gFddpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,gFddpPnpName,sizeof(gFddpPnpName));
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
    return;
}

void fcmsPnpFddpRecvHandle(fddpDiscoveryInfo_t *discoveryInfo)
{
    fddpClientOption_t clientInfo = {0};
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    fddpDiscoveryInfo_t *listItem = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    ulist_t *deviceList = NULL;
    ulist_t *deviceConferenceList = NULL;
    fddpStatusCode_e retCode = -1;

    int PnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    int ConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);

    deviceList = uListInit(FALSE);
    if(NULL == deviceList)
    {
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return;
    }

    deviceConferenceList = uListInit(FALSE);
    if(NULL == deviceConferenceList)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return;
    }

    if(/*NULL == listItem->description || */NULL == discoveryInfo->deviceLocation || NULL == discoveryInfo->deviceName 
            || NULL == discoveryInfo->ip || NULL == discoveryInfo->mac/* || NULL == listItem->model */
            /*|| NULL == listItem->softwareVersion*/)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        uListUninit(deviceConferenceList);
        deviceConferenceList = NULL;

        return;
    }

    if (TRUE == PnpEnable && TRUE == discoveryInfo->autoDiscovery && 0 == strcmp(gLocation,discoveryInfo->deviceLocation))
    {
        if (TRUE == fcmsPnpDeviceSupportCheck(FCMS_PNP_TYPE, discoveryInfo->deviceType))
        {
            logDebug(gFddpLogName, "[%s][%d] mac = [%s] type = [%d] location = [%s]!\n", 
                        __FUNCTION__,__LINE__,discoveryInfo->mac,discoveryInfo->deviceType,discoveryInfo->deviceLocation);

            if(PNP_DEVICE_CLIENT_DOOR_PHONE == discoveryInfo->deviceType)
            {
                authInfo = fcmsPnpAuthGetHandle(discoveryInfo->mac);
            }

            fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));

            if(fcmsPnpInfo)
            {
                listItem = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if(listItem)
                {
                    listItem->description = uStrGetCopy(discoveryInfo->description);
                    listItem->deviceLocation = uStrGetCopy(discoveryInfo->deviceLocation);
                    listItem->deviceName = uStrGetCopy(discoveryInfo->deviceName);
                    listItem->deviceType = discoveryInfo->deviceType;
                    listItem->ip = uStrGetCopy(discoveryInfo->ip);
                    listItem->mac = uStrGetCopy(discoveryInfo->mac);
                    listItem->model = uStrGetCopy(discoveryInfo->model);
                    listItem->softwareVersion = uStrGetCopy(discoveryInfo->softwareVersion);
                }
                fcmsPnpInfo->response = listItem;
                fcmsPnpInfo->authInfo = authInfo;
                uListAppend(deviceList,(addr_t)fcmsPnpInfo);

                authInfo = NULL;
                fcmsPnpInfo = NULL;
            }
            else
            {
                if(authInfo)
                {
                    uFree(authInfo);
                    authInfo = NULL;
                }
                logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
            }

            fcmsPnpFddpMsgSend(deviceList);
        }
        else
        {
            uListUninit(deviceList);
            deviceList = NULL;
        }
    }

    if (TRUE == ConferenceEnable && TRUE == conferenceEnableGetHandle(discoveryInfo->mac) && 0 == strcmp(gLocation,discoveryInfo->deviceLocation))
    {
        if (TRUE == fcmsPnpDeviceSupportCheck(PNP_CONFERENCE_TYPE, discoveryInfo->deviceType))
        {
            logDebug(gFddpLogName, "[%s][%d] mac = [%s] type = [%d] location = [%s]!\n", 
                        __FUNCTION__,__LINE__,discoveryInfo->mac,discoveryInfo->deviceType,discoveryInfo->deviceLocation);

            if(PNP_DEVICE_CLIENT_DOOR_PHONE == discoveryInfo->deviceType)
            {
                authInfo = fcmsPnpAuthGetHandle(discoveryInfo->mac);
            }

            fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));
            if(fcmsPnpInfo)
            {
                listItem = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if(listItem)
                {
                    listItem->description = uStrGetCopy(discoveryInfo->description);
                    listItem->deviceLocation = uStrGetCopy(discoveryInfo->deviceLocation);
                    listItem->deviceName = uStrGetCopy(discoveryInfo->deviceName);
                    listItem->deviceType = discoveryInfo->deviceType;
                    listItem->ip = uStrGetCopy(discoveryInfo->ip);
                    listItem->mac = uStrGetCopy(discoveryInfo->mac);
                    listItem->model = uStrGetCopy(discoveryInfo->model);
                    listItem->softwareVersion = uStrGetCopy(discoveryInfo->softwareVersion);
                }
                fcmsPnpInfo->response = listItem;
                fcmsPnpInfo->authInfo = authInfo;
                uListAppend(deviceConferenceList,(addr_t)fcmsPnpInfo);

                authInfo = NULL;
                fcmsPnpInfo = NULL;
            }
            else
            {
                if(authInfo)
                {
                    uFree(authInfo);
                    authInfo = NULL;
                }
                logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
            }

            conferenceFddpMsgSend(deviceConferenceList);
        }
        else
        {
            uListUninit(deviceConferenceList);
            deviceConferenceList = NULL;
        }
    }
}

fddpServerResponseParam_t *fcmsPnpAuthInfoGet()
{
    fddpServerResponseParam_t *result = NULL;

    result = (fddpServerResponseParam_t *)uMalloc(sizeof(fddpServerResponseParam_t));
    if(NULL != result)
    {
        result->data = fcmsPnpAuthInfoCreate();
        if(NULL != result->data)
        {
            result->dataLen = strlen(result->data);
            result->statusCode = FDDP_STATUS_OK;
        }
        else
        {
            uFree(result);
            result = NULL;
        }
    }
    else
    {
        //do nothing
    }

    return result;
}

fddpServerResponseParam_t *pnpConferenceInfoGet()
{
    fddpServerResponseParam_t *result = NULL;

    result = (fddpServerResponseParam_t *)uMalloc(sizeof(fddpServerResponseParam_t));
    if(NULL != result)
    {
        result->data = conferenceInfoCreate();
        if(NULL != result->data)
        {
            result->dataLen = strlen(result->data);
            result->statusCode = FDDP_STATUS_OK;
        }
        else
        {
            uFree(result);
            result = NULL;
        }
    }
    else
    {
        //do nothing
    }

    return result;
}

fddpServerResponseParam_t *fcmsPnpNotifyHandle(fddpServerRequestParam_t *reqData)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    fddpServerResponseParam_t *result = NULL;

    char itemValue[128] = {0};
    int32_t ret = -1;

    root = cJSON_Parse(reqData->data);
    if(!root)
    {
        logError(gFddpLogName, "[%s][%d] data parse error!\n", __FUNCTION__,__LINE__);
        return result;
    }
    logDebug(gFddpLogName, "[%s][%d] src mac = [%s]!\n", __FUNCTION__,__LINE__,reqData->peerMac);
    if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_MSG))
    {
        if(0 == strcmp(FCMS_PNP_FDDP_KEY_NAME,item->valuestring))
        {
            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_VALUE_NAME_CHANGE))
            {
                fcmsPnpNameUpdateMsgSend(reqData->peerMac,item->valuestring);
            }
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_BASE_CHANGE,item->valuestring))
        {
            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_IP))
            {
                uStrSafeCopy(baseInfo.ip,sizeof(baseInfo.ip),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_USERNAME))
            {
                uStrSafeCopy(baseInfo.username,sizeof(baseInfo.username),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME))
            {
                uStrSafeCopy(baseInfo.doorUsername,sizeof(baseInfo.doorUsername),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD))
            {
                uStrSafeCopy(baseInfo.doorPassword,sizeof(baseInfo.doorPassword),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_PASSWORD))
            {
                uStrSafeCopy(baseInfo.password,sizeof(baseInfo.password),item->valuestring);
            }
            uStrSafeCopy(baseInfo.mac,sizeof(baseInfo.mac),reqData->peerMac);
            fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_PNP_DISABLE,item->valuestring))
        {
            fcmsPnpRecvPnpDisableMsgSend(reqData->peerMac, FCMS_PNP_TYPE);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_CONFERENCE_DISABLE,item->valuestring))
        {
            fcmsPnpRecvPnpDisableMsgSend(reqData->peerMac, PNP_CONFERENCE_TYPE);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_KIT_START,item->valuestring))
        {
            if(FALSE == gFdpsRun)
            {
                taskSpawn(FDPS_START_TASK_NAME, FDPS_START_TASK_PRIORITY, 0, FDPS_START_TASK_STACK_SIZE, (FUNCPTR)fdpsStartHandle, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
            }
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_AUTH_GET,item->valuestring))
        {
            result = fcmsPnpAuthInfoGet();
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_CONFERENCE_GET,item->valuestring))
        {
            result = pnpConferenceInfoGet();
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_DEVICENAME_SET,item->valuestring))
        {
            if(item = cJSON_GetObjectItem(root,"value"))
            {
                configItemValueGet(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME, itemValue);
                if (0 == strcmp(item->valuestring, itemValue))
                {
                    // do nothing
                }
                else
                {
                    configItemValueSet(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME, item->valuestring);
                    ret = configApply();
                }
            }
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        logError(gFddpLogName, "[%s][%d] get %s error!\n", __FUNCTION__,__LINE__,FCMS_PNP_FDDP_KEY_MSG);
    }

    cJSON_Delete(root);
    root = NULL;

    return result;
}

status_t fcmsPnpFddpAdapterInit()
{
    fddpCbSet_t fddpCb;
    bool_t fddpPnpEnable = FALSE;
    pnpConferenceFddpConfigCbRegistry_t fddpConferenceCb;

    memset(&fddpCb,0,sizeof(fddpCbSet_t));
    fddpCb.fddpConfigPreModifyCb = fcmsPnpFddpConfigPreHandle;
    fddpCb.fddpConfigPostModifyCb = fcmsPnpFddpConfigPostHandle;
    fddpCb.fddpServerRecvDiscoveryCb = fcmsPnpFddpRecvHandle;
    fddpCb.fddpServerRecvNotifyCb = fcmsPnpNotifyHandle;
    fddpCbSetRegister(&fddpCb);

    memset(&fddpConferenceCb,0,sizeof(pnpConferenceFddpConfigCbRegistry_t));
    fddpConferenceCb.onPnpConferenceFddpConfigPreHandle = pnpConferenceFddpConfigPreHandle;
    fddpConferenceCb.onPnpConferenceFddpConfigPostHandle = pnpConferenceFddpConfigPostHandle;
    fcmsPnpConferenceBindHandleCbRegistry(&fddpConferenceCb);

    gPnpDeviceType = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_TYPE);
    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    gFddpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);

    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));

    if(((FALSE == gFcmsEnable && TRUE == fddpPnpEnable) || (TRUE == gFddpConferenceEnable)))
    {
        scanDevice();
    }
    else
    {
        //do nothing
    }
    return OK;
}

status_t fcmsPnpFddpMoudleUninit()
{
    return OK;
}