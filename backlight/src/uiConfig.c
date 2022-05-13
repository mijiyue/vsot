/**
 * @file uiConfig.c
 * @brief doorPhone自定义提示语模块配置相关处理
 * @author chaoqian.liu 2021-08-11
 */
 
#include "configApi.h"
#include "vSotBaseDefs.h"
#include "uString.h"
#include "vSotConfigItem.h"
#include "uiConfig.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC configErrNo_e uiStringLenghtCheckCb(const char *value);
STATIC configErrNo_e uiTimeoutValueCheckCb(const char *value);
STATIC configErrNo_e uiTemperatureValueCheckCb(const char *value);

STATIC char *uiConfigLogName = "vsot.backlight.uiConfig";
STATIC uiConfig_t gUIConfig;
STATIC int32_t gUIConfDateTotalNum = 1;

STATIC configItem_t gUIConfigTable[] = 
{
    /*name                                                     address                           type                 length                         level                 error check      dscp   group id  */
    {CONFIG_UI_IDENTIFY_SUCCESSFUL_TITLES, (addr_t)&gUIConfig.identifySuccessfulTitle,  CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_IDENTIFY_SUCCESSFUL_STATUS, (addr_t)&gUIConfig.identifySuccessfulStatus, CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_IDENTIFY_SUCCESSFUL_PROMPT, (addr_t)&gUIConfig.identifySuccessfulPrompt, CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_IDENTIFY_FAILURE_TITLES,    (addr_t)&gUIConfig.identifyFailureTitles,    CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_IDENTIFY_FAILURE_STATUS,    (addr_t)&gUIConfig.identifyFailureStatus,    CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_IDENTIFY_FAILURE_PROMPT,    (addr_t)&gUIConfig.identifyFailurePrompt,    CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_OPEN_SUCCESSFUL_STATUS,     (addr_t)&gUIConfig.opendoorSuccessfulStatus, CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_OPEN_FAILURE_STATUS,        (addr_t)&gUIConfig.opendoorFailureStatus,    CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_UNSET_TIME_FAILURE_PROMPT,  (addr_t)&gUIConfig.unsetTimeFailurePrompt,   CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_ANOMALY_TEMPERATURE_PROMPT, (addr_t)&gUIConfig.anomalyTemperaturePrompt, CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,  uiStringLenghtCheckCb,      NULL,    0},
    {CONFIG_UI_TIMEOUT_TO_SCREENSAVER,     (addr_t)&gUIConfig.timeoutToScreensaver,     CONFIG_ITEM_DATA_INT32,           8,         CONFIG_ITEM_ACCESS_NORMAL,  uiTimeoutValueCheckCb,      NULL,    0},
    {CONFIG_UI_DISPLAY_DEFAULT,            (addr_t)&gUIConfig.defaultDisplay,           CONFIG_ITEM_DATA_INT32,           8,         CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FILL_LIGHT_COUNT,           (addr_t)&gUIConfig.fillLightCount,           CONFIG_ITEM_DATA_INT32,           8,         CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FILL_LIGHT_TIME,            (addr_t)&gUIConfig.fillLightTime,            CONFIG_ITEM_DATA_INT32,           8,         CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FACE_MAX_SIMILARITY,        (addr_t)&gUIConfig.maxSimilarity,            CONFIG_ITEM_DATA_CHAR,  TEMPERATURE_MAX_LEN, CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_INFRARED_LIGHT_MODE,        (addr_t)&gUIConfig.infraredLightMode,        CONFIG_ITEM_DATA_INT32,           8,         CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FACE_TO_SCREEN_TEXT,        (addr_t)&gUIConfig.faceToScreenText,         CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_BAN_OUTGOING_PROMPT,        (addr_t)&gUIConfig.banOutgoingPrompt,        CONFIG_ITEM_DATA_CHAR,  UI_STRING_MAX_LEN,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
};

#define UI_CONFIG_ITEM_NUM (sizeof(gUIConfigTable)/sizeof(configItem_t))

STATIC configErrNo_e uiStringLenghtCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(uiConfigLogName, "string lenght error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((strlen(value) > 0) && (strlen(value) <= UI_STRING_MAX_LEN))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e uiTimeoutValueCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(uiConfigLogName, "timeout param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) >= 0) && (atoi(value) <= TIMEOUT_TO_SCREENSAVER_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e uiTemperatureValueCheckCb(const char *value)
{
    return CONF_OK;
}

STATIC status_t uiConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t uiConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t uiConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC configGroup_t uiConfigGroupTable[] =
{
    {0, FALSE,
    (configGroupModifyCb)uiConfigGroupModifyCb,
    (configGroupPreModifyCb)uiConfigGroupPreModifyCb,
    (configGroupPostModifyCb)uiConfigGroupPostModifyCb,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void uiConfigInitByDefault()
{
    memset(&gUIConfig, 0, sizeof(uiConfig_t));
    uStrSafeCopy(gUIConfig.identifySuccessfulTitle, sizeof(gUIConfig.identifySuccessfulTitle), UI_IDENTIFY_SUCCESSFUL_TITLE_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.identifySuccessfulStatus, sizeof(gUIConfig.identifySuccessfulStatus), UI_IDENTIFY_SUCCESSFUL_STATUS_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.identifySuccessfulPrompt, sizeof(gUIConfig.identifySuccessfulPrompt), UI_IDENTIFY_SUCCESSFUL_PROMPT_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.identifyFailureTitles, sizeof(gUIConfig.identifyFailureTitles), UI_IDENTIFY_FAILURE_TITLES_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.identifyFailureStatus, sizeof(gUIConfig.identifyFailureStatus), UI_IDENTIFY_FAILURE_STATUS_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.identifyFailurePrompt, sizeof(gUIConfig.identifyFailurePrompt), UI_IDENTIFY_FAILURE_PROMPT_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.opendoorSuccessfulStatus, sizeof(gUIConfig.opendoorSuccessfulStatus), UI_OPEN_SUCCESSFUL_STATUS_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.opendoorFailureStatus, sizeof(gUIConfig.opendoorFailureStatus), UI_OPEN_FAILURE_STATUS_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.unsetTimeFailurePrompt, sizeof(gUIConfig.unsetTimeFailurePrompt), UI_UNSET_TIME_FAILURE_PROMPT_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.anomalyTemperaturePrompt, sizeof(gUIConfig.anomalyTemperaturePrompt), UI_ANOMALY_TEMPERATURE_PROMPT_SET_DEFAULT);
    uStrSafeCopy(gUIConfig.banOutgoingPrompt, sizeof(gUIConfig.banOutgoingPrompt), UI_BAN_OUTGOING_PROMPT);
    gUIConfig.timeoutToScreensaver = 30;
    gUIConfig.fillLightCount = 16;
    gUIConfig.fillLightTime = 60;
    uStrSafeCopy(gUIConfig.maxSimilarity, sizeof(gUIConfig.maxSimilarity), UI_FACE_MAX_SIMILARITY_SET_DEFAULT);
    gUIConfig.infraredLightMode = 0;
    uStrSafeCopy(gUIConfig.faceToScreenText, sizeof(gUIConfig.faceToScreenText), UI_FACE_TO_SCREEN_TEXT_SET_DEFAULT);
}

status_t uiConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;
    
    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_UI_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_UI_MODULE_ALIAS);
    addModuleAlias(&moduleAlias);


    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_UI_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");

    registry.dataTable = (addr_t)&gUIConfig;
    registry.dataTableSize = sizeof(uiConfig_t);
    registry.dataTableTotal = &gUIConfDateTotalNum;
    registry.itemTable = gUIConfigTable;
    registry.itemTotal = UI_CONFIG_ITEM_NUM;
    registry.groupTable = uiConfigGroupTable;
    registry.groupTotal = sizeof(uiConfigGroupTable)/sizeof(configGroup_t);;

    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.initByDefault = uiConfigInitByDefault;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(uiConfigLogName, "ui prompt config register error!\n");
        return ERROR;
    }
    
    return OK;
}

status_t uiConfigModuleUninit()
{
    moduleConfigUnregister(CONFIG_UI_MODULE, "");
    return OK;
}


