/**
 * @file inputMain.c
 * @brief input模块主处理函数
 * @author Candy 2018-12-05
 */

#include "securityApi.h"
#include "tamperApi.h"
#include "inputApi.h"
#include "inputConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "imUtils.h"
#include "dmApi.h"
#include "cfmApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imInputLogName = "vsot.input.main";
STATIC bool_t gInputInitialized = FALSE;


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
    
    return imSecuritySmsSendRequest("Alarm_Info", line, number, indexStr);
    
}

status_t imSecurityInputTriggerProcess(dmInputStatus_e state, int32_t index)
{
    vCoreKey_e key = KEY_NONE;
    imInputRaiseInfo_t info;
    
    if (index<0 || index>=INPUT_NUMS_MAX)
    {
        return ERROR;
    }

    if (1)
    {
        imSecurityInputTriggerSendSms(index+1);
    }

    if (1)
    {
        memset(&info, 0, sizeof(imInputRaiseInfo_t));
        info.trigger = 1;
        info.index = index+1;
        uEventRaise(IM_SECURITY_INPUT_TRIGGER, (int32_t*)&info, sizeof(imInputRaiseInfo_t));
    }
    
    if (1)
    {
        dmKeyGenerateJob(key);
    }
    
    return OK;
}



status_t imSecurityInputResetProcess(dmInputStatus_e state, int32_t index)
{
    imInputRaiseInfo_t info;
    
    memset(&info, 0, sizeof(imInputRaiseInfo_t));
    info.trigger = 0;
    info.index = index+1;
    uEventRaise(IM_SECURITY_INPUT_TRIGGER, (int32_t*)&info, sizeof(imInputRaiseInfo_t));

    /*要不要停ring*/
    
    return OK;
}



/**
 * @brief input模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t inputModuleInit()
{
    int32_t inputNums = 0;
    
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
        vSotInfo(imInputLogName, "input number too much!\n");
        inputNums = INPUT_NUMS_MAX;
    }
    else
    {
        /*do nothing*/
    }

    inputConfigModuleInit(inputNums);
    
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

