/**
 * @file rtspConfig.c
 * @brief rtsp模块配置相关处理
 * @author ZhangLei 2024-12-11
 */

 #include "rtspConfig.h"
 #include "rtspMainApi.h"
 #include "rtspServerApi.h"
 #include "configApi.h"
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
    int32_t enableRtspAudio;
    int32_t rtspAuth;
    int32_t enableRtsp;
    char* rtspServerUser;                   /*rtsp服务器用户名*/
    char rtspServerPasswd[SERVER_PASSWD_MAX_NUM];                 /*rtsp服务器密码*/
    int32_t sessionTimeout;                /*新增：RTSP会话保活超时(秒)，0=禁用*/
}vSotRtspGlobal_t;

#define RTSP_CONFIG_DEFAULT_USER "admin"
#define RTSP_CONFIG_DEFAULT_PASSWD "admin"

STATIC configErrNo_e rtspServerUserNameErrorCheckCb(const char *value);
STATIC configErrNo_e rtspServerPasswordErrorCheckCb(const char *value);
STATIC configErrNo_e rtspServerEnableErrorCheckCb(const char *value);
STATIC configErrNo_e rtspServerSessionTimeoutErrorCheckCb(const char *value);

STATIC char *rtspConfigLogName = "vsot.rtsp.config";
STATIC vSotRtspGlobal_t gRtspGlobal;
STATIC int32_t gRtspGlobalTotalNum = 1;
STATIC configItem_t gRtspGlobalTable[] =
{
    {CONFIG_VSOT_ENABLE_RTSP_AUDIO,     (addr_t)&gRtspGlobal.enableRtspAudio,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_RTSP_AUTH,             (addr_t)&gRtspGlobal.rtspAuth,               CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_ENABLE_RTSP,           (addr_t)&gRtspGlobal.enableRtsp,             CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    rtspServerEnableErrorCheckCb,        NULL,          0},
    {CONFIG_VSOT_RTSP_SERVER_USER,      (addr_t)&gRtspGlobal.rtspServerUser,         CONFIG_ITEM_DATA_STRING,     SERVER_USER_MAX_NUM,    CONFIG_ITEM_ACCESS_NORMAL,    rtspServerUserNameErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_RTSP_SERVER_PASSWD,    (addr_t)gRtspGlobal.rtspServerPasswd,        CONFIG_ITEM_DATA_PASSWD,     SERVER_PASSWD_MAX_NUM,  CONFIG_ITEM_ACCESS_NORMAL,    rtspServerPasswordErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_RTSP_SESSION_TIMEOUT,  (addr_t)&gRtspGlobal.sessionTimeout,         CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    rtspServerSessionTimeoutErrorCheckCb, NULL,          0},
};

STATIC configErrNo_e rtspServerUserNameErrorCheckCb(const char *value)
{
    if (strlen(value) >= SERVER_USER_MAX_NUM)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    if (0 < rtspServerGetSessionSize())
    {
        return CONF_EPRE_PROC_FAILED;
    }

    return CONF_OK;
}

STATIC configErrNo_e rtspServerPasswordErrorCheckCb(const char *value)
{
    if (strlen(value) >= SERVER_PASSWD_MAX_NUM)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    if (0 < rtspServerGetSessionSize())
    {
        return CONF_EPRE_PROC_FAILED;
    }

    return CONF_OK;
}

STATIC configErrNo_e rtspServerEnableErrorCheckCb(const char * value)
{
    if (0 == atoi(value) && 0 < rtspServerGetSessionSize())
    {
        return CONF_EPRE_PROC_FAILED;
    }

    return CONF_OK;
}

STATIC configErrNo_e rtspServerSessionTimeoutErrorCheckCb(const char *value)
{
    int32_t timeout = atoi(value);
    /* 0=禁用超时；有效范围 15~600s */
    if (timeout != 0 && (timeout < 15 || timeout > 600))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    return CONF_OK;
}

STATIC status_t rtspServerConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    rtspServerUpdateUerAndPasswd(rtspServerGetUser(), rtspServerGetPasswd());
    return OK;
}

STATIC status_t rtspServerConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t rtspServerConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC configGroup_t rtspServerConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)rtspServerConfigGroupModifyCb, 
    (configGroupPreModifyCb)rtspServerConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)rtspServerConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

int32_t rtspServerEnableRtspAudio()
{
    return gRtspGlobal.enableRtspAudio;
}

int32_t rtspServerEnableRtspAuth()
{
    return gRtspGlobal.rtspAuth;
}

int32_t rtspServerEnableRtsp()
{
    return gRtspGlobal.enableRtsp;
}

const char* rtspServerGetUser()
{
    return gRtspGlobal.rtspServerUser;
}

const char* rtspServerGetPasswd()
{
    return gRtspGlobal.rtspServerPasswd;
}

int32_t rtspServerGetSessionTimeout()
{
    return gRtspGlobal.sessionTimeout;
}

STATIC void rtspConfigGlobalInitByDefault()
{
    memset(&gRtspGlobal, 0, sizeof(vSotRtspGlobal_t));
    gRtspGlobal.rtspAuth = 1;
    gRtspGlobal.enableRtspAudio = 1;
    gRtspGlobal.enableRtsp = 1;
    gRtspGlobal.rtspServerUser = uStrGetCopy(RTSP_CONFIG_DEFAULT_USER);
    uStrSafeCopy(gRtspGlobal.rtspServerPasswd, SERVER_PASSWD_MAX_NUM, RTSP_CONFIG_DEFAULT_PASSWD);
    gRtspGlobal.sessionTimeout = 60;   /*新增：默认60秒*/
}

STATIC addr_t rtspConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotRtspGlobal_t *dataTable;

    dataTable = (vSotRtspGlobal_t *)uMalloc(sizeof(vSotRtspGlobal_t));
    if (dataTable)
    {
        *dataTable = gRtspGlobal;
        dataTable->rtspServerUser = uStrGetCopy(gRtspGlobal.rtspServerUser);
        uStrSafeCopy(dataTable->rtspServerPasswd, SERVER_PASSWD_MAX_NUM, gRtspGlobal.rtspServerPasswd);
    }

    return (addr_t)dataTable;
}

STATIC void rtspConfigTableDestroyCb(addr_t dataTable)
{
    vSotRtspGlobal_t *tmp;

    tmp = (vSotRtspGlobal_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->rtspServerUser);
        uFree(tmp);
    }
}

status_t rtspConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_RTSP_SERVER_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_RTSP_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, CONFIG_MODULE_NAME_LEN_MAX, CONFIG_VSOT_RTSP_SERVER_MODULE);
    uStrSafeCopy(registry.subModuleName, CONFIG_MODULE_NAME_LEN_MAX, "");
    uStrSafeCopy(registry.prefix, CONFIG_LIST_PREFIX_LEN_MAX, "");

    registry.dataTable = (addr_t)&gRtspGlobal;
    registry.dataTableSize = sizeof(vSotRtspGlobal_t);
    registry.dataTableTotal = &gRtspGlobalTotalNum;
    registry.itemTable = gRtspGlobalTable;
    registry.itemTotal = sizeof(gRtspGlobalTable)/sizeof(configItem_t);
    registry.groupTable = rtspServerConfigGroupTable;
    registry.groupTotal = sizeof(rtspServerConfigGroupTable)/sizeof(configGroup_t);

    registry.initByDefault = rtspConfigGlobalInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = rtspConfigTableCopyCb;
    registry.dataTableDestoryCb = rtspConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(rtspConfigLogName, "rtsp global config register error!\n");
        return ERROR;
    }

    return OK;
}