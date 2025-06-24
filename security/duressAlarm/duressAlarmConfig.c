
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "coreBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct 
{
    char *duressAlarmPwd;      //胁迫报警密码
    int32_t enableSms;        //报警触发发送sms
    char *dsskeyName;        //触发dsskey
}duressAlarmConfig_t;

STATIC configErrNo_e duressAlarmPwdErrorCheckCB(const char *value);


STATIC duressAlarmConfig_t gDuressAlarmConfig;
STATIC int32_t duressAlarmConfDateTotalNum = 1;

STATIC configItem_t duressAlarmConfigTable[] =
{
           /*name                               address                                 type                  length                   level                   error check                dscp         group id  */
{CONFIG_VSOT_DURESS_ALARM_PWD,          (addr_t)&gDuressAlarmConfig.duressAlarmPwd,     CONFIG_ITEM_DATA_STRING,   FILE_NAME_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   duressAlarmPwdErrorCheckCB,    NULL,          0},
{CONFIG_VSOT_DURESS_ALARM_MESSAGE,      (addr_t)&gDuressAlarmConfig.enableSms,          CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,            NULL,          0},
{CONFIG_VSOT_DURESS_ALARM_DSSKEY,       (addr_t)&gDuressAlarmConfig.dsskeyName,         CONFIG_ITEM_DATA_STRING,   FILE_NAME_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   duressAlarmPwdErrorCheckCB,      NULL,          0},
}; 




STATIC configErrNo_e duressAlarmPwdErrorCheckCB(const char *value)
{
    if (value && strlen(value)<NAME_LEN_MAX)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}


STATIC status_t duressAlarmConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t duressAlarmConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t duressAlarmConfigGroupPostModifyCb(int32_t dataTableIndex)
{

    return OK;
}

STATIC configGroup_t duressAlarmConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)duressAlarmConfigGroupModifyCb, 
    (configGroupPreModifyCb)duressAlarmConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)duressAlarmConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void duressAlarmConfigInitByDefault(int32_t groupId)
{
    memset(&gDuressAlarmConfig, 0, sizeof(duressAlarmConfig_t));
    gDuressAlarmConfig.duressAlarmPwd = uStrGetCopy("");
    gDuressAlarmConfig.enableSms = 0;
    gDuressAlarmConfig.dsskeyName = uStrGetCopy("none");
}


bool_t *duressAlarmConfigCheckPwd(char *pwd)
{
    if (NULL==pwd || 0==strlen(pwd))
    {
        return FALSE;
    }

    if (NULL != gDuressAlarmConfig.duressAlarmPwd && 0 == strcasecmp(gDuressAlarmConfig.duressAlarmPwd, pwd))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

int32_t duressAlarmConfigEnableSmsGet()
{
    return gDuressAlarmConfig.enableSms;
}

int32_t duressAlarmConfigTriggerDsskeyIndexGet()
{
    char *ptr = NULL;

    if(NULL == gDuressAlarmConfig.dsskeyName)
    {
        return -1;
    }

    ptr = strstr(gDuressAlarmConfig.dsskeyName, "dsskey");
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



STATIC addr_t duressAlarmConfigTableCopyCb(int32_t groupId, int32_t index)
{
    duressAlarmConfig_t *dataTable;

    dataTable = (duressAlarmConfig_t *)uMalloc(sizeof(duressAlarmConfig_t));
    if (dataTable)
    {
        *dataTable = gDuressAlarmConfig;
        dataTable->duressAlarmPwd = uStrGetCopy(gDuressAlarmConfig.duressAlarmPwd);
        dataTable->dsskeyName = uStrGetCopy(gDuressAlarmConfig.dsskeyName);
    }

    return (addr_t)dataTable;
}

STATIC void duressAlarmConfigTableDestroyCb(addr_t dataTable)
{
    duressAlarmConfig_t *tmp;

    tmp = (duressAlarmConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->duressAlarmPwd);
        uFree(tmp->dsskeyName);
        uFree(tmp);
    }
}

status_t duressAlarmConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_DURESS_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_DURESS_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_DURESS_LIST);
    
    registry.dataTable = (addr_t)&gDuressAlarmConfig;
    registry.dataTableSize = sizeof(duressAlarmConfig_t);
    registry.dataTableTotal = &duressAlarmConfDateTotalNum;
    registry.itemTable = duressAlarmConfigTable;
    registry.itemTotal = sizeof(duressAlarmConfigTable)/sizeof(configItem_t);
    registry.groupTable = duressAlarmConfigGroupTable;
    registry.groupTotal = sizeof(duressAlarmConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = duressAlarmConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = duressAlarmConfigTableCopyCb;
    registry.dataTableDestoryCb = duressAlarmConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        return ERROR;
    }

    return OK;
}

status_t  duressAlarmConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_DURESS_LIST);
}

