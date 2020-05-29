/**
 * @file imCallConfig.c
 * @brief imCall模块配置相关处理
 * @author Tom 2019-06-12
 */

#include "imCallConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC configErrNo_e TalkDurationValueErrorCheckCb(const char *value);

STATIC char *imCallConfigLogName = "vsot.imCall.config";
STATIC imCallConfig_t imCallConfig;
STATIC int32_t imCallConfDateTotalNum = 1;
STATIC bool_t gImCallEnableTamperChanged;

STATIC configItem_t imCallConfigTable[] =
{
    /*name                                                   address                          type                     length           level                    error check                           dscp         group id  */
    {CONFIG_VSOT_CALL_TALKING_HANGUP,      (addr_t)&imCallConfig.limitTalkDuration,        CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    checkBoxErrorCheckCB,                     NULL,          0},
    {CONFIG_VSOT_CALL_TAKING_DURATION,     (addr_t)&imCallConfig.talkDuration,             CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    TalkDurationValueErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_CALL_ENABLE_TAMPER_ALARM, (addr_t)&imCallConfig.enableTamperAlarm,        CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    NULL,            NULL,          0},

};
#define IM_CALL_CONFIG_ITEM_NUM (sizeof(imCallConfigTable)/sizeof(configItem_t))
#define IM_CALL_CONFIG_TAMPER_KEY  "tamper"
#define IM_CALL_CONFIG_HANDSET_KEY "handset"
#define IM_CALL_CONFIG_NONE_KEY    "none"

STATIC configErrNo_e TalkDurationValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(imCallConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=IM_TALK_DURATION_VALUE_MIN) && (atoi(value)<=IM_TALK_DURATION_VALUE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t imCallConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    imCallConfig_t *group = (imCallConfig_t *)groupCacheAddr;

    if (NULL == group)
    {
        vSotInfo(imCallConfigLogName, "param error!\n");
        return ERROR;
    }

    gImCallEnableTamperChanged = FALSE;

    if (group->enableTamperAlarm != imCallConfig.enableTamperAlarm)
    {
        gImCallEnableTamperChanged = TRUE;
    }

    return OK;
}

STATIC status_t imCallConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC void imCallConfigParamSetProcess(const char *itemName, char *keyValue)
{
    char tmpBuf[VSOT_ITEM_NAME_MAX_LEN];
    char tmpBuf1[VSOT_VALUE_MAX_LEN];
    char tmpBuf2[VSOT_VALUE_MAX_LEN];
    char tmpBuf3[VSOT_VALUE_MAX_LEN];
    char tmpBuf4[VSOT_VALUE_MAX_LEN];
    char value[VSOT_ITEM_NAME_MAX_LEN];

    memset(tmpBuf, 0, sizeof(tmpBuf));
    memset(tmpBuf1, 0, sizeof(tmpBuf1));
    memset(tmpBuf2, 0, sizeof(tmpBuf2));
    memset(tmpBuf3, 0, sizeof(tmpBuf3));
    memset(tmpBuf4, 0, sizeof(tmpBuf4));
    memset(value, 0, sizeof(value));

    configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, itemName, tmpBuf, VSOT_ITEM_NAME_MAX_LEN);

    /*将取出来的字符串中的分号都替换成空格*/
    uStrReplaceKey(tmpBuf, sizeof(tmpBuf), ";", " ");
    sscanf(tmpBuf,"%s %s %s %s", tmpBuf1, tmpBuf2, tmpBuf3, tmpBuf4);
    snprintf(value, sizeof(value), "%s;%s;%s;%s;%s;",tmpBuf1, tmpBuf2, tmpBuf3, tmpBuf4, keyValue);
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, itemName, value);

}


STATIC status_t imCallConfigGroupPostModifyCb(int32_t dataTableIndex)
{

    if (TRUE == gImCallEnableTamperChanged)
    {
        if (1 == imCallConfig.enableTamperAlarm)
        {
            imCallConfigParamSetProcess(CONFIG_PFM_DESKTOP_CLICK, IM_CALL_CONFIG_TAMPER_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_DIALER_CLICK, IM_CALL_CONFIG_TAMPER_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_RINGING_CLICK, IM_CALL_CONFIG_TAMPER_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_CALL_CLICK, IM_CALL_CONFIG_TAMPER_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_DESKTOP_LONGPRESS, IM_CALL_CONFIG_TAMPER_KEY);

            configApplySave();
        }
        else if (2 == imCallConfig.enableTamperAlarm)
        {
            imCallConfigParamSetProcess(CONFIG_PFM_DESKTOP_CLICK, IM_CALL_CONFIG_HANDSET_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_DIALER_CLICK, IM_CALL_CONFIG_HANDSET_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_RINGING_CLICK, IM_CALL_CONFIG_HANDSET_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_CALL_CLICK, IM_CALL_CONFIG_HANDSET_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_DESKTOP_LONGPRESS, IM_CALL_CONFIG_HANDSET_KEY);

            configApplySave();
        }
        else
        {
            imCallConfigParamSetProcess(CONFIG_PFM_DESKTOP_CLICK, IM_CALL_CONFIG_NONE_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_DIALER_CLICK, IM_CALL_CONFIG_NONE_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_RINGING_CLICK, IM_CALL_CONFIG_NONE_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_CALL_CLICK, IM_CALL_CONFIG_NONE_KEY);
            imCallConfigParamSetProcess(CONFIG_PFM_DESKTOP_LONGPRESS, IM_CALL_CONFIG_NONE_KEY);

            configApplySave();
        }
    }

    return OK;
}


STATIC configGroup_t imCallConfigGroupTable[] =
{
    {0, FALSE,
    (configGroupModifyCb)imCallConfigGroupModifyCb,
    (configGroupPreModifyCb)imCallConfigGroupPreModifyCb,
    (configGroupPostModifyCb)imCallConfigGroupPostModifyCb,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void callConfigInitByDefault()
{
    memset(&imCallConfig, 0, sizeof(imCallConfig_t));
    imCallConfig.limitTalkDuration = 0;
    imCallConfig.talkDuration = IM_TALK_DURATION_VALUE_DEFAULT;
    imCallConfig.enableTamperAlarm = 1;
}

status_t imCallConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s",CONFIG_VSOT_IMCALL_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_IMCALL_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_CFM_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_IMCALL_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.subModuleName), "");
    
    registry.dataTable = (addr_t)&imCallConfig;
    registry.dataTableSize = sizeof(imCallConfig_t);
    registry.dataTableTotal = &imCallConfDateTotalNum;
    registry.itemTable = imCallConfigTable;
    registry.itemTotal = IM_CALL_CONFIG_ITEM_NUM;
    registry.groupTable = imCallConfigGroupTable;
    registry.groupTotal = sizeof(imCallConfigGroupTable)/sizeof(configGroup_t);;

    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.initByDefault = callConfigInitByDefault;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(imCallConfigLogName, "imCall config register error!\n");
        return ERROR;
    }
    
    return OK;
}

int32_t imCallConfigGetLimitTalkingEnable()

{
    return imCallConfig.limitTalkDuration;
}

int32_t imCallConfigGetTalkDurationValue()

{
    return imCallConfig.talkDuration;
}

status_t imCallConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST);
}

