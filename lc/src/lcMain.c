/**
 * @file lcMain.c
 * @brief lift Control 主处理模块
 * @author liwenqi 2025-9-4
 */

#include <stdio.h>
#include "coreBaseTypes.h"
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
#include "egsApi.h"
#include "curl_client.h"
#include "lcMain.h"
#include "lcApi.h"
#include "lcConfig.h"
// #include "mqttFanvil.h"

#include <stdlib.h>
#include <arpa/inet.h>

STATIC char *gLiftControlLogName = "vsot.liftControl.main";
STATIC bool_t gliftControlStatus = FALSE;

status_t liftControlMoudleInit();


#define LIFT_CONTROL_TASK_NAME            "liftControlTask"
#define LIFT_CONTROL_TASK_PRIORITY        104
#define LIFT_CONTROL_TASK_STACK_SIZE      8*1024
#define LIFT_CONTROL_MSG_NUM_MAX          32

STATIC MSG_Q_ID gLiftControlMsgQ = NULL;

STATIC liftControlResultNotifyCb gLiftControlResultNotifyCb = NULL;
status_t liftControlResultNotifyRegisterCb(liftControlResultNotifyCb cb)
{
    if (NULL == cb)
    {
        logWarn(gLiftControlLogName, "%s: param error \n", __FUNCTION__);
        return ERROR;
    }

    gLiftControlResultNotifyCb = cb;
    return OK;
}
STATIC void liftControlResultNotify(void *handle, long rspCode, curlClient_t *curlClient)
{
    if(gLiftControlResultNotifyCb)
    {
        gLiftControlResultNotifyCb(rspCode);
    }
}

STATIC size_t liftControlHttpMsgSendCallBack(void *buf, size_t size, size_t itemLen, void* userp)
{
    int32_t totalLen = size * itemLen;

    // 直接打印本次收到的数据
    // printf("[%s][%s][%d][getdata=%.*s]\n", __FILE__, __FUNCTION__, __LINE__,(int)totalLen, (char *)buf);
    return totalLen;  // 必须返回实际处理的字节数
}

STATIC status_t liftControlUrlReplaceSpace(char *url, int urlSize)
{
    uStrReplaceKey(url, urlSize, " ", "%20");
    return OK;
}


STATIC status_t liftControlCallLiftHandle(liftControlOutdoorTaskMsg_t *floor)
{
    char url[512] = {0};
    curlClientParam_t param = {0};
    const char *base = URL_BASE;
    liftControlMsgInfo_t info = {0};

    info.server1Ip = getLiftControlServer1Ip();
    info.server1Port = getLiftControlServer1Port();
    info.lift1Enable = getLiftControlLift1Enable();
    info.server2Ip = getLiftControlServer2Ip();
    info.server2Port = getLiftControlServer2Port();
    info.lift2Enable = getLiftControlLift2Enable();
    info.floorNoParameter = getLiftControlFloorNoParameter();
    info.lift1UserName = getLiftControlLift1UserName();
    info.lift1Passwd = getLiftControlLift1Passwd();
    info.lift2UserName = getLiftControlLift2UserName();
    info.lift2Passwd = getLiftControlLift2Passwd();
    info.data.callLift.callFloor = getLiftControlDeviceLocation();

    memset(&param, 0, sizeof(param));
    param.connectTimeout = 5;
    param.lifeTime = 15;
    param.method = CURL_METHOD_READ;
    param.waitRes = FALSE;
    param.operation = CURL_DATA_OPERATION_BY_CALLBACK;
    param.u.callBackInfo.userReadCb = liftControlHttpMsgSendCallBack;

    if(info.lift1Enable)
    {
        snprintf(url, sizeof(url), "%s%s:%s@%s:%d/cgi-ec?floor=%d&cmd=ce&role=%s",base, info.lift1UserName, info.lift1Passwd, info.server1Ip, info.server1Port, info.data.callLift.callFloor, floor->ownerId);
        liftControlUrlReplaceSpace(url, sizeof(url));
        param.url = url;
        int ret = curlClientProcess(&param);
        memset(url, 0, sizeof(url));
    }

    if(info.lift2Enable)
    {
        snprintf(url, sizeof(url), "%s%s:%s@%s:%d/cgi-ec?floor=%d&cmd=ce&role=%s",base, info.lift2UserName, info.lift2Passwd, info.server2Ip, info.server2Port, info.data.callLift.callFloor, floor->ownerId);
        liftControlUrlReplaceSpace(url, sizeof(url));
        param.url = url;
        int ret = curlClientProcess(&param);
    }

    return OK;
}


STATIC status_t liftControlSendFloorAccessHandle(liftControlOutdoorTaskMsg_t *floor)
{
    char baseURL[256] = {0};
    char url[512] = {0};
    curlClientParam_t param = {0};
    const char *base = URL_BASE;

    liftControlMsgInfo_t info = {0};

    memset(&param, 0, sizeof(param));
    param.connectTimeout = 5;
    param.lifeTime = 15;
    param.method = CURL_METHOD_READ;
    param.waitRes = FALSE;
    param.operation = CURL_DATA_OPERATION_BY_CALLBACK;
    param.u.callBackInfo.userReadCb = liftControlHttpMsgSendCallBack;

    info.server1Ip = getLiftControlServer1Ip();
    info.server1Port = getLiftControlServer1Port();
    info.lift1Enable = getLiftControlLift1Enable();
    info.server2Ip = getLiftControlServer2Ip();
    info.server2Port = getLiftControlServer2Port();
    info.lift2Enable = getLiftControlLift2Enable();
    info.floorNoParameter = getLiftControlFloorNoParameter();
    info.lift1UserName = getLiftControlLift1UserName();
    info.lift1Passwd = getLiftControlLift1Passwd();
    info.lift2UserName = getLiftControlLift2UserName();
    info.lift2Passwd = getLiftControlLift2Passwd();
    info.data.openAccess.accessTime = getLiftControlOpenTime();


    if (strcmp(floor->floorAccess, "all") != 0) 
    {
        info.url = getLiftControlUrlToTrigerSpecificFloor();
        snprintf(baseURL, sizeof(baseURL), "%s", info.url);
        uStrCaseReplaceKey(baseURL, sizeof(baseURL), info.floorNoParameter , floor->floorAccess);
    }
    else 
    {
        info.url = getLiftControlUrlToTrigerAllFloors();
        snprintf(baseURL, sizeof(baseURL), "%s", info.url);
    }
    
    if(info.lift1Enable)
    {
        snprintf(url, sizeof(url), "%s%s:%s@%s:%d%s&time=%d&role=%s", base, info.lift1UserName, info.lift1Passwd, info.server1Ip, info.server1Port, baseURL, info.data.openAccess.accessTime, floor->ownerId);
        liftControlUrlReplaceSpace(url, sizeof(url));
        param.url = url;
        int ret = curlClientProcess(&param);
    }

    if(info.lift2Enable)
    {
        snprintf(url, sizeof(url), "%s%s:%s@%s:%d%s&time=%d&role=%s", base, info.lift2UserName, info.lift2Passwd, info.server2Ip, info.server2Port, baseURL, info.data.openAccess.accessTime, floor->ownerId);
        liftControlUrlReplaceSpace(url, sizeof(url));
        param.url = url;
        int ret = curlClientProcess(&param);
    }

    return OK;
}

STATIC status_t liftControlIndoorCallLiftHandle(liftControlIndoorTaskMsg_t *floor)
{
    char url[512] = {0};
    char *queryUrl;
    curlClientParam_t param = {0};
    const char *base = URL_BASE;

    memset(&param, 0, sizeof(param));
    param.connectTimeout = 5;
    param.lifeTime = 15;
    param.method = CURL_METHOD_READ;
    param.waitRes = FALSE;
    param.operation = CURL_DATA_OPERATION_BY_CALLBACK;
    param.u.callBackInfo.userReadCb = liftControlHttpMsgSendCallBack;
    param.resultNotify = liftControlResultNotify;

    if (getIndoorLiftControlLiftEnable(floor->index)) 
    {
        queryUrl = getIndoorLiftControlLiftHttpUrl(floor->index);
        snprintf(url,sizeof(url), "%s", queryUrl);
        liftControlUrlReplaceSpace(url, sizeof(url));
        param.url = url;
        int ret = curlClientProcess(&param);
    }

    return OK;
}


STATIC LiftControlFloorAccess_e liftControlFloorAccessGet(char *pFloorAccess)
{
    LiftControlFloorAccess_e eFloorAccessType = LIFT_CONTROL_FLOOR_ACCESS_INVALID;

    if(!pFloorAccess || 0 == strlen(pFloorAccess)) return eFloorAccessType;
    if (0 == strcmp(pFloorAccess, "all"))
    {
        eFloorAccessType = LIFT_CONTROL_FLOOR_ACCESS_ALL;
    }
    else if(NULL == strchr(pFloorAccess, ','))
    {
        eFloorAccessType = LIFT_CONTROL_FLOOR_ACCESS_SINGLE;
    }
    else
    {
        eFloorAccessType = LIFT_CONTROL_FLOOR_ACCESS_MULTI;
    }

    return eFloorAccessType;
}

STATIC status_t liftControlAutoLightFloorHandle(liftControlOutdoorTaskMsg_t *floor)
{
    char url[512] = {0};
    curlClientParam_t param = {0};
    const char *base = URL_BASE;
    liftControlMsgInfo_t info = {0};

    info.server1Ip = getLiftControlServer1Ip();
    info.server1Port = getLiftControlServer1Port();
    info.lift1Enable = getLiftControlLift1Enable();
    info.server2Ip = getLiftControlServer2Ip();
    info.server2Port = getLiftControlServer2Port();
    info.lift2Enable = getLiftControlLift2Enable();
    info.floorNoParameter = getLiftControlFloorNoParameter();
    info.lift1UserName = getLiftControlLift1UserName();
    info.lift1Passwd = getLiftControlLift1Passwd();
    info.lift2UserName = getLiftControlLift2UserName();
    info.lift2Passwd = getLiftControlLift2Passwd();

    memset(&param, 0, sizeof(param));
    param.connectTimeout = 5;
    param.lifeTime = 15;
    param.method = CURL_METHOD_READ;
    param.waitRes = FALSE;
    param.operation = CURL_DATA_OPERATION_BY_CALLBACK;
    param.u.callBackInfo.userReadCb = liftControlHttpMsgSendCallBack;

    LiftControlFloorAccess_e eFloorAccessType = liftControlFloorAccessGet(floor->floorAccess);

    if(eFloorAccessType == LIFT_CONTROL_FLOOR_ACCESS_SINGLE && info.lift1Enable)
    {
        snprintf(url, sizeof(url), "%s%s:%s@%s:%d/cgi-ec?floor=%s&cmd=ce&role=%s",base, info.lift1UserName, info.lift1Passwd, info.server1Ip, info.server1Port, floor->floorAccess, floor->ownerId);
        liftControlUrlReplaceSpace(url, sizeof(url));
        param.url = url;
        int ret = curlClientProcess(&param);
        memset(url, 0, sizeof(url));
    }

    if(eFloorAccessType == LIFT_CONTROL_FLOOR_ACCESS_SINGLE && info.lift2Enable)
    {
        snprintf(url, sizeof(url), "%s%s:%s@%s:%d/cgi-ec?floor=%s&cmd=ce&role=%s",base, info.lift2UserName, info.lift2Passwd, info.server2Ip, info.server2Port, floor->floorAccess, floor->ownerId);
        liftControlUrlReplaceSpace(url, sizeof(url));
        param.url = url;
        int ret = curlClientProcess(&param);
    }
    return OK;
}

/**
 * @brief msg发送接口
 */
status_t liftControlMsgSend(liftControlTaskCenterMsgInfo_t *msg)
{
    int32_t ret = ERROR;
    
    if (gLiftControlMsgQ)
    {
        ret = msgQSend(gLiftControlMsgQ, (char *)msg, sizeof(liftControlTaskCenterMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);
        if (ret != OK)
        {
            logError(gLiftControlLogName, "[%s]liftControl msg send error \n",__FUNCTION__);
        }
    }
    else
    {
        logWarn(gLiftControlLogName, "msgQ is Null.\n");
        return ERROR;
    }
    return ret;
}

status_t liftControlCallLiftAndOpenAccess(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    status_t ret = ERROR;
    liftControlOpenDoorMsgInfo_t *newEventParam = (liftControlOpenDoorMsgInfo_t *)eventParam;
    liftControlTaskCenterMsgInfo_t taskMsg;
    LiftControlPosition_e liftPosition = getLiftControlPosition();

    memcpy(taskMsg.data.outdoorTaskMsg.floorAccess, newEventParam->floorAccess, sizeof(taskMsg.data.outdoorTaskMsg.floorAccess));
    memcpy(taskMsg.data.outdoorTaskMsg.ownerId, newEventParam->ownerId, sizeof(taskMsg.data.outdoorTaskMsg.ownerId));

    /*兼容轿厢内不支持自动点亮时，也开放楼层权限的操作*/
    if(liftPosition == LIFT_CONTROL_BRIDGE_BOX_INSIDE)
    {
        taskMsg.event = LIFT_CONTROL_AUTO_LIGHT_FLOOR;
    }
    else
    {
        taskMsg.event = LIFT_CONTROL_CALL_LIFT;

    }

    ret = liftControlMsgSend(&taskMsg);
    if (ret != OK)
    {
        logInfo(gLiftControlLogName, "[%s]liftControl msg send error \n",__FUNCTION__);
    }

    taskMsg.event = LIFT_CONTROL_OPEN_FLOOR_ACCESS;
    ret = liftControlMsgSend(&taskMsg);
    if (ret != OK)
    {
        logInfo(gLiftControlLogName, "[%s]liftControl msg send error \n",__FUNCTION__);
    }

    return OK;
}


status_t liftControlFcmsConfig(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{

    return OK;
}


/**
 * @brief 主任务事件处理
 */
STATIC void liftControlTaskCenter()
{
    liftControlTaskCenterMsgInfo_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(liftControlTaskCenterMsgInfo_t));
        msgQReceive(gLiftControlMsgQ, (char *)&msg, sizeof(liftControlTaskCenterMsgInfo_t), WAIT_FOREVER);
        if(LIFT_CONTROL_CALL_LIFT == msg.event)
        {
            liftControlCallLiftHandle(&msg.data);
        }
		else if(LIFT_CONTROL_OPEN_FLOOR_ACCESS == msg.event)
		{

            liftControlSendFloorAccessHandle(&msg.data);

		}
        else if(LIFT_CONTROL_INDOOR_CALL_LIFT == msg.event)
        {
            liftControlIndoorCallLiftHandle(&msg.data);
        }
        else if(LIFT_CONTROL_AUTO_LIGHT_FLOOR == msg.event)
        {
            liftControlAutoLightFloorHandle(&msg.data);
        }
        else
        {
            logWarn(gLiftControlLogName, "[%s] event error",__FUNCTION__);
        }
    }
	return;
}

status_t liftControlMoudleInit()
{
    if(TRUE == gliftControlStatus)
    {
        logInfo(gLiftControlLogName, "lift control already init!\n");
        return ERROR;
    }

    webModuleInitRegister(lcWebModuleInit);
    liftControlConfigModuleInit();

    gLiftControlMsgQ = msgQCreate(LIFT_CONTROL_MSG_NUM_MAX, sizeof(liftControlTaskCenterMsgInfo_t), MSG_Q_FIFO);
    
    taskSpawn(LIFT_CONTROL_TASK_NAME, LIFT_CONTROL_TASK_PRIORITY, 0, LIFT_CONTROL_TASK_STACK_SIZE, (FUNCPTR)liftControlTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    uEventCare(LIFT_CONTROL_OPEN_DOOR_EVENT, (EVENTPROCESS)liftControlCallLiftAndOpenAccess, NULL);
    uEventCare(LIFT_CONTROL_FCMS_CFG_EVENT, (EVENTPROCESS)liftControlFcmsConfig, NULL);
    logInfo(gLiftControlLogName, "liftControl init finished!\n");
    return OK;
}

status_t callLift(int32_t index)
{
    int32_t ret = ERROR;
    liftControlTaskCenterMsgInfo_t taskMsg;
    taskMsg.data.indoorTaskMsg.index = index;
    taskMsg.event = LIFT_CONTROL_INDOOR_CALL_LIFT;

    ret = liftControlMsgSend(&taskMsg);
    if (ret != OK)
    {
        logInfo(gLiftControlLogName, "[%s]liftControl msg send error \n",__FUNCTION__);
    }

    return OK;
}



