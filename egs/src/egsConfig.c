/**
 * @file  egsConfig.c
 * @brief EGS config模块的实现
 * @author Candy 2020-03-30
 */
#include "egsConfig.h"
#include "egsMain.h"
#include "egsApi.h"
#include "logApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "uString.h"
#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FACE_LOWEST_TEMP_VALUE 100
#define FACE_MAXEST_TEMP_VALUE 6000

typedef struct
{
    char *name;
    int32_t status;              /*0:disable  1:enable*/
    char *value;
}egsRuleConfig_t;

typedef struct
{
    char *relayOpenMode;
    relaySwitchMode_e relaySwitchMode[RELAY_MAX];  /*单稳态或者双稳态*/
    relayFollowMode_e relay2FollowMode;
    int32_t relay2DelayTime;
    cardFormat_e rfidFormat;
    cardFormat_e wiegandFormat;
    wiegandMode_e wiegandMode;
    int32_t wiegandBits;    /*0  26  34*/
    int32_t wiegandParityCheck;
    int32_t wiegandPwdOutput; /*0:disable 1:Hikvision */
    char *wiegandPwdEscape;
    int32_t phantomPwd;
    int32_t enableDoorSensor[RELAY_MAX];
    int32_t doorSensorDelay[RELAY_MAX];
    int32_t interlockUnlockMethod[RELAY_MAX];  /* 韦根in开门还是本地开门*/

    char *openSuccessPrompting;
    char *openFailedPrompting;
    char *closeDoorPrompting;
    char *issuingSuccessPrompting;
    char *issuingFailedPrompting;
    char *revokeCardPrompting;
    char *revokeCardFailedPrompting;
    char *doorSensorPrompting;
    char *tempAnomalyPrompting;
    char *healthAnomalyPrompting;
    char *maskAnomalyPrompting;
    char *nucleicAcidAnomalyPrompting;
    char *verificationAnomalyPrompting;

    keypadDialMode_e keypadMode;
    int32_t asteriskTogglesKeypadMode;
    int32_t fixedCodeLen;

    char *faceTempRange;
    int32_t nucleicAcidTimeout;
    int32_t cardReadOrder; /*1:高位 2:低位*/
    int32_t reportSipInfoEnable;


}egsConfig_t;

STATIC configErrNo_e securityRingNameErrorCheckCB(const char *value);
STATIC configErrNo_e faceTempRangeErrorCheckCB(const char *value);

STATIC char *egsConfigLogName = "egs.config";
STATIC int gWiegandMode;
STATIC int32_t gEgsConfigTableTotal = 1;
STATIC egsConfig_t gEgsConfig;
STATIC configItem_t gEgsConfigTable[] =
{
                /*name                             address                                type                   length                             flag*/
    {CONFIG_EGS_RELAY_OPEN_MODE,      (addr_t)&gEgsConfig.relayOpenMode,                CONFIG_ITEM_DATA_STRING,        FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY1_SWITCH_MODE,   (addr_t)&gEgsConfig.relaySwitchMode[RELAY_1],    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_SWITCH_MODE,   (addr_t)&gEgsConfig.relaySwitchMode[RELAY_2],    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_FOLLOW,        (addr_t)&gEgsConfig.relay2FollowMode,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_DELAY,         (addr_t)&gEgsConfig.relay2DelayTime,     CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RFID_FORMAT,          (addr_t)&gEgsConfig.rfidFormat,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_FORMAT,       (addr_t)&gEgsConfig.wiegandFormat,       CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_MODE,         (addr_t)&gEgsConfig.wiegandMode,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_BITS,         (addr_t)&gEgsConfig.wiegandBits,         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_PARITY_CHECK, (addr_t)&gEgsConfig.wiegandParityCheck,  CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_PWD_OUTPUT,   (addr_t)&gEgsConfig.wiegandPwdOutput,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_WIEGAND_PWD_ESCAPE,   (addr_t)&gEgsConfig.wiegandPwdEscape,    CONFIG_ITEM_DATA_STRING,            URL_LEN_MAX,          CONFIG_ITEM_ACCESS_NOT_EXPORT,    NULL,        NULL,          0},
    {CONFIG_EGS_PHANTOM_PWD,          (addr_t)&gEgsConfig.phantomPwd,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR1,       (addr_t)&gEgsConfig.enableDoorSensor[RELAY_1],         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_SENSOR2,       (addr_t)&gEgsConfig.enableDoorSensor[RELAY_2],         CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR1_DELAY,        (addr_t)&gEgsConfig.doorSensorDelay[RELAY_1],          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_SENSOR2_DELAY,        (addr_t)&gEgsConfig.doorSensorDelay[RELAY_2],          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY1_UNLOCK_METHOD,         (addr_t)&gEgsConfig.interlockUnlockMethod[RELAY_1], CONFIG_ITEM_DATA_INT32,                  8,                             CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_RELAY2_UNLOCK_METHOD,         (addr_t)&gEgsConfig.interlockUnlockMethod[RELAY_2], CONFIG_ITEM_DATA_INT32,                  8,                             CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_REVOKE_CARD_PROMPTING,        (addr_t)&gEgsConfig.revokeCardPrompting,         CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_REVOKE_CARD_FAILED_PROMPTING, (addr_t)&gEgsConfig.revokeCardFailedPrompting,   CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_OPEN_SUCCESS_PROMPTING,       (addr_t)&gEgsConfig.openSuccessPrompting,        CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_OPEN_FAILED_PROMPTING,        (addr_t)&gEgsConfig.openFailedPrompting,         CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_CLOSE_DOOR_PROMPTING,         (addr_t)&gEgsConfig.closeDoorPrompting,          CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_ISSUING_SUCCESS_PROMPTING,    (addr_t)&gEgsConfig.issuingSuccessPrompting,        CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_ISSUING_FAILED_PROMPTING,     (addr_t)&gEgsConfig.issuingFailedPrompting,         CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_DOOR_SENSOR_PROMPTING,        (addr_t)&gEgsConfig.doorSensorPrompting,            CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_TEMP_ANOMALY_PROMPTING,       (addr_t)&gEgsConfig.tempAnomalyPrompting,           CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_HEALTH_ANOMALY_PROMPTING,     (addr_t)&gEgsConfig.healthAnomalyPrompting,         CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_MASK_ANOMALY_PROMPTING,       (addr_t)&gEgsConfig.maskAnomalyPrompting,           CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_NUCLEIC_ACID_PROMPTING,       (addr_t)&gEgsConfig.nucleicAcidAnomalyPrompting,    CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_VERIFICATION_ANOMALY_PROMPTING,(addr_t)&gEgsConfig.verificationAnomalyPrompting,  CONFIG_ITEM_DATA_STRING,             FILE_NAME_LEN_MAX,                    CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_KEYPAD_DIAL_MODE,             (addr_t)&gEgsConfig.keypadMode,                     CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_FACE_TEMP_RANGE,              (addr_t)&gEgsConfig.faceTempRange,                  CONFIG_ITEM_DATA_STRING,       IM_TEMP_VALUE_LEN,         CONFIG_ITEM_ACCESS_NORMAL,        faceTempRangeErrorCheckCB,        NULL,          0},
    {CONFIG_EGS_NUCLEIC_ACID_TIMEOUT,         (addr_t)&gEgsConfig.nucleicAcidTimeout,             CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ASTERISK_TOGGLES_KEYPAD_MODE, (addr_t)&gEgsConfig.asteriskTogglesKeypadMode,      CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_CARD_READ_ORDER,              (addr_t)&gEgsConfig.cardReadOrder,                  CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_REPORT_SIP_INFO_ENABLE,       (addr_t)&gEgsConfig.reportSipInfoEnable,            CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
}; 

STATIC int32_t gEgsRuleConfigTableTotal = EGS_RULE_NUMS_MAX;
STATIC egsRuleConfig_t gEgsRuleConfig[EGS_RULE_NUMS_MAX];
STATIC configItem_t gEgsRuleConfigTable[] =
{
    /*name                                               address                 type                                  length         level                         error check                         dscp         group id  */
    {CONFIG_EGS_RULE_NAME,      (addr_t)&gEgsRuleConfig[0].name,        CONFIG_ITEM_DATA_STRING,             USERNAME_LEN_MAX,        CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
    {CONFIG_EGS_RULE_STATUS,    (addr_t)&gEgsRuleConfig[0].status,      CONFIG_ITEM_DATA_INT32,               8,                      CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
    {CONFIG_EGS_RULE_VALUE,     (addr_t)&gEgsRuleConfig[0].value,       CONFIG_ITEM_DATA_STRING,             DOMAIN_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,    NULL,      NULL,          0},
};


STATIC configErrNo_e securityRingNameErrorCheckCB(const char *value)
{
    if (strlen(value) >= FILE_NAME_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e faceTempRangeErrorCheckCB(const char *value)
{
    char lowTemp[8] = {0};
    char maxTemp[8] = {0};
    int lowTempValue = -1;
    int maxTempValue = -1;
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    logDebug(egsConfigLogName, "%s value = %s \n", __FUNCTION__,value);
    sscanf(value,"%[^-]-%s",lowTemp,maxTemp);

    lowTempValue = atoi(lowTemp);
    maxTempValue = atoi(maxTemp);
    if((FACE_LOWEST_TEMP_VALUE <= lowTempValue && FACE_MAXEST_TEMP_VALUE > lowTempValue) && 
        (FACE_LOWEST_TEMP_VALUE < maxTempValue && FACE_MAXEST_TEMP_VALUE >= maxTempValue) && 
        (maxTempValue > lowTempValue))
    {
        return CONF_OK;
    }
    return CONF_EVAL_ILLEGAL;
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
    gEgsConfig.keypadMode = KEYPAD_MODE_PWD_DIAL;
    gEgsConfig.relaySwitchMode[RELAY_1] = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.relaySwitchMode[RELAY_2] = RELAY_SWITCH_MODE_MONOSTABLE;
    gEgsConfig.relay2FollowMode = RELAY_FOLLOW_MODE_INDEP;
    gEgsConfig.relay2DelayTime = 1;
    gEgsConfig.rfidFormat = CARD_FORMAT_8H10D;
    gEgsConfig.wiegandFormat = CARD_FORMAT_8H10D;
    gEgsConfig.wiegandMode = WIEGAND_MODE_IN;
    gEgsConfig.wiegandBits = 26;
    gEgsConfig.wiegandParityCheck = 1;
    gEgsConfig.phantomPwd = 0;
    gEgsConfig.doorSensorDelay[RELAY_1] = 5;
    gEgsConfig.doorSensorDelay[RELAY_2] = 5;
    gEgsConfig.fixedCodeLen = 4;
    gEgsConfig.interlockUnlockMethod[RELAY_1] = 0;
    gEgsConfig.interlockUnlockMethod[RELAY_2] = 0;
    gEgsConfig.nucleicAcidTimeout = 72;
    gEgsConfig.asteriskTogglesKeypadMode = 0;
    gEgsConfig.cardReadOrder = 2;
    gEgsConfig.reportSipInfoEnable = 1;

    gEgsConfig.relayOpenMode = uStrGetCopy("face;card;pwd;");
    gEgsConfig.openSuccessPrompting = uStrGetCopy("1");
    gEgsConfig.openFailedPrompting = uStrGetCopy("1");
    gEgsConfig.closeDoorPrompting = uStrGetCopy("1");
    gEgsConfig.issuingSuccessPrompting = uStrGetCopy("1");
    gEgsConfig.issuingFailedPrompting = uStrGetCopy("1");
    gEgsConfig.revokeCardPrompting = uStrGetCopy("1");
    gEgsConfig.doorSensorPrompting = uStrGetCopy("1");
    gEgsConfig.revokeCardFailedPrompting = uStrGetCopy("1");
    gEgsConfig.tempAnomalyPrompting = uStrGetCopy("2");
    gEgsConfig.healthAnomalyPrompting = uStrGetCopy("2");
    gEgsConfig.maskAnomalyPrompting = uStrGetCopy("2");
    gEgsConfig.nucleicAcidAnomalyPrompting = uStrGetCopy("2");
    gEgsConfig.verificationAnomalyPrompting = uStrGetCopy("2");
    gEgsConfig.faceTempRange = uStrGetCopy("3630-3720");
    gEgsConfig.wiegandPwdEscape = uStrGetCopy("11110000;11100001;11010010;11000011;10110100;10100101;10010110;10000111;01111000;01101001;01011010;01001011");
}


STATIC addr_t egsConfigTableCopyCb(int32_t groupId, int32_t index)
{
    egsConfig_t *dataTable;

    dataTable = (egsConfig_t *)uMalloc(sizeof(egsConfig_t));
    if (dataTable)
    {
        *dataTable = gEgsConfig;
        dataTable->relayOpenMode = uStrGetCopy(gEgsConfig.relayOpenMode);
        dataTable->openSuccessPrompting = uStrGetCopy(gEgsConfig.openSuccessPrompting);
        dataTable->openFailedPrompting = uStrGetCopy(gEgsConfig.openFailedPrompting);
        dataTable->closeDoorPrompting = uStrGetCopy(gEgsConfig.closeDoorPrompting);
        dataTable->issuingSuccessPrompting = uStrGetCopy(gEgsConfig.issuingSuccessPrompting);
        dataTable->issuingFailedPrompting = uStrGetCopy(gEgsConfig.issuingFailedPrompting);
        dataTable->revokeCardPrompting = uStrGetCopy(gEgsConfig.revokeCardPrompting);
        dataTable->doorSensorPrompting = uStrGetCopy(gEgsConfig.doorSensorPrompting);
        dataTable->revokeCardFailedPrompting = uStrGetCopy(gEgsConfig.revokeCardFailedPrompting);
        dataTable->tempAnomalyPrompting = uStrGetCopy(gEgsConfig.tempAnomalyPrompting);
        dataTable->healthAnomalyPrompting = uStrGetCopy(gEgsConfig.healthAnomalyPrompting);
        dataTable->maskAnomalyPrompting = uStrGetCopy(gEgsConfig.maskAnomalyPrompting);
        dataTable->nucleicAcidAnomalyPrompting = uStrGetCopy(gEgsConfig.nucleicAcidAnomalyPrompting);
        dataTable->verificationAnomalyPrompting = uStrGetCopy(gEgsConfig.verificationAnomalyPrompting);
        dataTable->faceTempRange = uStrGetCopy(gEgsConfig.faceTempRange);
        dataTable->wiegandPwdEscape = uStrGetCopy(gEgsConfig.wiegandPwdEscape);
    }

    return (addr_t)dataTable;
}

STATIC void egsConfigTableDestroyCb(addr_t dataTable)
{
    egsConfig_t *tmp;

    tmp = (egsConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->relayOpenMode);
        uFree(tmp->openSuccessPrompting);
        uFree(tmp->openFailedPrompting);
        uFree(tmp->closeDoorPrompting);
        uFree(tmp->issuingSuccessPrompting);
        uFree(tmp->issuingFailedPrompting);
        uFree(tmp->revokeCardPrompting);
        uFree(tmp->doorSensorPrompting);
        uFree(tmp->revokeCardFailedPrompting);
        uFree(tmp->tempAnomalyPrompting);
        uFree(tmp->healthAnomalyPrompting);
        uFree(tmp->maskAnomalyPrompting);
        uFree(tmp->nucleicAcidAnomalyPrompting);
        uFree(tmp->verificationAnomalyPrompting);
        uFree(tmp->faceTempRange);
        uFree(tmp->wiegandPwdEscape);
        uFree(tmp);
    }
}

STATIC status_t egsRuleConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t egsRuleConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t egsRuleConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC configGroup_t egsRuleConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)egsRuleConfigGroupModifyCb, 
    (configGroupPreModifyCb)egsRuleConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)egsRuleConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void egsRuleConfigInitByDefault(int32_t groupId)
{
    memset(&gEgsRuleConfig, 0, (EGS_RULE_NUMS_MAX*sizeof(egsRuleConfig_t)));
}

STATIC addr_t egsRuleConfigTableCopyCb(int32_t groupId, int32_t index)
{
    egsRuleConfig_t *dataTable;

    if (index < 0 || index >= gEgsRuleConfigTableTotal)
    {
        return NULL;
    }

    dataTable = (egsRuleConfig_t *)uMalloc(sizeof(egsRuleConfig_t));
    if (dataTable)
    {
        dataTable->name = uStrGetCopy(gEgsRuleConfig[index].name);
        dataTable->value = uStrGetCopy(gEgsRuleConfig[index].value);
    }

    return (addr_t)dataTable;
}

STATIC void egsRuleConfigTableDestroyCb(addr_t dataTable)
{
    egsRuleConfig_t *tmp;

    tmp = (egsRuleConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->name);
        uFree(tmp->value);
        uFree(tmp);
    }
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
    
    egsRegistry.initState = MODULE_CONFIG_INIT_NONE;
    egsRegistry.initByDefault = egsConfigInitByDefault;
    egsRegistry.dataTableCopyCb = egsConfigTableCopyCb;
    egsRegistry.dataTableDestoryCb = egsConfigTableDestroyCb;

    if (moduleConfigRegister(&egsRegistry) != OK)
    {
        logWarn(egsConfigLogName, "%s: egs config register to config module error!\n", __FUNCTION__);
        return ERROR;
    }

    memset(&egsRegistry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_EGS_RULE_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_EGS_RULE_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(egsRegistry.moduleName, sizeof(egsRegistry.moduleName), CONFIG_EGS_MODULE);
    uStrSafeCopy(egsRegistry.subModuleName, sizeof(egsRegistry.subModuleName), CONFIG_EGS_RULE_LIST);
    uStrSafeCopy(egsRegistry.prefix, sizeof(egsRegistry.prefix), CONFIG_EGS_RULE_PREFIX);

    egsRegistry.dataTable = (addr_t)&gEgsRuleConfig[0];
    egsRegistry.dataTableSize = sizeof(egsRuleConfig_t);
    egsRegistry.dataTableTotal = &gEgsRuleConfigTableTotal;
    egsRegistry.itemTable = gEgsRuleConfigTable;
    egsRegistry.itemTotal = sizeof(gEgsRuleConfigTable)/sizeof(configItem_t);
    egsRegistry.groupTable = egsRuleConfigGroupTable;
    egsRegistry.groupTotal = sizeof(egsRuleConfigGroupTable)/sizeof(configGroup_t);
    egsRegistry.initByDefault = egsRuleConfigInitByDefault;
    egsRegistry.initState = MODULE_CONFIG_INIT_NONE;
    egsRegistry.dataTableCopyCb =  egsRuleConfigTableCopyCb;
    egsRegistry.dataTableDestoryCb =  egsRuleConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&egsRegistry))
    {
        logWarn(egsConfigLogName, "egs rule config register error!\n");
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

int egsConfigAsteriskKeypadModeGet()
{
    return gEgsConfig.asteriskTogglesKeypadMode;
}

char *egsConfigFaceTempRangeGet(char *value, int32_t size)
{
    if (value)
    {
        uStrSafeCopy(value, size, (NULL!=gEgsConfig.faceTempRange) ? gEgsConfig.faceTempRange : "");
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

int32_t egsConfigWiegandParityGet()
{
    return gEgsConfig.wiegandParityCheck;
}

int32_t egsConfigWiegandPwdOutputGet()
{
    return gEgsConfig.wiegandPwdOutput;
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
    if(relayIndex > RELAY_ALL || relayIndex <= RELAY_INVALID)
    {
        logError(egsConfigLogName, "%s  param error\n", __FUNCTION__);
        return 0;
    }
    return gEgsConfig.enableDoorSensor[relayIndex];
}

void egsConfigEnableDoorSensorSet(relayIndex_e relayIndex, int value)
{
    if(relayIndex > RELAY_ALL || relayIndex <= RELAY_INVALID)
    {
        logError(egsConfigLogName, "%s  param error\n", __FUNCTION__);
        return ;
    }
    gEgsConfig.enableDoorSensor[relayIndex] = value;
}


int32_t egsConfigDoorSensorDelayGet(relayIndex_e relayIndex)
{
    if(relayIndex > RELAY_ALL || relayIndex <= RELAY_INVALID)
    {
        logError(egsConfigLogName, "%s  param error\n", __FUNCTION__);
        return 0;
    }
    return gEgsConfig.doorSensorDelay[relayIndex];
}

void egsConfigDoorSensorDelaySet(relayIndex_e relayIndex, int value)
{
    if(relayIndex > RELAY_ALL || relayIndex <= RELAY_INVALID)
    {
        logError(egsConfigLogName, "%s  param error\n", __FUNCTION__);
        return ;
    }
    gEgsConfig.doorSensorDelay[relayIndex] = value;
}


int32_t egsConfigInterlockUnlockMethodGet(relayIndex_e relayIndex)
{
    if(relayIndex > RELAY_ALL || relayIndex <= RELAY_INVALID)
    {
        logError(egsConfigLogName, "%s  param error\n", __FUNCTION__);
        return 0;
    }
    return gEgsConfig.interlockUnlockMethod[relayIndex];
}

void egsConfigInterlockUnlockMethodSet(relayIndex_e relayIndex, int value)
{
    if(relayIndex > RELAY_ALL || relayIndex <= RELAY_INVALID)
    {
        logError(egsConfigLogName, "%s  param error\n", __FUNCTION__);
        return ;
    }
    gEgsConfig.interlockUnlockMethod[relayIndex] = value;
}


char *egsConfigRelayOpenModeGet(char *mode, int size)
{
    if (mode)
    {
        uStrSafeCopy(mode, size, (NULL!=gEgsConfig.relayOpenMode) ? gEgsConfig.relayOpenMode : "");
    }
    return  gEgsConfig.relayOpenMode;
}

void egsConfigRelayOpenModeSet(char *mode)
{
    if (mode && NULL != gEgsConfig.relayOpenMode)
    {
        memset(gEgsConfig.relayOpenMode, 0, sizeof(gEgsConfig.relayOpenMode));
        uStrSafeCopy(gEgsConfig.relayOpenMode, sizeof(gEgsConfig.relayOpenMode), mode);
    }
    return ;
}

int32_t egsConfigCardReaderEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_CARD_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigPwdEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_PWD_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigFaceEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_FACE_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigQRCodeEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_QR_CODE_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigBluetoothEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_BLUETOOTH_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigIDCardEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_ID_CARD_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigTempEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_TEMP_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigHealthCodeEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_HEALTH_CODE_STR)?1:0;
    }
    
    return 0;
}

int32_t egsConfigMaskEnableGet()
{
    if (NULL != gEgsConfig.relayOpenMode && strlen(gEgsConfig.relayOpenMode))
    {
        return strcasestr(gEgsConfig.relayOpenMode, EGS_MASK_STR)?1:0;
    }
    
    return 0;
}

char* egsConfigOpenSuccessPromptingGet()
{
    return (NULL!=gEgsConfig.openSuccessPrompting) ? gEgsConfig.openSuccessPrompting : "";
}

char* egsConfigOpenFailedPromptingGet()
{
    return (NULL!=gEgsConfig.openFailedPrompting) ? gEgsConfig.openFailedPrompting : "";
}

char* egsConfigCloseDoorPromptingGet()
{
    return (NULL!=gEgsConfig.closeDoorPrompting) ? gEgsConfig.closeDoorPrompting : "";
}

char* egsConfigIssuingSuccessPromptingGet()
{
    return (NULL!=gEgsConfig.issuingSuccessPrompting) ? gEgsConfig.issuingSuccessPrompting : "";
}

char* egsConfigIssuingFailedPromptingGet()
{
    return (NULL!=gEgsConfig.issuingFailedPrompting) ? gEgsConfig.issuingFailedPrompting : "";
}

char* egsConfigRevokeCardPromptingGet()
{
    return (NULL!=gEgsConfig.revokeCardPrompting) ? gEgsConfig.revokeCardPrompting : "";
}

char* egsConfigRevokeCardFailedPromptingGet()
{
    return (NULL!=gEgsConfig.revokeCardFailedPrompting) ? gEgsConfig.revokeCardFailedPrompting : "";
}

char* egsConfigDoorSensorPromptingGet()
{
    return (NULL!=gEgsConfig.doorSensorPrompting) ? gEgsConfig.doorSensorPrompting : "";
}

char* egsConfigTempAnomalyPromptingGet()
{
    return (NULL!=gEgsConfig.tempAnomalyPrompting) ? gEgsConfig.tempAnomalyPrompting : "";
}

char* egsConfigHealthAnomalyPromptingGet()
{
    return (NULL!=gEgsConfig.healthAnomalyPrompting) ? gEgsConfig.healthAnomalyPrompting : "";
}

char* egsConfigMaskAnomalyPromptingGet()
{
    return (NULL!=gEgsConfig.maskAnomalyPrompting) ? gEgsConfig.maskAnomalyPrompting : "";
}

char* egsConfigNucleicAcidAnomalyPromptingGet()
{
    return (NULL!=gEgsConfig.nucleicAcidAnomalyPrompting) ? gEgsConfig.nucleicAcidAnomalyPrompting : "";
}

char* egsConfigVerificationAnomalyPromptingGet()
{
    return (NULL!=gEgsConfig.verificationAnomalyPrompting) ? gEgsConfig.verificationAnomalyPrompting : "";
}

int32_t egsNucleicAcidValidTimeGet()
{
    return gEgsConfig.nucleicAcidTimeout;
}

char *egsConfigRuleValueGet(int32_t index, char *dst, int32_t size)
{
    if (index<0 || index>EGS_RULE_NUMS_MAX)
    {
        return NULL;
    }
    if (dst)
    {
        uStrSafeCopy(dst, size, (NULL!=gEgsRuleConfig[index].value) ? gEgsRuleConfig[index].value : "");
    }
    return gEgsRuleConfig[index].value;
}

bool_t egsConfigRuleItemExist(int32_t index, char *item)
{
    int32_t i=0,num=0;
    char itemArray[EGS_MULTI_MAX][NAME_LEN_MAX];

    if (index<0 || index>EGS_RULE_NUMS_MAX || item == NULL || NULL == gEgsRuleConfig[index].value)
    {
        return FALSE;
    }

    num = uStrListGet(gEgsRuleConfig[index].value, itemArray, EGS_MULTI_MAX, NAME_LEN_MAX, ';');
    if (num > 0)
    {
        while (i < num)
        {
            if (strcasecmp(itemArray[i], item)==0)
            {
                return TRUE;
            }
            i++;
        }
    }

    return FALSE;
}


int32_t egsConfigRuleIndexGetByItem(char *item)
{
    int32_t i=0,j=0,num=0;
    char itemArray[EGS_MULTI_MAX][NAME_LEN_MAX];

    if (item == NULL)
    {
        return -1;
    }

    while (i < EGS_RULE_NUMS_MAX)
    {
        if (gEgsRuleConfig[i].status && NULL!=gEgsRuleConfig[i].value)
        {
            num = uStrListGet(gEgsRuleConfig[i].value, itemArray, EGS_MULTI_MAX, NAME_LEN_MAX, ';');
            if (num > 0)
            {
                j = 0;
                while (j < num)
                {
                    if (strcasecmp(itemArray[j], item)==0)
                    {
                        return i;
                    }
                    j++;
                }
            }
        }
        i++;
    }

    return -1;
}

