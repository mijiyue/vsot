/**
 * @file inputModuleConfig.c
 * @brief inputModule模块配置相关的处理
 * @author hongzhou.chen 2024-11-22
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "uEvent.h"
#include "cfmApi.h"
#include "uTimer.h"
#include "configApi.h"

#include "inputApi.h"
#include "inputConfig.h"
#include "mqttApi.h"
#include "inputModuleConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"

typedef struct
{
    int32_t alarmTimerId[IM_SECURITY_MODE_NUM][INPUT_NUMS_MAX];
}imInputModuleContext_t;

STATIC char *inputModuleLogName = "vsot.inputModule.main";
STATIC bool_t inputModuleInitialized = FALSE;
STATIC imInputModuleContext_t gInputModuleInfo;

STATIC status_t inputModuleTimerInfoFree(inputModuleTimer_t * inputModuleTimerInfo)
{
    if (NULL == inputModuleTimerInfo)
    {
        return ERROR;
    }
    uFree(inputModuleTimerInfo);
    inputModuleTimerInfo = NULL;
}

STATIC status_t inputModuleAlarmDelayProcess(void * param)
{
    int32_t keyIndex = 0;
    vCoreKey_e key = KEY_DSSKEY;
    inputModuleTimer_t *inputModuleTimer = (inputModuleTimer_t *)param;
    vSotInfo(inputModuleLogName,"%s: inputModuleTimer->index = %d, inputModuleTimer->mode = %d\n", __FUNCTION__, inputModuleTimer->index, inputModuleTimer->mode);
    return OK;
}

STATIC status_t inputModuleTriggerProcess(imAlarmMode_e mode, int32_t index)
{
    vSotInfo(inputModuleLogName,"%s: mode = %d, index = %d\n", __FUNCTION__, mode, index);

    int32_t alarmDelay = 0;
    imAlarmStatus_e inputAlarmJudge = 0;
    inputModuleTimer_t *inputModuleTimer = NULL;
    imInputRaiseInfo_t info;

    alarmDelay = inputModuleConfigGetAlarmDelay(mode, index);

    inputModuleTimer->index = index;
    inputModuleTimer->mode = mode;

    if(IM_ALARM_ENABLE == inputAlarmJudge)
    {
        gInputModuleInfo.alarmTimerId[mode][index] = uTimerAddSec((void *)inputModuleAlarmDelayProcess, (void *)inputModuleTimer, 0);
    }
    else
    {
        gInputModuleInfo.alarmTimerId[mode][index] = uTimerAddSec((void *)inputModuleAlarmDelayProcess, (void *)inputModuleTimer, alarmDelay);
    }
    return OK;
}

/**
 * @brief input模块的初始化
 * @param void
 * @return OK/ERROR
 */
status_t inputModuleAlarmInit()
{
    int32_t inputNums = 0;

    if (TRUE == inputModuleInitialized)
    {
        vSotDebug(inputModuleLogName,"inputModuleAlarm already init!\n");
        return OK;
    }
    inputModuleConfigModuleSemInit();
    inputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_ALARM_NUMS);

    if (0 >= inputNums)
    {
        vSotError(inputModuleLogName,"%s: inputModuleAlarm number [%d], get error!\n", __FUNCTION__, inputNums);
        return OK;
    }

    inputModuleConfigModuleInit(inputNums);
    inputModuleInitialized = TRUE;
    vSotInfo(inputModuleLogName,"%s: inputModule init finished, inputNums=[%d]!", __FUNCTION__, inputNums);
    
    return OK;
}

/**
 * @brief input模块的取消初始化函数
 * @param void
 * @return OK/ERROR
 */
status_t inputModuleAlarmUnInit()
{
    if (FALSE == inputModuleInitialized)
    {
        return OK;
    }
    inputModuleConfigModuleSemUninit();
    inputModuleConfigModuleUnInit();

    inputModuleInitialized = FALSE;

    return OK;
}


