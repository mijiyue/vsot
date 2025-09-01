#include "bcastConfig.h"
#include "bcastMain.h"
#include "bcastApi.h"
#include "bcastWeb.h"
#include "bcastSchedule.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "uString.h"
#include "vSotConfigItem.h"
#include "logApi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *bcastConfigLogName = "bcast.config";
STATIC SEM_ID gBcastTimePlanModuleSem = NULL;

STATIC configErrNo_e bcastRingNameErrorCheckCB(const char *value);
STATIC configErrNo_e bcastConfigPlanNameCheckCb(const char *value);
STATIC configErrNo_e bcastConfigRepeatTypeCheckCb(const char *value);
STATIC configErrNo_e bcastConfigRepeatDateCheckCb(const char *value);
STATIC configErrNo_e bcastConfigTimeCheckCb(const char *value);
STATIC configErrNo_e bcastConfigExtraValueCheckCb(const char *value);
STATIC configErrNo_e bcastConfigPauseDateCheckCb(const char *value);
STATIC configErrNo_e bcastCommandUrlCheckCb(const char *value);
STATIC configErrNo_e bcastConfigRepeatModeCheckCb(const char *value);
STATIC void bcastTimePlanTableDestroyCb(addr_t dataTable);
STATIC bcastTimePlanConf_t *timePlanTable[BCAST_TIMEPLAN_NUMS_MAX];
STATIC bcastTimePlanPauseConfig_t *timePlanPauseTable[BCAST_TIMEPLAN_NUMS_MAX];
STATIC bcastKeyConfig_t *bcastKeyTable[BCAST_KEY_NUMS_MAX];

STATIC int32_t timePlanEntryNum = 0;
STATIC int32_t timePlanPauseEntryNum = 0;
STATIC int32_t bcastKeyEntryNum = 0;

#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)

STATIC int32_t gBcastConfigTableTotal = 1;
STATIC bcastConf_t gBcastConfig;
STATIC configItem_t gBcastConfigTable[] =
{
    /*name                             address                                type                   length                             flag*/
    {CONFIG_BCAST_SIPLIST_ENABLE,      (addr_t)&gBcastConfig.sipEnable,           CONFIG_ITEM_DATA_INT32,        8,             CONFIG_ITEM_ACCESS_NORMAL,        checkBoxErrorCheckCB,        NULL,          0},
    {CONFIG_BCAST_LINEIN_MODE,         (addr_t)&gBcastConfig.lineInMode,          CONFIG_ITEM_DATA_INT32,        8,             CONFIG_ITEM_ACCESS_NORMAL,               NULL,                 NULL,          0},
    {CONFIG_BCAST_COMMAND_LIST_ENABLE, (addr_t)&gBcastConfig.commandEnable,       CONFIG_ITEM_DATA_INT32,        8,             CONFIG_ITEM_ACCESS_NORMAL,        checkBoxErrorCheckCB,        NULL,          0},
    {CONFIG_BCAST_TP_LIST_ENABLE,      (addr_t)&gBcastConfig.timePlanEnable,      CONFIG_ITEM_DATA_INT32,        8,             CONFIG_ITEM_ACCESS_NORMAL,        checkBoxErrorCheckCB,        NULL,          0},
    {CONFIG_BCAST_TPPAUSE_LIST_ENABLE, (addr_t)&gBcastConfig.timePlanPauseEnable, CONFIG_ITEM_DATA_INT32,        8,             CONFIG_ITEM_ACCESS_NORMAL,        checkBoxErrorCheckCB,        NULL,          0},
    {CONFIG_BCAST_LINEIN_DIRECTION,    (addr_t)&gBcastConfig.lineinDirection,     CONFIG_ITEM_DATA_INT32,        8,             CONFIG_ITEM_ACCESS_NORMAL,                NULL,                NULL ,         0},
    {CONFIG_BCAST_LINEIN_DEST,         (addr_t)&gBcastConfig.lineinDestIndex,     CONFIG_ITEM_DATA_INT32,        8,             CONFIG_ITEM_ACCESS_NORMAL,                NULL,                NULL ,         0},
    {CONFIG_BCAST_LINEIN_PLAYTYPE,     (addr_t)gBcastConfig.lineinPlayType,       CONFIG_ITEM_DATA_CHAR,     FILE_NAME_LEN_MAX, CONFIG_ITEM_ACCESS_NORMAL,                NULL,                NULL ,         0},
};

STATIC int32_t gBcastDestConfigTableTotal = BCAST_DEST_NUMS_MAX;
STATIC bcastDestConf_t gBcastDestConfig[BCAST_DEST_NUMS_MAX];
STATIC configItem_t gBcastDestConfigTable[] =
{
    /*name                             address                                type                              length                             flag*/
    {CONFIG_BCAST_DEST_NAME,     (addr_t)gBcastDestConfig[0].destName,     CONFIG_ITEM_DATA_CHAR,           FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_BCAST_DEST_ADDR,     (addr_t)gBcastDestConfig[0].macstAddr,    CONFIG_ITEM_DATA_CHAR,           FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_BCAST_DEST_PORT,     (addr_t)&gBcastDestConfig[0].port,        CONFIG_ITEM_DATA_INT32,               8,                  CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_BCAST_DEST_CODEC,    (addr_t)&gBcastDestConfig[0].codec,       CONFIG_ITEM_DATA_INT32,               8,                  CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
};

STATIC int32_t gBcastPatternConfigTableTotal = BCAST_PATTERN_NUMS_MAX;
STATIC bcastPatternConf_t gBcastPatternConfig[BCAST_PATTERN_NUMS_MAX];
STATIC configItem_t gBcastPatternConfigTable[] =
{
    /*name                                            address                                type                        length                             flag*/
    {CONFIG_BCAST_RULE_NAME,         (addr_t)gBcastPatternConfig[0].PatternName,     CONFIG_ITEM_DATA_CHAR,           FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        NULL,              NULL,          0},
    {CONFIG_BCAST_RULE_RINGNAME,     (addr_t)gBcastPatternConfig[0].ringType,        CONFIG_ITEM_DATA_CHAR,           FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,bcastRingNameErrorCheckCB, NULL,          0},
};

STATIC int32_t gBcastSipConfigTableTotal =BCAST_SIP_NUMS_MAX;
STATIC bcastSipConf_t gBcastSipConfig[BCAST_SIP_NUMS_MAX];
STATIC configItem_t gBcastSipConfigTable[] =
{
    /*name                             address                                         type                        length                             flag*/
    {CONFIG_BCAST_SIP_ENABLE,       (addr_t)&gBcastSipConfig[0].Enable,          CONFIG_ITEM_DATA_INT32,             8,                 CONFIG_ITEM_ACCESS_NORMAL,  checkBoxErrorCheckCB,      NULL,          0},
    {CONFIG_BCAST_SIP_NUMBER,       (addr_t)gBcastSipConfig[0].number,           CONFIG_ITEM_DATA_CHAR,        FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_SIP_DTMF,         (addr_t)gBcastSipConfig[0].DTMF,             CONFIG_ITEM_DATA_CHAR,        FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_SIP_DEST,         (addr_t)&gBcastSipConfig[0].destIndex,       CONFIG_ITEM_DATA_INT32,             8,                 CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_SIP_PATTERN,      (addr_t)&gBcastSipConfig[0].patternIndex,    CONFIG_ITEM_DATA_INT32,             8,                 CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_SIP_ACTION,       (addr_t)&gBcastSipConfig[0].action,          CONFIG_ITEM_DATA_INT32,             8,                 CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_SIP_DIRECTION,    (addr_t)&gBcastSipConfig[0].direction,       CONFIG_ITEM_DATA_INT32,             8,                 CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_SIP_PLAYTYPE,     (addr_t)gBcastSipConfig[0].ringType,         CONFIG_ITEM_DATA_CHAR,        FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,  bcastRingNameErrorCheckCB, NULL,          0},
    {CONFIG_BCAST_SIP_REPEATMODE,   (addr_t)&gBcastSipConfig[0].ringMode,        CONFIG_ITEM_DATA_INT32,             8,                 CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_SIP_REMODEVALUE,  (addr_t)&gBcastSipConfig[0].ringModeValue,   CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,              NULL,          0},
};

STATIC int32_t gBcastCommandConfigTableTotal =BCAST_COMMAND_NUMS_MAX;
STATIC bcastCommandConf_t gBcastCommandConfig[BCAST_COMMAND_NUMS_MAX];
STATIC configItem_t gBcastCommandConfigTable[] =
{
    /*name                                         address                                    type                   length                             flag*/
    {CONFIG_BCAST_COMMAND_ENABLE,     (addr_t)&gBcastCommandConfig[0].Enable,          CONFIG_ITEM_DATA_INT32,           8,              CONFIG_ITEM_ACCESS_NORMAL,  checkBoxErrorCheckCB,      NULL,          0},
    {CONFIG_BCAST_COMMAND_NAME,       (addr_t)gBcastCommandConfig[0].name,             CONFIG_ITEM_DATA_CHAR,     FILE_NAME_LEN_MAX,     CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_COMMAND_URL,        (addr_t)gBcastCommandConfig[0].url,              CONFIG_ITEM_DATA_CHAR,     VALUE_LEN_MAX,         CONFIG_ITEM_ACCESS_NORMAL,  bcastCommandUrlCheckCb,    NULL,          0},
    {CONFIG_BCAST_COMMAND_DEST,       (addr_t)&gBcastCommandConfig[0].destIndex,       CONFIG_ITEM_DATA_INT32,           8,              CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_COMMAND_PATTERN,    (addr_t)&gBcastCommandConfig[0].patternIndex,    CONFIG_ITEM_DATA_INT32,           8,              CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_COMMAND_ACTION,     (addr_t)&gBcastCommandConfig[0].action,          CONFIG_ITEM_DATA_INT32,           8,              CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_COMMAND_DIRECTION,  (addr_t)&gBcastCommandConfig[0].direction,       CONFIG_ITEM_DATA_INT32,           8,              CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_COMMAND_PLAYTYPE,   (addr_t)gBcastCommandConfig[0].ringType,         CONFIG_ITEM_DATA_CHAR,     FILE_NAME_LEN_MAX,     CONFIG_ITEM_ACCESS_NORMAL,  bcastRingNameErrorCheckCB, NULL,          0},
    {CONFIG_BCAST_COMMAND_REPEATMODE, (addr_t)&gBcastCommandConfig[0].ringMode,        CONFIG_ITEM_DATA_INT32,           8,              CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
    {CONFIG_BCAST_COMMAND_REMODEVALUE,(addr_t)&gBcastCommandConfig[0].ringModeValue,   CONFIG_ITEM_DATA_INT32,           8,              CONFIG_ITEM_ACCESS_NORMAL,        NULL,                NULL,          0},
};

STATIC configItem_t gBcastTimeConfigTable[] =
{
    /*name                             address                                type                   length                             flag*/
    {CONFIG_BCAST_TIMEPLAN_ENABLE,      (addr_t)offsetof(bcastTimePlanConf_t, enable),           CONFIG_ITEM_DATA_INT32,                 8,                       CONFIG_ITEM_ACCESS_NORMAL,        checkBoxErrorCheckCB,              NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_NAME,        (addr_t)offsetof(bcastTimePlanConf_t, timaPlanName),     CONFIG_ITEM_DATA_STRING,           FILE_NAME_LEN_MAX,            CONFIG_ITEM_ACCESS_NORMAL,        bcastConfigPlanNameCheckCb,        NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_COLOR,       (addr_t)offsetof(bcastTimePlanConf_t, color),            CONFIG_ITEM_DATA_STRING,           TIMEPLAN_COLOR_LEN,            CONFIG_ITEM_ACCESS_NORMAL,                  NULL,                    NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_REPEAT,      (addr_t)offsetof(bcastTimePlanConf_t, repeatType),       CONFIG_ITEM_DATA_INT32,                 8,                       CONFIG_ITEM_ACCESS_NORMAL,        bcastConfigRepeatTypeCheckCb,      NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_REPEATDATE,  (addr_t)offsetof(bcastTimePlanConf_t, repeatDate),       CONFIG_ITEM_DATA_STRING,           TIMEPLAN_REPEATDATE_STR_LEN,  CONFIG_ITEM_ACCESS_NORMAL,        bcastConfigRepeatDateCheckCb,      NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_STARTTIME,   (addr_t)offsetof(bcastTimePlanConf_t, startTime),        CONFIG_ITEM_DATA_STRING,           TIMEPLAN_TIEMSTR_LEN,         CONFIG_ITEM_ACCESS_NORMAL,        bcastConfigTimeCheckCb,            NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_ENDTIME,     (addr_t)offsetof(bcastTimePlanConf_t, endTime),          CONFIG_ITEM_DATA_STRING,           TIMEPLAN_TIEMSTR_LEN,         CONFIG_ITEM_ACCESS_NORMAL,        bcastConfigTimeCheckCb,            NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_DEST,        (addr_t)offsetof(bcastTimePlanConf_t, destIndex),        CONFIG_ITEM_DATA_INT32,                 8,                       CONFIG_ITEM_ACCESS_NORMAL,                  NULL,                    NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_PATTERN,     (addr_t)offsetof(bcastTimePlanConf_t, patternIndex),     CONFIG_ITEM_DATA_INT32,                 8,                       CONFIG_ITEM_ACCESS_NORMAL,                  NULL,                    NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_RING,        (addr_t)offsetof(bcastTimePlanConf_t, ringType),         CONFIG_ITEM_DATA_STRING,           FILE_NAME_LEN_MAX,            CONFIG_ITEM_ACCESS_NORMAL,        bcastRingNameErrorCheckCB,         NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_DIRECTION,   (addr_t)offsetof(bcastTimePlanConf_t, direction),        CONFIG_ITEM_DATA_INT32,                 8,                       CONFIG_ITEM_ACCESS_NORMAL,                  NULL,                    NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_PAUSEDATE,   (addr_t)offsetof(bcastTimePlanConf_t, pauseDate),        CONFIG_ITEM_DATA_STRING,           TIMEPLAN_PAUSEDATE_STR_LEN,   CONFIG_ITEM_ACCESS_NORMAL,        bcastConfigPauseDateCheckCb,       NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_REPEATMODE,  (addr_t)offsetof(bcastTimePlanConf_t, ringMode),         CONFIG_ITEM_DATA_INT32,                 8,                       CONFIG_ITEM_ACCESS_NORMAL,        bcastConfigRepeatModeCheckCb,      NULL,          0},
    {CONFIG_BCAST_TIMEPLAN_REMODEVAL,   (addr_t)offsetof(bcastTimePlanConf_t, ringModeValue),    CONFIG_ITEM_DATA_INT32,                 8,                       CONFIG_ITEM_ACCESS_NORMAL,                  NULL,                    NULL,          0},
};

STATIC configItem_t gBcastTimePlanPauseTable[] = 
{
          /*name                                            address                                                    type                  length          flag            errorCb                       dscp    groupId*/
    {CONFIG_BCAST_TIMEPLAN_PAUSE_NAME,      (addr_t)offsetof(bcastTimePlanPauseConfig_t, name),          CONFIG_ITEM_DATA_STRING,    TIMEPLAN_NAME_MAX_LEN,   1,        bcastConfigPlanNameCheckCb,        NULL,      1},
    {CONFIG_BCAST_TIMEPLAN_PAUSE_STARTTIME, (addr_t)offsetof(bcastTimePlanPauseConfig_t, startTime),     CONFIG_ITEM_DATA_STRING,    TIMEPLAN_TIEMSTR_LEN,    1,        bcastConfigTimeCheckCb,            NULL,      1},
    {CONFIG_BCAST_TIMEPLAN_PAUSE_ENDTIME,   (addr_t)offsetof(bcastTimePlanPauseConfig_t, stopTime),      CONFIG_ITEM_DATA_STRING,    TIMEPLAN_TIEMSTR_LEN,    1,        bcastConfigTimeCheckCb,            NULL,      1},
};


STATIC configItem_t gBcastKeyConfigTable[] =
{
    /*name                                     address                                     type                         length                        flag                         errorCb               dscp     groupId*/
    {CONFIG_BCAST_KEY_SELECT,      (addr_t)offsetof(bcastKeyConfig_t, key),             CONFIG_ITEM_DATA_INT32,       KEY_NAME_LEN,          CONFIG_ITEM_ACCESS_NORMAL,            NULL,                 NULL,       0},
    {CONFIG_BCAST_KEY_TRIGGERMODE, (addr_t)offsetof(bcastKeyConfig_t, triggerMode),     CONFIG_ITEM_DATA_INT32,           8,                 CONFIG_ITEM_ACCESS_NORMAL,            NULL,                 NULL,       0},
    {CONFIG_BCAST_KEY_PLAYMODE,    (addr_t)offsetof(bcastKeyConfig_t, ringMode),        CONFIG_ITEM_DATA_INT32,           8,                 CONFIG_ITEM_ACCESS_NORMAL,    bcastConfigRepeatModeCheckCb, NULL,       0},
    {CONFIG_BCAST_KEY_REMODEVALUE, (addr_t)offsetof(bcastKeyConfig_t, ringModeValue),   CONFIG_ITEM_DATA_INT32,           8,                 CONFIG_ITEM_ACCESS_NORMAL,            NULL,                 NULL,       0},
    {CONFIG_BCAST_KEY_DIRECTION,   (addr_t)offsetof(bcastKeyConfig_t, direction),       CONFIG_ITEM_DATA_INT32,           8,                 CONFIG_ITEM_ACCESS_NORMAL,            NULL,                 NULL,       0},
    {CONFIG_BCAST_KEY_DEST,        (addr_t)offsetof(bcastKeyConfig_t, destIndex),       CONFIG_ITEM_DATA_INT32,           8,                 CONFIG_ITEM_ACCESS_NORMAL,            NULL,                 NULL,       0},
    {CONFIG_BCAST_KEY_PATTERN,     (addr_t)offsetof(bcastKeyConfig_t, patternIndex),    CONFIG_ITEM_DATA_INT32,           8,                 CONFIG_ITEM_ACCESS_NORMAL,            NULL,                 NULL,       0},
    {CONFIG_BCAST_KEY_PROMPTTONE,  (addr_t)offsetof(bcastKeyConfig_t, ringType),        CONFIG_ITEM_DATA_STRING,       FILE_NAME_LEN_MAX,    CONFIG_ITEM_ACCESS_NORMAL,    bcastRingNameErrorCheckCB ,   NULL,       0},
};

STATIC configErrNo_e bcastRingNameErrorCheckCB(const char *value)
{
    if (strlen(value) >= FILE_NAME_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e bcastConfigPlanNameCheckCb(const char *value)
{
    if (strlen(value)>=0 && strlen(value)<TIMEPLAN_NAME_MAX_LEN)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e bcastConfigRepeatTypeCheckCb(const char *value)
{
    if (atoi(value)>=TIME_PLAN_REPAT_NONE && atoi(value)<TIME_PLAN_REPAT_TYPE_MAX)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e bcastConfigRepeatDateCheckCb(const char *value)  
{
    if (value && strlen(value)<TIMEPLAN_REPEATDATE_STR_LEN)
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e bcastConfigPauseDateCheckCb(const char *value)  
{
    if (value && strlen(value)<TIMEPLAN_PAUSEDATE_STR_LEN)
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e bcastConfigTimeCheckCb(const char *value)
{
    return CONF_OK;
}

STATIC configErrNo_e bcastConfigExtraValueCheckCb(const char *value)
{
    int32_t len = 0;
    
    if (value)
    {
        len = strlen(value);
        
        if (0<=len && TIMEPLAN_EXTRA_MAX_LEN>len)
        {
            return CONF_OK;
        }
        else
        {
            return CONF_EVAL_OUT_OF_RANGE;
        }
    }
    return CONF_OK;
}

STATIC configErrNo_e bcastConfigRepeatModeCheckCb(const char *value)
{
    if (atoi(value)>=BC_PLAY_MODE_TIMES && atoi(value)<BC_PLAY_MODE_MAX)
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e bcastCommandUrlCheckCb(const char *value)
{
    if (strlen(value) >= VALUE_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

void bcastTimePlanConfigTakeEffect()
{
    int32_t index = 0;

    while (index < timePlanEntryNum)
    {
        if (timePlanTable[index]->uniqueId <= 0)
        {
            bcastScheduleAdd(index + 1);
        }
        index++;
    }
}

void bcastTimePlanConfigLoseEffect()
{
    int32_t index = 0;
    
    while (timePlanTable[index])
    {
        if (timePlanTable[index]->uniqueId > 0)
        {
            bcastScheduleRemove(index + 1);
            timePlanTable[index]->uniqueId = 0;
        }
        index++;
    }
}

void bcastTimePlanPauseConfigTakeEffect()
{
    int32_t index = 0;

    while (index < timePlanPauseEntryNum)
    {
        if (timePlanPauseTable[index]->pauseId <= 0)
        {
            bcastSchedulePauseAdd(timePlanPauseTable[index]);
        }
        index++;
    }
}

void bcastTimePlanPauseConfigLoseEffect()
{
    int32_t index = 0;

    while (index < timePlanPauseEntryNum)
    {
        if (timePlanPauseTable[index]->pauseId > 0)
        {
            bcastSchedulePauseDel(timePlanPauseTable[index]);
            timePlanPauseTable[index]->pauseId = 0;
        }
        index++;
    }
}

void bcastTimePlanEnable(bool_t enable)
{
    if (enable)
    {
        bcastTimePlanConfigTakeEffect();
    }
    else
    {
        bcastTimePlanConfigLoseEffect();
    }
}

void bcastTimePlanPauseEnable(bool_t enable)
{
    if (enable)
    {
        bcastTimePlanPauseConfigTakeEffect();
    }
    else
    {
        bcastTimePlanPauseConfigLoseEffect();
    }
}

static int32_t gLineinEnableChange = 0;
static int32_t gLineinDestChange = 0;
static int32_t gLineinDirectionChange = 0;
static int32_t gTimeplanEnableChange = 0;
static int32_t gTimeplanPauseEnableChange = 0;

STATIC status_t bcastConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    bcastConf_t *modificationCfg;

    if (NULL == groupCacheAddr)
    {
        return ERROR;
    }

    modificationCfg = (bcastConf_t *)groupCacheAddr;

    if (modificationCfg->timePlanEnable != gBcastConfig.timePlanEnable)
    {
        gTimeplanEnableChange = 1;
    }
    else
    {
        gTimeplanEnableChange = 0;
    }

    if (modificationCfg->timePlanPauseEnable != gBcastConfig.timePlanPauseEnable)
    {
        gTimeplanPauseEnableChange = 1;
    }
    else
    {
        gTimeplanPauseEnableChange = 0;
    }

    if (modificationCfg->lineInMode != gBcastConfig.lineInMode)
    {
        gLineinEnableChange = 1;
    }
    else
    {
        gLineinEnableChange = 0;
    }

    if (modificationCfg->lineinDestIndex != gBcastConfig.lineinDestIndex)
    {
        gLineinDestChange = 1;
    }
    else
    {
        gLineinDestChange = 0;
    }
    if (modificationCfg->lineinDirection != gBcastConfig.lineinDirection)
    {
        gLineinDirectionChange = 1;
    }
    else
    {
        gLineinDirectionChange = 0;
    }

    return OK;
}

STATIC status_t bcastConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (gLineinEnableChange || gLineinDestChange || gLineinDirectionChange)
    {
        bcastLineinConfChange();
    }

    if (gTimeplanEnableChange)
    {
        bcastTimePlanEnable(gBcastConfig.timePlanEnable);
    }
    
    if (gTimeplanPauseEnableChange)
    {
        bcastTimePlanPauseEnable(gBcastConfig.timePlanPauseEnable);
    }
    return OK;
}

STATIC configGroup_t bcastConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)bcastConfigGroupModifyCb, 
    (configGroupPreModifyCb)bcastConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)bcastConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void bcastConfigInitByDefault()
{
    memset(&gBcastConfig, 0, sizeof(bcastConf_t));
    gBcastConfig.sipEnable = 1;
    gBcastConfig.lineInMode = 2;
    gBcastConfig.lineinDirection = 0;
    gBcastConfig.commandEnable = 1;
    gBcastConfig.timePlanEnable = 1;
    gBcastConfig.timePlanPauseEnable = 0;
}


STATIC status_t bcastDestConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastDestConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastDestConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC configGroup_t bcastDestConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)bcastDestConfigGroupModifyCb, 
    (configGroupPreModifyCb)bcastDestConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)bcastDestConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void bcastDestConfigInitByDefault()
{
    memset(&gBcastDestConfig, 0, (BCAST_DEST_NUMS_MAX*sizeof(bcastDestConf_t)));
    int32_t i = 0;
    for (i=0; i<BCAST_DEST_NUMS_MAX; i++)
    {
        gBcastDestConfig[i].codec = 1;
        gBcastDestConfig[i].port = 0;
        snprintf(gBcastDestConfig[i].destName, sizeof(gBcastDestConfig[i].destName), "mcast%d", i+1);
    }
}


STATIC status_t bcastPatternConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastPatternConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastPatternConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC configGroup_t bcastPatternConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)bcastPatternConfigGroupModifyCb, 
    (configGroupPreModifyCb)bcastPatternConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)bcastPatternConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void bcastPatternConfigInitByDefault()
{
    memset(&gBcastPatternConfig, 0, (BCAST_PATTERN_NUMS_MAX*sizeof(bcastPatternConf_t)));
    int32_t i = 0;
    for (i=0; i<BCAST_PATTERN_NUMS_MAX; i++)
    {
        snprintf(gBcastPatternConfig[i].PatternName, sizeof(gBcastPatternConfig[i].PatternName), "pattern%d", i+1);
    }
}

STATIC status_t bcastSipConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastSipConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastSipConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC configGroup_t bcastSipConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)bcastSipConfigGroupModifyCb, 
    (configGroupPreModifyCb)bcastSipConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)bcastSipConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void bcastSipConfigInitByDefault()
{
    memset(&gBcastSipConfig, 0, (BCAST_SIP_NUMS_MAX*sizeof(bcastSipConf_t)));

    int32_t i = 0;
    for (i=0; i<BCAST_SIP_NUMS_MAX; i++)
    {
        gBcastSipConfig[i].Enable = 0;
        gBcastSipConfig[i].direction = 0;
        gBcastSipConfig[i].destIndex = 0;
        gBcastSipConfig[i].patternIndex = 1;
        gBcastSipConfig[i].action = 0;
        gBcastSipConfig[i].ringMode = 0;
        gBcastSipConfig[i].ringModeValue = 0;
    }
}

STATIC status_t bcastCommandConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t bcastCommandConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t bcastCommandConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC configGroup_t bcastCommandConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)bcastCommandConfigGroupModifyCb, 
    (configGroupPreModifyCb)bcastCommandConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)bcastCommandConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void bcastCommandConfigInitByDefault()
{
    int32_t i = 0;
    int32_t supportLineIn = FALSE;

    memset(&gBcastCommandConfig, 0, (BCAST_COMMAND_NUMS_MAX*sizeof(bcastCommandConf_t)));

    supportLineIn = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_LINE_IN);
    
    for (i=0; i<BCAST_COMMAND_NUMS_MAX; i++)
    {        
        if (supportLineIn && i==0)
        {
            gBcastCommandConfig[i].Enable = 1;
            uStrSafeCopy(gBcastCommandConfig[i].url, VALUE_LEN_MAX, "playLinein");
            gBcastCommandConfig[i].direction = 1;
            gBcastCommandConfig[i].action = BC_ACTION_LINEIN_ON;
        }
        else if (supportLineIn && i==1)
        {
            gBcastCommandConfig[i].Enable = 1;
            uStrSafeCopy(gBcastCommandConfig[i].url, VALUE_LEN_MAX, "stopLinein");
            gBcastCommandConfig[i].direction = 1;
            gBcastCommandConfig[i].action = BC_ACTION_LINEIN_OFF;
        }
        else
        {
            gBcastCommandConfig[i].Enable = 0;
            gBcastCommandConfig[i].direction = 0;
            gBcastCommandConfig[i].destIndex = 0;
            gBcastCommandConfig[i].patternIndex = 1;
            gBcastCommandConfig[i].action = 0;
            gBcastCommandConfig[i].ringMode = 0;
            gBcastCommandConfig[i].ringModeValue = 0;
        }
    }
}

STATIC status_t bcastCheckTimePlan(int32_t index, bcastTimePlanConf_t *timePlan)
{
    int32_t i = 0;
    char dateList[32][4];
    int32_t dateNum = 0;
    int32_t date = 0;

    memset(dateList, 0, sizeof(dateList));
    if (NULL == timePlan)
    {
        return ERROR;
    }

    if (index>=timePlanEntryNum || index<0)
    {
        return ERROR;
    }

    if (timePlanEntryNum > BCAST_TIMEPLAN_NUMS_MAX)
    {
        configErrNoSet(CONF_ETIMEPLAN_UP_TO_MAX);
        return ERROR;  
    }

    dateNum = uStrListGet(timePlan->repeatDate, dateList, 32, 4, ';');
    if (TIME_PLAN_REPAT_MONTHLY==timePlan->repeatType || TIME_PLAN_REPAT_NONE==timePlan->repeatType)
    {
        if (dateNum>31 || dateNum<1)
        {
            configErrNoSet(CONF_ETIMEPLAN_DATE_DEFECT);
            return ERROR;
        }

        for (i=0; i<dateNum; i++)
        {
            date = atoi(dateList[i]);
            if (date<1 || date>31)
            {
                configErrNoSet(CONF_ETIMEPLAN_DATE_DEFECT);
                return ERROR;
            }
        }
    }
    else if (TIME_PLAN_REPAT_WEEKLY==timePlan->repeatType)
    {
        if (dateNum > 7 || dateNum<1)
        {
            configErrNoSet(CONF_ETIMEPLAN_DATE_DEFECT);
            return ERROR;
        }

        for (i=0; i<dateNum; i++)
        {
            date = atoi(dateList[i]);
            if (date<0 || date>6)
            {
                configErrNoSet(CONF_ETIMEPLAN_DATE_DEFECT);
                return ERROR;
            }
        }
    }

    for(i=0; i<timePlanEntryNum; i++)
    {
        if (i!=index && timePlanTable[i] && timePlanTable[i]->repeatType==timePlan->repeatType 
            && timePlanTable[i]->repeatDate && 0==strcmp(timePlanTable[i]->repeatDate, timePlan->repeatDate)
            && (timePlanTable[i]->startTime && 0==strcmp(timePlanTable[i]->startTime,timePlan->startTime)) 
            && (timePlanTable[i]->endTime && 0==strcmp(timePlanTable[i]->endTime,timePlan->endTime)))
        {
            configErrNoSet(CONF_ETIMEPLAN_ALREADY_EXIST);
            return ERROR;
        }
    }

    return OK;
}

STATIC status_t bcastTimePlanConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    bcastTimePlanConf_t *group = (bcastTimePlanConf_t *)groupCacheAddr;
    status_t ret = OK;

    if (dataTableIndex>=timePlanEntryNum || dataTableIndex<0)
    {
        return ERROR;
    }
    ret = bcastCheckTimePlan(dataTableIndex, group);

    return ret;
}

STATIC status_t bcastTimePlanConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex>=timePlanEntryNum || dataTableIndex<0)
    {
        return ERROR;
    }

    if (timePlanTable[dataTableIndex])
    {
        bcastScheduleConfChange(dataTableIndex+1);
    }

    return OK;
}

STATIC int32_t bcastTimePlanConfigGroupAddCb()
{
    if ((timePlanEntryNum>=0) && (timePlanEntryNum<=BCAST_TIMEPLAN_NUMS_MAX-1))
    {
        timePlanEntryNum++;
        return timePlanEntryNum;
    }
    return -1;
}

STATIC void bcastTimePlanTableDestroyCb(addr_t dataTable)
{
    bcastTimePlanConf_t *tmp = NULL;

    tmp = (bcastTimePlanConf_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->startTime);
        uFree(tmp->endTime);
        uFree(tmp->repeatDate);
        uFree(tmp->timaPlanName);
        uFree(tmp->ringType);
        uFree(tmp->pauseDate);
        uFree(tmp);
    }
}

STATIC status_t bcastTimePlanConfigGroupDeleteCb(int32_t dataTableIndex)
{
    int32_t i = 0;

    dataTableIndex -= 1;
    if ((dataTableIndex>=0) && (dataTableIndex<timePlanEntryNum))
    {
        if (NULL != timePlanTable[dataTableIndex])
        {
            bcastScheduleRemove(dataTableIndex+1);
            bcastTimePlanTableDestroyCb(timePlanTable[dataTableIndex]);
            timePlanTable[dataTableIndex] = NULL;
        }

        for (i=dataTableIndex+1; i<timePlanEntryNum; i++)
        {
            timePlanTable[i-1] = timePlanTable[i];
            timePlanTable[i] = NULL;
        }
 
        timePlanEntryNum--;
        return OK;
    }
    
    return ERROR;
}

STATIC status_t bcastTimePlanConfigGroupClearCb()
{
    int32_t i = 0;

    for (i=0; i<timePlanEntryNum; i++)
    {
        if (NULL != timePlanTable[i])
        {
            bcastScheduleRemove(i+1);
            bcastTimePlanTableDestroyCb(timePlanTable[i]);
            timePlanTable[i] = NULL;
        }
    }

    timePlanEntryNum = 0;

    return OK;
}

int32_t bcastTimePlanConfigTotalNumberGetCb()
{
    return timePlanEntryNum;
}

STATIC void bcastTimePlanPauseTableDestroyCb(addr_t dataTable)
{
    bcastTimePlanPauseConfig_t *tmp = NULL;

    tmp = (bcastTimePlanPauseConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->name);
        uFree(tmp->startTime);
        uFree(tmp->stopTime);
        uFree(tmp);
    }
}

STATIC status_t bcastCheckTimePlanPause(int32_t index, bcastTimePlanPauseConfig_t *timePlanPause)
{
    int32_t i = 0;
    
    if (NULL==timePlanPause || NULL==timePlanPause->startTime || NULL==timePlanPause->stopTime)
    {
        return ERROR;
    }
    
    if (index>=timePlanPauseEntryNum || index<0)
    {
        return ERROR;
    }
    
    if (timePlanPauseEntryNum > BCAST_TIMEPLAN_NUMS_MAX)
    {
        configErrNoSet(CONF_ETIMEPLANPAUSE_UP_TO_MAX);
        return ERROR;
    }

    for(i=0; i<timePlanPauseEntryNum; i++)
    {
        if (i!=index && timePlanPauseTable[i] 
            && 0 == strcmp(timePlanPauseTable[i]->stopTime, timePlanPause->stopTime)
            && 0 == strcmp(timePlanPauseTable[i]->startTime, timePlanPause->startTime))
        {
            configErrNoSet(CONF_ETIMEPLANPAUSE_ALREADY_EXIST);
            return ERROR;
        }
    }
    
    return OK;
}

STATIC status_t bcastTimePlanPauseConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    bcastTimePlanPauseConfig_t *group = (bcastTimePlanPauseConfig_t *)groupCacheAddr;
    status_t ret = OK;
    
    if (dataTableIndex>=timePlanPauseEntryNum || dataTableIndex<0)
    {
        return ERROR;
    }

    ret = bcastCheckTimePlanPause(dataTableIndex, group);

    return ret;
}

STATIC status_t bcastTimePlanPauseConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex>=timePlanPauseEntryNum || dataTableIndex<0)
    {
        return ERROR;
    }

    if (NULL == timePlanPauseTable[dataTableIndex])
    {
        return OK;
    }

    if (timePlanPauseTable[dataTableIndex]->pauseId > 0)
    {
        bcastSchedulePauseDel(timePlanPauseTable[dataTableIndex]);
        timePlanPauseTable[dataTableIndex]->pauseId = 0;
    }
    return OK;
}

STATIC status_t bcastTimePlanPauseConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex>=timePlanPauseEntryNum || dataTableIndex<0)
    {
        return ERROR;
    }
    
    if (NULL == timePlanPauseTable[dataTableIndex])
    {
        return ERROR;
    }
    bcastSchedulePauseAdd(timePlanPauseTable[dataTableIndex]);
    return OK;
}

STATIC int32_t bcastTimePlanPauseConfigGroupAddCb()
{
    if ((timePlanPauseEntryNum>=0) && (timePlanPauseEntryNum<=BCAST_TIMEPLAN_NUMS_MAX-1))
    {
        timePlanPauseEntryNum++;
        return timePlanPauseEntryNum;
    }
    return -1;
}

STATIC status_t bcastTimePlanPauseConfigGroupDeleteCb(int32_t dataTableIndex)
{
    int32_t i = 0;

    dataTableIndex -= 1;
    if ((dataTableIndex>=0) && (dataTableIndex<timePlanPauseEntryNum))
    {
        if (NULL != timePlanPauseTable[dataTableIndex])
        {            
            bcastSchedulePauseDel(timePlanPauseTable[dataTableIndex]);
            bcastTimePlanPauseTableDestroyCb(timePlanPauseTable[dataTableIndex]);
            timePlanPauseTable[dataTableIndex] = NULL;
        }

        for (i=dataTableIndex+1; i<timePlanPauseEntryNum; i++)
        {
            timePlanPauseTable[i-1] = timePlanPauseTable[i];
            timePlanPauseTable[i] = NULL;
        }

        timePlanPauseEntryNum--;
        return OK;
    }
    
    return ERROR;
}

STATIC status_t bcastTimePlanPauseConfigGroupClearCb()
{
    int32_t i = 0;

    for (i=0; i<timePlanPauseEntryNum; i++)
    {
        if (NULL != timePlanPauseTable[i])
        {
            bcastSchedulePauseDel(timePlanPauseTable[i]);
            bcastTimePlanPauseTableDestroyCb(timePlanPauseTable[i]);
            timePlanPauseTable[i] = NULL;
        }
    }

    timePlanPauseEntryNum = 0;
    return OK;
}

int32_t bcastTimePlanPauseTotalNumberGet()
{
    return timePlanPauseEntryNum;
}

STATIC configGroup_t bcastTimePlanConfigGroupTable[] =
{
    {0, FALSE,
    (configGroupModifyCb)bcastTimePlanConfigGroupModifyCb, 
    NULL,
    (configGroupPostModifyCb)bcastTimePlanConfigGroupPostModifyCb,
    (configGroupAddCb)bcastTimePlanConfigGroupAddCb,
    (configGroupDeleteCb)bcastTimePlanConfigGroupDeleteCb,
    (configGroupClearCb)bcastTimePlanConfigGroupClearCb,
    (configGroupTotalNumberGetCb)bcastTimePlanConfigTotalNumberGetCb,
    },
    {1, FALSE,
    (configGroupModifyCb)bcastTimePlanPauseConfigGroupModifyCb, 
    (configGroupPreModifyCb)bcastTimePlanPauseConfigGroupPreModifyCb,
    (configGroupPostModifyCb)bcastTimePlanPauseConfigGroupPostModifyCb,
    (configGroupAddCb)bcastTimePlanPauseConfigGroupAddCb,
    (configGroupDeleteCb)bcastTimePlanPauseConfigGroupDeleteCb,
    (configGroupClearCb)bcastTimePlanPauseConfigGroupClearCb,
    (configGroupTotalNumberGetCb)bcastTimePlanPauseTotalNumberGet,
    },
};

STATIC void bcastTimePlanConfigInitByDefault(int32_t groupId)
{
    memset(timePlanTable, 0, sizeof(bcastTimePlanConf_t *) * BCAST_TIMEPLAN_NUMS_MAX);
}

STATIC addr_t bcastTimePlanTableCopyCb(int32_t groupId, int32_t index)
{
    bcastTimePlanConf_t *dataTable;

    dataTable = (bcastTimePlanConf_t *)uMalloc(sizeof(bcastTimePlanConf_t));
    if (NULL == dataTable)
    {
        return NULL;
    }
    if (index>=0 && index<timePlanEntryNum && NULL!=timePlanTable[index])
    {
        dataTable->enable = timePlanTable[index]->enable;
        dataTable->repeatType = timePlanTable[index]->repeatType;
        dataTable->repeatDate = uStrGetCopy(timePlanTable[index]->repeatDate);
        dataTable->startTime = uStrGetCopy(timePlanTable[index]->startTime);
        dataTable->endTime = uStrGetCopy(timePlanTable[index]->endTime);
        dataTable->timaPlanName = uStrGetCopy(timePlanTable[index]->timaPlanName);
        dataTable->ringType = uStrGetCopy(timePlanTable[index]->ringType);
        dataTable->pauseDate = uStrGetCopy(timePlanTable[index]->pauseDate);
        dataTable->destIndex = timePlanTable[index]->destIndex;
        dataTable->patternIndex = timePlanTable[index]->patternIndex;
        dataTable->ringMode = timePlanTable[index]->ringMode;
        dataTable->ringModeValue = timePlanTable[index]->ringModeValue;
    }

    return (addr_t)dataTable;
}

STATIC void bcastTimePlanPauseConfigInitByDefault(int32_t groupId)
{
    memset(timePlanPauseTable, 0, sizeof(bcastTimePlanPauseConfig_t *) * BCAST_TIMEPLAN_NUMS_MAX);
}

STATIC addr_t bcastTimePlanPauseTableCopyCb(int32_t groupId, int32_t index)
{
    bcastTimePlanPauseConfig_t *dataTable;

    dataTable = (bcastTimePlanPauseConfig_t *)uMalloc(sizeof(bcastTimePlanPauseConfig_t));
    if (NULL == dataTable)
    {
        return NULL;
    }
    if (index>=0 && index<timePlanEntryNum && NULL!=timePlanPauseTable[index])
    {
        dataTable->startTime = uStrGetCopy(timePlanPauseTable[index]->startTime);
        dataTable->stopTime = uStrGetCopy(timePlanPauseTable[index]->stopTime);
        dataTable->name = uStrGetCopy(timePlanPauseTable[index]->name);
    }

    return (addr_t)dataTable;
}

STATIC status_t bcastCheckKeyInfo(int32_t index, bcastKeyConfig_t *keyInfo)
{
    int32_t i = 0;
    char dateList[32][4];
    int32_t dateNum = 0;
    int32_t date = 0;

    memset(dateList, 0, sizeof(dateList));
    if (NULL == keyInfo)
    {
        return ERROR;
    }

    if (index>=bcastKeyEntryNum || index<0)
    {
        return ERROR;
    }

    if (bcastKeyEntryNum > BCAST_KEY_NUMS_MAX)
    {
        configErrNoSet(CONF_ETIMEPLAN_UP_TO_MAX);
        return ERROR;  
    }
    for(i=0; i<bcastKeyEntryNum; i++)
    {
        if (i!=index && bcastKeyTable[i])
        {
            if(-1 != bcastKeyTable[i]->key)
            {
                if(bcastKeyTable[i]->key == keyInfo->key)
                {
                    configErrNoSet(CONF_EVAL_INVALID);
                    return ERROR;
                }
            }
        }
    }

    return OK;
}

STATIC void bcastKeyTableDestroyCb(addr_t dataTable)
{
    bcastKeyConfig_t *tmp = NULL;

    tmp = (bcastKeyConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->ringType);
        uFree(tmp);
    }
}

STATIC status_t bcastKeyConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    bcastKeyConfig_t *group = (bcastKeyConfig_t *)groupCacheAddr;
    status_t ret = OK;

    if (dataTableIndex>=bcastKeyEntryNum || dataTableIndex<0)
    {
        return ERROR;
    }
    ret = bcastCheckKeyInfo(dataTableIndex, group);
    return ret;
}

STATIC status_t bcastKeyConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC int32_t bcastKeyConfigGroupAddCb()
{
    if ((bcastKeyEntryNum>=0) && (bcastKeyEntryNum<=BCAST_KEY_NUMS_MAX-1))
    {
        bcastKeyEntryNum++;
        return bcastKeyEntryNum;
    }
    return -1;
}

STATIC status_t bcastKeyConfigGroupDeleteCb(int32_t dataTableIndex)
{
    int32_t i = 0;

    dataTableIndex -= 1;
    if ((dataTableIndex>=0) && (dataTableIndex<bcastKeyEntryNum))
    {
        if (NULL != bcastKeyTable[dataTableIndex])
        {
            bcastKeyTableDestroyCb(bcastKeyTable[dataTableIndex]);
            bcastKeyTable[dataTableIndex] = NULL;
        }

        for (i=dataTableIndex+1; i<bcastKeyEntryNum; i++)
        {
            bcastKeyTable[i-1] = bcastKeyTable[i];
            bcastKeyTable[i] = NULL;
        }
 
        bcastKeyEntryNum--;
        return OK;
    }
    
    return ERROR;
}

int32_t bcastKeyConfigTotalNumberGet()
{
    return bcastKeyEntryNum;
}

STATIC void bcastKeyConfigInitByDefault(int32_t groupId)
{
    memset(bcastKeyTable, 0, sizeof(bcastKeyConfig_t *) * BCAST_KEY_NUMS_MAX);
}

STATIC addr_t bcastKeyTableCopyCb(int32_t groupId, int32_t index)
{
    bcastKeyConfig_t *dataTable;

    dataTable = (bcastKeyConfig_t *)uMalloc(sizeof(bcastKeyConfig_t));
    if (NULL == dataTable)
    {
        return NULL;
    }
    if (index>=0 && index<bcastKeyEntryNum && NULL!=bcastKeyTable[index])
    {
        dataTable->key = bcastKeyTable[index]->key;
        dataTable->triggerMode = bcastKeyTable[index]->triggerMode;
        dataTable->ringMode = bcastKeyTable[index]->ringMode;
        dataTable->ringModeValue = bcastKeyTable[index]->ringModeValue;
        dataTable->direction = bcastKeyTable[index]->direction;
        dataTable->destIndex = bcastKeyTable[index]->destIndex;
        dataTable->patternIndex = bcastKeyTable[index]->patternIndex;
        dataTable->ringType = uStrGetCopy(bcastKeyTable[index]->ringType);
    }

    return (addr_t)dataTable;
}

STATIC configGroup_t bcastKeyConfigGroupTable[] = 
{
    {0, FALSE,
    (configGroupModifyCb)bcastKeyConfigGroupModifyCb, 
    NULL,
    (configGroupPostModifyCb)bcastKeyConfigGroupPostModifyCb,
    (configGroupAddCb)bcastKeyConfigGroupAddCb,
    (configGroupDeleteCb)bcastKeyConfigGroupDeleteCb,
    NULL,
    (configGroupTotalNumberGetCb)bcastKeyConfigTotalNumberGet,
    },
};

status_t bcastConfigInit()
{
    moduleConfigRegistry_t bcastRegistry;
    moduleAliasInfo_t moduleAlias;

    memset(&moduleAlias, 0, sizeof(moduleAlias));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    snprintf(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), "%s", CONFIG_BCAST_MODULE);
    snprintf(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), "%s", "");
    snprintf(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), "%s", "");
    
     bcastRegistry.dataTable = (addr_t)&gBcastConfig;
     bcastRegistry.dataTableSize = sizeof(bcastConf_t);
     bcastRegistry.dataTableTotal = &gBcastConfigTableTotal;
     bcastRegistry.itemTable = gBcastConfigTable;
     bcastRegistry.itemTotal = sizeof(gBcastConfigTable)/sizeof(configItem_t);
     bcastRegistry.groupTable = bcastConfigGroupTable;
     bcastRegistry.groupTotal = sizeof(bcastConfigGroupTable)/sizeof(configGroup_t);
     
     bcastRegistry.initByDefault = bcastConfigInitByDefault;
     bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;
     
     if (moduleConfigRegister(&bcastRegistry) != OK)
     {
         logWarn(bcastConfigLogName, "%s: bcast config register to config module error!\n", __FUNCTION__);
         return ERROR;
     }

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_DEST_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_DEST_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), CONFIG_BCAST_MODULE);
    uStrSafeCopy(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), CONFIG_BCAST_DEST_LIST);
    uStrSafeCopy(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), CONFIG_BCAST_DEST_PREFIX);

    bcastRegistry.dataTable = (addr_t)&gBcastDestConfig;
    bcastRegistry.dataTableSize = sizeof(bcastDestConf_t);
    bcastRegistry.dataTableTotal = &gBcastDestConfigTableTotal;
    bcastRegistry.itemTable = gBcastDestConfigTable;
    bcastRegistry.itemTotal = sizeof(gBcastDestConfigTable)/sizeof(configItem_t);
    bcastRegistry.groupTable = bcastDestConfigGroupTable;
    bcastRegistry.groupTotal = sizeof(bcastDestConfigGroupTable)/sizeof(configGroup_t);
    bcastRegistry.initByDefault = bcastDestConfigInitByDefault;
    bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;

    if (OK != moduleConfigRegister(&bcastRegistry))
    {
        logWarn(bcastConfigLogName, "bcast dest config register error!\n");
        return ERROR;
    }

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_RULE_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_RULE_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), CONFIG_BCAST_MODULE);
    uStrSafeCopy(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), CONFIG_BCAST_RULE_LIST);
    uStrSafeCopy(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), CONFIG_BCAST_RULE_PREFIX);

    bcastRegistry.dataTable = (addr_t)&gBcastPatternConfig;
    bcastRegistry.dataTableSize = sizeof(bcastPatternConf_t);
    bcastRegistry.dataTableTotal = &gBcastPatternConfigTableTotal;
    bcastRegistry.itemTable = gBcastPatternConfigTable;
    bcastRegistry.itemTotal = sizeof(gBcastPatternConfigTable)/sizeof(configItem_t);
    bcastRegistry.groupTable = bcastPatternConfigGroupTable;
    bcastRegistry.groupTotal = sizeof(bcastPatternConfigGroupTable)/sizeof(configGroup_t);
    bcastRegistry.initByDefault = bcastPatternConfigInitByDefault;
    bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;

    if (OK != moduleConfigRegister(&bcastRegistry))
    {
        logWarn(bcastConfigLogName, "bcast pattern config register error!\n");
        return ERROR;
    }

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_SIP_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_SIP_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), CONFIG_BCAST_MODULE);
    uStrSafeCopy(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), CONFIG_BCAST_SIP_LIST);
    uStrSafeCopy(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), CONFIG_BCAST_SIP_PREFIX);

    bcastRegistry.dataTable = (addr_t)&gBcastSipConfig;
    bcastRegistry.dataTableSize = sizeof(bcastSipConf_t);
    bcastRegistry.dataTableTotal = &gBcastSipConfigTableTotal;
    bcastRegistry.itemTable = gBcastSipConfigTable;
    bcastRegistry.itemTotal = sizeof(gBcastSipConfigTable)/sizeof(configItem_t);
    bcastRegistry.groupTable = bcastSipConfigGroupTable;
    bcastRegistry.groupTotal = sizeof(bcastSipConfigGroupTable)/sizeof(configGroup_t);
    bcastRegistry.initByDefault = bcastSipConfigInitByDefault;
    bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;

    if (OK != moduleConfigRegister(&bcastRegistry))
    {
        logWarn(bcastConfigLogName, "bcast sip config register error!\n");
        return ERROR;
    }

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_COMMAND_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_COMMAND_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), CONFIG_BCAST_MODULE);
    uStrSafeCopy(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), CONFIG_BCAST_COMMAND_LIST);
    uStrSafeCopy(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), CONFIG_BCAST_COMMAND_PREFIX);

    bcastRegistry.dataTable = (addr_t)&gBcastCommandConfig;
    bcastRegistry.dataTableSize = sizeof(bcastCommandConf_t);
    bcastRegistry.dataTableTotal = &gBcastCommandConfigTableTotal;
    bcastRegistry.itemTable = gBcastCommandConfigTable;
    bcastRegistry.itemTotal = sizeof(gBcastCommandConfigTable)/sizeof(configItem_t);
    bcastRegistry.groupTable = bcastCommandConfigGroupTable;
    bcastRegistry.groupTotal = sizeof(bcastCommandConfigGroupTable)/sizeof(configGroup_t);
    bcastRegistry.initByDefault = bcastCommandConfigInitByDefault;
    bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;

    if (OK != moduleConfigRegister(&bcastRegistry))
    {
        logWarn(bcastConfigLogName, "bcast command config register error!\n");
        return ERROR;
    }

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_TIMEPLAN_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_TIMEPLAN_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), CONFIG_BCAST_MODULE);
    uStrSafeCopy(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), CONFIG_BCAST_TIMEPLAN_LIST);
    uStrSafeCopy(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), CONFIG_BCAST_TIMEPLAN_PREFIX);

    bcastRegistry.itemTable = gBcastTimeConfigTable;
    bcastRegistry.itemTotal = sizeof(gBcastTimeConfigTable)/sizeof(configItem_t);
    bcastRegistry.dataTable = (addr_t)timePlanTable;
    bcastRegistry.dataTableTotal = &timePlanEntryNum;
    bcastRegistry.dataTableSize = sizeof(bcastTimePlanConf_t);
    bcastRegistry.groupTable = &bcastTimePlanConfigGroupTable[0];
    bcastRegistry.groupTotal = sizeof(bcastTimePlanConfigGroupTable[0])/sizeof(configGroup_t);
    bcastRegistry.initByDefault = bcastTimePlanConfigInitByDefault;
    bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;
    bcastRegistry.dataTableCopyCb = bcastTimePlanTableCopyCb;
    bcastRegistry.dataTableDestoryCb = bcastTimePlanTableDestroyCb;
    bcastRegistry.isDyncList = TRUE;
    bcastRegistry.dataTableMax = BCAST_TIMEPLAN_NUMS_MAX;

    if (OK != moduleConfigRegister(&bcastRegistry))
    {
        logWarn(bcastConfigLogName, "bcast time plan config register error!\n");
        return ERROR;
    }

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_TIMEPLAN_PAUSE_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_TIMEPLAN_PAUSE_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), CONFIG_BCAST_MODULE);
    uStrSafeCopy(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), CONFIG_BCAST_TIMEPLAN_PAUSE_LIST);
    uStrSafeCopy(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), CONFIG_BCAST_TIMEPLAN_PAUSE_PREFIX);
    bcastRegistry.itemTable = gBcastTimePlanPauseTable;
    bcastRegistry.itemTotal = sizeof(gBcastTimePlanPauseTable)/sizeof(configItem_t);
    bcastRegistry.dataTable = (addr_t)timePlanPauseTable;
    bcastRegistry.dataTableTotal = &timePlanPauseEntryNum;
    bcastRegistry.dataTableSize = sizeof(bcastTimePlanPauseConfig_t);
    bcastRegistry.groupTable = &bcastTimePlanConfigGroupTable[1];
    bcastRegistry.groupTotal = sizeof(bcastTimePlanConfigGroupTable[1])/sizeof(configGroup_t);
    bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;
    bcastRegistry.initByDefault = bcastTimePlanPauseConfigInitByDefault;
    bcastRegistry.isDyncList = TRUE;
    bcastRegistry.dataTableMax = BCAST_TIMEPLAN_NUMS_MAX;
    bcastRegistry.dataTableCopyCb = bcastTimePlanPauseTableCopyCb;
    bcastRegistry.dataTableDestoryCb = bcastTimePlanPauseTableDestroyCb;

    if (OK != moduleConfigRegister(&bcastRegistry))
    {
        logWarn(bcastConfigLogName, "bcast time plan pause config register error!\n");
        return ERROR;
    }

    memset(&bcastRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_BCAST_KEY_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_BCAST_KEY_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(bcastRegistry.moduleName, sizeof(bcastRegistry.moduleName), CONFIG_BCAST_MODULE);
    uStrSafeCopy(bcastRegistry.subModuleName, sizeof(bcastRegistry.subModuleName), CONFIG_BCAST_KEY_LIST);
    uStrSafeCopy(bcastRegistry.prefix, sizeof(bcastRegistry.prefix), CONFIG_BCAST_KEY_PREFIX);

    bcastRegistry.itemTable = gBcastKeyConfigTable;
    bcastRegistry.itemTotal = sizeof(gBcastKeyConfigTable)/sizeof(configItem_t);
    bcastRegistry.dataTable = (addr_t)bcastKeyTable;
    bcastRegistry.dataTableTotal = &bcastKeyEntryNum;
    bcastRegistry.dataTableSize = sizeof(bcastKeyConfig_t);
    bcastRegistry.groupTable = &bcastKeyConfigGroupTable[0];
    bcastRegistry.groupTotal = sizeof(bcastKeyConfigGroupTable[0])/sizeof(configGroup_t);
    bcastRegistry.initByDefault = bcastKeyConfigInitByDefault;
    bcastRegistry.initState = MODULE_CONFIG_INIT_NONE;
    bcastRegistry.dataTableCopyCb = bcastKeyTableCopyCb;
    bcastRegistry.dataTableDestoryCb = bcastKeyTableDestroyCb;
    bcastRegistry.isDyncList = TRUE;
    bcastRegistry.dataTableMax = BCAST_KEY_NUMS_MAX;

    if (OK != moduleConfigRegister(&bcastRegistry))
    {
        logWarn(bcastConfigLogName, "bcast key config register error!\n");
        return ERROR;
    }
    return OK;
}

status_t bcastConfigUnInit()
{
    moduleConfigUnregister(CONFIG_BCAST_MODULE, CONFIG_BCAST_DEST_LIST);
    moduleConfigUnregister(CONFIG_BCAST_MODULE, CONFIG_BCAST_RULE_LIST);
    moduleConfigUnregister(CONFIG_BCAST_MODULE, CONFIG_BCAST_SIP_LIST);
    moduleConfigUnregister(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST);
    moduleConfigUnregister(CONFIG_BCAST_MODULE, CONFIG_BCAST_KEY_LIST);
    return OK;
}

bcastDestConf_t *bcastConfDestInfoGetByIndex(int32_t index, bcastDestConf_t *destInfo)
{
    if (index<=0 || index>gBcastDestConfigTableTotal)
    {
        return NULL;
    }
    
    if (destInfo)
    {
        memcpy(destInfo, &gBcastDestConfig[index-1], sizeof(bcastDestConf_t));
    }
    
    return &gBcastDestConfig[index-1];
}

bcastPatternConf_t *bcastConfPatternInfoGetByIndex(int32_t index, bcastPatternConf_t *patternInfo)
{
    if (index<=0 || index>gBcastPatternConfigTableTotal)
    {
        return NULL;
    }
    
    if (patternInfo)
    {
        memcpy(patternInfo, &gBcastPatternConfig[index-1], sizeof(bcastPatternConf_t));
    }
    
    return &gBcastPatternConfig[index-1];
}

int32_t bcastConfigSipEnableGet()
{
    return gBcastConfig.sipEnable;
}

int32_t bcastConfSipListNumGet()
{
    return gBcastSipConfigTableTotal;
}

bcastSipConf_t *bcastConfSipInfoGetByIndex(int32_t index, bcastSipConf_t *sipInfo)
{
    if (index<=0 || index>gBcastSipConfigTableTotal)
    {
        return NULL;
    }
    
    if (sipInfo)
    {
        memcpy(sipInfo, &gBcastSipConfig[index-1], sizeof(bcastSipConf_t));
    }
    
    return &gBcastSipConfig[index-1];
}

int32_t bcastConfigTimePlanEnableGet()
{
    return gBcastConfig.timePlanEnable;
}

int32_t bcastConfTimeplanNumGet()
{
    return timePlanEntryNum;
}

int32_t bcastConfTimeplanPauseNumGet()
{
    return timePlanPauseEntryNum;
}

bcastTimePlanConf_t *bcastConfTimeplanInfoGetByIndex(int32_t index, bcastTimePlanConf_t *timePlanInfo)
{
    if (index<=0 || index>timePlanEntryNum)
    {
        return NULL;
    }
    
    if (timePlanInfo)
    {
        memcpy(timePlanInfo, timePlanTable[index-1], sizeof(bcastTimePlanConf_t));
    }
    
    return timePlanTable[index-1];
}

int32_t bcastConfigTimePlanPauseEnableGet()
{
    return gBcastConfig.timePlanPauseEnable;
}

bcastTimePlanPauseConfig_t *bcastConfTimeplanPauseInfoGetByIndex(int32_t index, bcastTimePlanPauseConfig_t *timePlanPauseInfo)
{
    if (index<=0 || index>timePlanPauseEntryNum)
    {
        return NULL;
    }
    
    if (timePlanPauseInfo)
    {
        memcpy(timePlanPauseInfo, timePlanPauseTable[index-1], sizeof(bcastTimePlanPauseConfig_t));
    }
    
    return timePlanPauseTable[index-1];
}

int32_t bcastConfCommandNumGet()
{
    return gBcastCommandConfigTableTotal;
}

int32_t bcastConfigCommandEnableGet()
{
    return gBcastConfig.commandEnable;
}

bcastCommandConf_t *bcastConfCommandInfoGetByIndex(int32_t index, bcastCommandConf_t *cmdInfo)
{
    if (index<=0 || index>gBcastCommandConfigTableTotal)
    {
        return NULL;
    }

    if (cmdInfo)
    {
        memcpy(cmdInfo, &gBcastCommandConfig[index-1], sizeof(bcastCommandConf_t));
    }
    
    return &gBcastCommandConfig[index-1];
}

int32_t bcastConfigLineinEnableGet()
{
    return gBcastConfig.lineInMode;
}

int32_t bcastConfigLineinDirectionGet()
{
    return gBcastConfig.lineinDirection;
}

int32_t bcastConfLineinDestIndexGet()
{
    return gBcastConfig.lineinDestIndex;
}

char *bcastConfLineinPlaytypeGet(char *name, int32_t nameSize)
{
    if (name)
    {
        uStrSafeCopy(name, nameSize, gBcastConfig.lineinPlayType);
    }
    return gBcastConfig.lineinPlayType;
}

bcastKeyConfig_t *bcastConfKeyInfoGetByIndex(int32_t index, bcastKeyConfig_t *keyInfo)
{
    if (index<=0 || index>bcastKeyEntryNum)
    {
        return NULL;
    }

    if (keyInfo)
    {
        memcpy(keyInfo, bcastKeyTable[index-1], sizeof(bcastKeyConfig_t));
    }
    return bcastKeyTable[index-1];
}


