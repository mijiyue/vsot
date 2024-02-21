
#include "securityApi.h"
#include "inputApi.h"
#include "inputConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "imDeviceApi.h"
#include "coreBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct 
{
    bool_t enable;     //是否使能
    int32_t decibel;   //触发报警音量的最小值，范围30-85dB,默认值为70dB
    int32_t duration;        //检测持续时间：指噪音触发的持续时长，范围1-60s,默认5s   
    int32_t interval;  //距离上次报警，再次报警的间隔时间，范围0-86400秒，默认值600秒
    int32_t sms;       //报警信息会以短信息的方式发送到指定的服务器
    char *ringName;        //触发之后的报警声音
    char *dsskeyName;        //触发dsskey
}noiseConfig_t;

STATIC int32_t gNoiseAlarmEnable = 0;

STATIC configErrNo_e noiseAlarmDecibelErrorCheckCB(const char *value);
STATIC configErrNo_e noiseDetectionDurErrorCheckCB(const char *value);
STATIC configErrNo_e noiseAlarmIntervalErrorCheckCB(const char *value);
STATIC configErrNo_e noiseAlarmRingErrorCheckCB(const char *value);
STATIC configErrNo_e noiseAlarmActionErrorCheckCB(const char *value);

STATIC noiseConfig_t noiseConfig;
STATIC int32_t noiseConfDateTotalNum = 1;

STATIC configItem_t noiseConfigTable[] =
{
           /*name                               address                                 type                  length                   level                   error check                dscp         group id  */
{CONFIG_VSOT_NOISE_ALARM_ENABLE,     (addr_t)&noiseConfig.enable,             CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,            NULL,          0},
{CONFIG_VSOT_NOISE_ALARM_DECIBEL,    (addr_t)&noiseConfig.decibel,            CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,   noiseAlarmDecibelErrorCheckCB,   NULL,          0},
{CONFIG_VSOT_NOISE_DETECTION_DUR,    (addr_t)&noiseConfig.duration,           CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,   noiseDetectionDurErrorCheckCB,   NULL,          0},
{CONFIG_VSOT_NOISE_ALARM_INTERVAL,   (addr_t)&noiseConfig.interval,           CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,   noiseAlarmIntervalErrorCheckCB,  NULL,          0},
{CONFIG_VSOT_NOISE_ALARM_MESSAGE,    (addr_t)&noiseConfig.sms,                CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,            NULL,          0},
{CONFIG_VSOT_NOISE_ALARM_RING,       (addr_t)&noiseConfig.ringName,           CONFIG_ITEM_DATA_STRING,   FILE_NAME_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   noiseAlarmRingErrorCheckCB,      NULL,          0},
{CONFIG_VSOT_NOISE_ALARM_DSSKEY,     (addr_t)&noiseConfig.dsskeyName,         CONFIG_ITEM_DATA_STRING,   FILE_NAME_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   noiseAlarmRingErrorCheckCB,      NULL,          0},
}; 

STATIC configErrNo_e noiseAlarmDecibelErrorCheckCB(const char *value)
{
    if (value && atoi(value)>=30 && atoi(value)<=85)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e noiseDetectionDurErrorCheckCB(const char *value)
{
    if (value && atoi(value)>=1 && atoi(value)<=60)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;

}

STATIC configErrNo_e noiseAlarmIntervalErrorCheckCB(const char *value)
{
    if (value && atoi(value)>=0 && atoi(value)<=86400)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e noiseAlarmRingErrorCheckCB(const char *value)
{
    if (value && strlen(value)<NAME_LEN_MAX)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e noiseAlarmActionErrorCheckCB(const char *value)
{
    if (value && strlen(value)< FILE_NAME_LEN_MAX)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t noiseConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t noiseConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    gNoiseAlarmEnable = noiseConfigAlarmEnableGet();
    return OK;
}

STATIC status_t noiseConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    int enable = noiseConfigAlarmEnableGet();
    if(gNoiseAlarmEnable != enable)
    {
        imSecurityNoiseAlarmEnableByCfg(enable);
    }
    return OK;
}

STATIC configGroup_t noiseConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)noiseConfigGroupModifyCb, 
    (configGroupPreModifyCb)noiseConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)noiseConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void noiseConfigInitByDefault(int32_t groupId)
{
    memset(&noiseConfig, 0, sizeof(noiseConfig_t));

    noiseConfig.enable = 0;
    noiseConfig.duration = 5;
    noiseConfig.decibel = 70;
    noiseConfig.interval = 600;

    noiseConfig.ringName = uStrGetCopy("default");
    noiseConfig.dsskeyName = uStrGetCopy("none");
}

int32_t noiseConfigAlarmDsskeyIndexGet()
{
    char *ptr = NULL;

    if(NULL == noiseConfig.dsskeyName)
    {
        return -1;
    }

    ptr = strstr(noiseConfig.dsskeyName, "dsskey");
    if (ptr)
    {
        ptr += strlen("dsskey");
        if (NULL != ptr)
        {
            return atoi(ptr);
        }
        else
        {
            return -1;
        }
    }
    else
    {
        return -1;
    }
}

bool_t noiseConfigAlarmEnableGet()
{
    return noiseConfig.enable;
}

int32_t noiseConfigAlarmDecibelGet()
{
    return noiseConfig.decibel;
}

bool_t noiseConfigAlarmMsgEnableGet()
{
    return noiseConfig.sms;
}

int32_t noiseConfigAlarmDurationGet()
{
    return noiseConfig.duration;
}

int32_t noiseConfigAlarmIntervalGet()
{
    return noiseConfig.interval;
}

char *noiseConfigAlarmRingGet(char *ringName, int32_t len)
{
    if(ringName)
    {
        uStrSafeCopy(ringName, len, (NULL!=noiseConfig.ringName) ? noiseConfig.ringName : "");
    }
    return noiseConfig.ringName;
}

STATIC addr_t noiseConfigTableCopyCb(int32_t groupId, int32_t index)
{
    noiseConfig_t *dataTable;

    dataTable = (noiseConfig_t *)uMalloc(sizeof(noiseConfig_t));
    if (dataTable)
    {
        *dataTable = noiseConfig;
        dataTable->ringName = uStrGetCopy(noiseConfig.ringName);
        dataTable->dsskeyName = uStrGetCopy(noiseConfig.dsskeyName);
    }

    return (addr_t)dataTable;
}

STATIC void noiseConfigTableDestroyCb(addr_t dataTable)
{
    noiseConfig_t *tmp;

    tmp = (noiseConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->ringName);
        uFree(tmp->dsskeyName);
        uFree(tmp);
    }
}

status_t noiseConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_NOISE_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_NOISE_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_NOISE_LIST);
    
    registry.dataTable = (addr_t)&noiseConfig;
    registry.dataTableSize = sizeof(noiseConfig_t);
    registry.dataTableTotal = &noiseConfDateTotalNum;
    registry.itemTable = noiseConfigTable;
    registry.itemTotal = sizeof(noiseConfigTable)/sizeof(configItem_t);
    registry.groupTable = noiseConfigGroupTable;
    registry.groupTotal = sizeof(noiseConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = noiseConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = noiseConfigTableCopyCb;
    registry.dataTableDestoryCb = noiseConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        return ERROR;
    }

    return OK;
}

status_t noiseConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST);
}

