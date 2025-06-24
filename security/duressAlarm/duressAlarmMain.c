/**
 * @file nosieMain.c
 * @brief nosie模块主处理函数
 * @author JI.Li 
 */

#include "securityApi.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "coreKeyDefs.h"
#include "duressAlarmConfig.h"


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *gDuressAlarmLogName = "vsot.duress.main";
STATIC int32_t gDuressinitialized = FALSE;



STATIC status_t imSecurityDuressAlarmSendSmsProcess()
{
    char number[64];
    int32_t line = 0;

    memset(number, 0, sizeof(number));
    
    securityConfigGetServerAddr(number, sizeof(number));
    if(0 == strlen(number))
    {
        vSotDebug(gDuressAlarmLogName, "addr not enable\n");
        return OK;
    }

    if(-1 == imNumberIsIp(number))
    {
        line = cfmFirstVaildLineGet();
    }
    else
    {
        line = 0;
    }

    return imSecuritySmsSendRequest(NULL, line, number, NULL);
}

STATIC status_t imSecurityDuressAlarmDsskeyTriggerProcess()
{
    int dsskey = 0;
    vCoreKey_e key = KEY_DSSKEY;

    dsskey = duressAlarmConfigTriggerDsskeyIndexGet();
    if(dsskey > 0)
    {
        dmKeyGenerateJob(key + dsskey);
    }

    return OK;
}


status_t imSecurityDuressAlarmTriggerProcess()
{
    logWarn(gDuressAlarmLogName, "%s: noice alarm work start", __func__);
    
    if(duressAlarmConfigEnableSmsGet())
    {
        imSecurityDuressAlarmSendSmsProcess();
    }

    imSecurityDuressAlarmDsskeyTriggerProcess();

    return OK;
}



status_t duressAlarmMoudleInit()
{
    int32_t keyboardEnable = 0;
    if (TRUE == gDuressinitialized)
    {
        vSotDebug(gDuressAlarmLogName, "tamper already init!\n");
        return OK;
    }
    
    keyboardEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_TAMPER);
    if (keyboardEnable == TRUE)
    {
        duressAlarmConfigModuleInit();
        gDuressinitialized = TRUE;
    }
    return OK;

}

status_t duressAlarmMoudleUninit()
{
    if (FALSE == gDuressinitialized)
    {
        vSotDebug(gDuressAlarmLogName, "tamper already uninit!\n");
        return OK;
    }

    if (gDuressinitialized == TRUE)
    {
        duressAlarmConfigModuleUninit();
    }
    return OK;
}


