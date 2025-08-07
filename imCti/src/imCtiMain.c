/**
 * @file imCtiMain.c
 * @brief vSot的CTI模块，提供初始化函数
 * @author Shawn 2019-01-16
 */

#include "imCtiApi.h"
#include "vSotBaseDefs.h"
#include "imCtiActiveUri.h"
#include "imCtiActionUrl.h"
#include "imCtiConfig.h"
#include "imCtiEventListener.h"
#include "ctiApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imCtiLogName = "vsot.imCti.main";
STATIC imCtiGetCbRegister_t gImCtiCb;
STATIC imCtiOutputTriggerCb gImCtiOutputCb = NULL;
STATIC imCtiSerialSendByModeFuncPtr gImCtiSerialSendByModeFunc = NULL;

status_t imCtiInit()
{
    memset(&gImCtiCb, 0, sizeof(imCtiGetCbRegister_t));
    imCtiConfigModuleInit();
    imCtiEventListenerInit();
    imCtiActiveUriInit();
    imCtiActionUrlInit();
    
    vSotDebug(imCtiLogName, "imCti init finished!\n");

    return OK;
}

status_t imCtiUninit()
{
    imCtiConfigModuleUninit();
    imCtiEventListenerUninit();
    imCtiActionUrlUninit();
    imCtiActiveUriUnInit();
    
    return OK;
}

bool_t imCtiSerialIsRegister()
{
    if (gImCtiSerialSendByModeFunc)
    {
        return TRUE;
    }
    
    return FALSE;
}

status_t imCtiSerialSendByModeFuncRegisterCb(imCtiSerialSendByModeFuncPtr func)
{
    gImCtiSerialSendByModeFunc = func;
}

status_t imCtiSerialSendByMode(imCtiSerialSendInfo_t* info)
{
    status_t ret = ERROR;

    if (gImCtiSerialSendByModeFunc)
    {
        ret = gImCtiSerialSendByModeFunc(info);
    }

    return ret;
}

status_t propImCtiGetRegisterCb(imCtiGetCbRegister_t *imCtiCbRegister)
{
    if (NULL == imCtiCbRegister)
    {
        logWarn(imCtiLogName, "%s: param error \n", __FUNCTION__);
        return ERROR;
    }

    memcpy(&gImCtiCb, imCtiCbRegister, sizeof(imCtiGetCbRegister_t));
    return OK;
}

status_t imCtiOutputTriggerRegisterCb(imCtiOutputTriggerCb cb)
{
    if (NULL == cb)
    {
        logWarn(imCtiLogName, "%s: param error \n", __FUNCTION__);
        return ERROR;
    }

    gImCtiOutputCb = cb;
    return OK;
}

activeUriErr_e imCtiEgsOpen(imCtiUriRecvInfo_t *recvInfo)
{
    if (gImCtiCb.egsOpenCb)
    { 
        return gImCtiCb.egsOpenCb(recvInfo);
    }
    return ACTIVE_URI_UNCOMPLETED;
}

status_t imCtiRelayStatus(int32_t relay)
{
    if (gImCtiCb.relayStatusCb)
    {
        return gImCtiCb.relayStatusCb(relay);
    }
    return ERROR;
}

status_t imCtiEnableDoorSensorGet(int32_t relay)
{
    if (gImCtiCb.doorSensorGetCb)
    {
        return gImCtiCb.doorSensorGetCb(relay);
    }
    return OK;
}

status_t imCtiDoorSensorStatus(int32_t relay)
{
    if (gImCtiCb.sensorStatusCb)
    {
        return gImCtiCb.sensorStatusCb(relay);
    }
    return ERROR;
}

activeUriErr_e imCtiOutputTrigger(char* message)
{
    if (gImCtiOutputCb)
    { 
        return gImCtiOutputCb(message);
    }
    return ACTIVE_URI_UNCOMPLETED;
}