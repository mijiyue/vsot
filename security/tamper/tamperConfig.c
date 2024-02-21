/**
 * @file tamperConfig.c
 * @brief tamper模块配置相关的处理
 * @author Candy 2018-12-04
 */

#include "tamperApi.h"
#include "tamperConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "imDeviceApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct 
{
    int32_t tamperEnable;  /**< 是否启用防拆*/
    char *tamperCode;   /**< 防拆报警指令*/
    char *tamperReset;  /**< 防拆复位指令*/
    char *tamperRing;   /**< 防拆报警铃声*/
    char *tamperValue;  /**< 三维检测标准值*/
    
}vSotTamperConfig_t;


STATIC configErrNo_e tamperCodeErrorCheckCB(const char *value);

STATIC char *tamperConfigLogName = "vsot.tamper.config";

STATIC bool_t gTamperEnableChanged = FALSE;
STATIC vSotTamperConfig_t gTamperConfig;
STATIC int32_t gTamperConfDateTotalNum = 1;
STATIC configItem_t gtamperConfigTable[] = 
{
           /*name                        address                           type                    length                 level                   error check                dscp         group id  */
{CONFIG_VSOT_TAMPER_ENABLE,    (addr_t)&gTamperConfig.tamperEnable,    CONFIG_ITEM_DATA_INT32,         8,           CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,        NULL,          0},
{CONFIG_VSOT_TAMPER_ALARM,     (addr_t)&gTamperConfig.tamperCode,      CONFIG_ITEM_DATA_STRING,    TAMPER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   tamperCodeErrorCheckCB,      NULL,          0},
{CONFIG_VSOT_TAMPER_RING,      (addr_t)&gTamperConfig.tamperRing,      CONFIG_ITEM_DATA_STRING,    TAMPER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   tamperCodeErrorCheckCB,      NULL,          0},
{CONFIG_VSOT_TAMPER_RESET,     (addr_t)&gTamperConfig.tamperReset,     CONFIG_ITEM_DATA_STRING,    TAMPER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   tamperCodeErrorCheckCB,      NULL,          0},
{CONFIG_VSOT_TAMPER_VALUE,     (addr_t)&gTamperConfig.tamperValue,     CONFIG_ITEM_DATA_STRING,    TAMPER_CODE_MAX,   CONFIG_ITEM_ACCESS_NOT_EXPORT,   tamperCodeErrorCheckCB,      NULL,          0},
};

STATIC configErrNo_e tamperCodeErrorCheckCB(const char *value)
{
    if (strlen(value) >= TAMPER_CODE_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC status_t tamperConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t tamperConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (TRUE == gTamperEnableChanged)
    {
        if (gTamperConfig.tamperEnable)
        {
            /*原先是关的，现在开启，需要检查防拆状态*/
            if (IM_TAMPER_STATE_ON == imDeviceTamperStatusGet())
            {
                //imSecurityTamperStateUpdate(IM_TAMPER_STATE_UNAVAILABLE);
                //imSecurityTamperStateChangedProcess(IM_TAMPER_STATE_ON);
            }
        }
        else
        {
            /*原先是开的，现在关了，不做处理*/
            /*do nothing*/
        }
    }
    
    return OK;
}

STATIC status_t tamperConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    vSotTamperConfig_t *group = (vSotTamperConfig_t *)groupCacheAddr;

    if (NULL == group)
    {
        vSotInfo(tamperConfigLogName, "param error!\n");
        return ERROR;
    }
    
    gTamperEnableChanged = FALSE;
    if (group->tamperEnable != gTamperConfig.tamperEnable)
    {
        gTamperEnableChanged = TRUE;
    }
    
    return OK;
}


STATIC configGroup_t tamperConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)tamperConfigGroupModifyCb, 
    (configGroupPreModifyCb)tamperConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)tamperConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void tamperConfigInitByDefault(int32_t groupId)
{
    memset(&gTamperConfig, 0, sizeof(vSotTamperConfig_t));
    gTamperConfig.tamperEnable = 0;

    gTamperConfig.tamperCode = uStrGetCopy("Tamper_Alarm");
    gTamperConfig.tamperReset = uStrGetCopy("Tamper_Reset");
    gTamperConfig.tamperRing = uStrGetCopy("default");
    gTamperConfig.tamperValue = uStrGetCopy("x:0;y:0;z:0");
}

STATIC addr_t tamperConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotTamperConfig_t *dataTable;

    dataTable = (vSotTamperConfig_t *)uMalloc(sizeof(vSotTamperConfig_t));
    if (dataTable)
    {
        *dataTable = gTamperConfig;
        dataTable->tamperCode = uStrGetCopy(gTamperConfig.tamperCode);
        dataTable->tamperReset = uStrGetCopy(gTamperConfig.tamperReset);
        dataTable->tamperRing = uStrGetCopy(gTamperConfig.tamperRing);
        dataTable->tamperValue = uStrGetCopy(gTamperConfig.tamperValue);
    }

    return (addr_t)dataTable;
}

STATIC void tamperConfigTableDestroyCb(addr_t dataTable)
{
    vSotTamperConfig_t *tmp;

    tmp = (vSotTamperConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->tamperCode);
        uFree(tmp->tamperReset);
        uFree(tmp->tamperRing);
        uFree(tmp->tamperValue);
        uFree(tmp);
    }
}

status_t tamperConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_TAMPER_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_TAMPER_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_TAMPER_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gTamperConfig;
    registry.dataTableSize = sizeof(vSotTamperConfig_t);
    registry.dataTableTotal = &gTamperConfDateTotalNum;
    registry.itemTable = gtamperConfigTable;
    registry.itemTotal = sizeof(gtamperConfigTable)/sizeof(configItem_t);
    registry.groupTable = tamperConfigGroupTable;
    registry.groupTotal = sizeof(tamperConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = tamperConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = tamperConfigTableCopyCb;
    registry.dataTableDestoryCb = tamperConfigTableDestroyCb;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(tamperConfigLogName, "tamper config register error!\n");
        return ERROR;
    }
	
    return OK;
}

status_t tamperConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST);
}

/**
 * @brief 获取是否启用了防拆功能
 */
int32_t tamperConfigGetTamperEnable()
{
    return gTamperConfig.tamperEnable;
}

status_t tamperConfigGetTamperCode(char *code, int32_t codeLen)
{
    if (NULL==code || codeLen<=0)
    {
        return FALSE;
    }

    uStrSafeCopy(code, codeLen, (NULL!=gTamperConfig.tamperCode) ? gTamperConfig.tamperCode : "");

    return OK;
}

bool_t tamperConfigCheckTamperReset(char *code)
{
    if (NULL==code || 0==strlen(code))
    {
        return FALSE;
    }

    if (NULL != gTamperConfig.tamperReset || 0 == strcasecmp(gTamperConfig.tamperReset, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

char *tamperConfigGetTamperRing(char *ring, int32_t maxLen)
{
    if (ring)
    {
        uStrSafeCopy(ring, maxLen, (NULL!=gTamperConfig.tamperRing) ? gTamperConfig.tamperRing : "");
    }
    
    return gTamperConfig.tamperRing;
}

