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
    char relayOpenMode[FILE_NAME_LEN_MAX];
    relaySwitchMode_e relaySwitchMode[RELAY_MAX];  /*单稳态或者双稳态*/
    int32_t relayDuration[RELAY_MAX];
    relayFollowMode_e relay2FollowMode;
    int32_t relay2DelayTime;
    cardFormat_e rfidFormat;
    cardFormat_e wiegandFormat;
    wiegandMode_e wiegandMode;
    int32_t wiegandBits;    /*0  26  34*/
    int32_t phantomPwd;
    int32_t enableDoorSensor[RELAY_MAX];
    int32_t doorSensorDelay[RELAY_MAX];
    char openSuccessPrompting[FILE_NAME_LEN_MAX];
    char openFailedPrompting[FILE_NAME_LEN_MAX];
    char closeDoorPrompting[FILE_NAME_LEN_MAX];
    char issuingSuccessPrompting[FILE_NAME_LEN_MAX];
    char issuingFailedPrompting[FILE_NAME_LEN_MAX];
    char revokeCardPrompting[FILE_NAME_LEN_MAX];
    char revokeCardFailedPrompting[FILE_NAME_LEN_MAX];
    char doorSensorPrompting[FILE_NAME_LEN_MAX];
    char tempAnomalyPrompting[FILE_NAME_LEN_MAX];
    char healthAnomalyPrompting[FILE_NAME_LEN_MAX];
    char maskAnomalyPrompting[FILE_NAME_LEN_MAX];

    keypadDialMode_e keypadMode;
    int32_t fixedCodeLen;

    int32_t multiCheckEnable;
    char multiCheckPriortiy[FILE_NAME_LEN_MAX];
    char faceTempRange[IM_TEMP_VALUE_LEN];
    
}egsConfig_t;

STATIC configErrNo_e securityRingNameErrorCheckCB(const char *value);

STATIC char *egsConfigLogName = "egs.config";
STATIC int gWiegandMode;
STATIC int32_t gEgsConfigTableTotal = 1;
STATIC egsConfig_t gEgsConfig;
STATIC configItem_t gEgsConfigTable[] =
{
                /*name                             address                                type                   length                             flag*/
    {CONFIG_EGS_RELAY_OPEN_MODE,      (addr_t)gEgsConfig.relayOpenMode,                CONFIG_ITEM_DATA_CHAR,           FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY1_SWITCH_MODE,   (addr_t)&gEgsConfig.relaySwitchMode[RELAY_1],    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_SWITCH_MODE,   (addr_t)&gEgsConfig.relaySwitchMode[RELAY_2],    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY1_DURATION,      (addr_t)&gEgsConfig.relayDuration[RELAY_1],      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_DURATION,      (addr_t)&gEgsConfig.relayDuration[RELAY_2],      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_FOLLOW,        (addr_t)&gEgsConfig.relay2FollowMode,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_DELAY,         (addr_t)&gEgsConfig.relay2DelayTime,     CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RFID_FORMAT,          (addr_t)&gEgsConfig.rfidFormat,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_FORMAT,       (addr_t)&gEgsConfig.wiegandFormat,       CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_MODE,         (addr_t)&gEgsConfig.wiegandMode,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_BITS,         (addr_t)&gEgsConfig.wiegandBits,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_PHANTOM_PWD,          (addr_t)&gEgsConfig.phantomPwd,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR1,       (addr_t)&gEgsConfig.enableDoorSensor[RELAY_1],         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR2,       (addr_t)&gEgsConfig.enableDoorSensor[RELAY_2],         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR1_DELAY,        (addr_t)&gEgsConfig.doorSensorDelay[RELAY_1],          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR2_DELAY,        (addr_t)&gEgsConfig.doorSensorDelay[RELAY_2],          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_REVOKE_CARD_PROMPTING,        (addr_t)gEgsConfig.revokeCardPrompting,         CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_REVOKE_CARD_FAILED_PROMPTING,         (addr_t)gEgsConfig.revokeCardFailedPrompting,         CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_OPEN_SUCCESS_PROMPTING,       (addr_t)gEgsConfig.openSuccessPrompting,        CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_OPEN_FAILED_PROMPTING,        (addr_t)gEgsConfig.openFailedPrompting,         CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_CLOSE_DOOR_PROMPTING,         (addr_t)gEgsConfig.closeDoorPrompting,          CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_ISSUING_SUCCESS_PROMPTING,    (addr_t)gEgsConfig.issuingSuccessPrompting,        CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_ISSUING_FAILED_PROMPTING,     (addr_t)gEgsConfig.issuingFailedPrompting,         CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_DOOR_SENSOR_PROMPTING,        (addr_t)gEgsConfig.doorSensorPrompting,            CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_TEMP_ANOMALY_PROMPTING,       (addr_t)gEgsConfig.tempAnomalyPrompting,           CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_HEALTH_ANOMALY_PROMPTING,     (addr_t)gEgsConfig.healthAnomalyPrompting,         CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_MASK_ANOMALY_PROMPTING,       (addr_t)gEgsConfig.maskAnomalyPrompting,           CONFIG_ITEM_DATA_CHAR,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},

    {CONFIG_EGS_KEYPAD_DIAL_MODE,     (addr_t)&gEgsConfig.keypadMode,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_FACE_TEMP_RANGE,      (addr_t)gEgsConfig.faceTempRange,        CONFIG_ITEM_DATA_CHAR,       IM_TEMP_VALUE_LEN,           CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_MULTI_CHECK_ENABLE,   (addr_t)&gEgsConfig.multiCheckEnable,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},   
    {CONFIG_EGS_MULTI_CHECK_PRIORITY, (addr_t)gEgsConfig.multiCheckPriortiy,   CONFIG_ITEM_DATA_CHAR,       FILE_NAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
}; 



STATIC configErrNo_e securityRingNameErrorCheckCB(const char *value)
{
    if (strlen(value) >= FILE_NAME_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC status_t egsConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    gWiegandMode = gEgsConfig.wiegandMode;
    return OK;
}

STATIC status_t egsConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (gWiegandMode != gEgsConfig.wiegandMode)
    {
        if (sysInfoGetWiegandOutSupport() == 2)/*in和out复用，需要设置当前模式*/
        {
            egswiegandModeSet(gEgsConfig.wiegandMode);
        }
    }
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
    uStrSafeCopy(gEgsConfig.relayOpenMode, sizeof(gEgsConfig.relayOpenMode), "face;card;pwd;");
    gEgsConfig.keypadMode = KEYPAD_MODE_PWD_DIAL;
    gEgsConfig.relaySwitchMode[RELAY_1] = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.relaySwitchMode[RELAY_2] = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.relayDuration[RELAY_1] = 5;    
    gEgsConfig.relayDuration[RELAY_2] = 5; 
    gEgsConfig.relay2FollowMode = RELAY_FOLLOW_MODE_INDEP;
    gEgsConfig.relay2DelayTime = 1;
    gEgsConfig.rfidFormat = CARD_FORMAT_8H10D;
    gEgsConfig.wiegandFormat = CARD_FORMAT_8H10D;
    gEgsConfig.wiegandMode = WIEGAND_MODE_IN;
    gEgsConfig.wiegandBits = 26;
    gEgsConfig.phantomPwd = 0;
    gEgsConfig.doorSensorDelay[RELAY_1] = 5;
    gEgsConfig.doorSensorDelay[RELAY_2] = 5;
    gEgsConfig.fixedCodeLen = 4;
    strcpy(gEgsConfig.openSuccessPrompting,"1");
    strcpy(gEgsConfig.openFailedPrompting,"1");
    strcpy(gEgsConfig.closeDoorPrompting,"1");
    strcpy(gEgsConfig.issuingSuccessPrompting,"1");
    strcpy(gEgsConfig.issuingFailedPrompting,"1");
    strcpy(gEgsConfig.revokeCardPrompting,"1");
    strcpy(gEgsConfig.doorSensorPrompting,"1");
    strcpy(gEgsConfig.revokeCardFailedPrompting,"1");
    strcpy(gEgsConfig.tempAnomalyPrompting,"2");
    strcpy(gEgsConfig.healthAnomalyPrompting,"2");
    strcpy(gEgsConfig.maskAnomalyPrompting,"2");
    sprintf(gEgsConfig.multiCheckPriortiy, "%s;%s;%s;%s;%s;", EGS_FACE_STR, EGS_ID_CARD_STR, EGS_HEALTH_CODE_STR, EGS_TEMP_STR, EGS_MASK_STR);
    uStrSafeCopy(gEgsConfig.faceTempRange, IM_TEMP_VALUE_LEN, "3630-3720");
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

char *egsConfigFaceTempRangeGet(char *value, int32_t size)
{
    if (value)
    {
        uStrSafeCopy(value, size, gEgsConfig.faceTempRange);
    }
    return gEgsConfig.faceTempRange;
}

int32_t egsConfigRelaySwitchModeGet(relayIndex_e relayIndex)
{
    return gEgsConfig.relaySwitchMode[relayIndex];
}

void egsConfigRelaySwitchModeSet(relayIndex_e relayIndex, int value)
{
    gEgsConfig.relaySwitchMode[relayIndex] = value;
}

int32_t egsConfigRelayDurationGet(relayIndex_e relayIndex)
{
    return gEgsConfig.relayDuration[relayIndex];
}

void egsConfigRelayDurationSet(relayIndex_e relayIndex, int value)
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

int32_t egsConfigWiegandModeGet()
{
    return gEgsConfig.wiegandMode;
}

void egsConfigWiegandModeSet(int value)
{
    gEgsConfig.wiegandMode = value;
}

int32_t egsConfigWiegandBitsGet()
{
    return gEgsConfig.wiegandBits;
}

int32_t egsConfigPhantomPwdGet()
{
    return gEgsConfig.phantomPwd;
}

void egsConfigPhantomPwdSet(int value)
{
    gEgsConfig.phantomPwd = value;
}

int32_t egsConfigEnableDoorSensorGet(relayIndex_e relayIndex)
{
    return gEgsConfig.enableDoorSensor[relayIndex];
}

void egsConfigEnableDoorSensorSet(relayIndex_e relayIndex, int value)
{
    gEgsConfig.enableDoorSensor[relayIndex] = value;
}


int32_t egsConfigDoorSensorDelayGet(relayIndex_e relayIndex)
{
    return gEgsConfig.doorSensorDelay[relayIndex];
}

void egsConfigDoorSensorDelaySet(relayIndex_e relayIndex, int value)
{
    gEgsConfig.doorSensorDelay[relayIndex] = value;
}

char *egsConfigRelayOpenModeGet(char *mode, int size)
{
    if (mode)
    {
        uStrSafeCopy(mode, size, gEgsConfig.relayOpenMode);
    }
    return  gEgsConfig.relayOpenMode;
}

void egsConfigRelayOpenModeSet(char *mode)
{
    memset(gEgsConfig.relayOpenMode, 0, sizeof(gEgsConfig.relayOpenMode));
    if (mode)
    {
        uStrSafeCopy(gEgsConfig.relayOpenMode, FILE_NAME_LEN_MAX, mode);
    }
    return ;
}

int32_t egsConfigCardReaderEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_CARD_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigPwdEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_PWD_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigFaceEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_FACE_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigQRCodeEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_QR_CODE_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigIDCardEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_ID_CARD_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigTempEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_TEMP_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigTempAnomalyOpenGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_TEMP_N_STR)?1:0;
    }
    
    return 0;
}


int32_t egsConfigHealthCodeEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_HEALTH_CODE_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigHealthAnomalyOpenGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_HEALTH_CODE_N_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigMaskEnableGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_MASK_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigMaskAnomalyOpenGet()
{
    if (strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_MASK_N_STR)?1:0;
    }
    
    return 0;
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

char* egsConfigRevokeCardFailedPromptingGet()
{
    return gEgsConfig.revokeCardFailedPrompting;
}

char* egsConfigDoorSensorPromptingGet()
{
    return gEgsConfig.doorSensorPrompting;
}

char* egsConfigTempAnomalyPromptingGet()
{
    return gEgsConfig.tempAnomalyPrompting;
}

char* egsConfigHealthAnomalyPromptingGet()
{
    return gEgsConfig.healthAnomalyPrompting;
}

char* egsConfigMaskAnomalyPromptingGet()
{
    return gEgsConfig.maskAnomalyPrompting;
}

int32_t egsConfigMultiCheckEnableGet()
{
    return gEgsConfig.multiCheckEnable;
}

char *egsConfigMultiCheckItemGet(char *value)
{
    if (value)
    {
        strcpy(value, gEgsConfig.multiCheckPriortiy);
    }
    
    return gEgsConfig.multiCheckPriortiy;
}

