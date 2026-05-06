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
#include "uString.h"
#include "uMem.h"
#include "coreBaseDefs.h"
#include "backlightApi.h"


#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>

STATIC configErrNo_e uiStringLenghtCheckCb(const char *value);
STATIC configErrNo_e uiTimeoutValueCheckCb(const char *value);
STATIC configErrNo_e uiScrollIntervalValueCheckCb(const char *value);
STATIC configErrNo_e uiTemperatureValueCheckCb(const char *value);
STATIC configErrNo_e uiFaceMaxSimilarityValueCheckCb(const char *value);
STATIC configErrNo_e uiKitModeValueCheckCb(const char *value);
STATIC configErrNo_e uiContactDisplayModeValueCheckCb(const char *value);
STATIC configErrNo_e uiContactSortModeValueCheckCb(const char *value);
STATIC configErrNo_e uiBoolValueCheckCb(const char *value);

STATIC char *uiConfigLogName = "vsot.backlight.uiConfig";
STATIC uiConfig_t gUIConfig;
STATIC int32_t gUIConfDateTotalNum = 1;
STATIC SEM_ID gUiModuleSem = NULL;
infraredLightModeSetCb gInfraredLightModeSetCb = NULL;
whiteLightModeSetCb gWhiteLightModeSetCb = NULL;

#define PERFORMANCE_MODE_INFRAREDLIGHT 800
#define PERFORMANCE_MODE_WHITELIGHT 0
#define STANDARD_MODE_INFRAREDLIGHT 4800
#define STANDARD_MODE_WHITELIGHT 2400
STATIC configItem_t gUIConfigTable[] = 
{
    /*name                                                     address                           type                length               level                      error check         dscp   group id  */
    {CONFIG_UI_IDENTIFY_SUCCESSFUL_TITLES, (addr_t)&gUIConfig.identifySuccessfulTitle,  CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_IDENTIFY_SUCCESSFUL_STATUS, (addr_t)&gUIConfig.identifySuccessfulStatus, CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_IDENTIFY_SUCCESSFUL_PROMPT, (addr_t)&gUIConfig.identifySuccessfulPrompt, CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_IDENTIFY_FAILURE_TITLES,    (addr_t)&gUIConfig.identifyFailureTitles,    CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_IDENTIFY_FAILURE_STATUS,    (addr_t)&gUIConfig.identifyFailureStatus,    CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_IDENTIFY_FAILURE_PROMPT,    (addr_t)&gUIConfig.identifyFailurePrompt,    CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_OPEN_SUCCESSFUL_STATUS,     (addr_t)&gUIConfig.opendoorSuccessfulStatus, CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_OPEN_FAILURE_STATUS,        (addr_t)&gUIConfig.opendoorFailureStatus,    CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_UNSET_TIME_FAILURE_PROMPT,  (addr_t)&gUIConfig.unsetTimeFailurePrompt,   CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_ANOMALY_TEMPERATURE_PROMPT, (addr_t)&gUIConfig.anomalyTemperaturePrompt, CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_TIMEOUT_TO_SCREENSAVER,     (addr_t)&gUIConfig.timeoutToScreensaver,     CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,  uiTimeoutValueCheckCb,      NULL,    0},
    {CONFIG_UI_SCREENSAVER_SCROLL_INTERVAL,(addr_t)&gUIConfig.screensaverScrollInterval,CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL, uiScrollIntervalValueCheckCb,NULL,    0},
    {CONFIG_UI_DEFAULT_STANDBY_MODE,       (addr_t)&gUIConfig.defaultStandbyMode,       CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_DEFAULT_THEME,              (addr_t)&gUIConfig.theme,                    CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_DISPLAY_IP,                 (addr_t)&gUIConfig.displayIp,                CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_Wake_Mode,                  (addr_t)&gUIConfig.wakemode,                 CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_BUTTONS_DISPLAY,            (addr_t)&gUIConfig.buttonsDisplay,           CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FILL_LIGHT_COUNT,           (addr_t)&gUIConfig.fillLightCount,           CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FILL_LIGHT_MODE,            (addr_t)&gUIConfig.whiteFillLightMode,       CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FILL_LIGHT_TIME,            (addr_t)&gUIConfig.fillLightTime,            CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FACE_MAX_SIMILARITY,        (addr_t)&gUIConfig.maxSimilarity,            CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,  uiFaceMaxSimilarityValueCheckCb,            NULL,    0},
    {CONFIG_UI_INFRARED_LIGHT_MODE,        (addr_t)&gUIConfig.infraredLightMode,        CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_WHITE_LIGHT_MODE,           (addr_t)&gUIConfig.whiteLightMode,           CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_LIGHT_BRIGHTNESS_MODE,      (addr_t)&gUIConfig.LightBrightnessMode,      CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_FACE_TO_SCREEN_TEXT,        (addr_t)&gUIConfig.faceToScreenText,         CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_BAN_OUTGOING_PROMPT,        (addr_t)&gUIConfig.banOutgoingPrompt,        CONFIG_ITEM_DATA_STRING,  URL_LEN_MAX,   CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_HEALTHCODE_DISPLAY_RESULT,  (addr_t)&gUIConfig.healthCodeDisplayResult,  CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_KIT_MODE,                   (addr_t)&gUIConfig.kitMode,                  CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,    uiKitModeValueCheckCb,    NULL,    0},
    {CONFIG_UI_DIAL_DISPLAY_INTERFACE,     (addr_t)&gUIConfig.dialDisplayInterface,     CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_SPEEDDIAL_VISIBLE,          (addr_t)&gUIConfig.speedDialVisible,         CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
    {CONFIG_UI_CONTACT_DISPLAY_MODE,       (addr_t)&gUIConfig.contactDisplayMode,       CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL, uiContactDisplayModeValueCheckCb, NULL,    0},
    {CONFIG_UI_CONTACT_SORT_MODE,          (addr_t)&gUIConfig.contactSortMode,          CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,    uiContactSortModeValueCheckCb, NULL,    0},
    {CONFIG_UI_CONTACT_ROW_CALL_ENABLE,    (addr_t)&gUIConfig.contactRowCallEnable,     CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,              uiBoolValueCheckCb, NULL,    1},
    {CONFIG_UI_CONTACT_SEARCHBOX_VISIBLE,  (addr_t)&gUIConfig.contactSearchBoxVisible,  CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,              uiBoolValueCheckCb, NULL,    0},
    {CONFIG_UI_CALL_VOLUME_ADJUST_DISPLAY_LCD, (addr_t)&gUIConfig.volumeDisplay,        CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,             NULL,            NULL,    0},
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

STATIC configErrNo_e uiScrollIntervalValueCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(uiConfigLogName, "screensaver scroll interval param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) > 0) && (atoi(value) <= SCREENSAVER_SCROLL_INTERVAL_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e uiFaceMaxSimilarityValueCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(uiConfigLogName, "max Similarity param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    logDebug(uiConfigLogName, "%s value = %s \n", __FUNCTION__,value);
    if ((atof(value) >= 1.0) && (atof(value) <= 100.0))
    {
        return CONF_OK;
    }
    return CONF_EVAL_ILLEGAL;
}

STATIC configErrNo_e uiTemperatureValueCheckCb(const char *value)
{
    return CONF_OK;
}

STATIC configErrNo_e uiKitModeValueCheckCb(const char *value)
{
    if(0 == atoi(value) || 1 == atoi(value))
    {
        return CONF_OK;
    }
    return CONF_EVAL_ILLEGAL;
}

STATIC configErrNo_e uiContactDisplayModeValueCheckCb(const char *value)
{
    int32_t mode = 0;

    if (NULL == value)
    {
        return CONF_EVAL_ILLEGAL;
    }

    mode = atoi(value);
    if (UI_CONTACT_DISPLAY_MODE_ALL_CONTACTS <= mode
        && UI_CONTACT_DISPLAY_MODE_EXPANDABLE_GROUP >= mode)
    {
        return CONF_OK;
    }

    return CONF_EVAL_ILLEGAL;
}

STATIC configErrNo_e uiContactSortModeValueCheckCb(const char *value)
{
    int32_t mode = 0;

    if (NULL == value)
    {
        return CONF_EVAL_ILLEGAL;
    }

    mode = atoi(value);
    if (UI_CONTACT_SORT_MODE_ASCII <= mode
        && UI_CONTACT_SORT_MODE_IMPORT_ORDER >= mode)
    {
        return CONF_OK;
    }

    return CONF_EVAL_ILLEGAL;
}

STATIC configErrNo_e uiBoolValueCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_ILLEGAL;
    }

    if (0 == atoi(value) || 1 == atoi(value))
    {
        return CONF_OK;
    }

    return CONF_EVAL_ILLEGAL;
}

int32_t infraredLightModeSetCbRegister(infraredLightModeSetCb          infraredLightModeSetCbFun)
{
    int32_t ret = ERROR;
    if (NULL != infraredLightModeSetCbFun)
    {
        gInfraredLightModeSetCb = infraredLightModeSetCbFun;
        ret = OK;
    }
    return ret;
}

int32_t whiteLightModeSetCbRegister(whiteLightModeSetCb whiteLightModeSetCbFun)
{
    int32_t ret = ERROR;
    if (NULL != whiteLightModeSetCbFun)
    {
        gWhiteLightModeSetCb = whiteLightModeSetCbFun;
        ret = OK;
    }
    return ret;
}

STATIC status_t uiConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    uiConfig_t *group = (uiConfig_t *)groupCacheAddr;
    if (NULL == group)
    {
        vSotInfo(uiConfigLogName, "param error!\n");
        return ERROR;
    }
    if(1 == group->LightBrightnessMode)
    {
        group->infraredLightMode = PERFORMANCE_MODE_INFRAREDLIGHT;
        group->whiteLightMode =  PERFORMANCE_MODE_WHITELIGHT;
    }
    else
    {
        group->infraredLightMode = STANDARD_MODE_INFRAREDLIGHT;
        group->whiteLightMode = STANDARD_MODE_WHITELIGHT;
    }
    if (group->infraredLightMode != gUIConfig.infraredLightMode)
    {
        gUIConfig.infraredLightMode = group->infraredLightMode;
        if(NULL != gInfraredLightModeSetCb)
        {
            gInfraredLightModeSetCb(group->infraredLightMode);
        }
    }
    if (group->whiteLightMode != gUIConfig.whiteLightMode)
    {
        gUIConfig.whiteLightMode = group->whiteLightMode;
        if(NULL != gWhiteLightModeSetCb)
        {
            gWhiteLightModeSetCb(group->whiteLightMode);
        }
    }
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

STATIC void uiConfigInitByDefault(int32_t groupId)
{
    memset(&gUIConfig, 0, sizeof(uiConfig_t));
    
    gUIConfig.identifySuccessfulTitle = uStrGetCopy(UI_IDENTIFY_SUCCESSFUL_TITLE_SET_DEFAULT);
    gUIConfig.identifySuccessfulStatus = uStrGetCopy(UI_IDENTIFY_SUCCESSFUL_STATUS_SET_DEFAULT);
    gUIConfig.identifySuccessfulPrompt = uStrGetCopy(UI_IDENTIFY_SUCCESSFUL_PROMPT_SET_DEFAULT);
    gUIConfig.identifyFailureTitles = uStrGetCopy(UI_IDENTIFY_FAILURE_TITLES_SET_DEFAULT);
    gUIConfig.identifyFailureStatus = uStrGetCopy(UI_IDENTIFY_FAILURE_STATUS_SET_DEFAULT);
    gUIConfig.identifyFailurePrompt = uStrGetCopy(UI_IDENTIFY_FAILURE_PROMPT_SET_DEFAULT);
    gUIConfig.opendoorSuccessfulStatus = uStrGetCopy(UI_OPEN_SUCCESSFUL_STATUS_SET_DEFAULT);
    gUIConfig.opendoorFailureStatus = uStrGetCopy(UI_OPEN_FAILURE_STATUS_SET_DEFAULT);
    gUIConfig.unsetTimeFailurePrompt = uStrGetCopy(UI_UNSET_TIME_FAILURE_PROMPT_SET_DEFAULT);
    gUIConfig.anomalyTemperaturePrompt = uStrGetCopy(UI_ANOMALY_TEMPERATURE_PROMPT_SET_DEFAULT);
    gUIConfig.banOutgoingPrompt = uStrGetCopy(UI_BAN_OUTGOING_PROMPT);

    gUIConfig.timeoutToScreensaver = 30;
    gUIConfig.screensaverScrollInterval = 20;
    gUIConfig.defaultStandbyMode = 2;
    gUIConfig.theme = 2;
    gUIConfig.displayIp = 0;
    gUIConfig.wakemode = 1;
    gUIConfig.buttonsDisplay = uStrGetCopy(UI_BUTTONS_DISPLAY_SET_DEFAULT);
    gUIConfig.fillLightCount = 16;
    gUIConfig.whiteFillLightMode = 0;
    gUIConfig.fillLightTime = 60;
    gUIConfig.maxSimilarity = uStrGetCopy(UI_FACE_MAX_SIMILARITY_SET_DEFAULT);

    gUIConfig.infraredLightMode = 4800;
    gUIConfig.whiteLightMode = 2400;
    gUIConfig.LightBrightnessMode = 0;
    gUIConfig.faceToScreenText = uStrGetCopy(UI_FACE_TO_SCREEN_TEXT_SET_DEFAULT);
    gUIConfig.healthCodeDisplayResult = 5;
    gUIConfig.dialDisplayInterface = 0;
    gUIConfig.speedDialVisible = 0;
    gUIConfig.contactDisplayMode = UI_CONTACT_DISPLAY_MODE_ALL_CONTACTS;
    gUIConfig.contactSortMode = UI_CONTACT_SORT_MODE_ASCII;
    gUIConfig.contactRowCallEnable = 1;
    gUIConfig.contactSearchBoxVisible = 0;
}

STATIC void uiConfigTableDestroyCb(addr_t dataTable)
{
    uiConfig_t *tmp;

    tmp = (uiConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->identifySuccessfulTitle);
        uFree(tmp->identifySuccessfulStatus);
        uFree(tmp->identifySuccessfulPrompt);
        uFree(tmp->identifyFailureTitles);
        uFree(tmp->identifyFailureStatus);
        uFree(tmp->identifyFailurePrompt);
        uFree(tmp->opendoorSuccessfulStatus);
        uFree(tmp->opendoorFailureStatus);
        uFree(tmp->unsetTimeFailurePrompt);
        uFree(tmp->anomalyTemperaturePrompt);
        uFree(tmp->buttonsDisplay);
        uFree(tmp->maxSimilarity);
        uFree(tmp->faceToScreenText);
        uFree(tmp->banOutgoingPrompt);
        uFree(tmp);
    }
}

STATIC addr_t uiConfigTableCopyCb(int32_t groupId, int32_t index)
{
    uiConfig_t *dataTable;

    dataTable = (uiConfig_t *)uMalloc(sizeof(uiConfig_t));

    if (dataTable)
    {
        *dataTable = gUIConfig;
        dataTable->identifySuccessfulTitle = uStrGetCopy(gUIConfig.identifySuccessfulTitle);
        dataTable->identifySuccessfulStatus = uStrGetCopy(gUIConfig.identifySuccessfulStatus);
        dataTable->identifySuccessfulPrompt = uStrGetCopy(gUIConfig.identifySuccessfulPrompt);
        dataTable->identifyFailureTitles = uStrGetCopy(gUIConfig.identifyFailureTitles);
        dataTable->identifyFailureStatus = uStrGetCopy(gUIConfig.identifyFailureStatus);
        dataTable->identifyFailurePrompt = uStrGetCopy(gUIConfig.identifyFailurePrompt);
        dataTable->opendoorSuccessfulStatus = uStrGetCopy(gUIConfig.opendoorSuccessfulStatus);
        dataTable->opendoorFailureStatus = uStrGetCopy(gUIConfig.opendoorFailureStatus);
        dataTable->opendoorSuccessfulStatus = uStrGetCopy(gUIConfig.opendoorSuccessfulStatus);
        dataTable->opendoorFailureStatus = uStrGetCopy(gUIConfig.opendoorFailureStatus);
        dataTable->unsetTimeFailurePrompt = uStrGetCopy(gUIConfig.unsetTimeFailurePrompt);
        dataTable->anomalyTemperaturePrompt = uStrGetCopy(gUIConfig.anomalyTemperaturePrompt);
        dataTable->buttonsDisplay = uStrGetCopy(gUIConfig.buttonsDisplay);
        dataTable->maxSimilarity = uStrGetCopy(gUIConfig.maxSimilarity);
        dataTable->faceToScreenText = uStrGetCopy(gUIConfig.faceToScreenText);
        dataTable->banOutgoingPrompt = uStrGetCopy(gUIConfig.banOutgoingPrompt);
    }

    return (addr_t)dataTable;
}

void uiModuleLockCb(void)
{
    if (NULL != gUiModuleSem)
    {
        semTake(gUiModuleSem, WAIT_FOREVER);
    }
}

void uiModuleUnlockCb(void)
{
    if (NULL != gUiModuleSem)
    {
        semGive(gUiModuleSem);
    }
}

void uiModuleSemInit(void)
{
    if (NULL == gUiModuleSem)
    {
        gUiModuleSem = semMCreate(SEM_Q_FIFO);
    }
}

void uiModuleSemUninit(void)
{
    if (NULL != gUiModuleSem)
    {
        semDelete(gUiModuleSem);
        gUiModuleSem = NULL;
    }
}

status_t uiConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    uiModuleSemInit();
    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_UI_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_UI_MODULE_ALIAS);
    addModuleAlias(&moduleAlias);


    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_UI_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");

    registry.dataTable = (addr_t)&gUIConfig;
    registry.dataTableSize = sizeof(gUIConfig);
    registry.dataTableTotal = &gUIConfDateTotalNum;
    registry.itemTable = gUIConfigTable;
    registry.itemTotal = UI_CONFIG_ITEM_NUM;
    registry.groupTable = uiConfigGroupTable;
    registry.groupTotal = sizeof(uiConfigGroupTable)/sizeof(configGroup_t);;

    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.configModuleLockCb = uiModuleLockCb;
    registry.configModuleUnlockCb = uiModuleUnlockCb;
    registry.initByDefault = uiConfigInitByDefault;
    registry.dataTableCopyCb = uiConfigTableCopyCb;
    registry.dataTableDestoryCb = uiConfigTableDestroyCb;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(uiConfigLogName, "ui prompt config register error!\n");
        return ERROR;
    }
    if(NULL != gInfraredLightModeSetCb)
    {
        gInfraredLightModeSetCb(gUIConfig.infraredLightMode);
    }
    if(NULL != gWhiteLightModeSetCb)
    {
        gWhiteLightModeSetCb(gUIConfig.whiteLightMode);
    }
    return OK;
}

status_t uiConfigModuleUninit()
{
    uiModuleSemUninit();
    moduleConfigUnregister(CONFIG_UI_MODULE, "");
    return OK;
}

