/**
 * @file imHttpApiConfig.c
 * @brief imHttpApi模块配置相关处理
 * @author zhanglei 2022-11-8
 */

#include "imHttpApiConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC configErrNo_e imHttpApiConfigUrlErrorCheckCb(const char *url);
STATIC addr_t imHttpApiConfigTableCopy(int32_t index);
STATIC void imHttpApiConfigTableDestroy(addr_t dataTable);

STATIC char *imHttpApiConfigLogName = "vsot.imHttpApi.config";
STATIC imHttpApiConfig_t gImHttpApiConfig;
STATIC int32_t gImHttpApiConfDateTotalNum = 1;

STATIC configItem_t gImHttpApiConfigTable[] =
{
    /*name                                   address                                        type                       length                         level                    error check                dscp         group id  */
    {CONFIG_VOST_HTTPAPI_USERNAME,        (addr_t)&gImHttpApiConfig.userName,        CONFIG_ITEM_DATA_STRING,            10,            CONFIG_ITEM_ACCESS_NORMAL,   imHttpApiConfigUrlErrorCheckCb,      NULL,          0},
    {CONFIG_VOST_HTTPAPI_PASSWORD,        (addr_t)&gImHttpApiConfig.passWord,        CONFIG_ITEM_DATA_STRING,            10,            CONFIG_ITEM_ACCESS_NORMAL,   imHttpApiConfigUrlErrorCheckCb,      NULL,          0},
};
#define IM_HTTPAPI_CONFIG_ITEM_NUM (sizeof(gImHttpApiConfigTable)/sizeof(configItem_t))

STATIC configErrNo_e imHttpApiConfigUrlErrorCheckCb(const char *url)
{
    return CONF_OK;
}

status_t imHttpApiConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

	gImHttpApiConfig.userName = uStrGetCopy("admin");
	gImHttpApiConfig.passWord = uStrGetCopy("admin");
    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_HTTPAPI_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_HTTPAPI_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_PFM_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_HTTPAPI_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gImHttpApiConfig;
    registry.dataTableSize = sizeof(imHttpApiConfig_t);
    registry.dataTableTotal = &gImHttpApiConfDateTotalNum;
    registry.itemTable = gImHttpApiConfigTable;
    registry.itemTotal = IM_HTTPAPI_CONFIG_ITEM_NUM;
    registry.groupTable = NULL;
    registry.groupTotal = 0;

    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = imHttpApiConfigTableCopy;
    registry.dataTableDestoryCb = imHttpApiConfigTableDestroy;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(imHttpApiConfigLogName, "imHttpApi config register error!\n");
        return ERROR;
    }
    
    return OK;
}

status_t imHttpApiConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_PFM_MODULE, CONFIG_VSOT_HTTPAPI_LIST);
}

STATIC addr_t imHttpApiConfigTableCopy(int32_t index)
{
    imHttpApiConfig_t *dataTable = NULL;

    dataTable = (imHttpApiConfig_t *)uMalloc(sizeof(imHttpApiConfig_t));
    if (NULL == dataTable)
    {
        return NULL;
    }

    dataTable->userName  = uStrGetCopy(gImHttpApiConfig.userName);
    dataTable->passWord  = uStrGetCopy(gImHttpApiConfig.passWord);
    return (addr_t)dataTable;    
}

STATIC void imHttpApiConfigTableDestroy(addr_t dataTable)
{
    int32_t index = 0;
    imHttpApiConfig_t *tmp = NULL;

    tmp = (imHttpApiConfig_t *)dataTable;

    if (NULL != tmp)
    {        
        uFree(tmp->userName);
        uFree(tmp->passWord);
        uFree(tmp);
    }
}

