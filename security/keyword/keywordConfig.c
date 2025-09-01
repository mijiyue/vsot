#include "securityApi.h"
#include "keywordApi.h"
#include "keywordConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "imDeviceApi.h"
#include "coreBaseDefs.h"
#include "sysInfoApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>

#define KEYWORD_INTERVAL_MAX 86400

typedef struct 
{
    int32_t keywordEnable;       /* 是否启用关键字识别 */
    int32_t keywordInterval;     /* 距离上次报警，再次报警的间隔时间，范围0-86400秒，默认值600秒 */
    int32_t keywordLevel;        /* 关键字识别准确度，分为稳定和精确两个等级 */
}vSotKeywordConfig_t;

STATIC configErrNo_e keywordIntervalErrorCheckCB(const char *value);

STATIC int32_t gKeywordEnable = 0;
STATIC vSotKeywordConfig_t gKeywordConfig;
STATIC int32_t keywordConfDateTotalNum = 1;

STATIC SEM_ID gKeywordConfigModuleSem = NULL;
STATIC vSotKeywordTriggerListConfig_t *keywordTriggerListTable[IM_KEYWORD_ALERT_MAX];
STATIC int32_t keywordTriggerConfDateTotalNum = 0;

STATIC void keywordTriggerListConfigTableDestroyCb(addr_t dataTable);

STATIC configItem_t keywordConfigTable[] =
{
           /*name                               address                                 type                  length                     level                      error check                      dscp      group id  */
{CONFIG_VSOT_KEYWORD_ENABLE,      (addr_t)&gKeywordConfig.keywordEnable,       CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       checkBoxErrorCheckCB,                NULL,          0},
{CONFIG_VSOT_KEYWORD_INTERVAL,    (addr_t)&gKeywordConfig.keywordInterval,     CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       keywordIntervalErrorCheckCB,         NULL,          0},
{CONFIG_VSOT_KEYWORD_LEVEL,       (addr_t)&gKeywordConfig.keywordLevel,        CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,                NULL,                       NULL,          0},
}; 

STATIC configItem_t keywordTriggerListConfigTable[] = 
{
        /*name                                                     address                                          type                            length                        level                      error check                      dscp      group id  */
{CONFIG_VSOT_KEYWORD_TRIGGER_TYPE,     (addr_t)offsetof(vSotKeywordTriggerListConfig_t, triggerTypes),     CONFIG_ITEM_DATA_STRING,    KEYWORD_TRIGGER_TYPE_MAX_LEN,     CONFIG_ITEM_ACCESS_NORMAL,              NULL,            NULL,      1},
{CONFIG_VSOT_KEYWORD_TRIGGER_ACTION,   (addr_t)offsetof(vSotKeywordTriggerListConfig_t, triggerActions),   CONFIG_ITEM_DATA_STRING,    KEYWORD_TRIGGER_ACTION_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,              NULL,            NULL,      1},
};

void keywordConfigModuleLockCb()
{
    if (NULL != gKeywordConfigModuleSem)
    {
        semTake(gKeywordConfigModuleSem, WAIT_FOREVER);
    }
}

void keywordConfigModuleUnlockCb()
{
    if (NULL != gKeywordConfigModuleSem)
    {
        semGive(gKeywordConfigModuleSem);
    }
}

STATIC configErrNo_e keywordIntervalErrorCheckCB(const char *value)
{
    if (value && atoi(value)>=0 && atoi(value)<=KEYWORD_INTERVAL_MAX)
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t keywordConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t keywordConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    gKeywordEnable = keywordConfigEnableGet();
    return OK;
}

STATIC status_t keywordConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    int enable = keywordConfigEnableGet();

    if (gKeywordEnable != enable)
    {
        imSecurityKeywordEnableByCfg(enable);
    }
    imSecurityKeywordParamSet(gKeywordConfig.keywordLevel);

    return OK;
}

STATIC status_t keywordTriggerListCheck(int32_t index, vSotKeywordTriggerListConfig_t *keywordTriggerList)
{
    int32_t i = 0;

    if (NULL == keywordTriggerList || NULL == keywordTriggerList->triggerTypes || NULL == keywordTriggerList->triggerActions)
    {
        return ERROR;
    }

    if (index >= keywordTriggerConfDateTotalNum || index < 0)
    {
        return ERROR;
    }

    if (keywordTriggerConfDateTotalNum > IM_KEYWORD_ALERT_MAX)
    {
        configErrNoSet(CONF_ETIMEPLANPAUSE_UP_TO_MAX);
        return ERROR;
    }

    for(i = 0; i < keywordTriggerConfDateTotalNum; i++)
    {
        if (i != index && keywordTriggerListTable[i] && 0 == strcmp(keywordTriggerListTable[i]->triggerTypes, keywordTriggerList->triggerTypes))
        {
            configErrNoSet(CONF_ETIMEPLANPAUSE_ALREADY_EXIST);
            return ERROR;
        }
    }

    return OK;
}

STATIC status_t keywordTriggerListConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    status_t ret = OK;
    vSotKeywordTriggerListConfig_t *group = (vSotKeywordTriggerListConfig_t *)groupCacheAddr;

    keywordConfigModuleLockCb();
    if (dataTableIndex >= keywordTriggerConfDateTotalNum || dataTableIndex < 0)
    {
        keywordConfigModuleUnlockCb();
        return ERROR;
    }

    ret = keywordTriggerListCheck(dataTableIndex, group);
    keywordConfigModuleUnlockCb();

    return ret;
}

STATIC status_t keywordTriggerListConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex < 0 || IM_KEYWORD_ALERT_MAX <= dataTableIndex)
    {
        return ERROR;
    }

    if (NULL == keywordTriggerListTable[dataTableIndex])
    {
        return ERROR;
    }

    return OK;
}

STATIC status_t keywordTriggerListConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex < 0 || IM_KEYWORD_ALERT_MAX <= dataTableIndex)
    {
        return ERROR;
    }

    if (NULL == keywordTriggerListTable[dataTableIndex])
    {
        return ERROR;
    }

    return OK;
}

STATIC int32_t keywordTriggerListConfigGroupAddCb()
{
    if ((keywordTriggerConfDateTotalNum >= 0) && (keywordTriggerConfDateTotalNum <= IM_KEYWORD_ALERT_MAX-1))
    {
        keywordTriggerConfDateTotalNum++;
        return keywordTriggerConfDateTotalNum;
    }
    return -1;
}

STATIC status_t keywordTriggerListConfigGroupDeleteCb(int32_t dataTableIndex)
{
    int32_t i = 0;

    dataTableIndex -= 1;
    if ((dataTableIndex >= 0) && (dataTableIndex < keywordTriggerConfDateTotalNum))
    {
        if (NULL != keywordTriggerListTable[dataTableIndex])
        {
            keywordTriggerListConfigTableDestroyCb(keywordTriggerListTable[dataTableIndex]);
            keywordTriggerListTable[dataTableIndex] = NULL;
        }

        for (i = dataTableIndex + 1; i < keywordTriggerConfDateTotalNum; i++)
        {
            keywordTriggerListTable[i-1] = keywordTriggerListTable[i];
            keywordTriggerListTable[i] = NULL;
        }

        keywordTriggerConfDateTotalNum--;
        return OK;
    }

    return ERROR;
}

STATIC status_t keywordTriggerListConfigGroupClearCb()
{
    int32_t i = 0;

    for (i = 0; i < keywordTriggerConfDateTotalNum; i++)
    {
        if (NULL != keywordTriggerListTable[i])
        {
            keywordTriggerListConfigTableDestroyCb(keywordTriggerListTable[i]);
            keywordTriggerListTable[i] = NULL;
        }
    }

    keywordTriggerConfDateTotalNum = 0;
    return OK;
}

int32_t keywordTriggerListTotalNumberGet()
{
    return keywordTriggerConfDateTotalNum;
}

STATIC configGroup_t keywordConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)keywordConfigGroupModifyCb, 
    (configGroupPreModifyCb)keywordConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)keywordConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },

    {1, FALSE,
    (configGroupModifyCb)keywordTriggerListConfigGroupModifyCb,
    (configGroupPreModifyCb)keywordTriggerListConfigGroupPreModifyCb,
    (configGroupPostModifyCb)keywordTriggerListConfigGroupPostModifyCb,
    (configGroupAddCb)keywordTriggerListConfigGroupAddCb,
    (configGroupDeleteCb)keywordTriggerListConfigGroupDeleteCb,
    (configGroupClearCb)keywordTriggerListConfigGroupClearCb,
    (configGroupTotalNumberGetCb)keywordTriggerListTotalNumberGet,
    },
};

STATIC void keywordConfigInitByDefault(int32_t groupId)
{
    memset(&gKeywordConfig, 0, sizeof(vSotKeywordConfig_t));

    gKeywordConfig.keywordEnable = 0;
    gKeywordConfig.keywordInterval = 3600;
    gKeywordConfig.keywordLevel = 0;
}

STATIC addr_t keywordConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotKeywordConfig_t *dataTable;

    dataTable = (vSotKeywordConfig_t *)uMalloc(sizeof(vSotKeywordConfig_t));
    if (dataTable)
    {
        *dataTable = gKeywordConfig;
    }

    return (addr_t)dataTable;
}

STATIC void keywordConfigTableDestroyCb(addr_t dataTable)
{
    vSotKeywordConfig_t *tmp;

    tmp = (vSotKeywordConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp);
    }
}

STATIC void keywordTriggerListConfigInitByDefault(int32_t groupId)
{
    keywordConfigModuleLockCb();
    memset(keywordTriggerListTable, 0, sizeof(vSotKeywordTriggerListConfig_t *) * IM_KEYWORD_ALERT_MAX);
    keywordConfigModuleUnlockCb();
}

STATIC void keywordConfigModuleSemInit()
{
    if (NULL == gKeywordConfigModuleSem)
    {
        gKeywordConfigModuleSem = semMCreate(SEM_Q_FIFO);
    }
}

STATIC void keywordConfigModuleSemUninit()
{
    if (NULL != gKeywordConfigModuleSem)
    {
        semDelete(gKeywordConfigModuleSem);
        gKeywordConfigModuleSem = NULL;
    }
}

STATIC addr_t keywordTriggerListConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotKeywordTriggerListConfig_t *dataTable;

    dataTable = (vSotKeywordTriggerListConfig_t *)uMalloc(sizeof(vSotKeywordTriggerListConfig_t));
    if (NULL == dataTable)
    {
        return NULL;
    }

    keywordConfigModuleLockCb();
    if (index >= 0 && index < IM_KEYWORD_ALERT_MAX && NULL != keywordTriggerListTable[index])
    {
        dataTable->triggerTypes = uStrGetCopy(keywordTriggerListTable[index]->triggerTypes);
        dataTable->triggerActions = uStrGetCopy(keywordTriggerListTable[index]->triggerActions);
    }
    keywordConfigModuleUnlockCb();

    return (addr_t)dataTable;
}

STATIC void keywordTriggerListConfigTableDestroyCb(addr_t dataTable)
{
    vSotKeywordTriggerListConfig_t *tmp = NULL;

    tmp = (vSotKeywordTriggerListConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->triggerTypes);
        uFree(tmp->triggerActions);
        uFree(tmp);
    }
}

status_t keywordConfigModuleRegister()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_KEYWORD_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_KEYWORD_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_KEYWORD_LIST);

    registry.dataTable = (addr_t)&gKeywordConfig;
    registry.dataTableSize = sizeof(vSotKeywordConfig_t);
    registry.dataTableTotal = &keywordConfDateTotalNum;
    registry.itemTable = keywordConfigTable;
    registry.itemTotal = sizeof(keywordConfigTable)/sizeof(configItem_t);
    registry.groupTable = &keywordConfigGroupTable[0];
    registry.groupTotal = sizeof(keywordConfigGroupTable[0])/sizeof(configGroup_t);
    registry.initByDefault = keywordConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = keywordConfigTableCopyCb;
    registry.dataTableDestoryCb = keywordConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        return ERROR;
    }

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_KEYWORD_TRIGGER_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_KEYWORD_TRIGGER_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_KEYWORD_TRIGGER_LIST);
    uStrSafeCopy(registry.prefix, CONFIG_LIST_PREFIX_LEN_MAX, CONFIG_VSOT_KEYWORD_TRIGGER_PREFIX);
    registry.itemTable = keywordTriggerListConfigTable;
    registry.itemTotal = sizeof(keywordTriggerListConfigTable)/sizeof(configItem_t);
    registry.dataTable = (addr_t)keywordTriggerListTable;
    registry.dataTableTotal = &keywordTriggerConfDateTotalNum;
    registry.dataTableSize = sizeof(vSotKeywordTriggerListConfig_t);
    registry.groupTable = &keywordConfigGroupTable[1];
    registry.groupTotal = sizeof(keywordConfigGroupTable[1])/sizeof(configGroup_t);
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.initByDefault = keywordTriggerListConfigInitByDefault;
    registry.isDyncList = TRUE;
    registry.dataTableMax = IM_KEYWORD_ALERT_MAX;
    registry.configModuleLockCb = keywordConfigModuleLockCb;
    registry.configModuleUnlockCb = keywordConfigModuleUnlockCb;
    registry.dataTableCopyCb = keywordTriggerListConfigTableCopyCb;
    registry.dataTableDestoryCb = keywordTriggerListConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        return ERROR;
    }

    return OK;
}

bool_t keywordConfigEnableGet()
{
    return gKeywordConfig.keywordEnable;
}

int32_t keywordConfigAlarmIntervalGet()
{
    return gKeywordConfig.keywordInterval;
}

int32_t keywordConfigLevelGet()
{
    return gKeywordConfig.keywordLevel;
}

char *keywordConfigTriggerTypeGet(int32_t index)
{
    return keywordTriggerListTable[index]->triggerTypes;
}

char *keywordConfigTriggerActionGet(int32_t index)
{
    return keywordTriggerListTable[index]->triggerActions;
}

vSotKeywordTriggerListConfig_t *keywordConfigInfoGetByIndex(int32_t index)
{
    if (index >= 0 && index < keywordTriggerConfDateTotalNum)
    {
        return keywordTriggerListTable[index];
    }

    return NULL;
}

int32_t keywordConfigDeleteByIndex(int32_t Index)
{
    if (Index < 1)
    {
        return ERROR;
    }

    if (OK != configGroupDelete(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_KEYWORD_TRIGGER_LIST, Index))
    {
        return ERROR;
    }

    return OK;
}

status_t keywordConfigModuleInit()
{
    keywordConfigModuleSemInit();
    return keywordConfigModuleRegister();
}

status_t keywordConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_KEYWORD_LIST);
}
