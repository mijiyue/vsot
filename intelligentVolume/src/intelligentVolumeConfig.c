/**
 * @file intelligentVolumeConfig.c
 * @brief 智能音量配置
 */

#include "intelligentVolumeConfig.h"
#include "intelligentVolumeMain.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct
{
    bool_t enable;
    int32_t thresholdDb;
    int32_t targetLevel;
    int32_t detectDurationSec;
} intelligentVolumeConfig_t;

STATIC intelligentVolumeConfig_t gIntelligentVolumeCfg;
STATIC int32_t intelligentVolumeConfGroupNum = 1;
STATIC int32_t gIntelligentVolumePrevEnable = 0;

STATIC configErrNo_e intelligentVolumeThresholdErrorCheckCb(const char *value);
STATIC configErrNo_e intelligentVolumeTargetErrorCheckCb(const char *value);
STATIC configErrNo_e intelligentVolumeDurationErrorCheckCb(const char *value);

STATIC configItem_t intelligentVolumeConfigTable[] =
{
    {CONFIG_VSOT_INTELLIGENT_VOLUME_ENABLE, (addr_t)&gIntelligentVolumeCfg.enable,           CONFIG_ITEM_DATA_INT32, 8, CONFIG_ITEM_ACCESS_NORMAL, checkBoxErrorCheckCB, NULL, 0},
    {CONFIG_VSOT_INTELLIGENT_VOLUME_THRESHOLD, (addr_t)&gIntelligentVolumeCfg.thresholdDb,   CONFIG_ITEM_DATA_INT32, 8, CONFIG_ITEM_ACCESS_NORMAL, intelligentVolumeThresholdErrorCheckCb, NULL, 0},
    {CONFIG_VSOT_INTELLIGENT_VOLUME_TARGET, (addr_t)&gIntelligentVolumeCfg.targetLevel,      CONFIG_ITEM_DATA_INT32, 8, CONFIG_ITEM_ACCESS_NORMAL, intelligentVolumeTargetErrorCheckCb, NULL, 0},
    {CONFIG_VSOT_INTELLIGENT_VOLUME_DETECT_SEC, (addr_t)&gIntelligentVolumeCfg.detectDurationSec, CONFIG_ITEM_DATA_INT32, 8, CONFIG_ITEM_ACCESS_NORMAL, intelligentVolumeDurationErrorCheckCb, NULL, 0},
};

STATIC configErrNo_e intelligentVolumeThresholdErrorCheckCb(const char *value)
{
    if (value && atoi(value) >= 70 && atoi(value) <= 85)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e intelligentVolumeTargetErrorCheckCb(const char *value)
{
    if (value && atoi(value) >= 5 && atoi(value) <= 9)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e intelligentVolumeDurationErrorCheckCb(const char *value)
{
    if (value && atoi(value) >= 1 && atoi(value) <= 60)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t intelligentVolumeConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t intelligentVolumeConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    (void)dataTableIndex;
    gIntelligentVolumePrevEnable = intelligentVolumeEnableGet();
    return OK;
}

STATIC status_t intelligentVolumeConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    int32_t enable = intelligentVolumeEnableGet();

    if (gIntelligentVolumePrevEnable != enable)
    {
        intelligentVolumeOnCfgEnableChanged(enable);
    }
    return OK;
}

STATIC configGroup_t intelligentVolumeConfigGroupTable[] =
{
    {
        0, FALSE,
        (configGroupModifyCb)intelligentVolumeConfigGroupModifyCb,
        (configGroupPreModifyCb)intelligentVolumeConfigGroupPreModifyCb,
        (configGroupPostModifyCb)intelligentVolumeConfigGroupPostModifyCb,
        NULL,
        NULL,
        NULL,
        NULL,
    },
};

STATIC void intelligentVolumeConfigInitByDefault(int32_t groupId)
{
    memset(&gIntelligentVolumeCfg, 0, sizeof(intelligentVolumeConfig_t));
    gIntelligentVolumeCfg.enable = 0;
    gIntelligentVolumeCfg.thresholdDb = 75;
    gIntelligentVolumeCfg.targetLevel = 8;
    gIntelligentVolumeCfg.detectDurationSec = 3;
}

STATIC addr_t intelligentVolumeConfigTableCopyCb(int32_t groupId, int32_t index)
{
    intelligentVolumeConfig_t *dataTable;

    dataTable = (intelligentVolumeConfig_t *)uMalloc(sizeof(intelligentVolumeConfig_t));
    if (dataTable)
    {
        *dataTable = gIntelligentVolumeCfg;
    }
    return (addr_t)dataTable;
}

STATIC void intelligentVolumeConfigTableDestroyCb(addr_t dataTable)
{
    if (dataTable)
    {
        uFree(dataTable);
    }
}

bool_t intelligentVolumeEnableGet(void)
{
    return gIntelligentVolumeCfg.enable;
}

int32_t intelligentVolumeThresholdDbGet(void)
{
    return gIntelligentVolumeCfg.thresholdDb;
}

int32_t intelligentVolumeTargetLevelGet(void)
{
    return gIntelligentVolumeCfg.targetLevel;
}

int32_t intelligentVolumeDetectDurationSecGet(void)
{
    return gIntelligentVolumeCfg.detectDurationSec;
}

status_t intelligentVolumeConfigModuleInit(void)
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_INTELLIGENT_VOLUME_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_INTELLIGENT_VOLUME_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_INTELLIGENT_VOLUME_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");

    registry.dataTable = (addr_t)&gIntelligentVolumeCfg;
    registry.dataTableSize = sizeof(intelligentVolumeConfig_t);
    registry.dataTableTotal = &intelligentVolumeConfGroupNum;
    registry.itemTable = intelligentVolumeConfigTable;
    registry.itemTotal = (int32_t)(sizeof(intelligentVolumeConfigTable) / sizeof(configItem_t));
    registry.groupTable = intelligentVolumeConfigGroupTable;
    registry.groupTotal = (int32_t)(sizeof(intelligentVolumeConfigGroupTable) / sizeof(configGroup_t));
    registry.initByDefault = intelligentVolumeConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = intelligentVolumeConfigTableCopyCb;
    registry.dataTableDestoryCb = intelligentVolumeConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        return ERROR;
    }
    return OK;
}

status_t intelligentVolumeConfigModuleUninit(void)
{
    return moduleConfigUnregister(CONFIG_VSOT_INTELLIGENT_VOLUME_MODULE, "");
}
