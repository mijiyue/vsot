#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "egsDbApi.h"
#include "egsApi.h"
#include "imUtils.h"
#include "rc_options.h"
#include "rc_environ.h"
#include "rc_database.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "configItemDefine.h"
#include "lcConfig.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *vsotEgsWebName = "vsot.liftcontrol.web";

STATIC int32_t liftListIndex = 1;

void elevatorSetupNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d", 2);
}

void elevatorSetupTbinit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    liftListIndex = 1;
}

void elevatorSetupIndexPlus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    liftListIndex++;
}


void elevatorSetupStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getIndoorLiftControlLiftEnable(liftListIndex));
}

void elevatorSetupIconRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getIndoorLiftControlLiftIcon(liftListIndex));
}

void elevatorSetupNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *tmp;
    if ((tmp = getIndoorLiftControlLiftLable(liftListIndex)) != NULL)
    {
        sprintf(pOutputBuf,"%s",tmp);
    }
}


void elevatorSetupCmdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *tmp;
    if ((tmp = getIndoorLiftControlLiftHttpUrl(liftListIndex)) != NULL)
    {
        sprintf(pOutputBuf,"%s",tmp);
    }
}


RLSTATUS elevatorSetupStatusWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_ENABLE);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }

    return OK;
}


RLSTATUS elevatorSetupIconWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_ICON);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }

    return OK;
}


RLSTATUS elevatorSetupNameWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_LABLE);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


RLSTATUS elevatorSetupHttpCommandWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_HTTP_URL);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


/**
 * @brief egs web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t lcWebModuleInit()
{   
    printf("->  %s ========================================\n", __FUNCTION__);
    /*lift list*/

    DB_CreateEntry("ElevatorSetup_TableInit", NULL, kDTstring, kReadAccess, 0, 0, NULL, elevatorSetupTbinit, NULL, NULL, 0);
    DB_CreateEntry("ElevatorSetup_NUMS_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, elevatorSetupNumsRead, NULL, NULL, 0);
    DB_CreateEntry("ElevatorSetup_IndexPlusPlus", NULL, kDTstring, kReadAccess, 0, 0, NULL, elevatorSetupIndexPlus, NULL, NULL, 0);

    DB_CreateEntry("ElevatorSetup_Status_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupStatusRead, elevatorSetupStatusWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Icon_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupIconRead, elevatorSetupIconWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Name_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupNameRead, elevatorSetupNameWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_HttpCommand_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupCmdRead, elevatorSetupHttpCommandWrite, NULL, 0);

    return OK;
}
