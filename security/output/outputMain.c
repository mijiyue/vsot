/**
 * @file outputMain.c
 * @brief output模块主处理函数
 * @author Candy 2018-12-05
 */

#include "securityApi.h"
#include "outputApi.h"
#include "outputConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OUTPUT_CALL_STATE_VALUES_MAX  12
#define OUTPUT_CALL_STATE_NUMS_MAX  8

STATIC char *imOutputLogName = "vsot.output.main";
STATIC bool_t gOutputInitialized = FALSE;

status_t imSecurityOutputTriggerProcess(int32_t index, outputTriggerMode_e mode)
{
    dmOutputStatus_e triggerState = 0;
    imOutputRaiseInfo_t info;
    
    if (OUTPUT_TRIGGER_BY_SMS==mode)
    {
    }

    /*设置输出口的状态*/
    //dmOutputStatusSet(index, triggerState);

    /*播ring*/

    /*上报通知action url*/
    memset(&info, 0, sizeof(imInputRaiseInfo_t));
    info.trigger = 1;
    info.index = index+1;
    uEventRaise(IM_SECURITY_OUTPUT_TRIGGER, (int32_t*)&info, sizeof(imOutputRaiseInfo_t));

    /*起定时器停*/

    return OK;
}

status_t imSecurityOutputResetProcess(int32_t index, outputTriggerMode_e mode)
{
    imOutputRaiseInfo_t info;
    
    if (OUTPUT_TRIGGER_BY_SMS==mode)
    {
    }

    /*停止播Tone*/

    memset(&info, 0, sizeof(imInputRaiseInfo_t));
    info.trigger = 1;
    info.index = index+1;
    uEventRaise(IM_SECURITY_OUTPUT_TRIGGER, (int32_t*)&info, sizeof(imOutputRaiseInfo_t));

    return OK;
}


/**
 * @brief output模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t outputModuleInit()
{
    int32_t outputNums = 0;
    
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
        vSotInfo(imOutputLogName, "output number too much!\n");
        outputNums = OUTPUT_NUMS_MAX;
    }
    else
    {
        /*do nothing*/
    }

    outputConfigModuleInit(outputNums);
    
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

