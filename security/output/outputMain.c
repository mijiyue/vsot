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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define OUTPUT_CALL_STATE_VALUES_MAX  12
#define OUTPUT_CALL_STATE_NUMS_MAX  8
#define IM_SECURITY_OUTPUT_URI_PREFIX    "output"

typedef struct
{
    int32_t outputStatus[OUTPUT_NUMS_MAX];
    outputTriggerMode_e triggerBy[OUTPUT_NUMS_MAX];
    uint32_t outputTimerId[OUTPUT_NUMS_MAX];
    uint32_t ringTimerId;
    uint32_t ledTimerId;
    
}imOutputContext_t;


STATIC char *imOutputLogName = "vsot.output.main";
STATIC bool_t gOutputInitialized = FALSE;
STATIC imOutputContext_t gOutputInfo;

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

    if (securityConfigGetEnableLogs() && mode!=OUTPUT_TRIGGER_BY_ATE)
    {
        relayLogsInfo_t logsInfo;
        
        memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
        logsInfo.relay = index;
        switch (mode)
        {
            case OUTPUT_TRIGGER_BY_SMS:
            {
                logsInfo.openType = RELAY_OPEN_TYPE_SMS;
                break;
            }
            case OUTPUT_TRIGGER_BY_DTMF:
            {
                logsInfo.openType = RELAY_OPEN_TYPE_REMOTEPWD;
                break;
            }
            case OUTPUT_TRIGGER_BY_URI:
            {
                logsInfo.openType = RELAY_OPEN_TYPE_ACTIVE_URI;
                break;
            }
            case OUTPUT_TRIGGER_BY_INPUT:
            {
                logsInfo.openType = RELAY_OPEN_TYPE_INPUT;
                break;
            }
            case OUTPUT_TRIGGER_BY_CALL:
            {
                logsInfo.openType = RELAY_OPEN_TYPE_CALL_STATE;
                break;
            }
            case OUTPUT_TRIGGER_BY_DSSKEY:
            {
                logsInfo.openType = RELAY_OPEN_TYPE_DSS;
                break;
            }
            default:
                break;
        }
        logsInfo.openResult = RELAY_OPEN_SUCCESS;
        relayLogsInfoAdd(&logsInfo);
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
            || (OUTPUT_TRIGGER_BY_DSSKEY==mode) || ((OUTPUT_TRIGGER_BY_DTMF==mode) && (OUTPUT_DTMF_RESET_BY_DURATION==outputConfigGetOutputDtmfResetMode(index))))
    {
        /*起定时器复位*/
        outputDuration = outputConfigGetOutputDuration(index);
        if(outputDuration >0)
        {
             if (gOutputInfo.outputTimerId[index] <= 0)
            {
                gOutputInfo.outputTimerId[index] = uTimerAddSec((void*)imSecurityOutputResetTimeOutProcess, (void*)index, outputDuration);
            }
            else
            {
                uTimerRefreshSec(gOutputInfo.outputTimerId[index], outputDuration);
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

status_t imSecurityOutputTriggerBySmsProcess(char *message)
{
    int32_t i = 0;
    int32_t outputNums = 0;

    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(imOutputLogName, "param error");
        return ERROR;
    }
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputSmsEnable(i))
        {
            if (TRUE==outputConfigCheckOutputSmsCode(i, message))
            {
                imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_SMS);
            }
            else if (TRUE==outputConfigCheckOutputSmsReset(i, message))
            {
                imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_SMS);
            }
            else
            {
                /*do nothing*/
                vSotDebug(imOutputLogName, "message=[%s] not process", message);
            }
        }
        else
        {
            vSotDebug(imOutputLogName, "output[%d] not enable SMS", i);
        }
        
    }

    return OK;
}

status_t imSecurityOutputTriggerByUriProcess(char *message)
{
    char *pMsg = NULL;
    char *ptr = NULL;
    int32_t index = 0;
    
    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(imOutputLogName, "param error");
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

    if (0==outputConfigGetOutputEnable(index) || 0==outputConfigGetOutputUriEnable(index))
    {
        vSotInfo(imOutputLogName, "index=[%d] not enable uri", index);
        return OK;
    }
    
    pMsg = strchr(ptr, '=');
    if (NULL==pMsg || NULL==pMsg++)
    {
        vSotInfo(imOutputLogName, "message value parse error");
        return ERROR;
    }
    
    uStrStripCrlf(pMsg);
    if (TRUE==outputConfigCheckOutputUriCode(index, pMsg))
    {
        imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_URI);
    }
    else if (TRUE==outputConfigCheckOutputUriReset(index, pMsg))
    {
        imSecurityOutputResetProcess(index, OUTPUT_TRIGGER_BY_URI);
    }
    else
    {
        /*do nothing*/
        vSotDebug(imOutputLogName, "message=[%s] not process", pMsg);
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

status_t imSecurityOutputCallStateTriggerCheck(int32_t chan, int32_t index, cfmCallState_e state)
{
    cfmCallInfo_t *callInfo = NULL;
    char *pTriggerState = outputConfigGetOutputCallState(index, NULL, 0);
    
    getCallInfo(chan, &callInfo);

    if (CALL_STATE_TALKING == state)
    {
        if ((CALL_FEATURE_TYPE_INTERCOM == callInfo->dialedNumInfo.featureType) && (strstr(pTriggerState, "Talking(Intercom)"))) 
        {
            return TRUE;
        }
        else if ((pmValidateMulticateProtocolByLine(callInfo->dialedNumInfo.line)) && (strstr(pTriggerState, "Talking(Mcast)")))
        {
            return TRUE;
        }
        else if (pmValidateSipProtocolByLine(callInfo->dialedNumInfo.line))
        {
            if ((CALL_DIR_INCOMING==callInfo->callDirection||CALL_DIR_MISSED==callInfo->callDirection) 
                && (strstr(pTriggerState, "Talking(Sip)")))
            {
                return TRUE;
            }
            else if ((CALL_DIR_OUTGOING == callInfo->callDirection) && (strstr(pTriggerState, "Talking(Calling)")))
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
        if (strstr(pTriggerState, "Ringing"))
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
        if (strstr(pTriggerState, "Calling"))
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
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputCallEnable(i))
        {
            if (TRUE == imSecurityOutputCallStateTriggerCheck(chan, i, state))
            {
                imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_CALL);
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
                imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_DSSKEY);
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

