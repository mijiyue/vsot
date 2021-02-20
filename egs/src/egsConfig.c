/**
 * @file  egsConfig.c
 * @brief EGS config模块的实现
 * @author Candy 2020-03-30
 */
#include "egsConfig.h"

#include "logApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "uString.h"
#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define EGS_LOCAL_PWD_MAX_LEN   24

typedef struct
{
    keypadDialMode_e keypadMode;
    doorLockMode_e doorLockMode;  /*单稳态或者双稳态*/
    cardReaderMode_e cardReadMode;
    int32_t enableCardReader;
    int32_t enableAccessTable;
    int32_t enableOpenLog;
    int32_t openDuration;  /*单位秒*/
    int32_t fixedCodeLen;
    char localPwd[EGS_LOCAL_PWD_MAX_LEN];
    char remoteDial[EGS_LOCAL_PWD_MAX_LEN];
    char remoteCall[EGS_LOCAL_PWD_MAX_LEN];
    
}egsConfig_t;

STATIC char *egsConfigLogName = "egs.config";
STATIC int32_t gEgsConfigTableTotal = 1;
STATIC egsConfig_t gEgsConfig;
STATIC configItem_t gEgsConfigTable[] =
{
                /*name                             address                                type                   length                             flag*/
    {CONFIG_EGS_KEYPAD_DIAL_MODE,     (addr_t)&gEgsConfig.keypadMode,          CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_DOOR_LOCK_MODE,       (addr_t)&gEgsConfig.doorLockMode,        CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_CARD_READER_MODE,     (addr_t)&gEgsConfig.cardReadMode,        CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_FLASH_LEVEL,   NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_CARD_READER,   (addr_t)&gEgsConfig.enableCardReader,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_ACCESS_TABLE,  (addr_t)&gEgsConfig.enableAccessTable,   CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_ENABLE_DOOR_LOG,      (addr_t)&gEgsConfig.enableOpenLog,       CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_OPEN_DURATION,        (addr_t)&gEgsConfig.openDuration,        CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_FIXED_CODE_LEN,       (addr_t)&gEgsConfig.fixedCodeLen,        CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_LOCAL_PASSWOED,       (addr_t)gEgsConfig.localPwd,             CONFIG_ITEM_DATA_CHAR,    EGS_LOCAL_PWD_MAX_LEN,          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_REMOTE_DIAL_PWD,      (addr_t)gEgsConfig.remoteDial,           CONFIG_ITEM_DATA_CHAR,    EGS_LOCAL_PWD_MAX_LEN,          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
    {CONFIG_EGS_REMOTE_CALL_PWD,      (addr_t)gEgsConfig.remoteCall,           CONFIG_ITEM_DATA_CHAR,    EGS_LOCAL_PWD_MAX_LEN,          CONFIG_ITEM_ACCESS_NORMAL,        NULL,        NULL,          0},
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
    gEgsConfig.doorLockMode = DOOR_LOCK_MODE_BISTABLE;
    gEgsConfig.cardReadMode = CARD_READER_MODE_NORNAL;
    gEgsConfig.enableCardReader = 1;
    gEgsConfig.enableAccessTable = 1;
    gEgsConfig.enableOpenLog = 1;
    gEgsConfig.openDuration = 5;
    
    uStrSafeCopy(gEgsConfig.localPwd, sizeof(gEgsConfig.localPwd), "1234");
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

cardReaderMode_e egsConfigCardReaderStatusGet(int32_t index)
{
    return gEgsConfig.cardReadMode;
}

int32_t egsConfigFixedPwdLenGet()
{
    return gEgsConfig.fixedCodeLen;
}

char *egsConfigLocalPwdGet(char *pwd, int32_t lenMax)
{
    if (pwd)
    {
        uStrSafeCopy(pwd, lenMax, gEgsConfig.localPwd);
    }

    return gEgsConfig.localPwd;
}

char *egsConfigRemoteCallPwdGet(char *pwd, int32_t lenMax)
{
    if (pwd)
    {
        uStrSafeCopy(pwd, lenMax, gEgsConfig.localPwd);
    }

    return gEgsConfig.remoteCall;
}

char *egsConfigRemoteDialPwdGet(char *pwd, int32_t lenMax)
{
    if (pwd)
    {
        uStrSafeCopy(pwd, lenMax, gEgsConfig.remoteDial);
    }

    return gEgsConfig.remoteDial;
}

