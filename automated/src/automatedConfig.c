#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "automatedApi.h"
#include "automatedConfig.h"
#include "coreBaseTypes.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

static char* automatedConfigLogName = "automatedConfig";

typedef struct
{
    int32_t enable;
}vSotAutomatedConfig_t;

STATIC bool_t gAutomatedChanged = FALSE;

STATIC vSotAutomatedConfig_t gAutomatedConfig;
STATIC int32_t gAutomatedConfDateTotalNum = 1;
STATIC configItem_t gAutomatedConfigTable[] = 
{
        /*name                              address                                   type                      length                           level                      error check                    dscp         group id  */
{CONFIG_AUTOMATED_ENABLE,      (addr_t)&gAutomatedConfig.enable,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,                  NULL,                       NULL,          0},
};

STATIC status_t automatedConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    /* 自动化测试配置组修改前回调函数 */
    return OK;
}

STATIC status_t automatedConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    /* 自动化测试配置组修改后回调函数， */
    if (dataTableIndex<0 || dataTableIndex>=gAutomatedConfDateTotalNum)
    {
        vSotInfo(automatedConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (TRUE == gAutomatedChanged)
    {
        if (gAutomatedConfig.enable)
        {
            /* 自动化测试功能开启 */
            automatedEnable();
        }
        else
        {
            /* 自动化测试功能关闭 */
            automatedDisable();
        }
    }

    return OK;
}

STATIC status_t automatedConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    /* 自动化测试配置组修改回调函数 */
    vSotAutomatedConfig_t *group = (vSotAutomatedConfig_t *)groupCacheAddr;

    if (dataTableIndex<0 || dataTableIndex>=gAutomatedConfDateTotalNum)
    {
        vSotInfo(automatedConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }
    
    gAutomatedChanged = FALSE;
    if (gAutomatedConfig.enable != group->enable)
    {
        gAutomatedChanged = TRUE;
    }

    return OK;
}


STATIC configGroup_t automatedConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)automatedConfigGroupModifyCb, 
    (configGroupPreModifyCb)automatedConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)automatedConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void automatedConfigInitByDefault(int32_t groupId)
{
    memset(&gAutomatedConfig, 0, sizeof(vSotAutomatedConfig_t));
    gAutomatedConfig.enable = 0; /* 默认禁用自动化测试功能 */

}

STATIC addr_t automatedConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotAutomatedConfig_t *dataTable;

    dataTable = (vSotAutomatedConfig_t *)uMalloc(sizeof(vSotAutomatedConfig_t));
    if (dataTable)
    {
        *dataTable = gAutomatedConfig;
    }

    return (addr_t)dataTable;
}

STATIC void automatedConfigTableDestroyCb(addr_t dataTable)
{
    vSotAutomatedConfig_t *tmp;

    tmp = (vSotAutomatedConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp);
    }
}

status_t automatedConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_AUTOMATED_MODE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_AUTOMATED_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_AUTOMATED_MODE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gAutomatedConfig;
    registry.dataTableSize = sizeof(vSotAutomatedConfig_t);
    registry.dataTableTotal = &gAutomatedConfDateTotalNum;
    registry.itemTable = gAutomatedConfigTable;
    registry.itemTotal = sizeof(gAutomatedConfigTable)/sizeof(configItem_t);
    registry.groupTable = automatedConfigGroupTable;
    registry.groupTotal = sizeof(automatedConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = automatedConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = automatedConfigTableCopyCb;
    registry.dataTableDestoryCb = automatedConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(automatedConfigLogName, "automated config register error!\n");
        return ERROR;
    }

    return OK;
}

status_t automatedConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_AUTOMATED_MODE, "");
}


int32_t automatedConfigEnableGet()
{
    return gAutomatedConfig.enable;
}