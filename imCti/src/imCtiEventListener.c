/**
 * @file  imCtiEventListener.c
 * @brief IMCTI模块里需要监听的所有事件，都在这里入口初始化
 * @author Shawn 2019-01-16
*
*/
#include "imCtiApi.h"
#include "imCtiEventListener.h"
#include "imCtiActionUrl.h"
#include "securityApi.h"
#include "vSotBaseDefs.h"
#include "inputConfig.h"
#include "outputConfig.h"
#include "uMem.h"
#include "uString.h"
#include "autoTestApi.h"

#include "ctiApi.h"
#include "uEvent.h"
#include "logApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC int32_t imCtiInputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiOutputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiTamperChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiDoorSensorChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiUartEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiNoiseEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiVMDEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiPersonDetectEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiKeywordEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);
STATIC int32_t imCtiEchoEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);

STATIC char *imCtiEvtListenerLogName = "vsot.imCti.evt-listener";
STATIC autoTestResult_e gAutoTestEchoResult = eAutoTestNotTested;

status_t imCtiEventListenerInit()
{
    uEventCare(IM_SECURITY_INPUT_TRIGGER, (EVENTPROCESS)imCtiInputChangedEventProcess, NULL);
    uEventCare(IM_SECURITY_OUTPUT_TRIGGER, (EVENTPROCESS)imCtiOutputChangedEventProcess, NULL);
    uEventCare(IM_SECURITY_TAMPER_TRIGGER, (EVENTPROCESS)imCtiTamperChangedEventProcess, NULL);
    uEventCare(IM_SECURITY_DOOR_SENSOR_TRIGGER, (EVENTPROCESS)imCtiDoorSensorChangedEventProcess, NULL);
    uEventCare(IM_EVENT_UART_ACTION_URI_EVENT, (EVENTPROCESS)imCtiUartEventProcess, NULL);
    uEventCare("IM_EVENT_NOISE_CHANGED", (EVENTPROCESS)imCtiNoiseEventProcess, NULL);
    uEventCare(IM_SECURITY_VMD_TRIGGER, (EVENTPROCESS)imCtiVMDEventProcess, NULL);
    uEventCare(IM_SECURITY_PERSON_DETECT_TRIGGER, (EVENTPROCESS)imCtiPersonDetectEventProcess, NULL);
    uEventCare(IM_DEVICE_KEYWORD_STATE, (EVENTPROCESS)imCtiKeywordEventProcess, NULL);
    uEventCare("AUTO_TEST_RESULT_EVENT", (EVENTPROCESS)imCtiEchoEventProcess, NULL);

    return OK;
}

status_t imCtiEventListenerUninit()
{
    uEventClear(IM_SECURITY_INPUT_TRIGGER, (EVENTPROCESS)imCtiInputChangedEventProcess, NULL);
    uEventClear(IM_SECURITY_OUTPUT_TRIGGER, (EVENTPROCESS)imCtiOutputChangedEventProcess, NULL);
    uEventClear(IM_SECURITY_TAMPER_TRIGGER, (EVENTPROCESS)imCtiTamperChangedEventProcess, NULL);
    uEventClear(IM_SECURITY_DOOR_SENSOR_TRIGGER, (EVENTPROCESS)imCtiDoorSensorChangedEventProcess, NULL);
    uEventClear(IM_EVENT_UART_ACTION_URI_EVENT, (EVENTPROCESS)imCtiUartEventProcess, NULL);
    uEventClear(IM_SECURITY_VMD_TRIGGER, (EVENTPROCESS)imCtiVMDEventProcess, NULL);
    uEventClear("AUTO_TEST_RESULT_EVENT", (EVENTPROCESS)imCtiEchoEventProcess, NULL);
    
    return OK;
}

STATIC int32_t imCtiInputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    imInputRaiseInfo_t *inputInfo = NULL;
    imCtiActionUrlType_e type = VSOT_ACTION_URL_NONE;

    inputInfo = (imInputRaiseInfo_t *)eventParam;
   
    if (NULL == inputInfo)
    {
        vSotWarn(imCtiEvtListenerLogName, "param invalid\n");
        return -1;
    }

    if (0>=inputInfo->index || inputInfo->index>inputConfigGetInputNums())
    {
        vSotWarn(imCtiEvtListenerLogName, "index=[%d] error\n", inputInfo->index);
        return -1;
    }
    
    vSotDebug(imCtiEvtListenerLogName, "input index=[%d], trigger=[%d]", inputInfo->index, inputInfo->trigger);
    
    if (ACTION_URL_INPUT_1 == inputInfo->index)
    {
        type = (inputInfo->trigger ? VSOT_ACTION_URL_INPUT1 : VSOT_ACTION_URL_RST_INPUT1);
    }
    else if (ACTION_URL_INPUT_2 == inputInfo->index)
    {
        type = (inputInfo->trigger ? VSOT_ACTION_URL_INPUT2 : VSOT_ACTION_URL_RST_INPUT2);
    }
    else if (ACTION_URL_INPUT_3 == inputInfo->index)
    {
        type = (inputInfo->trigger ? VSOT_ACTION_URL_INPUT3 : VSOT_ACTION_URL_RST_INPUT3);
    }
    else
    {
        return -1;
    }

    imCtiActionUrlMsgSendByType(type, -1);

    return 0;
}

STATIC int32_t imCtiOutputChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    imOutputRaiseInfo_t *outputInfo = NULL;
    imCtiActionUrlType_e type = VSOT_ACTION_URL_NONE;
    //outputTriggerMode_e  outputMode = OUTPUT_TRIGGER_BY_NONE;

    outputInfo = (imOutputRaiseInfo_t *)eventParam;

    if (NULL == outputInfo)
    {
        vSotWarn(imCtiEvtListenerLogName, "param invalid\n");
        return -1;
    }

    if (0>=outputInfo->index || outputInfo->index>outputConfigGetOutputNums())
    {
        vSotWarn(imCtiEvtListenerLogName, "index=[%d] error\n", outputInfo->index);
        return -1;
    }

    vSotDebug(imCtiEvtListenerLogName, "input index=[%d], trigger=[%d]", outputInfo->index, outputInfo->trigger);

    if (ACTION_URL_OUTPUT_1 == outputInfo->index)
    {
        type = (outputInfo->trigger ? VSOT_ACTION_URL_OUTPUT1 : VSOT_ACTION_URL_RST_OUTPUT1);
    }
    else if (ACTION_URL_OUTPUT_2 == outputInfo->index)
    {
        type = (outputInfo->trigger ? VSOT_ACTION_URL_OUTPUT2 : VSOT_ACTION_URL_RST_OUTPUT2);
    }
    else
    {
        return -1;
    }

    imCtiActionUrlMsgSendByType(type,outputInfo->mode);
    return 0;
}

STATIC int32_t imCtiTamperChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{    
    if (NULL == eventParam)
    {
        vSotWarn(imCtiEvtListenerLogName, "param invalid\n");
        return -1;
    }
    
    if (1 == *eventParam)
    {
        imCtiActionUrlMsgSendByType(VSOT_ACTION_URL_TAMPER, -1);
    }
    else
    {
        imCtiActionUrlMsgSendByType(VSOT_ACTION_URL_RST_TAMPER, -1);
    }
    
    return 0;
}
STATIC int32_t imCtiDoorSensorChangedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    imSensorRaiseInfo_t *sensorInfo = NULL;
    imCtiActionUrlType_e type = VSOT_ACTION_URL_NONE;

    if (NULL == eventParam)
    {
        vSotWarn(imCtiEvtListenerLogName, "param invalid\n");
        return -1;
    }

    sensorInfo = (imSensorRaiseInfo_t *)eventParam;

    if (1 == sensorInfo->index)
    {
        if(1 == sensorInfo->trigger)
        {
            if (IM_SENSOR_EVENT_DOOR_NOT_CLOSED == sensorInfo->eventType)
            {
                type =  VSOT_ACTION_URL_SENSOR1;
            }
            else if (IM_SENSOR_EVENT_FORCED_OPEN == sensorInfo->eventType)
            {
                type = VSOT_ACTION_URL_FORCE_OPEN_SENSOR1;
            }
            else
            {

            }
        }
        else
        {
            type =  VSOT_ACTION_URL_RST_SENSOR1;
        }
    }
    else if (2 == sensorInfo->index)
    {
        if(1 == sensorInfo->trigger)
        {
            if (IM_SENSOR_EVENT_DOOR_NOT_CLOSED == sensorInfo->eventType)
            {
                type =  VSOT_ACTION_URL_SENSOR2;
            }
            else if (IM_SENSOR_EVENT_FORCED_OPEN == sensorInfo->eventType)
            {
                type = VSOT_ACTION_URL_FORCE_OPEN_SENSOR2;
            }
            else
            {
                
            }
        }
        else
        {
            type =  VSOT_ACTION_URL_RST_SENSOR2;
        }

    }
    else
    {
        return -1;
    }

    imCtiActionUrlMsgSendByType(type, -1);
    return 0;
}

STATIC int32_t imCtiUartEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    char *uartMsg = NULL;

    if (NULL == eventParam)
    {
        vSotError(imCtiEvtListenerLogName, "param invalid.\n");
        return -1;
    }

    uartMsg = (char *)uMalloc(paramSize);
    if (NULL == uartMsg)
    {
        vSotError(imCtiEvtListenerLogName, "uMalloc failed.\n");
        return -1;
    }

    memcpy(uartMsg, (char *)eventParam, paramSize);

    imCtiActionUrlUartAlarmReport(VSOT_ACTION_URL_UART, 0, (void *)uartMsg, paramSize);
    return 0;
}

STATIC int32_t imCtiNoiseEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
	
    if (NULL == eventParam)
    {
	vSotError(imCtiEvtListenerLogName, "param invalid.\n");
	return -1;
    }
	
    imCtiActionUrlMsgSendByType(VSOT_ACTION_URL_NOISE, -1);
    return 0;
}

STATIC int32_t imCtiVMDEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    int32_t trigger = 0;

    trigger = *eventParam;
    if (1 != trigger)
    {
        vSotError(imCtiEvtListenerLogName, "VDM is trigger\n");
        return -1;
    }

    imCtiActionUrlMsgSendByType(VSOT_ACTION_URL_VMD, -1);
    return 0;
}


STATIC int32_t imCtiPersonDetectEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    if (NULL == eventParam)
    {
        vSotError(imCtiEvtListenerLogName, "param invalid.\n");
        return -1;
    }

    imCtiActionUrlMsgSendByType(VSOT_ACTION_URL_PERSON_DETECT, -1);
    return 0;
}

STATIC int32_t imCtiKeywordEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    if (NULL == eventParam)
    {
        vSotError(imCtiEvtListenerLogName, "param invalid.\n");
        return -1;
    }

    imCtiActionUrlMsgSendByType(VSOT_ACTION_URL_KEYWORD, -1);
    return 0;
}

STATIC int32_t imCtiEchoEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    autoTestResultEvent_t *result = NULL;
    int32_t trigger = 0;

    if (NULL == eventParam)
    {
        vSotError(imCtiEvtListenerLogName, "param invalid.\n");
        return -1;
    }

    result = (autoTestResultEvent_t *)eventParam;
    if (eAutoTestTypeEcho != result->type)
    {
        vSotError(imCtiEvtListenerLogName, "type is not echo.\n");
        return -1;
    }

    if (eAutoTestSuccess != result->result && eAutoTestFailure != result->result)
    {
        vSotError(imCtiEvtListenerLogName, "result is invalid.[%d]\n", result->result);
        return -1;
    }

    if (gAutoTestEchoResult == result->result)
    {
        vSotDebug(imCtiEvtListenerLogName, "echo result no change.[%d]\n", result->result);
        return 0;
    }

    if (eAutoTestSuccess == result->result)
    {
        trigger = 0;
    }
    else if (eAutoTestFailure == result->result)
    {
        trigger = 1;
    }
    else
    {
        vSotError(imCtiEvtListenerLogName, "result is invalid.[%d]\n", result->result);
        return -1;
    }

    gAutoTestEchoResult = result->result;

    imCtiActionUrlMsgSendByType(VSOT_ACTION_URL_ECHO, trigger);
    return 0;
}