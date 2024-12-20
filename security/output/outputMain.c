/**
 * @file outputMain.c
 * @brief output模块主处理函数
 * @author Candy 2018-12-05
 */

#include "securityApi.h"
#include "securityConfig.h"
#include "imDeviceApi.h"
#include "imApi.h"
#include "outputApi.h"
#include "outputConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "uTimer.h"
#include "uString.h"
#include "configApi.h"
#include "dmApi.h"
#include "cfmApi.h"
#include "relayLogs.h"
#include "pmProtocol.h"
#include "securityConfig.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define OUTPUT_CALL_STATE_VALUES_MAX  12
#define OUTPUT_CALL_STATE_NUMS_MAX  8
#define IM_SECURITY_OUTPUT_URI_TIME_PREFIX    "time"
#define MAX_TRIGGER_STATE_NUM       16
#define MAX_TRIGGER_STATE_LEN       32

typedef struct
{
    int32_t outputStatus[OUTPUT_NUMS_MAX];
    outputTriggerMode_e triggerBy[OUTPUT_NUMS_MAX];
    uint32_t outputTimerId[OUTPUT_NUMS_MAX];
    uint32_t ringTimerId;
    uint32_t ledTimerId;
    uint32_t hangupTimerId;
}imOutputContext_t;


STATIC char *imOutputLogName = "vsot.output.main";
STATIC bool_t gOutputInitialized = FALSE;
STATIC imOutputContext_t gOutputInfo;
STATIC int32_t gOutputResetTimeValue[OUTPUT_NUMS_MAX];  //毫秒级
typedef struct {
    char key[32];
    char value[32];
}imOutputKeyValue_t;

int32_t imSecurityOutputStateGet(int32_t index)
{
    imOutputStatus_e state = IM_OUTPUT_STATE_UNAVAILABLE;

    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imOutputLogName, "%s index=[%d] error\n", __FUNCTION__, index);
        return ERROR;
    }

    return gOutputInfo.outputStatus[index];
}


STATIC status_t imSecurityOutputLedTimeOutProcess(int32_t index)
{
    gOutputInfo.ledTimerId = 0;

    dmLedCtl(DM_LED_LOCK, DM_LED_CTL_OFF, DM_LED_COLOR_RED, 0, 0);

    vSotDebug(imOutputLogName, "output index=[%d] led timeout \n", index);
        
    return OK;
}

STATIC status_t imSecurityOutputRingToneTimeOutProcess(int32_t index)
{
    gOutputInfo.ringTimerId = 0;
    
    imRingToneStop(IM_TONE_OUTPUT_TRIGGER);

    vSotDebug(imOutputLogName, "output index=[%d] ring timeout \n", index);

    return OK;
}

STATIC status_t imSecurityOutputResetTimeOutProcess(int32_t index)
{
    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", index);
        return ERROR;
    }

    gOutputInfo.outputTimerId[index] = 0;
    imSecurityOutputResetTimeOutInform(index, gOutputInfo.triggerBy[index]);

    return OK;
}

STATIC status_t imSecurityOutputHangupTimeOutProcess()
{
    gOutputInfo.hangupTimerId = 0;
    
    imSecurityOutputHangupTimeOutInform();

    return OK;
}

status_t imSecurityOutputHangupProcess()
{
    dmKeyGenerateJob(KEY_RELEASE); /* 有点暴力     后面优化*/
    return OK;
}

status_t imSecurityOutputParseKeyValue(char *token, imOutputKeyValue_t *kv)
{
    if(token == NULL || kv == NULL)
    {
        return ERROR;
    }
    char *equalSign = strchr(token, '=');
    if (equalSign == NULL) {
        return ERROR;
    }

    size_t keyLen = equalSign - token + 1;
    uStrSafeCopy(kv->key, keyLen, token); 
    uStrSafeCopy(kv->value, sizeof(kv->value), equalSign + 1);
    
    return OK;
}


status_t imSecurityOutputParseActionUriMessage(char *message, imOutputKeyValue_t *kvArray, size_t arraySize)
{
    if(message == NULL || kvArray == NULL || arraySize <= 0)
    {
        return ERROR;
    } 
    char *token = NULL;
    char *savePtr = NULL;
    int32_t index = 0;

    token = strtok_r(message, "&", &savePtr);
    while (token != NULL && index < arraySize)
    {
        if (imSecurityOutputParseKeyValue(token, &kvArray[index]) == OK)
        {
            index++;
        }
        token = strtok_r(NULL, "&", &savePtr);
    }

    return OK;
}
status_t imSecurityOutputResetProcess(int32_t index, outputTriggerMode_e mode)
{
    imOutputRaiseInfo_t info;
    imOutputStatus_e triggerState = 0;
    
    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", index);
        return ERROR;
    }

    if (gOutputInfo.triggerBy[index] != mode)
    {
        vSotInfo(imOutputLogName, "index=[%d] triggedBy=[%d] not equal cur=[%d]\n", 
            index, gOutputInfo.triggerBy[index], mode);
        
        //return ERROR;
    }

    if (gOutputInfo.outputTimerId[index] > 0)
    {
        uTimerDel(gOutputInfo.outputTimerId[index]);
    }
    gOutputInfo.outputTimerId[index] = 0;
    gOutputResetTimeValue[index] = -1;

    triggerState = outputConfigGetOutputDefaultState(index);
    if (triggerState == gOutputInfo.outputStatus[index])
    {
        /*do nothing*/
        vSotInfo(imOutputLogName, "state=[%d] already reset!\n", triggerState);
        return OK;
    }

    /*重置输出口的状态*/
    imDeviceOutputStatusSet(index+1, triggerState);
    gOutputInfo.outputStatus[index] = triggerState;
    gOutputInfo.triggerBy[index] = OUTPUT_TRIGGER_BY_NONE;

    vSotInfo(imOutputLogName, "output[%d] reset by [%d], newstate=[%d]\n", index, mode, triggerState);

    /*上报通知action url*/
    memset(&info, 0, sizeof(imOutputRaiseInfo_t));
    info.trigger = 0;
    info.index = index+1;
    info.mode = mode;
    uEventRaise(IM_SECURITY_OUTPUT_TRIGGER, (int32_t *)&info, sizeof(imOutputRaiseInfo_t));

    return OK;
    
}

STATIC status_t imSecurityOutputTriggerProcess(int32_t index, outputTriggerMode_e mode)
{
    imOutputStatus_e triggerState = 0;
    imOutputRaiseInfo_t info;
    char ringName[40];
    int32_t ringDuration;
    int32_t outputDuration;
    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", index);
        return ERROR;
    }
    
    triggerState = outputConfigGetOutputDefaultState(index);
    triggerState = abs(triggerState-1);
    if (triggerState == gOutputInfo.outputStatus[index])
    {
        vSotInfo(imOutputLogName, "state=[%d] already triggered!\n", triggerState);

        if (mode == gOutputInfo.triggerBy[index])
        {
            return OK;
        }
    }
    else
    {
        /*设置输出口的状态*/
        imDeviceOutputStatusSet(index+1, triggerState);
        gOutputInfo.outputStatus[index] = triggerState;
    }

    gOutputInfo.triggerBy[index] = mode;

    vSotInfo(imOutputLogName, "output[%d] triggered by [%d], newstate=[%d]\n", index, mode, triggerState);

    if (outputConfigGetOutputHangupEnable(index))
    {
        int32_t hangupDelay = outputConfigGetOutputHangupDelay(index);
        
        if (gOutputInfo.hangupTimerId > 0)
        {
            uTimerDel(gOutputInfo.hangupTimerId);
        }
        if (hangupDelay > 0)
        {
            gOutputInfo.hangupTimerId = uTimerAddSec((void*)imSecurityOutputHangupTimeOutProcess, 0, hangupDelay);
        }
        else
        {
            imSecurityOutputHangupProcess();
        }
    }
    
    memset(ringName, 0, sizeof(ringName));
    if (OUTPUT_TRIGGER_BY_SMS == mode)
    {
        securityConfigGetOutputSmsRingName(ringName, sizeof(ringName));
    }
    else if (OUTPUT_TRIGGER_BY_DTMF == mode)
    {
        securityConfigGetOutputDtmfRingName(ringName, sizeof(ringName));
    }
    else if (OUTPUT_TRIGGER_BY_URI == mode)
    {
        securityConfigGetOutputUriRingName(ringName, sizeof(ringName));
    }
    else if (OUTPUT_TRIGGER_BY_DSSKEY == mode)
    {
        securityConfigGetOutputDsskeyRingName(ringName, sizeof(ringName));
    }
    else
    {
        /*do nothing*/
    }

    /*播ring*/
    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        ringDuration = securityConfigGetRingToneDuration();
        if (gOutputInfo.ringTimerId <= 0)
        {
            gOutputInfo.ringTimerId = uTimerAddSec((void*)imSecurityOutputRingToneTimeOutProcess, (void*)index, ringDuration);
            imRingTonePlay(IM_TONE_OUTPUT_TRIGGER, ringName, NULL);
        }
        else
        {
            /*已经在播了，先停掉，播自己的*/
            imRingToneStop(IM_TONE_OUTPUT_TRIGGER);
            imRingTonePlay(IM_TONE_OUTPUT_TRIGGER, ringName, NULL);
            uTimerRefreshSec(gOutputInfo.ringTimerId, ringDuration);
        }
    }

    if (gOutputInfo.outputTimerId[index] > 0)
    {
        uTimerDel(gOutputInfo.outputTimerId[index]);
        gOutputInfo.outputTimerId[index] = 0;
    }

    if ((OUTPUT_TRIGGER_BY_SMS==mode) || (OUTPUT_TRIGGER_BY_URI==mode) || (OUTPUT_TRIGGER_BY_INPUT==mode)
            || (OUTPUT_TRIGGER_BY_DSSKEY==mode) || ((OUTPUT_TRIGGER_BY_DTMF==mode) && (OUTPUT_DTMF_RESET_BY_DURATION==outputConfigGetOutputDtmfResetMode(index)))
            || (OUTPUT_TRIGGER_BY_ONVIF==mode) || (OUTPUT_TRIGGER_BY_AI_DETECT==mode))
    {
        /*起定时器复位*/
        if (gOutputResetTimeValue[index] >= 0)
        {
            outputDuration = gOutputResetTimeValue[index]; //毫秒级
        }
        else
        {
            outputDuration = outputConfigGetOutputDuration(index) * 1000;  //秒级转毫秒
        }
        if(outputDuration >0)
        {
            if (gOutputInfo.outputTimerId[index] <= 0)
            {
                gOutputInfo.outputTimerId[index] = uTimerAdd((void*)imSecurityOutputResetTimeOutProcess, (void*)index, outputDuration);
            }
            else
            {
                uTimerRefresh(gOutputInfo.outputTimerId[index], outputDuration);
            }

            if (OUTPUT_TRIGGER_BY_DSSKEY == mode)
            {
                if (gOutputInfo.ledTimerId <= 0)
                {
                    gOutputInfo.ledTimerId = uTimerAddSec((void*)imSecurityOutputLedTimeOutProcess, (void*)index, outputDuration);
                    dmLedCtl(DM_LED_LOCK, DM_LED_CTL_BLINK_FAST, DM_LED_COLOR_RED, 0, 0);
                }
                else
                {
                    uTimerRefreshSec(gOutputInfo.ledTimerId, outputDuration);
                }
            }
        }
       
    }
    
    /*上报通知action url*/
    memset(&info, 0, sizeof(imOutputRaiseInfo_t));
    info.trigger = 1;
    info.index = index+1;
    info.mode = mode;
    uEventRaise(IM_SECURITY_OUTPUT_TRIGGER, (int32_t *)&info, sizeof(imOutputRaiseInfo_t));

    return OK;
}

status_t imSecurityOutputStateChangedProcess(imOutputStatus_e state, int32_t index)
{
    imOutputRaiseInfo_t info;
    
    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", index);
        return ERROR;
    }
    
    if (state == gOutputInfo.outputStatus[index])
    {
        vSotDebug(imOutputLogName, "state=[%d] not changed\n", state);
        return OK;
    }

    gOutputInfo.outputStatus[index] = state;

    vSotWarn(imOutputLogName, "output[%d] state=[%d] changed\n", index, state);
    
    return OK;
}

status_t imSecurityOutputTriggerByInputProcess(bool_t inputTrigger, char *inputStr)
{
    int32_t outputNums = 0;
    int32_t i = 0;
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputByInputEnable(i))
        {
            if (TRUE==outputConfigCheckOutputByInput(i, inputStr))
            {
                if (TRUE==inputTrigger)
                {
                    imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_INPUT);
                    if (securityConfigGetEnableLogs())
                    {
                        relayLogsInfo_t logsInfo;
                        
                        memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                        logsInfo.relay = i;
                        logsInfo.openResult = RELAY_OPEN_SUCCESS;
                        logsInfo.openType = RELAY_OPEN_TYPE_INPUT;
                        logsInfo.openTime = time(NULL);
                        relayLogsInfoAdd(&logsInfo);
                    }
                }
                else
                {
                    /*输入口恢复的时候，不恢复输出口的状态*/
                    //imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_INPUT);
                }
            }
            else
            {
                vSotDebug(imOutputLogName, "message=[%s] not process", inputStr);
            }
        }
        else
        {
            vSotDebug(imOutputLogName, "output[%d] not enable [%s]", i, inputStr);
        }
    }

    return OK;
}
status_t imSecurityOutputTriggerByHumanoidProcess()
{
    int32_t outputNums = 0;
    int32_t i = 0;
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputByHumanoidEnable(i))
        {
            imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_AI_DETECT);
        }
    }

    return OK;
}

status_t imSecurityOutputResetBySms(int32_t index, char *message)
{
    status_t ret = ERROR;

    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(imOutputLogName, "param error");
        return ret;
    }

    if (outputConfigGetOutputEnable(index) && outputConfigGetOutputSmsEnable(index))
    {
        if (TRUE==outputConfigCheckOutputSmsReset(index, message))
        {
            ret = imSecurityOutputResetProcess(index, OUTPUT_TRIGGER_BY_SMS);
        }
    }
    else
    {
        vSotDebug(imOutputLogName, "output[%d] not enable SMS", index);
    }

    return ret;
}

status_t imSecurityOutputTriggerBySmsWithIndex(int32_t index, char *message, bool_t mode)
{
    status_t ret = ERROR;

    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(imOutputLogName, "param error");
        return ret;
    }

    if (TRUE == mode)
    {
        gOutputResetTimeValue[index] = 0;
    }

    if (outputConfigGetOutputEnable(index) && outputConfigGetOutputSmsEnable(index))
    {
        if (TRUE==outputConfigCheckOutputSmsCode(index, message))
        {
            ret = imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_SMS);
            if (securityConfigGetEnableLogs())
            {
                relayLogsInfo_t logsInfo;
                
                memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                logsInfo.relay = index;
                logsInfo.openResult = RELAY_OPEN_SUCCESS;
                logsInfo.openType = RELAY_OPEN_TYPE_SMS;
                logsInfo.openTime = time(NULL);
                relayLogsInfoAdd(&logsInfo);
            }
        }
        else
        {
            /*do nothing*/
            vSotDebug(imOutputLogName, "message=[%s] not trigger", message);
        }
    }
    else
    {
        vSotDebug(imOutputLogName, "output[%d] not enable SMS", index);
    }

    return ret;
}


status_t imSecurityOutputTriggerBySmsProcess(imSecuritySmsEvent_t smsReceived)
{
    int32_t i = 0;
    int32_t outputNums = 0;

    if (NULL==smsReceived.content || 0==strlen(smsReceived.content))
    {
        vSotDebug(imOutputLogName, "param error");
        return ERROR;
    }

    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        imSecurityOutputTriggerBySmsWithIndex(i, smsReceived.content, FALSE);
        imSecurityOutputResetBySms(i, smsReceived.content);
    }

    outputSmsJsonProcess(smsReceived);

    return OK;
}

status_t imSecurityOutputTriggerByUriProcess(char *message)
{
    char *ptr = NULL;
    int32_t index = 0;
    char *outputValue = NULL;
    int32_t i = 0;
    imOutputKeyValue_t kvArray[3] = {0}; // 目前最多支持三个参数

    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(imOutputLogName, "param error");
        return ERROR;
    }

    if (imSecurityOutputParseActionUriMessage(message, kvArray, sizeof(kvArray)/sizeof(imOutputKeyValue_t)) != OK)
    {
        return ERROR;
    }

    ptr = strstr(message, IM_SECURITY_OUTPUT_URI_PREFIX);
    if (NULL == ptr)
    {
        vSotInfo(imOutputLogName, "message parse error");
        return ERROR;
    }
    
    ptr += strlen(IM_SECURITY_OUTPUT_URI_PREFIX);
    index = atoi(ptr)-1;

    if (index <0 || index>=outputConfigGetOutputNums())
    {
        vSotInfo(imOutputLogName, "index=[%d] error", index);
        return ERROR;
    }

    for (i = 0; i < sizeof(kvArray)/sizeof(imOutputKeyValue_t); i++) 
    {
        if (strcasecmp(kvArray[i].key, IM_SECURITY_OUTPUT_URI_TIME_PREFIX) == 0)
        {
            gOutputResetTimeValue[index] = atoi(kvArray[i].value);
        }
        else if (strncasecmp(kvArray[i].key, IM_SECURITY_OUTPUT_URI_PREFIX, strlen(IM_SECURITY_OUTPUT_URI_PREFIX)) == 0)
        {
            outputValue = kvArray[i].value;
        }
        else  //解析更多参数...
        {
            
        }
    }

    if (0==outputConfigGetOutputEnable(index) || 0==outputConfigGetOutputUriEnable(index))
    {
        vSotInfo(imOutputLogName, "index=[%d] not enable uri", index);
        return OK;
    }

    if (TRUE==outputConfigCheckOutputUriCode(index, outputValue))
    {

        imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_URI);

        if (securityConfigGetEnableLogs())
        {
            relayLogsInfo_t logsInfo;
            
            memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
            logsInfo.relay = index;
            logsInfo.openResult = RELAY_OPEN_SUCCESS;
            logsInfo.openType = RELAY_OPEN_TYPE_ACTIVE_URI;
            logsInfo.openTime = time(NULL);
            relayLogsInfoAdd(&logsInfo);
        }
    }
    else if (TRUE==outputConfigCheckOutputUriReset(index, outputValue))
    {
        imSecurityOutputResetProcess(index, OUTPUT_TRIGGER_BY_URI);
    }
    else
    {
        /*do nothing*/
        vSotDebug(imOutputLogName, "message=[%s] not process", message);
        return ERROR;
    }
    
    return OK;
}

bool_t imSecurityOutputTriggerByDtmfProcess(char *dtmfBuf)
{
    bool_t dtmfMatch = FALSE;
    int32_t outputNums = 0;
    int32_t i = 0;
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputDtmfEnable(i))
        {
            if (TRUE==outputConfigCheckOutputDtmfCode(i, dtmfBuf))
            {
                dtmfMatch = TRUE;
                imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_DTMF);
                if (securityConfigGetEnableLogs())
                {
                    relayLogsInfo_t logsInfo;
                    
                    memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                    logsInfo.relay = i;
                    logsInfo.openResult = RELAY_OPEN_SUCCESS;
                    logsInfo.openType = RELAY_OPEN_TYPE_REMOTEPWD;
                    logsInfo.openTime = time(NULL);
                    relayLogsInfoAdd(&logsInfo);
                }
            }
            else if (TRUE==outputConfigCheckOutputDtmfReset(i, dtmfBuf))
            {
                dtmfMatch = TRUE;
                imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_DTMF);
            }
            else
            {
                vSotDebug(imOutputLogName, "message=[%s] not process", dtmfBuf);
            }
        }
        else
        {
            vSotDebug(imOutputLogName, "output[%d] not enable DTMF", i);
        }
        
    }

    return dtmfMatch;
    
}

/**
 * @brief 通话结束把DTMF复位
 */
status_t imSecurityOutputResetByCallProcess()
{
    int32_t outputNums = 0;
    int32_t i = 0;
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if ((OUTPUT_TRIGGER_BY_DTMF==gOutputInfo.triggerBy[i])
                && (OUTPUT_DTMF_RESET_BY_CALL==outputConfigGetOutputDtmfResetMode(i)))
        {
            imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_DTMF);
        }
    }

    return OK;
}

status_t imSecurityOutputTriggerByOnvifProcess(imSecurityOnvifEvent_t event)
{
    if (event.relayStatus)
    {
        /*inactive : 1*/
        imSecurityOutputResetProcess(event.relayIndex-1, OUTPUT_TRIGGER_BY_ONVIF);
    }
    else
    {
        /*active : 0*/
        imSecurityOutputTriggerProcess(event.relayIndex-1, OUTPUT_TRIGGER_BY_ONVIF);

        if (securityConfigGetEnableLogs())
        {
            relayLogsInfo_t logsInfo;

            memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
            logsInfo.relay = event.relayIndex-1;
            logsInfo.openResult = RELAY_OPEN_SUCCESS;
            logsInfo.openType = RELAY_OPEN_TYPE_ONVIF;
            logsInfo.openTime = time(NULL);
            relayLogsInfoAdd(&logsInfo);
        }
    }

    return OK;
}

status_t imSecurityOutputTriggerByKeywordProcess(bool_t keywordTrigger)
{
    int32_t outputNums = 0;
    int32_t i = 0;
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i < outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputByKeywordEnable(i))
        {
            if (TRUE == keywordTrigger)
            {
                imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_KEYWORD);
            }
            else
            {
                imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_KEYWORD);
            }
        }
        else
        {
            vSotDebug(imOutputLogName, "output[%d] not enable keyword", i);
        }
    }

    return OK;
}

status_t imCallStateTriggerCmp(int16_t number, char (*triggerState)[MAX_TRIGGER_STATE_LEN], char *callState)
{
    int16_t i;

    if (NULL == triggerState || NULL == callState)
    {
        return ERROR;
    }
    
    for (i = 0; i < number; i++)
    {
        if (!strcasecmp(callState, triggerState[i]))
        {
            return OK;
        }
    }

    return ERROR;
}

status_t imSecurityOutputCallStateTriggerCheck(int32_t chan, int32_t index, cfmCallState_e state)
{
    cfmCallInfo_t *callInfo = NULL;
    char triggerState[MAX_TRIGGER_STATE_NUM][MAX_TRIGGER_STATE_LEN] = {0};
    int16_t num = 0;
    
    char *pTriggerState = outputConfigGetOutputCallState(index, NULL, 0);
    
    num = uStrListGet(pTriggerState, triggerState, MAX_TRIGGER_STATE_NUM, MAX_TRIGGER_STATE_LEN, ',');
    if (num > MAX_TRIGGER_STATE_NUM)
    {
        num = MAX_TRIGGER_STATE_NUM;
    }

    vSotWarn(imOutputLogName, "chan=[%d], index=[%d], state=[%d]", chan, index, state);
    getCallInfo(chan, &callInfo);

    if (CALL_STATE_TALKING == state)
    {
        if (NULL==callInfo)
        {
            vSotWarn(imOutputLogName, "callInfo error, chan=[%d]", chan);
            return FALSE;
        }
        
        if ((CALL_FEATURE_TYPE_INTERCOM == callInfo->dialedNumInfo.featureType) && (OK == imCallStateTriggerCmp(num, triggerState, "Talking(Intercom)"))) 
        {
            return TRUE;
        }
        else if ((pmValidateMulticateProtocolByLine(callInfo->dialedNumInfo.line)) && (OK == imCallStateTriggerCmp(num, triggerState, "Talking(Mcast)")))
        {
            return TRUE;
        }
        else if (pmValidateSipProtocolByLine(callInfo->dialedNumInfo.line))
        {
            if ((CALL_DIR_INCOMING==callInfo->callDirection||CALL_DIR_MISSED==callInfo->callDirection) 
                && (OK == imCallStateTriggerCmp(num, triggerState, "Talking(Called)") || OK == imCallStateTriggerCmp(num, triggerState, "Talking(Sip)")))/*兼容Talking(Sip)配置*/
            {
                return TRUE;
            }
            else if ((CALL_DIR_OUTGOING == callInfo->callDirection) && (OK == imCallStateTriggerCmp(num, triggerState, "Talking(Calling)")))
            {
                return TRUE;
            }
            else
            {
                return FALSE;
            }
        }
        else
        {
            return FALSE;
        }
    }
    else if (CALL_STATE_RING == state)
    {
        if (OK == imCallStateTriggerCmp(num, triggerState, "Ringing"))
        {
            return TRUE;
        }
        else
        {
            return FALSE;
        }
    }
    else if ((CALL_STATE_ALERTING == state) || (CALL_STATE_TRYING == state))
    {
        if (OK == imCallStateTriggerCmp(num, triggerState, "Calling"))
        {
            return TRUE;
        }
        else
        {
            return FALSE;
        }
    }
    else
    {
        return FALSE;
    }
    
    return FALSE;
    
}

status_t imSecurityOutputTriggerByCallProcess(int32_t chan, cfmCallState_e state)
{
    int32_t outputNums = 0;
    int32_t i = 0;

    if (CALL_STATE_IDLE == state)
    {
        if (gOutputInfo.hangupTimerId > 0)
        {
            uTimerDel(gOutputInfo.hangupTimerId);
            gOutputInfo.hangupTimerId = 0;
        }
    }
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputCallEnable(i))
        {
            if (TRUE == imSecurityOutputCallStateTriggerCheck(chan, i, state))
            {
                imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_CALL);

                if (securityConfigGetEnableLogs())
                {
                    relayLogsInfo_t logsInfo;
                    
                    memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                    logsInfo.relay = i;
                    logsInfo.openResult = RELAY_OPEN_SUCCESS;
                    logsInfo.openType = RELAY_OPEN_TYPE_CALL_STATE;
                    logsInfo.openTime = time(NULL);
                    relayLogsInfoAdd(&logsInfo);
                }
            }
            else
            {
                if (OUTPUT_TRIGGER_BY_CALL == gOutputInfo.triggerBy[i])
                {
                    imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_CALL);
                }
                else
                {
                    vSotInfo(imOutputLogName, "output[%d] not triggered by Call", i);
                }
            }
        }
        else
        {
            vSotDebug(imOutputLogName, "output[%d] not enable Call", i);
        }
    }

    return OK;
}

status_t imSecurityOutputResetByAte()
{
    int32_t i = 0;
    int32_t outputNums = 0;
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        imDeviceOutputStatusSet(i+1, gOutputInfo.outputStatus[i]);
    }

    return OK;
}

status_t imSecurityOutputTriggerByDsskeyProcess(char *dsskeyValue)
{
    int32_t index = 0;
    int32_t sipState = 0, i;
    bool_t isRegister = FALSE;
    int32_t outputNums = 0;
    
    if (NULL==dsskeyValue || 0==strlen(dsskeyValue))
    {
        vSotDebug(imOutputLogName, "param error");
        return ERROR;
    }

    outputNums = outputConfigGetOutputNums();
    for (index=0; index<outputNums; index++)
    {
        if (outputConfigGetOutputEnable(index))
        {
            if (TRUE == outputConfigCheckOutputByDsskey(index, dsskeyValue))
            {
                if (outputConfigGetDsskeyCondition(index) == OUTPUT_DSSKEY_TRIGGER_BY_REGISTER_FAIL)
                {
                    for(i = 1; i <= pmGetProtocolTotalInstances(SIP_PROTOCOL); i++)
                    {
                        pmGetRegisterStatebyProtocol(SIP_PROTOCOL, i, &sipState, NULL);
                        if (sipState == REGISTER_SUCESS)
                        {
                            isRegister = TRUE;
                            vSotDebug(imOutputLogName, "dsskey=[%s] not trigger condition", dsskeyValue);
                            break;
                        }
                    }

                    if (isRegister == TRUE)
                    {
                        continue;
                    }
                }

                imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_DSSKEY);

                if (securityConfigGetEnableLogs())
                {
                    relayLogsInfo_t logsInfo;
                
                    memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                    logsInfo.relay = index;
                    logsInfo.openResult = RELAY_OPEN_SUCCESS;
                    logsInfo.openType = RELAY_OPEN_TYPE_DSS;
                    logsInfo.openTime = time(NULL);
                    relayLogsInfoAdd(&logsInfo);
                }
            }
            else
            {
                vSotDebug(imOutputLogName, "dsskey=[%s] not process", dsskeyValue);
            }
        }
        else
        {
            vSotDebug(imOutputLogName, "output[%d] not enable Dsskey", index);
        }
    }

    return OK;
}

status_t imSecurityOutputTriggerByEgsProcess(int32_t on, egsRelayOpenInfo_t *openInfo)
{
    int32_t index = 0;
    relayIndex_e relayStart;
    relayIndex_e relayEnd;
    int32_t outputNums = 0;
    char tempPath[64];
    char cmd[64];
    char recordPath[128];
    char *currentPicStr = NULL;
    char *recordPicStr = NULL;
    
    if (NULL == openInfo)
    {
        vSotDebug(imOutputLogName, "param error");
        return ERROR;
    }

    relayStart = openInfo->relayIndex;
    relayEnd  = openInfo->relayIndex;
    if (openInfo->relayIndex == RELAY_ALL)
    {
    	relayStart = RELAY_1;
    	relayEnd  = openInfo->relayIndex - 1;
    }

    while(relayStart <= relayEnd)
    {
        if (on)
        {
            if (openInfo->result == RELAY_OPEN_SUCCESS)
            {
                imSecurityOutputTriggerProcess(relayStart, OUTPUT_TRIGGER_BY_EGS);
            }

            if (securityConfigGetEnableLogs())
            {
                relayLogsInfo_t logsInfo;
            
                memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                logsInfo.relay = relayStart;
                logsInfo.openResult = openInfo->result;
                logsInfo.openType = openInfo->type;
                logsInfo.reason = openInfo->reason;
                logsInfo.openTime = time(NULL);

                uStrSafeCopy(logsInfo.refID, IM_EXTRA_DATA_LEN, openInfo->refID);
                uStrSafeCopy(logsInfo.userName, NAME_LEN_MAX, openInfo->userName);
                uStrSafeCopy(logsInfo.extra, IM_EXTRA_DATA_LEN, openInfo->extra);
                uStrSafeCopy(logsInfo.facePic, FILE_PATH_LEN_MAX, openInfo->facePic);
                snprintf(logsInfo.faceSimilarity, sizeof(logsInfo.faceSimilarity), "%lf", openInfo->faceSimilarity);
                snprintf(logsInfo.faceRect, sizeof(logsInfo.faceRect), "%d,%d,%d,%d", openInfo->faceRect.x, openInfo->faceRect.y, openInfo->faceRect.w, openInfo->faceRect.h);
                if (RELAY_OPEN_TYPE_FACE==logsInfo.openType && RELAY_OPEN_FAILED==logsInfo.openResult)
                {
                    currentPicStr = uStrReverseChr(openInfo->currentPic, '/');
                    recordPicStr = uStrReverseChr(openInfo->recordPic, '/');
                    if (currentPicStr && recordPicStr)
                    {
                        // memset(tempPath, 0, sizeof(tempPath));
                        // uStrnSafeCopy(tempPath, sizeof(tempPath), openInfo->currentPic, str-openInfo->currentPic);
                        // snprintf(logsInfo.currentPic, FILE_PATH_LEN_MAX, "%s/fail/%s", tempPath, str+1);
                        // snprintf(recordPath, sizeof(recordPath), "%s/fail", tempPath);
                        // if (0 != access(recordPath, 0))
                        // {
                        //     memset(cmd, 0, sizeof(cmd));
                        //     snprintf(cmd, sizeof(cmd), "mkdir -p %s", recordPath);
                        //     vSystem(cmd);
                        // }
                        // rename(openInfo->currentPic, logsInfo.currentPic);

                        // uStrSafeCopy(logsInfo.recordPic, FILE_PATH_LEN_MAX, openInfo->recordPic);
                        snprintf(logsInfo.currentPic, FILE_PATH_LEN_MAX, "%s/%s", EGS_PICTURE_LOGS_FAIL_FACE_PATH, currentPicStr+1);
                        if (0 != access(EGS_PICTURE_LOGS_FAIL_FACE_PATH, 0))
                        {
                            memset(cmd, 0, sizeof(cmd));
                            snprintf(cmd, sizeof(cmd), "mkdir -p %s",EGS_PICTURE_LOGS_FAIL_FACE_PATH);
                            vSystem(cmd);
                        }
                        rename(openInfo->currentPic, logsInfo.currentPic);

                        snprintf(logsInfo.recordPic, FILE_PATH_LEN_MAX, "%s/%s", EGS_FAIL_SCENE_LOGS_PATH, recordPicStr+1);
                        if (0 != access(EGS_FAIL_SCENE_LOGS_PATH, 0))
                        {
                            memset(cmd, 0, sizeof(cmd));
                            snprintf(cmd, sizeof(cmd), "mkdir -p %s",EGS_FAIL_SCENE_LOGS_PATH);
                            vSystem(cmd);
                        }
                        rename(openInfo->recordPic, logsInfo.recordPic);
                    }
                    else
                    {
                        uStrSafeCopy(logsInfo.currentPic, FILE_PATH_LEN_MAX, openInfo->currentPic);
                        uStrSafeCopy(logsInfo.recordPic, FILE_PATH_LEN_MAX, openInfo->recordPic);
                    }
                }
                else
                {
                    uStrSafeCopy(logsInfo.recordPic, FILE_PATH_LEN_MAX, openInfo->recordPic);
                    uStrSafeCopy(logsInfo.currentPic, FILE_PATH_LEN_MAX, openInfo->currentPic);
                }
                relayLogsInfoAdd(&logsInfo);
            }
        }
        else
        {
            imSecurityOutputResetProcess(relayStart, OUTPUT_TRIGGER_BY_EGS);
        }
        relayStart++;
    }
    
    return OK;
}


void imSecurityOutputStatusInit()
{
    int32_t index = 0;
    int32_t outputNums = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    imOutputStatus_e state = IM_OUTPUT_STATE_UNAVAILABLE;

    outputNums = outputConfigGetOutputNums();
    for (index = 0; index < outputNums; index++)
    {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index+1, CONFIG_VSOT_OUTPUT_STATE);
        state = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
        imDeviceOutputStatusSet(index+1, state);
    }
}

/**
 * @brief output模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t outputModuleInit()
{
    int32_t outputNums = 0;
    int32_t i = 0;
    
    if (TRUE == gOutputInitialized)
    {
        vSotDebug(imOutputLogName, "output already init!\n");
        return OK;
    }
    
    outputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);
    if (0 > outputNums)
    {
        vSotInfo(imOutputLogName, "output number get error!\n");
        return OK;
    }
    else if (0 == outputNums)
    {
        vSotInfo(imOutputLogName, "no output !\n");
        return OK;
    }
    else if (OUTPUT_NUMS_MAX < outputNums)
    {
        vSotInfo(imOutputLogName, "output number too much!, [%d]\n", outputNums);
        outputNums = OUTPUT_NUMS_MAX;
    }
    else
    {
        /*do nothing*/
    }

    outputConfigModuleInit(outputNums);

    memset(gOutputResetTimeValue, -1, sizeof(gOutputResetTimeValue));
    memset(&gOutputInfo, 0, sizeof(imOutputContext_t));
    for (i=0; i<outputNums; i++)
    {
        gOutputInfo.outputStatus[i] = outputConfigGetOutputDefaultState(i);
    }

    relayLogsOpenDatabase();
    
    gOutputInitialized = TRUE;
    vSotDebug(imOutputLogName, "output init finished, outputNums=[%d]!\n", outputNums);
    
    return OK;
}

/**
 * @brief output模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t outputModuleUnInit()
{
    if (FALSE == gOutputInitialized)
    {
        vSotDebug(imOutputLogName, "output already uninit!\n");
        return OK;
    }
    
    outputConfigModuleUnInit();

    gOutputInitialized = FALSE;
    vSotDebug(imOutputLogName, "output uninit finished!\n");
    
    return OK;
}

