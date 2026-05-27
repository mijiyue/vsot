/**
 * @file inputMain.c
 * @brief input模块主处理函数
 * @author Candy 2018-12-05
 */

#include "securityApi.h"
#include "tamperApi.h"
#include "inputApi.h"
#include "inputConfig.h"
#include "outputApi.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "imUtils.h"
#include "imDeviceApi.h"
#include "imApi.h"
#include "cfmApi.h"
#include "imApi.h"
#include "uTimer.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "inputLogsApi.h"
#include "securityConfig.h"
#include "uString.h"
#include "pfmSoftkey.h"
#include "mqttApi.h"
#include "inputModuleConfig.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define IM_SECURITY_OUTPUT_INPUT_PREFIX  "input"
#define INPUT_DEVICE_RESETCODE_LEN 40
#define PROGRAMMABLE_KEY_MAX_NUMBER 10
#define IM_INPUT_FDDP_DEVICE_TYPE_INDOOR  1

typedef struct
{
    int32_t inputStatus[INPUT_NUMS_MAX];
    uint32_t ringTimerId;
    
}imInputContext_t;

typedef struct
{
    int32_t alarmTimerId[IM_SECURITY_MODE_NUM][INPUT_NUMS_MAX];
}vSotInputContext_t;

STATIC vSotInputContext_t gInputAlarmInfo;
STATIC char *imInputLogName = "vsot.input.main";
STATIC bool_t gInputInitialized = FALSE;
STATIC imInputContext_t gInputInfo;
STATIC int32_t gInputTimerId = 0;

int32_t imSecurityInputStateGet(int32_t index)
{
    imInputStatus_e status = IM_INPUT_STATE_UNAVAILABLE;

    if (0>index || index>=inputConfigGetInputNums())
    {
        vSotDebug(imInputLogName, "%s index=[%d] error\n", __FUNCTION__, index);
        return IM_INPUT_STATE_UNAVAILABLE;
    }

    return gInputInfo.inputStatus[index];
}

STATIC status_t imSecurityInputTriggerSendSms(int32_t index)
{
    char indexStr[E164_LEN_MAX];
    char number[E164_LEN_MAX];
    int32_t line = 0;

    memset(number, 0, sizeof(number));
    securityConfigGetServerAddr(number, sizeof(number));
    if (0==strlen(number))
    {
        vSotDebug(imInputLogName, "addr not enable\n");
        return OK;
    }

    if (-1 == imNumberIsIp(number))
    {
        line = cfmFirstVaildLineGet();
    }
    else
    {
        line = 0;
    }

    memset(indexStr, 0, sizeof(indexStr));
    snprintf(indexStr, sizeof(indexStr), "Input%d", index);

    return imSecuritySmsSendRequest(NULL, line, number, indexStr);
}

#ifdef __MQTT_SUPPORT__
STATIC status_t imSecurityInputTriggerSendMqtt(imInputRaiseInfo_t *info)
{
    mqttAlarmReportInfo_t alarmReportInfo = {0};
    int32_t inputNums = sysInfoGetInputNums();
    int32_t alarmInputNums = sysInfoGetAlarmInputNums();

    if(info->index <= (inputNums-alarmInputNums))
    {
        return OK;
    }
    else
    {
        //报警   
    }
    alarmReportInfo.type = MQTT_AlARM_REPORT_TYPE_CUSTOM;
    alarmReportInfo.index = info->index;
    uStrSafeCopy(alarmReportInfo.desc,sizeof(alarmReportInfo.desc),info->deviceName);
    alarmReportInfo.alarmTime = time(NULL);
    return mqttClientAlarmReportSend(&alarmReportInfo);
}

status_t imSecurityInputResetSendMqtt(imInputRaiseInfo_t *info)
{
    mqttAlarmReportInfo_t alarmReportInfo = {0};

    alarmReportInfo.type = MQTT_AlARM_REPORT_TYPE_CUSTOM;
    alarmReportInfo.index = info->index;
    return mqttClientAlarmResetSend(&alarmReportInfo);
}
#endif

status_t imSecurityInputRingToneTimeOutProcess(int32_t index)
{
    imRingToneStopWithReason(IM_TONE_INPUT_TRIGGER, CFM_RING_REASON_IO);
    gInputInfo.ringTimerId = 0;

    return OK;
}

STATIC status_t imInputKeyGetProgramKeyValue(int32_t keyIndex)
{
    int ret = 0;
    int32_t num = 0;
    char keyName[128];
    char keyList[10][E164_LEN_MAX];
    int i=0;
    memset(keyName, 0, sizeof(keyName));
    memset(&keyList, 0, PROGRAMMABLE_KEY_MAX_NUMBER*E164_LEN_MAX);

    configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_PROGRAMMABLE_KEY, keyName);
    num = uStrListGet(keyName, keyList[0], PROGRAMMABLE_KEY_MAX_NUMBER, E164_LEN_MAX, ';');

    for(i = 0; i < num; i++)
    {
        if(0 == pfmGetSoftkeyValueBySoftkeyName(keyList[i]))
        {
            keyIndex++;
        }
    }

    if(num > 0)
    {
        ret = pfmGetSoftkeyValueBySoftkeyName(keyList[keyIndex-1]);
    }
    else
    {
        ret = ERROR;
    }

    return ret;
}

bool_t inputAlarmResetCodeVerificationProc(int32_t index)
{
    imAlarmMode_e inputAlarmMode = IM_ALARM_MODE_NONE;
    inputAlarmMode = securityConfigGetInputAlarmMode();

    if (IM_ALARM_MODE_DISARMED == inputAlarmMode)
    {
        // 处于撤防模式，无需重置定时器
        return TRUE;
    }
    else
    {
        if (gInputAlarmInfo.alarmTimerId[inputAlarmMode][index-1] > 0)
        {
            uTimerDel(gInputAlarmInfo.alarmTimerId[inputAlarmMode][index-1]);
            gInputAlarmInfo.alarmTimerId[inputAlarmMode][index-1] = 0;

            return TRUE;
        }
    }



    return FALSE;
}


STATIC status_t inputTimerInfoFree(inputModuleTimer_t * inputTimerInfo)
{
    if (NULL == inputTimerInfo)
    {
        return ERROR;
    }
    uFree(inputTimerInfo);
    inputTimerInfo = NULL;
}

STATIC status_t inputAlarmDelayProcess(void * param)
{
    int32_t keyIndex = 0;
    int32_t programKey = 0;
    vCoreKey_e key = KEY_DSSKEY;
    inputModuleTimer_t *inputModuleTimer = (inputModuleTimer_t *)param;
    vSotInfo(imInputLogName,"%s: inputTimer->index = %d, inputTimer->mode = %d\n", __FUNCTION__, inputModuleTimer->index, inputModuleTimer->mode);
    if (TRUE == inputConfigCheckInputActionWithSms(inputModuleTimer->index))
    {
        imSecurityInputTriggerSendSms(inputModuleTimer->index+1);
    }

    keyIndex = inputConfigCheckInputActionWithDsskey(inputModuleTimer->index);
    if (keyIndex > 0)
    {
        programKey = imInputKeyGetProgramKeyValue(keyIndex);
        if(programKey > 0)
        {
            dmKeyGenerateJob(programKey);
        }
        else
        {
            dmKeyGenerateJob(key+keyIndex);
        }
    }
   keyIndex = inputConfigCheckInputActionWithSwitchkey(inputModuleTimer->index);
   if (keyIndex > 0)
   {
       dmKeyGenerateJob(KEY_SWITCH1+keyIndex-1);
   }

   inputTimerInfoFree(inputModuleTimer);

    return OK;
}

STATIC status_t imSecurityInputTriggerProcess(int32_t index)
{
    vCoreKey_e key = KEY_DSSKEY;
    imInputRaiseInfo_t info;
    char ringName[40];
    char itemName[40] = {0};
    int32_t keyIndex = 0;
    int32_t timeOut = 0;
    inputLogInfo_t logsInfo;
    int32_t programKey = 0;
    imAlarmMode_e inputAlarmMode = -1;
    imAlarmStatus_e inputAlarmJudge = 0;
    inputTimer_t *inputTimer = NULL;
    int32_t alarmDelay = 0;
    int32_t fddpDeviceType = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_TYPE);

    inputAlarmMode = securityConfigGetInputAlarmMode();
    if(IM_ALARM_MODE_DISARMED == inputAlarmMode)
    {
        snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index+1, CONFIG_VSOT_INPUT_DEVICE_ALARM);
        inputAlarmJudge = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);
        if(IM_ALARM_ENABLE != inputAlarmJudge)
        {
            vSotError(imInputLogName,"inputAlarmJudge = %d", inputAlarmJudge);
            return OK;
        }
    }
    else
    {
        inputAlarmJudge = inputConfigGetAlarm(index);
        if(IM_ALARM_DISABLE == inputAlarmJudge)
        {
            return OK;
        }
    }

    inputTimer = (inputTimer_t *)uMalloc(sizeof(inputTimer_t));
    if(NULL == inputTimer)
    {
        return ERROR;
    }

    alarmDelay = inputModuleConfigGetAlarmDelay(inputAlarmMode, index-1);
    inputTimer->index = index;
    inputTimer->mode = inputAlarmMode;

    if(IM_ALARM_ENABLE == inputAlarmJudge)
    {
        if (IM_ALARM_MODE_DISARMED == inputAlarmMode)
        {
            // 处于撤防模式，但是防区是全天候报警，所以直接报警，不使用定时器
            inputAlarmDelayProcess((void *)inputTimer);
        }
        else
        {
            gInputAlarmInfo.alarmTimerId[inputAlarmMode][index] = uTimerAddSec((void *)inputAlarmDelayProcess, (void *)inputTimer, 0);
        }
    }
    else
    {
        if (IM_ALARM_MODE_DISARMED == inputAlarmMode)
        {
            // 处于撤防模式，但是防区不是24小时报警，所以无进行删除定时器，重设定时器的操作
        }
        else
        {
            if (gInputAlarmInfo.alarmTimerId[inputAlarmMode][index] > 0)
            {
                uTimerDel(gInputAlarmInfo.alarmTimerId[inputAlarmMode][index]);
            }
            gInputAlarmInfo.alarmTimerId[inputAlarmMode][index] = uTimerAddSec((void *)inputAlarmDelayProcess, (void *)inputTimer, alarmDelay);
        }
    }

    memset(&info, 0, sizeof(imInputRaiseInfo_t));
    info.trigger = 1;
    info.index = index+1;
    inputConfigGetInputDeviceName(index, info.deviceName, sizeof(info.deviceName));
    uEventRaise(IM_SECURITY_INPUT_TRIGGER, (int32_t *)&info, sizeof(imInputRaiseInfo_t));
    
    #ifdef __MQTT_SUPPORT__
    imSecurityInputTriggerSendMqtt(&info);
    #endif

    if (securityConfigGetInputEnableLogs())
    {
        memset(&logsInfo, 0, sizeof(inputLogInfo_t));
        if(index + 1<= sysInfoGetInputNums() - sysInfoGetAlarmInputNums())
        {
            logsInfo.type = INPUT_TYPE_IO;
        }
        else
        {
            logsInfo.type = INPUT_TYPE_ALARM;
        }
        logsInfo.trigger = 1;
        logsInfo.index = index+1;
        inputConfigGetInputDeviceName(index, logsInfo.deviceName, sizeof(logsInfo.deviceName));
        logsInfo.issuingTime = time(NULL);
        logsInfo.zone_type = inputZoneConfigGetInputZoneType(index);
        logsInfo.is_read = 1;//新的log表示未读
        if (INPUT_TYPE_IO != logsInfo.type || 
            IM_INPUT_FDDP_DEVICE_TYPE_INDOOR != fddpDeviceType)
        {
            inputLogsInfoAdd(&logsInfo);
        }
        else
        {
            vSotInfo(imInputLogName, "skip inputLogsInfoAdd: type=[%d] fddpDeviceType=[%d]\n", logsInfo.type, fddpDeviceType);
        }
    }

    memset(ringName, 0, sizeof(ringName));
    inputConfigGetInputRingName(index, ringName, sizeof(ringName));
    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        if(index + 1 <= sysInfoGetInputNums() - sysInfoGetAlarmInputNums())//针对504 506 输入口会区分标准和报警
        {
            timeOut = securityConfigGetRingToneDuration(); //标准输入 默认5秒
        }
        else
        {
            timeOut = securityConfigGetInputAlarmRingToneDuration();//报警输入 0秒代表无限播
        }
        if (gInputInfo.ringTimerId <= 0)
        {
            if(0 != timeOut)
            {
                gInputInfo.ringTimerId = uTimerAddSec((void*)imSecurityInputRingToneTimeOutProcess, (void*)index, timeOut);
            }
            imRingTonePlayWithReason(IM_TONE_INPUT_TRIGGER, ringName, NULL, 0, CFM_RING_REASON_IO);
        }
        else
        {
            /*已经在播了，先停掉，播自己的*/
            imRingToneStop(IM_TONE_INPUT_TRIGGER);
            imRingTonePlayWithReason(IM_TONE_INPUT_TRIGGER, ringName, NULL, 0, CFM_RING_REASON_IO);
            uTimerRefreshSec(gInputInfo.ringTimerId, timeOut);
        }
    }
    
    return OK;
}



STATIC status_t imSecurityInputResetProcess(int32_t index)
{
    imInputRaiseInfo_t info;
    int32_t keyIndex = 0;
    inputLogInfo_t logsInfo;

    memset(&info, 0, sizeof(imInputRaiseInfo_t));
    info.trigger = 0;
    info.index = index+1;
    uEventRaise(IM_SECURITY_INPUT_TRIGGER, (int32_t *)&info, sizeof(imInputRaiseInfo_t));

    keyIndex = inputConfigCheckInputActionWithDoorSensorkey(index);
    if (keyIndex > 0)
    {
        dmKeyGenerateProcess(KEY_DOOR_SENSOR_DETECT1+keyIndex-1, KEY_STATUS_RELEASED);
    }

    /*暂不添加输入口复位日志*/
    /*
    if (securityConfigGetInputEnableLogs())
    {
        memset(&logsInfo, 0, sizeof(inputLogInfo_t));
        logsInfo.trigger = 0;
        logsInfo.index = index+1;
        inputConfigGetInputDeviceName(index, logsInfo.deviceName, sizeof(logsInfo.deviceName));
        logsInfo.issuingTime = time(NULL);
        inputLogsInfoAdd(&logsInfo);
    }
    */
    return OK;
}

bool_t inputResetCodeVerificationProc(int32_t index, char *code)
{
    char resetCode[INPUT_DEVICE_RESETCODE_LEN] = {'\0'};
    
    if (NULL == code)
    {
        return FALSE;
    }

    if (NULL==inputConfigGetInputResetCode(index-1, resetCode, INPUT_DEVICE_RESETCODE_LEN))
    {
        return FALSE;
    }

    if (0 == strcmp(resetCode, code))
    {
        imRingToneStop(IM_TONE_INPUT_TRIGGER);
        return TRUE;
    }

    return FALSE;
}

STATIC status_t inputDurationTimeoutCb(int32_t index)
{
    char inputStr[32];
    bool_t inputTrigger = TRUE;

    gInputTimerId = 0;
    imSecurityInputTriggerProcess(index);
    
    /*输出口处理*/
    memset(inputStr, 0, sizeof(inputStr));
    snprintf(inputStr, sizeof(inputStr), "%s%d", IM_SECURITY_OUTPUT_INPUT_PREFIX, index+1);
    imSecurityOutputTriggerByInputProcess(inputTrigger, inputStr);

}

/**
 * @brief DM模块上报输入口的状态发生变化的处理
 */
status_t imSecurityInputStateChangedProcess(imInputStatus_e state, int32_t index)
{
    char inputStr[32];
    bool_t inputTrigger = FALSE;
    int32_t InputDuration = 0;

    if (0>index || index>=inputConfigGetInputNums())
    {
        vSotDebug(imInputLogName, "index=[%d] error\n", index);
        return ERROR;
    }

    if (state == gInputInfo.inputStatus[index])
    {
        vSotInfo(imInputLogName, "state=[%d] not changed\n", state);
        return OK;
    }

    vSotInfo(imInputLogName, "index=[%d], newstate=[%d] curState=[%d]\n",
        index, state, gInputInfo.inputStatus[index]);

    gInputInfo.inputStatus[index] = state;
    InputDuration = inputConfigGetInputDuration(index);
    if (InputDuration == 0)
    {       
        /*输出口处理*/
        memset(inputStr, 0, sizeof(inputStr));
        snprintf(inputStr, sizeof(inputStr), "%s%d", IM_SECURITY_OUTPUT_INPUT_PREFIX, index+1);

        /*输入口处理*/
        if (state == inputConfigGetInputTriggerMode(index))
        {
            inputTrigger = TRUE;
            imSecurityInputTriggerProcess(index);
            imSecurityOutputTriggerByInputProcess(inputTrigger, inputStr);
        }
        else
        {
            inputTrigger = FALSE;
            imSecurityInputResetProcess(index);
            imSecurityOutputResetByInputProcess(inputTrigger, inputStr);
        }
    }
    else
    {
        if (state == inputConfigGetInputTriggerMode(index))
        {
            inputTrigger = TRUE;
            if (gInputTimerId > 0)
            {
                uTimerRefresh(gInputTimerId, InputDuration);
            }
            else
            {
                gInputTimerId = uTimerAdd(inputDurationTimeoutCb, (void *)index ,InputDuration);
            }
        }
        else
        {
            if (gInputTimerId>0) 
            {
                uTimerDel(gInputTimerId); 
                gInputTimerId=0; 
            } 
            else 
            {
                imSecurityInputResetProcess(index); 
            }
            inputTrigger = FALSE;
            memset(inputStr, 0, sizeof(inputStr));
            snprintf(inputStr, sizeof(inputStr), "%s%d", IM_SECURITY_OUTPUT_INPUT_PREFIX, index+1);
            imSecurityOutputResetByInputProcess(inputTrigger, inputStr);
        }
    }
   
    return OK;
}

/**
 * @brief input模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t inputModuleInit()
{
    imInputStatus_e defaultState = 0;
    int32_t inputNums = 0;
    int32_t i = 0;
    
    if (TRUE == gInputInitialized)
    {
        vSotDebug(imInputLogName, "input already init!\n");
        return OK;
    }
    
    inputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    if (0 > inputNums)
    {
        vSotInfo(imInputLogName, "input number get error!\n");
        return OK;
    }
    else if (0 == inputNums)
    {
        vSotInfo(imInputLogName, "no input !\n");
        return OK;
    }
    else if (INPUT_NUMS_MAX < inputNums)
    {
        vSotInfo(imInputLogName, "input number too much!, [%d]\n", inputNums);
        inputNums = INPUT_NUMS_MAX;
    }
    else
    {
        /*do nothing*/
    }

    #ifdef __MQTT_SUPPORT__
    alarmHandleResetCbRegister(imSecurityInputResetProcess);
    inputAlarmHandleResetCbRegister(inputAlarmResetCodeVerificationProc);
    #endif

    inputConfigModuleInit(inputNums);

    memset(&gInputInfo, 0, sizeof(imInputContext_t));
    for (i=0; i<inputNums; i++)
    {
        defaultState = inputConfigGetInputTriggerMode(i);
        gInputInfo.inputStatus[i] = abs(1-defaultState);
    }

    inputLogsOpenDatabase();

    gInputInitialized = TRUE;
    vSotDebug(imInputLogName, "input init finished, inputNums=[%d]!\n", inputNums);
    
    return OK;
}

/**
 * @brief input模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t inputModuleUnInit()
{
    if (FALSE == gInputInitialized)
    {
        vSotDebug(imInputLogName, "input already uninit!\n");
        return OK;
    }
    
    inputConfigModuleUnInit();

    gInputInitialized = FALSE;
    vSotDebug(imInputLogName, "input uninit finished!\n");
    
    return OK;
}

