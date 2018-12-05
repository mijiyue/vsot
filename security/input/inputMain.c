/**
 * @file inputMain.c
 * @brief input模块主处理函数
 * @author Candy 2018-12-05
 */

#include "inputApi.h"
#include "inputConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imInputLogName = "vsot.input.main";
STATIC bool_t gInputInitialized = FALSE;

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

