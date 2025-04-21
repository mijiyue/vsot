/**
 * @file onvifConfig.c
 * @brief onvif模块配置相关处理
 * @author ZhangLei 2024-12-11
 */

#include "onvifConfig.h"
#include "configApi.h"
#include "rtspServerApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "ulist.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct 
{
    int32_t enableOnvif;
    int32_t onvifAuth;
    int32_t enableOnvifRotaion;               /*onvif视频分辨率旋转*/
    int32_t enableOnvifSetTime;               /*onvif时区设置*/
    char* onvifServerUser;                   /*onvif服务器用户名*/  
    char onvifServerPasswd[SERVER_PASSWD_MAX_NUM];                 /*onvif服务器密码*/
}vSotOnvifGlobal_t;

#define ONVIF_CONFIG_VIDEO_PARAMETER_MIN 0
#define ONVIF_CONFIG_HIDDEN_OPTIONS_MAX 1

#define ONVIF_CONFIG_DEFAULT_USER "admin"
#define ONVIF_CONFIG_DEFAULT_PASSWD "admin"

STATIC configErrNo_e onvifUserNameErrorCheckCb(const char *value);
STATIC configErrNo_e onvifPasswordErrorCheckCb(const char *value);
STATIC configErrNo_e onvifSetTimeErrorCheckCb(const char *value);

STATIC char *onvifConfigLogName = "vsot.onvif.config";
STATIC vSotOnvifGlobal_t gOnvifGlobal;
STATIC int32_t gOnvifGlobalTotalNum = 1;
STATIC configItem_t gOnvifGlobalTable[] =
{
    {CONFIG_VSOT_ENABLE_ONVIF,              (addr_t)&gOnvifGlobal.enableOnvif,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_ENABLE_ONVIF_ROTAION,      (addr_t)&gOnvifGlobal.enableOnvifRotaion, CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_ENABLE_ONVIF_AUTH,         (addr_t)&gOnvifGlobal.onvifAuth,          CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_ENABLE_ONVIF_SET_TIME,     (addr_t)&gOnvifGlobal.enableOnvifSetTime, CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    onvifSetTimeErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_ONVIF_SERVER_USER,         (addr_t)&gOnvifGlobal.onvifServerUser,    CONFIG_ITEM_DATA_STRING,    SERVER_USER_MAX_NUM,     CONFIG_ITEM_ACCESS_NORMAL,    onvifUserNameErrorCheckCb,           NULL,          0},
    {CONFIG_VSOT_ONVIF_SERVER_PASSWD,       (addr_t)gOnvifGlobal.onvifServerPasswd,   CONFIG_ITEM_DATA_PASSWD,    SERVER_PASSWD_MAX_NUM,   CONFIG_ITEM_ACCESS_NORMAL,    onvifPasswordErrorCheckCb,           NULL,          0},
};

STATIC configErrNo_e onvifUserNameErrorCheckCb(const char *value)
{
    if (strlen(value) >= SERVER_USER_MAX_NUM)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e onvifPasswordErrorCheckCb(const char *value)
{
    if (strlen(value) >= SERVER_PASSWD_MAX_NUM)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC status_t onvifConfigGlobalGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    /*do nothing*/
    return OK;
}

STATIC status_t onvifConfigGlobalGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}


STATIC status_t onvifConfigGlobalGroupPostModifyCb(int32_t dataTableIndex)
{
    if (gOnvifGlobal.enableOnvif)
    {
        onvifServerRestart();
    }
    else
    {
        onvifServerStop();
    }

    return OK;
    
}

int32_t imOnvifEnableOnvif()
{
    return gOnvifGlobal.enableOnvif;
}

int32_t imOnvifEnableOnvifAuth()
{
    return gOnvifGlobal.onvifAuth;
}

int32_t imOnvifEnableOnvifRotaion()
{
    return gOnvifGlobal.enableOnvifRotaion;
}

int32_t imOnvifEnableOnvifSetTime()
{
    return gOnvifGlobal.enableOnvifSetTime;
}

const char *imOnvifServerUser()
{
    return gOnvifGlobal.onvifServerUser;
}

const char *imOnvifServerPasswd()
{
    return gOnvifGlobal.onvifServerPasswd;
}

STATIC configGroup_t onvifConfigGlobalGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)onvifConfigGlobalGroupModifyCb, 
    (configGroupPreModifyCb)onvifConfigGlobalGroupPreModifyCb, 
    (configGroupPostModifyCb)onvifConfigGlobalGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC configErrNo_e onvifSetTimeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(onvifConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=ONVIF_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=ONVIF_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}


STATIC void onvifConfigGlobalInitByDefault()
{
    memset(&gOnvifGlobal, 0, sizeof(vSotOnvifGlobal_t));
    gOnvifGlobal.onvifAuth = 1;
    gOnvifGlobal.enableOnvif = 1;
    gOnvifGlobal.enableOnvifRotaion = 0;
    gOnvifGlobal.enableOnvifSetTime = 0;
    gOnvifGlobal.onvifServerUser = uStrGetCopy(ONVIF_CONFIG_DEFAULT_USER);
    uStrSafeCopy(gOnvifGlobal.onvifServerPasswd, SERVER_PASSWD_MAX_NUM, ONVIF_CONFIG_DEFAULT_PASSWD);
}

STATIC addr_t onvifConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotOnvifGlobal_t *dataTable;

    dataTable = (vSotOnvifGlobal_t *)uMalloc(sizeof(vSotOnvifGlobal_t));
    if (dataTable)
    {
        *dataTable = gOnvifGlobal;
        dataTable->onvifServerUser = uStrGetCopy(gOnvifGlobal.onvifServerUser);
        uStrSafeCopy(dataTable->onvifServerPasswd, SERVER_PASSWD_MAX_NUM, gOnvifGlobal.onvifServerPasswd);
    }

    return (addr_t)dataTable;
}

STATIC void onvifConfigTableDestroyCb(addr_t dataTable)
{
    vSotOnvifGlobal_t *tmp;

    tmp = (vSotOnvifGlobal_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->onvifServerUser);
        uFree(tmp);
    }
}

status_t onvifConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_ONVIF_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_ONVIF_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_ONVIF_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    registry.dataTable = (addr_t)&gOnvifGlobal;
    registry.dataTableSize = sizeof(vSotOnvifGlobal_t);
    registry.dataTableTotal = &gOnvifGlobalTotalNum;
    registry.itemTable = gOnvifGlobalTable;
    registry.itemTotal = sizeof(gOnvifGlobalTable)/sizeof(configItem_t);
    registry.groupTable = onvifConfigGlobalGroupTable;
    registry.groupTotal = sizeof(onvifConfigGlobalGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = onvifConfigGlobalInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = onvifConfigTableCopyCb;
    registry.dataTableDestoryCb = onvifConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(onvifConfigLogName, "onvif global config register error!\n");
    }
}

status_t onvifConfigModuleUninit()
{
    moduleConfigUnregister(CONFIG_VSOT_ONVIF_MODULE, "");
    return OK;
}