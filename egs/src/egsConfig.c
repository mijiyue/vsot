/**
 * @file  egsConfig.c
 * @brief EGS config模块的实现
 * @author Candy 2020-03-30
 */
#include "egsConfig.h"
#include "egsApi.h"
#include "logApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "uString.h"
#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    
    relaySwitchMode_e relaySwitchMode[EGS_RELAY_MAX];  /*单稳态或者双稳态*/
    int32_t relayDuration[EGS_RELAY_MAX];
    relayFollowMode_e relay2FollowMode;
    int32_t relay2DelayTime;
    cardFormat_e rfidFormat;
    cardFormat_e wiegandFormat;
    int32_t openHangup;
    int32_t hangupDelay;
    int32_t wiegandMode;
    int32_t phantomPwd;
    int32_t enableDoorSensor[EGS_RELAY_MAX];
    int32_t doorSensorDelay[EGS_RELAY_MAX];
    char openSuccessPrompting[64];
    char openFailedPrompting[64];
    char closeDoorPrompting[64];
    char issuingSuccessPrompting[64];
    char issuingFailedPrompting[64];
    char revokeCardPrompting[64];
    char doorSensorPrompting[64];

    keypadDialMode_e keypadMode;
    int32_t enableCardReader;
    int32_t enableOpenLog;
    int32_t fixedCodeLen;
    
}egsConfig_t;

STATIC char *egsConfigLogName = "egs.config";
STATIC int32_t gEgsConfigTableTotal = 1;
STATIC egsConfig_t gEgsConfig;
STATIC configItem_t gEgsConfigTable[] =
{
                /*name                             address                                type                   length                             flag*/
    {CONFIG_EGS_RELAY1_SWITCH_MODE,   (addr_t)&gEgsConfig.relaySwitchMode[EGS_RELAY_1],    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_SWITCH_MODE,   (addr_t)&gEgsConfig.relaySwitchMode[EGS_RELAY_2],    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY1_DURATION,      (addr_t)&gEgsConfig.relayDuration[EGS_RELAY_1],      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_DURATION,      (addr_t)&gEgsConfig.relayDuration[EGS_RELAY_2],      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_FOLLOW,        (addr_t)&gEgsConfig.relay2FollowMode,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_DELAY,         (addr_t)&gEgsConfig.relay2DelayTime,     CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RFID_FORMAT,          (addr_t)&gEgsConfig.rfidFormat,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_FORMAT,       (addr_t)&gEgsConfig.wiegandFormat,       CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_OPEN_HANGUP,          (addr_t)&gEgsConfig.openHangup,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_HANGUP_DELAY,         (addr_t)&gEgsConfig.hangupDelay,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_MODE,         (addr_t)&gEgsConfig.wiegandMode,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_PHANTOM_PWD,          (addr_t)&gEgsConfig.phantomPwd,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR1,       (addr_t)&gEgsConfig.enableDoorSensor[EGS_RELAY_1],         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR2,       (addr_t)&gEgsConfig.enableDoorSensor[EGS_RELAY_2],         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR1_DELAY,        (addr_t)&gEgsConfig.doorSensorDelay[EGS_RELAY_1],          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR2_DELAY,        (addr_t)&gEgsConfig.doorSensorDelay[EGS_RELAY_2],          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_REVOKE_CARD_PROMPTING,        (addr_t)gEgsConfig.revokeCardPrompting,         CONFIG_ITEM_DATA_CHAR,             EGS_TONE_NAME_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_OPEN_SUCCESS_PROMPTING,       (addr_t)gEgsConfig.openSuccessPrompting,        CONFIG_ITEM_DATA_CHAR,             EGS_TONE_NAME_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_OPEN_FAILED_PROMPTING,        (addr_t)gEgsConfig.openFailedPrompting,         CONFIG_ITEM_DATA_CHAR,             EGS_TONE_NAME_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_CLOSE_DOOR_PROMPTING,         (addr_t)gEgsConfig.closeDoorPrompting,          CONFIG_ITEM_DATA_CHAR,             EGS_TONE_NAME_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ISSUING_SUCCESS_PROMPTING,    (addr_t)gEgsConfig.issuingSuccessPrompting,        CONFIG_ITEM_DATA_CHAR,             EGS_TONE_NAME_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ISSUING_FAILED_PROMPTING,     (addr_t)gEgsConfig.issuingFailedPrompting,         CONFIG_ITEM_DATA_CHAR,             EGS_TONE_NAME_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},        
    {CONFIG_EGS_DOOR_SENSOR_PROMPTING,     (addr_t)gEgsConfig.doorSensorPrompting,            CONFIG_ITEM_DATA_CHAR,             EGS_TONE_NAME_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},        

    {CONFIG_EGS_KEYPAD_DIAL_MODE,     (addr_t)&gEgsConfig.keypadMode,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_CARD_READER,   (addr_t)&gEgsConfig.enableCardReader,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_DOOR_LOG,      (addr_t)&gEgsConfig.enableOpenLog,       CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_FIXED_CODE_LEN,       (addr_t)&gEgsConfig.fixedCodeLen,        CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},

}; 




STATIC status_t egsConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t egsConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t egsConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}


STATIC configGroup_t egsConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)egsConfigGroupModifyCb, 
    (configGroupPreModifyCb)egsConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)egsConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void egsConfigInitByDefault()
{
    memset(&gEgsConfig, 0, sizeof(egsConfig_t));
    gEgsConfig.keypadMode = KEYPAD_MODE_PWD_DIAL;
    gEgsConfig.relaySwitchMode[EGS_RELAY_1] = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.relaySwitchMode[EGS_RELAY_2] = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.enableCardReader = 1;
    gEgsConfig.enableOpenLog = 1;
    gEgsConfig.relayDuration[EGS_RELAY_1] = 5;    
    gEgsConfig.relayDuration[EGS_RELAY_2] = 5; 
    gEgsConfig.relay2FollowMode = RELAY_FOLLOW_MODE_INDEP;
    gEgsConfig.relay2DelayTime = 1;
    gEgsConfig.rfidFormat = CARD_FORMAT_8H10D;
    gEgsConfig.wiegandFormat = CARD_FORMAT_8H10D;
    gEgsConfig.openHangup = 0;
    gEgsConfig.hangupDelay = 5;
    gEgsConfig.wiegandMode = 0;
    gEgsConfig.phantomPwd = 0;
    gEgsConfig.doorSensorDelay[EGS_RELAY_1] = 5;
    gEgsConfig.doorSensorDelay[EGS_RELAY_2] = 5;
    gEgsConfig.fixedCodeLen = 4;
    strcpy(gEgsConfig.openSuccessPrompting,"1");
    strcpy(gEgsConfig.openFailedPrompting,"1");
    strcpy(gEgsConfig.closeDoorPrompting,"1");
    strcpy(gEgsConfig.issuingSuccessPrompting,"1");
    strcpy(gEgsConfig.issuingFailedPrompting,"1");
    strcpy(gEgsConfig.revokeCardPrompting,"1");
    strcpy(gEgsConfig.doorSensorPrompting,"1");
}

status_t egsConfigInit()
{
    moduleConfigRegistry_t egsRegistry;
    moduleAliasInfo_t moduleAlias;

    memset(&moduleAlias, 0, sizeof(moduleAlias));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_EGS_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_EGS_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&egsRegistry, 0, sizeof(moduleConfigRegistry_t));
    snprintf(egsRegistry.moduleName, sizeof(egsRegistry.moduleName), "%s", CONFIG_EGS_MODULE);
    snprintf(egsRegistry.subModuleName, sizeof(egsRegistry.subModuleName), "%s", "");
    snprintf(egsRegistry.prefix, sizeof(egsRegistry.prefix), "%s", "");

    egsRegistry.dataTable = (addr_t)&gEgsConfig;
    egsRegistry.dataTableSize = sizeof(egsConfig_t);
    egsRegistry.dataTableTotal = &gEgsConfigTableTotal;
    egsRegistry.itemTable = gEgsConfigTable;
    egsRegistry.itemTotal = sizeof(gEgsConfigTable)/sizeof(configItem_t);
    egsRegistry.groupTable = egsConfigGroupTable;
    egsRegistry.groupTotal = sizeof(egsConfigGroupTable)/sizeof(configGroup_t);
    
    egsRegistry.initByDefault = egsConfigInitByDefault;
    egsRegistry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (moduleConfigRegister(&egsRegistry) != OK)
    {
        logWarn(egsConfigLogName, "%s: egs config register to config module error!\n", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
    
}

status_t egsConfigUnInit()
{
    return moduleConfigUnregister(CONFIG_EGS_MODULE, "");
}

keypadDialMode_e egsConfigKeypadModeGet()
{
    return gEgsConfig.keypadMode;
}

void egsConfigKeypadModeSet(int mode)
{
    gEgsConfig.keypadMode = mode;
}

int32_t egsConfigFixedPwdLenGet()
{
    return gEgsConfig.fixedCodeLen;
}

int32_t egsConfigRelaySwitchModeGet(egsRelay_e relayIndex)
{
    return gEgsConfig.relaySwitchMode[relayIndex];
}

void egsConfigRelaySwitchModeSet(egsRelay_e relayIndex, int value)
{
    gEgsConfig.relaySwitchMode[relayIndex] = value;
}

int32_t egsConfigRelayDurationGet(egsRelay_e relayIndex)
{
    return gEgsConfig.relayDuration[relayIndex];
}

void egsConfigRelayDurationSet(egsRelay_e relayIndex, int value)
{
    gEgsConfig.relayDuration[relayIndex] = value;
}

int32_t egsConfigRelay2FollowModeGet()
{
    return gEgsConfig.relay2FollowMode;
}

void egsConfigRelay2FollowModeSet(int value)
{
    gEgsConfig.relay2FollowMode = value;
}

int32_t egsConfigRelay2DelayTimeGet()
{
    return gEgsConfig.relay2DelayTime;
}

void egsConfigRelay2DelayTimeSet(int value)
{
    gEgsConfig.relay2DelayTime = value;
}

int32_t egsConfigRfidFormatGet()
{
    return gEgsConfig.rfidFormat;
}

void egsConfigRfidFormatSet(int value)
{
    gEgsConfig.rfidFormat = value;
}

int32_t egsConfigWiegandFormatGet()
{
    return gEgsConfig.wiegandFormat;
}

void egsConfigWiegandFormatSet(int value)
{
    gEgsConfig.wiegandFormat = value;
}

int32_t egsConfigOpenHangupGet()
{
    return gEgsConfig.openHangup;
}

void egsConfigOpenHangupSet(int value)
{
    gEgsConfig.openHangup = value;
}

int32_t egsConfigHangupDelayGet()
{
    return gEgsConfig.hangupDelay;
}

void egsConfigHangupDelaySet(int value)
{
    gEgsConfig.hangupDelay = value;
}

int32_t egsConfigWiegandModeGet()
{
    return gEgsConfig.wiegandMode;
}

void egsConfigWiegandModeSet(int value)
{
    gEgsConfig.wiegandMode = value;
}

int32_t egsConfigPhantomPwdGet()
{
    return gEgsConfig.phantomPwd;
}

void egsConfigPhantomPwdSet(int value)
{
    gEgsConfig.phantomPwd = value;
}

int32_t egsConfigEnableDoorSensorGet(egsRelay_e relayIndex)
{
    return gEgsConfig.enableDoorSensor[relayIndex];
}

void egsConfigEnableDoorSensorSet(egsRelay_e relayIndex, int value)
{
    gEgsConfig.enableDoorSensor[relayIndex] = value;
}


int32_t egsConfigDoorSensorDelayGet(egsRelay_e relayIndex)
{
    return gEgsConfig.doorSensorDelay[relayIndex];
}

void egsConfigDoorSensorDelaySet(egsRelay_e relayIndex, int value)
{
    gEgsConfig.doorSensorDelay[relayIndex] = value;
}

int32_t egsConfigCardReaderEnableGet()
{
    return gEgsConfig.enableCardReader;
}

void egsConfigCardReaderEnableSet(int value)
{
    gEgsConfig.enableCardReader = value;
}

char* egsConfigOpenSuccessPromptingGet()
{
    return gEgsConfig.openSuccessPrompting;
}

char* egsConfigOpenFailedPromptingGet()
{
    return gEgsConfig.openFailedPrompting;
}

char* egsConfigCloseDoorPromptingGet()
{
    return gEgsConfig.closeDoorPrompting;
}

char* egsConfigIssuingSuccessPromptingGet()
{
    return gEgsConfig.issuingSuccessPrompting;
}

char* egsConfigIssuingFailedPromptingGet()
{
    return gEgsConfig.issuingFailedPrompting;
}

char* egsConfigRevokeCardPromptingGet()
{
    return gEgsConfig.revokeCardPrompting;
}

char* egsConfigDoorSensorPromptingGet()
{
    return gEgsConfig.doorSensorPrompting;
}


