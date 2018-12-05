/**
 * @file outputMain.c
 * @brief output模块主处理函数
 * @author Candy 2018-12-05
 */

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

