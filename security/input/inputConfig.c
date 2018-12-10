/**
 * @file inputConfig.c
 * @brief input模块配置相关的处理
 * @author Candy 2018-12-04
 */

#include "securityApi.h"
#include "inputApi.h"
#include "inputConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "dmApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define INPUT_TRIGGER_VALUE_MAX 100
#define INPUT_TRIGGER_RING_DEFAULT  "default"

typedef struct 
{
    int32_t inputEnable;         /**< 是否启用输入口触发*/
    dmInputStatus_e inputMode;   /**< 输入口触发方式*/
    char inputAction[INPUT_TRIGGER_VALUE_MAX];   /*触发的动作，可以是NONE, sms, dsskeyN*/
    char inputRing[INPUT_TRIGGER_VALUE_MAX];     /**< 铃声名字*/
    
}vSotInputConfig_t;

/**
 * @brief input mode 配置合法性检查
 */
STATIC configErrNo_e inputModeErrorCheckCB(const char *value);
STATIC configErrNo_e inputActionErrorCheckCB(const char *value);

STATIC char *inputConfigLogName = "vsot.input.config";

STATIC vSotInputConfig_t gInputConfig[INPUT_NUMS_MAX];
STATIC int32_t gInputConfDateTotalNum = 1;
STATIC configItem_t gInputConfigTable[] = 
{
           /*name                        address                                type                       length                         level                    error check                dscp         group id  */
{CONFIG_VSOT_INPUT_ENABLE,    (addr_t)&gInputConfig[0].inputEnable,     CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_INPUT_MODE,      (addr_t)&gInputConfig[0].inputMode,       CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModeErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_INPUT_ACTION,    (addr_t)gInputConfig[0].inputAction,      CONFIG_ITEM_DATA_CHAR,     INPUT_TRIGGER_VALUE_MAX,       CONFIG_ITEM_ACCESS_NORMAL,  inputActionErrorCheckCB,         NULL,          0},
{CONFIG_VSOT_INPUT_RING,      (addr_t)gInputConfig[0].inputRing,        CONFIG_ITEM_DATA_CHAR,     INPUT_TRIGGER_VALUE_MAX,       CONFIG_ITEM_ACCESS_NORMAL,  inputActionErrorCheckCB,         NULL,          0},
};

STATIC configErrNo_e inputModeErrorCheckCB(const char *value)
{
    if ((atoi(value)>=DM_INPUT_STATE_LOW) && (atoi(value)<=DM_INPUT_STATE_HIGH))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e inputActionErrorCheckCB(const char *value)
{
    if (strlen(value) >= INPUT_TRIGGER_VALUE_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC status_t inputConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t inputConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t inputConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}


STATIC configGroup_t inputConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)inputConfigGroupModifyCb, 
    (configGroupPreModifyCb)inputConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)inputConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void inputConfigInitByDefault()
{
    int32_t i = 0;
    
    memset(&gInputConfig, 0, (INPUT_NUMS_MAX*sizeof(vSotInputConfig_t)));
    for (i=0; i<INPUT_NUMS_MAX; i++)
    {
        snprintf(gInputConfig[i].inputRing, sizeof(gInputConfig[i].inputRing), "%s", INPUT_TRIGGER_RING_DEFAULT);
    }
}

status_t inputConfigModuleInit(int32_t nums)
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    gInputConfDateTotalNum = nums;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_INPUT_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_INPUT_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_INPUT_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), CONFIG_VSOT_INPUT_PREFIX);
    
    registry.dataTable = (addr_t)&gInputConfig[0];
    registry.dataTableSize = sizeof(vSotInputConfig_t);
    registry.dataTableTotal = &gInputConfDateTotalNum;
    registry.itemTable = gInputConfigTable;
    registry.itemTotal = sizeof(gInputConfigTable)/sizeof(configItem_t);
    registry.groupTable = inputConfigGroupTable;
    registry.groupTotal = sizeof(inputConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = inputConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(inputConfigLogName, "input config register error!\n");
        return ERROR;
    }
	
    return OK;
}

status_t inputConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST);
}

int32_t inputConfigGetInputNums()
{
    return gInputConfDateTotalNum;
}

int32_t inputConfigGetInputEnable(int32_t index)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return 0;
    }
    
    return gInputConfig[index].inputEnable;
}

dmInputStatus_e inputConfigGetInputTriggerMode(int32_t index)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return 0;
    }
    
    return gInputConfig[index].inputMode;
}

bool_t inputConfigCheckInputAction(int32_t index, char *action)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return FALSE;
    }
    
    if (0 == strlen(gInputConfig[index].inputAction))
    {
        vSotDebug(inputConfigLogName, "index=[%d] not enable.", index);
        return FALSE;
    }

    if (NULL==action || 0==strlen(action))
    {
        return FALSE;
    }

    if (strstr(gInputConfig[index].inputAction, action))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

