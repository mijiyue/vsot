/**
 * @file rtspConfig.c
 * @brief rtsp模块配置相关处理
 * @author ZhangLei 2024-12-11
 */

 #include "rtspConfig.h"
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

}vSotRtspGlobal_t;


STATIC char *rtspConfigLogName = "vsot.rtsp.config";
STATIC vSotRtspGlobal_t gRtspGlobal;
STATIC int32_t gRtspGlobalTotalNum = 1;
STATIC configItem_t gRtspGlobalTable[] =
{
    {CONFIG_VSOT_ENABLE_RTSP_AUDIO,     (addr_t)&gRtspGlobal.enableRtspAudio,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_RTSP_AUTH,             (addr_t)&gRtspGlobal.rtspAuth,          CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
};


int32_t rtspServerEnableRtspAudio()
{
    return gRtspGlobal.enableRtspAudio;
}

int32_t rtspServerEnableRtspAuth()
{
    return gRtspGlobal.rtspAuth;
}

STATIC void rtspConfigGlobalInitByDefault()
{
    memset(&gRtspGlobal, 0, sizeof(vSotRtspGlobal_t));
    gRtspGlobal.rtspAuth = 1;
    gRtspGlobal.enableRtspAudio = 1;
}

STATIC addr_t rtspConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotRtspGlobal_t *dataTable;

    dataTable = (vSotRtspGlobal_t *)uMalloc(sizeof(vSotRtspGlobal_t));
    if (dataTable)
    {
        *dataTable = gRtspGlobal;
    }

    return (addr_t)dataTable;
}

STATIC void rtspConfigTableDestroyCb(addr_t dataTable)
{
    vSotRtspGlobal_t *tmp;

    tmp = (vSotRtspGlobal_t *)dataTable;
    if (NULL != tmp)
    {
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
    registry.groupTable = NULL;
    registry.groupTotal = 0;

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