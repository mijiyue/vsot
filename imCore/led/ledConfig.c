/**
 * @file ledConfig.c
 * @brief Led 配置相关的处理
 * @author Candy 2018-12-18
 */

#include "ledConfig.h"
#include "configApi.h"
#include "uString.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "dmApi.h"
#include "imLedApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_LED_NUM_MAX  5
#define LED_BACKLIGHT_SENSE_DIST_MAX     180 /*单位cm*/
#define LED_BACKLIGHT_SENSE_DIST_MIN     10 /*单位cm*/
#define LED_BACKLIGHT_SENSE_DISABLE      0
#define LED_BACKLIGHT_SENSE_DIST_DEFAULT 100 /*单位cm*/

STATIC int gEnableSavePower = -1;

/**
 * @brief imLed 配置结构体
 */
typedef struct
{
    dmLedCtl_e ledIdleCtl;       /*待机状态下的提示，默认是1常亮*/
    dmLedColor_e ledIdleColor;
    dmLedCtl_e ledMsgCtl;        /*未读短信息和未读MWI的提示，默认是0关闭*/
    dmLedColor_e ledMsgColor;
    dmLedCtl_e ledUsingCtl;      /*dialing,talking状态的提示，默认是2慢闪*/
    dmLedColor_e ledUsingColor;
    dmLedCtl_e ledRingCtl;       /*默认是2慢闪*/
    dmLedColor_e ledRingColor;
    dmLedCtl_e ledHoldCtl;       /*holding,held状态的提示，默认是2慢闪*/
    dmLedColor_e ledHoldColor;
    dmLedCtl_e ledMuteCtl;       /*通话中MUTE状态的提示，默认是0关闭*/
    dmLedColor_e ledMuteColor;
    dmLedCtl_e ledMissedCtl;     /*有未接来电时的提示，默认是0关闭*/
    dmLedColor_e ledMissedColor;
    dmLedCtl_e ledNetCtl;        /*网络断开的提示，默认3快闪*/
    dmLedColor_e ledNetColor;
    dmLedCtl_e ledRegCtl;        /*注册失败的提示，默认3快闪*/
    dmLedColor_e ledRegColor;
    dmLedCtl_e ledBootCtl;        /*开机提示，默认3快闪*/
    dmLedColor_e ledBootColor;
    dmLedCtl_e ledDefCtl;        /*默认ledctl*/
    dmLedColor_e ledDefColor;
    dmLedCtl_e ledRstCtl;        /*恢复出厂提示*/
    dmLedColor_e ledRstColor;
    dmLedCtl_e ledDndCtl;        /*开启DND提示*/
    dmLedColor_e ledDndColor;
    dmLedCtl_e ledOutputCtl;        /*输出口提示*/
    dmLedColor_e ledOutputColor;
    dmLedCtl_e ledCleanModeCtl;        /*清洁模式下的提示，默认常亮红灯*/
    dmLedColor_e ledCleanModeColor;
    dmLedCtl_e ledPresenceCtl;        /*presence模式下的提示，默认常亮绿灯*/
    dmLedColor_e ledPresenceColor;
    dmLedCtl_e ledTryingCtl;        /*trying状态的提示，默认常亮红灯*/
    dmLedColor_e ledTryingColor;
}imLedConfigData_t;

typedef struct
{
    int32_t ledSavePower;       /*节能模式*/
    int32_t enableCardLed;      /*读卡器指示灯*/
    int32_t backlightSenseDist;      /*背光灯触发感应距离*/

}imLedConf_t;

STATIC configErrNo_e imLedConfigCtlErrorCheckCB(const char *value);
STATIC configErrNo_e imLedConfigColorErrorCheckCB(const char *value);
STATIC configErrNo_e imLedConfigBacklightSenseDistErrorCheckCB(const char *value);

STATIC imLedConfigData_t imLedConfData[IM_LED_NUM_MAX];

STATIC int32_t imLedConfTotal = 1;

STATIC configItem_t imLedConfigTable[] = 
{ 
           /*name                                address                                type                     length                 flag                             errorCb                dscp    groupId*/
    {CONFIG_VSOT_LED_NET_CTL,       (addr_t)&imLedConfData[0].ledNetCtl,          CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_NET_COLOR,     (addr_t)&imLedConfData[0].ledNetColor,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_REG_CTL,       (addr_t)&imLedConfData[0].ledRegCtl,          CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_REG_COLOR,     (addr_t)&imLedConfData[0].ledRegColor,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_IDLE_CTL,      (addr_t)&imLedConfData[0].ledIdleCtl,         CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_IDLE_COLOR,    (addr_t)&imLedConfData[0].ledIdleColor,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_RING_CTL,      (addr_t)&imLedConfData[0].ledRingCtl,         CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_RING_COLOR,    (addr_t)&imLedConfData[0].ledRingColor,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_USING_CTL,     (addr_t)&imLedConfData[0].ledUsingCtl,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_USING_COLOR,   (addr_t)&imLedConfData[0].ledUsingColor,      CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_HOLD_CTL,      (addr_t)&imLedConfData[0].ledHoldCtl,         CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_HOLD_COLOR,    (addr_t)&imLedConfData[0].ledHoldColor,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_MUTE_CTL,      (addr_t)&imLedConfData[0].ledMuteCtl,         CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_MUTE_COLOR,    (addr_t)&imLedConfData[0].ledMuteColor,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_MISSED_CTL,    (addr_t)&imLedConfData[0].ledMissedCtl,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_MISSED_COLOR,  (addr_t)&imLedConfData[0].ledMissedColor,     CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_MSG_CTL,       (addr_t)&imLedConfData[0].ledMsgCtl,          CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_MSG_COLOR,     (addr_t)&imLedConfData[0].ledMsgColor,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_DEF_CTL,       (addr_t)&imLedConfData[0].ledDefCtl,          CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_DEF_COLOR,     (addr_t)&imLedConfData[0].ledDefColor,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_RST_CTL,       (addr_t)&imLedConfData[0].ledRstCtl,          CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_RST_COLOR,     (addr_t)&imLedConfData[0].ledRstColor,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_BOOT_CTL,      (addr_t)&imLedConfData[0].ledBootCtl,         CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_BOOT_COLOR,    (addr_t)&imLedConfData[0].ledBootColor,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
	{CONFIG_VSOT_LED_DND_CTL,       (addr_t)&imLedConfData[0].ledDndCtl,          CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_DND_COLOR,     (addr_t)&imLedConfData[0].ledDndColor,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
	{CONFIG_VSOT_LED_OUTPUT_CTL,    (addr_t)&imLedConfData[0].ledOutputCtl,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_OUTPUT_COLOR,  (addr_t)&imLedConfData[0].ledOutputColor,     CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_CLEAN_CTL,     (addr_t)&imLedConfData[0].ledCleanModeCtl,    CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_CLEAN_COLOR,   (addr_t)&imLedConfData[0].ledCleanModeColor,  CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_PRESENCE_CTL,  (addr_t)&imLedConfData[0].ledPresenceCtl,     CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_PRESENCE_COLOR,(addr_t)&imLedConfData[0].ledPresenceColor,   CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_TRYING_CTL,    (addr_t)&imLedConfData[0].ledTryingCtl,       CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigCtlErrorCheckCB,      NULL,      0},
    {CONFIG_VSOT_LED_TRYING_COLOR,  (addr_t)&imLedConfData[0].ledTryingColor,     CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigColorErrorCheckCB,    NULL,      0},

};


STATIC imLedConf_t imLedConfig;
STATIC int32_t imLedConfigTotal = 1;

STATIC configItem_t imLedConfigGlobalTable[] = 
{
          /*name                                            address                         type                     length                   flag                           errorCb          dscp    groupId*/
    {CONFIG_VSOT_LED_ENABLE_SAVE_POWER,     (addr_t)&imLedConfig.ledSavePower,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        checkBoxErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_ENABLE_CARD_LED,     (addr_t)&imLedConfig.enableCardLed,        CONFIG_ITEM_DATA_INT32,          8,        CONFIG_ITEM_ACCESS_NORMAL,        checkBoxErrorCheckCB,    NULL,      0},
    {CONFIG_VSOT_LED_BACKLIGHT_SENSE_DIS,     (addr_t)&imLedConfig.backlightSenseDist, CONFIG_ITEM_DATA_INT32,        8,        CONFIG_ITEM_ACCESS_NORMAL,        imLedConfigBacklightSenseDistErrorCheckCB,    NULL,      0},

};

STATIC configErrNo_e imLedConfigBacklightSenseDistErrorCheckCB(const char *value)
{
    if (LED_BACKLIGHT_SENSE_DISABLE == atoi(value) ||((atoi(value)>=LED_BACKLIGHT_SENSE_DIST_MIN) && (atoi(value)<=LED_BACKLIGHT_SENSE_DIST_MAX)))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;

}
STATIC configErrNo_e imLedConfigCtlErrorCheckCB(const char *value)
{
    if ((atoi(value)>=DM_LED_CTL_INVALID) && (atoi(value)<=DM_LED_CTL_BLINK_FAST))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e imLedConfigColorErrorCheckCB(const char *value)
{
    if ((atoi(value)>=DM_LED_COLOR_GREEN) && (atoi(value)<=DM_LED_COLOR_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t imLedConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t imLedConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t imLedConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    imLedCustomerUpadteNotify();
    return OK;
}

STATIC status_t imLedConfigGlobalGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t imLedConfigGlobalGroupPreModifyCb(int32_t dataTableIndex)
{
    gEnableSavePower = imLedConfigGetSavePower();
    return OK;
}

STATIC status_t imLedConfigGlobalGroupPostModifyCb(int32_t dataTableIndex)
{
    int preSavePower = imLedConfigGetSavePower();
    int preCardLed = imLedConfigGetEnableCardLed();

    imLedCardLedModePorcess(preCardLed);
    imLedSavePowerModePorcess(preSavePower);

    if(gEnableSavePower != preSavePower)
    {
        imLedCustomerUpadteNotify();
    }
    return OK;
}


STATIC configGroup_t imLedConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)imLedConfigGroupModifyCb, 
    (configGroupPreModifyCb)imLedConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)imLedConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL},
    
};

STATIC configGroup_t imLedConfigGlobalGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)imLedConfigGlobalGroupModifyCb, 
    (configGroupPreModifyCb)imLedConfigGlobalGroupPreModifyCb, 
    (configGroupPostModifyCb)imLedConfigGlobalGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL},
    
};

STATIC void imLedConfigByDefault()
{
    int32_t i = 0;
    
    memset(&imLedConfData, 0, sizeof(imLedConfData));

    for (i=0; i<IM_LED_NUM_MAX; i++)
    {
        imLedConfData[i].ledIdleCtl = DM_LED_CTL_ON;
        imLedConfData[i].ledIdleColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledMsgCtl = DM_LED_CTL_OFF;
        imLedConfData[i].ledMsgColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledUsingCtl = DM_LED_CTL_BLINK_SLOW;
        imLedConfData[i].ledUsingColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledRingCtl = DM_LED_CTL_BLINK_SLOW;
        imLedConfData[i].ledRingColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledHoldCtl = DM_LED_CTL_BLINK_SLOW;
        imLedConfData[i].ledHoldColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledMuteCtl = DM_LED_CTL_INVALID;
        imLedConfData[i].ledMuteColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledMissedCtl = DM_LED_CTL_OFF;
        imLedConfData[i].ledMissedColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledNetCtl = DM_LED_CTL_BLINK_FAST;
        imLedConfData[i].ledNetColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledRegCtl = DM_LED_CTL_BLINK_FAST;
        imLedConfData[i].ledRegColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledBootCtl = DM_LED_CTL_BLINK_FAST;
        imLedConfData[i].ledBootColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledDefCtl = DM_LED_CTL_ON;
        imLedConfData[i].ledDefColor = DM_LED_COLOR_GREEN;
        imLedConfData[i].ledRstCtl = DM_LED_CTL_OFF;
        imLedConfData[i].ledRstColor = DM_LED_COLOR_GREEN;
        imLedConfData[i].ledDndCtl = DM_LED_CTL_INVALID;
        imLedConfData[i].ledDndColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledOutputCtl = DM_LED_CTL_INVALID;
        imLedConfData[i].ledOutputColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledCleanModeCtl = DM_LED_CTL_ON;
        imLedConfData[i].ledCleanModeColor = DM_LED_COLOR_RED;
        imLedConfData[i].ledPresenceCtl = DM_LED_CTL_ON;
        imLedConfData[i].ledPresenceColor = DM_LED_COLOR_GREEN;
        imLedConfData[i].ledTryingCtl = DM_LED_CTL_INVALID;
        imLedConfData[i].ledTryingColor = DM_LED_COLOR_RED;
    }
}
STATIC void imLedConfigGlobalByDefault()
{
    memset(&imLedConfig, 0, sizeof(imLedConfig));

    imLedConfig.ledSavePower = 0;
    imLedConfig.enableCardLed = 1;
    imLedConfig.backlightSenseDist = LED_BACKLIGHT_SENSE_DIST_DEFAULT;

}

/**
 * @brief Led 配置注册到配置模块
 */
STATIC status_t imLedRegisterToConfigModule()
{
    moduleConfigRegistry_t imLedConfigRegistry;
    moduleAliasInfo_t moduleAlias;

    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_MODULE_FEATURE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_FEATURE_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&imLedConfigRegistry, 0, sizeof(moduleConfigRegistry_t));
    uStrSafeCopy(imLedConfigRegistry.moduleName, CONFIG_MODULE_NAME_LEN_MAX, CONFIG_VSOT_MODULE_FEATURE);
    uStrSafeCopy(imLedConfigRegistry.subModuleName, sizeof(imLedConfigRegistry.prefix), "");
    uStrSafeCopy(imLedConfigRegistry.prefix, sizeof(imLedConfigRegistry.prefix), "");
    imLedConfigRegistry.itemTable = imLedConfigGlobalTable;
    imLedConfigRegistry.itemTotal = sizeof(imLedConfigGlobalTable)/sizeof(configItem_t);
    imLedConfigRegistry.dataTable = (addr_t)&imLedConfig;
    imLedConfigRegistry.dataTableTotal = &imLedConfigTotal;
    imLedConfigRegistry.dataTableSize = sizeof(imLedConf_t);
    imLedConfigRegistry.groupTable = imLedConfigGlobalGroupTable;
    imLedConfigRegistry.groupTotal = sizeof(imLedConfigGlobalGroupTable)/sizeof(configGroup_t);
    imLedConfigRegistry.initState = MODULE_CONFIG_INIT_NONE;
    imLedConfigRegistry.initByDefault = imLedConfigGlobalByDefault;
    moduleConfigRegister(&imLedConfigRegistry);
    
    memset(&imLedConfigRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));

    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_LED_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_LED_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&imLedConfigRegistry, 0, sizeof(moduleConfigRegistry_t));
    uStrSafeCopy(imLedConfigRegistry.moduleName, CONFIG_MODULE_NAME_LEN_MAX, CONFIG_VSOT_MODULE_FEATURE);
    uStrSafeCopy(imLedConfigRegistry.subModuleName, CONFIG_MODULE_NAME_LEN_MAX, CONFIG_VSOT_LED_MODULE);
    uStrSafeCopy(imLedConfigRegistry.prefix, CONFIG_LIST_PREFIX_LEN_MAX, CONFIG_VSOT_LED_PREFIX);
    imLedConfigRegistry.itemTable = imLedConfigTable;
    imLedConfigRegistry.itemTotal = sizeof(imLedConfigTable)/sizeof(configItem_t);
    imLedConfigRegistry.dataTable = (addr_t)&imLedConfData[0];
    imLedConfigRegistry.dataTableTotal = &imLedConfTotal;
    imLedConfigRegistry.dataTableSize = sizeof(imLedConfigData_t);
    imLedConfigRegistry.groupTable = imLedConfigGroupTable;
    imLedConfigRegistry.groupTotal = sizeof(imLedConfigGroupTable)/sizeof(configGroup_t);
    imLedConfigRegistry.initState = MODULE_CONFIG_INIT_NONE;
    imLedConfigRegistry.initByDefault = imLedConfigByDefault;
    moduleConfigRegister(&imLedConfigRegistry);

    return OK;
}

int32_t imLedConfigGetSavePower()
{
    return imLedConfig.ledSavePower;
}

int32_t imLedConfigGetEnableCardLed()
{
    return imLedConfig.enableCardLed;
}

int32_t imLedConfigGetBacklightSenseDist()
{
    return imLedConfig.backlightSenseDist;
}

int32_t imLedConfigGetResetAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledRstCtl;
}

int32_t imLedConfigGetResetColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledRstColor;
}

dmLedCtl_e imLedConfigGetDefaultAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledDefCtl;
}

dmLedColor_e imLedConfigGetDefaultColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledDefColor;
}

dmLedCtl_e imLedConfigGetIdleAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal || DM_LED_CTL_INVALID == imLedConfData[index].ledIdleCtl)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledIdleCtl;
}

dmLedColor_e imLedConfigGetIdleColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledIdleColor;
}

dmLedCtl_e imLedConfigGetMessageAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledMsgCtl;
}

dmLedColor_e imLedConfigGetMessageColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledMsgColor;
}

dmLedCtl_e imLedConfigGetInUsingAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal || DM_LED_CTL_INVALID == imLedConfData[index].ledUsingCtl)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledUsingCtl;
}

dmLedColor_e imLedConfigGetInUsingColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledUsingColor;
}

dmLedCtl_e imLedConfigGetRingAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal || DM_LED_CTL_INVALID == imLedConfData[index].ledRingCtl)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledRingCtl;
}

dmLedColor_e imLedConfigGetRingColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledRingColor;
}

dmLedCtl_e imLedConfigGetHoldAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledHoldCtl;
}

dmLedColor_e imLedConfigGetHoldColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledHoldColor;
}

dmLedCtl_e imLedConfigGetMuteAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledMuteCtl;
}

dmLedColor_e imLedConfigGetMuteColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledMuteColor;
}

dmLedCtl_e imLedConfigGetMissedCallAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledMissedCtl;
}

dmLedColor_e imLedConfigGetMissedCallColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledMissedColor;
}

dmLedCtl_e imLedConfigGetOutputAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal || DM_LED_CTL_INVALID == imLedConfData[index].ledOutputCtl)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledOutputCtl;
}

dmLedColor_e imLedConfigGetOutputColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledOutputColor;
}

dmLedCtl_e imLedConfigGetNetAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal || DM_LED_CTL_INVALID == imLedConfData[index].ledNetCtl)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledNetCtl;
}

dmLedColor_e imLedConfigGetNetColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledNetColor;
}

dmLedCtl_e imLedConfigGetRegAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal || DM_LED_CTL_INVALID == imLedConfData[index].ledRegCtl)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledRegCtl;
}

dmLedColor_e imLedConfigGetRegColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledRegColor;
}

dmLedCtl_e imLedConfigGetBootAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledBootCtl;
}

dmLedColor_e imLedConfigGetBootColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledBootColor;
}

dmLedCtl_e imLedConfigGetDndAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledDndCtl;
}

dmLedColor_e imLedConfigGetDndColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledDndColor;
}

dmLedCtl_e imLedConfigGetCleanModeAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledCleanModeCtl;
}

dmLedColor_e imLedConfigGetCleanModeColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledCleanModeColor;
}

dmLedCtl_e imLedConfigGetPresenceAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledPresenceCtl;
}

dmLedColor_e imLedConfigGetPresenceColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledPresenceColor;
}

dmLedCtl_e imLedConfigGetTryingAction(int32_t index)
{
    if (index<0 || index>=imLedConfTotal || DM_LED_CTL_INVALID == imLedConfData[index].ledTryingCtl)
    {
        return DM_LED_CTL_INVALID;
    }

    return imLedConfData[index].ledTryingCtl;
}

dmLedColor_e imLedConfigGetTryingColor(int32_t index)
{
    if (index<0 || index>=imLedConfTotal)
    {
        return DM_LED_COLOR_INVALID;
    }

    return imLedConfData[index].ledTryingColor;
}


/**
 * @brief imLed配置初始化
 * @param 无
 * @return OK/ERROR
 */
status_t imLedConfigModuleInit(int32_t nums)
{
    imLedConfTotal = nums;
    
    imLedRegisterToConfigModule();

    return OK;
}

/**
 * @brief imLed配置取消初始化
 * @param 无
 * @return OK/ERROR
 */
status_t imLedConfigModuleUnInit()
{
    moduleConfigUnregister(CONFIG_PFM_MODULE, CONFIG_PFM_POWER_LED);

    return OK;
}

