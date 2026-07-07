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
#include "uEvent.h"

#ifdef __MQTT_SUPPORT__
#include "mqttApi.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define OUTPUT_CALL_STATE_VALUES_MAX  12
#define OUTPUT_CALL_STATE_NUMS_MAX  8
#define IM_SECURITY_OUTPUT_URI_TIME_PREFIX    "time"
#define MAX_TRIGGER_STATE_NUM       16
#define MAX_TRIGGER_STATE_LEN       32
#define OUTPUT_LINE_REG_ALL         "all"
#define OUTPUT_LINE_REG_ANY         "any"

typedef struct
{
    int32_t outputStatus[OUTPUT_NUMS_MAX];
    outputTriggerMode_e triggerBy[OUTPUT_NUMS_MAX];
    uint32_t outputTimerId[OUTPUT_NUMS_MAX];
    bool_t isHighPriority[OUTPUT_NUMS_MAX];
    uint32_t outputDelayTimerId[OUTPUT_NUMS_MAX];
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

int32_t imSecurityOutputIsActive(int32_t relayNo)
{
    if (relayNo <= 0)
    {
        return 0;
    }

    return (OUTPUT_LOCK_STAUS_OPEN == imSecurityOutputTriggerStatus(relayNo - 1)) ? 1 : 0;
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
    
    imRingToneStopWithReason(IM_TONE_OUTPUT_TRIGGER, CFM_RING_REASON_IO);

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
    cfmPhoneState_e phone = PHONE_STATE_IDLE;

    phone = getPhoneState();
    if (PHONE_STATE_IDLE != phone)
    {
        dmKeyGenerateJob(KEY_RELEASE); /* 有点暴力     后面优化*/
    }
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

STATIC bool_t imSecurityOutputNumIsTrigger(int32_t index, outputTriggerMode_e mode)
{
    imOutputStatus_e triggerState = 0;

    triggerState = outputConfigGetOutputDefaultState(index);
    triggerState = abs(triggerState-1);
    if (triggerState == gOutputInfo.outputStatus[index])
    {
        vSotInfo(imOutputLogName, "state=[%d] already triggered!\n", triggerState);

        if (mode == gOutputInfo.triggerBy[index])
        {
            return TRUE;
        }
    }

    return FALSE;
}

STATIC bool_t imSecurityOutputSipLineIsAllRegFail()
{
    int32_t i = 0;
    int32_t sipState = 0;

    for(i = 1; i <= pmGetProtocolTotalInstances(SIP_PROTOCOL); i++)
    {
        pmGetRegisterStatebyProtocol(SIP_PROTOCOL, i, &sipState, NULL);
        if (sipState != REGISTER_FAILED)
        {
            vSotDebug(imOutputLogName, "Sip Line [ %d ] Not Reg Fail !", i);
            return FALSE;
        }
    }

    return TRUE;
}

STATIC bool_t imSecurityOutputSipLineIsExistRegFail()
{
    int32_t i = 0;
    int32_t sipState = 0;

    for(i = 1; i <= pmGetProtocolTotalInstances(SIP_PROTOCOL); i++)
    {
        pmGetRegisterStatebyProtocol(SIP_PROTOCOL, i, &sipState, NULL);
        if (sipState == REGISTER_FAILED)
        {
            vSotDebug(imOutputLogName, "Sip Line [ %d ] Reg Fail !", i);
            return TRUE;
        }
    }

    return FALSE;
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


imOutputLockStatus_e imSecurityDoorSensorStatus(int32_t index)
{
    int32_t inputNums = inputConfigGetInputNums();
    int32_t i = 0;
    int32_t sensorIndex;
    imInputStatus_e status;
    imOutputLockStatus_e lockStatus = OUTPUT_LOCK_STAUS_INVALID;
    if (0>index || index>=inputNums || inputNums <= 0)
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", index);
        return OUTPUT_LOCK_STAUS_INVALID;
    }

    while (i < inputNums)
    {
        sensorIndex = inputConfigCheckInputActionWithDoorSensorkey(i);
        if (sensorIndex>0 && sensorIndex==(index+1))
        {
            //status = imDeviceInputStatusGet(i+1);
            status = imSecurityInputStateGet(i);
            if (status == IM_INPUT_STATE_UNAVAILABLE)
            {
                logError(imOutputLogName, "%s input %d get failed !\n", __FUNCTION__, i+1);
                lockStatus = OUTPUT_LOCK_STAUS_INVALID;
            }
            else if (status == inputConfigGetInputTriggerMode(i))
            {
                lockStatus = OUTPUT_LOCK_STAUS_OPEN;
            }
            else
            {
                lockStatus = OUTPUT_LOCK_STAUS_CLOSED;
            }
            break;
        }
        i++;
    }
    
    return lockStatus;
}


imOutputLockStatus_e imSecurityOutputTriggerStatus(int32_t index)
{
    imOutputStatus_e status;
    imOutputLockStatus_e lockStatus;

    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", index);
        return OUTPUT_LOCK_STAUS_INVALID;
    }

    status = imSecurityOutputStateGet(index);
    if (status == IM_OUTPUT_STATE_UNAVAILABLE)
    {
        logError(imOutputLogName, "%s output %d get failed !\n", __FUNCTION__, index+1);
        lockStatus = OUTPUT_LOCK_STAUS_INVALID;
    }
    else if (status == outputConfigGetOutputDefaultState(index))
    {
        lockStatus = OUTPUT_LOCK_STAUS_CLOSED;
    }
    else
    {
        lockStatus = OUTPUT_LOCK_STAUS_OPEN;
    }

    return lockStatus;
}
int32_t imSecurityGetDoorSensorEnable(int32_t index)
{
    int32_t sensorEnable = 0;
    if(index == RELAY_1)
    {
        sensorEnable = configItemValueGetInteger(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_ENABLE_SENSOR1);
    }
    else if (index == RELAY_2)
    {
        sensorEnable = configItemValueGetInteger(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_ENABLE_SENSOR2);
    }
    return sensorEnable;
}
int32_t imSecurityOutputInterlockRuleEnableCheck()
{
    int32_t enabledRelays = 0;
    int32_t i = 0;
    int32_t outputNums = outputConfigGetOutputNums();
    for (i = 0; i < outputNums; i++) {
        if (outputConfigGetOutputByInterlockEnable(i))
        {
            enabledRelays++;
            if (enabledRelays >= 2)
            {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/**
 * 检查互锁条件是否满足
 * @param doorIndex 请求开启的门索引
 * @return true-允许开门, false-互锁阻止开门
 */
int32_t imSecurityOutputCheckInterlock(int32_t doorIndex)
{
    int32_t i = 0;
    int32_t outputNums = outputConfigGetOutputNums();

    if (0>doorIndex || doorIndex>=outputNums)
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", doorIndex);
        return FALSE;
    }

    if (FALSE == outputConfigGetOutputByInterlockEnable(doorIndex))
    {
        return TRUE;
    }

    for (i = 0; i < outputNums; i++)
    {
        if (i == doorIndex)
        {
            continue;
        }

        if (outputConfigGetOutputByInterlockEnable(i))    // 其余继电器参与互锁
        {
            if (imSecurityOutputTriggerStatus(i) == OUTPUT_LOCK_STAUS_OPEN)
            {
                return FALSE;
            }
            if (imSecurityGetDoorSensorEnable(i) && imSecurityDoorSensorStatus(i) == OUTPUT_LOCK_STAUS_OPEN)
            {
                return FALSE;
            }
        }
    }
    
    return TRUE;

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

    if (gOutputInfo.isHighPriority[index])
    {
        vSotInfo(imOutputLogName, "index=[%d] triggedBy=[%d] isHighPriority[%d]\n", 
            index, gOutputInfo.triggerBy[index], gOutputInfo.isHighPriority[index]);

        return ERROR;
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


/**
 * @brief 处理安防输出触发时的电话挂断逻辑
 * @param index 输出口索引
 * @details 当安防输出触发时，若开启挂断功能且电话处于非空闲状态，
 *          根据配置延时或立即执行电话挂断操作，同时管理挂断定时器
 */
STATIC void imSecurityOutputHandleHangup(int32_t index)
{
    cfmPhoneState_e phone = getPhoneState();

    if (outputConfigGetOutputHangupEnable(index) && PHONE_STATE_IDLE != phone)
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
}

STATIC imOutputTriggerResult_e imSecurityOutputTriggerProcess(int32_t index, outputTriggerMode_e mode)
{
    imOutputStatus_e triggerState = 0;
    imOutputRaiseInfo_t info;
    char ringName[40];
    int32_t ringDuration;
    int32_t outputDuration;
    cfmPhoneState_e phone = PHONE_STATE_IDLE;

    phone = getPhoneState();

    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imOutputLogName, "index=[%d] error\n", index);
        return OUTPUT_TRIGGER_FAIL;
    }

    if (imSecurityOutputInterlockRuleEnableCheck())
    {
        if (FALSE == imSecurityOutputCheckInterlock(index))
        {
            vSotError(imOutputLogName, "Interlock rule check error,index=[%d]\n", index);
            return OUTPUT_TRIGGER_INTERLOCK_ERROR;
        }
    }

    
    triggerState = outputConfigGetOutputDefaultState(index);
    triggerState = abs(triggerState-1);
    if (triggerState == gOutputInfo.outputStatus[index])
    {
        vSotInfo(imOutputLogName, "state=[%d] already triggered!\n", triggerState);

        if (mode == gOutputInfo.triggerBy[index])
        {
            imSecurityOutputHandleHangup(index);
            return OUTPUT_TRIGGER_OK;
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

    imSecurityOutputHandleHangup(index);
    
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
            imRingTonePlayWithReason(IM_TONE_OUTPUT_TRIGGER, ringName, NULL, 0, CFM_RING_REASON_IO);

        }
        else
        {
            /*已经在播了，先停掉，播自己的*/
            imRingToneStopWithReason(IM_TONE_OUTPUT_TRIGGER, CFM_RING_REASON_IO);

            imRingTonePlayWithReason(IM_TONE_OUTPUT_TRIGGER, ringName, NULL, 0, CFM_RING_REASON_IO);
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
            || (OUTPUT_TRIGGER_BY_ONVIF==mode) || (OUTPUT_TRIGGER_BY_AI_DETECT==mode) || (OUTPUT_TRIGGER_BY_KEYWORD==mode) || (OUTPUT_TRIGGER_BY_BTKEY==mode)
            || ((OUTPUT_TRIGGER_BY_SIP_LINE==mode)&&(OUTPUT_SIP_RESET_BY_DURATION==outputConfigGetResetMode(index))))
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

    return OUTPUT_TRIGGER_OK;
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

status_t imSecurityOutputResetByInputProcess(bool_t inputTrigger, char *inputStr)
{
    int32_t outputNums = 0;
    int32_t i = 0;

    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputByInputEnable(i))
        {
            if (TRUE==outputConfigCheckOutputByInputAlways(i, inputStr))
            {
                gOutputInfo.isHighPriority[i] = FALSE;
                imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_INPUT);
            }
        }
    }
}

status_t imSecurityOutputTriggerByInputProcess(bool_t inputTrigger, char *inputStr)
{
    int32_t outputNums = 0;
    int32_t i = 0;
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;

    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputByInputEnable(i))
        {
            if (TRUE==outputConfigCheckOutputByInput(i, inputStr))
            {
                if (TRUE==outputConfigCheckOutputByInputAlways(i, inputStr))
                {
                    gOutputInfo.isHighPriority[i] = TRUE;
                }

                if (TRUE==inputTrigger)
                {
                    if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_INPUT))
                    {
                        openResult = RELAY_OPEN_FAILED;
                        reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
                    }
                    else
                    {
                        openResult = RELAY_OPEN_SUCCESS;
                        reason = RELAY_REASON_NONE;
                    }

                    if (securityConfigGetEnableLogs())
                    {
                        relayLogsInfo_t logsInfo;
                        
                        memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                        logsInfo.relay = i;
                        logsInfo.openResult = openResult;
                        logsInfo.reason = reason;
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
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;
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

            if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_SMS))
            {
                openResult = RELAY_OPEN_FAILED;
                reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
            }
            ret = OK;
            if (securityConfigGetEnableLogs())
            {
                relayLogsInfo_t logsInfo;
                
                memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                logsInfo.relay = index;
                logsInfo.openResult = openResult;
                logsInfo.reason = reason;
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

STATIC outputState_e outputTriggerOrResetStateByIndex(int32_t index, imSecurityLineRegState_t lineState)
{
    char *line = NULL;

    if (outputConfigGetOutputEnable(index) && outputConfigGetSipRegisterFailEnable(index))
    {
        line = outputConfigCheckOutputBySipLine(index);
        if (PFM_LINE_REG_FAILED == lineState.state)
        {
            if ((0==strcmp(line, OUTPUT_LINE_REG_ANY)) || ((0==strcmp(line, OUTPUT_LINE_REG_ALL) && (TRUE==imSecurityOutputSipLineIsAllRegFail())))
            || (lineState.line == atoi(line)))
            {
                return OUTPUT_STATE_TRIGGER;
            }
        }
        else
        {
            if ((0==strcmp(line, OUTPUT_LINE_REG_ALL) || ((0==strcmp(line, OUTPUT_LINE_REG_ANY)&&(FALSE==imSecurityOutputSipLineIsExistRegFail()))))
            || (lineState.line == atoi(line)))
            {
                return OUTPUT_STATE_RESET;
            }
        }
    }
    else
    {
        vSotDebug(imOutputLogName, "output[%d] not enable or not enable Sip Register Check", index);
    }

    return OUTPUT_STATE_ERROR;
}

status_t imSecurityOutputResetBySipLineRegStateProcess(int32_t index)
{
    if (OUTPUT_TRIGGER_BY_SIP_LINE==gOutputInfo.triggerBy[index])
    {
        imSecurityOutputResetProcess(index, OUTPUT_TRIGGER_BY_SIP_LINE);
    }

    return OK;
}

status_t imSecurityOutputTriggerTimeOutBySipLineProcess(int32_t index)
{
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;

    if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_SIP_LINE))
    {
        openResult = RELAY_OPEN_FAILED;
        reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
    }
    else
    {
        openResult = RELAY_OPEN_SUCCESS;
        reason = RELAY_REASON_NONE;
    }

    if (securityConfigGetEnableLogs())
    {
        relayLogsInfo_t logsInfo;
        
        memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
        logsInfo.relay = index;
        logsInfo.openResult = openResult;
        logsInfo.reason = reason;
        logsInfo.openType = RELAY_OPEN_TYPE_LINE_REG_FAIL;
        logsInfo.openTime = time(NULL);
        relayLogsInfoAdd(&logsInfo);
    }

    return OK;
}

status_t imSecurityOutputTriggerByLineRegProcess(imSecurityLineRegState_t lineState)
{
    int32_t outputNums = 0;
    outputState_e state = OUTPUT_STATE_ERROR;
    int32_t time = 0;
    int32_t i = 0;

    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (0 < gOutputInfo.outputDelayTimerId[i])
        {
            uTimerDel(gOutputInfo.outputDelayTimerId[i]);
            gOutputInfo.outputDelayTimerId[i] = 0;
        }

        state = outputTriggerOrResetStateByIndex(i, lineState);
        if (OUTPUT_STATE_TRIGGER == state)
        {
            time = outputConfigGetWaitingTime(i);

            gOutputInfo.outputDelayTimerId[i] = uTimerAddSec((void*)imSecurityOutputTriggerTimeOutBySipLineProcess, (void*)i, time);            
        }
        else if (OUTPUT_STATE_RESET == state)
        {
            imSecurityOutputResetBySipLineRegStateProcess(i);
        }
        else
        {
            /*do nothing*/
        }
    }
}

status_t imSecurityOutputTriggerByLineConfigChangeProcess(imOutputLineRegConfigEvent_t info)
{
    int32_t sipState = 0;
    char *line = NULL;
    int32_t lineNum = 0;
    int32_t time = 0;
    bool_t isTrigger = FALSE;
    int32_t outputDuration = 0;

    if (0 > info.index || info.index >= OUTPUT_NUMS_MAX)
    {
        return ERROR;
    }

    if (info.enableSipLineChanged || info.sipLineChanged || info.resetCodeChanged)
    {
        if (0 < gOutputInfo.outputDelayTimerId[info.index])
        {
            uTimerDel(gOutputInfo.outputDelayTimerId[info.index]);
            gOutputInfo.outputDelayTimerId[info.index] = 0;
        }

        if (0 < gOutputInfo.outputTimerId[info.index])
        {
            uTimerDel(gOutputInfo.outputTimerId[info.index]);
            gOutputInfo.outputTimerId[info.index] = 0;
        }
    }

    if (outputConfigGetSipRegisterFailEnable(info.index))
    {
        if (info.waitingTimeChanged && FALSE==info.enableSipLineChanged &&
            FALSE==info.sipLineChanged && FALSE==info.resetCodeChanged)
        {
            /*只有waiting time发生改变，不做处理*/
            return OK;
        }

        if (info.resetCodeChanged && FALSE==info.enableSipLineChanged && FALSE==info.sipLineChanged)
        {
            if (imSecurityOutputNumIsTrigger(info.index, OUTPUT_TRIGGER_BY_SIP_LINE) && 
                OUTPUT_SIP_RESET_BY_DURATION==outputConfigGetResetMode(info.index))
            {
                outputDuration = outputConfigGetOutputDuration(info.index) * 1000;
                if (0 < outputDuration)
                {
                    if (gOutputInfo.outputTimerId[info.index] <= 0)
                    {
                        gOutputInfo.outputTimerId[info.index] = uTimerAdd((void*)imSecurityOutputResetTimeOutProcess, (void*)info.index, outputDuration);
                    }
                }
            }
            return OK;
        }

        if (info.enableSipLineChanged || info.sipLineChanged)
        {
            line = outputConfigCheckOutputBySipLine(info.index);

            if ((0==strcmp(line, OUTPUT_LINE_REG_ALL))&&(TRUE==imSecurityOutputSipLineIsAllRegFail()))
            {
                isTrigger = TRUE;
            }
            else if ((0==strcmp(line, OUTPUT_LINE_REG_ANY))&&(TRUE==imSecurityOutputSipLineIsExistRegFail()))
            {
                isTrigger = TRUE;
            }
            else
            {
                lineNum = atoi(line);
                pmGetRegisterStatebyProtocol(SIP_PROTOCOL, lineNum, &sipState, NULL);
                if (sipState == REGISTER_FAILED)
                {
                    isTrigger = TRUE;
                }
            }

            if (isTrigger)
            {
                time = outputConfigGetWaitingTime(info.index);
                
                gOutputInfo.outputDelayTimerId[info.index] = uTimerAddSec((void*)imSecurityOutputTriggerTimeOutBySipLineProcess, (void*)info.index, time);
            }
        }
    }
    else if (info.enableSipLineChanged)
    {
        imSecurityOutputResetBySipLineRegStateProcess(info.index);
    }
    else
    {
        /*do nothing*/
    }

    return OK;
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
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;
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

        if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_URI))
        {
            openResult = RELAY_OPEN_FAILED;
            reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
        }

        if (securityConfigGetEnableLogs())
        {
            relayLogsInfo_t logsInfo;
            
            memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
            logsInfo.relay = index;
            logsInfo.openResult = openResult;
            logsInfo.reason = reason;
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
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputEnable(i) && outputConfigGetOutputDtmfEnable(i))
        {
            if (TRUE==outputConfigCheckOutputDtmfCode(i, dtmfBuf))
            {
                dtmfMatch = TRUE;
                if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_DTMF))
                {
                    openResult = RELAY_OPEN_FAILED;
                    reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
                }
                else
                {
                    openResult = RELAY_OPEN_SUCCESS;
                    reason = RELAY_REASON_NONE;
                }

                if (securityConfigGetEnableLogs())
                {
                    relayLogsInfo_t logsInfo;
                    
                    memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                    logsInfo.relay = i;
                    logsInfo.openResult = openResult;
                    logsInfo.reason = reason;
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
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;
    if (event.relayStatus)
    {
        /*inactive : 1*/
        imSecurityOutputResetProcess(event.relayIndex-1, OUTPUT_TRIGGER_BY_ONVIF);
    }
    else
    {
        /*active : 0*/
        if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(event.relayIndex-1, OUTPUT_TRIGGER_BY_ONVIF))
        {
            openResult = RELAY_OPEN_FAILED;
            reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
        }

        if (securityConfigGetEnableLogs())
        {
            relayLogsInfo_t logsInfo;

            memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
            logsInfo.relay = event.relayIndex-1;
            logsInfo.openResult = openResult;
            logsInfo.reason = reason;
            logsInfo.openType = RELAY_OPEN_TYPE_ONVIF;
            logsInfo.openTime = time(NULL);
            relayLogsInfoAdd(&logsInfo);
        }
    }

    return OK;
}

status_t imSecurityOutputTriggerByKeywordProcess(int32_t index)
{
    int32_t outputNums = 0;

    outputNums = outputConfigGetOutputNums();
    if (outputConfigGetOutputEnable(index) && index < outputNums)
    {
        imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_KEYWORD);
    }
    else
    {
        vSotDebug(imOutputLogName, "output[%d] not enable", index);
    }

    return OK;
}

status_t imSecurityOutputTriggerBySmartHomeProcess(int32_t relayNo, int32_t action)
{
    int32_t index = 0;
    int32_t outputNums = 0;

    if (relayNo <= 0)
    {
        vSotDebug(imOutputLogName, "relayNo=[%d] error\n", relayNo);
        return ERROR;
    }

    index = relayNo - 1;
    outputNums = outputConfigGetOutputNums();
    if (index < 0 || index >= outputNums)
    {
        return ERROR;
    }

    if (FALSE == outputConfigGetOutputEnable(index))
    {
        return ERROR;
    }

    if (FALSE == outputConfigGetOutputSmartHomeEnable(index))
    {
        return ERROR;
    }

    if (IM_SMART_HOME_RELAY_CLOSE == action)
    {
        imSecurityOutputResetProcess(index, OUTPUT_TRIGGER_BY_SMART_HOME);
    }
    else if (IM_SMART_HOME_RELAY_OPEN == action)
    {
        imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_SMART_HOME);
    }
    else
    {
        return ERROR;
    }

    uEventRaise(SMART_HOME_RELAY_UPDATE, &relayNo, sizeof(int32_t));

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
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;
    if (CALL_STATE_IDLE == state && imCallCallInfoGetActiveCallNum() == 0)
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
                if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_CALL))
                {
                    openResult = RELAY_OPEN_FAILED;
                    reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
                }
                else
                {
                    openResult = RELAY_OPEN_SUCCESS;
                    reason = RELAY_REASON_NONE;
                }

                if (securityConfigGetEnableLogs())
                {
                    relayLogsInfo_t logsInfo;
                    
                    memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                    logsInfo.relay = i;
                    logsInfo.openResult = openResult;
                    logsInfo.reason = reason;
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

status_t imSecurityOutputTriggerByBtkeyProcess(char *btkeyValue)
{
    int32_t outputNums = 0;
    int32_t index = 0;

    if (NULL==btkeyValue || 0==strlen(btkeyValue))
    {
        vSotDebug(imOutputLogName, "param error");
        return ERROR;
    }

    outputNums = outputConfigGetOutputNums();
    for (index=0; index<outputNums; index++)
    {
        if (outputConfigGetOutputEnable(index))
        {
            // 蓝牙按键使用Dsskey触发配置
            if (TRUE == outputConfigCheckOutputByDsskey(index, btkeyValue))
            {
                imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_BTKEY);
            }
            else
            {
                vSotDebug(imOutputLogName, "btkey=[%s] not process", btkeyValue);
            }
        }
        else
        {
            vSotDebug(imOutputLogName, "output[%d] not enable Btkey", index);
        }
    }

    return OK;
}

status_t imSecurityOutputTriggerByDsskeyProcess(char *dsskeyValue)
{
    int32_t index = 0;
    int32_t sipState = 0, i;
    bool_t isRegister = FALSE;
    int32_t outputNums = 0;
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;  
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

                if(OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_DSSKEY))
                {
                    openResult = RELAY_OPEN_FAILED;
                    reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
                }
                else
                {
                    openResult = RELAY_OPEN_SUCCESS;
                    reason = RELAY_REASON_NONE;
                }

                if (securityConfigGetEnableLogs())
                {
                    relayLogsInfo_t logsInfo;
                
                    memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                    logsInfo.relay = index;
                    logsInfo.openResult = openResult;
                    logsInfo.reason = reason;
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
    relayOpenResult_e openResult = RELAY_OPEN_SUCCESS;
    relayReason_e reason = RELAY_REASON_NONE;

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

                if (OUTPUT_TRIGGER_INTERLOCK_ERROR == imSecurityOutputTriggerProcess(relayStart, OUTPUT_TRIGGER_BY_EGS))
                {   
                    openResult = RELAY_OPEN_FAILED;
                    reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
                }
                else
                {
                    openResult = RELAY_OPEN_SUCCESS;
                    reason = openInfo->reason;
                }

            }
            else
            {
                openResult = openInfo->result;
                reason = openInfo->reason;
            }

            if (securityConfigGetEnableLogs())
            {
                relayLogsInfo_t logsInfo;
            
                memset(&logsInfo, 0, sizeof(relayLogsInfo_t));
                logsInfo.relay = relayStart;
                logsInfo.openResult = openResult;
                logsInfo.openType = openInfo->type;
                logsInfo.reason = reason;
                logsInfo.openTime = time(NULL);

                uStrSafeCopy(logsInfo.refID, IM_EXTRA_DATA_LEN, openInfo->refID);
                uStrSafeCopy(logsInfo.userName, NAME_LEN_MAX, openInfo->userName);
                uStrSafeCopy(logsInfo.extra, IM_EXTRA_DATA_LEN, openInfo->extra);
                uStrSafeCopy(logsInfo.facePic, FILE_PATH_LEN_MAX, openInfo->facePic);
                snprintf(logsInfo.faceSimilarity, sizeof(logsInfo.faceSimilarity), "%lf", openInfo->faceSimilarity);
                snprintf(logsInfo.faceRect, sizeof(logsInfo.faceRect), "%d,%d,%d,%d", openInfo->faceRect.x, openInfo->faceRect.y, openInfo->faceRect.w, openInfo->faceRect.h);

                uStrSafeCopy(logsInfo.recordPic, FILE_PATH_LEN_MAX, openInfo->recordPic);
                uStrSafeCopy(logsInfo.currentPic, FILE_PATH_LEN_MAX, openInfo->currentPic);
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

    #ifdef __MQTT_SUPPORT__
    mqttOutputStatusGetCbRegister(imSecurityOutputIsActive);
    #endif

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

