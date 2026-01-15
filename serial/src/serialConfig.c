#include "serialConfig.h"
#include "serialApi.h"
#include "coreBaseDefs.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define SERIAL_RAUD_RATE_MIN      300  /*bps*/
#define SERIAL_RAUD_RATE_MAX      115200
#define SERIAL_RAUD_RATE_DEFAULT  9600
#define SERIAL_INTERVAL_MIN       50 /*ms*/
#define SERIAL_INTERVAL_MAX       100

STATIC configErrNo_e serialRaudRateMaxErrorCheckCB(const char *value);
STATIC configErrNo_e serialCommandIntervalMaxErrorCheckCB(const char *value);
STATIC configErrNo_e serialtypeModeMaxErrorCheckCB(const char *value);
STATIC configErrNo_e serialServerToSerialProtocolErrorCheckCB(const char *value);

STATIC char *serialConfigLogName = "vsot.serial.config";

STATIC bool_t gSerialTypeChanged;
STATIC bool_t gSerialRaudRateChanged;
STATIC bool_t gSerialIntervalChanged;
STATIC bool_t gSerialServerToSerialEnableChanged;
STATIC bool_t gSerialServerToSerialPortChanged;
STATIC bool_t gSerialServerToSerialProtocolChanged;

STATIC vSotSerialConfig_t gSerialConfig;
STATIC int32_t gSerialConfDateTotalNum = 1;
STATIC configItem_t gSerialConfigTable[] = 
{
           /*name                              address                                   type                      length                           level                      error check                    dscp         group id  */
{CONFIG_SERIAL_TYPE_MODE,      (addr_t)&gSerialConfig.type,              CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,           serialtypeModeMaxErrorCheckCB,         NULL,          0},
{CONFIG_SERIAL_BAUD_RATE,      (addr_t)&gSerialConfig.baudRate,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,           serialRaudRateMaxErrorCheckCB,         NULL,          0},    
{CONFIG_SERIAL_INTERVAL,       (addr_t)&gSerialConfig.commandSpace,      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,           serialCommandIntervalMaxErrorCheckCB,  NULL,          0},
{CONFIG_SERVER_TO_SERIAL_ENABLE, (addr_t)&gSerialConfig.serverToSerialEnable,     CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,           checkBoxErrorCheckCB,                      NULL,          0},
{CONFIG_SERVER_TO_SERIAL_PORT,   (addr_t)&gSerialConfig.serverToSerialPort,       CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_SERVER_TO_SERIAL_PROTOCOL, (addr_t)&gSerialConfig.serverToSerialProtocol, CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,           serialServerToSerialProtocolErrorCheckCB,  NULL,          0},
};
STATIC configErrNo_e serialtypeModeMaxErrorCheckCB(const char *value)
{
    if ((atoi(value)>VSOT_SERIAL_TYPE_INVILD) && (atoi(value)<VSOT_SERIAL_TYPE_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e serialRaudRateMaxErrorCheckCB(const char *value)
{
    if ((atoi(value)>=SERIAL_RAUD_RATE_MIN) && (atoi(value)<=SERIAL_RAUD_RATE_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e serialCommandIntervalMaxErrorCheckCB(const char *value)
{
    if ((atoi(value)>=SERIAL_INTERVAL_MIN) && (atoi(value)<=SERIAL_INTERVAL_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e serialServerToSerialProtocolErrorCheckCB(const char *value)
{
    if ((atoi(value)>=IM_SERIAL_SEND_BY_UDP) && (atoi(value)<IM_SERIAL_SEND_BY_HTTP))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t serialConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t serialConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex<0 || dataTableIndex>=gSerialConfDateTotalNum)
    {
        vSotInfo(serialConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (TRUE == gSerialTypeChanged || TRUE == gSerialServerToSerialEnableChanged)
    {
        imSerialModeChange(gSerialConfig.type, gSerialConfig.serverToSerialEnable);
    }

    if (TRUE == gSerialRaudRateChanged)
    {
        serialBaudRateSet(gSerialConfig.baudRate);
    }

    if (TRUE == gSerialServerToSerialPortChanged || TRUE == gSerialServerToSerialProtocolChanged)
    {
        imSerialWriteUrlChange();
    }

    // if (TRUE == gSerialIntervalChanged)
    // {

    // }

    return OK;
}

STATIC status_t serialConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    vSotSerialConfig_t *group = (vSotSerialConfig_t *)groupCacheAddr;

    if (dataTableIndex<0 || dataTableIndex>=gSerialConfDateTotalNum)
    {
        vSotInfo(serialConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (NULL == group)
    {
        vSotInfo(serialConfigLogName, "param error!\n");
        return ERROR;
    }

    gSerialTypeChanged = FALSE;
    gSerialRaudRateChanged = FALSE;
    gSerialIntervalChanged = FALSE;
    gSerialServerToSerialEnableChanged = FALSE;
    gSerialServerToSerialPortChanged = FALSE;
    gSerialServerToSerialProtocolChanged = FALSE;

    if (group->type != gSerialConfig.type)
    {
        gSerialTypeChanged = TRUE;
    }

    if (group->baudRate != gSerialConfig.baudRate)
    {
        gSerialRaudRateChanged = TRUE;
    }

    if (group->serverToSerialEnable != gSerialConfig.serverToSerialEnable)
    {
        gSerialServerToSerialEnableChanged = TRUE;
    }

    if (group->serverToSerialProtocol != gSerialConfig.serverToSerialProtocol)
    {
        gSerialServerToSerialProtocolChanged = TRUE;
    }

    if (group->serverToSerialPort != gSerialConfig.serverToSerialPort)
    {
        gSerialServerToSerialPortChanged = TRUE;
    }

    /*不关注是否改变，不处理*/
    // if (group->commandSpace != gSerialConfig.commandSpace)
    // {
    //     gSerialIntervalChanged = TRUE;
    // }

    return OK;
}


STATIC configGroup_t serialConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)serialConfigGroupModifyCb, 
    (configGroupPreModifyCb)serialConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)serialConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void serialConfigInitByDefault(int32_t groupId)
{
    memset(&gSerialConfig, 0, sizeof(vSotSerialConfig_t));
    gSerialConfig.type = VSOT_SERIAL_TYPE_DISABLE;
    gSerialConfig.baudRate = SERIAL_RAUD_RATE_DEFAULT;
    gSerialConfig.commandSpace = SERIAL_INTERVAL_MIN;
    gSerialConfig.serverToSerialProtocol = IM_SERIAL_SEND_BY_UDP;
}

STATIC addr_t serialConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotSerialConfig_t *dataTable;

    dataTable = (vSotSerialConfig_t *)uMalloc(sizeof(vSotSerialConfig_t));
    if (dataTable)
    {
        *dataTable = gSerialConfig;
    }

    return (addr_t)dataTable;
}

STATIC void serialConfigTableDestroyCb(addr_t dataTable)
{
    vSotSerialConfig_t *tmp;

    tmp = (vSotSerialConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp);
    }
}

vSotSerialType_e serialConfigTypeGet()
{
    return gSerialConfig.type;
}

int32_t serialConfigBaudRateGet()
{
    return gSerialConfig.baudRate;
}

int32_t serialConfigCommandIntervalGet()
{
    return gSerialConfig.commandSpace;
}

bool_t serialConfigServerToSerialEnableGet()
{
    return gSerialConfig.serverToSerialEnable;
}

int32_t serialConfigServerToSerialPortGet()
{
    return gSerialConfig.serverToSerialPort;
}

int32_t serialConfigServerToSerialProtocolGet()
{
    return gSerialConfig.serverToSerialProtocol;
}

status_t serialConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_SERIAL_MODE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_SERIAL_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_SERIAL_MODE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gSerialConfig;
    registry.dataTableSize = sizeof(vSotSerialConfig_t);
    registry.dataTableTotal = &gSerialConfDateTotalNum;
    registry.itemTable = gSerialConfigTable;
    registry.itemTotal = sizeof(gSerialConfigTable)/sizeof(configItem_t);
    registry.groupTable = serialConfigGroupTable;
    registry.groupTotal = sizeof(serialConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = serialConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = serialConfigTableCopyCb;
    registry.dataTableDestoryCb = serialConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(serialConfigLogName, "serial config register error!\n");
        return ERROR;
    }

    return OK;
}

status_t serialConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_SERIAL_MODE, "");
}