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
#include "imCoreMain.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC configErrNo_e TalkDurationValueErrorCheckCb(const char *value);

STATIC char *imCallConfigLogName = "vsot.imCall.config";
STATIC imCallConfig_t imCallConfig;
STATIC int32_t imCallConfDateTotalNum = 1;

STATIC configItem_t imCallConfigTable[] =
{
    /*name                                                   address                                    type                      length                                     level                    error check                           dscp         group id  */
    {CONFIG_VSOT_CALL_TALKING_HANGUP,            (addr_t)&imCallConfig.limitTalkDuration,        CONFIG_ITEM_DATA_INT32,               8,                           CONFIG_ITEM_ACCESS_NORMAL,    checkBoxErrorCheckCB,                     NULL,          0},
    {CONFIG_VSOT_CALL_TAKING_DURATION,           (addr_t)&imCallConfig.talkDuration,             CONFIG_ITEM_DATA_INT32,               8,                           CONFIG_ITEM_ACCESS_NORMAL,    TalkDurationValueErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_CALL_ENABLE_TAMPER_ALARM,       (addr_t)&imCallConfig.enableTamperAlarm,        CONFIG_ITEM_DATA_INT32,               8,                           CONFIG_ITEM_ACCESS_NORMAL,               NULL,                          NULL,          0},
    {CONFIG_VSOT_CALL_ENABLE_LINEIN,             (addr_t)&imCallConfig.enableLinein,             CONFIG_ITEM_DATA_INT32,               8,                           CONFIG_ITEM_ACCESS_NORMAL,               NULL,                          NULL,          0},
    {CONFIG_VSOT_CALL_ENABLE_LINEOUT,            (addr_t)&imCallConfig.enableLineout,            CONFIG_ITEM_DATA_INT32,               8,                           CONFIG_ITEM_ACCESS_NORMAL,               NULL,                          NULL,          0},
    {CONFIG_VSOT_CALL_LINEOUT_TRIGGER_STATE_SET, (addr_t)&imCallConfig.lineoutTriggerStateSet,   CONFIG_ITEM_DATA_STRING,     IM_LINEOUT_TRIGGER_SATE_VALUE_MAX,    CONFIG_ITEM_ACCESS_NORMAL,               NULL,                          NULL,          0},
    {CONFIG_VSOT_CALL_ENABLE_INTERSPK,           (addr_t)&imCallConfig.enableInterSpk,           CONFIG_ITEM_DATA_INT32,               8,                           CONFIG_ITEM_ACCESS_NORMAL,               NULL,                          NULL,          0},
    {CONFIG_VSOT_CALL_INTERSPK_TRIGGER_STATE_SET,(addr_t)&imCallConfig.interSpkTriggerStateSet,  CONFIG_ITEM_DATA_STRING,     IM_INTERSPK_TRIGGER_SATE_VALUE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,               NULL,                          NULL,          0},
    {CONFIG_VSOT_CALL_AEC_DISABLE,               (addr_t)&imCallConfig.disableAEC,               CONFIG_ITEM_DATA_INT32,               8,                           CONFIG_ITEM_ACCESS_NORMAL,    checkBoxErrorCheckCB,                     NULL,          0},

};
#define IM_CALL_CONFIG_ITEM_NUM (sizeof(imCallConfigTable)/sizeof(configItem_t))

STATIC configErrNo_e TalkDurationValueErrorCheckCb(const char *value)
{
    return CONF_OK;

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

    return OK;
}

STATIC status_t imCallConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t imCallConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCALL_EVENT_CONFIG_CHANGED;

    imCoreMsgSend(&msg);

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

STATIC void callConfigInitByDefault(int32_t groupId)
{
    memset(&imCallConfig, 0, sizeof(imCallConfig_t));
    imCallConfig.limitTalkDuration = 0;
    imCallConfig.talkDuration = IM_TALK_DURATION_VALUE_DEFAULT;
    imCallConfig.enableTamperAlarm = 1;
    imCallConfig.enableLinein = 0;
    imCallConfig.enableLineout = 0;
    imCallConfig.enableInterSpk = 0;

    imCallConfig.lineoutTriggerStateSet = uStrGetCopy(IM_LINEOUT_TRIGGER_STATE_SET_DEFAULT);
    imCallConfig.interSpkTriggerStateSet = uStrGetCopy(IM_INTERSPK_TRIGGER_STATE_SET_DEFAULT);
}

STATIC addr_t callConfigTableCopyCb(int32_t groupId, int32_t index)
{
    imCallConfig_t *dataTable;

    dataTable = (imCallConfig_t *)uMalloc(sizeof(imCallConfig_t));
    if (dataTable)
    {
        *dataTable = imCallConfig;
        dataTable->lineoutTriggerStateSet = uStrGetCopy(imCallConfig.lineoutTriggerStateSet);
        dataTable->interSpkTriggerStateSet = uStrGetCopy(imCallConfig.interSpkTriggerStateSet);
    }

    return (addr_t)dataTable;
}

STATIC void callConfigTableDestroyCb(addr_t dataTable)
{
    imCallConfig_t *tmp;

    tmp = (imCallConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->lineoutTriggerStateSet);
        uFree(tmp->interSpkTriggerStateSet);
        uFree(tmp);
    }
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
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&imCallConfig;
    registry.dataTableSize = sizeof(imCallConfig_t);
    registry.dataTableTotal = &imCallConfDateTotalNum;
    registry.itemTable = imCallConfigTable;
    registry.itemTotal = IM_CALL_CONFIG_ITEM_NUM;
    registry.groupTable = imCallConfigGroupTable;
    registry.groupTotal = sizeof(imCallConfigGroupTable)/sizeof(configGroup_t);;

    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.initByDefault = callConfigInitByDefault;
    registry.dataTableCopyCb = callConfigTableCopyCb;
    registry.dataTableDestoryCb = callConfigTableDestroyCb;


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

imCallTamperReuse_e imCallConfigGetTamperReuseType()
{
    return imCallConfig.enableTamperAlarm;
}

int32_t imCallConfigGetEnableLineout()
{
    return imCallConfig.enableLineout;
}

int32_t imCallConfigGetEnableLinein()
{
    return imCallConfig.enableLinein;
}

addr_t imCallConfigGetLineoutTriggerStateSet()
{
    return (NULL!=imCallConfig.lineoutTriggerStateSet) ? imCallConfig.lineoutTriggerStateSet : "";
}

int32_t imCallConfigGetEnableInterSpk()
{
    return imCallConfig.enableInterSpk;
}
addr_t imCallConfigGetInterSpkTriggerStateSet()
{
    return (NULL!=imCallConfig.interSpkTriggerStateSet) ? imCallConfig.interSpkTriggerStateSet : "";
}

status_t imCallConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST);
}

