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
    
    relaySwitchMode_e relay1SwitchMode;  /*单稳态或者双稳态*/
    relaySwitchMode_e relay2SwitchMode;  /*单稳态或者双稳态*/
    int32_t relay1Duration;
    int32_t relay2Duration;
    relayFollowMode_e relay2FollowMode;
    int32_t relay2DelayTime;
    cardFormat_e rfidFormat;
    cardFormat_e wiegandFormat;
    int32_t openHangup;
    int32_t hangupDelay;
    int32_t wiegandMode;
    int32_t phantomPwd;
    int32_t enableDoorSensor1;
    int32_t enableDoorSensor2;
    int32_t doorSensor1Mode;
    int32_t doorSensor2Mode;
    int32_t doorSensor1Delay;
    int32_t doorSensor2Delay;

    keypadDialMode_e keypadMode;
    cardReaderMode_e cardReadMode;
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
    {CONFIG_EGS_RELAY1_SWITCH_MODE,   (addr_t)&gEgsConfig.relay1SwitchMode,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_SWITCH_MODE,   (addr_t)&gEgsConfig.relay2SwitchMode,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY1_DURATION,      (addr_t)&gEgsConfig.relay1Duration,      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_DURATION,      (addr_t)&gEgsConfig.relay2Duration,      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_FOLLOW,        (addr_t)&gEgsConfig.relay2FollowMode,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_DELAY,         (addr_t)&gEgsConfig.relay2DelayTime,     CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RFID_FORMAT,          (addr_t)&gEgsConfig.rfidFormat,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_FORMAT,       (addr_t)&gEgsConfig.wiegandFormat,       CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_OPEN_HANGUP,          (addr_t)&gEgsConfig.openHangup,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_HANGUP_DELAY,         (addr_t)&gEgsConfig.hangupDelay,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_MODE,         (addr_t)&gEgsConfig.wiegandMode,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_PHANTOM_PWD,          (addr_t)&gEgsConfig.phantomPwd,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR1,       (addr_t)&gEgsConfig.enableDoorSensor1,   CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR2,       (addr_t)&gEgsConfig.enableDoorSensor2,   CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR1_MODE,         (addr_t)&gEgsConfig.doorSensor1Mode,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR2_MODE,         (addr_t)&gEgsConfig.doorSensor2Mode,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR1_DELAY,        (addr_t)&gEgsConfig.doorSensor1Delay,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR2_DELAY,        (addr_t)&gEgsConfig.doorSensor2Delay,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
        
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
    gEgsConfig.relay1SwitchMode = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.relay2SwitchMode = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.cardReadMode = CARD_READER_MODE_NORNAL;
    gEgsConfig.enableCardReader = 1;
    gEgsConfig.enableOpenLog = 1;
    gEgsConfig.relay1Duration = 5;    
    gEgsConfig.relay2Duration = 5; 
    gEgsConfig.relay2FollowMode = RELAY_FOLLOW_MODE_INDEP;
    gEgsConfig.relay2DelayTime = 1;
    gEgsConfig.rfidFormat = CARD_FORMAT_8H10D;
    gEgsConfig.wiegandFormat = CARD_FORMAT_8H10D;
    gEgsConfig.openHangup = 0;
    gEgsConfig.hangupDelay = 5;
    gEgsConfig.wiegandMode = 0;
    gEgsConfig.phantomPwd = 0;
    gEgsConfig.enableDoorSensor1 = 0;
    gEgsConfig.enableDoorSensor2 = 0;
    gEgsConfig.doorSensor1Mode = 0;
    gEgsConfig.doorSensor2Mode = 0;
    gEgsConfig.doorSensor1Delay = 5;
    gEgsConfig.doorSensor2Delay = 5;
    gEgsConfig.fixedCodeLen = 4;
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

cardReaderMode_e egsConfigCardReaderStatusGet()
{
    return gEgsConfig.cardReadMode;
}

void egsConfigCardReaderStatusSet(int mode)
{
    gEgsConfig.cardReadMode = mode;
}

int32_t egsConfigFixedPwdLenGet()
{
    return gEgsConfig.fixedCodeLen;
}

int32_t egsConfigRelay1SwitchModeGet()
{
    return gEgsConfig.relay1SwitchMode;
}

void egsConfigRelay1SwitchModeSet(int value)
{
    gEgsConfig.relay1SwitchMode = value;
}

int32_t egsConfigRelay2SwitchModeGet()
{
    return gEgsConfig.relay2SwitchMode;
}

void egsConfigRelay2SwitchModeSet(int value)
{
    gEgsConfig.relay2SwitchMode = value;
}

int32_t egsConfigRelay1DurationGet()
{
    return gEgsConfig.relay1Duration;
}

void egsConfigRelay1DurationSet(int value)
{
    gEgsConfig.relay1Duration = value;
}

int32_t egsConfigRelay2DurationGet()
{
    return gEgsConfig.relay2Duration;
}

void egsConfigRelay2DurationSet(int value)
{
    gEgsConfig.relay2Duration = value;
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

int32_t egsConfigEnableDoorSensor1Get()
{
    return gEgsConfig.enableDoorSensor1;
}

void egsConfigEnableDoorSensor1Set(int value)
{
    gEgsConfig.enableDoorSensor1 = value;
}

int32_t egsConfigEnableDoorSensor2Get()
{
    return gEgsConfig.enableDoorSensor2;
}

void egsConfigEnableDoorSensor2Set(int value)
{
    gEgsConfig.enableDoorSensor2 = value;
}

int32_t egsConfigDoorSensor1ModeGet()
{
    return gEgsConfig.doorSensor1Mode;
}

void egsConfigDoorSensor1ModeSet(int value)
{
    gEgsConfig.doorSensor1Mode = value;
}

int32_t egsConfigDoorSensor2ModeGet()
{
    return gEgsConfig.doorSensor2Mode;
}

void egsConfigDoorSensor2ModeSet(int value)
{
    gEgsConfig.doorSensor2Mode = value;
}

int32_t egsConfigDoorSensor1DelayGet()
{
    return gEgsConfig.doorSensor1Delay;
}

void egsConfigDoorSensor1DelaySet(int value)
{
    gEgsConfig.doorSensor1Delay = value;
}

int32_t egsConfigDoorSensor2DelayGet()
{
    return gEgsConfig.doorSensor2Delay;
}

void egsConfigDoorSensor2DelaySet(int value)
{
    gEgsConfig.doorSensor2Delay = value;
}


