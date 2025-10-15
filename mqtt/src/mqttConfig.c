/**
 * @file mqttConfig.c
 *
 * @brief mqtt 模块配置相关接口
 *
 * @author ying.chen 2023-3-13
 */
#include "mqttConfig.h"
#include "mqttApi.h"
#include "mqttMain.h"
#include "logApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "uString.h"
#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "configItemDefine.h"
#include "vSotConfigItem.h"

STATIC char *mqttConfigLogName = "mqtt.config";

STATIC bool_t gMqttEnableConfigChange = FALSE;
STATIC bool_t gMqttPwdConfigChange = FALSE;
STATIC int32_t gMqttConfigTableTotal = 1;
STATIC mqttConfig_t gMqttConfig;
STATIC configItem_t gMqttConfigTable[] =
{
                /*name                             address                                type                   length                             flag*/
    {CONFIG_MQTT_ENABLE,              (addr_t)&gMqttConfig.enable,                CONFIG_ITEM_DATA_INT32,           8,                          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_MQTT_TYPE,                (addr_t)&gMqttConfig.type,                  CONFIG_ITEM_DATA_INT32,           8,                          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_MQTT_SERVER,              (addr_t)gMqttConfig.server,                 CONFIG_ITEM_DATA_CHAR,            URL_LEN_MAX,                CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_MQTT_PORT,                (addr_t)&gMqttConfig.port,                  CONFIG_ITEM_DATA_INT32,           8,                          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_MQTT_USER,                (addr_t)gMqttConfig.user,                   CONFIG_ITEM_DATA_CHAR,            USERNAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_MQTT_PWD,                 (addr_t)gMqttConfig.password,               CONFIG_ITEM_DATA_CHAR,            PASSWORD_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_MQTT_INTERVAL,            (addr_t)&gMqttConfig.interval,              CONFIG_ITEM_DATA_INT32,           8,                          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_MQTT_ALARM_RING,          (addr_t)gMqttConfig.alarmRing,              CONFIG_ITEM_DATA_CHAR,            FILE_NAME_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          1},
    {CONFIG_MQTT_LOGS_ENABLE,         (addr_t)&gMqttConfig.logsEnable,            CONFIG_ITEM_DATA_INT32,           8,                          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          1},
    {CONFIG_MQTT_BOOTSTRAP,           (addr_t)&gMqttConfig.isBootStrap,           CONFIG_ITEM_DATA_INT32,           8,                          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          2},
};
#ifdef MQTT_WEB_TOPIC_ENABLE
STATIC int32_t gMqttTopicConfigTableTotal = MQTT_TOPIC_NUMS_MAX;
STATIC mqttTopicConfig_t gMqttTopicConfig[MQTT_TOPIC_NUMS_MAX];
STATIC configItem_t gMqttTopicConfigTable[] =
{
    /*name                                               address                 type                                  length         level                         error check                         dscp         group id  */
    {CONFIG_MQTT_TOPIC_NAME,      (addr_t)gMqttTopicConfig[0].name,        CONFIG_ITEM_DATA_CHAR,               USERNAME_LEN_MAX,        CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
    {CONFIG_MQTT_TOPIC_QOS,       (addr_t)&gMqttTopicConfig[0].qos,        CONFIG_ITEM_DATA_INT32,                             8,        CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
    {CONFIG_MQTT_TOPIC_FILTER,    (addr_t)gMqttTopicConfig[0].filter,      CONFIG_ITEM_DATA_CHAR,               URL_LEN_MAX,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
    {CONFIG_MQTT_TOPIC_ALARM_MSG, (addr_t)gMqttTopicConfig[0].alarmMsg,    CONFIG_ITEM_DATA_CHAR,               VALUE_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
    {CONFIG_MQTT_TOPIC_RESET_MSG, (addr_t)gMqttTopicConfig[0].resetMsg,    CONFIG_ITEM_DATA_CHAR,               VALUE_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
 };
 
#endif
STATIC status_t mqttConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t mqttConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if(TRUE == gMqttPwdConfigChange)
    {
        mqttClientPwdSet(gMqttConfig.password);
    }

    uAsyncCall(mqttClientReset, NULL);
    return OK;
}

STATIC status_t mqttConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    mqttConfig_t *group = (mqttConfig_t *)groupCacheAddr;
    if(NULL == group)
    {
        logError(mqttConfigLogName, "%s: group is NULL!\n", __FUNCTION__);
        return ERROR;
    }

    gMqttPwdConfigChange = FALSE;
    if(0 != strcmp(group->password,gMqttConfig.password))
    {
        gMqttPwdConfigChange = TRUE;
    }

    return OK;
}

STATIC configGroup_t mqttConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)mqttConfigGroupModifyCb, 
    (configGroupPreModifyCb)mqttConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)mqttConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

void mqttConfigInitByDefault()
{
    memset(&gMqttConfig, 0, sizeof(mqttConfig_t));
    gMqttConfig.port = 1883;
    gMqttConfig.interval = 60;
    gMqttConfig.isBootStrap = 1;
}
#ifdef MQTT_WEB_TOPIC_ENABLE
STATIC status_t mqttTopicConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex<0 || dataTableIndex>=MQTT_TOPIC_NUMS_MAX)
    {
        return ERROR;
    }

    if (strlen(gMqttTopicConfig[dataTableIndex].filter))
    {
        mqttTopicDel(gMqttTopicConfig[dataTableIndex].filter, gMqttTopicConfig[dataTableIndex].qos);
    }
    return OK;
}

STATIC status_t mqttTopicConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex<0 || dataTableIndex>=MQTT_TOPIC_NUMS_MAX)
    {
        return ERROR;
    }

    if (strlen(gMqttTopicConfig[dataTableIndex].filter))
    {
        mqttTopicAdd(gMqttTopicConfig[dataTableIndex].filter, gMqttTopicConfig[dataTableIndex].qos);
    }
    return OK;
}
#endif
STATIC status_t mqttTopicConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}
#ifdef MQTT_WEB_TOPIC_ENABLE
STATIC configGroup_t mqttTopicConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)mqttTopicConfigGroupModifyCb, 
    (configGroupPreModifyCb)mqttTopicConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)mqttTopicConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void mqttTopicConfigInitByDefault()
{
    memset(&gMqttTopicConfig, 0, (MQTT_TOPIC_NUMS_MAX*sizeof(mqttTopicConfig_t)));
}
#endif

status_t mqttConfigInit()
{
    moduleConfigRegistry_t mqttRegistry;
    moduleAliasInfo_t moduleAlias;

    memset(&moduleAlias, 0, sizeof(moduleAlias));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_MQTT_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_MQTT_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&mqttRegistry, 0, sizeof(moduleConfigRegistry_t));
    snprintf(mqttRegistry.moduleName, sizeof(mqttRegistry.moduleName), "%s", CONFIG_MQTT_MODULE);
    snprintf(mqttRegistry.subModuleName, sizeof(mqttRegistry.subModuleName), "%s", "");
    snprintf(mqttRegistry.prefix, sizeof(mqttRegistry.prefix), "%s", "");

    mqttRegistry.dataTable = (addr_t)&gMqttConfig;
    mqttRegistry.dataTableSize = sizeof(mqttConfig_t);
    mqttRegistry.dataTableTotal = &gMqttConfigTableTotal;
    mqttRegistry.itemTable = gMqttConfigTable;
    mqttRegistry.itemTotal = sizeof(gMqttConfigTable)/sizeof(configItem_t);
    mqttRegistry.groupTable = mqttConfigGroupTable;
    mqttRegistry.groupTotal = sizeof(mqttConfigGroupTable)/sizeof(configGroup_t);
    
    mqttRegistry.initByDefault = mqttConfigInitByDefault;
    mqttRegistry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (moduleConfigRegister(&mqttRegistry) != OK)
    {
        logWarn(mqttConfigLogName, "%s: egs config register to config module error!\n", __FUNCTION__);
        return ERROR;
    }
#ifdef MQTT_WEB_TOPIC_ENABLE
    memset(&mqttRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_MQTT_TOPIC_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_MQTT_TOPIC_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(mqttRegistry.moduleName, sizeof(mqttRegistry.moduleName), CONFIG_MQTT_MODULE);
    uStrSafeCopy(mqttRegistry.subModuleName, sizeof(mqttRegistry.subModuleName), CONFIG_MQTT_TOPIC_LIST);
    uStrSafeCopy(mqttRegistry.prefix, sizeof(mqttRegistry.prefix), CONFIG_MQTT_TOPIC_PREFIX);

    mqttRegistry.dataTable = (addr_t)&gMqttTopicConfig[0];
    mqttRegistry.dataTableSize = sizeof(mqttTopicConfig_t);
    mqttRegistry.dataTableTotal = &gMqttTopicConfigTableTotal;
    mqttRegistry.itemTable = gMqttTopicConfigTable;
    mqttRegistry.itemTotal = sizeof(gMqttTopicConfigTable)/sizeof(configItem_t);
    mqttRegistry.groupTable = mqttTopicConfigGroupTable;
    mqttRegistry.groupTotal = sizeof(mqttTopicConfigGroupTable)/sizeof(configGroup_t);
    mqttRegistry.initByDefault = mqttTopicConfigInitByDefault;
    mqttRegistry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (OK != moduleConfigRegister(&mqttRegistry))
    {
        logWarn(mqttConfigLogName, "mqtt topic config register error!\n");
        return ERROR;
    }
#endif
    return OK;
    
}

status_t mqttConfigUnInit()
{
    return moduleConfigUnregister(CONFIG_MQTT_MODULE, "");
}

int32_t mqttConfigEnableGet()
{
    return gMqttConfig.enable;
}

int32_t mqttConfigServerTypeGet()
{
    return gMqttConfig.type;
}

int32_t mqttConfigServerPortGet()
{
    return gMqttConfig.port;
}

char *mqttConfigServerAddrGet(char *value, int32_t len)
{
    if (value)
    {
        uStrSafeCopy(value, len, gMqttConfig.server);
    }
    return gMqttConfig.server;
}

char *mqttConfigServerUserGet(char *value, int32_t len)
{
    if (value)
    {
        uStrSafeCopy(value, len, gMqttConfig.user);
    }
    return gMqttConfig.user;
}

char *mqttConfigServerPwdGet(char *value, int32_t len)
{
    if (value)
    {
        uStrSafeCopy(value, len, gMqttConfig.password);
    }
    return gMqttConfig.password;
}

int32_t mqttConfigIntervalGet()
{
    return gMqttConfig.interval;
}

char *mqttConfigAlarmRingGet(char *value, int32_t len)
{
    if (value)
    {
        uStrSafeCopy(value, len, gMqttConfig.alarmRing);
    }
    return gMqttConfig.alarmRing;
}


int32_t mqttConfigLogsEnableGet()
{
    return gMqttConfig.logsEnable;
}
#ifdef MQTT_WEB_TOPIC_ENABLE
char *mqttTopicConfigNameGet(int32_t index, char *dst, int32_t dstSize)
{
    if (index<0 || index>=MQTT_TOPIC_NUMS_MAX)
    {
        return NULL;
    }

    if (dst)
    {
        uStrSafeCopy(dst, dstSize, gMqttTopicConfig[index].name);
    }
    return gMqttTopicConfig[index].name;
}

char *mqttTopicConfigFilterGet(int32_t index, char *dst, int32_t dstSize)
{
    if (index<0 || index>=MQTT_TOPIC_NUMS_MAX)
    {
        return NULL;
    }

    if (dst)
    {
        uStrSafeCopy(dst, dstSize, gMqttTopicConfig[index].filter);
    }
    return gMqttTopicConfig[index].filter;
}

int32_t mqttTopicConfigQosGet(int32_t index)
{
    if (index<0 || index>=MQTT_TOPIC_NUMS_MAX)
    {
        return NULL;
    }
    return gMqttTopicConfig[index].qos;
}


char *mqttTopicConfigAlarmMsgGet(int32_t index, char *dst, int32_t dstSize)
{
    if (index<0 || index>=MQTT_TOPIC_NUMS_MAX)
    {
        return NULL;
    }

    if (dst)
    {
        uStrSafeCopy(dst, dstSize, gMqttTopicConfig[index].alarmMsg);
    }
    return gMqttTopicConfig[index].alarmMsg;
}

char *mqttTopicConfigResetMsgGet(int32_t index, char *dst, int32_t dstSize)
{
    if (index<0 || index>=MQTT_TOPIC_NUMS_MAX)
    {
        return NULL;
    }

    if (dst)
    {
        uStrSafeCopy(dst, dstSize, gMqttTopicConfig[index].resetMsg);
    }
    return gMqttTopicConfig[index].resetMsg;
}


int32_t mqttTopicIndexGetByFilter(char *filter)
{
    int32_t i = 0;

    if (!filter)
    {
        return -1;
    }
    
    while (i < MQTT_TOPIC_NUMS_MAX)
    {
        if (strcmp(gMqttTopicConfig[i].filter, filter) == 0)
        {
            return i;
        }
        i++;
    }

    return -1;
}
#endif
int32_t mqttConfigIsBootStrapGet()
{
    return gMqttConfig.isBootStrap;
}

void mqttConfigIsBootStrapSet(int32_t value)
{
    gMqttConfig.isBootStrap = value;
}

void mqttConfigEnableSet(int32_t value)
{
    gMqttConfig.enable = value;
}
