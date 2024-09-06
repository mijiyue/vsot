/**
 * @file inputConfig.c
 * @brief 智能检测模块配置相关的处理
 * @author lucas 2024-08-28
 */


#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "uString.h"

#include "configApi.h"
#include "vSotConfigItem.h"
#include "coreBaseDefs.h"
#include "vSotBaseDefs.h"
#include "aiDetectApi.h"




#define PERSON_DETECT_STRING_LEN_MAX       8
#define PERSON_DETECT_TRIGGER_LEN_MAX      32
#define PERSON_DETECT_DURATION_MAX         3600


STATIC int32_t gAiDetectConfDateTotalNum = 1;
STATIC char *aiDetectConfigLogName = "vsot.aiDetect.config";

typedef struct 
{
    int32_t personDetectEnable;                 /*是否启用人形检测*/
    int32_t detectDuration;                       /*触发持续时间*/
    int32_t triggerInterval;                      /*触发间隔*/
    int32_t triggerDuration;                      /*触发持续时间*/
    int32_t triggerBySMS;                       /*触发sms*/
    char *triggerByDsskey;                      /*触发dsskey*/
    char *ringName;                             /*铃声名字*/
    int32_t ringDuration;                         /* 铃声触发时间*/
}vSotPersonDetectConfig_t;

vSotPersonDetectConfig_t gPersonDetectConfig = {0};
static vSotPersonDetetctConfigChangeCb gPersonDetectConfigChangeCb = NULL;
/**
 * @brief 配置合法性检查
 */
STATIC configErrNo_e detectDurationErrorCheckCB(const char *value)
{
    double interval = 0;
    char *ptr = NULL;

    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    interval = atoi(value);
    if (0 > interval || interval > PERSON_DETECT_DURATION_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e detectRingErrorCheckCB(const char *value)
{
    if (NULL == value || strlen(value) >= FILE_NAME_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e detectTriggerErrorCheckCB(const char *value)
{
    if (NULL == value || strlen(value) >= PERSON_DETECT_TRIGGER_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}


STATIC configItem_t gPersonDetectConfigTable[] = 
{
           /*name                              address                                               type                       length                         level                    error check                dscp         group id  */
  {CONFIG_VSOT_PERSON_DETECT_ENABLE,          (addr_t)&gPersonDetectConfig.personDetectEnable,      CONFIG_ITEM_DATA_INT32,       8,                           CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,           NULL,          0},
  {CONFIG_VSOT_PERSON_DETECT_DURATION,        (addr_t)&gPersonDetectConfig.detectDuration,          CONFIG_ITEM_DATA_INT32,    8,                              CONFIG_ITEM_ACCESS_NORMAL,   detectDurationErrorCheckCB,          NULL,          0},
  {CONFIG_VSOT_PERSON_DETECT_RING,            (addr_t)&gPersonDetectConfig.ringName,                CONFIG_ITEM_DATA_STRING,    FILE_NAME_LEN_MAX,             CONFIG_ITEM_ACCESS_NORMAL,   detectRingErrorCheckCB,        NULL,          0},
  {CONFIG_VSOT_PERSON_DETECT_RING_DURATION,   (addr_t)&gPersonDetectConfig.ringDuration,            CONFIG_ITEM_DATA_INT32,    8,                              CONFIG_ITEM_ACCESS_NORMAL,   detectDurationErrorCheckCB,          NULL,          0},
  {CONFIG_VSOT_DETECT_TRIGGER_INTERVAL,       (addr_t)&gPersonDetectConfig.triggerInterval,         CONFIG_ITEM_DATA_INT32,    8,                              CONFIG_ITEM_ACCESS_NORMAL,   detectDurationErrorCheckCB,          NULL,          0},
  {CONFIG_VSOT_DETECT_TRIGGER_DURATION,       (addr_t)&gPersonDetectConfig.triggerDuration,         CONFIG_ITEM_DATA_INT32,    8,                              CONFIG_ITEM_ACCESS_NORMAL,   detectDurationErrorCheckCB,     NULL,          0},
  {CONFIG_VSOT_DETECT_TRIGGER_BY_SMS,         (addr_t)&gPersonDetectConfig.triggerBySMS,            CONFIG_ITEM_DATA_INT32,        8,                          CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,          NULL,          0},
  {CONFIG_VSOT_DETECT_TRIGGER_BY_DSSKEY,      (addr_t)&gPersonDetectConfig.triggerByDsskey,         CONFIG_ITEM_DATA_STRING,    PERSON_DETECT_TRIGGER_LEN_MAX, CONFIG_ITEM_ACCESS_NORMAL,   detectTriggerErrorCheckCB,     NULL,          0},

};


STATIC status_t aiDetectConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t aiDetectConfigGroupPostModifyCb(int32_t dataTableIndex)
{

    return OK;
}

STATIC status_t aiDetectConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
     vSotPersonDetectConfig_t *group = (vSotPersonDetectConfig_t *)groupCacheAddr;

     if (group->personDetectEnable != gPersonDetectConfig.personDetectEnable)
     {
        if (gPersonDetectConfigChangeCb)
        {
            gPersonDetectConfigChangeCb(group->personDetectEnable);
        }
        vSotInfo(aiDetectConfigLogName, "tgroup->personDetectEnable:%d!\n", group->personDetectEnable);
     }

    return OK;
}


STATIC configGroup_t aiDetectConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)aiDetectConfigGroupModifyCb, 
    (configGroupPreModifyCb)aiDetectConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)aiDetectConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void aiDetectConfigInitByDefault(int32_t groupId)
{
    memset(&gPersonDetectConfig, 0, sizeof(vSotPersonDetectConfig_t));
    gPersonDetectConfig.personDetectEnable = 0;

    gPersonDetectConfig.detectDuration = 5;
    gPersonDetectConfig.ringDuration = 5;
    gPersonDetectConfig.triggerInterval =3600;
    gPersonDetectConfig.triggerDuration = 5;
    gPersonDetectConfig.triggerBySMS = 0;
    gPersonDetectConfig.ringName = uStrGetCopy("NONE");
    gPersonDetectConfig.triggerByDsskey = uStrGetCopy("NONE");
}


STATIC addr_t aiDetectConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotPersonDetectConfig_t *dataTable;

    dataTable = (vSotPersonDetectConfig_t *)uMalloc(sizeof(vSotPersonDetectConfig_t));
    if (dataTable)
    {
        *dataTable = gPersonDetectConfig;
        dataTable->triggerByDsskey = uStrGetCopy(gPersonDetectConfig.triggerByDsskey);
        dataTable->ringName = uStrGetCopy(gPersonDetectConfig.ringName);
    }

    return (addr_t)dataTable;
}

STATIC void aiDetectConfigTableDestroyCb(addr_t dataTable)
{
    vSotPersonDetectConfig_t *tmp;

    tmp = (vSotPersonDetectConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->triggerByDsskey);
        uFree(tmp->ringName);
        uFree(tmp);
    }
}
/**
 * @brief 获取是否启用了人形识别功能
 */
int32_t  aiDetectConfigGetPersonDetectEnable()
{
    return gPersonDetectConfig.personDetectEnable;
}

/**
 * @brief 获取是否启用了人形识别触发时间
 */
int32_t aiDetectConfigGetPersonDetectDuration()
{
    return gPersonDetectConfig.detectDuration;
}
/**
 * @brief 获取是否启用了人形识别触发间隔
 */
int32_t aiDetectConfigGetTriggerInterval()
{
    return gPersonDetectConfig.triggerInterval;
}

/**
 * @brief 获取是否启用了人形识别触发持续时间
 */
int32_t aiDetectConfigGetTriggerDuration()
{
    return gPersonDetectConfig.triggerDuration;
}

/**
 * @brief 获取是否启用了人形识别触发SMS
 */
int32_t aiDetectConfigGetTriggerBySms()
{
    return gPersonDetectConfig.triggerBySMS;
}

/**
 * @brief 获取是否启用了人形识别触发Dsskey
 */
char *aiDetectConfigGetTriggerByDsskey()
{
    return gPersonDetectConfig.triggerByDsskey;
}

/**
 * @brief 获取报警铃声
 */
status_t aiDetectConfigGetRingName(char *name, int32_t maxLen)
{
    if (name)
    {
        uStrSafeCopy(name, maxLen, (NULL!=gPersonDetectConfig.ringName) ? gPersonDetectConfig.ringName : "");
    }

    return OK;
}

/**
 * @brief 获取报警铃声触发时间
 */
int32_t aiDetectConfigGetRingDuration()
{
    return gPersonDetectConfig.ringDuration;
}

/**
 * @brief 判断是否转义成dsskey键
 * @return 返回dsskey的编号
 */
int32_t aiDetectConfigCheckWithDsskey()
{
    char *ptr = NULL;

    if (NULL == gPersonDetectConfig.triggerByDsskey)
    {
        return -1;
    }
    
    ptr = strstr(gPersonDetectConfig.triggerByDsskey, "dsskey");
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

void aiDetectConfigChangeCbRegister(vSotPersonDetetctConfigChangeCb cb)
{
    if (cb)
    {
        gPersonDetectConfigChangeCb = cb;
    }

    return;
}

status_t aiDetectConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_PERSON_DETECT_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_PERSON_DETECT_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_PERSON_DETECT_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gPersonDetectConfig;
    registry.dataTableSize = sizeof(vSotPersonDetectConfig_t);
    registry.dataTableTotal = &gAiDetectConfDateTotalNum;
    registry.itemTable = gPersonDetectConfigTable;
    registry.itemTotal = sizeof(gPersonDetectConfigTable)/sizeof(configItem_t);
    registry.groupTable = aiDetectConfigGroupTable;
    registry.groupTotal = sizeof(aiDetectConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = aiDetectConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = aiDetectConfigTableCopyCb;
    registry.dataTableDestoryCb = aiDetectConfigTableDestroyCb;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(aiDetectConfigLogName, "tamper config register error!\n");
        return ERROR;
    }

    return OK;
}

status_t aiDetectConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_PERSON_DETECT_LIST);
}


