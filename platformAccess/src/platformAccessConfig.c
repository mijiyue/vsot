/**
 * @file platformAccessConfig.c
 * @brief platformAccess模块配置相关处理
 * @author lyx 2022-08-25
 */

#include "platformAccessConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "uMem.h"
#include "logApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>


STATIC callBackFunction gCallBackFunc;
STATIC configErrNo_e platformAccessConfigUrlErrorCheckCb(const char *url);

STATIC char *platformAccessConfigLogName = "i10v.platformAccess.config";
STATIC bool_t gPlatformAccessEnableChanged = FALSE;
STATIC platformAccessConfig_t gPlatformConfig;
STATIC int32_t gPlatformAccessConfDateTotalNum = 1;
STATIC configItem_t gPlatformAccessConfigTable[] =
{
    /*name                                       address                                                 type                   length                         level              error check      dscp      group id  */
    {CONFIG_WEBSOCKET_ENABLE,               (addr_t)&gPlatformConfig.platformEnable,           CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_ONLY_IMPORT,      NULL,          NULL,          0},
    {CONFIG_WEBSOCKET_ADDRESS,              (addr_t)&gPlatformConfig.platformAddress,          CONFIG_ITEM_DATA_STRING,    SERVER_ADDR_MAX_LEN,    CONFIG_ITEM_ACCESS_ONLY_IMPORT,      NULL,          NULL,          0},
    {CONFIG_WEBSOCKET_HEARTBEAT_INTERVAL,   (addr_t)&gPlatformConfig.heartbeatInterval,        CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_ONLY_IMPORT,      NULL,          NULL,          0},
    {CONFIG_MQTT_ENABLE,                    (addr_t)&gPlatformConfig.platformEnable,           CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_ONLY_IMPORT,      NULL,          NULL,          0},
    {CONFIG_MQTT_SERVER_ADDRESS,            (addr_t)&gPlatformConfig.platformAddress,          CONFIG_ITEM_DATA_STRING,    SERVER_ADDR_MAX_LEN,    CONFIG_ITEM_ACCESS_ONLY_IMPORT,      NULL,          NULL,          0},

    {CONFIG_ENABLE_PLATFORM,                (addr_t)&gPlatformConfig.platformEnable,           CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},
    {CONFIG_WEBSOCKET_TYPE,                 (addr_t)&gPlatformConfig.websocketType,            CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},
    {CONFIG_PLATFORM_TYPE,                  (addr_t)&gPlatformConfig.platformType,             CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},
    {CONFIG_PLATFORM_ADDRESS,               (addr_t)&gPlatformConfig.platformAddress,          CONFIG_ITEM_DATA_STRING,    SERVER_ADDR_MAX_LEN,    CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},
    {CONFIG_HEARTBEAT_INTERVAL,             (addr_t)&gPlatformConfig.heartbeatInterval,        CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},
    {CONFIG_PLATFORM_REGISTER_ADDRESS,      (addr_t)&gPlatformConfig.platformRegisterAddress,  CONFIG_ITEM_DATA_STRING,    SERVER_ADDR_MAX_LEN,    CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},
    {CONFIG_REPORT_FACE_PICTURE,            (addr_t)&gPlatformConfig.reportFacePicture,        CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},
    {CONFIG_REPORT_ACCESS_LOG_PICTURE,      (addr_t)&gPlatformConfig.reportAccessLogPicture,   CONFIG_ITEM_DATA_INT32,          8,                 CONFIG_ITEM_ACCESS_NORMAL,      NULL,          NULL,          0},

};

#define PLATFORM_ACCESS_CONFIG_ITEM_NUM (sizeof(gPlatformAccessConfigTable)/sizeof(configItem_t))

int platformAccessEnableGet()
{
    return gPlatformConfig.platformEnable;
}

int platformAccessTypeGet()
{
    return gPlatformConfig.platformType;
}

STATIC configErrNo_e platformAccessConfigUrlErrorCheckCb(const char *url)
{
    return CONF_OK;
}

STATIC status_t platformAccessConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t platformAccessConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (TRUE == gPlatformAccessEnableChanged)
    {
        if(gCallBackFunc == NULL)
        {
            return ERROR;
        }
        else
        {
            gCallBackFunc(gPlatformConfig.platformEnable,gPlatformConfig.platformType);
        }
    }
    return OK;
}

STATIC status_t platformAccessConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    platformAccessConfig_t *group = (platformAccessConfig_t *)groupCacheAddr;

    if (NULL == group)
    {
        logInfo(platformAccessConfigLogName, "param error!\n");
        return ERROR;
    }
    
    gPlatformAccessEnableChanged = FALSE;
    if (group->platformEnable != gPlatformConfig.platformEnable || strcmp(group->platformAddress, gPlatformConfig.platformAddress)
    || group->platformType != gPlatformConfig.platformType)
    {
        gPlatformAccessEnableChanged = TRUE;
    }
    
    return OK;
}


STATIC configGroup_t platformAccessConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)platformAccessConfigGroupModifyCb, 
    (configGroupPreModifyCb)platformAccessConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)platformAccessConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void platformAccessConfigGlobalInitByDefault(int32_t groupId)
{
    memset(&gPlatformConfig, 0, sizeof(platformAccessConfig_t));
    gPlatformConfig.platformEnable = 0;
    gPlatformConfig.websocketType = 0;
    gPlatformConfig.heartbeatInterval = 60;
    gPlatformConfig.platformType = 1;
    gPlatformConfig.reportFacePicture = 1;
    gPlatformConfig.reportAccessLogPicture = 3;

    gPlatformConfig.platformAddress = uStrGetCopy("");
}

STATIC addr_t platformAccessConfigTableCopyCb(int32_t groupId, int32_t index)
{
    platformAccessConfig_t *dataTable;

    dataTable = (platformAccessConfig_t *)uMalloc(sizeof(platformAccessConfig_t));
    if (dataTable)
    {
        *dataTable = gPlatformConfig;
        dataTable->platformAddress = uStrGetCopy(gPlatformConfig.platformAddress);
        dataTable->platformRegisterAddress = uStrGetCopy(gPlatformConfig.platformRegisterAddress);
    }

    return (addr_t)dataTable;
}

STATIC void platformAccessConfigTableDestroyCb(addr_t dataTable)
{
    platformAccessConfig_t *tmp;

    tmp = (platformAccessConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->platformAddress);
        uFree(tmp->platformRegisterAddress);
        uFree(tmp);
    }
}

status_t platformAccessConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_PLATFORM_ACCESS_TABLE_HEAD);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_PLATFORM_ACCESS_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_PLATFORM_ACCESS_TABLE_HEAD);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.subModuleName), "");
    
    registry.dataTable = (addr_t)&gPlatformConfig;
    registry.dataTableSize = sizeof(platformAccessConfig_t);
    registry.dataTableTotal = &gPlatformAccessConfDateTotalNum;
    registry.itemTable = gPlatformAccessConfigTable;
    registry.itemTotal = PLATFORM_ACCESS_CONFIG_ITEM_NUM;
    registry.groupTable = platformAccessConfigGroupTable;
    registry.groupTotal = sizeof(platformAccessConfigGroupTable)/sizeof(configGroup_t);
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.initByDefault = platformAccessConfigGlobalInitByDefault;
    registry.dataTableCopyCb = platformAccessConfigTableCopyCb;
    registry.dataTableDestoryCb = platformAccessConfigTableDestroyCb;
    
    if (OK != moduleConfigRegister(&registry))
    {
        logInfo(platformAccessConfigLogName, "platformAccess config register error!\n");
        return ERROR;
    }

    logInfo(platformAccessConfigLogName, "platformAccess config register success!\n");
    
    return OK;
}

status_t platformAccessConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_PLATFORM_ACCESS_TABLE_HEAD, "");
}

status_t platformAccessConfigChangeCb(callBackFunction func)
{
    if(func == NULL)
    {
        return ERROR;
    }
    gCallBackFunc = func;
    return OK;
}
