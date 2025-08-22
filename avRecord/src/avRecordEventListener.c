/**
 * @file  avRecordEventListener.c
 * @brief avRecord模块里需要监听的所有事件，都在这里入口初始化
 * @author ZhangLei 2025-08-21
*
*/

#include "avRecordMain.h"
#include "avRecordConfig.h"
#include "avRecordEventListener.h"
#include "vSotBaseDefs.h"
#include "uMem.h"
#include "uString.h"
#include "imCallApi.h"

#include "uEvent.h"
#include "logApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC int32_t avRecordInputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t avRecordOutputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t avRecordPersonDetectEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t avRecordKeywordEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t avRecordCallStateChangedProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t avRecordSysStartProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);

STATIC char *avRecordEvtListenerLogName = "vsot.avRecord.evt-listener";

status_t avRecordEventListenerInit()
{
    uEventCare("IM_SECURITY_INPUT_TRIGGER", (EVENTPROCESS)avRecordInputChangedEventProcess, NULL);
    uEventCare("IM_SECURITY_OUTPUT_TRIGGER", (EVENTPROCESS)avRecordOutputChangedEventProcess, NULL);
    uEventCare("IM_SECURITY_PERSON_DETECT_TRIGGER", (EVENTPROCESS)avRecordPersonDetectEventProcess, NULL);
    uEventCare("IM_DEVICE_KEYWORD_STATE", (EVENTPROCESS)avRecordKeywordEventProcess, NULL);
    uEventCare("IM_EVENT_CALL_CHANGED", (EVENTPROCESS)avRecordCallStateChangedProcess, NULL);
    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)avRecordSysStartProcess, NULL);
    return OK;
}

status_t avRecordEventListenerUninit()
{
    uEventClear("IM_SECURITY_INPUT_TRIGGER", (EVENTPROCESS)avRecordInputChangedEventProcess, NULL);
    uEventClear("IM_SECURITY_OUTPUT_TRIGGER", (EVENTPROCESS)avRecordOutputChangedEventProcess, NULL);
    uEventClear("IM_SECURITY_PERSON_DETECT_TRIGGER", (EVENTPROCESS)avRecordPersonDetectEventProcess, NULL);
    uEventClear("IM_DEVICE_KEYWORD_STATE", (EVENTPROCESS)avRecordKeywordEventProcess, NULL);
    
    return OK;
}

STATIC int32_t avRecordSysStartProcess(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    avRecordSystemStartedProcess();
    return OK;
}

STATIC int32_t avRecordInputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    avRecordMsg_t msg;
    avRecordInputChangeEvent_t *info = NULL;

    info = (avRecordInputChangeEvent_t *)eventParam;
    if (NULL == info)
    {
        return -1;
    }

    if (0 == info->trigger)
    {
        vSotDebug(avRecordEvtListenerLogName, "%s input reset", __FUNCTION__);
        return 0;
    }

    if (TRUE != avRecordConfigRecordByInputEnable())
    {
        vSotDebug(avRecordEvtListenerLogName, "%s input triger not enable", __FUNCTION__);
        return 0;
    }
    
    memset(&msg, 0, sizeof(avRecordMsg_t));
    msg.event = AV_RECORD_EVENT_INPUT;
    msg.u.inputChanged.index = info->index;
    msg.u.inputChanged.trigger = info->trigger;

    avRecordMsgSend(&msg);

    return 0;
}

STATIC int32_t avRecordOutputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    avRecordOutputChangeEvent_t *outputInfo = NULL;
    avRecordMsg_t msg;

    outputInfo = (avRecordOutputChangeEvent_t *)eventParam;

    if (NULL == outputInfo)
    {
        vSotWarn(avRecordEvtListenerLogName, "param invalid\n");
        return -1;
    }

    if (TRUE != avRecordConfigRecordByOutputEnable())
    {
        vSotDebug(avRecordEvtListenerLogName, "%s output triger not enable", __FUNCTION__);
        return 0;
    }

    if (0 == outputInfo->trigger)
    {        
        vSotDebug(avRecordEvtListenerLogName, "output reset\n");
        return -1;
    }

    vSotDebug(avRecordEvtListenerLogName, "input index=[%d], trigger=[%d]", outputInfo->index, outputInfo->trigger);

    memset(&msg, 0, sizeof(avRecordMsg_t));
    msg.event = AV_RECORD_EVENT_OUTPUT;
    msg.u.outputChanged.index = outputInfo->index;
    msg.u.outputChanged.trigger = outputInfo->trigger;
    msg.u.outputChanged.mode = outputInfo->mode;

    avRecordMsgSend(&msg);
    return 0;
}

STATIC int32_t avRecordPersonDetectEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    avRecordMsg_t msg;

    if (NULL == eventParam)
    {
        vSotError(avRecordEvtListenerLogName, "param invalid.\n");
        return -1;
    }

    if (TRUE != avRecordConfigRecordByPersonDetectEnable())
    {
        vSotDebug(avRecordEvtListenerLogName, "%s Person Detect triger not enable", __FUNCTION__);
        return 0;
    }

    memset(&msg, 0, sizeof(avRecordMsg_t));
    msg.event = AV_RECORD_EVENT_PERSON_DETECT;

    avRecordMsgSend(&msg);
    return 0;
}

STATIC int32_t avRecordKeywordEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    avRecordMsg_t msg;
    avRecordKeywordEvent_t *info = NULL;
    
    info = (avRecordKeywordEvent_t *)eventParam;
    if (NULL == info)
    {
        vSotError(avRecordEvtListenerLogName, "param invalid.\n");
        return -1;
    }

    if (TRUE != avRecordConfigRecordByKeywordEnable())
    {
        vSotDebug(avRecordEvtListenerLogName, "%s Person Detect triger not enable", __FUNCTION__);
        return 0;
    }

    memset(&msg, 0, sizeof(avRecordMsg_t));
    msg.event = AV_RECORD_EVENT_KEYWORD;
    msg.u.keywordReceived.keywordAlertType = info->keywordAlertType;

    avRecordMsgSend(&msg);
    return 0;
}

STATIC int32_t avRecordCallStateChangedProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    avRecordMsg_t msg;
    imCallInfo_t *info = NULL;
    char *callStateStrPtr = NULL;
    
    info = (imCallInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotError(avRecordEvtListenerLogName, "param invalid.\n");
        return -1;
    }  
    
    if (TRUE != avRecordConfigRecordByCallEnable())
    {
        vSotDebug(avRecordEvtListenerLogName, "%s call triger not enable", __FUNCTION__);
        return 0;
    }
    
    callStateStrPtr = avRecordCallInfoToString(info->changedState);
    if (TRUE != avRecordConfigCheckByCall(callStateStrPtr))
    {
        vSotDebug(avRecordEvtListenerLogName, "%s call state [%s] not match", __FUNCTION__, callStateStrPtr);
        return 0;
    }

    memset(&msg, 0, sizeof(avRecordMsg_t));
    msg.event = AV_RECORD_EVENT_CALL;
    msg.u.callChanged.state = info->changedState;
    msg.u.callChanged.chan = info->changedChan;

    avRecordMsgSend(&msg);
    return 0;
}