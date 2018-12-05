/**
 * @file tamperMain.c
 * @brief tamper模块主处理函数
 * @author Candy 2018-12-05
 */

#include "tamperApi.h"
#include "tamperConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *tamperLogName = "vsot.tamper.main";
STATIC bool_t gTamperInitialized = FALSE;

/**
 * @brief tamper模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t tamperModuleInit()
{
    int32_t tamperNums = 0;
    
    if (TRUE == gTamperInitialized)
    {
        vSotDebug(tamperLogName, "tamper already init!\n");
        return OK;
    }
    
    tamperNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_TAMPER);
    if (0 > tamperNums)
    {
        vSotInfo(tamperLogName, "tamper number get error!\n");
        return OK;
    }
    else if (0 == tamperNums)
    {
        vSotInfo(tamperLogName, "no tamper !\n");
        return OK;
    }
    else
    {
        tamperConfigModuleInit();

        gTamperInitialized = TRUE;
        vSotDebug(tamperLogName, "tamper init finished.");

        return OK;
    }
    
}

/**
 * @brief tamper模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t tamperModuleUnInit()
{
    if (FALSE == gTamperInitialized)
    {
        vSotDebug(tamperLogName, "tamper already uninit!\n");
        return OK;
    }
    
    tamperConfigModuleUnInit();

    gTamperInitialized = FALSE;
    vSotDebug(tamperLogName, "tamper uninit finished!\n");
    
    return OK;
}

