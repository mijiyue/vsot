/**
 * @file networkGroupConfig.c
 * @brief 两线产品 PLC 网络分组配置
 */

#ifdef __NETWORK_GROUP_SUPPORT__

#include "networkGroupConfig.h"
#include "networkGroupApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "uMem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NETWORK_GROUP_CONFIG_GROUP_ID 0

typedef struct
{
    char groupKey[NETWORK_GROUP_KEY_LEN];
} networkGroupConfigFields_t;

STATIC char *gNetworkGroupConfigLogName = "vsot.networkGroup.config";

STATIC networkGroupConfigFields_t gNetworkGroupFieldValues = {0};
STATIC int32_t gNetworkGroupDataTableTotal = 1;
STATIC networkGroupPlcApplyCb gNetworkGroupPlcApplyCb = NULL;

STATIC configErrNo_e networkGroupConfigGroupKeyCheckCb(const char *value);
STATIC int32_t networkGroupConfigNormalizeKeyInput(const char *raw, char *out, size_t outLen);
STATIC status_t networkGroupConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr,
                                                   addr_t result);
STATIC status_t networkGroupConfigGroupPreModifyCb(int32_t dataTableIndex);
STATIC status_t networkGroupConfigGroupPostModifyCb(int32_t dataTableIndex);
STATIC void networkGroupConfigInitByDefault(int32_t groupId);
STATIC void networkGroupApplyStoredGroupKeyToPlc(void);

STATIC configItem_t gNetworkGroupCfgItems[] =
{
    {
        .name       = CONFIG_NETWORK_GROUP_KEY_ITEM,
        .dataAddr   = (addr_t)(&gNetworkGroupFieldValues.groupKey),
        .dataType   = CONFIG_ITEM_DATA_CHAR,
        .dataLenMax = sizeof(gNetworkGroupFieldValues.groupKey),
        .level      = CONFIG_ITEM_ACCESS_NORMAL,
        .errorCb    = networkGroupConfigGroupKeyCheckCb,
        .dscp       = NULL,
        .groupId    = NETWORK_GROUP_CONFIG_GROUP_ID
    },
};

STATIC configGroup_t gNetworkGroupConfigGroupTable[] =
{
    {
        NETWORK_GROUP_CONFIG_GROUP_ID,
        FALSE,
        (configGroupModifyCb)networkGroupConfigGroupModifyCb,
        (configGroupPreModifyCb)networkGroupConfigGroupPreModifyCb,
        (configGroupPostModifyCb)networkGroupConfigGroupPostModifyCb,
        NULL,
        NULL,
        NULL,
        NULL,
    },
};

void networkGroupPlcApplyCbRegister(networkGroupPlcApplyCb cb)
{
    gNetworkGroupPlcApplyCb = cb;
}

STATIC configErrNo_e networkGroupConfigGroupKeyCheckCb(const char *value)
{
    char normalized[NETWORK_GROUP_KEY_LEN] = {0};

    if (networkGroupConfigNormalizeKeyInput(value, normalized, sizeof(normalized)) != 0)
    {
        return CONF_EVAL_ILLEGAL;
    }
    return CONF_OK;
}

STATIC void networkGroupApplyStoredGroupKeyToPlc(void)
{
    const char *effectiveKey = gNetworkGroupFieldValues.groupKey;

    if (effectiveKey[0] == '\0')
    {
        effectiveKey = NETWORK_GROUP_KEY_DEFAULT;
    }

    if (gNetworkGroupPlcApplyCb == NULL)
    {
        vSotWarn(gNetworkGroupConfigLogName, "PLC apply cb not registered, skip");
        return;
    }

    if (gNetworkGroupPlcApplyCb(effectiveKey) != OK)
    {
        vSotWarn(gNetworkGroupConfigLogName, "xapp PLC apply network group key failed");
    }
}

STATIC status_t networkGroupConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr,
                                                   addr_t result)
{
    (void)dataTableIndex;
    (void)groupCacheAddr;
    (void)result;
    return OK;
}

STATIC status_t networkGroupConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    char normalized[NETWORK_GROUP_KEY_LEN] = {0};

    (void)dataTableIndex;

    if (networkGroupConfigNormalizeKeyInput(gNetworkGroupFieldValues.groupKey,
                                            normalized, sizeof(normalized)) != 0)
    {
        return ERROR;
    }

    uStrSafeCopy(gNetworkGroupFieldValues.groupKey,
                 sizeof(gNetworkGroupFieldValues.groupKey), normalized);
    return OK;
}

STATIC status_t networkGroupConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    (void)dataTableIndex;
    networkGroupApplyStoredGroupKeyToPlc();
    return OK;
}

STATIC void networkGroupConfigInitByDefault(int32_t groupId)
{
    networkGroupConfigFields_t *fields = &gNetworkGroupFieldValues;

    (void)groupId;

    memset(fields, 0, sizeof(*fields));
    snprintf(fields->groupKey, sizeof(fields->groupKey), "%s",
             NETWORK_GROUP_KEY_DEFAULT);
}

STATIC addr_t networkGroupConfigTableCopyCb(int32_t groupId, int32_t index)
{
    networkGroupConfigFields_t *dataTable = NULL;

    (void)groupId;
    (void)index;

    dataTable = (networkGroupConfigFields_t *)uMalloc(sizeof(networkGroupConfigFields_t));
    if (dataTable)
    {
        *dataTable = gNetworkGroupFieldValues;
    }
    return (addr_t)dataTable;
}

STATIC void networkGroupConfigTableDestroyCb(addr_t dataTable)
{
    if (dataTable)
    {
        uFree(dataTable);
    }
}

STATIC int32_t networkGroupConfigNormalizeKeyInput(const char *raw, char *out, size_t outLen)
{
    const char *trimStart = NULL;
    const char *trimEnd = NULL;
    size_t keyLen = 0;

    if (out == NULL || outLen < NETWORK_GROUP_KEY_LEN)
    {
        return -1;
    }
    out[0] = '\0';

    if (raw == NULL)
    {
        (void)snprintf(out, outLen, "%s", NETWORK_GROUP_KEY_DEFAULT);
        return 0;
    }

    for (trimStart = raw;
         *trimStart != '\0' && (*trimStart == ' ' || *trimStart == '\t' || *trimStart == '\r' || *trimStart == '\n');
         trimStart++)
    {
    }

    if (*trimStart == '\0')
    {
        (void)snprintf(out, outLen, "%s", NETWORK_GROUP_KEY_DEFAULT);
        return 0;
    }

    trimEnd = trimStart + strlen(trimStart);
    while (trimEnd > trimStart
           && (trimEnd[-1] == ' ' || trimEnd[-1] == '\t' || trimEnd[-1] == '\r' || trimEnd[-1] == '\n'))
    {
        trimEnd--;
    }

    keyLen = (size_t)(trimEnd - trimStart);
    if (keyLen > NETWORK_GROUP_KEY_MAX_LEN || keyLen >= outLen)
    {
        return -1;
    }

    memcpy(out, trimStart, keyLen);
    out[keyLen] = '\0';
    return 0;
}

status_t networkGroupConfigModuleInit(void)
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;
    status_t registerStatus = ERROR;

    memset(&registry, 0, sizeof(registry));
    memset(&moduleAlias, 0, sizeof(moduleAlias));

    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_NETWORK_GROUP_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_NETWORK_GROUP_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_NETWORK_GROUP_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");

    registry.dataTable = (addr_t)&gNetworkGroupFieldValues;
    registry.dataTableSize = (int32_t)sizeof(networkGroupConfigFields_t);
    registry.dataTableTotal = &gNetworkGroupDataTableTotal;
    registry.itemTable = gNetworkGroupCfgItems;
    registry.itemTotal = (int32_t)(sizeof(gNetworkGroupCfgItems) / sizeof(gNetworkGroupCfgItems[0]));
    registry.groupTable = gNetworkGroupConfigGroupTable;
    registry.groupTotal = (int32_t)(sizeof(gNetworkGroupConfigGroupTable) / sizeof(configGroup_t));
    registry.initByDefault = networkGroupConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = networkGroupConfigTableCopyCb;
    registry.dataTableDestoryCb = networkGroupConfigTableDestroyCb;

    registerStatus = moduleConfigRegister(&registry);
    vSotInfo(gNetworkGroupConfigLogName, "Registered network group key config %s.",
             registerStatus == OK ? "successful" : "failed");
    if (registerStatus == OK)
    {
        if (gNetworkGroupFieldValues.groupKey[0] == '\0')
        {
            snprintf(gNetworkGroupFieldValues.groupKey,
                     sizeof(gNetworkGroupFieldValues.groupKey), "%s",
                     NETWORK_GROUP_KEY_DEFAULT);
        }
        networkGroupApplyStoredGroupKeyToPlc();
    }

    return registerStatus;
}

status_t networkGroupConfigModuleUninit(void)
{
    gNetworkGroupPlcApplyCb = NULL;
    return moduleConfigUnregister(CONFIG_NETWORK_GROUP_MODULE, "");
}

#endif /* __NETWORK_GROUP_SUPPORT__ */
