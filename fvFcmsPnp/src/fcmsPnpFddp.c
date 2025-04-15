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

#define FCMS_PNP_FDPS_TIMES                 50
#define FCMS_PNP_FDPS_INTERVAL              60

#define FCMS_PNP_FDDP_KEY_MSG       "msg"
#define FCMS_PNP_FDDP_KEY_NAME      "name"
#define FCMS_PNP_FDDP_KEY_IP        "ip"
#define FCMS_PNP_FDDP_KEY_USERNAME  "username"
#define FCMS_PNP_FDDP_KEY_PASSWORD  "password"

#define FCMS_PNP_FDDP_VALUE_NAME_CHANGE   "name"
#define FCMS_PNP_FDDP_VALUE_BASE_CHANGE   "base"
#define FCMS_PNP_FDDP_VALUE_PNP_DISABLE   "pnpDisable"
#define FCMS_PNP_FDDP_VALUE_KIT_START     "kit"

STATIC char *gFddpLogName = "fcmsPnp.fddp";

STATIC bool_t gFcmsEnable = FALSE;
STATIC bool_t gFddpPnpEnable = FALSE;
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

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    response = uListInit(FALSE);
    if(NULL == response)
    {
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
        fddpClientSendNotify(&clientInfo,&reqData,response);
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
    return OK;
}

status_t fcmsPnpBaseChangeSend(char *ip,char *username,char *password)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d] ip [%s] user [%s] pwd [%s]!\n", __FUNCTION__,__LINE__,ip,username,password);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_BASE_CHANGE);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_IP,ip);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_USERNAME,username);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_PASSWORD,password);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),PNP_BROADCAST_FLAG);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = 0;
        fddpClientSendNotify(&clientInfo,&reqData,response);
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
    return OK;
}

status_t fcmsPnpFdpsStarSend(char *mac)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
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
        fddpClientSendNotify(&clientInfo,&reqData,response);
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
    return OK;
}

STATIC status_t fcmsPnpDisabelSend()
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientOption_t clientInfo = {0};

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d]!\n", __FUNCTION__,__LINE__);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_PNP_DISABLE);
    reqData.data = cJSON_PrintUnformatted(root);
    if(reqData.data)
    {
        reqData.dataLen = strlen(reqData.data);
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),PNP_BROADCAST_FLAG);
        clientInfo.ifName = nmDevNicFullNameGet();
        clientInfo.recvTimeout = 0;
        fddpClientSendNotify(&clientInfo,&reqData,response);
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
    fddpDiscoveryInfo_t *listItem = NULL;
    fddpClientGetAdminAccountResponse_t *auth = NULL;
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    fddpStatusCode_e retCode = -1;
    bool_t fddpPnpEnable = FALSE;
    int32_t times = 0;
    nmLinkProperties_t *lp = NULL;

    gPnpScanRun = TRUE;
    logDebug(gFddpLogName, "[%s][%d] start!\n", __FUNCTION__,__LINE__);
    deviceList = uListInit(FALSE);
    if(NULL == deviceList)
    {
        logError(gFddpLogName, "[%s][%d] error code = [%d]!\n", __FUNCTION__,__LINE__,retCode);
        gPnpScanRun = FALSE;
        return;
    }

    resultList = uListInit(FALSE);
    if(NULL == resultList)
    {
        logError(gFddpLogName, "[%s][%d] error code = [%d]!\n", __FUNCTION__,__LINE__,retCode);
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
        if(1 != listItem->autoDiscovery || TRUE == fcmsPnpInfoHaveCheck(deviceList,listItem->mac))
        {
            fddpDiscoveryInfoFree(listItem);
            continue;
        }

        if((gPnpDeviceType != listItem->deviceType) || (gPnpDeviceType == listItem->deviceType && gPnpDeviceType == PNP_PNP_DEVICE_CLIENT_H501X)
            && 0 == strcmp(gLocation,listItem->deviceLocation))
        {
            if(PNP_DEVICE_CLIENT_DOOR_PHONE == listItem->deviceType)
            {
                snprintf(clientInfo.dstMac,sizeof(clientInfo.dstMac),"%s",listItem->mac);
                clientInfo.recvTimeout = PNP_UNICAST_TIMEOUT;
                retCode = fddpClientSendGetAdminAccount(&clientInfo,&auth);
                if(FDDP_STATUS_OK != retCode)
                {
                    logError(gFddpLogName, "[%s][%d] error code = [%d]!\n", __FUNCTION__,__LINE__,retCode);
                }
            }

            fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));
            if(fcmsPnpInfo)
            {
                fcmsPnpInfo->response = listItem;
                fcmsPnpInfo->auth = auth;
                uListAppend(deviceList,(addr_t)fcmsPnpInfo);

                if(auth)
                {
                    if(auth->password)
                    {
                        auth->password = NULL;
                    }
                    if(auth->username)
                    {
                        auth->username = NULL;
                    }
                    auth = NULL;
                }
                fcmsPnpInfo = NULL;
            }
            else
            {
                fddpDiscoveryInfoFree(listItem);
                if(auth)
                {
                    fddpClientGetAdminAccountResponseFree(auth);
                }
                logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
            }
        }
        else
        {
            fddpDiscoveryInfoFree(listItem);
            continue;
        }
    }
    uListUninit(resultList);
    resultList = NULL;

    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    if(TRUE == fddpPnpEnable)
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
            if(fcmsPnpInfo->auth)
            {
                fddpClientGetAdminAccountResponseFree(fcmsPnpInfo->auth);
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
    logDebug(gFddpLogName, "[%s][%d] end!\n", __FUNCTION__,__LINE__);
    gPnpScanRun = FALSE;
	return;
}

STATIC status_t fcmsPnpFddpEnableHandle()
{
    if(TRUE != gFcmsEnable)
    {
        //起任务扫描fddp
        if(FALSE == gPnpScanRun)
        {
            taskSpawn(PNP_TASK_NAME, PNP_TASK_PRIORITY, 0, PNP_TASK_STACK_SIZE, (FUNCPTR)pnpScanHandle, FALSE, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        }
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
        fcmsPnpDisabelSend();
        fcmsPnpInfoClearMsgSend(FCMS_PNP_SOURCE_LOCAL);
    }
    else
    {
        logDebug(gFddpLogName, "[%s][%d] fcms enable!\n", __FUNCTION__,__LINE__);
        //do nothing
    }
    return OK;
}

void fcmsPnpFddpConfigPostHandle()
{
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    bool_t kitEnbale = FALSE;
    bool_t fddpPnpEnable = FALSE;
    char fddpPnpName[FCMS_PNP_NAME_LEN] = {0};
    char mac[MAC_LEN_MAX] = {0};
    char location[FDDP_DEVICE_LOCATION_LEN] = {0};

    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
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
    if(TRUE == kitEnbale || TRUE == fddpPnpEnable)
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
    if(0 != strcmp(gLocation,location) && TRUE == fddpPnpEnable)
    {
        fcmsPnpFddpDisableHandle();
        configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
        fcmsPnpFddpEnableHandle();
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

void fcmsPnpFddpRecvHandle(fddpDiscoveryInfo_t *discoveryInfo)
{
    fddpClientOption_t clientInfo = {0};
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    fddpDiscoveryInfo_t *listItem = NULL;
    fddpClientGetAdminAccountResponse_t *auth = NULL;
    ulist_t *deviceList = NULL;
    fddpStatusCode_e retCode = -1;

    deviceList = uListInit(FALSE);
    if(NULL == deviceList)
    {
        return;
    }

    if(/*NULL == listItem->description || */NULL == discoveryInfo->deviceLocation || NULL == discoveryInfo->deviceName 
            || NULL == discoveryInfo->ip || NULL == discoveryInfo->mac/* || NULL == listItem->model */
            /*|| NULL == listItem->softwareVersion*/)
    {
        uListUninit(deviceList);
        deviceList = NULL;
        return;
    }
    logDebug(gFddpLogName, "[%s][%d] mac = [%s] type = [%d] location = [%s]!\n", 
                        __FUNCTION__,__LINE__,discoveryInfo->mac,discoveryInfo->deviceType,discoveryInfo->deviceLocation);

    if(((gPnpDeviceType != discoveryInfo->deviceType) || (gPnpDeviceType == discoveryInfo->deviceType && gPnpDeviceType == PNP_PNP_DEVICE_CLIENT_H501X))
            && 0 == strcmp(gLocation,discoveryInfo->deviceLocation))
    {
        if(PNP_DEVICE_CLIENT_DOOR_PHONE == discoveryInfo->deviceType)
        {
            clientInfo.ifName = nmDevNicFullNameGet();
            snprintf(clientInfo.dstMac,sizeof(clientInfo.dstMac),"%s",discoveryInfo->mac);
            clientInfo.recvTimeout = PNP_UNICAST_TIMEOUT;
            retCode = fddpClientSendGetAdminAccount(&clientInfo,&auth);
            if(FDDP_STATUS_OK != retCode)
            {
                logError(gFddpLogName, "[%s][%d] error code = [%d]!\n", __FUNCTION__,__LINE__,retCode);
                uListUninit(deviceList);
                deviceList = NULL;
                return;
            }
        }
        else if(PNP_PNP_DEVICE_CLIENT_H501X == discoveryInfo->deviceType)
        {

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
            fcmsPnpInfo->auth = auth;
            uListAppend(deviceList,(addr_t)fcmsPnpInfo);

            if(auth)
            {
                if(auth->password)
                {
                    auth->password = NULL;
                }
                if(auth->username)
                {
                    auth->username = NULL;
                }
                auth = NULL;
            }
            fcmsPnpInfo = NULL;
        }
        else
        {
            if(auth)
            {
                fddpClientGetAdminAccountResponseFree(auth);
            }
            logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
        }
    }
    else
    {
        //do nothing
    }

    fcmsPnpFddpMsgSend(deviceList);
    return;
}

fddpServerResponseParam_t *fcmsPnpNotifyHandle(fddpServerRequestParam_t *reqData)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};

    root = cJSON_Parse(reqData->data);
    if(!root)
    {
        logError(gFddpLogName, "[%s][%d] data parse error!\n", __FUNCTION__,__LINE__);
        return NULL;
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

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_PASSWORD))
            {
                uStrSafeCopy(baseInfo.password,sizeof(baseInfo.password),item->valuestring);
            }
            uStrSafeCopy(baseInfo.mac,sizeof(baseInfo.mac),reqData->peerMac);
            fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_PNP_DISABLE,item->valuestring))
        {
            fcmsPnpRecvPnpDisableMsgSend(reqData->peerMac);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_KIT_START,item->valuestring))
        {
            if(FALSE == gFdpsRun)
            {
                taskSpawn(FDPS_START_TASK_NAME, FDPS_START_TASK_PRIORITY, 0, FDPS_START_TASK_STACK_SIZE, (FUNCPTR)fdpsStartHandle, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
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
    return NULL;
}

status_t fcmsPnpFddpAdapterInit()
{
    fddpCbSet_t fddpCb;
    bool_t fddpPnpEnable = FALSE;

    memset(&fddpCb,0,sizeof(fddpCbSet_t));
    fddpCb.fddpConfigPreModifyCb = fcmsPnpFddpConfigPreHandle;
    fddpCb.fddpConfigPostModifyCb = fcmsPnpFddpConfigPostHandle;
    fddpCb.fddpServerRecvDiscoveryCb = fcmsPnpFddpRecvHandle;
    fddpCb.fddpServerRecvNotifyCb = fcmsPnpNotifyHandle;
    fddpCbSetRegister(&fddpCb);

    gPnpDeviceType = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_TYPE);
    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
    if(FALSE == gFcmsEnable && TRUE == fddpPnpEnable && FALSE == gPnpScanRun)
    {
        taskSpawn(PNP_TASK_NAME, PNP_TASK_PRIORITY, 0, PNP_TASK_STACK_SIZE, (FUNCPTR)pnpScanHandle, FALSE, 0, 0, 0, 0, 0, 0, 0, 0, 0);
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