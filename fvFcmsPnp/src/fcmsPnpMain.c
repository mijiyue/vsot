#include "fcmsPnpMain.h"
#include "fcmsPnpApi.h"
#include "pfmEvent.h"
#include "osaTask.h"
#include "osaSem.h"
#include "osaMsg.h"
#include "uMem.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "logApi.h"
#include "uEvent.h"
#include "nmApi.h"
#include "fddpApi.h"

#include <stdlib.h>
#include <arpa/inet.h>


#define FCMS_PNP_TASK_NAME            "fcmsPnpTask"
#define FCMS_PNP_TASK_PRIORITY        104
#define FCMS_PNP_TASK_STACK_SIZE      4*1024
#define FCMS_PNP_MSG_NUM_MAX          32

STATIC char *gFcmsPnpLogName = "fcmsPnp.main";

STATIC MSG_Q_ID gFcmsPnpMsgQ = NULL;
STATIC char gRtspUsername[FCMS_PNP_USERNAME_LEN] = {0};
STATIC char gRtspPassword[FCMS_PNP_PASSWORD_LEN] = {0};
STATIC char gDoorUsername[FCMS_PNP_USERNAME_LEN] = {0};
STATIC char gDoorPassword[FCMS_PNP_PASSWORD_LEN] = {0};
STATIC bool_t gFcmsPnpInitStatus = FALSE;
STATIC pnpMqttCallMode_e gCallMode = PNP_MQTT_CALL_MODE_LOCAL;
STATIC fcmsPnpBindHandleCbRegistry_t gfcmsPnpBindHandle = {.onFcmsPnpContactHandleCb = NULL,
                                                            .onFcmsPnpOpenDoorHandleCb = NULL,
                                                            .onFcmsPnpConferenceHandleCb = NULL,
                                                            .onFcmsPnpRtspHandleCb = NULL
                                                        };

STATIC fcmsPnpDialCallType_e gDialCallType = FCMS_PNP_DIAL_CALL_NOROMAL;
STATIC bool_t gFcmsPnpCallTypeControl = TRUE;

STATIC status_t fcmsPnpMsgSend(fcmsPnpMsgInfo_t *msg);

STATIC const char *fcmsPnpEventToString(fcmsPnpMsgEvent_e event)
{
    switch(event)
    {
        case FCMS_PNP_CLOUD_DEVICE_MANAGE_EVENT:     	return "cloud device mange";
		case FCMS_PNP_CALL_GROUP_EVENT:  	            return "cloud group call";
        case FCMS_PNP_FDDP_DEVICE_MANAGE_EVENT:  	    return "fddp device mange";
        case FCMS_PNP_BASE_INFO_UPDATE_EVENT:  	        return "base info update";
        case FCMS_PNP_CALL_MODE_SET_EVENT:  	        return "call mode set";
        case FCMS_PNP_CLEAR_EVENT:  	                return "info clear";
        case FCMS_PNP_RECV_PNP_DISABLE_EVENT:  	        return "recv pnp disable";
        default:									    return "invalid event";
    }
}

status_t fcmsPnpBindHandleCbRegistry(fcmsPnpBindHandleCbRegistry_t *infoHandle)
{
    if(NULL == infoHandle)
    {
        logError(gFcmsPnpLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(&gfcmsPnpBindHandle,infoHandle,sizeof(fcmsPnpBindHandleCbRegistry_t));
    return OK;
}

status_t fcmsPnpCallModeSet(pnpMqttCallMode_e mode)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_CALL_MODE_SET_EVENT;
    msg.data.callMode = (fcmsPnpCallModeInfo_t *)uMalloc(sizeof(fcmsPnpCallModeInfo_t));
    if(!msg.data.callMode)
    {
        logError(gFcmsPnpLogName, "%s uMalloc error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.data.callMode->mode = mode;
    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.data.callMode);
        msg.data.callMode = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

/**
 * @brief 释放云下发的设备管理list
 */
STATIC status_t fcmsPnpCloudListFree(ulist_t *infoList)
{
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    pnpMqttDeviceManagerInfo_t *deviceManageInfo = NULL;

    while(NULL != (deviceManageInfo = (pnpMqttDeviceManagerInfo_t *)uListRemove(infoList,0)))//遍历链表
    {
        while(NULL != (groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(deviceManageInfo->groupMemberList,0)))
        {
            uFree(groupMemberInfo);
            groupMemberInfo = NULL;
        }
        uListUninit(deviceManageInfo->groupMemberList);
        deviceManageInfo->groupMemberList = NULL;

        uFree(deviceManageInfo);
        deviceManageInfo = NULL;
    }
    uListUninit(infoList);
    infoList = NULL;
    return OK;
}

status_t fcmsPnpCloudMsgSend(ulist_t *infoList,pnpMqttListAction_e action)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    if(NULL == infoList)
    {
        logError(gFcmsPnpLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_CLOUD_DEVICE_MANAGE_EVENT;
    msg.data.deviceManage = (fcmsPnpDeviceManageInfo_t *)uMalloc(sizeof(fcmsPnpDeviceManageInfo_t));
    if(!msg.data.deviceManage)
    {
        fcmsPnpCloudListFree(infoList);
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }

    msg.data.deviceManage->action = action;
    msg.data.deviceManage->deviceManageList = infoList;

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        fcmsPnpCloudListFree(infoList);
        uFree(msg.data.deviceManage);
        msg.data.deviceManage = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

/**
 * @brief 释放云下发的拨号规则list
 */
STATIC status_t fcmsPnpGroupCallListFree(ulist_t *infoList)
{
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    pnpMqttGroupModifyInfo_t *modifyInfo = NULL;
    pnpMqttGroupCallInfo_t *groupCallInfo = NULL;

    while(NULL != (groupCallInfo = (pnpMqttGroupCallInfo_t *)uListRemove(infoList,0)))//遍历链表
    {
        while (NULL != (groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(groupCallInfo->groupMemberList,0)))
        {
            uFree(groupMemberInfo);
            groupMemberInfo = NULL;
        }
        uListUninit(groupCallInfo->groupMemberList);
        groupCallInfo->groupMemberList = NULL;

        while (NULL != (modifyInfo = (pnpMqttGroupModifyInfo_t *)uListRemove(groupCallInfo->groupModifyList,0)))
        {
            uFree(modifyInfo);
            modifyInfo = NULL;
        }
        uListUninit(groupCallInfo->groupModifyList);
        groupCallInfo->groupModifyList = NULL;

        uFree(groupCallInfo);
        groupCallInfo = NULL;
    }
    uListUninit(infoList);
    infoList = NULL;
    return OK;
}

status_t fcmsPnpCallGroupMsgSend(ulist_t *infoList,pnpMqttListAction_e action)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    if(NULL == infoList)
    {
        logError(gFcmsPnpLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_CALL_GROUP_EVENT;
    msg.data.groupCall = (fcmsPnpGroupCallInfo_t *)uMalloc(sizeof(fcmsPnpGroupCallInfo_t));
    if(!msg.data.groupCall)
    {
        fcmsPnpGroupCallListFree(infoList);
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }

    msg.data.groupCall->action = action;
    msg.data.groupCall->groupCallList = infoList;
    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        fcmsPnpGroupCallListFree(infoList);
        uFree(msg.data.groupCall);
        msg.data.groupCall = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

/**
 * @brief 释放即插即用list
 */
STATIC status_t fcmsPnpFddpListFree(ulist_t *infoList)
{
    fcmsPnpFddpInfo_t *itemInfo = NULL;

    while(NULL != (itemInfo = (fcmsPnpFddpInfo_t *)uListRemove(infoList,0)))//遍历链表
    {
        if(itemInfo->response)
        {
            fddpDiscoveryInfoFree(itemInfo->response);
        }
        else
        {
           //do nothing 
        }

        if(itemInfo->authInfo)
        {
            uFree(itemInfo->authInfo);
            itemInfo->authInfo = NULL;
        }
        else
        {
            //do nothing
        }
        uFree(itemInfo);
        itemInfo = NULL;
    }
    uListUninit(infoList);
    infoList = NULL;
    return OK;
}

status_t fcmsPnpFddpMsgSend(ulist_t *fddpList)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_FDDP_DEVICE_MANAGE_EVENT;

    msg.data.fddpList = fddpList;
    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        fcmsPnpFddpListFree(fddpList);
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t fcmsPnpBaseInfoUpdateMsgSend(pnpMqttBaseInfoChangeInfo_t *baseInfo)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    if(NULL == baseInfo)
    {
        logError(gFcmsPnpLogName, "%s baseInfo is NULL!\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_BASE_INFO_UPDATE_EVENT;
    msg.data.updateInfo = (fcmsPnpBaseInfoUpdateInfo_t *)uMalloc(sizeof(fcmsPnpBaseInfoUpdateInfo_t));
    if(!msg.data.updateInfo)
    {
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    uStrSafeCopy(msg.data.updateInfo->ip,sizeof(msg.data.updateInfo->ip),baseInfo->ip);
    uStrSafeCopy(msg.data.updateInfo->mac,sizeof(msg.data.updateInfo->mac),baseInfo->mac);
    uStrSafeCopy(msg.data.updateInfo->username,sizeof(msg.data.updateInfo->username),baseInfo->username);
    uStrSafeCopy(msg.data.updateInfo->password,sizeof(msg.data.updateInfo->password),baseInfo->password);
    uStrSafeCopy(msg.data.updateInfo->name,sizeof(msg.data.updateInfo->name),baseInfo->name);
    uStrSafeCopy(msg.data.updateInfo->doorUsername,sizeof(msg.data.updateInfo->doorUsername),baseInfo->doorUsername);
    uStrSafeCopy(msg.data.updateInfo->doorPassword,sizeof(msg.data.updateInfo->doorPassword),baseInfo->doorPassword);

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.data.updateInfo);
        msg.data.updateInfo = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t fcmsPnpNameUpdateMsgSend(char *mac,char *name)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    if(NULL == mac || NULL == name)
    {
        logError(gFcmsPnpLogName, "%s param is NULL!\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_BASE_INFO_UPDATE_EVENT;
    msg.data.updateInfo = (fcmsPnpBaseInfoUpdateInfo_t *)uMalloc(sizeof(fcmsPnpBaseInfoUpdateInfo_t));
    if(!msg.data.updateInfo)
    {
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    uStrSafeCopy(msg.data.updateInfo->mac,sizeof(msg.data.updateInfo->mac),mac);
    uStrSafeCopy(msg.data.updateInfo->name,sizeof(msg.data.updateInfo->name),name);

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.data.updateInfo);
        msg.data.updateInfo = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t fcmsPnpInfoClearMsgSend(fcmsPnpSource_e source)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_CLEAR_EVENT;
    msg.data.clearInfo = (fcmsPnpClearInfo_t *)uMalloc(sizeof(fcmsPnpClearInfo_t));
    if (! msg.data.clearInfo)
    {
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.data.clearInfo->source = source;

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.data.clearInfo);
        msg.data.clearInfo = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t fcmsPnpRecvPnpDisableMsgSend(char *mac)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    if(NULL == mac)
    {
        logError(gFcmsPnpLogName, "%s param is NULL!\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_RECV_PNP_DISABLE_EVENT;
    msg.data.disableInfo = (fcmsPnpRecvPnpDisableInfo_t *)uMalloc(sizeof(fcmsPnpRecvPnpDisableInfo_t));
    if(!msg.data.disableInfo)
    {
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    uStrSafeCopy(msg.data.disableInfo->mac,sizeof(msg.data.disableInfo->mac),mac);

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.data.disableInfo);
        msg.data.disableInfo = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

/**
 * @brief 解析存储位置
 */
STATIC status_t fcmsPnpLocationParse(char *startPtr,char *locationStr,char *location,int32_t len)
{
    char *delimiterPtr = strstr(startPtr, ";");
    if (!delimiterPtr) return ERROR;

    char *prefixEnd = startPtr + strlen(locationStr);
    if (*prefixEnd == ':') 
    {
        prefixEnd++;
    }
    int contentLen = delimiterPtr - prefixEnd;
    if (contentLen > 0) 
    {
        uStrnSafeCopy(location, len, prefixEnd, contentLen);
    } 
    return OK;
}

/**
 * @brief 根据呼叫模式决定获取ip还是sip
 */
STATIC status_t fcmsPnpBindCallInfoGet(fcmsPnpBindInfo_t *bindInfo,fcmsPnpDbInfo_t *dbInfo)
{
    if(PNP_MQTT_CALL_MODE_CLOUD == gCallMode)
    {
        uStrSafeCopy(bindInfo->newInfo,sizeof(bindInfo->newInfo),dbInfo->sip);
    }
    else
    {
        uStrSafeCopy(bindInfo->newInfo,sizeof(bindInfo->newInfo),dbInfo->ip);
    }
    return OK;
}

/**
 * @brief 设备管理添加设备处理
 */
STATIC status_t fcmsPnpDeviceAddProcess(ulist_t *deviceManageList)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    pnpMqttDeviceManagerInfo_t *deviceManageInfo = NULL;
    status_t ret = ERROR;
    int32_t id = 0;
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();

    while(NULL != (deviceManageInfo = (pnpMqttDeviceManagerInfo_t *)uListRemove(deviceManageList,0)))//遍历链表
    {
        if(PNP_DEVICE_CLIENT_DOOR_PHONE == deviceType)
        {
            while(NULL != uListGet(deviceManageInfo->groupMemberList,0))
            {
                groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(deviceManageInfo->groupMemberList,0);
                id = fcmsPnpGetIdByMac(groupMemberInfo->mac);
                if(0 < id)
                {
                    uStrSafeCopy(baseInfo.ip,sizeof(baseInfo.ip),groupMemberInfo->ip);
                    uStrSafeCopy(baseInfo.mac,sizeof(baseInfo.mac),groupMemberInfo->mac);
                    fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
                    memset(&baseInfo,0,sizeof(pnpMqttBaseInfoChangeInfo_t));
                }
                else
                {   
                    uStrSafeCopy(dbInfo.mac,sizeof(dbInfo.mac),groupMemberInfo->mac);
                    uStrSafeCopy(dbInfo.sip,sizeof(dbInfo.sip),groupMemberInfo->sipNumber);
                    uStrSafeCopy(dbInfo.ip,sizeof(dbInfo.ip),groupMemberInfo->ip);
                    dbInfo.deviceType = groupMemberInfo->type;
                    dbInfo.callMode = gCallMode;
                    dbInfo.source = FCMS_PNP_SOURCE_CLOUD;
                    fcmsPnpInfoAdd(&dbInfo);
                    if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
                    {
                        fcmsPnpBindCallInfoGet(&bindInfo,&dbInfo);
                        uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),deviceManageInfo->name);
                        gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_SET,&bindInfo);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                        memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
                    }
                }
                
                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
                fcmsPnpInfoSetById(dbInfo.id,&dbInfo);
                memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
            }
            uListUninit(deviceManageInfo->groupMemberList);
            deviceManageInfo->groupMemberList = NULL;
        }
        else if(PNP_DEVICE_CLIENT_INDOORS == deviceType)
        {   
            id = fcmsPnpGetIdByMac(deviceManageInfo->mac);
            if(0 < id)
            {
                uStrSafeCopy(baseInfo.ip,sizeof(baseInfo.ip),deviceManageInfo->ip);
                uStrSafeCopy(baseInfo.mac,sizeof(baseInfo.mac),deviceManageInfo->mac);
                uStrSafeCopy(baseInfo.username,sizeof(baseInfo.username),deviceManageInfo->username);
                uStrSafeCopy(baseInfo.password,sizeof(baseInfo.password),deviceManageInfo->password);
                uStrSafeCopy(baseInfo.doorUsername,sizeof(baseInfo.doorUsername),deviceManageInfo->doorUsername);
                uStrSafeCopy(baseInfo.doorPassword,sizeof(baseInfo.doorPassword),deviceManageInfo->doorPassword);
                uStrSafeCopy(baseInfo.name,sizeof(baseInfo.name),deviceManageInfo->name);
                fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
                memset(&baseInfo,0,sizeof(pnpMqttBaseInfoChangeInfo_t));
            }
            else
            {
                uStrSafeCopy(dbInfo.deviceName,sizeof(dbInfo.deviceName),deviceManageInfo->name);
                uStrSafeCopy(dbInfo.mac,sizeof(dbInfo.mac),deviceManageInfo->mac);
                uStrSafeCopy(dbInfo.sip,sizeof(dbInfo.sip),deviceManageInfo->sipNumber);
                uStrSafeCopy(dbInfo.ip,sizeof(dbInfo.ip),deviceManageInfo->ip);
                uStrSafeCopy(dbInfo.username,sizeof(dbInfo.username),deviceManageInfo->username);
                uStrSafeCopy(dbInfo.password,sizeof(dbInfo.password),deviceManageInfo->password);
                uStrSafeCopy(dbInfo.doorUsername,sizeof(dbInfo.doorUsername),deviceManageInfo->doorUsername);
                uStrSafeCopy(dbInfo.doorPassword,sizeof(dbInfo.doorPassword),deviceManageInfo->doorPassword);
                dbInfo.callMode = gCallMode;
                dbInfo.source = FCMS_PNP_SOURCE_CLOUD;
                dbInfo.deviceType = deviceManageInfo->type;
                fcmsPnpInfoAdd(&dbInfo);

                if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
                {
                    fcmsPnpBindCallInfoGet(&bindInfo,&dbInfo);
                    uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),deviceManageInfo->name);
                    bindInfo.deviceType = deviceManageInfo->type;
                    bindInfo.appType = deviceManageInfo->appType;
                    gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_SET,&bindInfo);
                    uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                    uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                    memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
                }

                if(0 != strlen(dbInfo.ip) && 0 != strlen(dbInfo.username) && 0 != strlen(dbInfo.password))
                {
                    if(gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
                    {
                        snprintf(bindInfo.newInfo, sizeof(bindInfo.newInfo),"rtsp://%s:%s@%s/h264/stream.live0",dbInfo.username,dbInfo.password,dbInfo.ip);
                        uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),deviceManageInfo->name);
                        gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_SET,&bindInfo);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                    }
                }

                if(0 != strlen(dbInfo.ip) && 0 != strlen(dbInfo.doorUsername) && 0 != strlen(dbInfo.doorPassword))
                {
                    if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
                    {
                        snprintf(bindInfo.newInfo,sizeof(bindInfo.newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",
                                                                                dbInfo.doorUsername,dbInfo.doorPassword,dbInfo.ip);
                        uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),deviceManageInfo->name);
                        gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_SET,&bindInfo);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                        memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
                    }
                }
                fcmsPnpInfoSetById(dbInfo.id,&dbInfo);
                memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
            }
        }
        else if(PNP_PNP_DEVICE_CLIENT_H501X == deviceType)
        {
            while(NULL != uListGet(deviceManageInfo->groupMemberList,0))
            {
                groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(deviceManageInfo->groupMemberList,0);
                id = fcmsPnpGetIdByMac(groupMemberInfo->mac);
                if(0 < id)
                {
                    uStrSafeCopy(baseInfo.ip,sizeof(baseInfo.ip),groupMemberInfo->ip);
                    uStrSafeCopy(baseInfo.mac,sizeof(baseInfo.mac),groupMemberInfo->mac);
                    fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
                    memset(&baseInfo,0,sizeof(pnpMqttBaseInfoChangeInfo_t));
                }
                else
                {
                    uStrSafeCopy(dbInfo.mac,sizeof(dbInfo.mac),groupMemberInfo->mac);
                    uStrSafeCopy(dbInfo.sip,sizeof(dbInfo.sip),groupMemberInfo->sipNumber);
                    uStrSafeCopy(dbInfo.ip,sizeof(dbInfo.ip),groupMemberInfo->ip);
                    dbInfo.callMode = gCallMode;
                    dbInfo.source = FCMS_PNP_SOURCE_CLOUD;
                    fcmsPnpInfoAdd(&dbInfo);
                    if(gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb)
                    {
                        fcmsPnpBindCallInfoGet(&bindInfo,&dbInfo);
                        bindInfo.deviceType = deviceManageInfo->type;
                        uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),deviceManageInfo->name);
                        gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_SET,&bindInfo);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                        uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                        memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
                    }
                }
                
                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
                fcmsPnpInfoSetById(dbInfo.id,&dbInfo);
                memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
            }
            uListUninit(deviceManageInfo->groupMemberList);
            deviceManageInfo->groupMemberList = NULL;
        }
        else
        {
            //do nothing
        }
        if(deviceManageInfo->groupMemberList)
        {
            while(NULL != (groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(deviceManageInfo->groupMemberList,0)))
            {
                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
            }
            uListUninit(deviceManageInfo->groupMemberList);
            deviceManageInfo->groupMemberList = NULL;
        }
        uFree(deviceManageInfo);
        deviceManageInfo = NULL;
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uListUninit(deviceManageList);
    deviceManageList = NULL;

    return OK;
}

/**
 * @brief 设备管理修改设备处理
 */
STATIC status_t fcmsPnpDeviceModifyProcess(ulist_t *deviceManageList)
{
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    pnpMqttDeviceManagerInfo_t *deviceManageInfo = NULL;

    while(NULL != uListGet(deviceManageList,0))//遍历链表
    {
        deviceManageInfo = (pnpMqttDeviceManagerInfo_t *)uListRemove(deviceManageList,0);
        while(NULL != uListGet(deviceManageInfo->groupMemberList,0))
        {
            groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(deviceManageInfo->groupMemberList,0);
            uFree(groupMemberInfo);
            groupMemberInfo = NULL;
        }
        uListUninit(deviceManageInfo->groupMemberList);
        deviceManageInfo->groupMemberList = NULL;

        uFree(deviceManageInfo);
        deviceManageInfo = NULL;
    }
    uListUninit(deviceManageList);
    deviceManageList = NULL;
    return OK;
}

/**
 * @brief 设备管理删除设备详细处理
 */
STATIC status_t fcmsPnpDeviceManageDelProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBindInfo_t *bindInfo,fcmsPnpSource_e source)
{
    char *locationPtr = NULL;
    status_t ret = ERROR;

    if(FCMS_PNP_SOURCE_CLOUD == source)
    {
        fcmsPnpBindCallInfoGet(bindInfo,dbInfo);
    }
    else
    {
        uStrSafeCopy(bindInfo->newInfo,sizeof(bindInfo->newInfo),dbInfo->ip);
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_CONTACTS)))
    {
        memset(bindInfo->location,0,sizeof(bindInfo->location));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_CONTACTS,bindInfo->location,sizeof(bindInfo->location));
        if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_DEL,bindInfo);
        }
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DSS_CALL)))
    {
        memset(bindInfo->location,0,sizeof(bindInfo->location));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DSS_CALL,bindInfo->location,sizeof(bindInfo->location));
        if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_DEL,bindInfo);   
        }

        if(gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_DEL,bindInfo);
        }
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_RTSP)))
    {
        memset(bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_RTSP,bindInfo->location,sizeof(bindInfo->location));
        snprintf(bindInfo->newInfo, sizeof(bindInfo->newInfo),"rtsp://%s:%s@%s/h264/stream.live0",dbInfo->username,dbInfo->password,dbInfo->ip);
        if(gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_DEL,bindInfo);
        }
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DOOR)))
    {
        memset(bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DOOR,bindInfo->location,sizeof(bindInfo->location));
        snprintf(bindInfo->newInfo,sizeof(bindInfo->newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",dbInfo->doorUsername,dbInfo->doorPassword,dbInfo->ip);
        if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_DEL,bindInfo);
        }
    }
    else
    {
        //do nothing
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    return OK;
}

/**
 * @brief 设备管理删除设备处理
 */
STATIC status_t fcmsPnpDeviceDelProcess(ulist_t *deviceManageList)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    pnpMqttDeviceManagerInfo_t *deviceManageInfo = NULL;
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();

    while(NULL != (deviceManageInfo = (pnpMqttDeviceManagerInfo_t *)uListRemove(deviceManageList,0)))//遍历链表
    {
        if(PNP_DEVICE_CLIENT_DOOR_PHONE == deviceType)
        {
            while(NULL != (groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(deviceManageInfo->groupMemberList,0)))
            {
                fcmsPnpInfoGetByMac(groupMemberInfo->mac,&dbInfo);
                fcmsPnpDeviceManageDelProcess(&dbInfo,&bindInfo,FCMS_PNP_SOURCE_CLOUD);
                fcmsPnpInfoDelById(dbInfo.id);
                memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
                memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
            }
            uListUninit(deviceManageInfo->groupMemberList);
            deviceManageInfo->groupMemberList = NULL;
        }
        else if(PNP_DEVICE_CLIENT_INDOORS == deviceType)
        {
            fcmsPnpInfoGetByMac(deviceManageInfo->mac,&dbInfo);
            fcmsPnpDeviceManageDelProcess(&dbInfo,&bindInfo,FCMS_PNP_SOURCE_CLOUD);
            fcmsPnpInfoDelById(dbInfo.id);
            memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
            memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        }
        else
        {
            //do nothing
        }

        if(deviceManageInfo->groupMemberList)
        {
            while(NULL != (groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(deviceManageInfo->groupMemberList,0)))
            {
                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
            }
            uListUninit(deviceManageInfo->groupMemberList);
            deviceManageInfo->groupMemberList = NULL;
        }

        uFree(deviceManageInfo);
        deviceManageInfo = NULL;
    }
    uListUninit(deviceManageList);
    deviceManageList = NULL;

    return OK;
}

/**
 * @brief 主任务事件处理－云端下发设备管理数据处理
 */
STATIC status_t fcmsPnpCloudDeviceManageHandle(fcmsPnpDeviceManageInfo_t *deviceManage)
{
    if(PNP_MQTT_LIST_SET == deviceManage->action)
    {
        fcmsPnpDeviceAddProcess(deviceManage->deviceManageList);
    }
    else if(PNP_MQTT_LIST_DEL == deviceManage->action)
    {
        fcmsPnpDeviceDelProcess(deviceManage->deviceManageList);
    }
    else if(PNP_MQTT_LIST_MODIFY == deviceManage->action)
    {
        fcmsPnpDeviceModifyProcess(deviceManage->deviceManageList);
    }
    else
    {
        logError(gFcmsPnpLogName, "%s unknown action = [%d]", __FUNCTION__,deviceManage->action);
    }
    return OK;
}

/**
 * @brief dial plan添加
 */
STATIC status_t fcmsPnpGroupAddProcess(ulist_t *groupCallList)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    pnpMqttGroupModifyInfo_t *modifyInfo = NULL;
    pnpMqttGroupCallInfo_t *groupCallInfo = NULL;
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    int32_t index = 0;
    int32_t i = 0;
    int32_t configSize = 0;
    int32_t ret = -1;
    int32_t id = 0;
    char itemName[NAME_LEN_MAX] = {0};
    char number[URL_LEN_MAX] = {0};
    char value[NAME_LEN_MAX] = {0};

    while(NULL != uListGet(groupCallList,0))
    {
        groupCallInfo = (pnpMqttGroupCallInfo_t *)uListRemove(groupCallList,0);
        index = 0;
        configSize = configGroupTotalNumberGet(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
        for(i = 1; i <= configSize;i++)
        {
            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_NUMBER);
            configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
            if(0 == strcmp(groupCallInfo->groupCallNumber,value))
            {
                index = i;
                break;
            }
        }

        if(0 == index)
        {
            index = configGroupAdd(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
            if(1 > index)
            {
                logWarn(gFcmsPnpLogName, "%s index error [%d] !", __FUNCTION__,index);
            }

            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,index,CONFIG_CFM_DIALPLAN_NAME);
            ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, groupCallInfo->groupCallNumber);
            if(ret)
            {
                logWarn(gFcmsPnpLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
            }

            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,index,CONFIG_CFM_DIALPLAN_NUMBER);
            ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, groupCallInfo->groupCallNumber);
            if(ret)
            {
                logWarn(gFcmsPnpLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
            }

            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,index,CONFIG_CFM_DIALPLAN_LINE);
            ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, "1");
            if(ret)
            {
                logWarn(gFcmsPnpLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
            }
        }
        else
        {
            //do nothing
        }
        
        if(PNP_MQTT_CALL_MODE_CLOUD == gCallMode)
        {
            while(NULL != uListGet(groupCallInfo->groupMemberList,0))
            {
                groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(groupCallInfo->groupMemberList,0);
                if(0 == strlen(number))
                {
                    uStrSafeCat(number,sizeof(number),"=");
                }
                else
                {
                    uStrSafeCat(number,sizeof(number),"|");
                }
                uStrSafeCat(number,sizeof(number),groupMemberInfo->sipNumber);

                uStrSafeCopy(dbInfo.mac,sizeof(dbInfo.mac),groupMemberInfo->mac);
                uStrSafeCopy(dbInfo.sip,sizeof(dbInfo.sip),groupMemberInfo->sipNumber);
                uStrSafeCopy(dbInfo.ip,sizeof(dbInfo.ip),groupMemberInfo->ip);
                snprintf(dbInfo.location,sizeof(dbInfo.location),"%s%s;",FCMS_PNP_LOCALTION_GROUP_CALL,groupCallInfo->groupCallNumber);
                dbInfo.callMode = PNP_MQTT_CALL_MODE_CLOUD;
                dbInfo.source = FCMS_PNP_SOURCE_CLOUD;
                id = fcmsPnpGetIdByMac(groupMemberInfo->mac);
                if(0 >= id)
                {
                    fcmsPnpInfoAdd(&dbInfo);
                }
                else
                {
                    fcmsPnpInfoSetById(id,&dbInfo);
                }
                memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
            }
        }
        else
        {
            while(NULL != uListGet(groupCallInfo->groupMemberList,0))
            {
                groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(groupCallInfo->groupMemberList,0);
                if(0 != strlen(number))
                {
                    uStrSafeCat(number,sizeof(number),"|");
                }
                else
                {
                    uStrSafeCat(number,sizeof(number),"=");
                }

                uStrSafeCat(number,sizeof(number),groupMemberInfo->ip);

                uStrSafeCopy(dbInfo.mac,sizeof(dbInfo.mac),groupMemberInfo->mac);
                uStrSafeCopy(dbInfo.sip,sizeof(dbInfo.sip),groupMemberInfo->sipNumber);
                uStrSafeCopy(dbInfo.ip,sizeof(dbInfo.ip),groupMemberInfo->ip);
                snprintf(dbInfo.location,sizeof(dbInfo.location),"%s%s;",FCMS_PNP_LOCALTION_GROUP_CALL,groupCallInfo->groupCallNumber);
                dbInfo.callMode = PNP_MQTT_CALL_MODE_LOCAL;
                dbInfo.source = FCMS_PNP_SOURCE_CLOUD;
                id = fcmsPnpGetIdByMac(groupMemberInfo->mac);
                if(0 >= id)
                {
                    fcmsPnpInfoAdd(&dbInfo);
                }
                else
                {
                    fcmsPnpInfoSetById(id,&dbInfo);
                }
                memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));

                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
            }
        }
        uListUninit(groupCallInfo->groupMemberList);
        groupCallInfo->groupMemberList = NULL;

        while (NULL != uListGet(groupCallInfo->groupModifyList,0))
        {
            modifyInfo = (pnpMqttGroupModifyInfo_t *)uListRemove(groupCallInfo->groupModifyList,0);
            uFree(modifyInfo);
            modifyInfo = NULL;
        }
        uListUninit(groupCallInfo->groupModifyList);
        groupCallInfo->groupModifyList = NULL;

        snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,index,CONFIG_CFM_DIALPLAN_ALIAS);
        ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, number);
        if(ret)
        {
            logWarn(gFcmsPnpLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
        }
        memset(number,0,sizeof(number));
        ret = configApply();
        if(ret)
        {
            logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
        }
        
        uFree(groupCallInfo);
        groupCallInfo = NULL;
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uListUninit(groupCallList);
    groupCallList = NULL;
    return OK;
}

/**
 * @brief dial plan删除
 */
STATIC status_t fcmsPnpGroupDelProcess(ulist_t *groupCallList)
{
    pnpMqttGroupModifyInfo_t *modifyInfo = NULL;
    pnpMqttGroupCallInfo_t *groupCallInfo = NULL;
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    int32_t i = 0;
    int32_t ret = 0;
    int32_t configSize = 0;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    while(NULL != uListGet(groupCallList,0))
    {
        groupCallInfo = (pnpMqttGroupCallInfo_t *)uListRemove(groupCallList,0);
        configSize = configGroupTotalNumberGet(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
        for(i = 1; i <= configSize;i++)
        {
            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_NUMBER);
            configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
            if(0 == strcmp(groupCallInfo->groupCallNumber,value))
            {
                configGroupDelete(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST,i);
                ret = configApply();
                if(ret)
                {
                    logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
                }
                break;
            }
        }

        while (NULL != uListGet(groupCallInfo->groupMemberList,0))
        {
            groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(groupCallInfo->groupMemberList,0);
            uFree(groupMemberInfo);
            groupMemberInfo = NULL;
        }
        uListUninit(groupCallInfo->groupMemberList);
        groupCallInfo->groupMemberList = NULL;

        while (NULL != uListGet(groupCallInfo->groupModifyList,0))
        {
            modifyInfo = (pnpMqttGroupModifyInfo_t *)uListRemove(groupCallInfo->groupModifyList,0);
            uFree(modifyInfo);
            modifyInfo = NULL;
        }
        uListUninit(groupCallInfo->groupModifyList);
        groupCallInfo->groupModifyList = NULL;

        fcmsPnpInfoDeleteByGroupCallNumber(groupCallInfo->groupCallNumber);
        uFree(groupCallInfo);
        groupCallInfo = NULL;
    }

    ret = configApplySave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configApplySave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uListUninit(groupCallList);
    groupCallList = NULL;
    return OK;
}

/**
 * @brief dial plan修改
 */
STATIC status_t fcmsPnpGroupModifyProcess(ulist_t *groupCallList)
{
    pnpMqttGroupModifyInfo_t *modifyInfo = NULL;
    pnpMqttGroupCallInfo_t *groupCallInfo = NULL;
    pnpMqttGroupMemberInfo_t *groupMemberInfo = NULL;
    int32_t i = 0;
    int32_t id = 0;
    int32_t ret = 0;
    int32_t index = 0;
    int32_t configSize = 0;
    char number[URL_LEN_MAX] = {0};
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    while(NULL != uListGet(groupCallList,0))
    {
        groupCallInfo = (pnpMqttGroupCallInfo_t *)uListRemove(groupCallList,0);
        configSize = configGroupTotalNumberGet(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
        for(i = 1; i <= configSize;i++)
        {
            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_NUMBER);
            configItemValueGetWithLen(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
            if(0 == strcmp(groupCallInfo->groupCallNumber,value))
            {
                index = i;
                break;
            }
        }

        if(0 != index)
        {
            if(PNP_MQTT_CALL_MODE_CLOUD == gCallMode)
            {
                while(NULL != uListGet(groupCallInfo->groupMemberList,0))
                {
                    groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(groupCallInfo->groupMemberList,0);
                    if(0 == strlen(number))
                    {
                        uStrSafeCat(number,sizeof(number),"=");
                    }
                    else
                    {
                        uStrSafeCat(number,sizeof(number),"|");
                    }
                    uStrSafeCat(number,sizeof(number),groupMemberInfo->sipNumber);
                    uFree(groupMemberInfo);
                    groupMemberInfo = NULL;
                }
            }
            else
            {
                while(NULL != uListGet(groupCallInfo->groupMemberList,0))
                {
                    groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(groupCallInfo->groupMemberList,0);
                    if(0 != strlen(number))
                    {
                        uStrSafeCat(number,sizeof(number),"|");
                    }
                    else
                    {
                        uStrSafeCat(number,sizeof(number),"=");
                    }

                    uStrSafeCat(number,sizeof(number),groupMemberInfo->ip);

                    uFree(groupMemberInfo);
                    groupMemberInfo = NULL;
                }
            }
            uListUninit(groupCallInfo->groupMemberList);
            groupCallInfo->groupMemberList = NULL;

            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,index,CONFIG_CFM_DIALPLAN_ALIAS);
            ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, number);
            if(ret)
            {
                logWarn(gFcmsPnpLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
            }
            memset(number,0,sizeof(number));

            ret = configApply();
            if(ret)
            {
                logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
            }
        }
        else
        {
            while(NULL != uListGet(groupCallInfo->groupMemberList,0))
            {
                groupMemberInfo = (pnpMqttGroupMemberInfo_t *)uListRemove(groupCallInfo->groupMemberList,0);
                uFree(groupMemberInfo);
                groupMemberInfo = NULL;
            }
            uListUninit(groupCallInfo->groupMemberList);
            groupCallInfo->groupMemberList = NULL;
        }

        while(NULL != uListGet(groupCallInfo->groupModifyList,0))
        {
            modifyInfo = (pnpMqttGroupModifyInfo_t *)uListRemove(groupCallInfo->groupModifyList,0);
            id = fcmsPnpGetIdByMac(modifyInfo->mac);
            if(id)
            {
                fcmsPnpInfoDelById(id);
            }
            uFree(modifyInfo);
            modifyInfo = NULL;
        }
        uListUninit(groupCallInfo->groupModifyList);
        groupCallInfo->groupModifyList = NULL;
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uListUninit(groupCallList);
    groupCallList = NULL;
    return OK;
}

/**
 * @brief 主任务事件处理-云端下发拨号规则数据处理
 */
STATIC status_t fcmsPnpGroupCallHandle(fcmsPnpGroupCallInfo_t *groupCall)
{
    if(PNP_MQTT_LIST_SET == groupCall->action)
    {
        fcmsPnpGroupAddProcess(groupCall->groupCallList);
    }
    else if(PNP_MQTT_LIST_DEL == groupCall->action)
    {
        fcmsPnpGroupDelProcess(groupCall->groupCallList);
    }
    else if(PNP_MQTT_LIST_MODIFY == groupCall->action)
    {
        fcmsPnpGroupModifyProcess(groupCall->groupCallList);
    }
    else
    {
        logError(gFcmsPnpLogName, "%s unknown action = [%d]", __FUNCTION__,groupCall->action);
    }
    return OK;
}

/**
 * @brief 主任务事件处理-fddp获取数据处理
 */
STATIC status_t fcmsPnpFddpDeviceManageHandle(ulist_t *fddpList)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    fcmsPnpFddpInfo_t *listItem = NULL;
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    int32_t id = 0;
    status_t ret = ERROR;
    
    while(NULL != (listItem = (fcmsPnpFddpInfo_t *)uListRemove(fddpList,0)))//遍历链表
    {
        memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
        if(NULL != listItem->response)
        {
            uStrSafeCopy(dbInfo.mac,sizeof(dbInfo.mac),listItem->response->mac);
            uStrSafeCopy(dbInfo.ip,sizeof(dbInfo.ip),listItem->response->ip);
            dbInfo.deviceType = listItem->response->deviceType;
            uStrSafeCopy(dbInfo.deviceName,sizeof(dbInfo.deviceName),listItem->response->deviceName);
            fddpDiscoveryInfoFree(listItem->response);
        }
        dbInfo.callMode = gCallMode;
        dbInfo.source = FCMS_PNP_SOURCE_LOCAL;
        if(NULL != listItem->authInfo)
        {
            uStrSafeCopy(dbInfo.username,sizeof(dbInfo.username),listItem->authInfo->username);
            uStrSafeCopy(dbInfo.password,sizeof(dbInfo.password),listItem->authInfo->password);
            uStrSafeCopy(dbInfo.doorUsername,sizeof(dbInfo.doorUsername),listItem->authInfo->doorUsername);
            uStrSafeCopy(dbInfo.doorPassword,sizeof(dbInfo.doorPassword),listItem->authInfo->doorPassword);
            uFree(listItem->authInfo);
            listItem->authInfo = NULL;
        }

        uFree(listItem);
        listItem = NULL;

        id = fcmsPnpGetIdByMac(dbInfo.mac);
        if(0 < id)
        {
            uStrSafeCopy(baseInfo.ip,sizeof(baseInfo.ip),dbInfo.ip);
            uStrSafeCopy(baseInfo.mac,sizeof(baseInfo.mac),dbInfo.mac);
            uStrSafeCopy(baseInfo.username,sizeof(baseInfo.username),dbInfo.username);
            uStrSafeCopy(baseInfo.password,sizeof(baseInfo.password),dbInfo.password);
            uStrSafeCopy(baseInfo.name,sizeof(baseInfo.name),dbInfo.deviceName);
            fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
            memset(&baseInfo,0,sizeof(pnpMqttBaseInfoChangeInfo_t));
        }
        else
        {
            fcmsPnpInfoAdd(&dbInfo);
            if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
            {
                uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),dbInfo.ip);
                uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),dbInfo.deviceName);
                gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_SET,&bindInfo);
                uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
            }

            if(gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb)
            {
                bindInfo.deviceType = dbInfo.deviceType;
                uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),dbInfo.ip);
                uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),dbInfo.deviceName);
                gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_SET,&bindInfo);
                uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
            }

            if(0 != strlen(dbInfo.ip) && 0 != strlen(dbInfo.username) && 0 != strlen(dbInfo.password))
            {
                if(gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
                {
                    snprintf(bindInfo.newInfo, sizeof(bindInfo.newInfo),"rtsp://%s:%s@%s/h264/stream.live0",dbInfo.username,dbInfo.password,dbInfo.ip);
                    uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),dbInfo.deviceName);
                    gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_SET,&bindInfo);
                    uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                    uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                }
            }

            if(0 != strlen(dbInfo.ip) && 0 != strlen(dbInfo.doorUsername) && 0 != strlen(dbInfo.doorPassword))
            {
                if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
                {
                    snprintf(bindInfo.newInfo,sizeof(bindInfo.newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",dbInfo.doorUsername,dbInfo.doorPassword,dbInfo.ip);
                    uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),dbInfo.deviceName);
                    gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_SET,&bindInfo);
                    uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),bindInfo.location);
                    uStrSafeCat(dbInfo.location,sizeof(dbInfo.location),";");
                    memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
                }
            }

            fcmsPnpInfoSetById(dbInfo.id,&dbInfo);
        }        
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uListUninit(fddpList);
    fddpList = NULL;

    return OK;
}

STATIC status_t fcmsPnpGroupCallUpdateProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBaseInfoUpdateInfo_t *updateInfo)
{
    int32_t i = 0;
    int32_t id = 0;
    int32_t ret = 0;
    int32_t index = 0;
    int32_t configSize = 0;
    char number[URL_LEN_MAX] = {0};
    char value[URL_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};
    char location[FCMS_PNP_BIND_LOCATION_LEN] = {0};
    char *locationPtr = NULL;
    char *tempPtr = NULL;

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_GROUP_CALL)))
    {
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_GROUP_CALL,location,sizeof(location));
        configSize = configGroupTotalNumberGet(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
        for(i = 1; i <= configSize;i++)
        {
            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_NUMBER);
            configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
            if(0 == strcmp(location,value))
            {
                snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_ALIAS);
                configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
                if(NULL != (tempPtr = strstr(value,dbInfo->ip)))
                {
                    uStrnSafeCopy(number,sizeof(number),value,(tempPtr - value));
                    uStrSafeCat(number,sizeof(number),updateInfo->ip);
                    uStrSafeCat(number,sizeof(number),(tempPtr + strlen(dbInfo->ip)));
                    ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, number);
                    if(ret)
                    {
                        logWarn(gFcmsPnpLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
                    }

                    ret = configApplySave();
                    if(ret)
                    {
                        logWarn(gFcmsPnpLogName, "%s configApplySave error! error code = [%d]", __FUNCTION__,configErrNoGet());
                    }
                }
                break;
            }
        }
    }
    else
    {
        //do nothing
    }
    return OK;
}

/**
 * @brief 局域网更新-ip和认证信息都改变
 */
STATIC status_t fcmsPnpIpAndAuthChangeProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBaseInfoUpdateInfo_t *updateInfo,bool_t rtspAuthChange,bool_t doorAuthChange)
{
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    char *locationPtr = NULL;

    if(PNP_MQTT_CALL_MODE_LOCAL == gCallMode)
    {
        uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),updateInfo->ip);
        uStrSafeCopy(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),dbInfo->ip);
        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_CONTACTS)))
        {
            memset(bindInfo.location,0,sizeof(bindInfo.location));
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_CONTACTS,bindInfo.location,sizeof(bindInfo.location));
            if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }
        }
        else
        {
            //do nothing
        }

        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DSS_CALL)))
        {
            memset(bindInfo.location,0,sizeof(bindInfo.location));
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DSS_CALL,bindInfo.location,sizeof(bindInfo.location));
            if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_MODIFY,&bindInfo);   
            }
        }
        else
        {
            //do nothing
        }
        fcmsPnpGroupCallUpdateProcess(dbInfo,updateInfo);
    }
    else
    {
        //do nothing
    }

    if(TRUE == rtspAuthChange)
    {
        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_RTSP)))
        {
            memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_RTSP,bindInfo.location,sizeof(bindInfo.location));
            snprintf(bindInfo.newInfo, sizeof(bindInfo.newInfo),"rtsp://%s:%s@%s/h264/stream.live0",updateInfo->username,updateInfo->password,updateInfo->ip);
            snprintf(bindInfo.oldInfo, sizeof(bindInfo.oldInfo),"rtsp://%s:%s@%s/h264/stream.live0",dbInfo->username,dbInfo->password,dbInfo->ip);
            if(gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }
        }
        else
        {
            //do nothing
        }
        uStrSafeCopy(dbInfo->username,sizeof(dbInfo->username),updateInfo->username);
        uStrSafeCopy(dbInfo->password,sizeof(dbInfo->password),updateInfo->password);
    }
    else
    {
        //do nothing
    }

    if(TRUE == doorAuthChange)
    {
        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DOOR)))
        {
            memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DOOR,bindInfo.location,sizeof(bindInfo.location));
            snprintf(bindInfo.newInfo,sizeof(bindInfo.newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",updateInfo->doorUsername,updateInfo->doorPassword,updateInfo->ip);
            snprintf(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",dbInfo->doorUsername,dbInfo->doorPassword,dbInfo->ip);
            if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }
        }
        else
        {
            //do nothing
        }
        uStrSafeCopy(dbInfo->doorUsername,sizeof(dbInfo->doorUsername),updateInfo->doorUsername);
        uStrSafeCopy(dbInfo->doorPassword,sizeof(dbInfo->doorPassword),updateInfo->doorPassword);
    }
    else
    {
        //do nothing
    }
    
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uStrSafeCopy(dbInfo->ip,sizeof(dbInfo->ip),updateInfo->ip);
    return OK;
}

/**
 * @brief 局域网更新-ip改变
 */
STATIC status_t fcmsPnpIpChangeProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBaseInfoUpdateInfo_t *updateInfo)
{
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    char *locationPtr = NULL;

    if(PNP_MQTT_CALL_MODE_LOCAL == gCallMode)
    {
        uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),updateInfo->ip);
        uStrSafeCopy(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),dbInfo->ip);
        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_CONTACTS)))
        {
            memset(bindInfo.location,0,sizeof(bindInfo.location));
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_CONTACTS,bindInfo.location,sizeof(bindInfo.location));
            if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }

            if(gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }
        }
        else
        {
            //do nothing
        }

        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DSS_CALL)))
        {
            memset(bindInfo.location,0,sizeof(bindInfo.location));
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DSS_CALL,bindInfo.location,sizeof(bindInfo.location));
            if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_MODIFY,&bindInfo);   
            }

            if(gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }
        }
        else
        {
            //do nothing
        }
        fcmsPnpGroupCallUpdateProcess(dbInfo,updateInfo);
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_RTSP)))
    {
        memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_RTSP,bindInfo.location,sizeof(bindInfo.location));
        snprintf(bindInfo.newInfo, sizeof(bindInfo.newInfo),"rtsp://%s:%s@%s/h264/stream.live0",dbInfo->username,dbInfo->password,updateInfo->ip);
        snprintf(bindInfo.oldInfo, sizeof(bindInfo.oldInfo),"rtsp://%s:%s@%s/h264/stream.live0",dbInfo->username,dbInfo->password,dbInfo->ip);
        if(gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_MODIFY,&bindInfo);
        }
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DOOR)))
    {
        memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DOOR,bindInfo.location,sizeof(bindInfo.location));
        snprintf(bindInfo.newInfo,sizeof(bindInfo.newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",dbInfo->doorUsername,dbInfo->doorPassword,updateInfo->ip);
        snprintf(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",dbInfo->doorUsername,dbInfo->doorPassword,dbInfo->ip);
        if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_MODIFY,&bindInfo);
        }
    }
    else
    {
        //do nothing
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uStrSafeCopy(dbInfo->ip,sizeof(dbInfo->ip),updateInfo->ip);
    return OK;
}

/**
 * @brief 局域网更新-认证信息改变
 */
STATIC status_t fcmsPnpAuthChangeProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBaseInfoUpdateInfo_t *updateInfo,bool_t rtspAuthChange,bool_t doorAuthChange)
{
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    char *locationPtr = NULL;

    if(TRUE == rtspAuthChange)
    {
        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_RTSP)))
        {
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_RTSP,bindInfo.location,sizeof(bindInfo.location));
            snprintf(bindInfo.newInfo, sizeof(bindInfo.newInfo),"rtsp://%s:%s@%s/h264/stream.live0",updateInfo->username,updateInfo->password,dbInfo->ip);
            snprintf(bindInfo.oldInfo, sizeof(bindInfo.oldInfo),"rtsp://%s:%s@%s/h264/stream.live0",dbInfo->username,dbInfo->password,dbInfo->ip);
            if(gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }
            
        }
        else
        {
            //do nothing
        }
        uStrSafeCopy(dbInfo->username,sizeof(dbInfo->username),updateInfo->username);
        uStrSafeCopy(dbInfo->password,sizeof(dbInfo->password),updateInfo->password);
    }
    else
    {
        //do nothing
    }

    if(TRUE == doorAuthChange)
    {
        if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DOOR)))
        {
            memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
            fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DOOR,bindInfo.location,sizeof(bindInfo.location));
            snprintf(bindInfo.newInfo,sizeof(bindInfo.newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",updateInfo->doorUsername,updateInfo->doorPassword,dbInfo->ip);
            snprintf(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",dbInfo->doorUsername,dbInfo->doorPassword,dbInfo->ip);
            if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_MODIFY,&bindInfo);
            }
        }
        else
        {
            //do nothing
        }
        uStrSafeCopy(dbInfo->doorUsername,sizeof(dbInfo->doorUsername),updateInfo->doorUsername);
        uStrSafeCopy(dbInfo->doorPassword,sizeof(dbInfo->doorPassword),updateInfo->doorPassword);
    }
    else
    {
        //do nothing
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    return OK;
}

/**
 * @brief 局域网更新-套装名称信息改变
 */
STATIC status_t fcmsPnpNameChangeProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBaseInfoUpdateInfo_t *updateInfo)
{
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    char *locationPtr = NULL;

    uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),updateInfo->name);
    uStrSafeCopy(bindInfo.oldName,sizeof(bindInfo.oldName),dbInfo->deviceName);

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_CONTACTS)))
    {
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_CONTACTS,bindInfo.location,sizeof(bindInfo.location));
        if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_MODIFY,&bindInfo);
        }
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_RTSP)))
    {
        memset(bindInfo.location,0,sizeof(bindInfo.location));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_RTSP,bindInfo.location,sizeof(bindInfo.location));
        if(gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_MODIFY,&bindInfo);
        }
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DOOR)))
    {
        memset(bindInfo.location,0,sizeof(bindInfo.location));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DOOR,bindInfo.location,sizeof(bindInfo.location));
        if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_MODIFY,&bindInfo);
        }
    }
    else
    {
        //do nothing
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    uStrSafeCopy(dbInfo->deviceName,sizeof(dbInfo->deviceName),updateInfo->name);
    return OK;
}

/**
 * @brief 主任务事件处理-局域网更新数据处理
 */
STATIC status_t fcmsPnpBaseInfoUpdateHandle(fcmsPnpBaseInfoUpdateInfo_t *updateInfo)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    status_t ret = ERROR;
    bool_t ipChange = FALSE;
    bool_t rtspAuthChange = FALSE;
    bool_t doorAuthChange = FALSE;

    ret = fcmsPnpInfoGetByMac(updateInfo->mac, &dbInfo);
    if(OK == ret)
    {
        if(0 != strlen(dbInfo.ip))
        {
            if(0 != strlen(updateInfo->ip) && 0 != strcmp(dbInfo.ip, updateInfo->ip))
            {
                ipChange = TRUE;
            }
            else
            {
                //do nothing
            }
        }
        else
        {
            //do nothing
        }

        if(0 != strlen(dbInfo.username) && 0 != strlen(dbInfo.password))
        {
            if((0 != strlen(updateInfo->username) && 0 != strlen(updateInfo->password)) && 
                (0 != strcmp(dbInfo.username,updateInfo->username) || 0 != strcmp(dbInfo.password,updateInfo->password)))
            {
                rtspAuthChange = TRUE;
            }
            else
            {
                //do nothing
            }
        }
        else
        {
            //do nothing
        }

        if(0 != strlen(dbInfo.doorUsername) && 0 != strlen(dbInfo.doorPassword))
        {
            if((0 != strlen(updateInfo->doorUsername) && 0 != strlen(updateInfo->doorPassword)) && 
                (0 != strcmp(dbInfo.doorUsername,updateInfo->doorUsername) || 0 != strcmp(dbInfo.doorPassword,updateInfo->doorPassword)))
            {
                doorAuthChange = TRUE;
            }
            else
            {
                //do nothing
            }
        }
        else
        {
            //do nothing
        }

        if(TRUE == ipChange && (TRUE == rtspAuthChange || TRUE == doorAuthChange))
        {
            fcmsPnpIpAndAuthChangeProcess(&dbInfo,updateInfo,rtspAuthChange,doorAuthChange);
        }
        else if(TRUE == ipChange)
        {
            fcmsPnpIpChangeProcess(&dbInfo,updateInfo);
        }
        else if(TRUE == rtspAuthChange || TRUE == doorAuthChange)
        {
            fcmsPnpAuthChangeProcess(&dbInfo,updateInfo,rtspAuthChange,doorAuthChange);
        }
        else
        {
            //do nothing
        }

        if(0 != strlen(dbInfo.deviceName))
        {
            if(0 != strlen(updateInfo->name) && 0 != strcmp(dbInfo.deviceName, updateInfo->name))
            {
                fcmsPnpNameChangeProcess(&dbInfo,updateInfo);
            }
            else
            {
                //do nothing
            }
        }
        else
        {
            //do nothing
        }
        fcmsPnpInfoSetById(dbInfo.id,&dbInfo);
    }
    else
    {
        //do nothing
    }
    return OK;
}

/**
 * @brief 主任务事件处理-局域网更新数据处理
 */
STATIC status_t fcmsPnpCallModeSetHandle(fcmsPnpCallModeInfo_t *callMode)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    char *locationPtr = NULL;
    int32_t i = 0;
    int32_t infoTotal = fcmsPnpListTotalGet();
    status_t ret = ERROR;

    for(i = 0; i < infoTotal; i++)
    {
        ret = fcmsPnpInfoGetByIndex(i,&dbInfo);
        if(OK == ret)
        {
            if(callMode->mode != dbInfo.callMode)
            {
                if(PNP_MQTT_CALL_MODE_CLOUD == callMode->mode)
                {
                    uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),dbInfo.sip);
                }
                else
                {
                    uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),dbInfo.ip);
                }

                if(PNP_MQTT_CALL_MODE_CLOUD == dbInfo.callMode)
                {
                    uStrSafeCopy(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),dbInfo.sip);
                }
                else
                {
                    uStrSafeCopy(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),dbInfo.ip);
                }

                if(NULL != (locationPtr = strstr(dbInfo.location,FCMS_PNP_LOCALTION_CONTACTS)))
                {
                    memset(bindInfo.location,0,sizeof(bindInfo.location));
                    fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_CONTACTS,bindInfo.location,sizeof(bindInfo.location));
                    if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
                    {
                        gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_MODIFY,&bindInfo);
                    }
                }
                else
                {
                    //do nothing
                }

                if(NULL != (locationPtr = strstr(dbInfo.location,FCMS_PNP_LOCALTION_DSS_CALL)))
                {
                    memset(bindInfo.location,0,sizeof(bindInfo.location));
                    fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DSS_CALL,bindInfo.location,sizeof(bindInfo.location));
                    if(gfcmsPnpBindHandle.onFcmsPnpContactHandleCb)
                    {
                        gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_MODIFY,&bindInfo);   
                    }
                }
                else
                {
                    //do nothing
                }
                fcmsPnpInfoSetModeUpdateConfig(bindInfo.newInfo,dbInfo,bindInfo.oldInfo);
                dbInfo.callMode = callMode->mode;
                ret = fcmsPnpInfoSetById(dbInfo.id,&dbInfo);
                if(OK != ret)
                {
                    logWarn(gFcmsPnpLogName, "%s set info by id error! error id = [%d]", __FUNCTION__,dbInfo.id);
                }
            }
            else
            {
                //do nothing
            }
        }
        else
        {
            //do nothing
        }
        memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    gCallMode = callMode->mode;
    return OK;
}


/** 
  *@brief setMode更新配置文件 
*/
STATIC status_t fcmsPnpInfoSetModeUpdateConfig(char *newInfo, fcmsPnpDbInfo_t dbInfo,char *oldInfo)
{
    int32_t i = 0;
    int32_t id = 0;
    int32_t ret = 0;
    int32_t index = 0;
    int32_t configSize = 0;
    char value[URL_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};
    char location[FCMS_PNP_BIND_LOCATION_LEN] = {0};
    char *locationPtr = NULL;
    char *tempPtr = NULL;

    if(NULL != (locationPtr = strstr(dbInfo.location,FCMS_PNP_LOCALTION_GROUP_CALL)))
    {
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_GROUP_CALL,location,sizeof(location));
        configSize = configGroupTotalNumberGet(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
        for(i = 1; i <= configSize;i++)
        {
            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_NUMBER);
            configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
            if(0 == strcmp(location,value))
            {
                snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_ALIAS);
                configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
                if(NULL != (tempPtr = strstr(value,oldInfo)))
                {
                    uStrReplaceKey(value, sizeof(value), oldInfo, newInfo);  
                    ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value);
                    if(ret)
                    {
                        logWarn(gFcmsPnpLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
                    }
                    ret = configApplySave();
                    if (ret) 
                    {
                        logWarn(gFcmsPnpLogName, "%s configApplySave error! error code = [%d]", __FUNCTION__,configErrNoGet());
                    }
                }
                break;
            }
        }
    }
    else
    {
        //do nothing
    }
    return OK;
}

/**
 * @brief 主任务事件处理-绑定数据清除处理
 */
STATIC status_t fcmsPnpInfoClearHandle(fcmsPnpClearInfo_t *clearInfo)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    int32_t i = 0;
    int32_t infoTotal = fcmsPnpListTotalGet();
    status_t ret = ERROR;
    int32_t index = 0;
    int32_t configSize = 0;
    char *locationPtr = NULL;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    for(i = 0; i < infoTotal; i++)
    {
        ret = fcmsPnpInfoGetByIndex(i,&dbInfo);
        if(OK == ret)
        {
            if(NULL != (locationPtr = strstr(dbInfo.location,FCMS_PNP_LOCALTION_GROUP_CALL)))
            {
                fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_GROUP_CALL,bindInfo.location,sizeof(bindInfo.location));
                configSize = configGroupTotalNumberGet(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
                for(index = 1; index <= configSize;index++)
                {
                    snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,index,CONFIG_CFM_DIALPLAN_NUMBER);
                    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
                    uStrnSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),(bindInfo.location+strlen(FCMS_PNP_LOCALTION_GROUP_CALL)),strlen(bindInfo.location+strlen(FCMS_PNP_LOCALTION_GROUP_CALL))-1);
                    if(0 == strcmp(bindInfo.newInfo,value))
                    {
                        configGroupDelete(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST,index);
                        ret = configApply();
                        if(ret)
                        {
                            logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
                        }
                        break;
                    }
                }
            }
            else
            {
                //do nothing
            }
            fcmsPnpDeviceManageDelProcess(&dbInfo,&bindInfo,clearInfo->source);
        }
        memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
        memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    fcmsPnpDbTableClear();
    return OK;
}

/**
 * @brief 主任务事件处理-绑定数据清除处理
 */
STATIC status_t fcmsPnpRecvPnpDisableHandle(fcmsPnpRecvPnpDisableInfo_t *disableInfo)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;

    ret = fcmsPnpInfoGetByMac(disableInfo->mac, &dbInfo);
    if(OK == ret && FCMS_PNP_SOURCE_LOCAL == dbInfo.source)
    {
        fcmsPnpDeviceManageDelProcess(&dbInfo,&bindInfo,FCMS_PNP_SOURCE_LOCAL);
        fcmsPnpInfoDelById(dbInfo.id);
    }

    return OK;
}

/**
 * @brief msg发送接口
 */
STATIC status_t fcmsPnpMsgSend(fcmsPnpMsgInfo_t *msg)
{
    int32_t ret = ERROR;
    
    if (gFcmsPnpMsgQ)
    {
        ret = msgQSend(gFcmsPnpMsgQ, (char *)msg, sizeof(fcmsPnpMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);
        if (ret != OK)
        {
            logError(gFcmsPnpLogName, "[%s]fvRinoLink msg send error \n",__FUNCTION__);
        }
    }
    return ret;
}

/**
 * @brief 主任务事件处理
 */
STATIC void fcmsPnpTaskCenter()
{
    fcmsPnpMsgInfo_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
        msgQReceive(gFcmsPnpMsgQ, (char *)&msg, sizeof(fcmsPnpMsgInfo_t), WAIT_FOREVER);
        logDebug(gFcmsPnpLogName, "receive msg type=[%s]\n", fcmsPnpEventToString(msg.event));
        if(FCMS_PNP_CLOUD_DEVICE_MANAGE_EVENT == msg.event)
        {
            if(msg.data.deviceManage)
            {
                fcmsPnpCloudDeviceManageHandle(msg.data.deviceManage);
                uFree(msg.data.deviceManage);
                msg.data.deviceManage = NULL;
            }
        }
		else if(FCMS_PNP_CALL_GROUP_EVENT == msg.event)
		{
            if(msg.data.groupCall)
            {
                fcmsPnpGroupCallHandle(msg.data.groupCall);
                uFree(msg.data.groupCall);
                msg.data.groupCall = NULL;
            }
		}
        else if(FCMS_PNP_FDDP_DEVICE_MANAGE_EVENT == msg.event)
        {
            if(msg.data.fddpList)
            {
                fcmsPnpFddpDeviceManageHandle(msg.data.fddpList);
            }
        }
        else if(FCMS_PNP_BASE_INFO_UPDATE_EVENT == msg.event)
        {
            if(msg.data.updateInfo)
            {
                fcmsPnpBaseInfoUpdateHandle(msg.data.updateInfo);
                uFree(msg.data.updateInfo);
                msg.data.updateInfo = NULL;
            }
        }
        else if(FCMS_PNP_CALL_MODE_SET_EVENT == msg.event)
        {
            if(msg.data.callMode)
            {
                fcmsPnpCallModeSetHandle(msg.data.callMode);
                uFree(msg.data.callMode);
                msg.data.callMode = NULL;
            }
        }
        else if(FCMS_PNP_CLEAR_EVENT == msg.event)
        {
            if(msg.data.clearInfo)
            {
                fcmsPnpInfoClearHandle(msg.data.clearInfo);
                uFree(msg.data.clearInfo);
                msg.data.clearInfo = NULL;
            }
        }
        else if(FCMS_PNP_RECV_PNP_DISABLE_EVENT == msg.event)
        {
            if(msg.data.disableInfo)
            {
                fcmsPnpRecvPnpDisableHandle(msg.data.disableInfo);
                uFree(msg.data.disableInfo);
                msg.data.disableInfo = NULL;
            }
        }
        else
        {
            logWarn(gFcmsPnpLogName, "[%s] event error",__FUNCTION__);
        }
    }
	return;
}

/**
 * @brief 认证信息改变处理回调
 */
STATIC status_t fcmsPnpAuthConfigChangeCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    char itemName[NAME_LEN_MAX] = {0};
    char username[FCMS_PNP_USERNAME_LEN] = {0};
    char password[FCMS_PNP_PASSWORD_LEN] = {0};

    configChangeEvent_t *newEventParam = (configChangeEvent_t*)eventParam;

    if(newEventParam && 0 == strcmp(newEventParam->moduleName, MMI_CONF_TABLE_HEAD) 
                    && 0 == strcmp(newEventParam->subModuleName, MMI_ACCOUNT_TABLE_HEAD))
    {
        snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_NAME);
        configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, username, sizeof(username));

        snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_PASSWORD);
        configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, password, sizeof(password));
        if(0 != strcmp(username,gDoorUsername) || 0 != strcmp(password,gDoorPassword))
        {
            uStrSafeCopy(baseInfo.doorUsername,sizeof(baseInfo.doorUsername),username);
            uStrSafeCopy(baseInfo.doorPassword,sizeof(baseInfo.doorPassword),password);
            nmGetMacAddress(baseInfo.mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
            uEventRaise("MQTT_CLINET_BASE_INFO_EVENT", &baseInfo, sizeof(pnpMqttBaseInfoChangeInfo_t));

            uStrSafeCopy(gDoorUsername,sizeof(gDoorUsername),username);
            uStrSafeCopy(gDoorPassword,sizeof(gDoorPassword),password);
            fcmsPnpBaseChangeSend(&baseInfo);
        }
    }
    else if(newEventParam && 0 == strcmp(newEventParam->moduleName, CONFIG_VSOT_RTSP_SERVER_MODULE))
    {
        configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_USER, username, sizeof(username));

        configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_PASSWD, password, sizeof(password));

        if(0 != strcmp(username,gRtspUsername) || 0 != strcmp(password,gRtspPassword))
        {
            uStrSafeCopy(baseInfo.username,sizeof(baseInfo.username),username);
            uStrSafeCopy(baseInfo.password,sizeof(baseInfo.password),password);
            nmGetMacAddress(baseInfo.mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
            uEventRaise("MQTT_CLINET_BASE_INFO_EVENT", &baseInfo, sizeof(pnpMqttBaseInfoChangeInfo_t));

            uStrSafeCopy(gRtspUsername,sizeof(gRtspUsername),username);
            uStrSafeCopy(gRtspPassword,sizeof(gRtspPassword),password);
            fcmsPnpBaseChangeSend(&baseInfo);
        }
    }
    return OK;
}

/**
 * @brief ip改变处理回调
 */
STATIC int32_t fcmsPnpIpChangeEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    pfmEventChanged_t *pfmEvent = NULL;
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    
    pfmEvent = (pfmEventChanged_t*)eventParam;
    if (NULL == pfmEvent)
    {
        logError(gFcmsPnpLogName, "param invalid\n");
        return -1;
    }
    logInfo(gFcmsPnpLogName, "[%s][%d]", __FUNCTION__,__LINE__);
    switch (pfmEvent->type)
    {
        case PFM_NET_IP_CHANGED:
        {
            uStrSafeCopy(baseInfo.ip,sizeof(baseInfo.ip),pfmEvent->u.netChanged.ip);
            nmGetMacAddress(baseInfo.mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
            uEventRaise("MQTT_CLINET_BASE_INFO_EVENT", &baseInfo, sizeof(pnpMqttBaseInfoChangeInfo_t));

            fcmsPnpBaseChangeSend(&baseInfo);
            break;
        }
        default:
        {
            break;
        }
    }
    
    return 0;
}

STATIC status_t fcmsPnpResetPhoneProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    storageResetType_e resetType;

    resetType = (storageResetType_e)eventParam;
    
    logInfo(gFcmsPnpLogName, "%s: resetType=%d.", __FUNCTION__, resetType);
    
    if (resetType == STORAGE_RESET_ALL)
    {
        fcmsPnpDeleteDatabase();
    }
    return OK;
}

STATIC status_t fcmsPnpSysStartProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    struct in_addr in = {0};
    char itemName[NAME_LEN_MAX] = {0};
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};

    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_NAME);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, gDoorUsername, sizeof(gDoorUsername));

    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_PASSWORD);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, gDoorPassword, sizeof(gDoorPassword));

    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_USER, gRtspUsername, sizeof(gRtspUsername));

    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_PASSWD, gRtspPassword, sizeof(gRtspPassword));

    in.s_addr = nmGetActiveIp(NULL);
    if (0 == in.s_addr)
    {
        logWarn(gFcmsPnpLogName, "[%s][%d] get ip error\n",__FUNCTION__, __LINE__);
    }
    snprintf(baseInfo.ip, sizeof(baseInfo.ip), "%s", inet_ntoa(in));
    uStrSafeCopy(baseInfo.username,sizeof(baseInfo.username),gRtspUsername);
    uStrSafeCopy(baseInfo.password,sizeof(baseInfo.password),gRtspPassword);
    uStrSafeCopy(baseInfo.doorUsername,sizeof(baseInfo.doorUsername),gDoorUsername);
    uStrSafeCopy(baseInfo.doorPassword,sizeof(baseInfo.doorPassword),gDoorPassword);
    nmGetMacAddress(baseInfo.mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    fcmsPnpBaseChangeSend(&baseInfo);
    uEventCare(PFM_EVENT_REPORT_NAME, (EVENTPROCESS)fcmsPnpIpChangeEventProcessCb, NULL);
    return OK;
}

status_t setFcmsPnpCallTypeControl(bool_t enableControl)
{
    gFcmsPnpCallTypeControl = enableControl;
    return OK;
}


ulist_t *fcmsPnpDialCallListGetCb(ulist_t * numberList)
{
    ulist_t *callGroupList = NULL;
    dsskeyGroupNumber_t *appList = NULL;
    dsskeyGroupNumber_t *indoorList = NULL;
    pnpMqttClientDeviceType_e deviceType = 0;
    int32_t pos = 0;
    char *callNumber = NULL;

    if(FALSE == gFcmsPnpCallTypeControl){
        return NULL;
    }

    if(NULL == numberList || FCMS_PNP_DIAL_CALL_NOROMAL == gDialCallType)
    {
        logError(gFcmsPnpLogName, "[%s][%d]can not handle!\n",__FUNCTION__, __LINE__);
        return NULL;
    }

    callGroupList = uListInit(FALSE);
    if(NULL != callGroupList)
    {
        appList = (dsskeyGroupNumber_t *)uMalloc(sizeof(dsskeyGroupNumber_t));
        if(NULL == appList)
        {
            goto error; 
        }

        appList->numberList = uListInit(FALSE);
        if(NULL == appList->numberList)
        {
            goto error;
        }

        indoorList = (dsskeyGroupNumber_t *)uMalloc(sizeof(dsskeyGroupNumber_t));
        if(NULL == indoorList)
        {
            goto error;
        }

        indoorList->numberList = uListInit(FALSE);
        if(NULL == indoorList->numberList)
        {
            goto error;
        }
    }
    else
    {
        logError(gFcmsPnpLogName, "[%s][%d] list init error!\n",__FUNCTION__, __LINE__);
        return NULL;
    }

    while(NULL != (callNumber = uListGet(numberList,pos)))
    {
        deviceType = fcmsPnpGetDeviceTypeByNumber(callNumber);
        if(PNP_DEVICE_CLIENT_INDOORS == deviceType)
        {
            uListAppend(indoorList->numberList,(addr_t)uStrGetCopy(callNumber));
        }
        else if(PNP_PNP_DEVICE_CLIENT_APP == deviceType)
        {
            uListAppend(appList->numberList,(addr_t)uStrGetCopy(callNumber));
        }
        else
        {
            //do nothing
        }
        pos++;
        logDebug(gFcmsPnpLogName, "[%s][%d]number = %s type = %d\n",__FUNCTION__,__LINE__,callNumber,deviceType);
    }

    if(0 == uListSize(indoorList->numberList) && 0 == uListSize(appList->numberList))
    {
        goto error;
    }
    else
    {
        if(FCMS_PNP_DIAL_CALL_INDOOR_NEXT_APP == gDialCallType)
        {
            uListAppend(callGroupList,(addr_t)indoorList);
            uListAppend(callGroupList,(addr_t)appList);
        }
        else if(FCMS_PNP_DIAL_CALL_APP_NEXT_INDOOR == gDialCallType)
        {
            uListAppend(callGroupList,(addr_t)appList);
            uListAppend(callGroupList,(addr_t)indoorList);
        }
        else
        {
            uListAppend(callGroupList,(addr_t)indoorList);
            uListAppend(callGroupList,(addr_t)appList);
        }
    }
    return callGroupList;

error:
    if(NULL != indoorList)
    {
        if(indoorList->numberList)
        {
            uListUninit(indoorList->numberList);
            indoorList->numberList = NULL;
        }
        uFree(indoorList);
        indoorList = NULL;
    }

    if(NULL != appList)
    {
        if(appList->numberList)
        {
            uListUninit(appList->numberList);
            appList->numberList = NULL;
        }
        uFree(appList);
        appList = NULL;
    }

    if(NULL != callGroupList)
    {
        uListUninit(callGroupList);
        callGroupList = NULL;
    }
    logError(gFcmsPnpLogName, "[%s][%d]list init error!\n",__FUNCTION__, __LINE__);
    return NULL;
}

STATIC int32_t fcmsPnpDialCallTypeSetProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    if(NULL == eventParam)
    {
        logError(gFcmsPnpLogName, "[%s][%d]params is NULL!\n",__FUNCTION__,__LINE__);
        return ERROR;
    }

    gDialCallType = *eventParam;

    logDebug(gFcmsPnpLogName, "[%s][%d]dial call type = [%d]",__FUNCTION__,__LINE__,gDialCallType);
    return OK;
}

status_t fcmsPnpMoudleInit()
{
    if(TRUE == gFcmsPnpInitStatus)
    {
        logInfo(gFcmsPnpLogName, "fcmsPnp already init!\n");
        return ERROR;
    }
    fcmsPnpOpenDatabase();
    fcmsPnpFddpAdapterInit();

    gFcmsPnpMsgQ = msgQCreate(FCMS_PNP_MSG_NUM_MAX, sizeof(fcmsPnpMsgInfo_t), MSG_Q_FIFO);

    taskSpawn(FCMS_PNP_TASK_NAME, FCMS_PNP_TASK_PRIORITY, 0, FCMS_PNP_TASK_STACK_SIZE, (FUNCPTR)fcmsPnpTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    uEventCare(CONFIG_EVENT_NAME, (EVENTPROCESS)fcmsPnpAuthConfigChangeCb, NULL);
    uEventCare(STORAGE_RESET_EVENT_NAME, (EVENTPROCESS)fcmsPnpResetPhoneProcess, NULL);
    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)fcmsPnpSysStartProcess, NULL);
    uEventCare("FCMS_DIAL_CALL_TYPE_SET", (EVENTPROCESS)fcmsPnpDialCallTypeSetProcess, NULL);
    logInfo(gFcmsPnpLogName, "fcmsPnp init finished!\n");
    return OK;
}

status_t fcmsPnpMoudleUninit()
{
    if (FALSE == gFcmsPnpInitStatus)
    {
        logInfo(gFcmsPnpLogName, "fcmsPnp already uninit!\n");
        return OK;
    }
    fcmsPnpFddpMoudleUninit();
    gFcmsPnpInitStatus = FALSE;
    logInfo(gFcmsPnpLogName, "fcmsPnp uninit finished!\n");
    
    return OK;
}
