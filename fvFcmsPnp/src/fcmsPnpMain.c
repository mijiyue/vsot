#include "fcmsPnpMain.h"
#include "fcmsPnpApi.h"
#include "fcmsGroupCall.h"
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
#include "lcApi.h"
#include "lcConfig.h"
#include "configApi.h"
#include "pfmDoorAccess.h"
#include "mqttApi.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>


#define FCMS_PNP_TASK_NAME            "fcmsPnpTask"
#define FCMS_PNP_TASK_PRIORITY        104
#define FCMS_PNP_TASK_STACK_SIZE      4*1024
#define FCMS_PNP_MSG_NUM_MAX          32

STATIC char *gFcmsPnpLogName = "fcmsPnp.main";

#define FCMS_PNP_ALLOW_MONITOR_DEVICE_OFF    0
#define FCMS_PNP_ALLOW_MONITOR_DEVICE_ON     1

STATIC void fcmsPnpLocationSegmentRemove(char *location, const char *keyword);
STATIC void rtspDelSpecialHandle(fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo);
STATIC void processPublicEgsMonitorBind(pnpMqttDeviceManagerInfo_t *device,
                                        fcmsPnpDbInfo_t *dbInfo,
                                        fcmsPnpBindInfo_t *bindInfo);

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
                                                            .onFcmsPnpRtspHandleCb = NULL,
                                                            .onFcmsPnpDssCallHandleCb = NULL,
                                                            .onFcmsPnpSupportCheckCb = NULL,
                                                            .onFcmsPnpConferenceSupportCheckCb = NULL
                                                        };

STATIC fcmsPnpDialCallType_e gDialCallType = FCMS_PNP_DIAL_CALL_NOROMAL;
STATIC bool_t gFcmsPnpCallTypeControl = TRUE;

STATIC status_t fcmsPnpMsgSend(fcmsPnpMsgInfo_t *msg);
STATIC bool_t liftControlCheckConfigEqualsDbInfo(int index, fcmsPnpDbInfo_t dbInfo);

STATIC const char *fcmsPnpEventToString(fcmsPnpMsgEvent_e event)
{
    switch(event)
    {
        case FCMS_PNP_CLOUD_DEVICE_MANAGE_EVENT:     	return "cloud device mange";
		case FCMS_PNP_CALL_GROUP_EVENT:  	            return "cloud group call";
        case FCMS_PNP_GROUP_CALL_RULE_EVENT:            return "cloud group call rule";
        case FCMS_PNP_FDDP_DEVICE_MANAGE_EVENT:  	    return "fddp device mange";
        case FCMS_PNP_BASE_INFO_UPDATE_EVENT:  	        return "base info update";
        case FCMS_PNP_CALL_MODE_SET_EVENT:  	        return "call mode set";
        case FCMS_PNP_CLEAR_EVENT:  	                return "info clear";
        case FCMS_PNP_RECV_PNP_DISABLE_EVENT:  	        return "recv pnp disable";
        case FCMS_PNP_RECV_CONFERENCE_DISABLE_EVENT:  	return "conference disable";
        case FCMS_PNP_IPC_CAMERA_EVENT:                 return "ipc camera cloud";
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

pnpMqttCallMode_e fcmsPnpCallModeGet(void)
{
    return gCallMode;
}

bool_t fcmsPnpDeviceSupportCheck(pnpConferenceMatchResult_e service, pnpMqttClientDeviceType_e deviceType)
{
    if (FCMS_PNP_TYPE == service && NULL != gfcmsPnpBindHandle.onFcmsPnpSupportCheckCb)
    {
        return gfcmsPnpBindHandle.onFcmsPnpSupportCheckCb(deviceType);
    }
    else if (PNP_CONFERENCE_TYPE == service && NULL != gfcmsPnpBindHandle.onFcmsPnpConferenceSupportCheckCb)
    {
        return gfcmsPnpBindHandle.onFcmsPnpConferenceSupportCheckCb(deviceType);
    }

    return FALSE;
}


status_t fcmsPnpGetDeviceNameByIp(char *ip, char *deviceName, int deviceNameSize)
{
    fcmsPnpDbInfo_t dbInfoTemp = {0};
    status_t ret = fcmsPnpConfInfoGetByIp(ip, &dbInfoTemp);
    
    if (deviceName != NULL && deviceNameSize > 0) 
    {
        snprintf(deviceName, deviceNameSize, "%s", dbInfoTemp.deviceName);
    } 
    else 
    {
        return ERROR;
    }


    return ret;
}


status_t fcmsPnpSetDeviceNameByIp(char *ip, char *deviceName)
{
    fcmsPnpDbInfo_t dbInfoTemp = {0};
    status_t ret = fcmsPnpConfInfoGetByIp(ip, &dbInfoTemp);

    conferenceSetOtherDeviceNameHandle(dbInfoTemp.mac, deviceName, ip);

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

STATIC void setSingleLiftConfigItem(mqttDoorphoneLiftConfigItem_t *dst, const mqttDoorphoneLiftConfigItem_t *src)
{
    if (!dst || !src)
    {
        return;
    }
    
    dst->liftEnable = src->liftEnable;
    dst->serverPort = src->serverPort;

    uStrSafeCopy(dst->mac, sizeof(dst->mac), src->mac);
    uStrSafeCopy(dst->userName, sizeof(dst->userName), src->userName);
    uStrSafeCopy(dst->passwd, sizeof(dst->passwd), src->passwd);
    uStrSafeCopy(dst->serverIp, sizeof(dst->serverIp), src->serverIp);

    return;
}

status_t fcmsPnpLiftControlDoorphoneMsgSend(liftControlConfigInfo_t *liftInfo)
{
    fcmsPnpMsgInfo_t msg;
    int i = 0;
    int num = 0;
    mqttDoorphoneLiftConfigItem_t *lift;
    status_t ret = ERROR;

    if(NULL == liftInfo)
    {
        logError(gFcmsPnpLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(msg));
    msg.event = FCMS_PNP_LIFT_CONTROL_CONFIG_EVENT;

    msg.data.doorphoneLiftConfigInfo = uMalloc(sizeof(*(msg.data.doorphoneLiftConfigInfo)));   //
    if(NULL == msg.data.doorphoneLiftConfigInfo)
    {
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.data.doorphoneLiftConfigInfo->action = liftInfo->action;
    msg.data.doorphoneLiftConfigInfo->deviceLocation = liftInfo->deviceLocation;

    // mqttDoorphoneLiftConfigItem_t *liftData = &msg.data.doorphoneLiftConfigInfo->singleLiftConfig[0];
    num = uListSize(liftInfo->liftList);
    if(num > LIFT_CONTROL_LIFT_MAX)
    {
        num = LIFT_CONTROL_LIFT_MAX;
    }
    msg.data.doorphoneLiftConfigInfo->liftNum = num;

    for(i=0; i < num; i++)
    {
        lift = uListGet(liftInfo->liftList, i);
        if(lift)
        {            
            setSingleLiftConfigItem(&msg.data.doorphoneLiftConfigInfo->singleLiftConfig[i], lift);
        }
    }

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.data.doorphoneLiftConfigInfo);
        logError(gFcmsPnpLogName, "%s fcmsPnpMsgSend error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

STATIC void setSingleIndoorLiftConfigItem(mqttIndoorLiftConfigItem_t *dst, const mqttIndoorLiftConfigItem_t *src)
{
    if (!dst || !src) 
    {
        return;
    }

    dst->liftEnable = src->liftEnable;

    uStrSafeCopy(dst->mac, sizeof(dst->mac), src->mac);
    uStrSafeCopy(dst->userName, sizeof(dst->userName), src->userName);
    uStrSafeCopy(dst->passwd, sizeof(dst->passwd), src->passwd);
    uStrSafeCopy(dst->serverIp, sizeof(dst->serverIp), src->serverIp);
    uStrSafeCopy(dst->lable, sizeof(dst->lable), src->lable);
    uStrSafeCopy(dst->url, sizeof(dst->url), src->url);

    dst->serverPort = src->serverPort;

    return;
}


status_t fcmsPnpLiftControlIndoorMsgSend(liftControlConfigInfo_t *liftInfo)
{
    fcmsPnpMsgInfo_t msg;
    int i = 0;
    int num = 0;
    mqttIndoorLiftConfigItem_t *lift;
    status_t ret = ERROR;

    if(NULL == liftInfo)
    {
        logError(gFcmsPnpLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(msg));
    msg.event = FCMS_PNP_LIFT_CONTROL_CONFIG_EVENT;

    msg.data.indoorLiftConfigInfo = uMalloc(sizeof(fcmsPnpIndoorLiftConfigInfo_t));   
    if(NULL == msg.data.indoorLiftConfigInfo)
    {
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }

    msg.data.indoorLiftConfigInfo->action = liftInfo->action;
    msg.data.indoorLiftConfigInfo->deviceLocation = liftInfo->deviceLocation;

    // mqttIndoorLiftConfigItem_t *liftData = &msg.data.indoorLiftConfigInfo->singleLiftConfig[0];
    num = uListSize(liftInfo->liftList);
    if(num > LIFT_CONTROL_LIFT_MAX)
    {
        num = LIFT_CONTROL_LIFT_MAX;
    }
    msg.data.doorphoneLiftConfigInfo->liftNum = num;

    for(i=0; i < num; i++)
    {
        lift = uListGet(liftInfo->liftList, i);
        if(lift)
        {
            setSingleIndoorLiftConfigItem(&msg.data.indoorLiftConfigInfo->singleLiftConfig[i], lift);
        }
    }

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.data.indoorLiftConfigInfo);
        logError(gFcmsPnpLogName, "%s fcmsPnpMsgSend error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t fcmsPnpLiftControlMsgSend(liftControlConfigInfo_t *liftInfo)
{
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();
    if(deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE)
    {
        fcmsPnpLiftControlDoorphoneMsgSend(liftInfo);
    }
    else if(deviceType == PNP_DEVICE_CLIENT_INDOORS)
    {
        fcmsPnpLiftControlIndoorMsgSend(liftInfo);
    }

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

/** 与 mqttGroupCallRuleListFree 等价的释放逻辑；链表节点须与 mqttFanvil.h 中布局一致（见 pnpMqttGroupCallRule*）。 */
STATIC void fcmsPnpGroupCallRuleListFree(ulist_t *ruleList)
{
    pnpMqttGroupCallRuleBlock_t *block = NULL;
    pnpMqttGroupCallRuleContact_t *row = NULL;

    if (NULL == ruleList)
    {
        return;
    }

    while (NULL != (block = (pnpMqttGroupCallRuleBlock_t *)uListRemove(ruleList, 0)))
    {
        if (block->contactList)
        {
            while (NULL != (row = (pnpMqttGroupCallRuleContact_t *)uListRemove(block->contactList, 0)))
            {
                uFree(row);
                row = NULL;
            }
            uListUninit(block->contactList);
            block->contactList = NULL;
        }
        uFree(block);
        block = NULL;
    }
    uListUninit(ruleList);
}

status_t fcmsPnpGroupCallRuleMqttHandle(ulist_t *infoList, pnpMqttListAction_e action)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;
    pnpMqttListAction_e normalized = action;

    if (NULL == infoList)
    {
        logError(gFcmsPnpLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    if (PNP_MQTT_LIST_SET == action || PNP_MQTT_LIST_MODIFY == action)
    {
        normalized = PNP_MQTT_LIST_SET;
    }
    else if (PNP_MQTT_LIST_DEL == action)
    {
        normalized = PNP_MQTT_LIST_DEL;
    }
    else
    {
        logError(gFcmsPnpLogName, "%s invalid action=%d\n", __FUNCTION__, (int)action);
        fcmsPnpGroupCallRuleListFree(infoList);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_GROUP_CALL_RULE_EVENT;
    msg.data.groupCallRule = (fcmsPnpGroupCallRuleInfo_t *)uMalloc(sizeof(fcmsPnpGroupCallRuleInfo_t));
    if (!msg.data.groupCallRule)
    {
        fcmsPnpGroupCallRuleListFree(infoList);
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }

    msg.data.groupCallRule->action = normalized;
    msg.data.groupCallRule->ruleList = infoList;
    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        fcmsPnpGroupCallRuleListFree(infoList);
        uFree(msg.data.groupCallRule);
        msg.data.groupCallRule = NULL;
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

status_t conferenceFddpMsgSend(ulist_t *fddpList)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_FDDP_CONFERENCE_DEVICE_MANAGE_EVENT;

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
    uStrSafeCopy(msg.data.updateInfo->bluetoothMac,sizeof(msg.data.updateInfo->doorPassword),baseInfo->bluetoothMac);
    msg.data.updateInfo->port = baseInfo->port;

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

status_t fcmsPnpRecvPnpDisableMsgSend(char *mac, pnpConferenceMatchResult_e type)
{
    fcmsPnpMsgInfo_t msg;
    status_t ret = ERROR;

    if(NULL == mac)
    {
        logError(gFcmsPnpLogName, "%s param is NULL!\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    if (FCMS_PNP_TYPE == type)
    {
        msg.event = FCMS_PNP_RECV_PNP_DISABLE_EVENT;
    }
    else
    {
        msg.event = FCMS_PNP_RECV_CONFERENCE_DISABLE_EVENT;
    }
    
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
 * @brief 从 location 字符串中移除指定关键字对应的一段（如 rtsp:1;）
 */
STATIC void fcmsPnpLocationSegmentRemove(char *location, const char *keyword)
{
    char *segmentStart = NULL;
    char *segmentEnd = NULL;
    size_t tailLen = 0;

    if (NULL == location || NULL == keyword || '\0' == location[0])
    {
        return;
    }

    segmentStart = strstr(location, keyword);
    if (NULL == segmentStart)
    {
        return;
    }

    segmentEnd = strchr(segmentStart, ';');
    if (NULL == segmentEnd)
    {
        *segmentStart = '\0';
        return;
    }

    segmentEnd++;
    tailLen = strlen(segmentEnd);
    memmove(segmentStart, segmentEnd, tailLen + 1);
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
 * 生成门禁设备访问URL，并写入指定的缓冲区
 * 
 * @param[in,out] targetBuffer 用于存储生成的URL的目标地址（如bindInfo->oldInfo或bindInfo->newInfo）
 * @param[in]     bufferSize   目标区域的大小（防止越界）
 * @param[in]     doorUsername 访问门设备的用户名
 * @param[in]     doorPasswd   访问门设备的密码
 * @param[in]     ip           门设备的IP地址
 * @param[in]     accessCode   门设备的accessCode
 */
static void doorAccessUrlCreate(char *targetBuffer, size_t bufferSize, const doorAccessUrlCreateParams *params)
{
    if (targetBuffer == NULL || bufferSize <= 0 || params == NULL) 
    {
        return;
    }
    if (params->doorUsername == NULL || params->doorPasswd == NULL ||
        params->ip == NULL || params->accessCode == NULL) 
    {
        return;
    }

    snprintf(targetBuffer, bufferSize,
            "http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=%s", 
            params->doorUsername, params->doorPasswd, params->ip, params->accessCode);

    return;
}


/**
 * @brief 检查 doors 数组中是否存在元素的 egsDoorDtmf 非空
 * 
 * @param doors      结构体数组（元素包含 egsDoorDtmf 字段）
 * @param doorCount  数组中元素的数量
 * 
 * @return bool_t 存在 egsDoorDtmf 非空的元素时返回 true，否则返回 false
 */
bool_t hasValidEgsDoorDtmf(const mqttEgsDoorInfo_t *doors, int doorCount) 
{
    int i = 0;
    if (doors == NULL || doorCount <= 0) {
        return FALSE;
    }

    for (i = 0; i < doorCount; i++) {
        if (strlen(doors[i].egsDoorDtmf) > 0) {
            return TRUE;
        }
    }

    return FALSE;
}



// 释放设备组成员链表
STATIC void freeGroupMemberList(ulist_t *groupMemberList) 
{
    if (groupMemberList == NULL) return;

    pnpMqttGroupMemberInfo_t *member = NULL;

    while (NULL != (member = (pnpMqttGroupMemberInfo_t *)uListRemove(groupMemberList, 0))) 
    {
        uFree(member);
    }

    uListUninit(groupMemberList);

    return;
}


// 初始化门禁访问信息
STATIC void initDoorAccessInfo(doorAccessInfo_t *info, pnpMqttDeviceManagerInfo_t *device, int32_t line) 
{
    int i = 0;
    memset(info, 0, sizeof(*info));
    
    uStrSafeCopy(info->name, sizeof(info->name), device->name);
    uStrSafeCopy(info->deviceMac, sizeof(info->deviceMac), device->mac);
    uStrSafeCopy(info->number, sizeof(info->number), device->sipNumber);
    info->line = line;
    info->source = DOORACCESS_SOURCE_SERVER;

    for (i = 0; i < PNP_MQTT_DOORS_MUN_MAX; i++) 
    {
        switch (device->egsDoors[i].egsDoorNo) 
        {
            case 1:
                uStrSafeCopy(info->lockName, sizeof(info->lockName), device->egsDoors[i].egsDoorName);
                uStrSafeCopy(info->accessCode, sizeof(info->accessCode), device->egsDoors[i].egsDoorDtmf);
                uStrSafeCopy(info->password, sizeof(info->password), device->egsDoors[i].egsDoorDtmf);
                break;

            case 2:
                uStrSafeCopy(info->lock2Name, sizeof(info->lock2Name), device->egsDoors[i].egsDoorName);
                uStrSafeCopy(info->lock2AccessCode, sizeof(info->lock2AccessCode), device->egsDoors[i].egsDoorDtmf);
                uStrSafeCopy(info->lock2Password, sizeof(info->lock2Password), device->egsDoors[i].egsDoorDtmf);
                break;

            default:
                break;
        }
    }
    
    return;
}


STATIC void addDoorAccessAndUpdateLocation(doorAccessInfo_t *doorAccessInfo, 
                                           pnpMqttDeviceManagerInfo_t *device,
                                           fcmsPnpDbInfo_t *dbInfo)
{
    addDoorAccessResult_e addResult = DOORACCESS_ADD_ERROR;
    bool_t firstAddSuccess = FALSE;
    char firstIdStr[32] = {0};

    addResult = addDoorAccess(doorAccessInfo);
    if (DOORACCESS_ADD_SUCCESS == addResult && doorAccessInfo->id > 0) 
    {
        snprintf(firstIdStr, sizeof(firstIdStr), "%d", doorAccessInfo->id);

        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), FCMS_PNP_LOCALTION_ACCESS);
        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), firstIdStr);
        firstAddSuccess = TRUE;
    }

    // 重置并准备第二次添加（P2P模式）
    doorAccessInfo->id = 0;
    doorAccessInfo->line = DOOR_PHONE_LIST_P2P;
    uStrSafeCopy(doorAccessInfo->number, sizeof(doorAccessInfo->number), device->ip);
    
    addResult = addDoorAccess(doorAccessInfo);
    if (DOORACCESS_ADD_SUCCESS == addResult && doorAccessInfo->id > 0) 
    {
        char secondIdStr[32] = {0};
        snprintf(secondIdStr, sizeof(secondIdStr), "%d", doorAccessInfo->id);

        if (firstAddSuccess) 
        {
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ",");
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), secondIdStr);
        } 
        else 
        {
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), FCMS_PNP_LOCALTION_ACCESS);
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), secondIdStr);
        }
    }
    
    if (firstAddSuccess || (DOORACCESS_ADD_SUCCESS == addResult))
    {
        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ";");
    }

    return;
}


// 处理非公共EGS设备的绑定
STATIC void processNonPublicEgsBindInfo(pnpMqttDeviceManagerInfo_t *device, 
                                       fcmsPnpDbInfo_t *dbInfo, 
                                       fcmsPnpBindInfo_t *bindInfo)
{
    // 处理联系人绑定回调
    if (gfcmsPnpBindHandle.onFcmsPnpContactHandleCb) 
    {
        fcmsPnpBindCallInfoGet(bindInfo, dbInfo);

        uStrSafeCopy(bindInfo->newName, sizeof(bindInfo->newName), device->name);
        bindInfo->deviceType = device->type;
        bindInfo->appType = device->appType;

        gfcmsPnpBindHandle.onFcmsPnpContactHandleCb(FCMS_PNP_SET, bindInfo);

        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), bindInfo->location);
        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ";");

        memset(bindInfo, 0, sizeof(*bindInfo));
    }

    // 处理RTSP绑定回调
    if (0 != strlen(dbInfo->ip) && 0 != strlen(dbInfo->username) && 0 != strlen(dbInfo->password) &&
        gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb) 
    {
        snprintf(bindInfo->newInfo, sizeof(bindInfo->newInfo), 
                "rtsp://%s:%s@%s/h264/stream.live0", dbInfo->username, dbInfo->password, dbInfo->ip);
        uStrSafeCopy(bindInfo->newName, sizeof(bindInfo->newName), device->name);

        gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_SET, bindInfo);

        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), bindInfo->location);
        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ";");
    }

    return;
}


STATIC void processOpenDoorHandleAndLocation(mqttEgsDoorInfo_t *doors,
                                            fcmsPnpDbInfo_t *dbInfo,
                                            pnpMqttDeviceManagerInfo_t *device,
                                            fcmsPnpBindInfo_t *bindInfo)
{
    const char* prefix = FCMS_PNP_LOCALTION_DOOR;
    const char* separator = PNP_DOOR_SEPARATOR;
    const char* noAccess = PNP_DOOR_NO_ACCESS;
    int32_t validCount = 0;
    int32_t i = 0;

    for (i = 0; i < PNP_MQTT_DOORS_MUN_MAX; i++) 
    {
        const char* content = noAccess;
        if (strlen(doors[i].egsDoorDtmf) > 0) 
        {
            memset(bindInfo, 0, sizeof(*bindInfo));

            doorAccessUrlCreateParams accessParams = {
                .doorUsername = dbInfo->doorUsername,
                .doorPasswd = dbInfo->doorPassword,
                .ip = dbInfo->ip,
                .accessCode = doors[i].egsDoorDtmf
            };
            
            doorAccessUrlCreate(bindInfo->newInfo, sizeof(bindInfo->newInfo), &accessParams);
            
            uStrSafeCopy(bindInfo->newName, sizeof(bindInfo->newName), device->name);
            uStrSafeCat(bindInfo->newName, sizeof(bindInfo->newName), doors[i].egsDoorName);

            gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_SET, bindInfo);

            if (strlen(bindInfo->location) > 0) 
            {
                content = bindInfo->location;

                content += strlen(prefix);
            }
        }

        // 拼接location
        if (validCount == 0) 
        {
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), prefix);
        } 
        else 
        {
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), separator);
        }
        uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), content);
        validCount++;
    }
    uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ";");

    return;
}


// 处理门禁设备
STATIC void processDoorPhonePnpDeviceAdd(pnpMqttDeviceManagerInfo_t *device, fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo, pnpMqttBaseInfoChangeInfo_t *baseInfo) 
{
    pnpMqttGroupMemberInfo_t *member = NULL;

    while (NULL != uListGet(device->groupMemberList, 0)) 
    {
        member = (pnpMqttGroupMemberInfo_t *)uListRemove(device->groupMemberList, 0);

        int32_t id = fcmsPnpGetIdByMac(member->mac);

        if (0 < id) 
        {
            uStrSafeCopy(baseInfo->ip, sizeof(baseInfo->ip), member->ip);
            uStrSafeCopy(baseInfo->mac, sizeof(baseInfo->mac), member->mac);
            uStrSafeCopy(baseInfo->bluetoothMac, sizeof(baseInfo->bluetoothMac), device->bluetoothMac);
            fcmsPnpBaseInfoUpdateMsgSend(baseInfo);

            memset(baseInfo, 0, sizeof(*baseInfo));
        } 
        else 
        {
            uStrSafeCopy(dbInfo->mac, sizeof(dbInfo->mac), member->mac);
            uStrSafeCopy(dbInfo->sip, sizeof(dbInfo->sip), member->sipNumber);
            uStrSafeCopy(dbInfo->ip, sizeof(dbInfo->ip), member->ip);
            dbInfo->deviceType = member->type;
            dbInfo->callMode = gCallMode;
            dbInfo->source = FCMS_PNP_SOURCE_CLOUD;
            fcmsPnpInfoAdd(dbInfo);

            if (gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb) 
            {
                fcmsPnpBindCallInfoGet(bindInfo, dbInfo);
                uStrSafeCopy(bindInfo->newName, sizeof(bindInfo->newName), device->name);
                gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb(FCMS_PNP_SET, bindInfo);
                uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), bindInfo->location);
                uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ";");
                memset(baseInfo, 0, sizeof(*baseInfo));
            }
        }

        uFree(member);
        fcmsPnpInfoSetById(dbInfo->id, dbInfo);
        memset(dbInfo, 0, sizeof(*dbInfo));
    }
    freeGroupMemberList(device->groupMemberList);
    device->groupMemberList = NULL;

    return;
}


STATIC void processH501XPnpDeviceAdd(pnpMqttDeviceManagerInfo_t *device, fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo, pnpMqttBaseInfoChangeInfo_t *baseInfo) 
{
    pnpMqttGroupMemberInfo_t *member = NULL;
    while (NULL != uListGet(device->groupMemberList, 0)) 
    {
        member = (pnpMqttGroupMemberInfo_t *)uListRemove(device->groupMemberList, 0);
        int32_t id = fcmsPnpGetIdByMac(member->mac);

        if (0 < id) 
        {
            uStrSafeCopy(baseInfo->ip, sizeof(baseInfo->ip), member->ip);
            uStrSafeCopy(baseInfo->mac, sizeof(baseInfo->mac), member->mac);
            fcmsPnpBaseInfoUpdateMsgSend(baseInfo);
            memset(baseInfo, 0, sizeof(*baseInfo));
        } 
        else 
        {
            uStrSafeCopy(dbInfo->mac, sizeof(dbInfo->mac), member->mac);
            uStrSafeCopy(dbInfo->sip, sizeof(dbInfo->sip), member->sipNumber);
            uStrSafeCopy(dbInfo->ip, sizeof(dbInfo->ip), member->ip);
            dbInfo->callMode = gCallMode;
            dbInfo->source = FCMS_PNP_SOURCE_CLOUD;
            fcmsPnpInfoAdd(dbInfo);

            if (gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb) 
            {
                fcmsPnpBindCallInfoGet(bindInfo, dbInfo);
                bindInfo->deviceType = device->type;
                uStrSafeCopy(bindInfo->newName, sizeof(bindInfo->newName), device->name);
                gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_SET, bindInfo);
                uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), bindInfo->location);
                uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ";");
                memset(bindInfo, 0, sizeof(*bindInfo));
            }
        }

        uFree(member);
        fcmsPnpInfoSetById(dbInfo->id, dbInfo);
        memset(dbInfo, 0, sizeof(*dbInfo));
    }
    freeGroupMemberList(device->groupMemberList);
    device->groupMemberList = NULL;

    return;
}

/**
 * @brief 将公共门禁下发字段同步到 PNP 数据库结构体
 */
STATIC void syncPublicEgsDbInfoFields(pnpMqttDeviceManagerInfo_t *device, fcmsPnpDbInfo_t *dbInfo)
{
    uStrSafeCopy(dbInfo->deviceName, sizeof(dbInfo->deviceName), device->name);
    uStrSafeCopy(dbInfo->ip, sizeof(dbInfo->ip), device->ip);
    uStrSafeCopy(dbInfo->username, sizeof(dbInfo->username), device->username);
    uStrSafeCopy(dbInfo->password, sizeof(dbInfo->password), device->password);
    uStrSafeCopy(dbInfo->doorUsername, sizeof(dbInfo->doorUsername), device->doorUsername);
    uStrSafeCopy(dbInfo->doorPassword, sizeof(dbInfo->doorPassword), device->doorPassword);
    uStrSafeCopy(dbInfo->sip, sizeof(dbInfo->sip), device->sipNumber);
}

/**
 * @brief 公共门禁按 allowMonitorDevice 增删改 RTSP 监控绑定
 */
STATIC void processPublicEgsMonitorBind(pnpMqttDeviceManagerInfo_t *device,
                                        fcmsPnpDbInfo_t *dbInfo,
                                        fcmsPnpBindInfo_t *bindInfo)
{
    char *locationPtr = NULL;
    char oldUsername[FCMS_PNP_USERNAME_LEN] = {0};
    char oldPassword[FCMS_PNP_PASSWORD_LEN] = {0};
    char oldIp[FCMS_PNP_IP_LEN] = {0};
    char oldName[FCMS_PNP_NAME_LEN] = {0};
    bool_t hasRtspLocation = FALSE;

    if (NULL == device || NULL == dbInfo || NULL == bindInfo || TRUE != device->isPublicEgs)
    {
        return;
    }

    locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_RTSP);
    hasRtspLocation = (NULL != locationPtr);

    if (FCMS_PNP_ALLOW_MONITOR_DEVICE_ON == device->allowMonitorDevice)
    {
        if (0 == strlen(device->ip) || 0 == strlen(device->username) || 0 == strlen(device->password))
        {
            logWarn(gFcmsPnpLogName, "%s public egs mac[%s] allowMonitor=1 but rtsp creds incomplete",
                    __FUNCTION__, device->mac);
            syncPublicEgsDbInfoFields(device, dbInfo);
            return;
        }

        if (NULL == gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
        {
            logWarn(gFcmsPnpLogName, "%s rtsp callback NULL mac[%s]", __FUNCTION__, device->mac);
            syncPublicEgsDbInfoFields(device, dbInfo);
            return;
        }

        memset(bindInfo, 0, sizeof(*bindInfo));
        snprintf(bindInfo->newInfo, sizeof(bindInfo->newInfo),
                 "rtsp://%s:%s@%s/h264/stream.live0",
                 device->username, device->password, device->ip);
        uStrSafeCopy(bindInfo->newName, sizeof(bindInfo->newName), device->name);

        if (hasRtspLocation)
        {
            uStrSafeCopy(oldUsername, sizeof(oldUsername), dbInfo->username);
            uStrSafeCopy(oldPassword, sizeof(oldPassword), dbInfo->password);
            uStrSafeCopy(oldIp, sizeof(oldIp), dbInfo->ip);
            uStrSafeCopy(oldName, sizeof(oldName), dbInfo->deviceName);

            fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_RTSP,
                                 bindInfo->location, sizeof(bindInfo->location));
            snprintf(bindInfo->oldInfo, sizeof(bindInfo->oldInfo),
                     "rtsp://%s:%s@%s/h264/stream.live0",
                     oldUsername, oldPassword, oldIp);
            uStrSafeCopy(bindInfo->oldName, sizeof(bindInfo->oldName), oldName);
            gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_MODIFY, bindInfo);
        }
        else
        {
            gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_SET, bindInfo);
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), bindInfo->location);
            uStrSafeCat(dbInfo->location, sizeof(dbInfo->location), ";");
        }

        syncPublicEgsDbInfoFields(device, dbInfo);
        logInfo(gFcmsPnpLogName, "%s public egs monitor enabled mac[%s] location[%s]",
                __FUNCTION__, device->mac, dbInfo->location);
    }
    else if (hasRtspLocation)
    {
        if (NULL != gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
        {
            memset(bindInfo, 0, sizeof(*bindInfo));
            fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_RTSP,
                                 bindInfo->location, sizeof(bindInfo->location));
            rtspDelSpecialHandle(dbInfo, bindInfo);
            gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_DEL, bindInfo);
        }
        fcmsPnpLocationSegmentRemove(dbInfo->location, FCMS_PNP_LOCALTION_RTSP);
        syncPublicEgsDbInfoFields(device, dbInfo);
        logInfo(gFcmsPnpLogName, "%s public egs monitor disabled mac[%s] location[%s]",
                __FUNCTION__, device->mac, dbInfo->location);
    }
    else
    {
        syncPublicEgsDbInfoFields(device, dbInfo);
    }

    memset(bindInfo, 0, sizeof(*bindInfo));
}


// 处理室内机设备
STATIC void processIndoorPnpDeviceAdd(pnpMqttDeviceManagerInfo_t *device, fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo, doorAccessInfo_t *doorAccessInfo) 
{
    int32_t id = fcmsPnpGetIdByMac(device->mac);
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    bool_t deviceIsDoorphone = TRUE;

    if (0 < id) 
    {
        if (TRUE == device->isPublicEgs)
        {
            if (OK == fcmsPnpInfoGetByMac(device->mac, dbInfo))
            {
                processPublicEgsMonitorBind(device, dbInfo, bindInfo);
                fcmsPnpInfoSetById(dbInfo->id, dbInfo);
            }
            else
            {
                logWarn(gFcmsPnpLogName, "%s public egs mac[%s] exists id=%d but getByMac failed",
                        __FUNCTION__, device->mac, id);
            }
            memset(dbInfo, 0, sizeof(*dbInfo));
            memset(bindInfo, 0, sizeof(*bindInfo));
        }
        else
        {
            uStrSafeCopy(baseInfo.ip, sizeof(baseInfo.ip), device->ip);
            uStrSafeCopy(baseInfo.mac, sizeof(baseInfo.mac), device->mac);
            uStrSafeCopy(baseInfo.username, sizeof(baseInfo.username), device->username);
            uStrSafeCopy(baseInfo.password, sizeof(baseInfo.password), device->password);
            uStrSafeCopy(baseInfo.doorUsername, sizeof(baseInfo.doorUsername), device->doorUsername);
            uStrSafeCopy(baseInfo.doorPassword, sizeof(baseInfo.doorPassword), device->doorPassword);
            uStrSafeCopy(baseInfo.name, sizeof(baseInfo.name), device->name);
            uStrSafeCopy(baseInfo.bluetoothMac, sizeof(baseInfo.bluetoothMac), device->bluetoothMac);

            fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
        }
    } 
    else 
    {
        uStrSafeCopy(dbInfo->deviceName, sizeof(dbInfo->deviceName), device->name);
        uStrSafeCopy(dbInfo->mac, sizeof(dbInfo->mac), device->mac);
        uStrSafeCopy(dbInfo->sip, sizeof(dbInfo->sip), device->sipNumber);
        uStrSafeCopy(dbInfo->ip, sizeof(dbInfo->ip), device->ip);
        uStrSafeCopy(dbInfo->username, sizeof(dbInfo->username), device->username);
        uStrSafeCopy(dbInfo->password, sizeof(dbInfo->password), device->password);
        uStrSafeCopy(dbInfo->doorUsername, sizeof(dbInfo->doorUsername), device->doorUsername);
        uStrSafeCopy(dbInfo->doorPassword, sizeof(dbInfo->doorPassword), device->doorPassword);
        dbInfo->callMode = gCallMode;
        dbInfo->source = FCMS_PNP_SOURCE_CLOUD;
        dbInfo->deviceType = device->type;
        fcmsPnpInfoAdd(dbInfo);

        initDoorAccessInfo(doorAccessInfo, device, DOOR_PHONE_LIST_AUTO);

        //判断是否是门禁设备
        if(strlen(doorAccessInfo->accessCode) > 0 || strlen(doorAccessInfo->lock2AccessCode) > 0)
        {
            deviceIsDoorphone = TRUE;
        }
        else
        {
            deviceIsDoorphone = FALSE;
        }

        if(deviceIsDoorphone == TRUE)
        {
            addDoorAccessAndUpdateLocation(doorAccessInfo, device, dbInfo);
        }

        if (!device->isPublicEgs) 
        {
            processNonPublicEgsBindInfo(device, dbInfo, bindInfo);
        }

        bool_t hasVaildDtmf = hasValidEgsDoorDtmf(device->egsDoors, PNP_MQTT_DOORS_MUN_MAX);

        if (0 != strlen(dbInfo->ip) && 0 != strlen(dbInfo->doorUsername) && 0 != strlen(dbInfo->doorPassword) &&
            hasVaildDtmf && gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb && (deviceIsDoorphone == TRUE)) 
        {
            processOpenDoorHandleAndLocation(device->egsDoors, dbInfo, device, bindInfo);
        }

        processPublicEgsMonitorBind(device, dbInfo, bindInfo);

        fcmsPnpInfoSetById(dbInfo->id, dbInfo);
        memset(dbInfo, 0, sizeof(*dbInfo));
    }

    return;
}


STATIC status_t fcmsPnpDeviceAddProcess(ulist_t *deviceManageList) 
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    pnpMqttDeviceManagerInfo_t *deviceManageInfo = NULL;
    status_t ret = ERROR;
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();
    doorAccessInfo_t doorAccessInfo = {0};

    while (NULL != (deviceManageInfo = (pnpMqttDeviceManagerInfo_t *)uListRemove(deviceManageList, 0))) 
    {
        if (deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE) 
        {
            processDoorPhonePnpDeviceAdd(deviceManageInfo, &dbInfo, &bindInfo, &baseInfo);
        } 
        else if (deviceType == PNP_DEVICE_CLIENT_INDOORS) 
        {
            processIndoorPnpDeviceAdd(deviceManageInfo, &dbInfo, &bindInfo, &doorAccessInfo);
        } 
        else if (deviceType == PNP_PNP_DEVICE_CLIENT_H501X) 
        {
            processH501XPnpDeviceAdd(deviceManageInfo, &dbInfo, &bindInfo, &baseInfo);
        } 
        else 
        {
            //do nothing
        }

        freeGroupMemberList(deviceManageInfo->groupMemberList);
        deviceManageInfo->groupMemberList = NULL;
        uFree(deviceManageInfo);
        deviceManageInfo = NULL;
    }
    ret = configSave();
    if (ret) {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__, configErrNoGet());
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
 * RTSP的特殊处理：拼接RTSP URL
 */
STATIC void rtspDelSpecialHandle(fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo) 
{
    snprintf(bindInfo->newInfo, sizeof(bindInfo->newInfo), 
            "rtsp://%s:%s@%s/h264/stream.live0", dbInfo->username, dbInfo->password, dbInfo->ip);

    return;
}

STATIC void ipcCloudRtspDelSpecialHandle(fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo)
{
    uStrSafeCopy(bindInfo->newInfo, sizeof(bindInfo->newInfo), dbInfo->ip);
}

/**
 * @brief 释放云端下发的 IPC 摄像头 list
 */
STATIC status_t fcmsPnpIpcCameraListFree(ulist_t *infoList)
{
    pnpMqttIpcCameraInfo_t *cam = NULL;

    while (NULL != (cam = (pnpMqttIpcCameraInfo_t *)uListRemove(infoList, 0)))
    {
        uFree(cam);
        cam = NULL;
    }
    uListUninit(infoList);
    infoList = NULL;
    return OK;
}

/**
 * @brief 深拷贝云端下发的 IPC 摄像头 list，避免跨模块共享所有权
 */
STATIC ulist_t *fcmsPnpIpcCameraListDup(ulist_t *infoList)
{
    pnpMqttIpcCameraInfo_t *srcCam = NULL;
    pnpMqttIpcCameraInfo_t *dstCam = NULL;
    ulist_t *dupList = NULL;
    int32_t listSize = 0;
    int32_t i = 0;

    if (NULL == infoList)
    {
        return NULL;
    }

    dupList = uListInit(FALSE);
    if (NULL == dupList)
    {
        return NULL;
    }

    listSize = uListSize(infoList);
    for (i = 0; i < listSize; i++)
    {
        srcCam = (pnpMqttIpcCameraInfo_t *)uListGet(infoList, i);
        if (NULL == srcCam)
        {
            continue;
        }

        dstCam = (pnpMqttIpcCameraInfo_t *)uMalloc(sizeof(pnpMqttIpcCameraInfo_t));
        if (NULL == dstCam)
        {
            fcmsPnpIpcCameraListFree(dupList);
            return NULL;
        }

        memset(dstCam, 0, sizeof(*dstCam));
        uStrSafeCopy(dstCam->url, sizeof(dstCam->url), srcCam->url);
        uStrSafeCopy(dstCam->refid, sizeof(dstCam->refid), srcCam->refid);
        uStrSafeCopy(dstCam->name, sizeof(dstCam->name), srcCam->name);
        uListAppend(dupList, (addr_t)dstCam);
    }

    return dupList;
}


/**
 * 门相关特殊处理函数：解析门编号、生成访问URL、循环触发门删除回调
 *
 * @param dbInfo 设备数据库信息
 * @param bindInfo 绑定信息
 */
STATIC void doorAccessDelSpecialHandle(fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo) 
{
    int32_t egsDoorsLocation[PNP_MQTT_DOORS_MUN_MAX] = {0};
    int32_t egsDoorsNum = 0;
    ulist_t *doorAccessList = NULL;
    doorAccessInfo_t *doorAccess = NULL;
    int index = 0;
    int i = 0;
    char *locationPtr = NULL;


    logInfo(gFcmsPnpLogName, "%s dbInfo->source is %d", __FUNCTION__, dbInfo->source);
    if (FCMS_PNP_SOURCE_LOCAL == dbInfo->source)
    {
        snprintf(bindInfo->newInfo,sizeof(bindInfo->newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",dbInfo->doorUsername,dbInfo->doorPassword,dbInfo->ip);
        return;
    }
    
    egsDoorsNum = parseDoorNumbers(bindInfo->location, egsDoorsLocation, PNP_MQTT_DOORS_MUN_MAX);

    if (egsDoorsNum > PNP_MQTT_DOORS_MUN_MAX) 
    {
        egsDoorsNum = PNP_MQTT_DOORS_MUN_MAX;
    }

    pfmDoorAccessListGetByMac(dbInfo->mac, &doorAccessList);

    int32_t listSize = uListSize(doorAccessList);

    for(i = 0; i < listSize; i++)
    {
        doorAccess = (doorAccessInfo_t *) uListRemove(doorAccessList, 0);
        if(doorAccess != NULL)
        {
            if(0 == i)
            {
                for (index = 0; index < egsDoorsNum; index++) 
                {
                    if (egsDoorsLocation[index] == atoi(PNP_DOOR_NO_ACCESS)) 
                    {
                        continue;
                    }

                    snprintf(bindInfo->location, sizeof(bindInfo->location), "%d", egsDoorsLocation[index]);
                    const char *accessCode = (index == 0) ? doorAccess->accessCode : doorAccess->lock2AccessCode;

                    doorAccessUrlCreateParams accessParams = {
                        .doorUsername = dbInfo->doorUsername,
                        .doorPasswd   = dbInfo->doorPassword,
                        .ip           = dbInfo->ip,
                        .accessCode   = accessCode
                    };

                    doorAccessUrlCreate(bindInfo->newInfo, sizeof(bindInfo->newInfo), &accessParams);
                    
                    if (gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb) 
                    {
                        gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_DEL, bindInfo);
                    }
                }   
            }
            delDoorAccess(doorAccess->id);
        }
        uFree(doorAccess); 
    }
    pfmDoorAccessListFree(doorAccessList);

    return;
}


STATIC void accessDelSpecialHandle(fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo) 
{
    ulist_t *doorAccessList = NULL;
    doorAccessInfo_t *doorAccess = NULL;
    int i = 0;
    
    pfmDoorAccessListGetByMac(dbInfo->mac, &doorAccessList);

    int32_t listSize = uListSize(doorAccessList);

    for(i = 0; i < listSize; i++)
    {
        doorAccess = (doorAccessInfo_t *) uListRemove(doorAccessList, 0);
        if(doorAccess != NULL)
        {
            delDoorAccess(doorAccess->id);
        }
        uFree(doorAccess); 
    }
    pfmDoorAccessListFree(doorAccessList);

    return;
}


/**
 * 通用处理函数：解析location信息并触发对应配置的删除操作
 *
 * @param dbInfo       设备数据库信息结构体指针
 * @param bindInfo     绑定信息结构体指针
 * @param keyword      配置类型关键字（如FCMS_PNP_LOCALTION_CONTACTS)
 * @param callback     配置删除的回调函数指针
 * @param specialHandle 特殊处理函数指针，用于处理特定配置的额外逻辑
 */
STATIC void processPnpDeviceDel(fcmsPnpDbInfo_t *dbInfo, fcmsPnpBindInfo_t *bindInfo, const char *keyword,
                                void (*callback)(fcmsPnpAction_e, fcmsPnpBindInfo_t*),
                                void (*specialHandle)(fcmsPnpDbInfo_t*, fcmsPnpBindInfo_t*)) 
{

    char *locationPtr = strstr(dbInfo->location, keyword);
    if (locationPtr == NULL) 
    {
        return;
    }

    memset(bindInfo->location, 0, sizeof(bindInfo->location));
    fcmsPnpLocationParse(locationPtr, keyword, bindInfo->location, sizeof(bindInfo->location));

    if (specialHandle != NULL) 
    {
        specialHandle(dbInfo, bindInfo);
    }

    if (callback != NULL) 
    {
        callback(FCMS_PNP_DEL, bindInfo);
    }

    return;
}


/**
 * @brief 云端下发 IPC 摄像头列表：按 refid 新增或更新并同步 RTSP 绑定与数据库
 */
STATIC status_t fcmsPnpIpcCameraUpsertListProcess(fcmsPnpIpcCameraManageInfo_t *ipcManage)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    pnpMqttIpcCameraInfo_t *item = NULL;
    int32_t id = 0;
    status_t ret = OK;
    status_t saveRet = ERROR;
    char *locationPtr = NULL;
    ulist_t *list = NULL;

    if (NULL == ipcManage || NULL == ipcManage->ipcCameraList)
    {
        logError(gFcmsPnpLogName, "%s invalid param", __FUNCTION__);
        return ERROR;
    }

    list = ipcManage->ipcCameraList;
    while (NULL != uListGet(list, 0))
    {
        item = (pnpMqttIpcCameraInfo_t *)uListRemove(list, 0);
        if (NULL == item)
        {
            break;
        }
        memset(&dbInfo, 0, sizeof(dbInfo));
        memset(&bindInfo, 0, sizeof(bindInfo));
        id = fcmsPnpGetIdByMac(item->refid);
        if (0 < id)
        {
            if (OK != fcmsPnpInfoGetByMac(item->refid, &dbInfo))
            {
                uFree(item);
                ret = ERROR;
                continue;
            }
            if (FCMS_PNP_DEVICE_IP_CAMERA != (fcmsPnpDeviceType_e)dbInfo.deviceType)
            {
                logWarn(gFcmsPnpLogName, "%s refid=%s exists as other type", __FUNCTION__, item->refid);
                uFree(item);
                continue;
            }
            locationPtr = strstr(dbInfo.location, FCMS_PNP_LOCALTION_RTSP);
            if (locationPtr)
            {
                fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_RTSP, bindInfo.location, sizeof(bindInfo.location));
            }
            uStrSafeCopy(bindInfo.oldInfo, sizeof(bindInfo.oldInfo), dbInfo.ip);
            uStrSafeCopy(bindInfo.newInfo, sizeof(bindInfo.newInfo), item->url);
            uStrSafeCopy(bindInfo.oldName, sizeof(bindInfo.oldName), dbInfo.deviceName);
            uStrSafeCopy(bindInfo.newName, sizeof(bindInfo.newName), item->name);
            bindInfo.deviceType = PNP_DEVICE_CLIENT_IP_CAMERA;
            if (gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_MODIFY, &bindInfo);
            }
            uStrSafeCopy(dbInfo.ip, sizeof(dbInfo.ip), item->url);
            uStrSafeCopy(dbInfo.deviceName, sizeof(dbInfo.deviceName), item->name);
            if ('\0' != bindInfo.location[0])
            {
                snprintf(dbInfo.location, sizeof(dbInfo.location), "%s%s;",
                         FCMS_PNP_LOCALTION_RTSP, bindInfo.location);
            }
            fcmsPnpInfoSetById(id, &dbInfo);
        }
        else
        {
            uStrSafeCopy(dbInfo.mac, sizeof(dbInfo.mac), item->refid);
            dbInfo.source = FCMS_PNP_SOURCE_CLOUD;
            dbInfo.deviceType = FCMS_PNP_DEVICE_IP_CAMERA;
            uStrSafeCopy(dbInfo.deviceName, sizeof(dbInfo.deviceName), item->name);
            uStrSafeCopy(dbInfo.ip, sizeof(dbInfo.ip), item->url);
            dbInfo.callMode = gCallMode;
            fcmsPnpInfoAdd(&dbInfo);
            uStrSafeCopy(bindInfo.newInfo, sizeof(bindInfo.newInfo), item->url);
            uStrSafeCopy(bindInfo.newName, sizeof(bindInfo.newName), item->name);
            bindInfo.deviceType = PNP_DEVICE_CLIENT_IP_CAMERA;
            if (gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb(FCMS_PNP_SET, &bindInfo);
                uStrSafeCat(dbInfo.location, sizeof(dbInfo.location), bindInfo.location);
                uStrSafeCat(dbInfo.location, sizeof(dbInfo.location), ";");
            }
            fcmsPnpInfoSetById(dbInfo.id, &dbInfo);
        }
        uFree(item);
        item = NULL;
    }
    uListUninit(list);
    ipcManage->ipcCameraList = NULL;

    saveRet = configSave();
    if (saveRet)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error code=%d", __FUNCTION__, configErrNoGet());
    }
    return ret;
}

/**
 * @brief 云端下发 IPC 摄像头－删除处理
 */
STATIC status_t fcmsPnpIpcCameraDelProcess(fcmsPnpIpcCameraManageInfo_t *ipcManage)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    pnpMqttIpcCameraInfo_t *item = NULL;
    status_t saveRet = ERROR;
    ulist_t *list = NULL;

    if (NULL == ipcManage || NULL == ipcManage->ipcCameraList)
    {
        logError(gFcmsPnpLogName, "%s invalid param", __FUNCTION__);
        return ERROR;
    }

    list = ipcManage->ipcCameraList;
    while (NULL != uListGet(list, 0))
    {
        item = (pnpMqttIpcCameraInfo_t *)uListRemove(list, 0);
        if (NULL == item)
        {
            break;
        }
        memset(&dbInfo, 0, sizeof(dbInfo));
        memset(&bindInfo, 0, sizeof(bindInfo));
        if (OK != fcmsPnpInfoGetByMac(item->refid, &dbInfo))
        {
            uFree(item);
            continue;
        }
        if (FCMS_PNP_DEVICE_IP_CAMERA != (fcmsPnpDeviceType_e)dbInfo.deviceType)
        {
            logWarn(gFcmsPnpLogName, "%s refid=%s not ipc camera type", __FUNCTION__, item->refid);
            uFree(item);
            continue;
        }
        if (FCMS_PNP_SOURCE_CLOUD != dbInfo.source)
        {
            logWarn(gFcmsPnpLogName, "%s refid=%s source mismatch", __FUNCTION__, item->refid);
            uFree(item);
            continue;
        }
        processPnpDeviceDel(&dbInfo, &bindInfo, FCMS_PNP_LOCALTION_RTSP,
                            gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb, ipcCloudRtspDelSpecialHandle);
        fcmsPnpInfoDelById(dbInfo.id);
        uFree(item);
        item = NULL;
    }
    uListUninit(list);
    ipcManage->ipcCameraList = NULL;
    saveRet = configSave();
    if (saveRet)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error code=%d", __FUNCTION__, configErrNoGet());
    }
    return OK;
}

/**
 * @brief 主任务事件处理－云端下发 IPC 摄像头数据处理
 */
STATIC status_t fcmsPnpCloudIpcCameraHandle(fcmsPnpIpcCameraManageInfo_t *ipcManage)
{
    if (NULL == ipcManage || NULL == ipcManage->ipcCameraList)
    {
        logError(gFcmsPnpLogName, "%s invalid param", __FUNCTION__);
        return ERROR;
    }

    if (PNP_DEVICE_CLIENT_INDOORS != fcmsPnpDeviceTypeGet())
    {
        logWarn(gFcmsPnpLogName, "%s skip: not indoor device", __FUNCTION__);
        fcmsPnpIpcCameraListFree(ipcManage->ipcCameraList);
        ipcManage->ipcCameraList = NULL;
        return OK;
    }

    if (PNP_MQTT_LIST_SET == ipcManage->action)
    {
        fcmsPnpIpcCameraUpsertListProcess(ipcManage);
    }
    else if (PNP_MQTT_LIST_DEL == ipcManage->action)
    {
        fcmsPnpIpcCameraDelProcess(ipcManage);
    }
    else
    {
        logError(gFcmsPnpLogName, "%s unknown action = [%d]", __FUNCTION__,ipcManage->action);
        fcmsPnpIpcCameraListFree(ipcManage->ipcCameraList);
        ipcManage->ipcCameraList = NULL;
    }
    return OK;
}

status_t fcmsPnpIpcCameraMsgSend(ulist_t *infoList, pnpMqttListAction_e action)
{
    fcmsPnpMsgInfo_t msg;
    ulist_t *dupList = NULL;
    status_t ret = ERROR;

    if (NULL == infoList)
    {
        logError(gFcmsPnpLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fcmsPnpMsgInfo_t));
    msg.event = FCMS_PNP_IPC_CAMERA_EVENT;
    dupList = fcmsPnpIpcCameraListDup(infoList);
    if (NULL == dupList)
    {
        logError(gFcmsPnpLogName, "%s dup list error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.data.ipcCameraManage = (fcmsPnpIpcCameraManageInfo_t *)uMalloc(sizeof(fcmsPnpIpcCameraManageInfo_t));
    if (!msg.data.ipcCameraManage)
    {
        fcmsPnpIpcCameraListFree(dupList);
        logError(gFcmsPnpLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.data.ipcCameraManage->action = action;
    msg.data.ipcCameraManage->ipcCameraList = dupList;

    ret = fcmsPnpMsgSend(&msg);
    if (ret != OK)
    {
        fcmsPnpIpcCameraListFree(dupList);
        uFree(msg.data.ipcCameraManage);
        msg.data.ipcCameraManage = NULL;
        logError(gFcmsPnpLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}


/**
 * @brief 设备管理删除设备详细处理
 */
STATIC status_t fcmsPnpDeviceManageDelProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBindInfo_t *bindInfo,fcmsPnpSource_e source)
{
    status_t ret = ERROR;

    if (dbInfo->source != source)
    {
        logWarn(gFcmsPnpLogName, "%s dbInfo->source different clean source", __FUNCTION__);
        return OK;
    }

    if(FCMS_PNP_SOURCE_CLOUD == source)
    {
        fcmsPnpBindCallInfoGet(bindInfo,dbInfo);
    }
    else
    {
        uStrSafeCopy(bindInfo->newInfo,sizeof(bindInfo->newInfo),dbInfo->ip);
    }

    processPnpDeviceDel(dbInfo, bindInfo, FCMS_PNP_LOCALTION_CONTACTS, gfcmsPnpBindHandle.onFcmsPnpContactHandleCb, NULL);

    processPnpDeviceDel(dbInfo, bindInfo, FCMS_PNP_LOCALTION_DSS_CALL, gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb, NULL);

    processPnpDeviceDel(dbInfo, bindInfo, FCMS_PNP_LOCALTION_RTSP, gfcmsPnpBindHandle.onFcmsPnpRtspHandleCb, rtspDelSpecialHandle);

    processPnpDeviceDel(dbInfo, bindInfo, FCMS_PNP_LOCALTION_DOOR, gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb, doorAccessDelSpecialHandle);

    processPnpDeviceDel(dbInfo, bindInfo, FCMS_PNP_LOCALTION_ACCESS, NULL, accessDelSpecialHandle);

    processPnpDeviceDel(dbInfo, bindInfo, FCMS_PNP_LOCALTION_CONFERENCE, gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb, NULL);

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
            uStrSafeCopy(dbInfo.deviceMac, sizeof(dbInfo.deviceMac), listItem->deviceMac);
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

        id = fcmsPnpGetIdByDeviceMac(dbInfo.deviceMac);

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

            if(gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb)
            {
                uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),dbInfo.ip);
                uStrSafeCopy(bindInfo.newName,sizeof(bindInfo.newName),dbInfo.deviceName);
                gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb(FCMS_PNP_SET,&bindInfo);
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

/**
 * @brief 主任务事件处理-会议fddp获取数据处理
 */
STATIC status_t fcmsPnpFddpConferenceDeviceManageHandle(ulist_t *fddpList)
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
            uStrSafeCopy(dbInfo.deviceMac, sizeof(dbInfo.deviceMac), listItem->deviceMac);
            uStrSafeCopy(dbInfo.ip,sizeof(dbInfo.ip),listItem->response->ip);
            dbInfo.deviceType = listItem->response->deviceType;
            uStrSafeCopy(dbInfo.deviceName,sizeof(dbInfo.deviceName),listItem->response->deviceName);
            fddpDiscoveryInfoFree(listItem->response);
        }
        dbInfo.callMode = gCallMode;
        dbInfo.source = FCMS_PNP_CONFERENCE_LOCAL;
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

        id = fcmsPnpGetConfIdByDeviceMac(dbInfo.deviceMac);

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
            fcmsPnpConfInfoAdd(&dbInfo);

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

            fcmsPnpConfInfoSetById(dbInfo.id,&dbInfo);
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
 * @brief 解析字符串中的门编号列表，转换为整数数组
 * 
 * 例如："1,2,3" 会被解析为 [1, 2, 3]，非数字部分会被 atoi 自动处理（参考 atoi 规则）。
 * 
 * @param[in]  str       待解析的字符串
 * @param[out] arr       存储解析结果的整数数组
 * @param[in]  maxCount  数组的最大容量
 * 
 * @return int 实际解析到的整数数量（0 表示解析失败或无有效元素）
 */
int parseDoorNumbers(const char *str, int *arr, int maxCount)
{
    if (str == NULL || arr == NULL) return 0;

    char buf[128];
    strncpy(buf, str, sizeof(buf)-1);
    buf[sizeof(buf)-1] = '\0';

    int count = 0;
    char *saveptr;  // 用于保存分割状态的指针（线程安全的关键）
    char *token = strtok_r(buf, ",", &saveptr);  // 第一次调用：传入缓冲区和 saveptr

    while (token != NULL && count < maxCount)
    {
        arr[count++] = atoi(token);

        token = strtok_r(NULL, ",", &saveptr);
    }

    return count;
}


/**
 * @brief 局域网更新-ip和认证信息都改变
 */
STATIC void setLiftUserPasswd(int index, const char *username, const char *passwd)
{
    char itemName[NAME_LEN_MAX] = {0};

    if (index >= 1 && index <= LIFT_CONTROL_LIFT_MAX)
    {
        snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_USERNAME);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, username);

        snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PASSWD);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, passwd);
    }

    return;
}

STATIC void setDoorPhoneServerIp(int index, const char *ip)
{
    char itemName[NAME_LEN_MAX] = {0};

    if (ip == NULL)
        return;

    if (index >= 1 && index <= LIFT_CONTROL_LIFT_MAX)
    {
        snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_IP);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, ip);
    }
    
    return;
}

STATIC void setLiftHttpUrlConfig(const char *username, const char *password, const char *ip, int port,
                                  const char *mac, int index)
{
    char url[256] = {0};
    char itemName[NAME_LEN_MAX] = {0};
    int deviceLocation = configItemValueGetInteger(CONFIG_LC_MODULE, "", CONFIG_LC_DEVICE_LOCATION);

    snprintf(url, sizeof(url), "http://%s:%s@%s:%d/cgi-ec?floor=%d&cmd=ce&role=%s", username, password, ip, port, deviceLocation, mac);

    snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_HTTP_URL);

    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, url);
}


STATIC void fcmsPnpProcessLiftIpChange(fcmsPnpDbInfo_t *dbInfo, fcmsPnpBaseInfoUpdateInfo_t *updateInfo, char *locationPtr)
{
    fcmsPnpBindInfo_t bindInfo = {0};
    int32_t index = 0;
    bool_t liftControlConfigEqualDbInfo = FALSE;
    status_t ret = ERROR;
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();

    memset(&bindInfo, 0, sizeof(fcmsPnpBindInfo_t));
    fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_LIFT, bindInfo.location, sizeof(bindInfo.location));

    if(strlen(bindInfo.location) == 0)
    {
        logWarn(gFcmsPnpLogName, "%s bindInfo.location is NULL!", __FUNCTION__);
        return;
    }

    index = atoi(bindInfo.location);
    liftControlConfigEqualDbInfo = liftControlCheckConfigEqualsDbInfo(index, *dbInfo);

    if(!liftControlConfigEqualDbInfo)
        return;

    if(deviceType == PNP_DEVICE_CLIENT_INDOORS)
    {
        setLiftHttpUrlConfig(dbInfo->doorUsername, dbInfo->doorPassword, updateInfo->ip, dbInfo->port, dbInfo->mac, index);
        ret = configApply();
        if(ret)
        {
            logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__, configErrNoGet());
        }    
    }
    else if(deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE)
    {
        setDoorPhoneServerIp(index, updateInfo->ip);
        ret = configApply();
        if(ret)
        {
            logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__, configErrNoGet());
        }  
    }
}

// 通用函数：处理电梯配置更新
STATIC void fcmsPnpProcessLiftDoorAuthChange(fcmsPnpDbInfo_t *dbInfo,
                                     fcmsPnpBaseInfoUpdateInfo_t *updateInfo,
                                     char *locationPtr,
                                     bool_t useUpdateIp) // TRUE 使用 updateInfo->ip, FALSE 使用 dbInfo->ip
{
    fcmsPnpBindInfo_t bindInfo = {0};
    int32_t index = 0;
    status_t ret = ERROR;
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();
    bool_t liftControlConfigEqualDbInfo = FALSE;

    memset(&bindInfo, 0, sizeof(fcmsPnpBindInfo_t));
    fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_LIFT, bindInfo.location, sizeof(bindInfo.location));

    if(strlen(bindInfo.location) == 0)
    {
        logWarn(gFcmsPnpLogName, "%s bindInfo.location is NULL!", __FUNCTION__);
        return;
    }

    index = atoi(bindInfo.location);
    liftControlConfigEqualDbInfo = liftControlCheckConfigEqualsDbInfo(index, *dbInfo);

    if(!liftControlConfigEqualDbInfo)
        return;

    if(deviceType == PNP_DEVICE_CLIENT_INDOORS)
    {
        setLiftHttpUrlConfig(updateInfo->doorUsername, updateInfo->doorPassword,
                             useUpdateIp ? updateInfo->ip : dbInfo->ip,
                             dbInfo->port, dbInfo->mac, index);

        ret = configApply();
        if(ret)
        {
            logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__, configErrNoGet());
        }
    }
    else if(deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE)
    {
        setLiftUserPasswd(index, updateInfo->doorUsername, updateInfo->doorPassword);

        ret = configApply();
        if(ret)
        {
            logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__, configErrNoGet());
        }
    }
}


/**
 * 查找整数数组中第一个不等于目标值的元素索引
 * 
 * @param arr 整数数组
 * @param arrSize 数组长度
 * @param target 目标整数
 * @return 找到时返回索引（0开始），未找到返回 -1
 */
int findFirstIntNotEqual(const int* arr, size_t arrSize, int target) 
{
    int i = 0;

    if (arr == NULL || arrSize == 0) 
    {
        return -1;
    }

    for (i = 0; i < arrSize; i++) 
    {
        if (arr[i] != target) 
        {
            return i;
        }
    }

    return -1;
}


/**
 * @brief 处理门禁访问信息变更
 * 
 * 该函数用于在门禁设备的IP或Auth发生变更时，更新openDoor Url
 * 
 * @param[in] dbInfo       数据库信息结构体指针
 * @param[in] updateInfo   设备更新信息结构体指针
 * @param[in,out] bindInfo 设备绑定信息结构体指针
 * @param[in] locationPtr  门位置信息字符串指针，用于解析门的编号
 * @param[in] isIpChange   是否IpChange
 * @param[in] isAuthChange 是否AuthChange
 */
STATIC void fcmsPnpProcessDoorAccessInfoChange(fcmsPnpDbInfo_t *dbInfo, 
                                       fcmsPnpBaseInfoUpdateInfo_t *updateInfo, 
                                       fcmsPnpBindInfo_t *bindInfo, 
                                       char *locationPtr,
                                       bool_t isIpChange, 
                                       bool_t isAuthChange)
{
    int32_t egsDoorsLocation[PNP_MQTT_DOORS_MUN_MAX] = {0};
    int32_t egsDoorsNum = 0;
    ulist_t *doorAccessList = NULL;
    doorAccessInfo_t *doorAccess = NULL;
    int32_t index = -1;
    int i = 0;

    const char *newIp = isIpChange ? updateInfo->ip : dbInfo->ip;
    const char *oldIp = dbInfo->ip;
    const char *newUser = isAuthChange ? updateInfo->doorUsername : dbInfo->doorUsername;
    const char *oldUser = dbInfo->doorUsername;
    const char *newPwd = isAuthChange ? updateInfo->doorPassword : dbInfo->doorPassword;
    const char *oldPwd = dbInfo->doorPassword;

    fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_DOOR, bindInfo->location, sizeof(bindInfo->location));

    if (FCMS_PNP_SOURCE_LOCAL == dbInfo->source)
    {
        logInfo(gFcmsPnpLogName, "%s FCMS_PNP_SOURCE_LOCAL door FCMS_PNP_MODIFY!", __FUNCTION__);
        snprintf(bindInfo->newInfo,sizeof(bindInfo->newInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",newUser,newPwd,newIp);
        snprintf(bindInfo->oldInfo,sizeof(bindInfo->oldInfo),"http://%s:%s@%s/cgi-bin/ConfigManApp.com?key=F_LOCK&code=*",oldUser,oldPwd,oldIp);
        if(gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_MODIFY,bindInfo);
        }
        return;
    }

    egsDoorsNum = parseDoorNumbers(bindInfo->location, egsDoorsLocation, PNP_MQTT_DOORS_MUN_MAX);
    
    pfmDoorAccessListGetByMac(dbInfo->mac, &doorAccessList);

    int32_t listSize = uListSize(doorAccessList);

    for(i = 0; i < listSize; i++)
    {
        doorAccess = (doorAccessInfo_t *) uListRemove(doorAccessList, 0);
        if(doorAccess != NULL)
        {
            if (doorAccess->id > 0 && i == 0) 
            {
                int index = 0;
                for (index = 0; index < PNP_MQTT_DOORS_MUN_MAX; index++) 
                {
                    if(egsDoorsLocation[index] == atoi(PNP_DOOR_NO_ACCESS))
                    {
                        continue;
                    }

                    memset(bindInfo, 0, sizeof(fcmsPnpBindInfo_t));

                    snprintf(bindInfo->location, sizeof(bindInfo->location), "%d", egsDoorsLocation[index]);
                    const char *code = (index == 0) ? doorAccess->accessCode : doorAccess->lock2AccessCode;

                    // 1. 处理 newInfo：初始化新参数结构体并调用函数
                    doorAccessUrlCreateParams newAccessParams = {
                        .doorUsername = newUser,
                        .doorPasswd   = newPwd,
                        .ip           = newIp,
                        .accessCode   = code
                    };
                    doorAccessUrlCreate(bindInfo->newInfo, sizeof(bindInfo->newInfo), &newAccessParams);

                    // 2. 处理 oldInfo：初始化旧参数结构体并调用函数
                    doorAccessUrlCreateParams oldAccessParams = {
                        .doorUsername = oldUser,
                        .doorPasswd   = oldPwd,
                        .ip           = oldIp,
                        .accessCode   = code
                    };
                    doorAccessUrlCreate(bindInfo->oldInfo, sizeof(bindInfo->oldInfo), &oldAccessParams);

                    if (gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb) 
                    {
                        gfcmsPnpBindHandle.onFcmsPnpOpenDoorHandleCb(FCMS_PNP_MODIFY, bindInfo);
                    }
                }
            }
        }
        uFree(doorAccess); 
    }
    pfmDoorAccessListFree(doorAccessList);

    return;
}

/**
 * @brief 局域网更新-ip和认证信息都改变
 */
STATIC status_t fcmsPnpIpAndAuthChangeProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBaseInfoUpdateInfo_t *updateInfo,bool_t rtspAuthChange,bool_t doorAuthChange)
{
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    char *locationPtr = NULL;
    bool_t liftControlConfigEqualDbInfo = FALSE;
    char url[256] = {0};
    int32_t index = 0;
    int32_t deviceLocation = 0;
    char itemName[NAME_LEN_MAX] = {0};

#ifdef __FCMS_GROUP_CALL__
    (void)fcmsGroupCallLanDeviceIpSync(dbInfo->mac, updateInfo->ip);
#endif

    pnpMqttClientDeviceType_e deviceType = PNP_DEVICE_CLIENT_INDOORS;
    int i = 0;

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
            if(gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb(FCMS_PNP_MODIFY,&bindInfo);   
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

    if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_LIFT)))
    {
        fcmsPnpProcessLiftIpChange(dbInfo, updateInfo, locationPtr);

    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_DOOR)))
    {
        fcmsPnpProcessDoorAccessInfoChange(dbInfo, updateInfo, &bindInfo, locationPtr, TRUE, FALSE);
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_ACCESS)))
    {
        ulist_t *doorAccessList = NULL;
        doorAccessInfo_t *doorAccess = NULL;

        pfmDoorAccessListGetByMac(dbInfo->mac, &doorAccessList);

        int32_t listSize = uListSize(doorAccessList);

        for(i = 0; i < listSize; i++)
        {
            doorAccess = (doorAccessInfo_t *) uListRemove(doorAccessList, 0);
            if(doorAccess->line == DOOR_PHONE_LIST_P2P)
            {
                uStrSafeCopy(&doorAccess->number, sizeof(doorAccess->number), updateInfo->ip);
                setDoorAccessInfo(doorAccess);
            }
            uFree(doorAccess); 
        }
        pfmDoorAccessListFree(doorAccessList);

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
        if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_DOOR)))
        {
            fcmsPnpProcessDoorAccessInfoChange(dbInfo, updateInfo, &bindInfo, locationPtr, TRUE, TRUE);
        }
        else
        {
            //do nothing
        }

        if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_LIFT)))
        {
            fcmsPnpProcessLiftDoorAuthChange(dbInfo, updateInfo, locationPtr, TRUE);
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
    bool_t liftControlConfigEqualDbInfo = 0;
    char url[256] = {0};
    int32_t index = 0;
    int32_t deviceLocation = 0;
    char itemName[NAME_LEN_MAX] = {0};
    pnpMqttClientDeviceType_e deviceType = PNP_DEVICE_CLIENT_INDOORS;
    int i = 0; 

#ifdef __FCMS_GROUP_CALL__
    (void)fcmsGroupCallLanDeviceIpSync(dbInfo->mac, updateInfo->ip);
#endif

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
            if(gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb)
            {
                gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb(FCMS_PNP_MODIFY,&bindInfo);   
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

    if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_DOOR)))
    {
        fcmsPnpProcessDoorAccessInfoChange(dbInfo, updateInfo, &bindInfo, locationPtr, TRUE, FALSE);
    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_ACCESS)))
    {
        ulist_t *doorAccessList = NULL;
        doorAccessInfo_t *doorAccess = NULL;

        pfmDoorAccessListGetByMac(dbInfo->mac, &doorAccessList);

        int32_t listSize = uListSize(doorAccessList);

        for(i = 0; i < listSize; i++)
        {
            doorAccess = (doorAccessInfo_t *) uListRemove(doorAccessList, 0);
            if(doorAccess->line == DOOR_PHONE_LIST_P2P)
            {
                uStrSafeCopy(&doorAccess->number, sizeof(doorAccess->number), updateInfo->ip);
                setDoorAccessInfo(doorAccess);
            }
            uFree(doorAccess); 
        }
        pfmDoorAccessListFree(doorAccessList);

    }
    else
    {
        //do nothing
    }

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_CONFERENCE)))
    {
        memset(bindInfo.location,0,sizeof(bindInfo.location));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_CONFERENCE,bindInfo.location,sizeof(bindInfo.location));
        uStrSafeCopy(bindInfo.newInfo,sizeof(bindInfo.newInfo),updateInfo->ip);
        uStrSafeCopy(bindInfo.oldInfo,sizeof(bindInfo.oldInfo),dbInfo->ip);
        if(gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_MODIFY,&bindInfo);
        }
        uStrSafeCopy(dbInfo->ip,sizeof(dbInfo->ip),updateInfo->ip);
    }
    else
    {
        //do nothing
    }
    
    if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_LIFT)))
    {
        fcmsPnpProcessLiftIpChange(dbInfo, updateInfo, locationPtr);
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


STATIC status_t fcmsPnpPortChangeProcess(fcmsPnpDbInfo_t *dbInfo,fcmsPnpBaseInfoUpdateInfo_t *updateInfo)
{
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    char *locationPtr = NULL;
    bool_t liftControlConfigEqualDbInfo = 0;
    char url[256];
    char value[16];
    int32_t index = 0;
    int32_t deviceLocation = 0;
    char itemName[NAME_LEN_MAX] = {0};
    pnpMqttClientDeviceType_e deviceType;

    if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_LIFT)))
    {
        deviceType = fcmsPnpDeviceTypeGet();
        
        memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_LIFT,bindInfo.location,sizeof(bindInfo.location));
        if(strlen(bindInfo.location) != 0)
        {
            index = atoi(bindInfo.location);
            liftControlConfigEqualDbInfo = liftControlCheckConfigEqualsDbInfo(index, *dbInfo);

            if(liftControlConfigEqualDbInfo)
            {
                if(deviceType == PNP_DEVICE_CLIENT_INDOORS)
                {
                    setLiftHttpUrlConfig(dbInfo->doorUsername, dbInfo->doorPassword, dbInfo->ip, updateInfo->port, dbInfo->mac, index);

                    ret = configApply();
                    if(ret)
                    {
                        logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
                    } 
                }
                else if(deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE)
                {
                    if(index >= 1 && index <= LIFT_CONTROL_LIFT_MAX)
                    {
                        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PORT);
                        snprintf(value,sizeof(value),"%d", updateInfo->port);
                        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, value);
                    }
                    else
                    {
                        //do nothing
                    }

                    ret = configApply();
                    if(ret)
                    {
                        logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
                    }                      
                }
            }
        }
        else
        {
            logWarn(gFcmsPnpLogName, "%s bindInfo.location is NULL!", __FUNCTION__);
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
    dbInfo->port = updateInfo->port;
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
    bool_t liftControlConfigEqualDbInfo = 0;
    char url[256];
    int32_t index = 0;
    int32_t deviceLocation = 0;
    char itemName[NAME_LEN_MAX] = {0};
    pnpMqttClientDeviceType_e deviceType = PNP_DEVICE_CLIENT_INDOORS;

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
            fcmsPnpProcessDoorAccessInfoChange(dbInfo, updateInfo, &bindInfo, locationPtr, FALSE, TRUE);
        }
        else
        {
            //do nothing
        }
        
        if(NULL != (locationPtr = strstr(dbInfo->location, FCMS_PNP_LOCALTION_LIFT)))
        {
            fcmsPnpProcessLiftDoorAuthChange(dbInfo, updateInfo, locationPtr, FALSE);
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

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_DSS_CALL)))
    {
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_DSS_CALL,bindInfo.location,sizeof(bindInfo.location));
        if(gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb(FCMS_PNP_MODIFY,&bindInfo);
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

    if(NULL != (locationPtr = strstr(dbInfo->location,FCMS_PNP_LOCALTION_CONFERENCE)))
    {
        memset(bindInfo.location,0,sizeof(bindInfo.location));
        fcmsPnpLocationParse(locationPtr,FCMS_PNP_LOCALTION_CONFERENCE,bindInfo.location,sizeof(bindInfo.location));
        if(gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb)
        {
            gfcmsPnpBindHandle.onFcmsPnpConferenceHandleCb(FCMS_PNP_MODIFY,&bindInfo);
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
    bool_t portChange = FALSE;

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

        if(0 <= dbInfo.port)
        {
            if((0 < updateInfo->port) && (dbInfo.port != updateInfo->port))
            {
                portChange = TRUE;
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
        if(TRUE == portChange)
        {
            fcmsPnpPortChangeProcess(&dbInfo, updateInfo);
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

        memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
        ipChange = FALSE;
    }
    else
    {
        //do nothing
    }

    ret = fcmsPnpConfInfoGetByMac(updateInfo->mac, &dbInfo);
    if (OK == ret)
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

        if(TRUE == ipChange)
        {
            fcmsPnpIpChangeProcess(&dbInfo,updateInfo);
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

        fcmsPnpConfInfoSetById(dbInfo.id,&dbInfo);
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
                    if(gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb)
                    {
                        gfcmsPnpBindHandle.onFcmsPnpDssCallHandleCb(FCMS_PNP_MODIFY,&bindInfo);   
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
#ifdef __FCMS_GROUP_CALL__
    if (OK != fcmsGroupCallMemberContactSyncByCallMode(gCallMode))
    {
        logWarn(gFcmsPnpLogName, "%s sync cloud group-call contacts failed after mode switch[%d]",
                __FUNCTION__, gCallMode);
    }
#endif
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
    // int32_t infoTotal = fcmsPnpListTotalGet();
    int32_t infoTotal = 0;
    status_t ret = ERROR;
    int32_t index = 0;
    int32_t configSize = 0;
    char *locationPtr = NULL;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    if (FCMS_PNP_SOURCE_LOCAL == clearInfo->source)
    {
        infoTotal = fcmsPnpListTotalGet();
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
            else
            {
                //do nothing
            }

            memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
            memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        }

        fcmsPnpDbTableClear();
    }
    else if (FCMS_PNP_CONFERENCE_LOCAL == clearInfo->source)
    {
        infoTotal = fcmsPnpConfListTotalGet();
        for(i = 0; i < infoTotal; i++)
        {
            ret = fcmsPnpConfInfoGetByIndex(i,&dbInfo);
            if(OK == ret)
            {
                fcmsPnpDeviceManageDelProcess(&dbInfo,&bindInfo,clearInfo->source);
            }
            else
            {
                //do nothing
            }

            memset(&dbInfo,0,sizeof(fcmsPnpDbInfo_t));
            memset(&bindInfo,0,sizeof(fcmsPnpBindInfo_t));
        }

        fcmsPnpConfDbTableClear();
    }

    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }
    return OK;
}

/**
 * @brief 主任务事件处理-绑定数据清除处理
 */
STATIC status_t fcmsPnpRecvPnpDisableHandle(fcmsPnpRecvPnpDisableInfo_t *disableInfo, pnpConferenceMatchResult_e type)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;

    if (FCMS_PNP_TYPE == type)
    {
        ret = fcmsPnpInfoGetByMac(disableInfo->mac, &dbInfo);
        if(OK == ret)
        {
            if (FCMS_PNP_SOURCE_LOCAL == dbInfo.source)
            {
                fcmsPnpDeviceManageDelProcess(&dbInfo,&bindInfo,FCMS_PNP_SOURCE_LOCAL);
                fcmsPnpInfoDelById(dbInfo.id);
            }
        }
    }
    else if (PNP_CONFERENCE_TYPE == type)
    {
        ret = fcmsPnpConfInfoGetByMac(disableInfo->mac, &dbInfo);
        if(OK == ret)
        {
            if (FCMS_PNP_CONFERENCE_LOCAL == dbInfo.source)
            {
                fcmsPnpDeviceManageDelProcess(&dbInfo,&bindInfo,FCMS_PNP_CONFERENCE_LOCAL);
                fcmsPnpConfInfoDelById(dbInfo.id);
            }
        }
    }

    return OK;
}

/**
 * @brief // 获取室内机空闲 lift 索引,返回第一个空闲的电梯索引（1 或 2），没有返回 0
 */
STATIC int getIndoorFreeLiftIndex(void)
{
    int i = 0;
    int ret = 0;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};
  
    for(i = 1; i <= LIFT_CONTROL_LIFT_MAX; i++)
    {
        snprintf(itemName,sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, i,  CONFIG_LC_INDOOR_LIFT_HTTP_URL);

        configItemValueGetWithLen(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, value, sizeof(value));
        if(strcmp(value, LIFT_CONTROL_INDOOR_LIFT1_URL_DEFAULT) == 0 || strlen(value) ==0)
        {
            ret = i;
            break;
        }
    }

    return ret;
}

/**
 * @brief 获取门禁空闲 lift 索引,返回第一个空闲的电梯索引（1 或 2），没有返回 0
 */
STATIC int getDoorPhoneFreeLiftIndex(void)
{
    int i;
    int ret = 0;
    char value[NAME_LEN_MAX] = {0};
    char *serverIP[2] = { CONFIG_LC_SERVER1_IP, CONFIG_LC_SERVER2_IP };
    char *defaultIP[2] = { LIFT_CONTROL_SERVER_IP_DEFAULT, LIFT_CONTROL_SERVER_IP_DEFAULT };

    for(i = 0; i < LIFT_CONTROL_LIFT_MAX; i++)
    {
        configItemValueGetWithLen(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, serverIP[i], value, sizeof(value));
        if(strcmp(value, defaultIP[i]) == 0 || strlen(value) == 0)
        {
            ret = i + 1;  // 返回 1 或 2
            break;
        }
    }

    return ret;
}


/**
 * @brief 获取空闲 lift 索引
 */
STATIC int getFreeLiftIndex(void)
{
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();
    if(deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE)
    {
        return getDoorPhoneFreeLiftIndex();
    }
    else if(deviceType == PNP_DEVICE_CLIENT_INDOORS)
    {    
        return getIndoorFreeLiftIndex();
    }

    return 0;
}

STATIC void delDoorPhoneLiftConfig(int index)
{
    char itemName[NAME_LEN_MAX] = {0};

    if (index < 1 || index > LIFT_CONTROL_LIFT_MAX) 
    {
        logError(gFcmsPnpLogName, "Invalid index: %d", index);
        return;
    }

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_IP);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, "");

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PORT);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, "80");

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_ENABLE);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, "0");

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_USERNAME);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, "");

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PASSWD);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, "");

    return;
}


/**
 * @brief 门禁电梯配置设置
 */
STATIC void setDoorPhoneLiftConfig(int index, fcmsPnpDoorphoneLiftConfigInfo_t *liftInfo, int liftIndex)
{
    char itemName[NAME_LEN_MAX] = {0};
    char value[NAME_LEN_MAX] = {0};

    if (!liftInfo)
    {
        logError(gFcmsPnpLogName, "liftInfo is NULL!");
        return;
    }
    if (index < 1 || index > LIFT_CONTROL_LIFT_MAX) 
    {
        logError(gFcmsPnpLogName, "Invalid index: %d", index);
        return;
    }

    fcmsPnpDoorphoneSingleLiftConfigInfo_t *cfg = &liftInfo->singleLiftConfig[liftIndex];

    // 公共配置项
    snprintf(itemName, sizeof(itemName), "%s", CONFIG_LC_DEVICE_LOCATION);
    snprintf(value, sizeof(value), "%d", liftInfo->deviceLocation);
    configItemValueSet(CONFIG_LC_MODULE, "", itemName, value);

    // 拼接格式化配置项
    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_IP);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, cfg->serverIp);

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PORT);
    snprintf(value, sizeof(value), "%d", cfg->serverPort);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, value);

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_ENABLE);
    snprintf(value, sizeof(value), "%d", cfg->liftEnable);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, value);

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_USERNAME);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, cfg->userName);

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PASSWD);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, cfg->passwd);

    return;
}

STATIC void delIndoorLiftConfig(int index)
{
    char itemName[NAME_LEN_MAX] = {0};
    int ret = 0;

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_ENABLE);
    ret = configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, "0");

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_LABLE);
    ret = configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, "");

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_HTTP_URL);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, "");

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_ICON);
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, "2");            
    return;
}
/**
 * @brief 室内机电梯配置设置
 */
STATIC void setIndoorLiftConfig(int index, fcmsPnpIndoorLiftConfigInfo_t *liftInfo, int liftIndex)
{
    char itemName[NAME_LEN_MAX] = {0};
    char value[NAME_LEN_MAX] = {0};
    int ret = 0;
    char url[PNP_MQTT_BUFFER_SIZE_256] = {0};

    fcmsPnpIndoorSingleLiftConfigInfo_t *cfg = &liftInfo->singleLiftConfig[liftIndex];

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_ENABLE);
    snprintf(value, sizeof(value), "%d", cfg->liftEnable);
    ret = configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, value);

    snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_LABLE);
    ret = configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, cfg->lable);

    snprintf(itemName, sizeof(itemName),"%s", CONFIG_LC_DEVICE_LOCATION);
    snprintf(value, sizeof(value), "%d", liftInfo->deviceLocation);
    ret = configItemValueSet(CONFIG_LC_MODULE, "", itemName, value);
    
    if(strlen(liftInfo->singleLiftConfig[liftIndex].url) != 0)      
    {
        snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_HTTP_URL);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, liftInfo->singleLiftConfig[liftIndex].url);     
    }  
    else
    {
        snprintf(url, sizeof(url), "%s%s:%s@%s:%d/cgi-ec?floor=%d&cmd=ce&role=%s","http://", cfg->userName, cfg->passwd, cfg->serverIp, cfg->serverPort, liftInfo->deviceLocation, cfg->mac);
        snprintf(itemName, sizeof(itemName),"%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_HTTP_URL);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, url);
    }

    return;
}

/**
 * @brief 填充pnp dbInfo信息
 */
STATIC void updateDoorphoneDbInfo(fcmsPnpDbInfo_t *dbInfo, fcmsPnpDoorphoneLiftConfigInfo_t *liftInfo, int liftIndex, int index)
{
    fcmsPnpDoorphoneSingleLiftConfigInfo_t *cfg = &liftInfo->singleLiftConfig[liftIndex];

    snprintf(dbInfo->location, sizeof(dbInfo->location), "%s%d;", FCMS_PNP_LOCALTION_LIFT, index);
    snprintf(dbInfo->mac, sizeof(dbInfo->mac), "%s", cfg->mac);
    snprintf(dbInfo->ip, sizeof(dbInfo->ip), "%s", cfg->serverIp);
    dbInfo->port = cfg->serverPort;
    snprintf(dbInfo->doorUsername, sizeof(dbInfo->doorUsername), "%s", cfg->userName);
    snprintf(dbInfo->doorPassword, sizeof(dbInfo->doorPassword), "%s", cfg->passwd);

    return;
}

/**
 * @brief 填充pnp dbInfo信息
 */
STATIC void updateIndoorDbInfo(fcmsPnpDbInfo_t *dbInfo, fcmsPnpIndoorLiftConfigInfo_t *liftInfo, int liftIndex, int index)
{
    fcmsPnpIndoorSingleLiftConfigInfo_t *cfg = &liftInfo->singleLiftConfig[liftIndex];

    snprintf(dbInfo->location, sizeof(dbInfo->location), "%s%d;", FCMS_PNP_LOCALTION_LIFT, index);
    snprintf(dbInfo->mac, sizeof(dbInfo->mac), "%s", cfg->mac);
    snprintf(dbInfo->ip, sizeof(dbInfo->ip), "%s", cfg->serverIp);
    dbInfo->port = cfg->serverPort;
    snprintf(dbInfo->doorUsername, sizeof(dbInfo->doorUsername), "%s", cfg->userName);
    snprintf(dbInfo->doorPassword, sizeof(dbInfo->doorPassword), "%s", cfg->passwd);

    return;
}


/**
 * @brief 检查门禁电梯配置数据是否与数据库中的信息一致
 */
STATIC bool_t DoorPhoneCheckLcConfigEqualsDbInfo(int index, fcmsPnpDbInfo_t dbInfo)
{
    char devIp[64] = {0};
    int32_t port = 0;
    char userName[64] = {0};
    char passwd[64] = {0};
    char itemName[64] = {0};

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PORT);
    port = configItemValueGetInteger(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName);

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_IP);
    configItemValueGetWithLen(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, devIp, sizeof(devIp));

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_USERNAME);
    configItemValueGetWithLen(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, userName, sizeof(userName));

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PASSWD);
    configItemValueGetWithLen(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, passwd, sizeof(passwd));

    bool_t ipMatch = !strcmp(devIp, dbInfo.ip);
    bool_t userMatch = !strcmp(userName, dbInfo.doorUsername);
    bool_t passwdMatch = !strcmp(passwd, dbInfo.doorPassword);
    bool_t portMatch = (port == dbInfo.port);

    return ipMatch && userMatch && passwdMatch && portMatch;
}

/**
 * @brief 检查室内机电梯配置数据是否与数据库中的信息一致
 */
STATIC bool_t IndoorCheckLcConfigEqualsDbInfo(int index, fcmsPnpDbInfo_t dbInfo)
{
    int32_t deviceLocation = 0;
    char configUrl[256] = {0};
    char url[256] = {0};
    char itemName[64];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_HTTP_URL);
    configItemValueGetWithLen(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, configUrl, sizeof(configUrl));
    
    deviceLocation = configItemValueGetInteger(CONFIG_LC_MODULE, "", CONFIG_LC_DEVICE_LOCATION);;
    snprintf(url, sizeof(url), "%s%s:%s@%s:%d/cgi-ec?floor=%d&cmd=ce&role=%s","http://",dbInfo.doorUsername, dbInfo.doorPassword, dbInfo.ip, dbInfo.port, deviceLocation, dbInfo.mac);
    
    return (0 == strcmp(configUrl, url) ? TRUE : FALSE);
}

/**
 * @brief 检查电梯配置数据是否与数据库中的信息一致
 */
STATIC bool_t liftControlCheckConfigEqualsDbInfo(int index, fcmsPnpDbInfo_t dbInfo)
{
    pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();
    if(deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE)
    {
        return DoorPhoneCheckLcConfigEqualsDbInfo(index, dbInfo);
    }
    else if(deviceType == PNP_DEVICE_CLIENT_INDOORS)
    {    
        return IndoorCheckLcConfigEqualsDbInfo(index, dbInfo);
    }

    return FALSE;
}

/**
 * @brief 主任务事件处理-门禁电梯配置
 */
status_t fcmsPnpDoorphoneLiftConfigHandle(fcmsPnpDoorphoneLiftConfigInfo_t *liftInfo)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    char *locationPtr = NULL;
    int32_t liftIndex;
    int32_t id;
    int32_t liftNum;
    int32_t index;

    liftNum = liftInfo->liftNum;
    for(liftIndex = 0; liftIndex < liftNum; liftIndex++)
    {
        index = getFreeLiftIndex();

        id = fcmsPnpGetIdByMac(liftInfo->singleLiftConfig[liftIndex].mac);
        if(PNP_LIFT_LIST_DEL != liftInfo->action)
        {            
            if(id > 0) //modify
            {
                fcmsPnpInfoGetByMac(liftInfo->singleLiftConfig[liftIndex].mac, &dbInfo);

                if(NULL != (locationPtr = strstr(dbInfo.location,FCMS_PNP_LOCALTION_LIFT)))
                {
                    fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_LIFT, bindInfo.location, sizeof(bindInfo.location));
                    if(bindInfo.location == NULL)
                    {
                        logWarn(gFcmsPnpLogName, "%s bindInfo.location is NULL!", __FUNCTION__);
                        continue;
                    }
                    index = atoi(bindInfo.location);

                    if(liftControlCheckConfigEqualsDbInfo(index, dbInfo))
                    {
                        setDoorPhoneLiftConfig(index, liftInfo, liftIndex);
                        updateDoorphoneDbInfo(&dbInfo, liftInfo, liftIndex, index);
                        fcmsPnpInfoSetById(id, &dbInfo);     
                    }
                    else
                    {
                        //do nothing
                    }
  
                }        
            }
            else if(index != 0)       //add
            {
                setDoorPhoneLiftConfig(index, liftInfo, liftIndex);
                updateDoorphoneDbInfo(&dbInfo, liftInfo, liftIndex, index);
                fcmsPnpInfoAdd(&dbInfo);
            }

            ret = configApply();
            if(ret) 
            {
                logWarn(gFcmsPnpLogName, "%s configApply error! code=%d", __FUNCTION__, configErrNoGet());
            }
        }

        //del
        else if(id > 0)  
        {
            if(fcmsPnpInfoGetByMac(liftInfo->singleLiftConfig[liftIndex].mac, &dbInfo) == OK &&
               (locationPtr = strstr(dbInfo.location, FCMS_PNP_LOCALTION_LIFT)))
            {
                fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_LIFT, bindInfo.location, sizeof(bindInfo.location));
                if(bindInfo.location == NULL)
                {
                    logWarn(gFcmsPnpLogName, "%s bindInfo.location is NULL!", __FUNCTION__);
                    continue;
                }
                index = atoi(bindInfo.location);

                if(liftControlCheckConfigEqualsDbInfo(index, dbInfo))
                {
                    delDoorPhoneLiftConfig(index);
                    fcmsPnpInfoDelById(id);

                    ret = configApply();
                    if(ret) 
                    {
                        logWarn(gFcmsPnpLogName, "%s configApply error! code=%d", __FUNCTION__, configErrNoGet());
                    }
                }
                else
                {
                    //do nothing
                }

            }
        }
    }

    ret = configSave();
    if(ret) 
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! code=%d", __FUNCTION__, configErrNoGet());
    }
    return OK;
}

/**
 * @brief 主任务事件处理-室内机电梯配置
 */
STATIC status_t fcmsPnpIndoorLiftConfigHandle(fcmsPnpIndoorLiftConfigInfo_t *liftInfo)
{
    fcmsPnpDbInfo_t dbInfo = {0};
    fcmsPnpBindInfo_t bindInfo = {0};
    status_t ret = ERROR;
    int i = 0, liftIndex = 0;
    int location = 0;
    int32_t id = 0;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};
    int32_t index = 0;
    char *locationPtr = NULL;

    int liftNum = liftInfo->liftNum;

    for(liftIndex = 0; liftIndex < liftNum; liftIndex++)
    {
        index = getFreeLiftIndex();
        memset(value,0,sizeof(value));

        id = fcmsPnpGetIdByMac(liftInfo->singleLiftConfig[liftIndex].mac);
        if(0 < id && PNP_LIFT_LIST_DEL != liftInfo->action)   //modify
        {
            ret = fcmsPnpInfoGetByMac(liftInfo->singleLiftConfig[liftIndex].mac, &dbInfo);
            if(NULL != (locationPtr = strstr(dbInfo.location,FCMS_PNP_LOCALTION_LIFT)))
            {
                fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_LIFT, bindInfo.location, sizeof(bindInfo.location));
                if(bindInfo.location == NULL)
                {
                    logWarn(gFcmsPnpLogName, "%s bindInfo.location is NULL!", __FUNCTION__);
                    continue;
                }
                index = atoi(bindInfo.location);  

                if(liftControlCheckConfigEqualsDbInfo(index, dbInfo))
                {
                    setIndoorLiftConfig(index, liftInfo, liftIndex);
                    updateIndoorDbInfo(&dbInfo, liftInfo, liftIndex, index);
                    fcmsPnpInfoSetById(id, &dbInfo); 
                }
                ret = configApply();
                if(ret)
                {
                    logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
                }
            }            
        }
        else if(0 >= id && PNP_LIFT_LIST_DEL != liftInfo->action && 0 != index)   //add
        {
            if(1 == index || 2 == index)
            {
                setIndoorLiftConfig(index, liftInfo, liftIndex);
                updateIndoorDbInfo(&dbInfo, liftInfo, liftIndex, index);
                fcmsPnpInfoAdd(&dbInfo);                                                                                             
            }
            ret = configApply();
            if(ret)
            {
                logWarn(gFcmsPnpLogName, "%s configApply error! error code = [%d]", __FUNCTION__,configErrNoGet());
            }
        
        }

        else if(0 < id && PNP_LIFT_LIST_DEL == liftInfo->action)
        {
            ret = fcmsPnpInfoGetByMac(liftInfo->singleLiftConfig[liftIndex].mac, &dbInfo);
            if(NULL != (locationPtr = strstr(dbInfo.location,FCMS_PNP_LOCALTION_LIFT)))
            {
                fcmsPnpLocationParse(locationPtr, FCMS_PNP_LOCALTION_LIFT, bindInfo.location, sizeof(bindInfo.location));                
                if(bindInfo.location == NULL)
                {
                    logWarn(gFcmsPnpLogName, "%s bindInfo.location is NULL!", __FUNCTION__);
                    continue;
                }
                index = atoi(bindInfo.location);

                if(liftControlCheckConfigEqualsDbInfo(index, dbInfo))
                {
                    delIndoorLiftConfig(index);                   
                    fcmsPnpInfoDelById(id);

                    ret = configApply();
                    if(ret) 
                    {
                        logWarn(gFcmsPnpLogName, "%s configApply error! code=%d", __FUNCTION__, configErrNoGet());
                    }
                }
            }
        }    
    }
    ret = configSave();
    if(ret)
    {
        logWarn(gFcmsPnpLogName, "%s configSave error! error code = [%d]", __FUNCTION__,configErrNoGet());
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
        else if(FCMS_PNP_GROUP_CALL_RULE_EVENT == msg.event)
        {
            if (msg.data.groupCallRule)
            {
                (void)fcmsGroupCallRuleMqttApply((int32_t)msg.data.groupCallRule->action,
                    msg.data.groupCallRule->ruleList);
                if (msg.data.groupCallRule->ruleList)
                {
                    fcmsPnpGroupCallRuleListFree(msg.data.groupCallRule->ruleList);
                    msg.data.groupCallRule->ruleList = NULL;
                }
                uFree(msg.data.groupCallRule);
                msg.data.groupCallRule = NULL;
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
                fcmsPnpRecvPnpDisableHandle(msg.data.disableInfo, FCMS_PNP_TYPE);
                uFree(msg.data.disableInfo);
                msg.data.disableInfo = NULL;
            }
        }
        else if(FCMS_PNP_LIFT_CONTROL_CONFIG_EVENT == msg.event)
        {
            pnpMqttClientDeviceType_e deviceType = fcmsPnpDeviceTypeGet();
            if(deviceType == PNP_DEVICE_CLIENT_DOOR_PHONE)
            {
                if(msg.data.doorphoneLiftConfigInfo)
                {
                    fcmsPnpDoorphoneLiftConfigHandle(msg.data.doorphoneLiftConfigInfo);
                    uFree(msg.data.doorphoneLiftConfigInfo);
                    msg.data.doorphoneLiftConfigInfo = NULL;                
                }
            }
            else if(deviceType == PNP_DEVICE_CLIENT_INDOORS)
            {
                if(msg.data.indoorLiftConfigInfo)
                {
                    fcmsPnpIndoorLiftConfigHandle(msg.data.indoorLiftConfigInfo);
                    uFree(msg.data.indoorLiftConfigInfo);
                    msg.data.indoorLiftConfigInfo = NULL;                
                }                   
            }
        }
        else if(FCMS_PNP_RECV_CONFERENCE_DISABLE_EVENT == msg.event)
        {
            if(msg.data.disableInfo)
            {
                fcmsPnpRecvPnpDisableHandle(msg.data.disableInfo, PNP_CONFERENCE_TYPE);
                uFree(msg.data.disableInfo);
                msg.data.disableInfo = NULL;
            }
        }
        else if(FCMS_PNP_FDDP_CONFERENCE_DEVICE_MANAGE_EVENT == msg.event)
        {
            if(msg.data.fddpList)
            {
                fcmsPnpFddpConferenceDeviceManageHandle(msg.data.fddpList);
            }
        }
        else if(FCMS_PNP_IPC_CAMERA_EVENT == msg.event)
        {
            if(msg.data.ipcCameraManage)
            {
                fcmsPnpCloudIpcCameraHandle(msg.data.ipcCameraManage);
                uFree(msg.data.ipcCameraManage);
                msg.data.ipcCameraManage = NULL;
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
    char bluetoothMac[MAC_LEN_MAX] = {0};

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
            #ifdef __MQTT_SUPPORT__
            mqttGetEgsDeviceBluetoothMac(baseInfo.bluetoothMac, sizeof(baseInfo.bluetoothMac));
            #endif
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
            #ifdef __MQTT_SUPPORT__
            mqttGetEgsDeviceBluetoothMac(baseInfo.bluetoothMac, sizeof(baseInfo.bluetoothMac));
            #endif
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
    fcmsPnpGroupCallConfigSyncReason_e syncReason = FCMS_PNP_GROUP_CALL_CONFIG_SYNC_REASON_OTHER;
    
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
            #ifdef __MQTT_SUPPORT__
            mqttGetEgsDeviceBluetoothMac(baseInfo.bluetoothMac, sizeof(baseInfo.bluetoothMac));
            #endif
            uEventRaise("MQTT_CLINET_BASE_INFO_EVENT", &baseInfo, sizeof(pnpMqttBaseInfoChangeInfo_t));

            fcmsPnpBaseChangeSend(&baseInfo);
            break;
        }
#ifdef __FCMS_GROUP_CALL__
        case PFM_CONTACT_CHANGED:
        {
            fcmsGroupCallDbSync();
            uEventRaise(FCMS_PNP_GROUP_CALL_CONFIG_SYNCED_EVENT, &syncReason, sizeof(syncReason));
            break;
        }
#endif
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
    #ifdef __MQTT_SUPPORT__
    mqttGetEgsDeviceBluetoothMac(baseInfo.bluetoothMac, sizeof(baseInfo.bluetoothMac));
    #endif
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
#ifdef __FCMS_GROUP_CALL__
    fcmsGroupCallInit();
#endif

    gFcmsPnpMsgQ = msgQCreate(FCMS_PNP_MSG_NUM_MAX, sizeof(fcmsPnpMsgInfo_t), MSG_Q_FIFO);

    taskSpawn(FCMS_PNP_TASK_NAME, FCMS_PNP_TASK_PRIORITY, 0, FCMS_PNP_TASK_STACK_SIZE, (FUNCPTR)fcmsPnpTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    uEventCare(CONFIG_EVENT_NAME, (EVENTPROCESS)fcmsPnpAuthConfigChangeCb, NULL);
    uEventCare(STORAGE_RESET_EVENT_NAME, (EVENTPROCESS)fcmsPnpResetPhoneProcess, NULL);
    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)fcmsPnpSysStartProcess, NULL);
    uEventCare("FCMS_DIAL_CALL_TYPE_SET", (EVENTPROCESS)fcmsPnpDialCallTypeSetProcess, NULL);
    gFcmsPnpInitStatus = TRUE;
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
#ifdef __FCMS_GROUP_CALL__
    fcmsGroupCallUninit();
#endif
    fcmsPnpFddpMoudleUninit();
    gFcmsPnpInitStatus = FALSE;
    logInfo(gFcmsPnpLogName, "fcmsPnp uninit finished!\n");
    
    return OK;
}

status_t fcmsPnpGetUserPassByIp(const char *ip, char *username, int userLen, char *password, int passLen)
{
	if(ip == NULL || username == NULL || password == NULL){
		logError("fcmsPnpMain", "%s: Input parameter is NULL (ip=%p, uername=%p, password=%p).", __FUNCTION__, (void*)ip, (void*)username, (void*)password);
		return ERROR;
	}
    // 1. 初始化输出缓冲区
    memset(username, 0, userLen);
    memset(password, 0, passLen);

    // 2. 调用数据库层函数
    status_t dbStatus = fcmsPnpDbGetUserPassByIp(ip, username, userLen, password, passLen);
    if (OK != dbStatus)
    {
        logInfo("fcmsPnpMain", "%s: Failed to get username or password for IP %s. DB layer returned error.", 
                __FUNCTION__, ip);
        return dbStatus;
    }

    return OK;
}
