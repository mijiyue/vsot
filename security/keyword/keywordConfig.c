#include "securityApi.h"
#include "keywordApi.h"
#include "keywordConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "imDeviceApi.h"
#include "coreBaseDefs.h"
#include "sysInfoApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define KEYWORD_DURATION_MAX 60
#define KEYWORD_INTERVAL_MAX 86400
#define KEYWORD_SORES_THRESHOLD_MAX 300

typedef struct 
{
    int32_t keywordEnable;       /* 是否启用关键字识别 */
    int32_t keywordDuration;     /* 检测持续时间：指噪音触发的持续时长，范围1-60s,默认5s */
    int32_t keywordInterval;     /* 距离上次报警，再次报警的间隔时间，范围0-86400秒，默认值600秒 */
    int32_t smsEnable;           /* 是否启用短消息触发 */
    char *ringName;              /* 触发之后的报警声音 */
    char *dsskeyName;            /* 触发 Dsskey */
    int32_t kwsTimesThreshold;   /* 关键字识别时间阈值 */
    int32_t kwsCountsThreshold;  /* 关键字识别次数阈值 */
    int32_t kwsScoresThreshold;  /* 关键字识别评分阈值 */
}vSotKeywordConfig_t;

STATIC configErrNo_e keywordDurationErrorCheckCB(const char *value);
STATIC configErrNo_e keywordIntervalErrorCheckCB(const char *value);
STATIC configErrNo_e keywordValueErrorCheckCB(const char *value);
STATIC configErrNo_e keywordSoresThresholdErrorCheckCB(const char *value);

STATIC int32_t gKeywordEnable = 0;
STATIC vSotKeywordConfig_t gKeywordConfig;
STATIC int32_t keywordConfDateTotalNum = 1;

STATIC configItem_t keywordConfigTable[] =
{
           /*name                               address                                 type                  length                     level                      error check                      dscp      group id  */
{CONFIG_VSOT_KEYWORD_ENABLE,      (addr_t)&gKeywordConfig.keywordEnable,       CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       checkBoxErrorCheckCB,                NULL,          0},
{CONFIG_VSOT_KEYWORD_DURATION,    (addr_t)&gKeywordConfig.keywordDuration,     CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       keywordDurationErrorCheckCB,         NULL,          0},
{CONFIG_VSOT_KEYWORD_INTERVAL,    (addr_t)&gKeywordConfig.keywordInterval,     CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       keywordIntervalErrorCheckCB,         NULL,          0},
{CONFIG_VSOT_KEYWORD_MESSAGE,     (addr_t)&gKeywordConfig.smsEnable,           CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       checkBoxErrorCheckCB,                NULL,          0},
{CONFIG_VSOT_KEYWORD_RING,        (addr_t)&gKeywordConfig.ringName,            CONFIG_ITEM_DATA_STRING,   FILE_NAME_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,       keywordValueErrorCheckCB,            NULL,          0},
{CONFIG_VSOT_KEYWORD_DSSKEY,      (addr_t)&gKeywordConfig.dsskeyName,          CONFIG_ITEM_DATA_STRING,   FILE_NAME_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,       keywordValueErrorCheckCB,            NULL,          0},
{CONFIG_VSOT_KWS_TIMES_THRESHOLD, (addr_t)&gKeywordConfig.kwsTimesThreshold,   CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       keywordSoresThresholdErrorCheckCB,   NULL,          1},
{CONFIG_VSOT_KWS_COUNTS_THRESHOLD,(addr_t)&gKeywordConfig.kwsCountsThreshold,  CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       keywordSoresThresholdErrorCheckCB,   NULL,          1},
{CONFIG_VSOT_KWS_SCORES_THRESHOLD,(addr_t)&gKeywordConfig.kwsScoresThreshold,  CONFIG_ITEM_DATA_INT32,           8,            CONFIG_ITEM_ACCESS_NORMAL,       keywordSoresThresholdErrorCheckCB,   NULL,          1},
}; 

STATIC configErrNo_e keywordDurationErrorCheckCB(const char *value)
{
    if (value && atoi(value)>=1 && atoi(value)<=KEYWORD_DURATION_MAX)
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e keywordIntervalErrorCheckCB(const char *value)
{
    if (value && atoi(value)>=0 && atoi(value)<=KEYWORD_INTERVAL_MAX)
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e keywordValueErrorCheckCB(const char *value)
{
    if (value && strlen(value)<NAME_LEN_MAX)
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e keywordSoresThresholdErrorCheckCB(const char *value)
{
    if (value && atoi(value)>=0 && atoi(value)<=KEYWORD_SORES_THRESHOLD_MAX)
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t keywordConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t keywordConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    gKeywordEnable = keywordConfigEnableGet();
    return OK;
}

STATIC status_t keywordConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    int enable = keywordConfigEnableGet();
    if(gKeywordEnable != enable)
    {
        imSecurityKeywordEnableByCfg(enable);
    }
    return OK;
}

STATIC status_t kwsConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t kwsConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t kwsConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    imSecurityKeywordParamSet(gKeywordConfig.kwsTimesThreshold, gKeywordConfig.kwsCountsThreshold, gKeywordConfig.kwsScoresThreshold);
    return OK;
}

STATIC configGroup_t keywordConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)keywordConfigGroupModifyCb, 
    (configGroupPreModifyCb)keywordConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)keywordConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },

    {1, FALSE, 
    (configGroupModifyCb)kwsConfigGroupModifyCb, 
    (configGroupPreModifyCb)kwsConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)kwsConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void keywordConfigInitByDefault(int32_t groupId)
{
    memset(&gKeywordConfig, 0, sizeof(vSotKeywordConfig_t));

    gKeywordConfig.keywordEnable = 0;
    gKeywordConfig.keywordDuration = 5;
    gKeywordConfig.keywordInterval = 600;
    gKeywordConfig.smsEnable = 0;
    gKeywordConfig.kwsTimesThreshold = 50;
    gKeywordConfig.kwsCountsThreshold = 10;
    gKeywordConfig.kwsScoresThreshold = 100;

    gKeywordConfig.ringName = uStrGetCopy("default");
    gKeywordConfig.dsskeyName = uStrGetCopy("none");
}

int32_t keywordConfigDsskeyIndexGet()
{
    char *ptr = NULL;

    if(NULL == gKeywordConfig.dsskeyName)
    {
        return -1;
    }

    ptr = strstr(gKeywordConfig.dsskeyName, "dsskey");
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

bool_t keywordConfigEnableGet()
{
    return gKeywordConfig.keywordEnable;
}

bool_t keywordConfigMsgEnableGet()
{
    return gKeywordConfig.smsEnable;
}

int32_t keywordConfigAlarmDurationGet()
{
    return gKeywordConfig.keywordDuration;
}

int32_t keywordConfigAlarmIntervalGet()
{
    return gKeywordConfig.keywordInterval;
}

int32_t keywordConfigTimesThresholdGet()
{
    return gKeywordConfig.kwsTimesThreshold;
}

int32_t keywordConfigCountsThresholdGet()
{
    return gKeywordConfig.kwsCountsThreshold;
}

int32_t keywordConfigScoresThresholdGet()
{
    return gKeywordConfig.kwsScoresThreshold;
}

char *keywordConfigAlarmRingGet(char *ringName, int32_t len)
{
    if(ringName)
    {
        uStrSafeCopy(ringName, len, (NULL!=gKeywordConfig.ringName) ? gKeywordConfig.ringName : "");
    }
    return gKeywordConfig.ringName;
}

STATIC addr_t keywordConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotKeywordConfig_t *dataTable;

    dataTable = (vSotKeywordConfig_t *)uMalloc(sizeof(vSotKeywordConfig_t));
    if (dataTable)
    {
        *dataTable = gKeywordConfig;
        dataTable->ringName = uStrGetCopy(gKeywordConfig.ringName);
        dataTable->dsskeyName = uStrGetCopy(gKeywordConfig.dsskeyName);
    }

    return (addr_t)dataTable;
}

STATIC void keywordConfigTableDestroyCb(addr_t dataTable)
{
    vSotKeywordConfig_t *tmp;

    tmp = (vSotKeywordConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->ringName);
        uFree(tmp->dsskeyName);
        uFree(tmp);
    }
}

status_t keywordConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_KEYWORD_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_KEYWORD_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_KEYWORD_LIST);
    
    registry.dataTable = (addr_t)&gKeywordConfig;
    registry.dataTableSize = sizeof(vSotKeywordConfig_t);
    registry.dataTableTotal = &keywordConfDateTotalNum;
    registry.itemTable = keywordConfigTable;
    registry.itemTotal = sizeof(keywordConfigTable)/sizeof(configItem_t);
    registry.groupTable = keywordConfigGroupTable;
    registry.groupTotal = sizeof(keywordConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = keywordConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = keywordConfigTableCopyCb;
    registry.dataTableDestoryCb = keywordConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        return ERROR;
    }

    return OK;
}

status_t keywordConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_KEYWORD_LIST);
}
